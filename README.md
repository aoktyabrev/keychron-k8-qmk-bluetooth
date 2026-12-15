# Keychron K8 QMK Bluetooth

Custom QMK firmware for the original Keychron K8 RGB, combining native Bluetooth
connectivity, OpenRGB per-key lighting control, and four onboard persistent RGB profiles.

## Features

- USB keyboard and native Cypress Bluetooth with three host slots.
- 87 individually controlled RGB LEDs, effects, universal brightness and OpenRGB Direct.
- Four onboard profiles containing individual colours and RGB/sleep settings.
- Mac/Windows switch, factory-style Fn controls, channel and battery-status indicators.
- RGB inactivity blanking and keypress wake; this is not MCU deep sleep.

## Supported hardware

Owner-tested on **one original Keychron K8 J3 RGB Hot-Swap ANSI** with SN32F248BF,
PCB `RGB_FTCB_SFGKB Ver2.0_20200701`, rear marking `SFKKBT5003-K8-RGBFTCB`,
87 LEDs, 6×17 matrix and Cypress CYW20730A2KFBG. K8 Pro, Max, V2, ISO,
Optical and other PCB revisions are not supported by this release claim.

## Release scope

v1.0.0-beta.1 packages the **unchanged, owner-accepted v0.7.1-alpha binary**.
No release rebuild or new hardware qualification was performed. Its embedded
version may still identify the earlier development build.

BIN SHA256: `28db0a59be77b94a1163c0f3355d81e37f3be5d8603518ac19bfe12efbb511d0`.
Read the [limitations](docs/KNOWN_LIMITATIONS.md) before installing. A full
update may erase profiles. Persistent saving requires Cable/USB; Bluetooth
profile selection is temporary. macOS-specific actions were not tested on macOS.

## Documentation

- [Installation](docs/INSTALLATION.md) and [stock recovery](docs/RECOVERY.md)
- [Keyboard shortcuts](docs/KEYMAP.md), [Bluetooth](docs/BLUETOOTH.md)
- [OpenRGB and included schemes](docs/OPENRGB.md), [persistent profiles](docs/RGB_PROFILES.md)
- [Build and source provenance](docs/BUILD.md), [architecture](docs/ARCHITECTURE.md)
- [Testing scope](docs/TESTING.md), [limitations](docs/KNOWN_LIMITATIONS.md)
- [Related projects and acknowledgments](docs/ATTRIBUTION.md)
- [License scope](docs/LICENSING.md), [changelog](CHANGELOG.md), [roadmap](docs/K8_ROADMAP.md)

The project builds on QMK, SonixQMK, ChibiOS and inherited OpenRGB support.
Existing original-K8 Bluetooth implementations are acknowledged; this project
does not claim priority or worldwide uniqueness. The public Git line is a
reviewed source lineage with explicit [upstream provenance](UPSTREAM_PROVENANCE.md).
