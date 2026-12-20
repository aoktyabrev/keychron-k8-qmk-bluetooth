/* SPDX-License-Identifier: GPL-2.0-or-later
 * Weak host-test stand-ins for modules next to the Bluetooth layer. A test
 * that needs scripted behaviour defines the same symbol strongly. */
#include <stdbool.h>
#include <stdint.h>
#include "quantum.h"
#include "action_util.h"
#include "bt_protocol.h"
#define WEAK __attribute__((weak))
static report_keyboard_t neutral_report;
WEAK report_keyboard_t *keyboard_report = &neutral_report;
WEAK bool has_anykey(report_keyboard_t *r) { (void)r; return false; }
WEAK uint8_t get_mods(void) { return 0; }
WEAK uint8_t get_weak_mods(void) { return 0; }
WEAK bool k8_factory_idle(void) { return true; }
WEAK void k8_feedback_init(uint32_t t) { (void)t; }
WEAK void k8_feedback_event(const bt_event_t *e) { (void)e; }
WEAK void k8_feedback_slot(uint8_t s) { (void)s; }
WEAK void k8_feedback_battery_requested(void) {}
WEAK void k8_feedback_context(bool b, bool i, bool io, uint8_t s, uint32_t t) { (void)b; (void)i; (void)io; (void)s; (void)t; }
WEAK void bt_rgb_boot_init(void) {}
WEAK bool k8_usb_suspended(void) { return false; }
WEAK bool k8_usb_wakeup_allowed(void) { return false; }
WEAK void k8_usb_sleep(void) {}
WEAK void k8_usb_resume(void) {}
WEAK void k8_usb_wakeup(void) {}
WEAK void bt_stack_probe_init(void) {}
WEAK void bt_stack_probe_step(void) {}
WEAK uint32_t bt_stack_probe_sweeps(void) { return 1; }
WEAK uint16_t bt_stack_probe_unused(uint8_t bank) { return bank ? 1024 : 512; }
