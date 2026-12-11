# Debian, Alpine, and Slackware packages

Run `make deb`, `make alpine`, or `make slackware` in this directory, or
`make package-all` to build all three. Debian and Alpine require nFPM; Slackware
requires GNU tar and `xz`. Fedora uses the separate RPM akmod build.

The packages install source files in `/usr/src/msi-ec-<version>.<release>`.
DKMS uses a separate snapshot in `/usr/src/msi_ec-<version>.<release>`. An
upgrade installs the new release without first removing the registered old
release. On Debian and Alpine, actual package removal removes only the
package's own DKMS version. Previously installed versions remain available
for rollback; use `dkms status` to list them.

The old Debian package's own `prerm` still runs on the first upgrade from a
package that predates versioned DKMS hooks. It can uninstall the old driver
before the new one is built. Plan that first upgrade for a maintenance window
and keep the previous package available to reinstall if the build fails.

On Slackware, install DKMS and matching kernel development files separately.
Without DKMS, the package installs source only. Slackware 15.0 and newer run
the release-specific cleanup on actual removal. On older pkgtools, run this
before `removepkg`, setting `dkms_version` to the package's `version.release`:

```sh
make -C "/usr/src/msi-ec-$dkms_version" dkms-remove-version DKMS_VERSION="$dkms_version"
```

Use `make dkms-install DKMS_VERSION="$dkms_version"` from the package's
source directory to build manually if DKMS was missing when it was installed.
