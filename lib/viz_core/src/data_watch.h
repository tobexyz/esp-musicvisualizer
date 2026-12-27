// Tells that the data of the server has stopped: the picture of the strip should not hold the last frame for ever (the server sends nothing while it is busy or the
// music is paused; the view of the stream then stays as it was).
#pragma once
#include <cstdint>
#include <vector>

#include "visualizer.h"

namespace sp {

class DataWatch {
public:
    /// @param limitMicros how long the data may stay exactly as it is (at 10 to 50 sets per second real music changes in every set)
    explicit DataWatch(int64_t limitMicros = 1500000) : limit_(limitMicros) {}

    /// @return true if the spectrum and the loudness of the view have not changed for longer than the limit. A view without stream or without a frame is never stale.
    bool stale(const VizView& view, int64_t nowMicros);

private:
    int64_t limit_;
    bool known_ = false;
    int64_t changedAt_ = 0;
    int loudness_ = -1;
    std::vector<uint16_t> spectrum_;
};

}  // namespace sp
