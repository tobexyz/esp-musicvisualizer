#include "pairing.h"

#include <esp_system.h>

#include "pairing_token.h"
#include "sp_base64.h"
#include "store.h"

namespace pairing {

namespace {
const char kPskKey[] = "pairpsk";
const char kRecordsKey[] = "pairrec";
sp::PairingRecords gRecords(8);
uint8_t gPsk[32];
uint8_t gPublic[32];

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
    String records = store::getString(kRecordsKey, "");
    if (!gRecords.parse(records.c_str())) gRecords.clear();  // a damaged list is not trusted: the servers have to pair again
}

sp::PairingRecords& records() { return gRecords; }
const uint8_t* pairingPsk() { return gPsk; }
String token() { return String(sp::pairingToken(gPublic, gPsk).c_str()); }
void saveRecords() { store::putString(kRecordsKey, String(gRecords.serialise().c_str())); }

void regenerate() {
    esp_fill_random(gPsk, 32);
    storePsk();
}

}  // namespace pairing
