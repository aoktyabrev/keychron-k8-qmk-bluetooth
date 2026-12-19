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
If a save is refused, release all keys and verify Cable/USB mode. Do not bypass
interlocks or repeatedly retry an unexplained failure. Record the circumstances
and report the problem; one earlier post-update refusal remains unexplained.

## Returning to a previous project release

Keep the previously accepted release ZIP and its manifest before updating.
Verify that package and use its matching application BIN through the hardware
bootloader at offset zero. Beta.1 remains at its original
[release page](https://github.com/aoktyabrev/keychron-k8-qmk-bluetooth/releases/tag/v1.0.0-beta.1).
Its firmware SHA256 is
`28db0a59be77b94a1163c0f3355d81e37f3be5d8603518ac19bfe12efbb511d0`.
Beta.1 includes the older Bluetooth Feature diagnostics; beta.2 production
excludes them. A rollback or stock recovery may erase all profiles.

The corresponding-source TAR archive, CI validation rebuild and diagnostic
images are not substitutes for the accepted release BIN. Do not program an ELF,
source archive or a different MCU/PCB image. No recovery executable or factory
image is bundled; use the official sources above.
