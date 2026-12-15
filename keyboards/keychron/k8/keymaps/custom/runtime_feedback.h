/* SPDX-License-Identifier: GPL-2.0-or-later */
#pragma once
#include "quantum.h"
#include "bt_protocol.h"
void k8_feedback_init(uint32_t now);
void k8_feedback_context(bool bluetooth, bool idle, bool io_idle, uint8_t slot, uint32_t now);
void k8_feedback_event(const bt_event_t *event);
void k8_feedback_slot(uint8_t slot);
void k8_feedback_battery_requested(void);
bool k8_feedback_key(uint16_t key, keyrecord_t *record);
void k8_feedback_indicators(void);
void k8_feedback_diag(uint8_t payload[24]);
bool k8_feedback_test_idle(uint32_t now, bool bluetooth, bool idle);
#ifdef K8_PROFILE_STORAGE
bool k8_feedback_sleep_disabled(void);
void k8_feedback_set_sleep_disabled(bool disabled);
#endif
