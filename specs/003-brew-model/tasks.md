---
description: "Task list for the brew state model (Slice 02)"
---

# Tasks: Brew State Model (Slice 02)

**Input**: Design documents from `specs/003-brew-model/`

**Prerequisites**: [plan.md](plan.md), [spec.md](spec.md), [research.md](research.md), [data-model.md](data-model.md), [contracts/brew_model-api.md](contracts/brew_model-api.md), [quickstart.md](quickstart.md)

**Tests**: REQUIRED — spec FR-013 and constitution II (NON-NEGOTIABLE: tests first, red → green). Each story writes its test file first, runs it red, then implements.

**Organization**: One phase per user story (US1–US4 P1, US5 P2). All library code is in one file (`brew_model.c`), so implementation tasks are sequential; test files are one per story and can be written in parallel.

**Ground rules for every task**
- Host build and test commands (PowerShell, repo root):
  `cmake -S components/brew_model/test -B build-host -G Ninja; cmake --build build-host; ctest --test-dir build-host --output-on-failure`
- `brew_model.h` / `brew_model.c` may include only `<stdbool.h>`, `<stddef.h>`, `<stdint.h>`, `<stdio.h>` (constitution II, research R2).
- Behaviour rules come from [data-model.md](data-model.md) and research R5–R7; signatures from [contracts/brew_model-api.md](contracts/brew_model-api.md). Do not invent other behaviour.
- Test case names start with the story: `us1_…`, `us2_…`.

## Format: `[ID] [P?] [Story] Description`

- **[P]**: Can run in parallel (different files, no dependencies on incomplete tasks)
- **[Story]**: US1–US5 from spec.md

---

## Phase 1: Setup

**Purpose**: Branch and component skeleton.

- [X] T001 Ask the user to confirm: commit `specs/003-brew-model/` on `main`, then create and switch to branch `003-brew-model`. Stop if not confirmed.
- [X] T002 [P] Create `components/brew_model/CMakeLists.txt` per research R1: `if(ESP_PLATFORM)` → `idf_component_register(SRCS "brew_model.c" INCLUDE_DIRS "include")` + `target_compile_options(${COMPONENT_LIB} PRIVATE -Wall -Wextra -Werror)`; `else()` → `add_library(brew_model STATIC brew_model.c)`, `target_include_directories(brew_model PUBLIC include)`, `target_compile_features(brew_model PUBLIC c_std_11)`, `target_compile_options(brew_model PRIVATE -Wall -Wextra -Werror -pedantic)`
- [X] T003 [P] Create `components/brew_model/include/brew_model.h` with the complete API from [contracts/brew_model-api.md](contracts/brew_model-api.md): include guard / `#pragma once`, `extern "C"` guards, `brew_state_t`, `brew_thresholds_t`, `BREW_THRESHOLDS_DEFAULT`, `brew_thresholds_result_t`, `BREW_ELAPSED_TEXT_MAX`, all 9 function prototypes with the contract's doc comments; includes only `<stdbool.h>`, `<stddef.h>`, `<stdint.h>`

---

## Phase 2: Foundational (Test harness + stubs)

**Purpose**: A host test executable that builds and runs (with zero cases) before any behaviour exists. Blocks all stories.

