/* SPDX-License-Identifier: GPL-2.0-or-later */
#include "rgb_profiles.h"
#include "profile_session.h"
#include "rgb_matrix.h"
#include "openrgb.h"
#include "factory_keys.h"
#include "bluetooth.h"
#include "runtime_feedback.h"
#include "timer.h"
#include "action_util.h"
#include "bt_debug.h"
#include <string.h>

/* Stored profiles and util/k8_rgb_schemes.py address OpenRGB Direct as the
 * last effect; adding or removing an effect must update the record format. */
_Static_assert((int)RGB_MATRIX_EFFECT_MAX - 1 == (int)PROFILE_V2_MODE_MAX, "profile mode range");
_Static_assert((int)RGB_MATRIX_OPENRGB_DIRECT == (int)PROFILE_V2_MODE_MAX, "Direct mode index");

static profile_journal_t journal;
static profile_record_t scratch;
/* pending: 0x80 request, 0x40 save, 0x20 reset, bits 0..1 slot.
 * held: bits 0..3 Fn+4..7, UI_RESET_HELD for Fn+Shift+Esc. */
enum { UI_PENDING=0x80u, UI_SAVE=0x40u, UI_RESET=0x20u, UI_RESET_HELD=0x10u, UI_RESET_HOLD_MS=3000u };
static struct {
    uint32_t requested_at,indication_at;
    uint8_t held,save_held,pending,active,indication;
    bool fault;
} ui;
_Static_assert(sizeof(ui)<=16,"profile UI SRAM budget");
static profile_journal_io_t io={k8_profile_read,k8_profile_replace,0};
static void indicate(uint8_t value) {ui.indication=value;ui.indication_at=timer_read32();bt_debug_event(14,value);}
static bool apply(uint8_t slot) {
    profile_v2_info_t settings;
    if(!profile_journal_load(&journal,&io,slot,&scratch) ||
       !profile_v2_decode(&scratch,g_openrgb_direct_mode_colors,&settings))return false;
    /* QMK ignores sethsv while disabled. Enable in foreground before applying
     * settings, then restore the saved state before any RGB task runs. */
    rgb_matrix_enable_noeeprom();
    rgb_matrix_sethsv_noeeprom(settings.hue,settings.saturation,settings.brightness);
    rgb_matrix_set_speed_noeeprom(settings.speed);rgb_matrix_mode_noeeprom(settings.mode);
    if(settings.flags&PROFILE_V2_RGB_ENABLED)rgb_matrix_enable_noeeprom();else rgb_matrix_disable_noeeprom();
    k8_factory_set_effect_locked((settings.flags&PROFILE_V2_EFFECT_LOCKED)!=0);
    k8_feedback_set_sleep_disabled((settings.flags&PROFILE_V2_SLEEP_DISABLED)!=0);
    ui.active=slot;return true;
}
void k8_profiles_init(void) {
    memset(&ui,0,sizeof(ui));io.context=0;
    ui.active=255;
    if(!profile_journal_mount(&journal,&io,&scratch)){ui.fault=true;return;}
    if(journal.active!=255 && !apply(journal.active))ui.fault=true;
}
/* Fn+Shift+Esc held for 3 s, then released: erase every stored profile.
 * Cable only, like Save; the recovery path when the profile area is unusable. */
