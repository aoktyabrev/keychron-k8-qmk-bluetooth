/* SPDX-License-Identifier: GPL-2.0-or-later */
#pragma once
#include "profile_journal.h"
typedef struct {
    uint32_t spi_ctrl,spi_ie,gpio_mode,gpio_cfg,timer_ctrl,timer_mctrl,nvic;
    bool open;
} profile_session_t;
bool k8_profile_keys_up(void);
bool k8_profile_cable(void);
bool k8_profile_session_begin(profile_session_t *session);
void k8_profile_session_end(profile_session_t *session);
stock_pg_result_t k8_profile_replace(void *context,uint32_t address,const uint32_t page[16]);
uint32_t k8_profile_read(uint32_t address);
