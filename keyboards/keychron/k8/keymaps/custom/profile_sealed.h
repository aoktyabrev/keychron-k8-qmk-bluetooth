/* SPDX-License-Identifier: GPL-2.0-or-later */
#pragma once
#include "profile_v2.h"
#include "stock_pg.h"

/* Six COW positions, each five data pages + one independently replaced seal.
 * Four newest profile records must be protected by the allocator. This API
 * intentionally does not choose a victim or update active-slot metadata.
 * 6*384 + 4*64 = 2560, final four pages reserved for active-slot metadata.
 */
enum { PROFILE_SEALED_COUNT = 6, PROFILE_SEALED_BYTES = 384,
       PROFILE_SEALED_META = STOCK_PG_START + 6 * 384 };
_Static_assert(PROFILE_SEALED_META + 4 * 64 == STOCK_PG_END, "sealed partition layout");
bool profile_sealed_valid(const profile_record_t *record, const uint32_t seal[16]);
typedef stock_pg_result_t (*profile_replace_fn)(void *context, uint32_t address, const uint32_t page[16]);
stock_pg_result_t profile_sealed_write_io(profile_replace_fn replace, void *context, uint8_t destination,
                                         uint8_t protected_mask, const profile_record_t *record);
stock_pg_result_t profile_sealed_write(const stock_pg_port_t *port, uint8_t destination,
                                      uint8_t protected_mask, const profile_record_t *record,
                                      uint32_t polls);
