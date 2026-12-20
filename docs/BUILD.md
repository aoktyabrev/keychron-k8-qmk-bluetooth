# Production build and provenance

## Supported environment

Build the original K8 RGB ANSI target on Ubuntu 24.04, native or under WSL2.

| Component | Supported/pinned version |
|---|---|
| Python | 3.12; CI selects 3.12.3 |
| ARM GCC | 13.2.1, Ubuntu package `15:13.2.rel1-2` |
| ARM binutils | 2.42, package `2.42-1ubuntu1+23` |
| newlib | 4.4.0, packages `4.4.0.20231231-2` |
| QMK CLI / MILC | 1.1.2 / 1.6.8 |
| Python dependencies | Exact versions in [requirements-sonix.lock](../requirements-sonix.lock) |

The firmware fork is based on QMK 0.15.12 and SonixQMK
`e0d4f5084748806675f5a3bc323015390f3991d7`. Python package versions are pinned,
but the build lock does not contain wheel hashes. Do not infer universal
byte-for-byte reproducibility from version pins. Windows RGB tools use a
separate [HIDAPI environment](OPENRGB.md), not the build environment's `hid` package.

## Set up once

Both the [firmware repository](https://github.com/aoktyabrev/keychron-k8-qmk-bluetooth)
and the [Contrib fork](https://github.com/aoktyabrev/ChibiOS-Contrib) are published.
From an Ubuntu 24.04 shell:

```bash
git clone https://github.com/aoktyabrev/keychron-k8-qmk-bluetooth.git
cd keychron-k8-qmk-bluetooth
git submodule update --init lib/chibios lib/chibios-contrib lib/printf lib/lufa
sudo apt-get update
sudo apt-get install --yes --no-install-recommends \
  gcc-arm-none-eabi=15:13.2.rel1-2 \
  binutils-arm-none-eabi=2.42-1ubuntu1+23 \
  libnewlib-arm-none-eabi=4.4.0.20231231-2 \
  libnewlib-dev=4.4.0.20231231-2 \
  gcc make python3.12-venv
python3.12 -m venv .venv
source .venv/bin/activate
python -m pip install -r requirements-sonix.lock
```

Check out the source revision you intend to build before initializing libraries.
The wrapper builds the checked-out revision; it does not select a release branch
or silently download dependencies. A bare GitHub source ZIP has no submodule
contents. The supported wrapper path is a Git checkout with required gitlinks;
versioned corresponding-source archives retain their own recorded build instructions.

Four top-level dependencies are needed: ChibiOS, Contrib, printf and LUFA
headers used by the USB compatibility layer. LUFA's USB stack is not linked. The optional Contrib
`ext/mcux-sdk` is unrelated to SN32 and need not be fetched. A full recursive clone
also works but downloads additional unused sources. Never use `submodule update
--remote` to choose production dependencies.

| Library | Gitlink revision | Required here |
|---|---|---|
| `lib/chibios` | `d7b9d1c87f724bd7c8cd1486d6d0dc3ba52e0d52` | Yes |
| `lib/chibios-contrib` | `af4cf8f62c25c97cd65ef33790a86731f3805882` | Yes |
| `lib/printf` | `d3b984684bb8a8bdc48cc7a1abecb93ce59bbe3e` | Yes |
| `lib/googletest` | `e2239ee6043f73722e7aa812a459f54a28552929` | No |
| `lib/lufa` | `19a5d533f02a7b46eeadca99cc9699659cef7a60` | Headers |
| `lib/vusb` | `bdb53e4c043d089279d9891b68bea77614cb97ee` | No |

Contrib's published `af4cf8f` has the same source tree as the original development
revision `efaf7fd202d59618e7400b45d48333cdd1f4158f`. The three local USB commits
retain authorship and source contents; public contact metadata changes account
for the revised commit IDs. See [PROVENANCE.json](PROVENANCE.json).

## Build commands

After activating `.venv`:

```bash
python tests/k8/run_tests.py                     # host tests (needs host GCC with ASan/UBSan)
python util/build_k8_production.py               # production
python util/build_k8_production.py --diagnostic  # diagnostic, never a release image
python util/build_k8_production.py --check       # prerequisites only
```

The production configuration lives in
[`keymaps/custom/rules.mk`](../keyboards/keychron/k8/keymaps/custom/rules.mk);
no command-line flags are needed. The wrapper runs, in a fresh
`.build/k8-production/<run>` directory:

```bash
make keychron/k8/rgb/ansi:custom BUILD_DIR=<run> COPY=true -j4
```

`COPY=true` only suppresses QMK's copies of the BIN into the repository root.
The keymap forces `-Os` for the image (the board file defaults to `-O2`) while
peripheral, RTOS and Flash-session objects keep their `-O2` code generation;
`storage_critical_opt.h` fails the build if one of them is compiled for size.

Artifacts go to `dist/k8-production/<run>` (or `dist/k8-diagnostic/<run>`):

- `keychron-k8-production.bin` and `SHA256SUMS`;
- `BUILD_INFO.json`: commit, command, tools, dependency revisions, version header;
- `VALIDATION.json`: USB ABI, symbol checks and memory/layout figures.

The wrapper fails on any compiler warning and runs
`util/check_k8_production.py`, which rejects diagnostic symbols in production,
symbols of removed experimental stages, erase-capable Flash APIs, layout or
stack changes, an SRAM reserve below 640 bytes and BIN/ELF mismatches. It never
flashes hardware, changes Git refs or publishes a release.

### Diagnostic build

`K8_BLUETOOTH_DEBUG=yes` adds Bluetooth metrics, RX capture and a USB Feature
report exposing Bluetooth telemetry (including the last keyboard report). Use it
only for investigation:

```bash
make keychron/k8/rgb/ansi:custom K8_BLUETOOTH_DEBUG=yes BUILD_DIR=.build/k8-diagnostic COPY=true -j4
```

Production omits the C macro entirely; `-DK8_BLUETOOTH_DEBUG=0` would *enable*
the `#ifdef` code, so never pass it by hand.

## Memory map and budgets

Linker script: [SN32F240B_profiles.ld](../keyboards/keychron/k8/ld/SN32F240B_profiles.ld).

| Range | Purpose |
|---|---|
| `0x0000–0xEFFF` | Application and initialization payload |
| `0xF000–0xF9FF` | Profile store: 6 sealed record positions + 4 metadata pages |
| `0xFA00–0xFFBF` | Reserved QMK EEPROM range; the QMK backend is RAM-only |
| `0xFFC0–0xFFFB` | Reserved service area |
| `0xFFFC–0xFFFF` | Existing firmware service flag (never modified) |

Beta.3 production: application end `0xDE34` (4556 bytes before the
profile store), data 1364 bytes, BSS 2984 bytes, MSP 1024, PSP 2048 and 768 bytes
of spare SRAM. Exact figures for each build are in its `VALIDATION.json`.
Empty profile sections do not guarantee preservation by a full-image updater.

Released images and their acceptance are listed in
[PROJECT_STATUS.md](PROJECT_STATUS.md). The beta.2 image was not rebuilt for its
release; its provenance is in [BETA2_PROVENANCE.json](BETA2_PROVENANCE.json).
Byte-identical reproducibility is not claimed: the embedded QMK version string
comes from `git describe` and differs between commits.

## CI and reused approach

[The workflow](../.github/workflows/k8-production.yml) uses one Ubuntu 24.04 job,
pinned actions, Python/toolchain/package versions, required gitlinks, the host
tests and this same wrapper for both images. Its token has `contents: read` and
is not persisted in checkout. CI uploads only fresh BIN/JSON/checksum artifacts;
it does not tag, publish releases or qualify an image on hardware.

The shared-entry-point, ELF debug exclusion and checksum pattern adapts
[Goya's release script](https://github.com/goyamamoto/KeychronK8-QMK/blob/705ea31b5534d5284b0ca2a595edabbaa296a6a9/keyboards/keychron/k8/release/build_all.sh)
and [workflow](https://github.com/goyamamoto/KeychronK8-QMK/blob/705ea31b5534d5284b0ca2a595edabbaa296a6a9/.github/workflows/k8-ci.yml).
This fork keeps its legacy toolchain and one supported ANSI target;
it does not import the other project's multi-board matrix or container.

## Historical provenance

Beta.1 and beta.2 used the old staged make flags shown below; those flags no
longer exist in the source tree.

### Beta.1

The published beta.1 packages the unchanged v0.7.1-alpha image. Its source and
acceptance identifiers are retained in [PROVENANCE.json](PROVENANCE.json) and
[ACCEPTED_SOURCE_SHA256.json](ACCEPTED_SOURCE_SHA256.json); these records describe
beta.1, not the later beta.2 source changes.

The recorded environment was Python 3.12.3, ARM GCC 13.2.1, QMK CLI 1.1.2 and
MILC 1.6.8. Its exact original command was:

```bash
source .venv/bin/activate
make keychron/k8/rgb/ansi:custom OPENRGB_ENABLE=yes VIA_ENABLE=no \
  K8_BLUETOOTH_ENABLE=yes K8_BLUETOOTH_STAGE=FUNCTIONAL_RGB_RAM \
  K8_BLUETOOTH_DEBUG=yes K8_BT_BOOT_RGB=static K8_FACTORY_KEYS_ENABLE=yes \
  K8_STATUS_POWER_ENABLE=yes K8_PROFILE_STORAGE_ENABLE=yes OPT=s \
  BUILD_DIR=.build/k8-v071-overlay/arm -j4
```

Beta.1 included sensitive Bluetooth Feature diagnostics. Its LMA end was
`0xE9B8`, data/BSS 1364/3512 bytes, remaining SRAM 240 bytes and the same stack
reservations. Its embedded version was
`k8-custom-v0.7.0-alpha-hardware-verified-dirty`.

| Original artifact | SHA256 |
|---|---|
| beta.1 BIN | `28db0a59be77b94a1163c0f3355d81e37f3be5d8603518ac19bfe12efbb511d0` |
| Corresponding retained ELF | `9aeb2f13e49290ce4b7fd6cfb7339dc7ff37a83335975fa3cb6f73bd9cad3357` |

That image, tag and assets remain unchanged. An ELF's debug paths are not needed
in a public firmware package. A local BIN checksum identifies a file, not a
direct readback of the keyboard's Flash.
