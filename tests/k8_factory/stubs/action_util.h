/* SPDX-License-Identifier: GPL-2.0-or-later */
#pragma once
#include "quantum.h"
extern report_keyboard_t *keyboard_report;
uint8_t has_anykey(report_keyboard_t *r);
uint8_t get_mods(void);
uint8_t get_weak_mods(void);
