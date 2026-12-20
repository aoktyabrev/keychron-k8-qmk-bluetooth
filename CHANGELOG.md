# Changelog

## v1.0.0-beta.3 — pre-release, owner hardware check pending

Firmware:

- **USB sleep and wake.** When a USB host suspends the keyboard (Cable mode),
  the lighting turns off and returns on resume. A key press wakes the host if
  the host enabled remote wakeup; wake attempts are at least 500 ms apart.
  Previously the lighting stayed on and the keyboard could not wake the host.
- **Bluetooth slot/OS command recovery.** A slot-select or Windows/Mac command
  that fails, or that a release batch discards, is re-sent automatically up to
  three times, 250 ms apart. Typing stays blocked while it is pending, as before.
  After the third failure an explicit slot key or the OS switch recovers.
- **Profile-area reset.** Holding Fn+Shift+Esc for 3 s and releasing all keys,
  in Cable mode, invalidates every stored profile and the active-slot record
  (program-only writes with read-back; pages that are already blank are skipped).
  This also recovers an area that no longer mounts. Green confirms, red refuses.
- **Tolerant profile mount.** Records with equal generations are ordered by
  position instead of failing the mount. Metadata that names a slot without a
  record no longer hides its generation, so the next selection is always newer.
- SPI faults raised by the foreground task now run inside the critical section.
- The stored RGB mode range is tied to `RGB_MATRIX_EFFECT_MAX` at compile time.
- Bootmagic is disabled in the custom keymap (it was never configured for the K8).

Engineering:

- Experimental build stages (C1/C3 query, RGB TX load, read-only Flash probe,
  Flash qualification image, alternate linker scripts) are removed. The custom
  keymap's `rules.mk` now defines the production configuration by itself:
  `make keychron/k8/rgb/ansi:custom`. Diagnostics: add `K8_BLUETOOTH_DEBUG=yes`.
- Bluetooth metrics, RX capture and the Feature report exist only in the
  diagnostic build. Dead factory battery-overlay code, unused keymap layers and
  the dip-switch stub are removed; Fn detection and little-endian helpers have
  one definition each.
- `tests/k8/run_tests.py` runs every host test (24 groups) under ASan/UBSan,
  including OpenRGB packet validation and the real RGB driver together with SPI.
  CI runs it and builds and validates both the production and diagnostic images;
  the build wrapper fails on compiler warnings.
- Production Flash headroom grew from 3736 to 4556 bytes; spare SRAM grew from
  648 to 768 bytes. Stack reservations remain MSP 1024 / PSP 2048 bytes.

## v1.0.0-beta.2 — published 2026-12-19, hardware accepted

- Debug-disabled production; owner acceptance 7/7 (Stage A).
- Explicit transport-fault results, bounded release recovery and fresh HID
  admission after DISCONNECTED with startup/slot/OS barriers; owner acceptance 6/6 (Stage B).
- Shared production build wrapper and pinned CI; CI run 50510137048 passed.
- BIN SHA256 `9416159cf31a4bca478083ed32ee15c2fbe6699b9a087ce8475c24355fcea454`.

## v1.0.0-beta.1 — published

- Public source, dependency provenance, documentation and corresponding source.
- Owner-approved GPL-2.0-or-later scope with SPDX sidecars.
- Firmware payload is the unchanged hardware-accepted v0.7.1-alpha image.

## v0.7.1-alpha — owner accepted

- Selected-channel Bluetooth overlay without unrelated LED flashes.
- Fn+F5/F6 keyboard brightness and verified Windows Fn-row assignments.
- Office, Code Pro and Night Focus host-side schemes.
- 12/12 functional checks; four saved profiles restored after full power removal.

## Earlier accepted functionality

- v0.7: four program-only sealed copy-on-write RGB profiles, Cable-only saves.
- v0.6: Bluetooth/battery overlays and RGB idle blanking/wake.
- v0.5: factory controls and OS switch integration.
- v0.4: Bluetooth and RGB together, including battery operation.
- Legacy corrections: RAW HID validation, receive endpoint selection, SN32 USB
  lifecycle ordering/interrupt masking and RGB NO_LED bounds handling.
