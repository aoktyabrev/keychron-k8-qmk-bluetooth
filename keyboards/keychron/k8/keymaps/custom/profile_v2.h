/* SPDX-License-Identifier: GPL-2.0-or-later */
#pragma once
#include "profile_storage.h"
/* Profile record codec (format v2). Pure serialization; I/O is in
 * profile_journal.c. All RGB/UI settings belong to the explicitly saved profile.
 * A shared active-slot journal selects which full record to restore on boot. */
enum { PROFILE_V2_VERSION=2, PROFILE_V2_MODE_MAX=41,
       PROFILE_V2_RGB_ENABLED=1, PROFILE_V2_EFFECT_LOCKED=2, PROFILE_V2_SLEEP_DISABLED=4 };
typedef struct {
    uint32_t generation;
    uint8_t slot,brightness,hue,saturation,speed,mode,flags;
} profile_v2_info_t;
_Static_assert(PROFILE_COLORS_OFFSET+PROFILE_LED_COUNT*3==277,"settings offset changed");
_Static_assert(sizeof(profile_v2_info_t)<=12,"profile settings index budget");
bool profile_v2_encode(profile_record_t *out,const RGB colors[PROFILE_LED_COUNT],const profile_v2_info_t *info);
bool profile_v2_validate(const profile_record_t *record);
bool profile_v2_decode(const profile_record_t *record,RGB colors[PROFILE_LED_COUNT],profile_v2_info_t *info);
