// esp-musicvisualizer: shows the music of a Sendspin server on an RGB LED strip.
#include <Arduino.h>
#include <WiFi.h>
#include <esp_system.h>

#include "applog.h"
#include "led_output.h"
#include "state.h"
#include "web_server.h"
#include "wifi_manager.h"

namespace {

// Why the chip started: a brown-out or a crash shows here when a board does not come up.
const char* resetReason() {
    switch (esp_reset_reason()) {
        case ESP_RST_POWERON: return "power on";
        case ESP_RST_SW: return "software restart";
        case ESP_RST_PANIC: return "crash (panic)";
        case ESP_RST_INT_WDT: return "interrupt watchdog";
        case ESP_RST_TASK_WDT: return "task watchdog";
        case ESP_RST_WDT: return "watchdog";
        case ESP_RST_BROWNOUT: return "brown-out (the supply is too weak)";
        case ESP_RST_DEEPSLEEP: return "deep sleep";
        case ESP_RST_EXT: return "reset pin";
        default: return "other";
    }
}

// A line every few seconds: a monitor that is opened after the start (the USB port of a C3 appears late) shows what the device is doing.
void status() {
    static uint32_t last = 0, lastLogged = 0;
    if (millis() - last < 5000) return;
    last = millis();
    char line[160];
    snprintf(line, sizeof line, "up %lu s, heap %u, tx %.1f dBm, %s, %s%s", (unsigned long)(millis() / 1000), (unsigned)ESP.getFreeHeap(),
             (double)WiFi.getTxPower() / 4.0,
             wifi_manager::accessPointActive() ? "setup network" : (wifi_manager::online() ? "on the network" : "connecting"),
             wifi_manager::accessPointActive() ? wifi_manager::accessPointName().c_str() : wifi_manager::ip().c_str(),
             wifi_manager::accessPointActive() ? " (open, 2.4 GHz)" : "");
    if (lastLogged == 0 || millis() - lastLogged >= 60000) {  // the serial port gets it every 5 seconds, the log (the web UI) once a minute
        lastLogged = millis();
        applog::print("%s", line);
    } else {
        applog::printSerial("%s", line);
    }
}

}  // namespace

void setup() {
    Serial.begin(115200);
    delay(100);
    Serial.println();
    applog::begin();
    applog::print("esp-musicvisualizer " FW_VERSION);
    applog::print("started after: %s", resetReason());
    state::init();
    applog::print("settings loaded");
    led_output::start();
    applog::print("LED task started");
    wifi_manager::begin();
    applog::print("Wi-Fi started");
    web_server::begin();
    applog::print("setup done");
}

void loop() {
    wifi_manager::loop();
    web_server::loop();
    status();
    delay(2);
}
