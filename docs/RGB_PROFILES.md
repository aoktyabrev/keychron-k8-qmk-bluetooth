# Persistent RGB profiles

Four slots hold 87 unscaled per-key colours plus brightness, mode, speed, HSV,
RGB on/off, the effect lock and the idle-blanking setting.

| Action | Keys | Where |
|---|---|---|
| Load | Fn+4 / 5 / 6 / 7 | Cable or Bluetooth (Bluetooth choice is temporary) |
| Save | Fn+Shift+4 / 5 / 6 / 7, then release all keys | Cable only |
| Erase all | Hold Fn+Shift+Esc 3 s, then release all keys | Cable only |

Green means done, red means refused or failed, blue means a temporary
Bluetooth load. Saving is always explicit: OpenRGB packets and OpenRGB's "save
to device" never write Flash.

## How saving works

A save requires Cable, configured USB, released keys, an idle Bluetooth link and
enough measured stack margin. The firmware pauses SPI and PWM, programs a fresh
record (data pages, then a separate seal page) and a metadata page naming the
active slot, reads every page back and restores the peripherals. It uses page
programming only; there is no page or mass erase. An unchanged save writes nothing.

On boot the newest sealed record per slot and the newest valid metadata page
are restored without OpenRGB. An interrupted save leaves an unsealed record,
which is ignored. After a failed write the firmware stops writing until reboot
or erase; it never retries automatically.

## Erasing

The erase chord invalidates every seal and metadata page (already blank pages
are skipped) and remounts an empty area. Use it when saves keep failing or the
profile area no longer loads; it works even when mounting failed. The colours
currently shown are kept, so you can save them again immediately.

Brown-out inside a page program and Flash endurance are not hardware qualified.
A full-image firmware update can erase the area.

Suggested slots: Fn+4 Developer, Fn+5 Office, Fn+6 Code Pro, Fn+7 Night Focus.
The names are conventions, not embedded palettes. See [OpenRGB](OPENRGB.md) for
the scheme loader.
