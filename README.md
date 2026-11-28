# Tea Timer (Ofis Çay Zamanlayıcısı)

A single-screen Turkish office tea brew timer for the **Waveshare ESP32-S3-Touch-LCD-4.3** (`800×480` capacitive touchscreen), built with **ESP-IDF 5.4.x** and unmodified **LVGL 8.4.0**.

It tracks every stage of Turkish *demlik* tea at a glance — **Demleniyor → Taze → Tam deminde → Hâlâ güzel → Zift** — with a dark **Gece Ocağı** UI, configurable NVS intervals, smartphone Wi-Fi provisioning via SoftAP captive portal, internet clock sync (SNTP) with power-cut brew resume, and optional external piezo buzzer alerts.

<p align="center">
  <img src="docs/images/screen-fresh.png" alt="Tea Timer — Design B Gece Ocağı (Taze!)" width="720" />
</p>

---

## Screen Visuals (Design B · Gece Ocağı)

The interface implements **Design B · Gece Ocağı** (dark theme, `B_Ekran` artboard from the [Claude Design canvas](https://claude.ai/code/artifact/e47e3c8d-fd0e-46bd-8792-d9b02ff9a0ba), `docs/design/ui-spec.md`), rendered on the 800×480 RGB565 panel using custom Turkish-glyph **DM Sans** + **DM Mono** fonts and dark-keyed tea illustrations:

| Demleniyor (`BREWING`) | Taze! (`FRESH`) |
| :---: | :---: |
| <img src="docs/images/screen-brewing.png" alt="Demleniyor screen" width="380" /> | <img src="docs/images/screen-fresh.png" alt="Taze screen" width="380" /> |
| **Tam demini aldı! (`PERFECT`)** | **Artık İçme! (`SPOILED`)** |
| <img src="docs/images/screen-perfect.png" alt="Tam demini aldı screen" width="380" /> | <img src="docs/images/screen-spoiled.png" alt="Artık İçme screen" width="380" /> |

### Key UI Highlights
- **5-arc progress ring & halo**: Each brew stage occupies one 72° arc segment with per-state colours, live progress marker, and a dark-keyed 156×156 tea illustration.
- **Live Turkish clock & stage schedule**: 1 Hz Turkish weekday/date (`Cuma`, `27 Kasım 2026`), 24-hour `HH:MM` with small `:SS`, and real `HH:MM` start times for every stage once SNTP syncs.
- **Header quick actions** (`56×64` touch targets): Gear (on-device interval editor), Sound (instant mute toggle), and Wi-Fi (status badge, tap for IP/SSID or hotspot banner, 3-second hold to forget network).

---

## Features

- **5-Stage Brew State Machine** — Pure C11 core (`components/brew_model`) with 46 host unit tests covering threshold boundaries, validation, countdowns, progress, formatting (`MM:SS` → `H:MM:SS`, capped `99:59:59`), quiet hours, and power-cut resume arithmetic.
- **Configurable Intervals & On-Device Overlay** — Default `25 / 40 / 120 / 180` min (`Taze`, `Tam dem`, `Fazla demli`, `Zift`), editable via the modal `"Demleme Süreleri"` overlay with `±1` / accelerated `±5` min spinners, live validation, and instant mid-brew re-evaluation (`FR-4`–`FR-8`).
- **Sound & Visual Alerts** — Non-blocking LEDC/GPIO external buzzer driver (`GPIO6`, passive or active 3.3 V module) with repeating `"Çay hazır!"` full-width orange toast (tap anywhere to silence, 1 min auto-stop), mute toggle, overlay **Test** button, boot/resume/skipped-stage suppression, and optional quiet hours (`FR-29`–`FR-34`).
- **Wi-Fi Hotspot Provisioning & Captive Portal** — First boot opens WPA2 SoftAP `TeaTimer-XXXX` (8-char MAC-derived password + scannable `lv_qrcode` on screen) with a Core-0 UDP/53 captive DNS responder and offline Turkish setup page (Android & iOS), automatic exponential-backoff reconnect (`1..60 s`), 120 s fallback AP, and 3-second long-press Forget dialog (`FR-19`–`FR-25`).
- **SNTP Time Sync & Power-Cut Brew Resume** — Syncs from `pool.ntp.org` / `time.google.com` (default Istanbul `<+03>-3`), resumes synced brews silently after power loss (`elapsed = now − start`, discarding timestamps `> 7` days or in the future), and writes to NVS strictly on user actions (`FR-14`–`FR-18`, `NFR-3`).

---

## Hardware

**Target Board:** [Waveshare ESP32-S3-Touch-LCD-4.3](https://docs.waveshare.com/ESP32-S3-Touch-LCD-4.3) (SKU 25948, touch version)

| Front (4.3" 800×480 Capacitive IPS) | Rear PCB (ESP32-S3-N16R8, USB-C UART/USB, Sensor AD) |
| :---: | :---: |
| <img src="docs/images/hardware-esp32-s3-touch-lcd-4.3.jpg" alt="Waveshare ESP32-S3-Touch-LCD-4.3 front" width="380" /> | <img src="docs/images/hardware-esp32-s3-touch-lcd-4.3-back.jpg" alt="Waveshare ESP32-S3-Touch-LCD-4.3 rear PCB" width="380" /> |

| Component | Specification |
|---|---|
| **Module** | `ESP32-S3-WROOM-1-N16R8` — Dual-core Xtensa LX7 @ 240 MHz, **16 MB flash**, **8 MB octal PSRAM** |
| **Display** | 4.3" IPS **800×480** RGB565 parallel panel (`ST7262`, double-buffered tear-free direct mode, bounce buffer) |
| **Touch** | Capacitive 5-point `GT911` over I2C (`GPIO8`/`GPIO9`, reset via `CH422G` `EXIO1`) |
| **IO Expander** | `CH422G` managed via shadow-byte read-modify-write API (`EXIO1`–`EXIO5`, backlight on/off via `EXIO2`) |
| **Audio (Optional)** | No built-in speaker/buzzer. Connect a 3.3 V passive (default, ~2.7 kHz PWM) or active buzzer module to the **HY2.0 3P `Sensor AD`** header (`GPIO6`, `3V3`, `GND`) |
| **Clock** | No onboard RTC — wall-clock time comes from SNTP over Wi-Fi |
| **Flashing Port** | USB-C marked **`UART`** (`CH343P`). *(Note: connecting a PC to the native `USB` port disables UART until power-cycled with the native cable unplugged.)* |

Full pin maps, CH422G EXIO bits, schematics, and buzzer wiring live in [docs/hardware/hardware.md](docs/hardware/hardware.md).

---

## Architecture

- **Core Separation**: Wi-Fi driver, LwIP, `captive_dns` (UDP/53), `esp_http_server` (port 80), and `sys_evt` run on **Core 0**; LVGL (`lvgl_port`) runs exclusively on **Core 1** (`< 2 s` boot to first frame, zero UI stalls `> 100 ms`).
- **UI Thread Safety**: Non-UI components (`net`, `web`, `settings`, `brew_timer`, `buzzer`) never call LVGL. They post `esp_event` notifications (`SETTINGS_EVENT`, `NET_EVENT`, `TIME_EVENT`) that set atomic dirty flags drained by a 250 ms `lv_timer` updating widgets only when values change.
- **Flash-Wear Discipline**: Zero NVS writes on boot, idle, brewing, scanning, or hourly SNTP resyncs — writes occur only on explicit user actions (synced Start, Reset, Settings Save, Wi-Fi Save/Forget) and are logged.

```text
├── main/                 # Boot sequence & component init (main.c)
├── components/
│   ├── board/            # ST7262 RGB LCD, GT911 touch, CH422G shadow-byte API, LVGL 8.4 port, LEDC/GPIO buzzer
│   ├── brew_model/       # Pure C11 brew logic + host unit tests (no ESP-IDF / LVGL includes)
│   ├── brew_timer/       # Monotonic microsecond brew runtime + synced NVS power-cut resume
│   ├── settings/         # Thread-safe NVS config (namespace "teatimer": thresholds, sound, quiet hours, TZ, brew_start)
│   ├── net/              # wifi_mgr (STA/AP/APSTA state machine), captive_dns (UDP/53), time_sync (SNTP + POSIX TZ)
│   ├── web/              # esp_http_server, captive redirects, REST API & embedded Turkish provision.html
│   └── ui/               # Design B main screen, settings overlay, alerts/toast, Wi-Fi banner/QR, Turkish strings, fonts & images
├── assets/images/        # Untouched source tea PNGs
├── tools/                # Deterministic generators: gen_fonts.mjs (lv_font_conv) & gen_images.mjs (dark-bg keying)
├── docs/                 # Product specs, UI/technical specs, hardware datasheets, roadmap & slice prompts
└── specs/                # Spec Kit artifacts (spec, plan, research, data-model, contracts, tasks, quickstart) per slice
```

---

## Quick Start

### Prerequisites
- **ESP-IDF 5.4.x** (target `esp32s3`)
- **CMake + Ninja + C11 compiler** (for host unit tests)
- **Node.js 18+** (only if regenerating fonts or images under `tools/`)

### Build & Flash (PowerShell)

```powershell
# 1. Activate ESP-IDF 5.4.x
. <IDF_PATH>\export.ps1

# 2. Build (zero warnings at -Wall -Wextra -Werror)
idf.py build

# 3. Flash and monitor on the CH343 UART port (replace COM7 with your port)
idf.py -p COM7 flash monitor
```

### Run Host Unit Tests (`brew_model`)

```powershell
cmake -S components/brew_model/test -B build-host -G Ninja
cmake --build build-host
ctest --test-dir build-host --output-on-failure --verbose
```

### Regenerate Fonts & Dark-Keyed Images (Optional)

```powershell
npm ci --prefix tools
node tools/gen_fonts.mjs
node tools/gen_images.mjs
```

---

## Wi-Fi Provisioning & HTTP Endpoints

1. On first boot (no saved Wi-Fi), the screen displays the **`TeaTimer-XXXX`** hotspot name, its 8-character password, and a join QR code.
2. Connect from an Android or iOS phone — the Turkish captive portal opens automatically (or navigate to `http://192.168.4.1/`), scan nearby 2.4 GHz networks, enter credentials, and tap **Kaydet**.
3. Once connected, the device shows its local IP on screen and turns off the hotspot after ~30 s. Tap the green header Wi-Fi icon anytime to view SSID & IP, or hold it for **3 seconds** to forget the network.

| Endpoint | Description |
|---|---|
| `GET /` | Self-contained offline Turkish setup page |
| `GET /api/status` | Firmware version, Wi-Fi state/SSID/IP/RSSI, `time_synced`, ISO-8601 `now`, live `brew` state & elapsed seconds |
| `GET /api/wifi/scan` | Nearby 2.4 GHz networks (`?refresh=1` forces a fresh scan) |
| `POST /api/wifi` | Submit `{"ssid":"...","password":"..."}` (`202 Accepted`, tested asynchronously in APSTA mode) |
| `POST /api/wifi/forget` | Erase saved Wi-Fi credentials and restart provisioning hotspot |

---

## Roadmap & Progress

| Slice | Milestone | Status |
|---|---|---|
| 01 — `board-bringup` | M1: RGB LCD, GT911 touch, CH422G shadow-byte API, LVGL 8.4 port | Done |
| 02 — `brew-model` | M2: Pure C11 brew logic + host unit tests | Done |
| 03 — `main-screen` | M3: Design B (Gece Ocağı) main screen, Turkish fonts & keyed images | Done |
| 04 — `settings-overlay` | M4a: NVS persistence & on-device interval overlay | Done |
| 05 — `sound-alerts` | M4b: External buzzer driver, `"Çay hazır!"` toast, mute & quiet hours | Done |
| 06 — `wifi-provisioning` | M5: SoftAP captive portal, QR banner, backoff/fallback & header UI | Done |
| 07 — `time-sync` | M6: SNTP clock, Turkish header date/time, stage clock times & brew resume | Done |
| 08 — `web-settings` | M7: Full web settings page & `/api/config` + `/api/buzzer/test` endpoints | Next |
| 09 — `hardening` | M8: Full acceptance run & release hardening | Planned |

See [docs/README.md](docs/README.md) and [docs/roadmap.md](docs/roadmap.md) for full product, design, and hardware documentation.
