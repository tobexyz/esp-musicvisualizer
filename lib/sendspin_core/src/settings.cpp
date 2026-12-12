#include "settings.h"

#include <algorithm>

namespace sp {

namespace {

bool oneOf(const std::string& v, std::initializer_list<const char*> list) {
    for (const char* s : list)
        if (v == s) return true;
    return false;
}

bool fail(std::string* error, const std::string& what) {
    if (error) *error = what;
    return false;
}

bool getInt(const Json& patch, const char* key, int lo, int hi, int& out, std::string* error, bool& bad) {
    const Json* v = patch.get(key);
    if (v == nullptr) return false;
    if (!v->isInt() || v->asInt() < lo || v->asInt() > hi) {
        bad = true;
        fail(error, std::string(key) + " must be a whole number from " + std::to_string(lo) + " to " + std::to_string(hi));
        return false;
    }
    out = (int)v->asInt();
    return true;
}

bool getBool(const Json& patch, const char* key, bool& out, std::string* error, bool& bad) {
    const Json* v = patch.get(key);
    if (v == nullptr) return false;
    if (!v->isBool()) {
        bad = true;
        fail(error, std::string(key) + " must be true or false");
        return false;
    }
    out = v->asBool();
    return true;
}

bool getText(const Json& patch, const char* key, size_t maxLen, std::string& out, std::string* error, bool& bad) {
    const Json* v = patch.get(key);
    if (v == nullptr) return false;
    if (!v->isString() || v->asString().size() > maxLen) {
        bad = true;
        fail(error, std::string(key) + " must be a text of at most " + std::to_string(maxLen) + " bytes");
        return false;
    }
    out = v->asString();
    return true;
}

}  // namespace

bool Settings::validColorOrder(const std::string& order) { return oneOf(order, {"RGB", "RBG", "GRB", "GBR", "BRG", "BGR"}); }

bool Settings::apply(const Json& patch, std::string* error) {
    if (!patch.isObject()) return fail(error, "the settings must be an object");
    Settings next = *this;
    bool bad = false;
    std::string t;
    if (getText(patch, "deviceName", 32, t, error, bad)) {
        // a name for the network and the list of servers: letters, digits, space, dash and underscore
        bool ok = !t.empty();
        for (char c : t) ok = ok && (isalnum((unsigned char)c) || c == ' ' || c == '-' || c == '_');
        if (!ok) return fail(error, "deviceName may have letters, digits, space, - and _ and must not be empty");
        next.deviceName = t;
    }
    if (getText(patch, "webPassword", 64, t, error, bad)) next.webPassword = t;
    getBool(patch, "allowUnpaired", next.allowUnpaired, error, bad);
    getInt(patch, "ledPin", 0, 39, next.ledPin, error, bad);
    getInt(patch, "ledCount", 1, 1000, next.ledCount, error, bad);
    if (getText(patch, "colorOrder", 3, t, error, bad)) {
        if (!validColorOrder(t)) return fail(error, "colorOrder must be RGB, RBG, GRB, GBR, BRG or BGR");
        next.colorOrder = t;
    }
    getInt(patch, "brightness", 1, 255, next.brightness, error, bad);
    if (getText(patch, "mode", 16, t, error, bad)) {
        if (!oneOf(t, {"spectrum", "vu", "pulse", "disco"})) return fail(error, "mode must be spectrum, vu, pulse or disco");
        next.mode = t;
    }
    if (getText(patch, "palette", 16, t, error, bad)) {
        if (!oneOf(t, {"rainbow", "fire", "ocean", "forest", "vu", "single"})) return fail(error, "palette must be rainbow, fire, ocean, forest, vu or single");
        next.palette = t;
    }
    getInt(patch, "hue", 0, 359, next.hue, error, bad);
    getInt(patch, "gain", 10, 400, next.gain, error, bad);
    getInt(patch, "smoothing", 0, 100, next.smoothing, error, bad);
    getBool(patch, "peakFlash", next.peakFlash, error, bad);
    getBool(patch, "mirror", next.mirror, error, bad);
    getBool(patch, "reverse", next.reverse, error, bad);
    if (getText(patch, "idle", 16, t, error, bad)) {
        if (!oneOf(t, {"off", "dim", "rainbow"})) return fail(error, "idle must be off, dim or rainbow");
        next.idle = t;
    }
    getInt(patch, "rateMax", 10, 50, next.rateMax, error, bad);
    getInt(patch, "bins", 8, 64, next.bins, error, bad);
    if (bad) return false;
    *this = next;
    return true;
}

Json Settings::toJson(bool secrets) const {
    Json o = Json::object();
    o.set("deviceName", Json::string(deviceName));
    if (secrets) {
        o.set("webPassword", Json::string(webPassword));
    } else {
        o.set("webPasswordSet", Json::boolean(!webPassword.empty()));
    }
    o.set("allowUnpaired", Json::boolean(allowUnpaired));
    o.set("ledPin", Json::integer(ledPin));
    o.set("ledCount", Json::integer(ledCount));
    o.set("colorOrder", Json::string(colorOrder));
    o.set("brightness", Json::integer(brightness));
    o.set("mode", Json::string(mode));
    o.set("palette", Json::string(palette));
    o.set("hue", Json::integer(hue));
    o.set("gain", Json::integer(gain));
    o.set("smoothing", Json::integer(smoothing));
    o.set("peakFlash", Json::boolean(peakFlash));
    o.set("mirror", Json::boolean(mirror));
    o.set("reverse", Json::boolean(reverse));
    o.set("idle", Json::string(idle));
    o.set("rateMax", Json::integer(rateMax));
    o.set("bins", Json::integer(bins));
    return o;
}

VizRequest Settings::request() const {
    VizRequest r;
    r.loudness = true;
    r.spectrum = mode == "spectrum" || mode == "disco";
    r.peak = peakFlash || mode == "pulse";
    r.rateMax = rateMax;
    r.bins = bins;
    r.scale = "mel";
    r.fMin = 40;
    r.fMax = 16000;
    return r;
}

}  // namespace sp
