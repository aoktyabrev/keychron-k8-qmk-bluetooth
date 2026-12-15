/* Explicit FIFO/register fixture; no Cypress, electrical or cycle model. */
#include "bt_c1.h"
#include "bt_spi_sn32.h"
#include "bt_hal.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
mock_gpio_t mock_gpio0,mock_gpio3;
mock_sys_t mock_sys;
static uint32_t regs[9], writes[256];
static uint8_t fifo[16];
static unsigned count,nwrites,locks;
static uint16_t ticks;
static bool reset_stuck;
uint16_t bt_c1_test_stamp(void){return ++ticks;}
void chSysLock(void){assert(!locks);++locks;}
void chSysUnlock(void){assert(locks==1);--locks;}
void nvicDisableVector(unsigned n){assert(n==6);}
void nvicEnableVector(unsigned n,unsigned p){assert(n==6 && p==0);}
void NVIC_ClearPendingIRQ(unsigned n){assert(n==6);}
uint32_t mock_spi_read(unsigned r){
 if(r==R_CTRL0 && !reset_stuck)regs[r]&=~0xC0u;
 if(r==R_STAT)return regs[r] | (count?0:4);
 if(r==R_RIS)return regs[r] | (count?4:0);
 if(r==R_DATA){assert(count);uint8_t v=fifo[0];memmove(fifo,fifo+1,--count);return v;}
 return regs[r];
}
void mock_spi_write(unsigned r,uint32_t v){
 if(r==R_DATA){assert(nwrites<256);assert((regs[R_CTRL0]&4) && locks);writes[nwrites++]=v;}
 if(r==R_CTRL0 && !(v&4) && (v&1)){assert(nwrites>=3);assert(writes[nwrites-3]==0xA6 && writes[nwrites-2]==0x51 && writes[nwrites-1]==0x61);}
 regs[r]=v;
 if(r==R_IC)regs[R_RIS]=0;
 if(r==R_CTRL0 && (v&0xC0))count=0;
}
void Vector58(void);
static void clock_bytes(unsigned n){assert(n<=8);memset(fifo,0,n);count=n;Vector58();assert(!locks);}
static bt_c1_diag_t diag(void){bt_c1_diag_t d;bt_spi_c1_diag(&d);return d;}
static void ready(uint32_t now){
 mock_gpio0.DATA=0x20;mock_gpio3.DATA=0x30;regs[R_STAT]=0;reset_stuck=false;
 bt_spi_reinit(now);bt_spi_task(now);bt_spi_c1_task(now,true);bt_spi_task(now);
 bt_spi_c1_task(now,true);bt_spi_c1_task(now+300,true);
 assert(bt_spi_phase()==2 && regs[R_CTRL0]==0x70D && regs[R_IE]==5);
}
int main(void){
 ready(0);
 bt_frame_t f={3,{0xA6,0x51,0x61}};
 assert(!bt_spi_ops.start(&f)); /* generic TX stays compiled out even in C1 */
 assert(!bt_spi_c1_request(301,false,true,true) && diag().last_reject==C1_USB);
 mock_gpio3.DATA=0x10;assert(!bt_spi_c1_request(302,true,true,true) && diag().last_reject==C1_MODE);
 mock_gpio3.DATA=0x30;
 assert(!bt_spi_c1_request(303,true,false,true) && diag().last_reject==C1_RX_PENDING);
 assert(!bt_spi_c1_request(303,true,true,false) && diag().last_reject==C1_DISABLED);
 assert(!nwrites);
 assert(bt_spi_c1_request(304,true,true,true));
 assert(!bt_spi_c1_request(304,true,true,true)); /* busy action is rejected, never replayed */
 bt_spi_task(304);assert(nwrites==3 && regs[R_CTRL0]==0x709 && regs[R_IE]==5);
 assert(diag().queued==3 && diag().status==C1_TRANSMITTING);
 clock_bytes(3); /* all clocks can precede ISR: preloaded 3 <= hardware FIFO8 */
 assert(diag().clocked==3 && diag().status==C1_COMPLETE && regs[R_CTRL0]==0x70D);
 bt_spi_c1_task(305,true);assert(bt_spi_phase()==2 && diag().terminal_ms==305);
 bt_spi_stats_t stats;bt_spi_stats(&stats);assert(stats.tx_bytes==3 && stats.tx_complete==1 && !stats.fifo_errors);
 bt_c1_trace_t t;unsigned clocks=0;bool preload=false,miso=false,high=false,restored=false;
 for(unsigned i=0;bt_spi_c1_trace(i,&t);++i){
  if(t.code==C1_PRELOAD){assert(t.value==3);preload=true;}
  if(t.code==C1_MISO_ON){assert(preload);miso=true;}
  if(t.code==C1_REQUEST_HIGH){assert(miso);high=true;}
  if(t.code==C1_CLOCK){assert(high);++clocks;}
  if(t.code==C1_RX_READY)restored=true;
 }
 assert(clocks==3 && restored && !diag().trace_dropped);
 /* Following RX still reaches the proven ring/parser path. */
 mock_gpio0.DATA=0x22;fifo[0]=0xB6;count=1;Vector58();
 uint16_t entry;assert(bt_spi_take(&entry) && entry==0x1B6);
 ready(1000);assert(bt_spi_c1_request(1301,true,true,true));bt_spi_task(1301);
 bt_spi_c1_task(1400,true);assert(diag().status==C1_TRANSMITTING);
 bt_spi_c1_task(1401,true);bt_spi_task(1401);
 assert(diag().status==C1_TIMEOUT && diag().reason==C1_DEADLINE && regs[R_CTRL0]==0x70D && bt_spi_phase()==2);
 unsigned once=nwrites;for(unsigned n=0;n<100;++n){bt_spi_c1_task(1500+n,true);bt_spi_task(1500+n);}assert(nwrites==once);
 /* Partial TX, stuck external CS/BUSY: immediate inactive output; no FSM reset until idle. */
 ready(2000);assert(bt_spi_c1_request(2301,true,true,true));bt_spi_task(2301);clock_bytes(1);
 mock_gpio0.DATA=0;regs[R_STAT]=16;bt_spi_c1_task(2401,true);
 assert(bt_spi_phase()==6 && (regs[R_CTRL0]&4) && regs[R_IE]==0 && diag().clocked==1);
 uint32_t held=regs[R_CTRL0];bt_spi_reinit(2500);
 assert(bt_spi_phase()==6 && regs[R_CTRL0]==held && regs[R_IE]==0);
 bt_spi_c1_task(3000,true);assert(bt_spi_phase()==6);
 mock_gpio0.DATA=0x20;regs[R_STAT]=0;bt_spi_c1_task(3001,true);bt_spi_task(3001);assert(bt_spi_phase()==2);
 ready(4000);assert(bt_spi_c1_request(4301,true,true,true));bt_spi_task(4301);
 mock_gpio3.DATA=0x10;bt_spi_c1_task(4302,true);bt_spi_task(4302);assert(diag().reason==C1_MODE && regs[R_CTRL0]==0x70D);
 ready(5000);assert(bt_spi_c1_request(5301,true,true,true));bt_spi_task(5301);
 bt_spi_c1_task(5302,false);bt_spi_task(5302);assert(diag().reason==C1_USB && regs[R_CTRL0]==0x70D);
 ready(6000);assert(bt_spi_c1_request(6301,true,true,true));bt_spi_task(6301);
 mock_gpio0.DATA=0x22;clock_bytes(1);assert(diag().reason==C1_COLLISION && (regs[R_CTRL0]&4));
 ready(7000);assert(bt_spi_c1_request(7301,true,true,true));bt_spi_task(7301);clock_bytes(4);
 assert(diag().reason==C1_EXTRA_CLOCK && regs[R_IE]==0 && (regs[R_CTRL0]&4));
 ready(8000);assert(bt_spi_c1_request(8301,true,true,true));reset_stuck=true;bt_spi_task(8306);
 assert(diag().reason==C1_RESET_DEADLINE && (regs[R_CTRL0]&4));reset_stuck=false;
 ready(0xFFFFFF00u);assert(bt_spi_c1_request(0x2Du,true,true,true));bt_spi_task(0x2Du);bt_spi_c1_task(0x91u,true);bt_spi_task(0x91u);
 assert(diag().status==C1_TIMEOUT && regs[R_CTRL0]==0x70D);
 puts("C1: fixed TX, all-byte preload, gates, IRQ burst, RX restore, collisions, partial timeout, USB/D5 and timer wrap passed");
 return 0;
}
