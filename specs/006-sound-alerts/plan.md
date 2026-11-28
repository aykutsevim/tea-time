# Implementation Plan: Sound and Visual Alerts (Slice 05)

**Branch**: `006-sound-alerts` | **Date**: 2026-11-28 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/006-sound-alerts/spec.md`; plan prompt from `docs/slices/05-sound-alerts.md`

## Summary

Add non-blocking buzzer alerts, the `"Çay hazır!"` visual toast, the header mute toggle, the settings-overlay **Test** button, transition suppression, and optional quiet-hours logic. A new standalone `components/board/buzzer.c/.h` driver drives an external 3.3 V piezo buzzer on GPIO6 via LEDC PWM (~2.7 kHz, 50 % duty) or plain GPIO (Kconfig options for active and active-low modules) using a non-blocking `esp_timer` one-shot chain safe to call from the LVGL task without touching legacy LCD/EXIO/touch files. Pure quiet-hours window evaluation (`brew_quiet_hours_active()`) lands in `components/brew_model` with TDD host unit tests (Constitution II), while `components/settings` gains read-only-on-boot NVS persistence for `quiet_from`/`quiet_to` (`SETTINGS_EVENT_QUIET_CHANGED`), and `components/brew_timer` adds the `brew_timer_take_resumed()` hook ready for slice 07. `components/ui/ui_alerts.c/.h` detects forward transitions using `brew_alert_state()`, suppresses boot/resume/backward/skipped-stage alerts (FR-32), displays the full-width 120 px `"Çay hazır!"` toast on `lv_layer_top()` backed by a full-screen click catcher (instant `buzzer_stop()` on press, dismiss on release with zero pass-through, 60 s auto-hide), and respects sound mute and synced quiet hours. `ui_main.c` wires the header speaker icon to toggle `settings_set_sound()` and keeps it synced via `SETTINGS_EVENT_SOUND_CHANGED` → `atomic_bool s_sound_dirty`; `ui_settings_overlay.c` reveals the **Test** button next to the sound switch. Decisions: [research.md](research.md); states/patterns: [data-model.md](data-model.md); APIs: [contracts/alerts-api.md](contracts/alerts-api.md).

## Technical Context

**Language/Version**: C11 (firmware, ESP-IDF 5.4.x; pure C11 host unit tests for `brew_model`)

**Primary Dependencies**: ESP-IDF (`driver` for LEDC/GPIO, `esp_timer`, `esp_event`, `nvs_flash`, `freertos`), LVGL 8.4.0 (registry, unmodified), `components/board`, `components/brew_model`, `components/brew_timer`, `components/settings`, `components/ui`

**Storage**: Existing ESP-IDF NVS namespace `"teatimer"` (default `nvs` partition): reuses `snd_en` (`u8`) from slice 04, activates `quiet_from` / `quiet_to` (`u16`, minutes after midnight; absent = disabled)

**Testing**: `brew_model` host unit tests expanded with TDD quiet-hours tests (`test_quiet.c`, AC-26, SC-007); `idf.py build` zero warnings at `-Wall -Wextra -Werror` (AC-27); on-device validation of AC-31–AC-36 (device part of AC-35), AC-8, and AC-29 with and without buzzer attached ([quickstart.md](quickstart.md))

**Target Platform**: Waveshare ESP32-S3-Touch-LCD-4.3 (ESP32-S3-WROOM-1-N16R8, 800×480 RGB565) + external 3.3 V passive/active buzzer module on HY2.0 3P Sensor AD header (GPIO6)

**Project Type**: Embedded firmware + host unit tests

**Performance Goals**: Non-blocking buzzer playback (0 UI stalls > 100 ms, refresh callback ≪ 33 ms — AC-36, NFR-1); toast & beep start ≤ 1 s after FRESH entry; touch-to-silence ≤ 250 ms; boot to first frame < 2 s (NFR-2)

**Constraints**: Zero `lv_*` calls from `buzzer` or `esp_event` callbacks (Constitution III); `board_lcd.c`/`board_exio.c`/`lvgl_port.c` untouched (Constitution IV); zero NVS writes on boot, alert transitions, or Test taps (Constitution V, NFR-3); all Turkish strings in `ui_strings.c` using verified glyphs (no emoji font, Constitution VI)

**Scale/Scope**: ~200 lines in `components/board/buzzer.c`, ~210 lines in `components/ui/ui_alerts.c`, ~60 lines added to `components/settings/`, ~35 lines added to `components/brew_model` (+ ~60 lines host tests), ~35 lines in `components/ui/ui_main.c`, ~25 lines in `components/ui/ui_settings_overlay.c`

## Constitution Check

*GATE: Must pass before Phase 0 research. Re-check after Phase 1 design.*

| Principle | Gate | Pre | Post |
|---|---|---|---|
| I. Spec-traceable | Traces to FR-2, FR-29–FR-34, NFR-1–NFR-3, AC-8, AC-29, AC-31–AC-36, Q8, Q14, Q15, D3 | PASS | PASS — [quickstart.md](quickstart.md) maps every device AC |
| II. Pure, tested core | Transition rule reuses `brew_alert_state()`; quiet-hours rule `brew_quiet_hours_active()` added to `brew_model` with TDD host tests first (red → green) | PASS | PASS — [contracts/alerts-api.md](contracts/alerts-api.md) §1 |
| III. UI thread safety | `buzzer` uses `esp_timer` (no LVGL); `SETTINGS_EVENT` sets `atomic_bool` flags only; toast & header icon touched only on LVGL task | PASS | PASS — R1, R3, R4 in [research.md](research.md) |
| IV. Unmodified deps & board | LVGL & GT911 untouched; `board_lcd.c`, `board_exio.c`, `lvgl_port.c` untouched; `buzzer.c` added as standalone file in `components/board/` | PASS | PASS — R1 in [research.md](research.md) |
| V. Resource discipline | Quiet hours loaded `NVS_READONLY` (0 boot writes); NVS written only on user mute toggle / overlay save, logged; toast deleted on dismiss | PASS | PASS — R5 in [research.md](research.md) |
| VI. Code quality | `-Wall -Wextra -Werror` on all app components; one `static const char *TAG` per logging `.c` (none in `brew_model`/tests); strings in `ui_strings.c`; plain-text `"Çay hazır!"` verified in `font_dmsans_31b` | PASS | PASS — R6 in [research.md](research.md) |
| VII. Simplicity | No web endpoints (slice 08), no SNTP (slice 07), no push notifications (Q15), no Başlat click (Q14) | PASS | PASS |

No violations → Complexity Tracking empty.

## Project Structure

### Documentation (this feature)

```text
specs/006-sound-alerts/
├── spec.md                       # Feature specification (/speckit-specify)
├── plan.md                       # This file (/speckit-plan)
├── research.md                   # Phase 0 decisions (R1–R7)
├── data-model.md                 # Phase 1 patterns, quiet-hours schema, toast geometry, state machine
├── quickstart.md                 # Phase 1 host tests, build gates, and device validation (AC-31..AC-36)
├── contracts/
│   └── alerts-api.md             # buzzer, brew_model quiet hours, settings quiet hours, brew_timer resume hook, ui_alerts & strings
├── checklists/
│   └── requirements.md           # Spec quality checklist
└── tasks.md                      # Phase 2 output (/speckit-tasks — not created here)
```

### Source Code (repository root)

```text
main/
└── main.c                        # Call buzzer_init() after board_init()
components/
├── board/
│   ├── CMakeLists.txt            # SRCS += "buzzer.c"
│   ├── Kconfig                   # Add menu "Buzzer": TEA_BUZZER_GPIO (6), TEA_BUZZER_ACTIVE, TEA_BUZZER_ACTIVE_LOW
│   ├── include/
│   │   └── buzzer.h              # NEW: buzzer_note_t, buzzer_init(), buzzer_play(), buzzer_stop()
│   └── buzzer.c                  # NEW: LEDC / GPIO driver + non-blocking esp_timer one-shot chain
├── brew_model/
│   ├── include/brew_model.h      # Add brew_quiet_hours_active()
│   ├── brew_model.c              # Implement brew_quiet_hours_active() (pure C11)
│   └── test/
│       ├── CMakeLists.txt        # Add test_quiet.c
│       ├── test_main.c           # Register quiet_register()
│       └── test_quiet.c          # NEW (TDD first): quiet-hours boundary tests (SC-007)
├── brew_timer/
│   ├── include/brew_timer.h      # Add brew_timer_take_resumed() (hook for slice 07 FR-32)
│   └── brew_timer.c              # Implement resumed flag (default false)
├── settings/
│   ├── include/settings.h        # Add settings_quiet_hours_t, SETTINGS_EVENT_QUIET_CHANGED, get/set quiet hours
│   └── settings.c                # Load quiet_from/quiet_to read-only; persist/erase + log + event on set
└── ui/
    ├── CMakeLists.txt            # SRCS += "ui_alerts.c"
    ├── ui_alerts.h               # NEW (private): ui_alerts_on_state(), ui_alerts_stop(), ui_alerts_on_sound_changed(), ui_alerts_play_test()
    ├── ui_alerts.c               # NEW: pattern tables, transition/suppression/quiet-hours gate, "Çay hazır!" toast on lv_layer_top()
    ├── ui_main.c                 # Wire header speaker mute toggle, split s_thresholds_dirty / s_sound_dirty, call ui_alerts_on_state() & ui_alerts_stop()
    ├── ui_settings_overlay.c     # Add 80x48 "Test" button next to "Sesli uyarı" switch calling ui_alerts_play_test()
    ├── ui_strings.c / .h         # Add UI_STR_TOAST_READY ("Çay hazır!") and UI_STR_SETTINGS_BTN_TEST ("Test")
    └── ui_theme.c / .h           # Add toast banner & click-catcher styles
