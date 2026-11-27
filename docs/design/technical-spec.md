# Technical Specification

## 1. Toolchain

| Item | Version / choice |
|---|---|
| ESP-IDF | **5.4.x** (legacy built on 5.4.0) |
| Target | `esp32s3` |
| LVGL | **8.4.0** from the IDF Component Registry (`lvgl/lvgl: "~8.4.0"`), **unmodified** |
| Touch | `espressif/esp_lcd_touch_gt911: "^1"` |
| Build | `idf.py build`; CMake components |
| Host tests | Unity or plain C test runner for `brew_model` (CMake host build, or `idf.py --preview set-target linux`) |

## 2. LVGL version decision

**Recommendation: LVGL 8.4.0.** The board bring-up in `reference/board_bringup/lvgl_port.c` uses v8 internals (`lv_disp_drv_t`, `_lv_refr_get_disp_refreshing()`, `inv_areas`) for tear-free direct mode. It is proven on this exact hardware. Porting to v9 means rewriting the port, for example with `espressif/esp_lvgl_port` v2, which supports RGB double-buffer and avoid-tearing. That is doable, but it is extra risk unrelated to the product goal.

If v9 is chosen later, regenerate the image arrays with the v9 converter. The v8 C arrays in `docs/legacy/lvgl8_c_arrays/` are not compatible with v9.

## 3. Repository layout (new repo)

```
tea-timer/
├── CMakeLists.txt
├── sdkconfig.defaults            # from reference/board_bringup + additions in §8
├── partitions.csv                # §8
├── main/
│   ├── CMakeLists.txt
│   ├── idf_component.yml         # lvgl ~8.4.0, esp_lcd_touch_gt911 ^1
│   └── main.c                    # init order only (§5)
├── components/
│   ├── board/                    # PORTED from reference/board_bringup (rename functions, fix B12)
│   │   ├── board_lcd.c/.h        # RGB panel + CH422G + GT911 + backlight
│   │   ├── lvgl_port.c/.h        # LVGL task, mutex, tick, tear avoidance
│   │   └── Kconfig               # from Kconfig.projbuild
│   ├── brew_model/               # PURE C. No LVGL or IDF includes
│   │   ├── brew_model.c/.h
│   │   └── test/                 # host unit tests
│   ├── settings/                 # NVS-backed config (intervals, tz, brew start)
│   ├── net/                      # wifi_mgr.c (STA/AP/APSTA state machine), captive_dns.c, time_sync.c
│   ├── web/                      # esp_http_server, REST handlers, embedded index.html
│   │   └── www/index.html
│   └── ui/
│       ├── ui_main.c/.h          # the main screen
│       ├── ui_settings_overlay.c # on-device interval editor
│       ├── ui_strings.c/.h       # all Turkish texts
│       ├── fonts/                # generated Turkish-glyph fonts (ui-spec §4)
│       └── images/               # generated from assets/images/
├── assets/images/                # source PNGs (source of truth)
└── docs/                         # product, design, hardware, legacy docs; roadmap; slices
```

## 4. Modules and interfaces

### 4.1 `brew_model` (pure, host-testable)
Implemented in slice 02; the header `components/brew_model/include/brew_model.h` is authoritative, the full contract is `specs/003-brew-model/contracts/brew_model-api.md`.

