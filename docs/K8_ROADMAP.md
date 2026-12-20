# Keychron K8 roadmap

## Current state

- **Beta.2** is published and hardware accepted; it is the rollback target.
- **Beta.3** is a pre-release: USB sleep/wake, bounded Bluetooth control-command
  recovery, profile-area erase chord, tolerant profile mount, removal of
  experimental build stages and a unified host test runner. It becomes the
  accepted line after the owner's hardware check
  (see [PROJECT_STATUS.md](PROJECT_STATUS.md)).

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

Proposed, not yet opened. Check current upstream code and open PRs first; do
not duplicate the existing RAW RX check or Direct-brightness option, and do not
present NO_LED handling or K8 Bluetooth as first implementations.

- OpenRGB `0x0D` request validation (lengths, counts, indexes before use).
- SN32 RGB driver: bounds on `NO_LED` matrix entries.
- SN32 USB low-level ordering/interrupt-masking fixes from the Contrib fork.
- Non-blocking USB suspend handling for keyboards that use `NO_USB_STARTUP_CHECK`.

## Explicitly out of scope

Page/mass erase (PER/MER) on the profile area, writes on battery, automatic
saves from OpenRGB, changing the bootloader or the `0xFFFC` service flag.
