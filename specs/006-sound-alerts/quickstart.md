# Quickstart: Validate Sound and Visual Alerts (Slice 05)

## Prerequisites

- ESP-IDF 5.4.x activated (see `CLAUDE.md`); board connected on UART port (`COM7`, native USB unplugged).
- Host CMake + C compiler for `brew_model` host unit tests.
- Optional hardware for audible tests: 3.3 V passive buzzer module (e.g., KY-006 / 3-pin passive piezo) connected to HY2.0 3P "Sensor AD" header (`VCC→3V3`, `GND→GND`, `I/O→GPIO6`, see `docs/hardware/hardware.md §2a`). If using an active or active-low module, set `CONFIG_TEA_BUZZER_ACTIVE` / `CONFIG_TEA_BUZZER_ACTIVE_LOW` via `idf.py menuconfig` → `Board` → `Buzzer`.

## 1. Host Unit Tests, Build & Static Audits

```powershell
# 1. Host tests — includes new quiet-hours boundary tests (AC-26, SC-007)
cmake -S components/brew_model/test -B build-host
cmake --build build-host
ctest --test-dir build-host --output-on-failure

# 2. Firmware build — zero warnings in app components (AC-27)
idf.py build
```

Static checks before flashing:
- Zero warnings in `main/`, `components/board/`, `components/brew_model/`, `components/brew_timer/`, `components/settings/`, `components/ui/`.
- Zero `lv_*` calls in `components/board/buzzer.c`, `components/settings/`, or `on_settings_event()` in `ui_main.c` (Constitution III).
- Zero non-ASCII string literals outside `components/ui/ui_strings.c` (Constitution VI).
- Zero forbidden includes in `components/brew_model/` (Constitution II).
- `board_lcd.c`, `board_exio.c`, `lvgl_port.c` untouched (Constitution IV).

## 2. Flash & Clean Boot Check

```powershell
idf.py -p COM7 flash monitor
```

Verify on boot:
- **No beep** plays and **no toast** appears on boot (`AC-34`, `FR-32`).
- `settings` loads defaults/saved values with **0 NVS writes** on boot (`AC-29`).
- `ui: first frame at <N> ms` (total power-on to first frame < 2 s — `SC-006`).
- Header speaker icon matches saved sound preference (`LV_SYMBOL_VOLUME_MAX` when on, `LV_SYMBOL_MUTE` in muted colour when off).

## 3. Device Acceptance Checks (Set Intervals to `1 / 2 / 3 / 4` min via Settings Overlay)

