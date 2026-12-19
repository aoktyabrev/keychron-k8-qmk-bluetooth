#include "bluetooth.h"
#include "bt_state.h"
#include "bt_spi_sn32.h"
#include "bt_debug.h"
#include "host.h"
#include "matrix.h"
#include "timer.h"
#include <string.h>
#ifdef K8_STATUS_POWER
#include "runtime_feedback.h"
#endif
#ifdef K8_FACTORY_KEYS
#include "factory_keys.h"
#include "action_util.h"
#endif
#ifdef K8_BT_RX_CAPTURE
#include "bt_rgb_boot.h"
#endif
#ifdef K8_BT_C1
#include "bt_c1.h"
#ifdef K8_BT_C3
#include "bt_query.h"
#include "bt_stack_probe.h"
#endif
#ifdef K8_BT_RGB_TX_LOAD
#include "bt_rgb_load.h"
#endif
#ifndef K8_BT_HOST_TEST
#include "usb_main.h"
#endif
static uint8_t c1_reported_status;
static uint32_t c1_reported_id;
static bool c1_usb_active(void) {
#ifdef K8_BT_HOST_TEST
    extern bool bt_c1_test_usb_active;
    return bt_c1_test_usb_active;
#else
    chSysLock(); bool active = usbGetDriverStateI(&USB_DRIVER)==USB_ACTIVE; chSysUnlock();
    return active;
#endif
}
#endif
#ifdef K8_BT_FUNCTIONAL
#include "bt_stack_probe.h"
_Static_assert(BT_QUEUE_CAPACITY >= 4, "functional HID release requires a real queue");
#endif
#ifdef K8_BT_DIAGNOSTICS_V2
#include "bt_metrics.h"
#include "ch.h"
#endif
#if K8_BLUETOOTH_STAGE >= 5 && defined(NKRO_ENABLE)
#    error "K8 alpha E requires NKRO_ENABLE=no; translating QMK NKRO into the stock bitmap is not enabled"
#endif

bt_transport_t k8_bt_link;
bt_state_t k8_bt_state;
#ifdef K8_FACTORY_KEYS
bool k8_bt_is_mac(void) { return k8_bt_state.mac; }
#endif
uint32_t k8_bt_unsupported, k8_bt_max_scan_gap;
static uint32_t previous_task, startup_at;
static uint8_t captured;
static volatile uint8_t debug_command;
static bool software_off, startup_sent;
#if K8_BLUETOOTH_STAGE >= 5
static bool clean_requested, quarantine, release_requested, release_started;
static uint8_t control_faults;
static host_driver_t *usb_driver;
#endif

#if K8_BLUETOOTH_STAGE >= 3
static bool keys_up(void) {
    for (uint8_t r = 0; r < MATRIX_ROWS; ++r) if (matrix_get_row(r)) return false;
    return true;
}
#endif
static void event_received(const bt_event_t *e) {
    bt_state_event(&k8_bt_state, e); bt_debug_event(5, (uint8_t)e->kind);
#ifdef K8_STATUS_POWER
    k8_feedback_event(e);
#elif defined(K8_FACTORY_KEYS)
    if (e->kind == BT_EVENT_STATUS_RED || e->kind == BT_EVENT_STATUS_BLUE || e->kind == BT_EVENT_STATUS_GREEN)
        k8_factory_status(e->value);
#endif
#if K8_BLUETOOTH_STAGE >= 5
    if (k8_bt_state.route == BT_ROUTE_CYPRESS && !release_started &&
        (e->kind == BT_EVENT_CONNECTED || e->kind == BT_EVENT_DISCONNECTED || e->kind == BT_EVENT_FAILURE)) {
        clean_requested = quarantine = true;
        release_requested = true; /* append zeros after pending control commands finish */
    }
#endif
    /* No hardware sleep/reset or automatic 51/60: purpose of request 0B remains unknown. */
}
#if K8_BLUETOOTH_STAGE >= 5
static void submit_report(const bt_frame_t *f) {
    if (!bt_transport_submit(&k8_bt_link, f)) {
        clean_requested = quarantine = true;
        bt_transport_release_all(&k8_bt_link);
        release_started = true;
        release_requested = false;
        bt_debug_event(6, 0);
    }
}
static bool radio_accepts_keyboard(void) {
#ifdef K8_BT_FUNCTIONAL
    /* Adapt the ungated HID admission used by Goya's ITON driver and stock
     * service 0x407E. A disconnected notification need not prohibit a fresh
     * report; it does not prove RF reconnection/wake. Keep UNKNOWN (slot/startup)
     * and the unresolved FAILURE event blocked, plus all local barriers below. */
    if (k8_bt_state.radio==BT_RADIO_PAIRING || k8_bt_state.radio==BT_RADIO_DISCONNECTED) return true;
#endif
    return k8_bt_state.radio==BT_RADIO_CONNECTED;
}
static bool bt_reports_allowed(void) {
    return !k8_bt_state.switching && !quarantine && !control_faults && startup_sent &&
           k8_bt_state.route == BT_ROUTE_CYPRESS && radio_accepts_keyboard();
}
/* Failed slot/OS commands can leave the module on the old target/mapping.
 * Only successful local completion of the corresponding explicit command
 * clears that uncertainty; it is not proof of a Cypress wire-level ACK. */
