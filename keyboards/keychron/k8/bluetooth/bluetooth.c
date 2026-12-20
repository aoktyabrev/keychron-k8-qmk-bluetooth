/* SPDX-License-Identifier: GPL-2.0-or-later
 * Copyright 2026 Artem Oktyabrev
 *
 * K8 host routing: one QMK host driver in front of USB and the Cypress module.
 * Release barriers keep key-up paired with key-down across route, slot and OS
 * changes; failed slot/OS commands are re-sent a bounded number of times.
 */
#include "bluetooth.h"
#include "bt_state.h"
#include "bt_spi_sn32.h"
#include "bt_debug.h"
#include "bt_rgb_boot.h"
#include "bt_stack_probe.h"
#include "bt_usb.h"
#include "host.h"
#include "matrix.h"
#include "timer.h"
#include "action_util.h"
#include "runtime_feedback.h"
#include "factory_keys.h"
#include "ch.h"
#include <string.h>
#ifdef K8_BLUETOOTH_DEBUG
#    include "bt_metrics.h"
#endif

_Static_assert(BT_QUEUE_CAPACITY >= 4, "HID release requires a real queue");
#ifdef NKRO_ENABLE
#    error "K8 Bluetooth uses boot 6KRO reports; build with NKRO_ENABLE=no"
#endif

enum { CONTROL_SLOT = 1, CONTROL_OS = 2 };
#define STARTUP_DELAY_MS 2000u    /* module settle time before slot/OS commands */
#define CONTROL_RETRY_MS 250u     /* spacing of automatic control re-sends */
#define CONTROL_RETRY_LIMIT 3u    /* re-sends after a failure before giving up */
#define USB_WAKE_INTERVAL_MS 500u /* spacing of remote wakeup attempts */

bt_transport_t k8_bt_link;
bt_state_t k8_bt_state;
bool k8_bt_is_mac(void) { return k8_bt_state.mac; }

static struct {
    uint32_t startup_at, control_at, usb_wake_at;
    host_driver_t *usb_driver;
    uint8_t captured;        /* Fn+1..3 / Fn+B keys consumed at press */
    uint8_t control_faults;  /* CONTROL_* whose last transmission failed */
    uint8_t control_pending; /* CONTROL_* awaiting an automatic re-send */
    uint8_t control_attempts;
    bool startup_sent, usb_asleep;
    bool clean_requested, quarantine, release_requested, release_started;
} bt;
#ifdef K8_BLUETOOTH_DEBUG
uint32_t k8_bt_unsupported, k8_bt_max_scan_gap;
static volatile uint8_t debug_command;
#endif

static bool keys_up(void) {
    for (uint8_t r = 0; r < MATRIX_ROWS; ++r)
        if (matrix_get_row(r)) return false;
    return true;
}
static bool route_bluetooth(void) { return k8_bt_state.route == BT_ROUTE_CYPRESS && !k8_bt_state.switching; }
static bool route_usb(void) { return k8_bt_state.route == BT_ROUTE_USB && !k8_bt_state.switching; }

/* Slot select (A6 51 81..83) and OS mapping (A6 51 74/75) frames. */
static uint8_t control_kind(const bt_frame_t *frame) {
    if (frame->length != 3 || frame->data[0] != 0xA6 || frame->data[1] != 0x51) return 0;
    uint8_t code = frame->data[2];
    if (code >= 0x81 && code <= 0x83) return CONTROL_SLOT;
    return (code == 0x74 || code == 0x75) ? CONTROL_OS : 0;
}
/* Discard the queue and append neutral reports. A control command that was
 * still queued is re-sent later instead of being silently lost. */
static void quarantine_and_release(void) {
    for (uint8_t i = 0; i < k8_bt_link.count; ++i)
        bt.control_pending |= control_kind(&k8_bt_link.queue[(k8_bt_link.head + i) % BT_QUEUE_CAPACITY]);
    bt.clean_requested = bt.quarantine = true;
    bt_transport_release_all(&k8_bt_link);
    bt.release_requested = false;
    bt.release_started = true;
}

