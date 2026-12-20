# Attribution and related implementations

This project integrates QMK, native Bluetooth, OpenRGB and four persistent
per-key RGB profiles for a specific original Keychron K8 RGB ANSI board.
It is not presented as the first Bluetooth firmware for the K8, and no claim of
worldwide uniqueness is made.

## Inherited code and dependencies

- [QMK](https://github.com/qmk/qmk_firmware) and
  [SonixQMK](https://github.com/SonixQMK/qmk_firmware) supply the firmware core,
  keyboard port, matrix/LED mappings and much of the USB and RGB implementation.
  The project base is SonixQMK `sn32_master_openrgb`, commit
  `e0d4f5084748806675f5a3bc323015390f3991d7`. Existing author and copyright
  notices must be retained.
- The inherited OpenRGB protocol implementation credits Kasper and other
  upstream contributors in its source. Direct Mode universal brightness was
  already implemented in the base; this project enables the existing option.
- [ChibiOS](https://github.com/qmk/ChibiOS) supplies the RTOS and HAL;
  [ChibiOS-Contrib](https://github.com/SonixQMK/ChibiOS-Contrib) supplies the SN32
  port. Local USB changes build on that code and retain its attribution.
- [mpaland/printf](https://github.com/mpaland/printf) is included through QMK's
  pinned printf submodule. Other inherited source/test components retain their
  individual licenses; inclusion in the repository does not mean they are all
  linked into the ARM firmware.

Exact dependency revisions and the recorded production command are in
[BUILD.md](BUILD.md). License obligations are recorded in
[LICENSING.md](LICENSING.md).

## Known upstream corrections and overlapping work

The local history does not record a direct import from every source below.
Patch equivalence or an independently implemented equivalent must not be
misrepresented as either a new discovery or a literal cherry-pick.

| Project change | Earlier work and relationship |
|---|---|
| RAW HID receive endpoint check (FIX1) | The one-line change is identical to [QMK PR #16974](https://github.com/qmk/qmk_firmware/pull/16974), merged May 14, 2022, commit [4d107fec](https://github.com/qmk/qmk_firmware/commit/4d107feca9621ee3f342507136b04f176e8f2320). Treat it as a known correction adapted to the old base, not a new upstream proposal. |
| Preserve the caller's interrupt mask in USB IN start | The same nested-unlock defect was addressed by [ChibiOS-Contrib PR #465](https://github.com/ChibiOS/ChibiOS-Contrib/pull/465), including [d3fcd871](https://github.com/ChibiOS/ChibiOS-Contrib/commit/d3fcd8712f129013a11237fe135b8744ed3f41e2), November 7, 2026. Our status-save/restore implementation differs from removing the redundant lock pair. |
| USB event acknowledgement and rearming | Related upstream work includes [5ded9de9](https://github.com/SonixQMK/ChibiOS-Contrib/commit/5ded9de940910b1c17895fb2935597fc80da2922) and [PR #376](https://github.com/ChibiOS/ChibiOS-Contrib/pull/376), July 2023. Our captured-mask/early-clear ordering differs; it needs comparison against the current driver before any contribution. |
| Hardware-PWM NO_LED handling | Prior implementations include the original-K8 fork below and [SonixQMK PR #484](https://github.com/SonixQMK/qmk_firmware/pull/484). [PR #491](https://github.com/SonixQMK/qmk_firmware/pull/491) addresses a related row-gating issue. Our bounds-only legacy adaptation does not claim to resolve every PWM/electrical issue. |

## Existing implementations reviewed after development

These are relevant predecessors and comparisons, not declared dependencies or
code imports into the accepted image unless identified above. No direct import
from these projects is recorded in the inspected local implementation history.

- [goyamamoto/KeychronK8-QMK](https://github.com/goyamamoto/KeychronK8-QMK):
  original K8 RGB SN32F248B Bluetooth, three host slots, RGB, indicators, VIA,
  US-JIS and MCU sleep. Implementation [397d10f7](https://github.com/goyamamoto/KeychronK8-QMK/commit/397d10f73e5d3d511c02b7401951ea56ca8d4cbb)
  and [an ANSI release](https://github.com/goyamamoto/KeychronK8-QMK/releases/tag/QMK-K8BLE-v1.1.1)
  were available in September 2026, before this project's first recorded commit.
  It is an important board-specific predecessor, not a K8 Pro/Max port.
- [ITON Bluetooth driver, PR #292](https://github.com/SonixQMK/qmk_firmware/pull/292),
  opened in 2022, and [fpb's work](https://github.com/fpb/qmk_firmware/tree/sn32_develop_bt2):
  existing SPI-slave protocol definitions and keyboard transport. Most command
  families recovered here were already represented in these sources.
- [BuuKeeb Direct colour saving](https://github.com/buu342/BuuKeeb/commit/460199aaf6b7d9ad63b8706a5ef231fe9edb2d2c),
  August 2026: autonomous persistence of a Direct colour set on another keyboard.
  Saving per-key colours is an existing task. Our four-profile PG-only sealed
  journal is a separate constrained implementation of established techniques.
- [Official OpenRGB QMK Community Module](https://gitlab.com/OpenRGBDevelopers/QMK-OpenRGB):
  maintained integration for newer QMK versions, considered for a future port.
  It is not the module used by the accepted legacy image.
- [KashGG/keychron-k8](https://github.com/KashGG/keychron-k8) and
  [alex-dinh/keychron-k8](https://github.com/alex-dinh/keychron-k8): earlier
  original-K8 hardware/firmware work. Their older Bluetooth status must not be
  mistaken for the status of every later K8 fork.

The exact ready-made combination of all four project goals was not found in the
inspected predecessors. That search result is not a priority, patent or
uniqueness claim. COW, CRC, generation counters, overlays and bounded queues
are established techniques.

## Beta.2 adaptations after comparison

The original implementation relationships above describe the accepted beta.1
lineage. Beta.2 deliberately adapts two reviewed Goya approaches:

- HID admission after DISCONNECTED follows its [ITON send policy](https://github.com/goyamamoto/KeychronK8-QMK/blob/705ea31b5534d5284b0ca2a595edabbaa296a6a9/drivers/bluetooth/iton_bt.c#L259-L330),
  retaining this fork's stricter local startup, slot, control and release barriers.
  The asynchronous SPI driver is not replaced. See [Stage B](history/BETA2_STAGE_B.md).
- A shared local/CI build entry point, ELF debug-symbol rejection and checksums
  follow its [release script](https://github.com/goyamamoto/KeychronK8-QMK/blob/705ea31b5534d5284b0ca2a595edabbaa296a6a9/keyboards/keychron/k8/release/build_all.sh)
  and [workflow](https://github.com/goyamamoto/KeychronK8-QMK/blob/705ea31b5534d5284b0ca2a595edabbaa296a6a9/.github/workflows/k8-ci.yml).
  This project uses one supported ANSI target and its accepted pinned toolchain.

These are documented policy/build-pattern adaptations, not literal imports of
Goya's driver or a claim of first implementation. Existing source copyright
notices and licenses remain unchanged.

Future development starts with existing implementations and a comparison of
hardware, licenses, memory, timing and maintenance cost. Using or adapting a
compatible solution is preferred over recreating it without justification.
