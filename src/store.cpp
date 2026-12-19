#include "store.h"

#include <Preferences.h>
#include <esp_system.h>

#include "curve25519.h"

namespace store {

static const char* kNs = "musicviz";

void loadSettings(sp::Settings& out) {
    Preferences p;
    out = sp::Settings();
    if (!p.begin(kNs, true)) return;
    String text = p.getString("settings", "");
    p.end();
    if (text.length() == 0) return;
    sp::Json json;
    if (!sp::Json::parse(text.c_str(), text.length(), json)) return;
    sp::Settings loaded;
    if (loaded.apply(json, nullptr)) out = loaded;  // a damaged or out of range value: all the defaults
}

void saveSettings(const sp::Settings& settings) {
    Preferences p;
    if (!p.begin(kNs, false)) return;
    p.putString("settings", settings.toJson(true).dump().c_str());
    p.end();
}

Wifi loadWifi() {
    Preferences p;
    Wifi w;
    if (!p.begin(kNs, true)) return w;
    w.ssid = p.getString("ssid", "");
    w.password = p.getString("pass", "");
    p.end();
    return w;
}

void saveWifi(const String& ssid, const String& password) {
    Preferences p;
    if (!p.begin(kNs, false)) return;
    p.putString("ssid", ssid);
    p.putString("pass", password);
    p.end();
}

void loadIdentity(uint8_t priv[32], uint8_t pub[32]) {
    Preferences p;
    p.begin(kNs, false);
    if (p.getBytesLength("idkey") == 32) {
        p.getBytes("idkey", priv, 32);
    } else {
        esp_fill_random(priv, 32);
        p.putBytes("idkey", priv, 32);
    }
    p.end();
    sp::x25519Base(pub, priv);
}

String getString(const char* key, const char* fallback) {
    Preferences p;
    if (!p.begin(kNs, true)) return String(fallback);
    String text = p.getString(key, fallback);
    p.end();
    return text;
}

void putString(const char* key, const String& value) {
    Preferences p;
    if (!p.begin(kNs, false)) return;
    p.putString(key, value);
    p.end();
}

void factoryReset() {
    Preferences p;
    if (!p.begin(kNs, false)) return;
    p.remove("settings");
    p.remove("ssid");
    p.remove("pass");
    p.remove("pairrec");  // the pairings go with a factory reset; the identity and the pairing key stay
    p.end();
}

}  // namespace store
