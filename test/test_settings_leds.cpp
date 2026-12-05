#include "check.h"
#include "leds.h"
#include "settings.h"

using sp::Json;
using sp::Rgb;
using sp::Settings;

static Json parse(const char* text) {
    Json j;
    Json::parse(text, strlen(text), j);
    return j;
}

TEST(settings_have_sane_defaults_and_round_trip) {
    Settings s;
    CHECK(s.apply(parse("{\"deviceName\":\"Kitchen strip\",\"ledCount\":144,\"brightness\":200,\"mode\":\"vu\",\"palette\":\"fire\",\"mirror\":true,"
                        "\"colorOrder\":\"RGB\",\"webPassword\":\"secret\",\"rateMax\":20,\"bins\":16}"), nullptr));
    Settings t;
    CHECK(t.apply(s.toJson(true), nullptr));
    CHECK_STR(t.deviceName, "Kitchen strip");
    CHECK_EQ(t.ledCount, 144);
    CHECK_STR(t.mode, "vu");
    CHECK(t.mirror);
    CHECK_STR(t.webPassword, "secret");
    CHECK_STR(t.colorOrder, "RGB");
    // the form for the web UI has no password
    Json shown = s.toJson(false);
    CHECK(shown.get("webPassword") == nullptr);
    CHECK(shown.get("webPasswordSet")->asBool());
}

TEST(settings_a_partial_change_keeps_the_rest_and_the_password) {
    Settings s;
    s.webPassword = "pw";
    s.ledCount = 30;
    CHECK(s.apply(parse("{\"brightness\":10}"), nullptr));
    CHECK_EQ(s.brightness, 10);
    CHECK_EQ(s.ledCount, 30);
    CHECK_STR(s.webPassword, "pw");
    CHECK(s.apply(parse("{\"webPassword\":\"\"}"), nullptr));
    CHECK(s.webPassword.empty());
}

TEST(settings_a_wrong_value_changes_nothing) {
    const char* bad[] = {"{\"ledCount\":0}", "{\"ledCount\":1001}", "{\"ledCount\":\"60\"}", "{\"ledCount\":60.5}", "{\"brightness\":0}", "{\"brightness\":256}",
                         "{\"ledPin\":40}", "{\"ledPin\":-1}", "{\"colorOrder\":\"RGBW\"}", "{\"colorOrder\":\"RRR\"}", "{\"mode\":\"disco\"}", "{\"palette\":\"x\"}",
                         "{\"hue\":360}", "{\"gain\":9}", "{\"gain\":401}", "{\"smoothing\":101}", "{\"peakFlash\":1}", "{\"idle\":\"on\"}", "{\"rateMax\":9}",
                         "{\"rateMax\":51}", "{\"bins\":7}", "{\"bins\":65}", "{\"deviceName\":\"\"}", "{\"deviceName\":\"a<b\"}", "{\"deviceName\":\"0123456789012345678901234567890123\"}",
                         "[]", "{\"webPassword\":5}"};
    for (const char* b : bad) {
        Settings s;
        std::string err;
        CHECK(!s.apply(parse(b), &err));
        CHECK(!err.empty());
        CHECK_STR(s.toJson(true).dump(), Settings().toJson(true).dump());
    }
    Settings s;
    CHECK(!s.apply(parse("{\"brightness\":5,\"ledCount\":0}"), nullptr));  // one wrong member: not even the right one is taken
    CHECK_EQ(s.brightness, 128);
}

TEST(settings_ask_the_server_for_what_the_picture_needs) {
    Settings s;
    CHECK(s.request().spectrum);
    s.mode = "vu";
    s.peakFlash = false;
    auto r = s.request();
    CHECK(!r.spectrum && !r.peak && r.loudness);
    s.mode = "pulse";
    CHECK(s.request().peak);
}

static sp::VizView view(int loudness, std::vector<uint16_t> spectrum, float peak = 0.f) {
    sp::VizView v;
    v.active = true;
    v.loudness = loudness;
    v.spectrum = spectrum;
    v.peak = peak;
    return v;
}

