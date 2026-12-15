#pragma once
#include "bt_transport.h"
typedef enum { BT_ROUTE_USB, BT_ROUTE_CYPRESS, BT_ROUTE_OFF } bt_route_t;
typedef enum { BT_RADIO_UNKNOWN, BT_RADIO_CONNECTED, BT_RADIO_PAIRING, BT_RADIO_DISCONNECTED, BT_RADIO_FAILURE } bt_radio_t;
typedef struct {
    bt_transport_t *link;
    uint32_t hold_since, retry_since, route_since;
    bt_route_t route, desired;
    bt_radio_t radio;
    uint8_t slot, held, retries, leds, battery_status, last_event;
    bool switching, mac;
    uint8_t switches, candidate;
    uint32_t switch_since;
} bt_state_t;
void bt_state_init(bt_state_t *, bt_transport_t *);
bool bt_state_command(bt_state_t *, bt_command_t);
bool bt_state_slot(bt_state_t *, uint8_t slot, bool down, uint32_t now);
void bt_state_event(bt_state_t *, const bt_event_t *);
void bt_state_tick(bt_state_t *, uint32_t now);
void bt_state_route(bt_state_t *, bt_route_t desired, uint32_t now);
/* Returns true once old BT releases are completed/timed out; never blocks scan. */
bool bt_state_route_ready(bt_state_t *, bool all_keys_up, uint32_t now);
uint8_t bt_state_switches(bt_state_t *, uint8_t raw, uint32_t now);
