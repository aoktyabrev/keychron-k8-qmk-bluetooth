/* SPDX-License-Identifier: GPL-2.0-or-later */
/* Hardware adapter, absent from the accepted v0.6 default build.
 * Qualified R2 PG64 is also used by opt-in Cable-only profile sessions.
 * Defining this macro is NOT evidence of hardware qualification. */
#ifndef K8_STOCK_PG_QUALIFICATION
#    error "Stock PG MMIO adapter requires a separately reviewed qualification build"
#endif
#include "stock_pg.h"

static uint32_t mmio_read(uint32_t address) {
    return *(volatile const uint32_t *)(uintptr_t)address;
}
static void mmio_write(uint32_t address, uint32_t value) {
    *(volatile uint32_t *)(uintptr_t)address = value;
}
const stock_pg_port_t stock_pg_sn32_port = {mmio_read, mmio_write};
