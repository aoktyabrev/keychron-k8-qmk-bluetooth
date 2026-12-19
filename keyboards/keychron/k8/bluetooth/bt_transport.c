#include "bt_transport.h"
#include "bt_debug.h"
#include <string.h>
#ifdef K8_BT_RX_CAPTURE
#include "bt_rx_capture.h"
#endif

void bt_transport_init(bt_transport_t *t, const bt_hw_ops_t *hw, bt_event_callback_t cb) {
    memset(t, 0, sizeof(*t)); t->hw = hw; t->event = cb;
}
bool bt_transport_submit(bt_transport_t *t, const bt_frame_t *f) {
    if (!bt_tx_valid(f)) return false;
    if (t->count == BT_QUEUE_CAPACITY) { ++t->stats.queue_full; return false; }
    t->queue[(t->head + t->count) % BT_QUEUE_CAPACITY] = *f;
    ++t->count;
    return true;
}
static void finish(bt_transport_t *t) {
    t->head = (t->head + 1) % BT_QUEUE_CAPACITY;
    --t->count; t->active = t->waiting = false;
}
void bt_transport_rx_reset(bt_transport_t *t) {
#ifdef K8_BT_RX_CAPTURE
    if (t->rx_length) bt_debug_rx_capture(t->rx,t->rx_length,BT_CAPTURE_RESET,t->rx_since);
#endif
    t->rx_length = 0;
}
bt_hw_result_t bt_transport_task(bt_transport_t *t, uint32_t now) {
    if (t->rx_length && (uint32_t)(now - t->rx_since) >= BT_RX_TIMEOUT_MS) {
#ifdef K8_BT_RX_CAPTURE
        bt_debug_rx_capture(t->rx,t->rx_length,BT_CAPTURE_TIMEOUT,t->rx_since);
#endif
        ++t->stats.rx_timeouts; t->rx_length = 0;
    }
    if (!t->count) return BT_HW_BUSY;
#ifdef K8_BT_FUNCTIONAL
    /* Complete/expire an incoming frame before requesting a transmit direction. */
    if (t->rx_length && !t->active) return BT_HW_BUSY;
#endif
    if (!t->waiting) { t->since = now; t->waiting = true; }
    if (t->active) {
        bt_hw_result_t r = t->hw->poll();
        if (r == BT_HW_DONE) { ++t->stats.completed; bt_debug_event(2, t->queue[t->head].data[0]); finish(t); return BT_HW_DONE; }
        if (r == BT_HW_FAULT) { ++t->stats.failures; t->hw->abort(); finish(t); return BT_HW_FAULT; }
    }
    if ((uint32_t)(now - t->since) >= BT_TX_TIMEOUT_MS) {
        ++t->stats.timeouts; bt_debug_event(3, t->active); t->hw->abort(); finish(t); return BT_HW_FAULT;
    }
    if (!t->active && t->hw->start(&t->queue[t->head])) {
        t->active = true; bt_debug_frame(true, &t->queue[t->head]);
    }
    return BT_HW_BUSY;
}
void bt_transport_receive(bt_transport_t *t, uint8_t b, uint32_t now) {
    if (t->rx_length == 0 && b != 0xB1 && b != 0xB6) {
#ifdef K8_BT_RX_CAPTURE
        bt_debug_rx_capture(&b,1,BT_CAPTURE_ORPHAN,now);
#endif
        ++t->stats.malformed; return;
    }
    if (t->rx_length >= sizeof(t->rx)) {
#ifdef K8_BT_RX_CAPTURE
        bt_debug_rx_capture(t->rx,sizeof(t->rx),BT_CAPTURE_OVERFLOW,t->rx_since);
#endif
        ++t->stats.malformed; t->rx_length = 0; return;
    }
    t->rx[t->rx_length++] = b; t->rx_since = now;
    uint8_t expected = t->rx[0] == 0xB1 ? 2 : 3;
    if (t->rx_length == expected) {
        bt_event_t e;
        bt_frame_t f = {.length = expected}; memcpy(f.data, t->rx, expected);
        bt_debug_frame(false, &f);
        bool decoded = bt_decode_event(t->rx, expected, &e);
#ifdef K8_BT_RX_CAPTURE
        bt_debug_rx_capture(t->rx,expected,decoded ? (uint8_t)e.kind+1 : BT_CAPTURE_UNKNOWN,now);
#endif
        if (decoded) { ++t->stats.received; if (t->event) t->event(&e); }
        else ++t->stats.malformed;
        t->rx_length = 0;
    }
}
void bt_transport_cancel(bt_transport_t *t) {
    if (t->active) t->hw->abort();
    t->active = t->waiting = false; t->head = t->count = t->rx_length = 0;
}
void bt_transport_release_all(bt_transport_t *t) {
    bt_transport_cancel(t);
    const uint8_t zero[15] = {0}; bt_frame_t f;
    bt_encode_keyboard(&f, zero, 8); bt_transport_submit(t, &f);
    bt_encode_bitmap(&f, zero, 15); bt_transport_submit(t, &f);
    bt_encode_consumer(&f, 0); bt_transport_submit(t, &f);
    bt_encode_system(&f, 0); bt_transport_submit(t, &f);
}
