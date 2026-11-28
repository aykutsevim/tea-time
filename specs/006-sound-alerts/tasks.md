---
description: "Task list for sound and visual alerts (Slice 05)"
---

# Tasks: Sound and Visual Alerts (Slice 05)

**Input**: Design documents from `specs/006-sound-alerts/`

**Prerequisites**: [plan.md](plan.md), [spec.md](spec.md), [research.md](research.md), [data-model.md](data-model.md), [contracts/alerts-api.md](contracts/alerts-api.md), [quickstart.md](quickstart.md)

**Tests**: Pure quiet-hours logic (`brew_quiet_hours_active()` in `components/brew_model`) follows mandatory Constitution II TDD (write host unit tests in `test_quiet.c` first → red → implement → green, AC-26, SC-007). Hardware alert behaviour is verified by zero-warning `idf.py build` (AC-27), static Constitution audits, and on-device checks in [quickstart.md](quickstart.md) (AC-31–AC-36 device parts, AC-8, AC-29). Tasks marked **(device)** require the Waveshare ESP32-S3-Touch-LCD-4.3 board (with and without an external 3.3 V buzzer on GPIO6).

**Organization**: Tasks are organized by user story in spec priority order: US1–US2 (P1), US3–US5 (P2), US6 (P3).

**Ground rules for every task**:
- Activate ESP-IDF 5.4.x before building/flashing (`CLAUDE.md` Commands); flash over `COM7` (UART) with native USB unplugged.
- Do NOT edit `components/board/board_lcd.c`, `board_exio.c`, or `lvgl_port.c` (Constitution IV).
- Every `lv_*` call runs strictly on the LVGL task or under `board_lvgl_lock()` (Constitution III). `buzzer.c` and `SETTINGS_EVENT` handlers never touch LVGL.
- NVS writes happen ONLY on explicit user actions (header mute tap, overlay Save, quiet-hours set), never on boot, alert transitions, or Test taps, and every write logs `NVS write ...` (Constitution V, NFR-3, AC-29).
- All Turkish user-visible strings live solely in `components/ui/ui_strings.c`, using only verified glyphs in the committed fonts (plain text `"Çay hazır!"`, no emoji font — Constitution VI).
- `-Wall -Wextra -Werror` on all app components; one `static const char *TAG` per logging `.c` file (none in `brew_model` or host tests).

## Format: `[ID] [P?] [Story] Description`

- **[P]**: Can run in parallel (different files, no dependencies on incomplete tasks)
- **[Story]**: User story from `spec.md` (`US1`–`US6`)

---

## Phase 1: Setup (Buzzer Config, Build Wiring & Headers)

**Purpose**: Configure buzzer Kconfig options, wire build files, and define public/private headers.

- [X] T001 [P] Add `menu "Buzzer"` (`CONFIG_TEA_BUZZER_GPIO` default `6` range `-1 48`, `CONFIG_TEA_BUZZER_ACTIVE` default `n`, `CONFIG_TEA_BUZZER_ACTIVE_LOW` default `n`) to `components/board/Kconfig`, add `"buzzer.c"` to `SRCS` in `components/board/CMakeLists.txt`, and create `components/board/include/buzzer.h` per [contracts/alerts-api.md](contracts/alerts-api.md) §2 (`BUZZER_MAX_NOTES`, `buzzer_note_t`, `buzzer_init`, `buzzer_play`, `buzzer_stop`)
- [X] T002 [P] Add `"ui_alerts.c"` to `SRCS` in `components/ui/CMakeLists.txt` and create private header `components/ui/ui_alerts.h` per [contracts/alerts-api.md](contracts/alerts-api.md) §5 (`ui_alerts_on_state`, `ui_alerts_stop`, `ui_alerts_on_sound_changed`, `ui_alerts_play_test`)

---

## Phase 2: Foundational (Non-Blocking Buzzer Driver, Strings & Toast Styles)

**Purpose**: Implement the non-blocking LEDC/GPIO buzzer driver, startup initialization, alert Turkish strings, and toast styles.

**⚠️ CRITICAL**: No user story work can begin until this phase is complete.

