# Architecture

The legacy SonixQMK base supplies matrix scanning, SN32 PWM RGB, USB and
OpenRGB. The K8 module uses the original Cypress module as SPI master with
SN32 SPI slave transport, bounded queues, handshake, parser and HID routing.
Factory controls and deferred release handling sit in the custom keymap.

OpenRGB RAW HID validates packets before changing the unscaled 87-colour
Direct buffer. Universal brightness scales output; runtime status/profile
overlays do not edit user colours. Profile/session code snapshots settings and
uses PG-only sealed COW storage. The QMK EEPROM interface is RAM-backed;
the dedicated store is separate and guarded by the profile linker script.

The accepted image includes read-only Bluetooth Feature diagnostics. Private
development tools, alternate diagnostic candidates and original factory machine
code are excluded. Public sources preserve the runtime bytes used by the
accepted build, including its existing compile-time options.

See BUILD.md for memory addresses and limits, PROVENANCE.json for dependency
mapping, and ATTRIBUTION.md for inherited code and prior related implementations.
