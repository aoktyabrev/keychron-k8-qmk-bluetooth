# Keychron K8 QMK Bluetooth

Give the **original Keychron K8 RGB** QMK controls, native Bluetooth, OpenRGB
per-key lighting and **four onboard RGB profiles** that work without OpenRGB.
Use the keyboard over USB or Bluetooth, including RGB on battery power.

**[Firmware package — v1.0.0-beta.2](https://github.com/aoktyabrev/keychron-k8-qmk-bluetooth/releases/tag/v1.0.0-beta.2)**

The beta.2 package is prepared locally; publication and remote CI are pending.
The link above becomes available after publication. The existing
[beta.1 release](https://github.com/aoktyabrev/keychron-k8-qmk-bluetooth/releases/tag/v1.0.0-beta.1)
remains unchanged. Beta.2 removes production Bluetooth diagnostics and improves
recovery, with owner acceptance Stage A 7/7 and Stage B 6/6.
See [release notes](RELEASE_NOTES.md).

## Supported hardware

Tested on **one original Keychron K8 J3 RGB Hot-Swap ANSI**:

- MCU: Sonix SN32F248BF; Bluetooth: Cypress CYW20730A2KFBG.
- PCB: `RGB_FTCB_SFGKB Ver2.0_20200701`.
- Rear marking: `SFKKBT5003-K8-RGBFTCB`; 87 RGB LEDs, 6×17 key matrix.

**Do not use this image for K8 Pro, K8 Max, K8 V2, ISO, Optical or an unverified
PCB/MCU revision.** The product name alone does not identify compatible hardware.

## Quick Start

1. **Check your board and recovery path.** Match the hardware above and read
   [installation](docs/INSTALLATION.md) and [stock recovery](docs/RECOVERY.md).
   Back up personal colour schemes externally; updating can erase profiles.
2. **Download, verify and install manually.** Choose the firmware package under
   the release page's **Assets**, extract it and run `py -3 .\verify_package.py`.
   Follow the installation guide using its verified BIN and your board's
   hardware bootloader procedure.
3. **Choose Cable or Bluetooth.** In Bluetooth, hold Fn+1, Fn+2 or Fn+3 for about
   three seconds to pair. For OpenRGB, use Cable mode and follow the
   [OpenRGB setup](docs/OPENRGB.md). Save colours to an onboard profile if desired.

GitHub's automatic **Source code (zip/tar.gz)** downloads are source snapshots,
not installable firmware packages, and do not expand submodules. A separately
provided corresponding-source archive is also for building, not flashing.
Never select a source archive as the firmware image.

## Features

- QMK USB keyboard and native Cypress Bluetooth with three host slots.
- Individual colours for all 87 LEDs, RGB effects and hardware brightness controls.
- OpenRGB Direct mode with universal brightness that preserves individual colours.
- Four persistent profiles storing colours and RGB/sleep settings.
- Windows/Android and Mac/iOS switch handling with factory-style Fn controls.
- Selected-channel Bluetooth indicators and battery status classes.
- RGB inactivity blanking and keypress wake; this is not MCU deep sleep.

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

See the [complete keyboard shortcuts](docs/KEYMAP.md), including the function
row, OS-specific controls, effect lock and idle-blanking toggle.

## RGB profiles

Apply colours through OpenRGB or the included Office, Code Pro and Night Focus
[scheme loader](docs/OPENRGB.md). Save explicitly in Cable with Fn+Shift+4–7.
Profiles restore without OpenRGB after power removal. They also load over
Bluetooth on battery; a Bluetooth profile choice is temporary.

The loader changes RAM colours and verifies all 87 values. It never saves to
Flash automatically. Suggested slots are Developer, Office, Code Pro and Night
Focus; the names are conventions, not embedded palettes. See
[persistent profiles](docs/RGB_PROFILES.md).

## Guides and limitations

- [Install](docs/INSTALLATION.md) · [Recover stock firmware](docs/RECOVERY.md)
- [Bluetooth](docs/BLUETOOTH.md) · [OpenRGB](docs/OPENRGB.md) · [Profiles](docs/RGB_PROFILES.md)
- [Known limitations](docs/KNOWN_LIMITATIONS.md) · [Testing scope](docs/TESTING.md)

Saving requires Cable/USB. Full updates may erase profiles. Battery percentage,
MCU deep sleep, Flash brownout/endurance and macOS-specific commands are not
qualified. Hardware coverage is one keyboard. The beta.2 production SRAM reserve
is 648 bytes beyond the reserved stacks. Read the full limitations before use.

Beta.2 production excludes Bluetooth Feature diagnostics. Its recovery policy
permits fresh HID after DISCONNECTED through local safety barriers; it does not
promise keyboard-driven host wake or delivery to an unavailable host.

## Build from source

Set up the pinned dependencies in [BUILD.md](docs/BUILD.md), activate the build
virtual environment, then run the same production command used by CI:

```bash
python util/build_k8_production.py
```

The wrapper builds one supported ANSI configuration with DEBUG disabled, checks
ELF/BIN security and memory layout, and writes fresh artifacts plus SHA256SUMS.
It never flashes or replaces the accepted release image. CI artifacts are fresh
software builds, not automatically hardware-qualified release payloads.

## Credits and licenses

Built on [QMK](https://github.com/qmk/qmk_firmware),
[SonixQMK](https://github.com/SonixQMK/qmk_firmware), ChibiOS and inherited OpenRGB
support. Existing original-K8 Bluetooth projects, including
[goyamamoto/KeychronK8-QMK](https://github.com/goyamamoto/KeychronK8-QMK), are
credited in [acknowledgments](docs/ATTRIBUTION.md). This project does not claim to
be the first K8 Bluetooth firmware or globally unique.

Original copyright notices and licenses remain authoritative. See
[license scope and corresponding source](docs/LICENSING.md),
[license notices](LICENSES/README.md), [upstream provenance](UPSTREAM_PROVENANCE.md)
and the [roadmap](docs/K8_ROADMAP.md).
