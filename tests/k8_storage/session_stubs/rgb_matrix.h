#pragma once
#include "color.h"
#define DRIVER_LED_TOTAL 87
/* K8 effect list: OpenRGB Direct is the last of 41 effects. */
enum { RGB_MATRIX_OPENRGB_DIRECT = 41, RGB_MATRIX_EFFECT_MAX };
void rgb_matrix_sethsv_noeeprom(uint16_t h,uint8_t s,uint8_t v);
void rgb_matrix_set_speed_noeeprom(uint8_t speed);
void rgb_matrix_mode_noeeprom(uint8_t mode);
void rgb_matrix_enable_noeeprom(void);
void rgb_matrix_disable_noeeprom(void);
uint8_t rgb_matrix_is_enabled(void);
uint8_t rgb_matrix_get_val(void);
uint8_t rgb_matrix_get_hue(void);
uint8_t rgb_matrix_get_sat(void);
uint8_t rgb_matrix_get_speed(void);
uint8_t rgb_matrix_get_mode(void);
void rgb_matrix_set_color_all(uint8_t r,uint8_t g,uint8_t b);
