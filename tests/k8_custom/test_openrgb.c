// SPDX-License-Identifier: GPL-2.0-or-later
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "quantum.h"
#include "openrgb.h"
#include "raw_hid.h"
#include "version.h"

#ifdef K8_BT_RGB_TX_LOAD
static unsigned load_packets,load_leds;
void bt_load_openrgb_update(uint8_t leds){assert(leds);++load_packets;load_leds+=leds;}
#endif
led_config_t g_led_config;
const uint16_t keymaps[1][MATRIX_ROWS][MATRIX_COLS] = {{{4, 5, 6}}};
static RGB rendered[DRIVER_LED_TOTAL];
static uint8_t reply[RAW_EPSIZE];
static unsigned sends, changes, persistent_changes;
static uint8_t mode = 1, speed = 2;
static HSV hsv = {3, 4, 5};

HSV rgb_matrix_get_hsv(void) { return hsv; }
uint8_t rgb_matrix_get_mode(void) { return mode; }
uint8_t rgb_matrix_get_speed(void) { return speed; }
void rgb_matrix_mode_noeeprom(uint8_t value) { ++changes; mode = value; }
void rgb_matrix_set_speed_noeeprom(uint8_t value) { ++changes; speed = value; }
void rgb_matrix_sethsv_noeeprom(uint8_t h, uint8_t s, uint8_t v) { ++changes; hsv = (HSV){h, s, v}; }
void rgb_matrix_mode(uint8_t value) { ++persistent_changes; rgb_matrix_mode_noeeprom(value); }
void rgb_matrix_set_speed(uint8_t value) { ++persistent_changes; rgb_matrix_set_speed_noeeprom(value); }
void rgb_matrix_sethsv(uint8_t h, uint8_t s, uint8_t v) { ++persistent_changes; rgb_matrix_sethsv_noeeprom(h, s, v); }
void rgb_matrix_set_color(int index, uint8_t r, uint8_t g, uint8_t b) {
    assert(index >= 0 && index < DRIVER_LED_TOTAL);
    rendered[index].r = r;
    rendered[index].g = g;
    rendered[index].b = b;
}
void raw_hid_send(uint8_t *data, uint8_t length) {
    assert(length == RAW_EPSIZE);
    assert(data[RAW_EPSIZE - 1] == OPENRGB_END_OF_MESSAGE);
    memcpy(reply, data, sizeof(reply));
    ++sends;
}

static RGB *colors(void) {
#ifdef OPENRGB_DIRECT_MODE_UNBUFFERED
    return rendered;
#else
    return g_openrgb_direct_mode_colors;
#endif
}

/* Exact-sized allocations expose out-of-bounds reads to ASan. */
static void receive(const uint8_t *data, size_t length) {
    uint8_t *copy = malloc(length ? length : 1);
    assert(copy);
    if (length) memcpy(copy, data, length);
    raw_hid_receive(copy, (uint8_t)length);
    if (length) assert(memcmp(copy, data, length) == 0);
    free(copy);
}

static void expect_reply(const uint8_t *expected) {
    uint8_t full[RAW_EPSIZE] = {0};
    memcpy(full, expected, RAW_EPSIZE - 1);
    full[RAW_EPSIZE - 1] = OPENRGB_END_OF_MESSAGE;
    assert(memcmp(full, reply, RAW_EPSIZE) == 0);
}

