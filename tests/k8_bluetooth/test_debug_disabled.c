/* SPDX-License-Identifier: GPL-2.0-or-later
 * Copyright 2026 Artem Oktyabrev */
#include "bt_debug.h"
#include <assert.h>
#include <string.h>

int main(void) {
    const bt_frame_t original = {3, {0xA1, 0, 4}};
    bt_frame_t frame = original;
    bt_debug_event(1, 4);
    bt_debug_frame(true, &frame);
    bt_debug_frame(false, &frame);
    bt_debug_frame(false, 0);
#ifdef K8_BT_DIAGNOSTICS_V2
    bt_debug_clear_stats();
#endif
#ifdef K8_BT_RX_CAPTURE
    bt_debug_rx_capture(frame.data, frame.length, 4, 1000);
    bt_debug_rx_capture(0, 0, 0, 0);
#endif
    assert(memcmp(&frame, &original, sizeof frame) == 0);
    return 0;
}
