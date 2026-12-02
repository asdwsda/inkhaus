#pragma once
// Composes a whole frame into the canvas: status bar, tab bar, widgets, pager, focus ring, or the
// config error screen.
#include <string>
#include <vector>

#include "app_state.h"
#include "draw.h"

namespace render {

// Link phase shown by the status bar (STYLE.md 5.3). None: nothing drawn (config error screen).
// NotReady / Ready: the wake-time states of task 120 (docs/ui/experiments/ready-indicator.md).
enum class Link { None, ConnectingWifi, Fetching, Online, Offline, AuthError, Demo, NotReady, Ready };

struct StatusInfo {
  int batteryPct = 100;
  bool usb = false;  // task 143: USB power present: bolt instead of the percent text, resting-percent fill
  Link link = Link::None;
  // Refresh label (one line in portrait, two in landscape); outdated = clock icon after it (STYLE.md 5.3).
  std::string label1, label2;
  bool outdated = false;
  bool stale = false;   // task 127: wake "not fresh yet" look on the state widgets (greyed, clock badge)
  std::vector<int> staleSkip;  // task 127: widget indices (shown tab) tapped during updating: not greyed
  bool queued = false;  // task 120: a tap waits (NotReady / Offline): hourglass icon instead of the link icon
  // Sleep pill (STYLE.md 5.6), drawn last, only in the frame that is on the panel while the device sleeps.
  // sleepKind: 0 none, 1 OFF (power off), 2 DEEP, 3 TAP (= app_logic::Indicator); sleepNextMin: local minute of
  // day of the next scheduled update, -1 = off. Region: ui::sleepBadgeRect(orientation).
  int sleepKind = 0;
  int sleepNextMin = -1;
  // Keep awake indicator (awake, never idle-sleeps): 0 none, 1 on USB, 2 always. Not drawn while sleepKind is set.
  int awakeKind = 0;
  bool mockLabel = false;  // test builds: draw the mockup's wifi icon and "updated 14:05" instead of "Demo"
};

void renderScreen(M5Canvas &c, const uistate::AppState &app, const StatusInfo &status);
// Just the sleep pill (what renderScreen draws last when status.sleepKind is set), for the early-clear
// bookkeeping at wake (task 058).
void drawSleepBadgeOverlay(M5Canvas &c, settings::Orientation o, int kind, int nextMin);

}  // namespace render
