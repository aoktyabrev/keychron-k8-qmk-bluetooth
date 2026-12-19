<!-- SPDX-License-Identifier: GPL-2.0-or-later -->
<!-- Copyright 2026 Artem Oktyabrev -->
# Corresponding-source archive

The beta.2 source TAR contains the final release source tree with firmware
source bytes unchanged from accepted Stage B, plus expanded pinned libraries.
The release source commit can contain newer documentation and build tooling;
it does not select a replacement firmware BIN.

`SOURCE_PACKAGE.json` records revisions, exclusions, compile-input hashes and
member paths. `accepted-build/` retains the two generated configuration headers
from Stage B as provenance; normal builds regenerate their own output headers.
The source manifest covers every retained non-system compiler dependency.
`quantum/version.h` is generated globally and was overwritten by subsequent
builds: its original bytes are not claimed as archived. The generator and
accepted embedded version are supplied. See [BUILD.md](BUILD.md).

All six top-level gitlink source trees are expanded. The unrelated nested NXP
SDK, dependency CI data and unlinked binaries/media are omitted. Required SN32
sources, assembly, linker scripts, build configuration, headers and license
notices remain. GitHub's automatic Source code ZIP is not this archive.

## Preferred build: Git checkout

For the pinned preflight checks and the one-command wrapper, use the Git checkout
instructions in [BUILD.md](BUILD.md), selecting the intended release revision.
The wrapper deliberately requires Git metadata and matching submodule HEADs.
A source TAR does not include private Git databases or recreate them implicitly.

## Expanded archive build

Extract outside another Git working tree. Install/activate the same pinned
Ubuntu 24.04 toolchain and Python environment as in BUILD.md; dependencies are
already expanded. Use the recorded production configuration directly:

```bash
make keychron/k8/rgb/ansi:custom OPENRGB_ENABLE=yes VIA_ENABLE=no \
  K8_BLUETOOTH_ENABLE=yes K8_BLUETOOTH_STAGE=FUNCTIONAL_RGB_RAM \
  K8_BLUETOOTH_DEBUG=no K8_BT_BOOT_RGB=static K8_FACTORY_KEYS_ENABLE=yes \
  K8_STATUS_POWER_ENABLE=yes K8_PROFILE_STORAGE_ENABLE=yes OPT=s \
  BUILD_DIR=.build/source-archive COPY=true -j4
python util/check_k8_production.py \
  --elf .build/source-archive/keychron_k8_rgb_ansi_custom.elf \
  --bin .build/source-archive/keychron_k8_rgb_ansi_custom.bin
```

Git-status/version warnings are expected without Git metadata; generated version
strings may reflect build time. This archive route was not rebuilt or hardware
qualified during final packaging. It provides the complete source and build path,
not a byte-identical rebuild claim. The distributed firmware remains the original
accepted Stage B file with SHA256
`9416159cf31a4bca478083ed32ee15c2fbe6699b9a087ce8475c24355fcea454`.
