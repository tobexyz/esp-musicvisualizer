#include "pairing.h"

#include <esp_system.h>
#include <esp_timer.h>

#include "hold_gesture.h"
#include "pairing_codes.h"
#include "pairing_token.h"
#include "sp_base64.h"
#include "store.h"

namespace pairing {

namespace {
const char kPskKey[] = "pairpsk";
const char kRecordsKey[] = "pairrec";
const char kCodeKey[] = "paircode";
sp::PairingRecords gRecords(8);
uint8_t gPsk[32];
uint8_t gPublic[32];
std::string gCode;
sp::PairingWindow gWindow;
kit::HoldGesture gGesture;

void makeCode() {
    gCode = sp::generateStaticCode([](uint8_t* out, size_t n) { esp_fill_random(out, n); });
    store::putString(kCodeKey, String(gCode.c_str()));
}

void storePsk() { store::putString(kPskKey, String(sp::base64UrlEncode(gPsk, 32).c_str())); }
}  // namespace

void begin() {
    uint8_t priv[32];
    store::loadIdentity(priv, gPublic);
    memset(priv, 0, sizeof(priv));
    std::vector<uint8_t> raw;
    String saved = store::getString(kPskKey, "");
    if (saved.length() == 43 && sp::base64UrlDecode(saved.c_str(), raw) && raw.size() == 32) {
        memcpy(gPsk, raw.data(), 32);
    } else {
        esp_fill_random(gPsk, 32);
        storePsk();
    }
    String code = store::getString(kCodeKey, "");
    std::string digits;
    if (code.length() == 8 && sp::normalizeDigits(code.c_str(), 8, digits)) gCode = digits;
    else makeCode();
    String records = store::getString(kRecordsKey, "");
    if (!gRecords.parse(records.c_str())) gRecords.clear();  // a damaged list is not trusted: the servers have to pair again
}

sp::PairingRecords& records() { return gRecords; }
const uint8_t* pairingPsk() { return gPsk; }
String token() { return String(sp::pairingToken(gPublic, gPsk).c_str()); }
void saveRecords() { store::putString(kRecordsKey, String(gRecords.serialise().c_str())); }

const std::string& staticCode() { return gCode; }
String staticCodeGrouped() { return String(sp::groupDigits(gCode).c_str()); }
void regenerateCode() { makeCode(); }
sp::PairingWindow& window() { return gWindow; }

void buttonState(bool pressed, uint32_t nowMs) {
    if (!gGesture.update(pressed, nowMs)) return;
    int64_t now = esp_timer_get_time();
    if (gWindow.isOpen(now)) gWindow.cancel();
    else gWindow.open(now);
}

const char* windowState() {
    int64_t now = esp_timer_get_time();
    if (!gWindow.isOpen(now)) return "closed";
    return gWindow.exhausted() ? "exhausted" : "open";
}

uint32_t windowSecondsLeft() { return (uint32_t)(gWindow.microsLeft(esp_timer_get_time()) / 1000000); }

void regenerate() {
    esp_fill_random(gPsk, 32);
    storePsk();
}

}  // namespace pairing
