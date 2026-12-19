#pragma once
#include "bt_protocol.h"
#if defined(K8_BT_FUNCTIONAL)
#define BT_QUEUE_CAPACITY 6u /* four release frames plus slot and OS control */
#elif defined(K8_BT_C3)
/* C3 never submits generic TX. Keep one bounded sentinel slot for the shared
 * type/functions; the linker audit rejects any reachable generic producer. */
#define BT_QUEUE_CAPACITY 1u
#else
#define BT_QUEUE_CAPACITY 8u
#endif
#define BT_TX_TIMEOUT_MS 100u /* stock 0x4884: 200 nominal 0.5 ms ticks */
#define BT_RX_TIMEOUT_MS 100u /* experimental parser recovery policy, not a measured bus gap */
typedef enum { BT_HW_BUSY, BT_HW_DONE, BT_HW_FAULT } bt_hw_result_t;
typedef struct {
    bool (*start)(const bt_frame_t *);
    bt_hw_result_t (*poll)(void);
    void (*abort)(void);
} bt_hw_ops_t;
typedef struct {
    uint32_t completed, received, timeouts, malformed, rx_timeouts, queue_full, failures;
} bt_link_stats_t;
typedef void (*bt_event_callback_t)(const bt_event_t *);
typedef struct {
    bt_frame_t queue[BT_QUEUE_CAPACITY];
    bt_link_stats_t stats;
    const bt_hw_ops_t *hw;
    bt_event_callback_t event;
    uint32_t since, rx_since;
    uint8_t head, count, rx_length, rx[3];
    bool active, waiting;
} bt_transport_t;
void bt_transport_init(bt_transport_t *, const bt_hw_ops_t *, bt_event_callback_t);
bool bt_transport_submit(bt_transport_t *, const bt_frame_t *);
/* One foreground step: DONE/FAULT denotes a frame completed/failed on this
 * call, including timeout. Independent of resettable/wrapping diagnostics. */
bt_hw_result_t bt_transport_task(bt_transport_t *, uint32_t now);
void bt_transport_receive(bt_transport_t *, uint8_t byte, uint32_t now);
void bt_transport_rx_reset(bt_transport_t *);
void bt_transport_cancel(bt_transport_t *);
void bt_transport_release_all(bt_transport_t *); /* clear old queue and insert four zero reports */