static int sum(const Rgb& c) { return c.r + c.g + c.b; }

TEST(leds_the_spectrum_lights_the_leds_of_the_loud_bands) {
    Settings s;
    s.ledCount = 8;
    s.brightness = 255;
    s.peakFlash = false;
    sp::Renderer r;
    r.configure(s);
    std::vector<Rgb> out;
    // four bands: only the first one is loud
    r.render(view(30000, {60000, 0, 0, 0}), true, 1000000, out);
    CHECK_EQ(out.size(), (size_t)8);
    CHECK(sum(out[0]) > 150);
    CHECK_EQ(sum(out[7]), 0);
    CHECK(sum(out[0]) > sum(out[3]));
    CHECK(sum(out[3]) >= sum(out[6]));
}

TEST(leds_the_noise_floor_stays_dark_and_the_gain_raises_the_picture) {
    Settings s;
    s.ledCount = 4;
    s.brightness = 255;
    s.peakFlash = false;
    sp::Renderer r;
    r.configure(s);
    std::vector<Rgb> out;
    r.render(view(5000, {5000, 5000}), true, 1000000, out);  // about -55 dB: under the floor
    for (auto& c : out) CHECK_EQ(sum(c), 0);
    s.gain = 100;
    r.configure(s);
    r.render(view(30000, {30000, 30000}), true, 1000000, out);
    int normal = sum(out[0]);
    s.gain = 200;
    r.configure(s);
    r.render(view(30000, {30000, 30000}), true, 1000000, out);
    CHECK(sum(out[0]) > normal);
}

TEST(leds_a_bar_falls_slowly_with_smoothing_and_at_once_without) {
    Settings s;
    s.ledCount = 4;
    s.brightness = 255;
    s.peakFlash = false;
    s.smoothing = 90;
    sp::Renderer r;
    r.configure(s);
    std::vector<Rgb> out;
    r.render(view(60000, {65000, 65000}), true, 1000000, out);
    int loud = sum(out[0]);
    r.render(view(0, {0, 0}), true, 1016666, out);
    CHECK(sum(out[0]) > 0 && sum(out[0]) < loud);
    s.smoothing = 0;
    r.configure(s);
    r.render(view(60000, {65000, 65000}), true, 2000000, out);
    for (int i = 0; i < 20; i++) r.render(view(0, {0, 0}), true, 2016666 + i * 16666, out);
    CHECK_EQ(sum(out[0]), 0);
}

TEST(leds_the_vu_bar_lights_as_many_leds_as_the_loudness_says) {
    Settings s;
    s.ledCount = 10;
    s.brightness = 255;
    s.mode = "vu";
    s.peakFlash = false;
    s.smoothing = 0;
    sp::Renderer r;
    r.configure(s);
    std::vector<Rgb> out;
    r.render(view(int(65535 * (0.12 + 0.88 * 0.5)), {}), true, 1000000, out);  // half of the range above the floor
    int lit = 0;
    for (auto& c : out) lit += sum(c) > 0;
    CHECK(lit >= 5 && lit <= 6);
    CHECK(sum(out[0]) > 0);
    CHECK_EQ(sum(out[9]), 0);
}

TEST(leds_a_peak_flashes_the_whole_strip) {
    Settings s;
    s.ledCount = 6;
    s.brightness = 255;
    sp::Renderer r;
    r.configure(s);
    std::vector<Rgb> out;
    r.render(view(0, {0, 0}), true, 1000000, out);
    CHECK_EQ(sum(out[3]), 0);
    r.render(view(0, {0, 0}, 1.0f), true, 1016666, out);
    for (auto& c : out) CHECK(sum(c) > 200);
    s.peakFlash = false;
    r.configure(s);
    r.render(view(0, {0, 0}, 1.0f), true, 2000000, out);
    for (auto& c : out) CHECK_EQ(sum(c), 0);
}

