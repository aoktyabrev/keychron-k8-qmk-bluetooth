#pragma once
#include "bt_protocol.h"
#include "bt_rx_capture.h"
/* Development diagnostics (K8_BLUETOOTH_DEBUG=yes): event ring, RX capture
 * and a 32-byte USB Feature snapshot. Production compiles these to nothing. */
#ifdef K8_BLUETOOTH_DEBUG
void bt_debug_event(uint8_t code, uint8_t value);
void bt_debug_frame(bool tx, const bt_frame_t *frame);
void bt_debug_clear_stats(void);
void bt_debug_rx_capture(const uint8_t *, uint8_t, uint8_t result, uint32_t time_ms);
void k8_bt_debug_task(uint32_t now);
#else
static inline void bt_debug_event(uint8_t code, uint8_t value) { (void)code; (void)value; }
static inline void bt_debug_frame(bool tx, const bt_frame_t *frame) { (void)tx; (void)frame; }
static inline void bt_debug_clear_stats(void) {}
static inline void bt_debug_rx_capture(const uint8_t *data, uint8_t length, uint8_t result, uint32_t time_ms) {
    (void)data; (void)length; (void)result; (void)time_ms;
}
#endif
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

