/* Deterministic startup lighting before SPI is enabled and before a stored
 * profile is applied. Settings stay in RAM; brightness deliberately 64/255. */
#include "bt_rgb_boot.h"
#include "rgb_matrix.h"
#include "openrgb.h"
void bt_rgb_boot_init(void) {
    rgb_matrix_sethsv_noeeprom(128,255,64);
    rgb_matrix_mode_noeeprom(RGB_MATRIX_SOLID_COLOR);
    rgb_matrix_enable_noeeprom();
}
uint8_t bt_rgb_boot_mode(void) { return rgb_matrix_config.mode; }
uint8_t bt_rgb_boot_enabled(void) { return rgb_matrix_config.enable; }
