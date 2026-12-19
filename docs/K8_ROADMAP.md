# Keychron K8 roadmap

## Current state: beta.2 prepared locally

Beta.1 is published. The firmware and Contrib repositories are available with
retained upstream attribution and pinned dependency revisions.

The beta.2 source line contains:

- **Stage A — owner accepted 7/7:** debug-disabled production, preserving a
  separate optional diagnostic configuration.
- **Stage B — owner accepted 6/6:** local TX recovery independent of radio
  notifications/counter resets, safe fresh HID after DISCONNECTED, bounded
  neutral batches and preserved startup/slot/OS barriers.
- **Stage C — build/documentation:** one production wrapper, one pinned CI job,
  release validation and owner-facing guides. CI syntax is validated locally;
  remote execution is not claimed before a real workflow run.

The intended beta.2 payload is the original accepted Stage B BIN, SHA256
`9416159cf31a4bca478083ed32ee15c2fbe6699b9a087ce8475c24355fcea454`.
Build tooling and documentation do not replace that file. Production has 648
bytes remaining SRAM and unchanged 1024/2048-byte stack reservations.

**Stage D — local release preparation:** the accepted payload, corresponding
source/dependencies, licenses, manifests and release notes are packaged without
rebuilding firmware.

**Next, with explicit owner approval:** fast-forward publication of the prepared
branch, a real remote CI run, the proposed beta.2 tag and release assets. Tagging, push, publication and remote CI execution
are separate actions; none is implied by local package readiness. No new
functional work or repeated hardware qualification is requested here.

## Future functional work, outside beta.2

Every implementation starts with a search for existing code, then comparison,
then a justified choice between reuse, adaptation and new code. Include license,
hardware, memory and timing implications; prefer a compatible existing solution.

- **VIA:** compare existing original-K8 support and endpoint/RAM cost.
- **MCU deep sleep:** compare existing K8 sleep/wake with this PCB and accepted
  SPI constraints. RGB blanking is not MCU sleep; no measured savings are claimed.
- **Modern OpenRGB Community Module:** evaluate migration while retaining
  validation, individual colours and profile behavior.
- **Current upstream migration:** compare the original-K8 fork and current
  SonixQMK/Contrib before a new port. Do not transplant unrelated GPIO, retry or
  Flash policies into accepted firmware.
- **Protocol/HID review when needed:** resolve event `B6 51 79` and compare
  existing sixth-key implementations against module evidence. External labels
  alone do not justify a production behavior change.

## Upstream contribution policy

Do not propose duplicate PRs for the already-existing RAW RX check or Direct
brightness option. Do not present NO_LED handling or K8 Bluetooth as first
implementations. Coordinate overlapping RGB/nested-unlock work with existing PRs.

Possible contributions are unaddressed packet validation, focused legacy USB
ordering evidence/tests, or a maintainers-approved board/profile-store abstraction.
First compare the current target and existing PRs. No PR is created at this stage.

FIX3A stays HOLD; FIX3B.2/FIX3C stay backlog unless a concrete functional goal
requires them. Flash brownout/endurance, host wake and other
[known limitations](KNOWN_LIMITATIONS.md) remain explicit.
