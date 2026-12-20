#pragma once
#include "quantum.h"
/* Host-test view of QMK's report state used by the K8 routing layer. */
extern report_keyboard_t *keyboard_report;
bool has_anykey(report_keyboard_t *report);
uint8_t get_mods(void);
uint8_t get_weak_mods(void);
