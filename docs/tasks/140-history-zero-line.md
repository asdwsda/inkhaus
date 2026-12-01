# 140: Zero line in history graphs

Status: done (visual check 2026-12-01 ok)
Depends on: none
UI spec: docs/ui/history.md, docs/ui/history-widget.md (zero-line section, added for this task)
Needs device: no (visual check later)

## Scope
User 2026-12-01: "add grey lines to the temperature graphs, at least for the 0 C value".
Line charts (popup and history widget, full layout) draw a horizontal 1 px MID-grey line at value 0 when the
y range includes 0 (strictly inside the plot, not at the edge where the axis already is). Generic for every numeric
sensor, not only temperature. Out of scope: spark (compact) layout, step charts, bar charts (they already start at 0).

## Files to touch
- the history chart renderer in lib/ (find it), its native tests

## Acceptance criteria
- [ ] Native test: y range -5..10 puts a zero line at the right row; range 3..20 and -10..-2 draw none.
- [ ] The line is under the data polyline and the dot (drawn before them), above the GRID band.
- [ ] Popup and widget both draw it; spark layout doesn't.
- [ ] `pio run` and `pio test -e native` pass.

## Notes
