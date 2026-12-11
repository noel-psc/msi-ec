#!/bin/bash
set -euo pipefail

repo=$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")/.." && pwd)
work=$(mktemp -d "$repo/tests/.dkms.XXXXXX")
trap 'rm -r -- "$work"' EXIT

export MSI_EC_DKMS_SOURCE_TREE=$work/usr/src
export MSI_EC_AUTOLOAD_FILE=$work/etc/modules-load.d/msi-ec.conf
export FAKE_DKMS=$work/state
export PATH="$work/bin:$PATH"
source_dir=$work/checkout
first_kernel=6.13.1-test
second_kernel=6.13.2-test
old=0.19.7
new=0.19.8
retry=0.19.9
mkdir -p "$work/bin" "$source_dir/scripts" "$FAKE_DKMS" "$FAKE_DKMS/active"
cp "$repo/"{Makefile,Makefile.vars,dkms.conf} "$source_dir/"
cp "$repo/scripts/dkms.sh" "$source_dir/scripts/"
# The fake kernel compiles no C; these distinct inputs exercise snapshot matching.
for file in msi-ec.c msi-ec-config.h ec_memory_configuration.h; do
    printf '/* %s */\n' "$file" > "$source_dir/$file"
done

for kernel in "$first_kernel" "$second_kernel"; do
    headers=$FAKE_DKMS/headers/$kernel
    mkdir -p "$headers"
    cat > "$headers/Makefile" <<'MAKEFILE'
ifneq ($(origin KERNELRELEASE),undefined)
$(error KERNELRELEASE was forced before entering Kbuild)
endif
KERNELRELEASE := $(notdir $(CURDIR))
src := $(M)
include $(src)/Makefile
modules:
	@printf '%s\n' '$(KERNELRELEASE)' '$(obj-m)' $(ccflags-y) > "$(M)/msi-ec.ko"
MAKEFILE
done

cat > "$work/bin/dkms" <<'FAKE'
#!/bin/bash
set -euo pipefail
shopt -s nullglob
state=$FAKE_DKMS
action=$1
shift
module= version= kernel= arch= tree= force= all=
while (($#)); do
    case $1 in
        -m) module=$2; shift ;;
        -k) kernel=$2; shift ;;
        -a) arch=$2; shift ;;
        --sourcetree) tree=$2; shift ;;
        --force) force=force ;;
        --all) all=yes ;;
        msi_ec/*) module=msi_ec; version=${1#*/} ;;
        *) printf 'Unexpected DKMS argument: %s\n' "$1" >&2; exit 2 ;;
    esac
    shift
done
[[ $module == msi_ec && $tree == "$MSI_EC_DKMS_SOURCE_TREE" ]]
[[ -z $kernel || $arch == "$(uname -m)" ]]
printf '%s %s %s %s\n' "$action" "$version" "$kernel" "$force" >> "$state/commands"

registration=$state/$version
case $action in
    status)
        for registered in "$state"/[0-9]*; do
            registered_version=${registered##*/}
            [[ -z $version || $version == "$registered_version" ]] || continue
            found=
            for built in "$registered"/*.ko; do
                built_kernel=${built##*/}
                built_kernel=${built_kernel%.ko}
                [[ -z $kernel || $kernel == "$built_kernel" ]] || continue
                stage=built
                if [[ -f $state/active/$built_kernel ]] &&
                    cmp -s "$built" "$state/active/$built_kernel"; then
                    stage=installed
                fi
                printf '%s/%s, %s, %s: %s\n' "$module" "$registered_version" "$built_kernel" "$(uname -m)" "$stage"
                found=yes
            done
            if [[ -z $found ]]; then
                printf '%s/%s: added\n' "$module" "$registered_version"
            fi
        done ;;
    build)
        [[ -n $version && -n $kernel && -z $force ]]
        [[ ! -f $registration/$kernel.ko ]] || exit 0
        mkdir -p "$registration"
        [[ ${FAIL_BUILD:-} != "$version" ]] || exit 3
        kernel_source_dir=$state/headers/$kernel
        snapshot=$tree/$module-$version
        dkms_tree=$state/dkms-tree
        build=$dkms_tree/$module/$version/build
        mkdir -p "$build"
        source "$snapshot/dkms.conf"
        [[ $PACKAGE_NAME == "$module" && $PACKAGE_VERSION == "$version" ]]
        cp "$snapshot/"{Makefile,Makefile.vars} "$build/"
        # Match DKMS's automatic KERNELRELEASE injection for unquoted make.
        command=${MAKE[0]/#make/make KERNELRELEASE=$kernel}
        (cd /; eval "$command")
        mv "$build/msi-ec.ko" "$registration/$kernel.ko" ;;
    install)
        active=$state/active/$kernel
        [[ -n $kernel && -f $registration/$kernel.ko ]]
        if [[ -z $force && -f $active ]]; then
            if grep -qFx -- "-DMSI_EC_VERSION=\"$version\"" "$active"; then
                exit 0
            fi
            current=$(sed -n 's/^-DMSI_EC_VERSION="\(.*\)"$/\1/p' "$active")
            [[ $current < $version ]] || exit 4
        fi
        if [[ " ${FAIL_INSTALL:-} " == *" $version "* ]]; then
            rm -f -- "$active"
            exit 5
        fi
        cp "$registration/$kernel.ko" "$active" ;;
    uninstall)
        [[ -n $version && -n $kernel && -z $all && -z $force && -d $registration ]]
        if [[ -f $state/active/$kernel ]] && cmp -s "$state/active/$kernel" "$registration/$kernel.ko"; then
            rm -- "$state/active/$kernel"
        fi ;;
    remove)
        [[ -n $version && -z $kernel && $all == yes && -z $force && -d $registration ]]
        for active in "$state/active/"*; do
            if cmp -s "$active" "$registration/${active##*/}.ko"; then
                rm -- "$active"
            fi
        done
        rm -r -- "$registration" ;;
    *) exit 2 ;;
