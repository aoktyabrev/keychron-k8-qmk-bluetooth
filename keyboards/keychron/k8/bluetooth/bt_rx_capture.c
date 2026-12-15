/* Foreground only. Preserve first four records until MCU reboot, rotate last8.
 * Never consume on publication: early frames survive delayed USB enumeration.
 * Overwrite count refers to the RAM history, not physical SPI byte loss. */
#include "bt_rx_capture.h"
#include <string.h>
static bt_capture_record_t records[BT_CAPTURE_SLOTS];
static uint32_t total, overwritten;
static uint8_t early_count, recent_count, next_recent;
uint32_t bt_capture_last_id(void) { return total; }
void bt_capture_store(const uint8_t *data, uint8_t length, uint8_t result, uint32_t now, uint8_t pins, uint8_t mode, uint8_t enabled) {
    if (!data || !length || length>3) return;
    uint8_t slot;
    if (early_count<BT_CAPTURE_EARLY) slot=early_count++;
    else {
        slot=BT_CAPTURE_EARLY+next_recent;
        next_recent=(next_recent+1)%BT_CAPTURE_RECENT;
        if (recent_count<BT_CAPTURE_RECENT) ++recent_count;
        else if (overwritten!=UINT32_MAX) ++overwritten;
    }
    bt_capture_record_t r={.time_ms=now,.id=++total,.length=length,.result=result,.pins=pins,.rgb_mode=mode,.rgb_enabled=enabled};
    memcpy(r.data,data,length); records[slot]=r;
}
bool bt_capture_get(uint8_t slot, bt_capture_record_t *out) {
    if (!out || slot>=BT_CAPTURE_SLOTS) return false;
    if (slot<BT_CAPTURE_EARLY) { if (slot>=early_count) return false; }
    else if ((uint8_t)(slot-BT_CAPTURE_EARLY)>=recent_count) return false;
    *out=records[slot];return true;
}
void bt_capture_meta(uint32_t *t, uint32_t *lost, uint8_t *early, uint8_t *recent) {
    *t=total;*lost=overwritten;*early=early_count;*recent=recent_count;
}
