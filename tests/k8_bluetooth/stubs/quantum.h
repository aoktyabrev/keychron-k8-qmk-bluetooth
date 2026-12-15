#ifndef K8_TEST_QUANTUM_H
#define K8_TEST_QUANTUM_H
#pragma once
#include <stdbool.h>
#include <stdint.h>
#define MATRIX_ROWS 6
#define MATRIX_COLS 17
#define KEYBOARD_REPORT_KEYS 6
#define KC_1 0x1E
#define KC_3 0x20
#define KC_B 0x05
typedef struct { struct { bool pressed; } event; } keyrecord_t;
typedef struct { uint8_t mods,reserved,keys[6]; } report_keyboard_t;
typedef struct { uint8_t unused; } report_mouse_t;
extern uint32_t layer_state;
void clear_keyboard(void);

#endif