```c
typedef enum { BREW_IDLE, BREW_BREWING, BREW_FRESH, BREW_PERFECT, BREW_OVER, BREW_SPOILED, BREW_STATE_COUNT } brew_state_t;

typedef struct { uint32_t t_fresh_s, t_perfect_s, t_over_s, t_spoiled_s; } brew_thresholds_t;
#define BREW_THRESHOLDS_DEFAULT_INIT { 1500u, 2400u, 7200u, 10800u }               // 25/40/120/180 min
#define BREW_THRESHOLDS_DEFAULT ((brew_thresholds_t)BREW_THRESHOLDS_DEFAULT_INIT)

typedef enum { BREW_THRESHOLDS_OK, BREW_THRESHOLDS_NOT_WHOLE_MINUTES,
               BREW_THRESHOLDS_OUT_OF_RANGE, BREW_THRESHOLDS_NOT_INCREASING } brew_thresholds_result_t;

// whole minutes -> fresh 1..600 min, spoiled <= 1440 min -> strictly increasing (functional-spec §3)
brew_thresholds_result_t brew_thresholds_check(const brew_thresholds_t *t);
bool         brew_thresholds_valid(const brew_thresholds_t *t);
brew_state_t brew_state_for(bool running, uint32_t elapsed_s, const brew_thresholds_t *t);
// seconds until next threshold; returns false when not running or SPOILED
bool         brew_time_to_next(bool running, uint32_t elapsed_s, const brew_thresholds_t *t,
                               uint32_t *remaining_s, brew_state_t *next);
uint32_t     brew_remaining_minutes_ceil(uint32_t remaining_s);   // 0 = "under one minute" (ui-spec §2)
// 0..1000 progress inside the current stage; 0 when not running, 1000 in SPOILED
uint16_t     brew_stage_progress_permille(bool running, uint32_t elapsed_s, const brew_thresholds_t *t);
void         brew_format_elapsed(uint32_t elapsed_s, char *buf, size_t len); // "MM:SS" or "H:MM:SS", capped 99:59:59
const char  *brew_state_name(brew_state_t s);                      // "IDLE" … "OVER_STEEPED" … "SPOILED" (web API)
brew_state_t brew_alert_state(brew_state_t prev, brew_state_t now); // newly entered state, else BREW_IDLE (FR-32)
```

### 4.2 `brew_timer` (the runtime; can live in `ui` or as its own small component)
- Holds `running`, `start_mono_us` (`esp_timer_get_time()`), and optionally `start_epoch`.
- `elapsed_s = (now_mono_us - start_mono_us) / 1e6`.
- On boot resume (FR-14): when the clock becomes valid and NVS has `brew_start` > 0, set `start_mono_us = now_mono_us - (now_epoch - brew_start) * 1e6`. If the result is negative or more than 7 days, discard it.
- On Start with the clock valid, write `brew_start = now_epoch` to NVS. If the clock is not valid, write nothing.
- On Reset, erase `brew_start`.

### 4.3 `settings` (NVS namespace `teatimer`)

| Key | Type | Default | Notes |
|---|---|---|---|
| `cfg_ver` | u8 | 1 | schema version |
| `t_fresh` | u32 | 1500 | seconds |
| `t_perfect` | u32 | 2400 | |
| `t_over` | u32 | 7200 | |
| `t_spoiled` | u32 | 10800 | |
| `snd_en` | u8 | 1 | sound alerts on/off (FR-31) |
| `quiet_from` / `quiet_to` | u16 | absent | minutes after midnight; quiet hours off when absent (FR-34) |
| `tz` | str (≤64) | `<+03>-3` | POSIX TZ |
| `brew_start` | i64 | absent | Unix epoch, present only while a synced brew runs |

Wi-Fi credentials are stored by the IDF Wi-Fi driver in its own NVS (`esp_wifi_set_config` with `WIFI_STORAGE_FLASH`). Do not store them in `teatimer`.

API: `settings_load()`, `settings_get_thresholds()`, `settings_set_thresholds()` (validates, then writes atomically with one commit), `settings_reset_thresholds()`, `settings_get_tz()`, `settings_set_tz()`. Change notifications go through an **esp_event** base `SETTINGS_EVENT` so the UI and timer react.

### 4.4 `net`
- **wifi_mgr** states: `NO_CREDS → AP_PROVISIONING`, `HAS_CREDS → STA_CONNECTING → STA_CONNECTED`, `STA_CONNECTING (> 120 s) → APSTA_FALLBACK`. Emits `NET_EVENT_{STATE_CHANGED, GOT_IP, LOST_IP}`.
- SoftAP: SSID `TeaTimer-%02X%02X`, channel 1, max 2 clients, IP `192.168.4.1/24`.
- **captive_dns**: a minimal UDP/53 responder that answers every A query with the AP IP. Runs only while the AP is up.
- Captive-portal detection: answer `/generate_204`, `/hotspot-detect.html`, `/connecttest.txt` and `/ncsi.txt` with a **302** to `http://192.168.4.1/`.
- **time_sync**: `esp_netif_sntp` with `pool.ntp.org` and `time.google.com`. Starts on `GOT_IP`. Applies TZ through `setenv("TZ")` and `tzset()`. Emits `TIME_EVENT_SYNCED`. "Clock valid" means `time(NULL) > 1700000000`.

