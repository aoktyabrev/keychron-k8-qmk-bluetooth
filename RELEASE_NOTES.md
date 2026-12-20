# Keychron K8 v1.0.0-beta.3

QMK, native Bluetooth, OpenRGB per-key lighting and four persistent RGB profiles
for the **original Keychron K8 J3 RGB Hot-Swap ANSI, SN32F248BF**.

**Status: pre-release.** This image was built and tested on the host (24 test
groups under ASan/UBSan, ELF/BIN validation, CI). The owner's hardware check on
the keyboard is pending. Beta.2 remains the hardware-accepted rollback target.

## What changes for you

- **The keyboard sleeps with your computer.** On Cable, when the computer
  sleeps the lighting turns off; pressing a key wakes the computer if it allows
  keyboard wake (Windows: Device Manager → keyboard → Power Management). The
  key you press to wake is not typed.
- **Bluetooth recovers from a lost slot/OS command.** If switching hosts or the
  Windows/Mac switch hits a transient Bluetooth error, the command is re-sent up
  to three times instead of leaving typing blocked until you press the slot key again.
- **A way out if profiles stop working.** Hold **Fn+Shift+Esc for 3 seconds** in
  Cable mode, then release all keys: all four onboard profiles are erased (green
  flash). Your current colours stay on screen; save them again with Fn+Shift+4–7.
  Previously an unreadable profile area could only be cleared by a full reflash.
- **Fewer reasons for the profile area to become unreadable.** Unusual but valid
  record combinations now mount instead of disabling profiles.

Nothing changes in key assignments, OpenRGB protocol `0x0D`, the USB descriptors
or the profile format: profiles saved by beta.2 are read by beta.3 and vice versa.
A full-image update can still erase them, so back up colours first.

## Under the hood

- Experimental build stages and their dead code were removed; the production
  build is now simply `make keychron/k8/rgb/ansi:custom`.
- Bluetooth diagnostics (metrics, RX capture, Feature report) are compiled only
  into the separate diagnostic build.
- All host tests run from one command, `python tests/k8/run_tests.py`; CI runs
  them and builds both production and diagnostic images.
- Free application Flash grew to 4556 bytes and spare SRAM to 768 bytes;
  stack reservations are unchanged (1024/2048 bytes).

See the [changelog](CHANGELOG.md) for the full list.

## Package and verification

- `firmware/keychron-k8-v1.0.0-beta.3.bin` — 65,536 bytes; SHA256 in `SHA256SUMS`
  and `BUILD_INFO.json`.
- `source/` — corresponding source with expanded pinned libraries.
- `verify_package.py` — checks every file against `SHA256SUMS`, no hardware access.

Run `py -3 .\verify_package.py` after extracting, then follow
[installation](docs/INSTALLATION.md). Keep the beta.2 package for rollback; see
[recovery](docs/RECOVERY.md).

## Hardware check requested from the owner

1. Typing on Cable and on each Bluetooth slot; Fn+1/2/3 switching.
2. Windows/Mac switch on Bluetooth: modifiers change once and typing continues.
3. Computer sleep on Cable: lighting turns off; a key press wakes the computer.
4. Load and save a profile (Fn+4…7, Fn+Shift+4…7); power cycle; profile restores.
5. Fn+Shift+Esc held 3 s on Cable: green; after power cycle no profile loads;
   save again and it restores.

## Limitations

Only one specific original K8 RGB ANSI PCB has been tested. Saving and erasing
profiles require Cable/USB. Flash brown-out/endurance, MCU deep sleep, an exact
battery percentage and macOS-specific commands are not qualified. The meaning
of Bluetooth event `B6 51 79` remains unconfirmed and is handled conservatively.
See [known limitations](docs/KNOWN_LIMITATIONS.md).
