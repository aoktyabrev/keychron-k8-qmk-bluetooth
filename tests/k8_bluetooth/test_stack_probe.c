#include "bt_stack_probe.h"
#include <assert.h>
#include <stdio.h>
#include <stdbool.h>
#include <string.h>
uint32_t bt_probe_test_msp[256],bt_probe_test_psp[512];
static void sweep(void){uint32_t n=bt_stack_probe_sweeps();for(unsigned i=0;i<100;++i){bt_stack_probe_step();if(bt_stack_probe_sweeps()!=n)return;}assert(false);}
int main(void){
 memset(bt_probe_test_msp,0x55,sizeof(bt_probe_test_msp));memset(bt_probe_test_psp,0x55,sizeof(bt_probe_test_psp));
 bt_probe_test_msp[200]=0;bt_probe_test_psp[300]=0;
 uint32_t before_msp[256],before_psp[512];memcpy(before_msp,bt_probe_test_msp,sizeof(before_msp));memcpy(before_psp,bt_probe_test_psp,sizeof(before_psp));
 bt_stack_probe_init();sweep();assert(bt_stack_probe_unused(0)==800 && bt_stack_probe_unused(1)==1200);
 assert(!memcmp(before_msp,bt_probe_test_msp,sizeof(before_msp)) && !memcmp(before_psp,bt_probe_test_psp,sizeof(before_psp)));
 bt_probe_test_msp[100]=0xDEADBEEF;sweep();sweep();assert(bt_stack_probe_unused(0)==400);
 memset(bt_probe_test_msp,0x55,sizeof(bt_probe_test_msp));sweep();assert(bt_stack_probe_unused(0)==400); /* never claim recovery */
 bt_probe_test_psp[0]=0;sweep();sweep();assert(bt_stack_probe_unused(1)==0);
 assert(!bt_stack_probe_unused(2));
 puts("Stack probe: bounded read-only scan, frame preservation, decreasing watermark and zero margin passed");
}
