# Installation

Install only on the hardware described in the README. A 64 KiB image is not
interchangeable with a K8 Pro/Max/other-MCU image. Back up personal colour
schemes externally: a full update can erase all onboard profiles.

Download the firmware package from [GitHub Releases](https://github.com/aoktyabrev/keychron-k8-qmk-bluetooth/releases).
Each package lists its firmware SHA256 in `SHA256SUMS` and `BUILD_INFO.json`,
and the release page repeats it. The examples below use beta.3; substitute the
file name of the package you install. GitHub-generated Source code archives are
not firmware packages, and CI artifacts are not hardware-accepted images.

1. Extract the release archive. Run `py -3 .\verify_package.py` in PowerShell.
   Independently check `Get-FileHash .\firmware\keychron-k8-v1.0.0-beta.3.bin -Algorithm SHA256`
   against the checksum on the release page. Do not install an image with a different hash.
2. Close OpenRGB and other keyboard utilities. Select Cable and connect a stable
   USB cable. Use the board's established hardware bootloader procedure.
   [SonixQMK's board-entry reference](https://sonixqmk.github.io/SonixDocs/install/)
   describes BOOT/GND entry; identify the actual pads before bridging anything.
   Never bridge unidentified pins. Expected bootloader ID: `0C45:7040`.
   No Fn+Esc bootloader shortcut is supplied by this keymap.
3. Use [SonixFlasherC](https://github.com/SonixQMK/SonixFlasherC) following its
   current platform instructions, or the previously verified tool used for this
   exact board. The old `SonixQMK/sonix-flasher` Python GUI is explicitly deprecated
   by its maintainers and is not recommended. No flashing executable is bundled.
4. Select SN32F24xB, the release BIN and application offset **0x0000**. This image
   is a normal application, not a jumploader or replacement bootloader. Do not
   select jumploader/bootloader programming or an offset intended for SN32F26x.
   Follow the selected tool's documented programming procedure; keep power stable.
5. Reconnect normally. Expected application ID: `3434:FE0E`. Check typing, light
   control and Bluetooth slot selection. Configure OpenRGB as described separately.

The package contains no stock firmware or recovery executable. A red save
refusal is not a reason to bypass Flash safety checks. After a full update,
reapply externally backed-up colours and save profiles explicitly in Cable. If
profiles do not load or saves keep failing, erase the profile area with
Fn+Shift+Esc held for 3 seconds (Cable) and save again.
See [recovery](RECOVERY.md) before starting. The project has no qualified
profile-preserving update path; do not infer preservation from the linker map.
