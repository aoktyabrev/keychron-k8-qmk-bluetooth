#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "bluetooth.h"
#include "bt_state.h"
#include "bt_spi_sn32.h"
#include "bt_debug.h"
#include "bt_hal.h"
#ifdef K8_BT_DIAGNOSTICS_V2
#include "bt_metrics.h"
void bt_debug_clear_stats(void) {}
#endif
#include "host.h"

mock_gpio_t mock_gpio0,mock_gpio3;
mock_sys_t mock_sys;
static uint32_t regs[9],now,matrix[6];
static uint8_t input_byte,wire[4096];
static bool has_input;
static unsigned wire_length,usb_keys,usb_consumer,usb_system;
static report_keyboard_t usb_last;
static host_driver_t *host;
uint32_t layer_state;
extern bt_transport_t k8_bt_link;
extern bt_state_t k8_bt_state;
void Vector58(void);
void chSysLock(void){}
void chSysUnlock(void){}
void nvicDisableVector(unsigned i){assert(i==6);}
void nvicEnableVector(unsigned i,unsigned p){assert(i==6&&p==0);}
void NVIC_ClearPendingIRQ(unsigned i){assert(i==6);}
uint32_t mock_spi_read(unsigned r) {
    if(r==R_CTRL0)regs[r]&=~0xC0u;
    if(r==R_STAT)return has_input?0:4;
    if(r==R_RIS)return has_input?4:0;
    if(r==R_DATA){assert(has_input);has_input=false;return input_byte;}
    return regs[r];
}
void mock_spi_write(unsigned r,uint32_t v){
    regs[r]=v;
    if(r==R_CTRL0&&(v&0xC0))has_input=false;
    if(r==R_DATA){assert(wire_length<sizeof(wire));wire[wire_length++]=v;}
}
uint32_t timer_read32(void){return now;}
uint16_t timer_read(void){return now;}
uint32_t matrix_get_row(uint8_t r){return matrix[r];}
void host_set_driver(host_driver_t *h){host=h;}
host_driver_t *host_get_driver(void){return host;}
static uint8_t leds(void){return 2;}
static void keyboard(report_keyboard_t *r){++usb_keys;usb_last=*r;}
static void mouse(report_mouse_t *r){(void)r;}
static void consumer(uint16_t r){++usb_consumer;(void)r;}
static void system_report(uint16_t r){++usb_system;(void)r;}
static host_driver_t usb={leds,keyboard,mouse,system_report,consumer,NULL};
void clear_keyboard(void){report_keyboard_t z={0};host->send_keyboard(&z);host->send_consumer(0);host->send_system(0);}
void bt_debug_frame(bool tx,const bt_frame_t *f){(void)tx;(void)f;}
void bt_debug_event(uint8_t c,uint8_t v){(void)c;(void)v;}
static void irq_byte(uint8_t b){input_byte=b;has_input=true;Vector58();}
static void task(unsigned step){now+=step;k8_bt_task();}
static void pump(unsigned steps) {
    mock_gpio0.DATA=0x20; /* scripted A1 low, CS inactive between injected bytes */
    for(unsigned i=0;i<steps;++i){task(1);if(bt_spi_phase()==4)irq_byte(0);}
    task(1);
}
static void incoming(uint8_t a,uint8_t b,uint8_t c) {
    mock_gpio0.DATA=0x22;irq_byte(a);irq_byte(b);irq_byte(c);task(1);
}
int main(void) {
    host=&usb;mock_gpio0.DATA=0x20;mock_gpio3.DATA=0x10;
    k8_bt_init();task(1);
    report_keyboard_t r={0};r.keys[0]=4;host->send_keyboard(&r);
    assert(usb_keys==1 && usb_last.keys[0]==4);
    mock_gpio3.DATA=0x30;task(1);task(20);
    assert(k8_bt_state.route==BT_ROUTE_CYPRESS && !k8_bt_state.switching);
    assert(usb_last.keys[0]==0 && usb_consumer && usb_system);
    unsigned usb_before=usb_keys;
    host->send_keyboard(&r);assert(usb_keys==usb_before); /* no USB leak while BT unknown */
    pump(80);assert(!k8_bt_link.count);
    wire_length=0;layer_state=2;keyrecord_t key={.event={true}};
    assert(!k8_bt_process_record(KC_1,&key));
    layer_state=0;key.event.pressed=false;assert(!k8_bt_process_record(KC_1,&key));
    assert(!k8_bt_state.held);pump(80);
    assert(wire_length==9+16+3+2+3);
    const uint8_t select[]={0xA6,0x51,0x81};assert(!memcmp(wire+30,select,sizeof(select)));
    incoming(0xB6,0x51,0x76);pump(100);
    now=2100;pump(60); /* serialized startup select and OS; no fabricated SCK frequency */
    assert(k8_bt_state.radio==BT_RADIO_CONNECTED && !k8_bt_link.count);
    wire_length=0;host->send_keyboard(&r);pump(20);
    const uint8_t expected[]={0xA1,0,0,4,0,0,0,0,0};
    assert(wire_length==sizeof(expected) && !memcmp(wire,expected,sizeof(expected)));
    wire_length=0;host->send_consumer(0xB5);host->send_system(0x83);pump(20);
    const uint8_t media[]={0xA3,0,0xB5,0xA4,4};assert(wire_length==sizeof(media)&&!memcmp(wire,media,sizeof(media)));
    /* Cable switch: old BT release frames complete, but held keys prevent route commit. */
    matrix[0]=1;mock_gpio3.DATA=0x10;task(1);task(20);assert(k8_bt_state.switching);
    wire_length=0;pump(80);assert(k8_bt_state.switching);
    assert(wire_length==9+16+3+2);
    unsigned start=0;const uint8_t sizes[]={9,16,3,2},kinds[]={0xA1,0xA2,0xA3,0xA4};
    for(unsigned i=0;i<4;++i){assert(wire[start]==kinds[i]);for(unsigned j=1;j<sizes[i];++j)assert(!wire[start+j]);start+=sizes[i];}
    matrix[0]=0;task(1);assert(k8_bt_state.route==BT_ROUTE_USB && !k8_bt_state.switching);
    host->send_keyboard(&r);assert(usb_keys==usb_before+1 && usb_last.keys[0]==4);
    k8_bt_debug_command((const uint8_t *)"K8D0",4);task(1);assert(k8_bt_state.route==BT_ROUTE_OFF);
    usb_before=usb_keys;host->send_keyboard(&r);assert(usb_keys==usb_before && !(regs[R_CTRL0]&1));
    k8_bt_debug_command((const uint8_t *)"K8D1",4);task(1);assert(k8_bt_state.route==BT_ROUTE_USB);
    /* Without Cypress: no IRQs, bounded failures, keyboard task keeps returning. */
    mock_gpio3.DATA=0x30;task(1);task(20);now+=2000;
    for(unsigned i=0;i<1000;++i)task(1);
    assert(k8_bt_link.stats.timeouts && !k8_bt_link.count);
#ifdef K8_BT_DIAGNOSTICS_V2
    bt_spi_stats_t before, after; bt_spi_stats(&before);
    uint32_t mode=mock_gpio0.MODE, cfg=mock_gpio0.CFG, ctrl=regs[R_CTRL0];
    unsigned saved_wire=wire_length;
    k8_bt_debug_command((const uint8_t *)"K8DS",4);task(1);bt_spi_stats(&after);
    assert(bt_metrics_get()->generation==1 && !k8_bt_link.stats.timeouts);
    assert(!after.irq && !after.resets && !after.fifo_errors);
    assert(mock_gpio0.MODE==mode && mock_gpio0.CFG==cfg && regs[R_CTRL0]==ctrl && wire_length==saved_wire);
#endif
    puts("QMK adapter: USB/BT routing, no leakage, release barrier, Fn release, soft Off and absent Cypress passed");
}
