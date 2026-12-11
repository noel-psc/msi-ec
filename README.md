# Embedded Controller for MSI laptops

## Disclaimer

This driver might not work on other laptops produced by MSI. Use it at your own risk, we are not responsible for any damage suffered.

The driver selects a register layout by EC firmware version, not by DMI model name. Check the supported devices list and [`msi-ec-config.h`](msi-ec-config.h) before loading it.

The driver has no effect on ACPI, so if you have any ACPI errors, the driver can't fix them; consider extracting the ACPI tables and/or following the [Arch wiki](https://wiki.archlinux.org/title/DSDT)

You might want to use a graphical interface instead of executing commands to use the driver: [MControlCenter](https://github.com/dmitry-s93/MControlCenter). 


## Supported devices

Before installation, check if your device is supported in [this list](https://github.com/BeardOverflow/msi-ec/discussions/277).

Can't find your device in the list? Check the contribution guides and open a new issue.

## Contribute
Eager to support the project? Your help is always welcome to keep the project alive and going!
- Read how to add support for your device and get the necessary information on Windows and Linux in [this guide](docs/device_support_guide.md).
- Get solutions for common MSI laptop problems (ACPI errors, slow charger detection,...) and submit fixes if you have any in this [discussion](https://github.com/BeardOverflow/msi-ec/discussions/130#).
- If you want to go deeper: [read into this discussion regarding EC firmware naming patterns](https://github.com/BeardOverflow/msi-ec/discussions/98).

You can also contribute by sharing your feedback on the installation process and problems encountered with it in this discussion: https://github.com/BeardOverflow/msi-ec/discussions/662

## AI Policy

### AI Policy for code contributions, documentation contributions

When contributing code or documentation, you have to follow these rules:

1. Explicitly tell what has been made by AI, by which LLM, and by which agent tool. Please put that in the pull request's FIRST message.
2. Review BY YOURSELF everything the AI has written to ensure quality and logic.
3. You are not allowed to generate your whole PR with AI.
4. You must take and will be accountable for the responsibility in case of problems with your AI code.

In general, AI code is strongly discouraged and may get more negative reviews by the maintainers.

### AI Policy for issues

When making an issue, you must follow these rules:

1. You may use AI to help get some information and commands to enrich your ticket.
2. You may use AI to improve the grammar and readability of your ticket.
3. Tickets ENTIRELY GENERATED with AI will NOT BE TREATED if the issue is not deemed serious enough.
4. Fully generated AI bug reports may be straight up closed and denied by the maintainer of the project.
5. You MUST be able to provide details when asked for them.
6. You MUST tell when the AI was involved in the process. For diagnosis, please detail the model used and the agent tool if used in the FIRST message of the issue or somewhere or in a dedicated field of the issue template.

In general, AI bug reports are discouraged unless it is to help with formulating the content in English because it is not your native language.

## Installation

### Install from source with DKMS

Use Linux 6.5 or newer on a supported MSI laptop. Install DKMS, Bash, `flock`,
a C compiler, make, and the development headers for the target kernel (for example,
`kernel-devel` on Fedora or `linux-headers-$(uname -r)` on Debian/Ubuntu for
the running kernel). Use one installation method: do not layer this install
over an independently installed MSI EC package or a manual module copy.

From the checkout of the driver version you want to install:

```sh
make modules                         # compile only, no root needed
sudo make dkms-install               # install for the running kernel
dkms status msi_ec
modinfo -F version msi_ec             # module on disk for the running kernel
modinfo -F signer msi_ec              # verify signing before reboot
```

Secure Boot requires a signature trusted by the system. A nonempty signer
field alone does not prove that the signing key is enrolled. The installer
keeps an existing `/etc/modules-load.d/msi-ec.conf` and does not reload the
running module. After reboot, `/sys/module/msi_ec/version` reports the version
actually loaded. `/sys/devices/platform/msi-ec/fw_version` reports the EC
firmware version, not the driver version.

### Update or roll back a DKMS install

Use `sudo make dkms-update` from the newer checkout. This builds the new version
before asking DKMS to install it. Only the target kernel is updated; prior
source snapshots and builds remain available. Both install and update accept
`TARGET_KERNEL=<release>` to target a kernel other than the one running. Each
distinct source snapshot needs a distinct `DKMS_VERSION` (default: the release
in `Makefile.vars`). Do not overwrite the sources of an existing DKMS version.

Use these targets instead of maintenance scripts that rewrite
`/usr/src/msi_ec-0.13` in place. They do not change the installed msi-fan CLI or
its permission service.

```sh
sudo make dkms-rollback DKMS_VERSION=0.13 TARGET_KERNEL="$(uname -r)"
```

Replace `0.13` with a previous, still-registered version. This reinstalls it for
the selected kernel without reloading the driver. If the new module prevents
normal boot, start an older kernel that still has the known-good module before
rolling back the affected kernel. DKMS can select the latest remaining registered
version for future kernel installs; remove a rejected version explicitly once
you have checked it is not needed on another kernel.

- `sudo make dkms-uninstall DKMS_VERSION=<version> TARGET_KERNEL=<release>`
  uninstalls the specified version for one kernel and keeps its build and source.
- `sudo make dkms-remove-version DKMS_VERSION=<version>` removes that version
  and its build records for all kernels, without touching other versions.

Neither command removes the shared modules-load configuration. Remove your own
autoload configuration separately if you no longer want any MSI EC module loaded.

### Verify with msi-fan

On Crosshair A16 HX D7WFKG, `fw_version` must report `15PLIMS1.106`.
`available_shift_modes` must include `eco`, `comfort`, `sport`, and `turbo`;
`available_fan_modes` must include `auto`. The driver exposes `cooler_boost`
at the same platform device and does not require raw EC access for mode switching.
Use the permission setup in msi-fan if the current user cannot write those controls.
Run `fan-mode office`, `fan-mode sport`, `fan-mode auto`, and `fan-mode eco`
one at a time. The expected `shift_mode` readbacks are `comfort`, `sport`,
`turbo`, and `eco`, respectively; `fan_mode` should report `auto` after each.

For development, `python3 tests/test-ec.py` checks the driver callbacks against
an in-memory EC. `bash tests/test-dkms.sh` checks deployment in an isolated
fixture. Neither command loads a module or writes to the real EC.

<details>
  <summary>Manual install without DKMS</summary>

Do not mix this with DKMS. Build with `make`, install with `sudo make install`,
and reboot. `sudo make uninstall` removes this manual installation. Rebuild for
each kernel you intend to use.
</details>

### From AUR (Arch Linux)
1. Install any AUR helper ([yay](https://github.com/Jguer/yay) for example)
2. Run `yay -S msi-ec-dkms-git`

### On NixOS
Add these lines to your configuration
```nix
boot.extraModulePackages = [ config.boot.kernelPackages.msi-ec ];
boot.kernelModules = [ "msi-ec" ];
```

### On Fedora 42+ / Fedora Silverblue 42+ / Fedora Kinoite 42+

[![Copr build status](https://copr.fedorainfracloud.org/coprs/xabi08/MSI-EC/package/msi-ec-kmod/status_image/last_build.png)](https://copr.fedorainfracloud.org/coprs/xabi08/MSI-EC/package/msi-ec-kmod/)

Please note that if you are on Fedora Workstation or Fedora Workstation KDE, DKMS remains the recommended way to proceed over the COPR option.
You may find more information about installing from COPR here : [COPR Repo](https://copr.fedorainfracloud.org/coprs/xabi08/MSI-EC/)

You can share your feedback/issues with the COPR packages here: https://github.com/BeardOverflow/msi-ec/discussions/657

### Debian / Alpine / Slackware

Use the [distribution package repository](https://broadcasts.cloudsmith.com/msi-ec/msi-ec)
for releases packaged for your distribution. Prefer the package manager over a
second source install. Each package release has a distinct DKMS version and a
separate source snapshot. To roll back a packaged release, use the DKMS version
reported by `dkms status msi_ec`.

Some older packages run a broad DKMS uninstall hook during upgrade. If your
installed package uses that hook, back up its driver source and plan a one-time
migration with a known-good boot kernel; the new package cannot change a hook
that is already installed. Alpine and Slackware packages are experimental.

You can share your experience with these packages here:
 - Debian:  https://github.com/BeardOverflow/msi-ec/discussions/664
 - Alpine: https://github.com/BeardOverflow/msi-ec/discussions/665
 - Slackware: https://github.com/BeardOverflow/msi-ec/discussions/666

## Current Support in the Kernel

Features already merged in kernel 6.4 and up:
- Battery thresholds

Still not merged:
- Enable/Disable webcam
- Switch Function key and Windows Key positions
- Battery mode (min, medium, max)
- Enable/Disable Cooler boost
- Power shift modes (eco, confort, sport, turbo)
- Enable/Disable Super battery
- Fan modes (auto, silent, basic, advanced)
- Cpu/Gpu Temperatures
- Cpu/Gpu Fan speeds


## Usage

This driver exports a few files in its own platform device, msi-ec, and is available to userspace under:

- `/sys/devices/platform/msi-ec/webcam`
  - Description: This entry allows enabling the integrated webcam (as if it was done by a keyboard button).
  - Access: Read, Write
  - Valid values:
    - on: integrated webcam is enabled
    - off: integrated webcam is disabled

- `/sys/devices/platform/msi-ec/webcam_block`
  - Description: This entry allows blocking the integrated webcam. Being blocked by this entry, webcam can't be enabled by a keyboard button or by writing into the webcam file.
  - Access: Read, Write
  - Valid values:
    - on: integrated webcam is blocked
    - off: integrated webcam is not blocked

- `/sys/devices/platform/msi-ec/fn_key`
  - Description: This entry allows switching the position between the function key and the windows key.
  - Access: Read, Write
  - Valid values:
    - left: function key goes to the left, windows key goes to the right
    - right: function key goes to the right, windows key goes to the left

- `/sys/devices/platform/msi-ec/win_key`
  - Description: This entry allows changing the position for the function key.
  - Access: Read, Write
  - Valid values:
    - left: windows key goes to the left, function key goes to the right
    - right: windows key goes to the right, function key goes to the left

- `/sys/devices/platform/msi-ec/cooler_boost`
  - Description: This entry allows enabling the cooler boost function. It provides powerful cooling capability by boosting the airflow.
  - Access: Read, Write
  - Valid values:
    - on: cooler boost function is enabled
    - off: cooler boost function is disabled

- `/sys/devices/platform/msi-ec/available_shift_modes`
  - Description: This entry reports all supported shift modes.
  - Access: Read
  - Valid values: Newline separated list of strings.

- `/sys/devices/platform/msi-ec/shift_mode`
  - Description: This entry allows switching the shift mode. It provides a set of profiles for gaining CPU & GPU overclock/underclock.
  - Access: Read, Write
  - Valid values:
    - unspecified (read-only)
    - Values reported by `/sys/devices/platform/msi-ec/available_shift_modes`. Some of the possible values:
      - eco: low clock frequency and voltage for the CPU & GPU, aka power saving mode
      - comfort: dynamic clock frequency and voltage for the CPU & GPU, aka power balanced mode
      - sport: full clock frequency and voltage for the CPU & GPU, aka default desktop mode
      - turbo: over-voltage and over-clock for the CPU & GPU, aka overclocking mode

- `/sys/devices/platform/msi-ec/super_battery`
  - Description: This entry allows switching the super battery function.
  - Access: Read, Write
  - Valid values:
    - on: super battery function is enabled
    - off: super battery function is disabled

- `/sys/devices/platform/msi-ec/available_fan_modes`
  - Description: This entry reports all supported fan modes.
  - Access: Read
  - Valid values: Newline separated list of strings.

- `/sys/devices/platform/msi-ec/fan_mode`
  - Description: This entry allows switching the fan mode. It provides a set of profiles for adjusting the fan speed under specific criteria.
  - Access: Read, Write
  - Valid values:
    - Values reported by `/sys/devices/platform/msi-ec/available_fan_modes`. Some of the possible values:
      - auto: fan speed adjusts automatically
      - silent: fan is disabled
      - basic: fixed 1-level fan speed for CPU/GPU (percent)
      - advanced: fixed 6-levels fan speed for CPU/GPU (percent)

- `/sys/devices/platform/msi-ec/fw_version`
  - Description: Reports the actual EC firmware version, regardless of the `firmware` parameter. The first successful hardware read is cached until the module unloads.
  - Access: Read
  - Valid values: Represented as string

- `/sys/devices/platform/msi-ec/fw_release_date`
  - Description: Reports the EC firmware release date. The first successful read is cached until the module unloads.
  - Access: Read
  - Valid values: Represented as string

- `/sys/devices/platform/msi-ec/cpu/realtime_temperature`
  - Description: This entry reports the current cpu temperature.
  - Access: Read
  - Valid values: 0 - 100 (celsius scale)

- `/sys/devices/platform/msi-ec/cpu/realtime_fan_speed`
  - Description: This entry reports the current cpu fan speed.
  - Access: Read
  - Valid values: 0 - 100 or 0 - 150 (percent)

- `/sys/devices/platform/msi-ec/gpu/realtime_temperature`
  - Description: This entry reports the current gpu temperature.
  - Access: Read
  - Valid values: 0 - 100 (celsius scale)

- `/sys/devices/platform/msi-ec/gpu/realtime_fan_speed`
  - Description: This entry reports the current gpu fan speed.
  - Access: Read
  - Valid values: 0 - 100 or 0 - 150 (percent)

In addition to these platform device attributes the driver registers itself in the Linux power_supply subsystem (Documentation/ABI/testing/sysfs-class-power) and is available to userspace under:

- `/sys/class/power_supply/<supply_name>/charge_control_start_threshold`
  - Description: Represents a battery percentage level, below which charging will begin.
  - Access: Read, Write
  - Valid values: 0 - 100 (percent)
    - 50: when min battery mode is configured
    - 70: when medium battery mode is configured
    - 90: when max battery mode is configured

- `/sys/class/power_supply/<supply_name>/charge_control_end_threshold`
  - Description: Represents a battery percentage level, above which charging will stop.
  - Access: Read, Write
  - Valid values: 0 - 100 (percent)
    - 60: when min battery mode is configured
    - 80: when medium battery mode is configured
    - 100: when max battery mode is configured

Led subsystem allows us to control the leds on the laptop including the keyboard backlight

- `/sys/class/leds/platform::<led_name>/brightness`
  - Description: sets the current state of the led.
  - Access: Read, Write
  - Valid values: 0 - 1
    - 0: Led off
    - 1: Led on

- `/sys/class/leds/msiacpi::kbd_backlight/brightness`
  - Description: sets the current state of keyboard backlight.
  - Access: Read, Write
  - Valid values: 0 - 3
    - 0: Off
    - 1: On
    - 2: Half
    - 3: Full

### Debug mode

You can use module *parameters* to get direct read-write access to the EC or force-load a configuration
for a specific firmware.

**Be very careful, since writing into the unknown addresses of the EC memory may be dangerous!**
If you did something wrong, please, reset the EC using the reset button on the bottom of your laptop.

#### `debug`, bool

Set this parameter to `true` to enable debug attributes, located at `/sys/devices/platform/msi-ec/debug/`,
even if your EC is not supported yet.
Normal attributes will still be accessible if your firmware is supported.

You can use `make load-debug` command to load the module in the debug mode after building it from source.

| name       | permissions | description                                                                                                                                                                    |
|------------|-------------|--------------------------------------------------------------------------------------------------------------------------------------------------------------------------------|
| fw_version | RO          | reads the current EC firmware version directly from the EC, bypassing the cache |
| ec_dump    | RO          | returns an EC memory dump in the form of a table                                                                                                                               |
| ec_get     | RW          | receives an EC memory address in the hexadecimal format on write; returns a value stored in the EC memory at this address on read                                              |
| ec_set     | WO          | receives an address-value pair in the following format: `aa=vv`, where `aa` and `vv` are address and value in the hexadecimal format; then writes the value into the EC memory |

#### `firmware`, string

Set this parameter to a supported EC firmware version to use its configuration and test if it is compatible with your EC.
**Please verify that the attributes return the correct data before attempting to write into them!**
