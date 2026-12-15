/* SPDX-License-Identifier: GPL-2.0-or-later
 * Stock 0xA67C/0xAAB8: slot-selected blue output and status planes.
 * Stock 0x1F4C/0x458A: Fn+B press/query/display/release.
 * Stock 0x194/0x3AA: Fn+S+O and idle policy. This implementation blanks
 * RGB only; matrix/PWM/SPI keep running. No unverified MCU/RF sleep writes.
 */
#include "runtime_feedback.h"
#include "rgb_matrix.h"
#include "timer.h"
#include "bt_state.h"
#include <string.h>
extern bt_state_t k8_bt_state;

enum { BLUETOOTH=1, AUTO_DISABLED=2, ASLEEP=4, BAT_HELD=8,
       BAT_WAIT=16, BAT_VALID=32, STATUS06=64, TEST_IDLE=128 };
enum { NONE, SELECT, PAIR, CONNECTED, DISCONNECTED, FAILURE, AUTO_ON, AUTO_OFF };
enum { KEY_S=1, KEY_O=2 };
#define IDLE_MS 600000u
#define TEST_IDLE_MS 10000u
static struct {
    uint32_t activity_at, pattern_at, battery_at, combo_at;
    uint8_t flags, pattern, slot, battery, last_status, combo_keys;
    bool combo_running, combo_fired;
} feedback;
_Static_assert(sizeof(feedback) <= 24, "feedback SRAM budget");

