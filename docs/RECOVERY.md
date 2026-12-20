# Recovery and stock firmware

Keep a copy of the release BIN and its checksum outside the keyboard. If the
application fails, use the same verified hardware BOOT/GND entry for this PCB,
confirm `0C45:7040`, and program a known compatible application at offset zero.
The application does not replace the hardware bootloader.

For factory recovery, obtain the **exact original K8 RGB ANSI/hot-swap variant**
from [Keychron's official K8 firmware page](https://www.keychron.com/pages/firmware-for-keychron-k8).
Follow Keychron's variant-specific instructions. Do not substitute K8 Pro, Max,
ISO, optical or another PCB's image. Contact Keychron if the correct variant is
unclear. Proprietary factory BIN/EXE files are not redistributed by this project.

Do not expect onboard profiles to survive a full image update or factory recovery.
If a save is refused, release all keys and verify Cable/USB mode. If saves keep
failing or profiles no longer load, hold Fn+Shift+Esc for 3 seconds in Cable mode
to erase the profile area, then save again. Do not bypass interlocks; report a
failure that persists after the erase.

## Returning to a previous project release

Keep the previously accepted release ZIP and its manifest before updating.
Verify that package and use its matching application BIN through the hardware
bootloader at offset zero.

| Release | Firmware SHA256 | Notes |
|---|---|---|
| [beta.2](https://github.com/aoktyabrev/keychron-k8-qmk-bluetooth/releases/tag/v1.0.0-beta.2) | `9416159cf31a4bca478083ed32ee15c2fbe6699b9a087ce8475c24355fcea454` | Hardware accepted; recommended rollback |
| [beta.1](https://github.com/aoktyabrev/keychron-k8-qmk-bluetooth/releases/tag/v1.0.0-beta.1) | `28db0a59be77b94a1163c0f3355d81e37f3be5d8603518ac19bfe12efbb511d0` | Includes the older Bluetooth Feature diagnostics |

Beta.2 and beta.3 use the same profile format; a rollback reads profiles saved
by beta.3, but a full-image programmer may still erase them.

The corresponding-source TAR archive, CI validation rebuild and diagnostic
images are not substitutes for the accepted release BIN. Do not program an ELF,
source archive or a different MCU/PCB image. No recovery executable or factory
image is bundled; use the official sources above.