/* The same golden checks run against the v0.1 source to detect wire changes. */
static void valid_packets(void) {
    uint8_t p[RAW_EPSIZE] = {OPENRGB_GET_PROTOCOL_VERSION};
    uint8_t expected[RAW_EPSIZE] = {OPENRGB_GET_PROTOCOL_VERSION, 0x0D};
    receive(p, sizeof(p));
    expect_reply(expected);
    p[0] = OPENRGB_GET_QMK_VERSION;
    receive(p, sizeof(p));
    memset(expected, 0, sizeof(expected));
    expected[0] = p[0];
    memcpy(expected + 1, QMK_VERSION, strlen(QMK_VERSION));
    expect_reply(expected);
    p[0] = OPENRGB_GET_DEVICE_INFO;
    receive(p, sizeof(p));
    memset(expected, 0, sizeof(expected));
    expected[0] = p[0]; expected[1] = 87; expected[2] = 102;
    memcpy(expected + 3, "K8 RGB\0Keychron", sizeof("K8 RGB\0Keychron"));
    expect_reply(expected);
    p[0] = OPENRGB_GET_MODE_INFO;
    receive(p, sizeof(p));
    memset(expected, 0, sizeof(expected));
    expected[0] = p[0]; expected[1] = mode; expected[2] = speed;
    expected[3] = hsv.h; expected[4] = hsv.s; expected[5] = hsv.v;
    expect_reply(expected);
    p[0] = OPENRGB_GET_ENABLED_MODES;
    receive(p, sizeof(p));
    /* runner defines all 40 protocol-supported optional effects. */
    memset(expected, 0, sizeof(expected));
    expected[0] = p[0];
    for (size_t i = 1; i <= 42; ++i) expected[i] = (uint8_t)i;
    expected[43] = RGB_MATRIX_OPENRGB_DIRECT;
    expect_reply(expected);
    const uint8_t set_mode[RAW_EPSIZE] = {OPENRGB_SET_MODE, 15, 25, 35, 2, 45, 0};
    receive(set_mode, sizeof(set_mode));
    assert(mode == 2 && speed == 45 && hsv.h == 15 && hsv.s == 25 && hsv.v == 35);
    assert(changes == 3 && persistent_changes == 0);
    memset(expected, 0, sizeof(expected));
    expected[0] = OPENRGB_SET_MODE; expected[62] = OPENRGB_SUCCESS;
    expect_reply(expected);
    uint8_t save_mode[RAW_EPSIZE];
    memcpy(save_mode, set_mode, sizeof(save_mode)); save_mode[6] = 1;
    receive(save_mode, sizeof(save_mode));
    assert(changes == 6 && persistent_changes == 3);
    expect_reply(expected);
    const uint8_t single[RAW_EPSIZE] = {OPENRGB_DIRECT_MODE_SET_SINGLE_LED, 86, 13, 27, 49};
    receive(single, sizeof(single));
    assert(colors()[86].r == 13 && colors()[86].g == 27 && colors()[86].b == 49);
    memset(expected, 0, sizeof(expected));
    expected[0] = single[0]; expected[62] = OPENRGB_SUCCESS;
    expect_reply(expected);
    const uint8_t bulk[RAW_EPSIZE] = {OPENRGB_DIRECT_MODE_SET_LEDS, 2, 0, 11, 22, 33, 86, 44, 55, 66};
    unsigned before = sends;
    receive(bulk, sizeof(bulk));
    assert(sends == before);
    assert(colors()[0].r == 11 && colors()[0].g == 22 && colors()[0].b == 33);
    assert(colors()[86].r == 44 && colors()[86].g == 55 && colors()[86].b == 66);
    for (size_t i = 0; i < DRIVER_LED_TOTAL; ++i) {
        g_led_config.point[i].x = (uint8_t)(i * 2);
        g_led_config.point[i].y = (uint8_t)i;
        g_led_config.flags[i] = 4;
        g_led_config.matrix_co[i / MATRIX_COLS][i % MATRIX_COLS] = (uint8_t)i;
    }
    p[0] = OPENRGB_GET_LED_INFO; p[1] = 0; p[2] = 8;
    receive(p, sizeof(p));
    memset(expected, 0, sizeof(expected)); expected[0] = p[0];
    for (size_t i = 0; i < 8; ++i) {
        size_t offset = i * 7;
        expected[offset + 1] = (uint8_t)(i * 2);
        expected[offset + 2] = (uint8_t)i;
        expected[offset + 3] = 4;
#ifndef OPENRGB_DIRECT_MODE_UNBUFFERED
        expected[offset + 4] = colors()[i].r;
        expected[offset + 5] = colors()[i].g;
        expected[offset + 6] = colors()[i].b;
#endif
        expected[offset + 7] = (i < 3) ? (uint8_t)(4 + i) : 0;
    }
    expect_reply(expected);
}

