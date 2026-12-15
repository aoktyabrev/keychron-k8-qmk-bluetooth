/* SPDX-License-Identifier: GPL-2.0-or-later
 * K8 v1.07: remapper 0x27F2, key handler 0x294A, consumer table 0x67F2.
 * Runtime preferences are RAM only. No Cypress configuration/reset commands.
 */
#include "factory_keys.h"
#include "bluetooth.h"
#include "rgb_matrix.h"
#include "host.h"
#include "timer.h"

enum { DIM = 0xF000, BRIGHT, LIGHT, LIGHT_FN, LAUNCHPAD };
enum { X = 1, L = 2, K = 4, C = 8 };
/* Twelve F keys, screenshot, assistant, lamp, and six local RGB controls. */
static uint16_t held[21];
static uint8_t combo_keys, combo_kind, own_mods, battery_code;
static bool combo_fired, win_media, mac_fkeys, effect_locked, battery_waiting, lamp_consumed;
static uint32_t combo_at, battery_at;
#ifdef K8_PROFILE_STORAGE
bool k8_factory_effect_locked(void) { return effect_locked; }
void k8_factory_set_effect_locked(bool locked) { effect_locked=locked; }
#endif

static bool fn_down(void) { return (layer_state & (1u << 1)) != 0; }
static uint8_t combo_bit(uint16_t key) {
    switch (key) { case KC_X: return X; case KC_L: return L; case KC_K: return K; case KC_C: return C; }
    return 0;
}
static int8_t key_slot(uint16_t key) {
    if (key >= KC_F1 && key <= KC_F12) return key - KC_F1;
    switch (key) {
        case KC_PSCR: return 12; case KC_SLCK: return 13; case KC_PAUS: return 14;
        case KC_UP: return 15; case KC_DOWN: return 16;
        case KC_LEFT: return 17; case KC_RGHT: return 18;
        case KC_MINS: return 19; case KC_EQL: return 20;
    }
    return -1;
}
static uint16_t f_action(uint8_t index, bool fn, bool mac) {
    bool media = mac ? !fn : (fn != win_media);
    if (mac && (index == 4 || index == 5) && mac_fkeys) media = !media;
    if (!media) return KC_F1 + index;
    switch (index) {
        case 0: return KC_BRID; case 1: return KC_BRIU;
        /* Stock Win 0x9E/0x9F -> GUI+Tab/GUI+E at 0x294A.
         * Mac uses standard Mission Control shortcut / Consumer Show All Apps;
         * no Apple vendor Fn interface is added to the USB descriptors. */
        case 2: return mac ? LCTL(KC_UP) : LGUI(KC_TAB);
        case 3: return mac ? LAUNCHPAD : LGUI(KC_E);
        case 4: return DIM; case 5: return BRIGHT;
        case 6: return KC_MPRV; case 7: return KC_MPLY; case 8: return KC_MNXT;
        case 9: return KC_MUTE; case 10: return KC_VOLD; default: return KC_VOLU;
    }
}
static void update_mods(void) {
    uint8_t mods = 0;
    for (uint8_t i = 0; i < 21; ++i)
        if ((held[i] >> 8) > 0 && (held[i] >> 8) < 0x20) mods |= held[i] >> 8;
    set_weak_mods((get_weak_mods() & ~own_mods) | mods);
    own_mods = mods;
}
static void action(uint16_t code, bool down) {
    update_mods();
    switch (code) {
        case DIM: if (down) rgb_matrix_decrease_val_noeeprom(); break;
        case BRIGHT: if (down) rgb_matrix_increase_val_noeeprom(); break;
        case LIGHT:
            if (!down && !effect_locked) rgb_matrix_step_noeeprom();
            break;
        case LIGHT_FN:
            if (!down && !lamp_consumed) rgb_matrix_toggle_noeeprom();
            break;
        case LAUNCHPAD: host_consumer_send(down ? 0x02A0 : 0); break;
        default:
            /* Chord modifiers are recomputed from all held actions so releasing
             * one chord does not release a modifier owned by another chord. */
            if (code < DIM) {
                if (down) register_code((uint8_t)code); else unregister_code((uint8_t)code);
            }
    }
}
bool k8_factory_process(uint16_t key, keyrecord_t *record) {
    /* QMK clears weak modifiers before every physical key-down. */
    update_mods();
    bool down = record->event.pressed, fn = fn_down(), mac = k8_bt_is_mac();
    uint8_t bit = combo_bit(key);
    if (bit && !down && (combo_keys & bit)) { combo_keys &= ~bit; return false; }
    if (bit && down && fn) { combo_keys |= bit; return false; }
    if (key == KC_B && fn && down) { battery_waiting = true; battery_at = timer_read32(); battery_code = 0; }
    int8_t slot = key_slot(key);
    if (slot < 0) return true;
    /* Releases use the action chosen at press, even if Fn was released first. */
    if (!down && held[(uint8_t)slot]) {
        uint16_t code = held[(uint8_t)slot]; held[(uint8_t)slot] = 0;
        action(code, false); return false;
    }
    if (!down || held[(uint8_t)slot]) return !down;
    uint16_t code = 0;
    if (slot < 12) code = f_action(slot, fn, mac);
    else if (slot == 12) code = mac && !fn ? LALT(LSFT(KC_4)) : KC_PSCR;
    /* Manual p.7: configure Siri to Command+C; OS availability is host policy.
     * Mac raw Alt is mapped to Command once by the common host adapter. */
    else if (slot == 13) code = fn ? KC_SLCK : (mac ? LALT(KC_C) : LGUI(KC_C));
    else if (slot == 14) code = fn ? LIGHT_FN : LIGHT;
    else if (fn) {
        /* These local controls have no key-up report; retain a nonzero marker. */
        code = LIGHT + 8;
        if (slot == 15) rgb_matrix_increase_val_noeeprom();
        if (slot == 16) rgb_matrix_decrease_val_noeeprom();
        if (slot == 17) rgb_matrix_decrease_hue_noeeprom();
        if (slot == 18) rgb_matrix_increase_hue_noeeprom();
        if (slot == 19) rgb_matrix_decrease_speed_noeeprom();
        if (slot == 20) rgb_matrix_increase_speed_noeeprom();
    }
    if (!code) return true;
    if (code == LIGHT_FN) lamp_consumed = false;
    held[(uint8_t)slot] = code; action(code, true); return false;
}
void k8_factory_task(void) {
    uint32_t now = timer_read32();
    uint8_t kind = 0;
    if (fn_down()) {
        if ((combo_keys & L) && held[14] == LIGHT_FN) kind = 1;
        else if (!k8_bt_is_mac() && (combo_keys & (X | L)) == (X | L)) kind = 2;
        else if (k8_bt_is_mac() && (combo_keys & (K | C)) == (K | C)) kind = 3;
    }
    if (kind != combo_kind) { combo_kind = kind; combo_at = now; combo_fired = false; }
    if (kind && !combo_fired && (uint32_t)(now - combo_at) >= 3000) {
        combo_fired = true;
        if (kind == 1) { effect_locked = !effect_locked; lamp_consumed = true; }
        if (kind == 2) win_media = !win_media;
        if (kind == 3) mac_fkeys = !mac_fkeys;
    }
    if ((uint32_t)(now - battery_at) >= 1000) { battery_waiting = false; battery_code = 0; }
}
void k8_factory_status(uint8_t code) {
    if (battery_waiting && (uint32_t)(timer_read32() - battery_at) < 1000 && (code == 1 || code == 2 || code == 4)) {
        battery_code = code; battery_waiting = false; battery_at = timer_read32();
    }
}
void k8_factory_indicators(void) {
    if (battery_code && rgb_matrix_is_enabled()) {
        uint8_t level = rgb_matrix_get_val();
        rgb_matrix_set_color_all(battery_code == 1 ? level : 0, battery_code == 4 ? level : 0, battery_code == 2 ? level : 0);
    }
}

bool k8_factory_idle(void) {
    for (uint8_t i = 0; i < 21; ++i) if (held[i]) return false;
    return combo_keys == 0;
}
