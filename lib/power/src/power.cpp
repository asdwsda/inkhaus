#include "power.h"

#include <algorithm>

namespace power {

Session decide_session(WakeReason reason, int32_t battery_mv, int32_t limit_mv, bool usb) {
    if (usb ? false : below_low_battery(battery_mv, limit_mv)) return Session::LowBattery;
    if (reason == WakeReason::RtcAlarm) return Session::ScheduledRefresh;
    return Session::Interactive;
}

void IdleTimer::start(int64_t now) {
    last_input_ = now;
    busy_ = false;
}
void IdleTimer::on_input(int64_t now) { last_input_ = now; }

bool IdleTimer::should_sleep(int64_t now) const {
    const int64_t idle = now - last_input_;
    const int64_t cap = std::max<int64_t>(kIdleHardCapS, timeout_s_);
    if (idle >= cap) return true;
    return !busy_ && idle >= timeout_s_;
}

static int64_t floor_div(int64_t a, int64_t b) {
    int64_t q = a / b;
    if ((a % b != 0) && ((a < 0) != (b < 0))) --q;
    return q;
}

SleepPlan plan_sleep(const settings::Settings& s, Session session, int64_t now,
                     int32_t utc_offset_s) {
    SleepPlan p;
    switch (s.sleep_mode) {
        case settings::SleepSetting::PowerOff:
            p.mode = SleepMode::PowerOff;
            break;
        case settings::SleepSetting::DeepSleep:
            p.mode = SleepMode::DeepSleep;
            break;
        case settings::SleepSetting::Touch:
        case settings::SleepSetting::TouchAndRocker:
            p.mode = SleepMode::DeepSleep;
            p.touch_wake = true;
            p.button_wake = s.sleep_mode == settings::SleepSetting::TouchAndRocker;
            break;
    }
    const int32_t interval_min = settings::effectiveRefreshMin(s);
    if (interval_min > 0 && session != Session::LowBattery) {
        const int64_t iv = static_cast<int64_t>(interval_min) * 60;
        const int64_t local = now + utc_offset_s;
        int64_t next = (floor_div(local, iv) + 1) * iv;
        // A scheduled wake comes early (the RTC timer runs ~0.5 % fast: 2 min per 6 h) and must not arm the
        // boundary it just woke before: that doubled every wake (task 135).
        const int64_t lead = session == Session::ScheduledRefresh ? kEarlyWakeSlackS : kMinAlarmLeadS;
        if (next - local < lead) next += iv;
        p.rtc_alarm_at = next - utc_offset_s;
    }
    return p;
}

bool StayAwakeGate::feed_due(const settings::Settings& s, bool usb_powered, int64_t now_s) {
    if (!stay_awake(s, usb_powered)) return false;
    if (now_s - last_feed_ < kKeepAliveS) return false;
    last_feed_ = now_s;
    return true;
}

int battery_percent(int32_t mv) {
    // Task 146: fitted to the battery test 2 rested boot readings (6 h cadence, ~1 %/h): 3.72 V ~ 25 %,
    // 3.63 V ~ 12 %, 3.57 V ~ 5 %. 0 % at the 3550 mV default limit (kLowBatteryMv); flat in the middle.
    struct Pt { int32_t mv; int pct; };
    static const Pt curve[] = {{3550, 0},  {3570, 5},  {3630, 12}, {3700, 20}, {3720, 25}, {3780, 38},
                               {3840, 50}, {3910, 62}, {3980, 73}, {4040, 80}, {4100, 88}, {4150, 94},
                               {4200, 100}};
    constexpr int n = sizeof(curve) / sizeof(curve[0]);
    if (mv <= curve[0].mv) return 0;
    if (mv >= curve[n - 1].mv) return 100;
    for (int i = 1; i < n; ++i) {
        if (mv <= curve[i].mv) {
            const int32_t dmv = curve[i].mv - curve[i - 1].mv;
            const int dp = curve[i].pct - curve[i - 1].pct;
            return curve[i - 1].pct + (dp * (mv - curve[i - 1].mv) + dmv / 2) / dmv;
        }
    }
    return 100;
}

}  // namespace power
