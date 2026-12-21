// esp-musicvisualizer: shows the music of a Sendspin server on an RGB LED strip.
#include <Arduino.h>
#include <ESPmDNS.h>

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

}  // namespace

void setup() {
    Serial.begin(115200);
    delay(100);
    Serial.println();
    Serial.println("esp-musicvisualizer " FW_VERSION);
    configureKit();  // first: the store needs its namespace
    event_log::begin();
    state::init();
    sendspin_device::pairing::begin();
    led_output::start();
    wifi_manager::begin();
    web_server::begin();
}

void loop() {
    wifi_manager::loop();
    web_server::loop();
    delay(2);
}
