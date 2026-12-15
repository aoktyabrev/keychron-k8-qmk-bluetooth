/* SPDX-License-Identifier: GPL-2.0-or-later
 * Read-only boot fingerprint. No FMC, erase, program, unlock or NV operation.
 * Reads 32 bytes per foreground scan with interrupts unchanged. Results freeze
 * after one full pass; a second Feature read is not an independent rescan.
 */
#include "flash_probe.h"
#include <string.h>
#ifdef K8_FLASH_PROBE_HOST
extern const uint8_t k8_probe_fixture[65536];
#define FLASH_BASE k8_probe_fixture
#else
/* External linker object avoids constant-null dereference assumptions at 0x0. */
extern const uint8_t __flash0_base__[];
#define FLASH_BASE __flash0_base__
#endif
static uint32_t cursor;
static uint32_t crc[4] = {UINT32_MAX,UINT32_MAX,UINT32_MAX,UINT32_MAX};
void k8_flash_probe_step(void) {
    if (cursor >= 0x10000u) return;
    uint8_t region = cursor >= 0xFFC0u ? 3 : cursor >= 0xFA00u ? 2 : cursor >= 0xF000u ? 1 : 0;
    const volatile uint8_t *p = FLASH_BASE + cursor;
    uint32_t value = crc[region];
    for (uint8_t i=0;i<32;++i) {
        value ^= p[i];
        for (uint8_t bit=0;bit<8;++bit) value=(value>>1)^((value&1u)?UINT32_C(0xEDB88320):0);
    }
    crc[region]=value;cursor+=32;
}
void k8_flash_probe_report(uint8_t out[24]) {
    memcpy(out,&cursor,4); /* Cortex-M0 and host fixtures are little endian. */
    for (uint8_t i=0;i<4;++i) {
        uint32_t value=crc[i]^UINT32_MAX;memcpy(out+4+4*i,&value,4);
    }
    out[20]=1;out[21]=cursor==0x10000u;out[22]=0x70;out[23]=0;
}
