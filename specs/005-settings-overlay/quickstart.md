# Quickstart: Validate Settings Persistence & On-Device Overlay (Slice 04)

## Prerequisites

- ESP-IDF 5.4.x activated (`. <IDF_PATH>\export.ps1`); board connected via the UART USB-C port (CH343P) with native USB unplugged (see `CLAUDE.md`).
- Host CMake + C compiler for `brew_model` host tests (`components/brew_model/test/README.md`).

## 1. Build & Static Checks

```powershell
# 1. Host unit tests (must stay green — AC-26)
cmake -S components/brew_model/test -B build-host
cmake --build build-host
ctest --test-dir build-host --output-on-failure

# 2. Firmware build (must pass with 0 warnings in app components — AC-27)
idf.py build
```

Static checks before flashing:
- Zero compiler warnings in `main/`, `components/settings/`, `components/ui/`, `components/brew_timer/`, `components/brew_model/`.
- No Turkish / non-ASCII string literals outside `components/ui/ui_strings.c` (Constitution VI).
- No `lv_*` calls inside `components/settings/` or inside `on_settings_event()` in `components/ui/ui_main.c` (Constitution III).
- `brew_model` still has zero LVGL/FreeRTOS/ESP-IDF includes (Constitution II).

## 2. Clean-Flash Boot Check (Defaults & Zero Boot Writes)

```powershell
# Optional: erase NVS once to simulate factory-fresh flash
python -m esptool --chip esp32s3 -p <PORT> erase_region 0x9000 0x6000
idf.py -p <PORT> flash monitor
```

Verify in serial monitor and on screen:
1. Log shows `settings` loading defaults (`1500/2400/7200/10800 s`, sound `on`) with **no** `NVS write` log lines.
2. Log shows `ui: first frame at <N> ms` (total power-on to first frame < 2 s — NFR-2, SC-008).
3. Stage list shows `+0 dk`, `+25 dk`, `+40 dk`, `+120 dk`, `+180 dk`.

## 3. Device Acceptance Checks

| # | Action | Expected Outcome | Covers |
|---|---|---|---|
| 1 | Tap the header **gear** icon (and try tapping rapidly twice) | Single centred **"Demleme Süreleri"** card opens over 50 % dimmed backdrop; rows show `25 / 40 / 120 / 180 dk`; **"Sesli uyarı"** switch is **on**; no **Test** button visible; tapping backdrop does not press Start/Sıfırla underneath | FR-001, FR-002, FR-011, FR-015 |
| 2 | Check Turkish text in overlay | `"Demleme Süreleri"`, `"Varsayılan"`, `"İptal"`, `"Sesli uyarı"`, and error text render with 0 missing-glyph boxes | AC-8, FR-013, SC-007 |
| 3 | Tap `−` / `+` once; then hold `−` past 2 s | Single tap changes by ±1 min; hold auto-repeats at 1 min then jumps to 5-min steps after 2 s; clamps at `1 dk` (and `600`/`1440` at top) without wrapping | FR-003, SC-002 |
| 4 | Set `Taze >= Tam dem` (e.g. `40 / 40 / 120 / 180` or `45 / 40 / 120 / 180`) | **Kaydet** becomes disabled; danger-red Turkish error line appears; tapping disabled **Kaydet** does nothing and logs no NVS write | AC-10, FR-005, SC-003 |
| 5 | Tap **İptal** while invalid | Overlay closes; 0 NVS writes logged; stage list still shows `+25/+40/+120/+180 dk` | FR-007 |
| 6 | Reopen overlay, set `1 / 2 / 3 / 4` min, toggle **Sesli uyarı** off, tap **Kaydet** (time how long it takes) | Completed in < 30 s; overlay closes; serial log shows `NVS write` entries; stage list updates to `+1/+2/+3/+4 dk` within 1 s | AC-9, FR-006, SC-002 |
| 7 | Power-cycle (unplug/replug USB) 3 times | Each boot shows `+1/+2/+3/+4 dk` in stage list; reopening overlay shows `1 / 2 / 3 / 4` min and **Sesli uyarı** off; 0 NVS writes on boot | AC-9, FR-009, SC-004 |
| 8 | Set intervals to `1 / 5 / 10 / 15` min and tap **Kaydet**. Tap **Demledim, başlat** and wait until **FRESH** past `2:05` elapsed. Open overlay, lower **Tam dem** to `2`, tap **Kaydet** | Within 1 s the screen switches from **FRESH** to **PERFECT** (chip, title, colours, ring arcs, marker, countdown, list highlight) while elapsed continues uninterrupted past `2:05` (no reset!) | AC-11, FR-010, SC-005 |
| 9 | While still brewing, open overlay and raise **Taze** above current elapsed (e.g. `10 / 15 / 20 / 25`), tap **Kaydet** | Within 1 s screen switches back to **BREWING** without resetting elapsed time | FR-010 |
| 10 | Tap **Sıfırla**. Open overlay and tap **Varsayılan** | Overlay closes; 1 `NVS write` logged; stage list updates to `+25/+40/+120/+180 dk` within 1 s; reopening overlay confirms **Sesli uyarı** is still **off**; reboot confirms `25/40/120/180` persists | AC-12, FR-008 |
| 11 | Leave idle for 5 min, then start a brew and let it run for 5 min without touching settings | Serial monitor shows **0** `NVS write` log lines during the entire 10-minute window; no visible UI stalls > 100 ms | AC-29, FR-012, SC-006, SC-008 |

## 4. Record Results

Append `## Results (YYYY-MM-DD)` below after hardware verification, recording pass/fail and evidence (serial log excerpts, boot time, power-cycle count) for every row before merging into `main`.

## Results (2026-11-28)

Board on `COM7` (CH343 UART), ESP-IDF v5.4.5, target `esp32s3`.

| Check | Result | Evidence |
|---|---|---|
| §1 `brew_model` host tests (AC-26) | PASS | `ctest --test-dir build-host`: 1/1 passed (`0.01 s`) |
| §1 `idf.py build` zero app warnings (AC-27) | PASS | Zero warnings in `main/`, `components/settings/`, `components/ui/`, `components/brew_timer/`; `tea_timer.bin` `0xef9c0` B (84 % app partition free) |
| §1 Static Constitution audits | PASS | 0 `lv_*` calls outside `components/ui/`; 0 non-ASCII string literals outside `components/ui/ui_strings.c`; pure C11 includes in `components/brew_model/` |
| §2 Clean-flash boot (defaults, 0 writes, < 2 s) | PASS | Erased NVS `0x9000..0xF000`; log: `I (517) settings: no saved settings in NVS, using defaults (0 writes)`, `I (520) settings: loaded thresholds 1500/2400/7200/10800 s, sound on`, `I (1131) ui: first frame at 725 ms` (~1.13 s from power-on) |
| §3 Overlay UI, spinners, validation, persistence, live re-evaluation, Varsayılan, sound switch (AC-8, AC-9, AC-10, AC-11, AC-12, AC-29) | PASS | User verified on board after flashing |

Visual refinements applied during device verification:
- Widened **"Demledim, başlat"** button (`204×56`, **Sıfırla** `94×56`, centred at `x = 20..328`) and changed button radius from full pill (`LV_RADIUS_CIRCLE`) to `14 px` rounded rectangle so text has ~24 px margin on each side.
- Upgraded `tools/gen_images.mjs` dark-background keying (chroma-aware background & drop-shadow removal, white-matte colour decontamination, translucent glass rim/meniscus) and regenerated `components/ui/images/img_tea_*.c` while preserving all originals in `assets/images/` untouched.

