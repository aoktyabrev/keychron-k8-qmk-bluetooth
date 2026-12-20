/* SPDX-License-Identifier: GPL-2.0-or-later */
#include "rgb_profiles.h"
#include "profile_session.h"
#include "rgb_matrix.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
static uint8_t flash[65536];
RGB g_openrgb_direct_mode_colors[87];
uint32_t layer_state;
static uint32_t now;static uint8_t mods,mode,hue,sat,val,speed,last_event;
static bool enabled,locked,sleep_disabled,cable=true,keys_up=true,hw_ready=true;
static unsigned writes,begins,ends,overlays;static int fail=-1;
uint32_t timer_read32(void){return now;}
uint8_t get_mods(void){return mods;}
uint8_t get_weak_mods(void){return 0;}
bool k8_profile_keys_up(void){return keys_up;}
bool k8_profile_cable(void){return cable;}
bool k8_profile_session_begin(profile_session_t *s){s->open=cable && keys_up && hw_ready;if(s->open)++begins;return s->open;}
void k8_profile_session_end(profile_session_t *s){assert(s->open);s->open=false;++ends;}
uint32_t k8_profile_read(uint32_t a){assert(a>=0xF000 && a+4<=0xFA00);uint32_t v;memcpy(&v,flash+a,4);return v;}
stock_pg_result_t k8_profile_replace(void *ctx,uint32_t a,const uint32_t page[16]){
    profile_session_t *s=ctx;assert(s->open && cable && keys_up && a>=0xF000 && a+64<=0xFA00 && !(a&63));
    if((int)writes++==fail)return STOCK_PG_CONTROLLER;
    memcpy(flash+a,page,64);return STOCK_PG_OK;
}
void rgb_matrix_sethsv_noeeprom(uint16_t h,uint8_t s,uint8_t v){if(enabled){hue=h;sat=s;val=v;}}
void rgb_matrix_set_speed_noeeprom(uint8_t v){speed=v;}
void rgb_matrix_mode_noeeprom(uint8_t v){mode=v;}
void rgb_matrix_enable_noeeprom(void){enabled=true;}
void rgb_matrix_disable_noeeprom(void){enabled=false;}
uint8_t rgb_matrix_is_enabled(void){return enabled;}
uint8_t rgb_matrix_get_val(void){return val;}
uint8_t rgb_matrix_get_hue(void){return hue;}
uint8_t rgb_matrix_get_sat(void){return sat;}
uint8_t rgb_matrix_get_speed(void){return speed;}
uint8_t rgb_matrix_get_mode(void){return mode;}
void rgb_matrix_set_color_all(uint8_t r,uint8_t g,uint8_t b){(void)r;(void)g;(void)b;++overlays;}
bool k8_factory_effect_locked(void){return locked;}
void k8_factory_set_effect_locked(bool v){locked=v;}
bool k8_feedback_sleep_disabled(void){return sleep_disabled;}
void k8_feedback_set_sleep_disabled(bool v){sleep_disabled=v;}
void bt_debug_event(uint8_t code,uint8_t value){assert(code==14);last_event=value;}
static void paint(unsigned slot){
    for(unsigned i=0;i<87;++i){g_openrgb_direct_mode_colors[i].r=slot*40+i;g_openrgb_direct_mode_colors[i].g=255-i;g_openrgb_direct_mode_colors[i].b=slot*60;}
    hue=slot*50;sat=slot*30;val=slot*70;speed=slot*60;mode=slot==0?1:41;
    enabled=slot!=3;locked=slot&1;sleep_disabled=slot&2;
}
static void expect(unsigned slot){
    for(unsigned i=0;i<87;++i){assert(g_openrgb_direct_mode_colors[i].r==(uint8_t)(slot*40+i));assert(g_openrgb_direct_mode_colors[i].g==255-i);assert(g_openrgb_direct_mode_colors[i].b==slot*60);}
    assert(hue==slot*50 && sat==slot*30 && val==slot*70 && speed==slot*60 && mode==(slot==0?1:41));
    assert(enabled==(slot!=3) && locked==!!(slot&1) && sleep_disabled==!!(slot&2));
}
static void reset_chord(uint32_t hold_ms){
    layer_state=2;mods=MOD_MASK_SHIFT;keyrecord_t record={.event={.pressed=true}};
    assert(!k8_profiles_process(KC_ESC,&record));
    now+=hold_ms;layer_state=0;mods=0;record.event.pressed=false;
    assert(!k8_profiles_process(KC_ESC,&record));
    k8_profiles_task();++now;
}
static void command(unsigned slot,bool save){
    layer_state=2;mods=save?MOD_MASK_SHIFT:0;keyrecord_t record={.event={.pressed=true}};
    assert(!k8_profiles_process(KC_4+slot,&record));
    layer_state=0;record.event.pressed=false;
    assert(!k8_profiles_process(KC_4+slot,&record));
    keys_up=false;k8_profiles_task();mods=0;keys_up=true;k8_profiles_task();++now;
}
int main(void){
    memset(flash,0,sizeof(flash));k8_profiles_init();paint(0);command(2,false);assert(last_event==2 && writes==0);
    for(unsigned slot=0;slot<4;++slot){paint(slot);command(slot,true);assert(last_event==1);}
    assert(begins==ends && writes==32);
    unsigned previous=writes;cable=false;
    for(unsigned slot=0;slot<4;++slot){command(slot,false);expect(slot);assert(last_event==3 && writes==previous);}
    command(0,true);assert(last_event==2 && writes==previous);
    memset(g_openrgb_direct_mode_colors,0,sizeof(g_openrgb_direct_mode_colors));k8_profiles_init();expect(3);assert(writes==previous);
    cable=true;command(1,false);expect(1);assert(writes==previous+1);previous=writes;
    command(1,true);assert(writes==previous && last_event==1);
    RGB direct[87];memcpy(direct,g_openrgb_direct_mode_colors,sizeof(direct));k8_profiles_indicators();
    assert(overlays && !memcmp(direct,g_openrgb_direct_mode_colors,sizeof(direct)));
    now+=351;k8_profiles_indicators();assert(!memcmp(direct,g_openrgb_direct_mode_colors,sizeof(direct)));
    for(unsigned i=0;i<100;++i){val=i;k8_profiles_task();}assert(writes==previous);
    mode=42;command(1,true);assert(last_event==2 && writes==previous);
    keyrecord_t record={.event={.pressed=true}};layer_state=2;
    assert(k8_profiles_process(KC_1,&record) && k8_profiles_process(KC_2,&record) && k8_profiles_process(KC_3,&record));
    assert(k8_profiles_process(KC_B,&record));layer_state=0;
    hw_ready=false;paint(2);command(2,true);assert(last_event==2 && writes==previous);hw_ready=true;
    fail=writes+2;paint(0);g_openrgb_direct_mode_colors[0].r^=1;command(0,true);assert(last_event==2 && begins==ends);
    unsigned failed_writes=writes;fail=-1;
    command(0,true);assert(writes==failed_writes);command(1,false);expect(1);assert(writes==failed_writes);
    k8_profiles_init();expect(1);assert(writes==failed_writes);
    /* Plain Esc and Fn+Esc pass through; a short hold or Bluetooth refuses the reset. */
    keyrecord_t esc={.event={.pressed=true}};assert(k8_profiles_process(KC_ESC,&esc));
    layer_state=2;assert(k8_profiles_process(KC_ESC,&esc));layer_state=0;
    esc.event.pressed=false;assert(k8_profiles_process(KC_ESC,&esc));
    reset_chord(2999);assert(last_event==2 && writes==failed_writes);
    cable=false;reset_chord(3000);assert(last_event==2 && writes==failed_writes);cable=true;
    /* Cable reset clears the area and the write fault; nothing loads on the next boot. */
    unsigned before=begins;reset_chord(3000);assert(last_event==1 && writes>failed_writes && begins==before+1 && begins==ends);
    k8_profiles_init();command(1,false);assert(last_event==2);
    paint(2);command(2,true);assert(last_event==1);k8_profiles_init();expect(2);
    puts("Profiles UI PASS: actual codec/journal, 87 colours/settings, boot, BT read-only load, no-op saves, latched releases, no auto writes/retry, output overlay, failure cleanup, Cable-only reset chord");
}
