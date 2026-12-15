#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "bt_state.h"
#include "bt_debug.h"
static bt_frame_t sent[64];
static unsigned sent_count, aborts, events;
static bool allow_start = true;
static bt_hw_result_t result;
static bt_event_t last_event;
static bool start(const bt_frame_t *f) { if (!allow_start) return false; sent[sent_count++] = *f; result = BT_HW_BUSY; return true; }
static bt_hw_result_t poll(void) { return result; }
static void abort_tx(void) { ++aborts; }
static const bt_hw_ops_t hw = {start,poll,abort_tx};
void bt_debug_frame(bool tx, const bt_frame_t *f) { (void)tx; (void)f; }
void bt_debug_event(uint8_t c, uint8_t v) { (void)c; (void)v; }
static void event(const bt_event_t *e) { ++events; last_event = *e; }
static void complete(bt_transport_t *t, uint32_t now) { bt_transport_task(t,now); result = BT_HW_DONE; bt_transport_task(t,now+1); }

static void codec_rx(void) {
    const uint8_t mac_bits[]={1,2,8,4,16,32,128,64};
    for(unsigned i=0;i<8;++i) {
        assert(bt_map_modifiers(1u<<i,false)==(1u<<i));
        assert(bt_map_modifiers(1u<<i,true)==mac_bits[i]);
    }
    bt_event_t e, unchanged; memset(&unchanged,0xAA,sizeof(unchanged));
    for (unsigned i=0;i<256;++i) {
        uint8_t b[]={0xB1,i}; assert(bt_decode_event(b,2,&e)); assert(e.value==(i&7));
    }
    const uint8_t status[]={1,2,4,6,8,10,11}, radio[]={0x76,0x77,0x78,0x79};
    for (unsigned i=0;i<sizeof(status);++i) { uint8_t b[]={0xB6,0x5A,status[i]}; assert(bt_decode_event(b,3,&e)); }
    for (unsigned i=0;i<sizeof(radio);++i) { uint8_t b[]={0xB6,0x51,radio[i]}; assert(bt_decode_event(b,3,&e)); }
    for (unsigned n=0;n<32;++n) {
        uint8_t b[32]={0xB6,0x51,0x76}; e=unchanged;
        assert(bt_decode_event(b,n,&e)==(n==3));
        if(n!=3)assert(memcmp(&e,&unchanged,sizeof(e))==0);
    }
    assert(!bt_decode_event(NULL,3,&e));
    uint8_t unknown[]={0xB6,0x51,0x70}; assert(!bt_decode_event(unknown,3,&e));
    uint8_t a[8]={0xA1,1,0,3,1,0,32,0};
    assert(k8_bt_debug_setup_match(a,1,false));
    for(unsigned i=0;i<8;++i) { uint8_t b[8]; memcpy(b,a,8); b[i]^=0x80; assert(!k8_bt_debug_setup_match(b,1,false)); }
    a[0]=0x21;a[1]=9;assert(k8_bt_debug_setup_match(a,1,true));
    a[6]=31;assert(!k8_bt_debug_setup_match(a,1,true));
    a[6]=33;assert(!k8_bt_debug_setup_match(a,1,true));
}
static void queue_and_timeouts(void) {
    bt_transport_t t; bt_frame_t f; uint8_t zero[8]={0};
    bt_transport_init(&t,&hw,event); bt_encode_keyboard(&f,zero,8);
    for(unsigned i=0;i<BT_QUEUE_CAPACITY;++i)assert(bt_transport_submit(&t,&f));
    assert(!bt_transport_submit(&t,&f)); assert(t.stats.queue_full==1);
    bt_transport_cancel(&t); assert(t.count==0);
    allow_start=false;
    assert(bt_transport_submit(&t,&f)); bt_transport_task(&t,UINT32_MAX-49);
    bt_transport_task(&t,49);assert(t.count==1);
    bt_transport_task(&t,50);assert(t.count==0 && t.stats.timeouts==1); /* wrapping time */
    allow_start=true; assert(bt_transport_submit(&t,&f)); bt_transport_task(&t,1000);
    bt_transport_task(&t,1099); assert(t.count==1);
    bt_transport_task(&t,1100); assert(t.count==0 && t.stats.timeouts==2);
    assert(bt_transport_submit(&t,&f)); bt_transport_task(&t,1200); result=BT_HW_FAULT;
    bt_transport_task(&t,1201); assert(t.stats.failures==1 && !t.count);
    bt_transport_receive(&t,0xB6,2000);bt_transport_receive(&t,0x51,2001);
    bt_transport_task(&t,2101);assert(t.stats.rx_timeouts==1);
    bt_transport_receive(&t,0xB6,2200);bt_transport_receive(&t,0x51,2201);bt_transport_receive(&t,0x76,2202);
    assert(events && last_event.kind==BT_EVENT_CONNECTED && t.stats.received==1);
    for(unsigned i=0;i<1000;++i) bt_transport_receive(&t,0xFF,2203+i);
    assert(t.stats.malformed==1000 && !t.rx_length);
    bt_transport_receive(&t,0xB6,4000);bt_transport_rx_reset(&t);assert(!t.rx_length);
}
static void releases_and_routes(void) {
    bt_transport_t t;bt_state_t s;bt_frame_t f;
    bt_transport_init(&t,&hw,NULL);bt_state_init(&s,&t);s.route=BT_ROUTE_CYPRESS;
    bt_encode_command(&f,BT_CMD_BATTERY);bt_transport_submit(&t,&f);bt_transport_task(&t,0);
    unsigned before=aborts;
    bt_state_route(&s,BT_ROUTE_USB,10);assert(t.count==4 && aborts==before+1);
    const uint8_t kinds[]={0xA1,0xA2,0xA3,0xA4};
    for(unsigned i=0;i<4;++i) {
        const bt_frame_t *p=&t.queue[(t.head+i)%BT_QUEUE_CAPACITY];
        assert(p->data[0]==kinds[i]);for(unsigned j=1;j<p->length;++j)assert(!p->data[j]);
    }
    assert(!bt_state_route_ready(&s,true,11));
    for(unsigned i=0;i<4;++i)complete(&t,20+i*2);
    assert(!bt_state_route_ready(&s,false,40));assert(bt_state_route_ready(&s,true,41));
    assert(s.route==BT_ROUTE_USB && !s.switching);
    bt_state_route(&s,BT_ROUTE_CYPRESS,50);assert(bt_state_route_ready(&s,true,51));
    bt_state_route(&s,BT_ROUTE_OFF,60);
    assert(!bt_state_route_ready(&s,true,559));assert(bt_state_route_ready(&s,true,560));
    assert(s.route==BT_ROUTE_OFF && !t.count);
}
static void pairing_and_switches(void) {
    bt_transport_t t;bt_state_t s;bt_transport_init(&t,&hw,NULL);bt_state_init(&s,&t);
    assert(!bt_state_slot(&s,1,true,0));s.route=BT_ROUTE_CYPRESS;
    assert(!bt_state_slot(&s,0,true,0)); assert(!bt_state_slot(&s,4,true,0));
    assert(bt_state_slot(&s,2,true,0));assert(t.queue[t.head].data[2]==0x82);
    bt_state_tick(&s,2999); assert(t.count==1);
    bt_state_slot(&s,2,false,2999);bt_state_tick(&s,3000);assert(t.count==1);
    bt_transport_cancel(&t);assert(bt_state_slot(&s,3,true,4000));
    bt_state_tick(&s,6999);assert(t.count==1);bt_state_tick(&s,7000);assert(t.count==2 && s.retries==2);
    bt_state_tick(&s,7299);assert(t.count==2);bt_state_tick(&s,7300);bt_state_tick(&s,7600);
    bt_state_tick(&s,7900);assert(t.count==4 && s.retries==0);
    for(unsigned i=1;i<4;++i)assert(t.queue[(t.head+i)%BT_QUEUE_CAPACITY].data[2]==0x89);
    bt_transport_cancel(&t);bt_state_slot(&s,1,true,8000);bt_state_tick(&s,11000);
    bt_event_t e={BT_EVENT_PAIRING,0x77};bt_state_event(&s,&e);bt_state_tick(&s,11300);assert(t.count==2);
    assert(s.radio==BT_RADIO_PAIRING);
    assert(bt_state_switches(&s,0xC0,0)==0);
    assert(bt_state_switches(&s,0x80,10)==0);assert(bt_state_switches(&s,0xC0,20)==0);
    assert(bt_state_switches(&s,0xC0,39)==0);assert(bt_state_switches(&s,0xC0,40)==0xC0);
}
int main(void) { codec_rx();queue_and_timeouts();releases_and_routes();pairing_and_switches();puts("BT core: codec RX, queue, wrap/timeouts, routes/releases, Fn hold and debounce passed"); }
