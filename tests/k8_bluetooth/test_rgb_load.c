/* Host scalar-counter model; does not model wire timing or execute device I/O. */
#include "bt_rgb_load.h"
#include <assert.h>
#include <stdio.h>
static unsigned locked;
void chSysLock(void){assert(!locked);locked=1;}
void chSysUnlock(void){assert(locked);locked=0;}
static void rgb(bool lit){bt_load_rgb_begin();bt_load_spi_irq();bt_load_rgb_end(lit);}
int main(void){
 uint32_t p[5];
 rgb(true);bt_load_openrgb_update(15); /* excluded from request baseline */
 bt_load_start(0xFFFFFF00,41,true);
 rgb(true);rgb(false);bt_load_openrgb_update(15);bt_load_openrgb_update(0);
 bt_load_tx_done();bt_load_first_rx();
 rgb(true);bt_load_openrgb_update(12);bt_load_first_rx(); /* latch only once */
 bt_load_candidate(41,true);rgb(true);
 bt_load_task(0xFFFFFF00+999u,41,true,true,true);bt_load_page(0,p);assert(p[2]&LOAD_ACTIVE);
 bt_load_task(0xFFFFFF00+1001u,41,true,true,true);
 bt_load_page(0,p);assert(p[1]==1001 && p[2]==(LOAD_TX|LOAD_FIRST_RX|LOAD_CANDIDATE|LOAD_WINDOW) && p[3]==3);
 bt_load_page(1,p);assert(p[0]==4 && p[1]==3 && p[2]==2 && p[3]==27);
 bt_load_page(2,p);assert(p[0]==2 && p[1]==1 && p[2]==1 && p[3]==2 && p[4]==1);
 bt_load_page(3,p);assert(p[0]==1 && p[1]==3 && p[2]==2 && p[3]==2 && p[4]==1000);
 rgb(true);bt_load_task(2000,12,true,true,true);bt_load_page(1,p);assert(p[0]==4); /* frozen */
 bt_load_start(3000,1,true);bt_load_task(3004,12,false,false,true);
 bt_load_page(0,p);assert(p[1]==4 && p[2]==(LOAD_WINDOW|LOAD_ABORTED|LOAD_CHANGED));
 puts("RGB load: bounded scalar snapshots, wrap, accepted packets, latch, freeze and abort passed");
}
