#include "battery_rest.h"

#include <algorithm>

namespace power {

int32_t median_mv(const int32_t* v, int n) {
    if (n <= 0) return 0;
    int32_t t[kRestSamples * 4];
    n = std::min(n, int(sizeof t / sizeof t[0]));
    std::copy(v, v + n, t);
    std::sort(t, t + n);
    return t[n / 2];
}

void RestingBattery::push(int32_t mv) {
    if (mv <= 0) return;
    buf_[head_] = mv;
    head_ = (head_ + 1) % kRestSamples;
    if (n_ < kRestSamples) ++n_;
}

}  // namespace power

namespace power {

int32_t pick_resting_mv(bool usb, int32_t live_mv, int32_t stored_mv) {
    if (usb) return stored_mv > 0 ? stored_mv : 0;
    return live_mv > 0 ? live_mv : (stored_mv > 0 ? stored_mv : 0);
}

bool should_store_rest_mv(bool usb, int32_t stored_mv, int32_t mv) {
    if (usb || mv <= 0) return false;
    if (stored_mv <= 0) return true;
    const int32_t d = mv > stored_mv ? mv - stored_mv : stored_mv - mv;
    return d >= kRestStoreDeltaMv;
}

bool should_clear_rest_mv(bool usb, bool charging, bool power_on_reset) {
    return usb && (charging || power_on_reset);
}

}  // namespace power
