# Changelog

## v1.0.0-beta.1 — publication candidate

- Public source, dependency provenance, documentation and source distribution.
- Explicit owner-approved GPL-2.0-or-later scope and SPDX sidecars; inherited licenses and production source bytes retained.
- Firmware payload is the unchanged hardware-accepted v0.7.1-alpha image.
- No functional changes, rebuild or new hardware tests in release preparation.

## v0.7.1-alpha — owner accepted

- Selected-channel Bluetooth overlay, without unrelated LED flashes.
- Fn+F5/F6 keyboard brightness and verified Windows Fn-row assignments.
- Host-only Office, Code Pro and Night Focus schemes.
- Owner reported 12/12 functional checks and four saved profiles restored after
  full power removal. One earlier save refusal did not reproduce after reflashing;
  its cause remains unknown and no causal correction is claimed.

## Earlier accepted functionality

- v0.7: four PG-only sealed COW RGB profiles and explicit Cable-only saves.
- v0.6: Bluetooth/battery overlays and RGB idle blanking/wake.
- v0.5: factory controls and OS switch integration.
- v0.4: Bluetooth and RGB together, including battery operation.
- Legacy corrections: RAW HID validation, receive endpoint selection, SN32 USB
  lifecycle ordering/interrupt masking and RGB NO_LED bounds handling.
