#include <string>

#include "check.h"
#include "viz_stats.h"

using sp::VizStats;
using sp::VizView;

static VizView picture(int loudness, std::vector<uint16_t> spectrum, float peak = 0.f) {
    VizView v;
    v.active = true;
    v.loudness = loudness;
    v.spectrum = std::move(spectrum);
    v.peak = peak;
    return v;
}

static bool has(const std::string& text, const char* part) { return text.find(part) != std::string::npos; }

TEST(stats_without_data_say_so) {
    VizStats s;
    s.add(VizView(), false, 0.f);
    CHECK(has(s.report(5.f), "no visualizer data"));
    CHECK(has(VizStats().report(5.f), "no visualizer data"));
}

TEST(stats_count_the_sets_of_data_not_the_pictures) {
    VizStats s;
    // 60 sets over 2 seconds, every set shown in two pictures (the strip draws 60 pictures per second, the data comes at 30)
    for (int i = 0; i < 60; i++) {
        VizView v = picture(30000, {(uint16_t)(1000 + i), 2000});
        s.add(v, true, 0.5f);
        s.add(v, true, 0.5f);
    }
    std::string r = s.report(2.f);
    CHECK(has(r, "30.0 sets/s"));
}

TEST(stats_count_a_beat_when_the_peak_rises_above_the_limit) {
    VizStats s;
    // one beat lasts several pictures (the peak fades): it counts once; two beats in 1 second
    float peaks[] = {0.f, 0.f, 1.f, 0.8f, 0.5f, 0.2f, 0.f, 0.f, 0.9f, 0.6f, 0.3f, 0.f};
    for (float p : peaks) s.add(picture(30000, {1000, 2000}, p), true, 0.5f);
    CHECK(has(s.report(1.f), "2.0 beats/s"));
    // a peak that stays low is no beat
    VizStats low;
    for (int i = 0; i < 10; i++) low.add(picture(30000, {1000}, 0.5f), true, 0.5f);
    CHECK(has(low.report(1.f), "0.0 beats/s"));
}

TEST(stats_tell_how_loud_the_strongest_band_is_and_how_it_moves) {
    VizStats s;
    s.add(picture(20000, {6553, 1000}), true, 0.5f);    // strongest band 10 %
    s.add(picture(40000, {1000, 32767}), true, 0.5f);   // 50 %
    s.add(picture(60000, {65535, 1000}), true, 0.5f);   // 100 %
    std::string r = s.report(1.f);
    CHECK(has(r, "strongest band 10..100% (mean 53%)"));
    CHECK(has(r, "loudness 31..92%"));
}

TEST(stats_tell_how_bright_the_strip_is_and_how_often_it_is_nearly_full) {
    VizStats s;
    float levels[] = {0.2f, 0.9f, 0.85f, 0.6f};
    for (float l : levels) s.add(picture(30000, {1000, 2000}), true, l);
    std::string r = s.report(1.f);
    CHECK(has(r, "LEDs mean 64%"));
    CHECK(has(r, "above 80% for 50% of the time"));
}

TEST(stats_start_again_after_a_report) {
    VizStats s;
    s.add(picture(30000, {65535}), true, 1.f);
    s.report(1.f);
    s.add(picture(30000, {6553}), true, 0.1f);
    std::string r = s.report(1.f);
    CHECK(has(r, "strongest band 10..10%"));
    CHECK(has(r, "LEDs mean 10%"));
}
