/* SPDX-License-Identifier: GPL-2.0-or-later */
#pragma once
#include "stock_pg.h"
enum { FLASH_QUAL_PAGE = 0xF880, FLASH_QUAL_BOOT = 0, FLASH_QUAL_READY = 1,
       FLASH_QUAL_PENDING = 2, FLASH_QUAL_CHECKING = 3, FLASH_QUAL_DONE = 4,
       FLASH_QUAL_FAILED = 5 };
typedef struct {
    uint32_t backup[16], page[16];
    uint32_t before, after, cursor, crc, request_id, spi_ctrl0;
    volatile uint8_t state, next, result, selector, cancelled;
    uint8_t pins, interlocks, spi_clock_enabled;
} flash_qualification_t;
_Static_assert((unsigned)FLASH_QUAL_PAGE >= (unsigned)STOCK_PG_START && FLASH_QUAL_PAGE + 64 <= STOCK_PG_END, "scratch page outside profiles");
_Static_assert(sizeof(flash_qualification_t) <= 160, "qualification SRAM budget");
/* SN32F248B UM v2.4 10.7.1: SPIEN[0] controls enable. Reset CTRL0=0x40F00
 * includes DL/SELDIS configuration and is already disabled. Never mask SPIEN. */
static inline bool flash_qualification_spi_disabled(uint32_t ctrl0) {
    return (ctrl0 & 1u) == 0;
}
void flash_qualification_init(flash_qualification_t *q, const stock_pg_port_t *port);
void flash_qualification_command(flash_qualification_t *q, const uint8_t *data, uint8_t length);
void flash_qualification_usb_cancel(flash_qualification_t *q);
/* safe must be freshly checked by the hardware adapter before every action.
 * Lock callbacks preserve PRIMASK; they never reconfigure peripherals. */
void flash_qualification_task(flash_qualification_t *q, const stock_pg_port_t *port,
                             bool safe, uint8_t pins, uint32_t (*lock)(void), void (*unlock)(uint32_t));
void flash_qualification_report(const flash_qualification_t *q, uint8_t report[32]);
