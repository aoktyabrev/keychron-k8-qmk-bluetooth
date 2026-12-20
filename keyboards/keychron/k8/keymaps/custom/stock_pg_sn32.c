/* SPDX-License-Identifier: GPL-2.0-or-later */
/* SN32F248BF Flash controller adapter for stock_pg.c (PG only, no erase).
 * Called only from a Cable-only profile session; see profile_session.c. */
#include "stock_pg.h"

static uint32_t mmio_read(uint32_t address) {
    return *(volatile const uint32_t *)(uintptr_t)address;
}
static void mmio_write(uint32_t address, uint32_t value) {
    *(volatile uint32_t *)(uintptr_t)address = value;
}
const stock_pg_port_t stock_pg_sn32_port = {mmio_read, mmio_write};
