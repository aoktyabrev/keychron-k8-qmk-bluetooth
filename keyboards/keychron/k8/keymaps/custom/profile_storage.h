// SPDX-License-Identifier: GPL-2.0-or-later
#pragma once

#include <stddef.h>
#include <stdbool.h>
#include <stdint.h>
#include "color.h"

/* Shared colour/CRC helpers and the v1 profile layout used by the v2 codec.
 * No Flash addresses or device I/O are defined here. */
enum {
    PROFILE_COUNT = 4,
    PROFILE_LED_COUNT = 87,
    PROFILE_FORMAT_VERSION = 1,
    PROFILE_RECORD_BYTES = 320,
    PROFILE_COLORS_OFFSET = 16,
    PROFILE_CRC_OFFSET = 312,
    PROFILE_COMMIT_OFFSET = 316,
};

typedef struct {
    uint8_t bytes[PROFILE_RECORD_BYTES];
} profile_record_t;

typedef struct {
    uint32_t generation;
    uint8_t slot;  // Zero based, 0..3.
    uint8_t brightness;
} profile_info_t;

_Static_assert(sizeof(profile_record_t) == 320, "Profile record layout changed");
_Static_assert(PROFILE_COLORS_OFFSET + PROFILE_LED_COUNT * 3 <= PROFILE_CRC_OFFSET, "Colors exceed record");
_Static_assert(PROFILE_CRC_OFFSET + 4 == PROFILE_COMMIT_OFFSET, "CRC layout changed");
_Static_assert(PROFILE_COMMIT_OFFSET + 4 == PROFILE_RECORD_BYTES, "Commit must be last");
_Static_assert(PROFILE_RECORD_BYTES % 64 == 0 && PROFILE_COMMIT_OFFSET % 4 == 0, "Record alignment changed");
#ifdef DRIVER_LED_TOTAL
_Static_assert(DRIVER_LED_TOTAL == PROFILE_LED_COUNT, "Profile format requires 87 LEDs");
#endif

/* Little-endian field access shared by the v1/v2 codecs, seal and journal. */
static inline uint32_t profile_get32(const uint8_t *p) {
    return (uint32_t)p[0] | (uint32_t)p[1] << 8 | (uint32_t)p[2] << 16 | (uint32_t)p[3] << 24;
}
static inline void profile_put32(uint8_t *p, uint32_t value) {
    for (unsigned i = 0; i < 4; ++i) p[i] = (uint8_t)(value >> (i * 8));
}
uint32_t profile_crc32(const uint8_t *data, size_t length);
bool profile_record_encode(profile_record_t *record, const RGB colors[PROFILE_LED_COUNT], const profile_info_t *info);
bool profile_record_validate(const profile_record_t *record);
/* Does not alter colors/info on validation failure. RGB byte order on disk is
 * always R,G,B, independent of QMK's GRB/RGB/BGR structure order. */
bool profile_record_decode(const profile_record_t *record, RGB colors[PROFILE_LED_COUNT], profile_info_t *info);
