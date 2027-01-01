#include "viz_board.h"
#include "check.h"
#include "settings.h"

// The classic ESP32 and the ESP32-S3 (every build that is not the C3): the strip on GPIO 16, the BOOT button on GPIO 0.

TEST(a_build_without_a_chip_flag_keeps_the_classic_pins) {
    CHECK_EQ(VIZ_DEFAULT_LED_PIN, 16);
    CHECK_EQ(VIZ_BUTTON_PIN, 0);
    CHECK_EQ(sp::Settings().ledPin, VIZ_DEFAULT_LED_PIN);
}

TEST(the_default_pin_is_one_the_settings_accept) {
    sp::Settings s;
    CHECK(s.ledPin >= 0 && s.ledPin <= 39);
}
