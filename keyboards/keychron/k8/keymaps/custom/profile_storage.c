// SPDX-License-Identifier: GPL-2.0-or-later
#include "profile_storage.h"
#include <string.h>

/* Codec only, not a Flash driver. Atomicity on the device comes from the
 * separately written seal page (profile_sealed.c), not from this encoding. */
static const uint8_t profile_magic[4] = {'K', '8', 'R', 'P'};
static const uint8_t commit_magic[4] = {'O', 'K', 'P', '1'};

uint32_t profile_crc32(const uint8_t *data, size_t length) {
    uint32_t crc = UINT32_MAX;
    for (size_t i = 0; i < length; ++i) {
        crc ^= data[i];
        for (uint8_t bit = 0; bit < 8; ++bit) {
            crc = (crc >> 1) ^ ((crc & 1) ? UINT32_C(0xEDB88320) : 0);
        }
    }
    return crc ^ UINT32_MAX;
}

bool profile_record_encode(profile_record_t *record, const RGB colors[PROFILE_LED_COUNT], const profile_info_t *info) {
    if (!record || !colors || !info || info->slot >= PROFILE_COUNT) {
        return false;
    }
    uint8_t *b = record->bytes;
    memset(b, 0, PROFILE_RECORD_BYTES);
    memcpy(b, profile_magic, sizeof(profile_magic));
    b[4] = PROFILE_FORMAT_VERSION;  // LE16 version; b[5] is zero.
    b[6] = PROFILE_LED_COUNT;       // LE16 count; b[7] is zero.
    profile_put32(b + 8, info->generation);
    b[12] = info->slot;
    b[13] = info->brightness;
    for (size_t i = 0; i < PROFILE_LED_COUNT; ++i) {
        b[PROFILE_COLORS_OFFSET + i * 3] = colors[i].r;
        b[PROFILE_COLORS_OFFSET + i * 3 + 1] = colors[i].g;
        b[PROFILE_COLORS_OFFSET + i * 3 + 2] = colors[i].b;
    }
    profile_put32(b + PROFILE_CRC_OFFSET, profile_crc32(b, PROFILE_CRC_OFFSET));
    memcpy(b + PROFILE_COMMIT_OFFSET, commit_magic, sizeof(commit_magic));
    return true;
}

bool profile_record_validate(const profile_record_t *record) {
    if (!record) {
        return false;
    }
    const uint8_t *b = record->bytes;
    if (memcmp(b, profile_magic, sizeof(profile_magic)) ||
        memcmp(b + PROFILE_COMMIT_OFFSET, commit_magic, sizeof(commit_magic)) ||
        b[4] != PROFILE_FORMAT_VERSION || b[5] || b[6] != PROFILE_LED_COUNT || b[7] ||
        b[12] >= PROFILE_COUNT || b[14] || b[15]) {
        return false;
    }
    for (size_t i = PROFILE_COLORS_OFFSET + PROFILE_LED_COUNT * 3; i < PROFILE_CRC_OFFSET; ++i) {
        if (b[i]) {
            return false;
        }
    }
    return profile_get32(b + PROFILE_CRC_OFFSET) == profile_crc32(b, PROFILE_CRC_OFFSET);
}

bool profile_record_decode(const profile_record_t *record, RGB colors[PROFILE_LED_COUNT], profile_info_t *info) {
    if (!colors || !info || !profile_record_validate(record)) {
        return false;
    }
    const uint8_t *b = record->bytes;
    for (size_t i = 0; i < PROFILE_LED_COUNT; ++i) {
        colors[i].r = b[PROFILE_COLORS_OFFSET + i * 3];
        colors[i].g = b[PROFILE_COLORS_OFFSET + i * 3 + 1];
        colors[i].b = b[PROFILE_COLORS_OFFSET + i * 3 + 2];
    }
    info->generation = profile_get32(b + 8);
    info->slot = b[12];
    info->brightness = b[13];
    return true;
}
