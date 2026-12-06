# Changelog

## 1.5.0 - 2026-12-06

Includes everything from 1.5.0-rc1 and 1.5.0-rc2 below.

### Changes
- History graphs show a zero line and round-value grid lines.
- Charging indicator: on USB the battery shows a bolt instead of a load-dependent percent.
- Battery percent is taken from a resting reading and follows a curve calibrated on this device's cell;
  it no longer jumps when switching tabs.

### Fixes
- The device no longer powers itself off at about half charge: brownouts no longer raise the low-battery limit,
  and the limit (default 3.55 V, learned 3.55-3.65 V) is judged on a resting reading.
- The device no longer keeps powering off while it is charging after the battery ran empty.
- A brownout on a scheduled wake no longer runs a full interactive session.
- Each scheduled update wakes once instead of twice.
- Fewer DNS lookups per wake.

## 1.5.0-rc2 - 2026-11-27

Pre-release for testing; not offered as an over-the-air update. Instant taps and the wake look are checked
on the device.

### Fixes
- A tap that HA answers slowly no longer fails the taps queued behind it, and one slow answer no longer
  shows `offline`; light and switch taps give up after 4 s instead of 8 s.
- Wi-Fi: a rejected connect (seen on the first boot after an update, and on a weak signal) is retried
  instead of staying offline for the whole wake.
- Wi-Fi: with two access points of the same name, a clearly stronger one is preferred over the remembered one.

## 1.5.0-rc1 - 2026-11-26

Pre-release for testing; not offered as an over-the-air update. Most changes are not yet checked on the device.

### Changes
- Taps respond at once: every tap draws the new state with a dashed outline right away (fast black/white
  refresh), several widgets can be tapped in a row without waiting, and HA's answer redraws them cleanly.
- After a wake, widgets are greyed with a clock badge until fresh states arrive, then redrawn in one refresh;
  the status bar shows `updating, taps ok`. Taps work meanwhile.
- Status bar shows whether taps are sent now or queued while connecting.
- The touch that wakes the device no longer acts on what is under the finger.
- Garage doors are detected from `device_class: garage` on covers.
- Alarm keypad: a key press refreshes only the code box.
- Web installer: read and edit config.yaml (and write secrets.yaml) from the browser.

### Fixes
- Taps made during a screen refresh are no longer lost.
- A service call is never sent twice after a dropped connection (covers, media, alarm).
- A flaky SD card mount keeps the saved dashboard instead of switching to the demo.
- Debug log: shared buffer locked (possible crash with Debug log on).
- A hang after start-up restarts the device (watchdog); an out-of-memory error sleeps instead of staying awake.
- At most one full refresh per scheduled wake, also after an update or crash.

## 1.4.0 - 2026-11-04

### New widgets
- Notifications (HA persistent notifications, dismiss with confirm).
- Weather with a 3-day forecast (`forecast: true`).
- Calendar (upcoming events).
- Media player, with album art (`art: false` turns it off).
- Energy (usage, optional solar).
- Alarm panel with keypad, lock and garage door, with a confirm dialog before unlock/open.

### Changes
- Report the M5Paper's battery, temperature, humidity and last wake to HA (Settings, default On).
- Sleep screen option.
- A tap on a sensor, binary sensor or energy widget opens its history.
- The screen cleans itself after a burst of taps; tab changes and idle use a full refresh.
- Taps jump ahead of background network work (faster response after wake).
- Large dashboards (up to 16 tabs x 24 widgets) work: chunked state fetch, more memory headroom.
- Build info line in Settings > About.
- Demo mode shows all widget types.
- Web installer on the project site (Chrome/Edge); user guide with pictures.
- Web installer: reset fix for CP2104 boards; driver note for CP2104 and CH9102.

## 1.4.0-rc2 - 2026-11-04

Pre-release for testing; not offered as an over-the-air update.

### New widgets
- Notifications (HA persistent notifications, dismiss with confirm).
- Weather with a 3-day forecast (`forecast: true`).
- Calendar (upcoming events).
- Media player, with album art (`art: false` turns it off).
- Energy (usage, optional solar).
- Alarm panel with keypad, lock and garage door, with a confirm dialog before unlock/open.

