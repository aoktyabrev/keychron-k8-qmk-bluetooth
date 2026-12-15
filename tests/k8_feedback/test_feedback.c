/* SPDX-License-Identifier: GPL-2.0-or-later */
#include "runtime_feedback.h"
#include "rgb_matrix.h"
#include "bt_state.h"
bt_state_t k8_bt_state;
#include <assert.h>
#include <stdio.h>
#include <string.h>
#include <limits.h>
uint32_t layer_state;
led_config_t g_led_config;
static uint32_t now;
static bool enabled=true;
static uint8_t level=128;
static uint8_t direct[87][3],output[87][3],original[87][3];
uint32_t timer_read32(void){return now;}
uint8_t rgb_matrix_is_enabled(void){return enabled;}
uint8_t rgb_matrix_get_val(void){return level;}
void rgb_matrix_set_color_all(uint8_t r,uint8_t g,uint8_t b){for(unsigned i=0;i<87;i++){output[i][0]=r;output[i][1]=g;output[i][2]=b;}}
void rgb_matrix_set_color(int i,uint8_t r,uint8_t g,uint8_t b){assert(i>=0 && i<87);output[i][0]=r;output[i][1]=g;output[i][2]=b;}
static void render(void){memcpy(output,direct,sizeof output);k8_feedback_indicators();assert(!memcmp(direct,original,sizeof direct));}
static void ctx(bool bt,bool idle,bool io){k8_feedback_context(bt,idle,io,1,now);}
static uint8_t flags(void){uint8_t p[24];k8_feedback_diag(p);assert(p[22]==1 && p[23]==0x60);return p[16];}
static unsigned field(unsigned offset){uint8_t p[24];k8_feedback_diag(p);unsigned n=0;for(unsigned i=0;i<4;i++)n|=(unsigned)p[offset+i]<<(8*i);return n;}
static void base(void){render();assert(!memcmp(output,direct,sizeof output));}
static void black(void){render();for(unsigned i=0;i<87;i++)for(unsigned c=0;c<3;c++)assert(!output[i][c]);}
static bool key(uint16_t k,bool down){keyrecord_t r={.event={down}};return k8_feedback_key(k,&r);}
static void event(bt_event_kind_t kind,uint8_t value){bt_event_t e={kind,value};k8_feedback_event(&e);}
static void slot_phase(unsigned slot,bool on){render();for(unsigned i=0;i<87;i++){
 if(i==16+slot){assert(!output[i][0]&&!output[i][1]&&output[i][2]==(on?level:0));}
 else assert(!memcmp(output[i],direct[i],3));}}
