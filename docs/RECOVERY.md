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