### Changes
- Report the M5Paper's battery, temperature, humidity and last wake to HA (Settings, default On).
- Sleep screen option.
- A tap on a sensor, binary sensor or energy widget opens its history.
- The screen cleans itself after a burst of taps; tab changes and idle use a full refresh.
- Taps jump ahead of background network work (faster response after wake).
- Large dashboards (up to 16 tabs x 24 widgets) work: chunked state fetch, more memory headroom.
- Build info line in Settings > About.
- Demo mode shows all widget types.
- Web installer on the project site (Chrome/Edge); user guide with pictures.

## 1.4.0-rc1 - 2026-11-03

Pre-release for testing; not offered as an over-the-air update.

### Changes
- Release workflow publishes tags with a suffix (v1.4.0-rc1) as pre-releases.
- Version comparison orders pre-releases below their final release.

## 1.3.1 - 2026-11-02

### Fixes
- Installing a firmware update from the device crashed and restarted it (the secure download ran out of memory). Devices on 1.3.0 need the installer once to get 1.3.1; later updates install from the device.

## 1.3.0 - 2026-11-02

### Power and sleep
- Sleep & wake page rebuilt: Sleep mode (Power off / Deep sleep / Touch / Touch & rocker), Updates while asleep (Off / 30 min / 1 h / 3 h / 6 h / 12 h), Keep awake (Off / On USB / Always), Idle timeout and a Battery use bar (1 = lowest, 10 = highest). Your old wake mode and refresh interval are migrated.
- **Power off** sleep: the device switches off completely (lowest drain); the rocker or the scheduled update (RTC) turns it on.
- **Sleep now**: hold the rocker push 2.5 s anywhere, or use the new Sleep now row in Settings.
- Keep awake On USB / Always: no idle sleep while on USB power / never.
- Learned battery limit: after a brown-out the device raises its low-battery limit (3.3-3.9 V) and sleeps cleanly before it. Switch off with "Learn battery limits".
- The Wi-Fi connect time per wake is capped, so a missing network no longer keeps the device awake for a minute or more.
- The current tab is kept across sleep, also after Power off.
- Status pills (Power off, Deep sleep, Touch, next update, Keep awake) replace the "Zz" badge before sleep.
- A scheduled wake does a full screen refresh when the last one is 3 hours old, which stops the grey drift.

### Updates
- **Firmware update from Settings > Tools**: the device checks GitHub about weekly (when Wi-Fi is already up) and shows "Update available". Check now, then confirm with Yes / No. The download is checked with SHA-256, and the old firmware is restored automatically after 3 failed starts. Needs USB power or battery of 50 % or more. Install 1.3.0 with the installer once; later versions can be installed from the device.

## 1.2.1 - 2026-10-30

### Installer
- Windows: the installer no longer opens an empty console window behind the app.

## 1.2.0 - 2026-10-30

### Dashboard
- **History graph widget**: `display: graph` shows a sensor's history right on the tab (line, step or bars, same options as the history popup). Default size 2x2. It updates on every wake and on the scheduled refresh for the visible tab, and the last graph stays on screen while the device sleeps.
- A changed graph is redrawn with a single screen refresh, so a wake takes less time.
- Demo mode is smaller (4 tabs) and still shows every widget type, including graph widgets.

### Fixes
- Fixed a rare hang at power-on (about 1 in 10 cold starts) that needed the 15 s watchdog to recover.

### Installer and docs
- Redesigned installer with a cleaner look. After installing (or after an error) "Back" returns to the version choice instead of reinstalling.
- The installer now has the same version number as the firmware.
- Simpler README with a 4-step start. All options are now in `docs/CONFIG.md`, and the build notes are in `docs/DEVELOPMENT.md`.
- A new animated tour of the screens on the README and the website.

## 1.1.0 - 2026-10-30

### Install and website
- **Inkhaus Installer**: a small desktop app for Windows, macOS and Linux that downloads a released firmware and installs it on the M5Paper over USB, with real progress. No PlatformIO or Python needed (see `docs/FLASHER.md`).
- The installer can also upload your `config.yaml` and `secrets.yaml` to the SD card over USB and restarts the M5Paper afterwards.
- Release builds of the firmware and the installer are produced automatically for every version tag.
- New one-page website for Inkhaus.
- The project is renamed from Inkling to Inkhaus (splash screen, README, logo).

