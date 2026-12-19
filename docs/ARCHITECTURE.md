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

Beta.2 production excludes the optional Bluetooth Feature interface and retained
diagnostic keyboard reports while preserving runtime metrics and stack probes.
The adapter consumes explicit per-step TX results, keeps radio observations
separate, and uses bounded neutral batches plus keys-up/startup/slot/OS barriers.
The original asynchronous SPI transport and qualified profile-write path remain.
See [Stage B](BETA2_STAGE_B.md) for recovery policy and evidence limits.

Private development tools, optional diagnostic candidates and original factory
machine code are not release payloads. Historical beta.1 included Feature
diagnostics; its source, BIN and provenance remain unchanged.

See [BUILD.md](BUILD.md) for addresses and limits, [PROVENANCE.json](PROVENANCE.json)
for the historical dependency mapping and [ATTRIBUTION.md](ATTRIBUTION.md) for
inherited code and related implementations.
