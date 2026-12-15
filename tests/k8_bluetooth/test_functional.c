/* SPDX-License-Identifier: GPL-2.0-or-later */
/* GPIO/FIFO/host model. Scripted clocks and RX are not Cypress/RF emulation. */
#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "bt_spi_sn32.h"
#include "bt_stack_probe.h"
#include "bt_debug.h"
#include "bt_hal.h"
#ifdef K8_STATUS_POWER
#include "runtime_feedback.h"
#include "rgb_matrix.h"
led_config_t g_led_config;
uint8_t rgb_matrix_is_enabled(void){return 1;}
uint8_t rgb_matrix_get_val(void){return 64;}
void rgb_matrix_set_color_all(uint8_t r,uint8_t g,uint8_t b){(void)r;(void)g;(void)b;}
void rgb_matrix_set_color(int i,uint8_t r,uint8_t g,uint8_t b){assert(i>=0&&i<87);(void)r;(void)g;(void)b;}
#endif
#ifdef FUNCTIONAL_RGB_COEXIST
#include "rgb_matrix.h"
#endif
#ifdef FUNCTIONAL_INTEGRATION
#include "bluetooth.h"
#include "bt_state.h"
#include "host.h"
#endif
mock_gpio_t mock_gpio0,mock_gpio3;
mock_sys_t mock_sys;
static uint32_t regs[9],now,sweeps=1;
static uint16_t margins[2]={512,1024};
static uint8_t rx[16],tx[8],wire[16384];
static unsigned nr,nt,nwire,locks,resets;
static bool rgb_in_callback;
static void fifo_reset(void){nr=nt=0;regs[R_RIS]=0;resets++;}
void chSysLock(void){assert(!locks && !rgb_in_callback);locks=1;}
void chSysUnlock(void){assert(locks==1);locks=0;}
void nvicDisableVector(unsigned i){assert(i==6);}
void nvicEnableVector(unsigned i,unsigned p){assert(i==6 && p==0);}
void NVIC_ClearPendingIRQ(unsigned i){assert(i==6);}
uint32_t mock_spi_read(unsigned r){
 if(r==R_CTRL0)regs[r]&=~0xC0u;
 if(r==R_STAT)return regs[r]|(nr?0:4)|(nt==8?2:0);
 if(r==R_RIS)return regs[r]|(nr?4:0);
 if(r==R_DATA){assert(nr);uint8_t b=rx[0];memmove(rx,rx+1,--nr);return b;}
 return regs[r];
}
void mock_spi_write(unsigned r,uint32_t v){
 if(r==R_DATA){assert(nt<8);tx[nt++]=v;return;}
 if(r==R_CTRL0){
  if(v&0xC0)fifo_reset();
  if((regs[r]&4) && !(v&4) && (v&1)){assert(nt>0);assert(!(mock_gpio0.BSET&1));}
 }
 regs[r]=v;
 if(r==R_IC)regs[R_RIS]&=~v;
}
uint32_t bt_stack_probe_sweeps(void){return sweeps;}
uint16_t bt_stack_probe_unused(uint8_t bank){return margins[bank];}
void bt_stack_probe_init(void){}
void bt_stack_probe_step(void){}
void bt_debug_event(uint8_t c,uint8_t v){(void)c;(void)v;}
void bt_debug_frame(bool t,const bt_frame_t *f){(void)t;(void)f;}
void bt_debug_rx_capture(const uint8_t *d,uint8_t n,uint8_t r,uint32_t t){(void)d;(void)n;(void)r;(void)t;}
void Vector58(void);
static void clock_words_impl(unsigned count){
 assert(!(regs[R_CTRL0]&4));
 for(unsigned i=0;i<count;i++){
  if(!nt || nr==8){regs[R_RIS]|=1;break;} /* bounded FIFO overflow/underflow fixture */
  assert(nwire<sizeof wire);wire[nwire++]=tx[0];memmove(tx,tx+1,--nt);rx[nr++]=0;
 }
 Vector58();assert(!locks);
}
#ifdef FUNCTIONAL_RGB_COEXIST
#include "functional_rgb_fixture.h"
static void clock_words(unsigned n){rgb_cycle(n);}
#else
#define clock_words clock_words_impl
#endif
static void incoming(uint8_t a,uint8_t b,uint8_t c){
 mock_gpio0.DATA=0x22;
 const uint8_t v[]={a,b,c};for(unsigned i=0;i<3;i++){rx[nr++]=v[i];Vector58();}
}
static void ready(void){
 now+=300;mock_gpio0.DATA=0x20;mock_gpio3.DATA=0x30;mock_gpio0.BSET=0;
 regs[R_STAT]=0;sweeps=1;margins[0]=512;margins[1]=1024;
 bt_spi_reinit(now);bt_spi_task(now);bt_spi_task(now+1);now+=6;bt_spi_task(now);
 assert(regs[R_CTRL0]==0x70D && regs[R_IE]==5);
}
#ifndef FUNCTIONAL_INTEGRATION
int main(void){
#ifdef FUNCTIONAL_RGB_COEXIST
 rgb_init_fixture();
#endif
 bt_frame_t f;uint8_t report[15]={0};
 for(unsigned kind=0;kind<4;kind++){
  ready();
  if(kind==0)bt_encode_command(&f,BT_CMD_BATTERY);
  if(kind==1)bt_encode_keyboard(&f,report,8);
  if(kind==2)bt_encode_bitmap(&f,report,15);
  if(kind==3)bt_encode_system(&f,0);
  sweeps=0;assert(!bt_spi_ops.start(&f));sweeps=1;
  margins[0]=252;assert(!bt_spi_ops.start(&f));margins[0]=512;
  margins[1]=508;assert(!bt_spi_ops.start(&f));margins[1]=1024;
  mock_gpio3.DATA=0x10;assert(!bt_spi_ops.start(&f));mock_gpio3.DATA=0x30;
  assert(bt_spi_ops.start(&f));assert(!bt_spi_ops.start(&f));bt_spi_task(++now);
  assert(nt==(f.length>8?8:f.length) && regs[R_CTRL0]==0x709 && mock_gpio0.BSET==1);
  unsigned start=nwire,remaining=f.length;
  while(remaining){unsigned n=remaining>8?8:remaining;clock_words(n);remaining-=n;}
  assert(nwire-start==f.length && !memcmp(wire+start,f.data,f.length));
  assert(bt_spi_ops.poll()==BT_HW_DONE && regs[R_CTRL0]==0x70D);
  incoming(0xB6,0x5A,4);uint16_t entry;
  assert(bt_spi_take(&entry) && entry==0x1B6);assert(bt_spi_take(&entry) && entry==0x5A);
  assert(bt_spi_take(&entry) && entry==4);assert(!bt_spi_take(&entry));
 }
#ifdef FUNCTIONAL_RGB_COEXIST
 for(unsigned repeat=0;repeat<57;repeat++){
  ready();bt_encode_keyboard(&f,report,8);assert(bt_spi_ops.start(&f));bt_spi_task(++now);
  clock_words(8);clock_words(1);assert(bt_spi_ops.poll()==BT_HW_DONE);
 }
 rgb_color_sweeps();assert(preemptions>=114);
#endif
 ready();bt_encode_command(&f,BT_CMD_REPLY_0B);assert(!bt_spi_ops.start(&f));
 bt_encode_command(&f,BT_CMD_BATTERY);assert(bt_spi_ops.start(&f));bt_spi_task(++now);clock_words(1);
 mock_gpio0.DATA=0;regs[R_STAT]=16;unsigned before=resets;bt_spi_ops.abort();
 assert((regs[R_CTRL0]&4) && !regs[R_IE]);bt_spi_task(now+100);assert(resets==before);
 mock_gpio0.DATA=0x20;regs[R_STAT]=0;bt_spi_task(now+101);assert(resets==before+1);
 ready();assert(bt_spi_ops.start(&f));bt_spi_task(++now);mock_gpio3.DATA=0x10;bt_spi_task(++now);
 assert(bt_spi_ops.poll()==BT_HW_FAULT && (regs[R_CTRL0]&4));bt_spi_ops.abort();
 ready();assert(bt_spi_ops.start(&f));bt_spi_task(++now);clock_words(4);
 assert(bt_spi_ops.poll()==BT_HW_FAULT && (regs[R_CTRL0]&4));bt_spi_ops.abort();
 ready();bt_encode_keyboard(&f,report,8);assert(bt_spi_ops.start(&f));bt_spi_task(++now);clock_words(9);
 assert(bt_spi_ops.poll()==BT_HW_FAULT && (regs[R_CTRL0]&4));
 puts("Functional SPI PASS: real FIFO8, preload/MISO/request order, burst2/3/9/16, fast RX, stack gates, no parallel TX, mode/extra/partial faults and idle-only reset");
}
#else
static host_driver_t *host;
static unsigned usb_keys;
static report_keyboard_t usb_last;
#ifdef K8_FACTORY_KEYS
static report_keyboard_t qmk_report;
report_keyboard_t *keyboard_report = &qmk_report;
static uint8_t real_mods, weak_mods;
uint8_t get_mods(void){return real_mods;}
uint8_t get_weak_mods(void){return weak_mods;}
uint8_t has_anykey(report_keyboard_t *p){for(unsigned i=0;i<6;i++)if(p->keys[i])return 1;return 0;}
void k8_factory_status(uint8_t code){(void)code;}
bool k8_factory_idle(void){return true;}
#endif
static uint32_t matrix[6];
uint32_t layer_state;
extern bt_state_t k8_bt_state;
extern bt_transport_t k8_bt_link;
uint32_t timer_read32(void){return now;}
uint16_t timer_read(void){return now;}
uint32_t matrix_get_row(uint8_t r){return matrix[r];}
void host_set_driver(host_driver_t *d){host=d;}
host_driver_t *host_get_driver(void){return host;}
static uint8_t leds(void){return 0;}
static void keyboard(report_keyboard_t *p){usb_keys++;usb_last=*p;}
static void mouse(report_mouse_t *p){(void)p;}
static uint16_t last_usb_usage;
static void usage(uint16_t u){last_usb_usage=u;}
static host_driver_t usb={leds,keyboard,mouse,usage,usage,NULL};
void clear_keyboard(void){report_keyboard_t zero={0};host->send_keyboard(&zero);host->send_consumer(0);host->send_system(0);}
void bt_rgb_boot_init(void){}
uint8_t bt_rgb_boot_enabled(void){return 0;}
uint8_t bt_rgb_boot_mode(void){return 41;}
static void task(void){now++;k8_bt_task();mock_gpio0.BSET=0;}
static void pump(unsigned n){
 for(unsigned i=0;i<n;i++){
  mock_gpio0.DATA=0x20;task();
  if(bt_spi_phase()==4)clock_words(1);
 }
 task();
}
static unsigned occurrences(uint8_t last){
 unsigned n=0;for(unsigned i=0;i+2<nwire;i++)if(wire[i]==0xA6 && wire[i+1]==0x51 && wire[i+2]==last)n++;return n;
}
int main(void){
 host=&usb;mock_gpio0.DATA=0x20;mock_gpio3.DATA=0x10;k8_bt_init();task();
 report_keyboard_t key={0};key.keys[0]=4;host->send_keyboard(&key);assert(usb_keys==1 && usb_last.keys[0]==4);
 const uint16_t media_usages[]={0x6F,0x70,0xB6,0xCD,0xB5,0xE2,0xEA,0xE9,0x2A0};
 for(unsigned i=0;i<sizeof media_usages/sizeof *media_usages;i++){
  host->send_consumer(media_usages[i]);assert(last_usb_usage==media_usages[i]);host->send_consumer(0);assert(!last_usb_usage);
 }

 mock_gpio3.DATA=0x30;task();now+=20;task();pump(2200);
 assert(k8_bt_state.route==BT_ROUTE_CYPRESS && !k8_bt_state.switching);
 assert(occurrences(0x81)==1 && occurrences(0x75)==1);
 unsigned prior_usb=usb_keys;host->send_keyboard(&key);assert(usb_keys==prior_usb);
 layer_state=2;keyrecord_t press={.event={true}};assert(!k8_bt_process_record(KC_1,&press));
 pump(3400);assert(occurrences(0x89)==1);pump(1000);assert(occurrences(0x89)==1);
 press.event.pressed=false;layer_state=0;assert(!k8_bt_process_record(KC_1,&press));
 incoming(0xB6,0x51,0x77);task();assert(k8_bt_state.radio==BT_RADIO_PAIRING);
 pump(100);unsigned pin_start=nwire;key.keys[0]=0x1E;host->send_keyboard(&key);pump(60);
 assert(nwire-pin_start==9 && wire[pin_start]==0xA1 && wire[pin_start+3]==0x1E);
 memset(&key,0,sizeof key);host->send_keyboard(&key);pump(60);key.keys[0]=4;
 incoming(0xB6,0x51,0x76);task();pump(200);assert(k8_bt_state.radio==BT_RADIO_CONNECTED);
 unsigned start=nwire;host->send_keyboard(&key);pump(60);
 const uint8_t expected[]={0xA1,0,0,4,0,0,0,0,0};assert(nwire-start==9 && !memcmp(wire+start,expected,9));
 memset(&key,0,sizeof key);start=nwire;host->send_keyboard(&key);pump(60);assert(nwire-start==9);
 for(unsigned i=1;i<9;i++)assert(!wire[start+i]);
/* Actual functional adapter: all required Consumer usages and releases use
  * the existing A3 high-byte/low-byte wire format; no new Cypress command. */
 for(unsigned i=0;i<sizeof media_usages/sizeof *media_usages;i++){
  unsigned first=nwire;host->send_consumer(media_usages[i]);pump(60);
  assert(nwire-first==3 && wire[first]==0xA3 && wire[first+1]==(media_usages[i]>>8) && wire[first+2]==(media_usages[i]&255));
  first=nwire;host->send_consumer(0);pump(60);
  assert(nwire-first==3 && wire[first]==0xA3 && !wire[first+1] && !wire[first+2]);
 }
#ifdef K8_STATUS_POWER
 /* Fixed Feature command arms only local RGB idle; it emits no SPI command. */
 pump(3100);unsigned idle_wire=nwire;
 k8_bt_debug_command((const uint8_t *)"K8DI",4);task();
 uint8_t diagnostic[24];k8_feedback_diag(diagnostic);assert(diagnostic[16]&128);
 now+=10000;task();k8_feedback_diag(diagnostic);assert(diagnostic[16]&4 && nwire==idle_wire);
 keyrecord_t wake_record={.event={true}};assert(k8_feedback_key(KC_A,&wake_record));
 key.keys[0]=4;start=nwire;host->send_keyboard(&key);pump(60);
 assert(nwire-start==9 && wire[start]==0xA1 && wire[start+3]==4);
 k8_feedback_diag(diagnostic);assert(!(diagnostic[16]&(4|128)));
 wake_record.event.pressed=false;assert(k8_feedback_key(KC_A,&wake_record));
 memset(&key,0,sizeof key);host->send_keyboard(&key);pump(60);
 assert(!occurrences(0x65) && !occurrences(0x68) && !occurrences(0x70));
#endif
 mock_gpio3.DATA=0x10;task();now+=20;task();pump(600);
 assert(k8_bt_state.route==BT_ROUTE_USB && !k8_bt_state.switching);
 key.keys[0]=5;host->send_keyboard(&key);assert(usb_last.keys[0]==5);
#ifdef K8_FACTORY_KEYS
 /* OS switch remains deferred until both physical and QMK reports are up. */
 assert(!k8_bt_is_mac());
 mock_gpio3.DATA=0;matrix[0]=1;real_mods=4;qmk_report.mods=4;
 task();now+=25;task();assert(!k8_bt_is_mac());
 key.mods=4;host->send_keyboard(&key);assert(usb_last.mods==4);
 matrix[0]=0;task();assert(!k8_bt_is_mac());
 real_mods=0;memset(&qmk_report,0,sizeof qmk_report);task();assert(k8_bt_is_mac());
 key.mods=0x44;host->send_keyboard(&key);assert(usb_last.mods==0x88);
 key.mods=0x88;host->send_keyboard(&key);assert(usb_last.mods==0x44);
 /* Same physical modifiers are mapped exactly once on the Bluetooth wire. */
 mock_gpio3.DATA=0x20;task();now+=25;task();pump(2300);
 assert(occurrences(0x74)==1 && k8_bt_is_mac());
 incoming(0xB6,0x51,0x76);task();pump(120);
 key.mods=4;start=nwire;host->send_keyboard(&key);pump(60);
 assert(nwire-start==9 && wire[start]==0xA1 && wire[start+1]==8);
 memset(&key,0,sizeof key);host->send_keyboard(&key);pump(60);
 mock_gpio3.DATA=0x10;task();now+=25;task();pump(600);
 assert(k8_bt_state.route==BT_ROUTE_USB && !k8_bt_is_mac());
#endif
 /* No raw reinit/off/on commands may bypass the functional state machine. */
 k8_bt_debug_command((const uint8_t *)"K8D0",4);task();assert(k8_bt_state.route==BT_ROUTE_USB);
 /* No Cypress clocks: bounded foreground work, no retries, USB remains recoverable. */
 mock_gpio3.DATA=0x30;task();now+=20;task();
 for(unsigned i=0;i<2500;i++)task();
 assert(k8_bt_link.stats.timeouts && !k8_bt_link.count);
 mock_gpio3.DATA=0x10;task();now+=20;task();pump(600);assert(k8_bt_state.route==BT_ROUTE_USB);
 bt_transport_t bounded;bt_transport_init(&bounded,&bt_spi_ops,NULL);bt_frame_t frame;
 const uint8_t zero[8]={0};bt_encode_keyboard(&frame,zero,8);
 for(unsigned i=0;i<BT_QUEUE_CAPACITY;i++)assert(bt_transport_submit(&bounded,&frame));
 assert(!bt_transport_submit(&bounded,&frame) && bounded.stats.queue_full==1);
 bt_transport_release_all(&bounded);assert(bounded.count==4);
 const uint8_t kinds[]={0xA1,0xA2,0xA3,0xA4};
 for(unsigned i=0;i<4;i++){
  assert(bounded.queue[i].data[0]==kinds[i]);
  for(unsigned j=1;j<bounded.queue[i].length;j++)assert(!bounded.queue[i].data[j]);
 }
 bt_transport_receive(&bounded,0xB6,now);bt_transport_task(&bounded,now+1);
 assert(!bounded.active && bounded.rx_length==1);
 puts("Functional QMK PASS: Cable USB, startup slot/OS, one explicit pairing hold, event mapping, keyboard down/up bytes, release barrier, no raw reinit and absent Cypress");
}
#endif
