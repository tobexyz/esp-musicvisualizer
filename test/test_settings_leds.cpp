#include <algorithm>
#include <cstdlib>
#include <cmath>
#include <set>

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
                         "{\"ledPin\":40}", "{\"ledPin\":-1}", "{\"colorOrder\":\"RGBW\"}", "{\"colorOrder\":\"RRR\"}", "{\"mode\":\"strobe\"}", "{\"palette\":\"x\"}",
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

// ---- the disco mode: colours along the whole strip, the brightness follows the music, a beat changes the colours (and never flashes white)

static Settings discoSettings(int leds) {
    Settings s;
    s.ledCount = leds;
    s.brightness = 255;
    s.mode = "disco";
    s.palette = "rainbow";
    s.smoothing = 0;
    return s;
}

static int distance(const Rgb& a, const Rgb& b) { return std::abs(a.r - b.r) + std::abs(a.g - b.g) + std::abs(a.b - b.b); }

TEST(settings_know_the_disco_mode_and_ask_the_server_for_the_spectrum_and_for_beats_only_if_wanted) {
    Settings s;
    CHECK(s.apply(parse("{\"mode\":\"disco\"}"), nullptr));
    CHECK_STR(s.mode, "disco");
    CHECK(s.request().spectrum);
    s.peakFlash = true;
    CHECK(s.request().peak);
    s.peakFlash = false;
    CHECK(!s.request().peak);
}

TEST(leds_disco_lights_the_whole_strip_in_many_colours_also_for_quiet_bands) {
    Settings s = discoSettings(16);
    sp::Renderer r;
    r.configure(s);
    std::vector<Rgb> out;
    // every band about -42 dB: the spectrum mode shows almost nothing of this
    r.render(view(30000, std::vector<uint16_t>(8, 17000)), true, 1000000, out);
    int farthest = 0;
    for (auto& c : out) {
        CHECK(sum(c) > 60);
        for (auto& d : out) farthest = std::max(farthest, distance(c, d));
    }
    CHECK(farthest > 300);  // not one colour
}

TEST(leds_disco_follows_the_loudness_of_the_bands_with_an_automatic_gain) {
    Settings s = discoSettings(8);
    std::vector<Rgb> quiet, loud;
    {
        sp::Renderer r;
        r.configure(s);
        r.render(view(20000, {9000, 3000, 3000, 3000}), true, 1000000, quiet);
    }
    {
        sp::Renderer r;
        r.configure(s);
        r.render(view(40000, {45000, 15000, 15000, 15000}), true, 1000000, loud);  // the same picture, five times louder
    }
    int q = 0, l = 0;
    for (int i = 0; i < 8; i++) {
        q = std::max(q, sum(quiet[i]));
        l = std::max(l, sum(loud[i]));
    }
    CHECK(q > 0 && l > 0);
    CHECK(q * 10 > l * 7);  // the quiet track is not much darker than the loud one
    CHECK(sum(loud[0]) > sum(loud[7]));  // the loud band is brighter than the others
}

TEST(leds_disco_is_dark_without_sound_and_never_white) {
    Settings s = discoSettings(12);
    sp::Renderer r;
    r.configure(s);
    std::vector<Rgb> out;
    r.render(view(0, std::vector<uint16_t>(8, 0)), true, 1000000, out);
    for (auto& c : out) CHECK_EQ(sum(c), 0);
    // beats and loud music: a colour flash, no LED near white
    for (int frame = 0; frame < 30; frame++) {
        r.render(view(60000, std::vector<uint16_t>(8, 60000), frame % 5 == 0 ? 1.f : 0.f), true, 1000000 + frame * 16666, out);
        for (auto& c : out) {
            int top = std::max(c.r, std::max(c.g, c.b));
            int low = std::min(c.r, std::min(c.g, c.b));
            CHECK(low * 2 <= top);
        }
    }
}