static void event_received(const bt_event_t *e) {
    bt_state_event(&k8_bt_state, e);
    bt_debug_event(5, (uint8_t)e->kind);
    k8_feedback_event(e);
    if (k8_bt_state.route == BT_ROUTE_CYPRESS && !bt.release_started &&
        (e->kind == BT_EVENT_CONNECTED || e->kind == BT_EVENT_DISCONNECTED || e->kind == BT_EVENT_FAILURE)) {
        bt.clean_requested = bt.quarantine = true;
        bt.release_requested = true; /* append zeros after pending control commands finish */
    }
    /* No hardware sleep/reset or automatic 51/60: purpose of request 0B remains unknown. */
}
static void submit_report(const bt_frame_t *f) {
    if (!bt_transport_submit(&k8_bt_link, f)) {
        quarantine_and_release();
        bt_debug_event(6, 0);
    }
}
static bool radio_accepts_keyboard(void) {
    /* Ungated HID admission as in the ITON driver and stock service 0x407E: a
     * disconnected notification need not prohibit a fresh report. UNKNOWN
     * (slot/startup) and the unresolved FAILURE event stay blocked. */
    return k8_bt_state.radio == BT_RADIO_CONNECTED || k8_bt_state.radio == BT_RADIO_PAIRING ||
           k8_bt_state.radio == BT_RADIO_DISCONNECTED;
}
static bool bt_reports_allowed(void) {
    return !bt.quarantine && !bt.control_faults && bt.startup_sent && route_bluetooth() && radio_accepts_keyboard();
}

/* ---- QMK host driver ---------------------------------------------------- */
static uint8_t routed_leds(void) {
    if (k8_bt_state.route == BT_ROUTE_CYPRESS) return k8_bt_state.leds;
    return bt.usb_driver->keyboard_leds();
}
static void routed_keyboard(report_keyboard_t *report) {
    if (route_usb()) {
        report_keyboard_t mapped = *report;
        mapped.mods = bt_map_modifiers(report->mods, k8_bt_state.mac);
        bt.usb_driver->send_keyboard(&mapped);
        return;
    }
    if (!bt_reports_allowed()) return;
    uint8_t raw[8] = {bt_map_modifiers(report->mods, k8_bt_state.mac), 0};
    _Static_assert(KEYBOARD_REPORT_KEYS == 6, "Bluetooth requires boot 6KRO");
    memcpy(raw + 2, report->keys, 6);
    bt_frame_t f;
    bt_encode_keyboard(&f, raw, sizeof(raw));
    submit_report(&f);
}
static void routed_consumer(uint16_t usage) {
    if (route_usb()) {
        bt.usb_driver->send_consumer(usage);
        return;
    }
    if (!bt_reports_allowed()) return;
    bt_frame_t f;
    bt_encode_consumer(&f, usage);
    submit_report(&f);
}
static void routed_system(uint16_t usage) {
    if (route_usb()) {
        bt.usb_driver->send_system(usage);
        return;
    }
    if (!bt_reports_allowed()) return;
    bt_frame_t f;
    if (bt_encode_system(&f, usage)) submit_report(&f);
#ifdef K8_BLUETOOTH_DEBUG
    else
        ++k8_bt_unsupported;
#endif
}
static void routed_mouse(report_mouse_t *r) {
    if (route_usb() && bt.usb_driver->send_mouse) bt.usb_driver->send_mouse(r);
}
static void routed_programmable(uint32_t r) {
    if (route_usb() && bt.usb_driver->send_programmable_button) bt.usb_driver->send_programmable_button(r);
}
static host_driver_t routed_driver = {routed_leds, routed_keyboard, routed_mouse, routed_system, routed_consumer, routed_programmable};
static void usb_release_all(void) {
    if (!bt.usb_driver) return;
    report_keyboard_t zero = {0};
#ifdef KEYBOARD_SHARED_EP
    zero.report_id = REPORT_ID_KEYBOARD;
#endif
    bt.usb_driver->send_keyboard(&zero);
    bt.usb_driver->send_consumer(0);
    bt.usb_driver->send_system(0);
}