```

**Structure Decision**: `buzzer.c/.h` lives in `components/board/` per `docs/design/technical-spec.md §4.4a` without touching existing LCD/EXIO/touch files. Pure quiet-hours evaluation lives in `components/brew_model/` so it is host-tested under Constitution II. `ui_alerts.c/.h` stays private to `components/ui/` (slices 08's `POST /api/buzzer/test` will call `buzzer_play()` directly or a small shared pattern helper in `board`/`ui`).

## Implementation Phases (for `/speckit-tasks`)

1. **Pure quiet-hours logic (TDD)** (`components/brew_model`): Write `test_quiet.c` first (confirm red), implement `brew_quiet_hours_active()`, confirm host tests green (AC-26, SC-007).
2. **Buzzer driver & hooks** (`components/board/buzzer.*`, `components/settings/`, `components/brew_timer/`, `main/main.c`): Implement non-blocking LEDC/GPIO `buzzer` driver + Kconfig + `main.c` init; add `quiet_from`/`quiet_to` persistence to `settings`; add `brew_timer_take_resumed()` hook.
3. **Alert engine & `"Çay hazır!"` toast** (`components/ui/ui_alerts.*`, `ui_strings.*`, `ui_theme.*`): Implement FRESH/PERFECT/SPOILED patterns, transition & suppression logic, quiet-hours check, and full-width 120 px toast with press-to-silence / release-to-dismiss click catcher and 60 s auto-hide.
4. **Main screen & overlay wiring** (`components/ui/ui_main.c`, `ui_settings_overlay.c`): Wire header speaker icon mute toggle + `SETTINGS_EVENT_SOUND_CHANGED` sync, call `ui_alerts_on_state()` / `ui_alerts_stop()`, reveal **Test** button in settings overlay.
5. **Build, host tests & device validation**: Zero-warning `idf.py build`, host tests green, Constitution audits, and on-device AC-31–AC-36 checks (with and without buzzer) recorded in [quickstart.md](quickstart.md).

## Complexity Tracking

None.