static void blue_slot(unsigned slot){slot_phase(slot,true);}
static void setup(void){now=0;layer_state=0;enabled=true;level=128;k8_feedback_init(now);k8_bt_state.radio=BT_RADIO_UNKNOWN;ctx(true,true,true);event(BT_EVENT_CONNECTED,0x76);now=3001;ctx(true,true,true);base();}
static void toggle_sleep(void){layer_state=2;assert(!key(KC_S,true));assert(!key(KC_O,true));ctx(true,false,true);now+=2999;ctx(true,false,true);now++;ctx(true,false,true);now+=100;ctx(true,false,true);layer_state=0;ctx(true,false,true);assert(!key(KC_S,false));assert(!key(KC_O,false));ctx(true,true,true);}
int main(void){
 memset(&g_led_config,255,sizeof g_led_config);g_led_config.matrix_co[0][0]=0;
 for(unsigned s=1;s<=3;s++)g_led_config.matrix_co[1][s]=16+s;
 for(unsigned i=0;i<87;i++){direct[i][0]=i;direct[i][1]=255-i;direct[i][2]=i*3;}
 memcpy(original,direct,sizeof direct);
 k8_feedback_init(0);ctx(false,true,true);event(BT_EVENT_CONNECTED,0x76);base();
 ctx(true,true,true);blue_slot(1);now=499;slot_phase(1,true);now=500;slot_phase(1,false);
 now=1000;ctx(true,true,true);blue_slot(1);now=3000;ctx(true,true,true);blue_slot(1);
 event(BT_EVENT_CONNECTED,0x76);base();
 for(unsigned s=1;s<=3;s++){
  k8_feedback_slot(s);blue_slot(s);now+=500;slot_phase(s,false);event(BT_EVENT_CONNECTED,0x76);base();
 }
 for(unsigned s=0;s<256;s++)if(s<1||s>3){k8_feedback_slot(s);base();}
 for(unsigned l=0;l<=255;l+=(l==0?1:l==1?15:l==16?112:127)){
  level=l;k8_feedback_slot(1);blue_slot(1);now+=500;slot_phase(1,false);event(BT_EVENT_CONNECTED,0x76);base();if(l==255)break;
 }
 level=128;
 /* Switching slots never touches the previous key once its native render runs. */
 k8_feedback_slot(1);blue_slot(1);now+=499;k8_feedback_slot(2);blue_slot(2);
 event(BT_EVENT_PAIRING,0x77);blue_slot(2);now+=125;slot_phase(2,false);
 k8_feedback_slot(3);blue_slot(3);event(BT_EVENT_CONNECTED,0x76);base();
 event(BT_EVENT_PAIRING,0x77);ctx(false,true,true);base();ctx(true,true,true);
 event(BT_EVENT_CONNECTED,0x76);base();
 /* Dynamic/Direct colours can change during pairing; no cached old frame wins. */
 for(unsigned frame=0;frame<32;frame++){
  for(unsigned i=0;i<87;i++){direct[i][0]=(frame*19+i)%256;direct[i][1]=(frame+i*3)%256;direct[i][2]=(frame*7+i)%256;}
  memcpy(original,direct,sizeof direct);k8_feedback_slot(1+frame%3);blue_slot(1+frame%3);
  now+=500;slot_phase(1+frame%3,false);event(BT_EVENT_CONNECTED,0x76);base();
 }
 k8_feedback_slot(1);event(BT_EVENT_PAIRING,0x77);blue_slot(1);now+=124;slot_phase(1,true);now++;slot_phase(1,false);
 now+=125;blue_slot(1);now+=179750;ctx(true,true,true);base();
 event(BT_EVENT_DISCONNECTED,0x78);blue_slot(1);now+=500;slot_phase(1,false);event(BT_EVENT_CONNECTED,0x76);base();
 event(BT_EVENT_FAILURE,0x79);blue_slot(1);now+=500;slot_phase(1,false);event(BT_EVENT_CONNECTED,0x76);base();
 /* Fn+B follows actual press/request/reply/release, including release Fn first. */
 for(unsigned code=1;code<=4;code*=2){
  layer_state=2;assert(key(KC_B,true));k8_feedback_battery_requested();event(BT_EVENT_STATUS_CLEAR,10);base();
  event(code==1?BT_EVENT_STATUS_RED:code==2?BT_EVENT_STATUS_BLUE:BT_EVENT_STATUS_GREEN,code);
  render();for(unsigned i=0;i<87;i++){assert(output[i][0]==(code==1?level:0));assert(output[i][1]==(code==4?level:0));assert(output[i][2]==(code==2?level:0));}
  now+=2500;ctx(true,false,true);render();assert(output[0][code==1?0:code==2?2:1]==level);
  layer_state=0;assert(key(KC_B,false));base();
 }
 layer_state=2;key(KC_B,true);event(BT_EVENT_STATUS_GREEN,4);base(); /* not queued */
 k8_feedback_battery_requested();now+=1000;event(BT_EVENT_STATUS_GREEN,4);ctx(true,true,true);base();
 key(KC_B,false);event(BT_EVENT_STATUS_GREEN,4);base();layer_state=0;
 /* 06 has only a warning role; 08 is recorded, not an unverified deep sleep. */
 now=4000;event(BT_EVENT_STATUS_06,6);render();assert(output[0][0]==level && !output[0][1]&&!output[0][2]);
 event(BT_EVENT_STATUS_CLEAR,10);base();event(BT_EVENT_FORCE_SLEEP,8);assert(!(flags()&4));base();
 enabled=false;event(BT_EVENT_CONNECTED,0x76);base();assert(!enabled);enabled=true;
 setup();now=599999;ctx(true,true,true);assert(!(flags()&4));
 now=600000;ctx(true,true,false);assert(!(flags()&4));ctx(true,true,true);assert(flags()&4);black();
 assert(key(KC_A,true));assert(!(flags()&4));ctx(true,false,true);base();assert(key(KC_A,false));
 now+=600000;ctx(true,false,true);assert(!(flags()&4));
 now+=600000;ctx(true,true,true);assert(flags()&4);ctx(false,true,true);assert(!(flags()&4));base();
 setup();toggle_sleep();assert(flags()&2);now+=700000;ctx(true,true,true);assert(!(flags()&4));
 assert(!k8_feedback_test_idle(now,true,true));toggle_sleep();assert(!(flags()&2));
 now+=1000;ctx(true,true,true);base();
 assert(!k8_feedback_test_idle(now,false,true));assert(!k8_feedback_test_idle(now,true,false));
 assert(k8_feedback_test_idle(now,true,true));assert(field(8)==10000);now+=9999;ctx(true,true,true);assert(!(flags()&4));
 now++;ctx(true,true,true);assert(flags()&4);black();assert(key(KC_A,true));assert(!(flags()&4));assert(field(8)==600000);key(KC_A,false);base();
 /* Re-entering Cable cancels the one-shot test and keeps normal RGB untouched. */
 assert(k8_feedback_test_idle(now,true,true));ctx(false,true,true);now+=700000;ctx(false,true,true);assert(!(flags()&(4|128)));base();
 layer_state=2;assert(key(KC_S,true));assert(key(KC_O,true));assert(key(KC_S,false));assert(key(KC_O,false));
 /* An already confirmed startup state must survive Cable->BT context timing. */
 ctx(false,true,true);k8_bt_state.radio=BT_RADIO_CONNECTED;ctx(true,true,true);base();
 ctx(false,true,true);k8_bt_state.radio=BT_RADIO_PAIRING;ctx(true,true,true);blue_slot(1);
 ctx(false,true,true);k8_bt_state.radio=BT_RADIO_UNKNOWN;
 /* Wrap-safe inactivity/hold arithmetic; maps stay bounded under malformed config. */
 now=UINT_MAX-5000;k8_feedback_init(now);ctx(true,true,true);now+=3001;ctx(true,true,true);
 assert(k8_feedback_test_idle(now,true,true));now+=10000;ctx(true,true,true);assert(flags()&4);
 key(KC_A,true);key(KC_A,false);k8_feedback_slot(1);g_led_config.matrix_co[1][1]=255;base();
 puts("Feedback PASS: only slot LED17/18/19, 86 LEDs unchanged, 500/125ms boundaries, connected immediate stop, slot bounds, confirmed RX patterns, press-held battery classes/release, stale rejection, Direct buffer preservation, RGB off/brightness, default idle, busy/held gates, first-key passthrough, Fn+S+O, 10s explicit test, Cable and timer wrap; no RF/Flash calls");
}
