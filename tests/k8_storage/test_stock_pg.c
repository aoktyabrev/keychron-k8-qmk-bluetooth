/* SPDX-License-Identifier: GPL-2.0-or-later */
#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "profile_sealed.h"
#include "flash_qualification.h"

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
static unsigned irq_mask, lock_count;
static flash_qualification_t *cancel_on_unlock;
static uint32_t lock_test(void) { unsigned old = irq_mask; irq_mask = 1; ++lock_count; return old; }
static void unlock_test(uint32_t previous) {
    irq_mask = previous;
    if (cancel_on_unlock) flash_qualification_usb_cancel(cancel_on_unlock);
}
static void finish_checks(flash_qualification_t *q, bool safe) {
    for (unsigned i = 0; i < 2049; ++i) flash_qualification_task(q, &port, safe, 0x63, lock_test, unlock_test);
}
static void test_qualification(void) {
    flash_qualification_t q;
    uint8_t command[32] = {'K','8','D','P',0xA0}, report[32], backup[64];
    memset(flash, 0x69, sizeof(flash)); reset_model();
    memcpy(before, flash, sizeof(flash));
    flash_qualification_init(&q, &port);
    finish_checks(&q, true);
    assert(q.state == FLASH_QUAL_READY && !writes);
    const uint32_t spi_reset = 0x00040F00u;
    assert(spi_reset != 0 && flash_qualification_spi_disabled(spi_reset));
    assert((247u | (flash_qualification_spi_disabled(spi_reset) ? 8u : 0u)) == 255u);
    assert((247u | (flash_qualification_spi_disabled(spi_reset | 1u) ? 8u : 0u)) == 247u);
    for (unsigned bit = 1; bit < 32; ++bit) {
        assert(flash_qualification_spi_disabled(1u << bit));
        assert(!flash_qualification_spi_disabled((1u << bit) | 1u));
    }
    for (uint32_t configuration = 0; configuration < 0x80000u; configuration += 2) {
        assert(flash_qualification_spi_disabled(configuration));
        assert(!flash_qualification_spi_disabled(configuration | 1u));
    }
    for (unsigned chunk = 0; chunk < 3; ++chunk) {
        command[3] = 'V'; command[4] = chunk+1;
        flash_qualification_command(&q, command, 32);
        flash_qualification_report(&q, report);
        assert(report[4] == chunk+1 && report[5] == chunk*24 && report[6] <= 24);
        memcpy(backup+report[5], report+7, report[6]);
        uint8_t checksum = 0;
        for (unsigned i = 0; i < 32; ++i) checksum ^= report[i];
        assert(checksum == 0 && writes == 0);
    }
    assert(!memcmp(backup, flash+FLASH_QUAL_PAGE, 64));
    q.spi_ctrl0 = spi_reset; q.spi_clock_enabled = 1;
    command[3] = 'V'; command[4] = 4;
    flash_qualification_command(&q, command, 32);
    flash_qualification_t snapshot_before = q;
    flash_qualification_report(&q, report);
    assert(!memcmp(&q, &snapshot_before, sizeof(q)) && writes == 0);
    assert(report[3] == 2 && report[4] == 4 && report[12] == 1);
    uint32_t reported_ctrl0; memcpy(&reported_ctrl0, report+8, 4); assert(reported_ctrl0 == spi_reset);
    q.spi_clock_enabled = 0;
    flash_qualification_report(&q, report); assert(report[12] == 0 && writes == 0);
    command[4] = 0; flash_qualification_command(&q, command, 32);
    command[3] = 'P';
    for (unsigned step = 0; step < 4; ++step) {
        unsigned old_programs = programs;
        command[4] = 0xA0+step;
        flash_qualification_command(&q, command, 32);
        flash_qualification_command(&q, command, 32); /* Duplicate pending ignored. */
        assert(q.state == FLASH_QUAL_PENDING && q.request_id == step+1);
        irq_mask = step & 1;
        finish_checks(&q, true);
        assert(irq_mask == (step & 1) && q.result == 0 && q.next == step+1);
        assert(q.before == q.after && programs == old_programs+1);
        flash_qualification_command(&q, command, 32); /* Stale completed step ignored. */
        finish_checks(&q, true);
        assert(programs == old_programs+1);
    }
    assert(q.state == FLASH_QUAL_DONE && programs == 4 && !memcmp(flash, before, sizeof(flash)));
    finish_checks(&q, true); assert(programs == 4);

    reset_model(); flash_qualification_init(&q, &port); finish_checks(&q, true);
    command[4] = 0xA0; flash_qualification_command(&q, command, 32);
    finish_checks(&q, false);
    assert(q.state == FLASH_QUAL_FAILED && q.result == 0x80 && !writes);
    finish_checks(&q, true); assert(!writes);

    reset_model(); flash_qualification_init(&q, &port); finish_checks(&q, true);
    flash_qualification_command(&q, command, 32);
    flash_qualification_task(&q, &port, true, 0x63, lock_test, unlock_test);
    flash[0x1000] ^= 128;
    finish_checks(&q, true);
    assert(q.state == FLASH_QUAL_FAILED && q.result == 0x81 && programs == 1);
    finish_checks(&q, true); assert(programs == 1);

    reset_model(); flash_qualification_init(&q, &port); finish_checks(&q, true);
    for (unsigned i = 5; i < 32; ++i) {
        command[i] = 1; flash_qualification_command(&q, command, 32); command[i] = 0;
        assert(q.state == FLASH_QUAL_READY);
    }
    flash_qualification_command(&q, command, 31);
    assert(q.state == FLASH_QUAL_READY && !writes);

    flash_qualification_command(&q, command, 32);
    flash_qualification_usb_cancel(&q); finish_checks(&q, true);
    assert(q.state == FLASH_QUAL_FAILED && q.result == 0x82 && !writes);
    flash_qualification_command(&q, command, 32); finish_checks(&q, true);
    assert(!writes); /* Resume cannot replay an accepted pending command. */

    reset_model(); flash_qualification_init(&q, &port); finish_checks(&q, true);
    flash_qualification_command(&q, command, 32);
    cancel_on_unlock = &q; finish_checks(&q, true); cancel_on_unlock = NULL;
    assert(q.state == FLASH_QUAL_FAILED && q.result == 0x82 && programs == 1);
    finish_checks(&q, true); assert(programs == 1);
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
    test_qualification();
    puts("PG backend + sealed transaction PASS: 455 prefix cuts, 512 seal corruptions; RAM replacement assumption only");
    puts("R2 SPIEN interlock PASS: reset/config/reserved bits, 524288 field combinations, fixed read-only CTRL0 snapshot");
    return 0;
}
