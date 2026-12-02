// Default neutral USB identification
// Override values by creating config.local.h with your own defines
// config.local.h is included first (if present) so its values win.

#ifndef CONFIG_H
#define CONFIG_H

// Include local override first, if it exists
#ifdef __has_include
#if __has_include("config.local.h")
#include "config.local.h"
#endif
#endif

// --- USB descriptor overrides ---
#ifndef USB_VID
#define USB_VID 0x1209
#endif
#ifndef USB_PID
#define USB_PID 0x0001
#endif
#ifndef USB_MANUFACTURER
#define USB_MANUFACTURER "Generic"
#endif
#ifndef USB_PRODUCT
#define USB_PRODUCT "USB Optical Mouse"
#endif

#endif
