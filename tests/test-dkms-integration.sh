#!/bin/bash
# Run the real Fedora DKMS and Kbuild without touching host modules or keys.
set -euo pipefail

repo=$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")/.." && pwd)
kernel=${1:?Usage: bash tests/test-dkms-integration.sh TARGET_KERNEL}
host_modules=$(realpath /lib/modules)
headers=$(realpath "/lib/modules/$kernel/build")
[[ -r $headers/Module.symvers && -x $headers/scripts/sign-file ]]
work=$(mktemp -d)
trap 'rm -r -- "$work"' EXIT
mkdir -p "$work"/{dkms,conf,source,etc,tmp,modules/"$kernel"}
ln -s "$headers" "$work/modules/$kernel/build"
# DKMS runs depmod only when the target already has a module index.
touch "$work/modules/$kernel/modules.dep"
printf '%s\n' 'try_sign_modules=true' 'mok_signing_key=/var/lib/dkms/test.key' \
    'mok_certificate=/var/lib/dkms/test.der' > "$work/conf/framework.conf"

sandbox() {
    bwrap --unshare-user --uid 0 --gid 0 --cap-drop ALL \
        --ro-bind / / --dev /dev \
        --bind "$work" "$work" \
        --bind "$work/dkms" /var/lib/dkms \
        --ro-bind "$work/conf" /etc/dkms \
        --bind "$work/modules" "$host_modules" \
        --setenv TMPDIR "$work/tmp" \
        --setenv MSI_EC_DKMS_SOURCE_TREE "$work/source" \
        --setenv MSI_EC_AUTOLOAD_FILE "$work/etc/msi-ec.conf" \
        --chdir / -- "$@"
}

install() {
    sandbox make -C "$repo" dkms-update TARGET_KERNEL="$kernel" "$@"
}

assert_installed() {
    local version=$1
    [[ $(sandbox modinfo -k "$kernel" -F version msi_ec) == "$version" ]]
    [[ $(sandbox modinfo -k "$kernel" -F vermagic msi_ec) == "$kernel "* ]]
    [[ -n $(sandbox modinfo -k "$kernel" -F signer msi_ec) ]]
    sandbox dkms status "msi_ec/$version" -k "$kernel" --sourcetree "$work/source" |
        grep -F "msi_ec/$version, $kernel, $(uname -m): installed"
}

version=$(awk '/^VERSION := / { print $3 }' "$repo/Makefile.vars")
old=0.1
bad=999.0
if ! install DKMS_VERSION="$old"; then
    cat "$work/dkms/msi_ec/$old/build/make.log"
    exit 1
fi
assert_installed "$old"
install
assert_installed "$version"
install
assert_installed "$version"

# Build genuinely broken sources under a separate version, not over an existing snapshot.
mkdir "$work/broken"
cp "$repo/"{Makefile,Makefile.vars,dkms.conf,msi-ec.c,msi-ec-config.h,ec_memory_configuration.h} "$work/broken/"
cp -r "$repo/scripts" "$work/broken/"
printf '\n#error Intentional DKMS regression-test failure\n' >> "$work/broken/msi-ec.c"
if sandbox make -C "$work/broken" dkms-update TARGET_KERNEL="$kernel" DKMS_VERSION="$bad"; then
    echo 'Broken driver was unexpectedly installed' >&2
    exit 1
fi
grep -Fq 'error: #error Intentional DKMS regression-test failure' \
    "$work/dkms/msi_ec/$bad/build/make.log"
assert_installed "$version"
sandbox make -C "$repo" dkms-rollback TARGET_KERNEL="$kernel" DKMS_VERSION="$old"
assert_installed "$old"
printf 'Real DKMS: signed build/install, update, retry, failed build protection and rollback passed (%s).\n' "$kernel"
