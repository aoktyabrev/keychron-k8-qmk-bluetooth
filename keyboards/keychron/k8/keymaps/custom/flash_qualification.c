/* SPDX-License-Identifier: GPL-2.0-or-later */
#include "flash_qualification.h"
#include <string.h>

static uint32_t crc_word(uint32_t crc, uint32_t word) {
    for (unsigned byte = 0; byte < 4; ++byte) {
        crc ^= word & 255u;
        for (unsigned bit = 0; bit < 8; ++bit) crc = (crc >> 1) ^ (0xEDB88320u & (0u - (crc & 1u)));
        word >>= 8;
    }
    return crc;
}
static uint32_t page_crc(const uint32_t *words) {
    uint32_t crc = UINT32_MAX;
    for (unsigned i = 0; i < 16; ++i) crc = crc_word(crc, words[i]);
    return ~crc;
}
static void put32(uint8_t *p, uint32_t value) {
    for (unsigned i = 0; i < 4; ++i) p[i] = (uint8_t)(value >> (8*i));
}
static void publish(flash_qualification_t *q, uint8_t state) {
    __asm__ volatile("" ::: "memory");
    q->state = state;
}
void flash_qualification_init(flash_qualification_t *q, const stock_pg_port_t *port) {
    memset(q, 0, sizeof(*q));
    q->crc = UINT32_MAX;
    for (unsigned i = 0; i < 16; ++i) q->page[i] = q->backup[i] = port->read(FLASH_QUAL_PAGE + 4*i);
}
void flash_qualification_command(flash_qualification_t *q, const uint8_t *data, uint8_t length) {
    if (!data || length != 32 || memcmp(data, "K8D", 3)) return;
    for (unsigned i = 5; i < 32; ++i) if (data[i]) return;
    if (data[3] == 'V' && data[4] <= 4) {
        q->selector = data[4]; /* Status0, three backup chunks, SPI snapshot4. */
    } else if (data[3] == 'P' && !q->cancelled && q->state == FLASH_QUAL_READY && data[4] == 0xA0u + q->next && q->next < 4) {
        ++q->request_id;
        publish(q, FLASH_QUAL_PENDING);
    }
}
void flash_qualification_usb_cancel(flash_qualification_t *q) {
    if (q->request_id) q->cancelled = 1; /* Latched until MCU restart; no replay. */
}
void flash_qualification_task(flash_qualification_t *q, const stock_pg_port_t *port,
                             bool safe, uint8_t pins, uint32_t (*lock)(void), void (*unlock)(uint32_t)) {
    q->pins = pins;
    if (q->cancelled) { q->result = 0x82; publish(q, FLASH_QUAL_FAILED); return; }
    if (q->state == FLASH_QUAL_PENDING) {
        if (!safe || !lock || !unlock) { q->result = 0x80; publish(q, FLASH_QUAL_FAILED); return; }
        for (unsigned i = 0; i < 16; ++i) {
            q->page[i] = q->next == 0 ? 0 : q->next == 1 ? UINT32_MAX :
                         q->next == 2 ? (0xAA550000u ^ (i * 0x010203u)) : q->backup[i];
        }
        uint32_t mask = lock();
        if (q->cancelled) { unlock(mask); q->result = 0x82; publish(q, FLASH_QUAL_FAILED); return; }
        q->result = stock_pg_replace64(port, FLASH_QUAL_PAGE, q->page, 65536);
        unlock(mask);
        if (q->cancelled) { q->result = 0x82; publish(q, FLASH_QUAL_FAILED); return; }
        if (q->result != STOCK_PG_OK) { publish(q, FLASH_QUAL_FAILED); return; }
        q->cursor = 0; q->crc = UINT32_MAX; publish(q, FLASH_QUAL_CHECKING);
    }
    if (q->state != FLASH_QUAL_BOOT && q->state != FLASH_QUAL_CHECKING) return;
    /* At most32 ROM bytes per foreground call. Never repeats a PG operation. */
    for (unsigned i = 0; i < 8 && q->cursor < 65536; ++i) {
        if (q->cursor < FLASH_QUAL_PAGE || q->cursor >= FLASH_QUAL_PAGE + 64)
            q->crc = crc_word(q->crc, port->read(q->cursor));
        q->cursor += 4;
    }
    if (q->cursor != 65536) return;
    if (q->state == FLASH_QUAL_BOOT) {
        q->before = q->after = ~q->crc; publish(q, FLASH_QUAL_READY);
    } else {
        q->after = ~q->crc;
        if (q->before != q->after) { q->result = 0x81; publish(q, FLASH_QUAL_FAILED); }
        else { ++q->next; publish(q, q->next == 4 ? FLASH_QUAL_DONE : FLASH_QUAL_READY); }
    }
}
void flash_qualification_report(const flash_qualification_t *q, uint8_t report[32]) {
    memset(report, 0, 32); memcpy(report, "K8P", 3); report[3] = 2;
    report[4] = q->selector;
    if (q->selector == 4) {
        put32(report+8, q->spi_ctrl0);
        report[12] = q->spi_clock_enabled;
    } else if (q->selector) {
        unsigned offset = (q->selector - 1u)*24;
        unsigned count = offset + 24 > 64 ? 64-offset : 24;
        report[5] = (uint8_t)offset; report[6] = (uint8_t)count;
        memcpy(report+7, (const uint8_t *)q->backup + offset, count);
    } else {
        report[5] = q->cancelled ? FLASH_QUAL_FAILED : q->state;
        report[6] = q->next; report[7] = q->cancelled ? 0x82 : q->result;
        put32(report+8, q->request_id); put32(report+12, q->before); put32(report+16, q->after);
        put32(report+20, page_crc(q->backup)); put32(report+24, page_crc(q->page));
        report[28] = q->interlocks; report[30] = q->pins;
    }
    for (unsigned i = 0; i < 31; ++i) report[31] ^= report[i];
}