- [X] T003 Implement `components/board/buzzer.c` per [contracts/alerts-api.md](contracts/alerts-api.md) §2 and [research.md](research.md) R1: `TAG "buzzer"`, statically allocated FreeRTOS mutex (`StaticSemaphore_t`), single `esp_timer` one-shot chain stepping `on_ms` → `off_ms` → next note → next repeat (guarding stale wakeups under mutex via `if (!s_active || esp_timer_is_active(s_timer)) return;`), LEDC low-speed timer 0 / channel 0 / 8-bit duty `128` (50 %) with `.flags.output_invert` and `ledc_stop()` on idle in passive mode (treating `on_ms == 0` or passive `freq_hz == 0` as silent without calling `ledc_set_freq`), plain GPIO output in `CONFIG_TEA_BUZZER_ACTIVE` mode, safe no-op when `CONFIG_TEA_BUZZER_GPIO < 0`, clean preemption on `buzzer_play()`, instant silence on `buzzer_stop()`, zero LVGL calls
- [X] T004 Update `main/main.c` to `#include "buzzer.h"` and call `ESP_ERROR_CHECK(buzzer_init());` after `board_init()` and before `ui_main_create()` per [contracts/alerts-api.md](contracts/alerts-api.md) §7
- [X] T005 [P] Add `UI_STR_TOAST_READY` (`"Çay hazır!"`, plain text without emoji) and `UI_STR_SETTINGS_BTN_TEST` (`"Test"`) to `components/ui/ui_strings.h` and `components/ui/ui_strings.c` per [contracts/alerts-api.md](contracts/alerts-api.md) §6 and [research.md](research.md) R6
- [X] T006 [P] Add toast click-catcher (`ui_style_toast_catcher`: transparent, no border/pad) and banner (`ui_style_toast_banner`: bg `#F07F3C`, radius `0`, no border/shadow) styles to `components/ui/ui_theme.h` and `components/ui/ui_theme.c` per [data-model.md](data-model.md) §4

**Checkpoint**: Foundation ready — non-blocking buzzer driver works on boot with zero errors (with or without buzzer wired), and alert strings/styles exist.

---

## Phase 3: User Story 1 — Repeating "Tea is ready" alert and toast on entering FRESH (Priority: P1) 🎯 MVP

**Goal**: Entering FRESH plays 3 short beeps (150/150 ms) repeated every 10 s for up to 60 s and displays the full-width 120 px `"Çay hazır!"` toast; one touch anywhere silences on press and dismisses on release with zero pass-through; auto-stops at 60 s (`FR-001`, `FR-002`, `FR-003`, `FR-012`, `AC-31`).

**Independent Test**: [quickstart.md](quickstart.md) §3 rows 4, 5, 7.

- [X] T007 [US1] Create `components/ui/ui_alerts.c` implementing `PAT_FRESH_REPEAT` (`{2700, 150, 150}`, `{2700, 150, 150}`, `{2700, 150, 9250}`, `repeat = 6` for 10 s cadence / 60 s cap), the `"Çay hazır!"` toast (`800×120` orange banner, `font_dmsans_31b`, `UI_COLOR_BG`) inside an `800×480` transparent clickable catcher on `lv_layer_top()` calling `buzzer_stop()` on `LV_EVENT_PRESSED` and deleting catcher + 60,000 ms one-shot `lv_timer` on `LV_EVENT_RELEASED`/`LV_EVENT_PRESS_LOST`, and auto-dismiss after 60 s (`FR-001`, `FR-002`, `FR-003`, `research.md` R3)
- [X] T008 [US1] In `components/ui/ui_main.c`, `#include "ui_alerts.h"` and call `ui_alerts_on_state(state)` inside `ui_refresh()` (guarded with `#if CONFIG_TEA_UI_FORCE_STATE == 0`) so entering `BREW_FRESH` triggers the repeating alert and toast within ≤250 ms

**Checkpoint**: User Story 1 functional — MVP FRESH alert + touch-consuming `"Çay hazır!"` toast + 60 s auto-hide.

---

## Phase 4: User Story 2 — One-shot alerts on PERFECT and SPOILED, and silence on Sıfırla (Priority: P1)

**Goal**: Entering PERFECT plays 2 short beeps once; entering SPOILED plays 1 long 800 ms beep once; BREWING, OVER_STEEPED, and Başlat stay silent; Sıfırla silences any active sound and dismisses any toast immediately (`FR-004`, `FR-005`, `AC-32`, `Q14`).

**Independent Test**: [quickstart.md](quickstart.md) §3 rows 3, 6, 8.

- [X] T009 [US2] In `components/ui/ui_alerts.c`, add `PAT_PERFECT` (2× `2700 Hz`, `150/150 ms`, `repeat = 1`), `PAT_SPOILED` (1× `2700 Hz`, `800 ms`, `repeat = 1`), silent handling for `BREW_BREWING`/`BREW_OVER`/`BREW_IDLE`, and `ui_alerts_stop()` calling `buzzer_stop()` and deleting any active toast + 60 s `lv_timer` (`FR-004`, `FR-005`)
- [X] T010 [US2] In `components/ui/ui_main.c`, call `ui_alerts_stop()` inside `reset_cb()` alongside `brew_timer_reset()` so **Sıfırla** immediately stops any active beep or toast (`FR-005`)

