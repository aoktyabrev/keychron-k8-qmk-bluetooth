/* Reuse the explicit C1 FIFO fixture; the old baseline main is compiled, not run. */
#define main c1_fixture_reference_main
#include "test_c1.c"
#undef main
#include "bt_stack_probe.h"
static uint32_t sweeps;
static uint16_t msp=512,psp=1024;
uint32_t bt_stack_probe_sweeps(void){return sweeps;}
uint16_t bt_stack_probe_unused(uint8_t bank){return bank?psp:msp;}
int main(void){
 ready(0);assert(!bt_spi_c1_request(301,true,true,true) && diag().last_reject==C1_STACK_MARGIN);
 sweeps=1;msp=252;assert(!bt_spi_c1_request(302,true,true,true));msp=512;
 psp=508;assert(!bt_spi_c1_request(302,true,true,true));psp=1024;
 assert(bt_spi_c1_request(303,true,true,true));bt_spi_task(303);clock_bytes(3);bt_spi_c1_task(304,true);
 assert(diag().status==C1_COMPLETE && diag().trace_count==12 && !diag().trace_dropped);
 bt_c1_trace_t t;for(unsigned i=0;bt_spi_c1_trace(i,&t);++i)assert(t.code!=C1_PINS);
 assert(!bt_spi_c1_request(305,true,true,true) && diag().last_reject==C1_RATE_LIMIT);
 ready(6000);assert(bt_spi_c1_request(6301,true,true,true));bt_spi_task(6301);clock_bytes(1);bt_spi_c1_task(6401,true);bt_spi_task(6401);
 assert(diag().status==C1_TIMEOUT && regs[R_CTRL0]==0x70D);
 assert(!bt_spi_c1_request(7000,true,true,true) && diag().last_reject==C1_RATE_LIMIT);
 ready(12000);
#ifdef K8_BT_C3B_RGB_TX_ENABLED
 assert(bt_spi_c1_request(12301,true,true,false));
#else
 assert(!bt_spi_c1_request(12301,true,true,false) && diag().last_reject==C1_DISABLED);
 assert(bt_spi_c1_request(12301,true,true,true));
#endif
 bt_spi_task(12301);clock_bytes(4);assert(diag().reason==C1_EXTRA_CLOCK && (regs[R_CTRL0]&4));
 puts("C3 SPI: measured stack gate, 5s rate limit, no parallel/retry TX, compact trace, partial timeout and extra clock passed");
 return 0;
}
