#pragma once
#include <stdint.h>
#include <stdbool.h>
#define BT_CAPTURE_EARLY 4u
#define BT_CAPTURE_RECENT 8u
#define BT_CAPTURE_SLOTS (BT_CAPTURE_EARLY + BT_CAPTURE_RECENT)
/* Existing inbound codec supports complete frames of 2 or 3 bytes only.
 * Other entries explicitly describe orphan bytes, invalid frames or partials. */
enum { BT_CAPTURE_UNKNOWN=0x80, BT_CAPTURE_ORPHAN=0x81, BT_CAPTURE_TIMEOUT=0x82,
       BT_CAPTURE_RESET=0x83, BT_CAPTURE_OVERFLOW=0x84 };
typedef struct {
    uint32_t time_ms, id;
    uint8_t length, result, data[3], pins, rgb_mode, rgb_enabled;
} bt_capture_record_t;
_Static_assert(sizeof(bt_capture_record_t)==16, "capture SRAM budget");
void bt_capture_store(const uint8_t *, uint8_t length, uint8_t result, uint32_t time_ms, uint8_t pins, uint8_t rgb_mode, uint8_t rgb_enabled);
bool bt_capture_get(uint8_t slot, bt_capture_record_t *);
void bt_capture_meta(uint32_t *total, uint32_t *overwritten, uint8_t *early, uint8_t *recent);
uint32_t bt_capture_last_id(void);