TEST(leds_mirror_puts_the_low_bands_in_the_middle_and_reverse_flips_the_strip) {
    Settings s;
    s.ledCount = 9;
    s.brightness = 255;
    s.peakFlash = false;
    s.mirror = true;
    sp::Renderer r;
    r.configure(s);
    std::vector<Rgb> out;
    r.render(view(0, {65000, 0, 0, 0}), true, 1000000, out);
    CHECK(sum(out[4]) > 0 && sum(out[0]) == 0 && sum(out[8]) == 0);
    CHECK_EQ(sum(out[3]), sum(out[5]));
    s.mirror = false;
    s.reverse = false;
    r.configure(s);
    r.render(view(0, {65000, 0, 0, 0}), true, 1000000, out);
    int first = sum(out[0]);
    CHECK(first > 0 && sum(out[8]) == 0);
    s.reverse = true;
    r.configure(s);
    r.render(view(0, {65000, 0, 0, 0}), true, 1000000, out);
    CHECK_EQ(sum(out[8]), first);
    CHECK_EQ(sum(out[0]), 0);
}

TEST(leds_brightness_scales_and_gamma_keeps_the_order) {
    Settings s;
    s.ledCount = 2;
    s.peakFlash = false;
    s.palette = "single";
    s.hue = 0;
    sp::Renderer r;
    std::vector<Rgb> out;
    int previous = -1;
    for (int b : {1, 20, 60, 128, 255}) {
        s.brightness = b;
        r.configure(s);
        r.render(view(0, {65535, 65535}), true, 1000000, out);
        CHECK(out[0].r >= previous);
        previous = out[0].r;
        CHECK(out[0].g == 0 && out[0].b == 0);
    }
    CHECK_EQ(previous, 255);
}

TEST(leds_idle_shows_the_chosen_picture_without_music) {
    Settings s;
    s.ledCount = 5;
    sp::Renderer r;
    std::vector<Rgb> out;
    sp::VizView none;
    s.idle = "off";
    r.configure(s);
    r.render(none, false, 1000000, out);
    for (auto& c : out) CHECK_EQ(sum(c), 0);
    s.idle = "dim";
    r.configure(s);
    r.render(none, false, 1000000, out);
    int dim = sum(out[0]);
    CHECK(dim > 0 && dim < 120);
    s.idle = "rainbow";
    r.configure(s);
    r.render(none, false, 1000000, out);
    CHECK(sum(out[0]) > 0);
    // streaming but no frame yet: the strip is dark (the music has not begun), not the idle picture
    s.idle = "dim";
    r.configure(s);
    r.render(view(-1, {}), true, 2000000, out);
    for (auto& c : out) CHECK_EQ(sum(c), 0);
}

TEST(leds_any_count_and_empty_data_are_safe) {
    for (int n : {1, 2, 1000}) {
        for (const char* mode : {"spectrum", "vu", "pulse"}) {
            Settings s;
            s.ledCount = n;
            s.mode = mode;
            s.mirror = n % 2 == 0;
            sp::Renderer r;
            r.configure(s);
            std::vector<Rgb> out;
            r.render(view(65535, {1, 65535, 3}, 0.5f), true, 1000000, out);
            CHECK_EQ(out.size(), (size_t)n);
            r.render(view(-1, {}), true, 1016666, out);
            r.render(view(70000, {}), true, 1033333, out);
            CHECK_EQ(out.size(), (size_t)n);
        }
    }
}

TEST(leds_palettes_cover_the_range_without_overflow) {
    for (const char* p : {"rainbow", "fire", "ocean", "forest", "vu", "single"}) {
        for (float t : {-1.f, 0.f, 0.25f, 0.5f, 1.f, 2.f}) {
            Rgb c = sp::paletteColor(p, 200, t);
            CHECK(sum(c) > 0);
        }
    }
    Rgb red = sp::hsv(0, 1, 1);
    CHECK(red.r == 255 && red.g == 0 && red.b == 0);
    Rgb green = sp::hsv(120, 1, 1);
    CHECK(green.r == 0 && green.g == 255);
    Rgb blue = sp::hsv(240, 1, 1);
    CHECK(blue.b == 255 && blue.r == 0);
}
