#pragma once
#include <stdint.h>
/* Read-only estimate from the existing CRT0 0x55555555 fill. Never writes stacks. */
void bt_stack_probe_init(void);
void bt_stack_probe_step(void); /* at most 8 aligned words, IRQ enabled */
uint16_t bt_stack_probe_unused(uint8_t bank); /* 0 MSP, 1 main PSP */
uint32_t bt_stack_probe_sweeps(void);
