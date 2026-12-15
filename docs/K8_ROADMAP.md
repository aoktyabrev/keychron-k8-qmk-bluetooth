# Keychron K8 roadmap

## Current goal: release the accepted firmware

Prepare v1.0.0-beta.1 from the original owner-accepted v0.7.1-alpha BIN without
rebuilding or changing behavior. The focus is the working combination of QMK,
native Bluetooth, OpenRGB and four persistent per-key RGB profiles, not a claim
of first implementation or worldwide uniqueness.

No new functionality or repeated long hardware qualification is required for
this release. [Known limitations](KNOWN_LIMITATIONS.md) remain explicit.

Before publication:

1. Resolve the public-history/content policy without changing existing tags or
   rewriting local/upstream history. Removing a file only from the tip does not
   remove its historical objects.
2. Make the exact required local ChibiOS-Contrib changes available in reviewed
   public source, and verify source transport/recursive checkout as applicable.
3. Complete the per-component license scope and corresponding-source package.
4. Filter release assets: original BIN, checksums, reviewed host tools, English
   user documentation and corresponding source. Keep private logs, development
   instructions, proprietary images/disassembly and original debug ELF private.
5. Record exact source/binary provenance. A beta release label will not change
   the image's embedded version or establish byte-identical reproducibility.
6. Publish only after separate authorization; no push, release or visibility
   change is part of preparation.

## Future functional work, outside this release

Every future implementation starts with a search for existing code, then a
comparison, then a justified choice between reuse, adaptation and new code.
Each proposal must include license, hardware, memory and timing implications.

- **VIA:** compare the existing original-K8 implementation and endpoint/RAM cost.
- **MCU deep sleep:** review existing K8 sleep/wake code against this PCB,
  Cypress behavior and accepted SPI/power constraints; do not equate RGB
  blanking with MCU sleep or claim measured savings without measurements.
- **Modern OpenRGB Community Module:** evaluate migration while retaining
  packet validation, individual colours and profile behavior.
- **Current upstream migration:** compare the existing K8 fork and current
  SonixQMK/Contrib before considering a new port. Do not transplant unrelated
  retry, GPIO or Flash policies into the accepted firmware.
- **Protocol/HID review when functionally needed:** resolve `B6 51 79` meaning
  and compare existing sixth-key work against the original K8 evidence. No
  production fix is implied solely by another driver's labels.

## Upstream contribution policy

Do not propose duplicate PRs for the already-merged RAW RX check or the existing
Direct brightness option. Do not present NO_LED handling or native K8 Bluetooth
as first implementations. Coordinate overlapping RGB and nested-unlock work
with existing PRs rather than opening redundant alternatives.

Potential future contributions are the unaddressed parts of packet validation,
focused legacy event-ordering evidence/tests, or a maintainers-approved
board-specific integration/profile-store abstraction. First compare each
candidate against the current target and existing PRs. No PR is created now.

FIX3A remains HOLD; FIX3B.2/FIX3C stay backlog without separate experimental
images unless needed for a concrete functional goal. Existing safety limits,
240-byte SRAM reserve and stack reservations remain unchanged.
