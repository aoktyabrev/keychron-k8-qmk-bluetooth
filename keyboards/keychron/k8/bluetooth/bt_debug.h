#pragma once
#include "bt_protocol.h"
void bt_debug_event(uint8_t code, uint8_t value);
void bt_debug_frame(bool tx, const bt_frame_t *frame);
struct bt_debug_context;
void k8_bt_debug_command(const uint8_t *data, uint8_t length);
void k8_bt_debug_get_report(uint8_t data[32]);
/* HID Feature (type 3), report ID 0, exact interface and bounded transfer.
 * GET accepts lengths 1..33 (HIDAPI may count the implicit ID byte);
 * SET must contain a complete 32-byte wire report. */
static inline bool k8_bt_debug_setup_match(const uint8_t p[8], uint8_t interface, bool set) {
    return p && p[0] == (set ? 0x21 : 0xA1) && p[1] == (set ? 9 : 1) &&
           p[2] == 0 && p[3] == 3 && p[4] == interface && p[5] == 0 && p[7] == 0 &&
           (set ? p[6] == 32 : (p[6] > 0 && p[6] <= 33));
}

#ifdef K8_BT_DIAGNOSTICS_V2
void bt_debug_clear_stats(void);
#endif

#ifdef K8_BT_RX_CAPTURE
void bt_debug_rx_capture(const uint8_t *, uint8_t, uint8_t result, uint32_t time_ms);
#endif
