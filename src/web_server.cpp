#include "web_server.h"

#include <Update.h>
#include <WebServer.h>
#include <WiFi.h>
#include <esp_system.h>

#include "json.h"
#include "sendspin_server.h"
#include "pairing.h"
#include "state.h"
#include "store.h"
#include "web_page.h"
#include "wifi_manager.h"

namespace web_server {

namespace {

WebServer server(80);
uint32_t gRestartAt = 0;
uint32_t gButtonSince = 0;

#if CONFIG_IDF_TARGET_ESP32C3
const int kButtonPin = 9;  // the BOOT button of the ESP32-C3 development boards
#else
const int kButtonPin = 0;  // the BOOT button of the other development boards
#endif

bool authorized() {
    std::string pw = state::settings().webPassword;
    if (pw.empty()) return true;
    if (server.authenticate("admin", pw.c_str())) return true;
    server.requestAuthentication(BASIC_AUTH, "Music Visualizer");
    return false;
}

void sendJson(int code, const sp::Json& json) { server.send(code, "application/json", json.dump().c_str()); }

void sendError(int code, const char* text) {
    sp::Json j = sp::Json::object();
    j.set("ok", sp::Json::boolean(false));
    j.set("error", sp::Json::string(text));
    sendJson(code, j);
}

bool readBody(sp::Json& out) {
    String body = server.arg("plain");
    if (body.length() == 0 || body.length() > 4096) return false;
    return sp::Json::parse(body.c_str(), body.length(), out);
}

void restartSoon() { gRestartAt = millis() + 1200; }

void redirectToPortal() {
    server.sendHeader("Location", String("http://") + wifi_manager::ip() + "/", true);
    server.send(302, "text/plain", "");
}

// The captive portal: the probes of the phones and computers that ask whether the network has internet. A redirect makes them open the page.
void probe() {
    if (wifi_manager::accessPointActive()) {
        redirectToPortal();
    } else {
        server.send(204, "text/plain", "");
    }
}

void handleRoot() {
    if (wifi_manager::accessPointActive() && server.hostHeader() != wifi_manager::ip() && server.hostHeader().indexOf(".local") < 0) {
        redirectToPortal();
        return;
    }
    if (!authorized()) return;
    server.sendHeader("Cache-Control", "no-store");
    server.send_P(200, "text/html", INDEX_HTML);
}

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

void handleWifiScan() {
    if (!authorized()) return;
    String ssids[24];
    int rssis[24];
    bool secured[24];
    int n = wifi_manager::scan(ssids, rssis, secured, 24);
    sp::Json j = sp::Json::object();
    if (n < 0) {
        j.set("scanning", sp::Json::boolean(true));
        return sendJson(200, j);
    }
    j.set("scanning", sp::Json::boolean(false));
    sp::Json list = sp::Json::array();
    for (int i = 0; i < n; i++) {
        sp::Json o = sp::Json::object();
        o.set("ssid", sp::Json::string(ssids[i].c_str()));
        o.set("rssi", sp::Json::integer(rssis[i]));
        o.set("secured", sp::Json::boolean(secured[i]));
        list.push(o);
    }
    j.set("networks", list);
    sendJson(200, j);
}

void handleWifiSave() {
    if (!authorized()) return;
    sp::Json body;
    if (!readBody(body) || !body.isObject()) return sendError(400, "the body is not a JSON object");
    const sp::Json* ssid = body.get("ssid");
    const sp::Json* pass = body.get("password");
    if (ssid == nullptr || !ssid->isString() || ssid->asString().empty() || ssid->asString().size() > 32) return sendError(400, "the network name must have 1 to 32 bytes");
    std::string p = pass != nullptr && pass->isString() ? pass->asString() : "";
    if (!p.empty() && (p.size() < 8 || p.size() > 63)) return sendError(400, "the password must have 8 to 63 characters (or none for an open network)");
    store::saveWifi(ssid->asString().c_str(), p.c_str());
    sp::Json j = sp::Json::object();
    j.set("ok", sp::Json::boolean(true));
    sendJson(200, j);
    restartSoon();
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
    server.send(200, "application/json", out);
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

void handleReboot() {
    if (!authorized()) return;
    sp::Json j = sp::Json::object();
    j.set("ok", sp::Json::boolean(true));
    sendJson(200, j);
    restartSoon();
}

void handleReset() {
    if (!authorized()) return;
    state::resetSettings();
    store::factoryReset();
    sp::Json j = sp::Json::object();
    j.set("ok", sp::Json::boolean(true));
    sendJson(200, j);
    restartSoon();
}

// ---- pairing

void handlePairingGet() {
    if (!authorized()) return;
    sp::Json j = sp::Json::object();
    j.set("token", sp::Json::string(pairing::token().c_str()));
    sp::Json list = sp::Json::array();
    for (const sp::PairingRecord& r : pairing::records().all()) {
        sp::Json o = sp::Json::object();
        o.set("id", sp::Json::string(r.peerId));
        o.set("name", sp::Json::string(r.name));
        list.push(o);
    }
    j.set("records", list);
    // pairing with the code: the static code of the device and the state of its pairing window (opened by holding BOOT for two seconds)
    j.set("code", sp::Json::string(pairing::staticCodeGrouped().c_str()));
    j.set("window", sp::Json::string(pairing::windowState()));
    j.set("windowLeft", sp::Json::integer((int64_t)pairing::windowSecondsLeft()));
    sendJson(200, j);
}

void handlePairingNewCode() {
    if (!authorized()) return;
    pairing::regenerateCode();
    sendspin_server::dropConnection();
    sp::Json j = sp::Json::object();
    j.set("ok", sp::Json::boolean(true));
    sendJson(200, j);
}

void handlePairingRemove() {
    if (!authorized()) return;
    sp::Json body;
    if (!readBody(body) || !body.isObject()) return sendError(400, "the body is not a JSON object");
    const sp::Json* id = body.get("id");
    if (id == nullptr || !id->isString() || !pairing::records().remove(id->asString())) return sendError(404, "no such pairing");
    pairing::saveRecords();
    sendspin_server::dropConnection();
    sp::Json j = sp::Json::object();
    j.set("ok", sp::Json::boolean(true));
    sendJson(200, j);
}

void handlePairingRegenerate() {
    if (!authorized()) return;
    pairing::regenerate();
    sendspin_server::dropConnection();
    sp::Json j = sp::Json::object();
    j.set("ok", sp::Json::boolean(true));
    sendJson(200, j);
}

void handleUpdateDone() {
    if (!authorized()) return;
    bool ok = !Update.hasError();
    sp::Json j = sp::Json::object();
    j.set("ok", sp::Json::boolean(ok));
    sendJson(ok ? 200 : 500, j);
    if (ok) restartSoon();
}

void handleUpdateData() {
    std::string pw = state::settings().webPassword;
    if (!pw.empty() && !server.authenticate("admin", pw.c_str())) return;  // the answer of the final handler asks for the password
    HTTPUpload& up = server.upload();
    if (up.status == UPLOAD_FILE_START) {
        Update.begin(UPDATE_SIZE_UNKNOWN);
    } else if (up.status == UPLOAD_FILE_WRITE) {
        Update.write(up.buf, up.currentSize);
    } else if (up.status == UPLOAD_FILE_END) {
        Update.end(true);
    } else if (up.status == UPLOAD_FILE_ABORTED) {
        Update.abort();
    }
}

void handleNotFound() {
    if (wifi_manager::accessPointActive()) {
        redirectToPortal();  // any other name or path on the setup network leads to the page
        return;
    }
    server.send(404, "text/plain", "Not found");
}

}  // namespace

void begin() {
    pinMode(kButtonPin, INPUT_PULLUP);
    server.on("/", HTTP_GET, handleRoot);
    server.on("/api/status", HTTP_GET, handleStatus);
    server.on("/api/settings", HTTP_GET, handleSettingsGet);
    server.on("/api/settings", HTTP_POST, handleSettingsPost);
    server.on("/api/wifi/scan", HTTP_GET, handleWifiScan);
    server.on("/api/wifi", HTTP_POST, handleWifiSave);
    server.on("/api/pairing", HTTP_GET, handlePairingGet);
    server.on("/api/pairing/remove", HTTP_POST, handlePairingRemove);
    server.on("/api/pairing/regenerate", HTTP_POST, handlePairingRegenerate);
    server.on("/api/pairing/newcode", HTTP_POST, handlePairingNewCode);
    server.on("/api/preview", HTTP_GET, handlePreview);
    server.on("/api/test", HTTP_POST, handleTest);
    server.on("/api/reboot", HTTP_POST, handleReboot);
    server.on("/api/reset", HTTP_POST, handleReset);
    server.on("/api/update", HTTP_POST, handleUpdateDone, handleUpdateData);
    // the probes of the operating systems for a captive portal
    for (const char* path : {"/generate_204", "/gen_204", "/hotspot-detect.html", "/library/test/success.html", "/connecttest.txt", "/ncsi.txt", "/redirect",
                             "/canonical.html", "/success.txt", "/fwlink"}) {
        server.on(path, HTTP_GET, probe);
    }
    server.onNotFound(handleNotFound);
    server.begin();
}

void loop() {
    server.handleClient();
    if (gRestartAt != 0 && (int32_t)(millis() - gRestartAt) >= 0) ESP.restart();
    // the BOOT button held for two seconds opens (or cancels) the pairing window; held for 10 seconds it erases the settings and the network (the way back when the web password is lost)
    pairing::buttonState(digitalRead(kButtonPin) == LOW, millis());
    if (digitalRead(kButtonPin) == LOW) {
        if (gButtonSince == 0) gButtonSince = millis();
        if (millis() - gButtonSince > 10000) {
            store::factoryReset();
            ESP.restart();
        }
    } else {
        gButtonSince = 0;
    }
}

}  // namespace web_server
