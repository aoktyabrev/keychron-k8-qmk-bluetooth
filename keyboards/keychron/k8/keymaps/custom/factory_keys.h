/* SPDX-License-Identifier: GPL-2.0-or-later */
#pragma once
#include "quantum.h"
bool k8_factory_process(uint16_t keycode, keyrecord_t *record);
void k8_factory_task(void);
void k8_factory_status(uint8_t code);
void k8_factory_indicators(void);
bool k8_factory_idle(void);
#ifdef K8_PROFILE_STORAGE
bool k8_factory_effect_locked(void);
void k8_factory_set_effect_locked(bool locked);
#endif
