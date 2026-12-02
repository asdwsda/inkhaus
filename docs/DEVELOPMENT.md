# Development

Building, testing and the project layout. Users: see the [README](../README.md).

## Build from source

1. Install [PlatformIO](https://platformio.org/) (e.g. `pipx install platformio`).
2. Build and flash (M5Paper connected over USB):

   ```bash
   pio run                      # build
   pio test -e native           # unit tests on the PC
   pio run -e m5paper -t upload --upload-port /dev/ttyUSB0
   ```

   The first build downloads the ESP32 toolchain (a few hundred MB).
3. Alternatively send the files over USB with the helper script:

   ```bash
   python3 tools/provision.py --dry-run config.yaml          # size + CRC check, no device access
   python3 tools/provision.py config.yaml                    # sent as /config.yaml
   python3 tools/provision.py --name secrets.yaml secrets.yaml
   ```

   The tool never prints file content, only a summary such as `PUT-SECRETS ok wifi=yes ha=yes`.

For development you can put credentials in `include/secrets.h` (copy `include/secrets.example.h`);
it is only used when neither file provides a connection.

Design decisions and their reasons: [ARCHITECTURE.md](ARCHITECTURE.md). The installer: [FLASHER.md](FLASHER.md).

## Debug log

With Debug log on (Settings, Tools) each wake appends a line to `/wakelog.csv` and messages to
`/debug.log` on the SD card:

```bash
python3 tools/wakelog.py wakelog.csv
python3 tools/wakelog.py --file debug.log debug.log
```

Dev tip: Settings > Sleep & wake > Keep awake = On USB stays set on the dev device, so it is awake whenever plugged in.

## Self-update (OTA) testing

- Debug build: set the NVS `ota/url` or build with `-DOTA_TEST_URL=\"http://HOST:PORT/\"`, then run
  `tools/ota_test_server.py --bin .pio/build/m5paper/firmware.bin --version 9.9.9` (`--corrupt` serves altered
  bytes; the device must reject them).
- `tools/make_manifest.py` writes `manifest.json` (version, size, sha256).
- Network jobs (check, download) run in a one-shot 20 KB-stack task (task 089); the loop stack is too small for TLS.
- Before tagging a release, test the install over real HTTPS from the latest GitHub release: build and flash
  `PLATFORMIO_BUILD_FLAGS='-DFW_VERSION=\"<older>\"' pio run -e m5paper-debug -t upload` (the `#ifndef` in
  `include/version.h` lets the flag win), Settings > Tools > Firmware > Yes, install; the device must reboot into the
  release, log `OTA: healthy` and show "Updated from <older>". The local test server only exercises plain HTTP.
- Release checklist: first run the `security-officer` full-project audit (report in the gitignored `.security/`, never committed), then bump `include/version.h`, `tools/flasher/Cargo.toml` and CHANGELOG. The release must contain
  `firmware.bin` and `manifest.json`, or devices won't see the update. Pre-releases are ignored by the device.

## Repository layout

| Path | Contents |
|---|---|
| `src/`, `include/` | Device code (Arduino, M5Unified/M5GFX); `include/version.h` holds the firmware version; `tools/flasher/Cargo.toml` must carry the same version (the release workflow checks both against the tag) |
| `lib/` | Pure C++17 logic with no Arduino dependencies, unit-tested on the PC: `config`, `settings`, `ha_client`, `model`, `power`, `ui`, `session`, ... |
| `test/` | Native unit tests (Unity) |
| `config.example.yaml`, `secrets.example.yaml`, `demo.yaml` | Example dashboard, example credentials, built-in demo |
| `certs/` | Root certificate bundle for HTTPS |
| `docs/ARCHITECTURE.md` | Architecture and decision log |
| `docs/tasks/` | One file per task, with acceptance criteria |
| `docs/ui/` | Style guide, layout and widget specs, SVG mockups; `png/` has the renders |
| `docs/battery-test-plan.md` | How to measure battery life |
| `tools/` | `provision.py`, `wakelog.py`, `serial_capture.py`, `screenshot.py`, `device_lock.sh`, mockup tooling |
| `probe/`, `epdtest/` | Diagnostic firmwares used to measure the hardware |

Mockups are reviewed as PNGs rendered with DejaVu Sans, the font the firmware uses.

## How it's developed

The project is built with [Claude Code](https://claude.com/claude-code) agents, defined in
`.claude/agents/`: an architect who plans, reviews and commits; a UI designer who writes the specs;
a firmware developer; and a tester. Each task goes through spec, implementation, independent
testing and review. See [CLAUDE.md](../CLAUDE.md) and [docs/tasks/README.md](tasks/README.md).
