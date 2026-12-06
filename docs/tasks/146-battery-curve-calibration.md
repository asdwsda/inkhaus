# 146: Calibrate the battery % curve and the default low-battery limit

Status: done
Depends on: 135, 145
UI spec: none
Needs device: no (calibration from logs; checked in the next battery test)

## Scope
Battery test 2 (assets/135-test2-analysis.txt) ran to a brownout at about 3.55 V, while the low-battery
limit was still the 3300 mV default. The % curve reads too high below 3.7 V (data: 3.72 V ~25 %,
3.63 V ~12 %, 3.57 V ~5 %).
1. Set the default limit (`kLowBatteryMv`, and `kMinLimitMv` if it must follow) to ~3550 mV, so the device
   powers off cleanly before the brownout. Keep it below `kMaxLimitMv` (3650) and `kEventMaxMv` (3600)
   consistent; adjust those if needed and explain why in Notes.
2. Refit the Li-ion %-from-mV curve from the test 2 mV-vs-time table: 0 % at the limit, 100 % at full charge,
   monotonic. Drop the UNVERIFIED tag if the fit is from data.
Out of scope: brownout cause (142), runtime improvements.

## Files to touch
- lib/power/src/power.h, battery_learn.*, the % curve source, tests

## Acceptance criteria
- [x] Default limit ~3550 mV; learned-limit bounds still consistent (native tests).
- [x] % curve within ~5 points of the test 2 data at 3.72/3.63/3.57 V (native test with those points).
- [x] Curve monotonic, 0 % at the limit, 100 % at full (existing tests updated).
- [x] `pio test -e native` and `pio run` pass.

## Notes
Done: limit 3550, curve refit, tests green, pio run OK (rerun native).
- 2026-12-06 review (tester): PASS WITH NOTES. Leftovers for a later cleanup: "3300 default" comments in src/app_core.cpp:165 and src/battery_limit.h:12; no native test for loading a stored limit below 3550 (code discards it). Device check: battery test 3 (release build) should power off cleanly near 3550 mV.
