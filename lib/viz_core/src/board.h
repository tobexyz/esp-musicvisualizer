// The pins that depend on the chip. The PlatformIO environment of a chip sets the flag (-DVIZ_CHIP_ESP32C3 for the C3); no flag is the
// classic ESP32 and the ESP32-S3.
#pragma once

#if defined(VIZ_CHIP_ESP32C3)
// The C3 has GPIO 0 to 21. 12 to 17 are the flash of the modules, 18 and 19 the USB, 2, 8 and 9 decide how it starts (9 is the BOOT button).
#define VIZ_DEFAULT_LED_PIN 4  // free on the C3 Super Mini and on the C3 DevKitM-1
#define VIZ_BUTTON_PIN 9       // the BOOT button of the C3 boards
#else
#define VIZ_DEFAULT_LED_PIN 16  // free on a WROOM-32 (on a WROVER the PSRAM uses it)
#define VIZ_BUTTON_PIN 0        // the BOOT button of the ESP32 and ESP32-S3 development boards
#endif
