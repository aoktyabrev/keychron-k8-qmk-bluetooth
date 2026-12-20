# Keychron K8 QMK Bluetooth

QMK firmware for the **original Keychron K8 RGB** (SN32F248BF) with native
Bluetooth, OpenRGB per-key lighting and **four onboard RGB profiles** that work
without OpenRGB. Use the keyboard over USB or Bluetooth, including RGB on battery.

| Release | Status | Firmware SHA256 |
|---|---|---|
| [v1.0.0-beta.3](https://github.com/aoktyabrev/keychron-k8-qmk-bluetooth/releases/tag/v1.0.0-beta.3) | Hardware accepted 5/5; current | `9c27d76e0c05bb03b7d75bffa07752202c9470dc7563d5809756e13842ecc163` |
| [v1.0.0-beta.2](https://github.com/aoktyabrev/keychron-k8-qmk-bluetooth/releases/tag/v1.0.0-beta.2) | Hardware accepted; previous line, rollback target | `9416159cf31a4bca478083ed32ee15c2fbe6699b9a087ce8475c24355fcea454` |

Beta.3 adds USB sleep/wake, automatic recovery of a failed Bluetooth slot/OS
command, a profile-area reset chord and more tolerant profile mounting. See the
[release notes](RELEASE_NOTES.md) and the current [project status](docs/PROJECT_STATUS.md).

## Supported hardware

Tested on **one original Keychron K8 J3 RGB Hot-Swap ANSI**:

- MCU: Sonix SN32F248BF; Bluetooth: Cypress CYW20730A2KFBG.
- PCB: `RGB_FTCB_SFGKB Ver2.0_20200701`.
- Rear marking: `SFKKBT5003-K8-RGBFTCB`; 87 RGB LEDs, 6×17 key matrix.

**Do not use this image for K8 Pro, K8 Max, K8 V2, ISO, Optical or an unverified
PCB/MCU revision.** The product name alone does not identify compatible hardware.

## Quick start

1. **Check your board and recovery path.** Match the hardware above and read
   [installation](docs/INSTALLATION.md) and [recovery](docs/RECOVERY.md).
   Back up personal colour schemes externally; a full update can erase profiles.
2. **Download, verify and install manually.** Download the firmware package
   from the release page's **Assets**, extract it and run `py -3 .\verify_package.py`.
   Install its BIN through your board's hardware bootloader as described in the
   installation guide.
3. **Choose Cable or Bluetooth.** In Bluetooth, hold Fn+1, Fn+2 or Fn+3 for about
   three seconds to pair. For OpenRGB, use Cable mode and follow the
   [OpenRGB setup](docs/OPENRGB.md). Save colours to an onboard profile if desired.

GitHub's automatic **Source code (zip/tar.gz)** downloads are source snapshots,
not firmware packages, and do not include submodules. The separate
corresponding-source archive is for building. Never flash a source archive.

## Features

- QMK USB keyboard and native Cypress Bluetooth with three host slots.
- Individual colours for all 87 LEDs, RGB effects and brightness controls.
- OpenRGB Direct mode with universal brightness that preserves individual colours.
- Four persistent profiles storing colours and RGB/sleep settings.
- Windows/Android and Mac/iOS switch with factory-style Fn controls.
- Bluetooth channel and battery status indicators.
- RGB idle blanking with keypress wake (not MCU deep sleep).
- USB host sleep turns the lighting off; a key press wakes a host that allows it.

## Desktop utility

[K8 Lighting](https://github.com/aoktyabrev/k8-lighting) is a Windows tray
utility for this firmware (v1.0.0-beta.3 or later, USB cable, Windows 10/11
x64). It keeps lighting profiles on the computer, shows the active input
language (EN, RU, UA) on the keyboard, switches profiles per program and
lights shortcut keys while Ctrl, Alt or Win is held. It works only with
this firmware, not with the stock Keychron firmware.

## Everyday shortcuts

| Action | Control |
|---|---|
| Select Bluetooth host | Fn+1 / Fn+2 / Fn+3 |
| Pair a host | Hold its Fn+1/2/3 for about 3 seconds |
| Battery status class | Fn+B in Bluetooth |
| RGB brightness | Fn+Up/Down; Windows Fn+F6/F5 also works in Direct mode |
| Next RGB effect / RGB on-off | Light key / Fn+light key, on release |
| RGB speed | Fn+Minus/Equal |
| Load onboard profile 1–4 | Fn+4 / Fn+5 / Fn+6 / Fn+7 |
| Save onboard profile 1–4 | Fn+Shift+4 / 5 / 6 / 7, then release **all** keys; Cable only |
| Erase all onboard profiles | Hold Fn+Shift+Esc for 3 seconds, then release all keys; Cable only |

See the [complete keyboard shortcuts](docs/KEYMAP.md), including the function
row, OS-specific controls, effect lock and idle-blanking toggle.

## RGB profiles

Apply colours through OpenRGB or the included Office, Code Pro and Night Focus
[scheme loader](docs/OPENRGB.md), then save explicitly in Cable with
Fn+Shift+4–7. Profiles restore without OpenRGB after power removal and load over
Bluetooth on battery; a Bluetooth profile choice is temporary. OpenRGB's own
"save to device" does not persist anything on this keyboard. See
[persistent profiles](docs/RGB_PROFILES.md).

## Guides and limitations

- [Install](docs/INSTALLATION.md) · [Recover](docs/RECOVERY.md) · [Keyboard shortcuts](docs/KEYMAP.md)
- [Bluetooth](docs/BLUETOOTH.md) · [OpenRGB](docs/OPENRGB.md) · [Profiles](docs/RGB_PROFILES.md)
- [Known limitations](docs/KNOWN_LIMITATIONS.md) · [Testing](docs/TESTING.md) · [Architecture](docs/ARCHITECTURE.md)

Saving requires Cable/USB, and a full update may erase profiles. Battery
percentage, MCU deep sleep, Flash brown-out/endurance and macOS-specific commands
are not qualified. Reports are 6-key rollover. Hardware coverage is one keyboard.
Read the full [limitations](docs/KNOWN_LIMITATIONS.md) before use.

## Build from source

Set up the pinned toolchain and libraries in [BUILD.md](docs/BUILD.md), activate
the build virtual environment, then:

```bash
python tests/k8/run_tests.py          # host tests, ASan/UBSan, no hardware
python util/build_k8_production.py    # production BIN + validation + SHA256SUMS
```

The wrapper never flashes the keyboard. A fresh build is a software artifact; it
is not hardware-accepted until tested on the keyboard.

## Credits and licenses

Built on [QMK](https://github.com/qmk/qmk_firmware),
[SonixQMK](https://github.com/SonixQMK/qmk_firmware), ChibiOS and inherited OpenRGB
support. Other original-K8 Bluetooth projects, including
[goyamamoto/KeychronK8-QMK](https://github.com/goyamamoto/KeychronK8-QMK), are
credited in [acknowledgments](docs/ATTRIBUTION.md). This project does not claim to
be the first K8 Bluetooth firmware.

Original copyright notices and licenses remain authoritative. See
[license scope and corresponding source](docs/LICENSING.md),
[license notices](LICENSES/README.md), [upstream provenance](UPSTREAM_PROVENANCE.md)
and the [roadmap](docs/K8_ROADMAP.md).
