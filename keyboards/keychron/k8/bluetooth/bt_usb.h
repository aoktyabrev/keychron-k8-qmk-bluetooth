/* SPDX-License-Identifier: GPL-2.0-or-later */
#pragma once
#include <stdbool.h>
/* USB power adapter for the Cable route (bt_usb.c); host tests provide fakes. */
bool k8_usb_suspended(void);      /* host suspended the bus */
bool k8_usb_wakeup_allowed(void); /* host enabled DEVICE_REMOTE_WAKEUP */
void k8_usb_sleep(void);          /* QMK suspend actions: RGB off, LEDs off */
void k8_usb_resume(void);         /* QMK resume actions */
void k8_usb_wakeup(void);         /* signal remote wakeup, then restart USB */
