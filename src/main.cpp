// esp-musicvisualizer: shows the music of a Sendspin server on an RGB LED strip.
#include <Arduino.h>
#include <ESPmDNS.h>
#include <WiFi.h>
#include <esp_system.h>

#include "event_log.h"
#include "kit_config.h"
#include "led_output.h"
#include "pairing.h"  // esp-sendspin-device
#include "sendspin_server.h"
#include "state.h"
#include "web_server.h"
#include "wifi_manager.h"

namespace {

// What the visualizer tells esp-device-kit: its names, its settings and the parts of Wi-Fi that are its own (the mDNS service of the Sendspin listener and the listener).
// The namespace of the store stays "musicviz", so that the stored settings, the network, the key and the pairings survive the move to the kit.
const char* const kResetKeys[] = {"settings", nullptr};

void configureKit() {
    kit::Config config;
    config.productName = "Music Visualizer";
    config.defaultHostName = "esp-musicvisualizer";
    config.accessPointPrefix = "Visualizer";
    config.storeNamespace = "musicviz";
    config.resetKeys = kResetKeys;
#ifdef VIZ_WIFI_TX_POWER
    config.wifiTxPower = (int)VIZ_WIFI_TX_POWER;  // a board with a weak radio (the ESP32-C3 Super Mini clones): the kit switches the radio on at this power
#endif
    kit::Hooks hooks;
    hooks.deviceName = [] { return state::settings().deviceName; };
    hooks.webPassword = [] { return state::settings().webPassword; };
    hooks.resetSettings = [] {
        state::resetSettings();
        sendspin_device::pairing::factoryReset();  // the pairings go; the pairing key, the code and the identity stay
    };
    hooks.buttonReleased = [](uint32_t heldMs) { sendspin_device::pairing::buttonReleased(heldMs); };  // BOOT held for 2 s: the pairing window
    hooks.onMdnsStarted = [] {
        MDNS.addService("sendspin", "tcp", sendspin_server::kPort);
        MDNS.addServiceTxt("sendspin", "tcp", "path", sendspin_server::kPath);
        MDNS.addServiceTxt("sendspin", "tcp", "name", state::settings().deviceName.c_str());
    };
    hooks.onNetworkReady = [] { sendspin_server::start(); };
    kit::begin(config, hooks);
}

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
// The serial port gets it every 5 seconds, the log (the web UI) once a minute.
void status() {
    static uint32_t last = 0, lastLogged = 0;
    if (millis() - last < 5000) return;
    last = millis();
    const bool ap = wifi_manager::accessPointActive();
    const String where = ap ? wifi_manager::accessPointName() : wifi_manager::ip();
    const char* state = ap ? "setup network" : (wifi_manager::online() ? "on the network" : "connecting");
    if (lastLogged == 0 || millis() - lastLogged >= 60000) {
        lastLogged = millis();
        event_log::add("up %lu s, heap %u, tx %.1f dBm, %s, %s", (unsigned long)(millis() / 1000), (unsigned)ESP.getFreeHeap(),
                       (double)WiFi.getTxPower() / 4.0, state, where.c_str());
    } else {
        Serial.printf("up %lu s, heap %u, tx %.1f dBm, %s, %s\n", (unsigned long)(millis() / 1000), (unsigned)ESP.getFreeHeap(),
                      (double)WiFi.getTxPower() / 4.0, state, where.c_str());
    }
}

}  // namespace

void setup() {
    Serial.begin(115200);
    delay(100);
    Serial.println();
    Serial.println("esp-musicvisualizer " FW_VERSION);
    configureKit();  // first: the store needs its namespace
    event_log::begin();
    event_log::add("started after: %s", resetReason());
    state::init();
    sendspin_device::pairing::begin();
    led_output::start();
    wifi_manager::begin();
    web_server::begin();
}

void loop() {
    wifi_manager::loop();
    web_server::loop();
    status();
    delay(2);
}
