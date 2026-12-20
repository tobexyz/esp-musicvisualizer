#include "check.h"
#include "hold_gesture.h"

TEST(hold_gesture_a_short_press_does_nothing) {
    kit::HoldGesture g;
    CHECK(!g.update(true, 1000));
    CHECK(!g.update(true, 2500));
    CHECK(!g.update(false, 2900));  // 1.9 s
}

TEST(hold_gesture_two_seconds_counts_at_the_release) {
    kit::HoldGesture g;
    CHECK(!g.update(false, 0));
    CHECK(!g.update(true, 5000));
    CHECK(!g.update(true, 7500));  // not at 2 s, only at the release
    CHECK(g.update(false, 7000 + 0));
    CHECK(!g.update(false, 7100));  // once
}

TEST(hold_gesture_the_way_to_the_factory_reset_is_not_a_pairing) {
    kit::HoldGesture g;
    CHECK(!g.update(true, 0));
    CHECK(!g.update(true, 7999));
    CHECK(!g.update(false, 8000));  // 8 s or more: left alone
    kit::HoldGesture h;
    h.update(true, 0);
    CHECK(h.update(false, 7999));
}

TEST(hold_gesture_survives_the_wrap_of_the_counter) {
    kit::HoldGesture g;
    uint32_t start = 0xFFFFFC00u;  // 1024 ms before the wrap
    CHECK(!g.update(true, start));
    CHECK(g.update(false, start + 2500u));
    CHECK_EQ(g.heldMs(1), (uint32_t)0);
}

TEST(hold_gesture_reports_how_long_the_button_is_down) {
    kit::HoldGesture g;
    g.update(true, 100);
    CHECK(g.down());
    CHECK_EQ(g.heldMs(1600), (uint32_t)1500);
}
