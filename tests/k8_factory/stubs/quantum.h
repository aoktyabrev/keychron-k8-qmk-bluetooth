#ifndef K8_TEST_QUANTUM_H
#define K8_TEST_QUANTUM_H
/* SPDX-License-Identifier: GPL-2.0-or-later */
#pragma once
#include <stdbool.h>
#include <stdint.h>
#include "keycode.h"
#define MATRIX_ROWS 6
#define MATRIX_COLS 17
#define KEYBOARD_REPORT_KEYS 6
#define LCTL(k) ((k)|0x0100)
#define LSFT(k) ((k)|0x0200)
#define LALT(k) ((k)|0x0400)
#define LGUI(k) ((k)|0x0800)
typedef struct { struct { bool pressed; } event; } keyrecord_t;
typedef struct { uint8_t mods,reserved,keys[6]; } report_keyboard_t;
typedef struct { uint8_t unused; } report_mouse_t;
extern uint32_t layer_state;
void clear_keyboard(void);
void register_code(uint8_t code);
void unregister_code(uint8_t code);
uint8_t get_weak_mods(void);
void set_weak_mods(uint8_t mods);

#endif
