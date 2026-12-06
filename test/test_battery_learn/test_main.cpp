#include <map>
#include <string>
#include <unity.h>

#include "battery_learn.h"
#include "battery_rest.h"
#include "power.h"

using namespace power;

namespace {
struct MemStore : settings::KeyValueStore {
    std::map<std::string, int32_t> d;
    bool getInt(const char* k, int32_t& o) const override {
        auto it = d.find(k);
        if (it == d.end()) return false;
        o = it->second;
        return true;
    }
    void setInt(const char* k, int32_t v) override { d[k] = v; }
    bool getStr(const char*, std::string&) const override { return false; }
    void setStr(const char*, const std::string&) override {}
};
// One full charge cycle: a stored discharge below 3900, then >= 4150 on two readings 10 min apart.
void cycle(BatteryLearn& st) {
    st.last_mv = 3800;
    on_sample(st, 4200, 1000);
    on_sample(st, 4200, 1600);
}
}  // namespace

void test_resting_selection_ignores_usb() {
    // off USB: live median wins, stored is the fallback
    TEST_ASSERT_EQUAL_INT32(3900, pick_resting_mv(false, 3900, 3800));
    TEST_ASSERT_EQUAL_INT32(3800, pick_resting_mv(false, 0, 3800));
    TEST_ASSERT_EQUAL_INT32(0, pick_resting_mv(false, 0, 0));
    // on USB: the live value (charger ~4230) is never used
    TEST_ASSERT_EQUAL_INT32(3800, pick_resting_mv(true, 4230, 3800));
    TEST_ASSERT_EQUAL_INT32(0, pick_resting_mv(true, 4230, 0));
}

void test_resting_store_rule() {
    TEST_ASSERT_FALSE(should_store_rest_mv(true, 3800, 4230));  // never on USB
    TEST_ASSERT_FALSE(should_store_rest_mv(false, 3800, 0));
    TEST_ASSERT_TRUE(should_store_rest_mv(false, 0, 3800));     // nothing stored yet
    TEST_ASSERT_FALSE(should_store_rest_mv(false, 3800, 3810)); // small change: no write
    TEST_ASSERT_TRUE(should_store_rest_mv(false, 3800, 3785));
    TEST_ASSERT_TRUE(should_store_rest_mv(false, 3800, 3815));
}

void test_resting_clear() {
    RestingBattery r;
    r.push(3800);
    r.push(3810);
    r.clear();
    TEST_ASSERT_EQUAL_INT(0, r.count());
    TEST_ASSERT_TRUE(r.due(0));
    r.push(3700);
    TEST_ASSERT_EQUAL_INT32(3700, r.mv());
}

void setUp() {}
void tearDown() {}

void test_brownout_gives_limit_plus_margin() {
    BatteryLearn st;
    TEST_ASSERT_EQUAL_INT32(3550, effective_limit(st, true));
    record_event(st, 3530);
    TEST_ASSERT_EQUAL_INT32(3580, effective_limit(st, true));
    TEST_ASSERT_TRUE(is_learned(st, true));
}

void test_mean_of_recent_events() {
    BatteryLearn st;
    record_event(st, 3520);
    record_event(st, 3560);
    record_event(st, 3600);
    TEST_ASSERT_EQUAL_INT32(3610, effective_limit(st, true));  // mean 3560 + 50
    cycle(st);
    record_event(st, 3540);  // cycles 0 and 1 both count: (3520+3560+3600+3540)/4 = 3555
    TEST_ASSERT_EQUAL_INT32(3605, effective_limit(st, true));
    cycle(st);
    record_event(st, 3500);  // cycle 0 dropped: (3540+3500)/2 = 3520
    TEST_ASSERT_EQUAL_INT32(3570, effective_limit(st, true));
}

void test_replay_one_discharge() {
    BatteryLearn st;
    // Task 135: the 4.0 V / 3.9 V brownouts of the 2026-11 battery test are no events at all.
    const int32_t ev[] = {4046, 3948, 3600, 3560, 3520, 3480};
    const int32_t want[] = {3550, 3550, 3650, 3630, 3610, 3590};
    for (int i = 0; i < 6; ++i) {
        record_event(st, ev[i]);
        TEST_ASSERT_EQUAL_INT32(want[i], effective_limit(st, true));
    }
    TEST_ASSERT_TRUE(effective_limit(st, true) <= kMaxLimitMv);
}