**Checkpoint**: All P1 user stories (US1–US2) complete — full stage sound patterns, toast, and reset silence.

---

## Phase 5: User Story 3 — Mute sound from the header icon or settings overlay (Priority: P2)

**Goal**: Header speaker icon toggles persisted sound setting and updates icon immediately (`LV_SYMBOL_VOLUME_MAX` vs `LV_SYMBOL_MUTE` in `muted`); stays synchronized with settings overlay switch via `SETTINGS_EVENT_SOUND_CHANGED`; muted suppresses all stage sounds while keeping the `"Çay hazır!"` toast and immediately silencing any repeating FRESH beep (`FR-006`, `FR-007`, `FR-014`, `AC-33`).

**Independent Test**: [quickstart.md](quickstart.md) §3 rows 9–11.

- [X] T011 [US3] In `components/ui/ui_alerts.c`, gate buzzer playback in `sound_allowed()` on `settings_get_sound()` while always displaying the `"Çay hazır!"` toast on `BREW_FRESH`, and implement `ui_alerts_on_sound_changed(bool enabled)` calling `buzzer_stop()` immediately when `enabled == false` without hiding an active toast (`FR-007`)
- [X] T012 [US3] In `components/ui/ui_main.c`, store file-static `s_sound_icon_lbl` on the 56×56 header speaker button, add `apply_sound_icon(bool enabled)` with a `static int s_sound_shown = -1;` change cache (Constitution III: touch widgets only when value changes) switching between `LV_SYMBOL_VOLUME_MAX` (`UI_COLOR_TEXT_SECONDARY`) and `LV_SYMBOL_MUTE` (`UI_COLOR_MUTED`), attach `sound_cb` (`LV_EVENT_CLICKED`, `#if CONFIG_TEA_UI_FORCE_STATE == 0`) calling `settings_set_sound(!settings_get_sound())`, initialize the icon from `settings_get_sound()` in `ui_main_create()`, split `s_settings_dirty` into `s_thresholds_dirty` (`SETTINGS_EVENT_THRESHOLDS_CHANGED`) and `s_sound_dirty` (`SETTINGS_EVENT_SOUND_CHANGED`) in `on_settings_event()`, and drain `s_sound_dirty` in `refresh_timer_cb()` to call `apply_sound_icon()` and `ui_alerts_on_sound_changed()` (`FR-006`, `FR-014`, `research.md` R4)

**Checkpoint**: User Story 3 functional — header mute icon and overlay switch persist and stay synchronized across reboots.

---

## Phase 6: User Story 4 — Suppress unintended alerts on boot, resume, and skipped states (Priority: P2)

**Goal**: Zero sound or toast on boot, brew resume, or backward threshold moves; multi-stage forward threshold jumps play ONLY the final entered state's alert; leaving FRESH clears any active FRESH toast/repeat (`FR-008`, `AC-34`).

**Independent Test**: [quickstart.md](quickstart.md) §2 and §3 row 12.

- [X] T013 [P] [US4] Add `brew_timer_take_resumed(void)` to `components/brew_timer/include/brew_timer.h` and `components/brew_timer/brew_timer.c` (critical-section `s_resumed` flag defaulting to `false`, ready for slice 07 brew-resume wiring per [contracts/alerts-api.md](contracts/alerts-api.md) §4)
- [X] T014 [US4] In `components/ui/ui_alerts.c`, finalize suppression in `ui_alerts_on_state()`: suppress first call (`s_initialized == false` on boot), suppress when `brew_timer_take_resumed()` returns `true` (slice 07 resume), dismiss any active FRESH toast and stop repeating buzzer whenever leaving `BREW_FRESH` (`prev == BREW_FRESH && state != BREW_FRESH`), and dispatch strictly via `brew_alert_state(prev, state)` from `brew_model` so backward changes stay silent and skipped-stage jumps trigger only the final state (`FR-008`, `AC-34`)

**Checkpoint**: User Story 4 functional — AC-34 suppression verified for boot, resume hook, backward moves, and skipped states.

---

## Phase 7: User Story 5 — Work cleanly without a buzzer and provide an overlay Test button (Priority: P2)

**Goal**: Buzzer-unplugged operation produces zero errors; settings overlay reveals an `80×48` **Test** button next to `"Sesli uyarı"` that plays the 3-short-beep FRESH pattern once (no toast, ignores mute/quiet hours, zero NVS writes) (`FR-009`, `FR-010`, `AC-35` device part).

