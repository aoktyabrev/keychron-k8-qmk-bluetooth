# Known limitations

These apply to the beta.2 source line and intended accepted Stage B payload.
Owner acceptance covers Stage A 7/7 and Stage B 6/6 on one keyboard; build and
documentation work does not extend that qualification. Beta.1 remains available
as its original historical image.

- Testing covers one original Keychron K8 J3 RGB Hot-Swap ANSI, SN32F248BF,
  PCB `RGB_FTCB_SFGKB Ver2.0_20200701`, rear marking `SFKKBT5003-K8-RGBFTCB`.
  Support for every K8 revision, ISO, Optical, K8 Pro, Max or V2 is not claimed.
- OpenRGB may require manual registration of VID/PID `3434:FE0E`. The firmware
  retains OpenRGB RAW HID protocol `0x0D` with 64-byte reports.
- Persistent Save and persistent active-profile selection are allowed only in
  Cable/USB under the existing save interlocks. Profiles can be loaded on
  Bluetooth/battery, but selection there is temporary.
- A full firmware update can erase profiles. No qualified profile-preserving
  updater is provided. Do not assume that linker reservations protect data from
  an external full-image programmer.
- One profile-save refusal after an update was not reproduced after reflashing.
  Its exact cause is unknown. The accepted production code was not changed to
  claim a causal fix; subsequent saves and cold-boot restores passed owner tests.
- Flash brownout behavior during PG and endurance have not been hardware
  qualified. CRC/readback/COW do not establish these physical properties.
- Inactivity handling blanks RGB and restores it on activity. MCU deep sleep is
  not implemented or qualified in this image; power savings are not quantified.
- Fn+B reports a battery status class. It does not provide a validated charge
  percentage. Charging and low-charge interpretations are limited to confirmed
  inputs/events; no calibrated battery meter is claimed.
- `B6 51 79` has unconfirmed semantics on this module revision. The accepted
  decoder labels it failure-like; the existing ITON driver calls it entering
  connection. The label is not a measured RF failure reason. Production behavior
  is unchanged pending evidence, rather than changed to match an external name.
- Bluetooth typing was accepted by the owner, but all six-key combinations and
  module-specific Apple vendor usages have not been qualified. Related upstream
  sixth-key work is a reference for future comparison, not a confirmed defect
  or fix on this keyboard.
- Ordinary HID after a recoverable local TX fault no longer requires a new
  CONNECTED event. DISCONNECTED permits fresh attempts only through local safety
  barriers. UNKNOWN and unresolved FAILURE remain gated. Failed slot/OS commands
  require a corresponding successful explicit command or normal route startup;
  there is no automatic control replay. Local completion is not a wire ACK.
- Hardware acceptance does not establish every host's reconnect/wake behavior,
  first-key delivery, all transport-fault sequences or delivery of neutral frames
  when the host/module is unavailable. Fault/timeout injection is host-model
  evidence; do not treat it as a measured RF result.
- Beta.2 production excludes Bluetooth Feature diagnostics. Beta.1 included them
  and could expose the last attempted Bluetooth keyboard report to a USB client
  with access to that interface. OpenRGB remains available in beta.2 production.
- macOS-specific Mission Control/Launchpad and other host shortcuts have not
  been verified by this project on the target OS. Screen brightness depends on
  the host OS and display.
- Static SRAM remaining beyond data and reserved stacks is 648 bytes in beta.2
  production (beta.1 had 240 bytes); MSP and
  PSP reservations are 1024 and 2048 bytes. This is not a guarantee of all runtime
  stack margins. Stack sizes must not be reduced to add features.
- RGB readback verifies the software colour buffer, not physical PWM waveforms.
  The source-level RGB bounds correction does not establish the electrical root
  cause of the historical Q-to-A symptom.
- A local BIN hash identifies a file, not a direct read of MCU Flash. Hardware
  acceptance is owner-reported functional testing, not a broad device survey.

See [attribution](ATTRIBUTION.md), [roadmap](K8_ROADMAP.md) and
[build provenance](BUILD.md) for the scope of the implementation and release.
