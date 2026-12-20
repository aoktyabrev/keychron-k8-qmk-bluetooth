/* SPDX-License-Identifier: GPL-2.0-or-later
 * Copyright 2026 Artem Oktyabrev */
/* Actual QMK adapter/transport/state/codec; scripted hardware completion only.
 * This fixture does not emulate Cypress RF, wake-up or wire-level delivery. */
#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "bluetooth.h"
#include "bt_state.h"
#include "bt_spi_sn32.h"
#include "bt_stack_probe.h"
#include "bt_debug.h"
#include "host.h"

extern bt_transport_t k8_bt_link;
extern bt_state_t k8_bt_state;
static uint32_t now, matrix[6];
static uint8_t pins=0x60;
static bool start_ready=true, in_flight, locked;
static bt_hw_result_t result=BT_HW_DONE;
static bt_frame_t attempts[128];
static unsigned starts, aborts, clears, usb_reports;
static host_driver_t *host;
uint32_t layer_state;
#ifdef K8_BLUETOOTH_DEBUG
uint8_t bt_rgb_boot_mode(void){return 0;}
uint8_t bt_rgb_boot_enabled(void){return 1;}
uint8_t bt_spi_phase(void){return 2;}
void bt_spi_registers(uint32_t out[6]){memset(out,0,6*sizeof *out);}
void bt_spi_stats(bt_spi_stats_t *s){memset(s,0,sizeof *s);}
void k8_feedback_diag(uint8_t p[24]){memset(p,0,24);}
bool k8_feedback_test_idle(uint32_t t,bool b,bool i){(void)t;(void)b;(void)i;return false;}
#endif
static bool usb_suspended, usb_wakeup_allowed, usb_lights_off;
static unsigned usb_wakeups;
bool k8_usb_suspended(void){return usb_suspended;}
bool k8_usb_wakeup_allowed(void){return usb_wakeup_allowed;}
void k8_usb_sleep(void){usb_lights_off=true;}
void k8_usb_resume(void){usb_lights_off=false;}
void k8_usb_wakeup(void){++usb_wakeups;usb_suspended=false;}

