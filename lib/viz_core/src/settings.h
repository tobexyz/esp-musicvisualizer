// The settings of the device that the web UI edits: validated on every change, stored as one JSON text.
#pragma once
#include <string>

#include "viz_board.h"
#include "json.h"
#include "visualizer.h"

namespace sp {

struct Settings {
    // the device
    std::string deviceName = "Music Visualizer";
    std::string webPassword;  // empty: the web UI is open (the user name is "admin")
    bool allowUnpaired = true;

    // the LED strip (WS2812 or compatible, one data pin)
    int ledPin = VIZ_DEFAULT_LED_PIN;  // viz_board.h: depends on the chip
    int ledCount = 60;
    std::string colorOrder = "GRB";  // the order of the colour bytes of the strip: RGB, RBG, GRB, GBR, BRG, BGR

    // the picture
    int brightness = 128;             // 1 to 255
    std::string mode = "spectrum";    // spectrum, vu, pulse
    std::string palette = "rainbow";  // rainbow, fire, ocean, forest, vu, single
    int hue = 200;                    // 0 to 359, the colour of the palette "single"
    int gain = 100;                   // percent, 10 to 400: how strongly the music drives the picture
    int smoothing = 60;               // 0 to 100: how slowly a bar falls
    bool peakFlash = true;            // a flash on the beats (the server's peak data)
    bool mirror = false;              // the bass in the middle of the strip
    bool reverse = false;             // the strip is mounted the other way round
    std::string idle = "dim";         // what the strip shows without music: off, dim, rainbow

    // what is asked of the server
    int rateMax = 30;  // sets of data per second, 10 to 50
    int bins = 32;     // bands of the spectrum, 8 to 64

    /// Applies the members that {@code patch} has; every one is validated. Nothing changes if one is wrong. The password is only changed when
    /// {@code patch} names it.
    bool apply(const Json& patch, std::string* error);

    /// @param secrets whether the web password is included (the stored form: yes; the form for the web UI: no, only whether there is one)
    Json toJson(bool secrets) const;

    /// What the device asks the server for.
    VizRequest request() const;

    static bool validColorOrder(const std::string& order);
};

}  // namespace sp
