/* SPDX-License-Identifier: GPL-2.0-or-later */
#pragma once
#include "quantum.h"
void k8_profiles_init(void);
bool k8_profiles_process(uint16_t key,keyrecord_t *record);
void k8_profiles_task(void);
void k8_profiles_indicators(void);
