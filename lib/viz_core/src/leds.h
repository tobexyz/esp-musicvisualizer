// The picture on the strip: what the visualizer data says, as the colour of every LED.
#pragma once
#include <cstdint>
#include <vector>

#include "settings.h"
#include "visualizer.h"

namespace sp {

struct Rgb {
    uint8_t r = 0, g = 0, b = 0;
};

/// The colour of a palette at t (0 to 1) at full brightness.
Rgb paletteColor(const std::string& palette, int hue, float t);
Rgb hsv(float hueDegrees, float saturation, float value);

class Renderer {
public:
    Renderer() : peakHold_(0), peakHoldAge_(0), loud_(0), last_(0), phase_(0), agc_(0), hue_(0), kick_(0), beatSeen_(false) {}

    void configure(const Settings& settings);

    /// The last picture as a screen shows it: the same colours before the gamma curve of the strip (which a screen applies itself), the brightness setting
    /// applied. For the web UI.
    const std::vector<Rgb>& preview() const { return preview_; }

    /// Renders one picture. @param streaming whether the server streams visualizer data now @param nowMicros any steady clock
    void render(const VizView& view, bool streaming, int64_t nowMicros, std::vector<Rgb>& out);

private:
    float step(int64_t nowMicros);
    void spectrumPicture(const VizView& view, std::vector<float>& level);
    void disco(const VizView& view, float dt, float fall, std::vector<Rgb>& out);
    void flash(std::vector<Rgb>& out, float amount);
    void finish(std::vector<Rgb>& out);

    Settings s_;
    std::vector<float> smooth_;
    std::vector<Rgb> preview_;
    float peakHold_;
    float peakHoldAge_;
    float loud_;
    int64_t last_;
    float phase_;
    float agc_;       // disco: the loudest band lately (the automatic gain)
    float hue_;       // disco: where the colours of the strip are, in degrees
    float kick_;      // disco: the brightness added by the last beat, fading
    bool beatSeen_;   // disco: the beat of the last picture is not taken twice
    uint8_t gamma_[256];
};

}  // namespace sp
