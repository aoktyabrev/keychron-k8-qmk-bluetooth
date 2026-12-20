/* SPDX-License-Identifier: GPL-2.0-or-later */
#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "profile_sealed.h"

/* ASSUMPTION: PG replaces exactly 64 bytes, including both bit directions.
 * No silicon, voltage, stalls, retention or analog torn-bit model. */
static uint8_t flash[65536], before[65536];
static uint32_t fifo[16], addr, control, status;
static unsigned count, writes, programs;
static int cut_operation = -1, cut_prefix, inject;
static bool corrupt;

static uint32_t read_word(uint32_t address) {
    if (address == STOCK_PG_STATUS) return status;
    if (address == STOCK_PG_CTRL) return control;
    assert(address + 4 <= sizeof(flash) && address % 4 == 0);
    uint32_t value;
    memcpy(&value, flash + address, 4);
    return value ^ (corrupt ? 1u : 0u);
}
static void write_word(uint32_t address, uint32_t value) {
    ++writes;
    if (address == STOCK_PG_STATUS) { status &= value; return; }
    if (address == STOCK_PG_ADDR) { addr = value; return; }
    if (address == STOCK_PG_DATA) {
        assert(count < 16);
        fifo[count++] = value;
        if (inject == 2) status = 4;
        if (inject == 3) status = 1;
        return;
    }
    assert(address == STOCK_PG_CTRL && (value == 1 || value == 0x41));
    control = value;
    if (value == 1) { count = 0; return; }
    assert(count == 16 && addr >= STOCK_PG_START && addr + 64 <= STOCK_PG_END && addr % 64 == 0);
    if ((int)programs++ == cut_operation) {
        memcpy(flash + addr, fifo, (unsigned)cut_prefix);
        status = 4;
    } else {
        memcpy(flash + addr, fifo, 64);
        if (inject == 1) status = 4;
        if (inject == 4) status = 1;
    }
}
static const stock_pg_port_t port = {read_word, write_word};
static void reset_model(void) {
    status = control = count = writes = programs = 0;
    inject = 0; corrupt = false; cut_operation = -1;
}
static void encode(profile_record_t *record, uint32_t generation, uint8_t slot, uint8_t color) {
    RGB rgb[87];
    for (unsigned i = 0; i < 87; ++i) { rgb[i].r = color; rgb[i].g = i; rgb[i].b = 255 - color; }
    profile_v2_info_t info = {.generation=generation, .slot=slot, .brightness=255, .mode=41};
    assert(profile_v2_encode(record, rgb, &info));
}
static bool record_valid(unsigned index) {
    profile_record_t record;
    uint32_t seal[16];
    memcpy(&record, flash + STOCK_PG_START + index * 384, 320);
    memcpy(seal, flash + STOCK_PG_START + index * 384 + 320, 64);
    return profile_sealed_valid(&record, seal);
}
int main(void) {
    uint32_t page[16];
    for (unsigned i = 0; i < 16; ++i) page[i] = 0x12345678u + i;
    memset(flash, 0x55, sizeof(flash));
    reset_model();
    for (uint32_t a = 0; a < 65536; ++a) {
        if (a >= STOCK_PG_START && a < STOCK_PG_END && !(a % 64)) continue;
        assert(stock_pg_replace64(&port, a, page, 3) == STOCK_PG_ARGUMENT);
    }
    assert(!writes);
    assert(stock_pg_replace64(NULL, STOCK_PG_START, page, 3) == STOCK_PG_ARGUMENT);
    assert(stock_pg_replace64(&port, STOCK_PG_START, NULL, 3) == STOCK_PG_ARGUMENT);
    assert(stock_pg_replace64(&port, STOCK_PG_START, page, 0) == STOCK_PG_ARGUMENT);
    assert(stock_pg_replace64(&port, UINT32_MAX, page, 3) == STOCK_PG_ARGUMENT);
    uint8_t unaligned[68];
    uintptr_t aligned = ((uintptr_t)unaligned + 3u) & ~(uintptr_t)3u;
    assert(stock_pg_replace64(&port, STOCK_PG_START, (const uint32_t *)(aligned + 1), 3) == STOCK_PG_ARGUMENT);
    status = 1;
    assert(stock_pg_replace64(&port, STOCK_PG_START, page, 3) == STOCK_PG_BUSY && !writes);
    for (inject = 1; inject <= 4; ++inject) {
        status = 0;
        stock_pg_result_t r = stock_pg_replace64(&port, STOCK_PG_START, page, 3);
        assert(r == ((inject == 3 || inject == 4) ? STOCK_PG_POLL_LIMIT : STOCK_PG_CONTROLLER));
    }
    reset_model(); corrupt = true;
    assert(stock_pg_replace64(&port, STOCK_PG_START, page, 3) == STOCK_PG_VERIFY);
    reset_model();
    assert(stock_pg_replace64(&port, STOCK_PG_START, page, 3) == STOCK_PG_OK);
    memset(page, 0, sizeof(page));
    assert(stock_pg_replace64(&port, STOCK_PG_START, page, 3) == STOCK_PG_OK);
    memset(page, 255, sizeof(page));
    assert(stock_pg_replace64(&port, STOCK_PG_START, page, 3) == STOCK_PG_OK);

    profile_record_t record;
    for (unsigned i = 0; i < 5; ++i) {
        encode(&record, i, i % 4, i * 30);
        assert(profile_sealed_write(&port, i, 0, &record, 3) == STOCK_PG_OK);
        assert(record_valid(i));
    }
    encode(&record, 5, 0, 251);
    memcpy(before, flash, sizeof(flash));
    for (unsigned i = 0; i < 4; ++i) {
        reset_model();
        assert(profile_sealed_write(&port, i, 15, &record, 3) == STOCK_PG_ARGUMENT && !writes);
    }
    reset_model();
    assert(profile_sealed_write(&port, 6, 0, &record, 3) == STOCK_PG_ARGUMENT && !writes);
    for (int operation = 0; operation < 7; ++operation) {
        for (int prefix = 0; prefix <= 64; ++prefix) {
            memcpy(flash, before, sizeof(flash)); reset_model();
            cut_operation = operation; cut_prefix = prefix;
            assert(profile_sealed_write(&port, 4, 15, &record, 3) != STOCK_PG_OK);
            const unsigned destination = STOCK_PG_START + 4 * 384;
            assert(!memcmp(before, flash, destination));
            assert(!memcmp(before + destination + 384, flash + destination + 384, sizeof(flash) - destination - 384));
            for (unsigned i = 0; i < 4; ++i) assert(record_valid(i));
            if (record_valid(4)) {
                assert(!memcmp(flash + destination, before + destination, 320) ||
                       !memcmp(flash + destination, record.bytes, 320));
            }
        }
    }
    reset_model();
    assert(profile_sealed_write(&port, 4, 15, &record, 3) == STOCK_PG_OK);
    assert(record_valid(4) && programs == 7);
    uint32_t seal[16];
    memcpy(seal, flash + STOCK_PG_START + 4 * 384 + 320, 64);
    for (unsigned bit = 0; bit < 512; ++bit) {
        seal[bit / 32] ^= 1u << (bit % 32);
        assert(!profile_sealed_valid(&record, seal));
        seal[bit / 32] ^= 1u << (bit % 32);
    }
    puts("PG backend + sealed transaction PASS: 455 prefix cuts, 512 seal corruptions; RAM replacement assumption only");
    return 0;
}