TEST(leds_disco_colours_move_with_time_and_a_beat_changes_them) {
    Settings s = discoSettings(10);
    sp::Renderer r;
    r.configure(s);
    std::vector<Rgb> first, later, beat, after;
    auto frame = [&](int64_t at, float peak, std::vector<Rgb>& out) { r.render(view(30000, std::vector<uint16_t>(8, 30000), peak), true, at, out); };
    frame(1000000, 0.f, first);
    frame(3000000, 0.f, later);
    int moved = 0;
    for (int i = 0; i < 10; i++) moved += distance(first[i], later[i]);
    CHECK(moved > 100);  // the colours drift along the strip
    frame(3016666, 1.f, beat);
    frame(3033333, 0.f, after);
    int jumped = 0;
    for (int i = 0; i < 10; i++) jumped += distance(later[i], after[i]);
    CHECK(jumped > 300);  // a beat jumps to other colours and they stay
    // without the flash on beats the beats are ignored
    s.peakFlash = false;
    sp::Renderer q;
    q.configure(s);
    std::vector<Rgb> a, b;
    q.render(view(30000, std::vector<uint16_t>(8, 30000), 0.f), true, 1000000, a);
    q.render(view(30000, std::vector<uint16_t>(8, 30000), 1.f), true, 1016666, b);
    int same = 0;
    for (int i = 0; i < 10; i++) same += distance(a[i], b[i]);
    CHECK(same < 150);  // only the slow drift of one picture
}

TEST(leds_a_steady_level_stays_steady_in_every_mode) {
    for (const char* mode : {"spectrum", "disco"}) {
        Settings s = discoSettings(6);
        s.mode = mode;
        s.palette = "single";
        s.peakFlash = false;
        s.smoothing = 60;
        sp::Renderer r;
        r.configure(s);
        std::vector<Rgb> first, next;
        r.render(view(30000, std::vector<uint16_t>(4, 40000)), true, 1000000, first);
        for (int frame = 1; frame < 6; frame++) {
            r.render(view(30000, std::vector<uint16_t>(4, 40000)), true, 1000000 + frame * 16666, next);
            for (int i = 0; i < 6; i++) CHECK(sum(next[i]) * 10 >= sum(first[i]) * 9);  // no flicker down by a fifth and up again
        }
    }
}

