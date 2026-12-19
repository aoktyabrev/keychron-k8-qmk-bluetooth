# Keychron K8 v1.0.0-beta.2

QMK, native Bluetooth, OpenRGB per-key lighting and four persistent RGB profiles
for the **original Keychron K8 J3 RGB Hot-Swap ANSI, SN32F248BF**. This package
uses the original hardware-accepted Stage B firmware, without rebuilding it.
Publication is pending owner approval; remote GitHub Actions is pending.

## Changes since beta.1

- Removed the sensitive Bluetooth diagnostic USB Feature interface from
  production. OpenRGB RAW HID remains available. Intentional diagnostic builds
  remain separate; production no longer retains those diagnostic HID reports.
- Improved recovery after local TX errors and timeouts. Transport results are
  independent of radio observations and resettable/wrapping diagnostic counters.
- Fresh HID transmission after DISCONNECTED is allowed through the local safety
  barriers, rather than requiring a new CONNECTED event for every recovery.
- Retained startup, slot-switching, physical-key release and critical slot/OS
  command barriers. Neutral-report recovery is finite and does not repeatedly
  refill the queue during a persistent fault. No speculative wake command or
  automatic pairing/control replay was added.
- Increased free application Flash from 1608 to 3736 bytes and SRAM reserve from
  240 to 648 bytes compared with beta.1. MSP/PSP remain 1024/2048 bytes.
- Added one production command, `python util/build_k8_production.py`, with pinned
  dependency/toolchain checks, security/layout validation and SHA256 output.
- Added a minimal read-only GitHub Actions workflow using the same wrapper and
  existing host tests. Local workflow validation passed; no remote success is claimed.
- Improved installation, recovery, controls, profile and build documentation.

## Accepted firmware and evidence

Firmware: `firmware/keychron-k8-v1.0.0-beta.2.bin`, 65,536 bytes.

SHA256: `9416159cf31a4bca478083ed32ee15c2fbe6699b9a087ce8475c24355fcea454`.

Firmware source commit: `3ea63b66b988c6e1b26ce8abb9f9f8b63d34cfe8`.
The final release source/documentation commit is recorded in `BUILD_INFO.json`.

- Stage A owner hardware acceptance: **7/7 PASS**.
- Stage B owner hardware acceptance: **6/6 PASS**, including reconnect and host
  sleep/resume followed by typing on the tested setup, slot/modifier handling
  and Cable/Bluetooth transitions. These are owner-reported functional results,
  not RF timing, first-key-delivery or electrical measurements.
- Stage C local build/tooling, host regressions and workflow validation: **PASS**.
- Stage D checks package/source completeness, provenance, licenses and hashes.
  No new hardware qualification or firmware rebuild is performed in this stage.

The accepted embedded QMK version is `v1.0.0-beta.1-2-g3ea63b`; it is not a beta.1
payload. The Stage C verification build identifies `v1.0.0-beta.1-5-g1929d0` and
has SHA256 `c2bb124282dfad695232f6ace62a4bf61eef187a04451a8a5869bf02ec105300`.
Exactly **seven bytes differ**, all in that generated version string. Code/data
and normalized compiler flags matched. The verification build is not distributed
as this firmware. **Byte-identical reproducibility is not claimed.**

## Install and recover

Download the release ZIP under Assets, not GitHub's automatic Source code ZIP.
Extract it and run `py -3 .\verify_package.py` before installation. Read
[installation](docs/INSTALLATION.md), [recovery](docs/RECOVERY.md) and
[keyboard shortcuts](docs/KEYMAP.md). The separate corresponding-source archive
is for building; it is not a flash image. No automatic flashing is provided.

Back up personal colour schemes externally. A full update can erase profiles;
there is no qualified profile-preserving updater. The original beta.1 release
remains available for rollback. A beta.1 rollback also restores its older,
debug-enabled configuration; it should not be mistaken for beta.2 production.

## Limitations

Only one specific original K8 RGB ANSI PCB has been tested. K8 Pro, Max, V2,
ISO, Optical and other revisions are not qualified. Saving profiles requires
Cable/USB; selection on Bluetooth is temporary. Flash brownout/endurance are
unqualified. One historical post-update save refusal remains unexplained and
was not reproduced after reflashing. MCU deep sleep and an exact battery
percentage are not implemented/validated. macOS-specific commands were not
tested on their target OS.

UNKNOWN and the unresolved failure-like event `B6 51 79` remain conservative
admission barriers. Failed critical slot/OS commands require a corresponding
successful explicit command or normal route startup. Local completion is not a
wire-level ACK; delivery to an unavailable host, every host's keyboard-driven
wake and all possible transport faults are not guaranteed. See
[known limitations](docs/KNOWN_LIMITATIONS.md) and [testing scope](docs/TESTING.md).

The package includes the existing RGB scheme loader and unmodified Windows
HIDAPI wheels with notices. No factory Keychron image, diagnostic firmware,
debug ELF, private log or internal development instructions are included.
Existing K8 projects and upstream code are credited in
[acknowledgments](docs/ATTRIBUTION.md) and [license scope](docs/LICENSING.md).
No first-implementation or global-uniqueness claim is made.
