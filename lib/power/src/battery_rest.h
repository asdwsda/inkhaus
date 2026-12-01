#pragma once
// Resting battery voltage (task 135). A single reading sags under Wi-Fi / e-ink load; the median of the last
// few samples does not. Pure logic: the caller supplies the samples and the time.
#include <cstdint>

namespace power {

constexpr int kRestSamples = 5;
constexpr int32_t kRestIntervalS = 15;

// Median of n values (n >= 1); 0 when n <= 0.
int32_t median_mv(const int32_t* v, int n);

class RestingBattery {
public:
    // Ring of the last kRestSamples readings; readings <= 0 are ignored.
    void push(int32_t mv);
    int count() const { return n_; }
    // Median of what has been pushed (0 = none yet).
    int32_t mv() const { return median_mv(buf_, n_); }
    // True when one more sample is wanted: always while empty, then once per kRestIntervalS.
    bool due(int32_t now_s) const { return n_ == 0 || now_s - last_s_ >= kRestIntervalS || now_s < last_s_; }
    void mark(int32_t now_s) { last_s_ = now_s; }

private:
    int32_t buf_[kRestSamples] = {};
    int n_ = 0;
    int head_ = 0;
    int32_t last_s_ = 0;
};

}  // namespace power
