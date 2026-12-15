#pragma once
#include <stdint.h>
#include <stdbool.h>
enum { QUERY_IDLE, QUERY_TX, QUERY_RESPONSE, QUERY_CANDIDATE, QUERY_TIMEOUT, QUERY_TX_FAILED, QUERY_ABORTED };
typedef struct {
    uint32_t frame_id, time_ms, baseline_id;
    uint16_t ignored;
    uint8_t state, code;
} bt_query_diag_t;
_Static_assert(sizeof(bt_query_diag_t)==16,"query diagnostic SRAM budget");
void bt_query_start(void);
void bt_query_task(uint32_t now, bool usb_active, bool bluetooth_position);
void bt_query_rx(const uint8_t *, uint8_t length, uint8_t result, uint32_t frame_id, uint32_t now);
const bt_query_diag_t *bt_query_get(void);
