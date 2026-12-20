# Keychron K8 roadmap

## Current state

- **Beta.3** is published and hardware accepted (5/5): USB sleep/wake, bounded Bluetooth control-command
  recovery, profile-area erase chord, tolerant profile mount, removal of
  experimental build stages and a unified host test runner.
- **Beta.2** is hardware accepted and kept as the rollback target.

## Next

1. **Beta.3 hardware acceptance** — the five checks in the release notes.
2. **Desktop utility** — a separate project (profile editor and keyboard-layout
   indicator). Its design is decided by the owner; it is not part of this repository.
3. **1.0.0** — after beta.3 acceptance and a period of daily use without new
   defects. No new firmware features are planned for 1.0.0.

## Candidates after 1.0

Each starts with a search for existing implementations (upstream branches, PRs,
other K8 projects), a comparison of code, hardware compatibility, license and
memory cost, and only then a choice between reuse, adaptation and new code.

- **MCU deep sleep on battery** — compare existing K8 sleep/wake work with this
  PCB and the SPI constraints; needs current measurements to claim savings.
- **VIA** — compare existing original-K8 support and its endpoint/RAM cost.
- **OpenRGB Community Module** — migrate while keeping packet validation,
  unscaled colours and the profile format.
- **Upstream rebase** — compare current SonixQMK/Contrib before porting;
  do not transplant unrelated GPIO, retry or Flash policies.
- **`B6 51 79` semantics** — only with module evidence, not external labels.

## Upstream contributions

Checked against SonixQMK on 2026-12-20 (current branches and open PRs):

- Opened [ChibiOS-Contrib#74](https://github.com/SonixQMK/ChibiOS-Contrib/pull/74):
  `usb_lld_start_in` keeps the caller's lock state instead of re-enabling
  interrupts inside an I-class critical section.
- Opened [qmk_firmware#508](https://github.com/SonixQMK/qmk_firmware/pull/508):
  `sn32f2xx_set_color` ignores out-of-range indexes such as `NO_LED`.
- Opened [qmk_firmware#509](https://github.com/SonixQMK/qmk_firmware/pull/509):
  OpenRGB `0x0D` request validation for `sn32_master_openrgb`, a branch
  unchanged since 2023.

Not proposed: the USB interrupt-flag ordering (upstream fixed the original
defect differently in 2023), `NO_LED` PWM handling (already upstream and in an
open PR), and non-blocking suspend (a QMK core design change). Bluetooth support
for the K8 through upstream's `iton_bt` driver is a possible larger contribution.

## Explicitly out of scope

Page/mass erase (PER/MER) on the profile area, writes on battery, automatic
saves from OpenRGB, changing the bootloader or the `0xFFFC` service flag.
