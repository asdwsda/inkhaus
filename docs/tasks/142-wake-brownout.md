# 142: Brownout resets right after a timer wake at ~4.0 V

Status: todo
Depends on: 135
UI spec: none
Needs device: yes

## Scope
Wakelog 11-28/29 (docs/tasks/assets/135-analysis.txt): BROWNOUT resets ~0.5 s into the boot after a timer wake, before
Wi-Fi, at 3.85-4.1 V. Find the cause (power-up transient: EPD/IT8951 power-on, SD, inrush on the 3.3 V rail?) and fix or
mitigate it, e.g. staggered power-up. A brownout boot also runs a full 22 s Interactive session; it should do the
scheduled work and go back to sleep instead.

## Files to touch
- src/main.cpp, src/app_core.cpp / app_sleep.cpp (session on brownout), boot sequence

## Acceptance criteria
- [ ] Cause stated with evidence (log timing, or brownout threshold experiment).
- [ ] A brownout boot after a scheduled wake runs the scheduled session, not Interactive (native test on the session decision).
- [ ] Device: several days of 6 h wakes with no BROWNOUT in the wakelog (or a documented mitigation).

## Notes
- PC part (2026-12-02): brownout boot after a timer sleep runs the scheduled session. `ResetKind::Brownout` added; sleep.cpp
  sets an RTC_NOINIT magic right before the deep sleep when the timer wake is armed and clears it at every boot (detect());
  `classifyWake`: Brownout + marker -> RtcAlarm (Brownout without it stays ColdBoot/Interactive). Native test in test_sleep_logic.
  UNVERIFIED: RTC_NOINIT survives a brownout reset (RTC domain stays powered; the crash counter and battery_limit rely on the
  same, but never confirmed). RTC_DATA_ATTR would NOT do: it is reinitialised on any non-deep-sleep reset. If it does not
  survive, the check shows as `reset_reason=BROWNOUT wake=cold_boot` in the wakelog: then use the NVS `nx` alarm time instead.
- Likely transients in the first 0.5 s after a timer wake (code reading, no measurement): (1) IT8951 power-up/standby exit
  (controller was in STANDBY, VCOM/HV rails ramp when the first command wakes it; the largest 3.3 V/5 V step); (2) GT911 is
  never slept, so no inrush, but M5.begin re-inits it (I2C + reset pulse); (3) the ESP32 itself leaves deep sleep: both cores
  + flash at 240 MHz at once, M5.begin starts the BM8563/ADC; (4) SD mount (card spin-up, ~100 mA, config load) right after the
  EPD wake; (5) battery ADC reads (negligible). Cause NOT proven; the 0.5 s timing matches (1)+(3)+(4) overlapping at 3.85-4.1 V,
  i.e. a cell with high internal resistance/cold. Proposed mitigation (not implemented, needs device A/B): on a scheduled wake
  lower the CPU to 80 MHz until Wi-Fi starts, delay SD mount by ~100 ms after the first EPD command, and do not wake the EPD
  at all before the fetch finished (scheduled sessions draw nothing until sleep entry already). Measure with the wakelog
  BROWNOUT count over several days.