| # | Action | Expected Outcome | Covers |
|---|---|---|---|
| 1 | **Without buzzer connected**: open settings overlay, tap **Test**, run a brew to FRESH (`60 s`), verify toast appears and dismisses on touch | Zero errors/warnings in serial log; UI stays responsive; `"Çay hazır!"` toast renders cleanly with 0 missing-glyph boxes (`Ç`, `ı`) | AC-35 (device), AC-8, FR-33 |
| 2 | **With buzzer connected**: open settings overlay, confirm **Test** button sits cleanly next to **"Sesli uyarı"** switch (`≥48×48`), tap **Test** | Plays 3 short beeps (`150/150 ms`) once; no toast; 0 NVS writes logged | FR-009, AC-35 (device) |
| 3 | Close overlay, tap **Demledim, başlat** | No click/beep on Start (`Q14`); no beep during BREWING | FR-004 |
| 4 | Wait for FRESH (`t = 60 s`) — **do not touch yet** | Within 1 s: 3 short beeps play and full-width `120 px` orange `"Çay hazır!"` toast covers middle of screen; 3 beeps repeat every `10 s ± 1 s` | AC-31, SC-002, SC-003 |
| 5 | After 2nd repeat, **touch directly over the Sıfırla button area** (or anywhere on screen) | Buzzer silences immediately on touch-down; toast disappears on release; **Sıfırla is NOT activated** (brew stays running in FRESH!) | AC-31, FR-002, SC-002 |
| 6 | Wait for PERFECT (`t = 120 s`), OVER_STEEPED (`180 s`), SPOILED (`240 s`) | PERFECT plays 2 short beeps once (no toast); OVER_STEEPED silent; SPOILED plays 1 long `800 ms` beep once (no toast) | AC-32, FR-004 |
| 7 | Reset (**Sıfırla**), start again, wait for FRESH (`60 s`), and **do NOT touch for 65 s** | Repeats every 10 s (6 bursts total), then both buzzer and `"Çay hazır!"` toast auto-stop at `60 s ± 2 s`, leaving screen in FRESH (note: with `1/2/3/4` min, PERFECT triggers at `120 s` right after `60 s` in FRESH; to test pure auto-hide without PERFECT coinciding, use `1 / 3 / 4 / 5` min!) | AC-31, FR-003, SC-003 |
| 8 | Start a brew, during a repeating FRESH burst (or mid-800 ms SPOILED beep), tap **Sıfırla** (after dismissing toast) | Sound silences immediately; returns to IDLE | FR-005 |
| 9 | Tap the **header speaker icon** (`≥56×56`) | Icon switches immediately to muted speaker (`muted` colour); 1 `NVS write sound: off` logged; opening overlay shows **"Sesli uyarı"** off; power-cycle 3× confirms muted persists | AC-33, FR-006, SC-004 |
| 10 | While muted, run a brew through FRESH → PERFECT → SPOILED | **0 buzzer sounds** on any transition, **but** `"Çay hazır!"` toast STILL appears on FRESH and dismisses on touch; tapping **Test** in overlay still plays 3 short beeps once | AC-33, FR-007, FR-009 |
| 11 | Re-enable sound via overlay **"Sesli uyarı"** switch + **Kaydet** | Header icon switches back to active speaker within 1 s | FR-006, SC-004 |
| 12 | Set intervals `5 / 6 / 7 / 8` min, start a brew, wait until `t = 2:10` (still BREWING), open overlay, set `1 / 2 / 3 / 4` + **Kaydet** (jumps BREWING → PERFECT, skipping FRESH) | **ONLY** PERFECT's 2 short beeps play; **NO** FRESH toast and **NO** 3-beep FRESH alert; lowering further to jump to SPOILED plays ONLY 1 long beep; raising `Taze` backward to BREWING plays no beep | AC-34, FR-008, SC-005 |
| 13 | Responsiveness (`AC-36`, `SC-006`): while FRESH repeats and during the 800 ms SPOILED tone, watch elapsed 1 Hz ticks and optionally enable `CONFIG_TEA_UI_PERF_LOG=y` | 0 visible stalls > 100 ms; refresh callback max ≪ 33 ms; 0 NVS writes during idle/brewing/alerts (`AC-29`) | AC-36, AC-29, SC-006 |

## 4. Record Results

Append `## Results (YYYY-MM-DD)` below after hardware verification (noting whether a physical buzzer was attached during testing) before committing and merging into `main`.

## Results (2026-11-28)

Board on `COM7` (CH343 UART), ESP-IDF v5.4.5, target `esp32s3`. **Physical buzzer hardware:** none attached during this test (the board has no built-in speaker/buzzer per schematic); audible tone verification deferred until a 3.3 V external buzzer is connected to `J6` (`Sensor AD`, GPIO6).

| Check | Result | Evidence |
|---|---|---|
| §1 `brew_model` host tests incl. TDD quiet hours (AC-26, SC-007) | PASS | `ctest --test-dir build-host`: 42 tests, 0 failures (RED → GREEN for `test_quiet.c`) |
| §1 `idf.py build` zero app warnings (AC-27) | PASS | Zero warnings across all app components; `tea_timer.bin` `0xf5860` B (84 % free) |
| §1 Static Constitution audits | PASS | 0 `lv_*` calls outside `components/ui/`; 0 non-ASCII string literals outside `ui_strings.c`; pure C11 `brew_model`; `board_lcd.c`/`board_exio.c`/`lvgl_port.c` untouched |
| §2 Clean boot (0 writes, no beep, < 2 s) | PASS | `I (521) settings: no saved settings in NVS, using defaults (0 writes)`, `I (524) settings: loaded thresholds 1500/2400/7200/10800 s, sound on, quiet off`, `I (999) buzzer: init passive buzzer on GPIO6 (LEDC ch0, active-high)`, `I (1135) ui: first frame at 726 ms` (~1.14 s total) |
| §3 Buzzer-absent operation, visual `"Çay hazır!"` toast, header mute toggle, overlay **Test** button (AC-35 device, AC-8, AC-29, AC-36) | PASS | Verified on board with no buzzer attached; 0 errors, responsive UI |
| §3 Audible buzzer tone checks (AC-31–AC-34, AC-35 audible) | DEFERRED | Owner confirmed no external buzzer module available yet; to be re-tested when a 3.3 V buzzer is wired to J6 GPIO6 |

