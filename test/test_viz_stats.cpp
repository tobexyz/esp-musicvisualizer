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

TEST(stats_count_every_onset_however_weak_and_say_how_strong_the_strongest_is) {
    VizStats s;
    // an onset is a jump of the peak value, which then fades: two onsets in 1 second, the second one weak
    float peaks[] = {0.f, 0.f, 0.8f, 0.6f, 0.4f, 0.2f, 0.f, 0.f, 0.05f, 0.03f, 0.01f, 0.f};
    for (float p : peaks) s.add(picture(30000, {1000, 2000}, p), true, 0.5f);
    std::string r = s.report(1.f);
    CHECK(has(r, "2.0 onsets/s (strongest 80%)"));
    // no peaks at all
    VizStats none;
    for (int i = 0; i < 10; i++) none.add(picture(30000, {1000}, 0.f), true, 0.5f);
    CHECK(has(none.report(1.f), "0.0 onsets/s (strongest 0%)"));
    // one onset that is faded a little and then rises again counts twice
    VizStats again;
    float p2[] = {0.5f, 0.4f, 0.45f};
    for (float p : p2) again.add(picture(30000, {1000}, p), true, 0.5f);
    CHECK(has(again.report(1.f), "2.0 onsets/s"));
    // a rise of less than a thousandth is no onset
    VizStats same;
    for (int i = 0; i < 4; i++) same.add(picture(30000, {1000}, 0.3f + 0.0001f * i), true, 0.5f);
    CHECK(has(same.report(1.f), "1.0 onsets/s"));
    // a rise of 0.005 is one
    VizStats small;
    float p3[] = {0.3f, 0.305f};
    for (float p : p3) small.add(picture(30000, {1000}, p), true, 0.5f);
    CHECK(has(small.report(1.f), "2.0 onsets/s"));
    // the rate is per second of the report
    VizStats slow;
    slow.add(picture(30000, {1000}, 0.5f), true, 0.5f);
    slow.add(picture(30000, {1000}, 0.f), true, 0.5f);
    slow.add(picture(30000, {1000}, 0.5f), true, 0.5f);
    CHECK(has(slow.report(2.f), "1.0 onsets/s"));
}

TEST(stats_the_strongest_onset_starts_again_after_a_report_but_the_fade_does_not_count_twice) {
    VizStats s;
    s.add(picture(30000, {1000}, 0.9f), true, 0.5f);
    s.report(1.f);
    s.add(picture(30000, {1000}, 0.5f), true, 0.5f);   // the fade of the same onset: no new onset, and not the strongest
    std::string r = s.report(1.f);
    CHECK(has(r, "0.0 onsets/s (strongest 50%)"));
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

TEST(stats_say_how_many_frames_arrive_per_second_and_whether_the_clock_is_synchronised) {
    VizStats s;
    s.add(picture(30000, {1000}), true, 0.5f);
    CHECK(!has(s.report(1.f), "frames/s"));        // nothing known about the link: no words about it
    s.setLink(500, true, true);                          // 500 frames received so far (the first report has no earlier number: all of them count)
    s.add(picture(30000, {1000}), true, 0.5f);
    std::string a = s.report(5.f);
    CHECK(has(a, "received 100.0 frames/s"));
    CHECK(has(a, "clock synchronised, playback yes"));
    s.setLink(500, false, false);                         // none in the next 5 seconds, and the clock is lost
    s.add(picture(30000, {1000}), true, 0.5f);
    std::string b = s.report(5.f);
    CHECK(has(b, "received 0.0 frames/s"));
    CHECK(has(b, "clock NOT synchronised, playback no"));
    s.setLink(750, true, true);
    s.add(picture(30000, {1000}), true, 0.5f);
    CHECK(has(s.report(5.f), "received 50.0 frames/s"));
}

TEST(stats_a_counter_that_starts_again_after_a_new_connection_is_not_negative) {
    VizStats s;
    s.setLink(1000, true, true);
    s.add(picture(30000, {1000}), true, 0.5f);
    s.report(1.f);
    s.setLink(40, true, true);                           // a new session counts from 0 again
    s.add(picture(30000, {1000}), true, 0.5f);
    CHECK(has(s.report(1.f), "received 40.0 frames/s"));
}