static bool reset_key(keyrecord_t *record) {
    if(record->event.pressed) {
        if(!k8_fn_held() || !(get_mods()&MOD_MASK_SHIFT))return true;
        ui.held|=UI_RESET_HELD;ui.requested_at=timer_read32();return false;
    }
    if(!(ui.held&UI_RESET_HELD))return true;
    ui.held&=~UI_RESET_HELD;
    if((uint32_t)(timer_read32()-ui.requested_at)<UI_RESET_HOLD_MS || ui.pending){indicate(2);return false;}
    ui.pending=UI_PENDING|UI_RESET;ui.requested_at=timer_read32();return false;
}
bool k8_profiles_process(uint16_t key,keyrecord_t *record) {
    if(key==KC_ESC)return reset_key(record);
    if(key<KC_4 || key>KC_7)return true;
    uint8_t slot=key-KC_4,bit=1u<<slot;
    if(record->event.pressed && (ui.held&bit))return false;
    if(record->event.pressed && k8_fn_held()) {
        ui.held|=bit;
        if(get_mods()&MOD_MASK_SHIFT)ui.save_held|=bit;else ui.save_held&=~bit;
        return false;
    }
    if(!record->event.pressed && (ui.held&bit)) {
        ui.held&=~bit;
        if(ui.pending){indicate(2);return false;}
        ui.pending=UI_PENDING|slot|((ui.save_held&bit)?UI_SAVE:0);
        ui.requested_at=timer_read32();return false;
    }
    return true;
}
static bool capture(uint8_t slot) {
    profile_v2_info_t settings={.generation=journal.mask?journal.newest+1:0,.slot=slot,
        .brightness=rgb_matrix_get_val(),.hue=rgb_matrix_get_hue(),.saturation=rgb_matrix_get_sat(),
        .speed=rgb_matrix_get_speed(),.mode=rgb_matrix_get_mode(),
        .flags=(rgb_matrix_is_enabled()?PROFILE_V2_RGB_ENABLED:0) |
               (k8_factory_effect_locked()?PROFILE_V2_EFFECT_LOCKED:0) |
               (k8_feedback_sleep_disabled()?PROFILE_V2_SLEEP_DISABLED:0)};
    return profile_v2_encode(&scratch,g_openrgb_direct_mode_colors,&settings);
}
void k8_profiles_task(void) {
    if(!ui.pending)return;
    if((uint32_t)(timer_read32()-ui.requested_at)>3000){ui.pending=0;indicate(2);return;}
    if(!k8_profile_keys_up())return;
    uint8_t slot=ui.pending&3u;bool save=(ui.pending&UI_SAVE)!=0,reset=(ui.pending&UI_RESET)!=0;ui.pending=0;
    if(reset) {
        /* Works on a faulted or unmountable area too; colours stay as shown. */
        profile_session_t session;
        if(!k8_profile_cable() || !k8_profile_session_begin(&session)){indicate(2);return;}
        io.context=&session;
        bool ok=profile_journal_reset(&journal,&io,&scratch);
        k8_profile_session_end(&session);io.context=0;
        if(!ok){ui.fault=true;profile_journal_mount(&journal,&io,&scratch);indicate(2);return;}
        ui.fault=false;ui.active=255;indicate(1);return;
    }
    if(!journal.mounted){indicate(2);return;}
    if(!save) {
        if(!apply(slot)){indicate(2);return;}
        /* BT selection is deliberately volatile: no battery/active-SPI writes. */
        if(!k8_profile_cable() || ui.fault){indicate(3);return;}
        if(profile_journal_is_active(&journal,slot)){indicate(1);return;}
    } else {
        if(!k8_profile_cable() || ui.fault){indicate(2);return;}
        if(!capture(slot)){indicate(2);return;}
        if(profile_journal_same(&journal,&io,&scratch) && profile_journal_is_active(&journal,slot)){ui.active=slot;indicate(1);return;}
    }
    profile_session_t session;
    if(!k8_profile_session_begin(&session)){indicate(2);return;}
    io.context=&session;
    bool ok=save?profile_journal_save(&journal,&io,&scratch):profile_journal_select(&journal,&io,slot);
    k8_profile_session_end(&session);io.context=0;
    if(ok){ui.active=slot;indicate(1);}
    else {
        /* Never retry a page or auto-save after an error. Further writes need
         * a reboot or the reset chord; read-only mount recovers any fully
         * sealed record. */
        ui.fault=true;profile_journal_mount(&journal,&io,&scratch);indicate(2);
    }
}
void k8_profiles_indicators(void) {
    if(!ui.indication || !rgb_matrix_is_enabled())return;
    if((uint32_t)(timer_read32()-ui.indication_at)>=350){ui.indication=0;return;}
    uint8_t value=rgb_matrix_get_val();
    rgb_matrix_set_color_all(ui.indication==2?value:0,ui.indication==1?value:0,ui.indication==3?value:0);
}