- [X] T004 Create `components/brew_model/brew_model.c` with stub bodies for every function in `brew_model.h` returning safe defaults (`BREW_IDLE`, `false`, `0`, `BREW_THRESHOLDS_OK`, `"?"`, write `""` when `len > 0`), so tests compile and fail; includes `brew_model.h` and `<stdio.h>` only
- [X] T005 [P] Create `components/brew_model/test/test_runner.h` (research R3): a test-case table registered per group via `void <group>_register(void)` functions calling `test_add(const char *name, void (*fn)(void))`; macros `CHECK(cond)`, `CHECK_EQ_U32(a,b)`, `CHECK_EQ_INT(a,b)`, `CHECK_STR(a,b)` that record failures with `__FILE__`/`__LINE__` and the case name without aborting the run; `int test_run_all(void)` prints each failing case, then `"%d tests, %d failures"`, returns the failure count; implemented header-only with a single `TEST_RUNNER_IMPLEMENTATION` define in `test_main.c`
- [X] T006 [P] Create `components/brew_model/test/test_main.c`: defines `TEST_RUNNER_IMPLEMENTATION`, declares and calls `state_register()`, `countdown_register()`, `format_register()`, `validation_register()`, `alert_register()`, then `return test_run_all() ? 1 : 0;`; create empty group files `test_state.c`, `test_countdown.c`, `test_format.c`, `test_validation.c`, `test_alert.c` each with an empty `<group>_register(void)` so the build links
- [X] T007 Create `components/brew_model/test/CMakeLists.txt`: `cmake_minimum_required(VERSION 3.16)`, `project(brew_model_host_tests C)`, `set(CMAKE_C_STANDARD 11)`, `add_subdirectory(.. brew_model_build)`, `add_executable(test_brew_model test_main.c test_state.c test_countdown.c test_format.c test_validation.c test_alert.c)`, link `brew_model`, `target_compile_options(test_brew_model PRIVATE -Wall -Wextra -Werror -pedantic)`, `enable_testing()`, `add_test(NAME brew_model COMMAND test_brew_model)`
- [X] T008 Run the host build and `ctest` (ground rules); expect a clean build and `0 tests, 0 failures`; confirm `build-host/` is git-ignored

**Checkpoint**: harness runs; every later story adds cases to its own file.

---

## Phase 3: User Story 1 — Correct brew state (Priority: P1) 🎯 MVP

**Goal**: `brew_state_for()` per data-model state table (FR-002, FR-011).

**Independent Test**: `ctest` — all `us1_` cases pass.

### Tests (write first, must fail)

- [X] T009 [US1] In `components/brew_model/test/test_state.c` write cases: `us1_idle_any_elapsed` (running=false with 0, 1500, UINT32_MAX → IDLE); `us1_default_boundaries` (spec US1 scenario 2: 1499/1500/2399/2400/7199/7200/10799/10800 → BREWING, FRESH, FRESH, PERFECT, PERFECT, OVER, OVER, SPOILED); `us1_zero_is_brewing`; `us1_fast_boundaries` (60/120/180/240 s set, each threshold −1/0/+1); `us1_far_past_spoiled` (`2592000u` = 30 days, and `UINT32_MAX` → SPOILED); `us1_invalid_thresholds_safe` (all-equal and all-zero thresholds return a valid enum value, no crash); register them in `state_register()`
- [X] T010 [US1] Build and run; confirm the `us1_` cases fail (red)

### Implementation

- [X] T011 [US1] Implement `brew_state_for()` in `components/brew_model/brew_model.c`: not running → `BREW_IDLE`; else compare `elapsed >= t_spoiled`, `>= t_over`, `>= t_perfect`, `>= t_fresh` from the top (research R5); NULL thresholds → `BREW_IDLE`
- [X] T012 [US1] Build and run; all `us1_` cases pass with zero warnings

**Checkpoint**: state rules verified at every boundary.

---

## Phase 4: User Story 2 — Countdown and progress (Priority: P1)

**Goal**: `brew_time_to_next()`, `brew_remaining_minutes_ceil()`, `brew_stage_progress_permille()` (FR-005–FR-007).

**Independent Test**: `ctest` — all `us2_` cases pass.

### Tests (write first, must fail)

- [X] T013 [P] [US2] In `components/brew_model/test/test_countdown.c` write cases: `us2_start` (0 s → remaining 1500, next FRESH, minutes 25, progress 0); `us2_half_brewing` (750 s → progress 500); `us2_enter_fresh` (1500 s → remaining 900, next PERFECT, progress 0); `us2_stage_ends` with default thresholds, `elapsed = t_next − 1` → remaining 1 and exact progress (integer division, rounded down): 1499 s → 999, 2399 s → 998, 7199 s → 999, 10799 s → 999; `us2_minutes_rounding` (61→2, 60→1, 59→0, 1→0, 3600→60); `us2_spoiled_no_next` (returns false, outputs untouched, progress 1000); `us2_idle_no_next` (running=false → false, progress 0); `us2_null_outputs` (NULL `remaining_s` / `next` accepted); `us2_extremes` (UINT32_MAX elapsed, zero-length stage with equal thresholds → progress 1000, no division by zero); register in `countdown_register()`
- [X] T014 [US2] Build and run; confirm `us2_` cases fail (red)

