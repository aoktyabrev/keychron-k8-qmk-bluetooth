/* SPDX-License-Identifier: GPL-2.0-or-later */
#pragma once
#include <stdbool.h>
#include <stdint.h>
#include "keycode.h"
#define MATRIX_ROWS 6
#define MATRIX_COLS 17
typedef uint32_t matrix_row_t;
typedef struct { struct { bool pressed; } event; } keyrecord_t;
typedef struct { uint8_t mods,reserved,keys[6]; } report_keyboard_t;
extern uint32_t layer_state;