### 4.4a `buzzer` (in `components/board`)
- Uses the **LEDC** peripheral on **GPIO6**: timer 0, channel 0, 8-bit duty, and a frequency set per tone.
  - Passive piezo: about 2.7 kHz (near the typical piezo resonance), 50 % duty.
  - Active buzzer: frequency is irrelevant; the pin is just driven high or low (see `CONFIG_TEA_BUZZER_ACTIVE`).
- API:
  - `buzzer_init()`
  - `buzzer_play(const buzzer_note_t *pattern, size_t n, uint8_t repeat)`, where `buzzer_note_t` is `{freq_hz, on_ms, off_ms}`
  - `buzzer_stop()`
- Non-blocking: the pattern runs in a small `esp_timer` one-shot chain. It never blocks the LVGL task.
- Kconfig options:
  - `CONFIG_TEA_BUZZER_GPIO` (default 6)
  - `CONFIG_TEA_BUZZER_ACTIVE` (bool; active buzzer = plain on/off with no PWM)
  - `CONFIG_TEA_BUZZER_ACTIVE_LOW` (bool; many 3-pin modules are active low)
- The UI decides when to beep. The state-transition detection lives in the UI refresh timer and compares the previous and current `brew_state_t`. The buzzer module only plays patterns.

### 4.5 `web` (esp_http_server)

| Method | Path | Body / response |
|---|---|---|
| GET | `/` | embedded `index.html` (gzip optional) |
| GET | `/api/status` | `{"fw":"1.0.0","ip":"…","wifi":"connected","ssid":"…","rssi":-55,"time_synced":true,"now":"2026-11-27T14:05:00+03:00","brew":{"running":true,"elapsed_s":812,"state":"BREWING"}}` |
| GET | `/api/config` | `{"t_fresh_min":25,"t_perfect_min":40,"t_over_min":120,"t_spoiled_min":180,"tz":"<+03>-3","sound":true,"quiet":null}` (`quiet` is `{"from":"23:00","to":"07:00"}` when set) |
| POST | `/api/buzzer/test` | plays the FRESH pattern once (used for wiring checks) |
| POST | `/api/config` | same shape, partial allowed for `tz`. Thresholds are all-or-nothing. `400 {"error":"…"}` on validation failure |
| POST | `/api/config/reset` | restore threshold defaults |
| GET | `/api/wifi/scan` | `[{"ssid":"…","rssi":-60,"auth":true}]` |
| POST | `/api/wifi` | `{"ssid":"…","password":"…"}` → `202`; poll `/api/status` for the result |
| POST | `/api/wifi/forget` | erase credentials, start AP |

Use cJSON (bundled with IDF). Limit request bodies to 1 KB.

## 5. Tasks, threading, init order

```
app_main:
  nvs_flash_init (erase+retry on NO_FREE_PAGES / NEW_VERSION)
  esp_event_loop_create_default, esp_netif_init
  settings_load
  board_lcd_init()                 -> starts LVGL task (core 1, prio 2)
  lvgl_lock; ui_main_create(); lvgl_unlock
  wifi_mgr_start()                 -> Wi-Fi task (core 0)
  web_server_start()
```

- **Rule:** every `lv_*` call outside the LVGL task must hold `lvgl_port_lock()`. Net and settings events must **not** touch LVGL directly. The handler posts to a small queue or sets atomic flags. A 250 ms `lv_timer` in the UI drains them and refreshes.
- The UI refresh timer (`lv_timer`, 250 ms) recomputes elapsed and state, and updates widgets **only on change** (fixes B4).
- Wi-Fi on core 0, LVGL on core 1 (`CONFIG_EXAMPLE_LVGL_PORT_TASK_CORE=1`, as in legacy).

