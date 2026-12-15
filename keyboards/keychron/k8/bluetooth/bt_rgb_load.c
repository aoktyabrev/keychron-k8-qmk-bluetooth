/* Fixed scalar snapshots; no buffers, printing, Flash or RTOS calls in IRQ hooks. */
#include "bt_rgb_load.h"
#include "ch.h"
static struct {
    volatile uint32_t totals[4]; /* callbacks, lit rows, committed direct packets, LED writes */
    uint32_t base[4],tx[3],rx[3],candidate[3],window[4],start,elapsed;
    uint16_t overlap;
    uint8_t flags,mode,enabled,reply_mode,reply_enabled,end_mode,end_enabled;
    volatile uint8_t rgb_active;
} load;
_Static_assert(sizeof(load)==104,"RGB load scalar SRAM budget");
static void snapshot3(uint32_t *out) { for(uint8_t i=0;i<3;++i)out[i]=load.totals[i]-load.base[i]; }
void bt_load_rgb_begin(void) { load.rgb_active=1; }
void bt_load_rgb_end(bool lit) { if(lit)++load.totals[1];++load.totals[0];load.rgb_active=0; }
void bt_load_spi_irq(void) { if((load.flags&LOAD_ACTIVE) && !(load.flags&LOAD_CANDIDATE) && load.rgb_active && load.overlap!=UINT16_MAX)++load.overlap; }
void bt_load_tx_done(void) { if((load.flags&LOAD_ACTIVE) && !(load.flags&LOAD_TX)){snapshot3(load.tx);load.flags|=LOAD_TX;} }
void bt_load_first_rx(void) { if((load.flags&(LOAD_ACTIVE|LOAD_TX|LOAD_FIRST_RX))==(LOAD_ACTIVE|LOAD_TX)){snapshot3(load.rx);load.flags|=LOAD_FIRST_RX;} }
void bt_load_openrgb_update(uint8_t n) { if(n){++load.totals[2];load.totals[3]+=n;} }
void bt_load_start(uint32_t now,uint8_t mode,bool enabled) {
    chSysLock();
    for(uint8_t i=0;i<4;++i){load.base[i]=load.totals[i];load.window[i]=0;}
    for(uint8_t i=0;i<3;++i)load.tx[i]=load.rx[i]=load.candidate[i]=0;
    load.start=now;load.elapsed=0;load.flags=LOAD_ACTIVE;load.overlap=0;
    load.mode=mode;load.enabled=enabled;load.reply_mode=load.reply_enabled=load.end_mode=load.end_enabled=0;
    chSysUnlock();
}
void bt_load_candidate(uint8_t mode,bool enabled) {
    chSysLock();
    if(load.flags&LOAD_ACTIVE){snapshot3(load.candidate);load.reply_mode=mode;load.reply_enabled=enabled;load.flags|=LOAD_CANDIDATE;}
    chSysUnlock();
}
void bt_load_task(uint32_t now,uint8_t mode,bool enabled,bool usb,bool bt) {
    if(!(load.flags&LOAD_ACTIVE))return;
    chSysLock();
    if(mode!=load.mode || enabled!=load.enabled)load.flags|=LOAD_CHANGED;
    if(!usb || !bt)load.flags|=LOAD_ABORTED;
    if((uint32_t)(now-load.start)>=1000 || (load.flags&LOAD_ABORTED)){
        for(uint8_t i=0;i<4;++i)load.window[i]=load.totals[i]-load.base[i];
        load.elapsed=now-load.start;load.end_mode=mode;load.end_enabled=enabled;
        load.flags=(load.flags&~LOAD_ACTIVE)|LOAD_WINDOW;
    }
    chSysUnlock();
}
void bt_load_page(uint8_t page,uint32_t out[5]) {
    chSysLock();
    switch(page){
        case 0:out[0]=load.start;out[1]=load.elapsed;out[2]=load.flags;out[3]=load.overlap;
               out[4]=load.mode|((uint32_t)load.enabled<<8)|((uint32_t)load.reply_mode<<16)|((uint32_t)load.reply_enabled<<24);break;
        case 1:for(uint8_t i=0;i<4;++i)out[i]=load.window[i];out[4]=load.end_mode|((uint32_t)load.end_enabled<<8);break;
        case 2:for(uint8_t i=0;i<3;++i)out[i]=load.tx[i];out[3]=load.rx[0];out[4]=load.rx[1];break;
        case 3:out[0]=load.rx[2];for(uint8_t i=0;i<3;++i)out[i+1]=load.candidate[i];out[4]=1000;break;
        default:for(uint8_t i=0;i<5;++i)out[i]=0;break;
    }
    chSysUnlock();
}
