#include "viz_stats.h"

#include <algorithm>
#include <cstdio>

namespace sp {

void VizStats::add(const VizView& view, bool streaming, float ledLevel) {
    pictures_++;
    if (!streaming || !view.active) return;
    streamingPictures_++;
    if (!view.spectrum.empty() && view.spectrum != lastSpectrum_) {
        sets_++;
        lastSpectrum_ = view.spectrum;
    }
    // an onset of the server shows as a jump of the peak value (it fades after that), however weak it is
    if (view.peak > lastPeak_ + 0.001f) onsets_++;
    lastPeak_ = view.peak;
    peakMax_ = std::max(peakMax_, view.peak);
    if (!view.spectrum.empty()) {
        float strongest = (float)*std::max_element(view.spectrum.begin(), view.spectrum.end()) / 65535.f;
        bandMin_ = std::min(bandMin_, strongest);
        bandMax_ = std::max(bandMax_, strongest);
        bandSum_ += strongest;
    }
    if (view.loudness >= 0) {
        float loud = (float)view.loudness / 65535.f;
        loudMin_ = std::min(loudMin_, loud);
        loudMax_ = std::max(loudMax_, loud);
    }
    ledSum_ += ledLevel;
    if (ledLevel > 0.8f) ledHigh_++;
}

static int percent(float v) { return (int)(v * 100.f + 0.5f); }

std::string VizStats::report(float seconds) {
    if (seconds <= 0.f) seconds = 1.f;
    char line[200];
    if (streamingPictures_ == 0) {
        reset();
        return "viz: no visualizer data";
    }
    const float n = (float)streamingPictures_;
    snprintf(line, sizeof line, "viz: %.1f sets/s, %.1f onsets/s (strongest %d%%), strongest band %d..%d%% (mean %d%%), loudness %d..%d%%, LEDs mean %d%% (above 80%% for %d%% of the time)",
             (double)sets_ / seconds, (double)onsets_ / seconds, percent(peakMax_), percent(bandMax_ < 0 ? 0.f : bandMin_), percent(std::max(bandMax_, 0.f)), percent(bandSum_ / n),
             percent(loudMax_ < 0 ? 0.f : loudMin_), percent(std::max(loudMax_, 0.f)), percent(ledSum_ / n), percent((float)ledHigh_ / n));
    reset();
    return line;
}

void VizStats::reset() {
    pictures_ = sets_ = onsets_ = streamingPictures_ = ledHigh_ = 0;
    bandMin_ = loudMin_ = 2.f;
    bandMax_ = loudMax_ = -1.f;
    bandSum_ = ledSum_ = 0.f;
    peakMax_ = 0.f;
    // lastPeak_ and lastSpectrum_ stay: an onset or a set that spans two reports is counted once
}

}  // namespace sp
