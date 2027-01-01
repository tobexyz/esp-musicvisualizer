#include "check.h"
#include "data_watch.h"

using sp::DataWatch;
using sp::VizView;

static VizView picture(int loudness, std::vector<uint16_t> spectrum, bool active = true) {
    VizView v;
    v.active = active;
    v.loudness = loudness;
    v.spectrum = std::move(spectrum);
    return v;
}

static const int64_t kSecond = 1000000;

TEST(watch_data_that_keeps_changing_is_never_stale) {
    DataWatch w;
    for (int i = 0; i < 400; i++) CHECK(!w.stale(picture(30000, {(uint16_t)(1000 + i), 2000}), i * 16666));
}

TEST(watch_data_that_stops_changing_is_stale_after_the_limit) {
    DataWatch w(1500000);
    CHECK(!w.stale(picture(30000, {1000, 2000}), 10 * kSecond));
    CHECK(!w.stale(picture(30000, {1000, 2000}), 10 * kSecond + 1500000));   // exactly the limit: not yet
    CHECK(w.stale(picture(30000, {1000, 2000}), 10 * kSecond + 1500001));
    CHECK(w.stale(picture(30000, {1000, 2000}), 20 * kSecond));              // and it stays so
}

TEST(watch_a_change_of_the_spectrum_or_of_the_loudness_ends_the_stale_state) {
    DataWatch w;
    w.stale(picture(30000, {1000, 2000}), 0);
    CHECK(w.stale(picture(30000, {1000, 2000}), 5 * kSecond));
    CHECK(!w.stale(picture(30000, {1000, 2001}), 5 * kSecond + 16666));      // one bin differs
    CHECK(!w.stale(picture(30000, {1000, 2001}), 6 * kSecond));              // 1 second after the change: still fresh
    CHECK(w.stale(picture(30000, {1000, 2001}), 7 * kSecond));
    CHECK(!w.stale(picture(30001, {1000, 2001}), 7 * kSecond + 16666));      // only the loudness differs
    CHECK(!w.stale(picture(30001, {1000, 2001}), 8 * kSecond));
}

TEST(watch_no_picture_yet_or_no_stream_is_not_stale_and_starts_the_time_again) {
    DataWatch w;
    CHECK(!w.stale(picture(-1, {}), 100 * kSecond));                          // the stream has begun, no frame yet
    CHECK(!w.stale(picture(-1, {}, false), 200 * kSecond));                   // no stream
    CHECK(!w.stale(picture(30000, {1000}), 300 * kSecond));                   // the first data
    CHECK(!w.stale(picture(30000, {1000}), 301 * kSecond));
    CHECK(w.stale(picture(30000, {1000}), 302 * kSecond));
    CHECK(!w.stale(picture(-1, {}, false), 303 * kSecond));                   // the stream ended: forgotten
    CHECK(!w.stale(picture(30000, {1000}), 304 * kSecond));                   // the same data in a new stream is new data
    CHECK(!w.stale(picture(30000, {1000}), 305 * kSecond));
    CHECK(w.stale(picture(30000, {1000}), 306 * kSecond));
}

TEST(watch_digital_silence_that_goes_on_is_stale_too) {
    DataWatch w;
    CHECK(!w.stale(picture(0, {0, 0, 0}), 0));
    CHECK(w.stale(picture(0, {0, 0, 0}), 2 * kSecond));
}

TEST(watch_a_stream_without_a_frame_stays_not_stale_however_long_it_takes) {
    DataWatch w;
    CHECK(!w.stale(picture(-1, {}), 0));
    CHECK(!w.stale(picture(-1, {}), 10 * kSecond));
    CHECK(!w.stale(picture(-1, {}), 20 * kSecond));
    // the same after data: a stream that was cleared (no frame yet) is not stale either, and the data after it is new
    w.stale(picture(30000, {1000}), 30 * kSecond);
    CHECK(!w.stale(picture(-1, {}), 40 * kSecond));
    CHECK(!w.stale(picture(-1, {}), 50 * kSecond));
}

TEST(watch_a_view_without_a_stream_is_never_stale_whatever_it_holds) {
    DataWatch w;
    CHECK(!w.stale(picture(30000, {1000}, false), 0));
    CHECK(!w.stale(picture(30000, {1000}, false), 10 * kSecond));
    w.stale(picture(30000, {1000}), 20 * kSecond);
    CHECK(!w.stale(picture(30000, {1000}, false), 25 * kSecond));  // forgets
    CHECK(!w.stale(picture(30000, {1000}), 26 * kSecond));         // the same data as new
}