### Implementation

- [X] T015 [US2] Implement in `components/brew_model/brew_model.c` a static helper returning the current stage's start/end and next state, then `brew_time_to_next()` (false when idle or SPOILED; otherwise `t_next − elapsed`), `brew_remaining_minutes_ceil()` (`< 60 → 0`, else `(r + 59) / 60`), and `brew_stage_progress_permille()` (64-bit arithmetic, clamp 0…1000, zero-length stage → 1000, SPOILED 1000, idle 0) per research R5
- [X] T016 [US2] Build and run; all `us1_` and `us2_` cases pass

---

## Phase 5: User Story 3 — Elapsed text (Priority: P1)

**Goal**: `brew_format_elapsed()` (FR-008).

**Independent Test**: `ctest` — all `us3_` cases pass.

### Tests (write first, must fail)

- [X] T017 [P] [US3] In `components/brew_model/test/test_format.c` write cases: `us3_below_hour` (0, 59, 61, 3599 → "00:00", "00:59", "01:01", "59:59"); `us3_hours` (3600, 3661, 35999, 359999 → "1:00:00", "1:01:01", "9:59:59", "99:59:59"); `us3_cap` (360000, UINT32_MAX → "99:59:59"); `us3_truncation` (len 4 with 3661 → 3 chars + NUL, bytes after `buf[3]` in a sentinel-filled array untouched); `us3_zero_len_and_null` (len 0 leaves the buffer unchanged; NULL buffer does not crash); `us3_max_len_constant` ("99:59:59" fits in `BREW_ELAPSED_TEXT_MAX`); register in `format_register()`
- [X] T018 [US3] Build and run; confirm `us3_` cases fail (red)

### Implementation

- [X] T019 [US3] Implement `brew_format_elapsed()` in `components/brew_model/brew_model.c`: return if `buf == NULL || len == 0`; cap at 359999; `h = s/3600`, `m = (s%3600)/60`, `sec = s%60`; `snprintf` with `"%02u:%02u"` when `h == 0`, else `"%u:%02u:%02u"` (cast to `unsigned`)
- [X] T020 [US3] Build and run; all `us1_`–`us3_` cases pass with `-pedantic` and no format warnings

---

## Phase 6: User Story 4 — Threshold validation (Priority: P1)

**Goal**: `brew_thresholds_check()`, `brew_thresholds_valid()` (FR-003, FR-004).

**Independent Test**: `ctest` — all `us4_` cases pass.

### Tests (write first, must fail)

- [X] T021 [P] [US4] In `components/brew_model/test/test_validation.c` write cases: `us4_defaults_ok` (`BREW_THRESHOLDS_DEFAULT` → OK, and equals 1500/2400/7200/10800); `us4_fast_set_ok` (60/120/180/240); `us4_limits_ok` (fresh 36000 with larger others ≤ 86400; spoiled exactly 86400); `us4_not_increasing` (equal pair, decreasing pair, at each of the three positions); `us4_out_of_range` (fresh 0, fresh 36060, spoiled 86460); `us4_not_whole_minutes` (1530 in each field); `us4_order_of_checks` (a set that is both non-minute and decreasing → NOT_WHOLE_MINUTES; out-of-range and decreasing → OUT_OF_RANGE); `us4_valid_wrapper` (`brew_thresholds_valid` matches `check == OK`); `us4_null` (NULL → not OK, no crash); register in `validation_register()`
- [X] T022 [US4] Build and run; confirm `us4_` cases fail (red)

### Implementation

- [X] T023 [US4] Implement `brew_thresholds_check()` and `brew_thresholds_valid()` in `components/brew_model/brew_model.c` in the order of research R6 (whole minutes → range → increasing); NULL → `BREW_THRESHOLDS_OUT_OF_RANGE`
- [X] T024 [US4] Build and run; all `us1_`–`us4_` cases pass

