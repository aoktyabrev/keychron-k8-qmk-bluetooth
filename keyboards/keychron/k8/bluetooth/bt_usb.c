/* SPDX-License-Identifier: GPL-2.0-or-later
 * Copyright 2026 Artem Oktyabrev
 *
 * Cable-mode USB suspend and remote wakeup without QMK's blocking suspend loop
 * (NO_USB_STARTUP_CHECK keeps the Bluetooth service running). Same actions as
 * tmk_core/protocol/chibios/chibios.c protocol_pre_task, done non-blocking.
 */
#include "bt_usb.h"
#include "hal.h"
#include "usb_main.h"
#include "suspend.h"

bool k8_usb_suspended(void) { return USB_DRIVER.state == USB_SUSPENDED; }
bool k8_usb_wakeup_allowed(void) { return (USB_DRIVER.status & 2u) != 0; }
void k8_usb_sleep(void) { suspend_power_down_quantum(); }
void k8_usb_resume(void) { suspend_wakeup_init_quantum(); }
void k8_usb_wakeup(void) {
    usbWakeupHost(&USB_DRIVER);
    restart_usb_driver(&USB_DRIVER);
}
