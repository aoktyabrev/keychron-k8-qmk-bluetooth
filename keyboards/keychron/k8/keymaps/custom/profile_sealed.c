/* SPDX-License-Identifier: GPL-2.0-or-later */
#include "profile_sealed.h"
#include <string.h>

static uint32_t get32(const uint8_t *p) {
    return (uint32_t)p[0] | (uint32_t)p[1] << 8 | (uint32_t)p[2] << 16 | (uint32_t)p[3] << 24;
}

bool profile_sealed_valid(const profile_record_t *record, const uint32_t seal[16]) {
    if (!record || !seal || !profile_v2_validate(record)) return false;
    if (seal[0] != 0x3253574Bu || seal[1] != 2 || seal[15] != 0x324C4145u ||
        seal[2] != get32(record->bytes + 8) || seal[3] != get32(record->bytes + 312) ||
        seal[4] != record->bytes[12] || seal[14] != profile_crc32((const uint8_t *)seal, 56)) return false;
    for (unsigned i = 5; i < 14; ++i) if (seal[i]) return false;
    return true;
}

stock_pg_result_t profile_sealed_write_io(profile_replace_fn replace, void *context, uint8_t destination,
                                         uint8_t protected_mask, const profile_record_t *record) {
    if (!replace || destination >= PROFILE_SEALED_COUNT || (protected_mask & (1u << destination)) ||
        (protected_mask & ~0x3Fu) || !record || !profile_v2_validate(record)) return STOCK_PG_ARGUMENT;
    uint32_t page[16] = {0};
    uint32_t address = STOCK_PG_START + (uint32_t)destination * PROFILE_SEALED_BYTES;
    /* Verified invalidation first: stale seal must never validate new data. */
    stock_pg_result_t result = replace(context, address + 320, page);
    if (result != STOCK_PG_OK) return result;
    for (unsigned i = 0; i < 5; ++i) {
        memcpy(page, record->bytes + i * 64, 64);
        result = replace(context, address + i * 64, page);
        if (result != STOCK_PG_OK) return result;
    }
    memset(page, 0, sizeof(page));
    page[0] = 0x3253574Bu; /* KWS2 */
    page[1] = 2;
    page[2] = get32(record->bytes + 8);
    page[3] = get32(record->bytes + 312);
    page[4] = record->bytes[12];
    page[14] = profile_crc32((const uint8_t *)page, 56);
    page[15] = 0x324C4145u; /* EAL2 */
    return replace(context, address + 320, page);
}
typedef struct { const stock_pg_port_t *port; uint32_t polls; } legacy_io_t;
static stock_pg_result_t legacy_replace(void *context, uint32_t address, const uint32_t page[16]) {
    legacy_io_t *io = context;
    return stock_pg_replace64(io->port, address, page, io->polls);
}
stock_pg_result_t profile_sealed_write(const stock_pg_port_t *port, uint8_t destination,
                                      uint8_t protected_mask, const profile_record_t *record, uint32_t polls) {
    legacy_io_t io = {port, polls};
    return profile_sealed_write_io(legacy_replace, &io, destination, protected_mask, record);
}
