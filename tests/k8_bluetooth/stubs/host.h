#pragma once
#include "quantum.h"
typedef struct {
    uint8_t (*keyboard_leds)(void);
    void (*send_keyboard)(report_keyboard_t *);
    void (*send_mouse)(report_mouse_t *);
    void (*send_system)(uint16_t);
    void (*send_consumer)(uint16_t);
    void (*send_programmable_button)(uint32_t);
} host_driver_t;
void host_set_driver(host_driver_t *);
host_driver_t *host_get_driver(void);

void host_consumer_send(uint16_t usage);
