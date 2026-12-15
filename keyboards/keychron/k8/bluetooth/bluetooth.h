#pragma once
#include <stdbool.h>
#include <stdint.h>
#include "quantum.h"
void k8_bt_init(void);
void k8_bt_task(void);
bool k8_bt_process_record(uint16_t keycode, keyrecord_t *record);

#ifdef K8_FACTORY_KEYS
bool k8_bt_is_mac(void);
#endif
