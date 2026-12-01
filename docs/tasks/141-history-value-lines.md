# 141: Round-value grid lines in history graphs

Status: done (visual check 2026-12-01 ok)
Depends on: 140
UI spec: docs/ui/history.md, docs/ui/history-widget.md (value-line section, added for this task)
Needs device: no (visual check later)

## Scope
User 2026-12-01: grey lines at round values such as every 5 or 10 (depending on the range), at most 2-3 lines.
Line charts (popup and widget full layout) draw horizontal lines at multiples of a "nice" step chosen from the
y range (1-2-5 series × 10^k, e.g. 5, 10, 20), the smallest step that gives at most 3 lines strictly inside the plot.
The zero line from 140 stays MID and is one of these lines; the others are lighter. The spec decides how this
interacts with the existing top/middle GRID lines and the Y labels. Spark, step and bar charts are out of scope.

## Files to touch
- the history chart renderer in lib/ (as in 140), its native tests

## Acceptance criteria
- [ ] Native tests: -4..8 → step 5 (0, 5); 15..28 → step 5 (20, 25) or 10 (20), never more than 3 lines; tiny ranges
      (20.1..20.6) pick a step ≤ 1 or draw no lines, as the spec says.
- [ ] Zero line still MID; the other value lines follow the spec grey.
- [ ] `pio run` and `pio test -e native` pass.

## Notes