void test_bounds() {
    BatteryLearn st;
    record_event(st, 3990);  // above kEventMaxMv: ignored
    TEST_ASSERT_EQUAL_INT(0, st.n_events);
    TEST_ASSERT_EQUAL_INT32(3550, effective_limit(st, true));
    record_event(st, 3600);
    TEST_ASSERT_EQUAL_INT32(3650, effective_limit(st, true));
    BatteryLearn lo;
    record_event(lo, 2900);
    TEST_ASSERT_EQUAL_INT32(3550, effective_limit(lo, true));
    record_event(lo, 0);  // ignored
    TEST_ASSERT_EQUAL_INT(1, lo.n_events);
    BatteryLearn bad;
    bad.limit_mv = 5000;
    TEST_ASSERT_EQUAL_INT32(3650, effective_limit(bad, true));
}

void test_lower_event_lowers_limit() {
    BatteryLearn st;
    record_event(st, 3600);
    record_event(st, 3400);  // the limit follows the mean: it can learn downward
    TEST_ASSERT_EQUAL_INT32(3550, effective_limit(st, true));
}

void test_slow_decay_per_eventless_cycle() {
    BatteryLearn st;
    record_event(st, 3600);  // 3650
    cycle(st);               // the cycle with the event: no decay
    TEST_ASSERT_EQUAL_INT32(3650, effective_limit(st, true));
    cycle(st);
    TEST_ASSERT_EQUAL_INT32(3600, effective_limit(st, true));
    cycle(st);
    TEST_ASSERT_EQUAL_INT32(3550, effective_limit(st, true));
    for (int i = 0; i < 50; ++i) cycle(st);
    TEST_ASSERT_EQUAL_INT32(3550, effective_limit(st, true));  // floor
}

void test_cycle_needs_discharge_and_two_full_readings() {
    BatteryLearn st;
    record_event(st, 3700);
    on_sample(st, 4200, 0);
    on_sample(st, 4200, 600);  // never discharged (no stored last_mv): not a cycle
    TEST_ASSERT_EQUAL_INT32(0, st.cycle);
    st.last_mv = 3850;
    on_sample(st, 4000, 1100);  // clock restarts
    TEST_ASSERT_FALSE(on_sample(st, 4160, 1200));  // first full reading
    TEST_ASSERT_FALSE(on_sample(st, 4160, 1499));  // < 5 min
    TEST_ASSERT_TRUE(on_sample(st, 4160, 1500));
    TEST_ASSERT_EQUAL_INT32(1, st.cycle);
    TEST_ASSERT_EQUAL_INT32(0, st.last_mv);
}

void test_short_usb_plugin_does_not_end_cycle() {
    BatteryLearn st;
    st.last_mv = 3800;
    st.limit_mv = 3800;
    TEST_ASSERT_FALSE(on_sample(st, 4180, 1000));  // plug in
    TEST_ASSERT_FALSE(on_sample(st, 4190, 1120));  // 2 min later
    TEST_ASSERT_FALSE(on_sample(st, 3950, 1130));  // unplugged, battery settles
    TEST_ASSERT_FALSE(on_sample(st, 4180, 1400));  // plugged again: clock restarts
    TEST_ASSERT_FALSE(on_sample(st, 4180, 1500));
    TEST_ASSERT_EQUAL_INT32(0, st.cycle);
    TEST_ASSERT_EQUAL_INT32(3800, st.limit_mv);
    TEST_ASSERT_EQUAL_INT32(3800, st.last_mv);
}

void test_learning_off_gives_default_and_keeps_values() {
    BatteryLearn st;
    record_event(st, 3530);
    TEST_ASSERT_EQUAL_INT32(3550, effective_limit(st, false));
    TEST_ASSERT_FALSE(is_learned(st, false));
    TEST_ASSERT_EQUAL_INT32(3580, effective_limit(st, true));  // restored
}

void test_event_ring_keeps_last_8() {
    BatteryLearn st;
    for (int i = 0; i < 12; ++i) record_event(st, 3400 + i);
    TEST_ASSERT_EQUAL_INT(8, st.n_events);
    TEST_ASSERT_EQUAL_INT32(3404, st.events[0].mv);
}

void test_event_classification() {
    TEST_ASSERT_TRUE(is_battery_event(ResetKind::Brownout, 3580, 3500));
    TEST_ASSERT_FALSE(is_battery_event(ResetKind::Brownout, 0, 3700));
    TEST_ASSERT_FALSE(is_battery_event(ResetKind::Brownout, 4046, 4046));  // task 135: a brownout at 4.0 V
    TEST_ASSERT_FALSE(is_battery_event(ResetKind::Brownout, 3948, 3948));
    TEST_ASSERT_TRUE(is_battery_event(ResetKind::Crash, 3600, 3580));
    TEST_ASSERT_TRUE(is_battery_event(ResetKind::Crash, 3500, 3530));   // +30 allowed
    TEST_ASSERT_FALSE(is_battery_event(ResetKind::Crash, 3500, 3531));  // boot reading higher: USB
    TEST_ASSERT_FALSE(is_battery_event(ResetKind::Crash, 4100, 4100));
    TEST_ASSERT_FALSE(is_battery_event(ResetKind::Other, 3500, 3500));
}

