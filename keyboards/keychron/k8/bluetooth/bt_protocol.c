#include "bt_protocol.h"
#include <string.h>

static bool bytes_frame(bt_frame_t *out, uint8_t prefix, const uint8_t *p, size_t n, size_t expected) {
    if (!out || !p || n != expected || n + 1 > BT_FRAME_MAX) return false;
    memset(out, 0, sizeof(*out));
    out->length = (uint8_t)(n + 1);
    out->data[0] = prefix;
    memcpy(out->data + 1, p, n);
    return true;
}
bool bt_encode_keyboard(bt_frame_t *o, const uint8_t *p, size_t n) { return bytes_frame(o, 0xA1, p, n, 8); }
bool bt_encode_bitmap(bt_frame_t *o, const uint8_t *p, size_t n) { return bytes_frame(o, 0xA2, p, n, 15); }
bool bt_encode_consumer(bt_frame_t *o, uint16_t u) {
    /* 0x407E stores high byte at TX[1], low at TX[2]. */
    uint8_t p[] = {(uint8_t)(u >> 8), (uint8_t)u};
    return bytes_frame(o, 0xA3, p, sizeof(p), 2);
}
bool bt_encode_system(bt_frame_t *o, uint16_t u) {
    /* 0x1C1C internal A8/A9/AA -> masks 1/2/4; QMK takes HID usage. */
    uint8_t p;
    if (u == 0) p = 0;
    else if (u >= 0x81 && u <= 0x83) p = (uint8_t)(1u << (u - 0x81));
    else return false;
    return bytes_frame(o, 0xA4, &p, 1, 1);
}
uint8_t bt_map_modifiers(uint8_t mods, bool mac) {
    if (!mac) return mods;
    return (mods & 0x33u) | ((mods & 0x44u) << 1) | ((mods & 0x88u) >> 1);
}
bool bt_encode_command(bt_frame_t *o, bt_command_t command) {
    /* 0x4514, 0x3AA, 0x46AA, 0x470A, 0x458A, 0x4008 respectively.
     * See tests/k8_bluetooth/golden.json for original Unicorn vectors. */
    static const uint8_t opcodes[] = {0x81, 0x82, 0x83, 0x89, 0x74, 0x75, 0x61, 0x60};
    if ((unsigned)command >= sizeof(opcodes)) return false;
    uint8_t p[] = {0x51, opcodes[command]};
    return bytes_frame(o, 0xA6, p, 2, 2);
}
bool bt_tx_valid(const bt_frame_t *f) {
    if (!f || !f->length || f->length > BT_FRAME_MAX) return false;
    switch (f->data[0]) {
        case 0xA1: return f->length == 9;
        case 0xA2: return f->length == 16;
        case 0xA3: return f->length == 3;
        case 0xA4: return f->length == 2 && f->data[1] <= 7;
        case 0xA6:
            if (f->length != 3 || f->data[1] != 0x51) return false;
            switch (f->data[2]) {
                case 0x60: case 0x61: case 0x74: case 0x75:
                case 0x81: case 0x82: case 0x83: case 0x89: return true;
            }
    }
    return false;
}
bool bt_decode_event(const uint8_t *d, size_t n, bt_event_t *out) {
    if (!d || !out) return false;
    bt_event_t e = {0};
    if (n == 2 && d[0] == 0xB1) { e.kind = BT_EVENT_LEDS; e.value = d[1] & 7; }
    else if (n == 3 && d[0] == 0xB6) {
        e.value = d[2];
        if (d[1] == 0x5A) {
            switch (d[2]) {
                case 1: e.kind = BT_EVENT_STATUS_RED; break;
                case 2: e.kind = BT_EVENT_STATUS_BLUE; break;
                case 4: e.kind = BT_EVENT_STATUS_GREEN; break;
                case 6: e.kind = BT_EVENT_STATUS_06; break;
                case 8: e.kind = BT_EVENT_FORCE_SLEEP; break;
                case 10: e.kind = BT_EVENT_STATUS_CLEAR; break;
                case 11: e.kind = BT_EVENT_REQUEST_0B; break;
                default: return false;
            }
        } else if (d[1] == 0x51) {
            switch (d[2]) {
                case 0x76: e.kind = BT_EVENT_CONNECTED; break;
                case 0x77: e.kind = BT_EVENT_PAIRING; break;
                case 0x78: e.kind = BT_EVENT_DISCONNECTED; break;
                case 0x79: e.kind = BT_EVENT_FAILURE; break;
                default: return false;
            }
        } else return false;
    } else return false;
    *out = e;
    return true;
}
