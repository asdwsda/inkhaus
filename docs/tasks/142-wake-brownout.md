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
