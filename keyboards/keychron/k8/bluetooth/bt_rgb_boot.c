/* B2_RAM only. Deterministic startup lighting before SPI is enabled.
 * All settings and direct colours stay in RAM; brightness deliberately 64/255. */
#include "bt_rgb_boot.h"
#include "rgb_matrix.h"
#include "openrgb.h"
#if !defined(K8_BT_RX_CAPTURE) || !defined(K8_BT_RAM_EEPROM)
# error "Boot RGB presets are restricted to Flash-free RX experiments"
#endif
void bt_rgb_boot_init(void) {
#if K8_BT_BOOT_RGB == 1
    rgb_matrix_disable_noeeprom();
#else
    rgb_matrix_sethsv_noeeprom(128,255,64);
# if K8_BT_BOOT_RGB == 2
    rgb_matrix_mode_noeeprom(RGB_MATRIX_SOLID_COLOR);
# elif K8_BT_BOOT_RGB == 3
    rgb_matrix_mode_noeeprom(RGB_MATRIX_CYCLE_ALL);
# elif K8_BT_BOOT_RGB == 4
    for (uint8_t i=0;i<DRIVER_LED_TOTAL;++i)
        g_openrgb_direct_mode_colors[i]=(RGB){i%3==0?255:0,i%3==1?255:0,i%3==2?255:0};
    rgb_matrix_mode_noeeprom(RGB_MATRIX_OPENRGB_DIRECT);
# else
#  error "Unknown B2 boot RGB preset"
# endif
    rgb_matrix_enable_noeeprom();
#endif
}
uint8_t bt_rgb_boot_mode(void) { return rgb_matrix_config.mode; }
uint8_t bt_rgb_boot_enabled(void) { return rgb_matrix_config.enable; }
