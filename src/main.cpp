// esp-musicvisualizer: shows the music of a Sendspin server on an RGB LED strip.
#include <Arduino.h>

#include "led_output.h"
#include "pairing.h"
#include "state.h"
#include "web_server.h"
#include "wifi_manager.h"

void setup() {
    Serial.begin(115200);
    delay(100);
    Serial.println();
    Serial.println("esp-musicvisualizer " FW_VERSION);
    state::init();
    pairing::begin();
    led_output::start();
    wifi_manager::begin();
    web_server::begin();
}

void loop() {
    wifi_manager::loop();
    web_server::loop();
    delay(2);
}
