<!-- SPDX-License-Identifier: GPL-2.0-or-later -->
<!-- Copyright 2026 Artem Oktyabrev -->
# Corresponding-source archive

From beta.3, `keychron-k8-<version>-source.tar.gz` is produced by
`util/package_k8_release.py` from the tagged release commit: a `git archive` of
the repository plus each top-level library (`lib/chibios`, `lib/chibios-contrib`,
`lib/printf`, `lib/lufa`, `lib/googletest`, `lib/vusb`) at its pinned gitlink.
`SOURCE_PACKAGE.json` inside the archive records the commit and library
revisions. The release BIN was built from that same commit; `BUILD_INFO.json`
in the firmware package records the command, compiler and validation figures.

GitHub's automatic Source code ZIP is not this archive: it lacks the libraries.

## Preferred build: Git checkout

For the pinned preflight checks and the wrapper, use the Git checkout steps in
[BUILD.md](BUILD.md) and check out the release tag.

## Building from the archive

Extract outside another Git working tree, install the toolchain and Python
environment from BUILD.md, then:

```bash
make keychron/k8/rgb/ansi:custom SKIP_GIT=yes BUILD_DIR=.build/source-archive COPY=true -j4
python util/check_k8_production.py \
  --elf .build/source-archive/keychron_k8_rgb_ansi_custom.elf \
  --bin .build/source-archive/keychron_k8_rgb_ansi_custom.bin
```

`SKIP_GIT=yes` is required without Git metadata (otherwise QMK's version
generator prints warnings into the Makefile and the build stops). The image then
embeds the version `NA`. For beta.3 such an archive build matched, byte for byte,
a `SKIP_VERSION=yes` build of the release commit; it differs from the release
BIN only because the version string (and the data placed after it) differs.

Beta.1 and beta.2 archives were assembled differently (accepted firmware
sources plus recorded compile-input hashes, no rebuild); their own
`SOURCE_PACKAGE.json` and [BETA2_PROVENANCE.json](BETA2_PROVENANCE.json) describe them.
