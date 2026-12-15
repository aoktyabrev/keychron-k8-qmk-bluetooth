/* SPDX-License-Identifier: GPL-2.0-or-later */
#pragma once
#include <stdbool.h>
#include <stdint.h>

/* Candidate media implementation. No caller in the accepted custom build.
 * Qualified R2 PG64 is reused by explicit Cable-only v0.7 profile actions.
 * PG replacement/locality and power-fail behavior require hardware admission.
 * The caller must quiesce PWM, matrix and SPI and establish stable power.
 * Poll limits cannot interrupt a hardware stall of the CPU/bus.
 */
enum { STOCK_PG_START = 0xF000, STOCK_PG_END = 0xFA00, STOCK_PG_PAGE = 64 };
enum { STOCK_PG_STATUS = 0x40062004, STOCK_PG_CTRL = 0x40062008,
       STOCK_PG_DATA = 0x4006200C, STOCK_PG_ADDR = 0x40062010 };
typedef struct {
    uint32_t (*read)(uint32_t address);
    void (*write)(uint32_t address, uint32_t value);
} stock_pg_port_t;
typedef enum {
    STOCK_PG_OK, STOCK_PG_ARGUMENT, STOCK_PG_BUSY, STOCK_PG_CONTROLLER,
    STOCK_PG_POLL_LIMIT, STOCK_PG_VERIFY
} stock_pg_result_t;

stock_pg_result_t stock_pg_replace64(const stock_pg_port_t *port, uint32_t address,
                                    const uint32_t words[16], uint32_t polls);
#ifdef K8_STOCK_PG_QUALIFICATION
extern const stock_pg_port_t stock_pg_sn32_port;
#endif
