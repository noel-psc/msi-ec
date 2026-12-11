#!/bin/bash
set -euo pipefail
shopt -s dotglob nullglob
umask 022

module=msi_ec
source_tree=${MSI_EC_DKMS_SOURCE_TREE:-/usr/src}
autoload_file=${MSI_EC_AUTOLOAD_FILE:-/etc/modules-load.d/msi-ec.conf}
source_files=(Makefile Makefile.vars msi-ec.c msi-ec-config.h ec_memory_configuration.h scripts/dkms.sh)
release_pattern='^[0-9][A-Za-z0-9._+~-]*$'

fail() {
    printf 'msi-ec: %s\n' "$*" >&2
    exit 1
}

ensure_autoload() {
    if [[ ! -e $autoload_file && ! -L $autoload_file ]]; then
        mkdir -p -- "$(dirname -- "$autoload_file")"
        (set -o noclobber; printf 'msi-ec\n' > "$autoload_file")
    fi
}

dkms() {
    LC_ALL=C command dkms "$@" --sourcetree "$source_tree"
}

render_conf() {
    sed "s/@VERSION@/$version/g" "$source_dir/dkms.conf"
}

snapshot_layout() {
    local dir=$1 file
    [[ -d $dir && ! -L $dir && -d $dir/scripts && ! -L $dir/scripts ]] || return 1
    local entries=("$dir"/*) scripts=("$dir"/scripts/*)
    (( ${#entries[@]} == ${#source_files[@]} + 1 && ${#scripts[@]} == 1 )) || return 1
    for file in "${source_files[@]}" dkms.conf; do
        [[ -f $dir/$file && ! -L $dir/$file ]] || return 1
    done
}

snapshot_identity() {
    grep -Fxq "PACKAGE_NAME=\"$module\"" "$1/dkms.conf" &&
        grep -Fxq "PACKAGE_VERSION=\"$version\"" "$1/dkms.conf"
}

snapshot_matches() {
    local file
    snapshot_layout "$snapshot" || return 1
    for file in "${source_files[@]}"; do
        cmp -s -- "$source_dir/$file" "$snapshot/$file" || return 1
    done
    cmp -s -- "$snapshot/dkms.conf" <(render_conf)
}

delete_snapshot() {
    local dir=$1 prefix=$1/
    rm -f -- "${source_files[@]/#/$prefix}" "$dir/dkms.conf"
    if [[ -d $dir/scripts ]]; then
        rmdir -- "$dir/scripts"
    fi
    rmdir -- "$dir"
}

ensure_snapshot() (
    if [[ ! -e $snapshot && ! -L $snapshot ]]; then
        # Publish a complete source tree, never modify one that already exists.
        local stage file
        stage=$(mktemp -d "$source_tree/.$module-$version.XXXXXX")
        trap 'if [[ -d $stage ]]; then delete_snapshot "$stage"; fi' EXIT
        mkdir -- "$stage/scripts"
        for file in "${source_files[@]}"; do
            cp -- "$source_dir/$file" "$stage/$file"
        done
        render_conf > "$stage/dkms.conf"
        snapshot_identity "$stage" || fail "Source configuration does not declare $id."
        chmod 0755 "$stage"
        mv -nT -- "$stage" "$snapshot"
        [[ -d $stage ]] || return 0
    fi
    snapshot_matches || fail "Sources differ from the existing $id snapshot at $snapshot. Use a new DKMS_VERSION."
)

active_version() {
    local status line
    status=$(dkms status -m "$module" "${target[@]}") || return
    while IFS= read -r line; do
        case $line in
            "$module/"*", $kernel, $arch: installed"|"$module/"*", $kernel, $arch: installed ("*)
                line=${line#"$module/"}
                printf '%s\n' "${line%%,*}"
                return ;;
        esac
    done <<< "$status"
}

install_version() {
    local previous current failure
    previous=$(active_version)
    if dkms install "$id" "${target[@]}" "$@"; then
        return 0
    else
        failure=$?
    fi

    if [[ -n $previous ]]; then
        # DKMS may have removed the old install before the new install failed.
        # Restore only when the target has no active version, without forcing.
        if current=$(active_version) && [[ -z $current ]] &&
            dkms install "$module/$previous" "${target[@]}"; then
            printf 'msi-ec: Restored %s/%s on %s.\n' "$module" "$previous" "$kernel" >&2
        else
            printf 'msi-ec: To restore the previous version, run: sudo make -C %q dkms-rollback DKMS_VERSION=%q TARGET_KERNEL=%q\n' \
                "$source_dir" "$previous" "$kernel" >&2
        fi
    fi
    return "$failure"
}

remove_version() {
    local status
    status=$(dkms status "$id")
    if [[ -n $status ]]; then
        dkms remove "$id" --all
    fi
    if snapshot_layout "$snapshot" && snapshot_identity "$snapshot"; then
        delete_snapshot "$snapshot"
    elif [[ -e $snapshot || -L $snapshot ]]; then
        printf 'msi-ec: Leaving unmanaged source directory %s.\n' "$snapshot" >&2
    fi
}

action=${1:-}
if [[ $action == autoload ]]; then
    ensure_autoload
    exit
fi

version=${2:-}
[[ $version =~ $release_pattern ]] || fail "Invalid DKMS_VERSION: $version"
id=$module/$version
snapshot=$source_tree/$module-$version
source_dir=$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")/.." && pwd)

# The DKMS build is not a recursive target of the caller's Makefile.
unset MAKEFLAGS MAKEOVERRIDES MFLAGS MAKELEVEL KERNELRELEASE

case $action in
    install|uninstall|rollback)
        kernel=${3:-}
        [[ $kernel =~ $release_pattern ]] || fail "Invalid TARGET_KERNEL: $kernel"
        arch=$(uname -m)
        target=(-k "$kernel" -a "$arch") ;;
    remove-version) ;;
    *) fail "Unknown action: $action" ;;
esac

# DKMS does not hold a lock across separate build, install and recovery calls.
command -v flock >/dev/null || fail "flock is required for source DKMS operations."
mkdir -p -- "$source_tree"
exec {lock_fd}>>"$source_tree/.$module.lock"
flock -x "$lock_fd"

case $action in
    install)
        ensure_snapshot
        dkms build "$id" "${target[@]}"
        install_version
        ensure_autoload ;;
    uninstall)
        dkms uninstall "$id" "${target[@]}" ;;
    remove-version)
        remove_version ;;
    rollback)
        status=$(dkms status "$id")
        [[ -n $status ]] || fail "$id is not registered; restore its source before rolling back."
        dkms build "$id" "${target[@]}"
        install_version --force
        ensure_autoload ;;
esac
