#pragma once
#include "quantum.h"
extern report_keyboard_t *keyboard_report;
uint8_t get_mods(void);
uint8_t get_weak_mods(void);
static inline bool has_anykey(const report_keyboard_t *r) { for(unsigned i=0;i<6;++i)if(r->keys[i])return true;return false; }
