#include "web_server.h"

#include <esp_system.h>

#include "event_log.h"
#include "json.h"
#include "sendspin_server.h"
#include "pairing_web.h"
#include "state.h"
#include "viz_page.h"
#include "web_core.h"
#include "web_json.h"
#include "wifi_manager.h"

namespace web_server {

namespace {

using sendspin_device::web::authorized;
using sendspin_device::web::readBody;
using sendspin_device::web::sendError;
using sendspin_device::web::sendJson;
using sendspin_device::web::server;

void handleStatus() {
    if (!authorized()) return;
    state::Link l = state::link();
    sp::Settings s = state::settings();
    sp::Json j = sp::Json::object();
    j.set("fw", sp::Json::string(FW_VERSION));
    j.set("name", sp::Json::string(s.deviceName));
    j.set("uptime", sp::Json::integer(millis() / 1000));
    j.set("heap", sp::Json::integer(ESP.getFreeHeap()));
    sp::Json w = sp::Json::object();
    w.set("ssid", sp::Json::string(wifi_manager::ssid().c_str()));
    w.set("ap", sp::Json::string(wifi_manager::accessPointActive() ? wifi_manager::accessPointName().c_str() : ""));
    w.set("ip", sp::Json::string(wifi_manager::ip().c_str()));
    w.set("rssi", sp::Json::integer(wifi_manager::rssi()));
    w.set("host", sp::Json::string(wifi_manager::hostname().c_str()));
    w.set("bssid", sp::Json::string(wifi_manager::bssid().c_str()));
    w.set("mac", sp::Json::string(wifi_manager::mac().c_str()));
    j.set("wifi", w);
    sp::Json d = sp::Json::object();
    d.set("port", sp::Json::integer(sendspin_server::kPort));
    d.set("connected", sp::Json::boolean(l.connected));
    d.set("phase", sp::Json::string(l.phase));
    d.set("server", sp::Json::string(l.server));
    d.set("role", sp::Json::boolean(l.role));
    d.set("playback", sp::Json::boolean(l.playback));
    d.set("clock", sp::Json::boolean(l.clock));
    d.set("frames", sp::Json::integer(l.frames));
    d.set("lastClose", sp::Json::string(l.lastClose));
    d.set("paired", sp::Json::boolean(l.paired));
    d.set("awaitingGesture", sp::Json::boolean(l.awaitingGesture));
    d.set("codeAttempt", sp::Json::boolean(l.codeAttempt));
    d.set("clientId", sp::Json::string(sendspin_server::clientId()));
    j.set("sendspin", d);
    sp::Json leds = sp::Json::object();
    leds.set("count", sp::Json::integer(s.ledCount));
    leds.set("pin", sp::Json::integer(s.ledPin));
    j.set("leds", leds);
    sp::Json log = sp::Json::array();  // the newest lines of what the device does (the kit's event log; the serial port is not always at hand)
    for (const std::string& line : event_log::lines()) log.push(sp::Json::string(line));
    j.set("log", log);
    sendJson(200, j);
}

void handleSettingsGet() {
    if (!authorized()) return;
    sendJson(200, state::settings().toJson(false));
}

void handleSettingsPost() {
    if (!authorized()) return;
    sp::Json patch;
    if (!readBody(patch)) return sendError(400, "the body is not a JSON object");
    std::string before = state::settings().deviceName;
    std::string err;
    if (!state::changeSettings(patch, &err)) return sendError(400, err.c_str());
    sp::Json j = sp::Json::object();
    j.set("ok", sp::Json::boolean(true));
    sp::Settings now = state::settings();
    j.set("settings", now.toJson(false));
    j.set("needsRestart", sp::Json::boolean(before != now.deviceName));
    sendJson(200, j);
}

void handlePreview() {
    if (!authorized()) return;
    std::vector<sp::Rgb> p = state::preview();
    String hex;
    hex.reserve(p.size() * 6);
    char buf[8];
    for (const sp::Rgb& c : p) {
        snprintf(buf, sizeof(buf), "%02x%02x%02x", c.r, c.g, c.b);
        hex += buf;
    }
    String out = String("{\"n\":") + (int)p.size() + ",\"hex\":\"" + hex + "\"}";
    web_core::sendJson(200, std::string(out.c_str()));
}

void handleTest() {
    if (!authorized()) return;
    sp::Json body;
    if (!readBody(body)) return sendError(400, "the body is not a JSON object");
    auto channel = [&](const char* k) -> uint8_t {
        const sp::Json* v = body.get(k);
        return v != nullptr && v->isInt() && v->asInt() >= 0 && v->asInt() <= 255 ? (uint8_t)v->asInt() : 0;
    };
    state::startTest(channel("r"), channel("g"), channel("b"), 3000);
    sp::Json j = sp::Json::object();
    j.set("ok", sp::Json::boolean(true));
    sendJson(200, j);
}

}  // namespace

void begin() {
    web_core::begin(kVizPage);
    sendspin_device::pairing_web::begin([] { sendspin_server::dropConnection(); });  // a pairing was removed or a secret renewed: the server has to connect again
    server().on("/api/status", HTTP_GET, handleStatus);
    server().on("/api/settings", HTTP_GET, handleSettingsGet);
    server().on("/api/settings", HTTP_POST, handleSettingsPost);
    server().on("/api/preview", HTTP_GET, handlePreview);
    server().on("/api/test", HTTP_POST, handleTest);
    web_core::start();
}

void loop() { web_core::loop(); }

}  // namespace web_server
