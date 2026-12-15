#pragma once
#include "quantum.h"
typedef struct { unsigned state; } USBDriver;
extern USBDriver usb;
#define USB_DRIVER usb
#define USB_ACTIVE 4
