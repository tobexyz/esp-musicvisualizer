#include "data_watch.h"

namespace sp {

bool DataWatch::stale(const VizView& view, int64_t nowMicros) {
    if (!view.active || view.spectrum.empty()) {
        known_ = false;  // no stream, or no frame yet: what comes next is new
        return false;
    }
    if (!known_ || view.loudness != loudness_ || view.spectrum != spectrum_) {
        known_ = true;
        loudness_ = view.loudness;
        spectrum_ = view.spectrum;
        changedAt_ = nowMicros;
        return false;
    }
    return nowMicros - changedAt_ > limit_;
}

}  // namespace sp