void test_last_mv_store_rule() {
    TEST_ASSERT_FALSE(should_store_last_mv(0, 4100));     // >= 4000
    TEST_ASSERT_TRUE(should_store_last_mv(0, 3990));      // nothing stored
    TEST_ASSERT_FALSE(should_store_last_mv(3990, 3975));  // drop < 20
    TEST_ASSERT_TRUE(should_store_last_mv(3990, 3970));
    TEST_ASSERT_FALSE(should_store_last_mv(3800, 3900));  // rose
    TEST_ASSERT_EQUAL_INT32(3700, pick_last_mv(true, 3700, 3800));
    TEST_ASSERT_EQUAL_INT32(3800, pick_last_mv(false, 3700, 3800));
    TEST_ASSERT_EQUAL_INT32(3800, pick_last_mv(true, 0, 3800));
}

void test_recharge_clears_stored_last_mv() {
    BatteryLearn st;
    cycle(st);
    TEST_ASSERT_EQUAL_INT32(0, st.last_mv);
}

void test_percent_scaled() {
    TEST_ASSERT_EQUAL_INT(battery_percent(3700), battery_percent_scaled(3700, 3550));
    TEST_ASSERT_EQUAL_INT(0, battery_percent_scaled(3800, 3800));
    TEST_ASSERT_EQUAL_INT(0, battery_percent_scaled(3700, 3800));
    TEST_ASSERT_EQUAL_INT(100, battery_percent_scaled(4200, 3800));
    int prev = -1;
    for (int mv = 3800; mv <= 4200; mv += 10) {
        const int p = battery_percent_scaled(mv, 3800);
        TEST_ASSERT_TRUE(p >= prev);
        prev = p;
    }
}

void test_persistence_roundtrip() {
    BatteryLearn st;
    record_event(st, 3530);
    record_event(st, 3496);
    st.cycle = 4;
    st.last_mv = 3790;
    MemStore m;
    save_learn(m, st);
    BatteryLearn r = load_learn(m);
    TEST_ASSERT_TRUE(st == r);
    TEST_ASSERT_EQUAL_INT32(3563, effective_limit(r, true));  // (3530+3496)/2 + 50
}

void test_persistence_ignores_garbage() {
    MemStore m;
    m.d["lim"] = 9999;
    m.d["nev"] = 99;
    m.d["em0"] = 10;
    BatteryLearn r = load_learn(m);
    TEST_ASSERT_EQUAL_INT32(0, r.limit_mv);
    TEST_ASSERT_EQUAL_INT(0, r.n_events);
}

// Task 135: the NVS state of the 2026-11 test (two 4.0 V brownout events, limit 3900) is repaired on load.
void test_persistence_heals_old_high_events() {
    MemStore m;
    m.d["lim"] = 3900;
    m.d["nev"] = 2;
    m.d["em0"] = 4046;
    m.d["ec0"] = 0;
    m.d["em1"] = 3948;
    m.d["ec1"] = 0;
    BatteryLearn r = load_learn(m);
    TEST_ASSERT_EQUAL_INT(0, r.n_events);
    TEST_ASSERT_EQUAL_INT32(0, r.limit_mv);
    TEST_ASSERT_EQUAL_INT32(3550, effective_limit(r, true));
    m.d["nev"] = 3;  // a real low event next to a bad one keeps only the real one
    m.d["em2"] = 3500;
    m.d["ec2"] = 0;
    r = load_learn(m);
    TEST_ASSERT_EQUAL_INT(1, r.n_events);
    TEST_ASSERT_EQUAL_INT32(3550, effective_limit(r, true));
}

// Task 135: a Wi-Fi sag below the limit must not start the low-battery session.
void test_single_sag_is_not_low_battery() {
    RestingBattery r;
    for (int32_t mv : {3900, 3890, 3880, 3895, 3890}) r.push(mv);
    TEST_ASSERT_FALSE(below_low_battery(r.mv(), 3650));
    r.push(3200);  // one sag below the limit
    TEST_ASSERT_EQUAL_INT32(3890, r.mv());
    TEST_ASSERT_FALSE(below_low_battery(r.mv(), 3650));
    TEST_ASSERT_TRUE(decide_session(WakeReason::Button, r.mv(), 3650) == Session::Interactive);
    r.push(3200);  // two of five still do not decide
    TEST_ASSERT_FALSE(below_low_battery(r.mv(), 3650));
    r.push(3200);  // a sustained drop does
    TEST_ASSERT_TRUE(below_low_battery(r.mv(), 3650));
}

