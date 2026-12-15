/* SPDX-License-Identifier: GPL-2.0-or-later */
#pragma once
#include <stdint.h>
void rgb_matrix_increase_val_noeeprom(void);
void rgb_matrix_decrease_val_noeeprom(void);
void rgb_matrix_increase_hue_noeeprom(void);
void rgb_matrix_decrease_hue_noeeprom(void);
void rgb_matrix_increase_speed_noeeprom(void);
void rgb_matrix_decrease_speed_noeeprom(void);
void rgb_matrix_step_noeeprom(void);
void rgb_matrix_toggle_noeeprom(void);
uint8_t rgb_matrix_is_enabled(void);
uint8_t rgb_matrix_get_val(void);
void rgb_matrix_set_color_all(uint8_t r,uint8_t g,uint8_t b);
#define DRIVER_LED_TOTAL 87
#include "quantum.h"
typedef struct { uint8_t matrix_co[MATRIX_ROWS][MATRIX_COLS]; } led_config_t;
extern led_config_t g_led_config;
void rgb_matrix_set_color(int index,uint8_t r,uint8_t g,uint8_t b);
