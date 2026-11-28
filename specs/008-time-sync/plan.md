# Implementation Plan: Internet Time Sync, Turkish Clock & Brew Resume (Slice 07)

**Branch**: `008-time-sync` | **Date**: 2026-11-28 | **Spec**: [spec.md](file:///D:/work_iot/tea-time/specs/008-time-sync/spec.md)

**Input**: Feature specification from `specs/008-time-sync/spec.md` and plan prompt from `docs/slices/07-time-sync.md`.

## Summary

Add automatic SNTP clock synchronization (`components/net/time_sync.c/.h`, `pool.ntp.org` + `time.google.com`, hourly resync), persisted POSIX time zone (`<+03>-3` default) and `brew_start` epoch storage (`components/settings`), pure C11 brew-resume boundary arithmetic (`components/brew_model` with TDD host tests), power-cut brew resume with alert suppression (`components/brew_timer`), live Turkish weekday/date + `HH:MM:SS` header display (`font_dmmono_16` generated via `tools/gen_fonts.mjs`) and real stage clock times in `components/ui/ui_main.c`, live ISO-8601 `now` in `GET /api/status`, and unified clock-validity gating for quiet hours in `components/ui/ui_alerts.c`.

## Technical Context

**Language/Version**: C11 (`-Wall -Wextra -Werror`) on ESP-IDF 5.4.x (`esp32s3`); Node.js `tools/gen_fonts.mjs` for deterministic `lv_font_conv` generation of `font_dmmono_16.c`.

**Primary Dependencies**: ESP-IDF 5.4.x built-in `esp_netif_sntp`, `esp_event`, `nvs_flash`, `lwip` (`CONFIG_LWIP_SNTP_MAX_SERVERS=2`), standard POSIX `time.h` (`time`, `localtime_r`, `setenv`, `tzset`, `strftime`); unmodified `lvgl/lvgl` `~8.4.0`.

**Storage**: Existing NVS namespace `"teatimer"` extended with keys `tz` (string, ≤64 bytes, default `"<+03>-3"`) and `brew_start` (`i64`, absent when idle/unsynced). Read-only load at boot (0 NVS writes); writes only on synced Start, Reset (when stored), stale-timestamp discard on resume, or explicit TZ update — every write logged (`NFR-3`, `AC-29`).

**Testing**: Host unit tests (`ctest`) expanded with TDD boundary tests for `brew_resume_elapsed_s()` in `components/brew_model/test/test_resume.c` (red → green); on-device verification of `AC-8`, `AC-20`, `AC-22`, `AC-23`, `AC-28`, `AC-29` on Waveshare ESP32-S3-Touch-LCD-4.3.

**Target Platform**: Waveshare ESP32-S3-Touch-LCD-4.3 (`ESP32-S3-WROOM-1-N16R8`, 16 MB flash, 8 MB octal PSRAM, 800×480 RGB565 panel, no hardware RTC).

**Project Type**: Embedded firmware (ESP-IDF multi-component project + host CMake unit-test suite).

**Performance Goals**: Boot to first frame `< 2 s` (`NFR-2`, `AC-28`); SNTP first sync `≤ 30 s` after `NET_EVENT_GOT_IP` (`AC-20`); 1 Hz clock update with zero visible jitter or UI stalls `> 100 ms` (`NFR-1`).

**Constraints**: Zero LVGL calls outside `components/ui` / LVGL task; widgets updated only when displayed text changes; zero locale dependency (Turkish weekday/month tables live in `components/ui/ui_strings.c`); zero periodic NVS writes; reproducible font generation commands committed in `components/ui/fonts/README.md`.

**Scale/Scope**: 1 new net module (`time_sync.c/.h`), 1 new pure `brew_model` function + test file (`test_resume.c`), 1 new generated font (`font_dmmono_16.c`), updates to `settings`, `brew_timer`, `ui_main.c`, `ui_alerts.c`, `ui_strings.c/.h`, `web_server.c`, `main.c`, and `sdkconfig.defaults`.

## Constitution Check

*GATE: Evaluated before Phase 0 and re-checked post-Phase 1 design.*

| Principle | Gate Requirement | Status | Verification |
|---|---|---|---|
| **I. Spec-Traceable Delivery** | All work traces to `FR-14`–`FR-18`, `FR-32`, `FR-34`, `NFR-1`–`NFR-3`, `AC-8`, `AC-20`, `AC-22`, `AC-23`, `AC-26`–`AC-29`, `D8`, `D11`, `Q13`; ends buildable, flashable, device-verified. | **PASS** | Spec, contracts, and quickstart map every ID. |
| **II. Pure, Tested Core Logic** | Brew-resume boundary arithmetic lives in `components/brew_model` (pure C11, zero IDF/LVGL includes) with TDD tests written first (red → green). | **PASS** | `brew_resume_elapsed_s()` + `test_resume.c` cover `0`, negative/future, normal, `7 d`, `7 d + 1 s`. |
| **III. UI Thread Safety** | `time_sync` and `brew_timer` never touch LVGL; `TIME_EVENT` and `SETTINGS_EVENT` set atomic flags drained by `ui_main.c`'s 250 ms `lv_timer`; clock/date/stage widgets update only on change. | **PASS** | Strict event → atomic flag → `lv_timer` pattern throughout. |
| **IV. Unmodified Dependencies & Board Code** | LVGL 8.4.0 unmodified from registry; `components/board/` untouched. | **PASS** | Zero changes to `components/board/` or `managed_components/`. |
| **V. Resource Discipline** | Zero NVS writes on boot, hourly resync, unsynced Start, unsynced Reset, or idle/brewing; every NVS write logged; font in flash rodata; boot `< 2 s`. | **PASS** | `settings_clear_brew_start()` is a 0-write no-op when absent; `time_sync_start()` runs asynchronously. |
| **VI. Code Quality Gates** | C11 `-Wall -Wextra -Werror`, `PRIu32`/`PRId64`, one `static const char *TAG` per logging `.c`, Turkish weekday/month names in `ui_strings.c`, `font_dmmono_16` generator recorded in `components/ui/fonts/README.md`. | **PASS** | Enforced by CMake and `tools/gen_fonts.mjs`. |
| **VII. Simplicity** | Web TZ form stays in Slice 08; no external RTC (`Q13`); no scope outside Slice 07 FRs. | **PASS** | Clean device-side APIs ready for Slice 08 `/api/config`. |

**Post-Phase 1 Re-check**: All 7 principles remain **PASS** with zero violations. No Complexity Tracking entries required.

## Project Structure

### Documentation (this feature)

```text
specs/008-time-sync/
├── plan.md                      # This file (/speckit-plan output)
├── research.md                  # Phase 0 research decisions (R1–R7)
├── data-model.md                # Phase 1 NVS schema, resume rules, header layout geometry
├── quickstart.md                # Phase 1 on-device verification guide (AC-20, AC-22, AC-23, AC-29)
├── contracts/
│   └── time-resume-api.md       # Public C contracts (brew_model, settings, time_sync, brew_timer, UI strings)
├── checklists/
│   └── requirements.md          # Spec quality validation checklist (16/16 pass)
└── tasks.md                     # Phase 2 output (/speckit-tasks — not created here)
```

### Source Code (repository root)

```text
sdkconfig.defaults               # Add CONFIG_LWIP_SNTP_MAX_SERVERS=2
tools/
└── gen_fonts.mjs                # Add font_dmmono_16 (DM Mono Medium 16, DIGITS) and regenerate README.md

main/
└── main.c                       # Call time_sync_start() and brew_timer_init() in boot order

components/
├── brew_model/
│   ├── include/brew_model.h     # Add brew_resume_elapsed_s() & BREW_RESUME_MAX_AGE_S (7 days)
│   ├── brew_model.c             # Implement pure brew_resume_elapsed_s()
│   └── test/
│       ├── CMakeLists.txt       # Add test_resume.c
│       ├── test_main.c          # Register run_resume_tests()
│       └── test_resume.c        # TDD boundary tests for brew_resume_elapsed_s()
├── settings/
│   ├── include/settings.h       # Add SETTINGS_EVENT_TZ_CHANGED, tz & brew_start APIs
│   ├── settings.c               # Read-only load + logged atomic writes/erases for tz & brew_start
│   └── README.md                # Document tz & brew_start keys
├── net/
│   ├── CMakeLists.txt           # Add time_sync.c, REQUIRES settings
│   ├── include/time_sync.h      # TIME_EVENT base, time_sync_start/is_valid/set_tz
│   ├── time_sync.c              # esp_netif_sntp (pool.ntp.org + time.google.com), TZ apply, NET_EVENT_GOT_IP hook
│   └── README.md                # Document time_sync
├── brew_timer/
│   ├── CMakeLists.txt           # Add REQUIRES brew_model settings net, PRIV_REQUIRES esp_event
│   ├── include/brew_timer.h     # Add brew_timer_init(), brew_timer_start_epoch()
│   └── brew_timer.c             # Persist/clear brew_start on synced Start/Reset; silent resume on TIME_EVENT_SYNCED
├── web/
│   └── web_server.c             # Populate real time_synced and ISO-8601 local `now` in GET /api/status
└── ui/
    ├── CMakeLists.txt           # Add fonts/font_dmmono_16.c
    ├── ui_assets.h              # Declare font_dmmono_16
    ├── fonts/
    │   ├── font_dmmono_16.c     # Generated by tools/gen_fonts.mjs
    │   └── README.md            # Regenerated exact lv_font_conv commands
    ├── ui_strings.h / .c        # Turkish weekday (7) and month (12) tables, date/clock formats
    ├── ui_alerts.c              # Use time_sync_is_valid() as single source of truth for quiet-hours gate
    ├── ui_main.c                # Live 1 Hz Turkish weekday/date + HH:MM/:SS clock, stage HH:MM times, TIME_EVENT/TZ flags
    └── README.md                # Document clock sync & stage clock times
```

**Structure Decision**: Extends the existing modular ESP-IDF component layout (`brew_model` → `settings` → `net` → `brew_timer` → `web`/`ui`) with a strictly acyclic dependency graph and zero LVGL coupling outside `components/ui`.

## Complexity Tracking

No Constitution violations — table intentionally empty.
