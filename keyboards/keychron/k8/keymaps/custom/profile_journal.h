/* SPDX-License-Identifier: GPL-2.0-or-later */
#pragma once
#include "profile_sealed.h"
typedef struct {
    uint32_t generation[4], newest, meta_generation;
    uint8_t position[4], mask, active, newest_position, meta_position;
    bool mounted;
} profile_journal_t;
typedef struct {
    uint32_t (*read)(uint32_t address);
    profile_replace_fn replace;
    void *context;
} profile_journal_io_t;
enum { PROFILE_JOURNAL_NONE=255 };
_Static_assert(sizeof(profile_journal_t)<=36,"profile index SRAM budget");
bool profile_journal_mount(profile_journal_t *, const profile_journal_io_t *, profile_record_t *scratch);
bool profile_journal_load(const profile_journal_t *, const profile_journal_io_t *, uint8_t slot, profile_record_t *out);
bool profile_journal_same(const profile_journal_t *, const profile_journal_io_t *, profile_record_t *record);
bool profile_journal_save(profile_journal_t *, const profile_journal_io_t *, profile_record_t *record);
bool profile_journal_select(profile_journal_t *, const profile_journal_io_t *, uint8_t slot);