TEST(leds_disco_mirror_is_symmetrical) {
    Settings s = discoSettings(9);
    s.mirror = true;
    sp::Renderer r;
    r.configure(s);
    std::vector<Rgb> out;
    r.render(view(30000, {40000, 30000, 20000, 10000}), true, 1000000, out);
    for (int i = 0; i < 4; i++) CHECK_EQ(distance(out[i], out[8 - i]), 0);
    CHECK(sum(out[4]) > 0);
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

TEST(leds_the_preview_for_the_screen_is_the_picture_before_the_gamma_of_the_strip) {
    // the strip needs a gamma curve; a screen has its own: the web UI must not show the corrected values (they look far too dark)
    Settings s;
    s.ledCount = 3;
    s.brightness = 128;
    s.palette = "single";
    s.hue = 0;
    s.peakFlash = false;
    s.smoothing = 0;
    sp::Renderer r;
    r.configure(s);
    std::vector<Rgb> out;
    r.render(view(65535, {65535, 65535}), true, 1000000, out);
    const std::vector<Rgb>& shown = r.preview();
    CHECK_EQ(shown.size(), (size_t)3);
    CHECK(out[0].r > 0 && out[0].r < 70);  // (128/255)^2.2 of full: what the strip gets
    CHECK(shown[0].r > 120 && shown[0].r <= 130);  // 128/255 of full: what the screen shows
    CHECK(shown[0].g == 0 && shown[0].b == 0);
    s.brightness = 255;
    r.configure(s);
    r.render(view(65535, {65535, 65535}), true, 1016666, out);
    CHECK_EQ(r.preview()[0].r, 255);
    CHECK_EQ(out[0].r, 255);
}

TEST(leds_the_idle_picture_has_a_preview_too) {
    Settings s;
    s.ledCount = 4;
    sp::Renderer r;
    r.configure(s);
    std::vector<Rgb> out;
    sp::VizView none;
    r.render(none, false, 1000000, out);
    CHECK_EQ(r.preview().size(), (size_t)4);
    int shown = 0, sent = 0;
    for (size_t i = 0; i < 4; i++) {
        shown += sum(r.preview()[i]);
        sent += sum(out[i]);
    }
    CHECK(shown > sent);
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

// ---- a strip with fewer LEDs than bands: every band must show on the strip (a strip of 8 LEDs showed two flashing LEDs and slowly drifting colours
// on the others: every LED read one point of the 32 bands, and a loud band between two points was not seen at all)

// the bands as a spectrum: band `loud` at full, the others silent
static std::vector<uint16_t> oneBand(size_t bins, size_t loud) {
    std::vector<uint16_t> v(bins, 0);
    v[loud] = 60000;
    return v;
}

static int brightest(const std::vector<Rgb>& out) {
    int at = 0;
    for (size_t i = 1; i < out.size(); i++)
        if (sum(out[i]) > sum(out[at])) at = (int)i;
    return at;
}

TEST(leds_spectrum_every_band_shows_on_a_short_strip) {
    for (int leds : {4, 8, 12}) {
        for (size_t band = 0; band < 32; band++) {
            Settings s;
            s.ledCount = leds;
            s.brightness = 255;
            s.peakFlash = false;
            s.smoothing = 0;
            sp::Renderer r;
            r.configure(s);
            std::vector<Rgb> out;
            r.render(view(30000, oneBand(32, band)), true, 1000000, out);
            int lit = 0;
            for (auto& c : out) lit += sum(c) > 100 ? 1 : 0;
            CHECK(lit >= 1);  // a loud band is seen, whichever it is
            // and it is seen where it belongs: the strip runs from the low to the high bands
            int expected = (int)((band + 0.5f) * leds / 32.f);
            CHECK(std::abs(brightest(out) - expected) <= 1);
        }
    }
}

TEST(leds_disco_every_band_shows_on_a_short_strip_as_the_brightest_led) {
    for (size_t band = 0; band < 32; band++) {
        Settings s = discoSettings(8);
        sp::Renderer r;
        r.configure(s);
        std::vector<Rgb> out;
        r.render(view(30000, oneBand(32, band)), true, 1000000, out);
        int expected = (int)((band + 0.5f) * 8 / 32.f);
        CHECK(std::abs(brightest(out) - expected) <= 1);
        // clearly brighter than the LED farthest from it: the others are not just as bright (the picture is not a drifting glow)
        int farthest = expected < 4 ? 7 : 0;
        CHECK(sum(out[brightest(out)]) > 2 * sum(out[farthest]));
    }
}

TEST(leds_spectrum_mirror_on_a_short_strip_puts_the_low_bands_in_the_middle) {
    Settings s;
    s.ledCount = 8;
    s.brightness = 255;
    s.peakFlash = false;
    s.smoothing = 0;
    s.mirror = true;
    sp::Renderer low, high;
    low.configure(s);
    high.configure(s);
    std::vector<Rgb> a, b;
    low.render(view(30000, oneBand(32, 1)), true, 1000000, a);
    high.render(view(30000, oneBand(32, 30)), true, 1000000, b);
    CHECK(sum(a[3]) > 100 || sum(a[4]) > 100);
    CHECK(sum(a[0]) < sum(a[3]) && sum(a[7]) < sum(a[4]));
    CHECK(sum(b[0]) > 100 || sum(b[7]) > 100);
    CHECK(sum(b[3]) < sum(b[0]) + sum(b[7]));
}

TEST(leds_a_long_strip_keeps_its_picture_a_loud_band_lights_a_few_neighbours) {
    Settings s;
    s.ledCount = 60;
    s.brightness = 255;
    s.peakFlash = false;
    s.smoothing = 0;
    sp::Renderer r;
    r.configure(s);
    std::vector<Rgb> out;
    r.render(view(30000, oneBand(32, 10)), true, 1000000, out);
    int lit = 0;
    for (auto& c : out) lit += sum(c) > 15 ? 1 : 0;
    CHECK(lit >= 2 && lit <= 8);
    CHECK(std::abs(brightest(out) - 19) <= 2);  // band 10 of 32 is at 10/31 of 60 LEDs
}

// the bands of every LED of a strip of 8 with 32 bands: from the band nearest to the start of its part of the strip to the one nearest to its end (the bands
// at the borders belong to both LEDs, no band to none)
TEST(leds_spectrum_each_led_of_a_short_strip_shows_exactly_the_bands_of_its_part) {
    const int first[8] = {0, 4, 8, 12, 16, 19, 23, 27};
    const int last[8] = {4, 8, 12, 16, 19, 23, 27, 31};
    for (int band = 0; band < 32; band++) {
        Settings s;
        s.ledCount = 8;
        s.brightness = 255;
        s.palette = "single";  // one colour: the brightness tells
        s.peakFlash = false;
        s.smoothing = 0;
        sp::Renderer r;
        r.configure(s);
        std::vector<Rgb> out;
        r.render(view(30000, oneBand(32, (size_t)band)), true, 1000000, out);
        for (int led = 0; led < 8; led++) {
            bool shown = sum(out[led]) > 100;
            bool belongs = band >= first[led] && band <= last[led];
            CHECK(shown == belongs);
        }
    }
}

TEST(leds_spectrum_a_long_strip_is_smooth_between_two_bands) {
    Settings s;
    s.ledCount = 60;
    s.brightness = 255;
    s.palette = "single";
    s.peakFlash = false;
    s.smoothing = 0;
    sp::Renderer r;
    r.configure(s);
    std::vector<Rgb> out;
    r.render(view(30000, oneBand(32, 10)), true, 1000000, out);
    // from the loud band to the quiet one beside it the LEDs get dimmer step by step (about two LEDs per band)
    std::set<int> levels;
    for (int i = 19; i <= 22; i++) levels.insert(sum(out[i]));
    CHECK(levels.size() >= 3);
    CHECK(sum(out[19]) > sum(out[20]) && sum(out[20]) > sum(out[21]));
}

TEST(leds_spectrum_mirror_with_an_odd_number_of_leds_shows_the_low_bands_on_the_middle_led) {
    Settings s;
    s.ledCount = 9;
    s.brightness = 255;
    s.palette = "single";
    s.peakFlash = false;
    s.smoothing = 0;
    s.mirror = true;
    sp::Renderer r;
    r.configure(s);
    std::vector<Rgb> out;
    r.render(view(30000, oneBand(32, 3)), true, 1000000, out);  // the middle LED covers both sides of the fold: the lowest bands up to band 3
    CHECK(sum(out[4]) > 100);
    CHECK_EQ(sum(out[0]), 0);
    CHECK_EQ(sum(out[8]), 0);
}

// ---- onsets of any strength: the server sends one for every rise of the energy of 2 dB or more (strength 1 to 255 of 255); in loud music most are weak (0.03 to 0.3)
TEST(leds_the_amount_of_an_onset_grows_with_its_strength_and_a_weak_one_is_still_clearly_there) {
    CHECK_EQ(sp::onsetAmount(0.f), 0.f);
    CHECK_EQ(sp::onsetAmount(-1.f), 0.f);
    CHECK_EQ(sp::onsetAmount(0.029f), 0.f);       // below about strength 8 of 255: the noise of the detector
    CHECK(std::fabs(sp::onsetAmount(0.03f) - 0.316f) < 0.01f);
    CHECK(std::fabs(sp::onsetAmount(0.075f) - 0.5f) < 0.01f);
    CHECK(std::fabs(sp::onsetAmount(0.15f) - 0.707f) < 0.01f);
    CHECK_EQ(sp::onsetAmount(0.3f), 1.f);
    CHECK_EQ(sp::onsetAmount(1.f), 1.f);
    CHECK(sp::onsetAmount(0.1f) < sp::onsetAmount(0.2f));
}

static int total(const std::vector<Rgb>& v) {
    int t = 0;
    for (auto& c : v) t += sum(c);
    return t;
}

TEST(leds_a_weak_onset_flashes_the_strip_and_one_below_the_limit_does_not) {
    Settings s;
    s.ledCount = 6;
    s.brightness = 255;
    s.mode = "pulse";
    auto flashed = [&](float peak) {
        sp::Renderer r;
        r.configure(s);
        std::vector<Rgb> out;
        r.render(view(0, {0, 0}), true, 1000000, out);
        r.render(view(0, {0, 0}, peak), true, 1016666, out);
        return total(out);
    };
    int none = flashed(0.f);
    int weak = flashed(0.1f);
    int strong = flashed(0.6f);
    CHECK_EQ(none, 0);
    CHECK(weak > 600);          // 6 LEDs: clearly lit
    CHECK(strong > weak);
    CHECK_EQ(flashed(0.02f), 0);
    // the same in the other modes
    s.mode = "vu";
    CHECK(flashed(0.1f) > 600);
    s.mode = "spectrum";
    CHECK(flashed(0.1f) > 600);
    CHECK_EQ(flashed(0.02f), 0);
}

TEST(leds_disco_a_weak_onset_changes_the_colours_like_a_strong_one) {
    auto jump = [&](float peak) {
        Settings s = discoSettings(10);
        sp::Renderer r;
        r.configure(s);
        std::vector<Rgb> before, after;
        auto frame = [&](int64_t at, float p, std::vector<Rgb>& out) { r.render(view(30000, std::vector<uint16_t>(8, 30000), p), true, at, out); };
        frame(1000000, 0.f, before);
        frame(1016666, peak, after);
        frame(1033333, 0.f, after);
        int d = 0;
        for (int i = 0; i < 10; i++) d += distance(before[i], after[i]);
        return d;
    };
    CHECK(jump(0.f) < 150);        // only the slow drift
    CHECK(jump(0.1f) > 300);       // a weak onset (strength 25 of 255)
    CHECK(jump(0.04f) > 300);      // a very weak one (strength 10)
    CHECK(jump(0.02f) < 150);      // below the limit
    CHECK(jump(0.6f) > 300);
}

TEST(leds_disco_the_fading_of_one_onset_is_not_a_second_one_and_a_new_rise_is) {
    Settings s = discoSettings(10);
    sp::Renderer r;
    r.configure(s);
    std::vector<Rgb> a, b, c, d, e;
    auto frame = [&](int64_t at, float p, std::vector<Rgb>& out) { r.render(view(30000, std::vector<uint16_t>(8, 30000), p), true, at, out); };
    frame(1000000, 0.f, a);
    frame(1016666, 0.3f, b);   // the onset: the colours jump
    frame(1033333, 0.25f, c);  // fading
    frame(1050000, 0.2f, d);   // fading
    int fading = 0;
    for (int i = 0; i < 10; i++) fading += distance(c[i], d[i]);
    CHECK(fading < 150);       // no second jump while it fades
    frame(1066666, 0.4f, e);   // the next onset is stronger than what is left of the last: a rise
    int second = 0;
    for (int i = 0; i < 10; i++) second += distance(d[i], e[i]);
    CHECK(second > 300);
}

static int brightness(const std::vector<Rgb>& v) {  // the colours are at full value, so the strongest channel is the level of the LED
    int t = 0;
    for (auto& c : v) t += std::max(c.r, std::max(c.g, c.b));
    return t;
}

TEST(leds_disco_a_stronger_onset_lifts_the_strip_more_and_a_weak_one_does_not_take_back_a_lift) {
    std::vector<uint16_t> bands = {30000, 5000, 5000, 5000, 5000, 5000, 5000, 5000};  // room above most LEDs
    auto run = [&](std::vector<float> peaks) {
        Settings s = discoSettings(10);
        sp::Renderer r;
        r.configure(s);
        std::vector<Rgb> out;
        int64_t at = 1000000;
        for (float p : peaks) {
            r.render(view(30000, bands, p), true, at, out);
            at += 16666;
        }
        return brightness(out);
    };
    int none = run({0.f, 0.f});
    int weak = run({0.f, 0.05f});
    int strong = run({0.f, 0.6f});
    CHECK(weak > none + 20);
    CHECK(strong > weak + 20);
    // a strong onset and, two pictures later, a weaker one: the lift of the strong one is not replaced by the smaller lift of the weak one
    int both = run({0.f, 0.6f, 0.f, 0.1f});
    int onlyWeak = run({0.f, 0.f, 0.f, 0.1f});
    CHECK(both > onlyWeak + 20);
}

TEST(leds_disco_a_new_configuration_forgets_the_last_peak) {
    Settings s = discoSettings(10);
    auto bands = std::vector<uint16_t>(8, 30000);
    sp::Renderer fresh;
    fresh.configure(s);
    std::vector<Rgb> expected;
    fresh.render(view(30000, bands, 0.4f), true, 1016666, expected);   // the first picture with an onset: the colours jump
    sp::Renderer r;
    r.configure(s);
    std::vector<Rgb> before, after;
    r.render(view(30000, bands, 0.4f), true, 1000000, before);
    r.configure(s);
    r.render(view(30000, bands, 0.4f), true, 1016666, after);          // the same value as before, but the renderer starts again: the same onset
    int d = 0;
    for (int i = 0; i < 10; i++) d += distance(expected[i], after[i]);
    CHECK(d < 30);
}