static uint8_t control_barrier(const bt_frame_t *frame) {
    if (frame->length != 3 || frame->data[0] != 0xA6 || frame->data[1] != 0x51) return 0;
    uint8_t code = frame->data[2];
    if (code >= 0x81 && code <= 0x83) return 1;
    return (code == 0x74 || code == 0x75) ? 2 : 0;
}
static bool usb_reports_allowed(void) { return !k8_bt_state.switching && k8_bt_state.route == BT_ROUTE_USB; }
static uint8_t routed_leds(void) {
    if (k8_bt_state.route == BT_ROUTE_CYPRESS) return k8_bt_state.leds;
    return usb_driver->keyboard_leds();
}
static void routed_keyboard(report_keyboard_t *report) {
    if (usb_reports_allowed()) {
#ifdef K8_FACTORY_KEYS
        report_keyboard_t mapped = *report;
        mapped.mods = bt_map_modifiers(report->mods, k8_bt_state.mac);
        usb_driver->send_keyboard(&mapped);
#else
        usb_driver->send_keyboard(report);
#endif
        return;
    }
    if (!bt_reports_allowed()) return;
    uint8_t raw[8] = {bt_map_modifiers(report->mods, k8_bt_state.mac), 0};
    _Static_assert(KEYBOARD_REPORT_KEYS == 6, "alpha E requires boot 6KRO");
    memcpy(raw + 2, report->keys, 6);
    bt_frame_t f; bt_encode_keyboard(&f, raw, sizeof(raw)); submit_report(&f);
}
static void routed_consumer(uint16_t usage) {
    if (usb_reports_allowed()) { usb_driver->send_consumer(usage); return; }
    if (!bt_reports_allowed()) return;
    bt_frame_t f; bt_encode_consumer(&f, usage); submit_report(&f);
}
static void routed_system(uint16_t usage) {
    if (usb_reports_allowed()) { usb_driver->send_system(usage); return; }
    if (!bt_reports_allowed()) return;
    bt_frame_t f;
    if (bt_encode_system(&f, usage)) submit_report(&f); else ++k8_bt_unsupported;
}
static void routed_mouse(report_mouse_t *r) { if (usb_reports_allowed() && usb_driver->send_mouse) usb_driver->send_mouse(r); }
static void routed_programmable(uint32_t r) {
    if (usb_reports_allowed() && usb_driver->send_programmable_button) usb_driver->send_programmable_button(r);
}
static host_driver_t routed_driver = {routed_leds, routed_keyboard, routed_mouse, routed_system, routed_consumer, routed_programmable};
static void usb_release_all(void) {
    if (!usb_driver) return;
    report_keyboard_t zero = {0};
#ifdef KEYBOARD_SHARED_EP
    zero.report_id = REPORT_ID_KEYBOARD;
#endif
    usb_driver->send_keyboard(&zero); usb_driver->send_consumer(0); usb_driver->send_system(0);
}
#endif

