# Known limitations

Owner hardware acceptance covers beta.2 (Stage A 7/7, Stage B 6/6) and earlier
alphas on one keyboard. Beta.3 changes are covered by host tests and CI only
until the owner's hardware check is recorded in [PROJECT_STATUS.md](PROJECT_STATUS.md).

## Hardware scope

- Testing covers one original Keychron K8 J3 RGB Hot-Swap ANSI, SN32F248BF,
  PCB `RGB_FTCB_SFGKB Ver2.0_20200701`, rear marking `SFKKBT5003-K8-RGBFTCB`.
  Other K8 revisions, ISO, Optical, K8 Pro, Max or V2 are not supported.

## Profiles and Flash

- Saving, erasing and persistent active-profile selection work only in
  Cable/USB with all keys released. Bluetooth/battery loads are temporary.
- OpenRGB's "save to device" and QMK's EEPROM-backed settings are kept in RAM
  and lost at power-off. Only Fn+Shift+4–7 saves persistently.
- A full firmware update can erase profiles; there is no profile-preserving
  updater. Linker reservations do not protect data from a full-image programmer.
- Flash brown-out during programming and endurance are not hardware qualified.
  CRC, read-back and copy-on-write records do not establish those properties.
- One profile-save refusal after an update (v0.7.1 era) was not reproduced
  after reflashing; its cause is unknown. Beta.3 adds the Fn+Shift+Esc erase as
  a recovery path but does not claim to fix that event.
- After a failed write, further writes need a reboot or the erase chord; the
  firmware never retries a page automatically.

## Bluetooth

- `B6 51 79` has unconfirmed semantics on this module revision. The decoder
  treats it as failure-like; an external ITON driver calls it entering connection.
  Behavior is unchanged pending evidence.
- A failed slot/OS command is re-sent at most three times (beta.3). If all fail,
  typing stays blocked until an explicit slot key, the OS switch or a route change.
- DISCONNECTED permits fresh HID attempts through local barriers; UNKNOWN and the
  unresolved FAILURE event stay gated. Local completion is not a wire-level ACK.
- Reconnect/wake behavior of every host, first-key delivery and delivery of
  neutral frames to an unavailable host are not guaranteed. Fault injection is
  host-model evidence, not an RF measurement.
- Reports are 6-key rollover. Module-specific Apple vendor usages are not qualified.
- Fn+B reports a battery status class, not a measured percentage.

## Power

- RGB idle blanking is not MCU deep sleep; power savings are not quantified.
- USB suspend (beta.3) turns the lighting off and allows a key to wake the host
  when the host enabled remote wakeup. The MCU keeps scanning; bus-power limits
  during suspend are not measured. The key used to wake the host is not typed.

## Hosts

- macOS-specific Mission Control/Launchpad and other host shortcuts have not
  been verified on macOS. Screen brightness depends on the OS and display.
- OpenRGB may need manual registration of VID/PID `3434:FE0E`; this firmware
  speaks the legacy QMK OpenRGB protocol `0x0D`, not the newer Community Module.

## Evidence limits

- Spare SRAM beyond data and reserved stacks is 768 bytes in beta.3 production;
  MSP/PSP are 1024/2048 bytes. Stack sizes must not be reduced to add features.
- RGB read-back verifies the software colour buffer, not PWM waveforms.
- A BIN hash identifies a file, not a read-out of MCU Flash.

See [roadmap](K8_ROADMAP.md) and [testing](TESTING.md).
