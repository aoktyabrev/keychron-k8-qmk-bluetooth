# Testing and acceptance

## Automated checks

After setting up [BUILD.md](BUILD.md):

```bash
python tests/k8/run_tests.py                     # all host tests
python tests/k8/run_tests.py --list              # test group names
python tests/k8/run_tests.py -k bt-reliability   # one group (substring match)
python util/build_k8_production.py               # production image + validation
python util/build_k8_production.py --diagnostic  # diagnostic image + validation
```

CI runs exactly these. Host tests compile the real firmware C modules with GCC,
`-Wall -Wextra -Werror` and ASan/UBSan, against small hardware stubs. They never
open a USB device or touch physical Flash.

| Group | Real code under test |
|---|---|
| `bt-core` | Bluetooth codec, queue/wrap/timeouts, routes, pairing hold, switch debounce |
| `bt-reliability`, `-debug` | QMK adapter: recovery, release barriers, slot/OS faults and re-send, Cable, USB suspend/wake (17 scenarios) |
| `bt-functional-spi`, `bt-functional`, `-debug` | SPI slave FIFO model and the full adapter: startup, pairing, HID bytes, OS mapping, absent module |
| `rgb-coexist` | SN32 RGB/matrix PWM driver with the real ANSI LED map, interleaved with SPI |
| `openrgb` | OpenRGB `0x0D` packet validation, golden replies, short/oversized packets |
| `factory-keys`, `runtime-feedback` | Fn row, OS modifiers, latched releases, indicators, idle blanking |
| `profile-*`, `stock-pg`, `office-save` | Codecs, sealed copy-on-write journal (power-cut prefixes, wrap, equal generations, dangling metadata, erase), session interlocks, UI chords |
| `bt-*` (others) | Stack probe, RAM EEPROM, boot RGB, metrics, RX capture, diagnostic wire format |
| `schemes` | Scheme JSON, plans, report framing, Direct mode index = firmware |

The build wrapper validates the ELF/BIN: USB descriptors, absence of diagnostic
and removed experimental symbols in production, no erase/unqualified Flash API,
memory layout, stack reservations and the SRAM floor, BIN/ELF correspondence.
It fails on any compiler warning.

## Hardware acceptance

Hardware acceptance is the owner's functional check on the one supported
keyboard, recorded per release in [PROJECT_STATUS.md](PROJECT_STATUS.md).
It is not an instrumental RF, brown-out or endurance measurement.

| Release | Result |
|---|---|
| v0.7.1-alpha / beta.1 | 12/12 + four profile save/restore cycles |
| beta.2 | Stage A 7/7, Stage B 6/6 |
| beta.3 | Pending: five checks listed in the release notes |

## Evidence limits

RGB read-back checks the software colour buffer, not PWM. Scripted SPI
completions are not a Cypress RF model. The modelled Flash in journal tests
reproduces program prefixes, not silicon brown-out. macOS shortcuts are untested
on macOS. See [limitations](KNOWN_LIMITATIONS.md).
