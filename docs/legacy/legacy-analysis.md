# Legacy Code Analysis

## 1. Where the app lives

| Path | Role |
|------|------|
| `main/main.c` | `app_main()` initialises the board (`waveshare_esp32_s3_rgb_lcd_init()`), takes the LVGL lock, calls `lv_tea_timer()` |
| `main/waveshare_rgb_lcd_port.c/.h` | RGB panel, I2C, CH422G expander, GT911 touch, backlight |
| `main/lvgl_port.c/.h` | LVGL task, tick, mutex, tear-avoidance (double FB, direct mode) |
| `components/lvgl__lvgl/` | **Vendored and modified** LVGL 8.4.0. The tea timer was added as a "demo" (`LV_USE_TEA_TIMER` in LVGL's Kconfig, `demos/lv_demos.h`, `env_support/cmake/esp.cmake`) |
| `components/lvgl__lvgl/demos/tea_timer/lv_tea_timer.c` | The whole app: UI, timer logic, state machine (1568 lines; about 250 are tea-specific) |
| `components/lvgl__lvgl/demos/tea_timer/assets/` | Images converted to LVGL C arrays |

Copies are in `reference/legacy_app/` and `reference/board_bringup/`.

## 2. What the app does

The screen is an LVGL tabview with three tabs: **Timer**, **Analytics**, **Shop**. Only **Timer** has real tea logic. Analytics and Shop are leftover widget-demo content with Turkish titles and fake data. A floating colour-picker button (also from the demo) changes the theme colour.

### Timer tab (the one to rebuild)
- Header (tab bar): the `rdc_partner_s` logo (225×40) on the left and a muted subtitle **"Tea Timer - IOT Project"**.
- One card containing:
  - a 200×200 tea image (`avatar`)
  - a status title (`label_status`, large font, colour changes with state)
  - a description (`dsc`, muted, wraps)
  - a bullet icon and elapsed-time label: `"Gecen Sure: <m>d <s>s"` (d = *dakika*/minutes, s = *saniye*/seconds)
  - a **Başlat** (Start) button and a **Sıfırla** (Reset) button

### Behaviour
- **Başlat**: records `start_time = lv_tick_get()`, sets `timer_running`, disables Başlat, enables Sıfırla.
- **Sıfırla**: stops the timer, restores the idle texts and image, sets the elapsed label to `0d 0s`, re-enables Başlat.
- An `lv_timer` fires every 100 ms. While running it computes elapsed seconds, updates the label, maps elapsed time to a state, and sets the texts, colour and image.

### State table (hard-coded `#define`s)

| State enum | Starts at | Status text (ASCII in legacy) | Description | Status colour | Image |
|---|---|---|---|---|---|
| `TEA_NOT_BREWED` (idle) | — (not running) | Henuz demlenmedi | Soyle guzel bir cay olsa da icsek. | black `0x000000` | `cay_demle` (teapot) |
| `TEA_NOT_READY` | 0 s | Demleniyor... | Biraz sabir, guzel bir cay icin beklenir. | black | `cay_acik` (light tea glass) |
| `TEA_READY_FRESH` | 1500 s (25 min) | Taze! | Artik icilebilir, afiyet olsun. | green `0x00FF00` | `cay_standart` (red tea glass) |
| `TEA_READY_PERFECT_STEEP` | 2400 s (40 min) | Tam demini aldi! | Off su cay var ya dunyalara bedel, afiyet olsun . | green | `cay_standart` |
| `TEA_READY_OVER_STEEP` | 7200 s (120 min) | Hala guzel, icilir! | Taze degil ama hic yoktan iyidir, ic bir tane daha. | orange `0xFFA500` | `cay_standart` |
| `TEA_UNDRINKABLE` | 10800 s (180 min) | Artik Icme! | Zift gibi olmustur, icip de mideni bozma. Yenisini mi demlesek? | red `0xFF0000` | `cay_zift` (dark tea glass) |

The thresholds are cumulative: each one is elapsed time since Start. The new app keeps these values as **defaults** and makes them configurable (see functional-spec §3).

## 3. Keep

- The state model, texts, colours and image mapping above. Restore the Turkish diacritics in the new app (see functional-spec §2).
- The single-card layout idea: image on the left, texts on the right, buttons at the bottom right.
- The board bring-up code (`waveshare_rgb_lcd_port.*`, `lvgl_port.*`, `Kconfig.projbuild`, `sdkconfig.defaults`).
- The source PNGs in `assets/images/`.

## 4. Drop

- The Analytics and Shop tabs, charts, meters, the colour changer, the hidden keyboard, the 3-way responsive layouts (`DISP_SMALL`/`MEDIUM`): the target is fixed at 800×480.
- Every modification to the LVGL library itself. The new app must use **unmodified** LVGL from the component registry, with the app code in its own component.
- Unused assets: `avatar.png`, `clothes.png`, `lvgl_logo.png`, `img_*` arrays, `cay_acik__.c`.
- `screenshot1.png` and `screenshot1.gif` in the legacy folder are the **stock LVGL widgets demo** screenshots ("Elena Smith"), not the tea timer. Do not use them as UI references.

## 5. Bugs and quirks found (do not carry over)

| # | Issue | Impact | Fix in new app |
|---|---|---|---|
| B1 | Elapsed time comes from `lv_tick_get()` (uint32 ms) and `start_time` is `uint64_t` while `current_time` is `uint32_t` | Wraps after about 49.7 days; mixed-width subtraction is fragile | Use `esp_timer_get_time()` (int64 µs). When the wall clock is valid, also store the start epoch |
| B2 | The brew is lost on reboot or power cut | User loses a running brew | Persist the start epoch in NVS when the clock is synced (functional-spec §4, FR-14) |
| B3 | `cay_acik.c` (4-bit indexed) and `cay_acik__.c` (ARGB) **both define the symbol `cay_acik`**, and the CMake glob compiles both | Duplicate-symbol link error, or one silently wins | Generate exactly one array per image from the PNGs |
| B4 | Labels and images are re-set every 100 ms even when the state has not changed | Needless redraws and invalidation | Update only when the state or the displayed second changes |
| B5 | `"%lud %lus"` with `uint32_t` arguments, `-Wno-format` in CMake to silence the warnings | Format warnings hidden | Use `PRIu32` and remove `-Wno-format` |
| B6 | Widget handles (`baslat_btn`, `label_status`, `dsc`, `avatar`, …) are non-`static` globals | Namespace pollution | Keep them file-static inside the UI module |
| B7 | All texts are ASCII-only (no ş, ğ, ı, ç, ö, ü, İ) because the stock Montserrat font has no Turkish glyphs | Poor localisation | Generate a custom font with Turkish glyphs (ui-spec §4) |
| B8 | `TEA_NOT_BREWED_THRESHOLD` and `TEA_NOT_READY_THRESHOLD` are both 0 and unused | Dead config | Model idle as "not running", not as a threshold |
| B9 | Timer logic is mixed into UI callbacks | Hard to test | Separate a pure `brew_model` (logic) from the UI (technical-spec §4) |
| B10 | The status colour for idle and brewing is pure black `0x000000` on a light theme; pure green `0x00FF00` is hard to read on white | Readability | Use the palette in ui-spec §3 |
| B11 | `dependencies.lock` holds absolute local paths (`E:\work-iot\...`) | Not portable | Use registry dependencies in the new repo and commit a fresh lock file |
| B12 | `static const char *TAG` sits in a header (`waveshare_rgb_lcd_port.h`) | One copy per translation unit | Define a TAG per `.c` file |
| B13 | `sdkconfig.defaults` sets an 8 MB flash, but the module is N16R8 (16 MB) | Half the flash is unused | Set `CONFIG_ESPTOOLPY_FLASHSIZE_16MB=y` (hardware §1) |
| B14 | CH422G is driven with magic bytes. After init EXIO5 = 1 (CAN mode), so the native USB port is disabled | Confusing, and USB does not enumerate | Use a shadow-byte EXIO API with default `0x1E` (hardware §3) |
