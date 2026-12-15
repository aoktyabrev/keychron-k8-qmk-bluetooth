#include "bluetooth.h"
#include "bt_c1.h"
#include "bt_state.h"
#include "bt_debug.h"
#include "bt_metrics.h"
#include "bt_spi_sn32.h"
#include "host.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
#ifdef K8_BT_C3
#include "bt_query.h"
#include "bt_stack_probe.h"
static unsigned query_starts,probe_steps;
void bt_query_start(void){++query_starts;}
void bt_query_task(uint32_t t,bool usb,bool bt){(void)t;(void)usb;(void)bt;}
void bt_stack_probe_init(void){probe_steps=0;}
void bt_stack_probe_step(void){++probe_steps;}
#endif
extern bt_transport_t k8_bt_link;
extern bt_state_t k8_bt_state;
uint32_t layer_state=2;
bool bt_c1_test_usb_active=true;
static uint32_t now;
static unsigned requests,driver_sets,boot_calls,frames;
static bt_c1_diag_t d;
static uint8_t pins=0xA0;
void chSysLock(void){}
void chSysUnlock(void){}
uint32_t timer_read32(void){return now;}
uint16_t timer_read(void){return now;}
void host_set_driver(host_driver_t *driver){(void)driver;++driver_sets;}
host_driver_t *host_get_driver(void){return NULL;}
void clear_keyboard(void){assert(false);}
void bt_rgb_boot_init(void){++boot_calls;}
uint8_t bt_rgb_boot_mode(void){return 41;}
uint8_t bt_rgb_boot_enabled(void){return
#ifdef K8_BT_RGB_TX_LOAD
1
#else
0
#endif
;}
static bool generic_start(const bt_frame_t *f){(void)f;assert(false);return false;}
static bt_hw_result_t poll(void){assert(false);return BT_HW_FAULT;}
static void abort_tx(void){assert(false);}
const bt_hw_ops_t bt_spi_ops={generic_start,poll,abort_tx};
void bt_spi_init(uint32_t t){(void)t;}
void bt_spi_task(uint32_t t){(void)t;}
void bt_spi_reinit(uint32_t t){(void)t;assert(false);}
void bt_spi_off(void){assert(false);}
bool bt_spi_take(uint16_t *entry){(void)entry;return false;}
uint8_t bt_spi_pins(void){return pins;}
void bt_spi_clear_stats(void){}
void bt_debug_clear_stats(void){}
void bt_debug_event(uint8_t code,uint8_t value){(void)code;(void)value;}
void bt_debug_rx_capture(const uint8_t *data,uint8_t n,uint8_t result,uint32_t t){(void)data;(void)n;(void)result;(void)t;}
void bt_debug_frame(bool tx,const bt_frame_t *f){assert(tx && f->length==3 && !memcmp(f->data,"\xA6\x51\x61",3));++frames;}
void k8_bt_debug_task(uint32_t t){(void)t;}
bool bt_spi_c1_request(uint32_t t,bool usb,bool empty,bool dark){assert(usb==bt_c1_test_usb_active && empty);
#ifdef K8_BT_RGB_TX_LOAD
 assert(!dark);
#else
 assert(dark);
#endif
 ++requests;d.request_ms=t;++d.request_id;d.status=C1_PREPARING;return usb;}
void bt_spi_c1_task(uint32_t t,bool usb){(void)t;assert(usb==bt_c1_test_usb_active);}
void bt_spi_c1_diag(bt_c1_diag_t *out){*out=d;}
int main(void){
 k8_bt_init();assert(boot_calls==1);
 for(now=0;now<20000;now+=10)k8_bt_task();
 assert(!requests && !frames && !driver_sets);
 keyrecord_t key={.event={.pressed=true}};
 assert(k8_bt_process_record(KC_B,&key));assert(k8_bt_process_record(KC_1,&key));
 const uint8_t bad[]="K8DQx";k8_bt_debug_command(bad,5);k8_bt_task();assert(!requests);
 uint8_t packet[32]={'K','8','D','Q'};packet[31]=1;k8_bt_debug_command(packet,32);k8_bt_task();assert(!requests);
 packet[31]=0;k8_bt_debug_command(packet,32);k8_bt_task();assert(requests==1 && frames==1);
 for(unsigned i=0;i<100;++i){++now;k8_bt_task();}assert(requests==1);
 d.status=C1_COMPLETE;k8_bt_task();k8_bt_task();assert(k8_bt_link.stats.completed==1);
 for(unsigned i=0;i<3;++i){packet[3]="R01"[i];k8_bt_debug_command(packet,32);k8_bt_task();}assert(requests==1);
 packet[3]='Q';bt_c1_test_usb_active=false;k8_bt_debug_command(packet,32);k8_bt_task();assert(requests==2 && frames==1);
 bt_c1_test_usb_active=true;for(unsigned i=0;i<20;++i){++now;k8_bt_task();}assert(requests==2);
 assert(k8_bt_state.route==BT_ROUTE_USB && !k8_bt_link.count && !k8_bt_link.active && !driver_sets);
#ifdef K8_BT_C3
 assert(query_starts==1 && probe_steps>2000);
 _Static_assert(BT_QUEUE_CAPACITY==1,"C3 must not reserve the unused generic queue");
#endif
 puts("C1 QMK integration: no automatic/Fn/generic TX, exact diagnostic command, no USB rerouting or reconnect replay passed");
}