---

## Phase 7: User Story 5 — Alert helper and state names (Priority: P2)

**Goal**: `brew_alert_state()` (FR-010) and `brew_state_name()` (FR-009).

**Independent Test**: `ctest` — all `us5_` cases pass.

### Tests (write first, must fail)

- [X] T025 [P] [US5] In `components/brew_model/test/test_alert.c` write cases: `us5_forward_single` (BREWING→FRESH → FRESH); `us5_forward_jump` (BREWING→OVER → OVER); `us5_start` (IDLE→BREWING → BREWING); `us5_no_alert` (same state, PERFECT→FRESH, any→IDLE → IDLE); `us5_out_of_range_enum` (BREW_STATE_COUNT as `now` → IDLE); `us5_names` (each state's exact ASCII id from data-model; BREW_STATE_COUNT → "?"); register in `alert_register()`
- [X] T026 [US5] Build and run; confirm `us5_` cases fail (red)

### Implementation

- [X] T027 [US5] Implement `brew_alert_state()` (research R7: return `now` if `BREW_BREWING ≤ now ≤ BREW_SPOILED` and `now > prev`, else `BREW_IDLE`) and `brew_state_name()` (static const table indexed by state, `"?"` out of range) in `components/brew_model/brew_model.c`
- [X] T028 [US5] Build and run; all cases pass, summary shows `N tests, 0 failures`

---

## Phase 8: Polish & Cross-Cutting

- [X] T029 Purity check (quickstart §2): grep `components/brew_model/include/brew_model.h` and `components/brew_model/brew_model.c` for `#include` lines; only the four allowed standard headers appear
- [X] T030 Firmware compile check (quickstart §3): activate ESP-IDF 5.4.5 (`$env:IDF_TOOLS_PATH='D:\Prog\Espressif'; $env:PATH='D:\Prog\Espressif\tools\idf-python\3.11.2;'+$env:PATH; . D:\esp-idf-v5.4\export.ps1 *> $null`), run `idf.py build`; zero warnings from `components/brew_model/`
- [X] T031 [P] Create `components/brew_model/test/README.md`: what is tested, prerequisites (host GCC/Clang, CMake ≥ 3.16, Ninja), the three commands from quickstart §1, how to add a case (group file + `test_add`), expected output
- [X] T032 [P] Update `docs/design/technical-spec.md §4.1` code block to the final API from `components/brew_model/include/brew_model.h` (research R4 follow-up), keeping the section number and heading
- [X] T033 Coverage review (quickstart §4): map every spec acceptance scenario (US1–US5) and contract guarantee C1–C6 to at least one test case; add any missing case
- [X] T034 Append "## Results (date)" to `specs/003-brew-model/quickstart.md`: test count, failures, `ctest` time, firmware build result, coverage review outcome
- [X] T035 Run `powershell -ExecutionPolicy Bypass -File specs/001-handover-reorg/validate.ps1` (docs still consistent after T032); commit on `003-brew-model`; ask the user before merging into `main`

---

## Dependencies & Execution Order

- **Setup (T001–T003)** → **Foundational (T004–T008)** → stories.
- **US1 → US2**: US2's helper reuses the stage logic of US1 (same file). **US3, US4, US5** depend only on Foundational; their tests can be written any time after T008, but implementation tasks all edit `brew_model.c`, so they run one at a time.
- **Polish** after US5.

```
Setup → Foundational → US1 → US2 → US3 → US4 → US5 → Polish
            (test files for US2–US5 can be drafted in parallel after T008)
```

## Parallel Opportunities

- **Setup**: T002 and T003.
- **Foundational**: T005 and T006 (different files) after T004.
- **Test-writing**: T013, T017, T021, T025 (one test file each) can be written together after T008; their red runs and implementations stay in story order.
- **Polish**: T031 and T032.

## Implementation Strategy

- **MVP** = Setup + Foundational + US1: the state rules with boundary tests (the core every other slice needs).
- Then US2 (countdown/progress), US3 (format), US4 (validation), US5 (alerts) — each ends green.
- One commit per story is fine; the final commit (T035) closes the slice. No device is needed at any point.