void test_resting_median_and_timing() {
    RestingBattery r;
    TEST_ASSERT_EQUAL_INT32(0, r.mv());
    TEST_ASSERT_TRUE(r.due(0));
    r.push(0);  // ignored
    TEST_ASSERT_EQUAL_INT(0, r.count());
    for (int i = 0; i < 20; ++i) r.push(3700 + i);
    TEST_ASSERT_EQUAL_INT(5, r.count());
    TEST_ASSERT_EQUAL_INT32(3717, r.mv());  // median of 3715..3719
    r.mark(100);
    TEST_ASSERT_FALSE(r.due(110));
    TEST_ASSERT_TRUE(r.due(115));
    TEST_ASSERT_TRUE(r.due(50));  // clock went back
    TEST_ASSERT_EQUAL_INT32(5, median_mv((const int32_t[]){9, 1, 5}, 3));
}

void test_percent_zero_at_limit_full_at_4200() {
    for (int32_t lim : {3550, 3600, 3650}) {
        TEST_ASSERT_EQUAL_INT(0, battery_percent_scaled(lim, lim));
        TEST_ASSERT_EQUAL_INT(100, battery_percent_scaled(4200, lim));
        int prev = 0;
        for (int32_t mv = 3000; mv <= 4400; ++mv) {
            const int p = battery_percent_scaled(mv, lim);
            TEST_ASSERT_TRUE(p >= prev);
            prev = p;
        }
    }
}

// Task 145: a stored resting value is stale after a power-on reset on USB and while charging; off USB never.
void test_stale_rest_cleared() {
    TEST_ASSERT_TRUE(should_clear_rest_mv(true, false, true));
    TEST_ASSERT_TRUE(should_clear_rest_mv(true, true, false));
    TEST_ASSERT_FALSE(should_clear_rest_mv(true, false, false));
    TEST_ASSERT_FALSE(should_clear_rest_mv(false, true, true));
    // cleared (0) on USB: nothing stored, so no value that could look low
    TEST_ASSERT_EQUAL_INT32(0, pick_resting_mv(true, 0, 0));
}

// Task 145: low reading + USB -> no low-battery session, at any limit.
void test_low_reading_usb_never_low() {
    TEST_ASSERT_TRUE(decide_session(WakeReason::Button, 3094, 3610, true) == Session::Interactive);
    TEST_ASSERT_TRUE(decide_session(WakeReason::Button, 3094, 3610, false) == Session::LowBattery);
}

void test_decide_session_uses_limit() {
    TEST_ASSERT_TRUE(decide_session(WakeReason::Button, 3800, 3880) == Session::LowBattery);
    TEST_ASSERT_TRUE(decide_session(WakeReason::Button, 3800) == Session::Interactive);
    TEST_ASSERT_TRUE(below_low_battery(3799, 3800));
    TEST_ASSERT_FALSE(below_low_battery(3800, 3800));
}

int main() {
    UNITY_BEGIN();
    RUN_TEST(test_brownout_gives_limit_plus_margin);
    RUN_TEST(test_mean_of_recent_events);
    RUN_TEST(test_replay_one_discharge);
    RUN_TEST(test_bounds);
    RUN_TEST(test_lower_event_lowers_limit);
    RUN_TEST(test_slow_decay_per_eventless_cycle);
    RUN_TEST(test_cycle_needs_discharge_and_two_full_readings);
    RUN_TEST(test_short_usb_plugin_does_not_end_cycle);
    RUN_TEST(test_learning_off_gives_default_and_keeps_values);
    RUN_TEST(test_event_ring_keeps_last_8);
    RUN_TEST(test_event_classification);
    RUN_TEST(test_last_mv_store_rule);
    RUN_TEST(test_recharge_clears_stored_last_mv);
    RUN_TEST(test_resting_selection_ignores_usb);
    RUN_TEST(test_resting_store_rule);
    RUN_TEST(test_resting_clear);
    RUN_TEST(test_percent_scaled);
    RUN_TEST(test_single_sag_is_not_low_battery);
    RUN_TEST(test_resting_median_and_timing);
    RUN_TEST(test_percent_zero_at_limit_full_at_4200);
    RUN_TEST(test_persistence_heals_old_high_events);
    RUN_TEST(test_persistence_roundtrip);
    RUN_TEST(test_persistence_ignores_garbage);
    RUN_TEST(test_stale_rest_cleared);
    RUN_TEST(test_low_reading_usb_never_low);
    RUN_TEST(test_decide_session_uses_limit);
    return UNITY_END();
}
