# 143: Charging indicator and honest battery percent while charging

Status: PC part done, device check pending (after the battery test)
Depends on: 135
UI spec: docs/ui/STYLE.md 5.4 "On USB (task 143, variant C)"; docs/ui/experiments/battery-charging-options.svg (row C)
Needs device: yes

## Scope
User 2026-12-01: show a charging indicator when the charger is plugged in; the % shows 100 % while charging, which
is misleading (the charge voltage reads ~4.2 V).
1. Feasibility: can the firmware tell "charger/USB plugged" and ideally "charging vs full" on the M5Paper? Check the
   schematic (charger IC status pin, VBUS divider, any GPIO/ADC), M5Unified/M5EPD APIs, and experiment on the device.
   Fallback heuristics (voltage above the resting curve, rising trend, USB-serial activity) with their failure modes.
2. Then (after the architect picks): ui-designer specs the status-bar indicator and what the % shows while charging
   (e.g. bolt icon + last resting %, or "charging" without %, "full" when done); firmware implements.

## Files to touch
- step 1: none (report in docs/tasks/assets/143-feasibility.txt); step 2: lib/power, status bar renderer, tests

## Acceptance criteria
- [ ] Step 1: a reliable detection method or a documented "not possible" with the best heuristic, evidence from the device.
- [ ] Step 2: plugging in shows the indicator within one refresh; unplugging removes it; % never shows 100 % just
      because the charge voltage is high.

## Notes
- 2026-12-01 step 1 (assets/143-feasibility.txt): USB presence is detectable (`power::usbPresent()`, GPIO3 probe, task 085);
  no charge-status pin, PMIC or fuel gauge, so charging vs full can't be told apart. On USB, vbat reads the charger
  output (~4.23 V flat), hence the false 100 %. Decision (architect): the indicator means "on USB"; the % shows the last
  resting value stored before plugging in (persist it), never a reading taken on USB. No "full" state. The skipped
  unplugged test isn't needed: the battery test's first wakes after unplugging show the voltage drop.
- 2026-12-06 user: on USB the screen shows the charging bolt (not 0 %).
