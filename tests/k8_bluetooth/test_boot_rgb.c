#include "rgb_matrix.h"
#include "openrgb.h"
#include "bt_rgb_boot.h"
#include <assert.h>
#include <stdio.h>
mock_rgb_config_t rgb_matrix_config={.mode=99,.enable=1};
RGB g_openrgb_direct_mode_colors[DRIVER_LED_TOTAL];
void rgb_matrix_disable_noeeprom(void){rgb_matrix_config.enable=0;}
void rgb_matrix_enable_noeeprom(void){rgb_matrix_config.enable=1;}
void rgb_matrix_mode_noeeprom(uint8_t mode){rgb_matrix_config.mode=mode;}
void rgb_matrix_sethsv_noeeprom(uint16_t h,uint8_t s,uint8_t v){assert(h<=255);rgb_matrix_config.hsv.h=h;rgb_matrix_config.hsv.s=s;rgb_matrix_config.hsv.v=v;}
int main(void){
 bt_rgb_boot_init();assert(bt_rgb_boot_mode()==rgb_matrix_config.mode && bt_rgb_boot_enabled()==rgb_matrix_config.enable);
#if K8_BT_BOOT_RGB==1
 assert(!rgb_matrix_config.enable);
#else
 assert(rgb_matrix_config.enable && rgb_matrix_config.hsv.v==64);
# if K8_BT_BOOT_RGB==2
 assert(rgb_matrix_config.mode==RGB_MATRIX_SOLID_COLOR);
# elif K8_BT_BOOT_RGB==3
 assert(rgb_matrix_config.mode==RGB_MATRIX_CYCLE_ALL);
# elif K8_BT_BOOT_RGB==4
 assert(rgb_matrix_config.mode==RGB_MATRIX_OPENRGB_DIRECT);
 for(unsigned i=0;i<87;++i){RGB c=g_openrgb_direct_mode_colors[i];assert((unsigned)c.r+c.g+c.b==255);}
# endif
#endif
 puts("Boot RGB preset: bounded RAM-only mode and brightness passed");
}