/* ---- initialisation and diagnostics -------------------------------------- */
void k8_bt_init(void) {
    memset(&bt, 0, sizeof(bt));
    bt_stack_probe_init();
    bt_rgb_boot_init(); /* before enabling SPI: startup frames see this preset */
    uint32_t now = timer_read32();
    k8_feedback_init(now);
    bt_transport_init(&k8_bt_link, &bt_spi_ops, event_received);
    bt_state_init(&k8_bt_state, &k8_bt_link);
    bt.startup_at = now;
    bt_spi_init(now);
#ifdef K8_BLUETOOTH_DEBUG
    chSysLock();
    bt_metrics_init(now);
    chSysUnlock();
#endif
    bt_debug_event(0, 5); /* diagnostic protocol: functional firmware */
}
#ifdef K8_BLUETOOTH_DEBUG
void k8_bt_debug_command(const uint8_t *data, uint8_t n) {
    if (!data || (n != 4 && n != 32) || memcmp(data, "K8D", 3)) return;
    for (uint8_t i = 4; i < n; ++i)
        if (data[i]) return;
    switch (data[3]) {
        case '?':
        case 'I': /* one fixed 10s local-RGB idle test; no SPI command */
        case 'S': debug_command = data[3]; break;
    }
}
static uint8_t debug_step(uint32_t now) {
    k8_bt_max_scan_gap = bt_metrics_scan(now, bt_spi_pins());
    chSysLock(); /* written by the USB control-transfer callback */
    uint8_t cmd = debug_command;
    debug_command = 0;
    chSysUnlock();
    if (cmd == 'S') {
        chSysLock();
        bt_metrics_reset();
        chSysUnlock();
        memset(&k8_bt_link.stats, 0, sizeof(k8_bt_link.stats));
        bt_spi_clear_stats();
        bt_debug_clear_stats();
        k8_bt_unsupported = 0;
    }
    return cmd;
}
#endif

