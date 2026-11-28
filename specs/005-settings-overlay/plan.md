# Implementation Plan: Settings Persistence and On-Device Overlay (Slice 04)

**Branch**: `005-settings-overlay` | **Date**: 2026-11-28 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/005-settings-overlay/spec.md`; plan prompt from `docs/slices/04-settings-overlay.md`

## Summary

Add persistent NVS settings (`components/settings/`) and an on-device modal interval editor (`components/ui/ui_settings_overlay.c`) opened from the header gear icon. `settings` stores the four cumulative brew thresholds and the sound-alert on/off flag in NVS namespace `teatimer` (schema per `docs/design/technical-spec.md §4.3`), protects in-memory reads/writes with a FreeRTOS mutex, validates thresholds with `brew_model`, logs every NVS write (AC-29), and never writes on boot or during normal operation (NFR-3). Changes emit `SETTINGS_EVENT` (`SETTINGS_EVENT_THRESHOLDS_CHANGED`, `SETTINGS_EVENT_SOUND_CHANGED`); `ui_main.c` handles them by setting an `atomic_bool` dirty flag drained by the existing 250 ms `lv_timer` (Constitution III), which refreshes the stage list and re-evaluates any running brew against the new thresholds without touching `brew_timer`'s start time (FR-7, AC-11). The overlay uses a `520×360` Design B card on `lv_layer_top()` with `≥48×48` touch targets, ±1/±5 min long-press repeat, live validation disabling **Kaydet** with a Turkish error line, **Varsayılan** default restore, **İptal** discard, and a persisted **Sesli uyarı** switch (Test button hidden until slice 05). Decisions: [research.md](research.md); schemas and state: [data-model.md](data-model.md); APIs: [contracts/settings-api.md](contracts/settings-api.md).

## Technical Context

**Language/Version**: C11 (firmware, ESP-IDF 5.4.x)

**Primary Dependencies**: ESP-IDF (`nvs_flash`, `esp_event`, `esp_timer`, `freertos`), LVGL 8.4.0 (registry, unmodified), `components/board` (slice 01), `components/brew_model` (slice 02), `components/brew_timer` and `components/ui` (slice 03)

**Storage**: ESP-IDF NVS default partition (`nvs`, 24 KB in `partitions.csv`), namespace `"teatimer"` (`cfg_ver`, `t_fresh`, `t_perfect`, `t_over`, `t_spoiled`, `snd_en`; `quiet_from`/`quiet_to`/`tz`/`brew_start` reserved for slices 05/07)

**Testing**: `brew_model` host tests remain green (unchanged); `idf.py build` passes with zero warnings at `-Wall -Wextra -Werror`; on-device validation of AC-9, AC-10 (device), AC-11, AC-12 (device), AC-29, and AC-8 ([quickstart.md](quickstart.md))

**Target Platform**: Waveshare ESP32-S3-Touch-LCD-4.3 (ESP32-S3-WROOM-1-N16R8, 800×480 RGB565 capacitive touch)

**Project Type**: Embedded firmware (ESP-IDF component architecture)

**Performance Goals**: Boot to first frame < 2 s (NFR-2); threshold change visible on main screen ≤ 1 s (achieved ≤ 250 ms via `lv_timer`); no UI stall > 100 ms (NFR-1); LVGL refresh callback ≪ 33 ms

**Constraints**: Every `lv_*` call inside LVGL task or under `board_lvgl_lock()` (Constitution III); `SETTINGS_EVENT` handler sets an atomic flag only; NVS writes only on **Kaydet**/**Varsayılan** and logged (Constitution V, NFR-3); all Turkish strings in `components/ui/ui_strings.c` using only glyphs already in the committed fonts (Constitution VI); zero changes to `components/brew_model`, `components/board`, or LVGL

**Scale/Scope**: ~220 lines in `components/settings/`, ~320 lines in `components/ui/ui_settings_overlay.c`, ~45 lines changed in `components/ui/ui_main.c`, ~25 lines added to `components/ui/ui_strings.c/.h`, ~5 lines in `main/main.c`

## Constitution Check

*GATE: Must pass before Phase 0 research. Re-check after Phase 1 design.*

| Principle | Gate | Pre | Post |
|---|---|---|---|
| I. Spec-traceable | Traces to FR-2, FR-4–FR-8, FR-31, NFR-1–NFR-3, AC-8–AC-12, AC-29, Q7, Q8, D3–D5, D8; device quickstart maps every AC | PASS | PASS — [quickstart.md](quickstart.md) covers all device ACs |
| II. Pure, tested core | Threshold validation (`brew_thresholds_check`/`brew_thresholds_valid`) and state re-evaluation (`brew_state_for`) live solely in `brew_model`; no second rule set | PASS | PASS — [contracts/settings-api.md](contracts/settings-api.md) mandates `brew_model` reuse |
| III. UI thread safety | `SETTINGS_EVENT` handler only sets `atomic_bool`; 250 ms `lv_timer` drains flag on LVGL task; `settings` getters/setters mutex-guarded, events posted outside lock | PASS | PASS — R3, R4 in [research.md](research.md) |
| IV. Unmodified deps | LVGL 8.4.0 and GT911 untouched; `components/board` untouched; no new external dependencies | PASS | PASS — only standard ESP-IDF components (`nvs_flash`, `esp_event`) |
| V. Resource discipline | `settings_load()` opens `NVS_READONLY` (0 writes on boot/idle/brewing); writes only on Kaydet/Varsayılan, each logged; overlay deleted on close | PASS | PASS — R1, R2 in [research.md](research.md) |
| VI. Code quality | C11 `-Wall -Wextra -Werror` on `settings`, `ui`, `main`; `PRIu32`/`PRId64`; one `static const char *TAG` per logging `.c`; file-static widget handles; strings in `ui_strings.c`; glyphs verified against committed fonts | PASS | PASS — R5 verifies every overlay glyph |
| VII. Simplicity | No web endpoints, no buzzer playback, no TZ/quiet/brew_start code; scope limited to slice 04 | PASS | PASS — reserved NVS keys only documented |

No violations → Complexity Tracking empty.

## Project Structure

### Documentation (this feature)

```text
specs/005-settings-overlay/
├── spec.md                       # Feature specification (/speckit-specify)
├── plan.md                       # This file (/speckit-plan)
├── research.md                   # Phase 0 design decisions (R1–R7)
├── data-model.md                 # Phase 1 NVS schema, working copy, overlay layout math
├── quickstart.md                 # Phase 1 build checks and device validation (AC-9..12, AC-29)
├── contracts/
│   └── settings-api.md           # Public settings API, SETTINGS_EVENT, UI overlay & strings contract
├── checklists/
│   └── requirements.md           # Spec quality checklist
└── tasks.md                      # Phase 2 output (/speckit-tasks — not created here)
```

### Source Code (repository root)

```text
main/
├── CMakeLists.txt                # REQUIRES += settings
└── main.c                        # Call settings_load() after esp_netif_init(), before board_init()
components/
├── settings/                     # NEW: NVS-backed config + SETTINGS_EVENT
│   ├── CMakeLists.txt            # SRCS settings.c; INCLUDE_DIRS include; REQUIRES brew_model esp_event; PRIV_REQUIRES nvs_flash
│   ├── include/
│   │   └── settings.h            # Public API + SETTINGS_EVENT base & IDs
│   └── settings.c                # NVS namespace "teatimer", mutex, validation, write logging, event posting
└── ui/
    ├── CMakeLists.txt            # SRCS += ui_settings_overlay.c; REQUIRES += settings; PRIV_REQUIRES += esp_event
    ├── Kconfig                   # Remove CONFIG_TEA_FAST_THRESHOLDS (thresholds now live in settings)
    ├── ui_main.c                 # Load s_thr from settings, subscribe SETTINGS_EVENT -> atomic flag, wire gear icon
    ├── ui_settings_overlay.c     # NEW: modal overlay on lv_layer_top() (520x360 card, spinners, validation, switch)
    ├── ui_settings_overlay.h     # NEW (private): ui_settings_overlay_open()
    ├── ui_strings.c / .h         # Add overlay title, row labels, buttons, switch, validation error strings
    └── ui_theme.c / .h           # Add shared overlay styles (backdrop, card, spinner button, switch colours)
