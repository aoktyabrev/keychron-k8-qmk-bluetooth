#include "bt_rx_capture.h"
#include "bt_transport.h"
#include "bt_debug.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
void bt_debug_event(uint8_t c,uint8_t v){(void)c;(void)v;}
void bt_debug_frame(bool tx,const bt_frame_t *f){(void)tx;(void)f;}
void bt_debug_rx_capture(const uint8_t *d,uint8_t n,uint8_t r,uint32_t t){bt_capture_store(d,n,r,t,0xA0,1,1);}
static unsigned decoded;
static void event(const bt_event_t *e){assert(e->kind==BT_EVENT_DISCONNECTED);++decoded;}
static bool start(const bt_frame_t *f){(void)f;assert(0);return false;}
static bt_hw_result_t poll(void){assert(0);return BT_HW_FAULT;}
static void abort_fn(void){assert(0);}
int main(void){
    bt_transport_t t;const bt_hw_ops_t hw={start,poll,abort_fn};bt_transport_init(&t,&hw,event);
    const uint8_t frame[]={0xB6,0x51,0x78};
    for(unsigned k=0;k<20;++k)for(unsigned j=0;j<3;++j)bt_transport_receive(&t,frame[j],1000+500*k);
    uint32_t total,lost;uint8_t early,recent;bt_capture_meta(&total,&lost,&early,&recent);
    assert(total==20 && lost==8 && early==4 && recent==8 && decoded==20);
    bt_capture_record_t r;
    for(unsigned slot=0;slot<4;++slot){assert(bt_capture_get(slot,&r));assert(r.id==slot+1 && r.time_ms==1000+500*slot && r.length==3 && r.result==11 && !memcmp(r.data,frame,3));}
    for(unsigned slot=4;slot<12;++slot){assert(bt_capture_get(slot,&r));assert(r.id>=13 && r.id<=20);}
    assert(!bt_capture_get(12,&r) && !bt_capture_get(255,&r) && !bt_capture_get(0,NULL));
    bt_capture_store(NULL,3,0,0,0,1,1);bt_capture_store(frame,4,0,0,0,1,1);
    bt_capture_meta(&total,&lost,&early,&recent);assert(total==20);
    /* Full invalid event, orphan, timeout and observed direction-boundary partial. */
    bt_transport_receive(&t,0xB6,20000);bt_transport_receive(&t,0x99,20000);bt_transport_receive(&t,0,20000);
    bt_transport_receive(&t,0x01,20000);
    bt_transport_receive(&t,0xB6,20100);bt_transport_task(&t,20200);
    bt_transport_receive(&t,0xB1,20300);bt_transport_rx_reset(&t);
    const uint8_t results[]={0x80,0x81,0x82,0x83};
    for(unsigned i=0;i<4;++i){assert(bt_capture_get(4+i,&r));assert(r.id==21+i && r.result==results[i]);}
    bt_transport_rx_reset(&t);bt_capture_meta(&total,&lost,&early,&recent);assert(total==24 && lost==12);
    assert(t.stats.malformed==2 && t.stats.rx_timeouts==1);
    puts("RX capture: immutable boot records, rolling history, overwrite accounting, decode/error/partial entries passed");
}