/* ---- task steps ----------------------------------------------------------- */
static void receive_step(uint32_t now) {
    bt_spi_task(now);
    uint16_t entry;
    for (uint8_t i = 0; i < 32 && bt_spi_take(&entry); ++i) {
        if (entry & 0x300) bt_transport_rx_reset(&k8_bt_link);
        if (!(entry & 0x200)) bt_transport_receive(&k8_bt_link, (uint8_t)entry, now);
    }
}
static uint8_t route_step(uint32_t now) {
    uint8_t switches = bt_state_switches(&k8_bt_state, bt_spi_pins(), now);
    bt_route_t desired = (switches & 0x80) ? BT_ROUTE_CYPRESS : BT_ROUTE_USB;
    if ((!k8_bt_state.switching && k8_bt_state.route != desired) ||
        (k8_bt_state.switching && k8_bt_state.desired != desired)) {
        if (k8_bt_state.route == BT_ROUTE_USB) usb_release_all();
        bt.clean_requested = bt.quarantine = true;
        bt.release_requested = false; /* bt_state_route owns the old-route release barrier */
        bt.release_started = k8_bt_state.route == BT_ROUTE_CYPRESS;
        bt_state_route(&k8_bt_state, desired, now);
        bt.startup_sent = false;
        bt_debug_event(7, desired);
    }
    if (bt_state_route_ready(&k8_bt_state, keys_up(), now)) {
        bt.startup_at = now;
        if (k8_bt_state.route == BT_ROUTE_CYPRESS) {
            bt.release_requested = true;
            bt.release_started = false;
        }
    }
    return switches;
}
static void release_step(void) {
    if (bt.clean_requested) {
        bt.clean_requested = false;
        clear_keyboard(); /* also resets QMK's cached consumer/system report values */
    }
    if (bt.release_requested && route_bluetooth() && !k8_bt_link.count) {
        bt_transport_release_all(&k8_bt_link);
        bt.release_requested = false;
        bt.release_started = true;
    }
    if (bt.quarantine && bt.startup_sent && !bt.control_faults && !bt.release_requested &&
        !k8_bt_state.switching && keys_up() && !k8_bt_link.count && radio_accepts_keyboard()) {
        bt.quarantine = false;
        bt.release_started = false;
    }
}
static bool host_idle(void) {
    return keys_up() && !has_anykey(keyboard_report) && !get_mods() && !get_weak_mods() && k8_factory_idle();
}
static void os_step(uint8_t switches, uint32_t now) {
    bool mac = !(switches & 0x40);
    /* Change OS only after physical and QMK reports are released and the old
     * BT queue is drained. This keeps key-up mapping paired with key-down. */
    if (!host_idle() || k8_bt_link.count) mac = k8_bt_state.mac;
    if (route_usb()) k8_bt_state.mac = mac;
    if (!route_bluetooth()) return;
    if (!bt.startup_sent && (uint32_t)(now - bt.startup_at) >= STARTUP_DELAY_MS &&
        k8_bt_link.count <= BT_QUEUE_CAPACITY - 2) {
        bt_state_command(&k8_bt_state, (bt_command_t)(BT_CMD_SLOT1 + k8_bt_state.slot - 1));
        bt_state_command(&k8_bt_state, mac ? BT_CMD_MAC : BT_CMD_WINDOWS);
        k8_bt_state.mac = mac;
        bt.startup_sent = true;
        bt.control_pending = bt.control_attempts = 0;
    } else if (bt.startup_sent && k8_bt_state.mac != mac &&
               bt_state_command(&k8_bt_state, mac ? BT_CMD_MAC : BT_CMD_WINDOWS)) {
        k8_bt_state.mac = mac;
        bt.control_pending &= (uint8_t)~CONTROL_OS; /* superseded by this explicit command */
        bt.control_attempts = 0;
    }
    bt_state_tick(&k8_bt_state, now);
}
/* Re-send a failed or dropped slot/OS command at most CONTROL_RETRY_LIMIT
 * times. Until it completes, the control barrier keeps HID blocked so keys
 * are never delivered with the wrong host slot or modifier mapping. */
static void control_retry_step(uint32_t now) {
    if (!bt.control_pending || !route_bluetooth() || !bt.startup_sent || bt.release_requested ||
        k8_bt_link.count || (uint32_t)(now - bt.control_at) < CONTROL_RETRY_MS)
        return;
    if (bt.control_attempts >= CONTROL_RETRY_LIMIT) {
        bt.control_pending = 0; /* give up: a slot key or the OS switch recovers */
        return;
    }
    ++bt.control_attempts;
    bt.control_at = now;
    if (bt.control_pending & CONTROL_SLOT)
        bt_state_command(&k8_bt_state, (bt_command_t)(BT_CMD_SLOT1 + k8_bt_state.slot - 1));
    if (bt.control_pending & CONTROL_OS) bt_state_command(&k8_bt_state, k8_bt_state.mac ? BT_CMD_MAC : BT_CMD_WINDOWS);
    bt.control_pending = 0;
}
static void transmit_step(uint32_t now) {
    uint8_t control = k8_bt_link.count ? control_kind(&k8_bt_link.queue[k8_bt_link.head]) : 0;
    bt_hw_result_t tx_result = bt_transport_task(&k8_bt_link, now);
    if (tx_result == BT_HW_FAULT && control) {
        bt.control_faults |= control;
        bt.control_pending |= control;
        bt.control_at = now;
    } else if (tx_result == BT_HW_DONE && control) {
        bt.control_faults &= (uint8_t)~control;
        if (!bt.control_faults) bt.control_attempts = 0;
    }
    /* Local TX failure is not an RF state observation. Attempt one bounded
     * neutral batch, discard stale HID and require keys-up before new input.
     * Failures within that batch must drain, not recursively refill it. */
    if (tx_result == BT_HW_FAULT && !bt.quarantine && route_bluetooth()) quarantine_and_release();
}
/* USB suspend in Cable mode: blank RGB as stock QMK does and, when the host
 * has enabled it, request remote wakeup on a key press. Never blocks. */
