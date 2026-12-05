#include "leds.h"

#include <algorithm>
#include <cmath>

namespace sp {

namespace {
inline float clamp01(float v) { return v < 0.f ? 0.f : v > 1.f ? 1.f : v; }
inline uint8_t byteOf(float v) { return (uint8_t)(clamp01(v) * 255.f + 0.5f); }
}  // namespace

Rgb hsv(float h, float s, float v) {
    h = std::fmod(h, 360.f);
    if (h < 0) h += 360.f;
    float c = v * s;
    float x = c * (1.f - std::fabs(std::fmod(h / 60.f, 2.f) - 1.f));
    float m = v - c;
    float r = 0, g = 0, b = 0;
    if (h < 60) { r = c; g = x; }
    else if (h < 120) { r = x; g = c; }
    else if (h < 180) { g = c; b = x; }
    else if (h < 240) { g = x; b = c; }
    else if (h < 300) { r = x; b = c; }
    else { r = c; b = x; }
    Rgb out;
    out.r = byteOf(r + m);
    out.g = byteOf(g + m);
    out.b = byteOf(b + m);
    return out;
}

static Rgb mix(Rgb a, Rgb b, float t) {
    Rgb o;
    o.r = (uint8_t)(a.r + (b.r - a.r) * t + 0.5f);
    o.g = (uint8_t)(a.g + (b.g - a.g) * t + 0.5f);
    o.b = (uint8_t)(a.b + (b.b - a.b) * t + 0.5f);
    return o;
}

Rgb paletteColor(const std::string& palette, int hue, float t) {
    t = clamp01(t);
    if (palette == "rainbow") return hsv(t * 300.f, 1.f, 1.f);
    if (palette == "vu") return hsv(120.f * (1.f - t), 1.f, 1.f);
    if (palette == "fire") {
        const Rgb a{255, 20, 0}, b{255, 110, 0}, c{255, 230, 40};
        return t < 0.5f ? mix(a, b, t * 2.f) : mix(b, c, (t - 0.5f) * 2.f);
    }
    if (palette == "ocean") {
        const Rgb a{0, 40, 255}, b{0, 200, 255}, c{140, 255, 230};
        return t < 0.5f ? mix(a, b, t * 2.f) : mix(b, c, (t - 0.5f) * 2.f);
    }
    if (palette == "forest") {
        const Rgb a{0, 140, 40}, b{120, 230, 0};
        return mix(a, b, t);
    }
    return hsv((float)hue, 1.f, 1.f);  // single
}

void Renderer::configure(const Settings& settings) {
    s_ = settings;
    smooth_.assign((size_t)s_.ledCount, 0.f);
    peakHold_ = 0;
    loud_ = 0;
    for (int i = 0; i < 256; i++) gamma_[i] = (uint8_t)(std::pow(i / 255.f, 2.2f) * 255.f + 0.5f);
}

float Renderer::step(int64_t nowMicros) {
    // seconds since the last picture, at most a quarter of a second (the first picture and a stalled task do not jump)
    float dt = last_ == 0 ? 1.f / 60.f : (float)(nowMicros - last_) / 1e6f;
    last_ = nowMicros;
    return dt < 0.f ? 0.f : dt > 0.25f ? 0.25f : dt;
}

void Renderer::flash(std::vector<Rgb>& out, float amount) {
    if (amount <= 0.f) return;
    for (auto& c : out) {
        c.r = (uint8_t)(c.r + (255 - c.r) * amount * 0.7f);
        c.g = (uint8_t)(c.g + (255 - c.g) * amount * 0.7f);
        c.b = (uint8_t)(c.b + (255 - c.b) * amount * 0.7f);
    }
}

void Renderer::finish(std::vector<Rgb>& out) {
    if (s_.reverse) std::reverse(out.begin(), out.end());
    float scale = s_.brightness / 255.f;
    for (auto& c : out) {
        c.r = gamma_[byteOf(c.r / 255.f * scale)];
        c.g = gamma_[byteOf(c.g / 255.f * scale)];
        c.b = gamma_[byteOf(c.b / 255.f * scale)];
    }
}

// The level of a value of the data (0 at -60 dB, 65535 at 0 dB): a floor under the noise and the gain.
static float levelOf(int value, int gainPercent) {
    if (value < 0) return 0.f;
    float v = value / 65535.f;
    const float floorLevel = 0.12f;  // about -53 dB
    v = (v - floorLevel) / (1.f - floorLevel);
    return clamp01(v * gainPercent / 100.f);
}

void Renderer::render(const VizView& view, bool streaming, int64_t nowMicros, std::vector<Rgb>& out) {
    const int n = s_.ledCount;
    out.assign((size_t)n, Rgb());
    if (smooth_.size() != (size_t)n) smooth_.assign((size_t)n, 0.f);
    float dt = step(nowMicros);
    phase_ += dt;
    const float fall = std::pow(0.5f + s_.smoothing / 100.f * 0.48f, dt * 60.f);  // per picture at 60 per second

    if (!streaming || !view.active) {
        for (auto& v : smooth_) v *= std::pow(0.9f, dt * 60.f);
        loud_ *= std::pow(0.9f, dt * 60.f);
        if (s_.idle == "off") {
            finish(out);
            return;
        }
        float breathe = 0.5f + 0.5f * std::sin(phase_ * 1.2f);
        for (int i = 0; i < n; i++) {
            if (s_.idle == "rainbow") {
                out[i] = hsv(std::fmod(phase_ * 20.f + 300.f * i / std::max(1, n), 360.f), 1.f, 0.5f);
            } else {
                Rgb c = paletteColor(s_.palette, s_.hue, n > 1 ? (float)i / (n - 1) : 0.f);
                float v = 0.25f + 0.3f * breathe;  // before the brightness and the gamma of the strip
                out[i] = Rgb{(uint8_t)(c.r * v), (uint8_t)(c.g * v), (uint8_t)(c.b * v)};
            }
        }
        finish(out);
        return;
    }

    float loud = levelOf(view.loudness, s_.gain);
    loud_ = loud > loud_ ? loud : loud_ * fall;

    if (s_.mode == "pulse") {
        float v = std::pow(loud_, 1.4f);
        float t = std::fmod(phase_ * 0.03f, 1.f);
        for (int i = 0; i < n; i++) {
            Rgb c = paletteColor(s_.palette, s_.hue, s_.palette == "single" ? 0.f : t);
            out[i] = Rgb{(uint8_t)(c.r * v), (uint8_t)(c.g * v), (uint8_t)(c.b * v)};
        }
        flash(out, view.peak);
        finish(out);
        return;
    }

    if (s_.mode == "vu") {
        float lit = loud_ * n;
        if (lit > peakHold_) {
            peakHold_ = lit;
            peakHoldAge_ = 0;
        } else {
            peakHoldAge_ += dt;
            if (peakHoldAge_ > 0.6f) peakHold_ = std::max(0.f, peakHold_ - dt * n * 0.5f);
        }
        for (int i = 0; i < n; i++) {
            float t = n > 1 ? (float)i / (n - 1) : 0.f;
            Rgb c = paletteColor(s_.palette, s_.hue, t);
            float on = clamp01(lit - i);  // the last lit LED is partly lit
            out[i] = Rgb{(uint8_t)(c.r * on), (uint8_t)(c.g * on), (uint8_t)(c.b * on)};
        }
        int hold = (int)peakHold_;
        if (hold >= 0 && hold < n && hold >= (int)lit) {
            float t = n > 1 ? (float)hold / (n - 1) : 0.f;
            out[hold] = paletteColor(s_.palette, s_.hue, t);
        }
        if (s_.peakFlash) flash(out, view.peak);
        finish(out);
        return;
    }

    // spectrum: every LED is a point of the bands, the low bands at the start of the strip (in the middle with mirror)
    const size_t bins = view.spectrum.size();
    std::vector<float> target((size_t)n, 0.f);
    if (bins > 0) {
        for (int i = 0; i < n; i++) {
            float pos;
            if (s_.mirror) {
                float d = std::fabs((n > 1 ? 2.f * i / (n - 1) : 0.f) - 1.f);  // 0 in the middle, 1 at the ends
                pos = d * (bins - 1);
            } else {
                pos = n > 1 ? (float)i / (n - 1) * (bins - 1) : 0.f;
            }
            size_t a = (size_t)pos;
            size_t b = std::min(a + 1, bins - 1);
            float f = pos - (float)a;
            float v = view.spectrum[a] * (1.f - f) + view.spectrum[b] * f;
            target[i] = levelOf((int)v, s_.gain);
        }
    }
    for (int i = 0; i < n; i++) {
        smooth_[i] = target[i] > smooth_[i] ? target[i] : smooth_[i] * fall;
        float t = n > 1 ? (float)i / (n - 1) : 0.f;
        if (s_.mirror) t = std::fabs((n > 1 ? 2.f * i / (n - 1) : 0.f) - 1.f);
        Rgb c = paletteColor(s_.palette, s_.hue, t);
        float v = smooth_[i];
        out[i] = Rgb{(uint8_t)(c.r * v), (uint8_t)(c.g * v), (uint8_t)(c.b * v)};
    }
    if (s_.peakFlash) flash(out, view.peak);
    finish(out);
}

}  // namespace sp
