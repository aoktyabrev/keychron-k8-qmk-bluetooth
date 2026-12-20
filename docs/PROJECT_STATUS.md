# Project status

Last updated: 2026-12-20.

## Releases

| Version | Date | Firmware SHA256 | Hardware acceptance | Role |
|---|---|---|---|---|
| v1.0.0-beta.3 | 2026-12-20 | `9c27d76e…ecc163` | 5/5 (2026-12-20) | current |
| v1.0.0-beta.2 | 2026-12-19 | `9416159c…fcea454` | Stage A 7/7, Stage B 6/6 | previous line, rollback target |
| v1.0.0-beta.1 | 2026-12-15 | `28db0a59…bb511d0` | v0.7.1-alpha 12/12 + 4 profile cycles | historical |

Acceptance means the owner's functional check on the one supported keyboard
(original K8 J3 RGB Hot-Swap ANSI, SN32F248BF). It is not an RF, brown-out or
endurance measurement. Released BINs are never rebuilt or replaced; a new build
gets a new version.

## Beta.3 hardware check

Owner check of the published beta.3 BIN on 2026-12-20, all passed:

| # | Check | Result |
|---|---|---|
| 1 | Typing on Cable and on each Bluetooth slot; Fn+1/2/3 switching | pass |
| 2 | Windows/Mac switch on Bluetooth: modifiers change once, typing continues | pass |
| 3 | Cable: computer sleep turns the lighting off; a key press wakes the computer | pass |
| 4 | Profile load/save (Fn+4…7, Fn+Shift+4…7); restore after power cycle | pass |
| 5 | Fn+Shift+Esc 3 s on Cable: green; nothing loads after power cycle; save again restores | pass |

If a regression appears later, flash beta.2, record it here and fix it in a new
version; the released beta.3 image is never patched.

## Engineering state

- Production build: `python util/build_k8_production.py` (configuration lives in
  `keyboards/keychron/k8/keymaps/custom/rules.mk`).
- Host tests: `python tests/k8/run_tests.py`, 24 groups, ASan/UBSan; CI runs them
  and builds production and diagnostic images on every push to `main`.
- Production budgets: Flash headroom 4556 bytes before `0xF000`; spare SRAM
  768 bytes; MSP 1024 / PSP 2048 bytes. Do not reduce the stacks.
- Profile store: program-only writes in `0xF000–0xF9FF`, Cable sessions only;
  no page/mass erase anywhere in the image.

## Open items

| Item | Status |
|---|---|
| Desktop utility (profile editor, layout indicator) | [K8 Lighting](https://github.com/aoktyabrev/k8-lighting) v0.8.0 pre-release (Windows, English by default); accepted by owner on hardware |
| MCU deep sleep on battery | not started; needs current measurements |
| `B6 51 79` event meaning | unconfirmed; conservative handling kept |
| Flash brown-out / endurance qualification | not done |
| macOS-specific shortcuts | untested on macOS |
| Upstream PRs (see [roadmap](K8_ROADMAP.md)) | proposed, not opened |

## Working rules

- One supported target; never flash, erase physical Flash, touch the bootloader
  or the `0xFFFC` service flag from build or test tooling.
- Flash writes stay page-program-only, Cable-only, explicit; no automatic saves
  or retries; no `malloc` in firmware code.
- Keep OpenRGB protocol `0x0D` and 64-byte reports; validate untrusted lengths,
  counts and indexes before use; keep unscaled colours in
  `g_openrgb_direct_mode_colors` and draw indicators over the output only.
- Before implementing a feature, look for existing implementations upstream and
  in other K8 projects, compare, and record the sources used.
- Every change: host tests, production and diagnostic builds without warnings,
  checker PASS, then a hardware check before calling it accepted.
