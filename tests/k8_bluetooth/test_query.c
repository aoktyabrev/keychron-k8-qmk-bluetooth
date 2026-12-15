#include "bt_query.h"
#include "bt_c1.h"
#include <assert.h>
#include <stdio.h>
#ifdef K8_BT_RGB_TX_LOAD
#include "bt_rgb_load.h"
void chSysLock(void){}
void chSysUnlock(void){}
uint8_t bt_rgb_boot_mode(void){return 1;}
uint8_t bt_rgb_boot_enabled(void){return 1;}
#endif
static bt_c1_diag_t d;
static uint32_t baseline=4;
uint32_t bt_capture_last_id(void){return baseline;}
void bt_spi_c1_diag(bt_c1_diag_t *out){*out=d;}
static const uint8_t green[]={0xB6,0x5A,4},startup[]={0xB6,0x51,0x78},leds[]={0xB1,7};
static void begin(uint32_t now){d=(bt_c1_diag_t){.request_id=1,.request_ms=now,.status=C1_TRANSMITTING};bt_query_start();}
int main(void){
 begin(100);bt_query_rx(green,3,4,5,101);assert(bt_query_get()->state==QUERY_TX && bt_query_get()->ignored==1);
 d.status=C1_COMPLETE;d.clocked=3; /* terminal_ms still zero, before foreground RX_ready */
 bt_query_rx(startup,3,11,6,102);bt_query_rx(leds,2,1,7,103);bt_query_rx(green,3,0x80,8,104);
 bt_query_rx(green,3,4,4,105);assert(bt_query_get()->state==QUERY_TX); /* old capture ID */
 bt_query_rx(green,3,4,9,106);assert(bt_query_get()->state==QUERY_CANDIDATE && bt_query_get()->frame_id==9 && bt_query_get()->code==4);
 bt_query_rx(green,3,4,10,107);assert(bt_query_get()->frame_id==9);
 begin(200);d.status=C1_COMPLETE;d.clocked=3;bt_query_task(201,true,true);assert(bt_query_get()->state==QUERY_RESPONSE);
 bt_query_task(1200,true,true);assert(bt_query_get()->state==QUERY_TIMEOUT);bt_query_rx(green,3,4,11,1201);assert(bt_query_get()->state==QUERY_TIMEOUT);
 begin(500);d.status=C1_TIMEOUT;bt_query_task(600,true,true);assert(bt_query_get()->state==QUERY_TX_FAILED);
 begin(500);bt_query_task(501,false,true);assert(bt_query_get()->state==QUERY_ABORTED);
 begin(500);bt_query_task(501,true,false);assert(bt_query_get()->state==QUERY_ABORTED);
 baseline=UINT32_MAX;begin(UINT32_MAX-10);d.status=C1_COMPLETE;d.clocked=3;bt_query_rx(green,3,4,0,5);assert(bt_query_get()->state==QUERY_CANDIDATE);
 begin(UINT32_MAX-10);bt_query_task(989,true,true);assert(bt_query_get()->state==QUERY_TIMEOUT);
 puts("Query association: expected status only, fresh ID, fast reply, no unrelated/late ACK, mode/USB abort and wrap passed");
}
