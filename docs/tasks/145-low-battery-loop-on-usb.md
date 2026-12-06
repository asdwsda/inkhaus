# 145: Low-battery shutdown loop while on USB

Status: done
Depends on: 135, 143
UI spec: none
Needs device: yes

## Scope
2026-12-06, end of battery test 2 (fw 3917a2f debug): on USB, every boot (reset or rocker) powers off
right away: `APP: start mv=3094`, `BOOT: battery_mv=4182 charging=2`, then `SLEEP: mode=poweroff ...
battery_mv=3094 low_battery=1`, then `deepsleep_fallback (still powered: USB)`. Log: assets/145-boot-1206.log.
The device can't be used or have its logs pulled while charging.
1. Find where 3094 mV comes from (stale resting value from RTC/NVS? an early ADC sample? a real empty-cell
   reading taken before charging lifted it?).
2. Never start the low-battery session while USB power / charging is detected; re-judge with a fresh
   reading when the source changes.
3. A stale resting value must not outlive a power-on reset or a charge.
Out of scope: % curve calibration (135).

## Files to touch
- src/app_core.cpp, lib/power (battery_rest, limit), lib/app_logic/src/sleep_logic.*, tests

## Acceptance criteria
- [x] Notes: source of the 3094 mV value, with log/code evidence.
- [x] Native test: low battery reading + USB/charging -> no low-battery session.
- [x] Native test: a stale resting value is not used after a power-on reset / while charging.
- [x] Device: on USB, reset boots into a normal session (no `low_battery=1`), `tools/wakelog.py` pulls wakelog.csv.

## Notes
2026-12-06 firmware-dev: cause. Two bugs. (1) On USB `batteryMv()` returns the NVS "batrest/mv" value (last resting
value taken off USB, 3094 mV from the empty cell, never cleared). (2) `SessionMachine::on_start` called
`decide_session(wake, mv)` with the default 3300 limit and usb=false, so the session machine saw 3094 < 3300 as
LowBattery (log: `APP: start mv=3094`, `cmd sleep`), although main.cpp's own check passed usb. Fix: Event::start /
SessionDriver::start carry usb + limit; `power::should_clear_rest_mv` drops the stored value on USB after a power-on
reset or while charging (src/app_core.cpp). Tests: test_session, test_battery_learn. Device: flashed m5paper-debug,
boots normally on USB (`APP: start ... mv=4000 usb=1`), wakelog.csv + debug.log pulled to assets/135-*1206.*.
- 2026-12-06 review (tester): PASS. Not covered: the clear-on-USB wiring in restingMvKnown has no native test (predicate only). On USB with no stored value, mv=4000 is a placeholder.
