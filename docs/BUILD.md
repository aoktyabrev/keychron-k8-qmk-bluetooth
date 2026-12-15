# Recorded production build and provenance

The proposed beta uses the original accepted v0.7.1-alpha image without a new
build. These are the recorded settings, not a claim of a clean-room or
byte-identical rebuild. The local public repositories and corresponding-source package are prepared;
the owner must publish the Contrib fork before a network recursive clone can succeed.

## Source and tools

- Firmware source: `62d55c68015476d4eccb3632e829b8f17d5563a5`.
- Candidate metadata: `29eb32f1947b228340e9b1741d1b38f966fb91d2`.
- Owner acceptance: `071aac405f3ac365e124fe73f95c9c110dcab49b`, annotated tag
  `k8-custom-v0.7.1-alpha-hardware-verified`.
- SonixQMK base: `e0d4f5084748806675f5a3bc323015390f3991d7`.
- Recorded environment: Ubuntu 24.04 under WSL2, Python 3.12.3,
  ARM GCC 13.2.1 (`15:13.2.rel1-2`), QMK CLI 1.1.2 and MILC 1.6.8.
  The firmware fork is based on QMK 0.15.12.
- Python versions are pinned in `requirements-sonix.lock`, without package
  hashes. A separate reproducible Windows host-tool environment remains a
  packaging task: the `hid` and `hidapi` packages must not be confused merely
  because both expose an import with the same name.

| Submodule | Exact revision |
|---|---|
| `lib/chibios` | `d7b9d1c87f724bd7c8cd1486d6d0dc3ba52e0d52` |
| `lib/chibios-contrib` | `af4cf8f62c25c97cd65ef33790a86731f3805882` (same source tree as original `efaf7fd202d59618e7400b45d48333cdd1f4158f`) |
| `lib/googletest` | `e2239ee6043f73722e7aa812a459f54a28552929` |
| `lib/lufa` | `19a5d533f02a7b46eeadca99cc9699659cef7a60` |
| `lib/printf` | `d3b984684bb8a8bdc48cc7a1abecb93ce59bbe3e` |
| `lib/vusb` | `bdb53e4c043d089279d9891b68bea77614cb97ee` |
| Contrib nested `ext/mcux-sdk` | `102c27d7cc2aaac87c133702e7829a105e0cb433` |

The fork URL is `https://github.com/aoktyabrev/ChibiOS-Contrib.git`.
Its upstream history is retained through `fa0593bd31ef908bdfe9efdacbdd12954a2a2263`.
Three local commits are replayed with public author contact metadata; author names,
dates, messages and every source tree are preserved. See PROVENANCE.json for the
mapping. Remote creation/push is a separate owner action, not yet performed.

After both repositories have been published:

```bash
git clone --recursive https://github.com/aoktyabrev/keychron-k8-qmk-bluetooth.git
cd keychron-k8-qmk-bluetooth
python3.12 -m venv .venv
source .venv/bin/activate
python -m pip install -r requirements-sonix.lock
```

Install ARM GCC 13.2.1 and the usual GNU Make/binutils build tools. The recorded
Python lock has exact versions but no artifact hashes; cross-platform installation
and byte-identical rebuilds have not been established. The source archive expands
the required library sources so it does not depend on a GitHub fork being online.
The optional NXP SDK nested submodule is not part of this SN32 build and is omitted
from that archive; unconditional recursive Git checkout will fetch its public pin.
Use a separate environment for Windows HIDAPI scheme tools.

## Exact recorded command

```bash
source .venv/bin/activate
make keychron/k8/rgb/ansi:custom OPENRGB_ENABLE=yes VIA_ENABLE=no \
  K8_BLUETOOTH_ENABLE=yes K8_BLUETOOTH_STAGE=FUNCTIONAL_RGB_RAM \
  K8_BLUETOOTH_DEBUG=yes K8_BT_BOOT_RGB=static K8_FACTORY_KEYS_ENABLE=yes \
  K8_STATUS_POWER_ENABLE=yes K8_PROFILE_STORAGE_ENABLE=yes OPT=s \
  BUILD_DIR=.build/k8-v071-overlay/arm -j4
```

`OPT=s` is not the complete optimization policy. The custom `rules.mk` preserves
`-O2` for critical peripheral/RTOS objects and enforces the corresponding checks.
The accepted image includes the existing Bluetooth Feature diagnostics; it
does not include the separate optional Save-diag or RAW USB lifecycle candidate.
Disabling diagnostics or changing version defines would create another image,
not the accepted binary.

## Layout and budgets

The selected linker script is `keyboards/keychron/k8/ld/SN32F240B_profiles.ld`.

| Range | Purpose |
|---|---|
| `0x0000–0xEFFF` | Application and initialization payload |
| `0xF000–0xF9FF` | Four-profile sealed COW store and selection journal |
| `0xFA00–0xFFBF` | Reserved QMK EEPROM area; physical QMK EEPROM writes are excluded in this build |
| `0xFFC0–0xFFFB` | Reserved service area |
| `0xFFFC–0xFFFF` | Existing firmware service flag |

The accepted ELF has application LMA end `0xE9B8`, 1608 bytes before `0xF000`,
data 1364 bytes, BSS 3512 bytes, MSP 1024 bytes, PSP 2048 bytes and 240 bytes
remaining SRAM. The BIN is 65,536 bytes, including gap padding and the service
flag. Empty ELF profile sections therefore do not guarantee preservation by a
full-BIN updater. No qualified profile-preserving update is provided.

The original ELF contains debug paths; it is retained locally for audit. It must
not be attached to a public release without a separate privacy decision.
The accepted embedded version is `k8-custom-v0.7.0-alpha-hardware-verified-dirty`.
The global generated version header was later overwritten; the archived dependency
manifest explicitly excludes its current content as accepted-build evidence. A
beta release name does not change the embedded alpha-era version string.

## Original artifacts

| Artifact | SHA256 |
|---|---|
| Production BIN | `28db0a59be77b94a1163c0f3355d81e37f3be5d8603518ac19bfe12efbb511d0` |
| Production ELF | `9aeb2f13e49290ce4b7fd6cfb7339dc7ff37a83335975fa3cb6f73bd9cad3357` |

Firmware-path comparisons show no changes between the recorded source,
candidate and acceptance trees. This, the saved metadata, symbols and hashes
support provenance; no rebuild was performed to prove byte reproducibility,
and the hash is not a direct read of the keyboard's Flash.
