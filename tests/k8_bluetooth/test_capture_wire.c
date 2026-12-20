#include "bt_debug.h"
#include "bt_state.h"
#include "bt_spi_sn32.h"
#include "bt_metrics.h"
#include "bt_rx_capture.h"
#include <string.h>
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
void k8_feedback_diag(uint8_t out[24]){memset(out,0,24);out[16]=1;out[18]=1;out[22]=1;out[23]=0x60;}
static uint32_t u32(const uint8_t *p){return (uint32_t)p[0]|((uint32_t)p[1]<<8)|((uint32_t)p[2]<<16)|((uint32_t)p[3]<<24);}
int main(void){
 const uint8_t f[]={0xB6,0x51,0x78};
 for(unsigned i=0;i<20;++i)bt_debug_rx_capture(f,3,11,1000+500*i);
 /* Simulate publication before enumeration: nothing reads reports for four cycles. */
 for(unsigned t=100;t<=10000;t+=100)k8_bt_debug_task(t);
 bt_debug_clear_stats(); /* S must not erase capture history. */
 unsigned seen=0;
 for(unsigned t=10100;t<=
 12600
 ;t+=100){
  uint8_t b[32];k8_bt_debug_task(t);k8_bt_debug_get_report(b);
  uint8_t check=0;for(unsigned i=0;i<32;++i)check^=b[i];assert(!check && !memcmp(b,"K8B",3));
  assert(b[3]==7);
  if(b[4]==40)assert(b[23]==1 && b[25]==1 && b[29]==1 && b[30]==0x60);
  if(b[4]==12){assert(u32(b+7)==20 && u32(b+11)==8 && b[19]==4 && b[20]==8 && b[21]==12 && b[22]==4 && b[23]==1);++seen;}
  if(b[4]>=13 && b[4]<25){unsigned slot=b[4]-13;assert(b[22]==1 && b[23]==1 && b[21]==slot && b[15]==3 && b[16]==11 && !memcmp(b+17,f,3) && b[20]==0xA0);
   if(slot<4)assert(u32(b+11)==slot+1 && u32(b+7)==1000+slot*500);
   ++seen;
  }
 }
 assert(seen==13);
 puts("Capture wire: actual HID snapshot pages, checksum, early retention before enumeration and stats reset preservation passed");
}
