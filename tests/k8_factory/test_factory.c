/* SPDX-License-Identifier: GPL-2.0-or-later */
#include "factory_keys.h"
#include "rgb_matrix.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
#include <limits.h>
uint32_t layer_state;
static uint32_t now;
static bool mac;
static uint8_t mods, pressed[256], last_press, last_release;
static uint16_t consumer;
static unsigned bright,dim,hue_up,hue_down,speed_up,speed_down,steps,toggles;
static uint8_t output[3],level=64;
static bool enabled=true;
bool k8_bt_is_mac(void){return mac;}
uint32_t timer_read32(void){return now;}
uint8_t get_weak_mods(void){return mods;}
void set_weak_mods(uint8_t value){mods=value;}
void register_code(uint8_t code){assert(!pressed[code]);pressed[code]=1;last_press=code;}
void unregister_code(uint8_t code){assert(pressed[code]);pressed[code]=0;last_release=code;}
void host_consumer_send(uint16_t usage){consumer=usage;}
void rgb_matrix_increase_val_noeeprom(void){bright++;}
void rgb_matrix_decrease_val_noeeprom(void){dim++;}
void rgb_matrix_increase_hue_noeeprom(void){hue_up++;}
void rgb_matrix_decrease_hue_noeeprom(void){hue_down++;}
void rgb_matrix_increase_speed_noeeprom(void){speed_up++;}
void rgb_matrix_decrease_speed_noeeprom(void){speed_down++;}
void rgb_matrix_step_noeeprom(void){steps++;}
void rgb_matrix_toggle_noeeprom(void){toggles++;}
uint8_t rgb_matrix_is_enabled(void){return enabled;}
uint8_t rgb_matrix_get_val(void){return level;}
void rgb_matrix_set_color_all(uint8_t r,uint8_t g,uint8_t b){output[0]=r;output[1]=g;output[2]=b;}
static bool key(uint16_t k,bool down){if(down)mods=0;keyrecord_t r={.event={down}};return k8_factory_process(k,&r);}
static void tap(uint16_t k){assert(!key(k,true));assert(!key(k,false));}
static void hold_combo(uint16_t a,uint16_t b){key(a,true);key(b,true);k8_factory_task();now+=2999;k8_factory_task();now++;k8_factory_task();now+=4000;k8_factory_task();}
int main(void){
 for(unsigned k=KC_F1;k<=KC_F12;k++){tap(k);assert(last_press==k && last_release==k && !mods);}
 const uint16_t media[]={KC_BRID,KC_BRIU,KC_TAB,KC_E,0,0,KC_MPRV,KC_MPLY,KC_MNXT,KC_MUTE,KC_VOLD,KC_VOLU};
 layer_state=2;
 for(unsigned i=0;i<12;i++){tap(KC_F1+i);if(media[i])assert(last_press==media[i]);assert(!mods);}
 assert(dim==1 && bright==1);
 assert(!key(KC_F3,true) && mods==8);assert(key(KC_A,true) && mods==8);assert(key(KC_A,false));assert(!key(KC_F4,true) && mods==8);
 assert(!key(KC_F3,false) && mods==8);assert(!key(KC_F4,false) && !mods);
 assert(!key(KC_F7,true));layer_state=0;assert(!key(KC_F7,false) && last_release==KC_MPRV);
 layer_state=2;tap(KC_UP);tap(KC_DOWN);tap(KC_LEFT);tap(KC_RGHT);tap(KC_MINS);tap(KC_EQL);
 assert(bright==2 && dim==2 && hue_up==1 && hue_down==1 && speed_up==1 && speed_down==1);
 /* Lamp lock: release L and Fn before lamp must not toggle backlight. */
 hold_combo(KC_L,KC_PAUS);key(KC_L,false);layer_state=0;k8_factory_task();key(KC_PAUS,false);
 assert(toggles==0);tap(KC_PAUS);assert(steps==0);
 layer_state=2;hold_combo(KC_L,KC_PAUS);key(KC_PAUS,false);key(KC_L,false);k8_factory_task();
 layer_state=0;tap(KC_PAUS);assert(steps==1);
 layer_state=2;key(KC_PAUS,true);layer_state=0;key(KC_PAUS,false);assert(toggles==1);
 /* Toggle once per hold, with unsigned timer wrap. */
 layer_state=2;now=UINT_MAX-1000;hold_combo(KC_X,KC_L);key(KC_L,false);key(KC_X,false);k8_factory_task();
 layer_state=0;tap(KC_F1);assert(last_press==KC_BRID);layer_state=2;tap(KC_F1);assert(last_press==KC_F1);
 mac=true;layer_state=0;tap(KC_F1);assert(last_press==KC_BRID);tap(KC_F3);assert(last_press==KC_UP && !mods);
 key(KC_F4,true);assert(consumer==0x2A0);layer_state=2;key(KC_F4,false);assert(!consumer);
 for(unsigned k=KC_F1;k<=KC_F12;k++){tap(k);assert(last_press==k);}
 layer_state=0;tap(KC_F5);assert(dim==3);
 layer_state=2;hold_combo(KC_K,KC_C);key(KC_C,false);key(KC_K,false);k8_factory_task();
 layer_state=0;tap(KC_F5);assert(last_press==KC_F5);
 key(KC_PSCR,true);assert(mods==6 && last_press==KC_4);key(KC_PSCR,false);assert(!mods);
 key(KC_SLCK,true);assert(mods==4 && last_press==KC_C);key(KC_SLCK,false);assert(!mods);
 layer_state=2;tap(KC_PSCR);assert(last_press==KC_PSCR);tap(KC_SLCK);assert(last_press==KC_SLCK);
 /* Transport retains Fn+1/2/3/B; overlay accepts only known status codes,
  * never writes Direct colours or pretends raw code is a percentage. */
 assert(key(KC_1,true));assert(key(KC_1,false));assert(key(KC_B,true));
 k8_factory_status(10);k8_factory_indicators();assert(!output[0]&&!output[1]&&!output[2]);
 k8_factory_status(4);k8_factory_indicators();assert(output[1]==64 && !output[0] && !output[2]);
 now+=1000;k8_factory_task();memset(output,0,sizeof output);k8_factory_indicators();assert(!output[1]);
 for(unsigned i=0;i<256;i++)assert(!pressed[i]);
 puts("Factory controls PASS: 12 Fn pairs, Mac defaults, USB/BT raw modifier contract, latched releases, overlapping chords, RAM toggles, timer wrap, RGB controls/lock, preserved pairing keys and battery overlay");
}
