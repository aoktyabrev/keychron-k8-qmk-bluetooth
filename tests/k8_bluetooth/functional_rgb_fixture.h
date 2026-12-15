/* SPDX-License-Identifier: GPL-2.0-or-later
 * GPIO/PWM storage model; staged duty does not model analog PWM latch timing.
 */
PWMDriver PWMD1;
led_config_t g_led_config={{/* ANSI_MATRIX */}};
matrix_row_t raw_matrix[6];
extern RGB led_state[87];
extern bool enable_pwm;
void SN32F24xB_init(void);
void rgb_callback(PWMDriver *);
static unsigned rgb_cycles,rgb_steps,rgb_target,rgb_pending,preemptions;
static unsigned rgb_row,rgb_phase,rgb_updates,scanned_rows;
static const unsigned rgb_channels[17]={8,9,10,11,12,13,14,15,16,17,18,19,20,21,22,23,0};
static void rgb_hook(void){
 if(++rgb_steps==rgb_target && rgb_pending){
  unsigned n=rgb_pending;rgb_pending=0;clock_words_impl(n);preemptions++;
 }
}
void pwmStart(PWMDriver *p,const PWMConfig *c){
 assert(!rgb_in_callback);p->config=c;
 assert(c->channels[0].pfpamsk==1); /* B8 PWM0, never A0 request */
}
void pwmEnablePeriodicNotification(PWMDriver *p){(void)p;assert(!rgb_in_callback);}
void pwmDisablePeriodicNotification(PWMDriver *p){(void)p;assert(!rgb_in_callback);}
void pwmDisableChannel(PWMDriver *p,unsigned c){(void)p;(void)c;assert(!rgb_in_callback);}
void pwmEnablePeriodicNotificationI(PWMDriver *p){(void)p;assert(rgb_in_callback);rgb_hook();}
void pwmDisablePeriodicNotificationI(PWMDriver *p){(void)p;assert(rgb_in_callback);rgb_hook();}
void pwmDisableChannelI(PWMDriver *p,unsigned c){assert(rgb_in_callback);p->enabled&=~(1u<<c);rgb_hook();}
void pwmEnableChannelI(PWMDriver *p,unsigned c,unsigned w){
 assert(rgb_in_callback && c<24);unsigned col=c==0?16:c-8;assert(col<17);
 unsigned idx=g_led_config.matrix_co[rgb_row][col];RGB v={0,0,0};if(idx<87)v=led_state[idx];
 unsigned expected=rgb_phase%3==0?v.b:rgb_phase%3==1?v.g:v.r;
 assert(w==expected);p->enabled|=1u<<c;rgb_updates++;rgb_hook();
}
void pwm_lld_change_counter(PWMDriver *p,unsigned n){(void)p;assert(n==0xFFFF && rgb_in_callback);rgb_hook();}
void setPinOutput(pin_t p){assert(!rgb_in_callback && p>=B13);}
void writePinLow(pin_t p){assert(p>=B13);if(rgb_in_callback)rgb_hook();}
void writePinHigh(pin_t p){assert(rgb_in_callback && p>=B13);rgb_hook();}
void chSysLockFromISR(void){assert(!"global IRQ lock in functional RGB");}
void chSysUnlockFromISR(void){assert(!"global IRQ unlock in functional RGB");}
uint32_t __get_PRIMASK(void){assert(rgb_in_callback);return 0;}
void matrix_scan_keys(matrix_row_t *raw,uint8_t row){
 assert(rgb_in_callback && raw==raw_matrix && row==rgb_row);scanned_rows|=1u<<row;rgb_hook();
}
static void rgb_cycle(unsigned clocks){
 rgb_phase=(rgb_cycles+1)%18;rgb_row=((rgb_phase+1)/3)%6;
 rgb_steps=0;rgb_pending=clocks;rgb_target=(rgb_cycles%57)+1;
 rgb_in_callback=true;rgb_callback(&PWMD1);rgb_in_callback=false;rgb_cycles++;
 assert(!rgb_pending && rgb_steps==57 && rgb_updates%17==0);
 assert(PWMD1.enabled==0xFFFF01u); /* in-flight columns stay enabled for holes */
}
static void rgb_init_fixture(void){
 for(unsigned i=0;i<87;i++)led_state[i]=(RGB){.r=255,.g=127,.b=63};
 SN32F24xB_init();assert(PWMD1.config);
}
RGB g_openrgb_direct_mode_colors[87];
mock_rgb_config_t rgb_matrix_config;
void SN32F24xB_set_color(int index,uint8_t r,uint8_t g,uint8_t b);
void rgb_matrix_set_color(int index,uint8_t r,uint8_t g,uint8_t b){SN32F24xB_set_color(index,r,g,b);}
typedef unsigned effect_params_t;
#define RGB_MATRIX_EFFECT(name)
#define RGB_MATRIX_CUSTOM_EFFECT_IMPLS
#define OPENRGB_ENABLE
#define OPENRGB_DIRECT_MODE_USE_UNIVERSAL_BRIGHTNESS
#define RGB_MATRIX_USE_LIMITS(a,b) (void)params; unsigned a=0,b=87
#include "rgb_matrix/animations/openrgb_direct_anim.h"
static void rgb_color_sweeps(void){
 const RGB colors[]={{.r=255},{.g=255},{.b=255},{.r=255,.g=255,.b=255},{.g=255,.b=255}};
 for(unsigned led=0;led<87;led++)for(unsigned c=0;c<5;c++){
  memset(led_state,0,sizeof(RGB)*87);led_state[led]=colors[c];
  for(unsigned phase=0;phase<18;phase++)rgb_cycle(0);
 }
 memset(led_state,0,sizeof(RGB)*87);for(unsigned phase=0;phase<18;phase++)rgb_cycle(0);
 const unsigned levels[]={0,1,16,128,255};
 for(unsigned i=0;i<87;i++)g_openrgb_direct_mode_colors[i]=(RGB){.r=i*13,.g=i*17,.b=255-i};
 RGB original[87];memcpy(original,g_openrgb_direct_mode_colors,sizeof original);
 for(unsigned v=0;v<5;v++){
  rgb_matrix_config.hsv.v=levels[v];effect_params_t params=0;assert(!OPENRGB_DIRECT(&params));
  assert(!memcmp(original,g_openrgb_direct_mode_colors,sizeof original));
  for(unsigned i=0;i<87;i++){
   float brightness=(float)levels[v]/255;
   assert(led_state[i].r==(uint8_t)(brightness*original[i].r));
   assert(led_state[i].g==(uint8_t)(brightness*original[i].g));
   assert(led_state[i].b==(uint8_t)(brightness*original[i].b));
  }
  for(unsigned phase=0;phase<18;phase++)rgb_cycle(0);
 }
 assert(enable_pwm && scanned_rows==63); /* FIX3B.1 enable latch preserved */
 puts("Functional RGB PASS: real ANSI87/15 holes, 18 phases, all single-LED RGB/white/cyan and black; SPI preempts 57 callback points without IRQ locks");
}
