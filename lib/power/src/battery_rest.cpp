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
