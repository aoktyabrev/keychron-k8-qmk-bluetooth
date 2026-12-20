/* SPDX-License-Identifier: GPL-2.0-or-later */
#pragma once
#include <stdbool.h>
#include <stdint.h>
#include "quantum.h"
void k8_bt_init(void);
void k8_bt_task(void);
bool k8_bt_process_record(uint16_t keycode, keyrecord_t *record);
bool k8_bt_is_mac(void);
#ifdef K8_BLUETOOTH_DEBUG
void k8_bt_debug_command(const uint8_t *data, uint8_t length);
#endif
/* The single Fn layer (MO(1)) of the custom keymap. */
static inline bool k8_fn_held(void) { return (layer_state & (1u << 1)) != 0; }