static void usb_power_step(uint32_t now) {
    bool suspended = route_usb() && k8_usb_suspended();
    if (suspended && !bt.usb_asleep) {
        bt.usb_asleep = true;
        bt.usb_wake_at = now - USB_WAKE_INTERVAL_MS;
        k8_usb_sleep();
    } else if (!suspended && bt.usb_asleep) {
        bt.usb_asleep = false;
        k8_usb_resume();
    }
    if (bt.usb_asleep && !keys_up() && k8_usb_wakeup_allowed() &&
        (uint32_t)(now - bt.usb_wake_at) >= USB_WAKE_INTERVAL_MS) {
        bt.usb_wake_at = now;
        k8_usb_wakeup();
    }
}

void k8_bt_task(void) {
    uint32_t now = timer_read32();
#ifdef K8_BLUETOOTH_DEBUG
    uint8_t cmd = debug_step(now);
#endif
    /* protocol_post_init overwrites host_driver AFTER keyboard_post_init_user.
     * Install at first matrix_scan_user, before key event processing. */
    if (!bt.usb_driver && host_get_driver()) {
        bt.usb_driver = host_get_driver();
        host_set_driver(&routed_driver);
    }
    receive_step(now);
    bt_stack_probe_step(); /* 8 read-only words, outside critical sections/IRQ */
    uint8_t switches = route_step(now);
    release_step();
    os_step(switches, now);
    control_retry_step(now);
    transmit_step(now);
    usb_power_step(now);
    bool feedback_bt = route_bluetooth();
    bool feedback_idle = host_idle();
    bool feedback_io_idle = !k8_bt_link.count && !k8_bt_link.rx_length;
    k8_feedback_context(feedback_bt, feedback_idle, feedback_io_idle, k8_bt_state.slot, now);
#ifdef K8_BLUETOOTH_DEBUG
    if (cmd == 'I') bt_debug_event(10, k8_feedback_test_idle(now, feedback_bt, feedback_idle && feedback_io_idle));
    k8_bt_debug_task(now);
#endif
}

bool k8_bt_process_record(uint16_t keycode, keyrecord_t *record) {
    uint8_t bit = 0, slot = 0;
    if (keycode >= KC_1 && keycode <= KC_3) {
        slot = keycode - KC_1 + 1;
        bit = 1u << (slot - 1);
    }
    if (keycode == KC_B) bit = 8;
    if (!bit) return true;
    if (!record->event.pressed && (bt.captured & bit)) {
        bt.captured &= ~bit;
        if (slot) bt_state_slot(&k8_bt_state, slot, false, timer_read32());
        return false;
    }
    if (!record->event.pressed || !k8_fn_held()) return true;
    bt.captured |= bit;
    if (route_bluetooth()) {
        if (slot) {
            quarantine_and_release(); /* release old slot BEFORE selecting another */
            bt.control_pending &= (uint8_t)~CONTROL_SLOT; /* superseded by this selection */
            bt.control_attempts = 0;
            if (bt_state_slot(&k8_bt_state, slot, true, timer_read32())) k8_feedback_slot(slot);
        } else if (bt_state_command(&k8_bt_state, BT_CMD_BATTERY))
            k8_feedback_battery_requested();
    }
    return false;
}
