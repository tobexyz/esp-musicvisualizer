// What the strip really gets and shows, as one line for the serial monitor: to see why a picture looks slow or lifeless (the data of the server, not a guess).
#pragma once
#include <cstdint>
#include <string>
#include <vector>

#include "visualizer.h"

namespace sp {

class VizStats {
public:
    /// One picture of the strip. @param streaming whether the server streams visualizer data @param ledLevel the mean brightness of the strip, 0 to 1
    void add(const VizView& view, bool streaming, float ledLevel);

    /// What the link says now: the number of frames received since the connection began whether the clock is synchronised and whether the server says that music plays (the data is ignored without playback).
    void setLink(uint32_t framesTotal, bool clockSynced, bool playback);

    /// The line for the last @p seconds; the counters start again.
    std::string report(float seconds);

private:
    void reset();

    int pictures_ = 0;
    int sets_ = 0;
    int onsets_ = 0;
    int streamingPictures_ = 0;
    float lastPeak_ = 0.f, peakMax_ = 0.f;
    std::vector<uint16_t> lastSpectrum_;
    float bandMin_ = 2.f, bandMax_ = -1.f, bandSum_ = 0.f;
    float loudMin_ = 2.f, loudMax_ = -1.f;
    float ledSum_ = 0.f;
    bool linkKnown_ = false, clockSynced_ = false, playback_ = false;
    uint32_t framesTotal_ = 0, framesAtLastReport_ = 0;
    int ledHigh_ = 0;
};

}  // namespace sp
