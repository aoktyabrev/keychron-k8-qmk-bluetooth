# License scope and source distribution

This inventory preserves per-file license scope; it is not blanket relicensing.
Original copyright notices and per-file licenses remain authoritative. The
upstream root [LICENSE](../LICENSE) is preserved unchanged.

## Components

| Component | Pinned-source licensing evidence | Distribution consequence |
|---|---|---|
| QMK/SonixQMK firmware core and inherited OpenRGB code | GPL-2.0-or-later notices in core files and `quantum/openrgb.c`; root GPLv2 text | Preserve notices. The later-version option matters when combining with the RTOS. |
| ChibiOS/RT at the recorded pin | GPLv3 in `lib/chibios/os/rt/include/ch.h` and `lib/chibios/license.txt` | The combined ARM firmware must be distributed on a GPLv3-compatible basis with corresponding source. It must not be advertised as GPLv2-only. |
| ChibiOS HAL and Contrib SN32 USB implementation | Apache-2.0 per-file notices, including `hal_usb_lld.c` | Keep notices, license text and applicable modification notices. Apache-2.0 is compatible with GPLv3, not GPLv2-only. |
| ARM/SONiX CMSIS header at the pin | Distribution permission and disclaimer in `SN32F240B.h` | Preserve the original notice and any required identification of modifications. Do not replace it with a project-wide SPDX label. |
| printf | MIT notice in `lib/printf/LICENSE` | Preserve copyright, permission and disclaimer. |
| GoogleTest | BSD-3-Clause in `lib/googletest/LICENSE` | Test dependency; preserve its notices in distributed source. Not linked into the production ARM image. |
| LUFA and V-USB | Their original license files/headers | Retained upstream source for other targets; not linked into this ARM image. Do not relabel them with the ARM aggregate license. |
| GCC runtime / newlib | Toolchain notices and runtime exceptions, as applicable to actually linked objects | Retain the applicable runtime/library notices in the final inventory. The linked-object map, not an installed package name alone, determines inclusion. |
| New project firmware, utilities and tests | Many carry GPL-2.0-or-later notices; some files have no explicit file-level notice | An explicit release-scope licensing decision for unmarked additions remains required. Absence of a header is not automatically absence of permission, but must not be silently interpreted as a compatible grant. |

QMK's [hardware guidelines](https://github.com/qmk/qmk_firmware/blob/master/docs/hardware_keyboard_guidelines.md)
describe the GPLv3 requirement for distributed ARM binaries. See also
[ChibiOS licensing](https://chibios.org/dokuwiki/doku.php?id=chibios:licensing:start)
and the [Apache compatibility explanation](https://apache.org/licenses/GPL-compatibility.html).
License copies are in [LICENSES](../LICENSES/README.md); they do not by themselves
resolve the scope of previously unmarked project additions.

## Corresponding source

Before the binary is published, recipients must be able to obtain the complete
corresponding source for that image, including the exact local SN32 USB changes,
needed headers/libraries, linker scripts, configuration and build scripts.
An inaccessible submodule pin, a source archive that omits required libraries,
or a link to a different upstream revision does not meet this preparation gate.

The prepared source archive identifies the recorded firmware source, every required
submodule revision, the production flags and toolchain. Document provenance
limits and do not promise byte-identical rebuilds without evidence. A complete reviewed source archive accompanies the proposed unchanged binary.
The prepared Contrib fork must be published before public recursive Git cloning.

## Stock firmware research

Original Keychron BIN/EXE files, extracted machine code, disassembly and private
raw hardware logs are not part of the public source or release asset plan.
Use the [official K8 firmware page](https://www.keychron.com/pages/firmware-for-keychron-k8)
for stock recovery material. Protocol facts, independently implemented code and
synthetic tests require their own provenance review; a firmware function address
is not a license to redistribute the original instructions.

Historical third-party vendor binaries in upstream history require separate
scope/redistribution review if that entire ancestry is republished. Their prior
availability does not constitute a new permission grant from this project.

## Unmarked project additions

See LICENSES/PROJECT_FILE_INVENTORY.json for the explicit file list. Recommended
license: GPL-2.0-or-later, preserving the later-version option required for the
combined ARM image. This recommendation is not a new permission grant: owner
confirmation is required before distribution of unmarked additions. No third-party
file is relicensed by this recommendation.
