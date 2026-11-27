# Research: Brew State Model

## R1 — One source, two builds

- **Decision**: `components/brew_model/CMakeLists.txt` branches on `ESP_PLATFORM`: inside ESP-IDF it calls `idf_component_register(SRCS "brew_model.c" INCLUDE_DIRS "include")` and adds `-Wall -Wextra -Werror`; otherwise it defines a plain `add_library(brew_model STATIC brew_model.c)` with `target_include_directories(... PUBLIC include)`. The host test project (`test/CMakeLists.txt`) does `add_subdirectory(.. brew_model_build)`.
- **Rationale**: The firmware and the tests compile the exact same file; no copy, no drift. `ESP_PLATFORM` is defined by the IDF build system.
- **Alternatives**: IDF "linux" target (`idf.py --preview set-target linux`) — not supported on Windows hosts; separate host-only CMake listing `../brew_model.c` directly — works but duplicates the source list.

## R2 — Purity enforcement

- **Decision**: The header and source include only `<stdbool.h>`, `<stddef.h>`, `<stdint.h>`, `<stdio.h>`. The host build itself is the enforcement: any IDF/LVGL/FreeRTOS include fails to compile on the PC. A quickstart step also greps for `esp_`, `freertos`, `lvgl` includes.
- **Rationale**: Constitution II, FR-012, SC-005. `snprintf` is standard C and available on both toolchains (newlib on the device).

## R3 — Test framework

- **Decision**: A ~40-line in-repo runner `test/test_runner.h`: `TEST_CASE(name)` functions registered in a table, `CHECK(cond)`, `CHECK_EQ_U32(a,b)`, `CHECK_EQ_INT(a,b)`, `CHECK_STR(a,b)` with file/line on failure, a final `"N tests, M failures"` line and exit code 1 on any failure. Registered with `ctest` via `add_test`.
- **Rationale**: Builds offline on Windows (MinGW GCC 16.2 found on this PC) and Linux, no third-party code to vendor, no network in CI; failure output is enough for ~60 deterministic cases.
- **Alternatives**: Unity via `FetchContent` (needs network on first configure); vendored Unity (3 files, MIT — acceptable but more code than the tests need); IDF's Unity (needs the device or the linux target).

## R4 — API shape vs `docs/design/technical-spec.md §4.1`

- **Decision**: Keep the technical spec's names and types, with three additions/changes:
  1. `brew_time_to_next()` and `brew_stage_progress_permille()` take `bool running` as their first parameter, so IDLE is answered by the model itself (spec FR-005, FR-007) instead of every caller remembering it.
  2. Validation returns a reason: `brew_thresholds_check()` → `brew_thresholds_result_t`; `brew_thresholds_valid()` stays as a `bool` wrapper.
  3. New: `brew_remaining_minutes_ceil()`, `brew_state_name()`, `brew_alert_state()`, `BREW_THRESHOLDS_DEFAULT`.
- **Rationale**: Spec requirements FR-004–FR-010; the technical spec says "start from" §4.1.
- **Follow-up**: update `docs/design/technical-spec.md §4.1` to the final signatures in the polish phase so later slices read one truth.

## R5 — Boundary and arithmetic rules

- **Decision**:
  - State: compare `elapsed >= t_x` from SPOILED downwards; at a threshold the later state applies.
  - Remaining: `t_next - elapsed` (always ≥ 1 while a next state exists).
  - Minutes: `remaining < 60 → 0` (= "under one minute"), else `(remaining + 59) / 60`.
  - Progress: `(elapsed - stage_start) * 1000 / (stage_end - stage_start)` in `uint64_t`, clamped to 0…1000; a zero-length stage (only possible with invalid thresholds) returns 1000; SPOILED 1000; IDLE 0.
  - Format: `h = s / 3600` with `s` capped at 359999; `h == 0 → "%02u:%02u"`, else `"%u:%02u:%02u"`; written with `snprintf` so truncation is safe; `len == 0` writes nothing.
- **Rationale**: Integer-only, no overflow for any `uint32_t` (B1, FR-011); deterministic results for tests.

## R6 — Validation order and limits

- **Decision**: Check in this order and return the first failure: (1) every value a multiple of 60 s → else `NOT_WHOLE_MINUTES`; (2) `60 ≤ t_fresh ≤ 36000` and `t_spoiled ≤ 86400` → else `OUT_OF_RANGE`; (3) `t_fresh < t_perfect < t_over < t_spoiled` → else `NOT_INCREASING`.
- **Rationale**: Literal reading of the FR-4 table (spec Assumptions); with (3), every value is within 1–1440 min. Whole-minute first, because the UI edits minutes and the web API sends minutes — a non-minute value means a programming error, best reported first.
- **Alternatives**: Limit perfect/over to 600 min too (slice prompt wording) — rejected for now; revisit via `/speckit-clarify` if the owner wants it.

## R7 — Alert helper semantics

- **Decision**: `brew_alert_state(prev, now)` returns `now` if `now` is a running state (BREWING…SPOILED) and `now > prev` in enum order; otherwise `BREW_IDLE`, which means "no alert" (IDLE itself never alerts).
- **Rationale**: Enum order equals time order, so "forward" is a single comparison; a jump over several states naturally reports only the final one (FR-32); backwards changes after lengthening thresholds give no alert.