## 6. Memory
- Framebuffers (2 × 800×480×2 = 1.5 MB) live in PSRAM (legacy config).
- Images: 4 × 200×200 plus a logo. As RGB565+alpha (3 B/px) that is about 120 KB each, in flash rodata (`CONFIG_SPIRAM_RODATA=y` already set). This is acceptable. See assets/README.md for the alternatives.
- The Wi-Fi and LWIP static buffers are fine with 8 MB PSRAM. Enable `CONFIG_SPIRAM_TRY_ALLOCATE_WIFI_LWIP=y`.

## 7. HTML page
A single file, `components/web/www/index.html`, embedded with `EMBED_FILES` (or `EMBED_TXTFILES`). Vanilla JS with `fetch()`. Turkish labels. Mobile-first, because it is used from a phone on the hotspot.

## 8. Build configuration

`sdkconfig.defaults` = `reference/board_bringup/sdkconfig.defaults` **minus** all demo flags (`LV_USE_DEMO_*`, `LV_USE_TEA_TIMER`, `LV_USE_PERF_MONITOR` (set to n for release)), **plus**:
```
CONFIG_ESPTOOLPY_FLASHSIZE_16MB=y      # module is N16R8 (legacy wrongly set 8MB)
CONFIG_SPIRAM_FETCH_INSTRUCTIONS=y     # helps against RGB drift with Wi-Fi (hardware §8)
CONFIG_COMPILER_OPTIMIZATION_PERF=y
CONFIG_PARTITION_TABLE_CUSTOM=y
CONFIG_PARTITION_TABLE_CUSTOM_FILENAME="partitions.csv"
CONFIG_ESP_WIFI_SOFTAP_SUPPORT=y
CONFIG_SPIRAM_TRY_ALLOCATE_WIFI_LWIP=y
CONFIG_HTTPD_MAX_REQ_HDR_LEN=1024
CONFIG_LWIP_MAX_SOCKETS=16
CONFIG_LV_FONT_MONTSERRAT_14=y        # fallback only; custom TR fonts used in UI
CONFIG_LV_USE_QRCODE=y                # only if Q3 = yes
```

`partitions.csv` (16 MB flash, OTA-ready even though OTA is out of scope):
```
# Name,   Type, SubType, Offset,   Size
nvs,      data, nvs,     0x9000,   0x6000
otadata,  data, ota,     0xf000,   0x2000
phy_init, data, phy,     0x11000,  0x1000
ota_0,    app,  ota_0,   0x20000,  0x600000
ota_1,    app,  ota_1,   0x620000, 0x600000
storage,  data, nvs,     0xC20000, 0x10000
```
The remaining space (about 3.9 MB) is free for later use, for example a SPIFFS or LittleFS image partition.

The board code must manage the CH422G through a shadow-byte API (`board_exio_set(bit, level)`), not magic bytes. The default after init is `0x1E` (USB mode, see hardware §3).

Compile app components with `-Wall -Wextra -Werror`. Do not use `-Wno-format` (fixes B5).

## 9. Testing
- **Host:** `brew_model` boundary tests: each threshold −1 s, 0, +1 s; validation (equal, decreasing, out of range); formatting (59:59 → 1:00:00, cap).
- **Device smoke:** flash, then Start, then wait using short thresholds (for example 1/2/3/4 min set through the web) and check all transitions.
- **Network:** no credentials → AP; wrong password → error page and AP stays up; router off → fallback AP after 120 s; SNTP sync updates the clock.

## 10. Milestones (implement in order)

1. **M1 – Skeleton and board:** new repo, port `board/`, blank LVGL screen with a label, touch works, no tearing.
2. **M2 – Brew model:** `brew_model` with host tests passing.
3. **M3 – Main page UI:** layout from 04, Turkish fonts, images, Start/Reset, live elapsed time and state (defaults hard-wired).
4. **M4 – Settings and sound:** NVS settings, on-device interval overlay, live re-evaluation (FR-7), buzzer driver and alert patterns (FR-29…33).
5. **M5 – Wi-Fi provisioning:** SoftAP, captive DNS, provisioning page, STA connect and fallback, status icon.
6. **M6 – Time:** SNTP, TZ, date/time on the main page, brew persistence and resume (FR-14).
7. **M7 – Web settings:** full REST API and settings page.
8. **M8 – Hardening:** zero warnings, acceptance run (06), README for the new repo.