static bool start(const bt_frame_t *frame) {
    assert(!in_flight);
    if (!start_ready) return false;
    assert(starts < sizeof attempts/sizeof *attempts);
    attempts[starts++]=*frame;in_flight=true;return true;
}
static bt_hw_result_t poll(void) {
    assert(in_flight);
    if(result==BT_HW_DONE)in_flight=false;
    return result;
}
static void abort_tx(void){++aborts;in_flight=false;}
const bt_hw_ops_t bt_spi_ops={start,poll,abort_tx};
void bt_spi_init(uint32_t t){(void)t;}
void bt_spi_task(uint32_t t){(void)t;}
void bt_spi_reinit(uint32_t t){(void)t;}
void bt_spi_off(void){}
bool bt_spi_take(uint16_t *v){(void)v;return false;}
uint8_t bt_spi_pins(void){return pins;}
void bt_spi_clear_stats(void){}
void bt_stack_probe_init(void){}
void bt_stack_probe_step(void){}
uint32_t bt_stack_probe_sweeps(void){return 1;}
uint16_t bt_stack_probe_unused(uint8_t bank){return bank?1024:512;}
uint32_t timer_read32(void){return now;}
uint16_t timer_read(void){return (uint16_t)now;}
uint32_t matrix_get_row(uint8_t r){return matrix[r];}
void chSysLock(void){assert(!locked);locked=true;}
void chSysUnlock(void){assert(locked);locked=false;}
static uint8_t leds(void){return 0;}
static void keyboard(report_keyboard_t *p){(void)p;++usb_reports;}
static void usage(uint16_t u){(void)u;}
static host_driver_t usb={leds,keyboard,NULL,usage,usage,NULL};
void host_set_driver(host_driver_t *driver){host=driver;}
host_driver_t *host_get_driver(void){return host;}
void clear_keyboard(void){
    ++clears;report_keyboard_t zero={0};
    host->send_keyboard(&zero);host->send_consumer(0);host->send_system(0);
}
static void step(unsigned elapsed){now+=elapsed;k8_bt_task();assert(!locked);assert(k8_bt_link.count<=BT_QUEUE_CAPACITY);}
static void pump(unsigned steps){for(unsigned i=0;i<steps;++i)step(1);}
static void event(uint8_t code){
    bt_transport_receive(&k8_bt_link,0xB6,now);
    bt_transport_receive(&k8_bt_link,0x51,now);
    bt_transport_receive(&k8_bt_link,code,now);
}
static void key(uint8_t mods,uint8_t code){
    report_keyboard_t r={.mods=mods};r.keys[0]=code;host->send_keyboard(&r);
}
static void established(void){
    host=&usb;k8_bt_init();step(1);
    pins=0xE0;step(1);step(20);pump(2100);
    event(0x76);pump(20);
    assert(k8_bt_state.radio==BT_RADIO_CONNECTED && !k8_bt_state.switching);
    assert(k8_bt_state.route==BT_ROUTE_CYPRESS && !k8_bt_link.count);
    starts=clears=aborts=0;
}
static void fresh_key(void){
    unsigned first=starts;
    key(2,4);pump(2);
    assert(starts==first+1 && attempts[first].length==9);
    const uint8_t expected[]={0xA1,2,0,4,0,0,0,0,0};
    assert(!memcmp(attempts[first].data,expected,sizeof expected));
    key(0,0);pump(2);assert(starts==first+2);
}
static void neutral(unsigned first){
    const uint8_t kinds[]={0xA1,0xA2,0xA3,0xA4};
    assert(starts>=first+4);
    for(unsigned i=0;i<4;++i){
        const bt_frame_t *f=&attempts[first+i];assert(f->data[0]==kinds[i]);
        for(unsigned j=1;j<f->length;++j)assert(!f->data[j]);
    }
}
static void fail_report(bool timeout){
    unsigned before=aborts;
    matrix[0]=1;result=timeout?BT_HW_BUSY:BT_HW_FAULT;
    key(2,4);step(1);assert(k8_bt_link.active);
    step(timeout?BT_TX_TIMEOUT_MS:1);
    assert(aborts==before+1);
    assert(k8_bt_state.radio==BT_RADIO_CONNECTED); /* no fabricated RF event */
    assert(k8_bt_link.count==4);result=BT_HW_DONE;
}
static unsigned os_commands(unsigned from,uint8_t code){
    unsigned n=0;
    for(unsigned i=from;i<starts;++i)
        if(attempts[i].length==3 && attempts[i].data[0]==0xA6 && attempts[i].data[2]==code)++n;
    return n;
}
int main(int argc,char **argv){
    assert(argc==2);
    if(!strcmp(argv[1],"startup")){
        host=&usb;k8_bt_init();step(1);pins=0xE0;step(1);step(20);
        assert(k8_bt_link.count==4);event(0x78);event(0x76);
        unsigned count=k8_bt_link.count;key(2,4);assert(k8_bt_link.count==count);
        for(unsigned i=0;i<100;++i){event(0x76);step(1);}
        assert(starts==4 && !k8_bt_link.count);neutral(0);
        key(2,4);assert(!k8_bt_link.count); /* no early startup admission */
        step(2000);pump(6);
        assert(starts==6 && attempts[4].data[2]==0x81 && attempts[5].data[2]==0x75);
        fresh_key();puts("Reliability PASS: startup");return 0;
    }
    if(!strcmp(argv[1],"usb_suspend")){
        host=&usb;k8_bt_init();step(1);step(25);
        assert(k8_bt_state.route==BT_ROUTE_USB && !k8_bt_state.switching);
        usb_suspended=true;step(1);assert(usb_lights_off && !usb_wakeups);
        matrix[0]=1;pump(600);assert(!usb_wakeups); /* host did not enable remote wakeup */
        usb_wakeup_allowed=true;step(1);assert(usb_wakeups==1);
        step(1);assert(!usb_lights_off); /* bus resumed: lights restored */
        matrix[0]=0;usb_suspended=true;step(1);assert(usb_lights_off);
        pump(600);assert(usb_wakeups==1); /* no key: no wakeup */
        matrix[0]=1;step(1);assert(usb_wakeups==2);
        usb_suspended=true;pump(100);assert(usb_wakeups==2); /* rate limited */
        pump(450);assert(usb_wakeups==3);
        matrix[0]=0;usb_suspended=true;step(1);assert(usb_lights_off);
        pins=0xE0;step(1);step(20);step(1); /* Bluetooth route ignores USB suspend */
        assert(!usb_lights_off);
        matrix[0]=1;pump(600);assert(usb_wakeups==3);
        puts("Reliability PASS: usb_suspend");return 0;
    }
    established();
    if(!strcmp(argv[1],"normal")){
        fresh_key();assert(!aborts);
    } else if(!strcmp(argv[1],"fault") || !strcmp(argv[1],"timeout")){
        fail_report(!strcmp(argv[1],"timeout"));
        unsigned first=starts;key(2,5);pump(12);neutral(first);
        assert(starts==first+4 && !k8_bt_link.count); /* held key stays quarantined */
        matrix[0]=0;step(1);fresh_key(); /* no new CONNECTED and no stale replay */
    } else if(!strcmp(argv[1],"persistent")){
        fail_report(false);result=BT_HW_FAULT;
        unsigned first=starts;
        for(unsigned i=0;i<1000;++i){
            if(k8_bt_link.count)event(0x76); /* repeated status must not refill */
            step(1);key(2,5);
        }
        assert(starts==first+4 && !k8_bt_link.count && !k8_bt_link.stats.queue_full);
        neutral(first);assert(aborts==5);
        result=BT_HW_DONE;matrix[0]=0;step(1);fresh_key();
    } else if(!strcmp(argv[1],"unavailable")){
        start_ready=false;key(2,4);
        pump(600);
        assert(!k8_bt_link.count && !k8_bt_link.stats.queue_full && k8_bt_link.stats.timeouts==5);
        assert(!starts); /* one failed HID plus one finite neutral batch */
        start_ready=true;step(1);fresh_key();
    } else if(!strcmp(argv[1],"disconnected")){
        matrix[0]=1;event(0x78);pump(12);
        assert(k8_bt_state.radio==BT_RADIO_DISCONNECTED);neutral(0);
        unsigned first=starts,count=k8_bt_link.count;
        key(2,4);assert(starts==first && k8_bt_link.count==count);
        matrix[0]=0;step(1);fresh_key();
        assert(k8_bt_state.radio==BT_RADIO_DISCONNECTED);
#ifdef K8_BLUETOOTH_DEBUG
    } else if(!strcmp(argv[1],"reset")){
        result=BT_HW_FAULT;key(2,4);step(1);step(1);
        result=BT_HW_DONE;event(0x76);pump(24);
        assert(k8_bt_state.radio==BT_RADIO_CONNECTED && !k8_bt_link.count);
        unsigned first=starts,clean=clears;
        k8_bt_debug_command((const uint8_t *)"K8DS",4);step(1);
        assert(!k8_bt_link.stats.failures && !k8_bt_link.stats.timeouts);
        assert(k8_bt_state.radio==BT_RADIO_CONNECTED && !k8_bt_link.count);
        assert(starts==first && clears==clean);fresh_key();
#endif
    } else if(!strcmp(argv[1],"wrap")){
        k8_bt_link.stats.failures=UINT32_MAX;k8_bt_link.stats.timeouts=UINT32_MAX;
        unsigned first=starts;step(1);assert(starts==first && !k8_bt_link.count);
        fail_report(false);assert(k8_bt_link.stats.failures==0);
        pump(12);matrix[0]=0;step(1);fresh_key();
        fail_report(true);assert(k8_bt_link.stats.timeouts==0);
        pump(12);matrix[0]=0;step(1);fresh_key();
    } else if(!strcmp(argv[1],"slot")){
        fail_report(false);
        layer_state=2;keyrecord_t record={.event={true}};
        assert(!k8_bt_process_record(KC_1+1,&record));
        assert(k8_bt_state.slot==2 && k8_bt_state.radio==BT_RADIO_UNKNOWN);
        unsigned first=starts;pump(20);neutral(first);
        assert(starts==first+5 && attempts[first+4].data[2]==0x82);
        matrix[0]=0;record.event.pressed=false;layer_state=0;
        assert(!k8_bt_process_record(KC_1+1,&record));step(1);
        key(2,4);pump(3);assert(starts==first+5); /* slot confirmation barrier */
        event(0x77);pump(3);fresh_key(); /* pairing PIN input remains supported */
    } else if(!strcmp(argv[1],"slot_fault")){
        layer_state=2;keyrecord_t record={.event={true}};
        assert(!k8_bt_process_record(KC_1+1,&record));pump(8);
        result=BT_HW_FAULT;step(1);step(1);result=BT_HW_DONE;
        record.event.pressed=false;assert(!k8_bt_process_record(KC_1+1,&record));
        event(0x76);pump(12);unsigned first=starts;
        key(2,4);pump(5);assert(starts==first && !k8_bt_link.count);
        /* No failed slot replay. A new explicit selection resolves the latch. */
        record.event.pressed=true;assert(!k8_bt_process_record(KC_3,&record));pump(12);
        record.event.pressed=false;assert(!k8_bt_process_record(KC_3,&record));
        event(0x76);pump(12);fresh_key();
    } else if(!strcmp(argv[1],"os_fault")){
        pins=0xA0;step(1);step(20);result=BT_HW_FAULT;step(1);result=BT_HW_DONE;
        event(0x76);pump(12);unsigned first=starts;
        key(2,4);pump(5);assert(starts==first && !k8_bt_link.count);
        /* A fresh OS switch, not a radio event, resolves OS-command uncertainty. */
        pins=0xE0;step(1);step(20);pump(12);fresh_key();
    } else if(!strcmp(argv[1],"control_retry")){
        /* One failed OS command is re-sent automatically; HID resumes after it. */
        pins=0xA0;step(1);step(20);result=BT_HW_FAULT;step(1);result=BT_HW_DONE;
        event(0x76);pump(12);unsigned first=starts;
        key(2,4);pump(5);assert(starts==first && !k8_bt_link.count);
        pump(300);assert(os_commands(first,0x74)==1);
        pump(20);fresh_key();
    } else if(!strcmp(argv[1],"control_limit")){
        /* A persistent fault stops after the retry limit and stays blocked. */
        unsigned first=starts;
        pins=0xA0;step(1);step(20);result=BT_HW_FAULT;pump(3000);
        assert(os_commands(first,0x74)==4); /* original + three re-sends */
        result=BT_HW_DONE;event(0x76);pump(1000);unsigned later=starts;
        key(2,4);pump(5);assert(starts==later);
        pins=0xE0;step(1);step(20);pump(12);fresh_key(); /* explicit switch recovers */
    } else if(!strcmp(argv[1],"control_dropped")){
        /* An OS command discarded by a slot release is not lost. */
        unsigned first=starts;result=BT_HW_BUSY;
        pins=0xA0;step(1);step(20);assert(k8_bt_link.active && os_commands(first,0x74)==1);
        layer_state=2;keyrecord_t record={.event={true}};
        assert(!k8_bt_process_record(KC_1+1,&record));
        result=BT_HW_DONE;pump(20);
        record.event.pressed=false;layer_state=0;assert(!k8_bt_process_record(KC_1+1,&record));
        event(0x76);pump(300);assert(os_commands(first,0x74)==2);
        pump(20);fresh_key();
    } else if(!strcmp(argv[1],"cable")){
        fail_report(false);result=BT_HW_BUSY;pins=0x60;step(1);step(20);
        assert(k8_bt_state.switching);pump(510);assert(k8_bt_state.switching);
        matrix[0]=0;step(1);
        assert(k8_bt_state.route==BT_ROUTE_USB && !k8_bt_state.switching);
        unsigned before=usb_reports;key(0,4);assert(usb_reports==before+1);
        result=BT_HW_DONE;pins=0xE0;step(1);step(20);
        unsigned first=starts,count=k8_bt_link.count;
        key(2,4);assert(starts==first && k8_bt_link.count==count);
        pump(2100);assert(!k8_bt_state.switching && !k8_bt_link.count);fresh_key();
    } else if(!strcmp(argv[1],"radio_barriers")){
        event(0x79);pump(20);unsigned first=starts;
        key(2,4);pump(5);assert(starts==first); /* unresolved failure-like event */
        event(0x77);pump(5);fresh_key();
    } else assert(!"unknown scenario");
    printf("Reliability PASS: %s\n",argv[1]);
}
