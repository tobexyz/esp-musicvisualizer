// (A copy of esp-device-kit/src/hold_gesture.h until the visualizer moves to the kit.)
// The gesture that opens the pairing window of a device: the button held for 2 seconds and released before the 10 seconds of the factory reset (a hold of 8 seconds or
// more is left alone, so that the way to the reset is not mistaken for a pairing). Plain C++ (tested on the computer).
#pragma once
#include <cstdint>

namespace kit {

class HoldGesture {
public:
    static constexpr uint32_t kMinHoldMs = 2000;
    static constexpr uint32_t kMaxHoldMs = 8000;

    /// Call often with the state of the button and a millisecond counter (it may wrap). @return true once, at the release of a hold that counts
    bool update(bool pressed, uint32_t nowMs) {
        if (pressed) {
            if (!down_) {
                down_ = true;
                since_ = nowMs;
            }
            return false;
        }
        if (!down_) return false;
        down_ = false;
        uint32_t held = nowMs - since_;
        return held >= kMinHoldMs && held < kMaxHoldMs;
    }
    /// The button is down now, and for how long.
    bool down() const { return down_; }
    uint32_t heldMs(uint32_t nowMs) const { return down_ ? nowMs - since_ : 0; }

private:
    bool down_ = false;
    uint32_t since_ = 0;
};

}  // namespace kit
