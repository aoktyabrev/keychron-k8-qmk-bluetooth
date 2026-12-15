// SPDX-License-Identifier: GPL-2.0-or-later
#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "profile_storage.h"

int main(void) {
    assert(profile_crc32((const uint8_t *)"123456789", 9) == UINT32_C(0xCBF43926));
    assert(profile_crc32(NULL, 0) == 0);
    RGB colors[PROFILE_LED_COUNT], decoded[PROFILE_LED_COUNT], saved[PROFILE_LED_COUNT];
    for (size_t i = 0; i < PROFILE_LED_COUNT; ++i) {
        colors[i].r = (uint8_t)i; colors[i].g = (uint8_t)(255 - i); colors[i].b = (uint8_t)(i * 2);
    }
    profile_record_t record;
    profile_info_t info = {.generation = UINT32_C(0x89ABCDEF), .slot = 0, .brightness = 0};
    for (unsigned slot = 0; slot < PROFILE_COUNT; ++slot) {
        for (unsigned brightness = 0; brightness < 256; ++brightness) {
            info.slot = (uint8_t)slot; info.brightness = (uint8_t)brightness;
            assert(profile_record_encode(&record, colors, &info));
            assert(profile_record_validate(&record));
            profile_info_t out = {0};
            assert(profile_record_decode(&record, decoded, &out));
            assert(memcmp(colors, decoded, sizeof(colors)) == 0);
            assert(out.generation == info.generation && out.slot == slot && out.brightness == brightness);
            assert(record.bytes[8] == 0xEF && record.bytes[11] == 0x89);
            assert(record.bytes[16] == colors[0].r && record.bytes[17] == colors[0].g && record.bytes[18] == colors[0].b);
        }
    }
    memcpy(saved, decoded, sizeof(saved));
    /* Reject each individual flipped bit, without altering the active buffer. */
    for (size_t i = 0; i < PROFILE_RECORD_BYTES; ++i) {
        for (unsigned bit = 0; bit < 8; ++bit) {
            profile_record_t bad = record;
            bad.bytes[i] ^= (uint8_t)(1u << bit);
            profile_info_t out = {.generation = 42, .slot = 2, .brightness = 123};
            assert(!profile_record_decode(&bad, decoded, &out));
            assert(memcmp(saved, decoded, sizeof(saved)) == 0);
            assert(out.generation == 42 && out.slot == 2 && out.brightness == 123);
        }
    }
    /* A torn initial write never passes: both possible blank polarities.
     * This checks the codec, not the undocumented MCU write operation. */
    for (unsigned fill = 0; fill <= 255; fill += 255) {
        for (size_t cut = 0; cut < PROFILE_RECORD_BYTES; ++cut) {
            profile_record_t torn;
            memset(&torn, (int)fill, sizeof(torn));
            memcpy(torn.bytes, record.bytes, cut);
            assert(!profile_record_validate(&torn));
        }
    }
    /* CRC cannot legitimize an unsupported format or slot. */
    const size_t invalid_offsets[] = {4, 5, 6, 7, 12, 14, 15, 277};
    for (size_t i = 0; i < sizeof(invalid_offsets) / sizeof(invalid_offsets[0]); ++i) {
        profile_record_t bad = record;
        bad.bytes[invalid_offsets[i]] = 254;
        uint32_t crc = profile_crc32(bad.bytes, PROFILE_CRC_OFFSET);
        for (size_t j = 0; j < 4; ++j) bad.bytes[PROFILE_CRC_OFFSET + j] = (uint8_t)(crc >> (j * 8));
        assert(!profile_record_validate(&bad));
    }
    profile_record_t before = record;
    info.slot = PROFILE_COUNT;
    assert(!profile_record_encode(&record, colors, &info));
    assert(memcmp(&before, &record, sizeof(record)) == 0);
    assert(!profile_record_encode(NULL, colors, &info));
    assert(!profile_record_encode(&record, NULL, &info));
    assert(!profile_record_encode(&record, colors, NULL));
    assert(!profile_record_validate(NULL));
    assert(!profile_record_decode(NULL, decoded, &info));
    assert(!profile_record_decode(&record, NULL, &info));
    assert(!profile_record_decode(&record, decoded, NULL));
    puts("Profile codec checks passed (no device backend)");
    return 0;
}
