# 135: Battery percent and low-battery shutdown from resting voltage

Status: implemented 2026-12-01 (device full-charge check open)
Depends on: none
UI spec: none
Needs device: yes (logs)

## Scope
HA history (2026-11-04..27, fw 1.4.0): steady ~0.8 %/h (~5 days per charge), but reporting stopped at
20 % (after 35 % one hour earlier) and at 32 %, for 82 h and 53 h: looks like the low-battery session
(power off, rocker-only, no alarm) triggered early. Suspects: voltage sag under Wi-Fi load, or the learned
limit (task 079, `batterylimit::limit`) drifting up. Last charge fell 72 -> 49 -> 4 % within ~17 h:
the voltage-to-% mapping is poor at the low end.
1. Analyse the new wakelog.csv (battery_mv per wake, low_battery flag, learned limit) to confirm the cause.
2. Judge low battery on a resting reading (before Wi-Fi / display, several samples), and log the learned
   limit at every low-battery decision.
3. Replace the linear %-from-mV with a Li-ion curve calibrated from the logs.

## Files to touch
- src/app_core.cpp, lib/power (battery limit, % curve), lib/app_logic/src/sleep_logic.*, tests

## Acceptance criteria
- [x] Cause of the early shutdowns stated with log evidence in Notes.
- [x] Native tests: a single sag reading below the limit does not start the low-battery session.
- [x] Native tests: % curve monotonic, 0 % at the limit, 100 % at full charge.
- [ ] Device: one full charge logged with no low-battery shutdown above ~10 %.

## Notes
- 2026-11-27 user: the past weeks ran Sleep mode = Deep sleep (rocker wake), updates every 6 h. Still only
  ~5 days per charge. The sleep log says `path=deepsleep_hold epd=standby touch=awake` in this mode: the GT911
  stays powered though touch can't wake it. Check standby current with touch asleep (see 035) and the
  Wi-Fi time per wake (weak AP, task 137).
- 2026-11-27: battery test started. Device unplugged on fw 1.5.0-rc2 code (debug build, reports 1.5.0-rc1 debug,
  commit after 139), Debug log on, Sleep mode Deep sleep, updates 6 h, picks the ch11 AP (137). GT911 stays
  awake in sleep (139: its sleep can't be undone without an EN reset). On return (~2026-11-30): plug in, pull
  wakelog.csv + debug.log (tools/wakelog.py, wake the device first), check 131/132/138 lines, then do this task.
- 2026-12-01 wakelog (assets/135-wakelog-1201.csv, summary assets/135-test-period.txt):
  - `low_battery` sessions at **3864 mV** (11-29 11:57) and **3778 mV** (11-30 05:58): far above kLowBatteryMv 3300,
    so the device shut itself off at roughly half charge. Most likely the learned limit (079) was raised by the
    BROWNOUT resets at **4046 mV** (11-28 23:58) and **3948 mV** (11-29 06:00). Confirm from the code and debug.log.
  - Brownouts at ~4.0 V during scheduled wakes (Wi-Fi TX peak?): investigate the cause. A brownout at high voltage
    must not raise the low-battery limit.
  - Every 6 h slot wakes twice, ~2 min apart (xx:58 and xx:00, both `scheduled`, both with Wi-Fi): the RTC alarm
    seems to fire early and reschedule. This doubles the wake energy. Fix it in this task if cheap, otherwise file a new task.
  - The last button boot hit a TASK_WDT reset right afterwards (2026-12-01, epoch 0, on USB power).
  - User 12-01: the battery % jumps back and forth when switching tabs (a load-dependent reading). It should show a
    resting/filtered value.
  - debug.log pull timed out twice (the device sleeps, or the file is large).
- 2026-12-01 firmware-dev: cause confirmed (assets/135-analysis.txt): two brownouts at 4106/3972 mV were recorded as battery
  events, limit = 3900 -> low_battery at 3942/3774. Changes: events/limit capped (kEventMaxMv 3600, kMaxLimitMv 3650), stale
  NVS events healed on load; resting median (lib/power/battery_rest) for % and low-battery decisions; Li-ion curve (UNVERIFIED
  against this cell); low_battery_limit_mv logged at every decision; next alarm >= 600 s after a scheduled wake (double wake);
  TASK_WDT = the serial log dump (boot::feed in wakelog.cpp) + wakelog.py fixes. Open: brownout cause at wake; a brownout
  boot runs a 22 s Interactive session; curve calibration needs a full discharge log; full-charge device check.
- 2026-12-01 review (tester): no blocking bugs. Accepted trade-off: a worn cell that browns out at 3.6-4.0 V is never
  learned (only the crash counter stops a brownout loop). The boot median filters noise, not a boot-time sag.
  Remaining: full-charge device run (no shutdown above ~10 %), then calibrate the % curve from that log. Brownout cause: task 142.
- 2026-12-02: battery test 2 started: full charge (on USB since 12-01), fw 3917a2f debug (135 + 142 + 143), Deep sleep,
  updates 6 h, Debug log on. On return: plug in, `tools/wakelog.py --settle 14` for wakelog.csv and debug.log, then check
  135 (no shutdown above ~10 %, calibrate the curve), 142 (brownout rows: `wake=rtc_alarm session=scheduled`), 143 (bolt
  on USB, % back after unplug).
- 2026-12-06: test 2 done (assets/135-test2-analysis.txt): no early shutdown, 3.6-3.9 days, death by brownout at ~3.55 V with limit 3300. Curve and default limit: task 146. Next battery test: release build.