static bool fn_down(void) { return (layer_state & (1u << 1)) != 0; }
static void wake(uint32_t now) {
    feedback.flags &= ~(ASLEEP | TEST_IDLE);
    feedback.activity_at = now;
}
#ifdef K8_PROFILE_STORAGE
bool k8_feedback_sleep_disabled(void) { return (feedback.flags&AUTO_DISABLED)!=0; }
void k8_feedback_set_sleep_disabled(bool disabled) {
    if(disabled)feedback.flags|=AUTO_DISABLED;else feedback.flags&=~AUTO_DISABLED;
    wake(timer_read32());
}
#endif
static void pattern(uint8_t value, uint32_t now) {
    feedback.pattern = value; feedback.pattern_at = now;
}
static uint32_t pattern_duration(void) {
    switch (feedback.pattern) {
        case SELECT: return UINT32_MAX; /* Await a confirmed terminal event. */
        case PAIR: return 180000;
        case CONNECTED: return 3000;
        case DISCONNECTED: return 840;
        case FAILURE: return 2760;
        case AUTO_ON: case AUTO_OFF: return 750;
        default: return 0;
    }
}
void k8_feedback_init(uint32_t now) {
    memset(&feedback,0,sizeof(feedback)); feedback.activity_at = now; feedback.slot = 1;
}
void k8_feedback_context(bool bluetooth, bool idle, bool io_idle, uint8_t slot, uint32_t now) {
    if (bluetooth != !!(feedback.flags & BLUETOOTH)) {
        /* Do not carry battery indication, sleep, or a test across route changes. */
        feedback.flags &= AUTO_DISABLED;
        feedback.combo_running = feedback.combo_fired = false;
        /* A startup event may precede the first Bluetooth context. Reuse its
         * confirmed radio state rather than starting a stale connect blink. */
        uint8_t initial = k8_bt_state.radio == BT_RADIO_CONNECTED ? NONE :
                          k8_bt_state.radio == BT_RADIO_PAIRING ? PAIR : SELECT;
        wake(now); pattern(bluetooth ? initial : NONE, now);
        if (bluetooth) feedback.flags |= BLUETOOTH;
    }
    if (slot >= 1 && slot <= 3) feedback.slot = slot;
    if (!bluetooth) return;
    if (feedback.pattern && (uint32_t)(now-feedback.pattern_at) >= pattern_duration()) pattern(NONE,now);
    if ((feedback.flags & BAT_WAIT) && (uint32_t)(now-feedback.battery_at) >= 1000) feedback.flags &= ~BAT_WAIT;
    bool combo = fn_down() && feedback.combo_keys == (KEY_S|KEY_O);
    if (combo && !feedback.combo_running) {
        feedback.combo_running = true; feedback.combo_at = now; feedback.combo_fired = false;
    } else if (!combo) feedback.combo_running = feedback.combo_fired = false;
    if (combo && !feedback.combo_fired && (uint32_t)(now-feedback.combo_at) >= 3000) {
        feedback.combo_fired = true; feedback.flags ^= AUTO_DISABLED;
        wake(now); pattern(feedback.flags & AUTO_DISABLED ? AUTO_OFF : AUTO_ON,now);
    }
    /* Physical held keys, QMK reports, pending RX/TX and pairing prevent blanking.
     * No queue cancellation or report suppression is performed here. */
    if (!idle || feedback.pattern == PAIR) { wake(now); return; }
    if (io_idle && !(feedback.flags & AUTO_DISABLED) &&
        (uint32_t)(now-feedback.activity_at) >= ((feedback.flags & TEST_IDLE) ? TEST_IDLE_MS : IDLE_MS))
        feedback.flags |= ASLEEP;
}
void k8_feedback_slot(uint8_t slot) {
    if (!(feedback.flags & BLUETOOTH) || slot < 1 || slot > 3) return;
    feedback.slot = slot; wake(timer_read32()); pattern(SELECT,timer_read32());
}
void k8_feedback_event(const bt_event_t *event) {
    if (!(feedback.flags & BLUETOOTH)) return;
    uint32_t now = timer_read32();
    switch (event->kind) {
        case BT_EVENT_CONNECTED: wake(now); pattern(NONE,now); break;
        case BT_EVENT_PAIRING: wake(now); pattern(PAIR,now); break;
        case BT_EVENT_DISCONNECTED: case BT_EVENT_FAILURE: pattern(SELECT,now); break;
        case BT_EVENT_STATUS_RED: case BT_EVENT_STATUS_BLUE: case BT_EVENT_STATUS_GREEN:
            if ((feedback.flags & (BAT_HELD|BAT_WAIT)) == (BAT_HELD|BAT_WAIT) &&
                (uint32_t)(now-feedback.battery_at) < 1000) {
                feedback.battery = event->value;
                feedback.flags = (feedback.flags & ~BAT_WAIT) | BAT_VALID;
            }
            break;
        case BT_EVENT_STATUS_06:
            /* Stock P3.6 blinks here; PCB meaning/polarity is not established.
             * A software warning on Esc does not drive that GPIO. */
            feedback.flags |= STATUS06; feedback.last_status = event->value; break;
        case BT_EVENT_STATUS_CLEAR:
            feedback.flags &= ~STATUS06; feedback.last_status = event->value; break;
        case BT_EVENT_FORCE_SLEEP:
            /* Record the request; do not guess MCU/RF wake behaviour. */
            feedback.last_status = event->value; break;
        default: break;
    }
}
void k8_feedback_battery_requested(void) {
    if (!(feedback.flags & BLUETOOTH) || !(feedback.flags & BAT_HELD)) return;
    feedback.flags = (feedback.flags & ~BAT_VALID) | BAT_WAIT;
    feedback.battery = 0; feedback.battery_at = timer_read32();
}
bool k8_feedback_key(uint16_t key, keyrecord_t *record) {
    bool down = record->event.pressed;
    /* Wake before factory key translation or HID routing. Never consume the
     * first ordinary key. Its normal key-up is also preserved. */
    if (down) wake(timer_read32());
    uint8_t bit = key == KC_S ? KEY_S : key == KC_O ? KEY_O : 0;
    if (bit && !down && (feedback.combo_keys & bit)) { feedback.combo_keys &= ~bit; return false; }
    if (bit && down && fn_down() && (feedback.flags & BLUETOOTH)) { feedback.combo_keys |= bit; return false; }
    if (key == KC_B) {
        if (down && fn_down() && (feedback.flags & BLUETOOTH)) {
            feedback.flags = (feedback.flags & ~(BAT_VALID|BAT_WAIT)) | BAT_HELD;
            feedback.battery = 0;
        } else if (!down) feedback.flags &= ~(BAT_HELD|BAT_WAIT|BAT_VALID);
    }
    return true;
}
void k8_feedback_indicators(void) {
    if (!(feedback.flags & BLUETOOTH) || !rgb_matrix_is_enabled()) return;
    uint8_t value = rgb_matrix_get_val();
    if (feedback.flags & ASLEEP) { rgb_matrix_set_color_all(0,0,0); return; }
    if ((feedback.flags & (BAT_HELD|BAT_VALID)) == (BAT_HELD|BAT_VALID)) {
        rgb_matrix_set_color_all(feedback.battery == 1 ? value : 0,
                                 feedback.battery == 4 ? value : 0,
                                 feedback.battery == 2 ? value : 0);
        return;
    }
    uint32_t age = timer_read32()-feedback.pattern_at;
    if (feedback.pattern && age < pattern_duration()) {
        if (feedback.pattern == AUTO_ON || feedback.pattern == AUTO_OFF) {
            rgb_matrix_set_color_all(feedback.pattern == AUTO_OFF ? value : 0,
                                     feedback.pattern == AUTO_ON ? value : 0,0);
        } else {
            /* The renderer owns the other 86 LEDs. Never blank the frame for
             * a Bluetooth status: only the selected physical key may change.
             * When the overlay ends its next native render restores its colour. */
            uint32_t half = feedback.pattern == PAIR ? 125u : 500u;
            /* Actual ANSI mapping: matrix row1 col1/2/3 -> LED17/18/19. */
            uint8_t led = g_led_config.matrix_co[1][feedback.slot];
            if (led < DRIVER_LED_TOTAL) rgb_matrix_set_color(led,0,0,((age/half)&1u)?0:value);
        }
        return;
    }
    if ((feedback.flags & STATUS06) && ((timer_read32()/1000u)&1u) == 0) {
        uint8_t led = g_led_config.matrix_co[0][0];
        if (led < DRIVER_LED_TOTAL) rgb_matrix_set_color(led,value,0,0);
    }
}
bool k8_feedback_test_idle(uint32_t now, bool bluetooth, bool idle) {
    if (!bluetooth || !idle || !(feedback.flags & BLUETOOTH) || (feedback.flags & AUTO_DISABLED) ||
        feedback.pattern == PAIR || (feedback.flags & BAT_HELD)) return false;
    wake(now); feedback.flags |= TEST_IDLE; return true;
}
static void word(uint8_t *p, uint32_t v) { for (uint8_t i=0;i<4;++i) p[i]=v>>(8*i); }
void k8_feedback_diag(uint8_t payload[24]) {
    memset(payload,0,24); uint32_t now=timer_read32();
    word(payload,now); word(payload+4,now-feedback.activity_at);
    word(payload+8,feedback.flags & TEST_IDLE ? TEST_IDLE_MS : IDLE_MS);
    word(payload+12,now-feedback.pattern_at);
    payload[16]=feedback.flags;payload[17]=feedback.pattern;payload[18]=feedback.slot;
    payload[19]=feedback.battery;payload[20]=feedback.last_status;payload[21]=feedback.combo_keys;
    payload[22]=1;payload[23]=0x60;
}
