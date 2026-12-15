# Persistent RGB profiles

Four slots hold 87 unscaled per-key RGB values and brightness, mode, speed, HSV,
RGB enable/lock and automatic RGB-sleep settings. Load with Fn+4/5/6/7. Save
with Fn+Shift+4/5/6/7, then release all keys. Saving is explicit: receiving
OpenRGB colours never saves each packet to Flash.

Saving requires Cable mode, configured USB, released keys, adequate measured
stack margin and the existing Flash interlocks. The firmware pauses SPI/PWM,
uses the qualified PG64 path, checks readback/CRC and restores peripherals.
No PER/MER operation is used. Do not bypass a red refusal indication.

The latest completed slot and active selection are recovered on boot without
OpenRGB. Bluetooth loads work on battery but do not persist a new active slot.
An unchanged save avoids unnecessary writes. Sealed COW records preserve the
last valid records and use a separate commit page; interrupted logical records
are ignored. This is not hardware qualification of brownout inside PG or Flash
endurance. Full-image updates can delete the store.

Suggested slots: Fn+4 Developer, Fn+5 Office, Fn+6 Code Pro, Fn+7 Night Focus.
These names are conventions, not hardcoded Flash formats or embedded palettes.
See [OpenRGB](OPENRGB.md) for the one-command RAM scheme loader.
