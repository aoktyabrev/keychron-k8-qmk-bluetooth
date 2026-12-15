#include "bt_debug.h"
#ifdef K8_FLASH_READONLY_PROBE
#include "flash_probe.h"
const uint8_t k8_probe_fixture[65536]={0};
#endif
#include "bt_state.h"
#include "bt_spi_sn32.h"
#include "bt_metrics.h"
#include "bt_rx_capture.h"
#include <string.h>
#ifdef K8_BT_C3
#include "bt_query.h"
#include "bt_stack_probe.h"
static bt_query_diag_t query={.frame_id=5,.time_ms=1234,.ignored=2,.state=QUERY_CANDIDATE,.code=4};
const bt_query_diag_t *bt_query_get(void){return &query;}
void bt_query_rx(const uint8_t *p,uint8_t n,uint8_t result,uint32_t id,uint32_t now){(void)p;(void)n;(void)result;(void)id;(void)now;}
uint16_t bt_stack_probe_unused(uint8_t bank){return bank?1320:640;}
uint32_t bt_stack_probe_sweeps(void){return 10;}
#endif
#ifdef K8_BT_C1
#include "bt_c1.h"
void bt_spi_c1_diag(bt_c1_diag_t *d){memset(d,0,sizeof(*d));d->request_id=7;d->request_ms=123;d->status=C1_COMPLETE;d->queued=d->clocked=3;d->trace_count=1;d->anchor_ticks=10;}
bool bt_spi_c1_trace(uint8_t i,bt_c1_trace_t *r){if(i)return false;*r=(bt_c1_trace_t){11,C1_REQUEST,0xA0,0x25,0x61,0};return true;}
uint8_t bt_spi_c1_irq_mask(void){return 5;}
#endif
#ifdef K8_BT_RGB_TX_LOAD
void bt_load_page(uint8_t page,uint32_t out[5]){for(unsigned i=0;i<5;++i)out[i]=page*10+i;if(page==0)out[2]=16;if(page==3)out[4]=1000;}
#endif
#include <assert.h>
#include <stdio.h>
#include <string.h>
bt_transport_t k8_bt_link;
bt_state_t k8_bt_state;
uint32_t k8_bt_unsupported,k8_bt_max_scan_gap;
static bt_metrics_t metrics;
uint8_t bt_rgb_boot_mode(void){return 1;}
uint8_t bt_rgb_boot_enabled(void){return 1;}
void chSysLock(void){}
void chSysUnlock(void){}
uint16_t timer_read(void){return 123;}
void bt_spi_stats(bt_spi_stats_t *s){memset(s,0,sizeof(*s));}
uint8_t bt_spi_pins(void){return 0xA0;}
uint8_t bt_spi_phase(void){return 2;}
void bt_spi_registers(uint32_t v[6]){memset(v,0,24);}
const bt_metrics_t *bt_metrics_get(void){return &metrics;}
void k8_bt_debug_task(uint32_t);
#ifdef K8_STATUS_POWER
void k8_feedback_diag(uint8_t out[24]){memset(out,0,24);out[16]=1;out[18]=1;out[22]=1;out[23]=0x60;}
#endif
static uint32_t u32(const uint8_t *p){return (uint32_t)p[0]|((uint32_t)p[1]<<8)|((uint32_t)p[2]<<16)|((uint32_t)p[3]<<24);}
int main(void){
#ifdef K8_FLASH_READONLY_PROBE
 for(unsigned i=0;i<2048;++i)k8_flash_probe_step();
#endif
 const uint8_t f[]={0xB6,0x51,0x78};
 for(unsigned i=0;i<20;++i)bt_debug_rx_capture(f,3,11,1000+500*i);
 /* Simulate publication before enumeration: nothing reads reports for four cycles. */
 for(unsigned t=100;t<=10000;t+=100)k8_bt_debug_task(t);
 bt_debug_clear_stats(); /* S must not erase capture history. */
 unsigned seen=0;
 for(unsigned t=10100;t<=
#ifdef K8_FLASH_READONLY_PROBE
 12700
#elif defined(K8_STATUS_POWER)
 12600
#elif defined(K8_BT_RGB_TX_LOAD)
 13800
#elif defined(K8_BT_C3)
 13400
#elif defined(K8_BT_C1)
 13500
#else
 12500
#endif
 ;t+=100){
  uint8_t b[32];k8_bt_debug_task(t);k8_bt_debug_get_report(b);
  uint8_t check=0;for(unsigned i=0;i<32;++i)check^=b[i];assert(!check && !memcmp(b,"K8B",3));
#ifdef K8_BT_C1
#ifdef K8_BT_C3
  assert(b[3]==
#ifdef K8_BT_RGB_TX_LOAD
 6
#else
 5
#endif
 );
#ifdef K8_BT_RGB_TX_LOAD
 if(b[4]>=34 && b[4]<=37)assert(u32(b+7)==7 && u32(b+11)==(unsigned)(b[4]-34)*10);
#endif
  if(b[4]==33)assert(u32(b+7)==7 && u32(b+11)==5 && u32(b+15)==1234 && b[19]==QUERY_CANDIDATE && b[20]==4 && b[21]==2 && u32(b+27)==10);
#else
  assert(b[3]==4);
#endif
  if(b[4]==25)assert(u32(b+7)==7 && u32(b+11)==123 && b[27]==C1_COMPLETE && b[29]==3 && b[30]==3);
  if(b[4]==26)assert(u32(b+7)==7 && b[11]==10 && b[13]==1 && u32(b+19)==187500 && b[29]==5 && b[30]==
#ifdef K8_BT_C3B_RGB_TX_ENABLED
 0xCC
#elif defined(K8_BT_C3)
 0xC3
#else
 0xC1
#endif
 );
  if(b[4]==27)assert(u32(b+7)==7 && b[11]==0 && b[12]==1 && b[15]==11 && b[17]==C1_REQUEST && b[21]==0x61);
#else
#ifdef K8_STATUS_POWER
#ifdef K8_FLASH_READONLY_PROBE
  assert(b[3]==8);if(b[4]==41)assert(u32(b+7)==65536 && b[27]==1 && b[28]==1 && b[29]==0x70 && !b[30]);
#else
  assert(b[3]==7);
#endif
  if(b[4]==40)assert(b[23]==1 && b[25]==1 && b[29]==1 && b[30]==0x60);
#else
  assert(b[3]==3);
#endif
#endif
  if(b[4]==12){assert(u32(b+7)==20 && u32(b+11)==8 && b[19]==4 && b[20]==8 && b[21]==12 && b[22]==4 && b[23]==1);++seen;}
  if(b[4]>=13 && b[4]<25){unsigned slot=b[4]-13;assert(b[22]==1 && b[23]==1 && b[21]==slot && b[15]==3 && b[16]==11 && !memcmp(b+17,f,3) && b[20]==0xA0);
   if(slot<4)assert(u32(b+11)==slot+1 && u32(b+7)==1000+slot*500);
   ++seen;
  }
 }
 assert(seen==13);
 puts("Capture wire: actual HID snapshot pages, checksum, early retention before enumeration and stats reset preservation passed");
}
