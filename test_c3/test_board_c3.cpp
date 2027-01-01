// The pins of a build for the ESP32-C3 (-DVIZ_CHIP_ESP32C3, set by the PlatformIO environments esp32-c3 and esp32-c3-supermini).
#include "viz_board.h"
#include "check.h"
#include "settings.h"

static bool flashPin(int pin) { return pin >= 12 && pin <= 17; }   // the SPI flash of the C3 modules
static bool usbPin(int pin) { return pin == 18 || pin == 19; }      // the USB of the chip
static bool bootPin(int pin) { return pin == 2 || pin == 8 || pin == 9; }  // the pins that decide how the chip starts

TEST(the_c3_strip_pin_is_a_pin_that_exists_and_is_free) {
    CHECK_EQ(VIZ_DEFAULT_LED_PIN, 4);
    CHECK(VIZ_DEFAULT_LED_PIN >= 0 && VIZ_DEFAULT_LED_PIN <= 21);
    CHECK(!flashPin(VIZ_DEFAULT_LED_PIN));
    CHECK(!usbPin(VIZ_DEFAULT_LED_PIN));
    CHECK(!bootPin(VIZ_DEFAULT_LED_PIN));
    CHECK_EQ(sp::Settings().ledPin, VIZ_DEFAULT_LED_PIN);
}

TEST(the_c3_boot_button_is_gpio_9_and_not_the_strip) {
    CHECK_EQ(VIZ_BUTTON_PIN, 9);
    CHECK(VIZ_BUTTON_PIN != VIZ_DEFAULT_LED_PIN);
}