**Independent Test**: [quickstart.md](quickstart.md) §3 rows 1–2, 10.

- [X] T015 [P] [US5] In `components/ui/ui_alerts.c`, implement `ui_alerts_play_test()` playing `PAT_TEST` (`{2700, 150, 150}`, `{2700, 150, 150}`, `{2700, 150, 0}`, `repeat = 1`) once with no toast, bypassing mute and quiet-hours checks, and performing zero NVS writes (`FR-009`, `FR-010`)
- [X] T016 [US5] In `components/ui/ui_settings_overlay.c`, `#include "ui_alerts.h"` and update the `48 px` `"Sesli uyarı"` row (`pad_column = 18`) to add the `80×48` **Test** button (`ui_style_btn_outline`, `UI_STR_SETTINGS_BTN_TEST`, `font_dmsans_17sb`) to the right of the `lv_switch` calling `ui_alerts_play_test()` (`FR-009`, `data-model.md §4`, `research.md` R7)

**Checkpoint**: User Story 5 functional — overlay Test button works and absent hardware is handled silently.

---

## Phase 8: User Story 6 — Optional quiet hours for visual-only alerts (Priority: P3)

**Goal**: Optional persisted quiet hours (`quiet_from`/`quiet_to`, default off) evaluated via pure host-tested `brew_quiet_hours_active()` whenever `time(NULL) > 1700000000`, making alerts visual-only inside the window (including overnight wrap-around) while remaining inactive until SNTP sync lands in slice 07 (`FR-011`, `SC-007`).

**Independent Test**: Host unit tests (`ctest --test-dir build-host --output-on-failure`) pass all quiet-hours boundary cases; clean boot logs 0 NVS writes with quiet hours off.

### TDD Tests for User Story 6 (Constitution II — write FIRST, confirm FAIL before T018) ⚠️

- [X] T017 [US6] Declare `bool brew_quiet_hours_active(bool enabled, uint16_t from_min, uint16_t to_min, uint16_t now_min);` in `components/brew_model/include/brew_model.h`, create `components/brew_model/test/test_quiet.c` testing disabled, daytime window (`from-1`, `from`, `to-1`, `to`), overnight wrap-around (`23:00–07:00`: `22:59`, `23:00`, `00:00`, `06:59`, `07:00`), equal `from == to`, and out-of-range (`>= 1440`), register `quiet_register()` in `components/brew_model/test/test_main.c` and `components/brew_model/test/CMakeLists.txt`, and confirm host test build fails (RED) before implementation (`SC-007`)

### Implementation for User Story 6

- [X] T018 [US6] Implement pure C11 `brew_quiet_hours_active()` in `components/brew_model/brew_model.c` and re-run `cmake -S components/brew_model/test -B build-host; cmake --build build-host; ctest --test-dir build-host --output-on-failure` to confirm GREEN (`AC-26`, `SC-007`)
- [X] T019 [P] [US6] Extend `components/settings/include/settings.h` and `components/settings/settings.c` per [contracts/alerts-api.md](contracts/alerts-api.md) §3 and [data-model.md](data-model.md) §2: add `SETTINGS_EVENT_QUIET_CHANGED`, `settings_quiet_hours_t`, read-only NVS loading of `quiet_from`/`quiet_to` (`u16`, absent = off, 0 boot writes), `settings_get_quiet_hours()`, and validated atomic `settings_set_quiet_hours()` (write or erase + single `nvs_commit()` + `ESP_LOGI` write log + event posted outside mutex)
- [X] T020 [US6] In `components/ui/ui_alerts.c`, extend `sound_allowed()` to check `time(NULL) > 1700000000`, read `settings_get_quiet_hours(&q)`, convert `localtime_r()` to `now_min`, and return `false` when `brew_quiet_hours_active(q.enabled, q.from_min, q.to_min, now_min)` is true (while keeping the `"Çay hazır!"` visual toast active — `FR-011`)

**Checkpoint**: All 6 user stories implemented — host tests green and quiet-hours logic ready for slice 07 SNTP activation.

---

## Phase 9: Polish, Build Gates & Device Validation

**Purpose**: Documentation, static Constitution audits, zero-warning build, host tests, and on-device verification of AC-31–AC-36 (device parts), AC-8, and AC-29.

