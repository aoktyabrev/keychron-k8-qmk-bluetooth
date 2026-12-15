# License scope and corresponding source

Original copyright notices and per-file licenses remain authoritative. The
upstream root [LICENSE](../LICENSE) is preserved unchanged. The project does
not apply a blanket license to third-party dependencies.

## Owner-authored additions

The copyright owner approved **GPL-2.0-or-later** on 2026-12-15 for the owner's
files without an existing license notice. The precise scope, exclusions and
copyright statement are in [OWNER_GRANT.md](../LICENSES/OWNER_GRANT.md) and
[PROJECT_FILE_INVENTORY.json](../LICENSES/PROJECT_FILE_INVENTORY.json).
Previously licensed files retain their existing notices.

SPDX declarations are stored in adjacent `.license` files to preserve accepted
production source bytes and valid JSON/build input formats. This is a supported
[REUSE sidecar convention](https://reuse.software/spec-3.3/#comment-headers),
including for commentable files; it is not a claim that this legacy repository
has passed a whole-repository REUSE compliance audit.

Three linker scripts already identify Apache-2.0 and Giovanni Di Sirio. They
were excluded from the owner grant and remain unchanged. Two mechanical QMK
generated reference headers are provenance evidence, not independently authored
project code; no new license or copyright ownership is asserted for them.
Their generators and source keyboard data retain their original terms.

## Component licenses

| Component | Existing license evidence and distribution scope |
|---|---|
| QMK/SonixQMK and inherited OpenRGB implementation | Root GPLv2 text and GPL-2.0-or-later per-file notices. Preserve original authors and notices. |
| Project owner-authored additions | GPL-2.0-or-later for the explicitly granted files; other existing notices are unchanged. |
| ChibiOS/RT | GPLv3 in the pinned RTOS headers and license text. Distribute the combined ARM firmware on a GPLv3-compatible basis with corresponding source. |
| ChibiOS HAL / Contrib | Apache-2.0 per-file notices; retained source attribution and local USB commit mapping. |
| ARM/SONiX CMSIS | Original header permissions and disclaimers, not replaced by a project license. |
| printf | MIT notice retained. |
| GoogleTest | BSD-3-Clause, source/test dependency; not linked into production. |
| LUFA / V-USB | Original source licenses retained; not linked into this ARM image. |
| GCC runtime / newlib nano | Runtime exception and library notices included for linked toolchain components. |
| Windows cython-hidapi / HIDAPI core | Original license alternatives and copyright notices for both components are included. The existing BSD alternative permits binary redistribution with notices. |

The root GPLv2 text does not make the combined ARM binary GPLv2-only.
See [ChibiOS licensing](https://chibios.org/dokuwiki/doku.php?id=chibios:licensing:start)
and the [Apache compatibility explanation](https://www.apache.org/licenses/GPL-compatibility.html).
License copies and notices are listed in [LICENSES/README.md](../LICENSES/README.md).

## Complete corresponding source

The release source archive includes the exact retained production source,
required pinned library source, configuration, linker scripts and build scripts.
It does not depend on a future GitHub fork being online. The prepared Contrib
fork must be pushed before a public network recursive Git clone can succeed.
Revision mappings and hash coverage are recorded in [BUILD.md](BUILD.md),
PROVENANCE.json and ACCEPTED_SOURCE_SHA256.json.

The original accepted BIN is not rebuilt. Packaging and license notices do not
prove byte-identical rebuilds; generated version metadata can differ. The source
distribution does not include an original debug ELF or private local build paths.

## Factory firmware research

Original Keychron BIN/EXE images, extracted instructions, disassembly and private
raw logs are excluded. Protocol facts and independently implemented project code
are distinguished from inherited third-party code in [ATTRIBUTION.md](ATTRIBUTION.md).
Use [Keychron's official K8 firmware page](https://www.keychron.com/pages/firmware-for-keychron-k8)
for variant-specific stock recovery. No redistribution permission for the stock
firmware is asserted.
