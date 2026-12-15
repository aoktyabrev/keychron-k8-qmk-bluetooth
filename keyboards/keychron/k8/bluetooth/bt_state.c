#include "bt_state.h"
#include <string.h>

void bt_state_init(bt_state_t *s, bt_transport_t *t) {
    memset(s, 0, sizeof(*s)); s->link = t; s->slot = 1;
}
bool bt_state_command(bt_state_t *s, bt_command_t c) {
    bt_frame_t f;
    return bt_encode_command(&f, c) && bt_transport_submit(s->link, &f);
}
bool bt_state_slot(bt_state_t *s, uint8_t slot, bool down, uint32_t now) {
    if (slot < 1 || slot > 3 || s->route != BT_ROUTE_CYPRESS || s->switching) return false;
    if (!down) { if (s->held == slot) { s->held = 0; s->retries = 0; } return true; }
    if (!bt_state_command(s, (bt_command_t)(BT_CMD_SLOT1 + slot - 1))) return false;
    s->slot = slot; s->held = slot; s->retries =
#ifdef K8_BT_FUNCTIONAL
        1; /* one pairing request per explicit hold, no automatic RF retry */
#else
        3;
#endif
    s->hold_since = now; s->retry_since = now;
    s->radio = BT_RADIO_UNKNOWN;
    return true;
}
void bt_state_event(bt_state_t *s, const bt_event_t *e) {
    s->last_event = (uint8_t)e->kind + 1;
    switch (e->kind) {
        case BT_EVENT_LEDS: s->leds = e->value; break;
        case BT_EVENT_STATUS_RED: case BT_EVENT_STATUS_BLUE: case BT_EVENT_STATUS_GREEN: s->battery_status = e->value; break;
        case BT_EVENT_CONNECTED: s->radio = BT_RADIO_CONNECTED; s->retries = 0; break;
        case BT_EVENT_PAIRING: s->radio = BT_RADIO_PAIRING; s->retries = 0; break;
        case BT_EVENT_DISCONNECTED: s->radio = BT_RADIO_DISCONNECTED; s->leds = 0; break;
        case BT_EVENT_FAILURE: s->radio = BT_RADIO_FAILURE; break;
        /* FORCE_SLEEP and status/0B events are observable; power and unknown commands stay disabled. */
        default: break;
    }
}
void bt_state_tick(bt_state_t *s, uint32_t now) {
    /* 0x2640/0x3AA: nominal 3s hold, then 300ms retry; not a Cypress timing guarantee. */
    if (s->route != BT_ROUTE_CYPRESS || s->switching || !s->held || !s->retries) return;
    if ((uint32_t)(now - s->hold_since) < 3000 || (uint32_t)(now - s->retry_since) < 300) return;
    if (bt_state_command(s, BT_CMD_PAIR)) { --s->retries; s->retry_since = now; }
}
void bt_state_route(bt_state_t *s, bt_route_t r, uint32_t now) {
    if ((!s->switching && s->route == r) || (s->switching && s->desired == r)) return;
    s->desired = r; s->held = s->retries = 0; s->switching = true; s->route_since = now;
    if (s->route == BT_ROUTE_CYPRESS) bt_transport_release_all(s->link);
    else bt_transport_cancel(s->link);
}
bool bt_state_route_ready(bt_state_t *s, bool keys_up, uint32_t now) {
    if (!s->switching) return false;
    if (s->link->count && (uint32_t)(now - s->route_since) < 500) return false;
    /* 500ms is an alpha fail-open deadline, not proof of remote release delivery. */
    if (!keys_up) return false;
    bt_transport_cancel(s->link); s->route = s->desired; s->switching = false; s->leds = 0;
    return true;
}
uint8_t bt_state_switches(bt_state_t *s, uint8_t raw, uint32_t now) {
    raw &= 0xC0; /* physical D4/D5 from bt_spi_pins */
    if (raw != s->candidate) { s->candidate = raw; s->switch_since = now; }
    else if ((uint32_t)(now - s->switch_since) >= 20) s->switches = raw;
    return s->switches;
}
