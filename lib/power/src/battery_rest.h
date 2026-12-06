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
    // Forget all samples (after an unplug: readings from before are stale, take fresh ones).
    void clear() { n_ = 0; head_ = 0; }

private:
    int32_t buf_[kRestSamples] = {};
    int n_ = 0;
    int head_ = 0;
    int32_t last_s_ = 0;
};

// Task 143: on USB the pin voltage is the charger output (~4.2 V flat), never a battery reading. The voltage
// the app uses is the live resting median when NOT on USB (0 = none yet falls back to the stored value), and the
// stored resting value (last one taken off USB, 0 = unknown) when on USB. Returns 0 when nothing is known.
int32_t pick_resting_mv(bool usb, int32_t live_mv, int32_t stored_mv);
// Persist a new resting value only off USB and when it moved by >= kRestStoreDeltaMv (cheap NVS writes).
constexpr int32_t kRestStoreDeltaMv = 15;
bool should_store_rest_mv(bool usb, int32_t stored_mv, int32_t mv);

// Task 145: the stored resting value is dropped when it can no longer be true: after a power-on reset on USB (the
// cell may have been charged or swapped while we were off) and while the charger is charging. Never off USB.
bool should_clear_rest_mv(bool usb, bool charging, bool power_on_reset);

}  // namespace power
