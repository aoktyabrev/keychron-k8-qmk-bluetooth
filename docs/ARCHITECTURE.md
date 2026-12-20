# Architecture

## Layers

| Layer | Location | Role |
|---|---|---|
| QMK / SonixQMK base | `quantum/`, `tmk_core/`, `drivers/led/sn32/` | Matrix scan inside the RGB PWM interrupt, USB, OpenRGB `0x0D` |
| Keyboard | `keyboards/keychron/k8/` | Matrix/LED maps, linker script, board config |
| Bluetooth | `keyboards/keychron/k8/bluetooth/` | Cypress transport and HID routing |
| Custom keymap | `keyboards/keychron/k8/keymaps/custom/` | Factory Fn controls, indicators, profiles |
| Contrib fork | `lib/chibios-contrib` | SN32 USB low-level fixes |

## Bluetooth

The Cypress module is the SPI master; the SN32 runs SPI slave with a
priority-0 interrupt (`bt_spi_sn32.c`) that never calls the RTOS. Foreground
code shares state with it only inside PRIMASK critical sections.

`bluetooth.c` replaces QMK's host driver after start-up and routes each report
to USB or to the module according to the physical switch. `k8_bt_task()` runs
once per matrix scan in fixed steps:

1. **receive** — drain the SPI RX ring into the frame parser (`bt_transport.c`).
2. **route** — debounce the Cable/BT and OS switches; a change starts a release
   barrier on the old route.
3. **release** — after faults or route changes send one finite batch of neutral
   reports, then wait for physical keys up before fresh input.
4. **os** — apply a deferred Windows/Mac change once keys and reports are idle.
5. **control re-send** — a failed or discarded slot/OS command is re-sent up to
   three times, 250 ms apart.
6. **transmit** — advance the 6-frame queue; one frame on the wire at a time.
7. **USB power** — on Cable, follow host suspend/resume and request remote wakeup.

`bt_state.c` holds radio state, slot selection and the pairing hold;
`bt_protocol.c` encodes/decodes frames. The QMK EEPROM interface is RAM-backed
(`bt_eeprom_ram.c`), so QMK never writes Flash.

## Lighting

OpenRGB RAW HID validates every packet before changing the unscaled 87-colour
Direct buffer `g_openrgb_direct_mode_colors`. Universal brightness scales only
the output. Indicators (Bluetooth channel, battery, profile result, idle) are
drawn over the output and never edit that buffer.

## Profiles

```text
0xF000 ┌───────────────────────────────┐
       │ 6 positions × 384 B            │  5 data pages + 1 seal page each
0xF900 ├───────────────────────────────┤
       │ 4 × 64 B active-slot metadata  │
0xFA00 └───────────────────────────────┘
```

A save encodes colours and RGB settings (`profile_v2.c`), writes a fresh
position (data first, seal last) and then a metadata page naming the active slot
(`profile_journal.c`). Writes use page programming only (`stock_pg.c`), never
page or mass erase; each page is read back. A session (`profile_session.c`)
requires Cable, released keys, an idle SPI link and stack margin, stops SPI and
PWM, and restores them afterwards. The newest four records are protected.

Mount trusts only sealed records; equal generations are ordered by position and
half-range wrap is refused. The erase chord invalidates seals and metadata with
the same primitive.

## Diagnostics

`K8_BLUETOOTH_DEBUG=yes` adds Bluetooth metrics, RX capture and a USB Feature
report on the RAW interface (`bt_debug.c`, `bt_metrics.c`, `bt_rx_capture.c`).
Production contains none of them; `util/check_k8_production.py` enforces that.

See [BUILD.md](BUILD.md) for the memory map and [BLUETOOTH.md](BLUETOOTH.md)
for user-visible behavior.
