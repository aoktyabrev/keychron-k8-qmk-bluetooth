# Production build and provenance

## Supported environment

Build the original K8 RGB ANSI target on Ubuntu 24.04, native or under WSL2.
The production configuration is the owner-accepted Stage B configuration; no
firmware source or production compiler flags changed during Stage C.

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
  gcc make python3.12-venv libhidapi-hidraw0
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

## One production command

After activating `.venv`:

```bash
python util/build_k8_production.py
```

Use `--check` to check prerequisites without compiling. Errors identify missing
tools/packages, wrong library revisions or conflicting build environment flags.
The wrapper and CI share the exact production Make settings:

```text
keychron/k8/rgb/ansi:custom OPENRGB_ENABLE=yes VIA_ENABLE=no
K8_BLUETOOTH_ENABLE=yes K8_BLUETOOTH_STAGE=FUNCTIONAL_RGB_RAM
K8_BLUETOOTH_DEBUG=no K8_BT_BOOT_RGB=static K8_FACTORY_KEYS_ENABLE=yes
K8_STATUS_POWER_ENABLE=yes K8_PROFILE_STORAGE_ENABLE=yes OPT=s
```

`OPT=s` retains the existing protected `-O2` overrides for peripheral/RTOS and
other critical objects. Stack reservations remain MSP 1024 / PSP 2048 bytes.
The wrapper uses a fresh `.build/k8-production/<run>` directory and `COPY=true`
to suppress legacy QMK's root-level BIN copies. This is a post-build copy option,
not a compiler flag or firmware configuration change.

Fresh artifacts are written to `dist/k8-production/<run>`:

- `keychron-k8-production.bin` and `SHA256SUMS`.
- `BUILD_INFO.json`: source revision, command, tools and generated version metadata.
- `VALIDATION.json`: USB ABI, sensitive-symbol exclusion and memory/layout checks.

The ELF and full build log remain in the reported `.build` directory. They are
not uploaded by CI. Verify generated artifact checksums with `sha256sum -c
SHA256SUMS` from that run's artifact directory. The wrapper never flashes hardware,
changes Git refs, replaces an accepted image or publishes a release.

## Production versus diagnostics

Production omits the **C macro** `K8_BLUETOOTH_DEBUG`; setting it to zero with
`-D` does not disable `#ifdef` code. OpenRGB RAW HID remains enabled while
Bluetooth EP0 Feature diagnostics and retained diagnostic keyboard reports are
excluded. A Bluetooth Feature monitor is intentionally unavailable on production.

For intentional diagnostics only, use a separate Make invocation and output:

```bash
make keychron/k8/rgb/ansi:custom OPENRGB_ENABLE=yes VIA_ENABLE=no \
  K8_BLUETOOTH_ENABLE=yes K8_BLUETOOTH_STAGE=FUNCTIONAL_RGB_RAM \
  K8_BLUETOOTH_DEBUG=yes K8_BT_BOOT_RGB=static K8_FACTORY_KEYS_ENABLE=yes \
  K8_STATUS_POWER_ENABLE=yes K8_PROFILE_STORAGE_ENABLE=yes OPT=s \
  BUILD_DIR=.build/k8-diagnostic COPY=true -j4
```

This diagnostic image exposes sensitive Feature telemetry and is not a production
release. Validate it explicitly with `util/check_k8_production.py --diagnostic`,
passing its `--elf` and `--bin` paths. The validator also supports an optional
historical debug-enabled `--baseline-elf`; normal CI needs no private ELF.

## Layout, budgets and accepted beta.2 payload

Linker script: [SN32F240B_profiles.ld](../keyboards/keychron/k8/ld/SN32F240B_profiles.ld).

| Range | Purpose |
|---|---|
| `0x0000–0xEFFF` | Application and initialization payload |
| `0xF000–0xF9FF` | Four-profile sealed COW store and selection journal |
| `0xFA00–0xFFBF` | Reserved QMK EEPROM; the QMK backend is RAM-only |
| `0xFFC0–0xFFFB` | Reserved service area |
| `0xFFFC–0xFFFF` | Existing firmware service flag |

The accepted Stage B ELF has application LMA end `0xE168`, 3736 bytes before
profiles, data 1364 bytes, BSS 3104 bytes, MSP 1024 bytes, PSP 2048 bytes and
648 bytes remaining SRAM. The BIN is 65,536 bytes including padding and flag.
The validator enforces the accepted production SRAM floor and USB descriptors,
rejects sensitive debug symbols and unqualified Flash APIs, and verifies BIN/ELF
payload correspondence. Empty profile sections do not guarantee preservation
by a full-BIN updater.

The prepared beta.2 release payload remains the original accepted Stage B file:

- Source commit: `3ea63b66b988c6e1b26ce8abb9f9f8b63d34cfe8`.
- BIN SHA256: `9416159cf31a4bca478083ed32ee15c2fbe6699b9a087ce8475c24355fcea454`.
- Embedded version: `v1.0.0-beta.1-2-g3ea63b`.
- Owner acceptance: Stage A 7/7 and Stage B 6/6; not instrumental RF measurements.

The Stage C verification build at `1929d0ec94b4f9d4cb5958a943ab809e3198be41`
has SHA256 `c2bb124282dfad695232f6ace62a4bf61eef187a04451a8a5869bf02ec105300`.
Exactly seven bytes differ from the accepted BIN, all in the generated QMK
version string (`v1.0.0-beta.1-2-g3ea63b` versus
`v1.0.0-beta.1-5-g1929d0`). Code/data and normalized compiler flags matched.
The verification build does not replace the accepted payload. Future commits
or tags can change metadata again; byte-identical reproducibility is not claimed.

The release includes expanded pinned dependency sources and recorded accepted
compile-input hashes. See [source archive instructions](SOURCE_ARCHIVE.md) and
[beta.2 provenance](BETA2_PROVENANCE.json). The original global generated
`quantum/version.h` was overwritten by later validation builds; its current
contents are not presented as the accepted Stage B header. Its generator and
the accepted embedded version are provided. This does not change the packaged BIN.

## CI and reused approach

[The workflow](../.github/workflows/k8-production.yml) uses one Ubuntu 24.04 job,
pinned actions, Python/toolchain/package versions, required gitlinks, existing
host regressions and this same wrapper. Its token has `contents: read` and is
not persisted in checkout. CI uploads only fresh BIN/JSON/checksum artifacts;
it does not tag, publish releases or qualify a new image on hardware.
Local YAML/actionlint validation is not evidence that GitHub Actions has run.

The shared-entry-point, ELF debug exclusion and checksum pattern adapts
[Goya's release script](https://github.com/goyamamoto/KeychronK8-QMK/blob/705ea31b5534d5284b0ca2a595edabbaa296a6a9/keyboards/keychron/k8/release/build_all.sh)
and [workflow](https://github.com/goyamamoto/KeychronK8-QMK/blob/705ea31b5534d5284b0ca2a595edabbaa296a6a9/.github/workflows/k8-ci.yml).
This fork keeps its accepted legacy toolchain and one qualified ANSI target;
it does not import the other project's multi-board matrix or container.

## Historical beta.1 provenance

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
