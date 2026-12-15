/* SPDX-License-Identifier: GPL-2.0-or-later */
#include "stock_pg.h"
#include <stddef.h>

_Static_assert(STOCK_PG_START % STOCK_PG_PAGE == 0, "profile start alignment");
_Static_assert(STOCK_PG_END - STOCK_PG_START == 2560, "profile partition changed");
_Static_assert(STOCK_PG_END <= 0xFA00, "EEPROM/flag protection");

static bool wait_ready(const stock_pg_port_t *port, uint32_t polls) {
    while (polls--) {
        if (!(port->read(STOCK_PG_STATUS) & 1u)) return true;
    }
    return false;
}

stock_pg_result_t stock_pg_replace64(const stock_pg_port_t *port, uint32_t address,
                                    const uint32_t words[16], uint32_t polls) {
    if (!port || !port->read || !port->write || !words || !polls ||
        ((uintptr_t)words & 3u) || address < STOCK_PG_START ||
        address > STOCK_PG_END - STOCK_PG_PAGE || address % STOCK_PG_PAGE) {
        return STOCK_PG_ARGUMENT;
    }
    /* Do not disturb a controller already owned by another operation. */
    uint32_t status = port->read(STOCK_PG_STATUS);
    if (status & 1u) return STOCK_PG_BUSY;
    /* Stock 0x4F3C clears ERR (R/W0C), selects PG and streams a whole page.
     * No PER/MER, code-option writes, CPU Flash stores or LPCTRL changes. */
    port->write(STOCK_PG_STATUS, status & ~4u);
    port->write(STOCK_PG_CTRL, 1);
    port->write(STOCK_PG_ADDR, address);
    if (!wait_ready(port, polls)) return STOCK_PG_POLL_LIMIT;
    /* FLM ProgramPage waits after each DATA word. Stock waits before/after
     * the whole burst; the last word wait also satisfies UM14.8.2 step5. */
    for (unsigned i = 0; i < 16; ++i) {
        port->write(STOCK_PG_DATA, words[i]);
        if (!wait_ready(port, polls)) return STOCK_PG_POLL_LIMIT;
    }
    if (port->read(STOCK_PG_STATUS) & 4u) return STOCK_PG_CONTROLLER;
    port->write(STOCK_PG_CTRL, 0x41);
    if (!wait_ready(port, polls)) return STOCK_PG_POLL_LIMIT;
    if (port->read(STOCK_PG_STATUS) & 4u) return STOCK_PG_CONTROLLER;
    for (unsigned i = 0; i < 16; ++i) {
        if (port->read(address + 4u * i) != words[i]) return STOCK_PG_VERIFY;
    }
    return STOCK_PG_OK;
}
