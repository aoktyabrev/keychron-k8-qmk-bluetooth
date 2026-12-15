#include "bt_stack_probe.h"
#include <stddef.h>
#ifdef K8_BT_HOST_TEST
extern uint32_t bt_probe_test_msp[256],bt_probe_test_psp[512];
#define MSP_BASE bt_probe_test_msp
#define PSP_BASE bt_probe_test_psp
#else
extern uint32_t __main_stack_base__,__process_stack_base__;
#define MSP_BASE (&__main_stack_base__)
#define PSP_BASE (&__process_stack_base__)
#endif
/* 12 bytes total. Size invariants are enforced by the linker and ELF audit. */
static struct { uint32_t sweeps;uint16_t cursor,unused[2];uint8_t bank; } probe;
_Static_assert(sizeof(probe)==12,"stack probe SRAM budget");
void bt_stack_probe_init(void) { probe.sweeps=0;probe.cursor=0;probe.unused[0]=1024;probe.unused[1]=2048;probe.bank=0; }
void bt_stack_probe_step(void) {
    volatile const uint32_t *base=probe.bank ? PSP_BASE : MSP_BASE;
    for (uint8_t i=0;i<8;++i) {
        if (probe.cursor>=probe.unused[probe.bank]) break;
        if (base[probe.cursor/4]!=0x55555555u) { probe.unused[probe.bank]=probe.cursor;break; }
        probe.cursor+=4;
    }
    if (probe.cursor>=probe.unused[probe.bank]) {
        probe.cursor=0;probe.bank^=1;
        if (!probe.bank && probe.sweeps!=UINT32_MAX) ++probe.sweeps;
    }
}
uint16_t bt_stack_probe_unused(uint8_t bank) { return bank<2 ? probe.unused[bank] : 0; }
uint32_t bt_stack_probe_sweeps(void) { return probe.sweeps; }