void k8_bt_init(void) {
#if defined(K8_BT_C3) || defined(K8_BT_FUNCTIONAL)
    bt_stack_probe_init();
#endif
#ifdef K8_BT_RX_CAPTURE
    bt_rgb_boot_init(); /* before enabling SPI: startup frames see this preset */
#endif
    uint32_t now = timer_read32();
#ifdef K8_STATUS_POWER
    k8_feedback_init(now);
#endif
    bt_transport_init(&k8_bt_link, &bt_spi_ops, event_received);
    bt_state_init(&k8_bt_state, &k8_bt_link);
    previous_task = startup_at = now; bt_spi_init(now);
#ifdef K8_BT_DIAGNOSTICS_V2
    chSysLock(); bt_metrics_init(now); chSysUnlock();
#endif
    bt_debug_event(0, K8_BLUETOOTH_STAGE);
}
void k8_bt_debug_command(const uint8_t *data, uint8_t n) {
    if (!data || (n != 4 && n != 32) || memcmp(data, "K8D", 3)) return;
    for (uint8_t i = 4; i < n; ++i) if (data[i]) return;
    switch (data[3]) { case '?':
#ifdef K8_STATUS_POWER
    case 'I': /* one fixed 10s local-RGB idle test; no SPI command */
#endif
#ifdef K8_BT_C1
    case 'Q': /* fixed Fn+B status request only; no reinit/off/on during C1 */
#elif !defined(K8_BT_FUNCTIONAL)
    case 'R': case '0': case '1':
#endif
#ifdef K8_BT_DIAGNOSTICS_V2
    case 'S':
#endif
#ifdef K8_BT_C1
        if (!debug_command) debug_command = data[3];
#else
        debug_command = data[3];
#endif
        break;
    }
}
void k8_bt_task(void) {
    uint32_t now = timer_read32();
#ifdef K8_BT_DIAGNOSTICS_V2
    k8_bt_max_scan_gap = bt_metrics_scan(now, bt_spi_pins());
#else
    uint32_t gap = now - previous_task; previous_task = now;
    if (gap > k8_bt_max_scan_gap) k8_bt_max_scan_gap = gap;
#endif
#if K8_BLUETOOTH_STAGE >= 5
    /* protocol_post_init overwrites host_driver AFTER keyboard_post_init_user.
     * Install at first matrix_scan_user, before key event processing. */
    if (!usb_driver && host_get_driver()) { usb_driver = host_get_driver(); host_set_driver(&routed_driver); }
#endif
    uint8_t cmd = debug_command; debug_command = 0;
#ifdef K8_BT_C1
    bool usb_active=c1_usb_active();
    bt_spi_c1_task(now,usb_active);
#ifdef K8_BT_C3
    bt_query_task(now,usb_active,(bt_spi_pins()&0x80)!=0);
#endif
    if (cmd=='Q' && bt_spi_c1_request(now,usb_active,!k8_bt_link.rx_length,!bt_rgb_boot_enabled())) {
#ifdef K8_BT_RGB_TX_LOAD
        bt_load_start(now,bt_rgb_boot_mode(),bt_rgb_boot_enabled());
#endif
#ifdef K8_BT_C3
        bt_query_start();
#endif
        const bt_frame_t fixed={3,{0xA6,0x51,0x61}};
        bt_debug_frame(true,&fixed);
    }
    bt_c1_diag_t c1; bt_spi_c1_diag(&c1);
    if (c1.request_id!=c1_reported_id) { c1_reported_id=c1.request_id; c1_reported_status=C1_NEVER; }
    if (c1.status!=c1_reported_status) {
        if (c1.status==C1_COMPLETE) ++k8_bt_link.stats.completed;
        else if (c1.status==C1_TIMEOUT) ++k8_bt_link.stats.timeouts;
        else if (c1.status==C1_ABORTED || c1.status==C1_ERROR) ++k8_bt_link.stats.failures;
        c1_reported_status=c1.status;
    }
#endif
#ifdef K8_BT_DIAGNOSTICS_V2
    if (cmd == 'S') {
        chSysLock(); bt_metrics_reset(); chSysUnlock();
        memset(&k8_bt_link.stats, 0, sizeof(k8_bt_link.stats));
        bt_spi_clear_stats(); bt_debug_clear_stats(); k8_bt_unsupported = 0;
    }
#endif
    if (cmd == '0') software_off = true;
    if (cmd == '1') { software_off = false; bt_spi_reinit(now); }
    if (cmd == 'R' && !software_off) {
        bt_transport_cancel(&k8_bt_link); bt_spi_reinit(now); startup_sent = false; startup_at = now;
#if K8_BLUETOOTH_STAGE >= 5
        k8_bt_state.radio = BT_RADIO_UNKNOWN; clean_requested = quarantine = true; release_requested = true;
        release_started = false;
#endif
    }
    bt_spi_task(now);
    uint16_t entry;
    for (uint8_t i = 0; i < 32 && bt_spi_take(&entry); ++i) {
        if (entry & 0x300) bt_transport_rx_reset(&k8_bt_link);
        if (!(entry & 0x200)) bt_transport_receive(&k8_bt_link, (uint8_t)entry, now);
    }
#if defined(K8_BT_C3) || defined(K8_BT_FUNCTIONAL)
    bt_stack_probe_step(); /* 8 read-only words, outside critical sections/IRQ */
#endif
#ifdef K8_BT_RGB_TX_LOAD
    bt_load_task(now,bt_rgb_boot_mode(),bt_rgb_boot_enabled(),usb_active,(bt_spi_pins()&0x80)!=0);
#endif
#if K8_BLUETOOTH_STAGE >= 3
    uint8_t switches = bt_state_switches(&k8_bt_state, bt_spi_pins(), now);
    bt_route_t desired = software_off ? BT_ROUTE_OFF : ((switches & 0x80) ? BT_ROUTE_CYPRESS : BT_ROUTE_USB);
    /* Physical Off cannot be inferred from a two-state D5 signal. Soft Off is diagnostic only. */
    if ((!k8_bt_state.switching && k8_bt_state.route != desired) ||
        (k8_bt_state.switching && k8_bt_state.desired != desired)) {
#    if K8_BLUETOOTH_STAGE >= 5
        if (k8_bt_state.route == BT_ROUTE_USB) usb_release_all();
        clean_requested = quarantine = true;
        release_requested = false; /* bt_state_route owns the old-route release barrier */
        release_started = k8_bt_state.route == BT_ROUTE_CYPRESS;
#    endif
        bt_state_route(&k8_bt_state, desired, now); startup_sent = false;
        bt_debug_event(7, desired);
    }
    if (bt_state_route_ready(&k8_bt_state, keys_up(), now)) {
        startup_at = now;
        if (k8_bt_state.route == BT_ROUTE_OFF) bt_spi_off();
#if K8_BLUETOOTH_STAGE >= 5
        if (k8_bt_state.route == BT_ROUTE_CYPRESS) {
            release_requested = true; release_started = false;
        }
#endif
    }
#else
    if (software_off) bt_spi_off();
#endif
#if K8_BLUETOOTH_STAGE >= 5
    if (clean_requested) {
        clean_requested = false;
        clear_keyboard(); /* also resets QMK's cached consumer/system report values */
    }
    if (release_requested && !k8_bt_state.switching && k8_bt_state.route == BT_ROUTE_CYPRESS && !k8_bt_link.count) {
        bt_transport_release_all(&k8_bt_link); release_requested = false; release_started = true;
    }
    if (quarantine && startup_sent && !control_faults && !release_requested &&
        !k8_bt_state.switching && keys_up() && !k8_bt_link.count &&
        radio_accepts_keyboard()) { quarantine = false; release_started = false; }
#endif
#if K8_BLUETOOTH_STAGE >= 4
    bool mac = !(switches & 0x40);
#ifdef K8_FACTORY_KEYS
    /* Change OS only after physical and QMK reports are released and the old
     * BT queue is drained. This keeps key-up mapping paired with key-down. */
    if (!keys_up() || has_anykey(keyboard_report) || get_mods() || get_weak_mods() || !k8_factory_idle() || k8_bt_link.count)
        mac = k8_bt_state.mac;
    if (k8_bt_state.route == BT_ROUTE_USB && !k8_bt_state.switching) k8_bt_state.mac = mac;
#endif
    if (k8_bt_state.route == BT_ROUTE_CYPRESS && !k8_bt_state.switching && !software_off) {
        if (!startup_sent && (uint32_t)(now - startup_at) >= 2000 && k8_bt_link.count <= BT_QUEUE_CAPACITY - 2) {
            bt_state_command(&k8_bt_state, (bt_command_t)(BT_CMD_SLOT1 + k8_bt_state.slot - 1));
            bt_state_command(&k8_bt_state, mac ? BT_CMD_MAC : BT_CMD_WINDOWS);
            k8_bt_state.mac = mac; startup_sent = true;
        } else if (startup_sent && k8_bt_state.mac != mac &&
                   bt_state_command(&k8_bt_state, mac ? BT_CMD_MAC : BT_CMD_WINDOWS)) k8_bt_state.mac = mac;
        bt_state_tick(&k8_bt_state, now);
    }
#endif
#if K8_BLUETOOTH_STAGE >= 5
    uint8_t control = k8_bt_link.count ? control_barrier(&k8_bt_link.queue[k8_bt_link.head]) : 0;
#endif
    bt_hw_result_t tx_result = BT_HW_BUSY;
    if (!software_off || (k8_bt_state.switching && k8_bt_state.route == BT_ROUTE_CYPRESS))
        tx_result = bt_transport_task(&k8_bt_link, now);
#if K8_BLUETOOTH_STAGE >= 5
    if (tx_result == BT_HW_FAULT) control_faults |= control;
    else if (tx_result == BT_HW_DONE) control_faults &= (uint8_t)~control;
    /* Local TX failure is not an RF state observation. Attempt one bounded
     * neutral batch, discard stale HID and require keys-up before new input.
     * Failures within that batch must drain, not recursively refill it. */
    if (tx_result == BT_HW_FAULT && !quarantine && !k8_bt_state.switching &&
        k8_bt_state.route == BT_ROUTE_CYPRESS) {
        clean_requested = quarantine = true;
        bt_transport_release_all(&k8_bt_link); release_requested = false; release_started = true;
    }
#else
    (void)tx_result;
#endif
#ifdef K8_STATUS_POWER
    bool feedback_bt = k8_bt_state.route == BT_ROUTE_CYPRESS && !k8_bt_state.switching;
    bool feedback_idle = keys_up() && !has_anykey(keyboard_report) && !get_mods() && !get_weak_mods() &&
                         k8_factory_idle();
    bool feedback_io_idle = !k8_bt_link.count && !k8_bt_link.rx_length;
    k8_feedback_context(feedback_bt, feedback_idle, feedback_io_idle, k8_bt_state.slot, now);
    if (cmd == 'I') bt_debug_event(10, k8_feedback_test_idle(now, feedback_bt, feedback_idle && feedback_io_idle));
#endif
#ifdef K8_BLUETOOTH_DEBUG
    void k8_bt_debug_task(uint32_t now);
    k8_bt_debug_task(now);
#endif
}
bool k8_bt_process_record(uint16_t keycode, keyrecord_t *record) {
    (void)keycode; /* stage 1/2 retain every key on the normal USB path */
    uint8_t bit = 0, slot = 0;
#if K8_BLUETOOTH_STAGE >= 4
    if (keycode >= KC_1 && keycode <= KC_3) { slot = keycode - KC_1 + 1; bit = 1u << (slot - 1); }
#endif
#if K8_BLUETOOTH_STAGE >= 3
    if (keycode == KC_B) bit = 8;
#endif
    if (!bit) return true;
    if (!record->event.pressed && (captured & bit)) {
        captured &= ~bit;
        if (slot) bt_state_slot(&k8_bt_state, slot, false, timer_read32());
        return false;
    }
    if (!record->event.pressed || !(layer_state & (1u << 1))) return true;
    captured |= bit;
    if (k8_bt_state.route == BT_ROUTE_CYPRESS && !k8_bt_state.switching) {
        if (slot) {
#if K8_BLUETOOTH_STAGE >= 5
            bt_transport_release_all(&k8_bt_link); /* release old slot BEFORE selecting another */
            clean_requested = quarantine = true; release_requested = false; release_started = true;
#endif
#ifdef K8_STATUS_POWER
            if (bt_state_slot(&k8_bt_state, slot, true, timer_read32())) k8_feedback_slot(slot);
#else
            bt_state_slot(&k8_bt_state, slot, true, timer_read32());
#endif
        }
#ifdef K8_STATUS_POWER
        else if (bt_state_command(&k8_bt_state, BT_CMD_BATTERY)) k8_feedback_battery_requested();
#else
        else bt_state_command(&k8_bt_state, BT_CMD_BATTERY);
#endif
    }
    return false;
}