### Dashboard
- History popup for sensors: long press or rocker push opens a 24 h line / step graph, or 7 day and daily bars from Home Assistant statistics.
- Brightness popup for dimmable lights: long press (or rocker long push), tap-to-set bar, -/+10 %, presets, Off.
- Sensor values show 1 decimal by default (`decimals` overrides).
- Demo mode now shows realistic sample charts.
- Landscape: a rule line between the tabs and the widgets.

### Network and settings
- Up to 4 Wi-Fi profiles in `secrets.yaml`, chosen automatically or forced in Settings; Home Assistant connection Auto / Internal / External, learned per network.
- Wi-Fi Auto reconnects to the last network without a scan.
- Settings reorganised into Display, Sleep & wake, Network and Tools pages.

### Power and display
- Faster wake: the screen reacts after about 1.6 s instead of 3.2 s, and Wi-Fi starts earlier.
- A bold "Zz" badge shows that the device is going to sleep, the same in every wake mode.
- The splash screen now shows on every cold boot (reset button, power loss, flashing), followed by a full redraw; a deep-sleep wake never shows it.
- Cleaner popups: they keep their grey tones, with a full refresh when they close.

## 1.0.0 - 2026-10-29

First release of Inkling, an e-ink Home Assistant remote for the M5Stack M5Paper.

### Dashboard and widgets
- Config-driven dashboard: tabs and widgets from `config.yaml` on the SD card (or sent over USB).
- Widgets for `cover`, `light`, `switch`, `automation`, `climate`, `sensor`, `binary_sensor`,
  `weather` and `vacuum`; entity groups (device-side lists, e.g. all shutters at once).
- Sensors can show an attribute plus up to two details, with unit override and rounding.
- Covers without position feedback (state `unknown`) work: optimistic Opening / Closing / Stopped.
- Portrait (2 columns) and landscape (4 or 5 columns per tab, `landscape_columns`); tabs with
  too many widgets split into sub-pages.
- Time zone as a POSIX TZ string (`timezone`).
- Config errors are reported with path and line number; the validated config is cached in flash.

### Home Assistant
- REST API with a long-lived token; one `POST /api/template` call fetches all states.
- Local-first URL with an optional external HTTPS URL as fallback (remembers which worked).
- HTTPS with the full Mozilla root bundle (works for Nabu Casa, Cloudflare, Let's Encrypt, ...).
- Fast taps: optimistic UI, explicit on/off actions, one keep-alive connection per wake,
  actions queued before Wi-Fi is up are sent first.
- Wi-Fi fast reconnect (cached BSSID and channel, optional static IP); NTP clock sync at most
  once per 24 h.

### Power and display
- Three wake modes: Button (default), Touch, Touch & Button. Deep sleep with the power hold.
- Scheduled refresh (off / 15 / 30 / 60 / 120 / 240 min), idle timeout 10 / 20 / 30 / 60 s.
- Last known states persist across sleep and power loss; the status bar shows the link phase
  and staleness; the sleep indicator shows how to wake the device.
- Clean e-ink handling: partial refreshes only where something changed, fast black/white
  feedback, a full refresh on page changes, cold-boot re-render without a flash.
- Boot without the IT8951 reset pulse (display start-up in about 70 ms on a restart).

### Settings and tools
- On-device Settings: orientation, wake mode, refresh interval, idle timeout, firmware and
  battery info, refresh now.
- Tools page: Demo mode (built-in showcase, no Home Assistant needed) and Debug log
  (`/wakelog.csv` and `/debug.log` on the SD card).
- Splash screen on a cold boot.
- `secrets.yaml` (Wi-Fi, HA URLs, token) separate from `config.yaml` (dashboard).
- Host tools: `tools/provision.py` (send config/secrets over USB), `tools/wakelog.py` (read logs
  from the SD card), `tools/screenshot.py`, `tools/serial_capture.py`.

### Known limitations
- The splash shows on a cold boot only when the screen record is unknown (e.g. after flashing); a plain reset skips it (planned for 1.1.0).
- The first HTTPS request of a wake takes about 4 s via Cloudflare-hosted domains (TLS
  handshake); later requests of the same wake reuse the connection.
- The touch controller stays awake during sleep; the standby current is not yet measured.
- Covers without position show "-" instead of a percentage.
- Battery life has not been measured over weeks yet (target: about one month per charge).
- BLE instead of Wi-Fi is only a future idea (see docs/ARCHITECTURE.md).
