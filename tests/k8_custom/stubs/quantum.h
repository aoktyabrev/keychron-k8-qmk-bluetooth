#pragma once
#include <stddef.h>
#include <stdint.h>
#include <stdbool.h>
#include "color.h"
#define DRIVER_LED_TOTAL 87
#define MATRIX_ROWS 6
#define MATRIX_COLS 17
#define VENDOR_ID 0x3434
#define PRODUCT K8 RGB
#define MANUFACTURER Keychron
#define STR_INNER(x) #x
#define STR(x) STR_INNER(x)
#define RGB_MATRIX_EFFECT_MAX 45
#define RGB_MATRIX_OPENRGB_DIRECT 44
#define KC_NO 0
#define pgm_read_byte(p) (*(const uint8_t *)(p))
typedef struct {
    uint8_t matrix_co[MATRIX_ROWS][MATRIX_COLS];
    struct { uint8_t x, y; } point[DRIVER_LED_TOTAL];
    uint8_t flags[DRIVER_LED_TOTAL];
} led_config_t;
extern led_config_t g_led_config;
extern const uint16_t keymaps[1][MATRIX_ROWS][MATRIX_COLS];
HSV rgb_matrix_get_hsv(void);
uint8_t rgb_matrix_get_mode(void);
uint8_t rgb_matrix_get_speed(void);
void rgb_matrix_mode(uint8_t mode);
void rgb_matrix_mode_noeeprom(uint8_t mode);
void rgb_matrix_set_speed(uint8_t speed);
void rgb_matrix_set_speed_noeeprom(uint8_t speed);
void rgb_matrix_sethsv(uint8_t h, uint8_t s, uint8_t v);
void rgb_matrix_sethsv_noeeprom(uint8_t h, uint8_t s, uint8_t v);
void rgb_matrix_set_color(int index, uint8_t r, uint8_t g, uint8_t b);
