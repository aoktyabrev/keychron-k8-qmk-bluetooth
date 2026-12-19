# Changelog

## v1.0.0-beta.2 — prepared locally, publication pending

- Stage A: debug-disabled production while retaining separate intentional diagnostics;
  owner acceptance 7/7.
- Stage B: explicit transport-fault results, bounded release recovery and fresh HID
  admission after DISCONNECTED, with startup/slot/OS safety barriers; owner acceptance 6/6.
- Stage C: shared production wrapper, one pinned read-only CI job and owner-facing guides.
  CI syntax is checked locally; remote workflow success is not claimed.
- Intended release BIN remains original accepted Stage B, SHA256
  `9416159cf31a4bca478083ed32ee15c2fbe6699b9a087ce8475c24355fcea454`.
- Stage D: original accepted BIN, corresponding source, notices and checksums
  packaged locally; no release rebuild or new hardware qualification.
- No firmware-source, runtime or production-compiler-option changes in Stages C/D;
  generated version metadata can differ in validation builds.

## v1.0.0-beta.1 — published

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