#ifndef LEGACY_VALID_ONLY
static void malformed_packets(void) {
    unsigned before = sends;
    raw_hid_receive(NULL, 0);
    raw_hid_receive(NULL, 64);
    const uint8_t dummy[255] = {0};
    receive(dummy, 0); receive(dummy, 65); receive(dummy, 255);
    assert(sends == before);
    RGB saved[DRIVER_LED_TOTAL];
    memcpy(saved, colors(), sizeof(saved));
    unsigned changes_before = changes;
    const uint8_t commands[] = {OPENRGB_GET_LED_INFO, OPENRGB_SET_MODE, OPENRGB_DIRECT_MODE_SET_SINGLE_LED, OPENRGB_DIRECT_MODE_SET_LEDS};
    const uint8_t minimum[] = {3, 7, 5, 2};
    for (size_t c = 0; c < sizeof(commands); ++c) {
        uint8_t p[RAW_EPSIZE] = {0}; p[0] = commands[c];
        for (size_t length = 1; length < minimum[c]; ++length) {
            receive(p, length);
            if (commands[c] != OPENRGB_DIRECT_MODE_SET_LEDS) assert(reply[62] == OPENRGB_FAILURE);
            assert(changes == changes_before && memcmp(saved, colors(), sizeof(saved)) == 0);
        }
    }
    /* Every count at every length, then every index, including the wrapped range. */
    for (unsigned count = 0; count < 256; ++count) {
        uint8_t p[RAW_EPSIZE] = {OPENRGB_DIRECT_MODE_SET_LEDS, (uint8_t)count};
        for (size_t i = 0; i < 15; ++i) {
            p[2 + i * 4] = (uint8_t)i;
            p[3 + i * 4] = 123;
        }
        for (size_t length = 1; length <= RAW_EPSIZE; ++length) {
            memcpy(saved, colors(), sizeof(saved)); before = sends;
            receive(p, length);
            assert(sends == before);
            if (length < 2 || count > (length - 2) / 4) assert(memcmp(saved, colors(), sizeof(saved)) == 0);
        }
        p[0] = OPENRGB_GET_LED_INFO; p[1] = 254; p[2] = (uint8_t)count;
        receive(p, sizeof(p));
        if (count > 8) assert(reply[62] == OPENRGB_FAILURE);
        else for (unsigned i = 0; i < count; ++i) assert(reply[3 + i * 7] == OPENRGB_FAILURE && reply[7 + i * 7] == KC_NO);
    }
    for (unsigned index = 0; index < 256; ++index) {
        uint8_t p[RAW_EPSIZE] = {OPENRGB_DIRECT_MODE_SET_LEDS, 2, 0, 111, 112, 113, (uint8_t)index, 33, 44, 55};
        memcpy(saved, colors(), sizeof(saved)); receive(p, sizeof(p));
        if (index >= DRIVER_LED_TOTAL) assert(memcmp(saved, colors(), sizeof(saved)) == 0);
        p[0] = OPENRGB_DIRECT_MODE_SET_SINGLE_LED; p[1] = (uint8_t)index;
        memcpy(saved, colors(), sizeof(saved)); receive(p, sizeof(p));
        if (index >= DRIVER_LED_TOTAL) assert(reply[62] == OPENRGB_FAILURE && memcmp(saved, colors(), sizeof(saved)) == 0);
        p[0] = OPENRGB_GET_LED_INFO; p[1] = (uint8_t)index; p[2] = 8;
        receive(p, sizeof(p));
        for (unsigned i = 0; i < 8; ++i) if (index + i >= DRIVER_LED_TOTAL) assert(reply[3 + i * 7] == OPENRGB_FAILURE && reply[7 + i * 7] == KC_NO);
    }
    uint8_t invalid_mode[RAW_EPSIZE] = {OPENRGB_SET_MODE, 1, 2, 3, RGB_MATRIX_EFFECT_MAX, 4, 1};
    changes_before = changes; receive(invalid_mode, sizeof(invalid_mode));
    assert(changes == changes_before && reply[62] == OPENRGB_FAILURE);
    /* Deterministic random payloads and unknown opcodes, never device I/O. */
    uint32_t rng = 0x12345678;
    for (unsigned trial = 0; trial < 100000; ++trial) {
        uint8_t p[RAW_EPSIZE];
        for (size_t i = 0; i < sizeof(p); ++i) {
            rng ^= rng << 13; rng ^= rng >> 17; rng ^= rng << 5;
            p[i] = (uint8_t)rng;
        }
        receive(p, trial % (RAW_EPSIZE + 1));
    }
}
#endif

int main(void) {
    valid_packets();
#ifndef LEGACY_VALID_ONLY
#ifdef K8_BT_RGB_TX_LOAD
    assert(load_packets==2 && load_leds==3);
    unsigned packets=load_packets,leds=load_leds;
#endif
    malformed_packets();
#ifdef K8_BT_RGB_TX_LOAD
    /* Some malformed fixtures deliberately include valid boundary packets.
       A separate rejected batch must never change the accepted count. */
    uint8_t bad[RAW_EPSIZE]={OPENRGB_DIRECT_MODE_SET_LEDS,2,0,1,2,3,255,1,2,3};
    packets=load_packets;leds=load_leds;receive(bad,sizeof(bad));
    assert(load_packets==packets && load_leds==leds);
    bad[1]=0;receive(bad,sizeof(bad));assert(load_packets==packets);
#endif
#endif
    puts("OpenRGB checks passed");
    return 0;
}