esac
FAKE

for command in modprobe depmod insmod rmmod; do
    cat > "$work/bin/$command" <<'FAKE'
#!/bin/bash
printf 'Unexpected host module command: %s\n' "$0" >&2
printf '%s\n' "$0" >> "$FAKE_DKMS/host-commands"
exit 6
FAKE
done
chmod +x "$work/bin/"*

run() {
    make -s -C "$source_dir" "dkms-$1" DKMS_VERSION="$2" TARGET_KERNEL="${3:-$first_kernel}"
}

expect_failure() {
    if "$@" > "$work/failure" 2>&1; then
        printf 'Unexpected success: %s\n' "$*" >&2
        exit 1
    fi
}

assert_active() {
    local artifact=$FAKE_DKMS/active/$1
    grep -Fxq -- "$1" "$artifact"
    grep -Fxq -- 'msi-ec.o' "$artifact"
    grep -Fxq -- "-DMSI_EC_VERSION=\"$2\"" "$artifact"
}

make -s -C "$source_dir" modules KDIR="$FAKE_DKMS/headers/$first_kernel" VERSION=7.8
# The same Makefile works when AKMOD enters Kbuild directly.
make -s -C "$FAKE_DKMS/headers/$second_kernel" M="$source_dir" modules VERSION=7.8
grep -Fxq -- "$second_kernel" "$source_dir/msi-ec.ko"
grep -Fxq -- '-DMSI_EC_VERSION="7.8"' "$source_dir/msi-ec.ko"

run install "$old"
assert_active "$first_kernel" "$old"
[[ ! -e $FAKE_DKMS/active/$second_kernel ]]
grep -Fxq msi-ec "$MSI_EC_AUTOLOAD_FILE"
printf '# Existing shared configuration\nmsi-ec\n' > "$MSI_EC_AUTOLOAD_FILE"
run install "$old"
assert_active "$first_kernel" "$old"
grep -Fxq '# Existing shared configuration' "$MSI_EC_AUTOLOAD_FILE"

printf '\n/* modified */\n' >> "$source_dir/msi-ec.c"
expect_failure run install "$old"
grep -Fq 'Sources differ' "$work/failure"
cmp "$MSI_EC_DKMS_SOURCE_TREE/msi_ec-$old/msi-ec.c" <(printf '/* msi-ec.c */\n')
cp "$MSI_EC_DKMS_SOURCE_TREE/msi_ec-$old/msi-ec.c" "$source_dir/msi-ec.c"

run install "$old" "$second_kernel"
run update "$new"
assert_active "$first_kernel" "$new"
assert_active "$second_kernel" "$old"

export FAIL_BUILD=$retry
expect_failure run update "$retry"
unset FAIL_BUILD
assert_active "$first_kernel" "$new"
if grep -q "^install $retry " "$FAKE_DKMS/commands"; then
    printf 'Attempted to install %s after its build failed.\n' "$retry" >&2
    exit 1
fi

export FAIL_INSTALL=$retry
expect_failure run update "$retry"
unset FAIL_INSTALL
grep -Fq "Restored msi_ec/$new on $first_kernel" "$work/failure"
assert_active "$first_kernel" "$new"

export FAIL_INSTALL="$retry $new"
expect_failure run update "$retry"
unset FAIL_INSTALL
[[ ! -e $FAKE_DKMS/active/$first_kernel ]]
grep -Fq "dkms-rollback DKMS_VERSION=$new TARGET_KERNEL=$first_kernel" "$work/failure"
run rollback "$new"
assert_active "$first_kernel" "$new"
run update "$retry"
assert_active "$first_kernel" "$retry"

expect_failure run update "$old"
assert_active "$first_kernel" "$retry"
run rollback "$old"
assert_active "$first_kernel" "$old"
assert_active "$second_kernel" "$old"
grep -Fxq "install $old $first_kernel force" "$FAKE_DKMS/commands"

run uninstall "$old"
[[ ! -e $FAKE_DKMS/active/$first_kernel ]]
[[ -f $FAKE_DKMS/$old/$first_kernel.ko ]]
assert_active "$second_kernel" "$old"
run install "$retry"
# Slackware can unregister a version after deleting the separate package payload.
make -s -C "$MSI_EC_DKMS_SOURCE_TREE/msi_ec-$old" dkms-remove-version DKMS_VERSION="$old"
[[ ! -e $FAKE_DKMS/active/$second_kernel ]]
[[ ! -e $MSI_EC_DKMS_SOURCE_TREE/msi_ec-$old && ! -e $FAKE_DKMS/$old ]]
[[ -d $FAKE_DKMS/$new && -d $MSI_EC_DKMS_SOURCE_TREE/msi_ec-$new ]]
assert_active "$first_kernel" "$retry"
[[ ! -e $FAKE_DKMS/host-commands ]]
grep -Fxq '# Existing shared configuration' "$MSI_EC_AUTOLOAD_FILE"
printf 'DKMS lifecycle tests passed.\n'