- [X] T021 [P] Update `components/board/README.md`, `components/settings/README.md`, and `components/ui/README.md` to document `buzzer.c/.h` (Kconfig options & GPIO6 wiring ref), `quiet_from`/`quiet_to` settings API, and `ui_alerts.c/.h` / header mute toggle / overlay **Test** button
- [X] T022 Run build, host tests, and static Constitution audits ([quickstart.md](quickstart.md) §1): host tests green (`ctest --test-dir build-host --output-on-failure`, AC-26); `idf.py build` zero warnings in all app components (AC-27); verify zero `lv_*` calls in `components/board/buzzer.c`, `components/settings/`, or `on_settings_event()` (Constitution III); verify zero non-ASCII string literals outside `components/ui/ui_strings.c` (Constitution VI); verify zero forbidden includes in `components/brew_model/` (Constitution II); verify `board_lcd.c`, `board_exio.c`, `lvgl_port.c` untouched (Constitution IV)
- [X] T023 **(device)** Flash `COM7` and execute [quickstart.md](quickstart.md) §2–§3 (AC-31–AC-36 device parts, AC-8, AC-29): clean boot (no beep, 0 NVS writes, < 2 s first frame), buzzer-unplugged verification (0 errors, `"Çay hazır!"` toast & glyphs clean), buzzer-connected **Test** + FRESH 3×150/150 every 10 s + touch-anywhere dismiss with 0 pass-through + 60 s auto-hide + PERFECT 2× short + SPOILED 1×800 ms + **Sıfırla** instant stop + header mute toggle & 3× power-cycle persistence + skipped-stage forward jump (`BREWING`→`PERFECT` plays only PERFECT) + non-blocking UI responsiveness check (`AC-36`)
- [X] T024 Append `## Results (YYYY-MM-DD)` to `specs/006-sound-alerts/quickstart.md` with pass/fail and evidence (explicitly noting whether a physical buzzer module was attached); ask the user before committing, merging `006-sound-alerts` into `main`, and pushing

---

## Dependencies & Execution Order

### Phase Dependencies

- **Phase 1 (Setup, T001–T002)**: No dependencies — both run in parallel.
- **Phase 2 (Foundational, T003–T006)**: Depends on Phase 1 — BLOCKS all user stories. `T005` and `T006` run in parallel with `T003` → `T004`.
- **Phases 3–8 (User Stories, T007–T020)**: Depend on Phase 2.
  - `T007 → T009 → T011 → T014 → T015 → T020` edit `components/ui/ui_alerts.c` sequentially.
  - `T008 → T010 → T012` edit `components/ui/ui_main.c` sequentially.
  - `T013` (`brew_timer`), `T016` (`ui_settings_overlay.c`), `T017 → T018` (`brew_model` TDD), and `T019` (`settings`) touch independent components and can run in parallel!
- **Phase 9 (Polish & Validation, T021–T024)**: Depends on Phases 3–8.

```text
Phase 1 (T001–T002)
   └─► Phase 2 (T003–T006)
          ├─► ui_alerts track: T007 ─► T009 ─► T011 ─► T014 ─► T015 ─► T020
          ├─► ui_main track:   T008 ─► T010 ─► T012
          ├─► overlay track:   T016
          ├─► brew_timer:      T013
          ├─► brew_model TDD:  T017 (RED) ─► T018 (GREEN)
          └─► settings quiet:  T019
                                                     └─► Phase 9 (T021–T024)
```

### Parallel Opportunities

```text
# Phase 1 — run in parallel:
T001: components/board/Kconfig + CMakeLists.txt + include/buzzer.h
T002: components/ui/CMakeLists.txt + ui_alerts.h

# Phase 2 — run in parallel:
T003 → T004: components/board/buzzer.c → main/main.c
T005: components/ui/ui_strings.h/.c
T006: components/ui/ui_theme.h/.c

# Independent tracks after Phase 2:
T013: components/brew_timer/
T016: components/ui/ui_settings_overlay.c
T017 → T018: components/brew_model/ (TDD red → green)
T019: components/settings/
```

---

## Implementation Strategy

- **MVP (Phases 1–4, T001–T010)**: Non-blocking buzzer driver + FRESH repeating alert & `"Çay hazır!"` toast + PERFECT/SPOILED one-shot alerts + **Sıfırla** instant silence.
- **Complete Slice 05 (+ Phases 5–9, T011–T024)**: Header mute toggle synced with overlay switch, boot/resume/skipped-stage suppression, overlay **Test** button, TDD quiet-hours logic & NVS persistence, docs, build/test/static gates, and device check.
- **Verification cadence**: Run host tests at `T017` (RED), `T018` (GREEN), and `T022`; run `idf.py build` in `T022` before flashing `COM7` in `T023`.