```

**Structure Decision**: `components/settings` is a standalone ESP-IDF component matching `docs/design/technical-spec.md §3` and `§4.3`, with no LVGL dependency so slices 05 (sound), 07 (TZ / brew resume), and 08 (web REST API) can depend on it directly. `ui_settings_overlay.c/.h` stays private inside `components/ui` because only `ui_main.c`'s gear icon opens it (FR-8: part of the main page, not a separate app screen).

## Implementation Phases (for `/speckit-tasks`)

1. **Settings component**: Create `components/settings/` (`CMakeLists.txt`, `include/settings.h`, `settings.c`) implementing NVS read-only load with safe fallback, mutex-protected getters/setters, `brew_model` validation, atomic commit + write logging, and `SETTINGS_EVENT` emission; hook `settings_load()` into `main/main.c`.
2. **Main screen integration**: Replace hard-wired `s_thr` in `ui_main.c` with `settings_get_thresholds()`, remove `CONFIG_TEA_FAST_THRESHOLDS`, register the `SETTINGS_EVENT` handler setting `atomic_bool s_settings_dirty`, drain it in the 250 ms `lv_timer` with `ui_refresh(true)`, and keep the gear button handle wired to `ui_settings_overlay_open()`.
3. **Overlay strings & theme**: Add all overlay Turkish strings to `ui_strings.c/.h` (ASCII `-`/`+`, verified glyphs only) and add modal card / spinner / switch styles to `ui_theme.c/.h`.
4. **Settings overlay UI**: Implement `ui_settings_overlay.c/.h` on `lv_layer_top()` — single-instance guard, 50 % dark backdrop blocking background taps, `520×360` radius-14 card, 4 threshold rows with ≥48×48 `−`/`+` buttons and ±1/±5 min long-press repeat, live `brew_thresholds_check()` validation updating the error line and **Kaydet** enabled state, **Sesli uyarı** switch (no Test button), **Varsayılan** / **İptal** / **Kaydet** handlers.
5. **Build & device validation**: Zero-warning `idf.py build`, `brew_model` host tests green, Turkish literal audit, and full device verification of AC-9, AC-10 (device), AC-11, AC-12 (device), AC-29, and AC-8 recorded in [quickstart.md](quickstart.md).

## Complexity Tracking

None.
