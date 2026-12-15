#pragma once
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#define BT_FRAME_MAX 16u
typedef struct { uint8_t length; uint8_t data[BT_FRAME_MAX]; } bt_frame_t;
_Static_assert(sizeof(bt_frame_t) == 17, "frame SRAM budget");

/* Only this allowlist is encodable: no reset, sleep-setting or raw command API. */
typedef enum {
    BT_CMD_SLOT1, BT_CMD_SLOT2, BT_CMD_SLOT3, BT_CMD_PAIR,
    BT_CMD_MAC, BT_CMD_WINDOWS, BT_CMD_BATTERY, BT_CMD_REPLY_0B
} bt_command_t;
typedef enum {
    BT_EVENT_LEDS, BT_EVENT_STATUS_RED, BT_EVENT_STATUS_BLUE, BT_EVENT_STATUS_GREEN,
    BT_EVENT_STATUS_06, BT_EVENT_FORCE_SLEEP, BT_EVENT_STATUS_CLEAR, BT_EVENT_REQUEST_0B,
    BT_EVENT_CONNECTED, BT_EVENT_PAIRING, BT_EVENT_DISCONNECTED, BT_EVENT_FAILURE
} bt_event_kind_t;
typedef struct { bt_event_kind_t kind; uint8_t value; } bt_event_t;

/* Sources: stock 0x407E/0x1C1C. Canonical report excludes QMK report ID. */
bool bt_encode_keyboard(bt_frame_t *out, const uint8_t *report, size_t length);
bool bt_encode_bitmap(bt_frame_t *out, const uint8_t *bitmap, size_t length);
bool bt_encode_consumer(bt_frame_t *out, uint16_t usage);
bool bt_encode_system(bt_frame_t *out, uint16_t usage);
bool bt_encode_command(bt_frame_t *out, bt_command_t command);
uint8_t bt_map_modifiers(uint8_t mods, bool mac); /* stock 0x294A: Alt/GUI swaps */
bool bt_tx_valid(const bt_frame_t *frame);
/* 0x407E: exact length; output unchanged on rejection. */
bool bt_decode_event(const uint8_t *data, size_t length, bt_event_t *event);
