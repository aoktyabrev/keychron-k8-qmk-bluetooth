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

For the original accepted files, SPDX declarations use adjacent `.license` files
to preserve source bytes and valid JSON/build input formats. Later owner-authored
tools/tests can carry inline SPDX and copyright notices. This is a supported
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
| LUFA / V-USB | Original licenses retained. LUFA headers are required by the USB compatibility layer; its USB stack and V-USB are not linked into this ARM image. |
| GCC runtime / newlib nano | Runtime exception and library notices included for linked toolchain components. |
| Windows cython-hidapi / HIDAPI core | Original license alternatives and copyright notices for both components are included. The existing BSD alternative permits binary redistribution with notices. |

The root GPLv2 text does not make the combined ARM binary GPLv2-only.
See [ChibiOS licensing](https://chibios.org/dokuwiki/doku.php?id=chibios:licensing:start)
and the [Apache compatibility explanation](https://www.apache.org/licenses/GPL-compatibility.html).
License copies and notices are listed in [LICENSES/README.md](../LICENSES/README.md).

## Complete corresponding source

The firmware and Contrib fork are published. A Git checkout with pinned libraries
provides the source/dependency path documented in [BUILD.md](BUILD.md).
GitHub-generated source ZIPs do not contain expanded submodule sources.

The published beta.1 corresponding-source package and historical
[PROVENANCE.json](PROVENANCE.json) / [ACCEPTED_SOURCE_SHA256.json](ACCEPTED_SOURCE_SHA256.json)
remain beta.1 provenance records. They do not claim to identify the later beta.2
runtime changes. The Contrib revision mapping and third-party licenses remain unchanged.

The prepared beta.2 corresponding-source archive contains the accepted Stage B
firmware source bytes, expanded pinned library sources, linker/config files,
build tooling/instructions and applicable notices. Recorded compiler dependency
hashes verify the retained inputs; non-firmware release documentation/tooling can
be newer than the firmware source commit. The release commit and dependency
revisions are recorded in the packaged `BUILD_INFO.json` and `SOURCE_PACKAGE.json`.
No private Git database is needed to obtain the included source files.

Beta.2 shipped the original hardware-accepted Stage B BIN without rebuilding.
From beta.3 the release BIN is built from the tagged release commit by
`util/build_k8_production.py`, and the corresponding-source archive is made from
that same commit by `util/package_k8_release.py`. Byte-identical rebuilds are not
claimed. Diagnostic ELF files, private local paths and internal development
records are not release assets.

`PROJECT_FILE_INVENTORY.json` records the files and hashes reviewed for the
2026-12-15 grant. Later revisions of those files, and later owner-authored files
with an SPDX header or `.license` sidecar, carry the same GPL-2.0-or-later terms;
files removed since then are no longer distributed.

## Factory firmware research

Original Keychron BIN/EXE images, extracted instructions, disassembly and private
raw logs are excluded. Protocol facts and independently implemented project code
are distinguished from inherited third-party code in [ATTRIBUTION.md](ATTRIBUTION.md).
Use [Keychron's official K8 firmware page](https://www.keychron.com/pages/firmware-for-keychron-k8)
for variant-specific stock recovery. No redistribution permission for the stock
firmware is asserted.
