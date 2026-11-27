# Implementation Plan: Brew State Model (Slice 02)

**Branch**: `003-brew-model` | **Date**: 2026-11-27 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/003-brew-model/spec.md`; plan prompt from `docs/slices/02-brew-model.md`

## Summary

A pure C11 library `components/brew_model` implementing the six-state brew model: state from elapsed seconds and cumulative thresholds, countdown to the next state, rounded-up minutes, 0–1000 stage progress, elapsed-text formatting, threshold validation with a reason code, stable state names, and the "which alert" helper. It has no LVGL/FreeRTOS/ESP-IDF dependency. The same sources build (a) as an ESP-IDF component inside the firmware (compile check with `-Werror`) and (b) as a host CMake library tested by a small in-repo test runner on the development PC — tests written first. Details: [research.md](research.md), API: [contracts/brew_model-api.md](contracts/brew_model-api.md).

## Technical Context

**Language/Version**: C11 (host: MinGW-w64 GCC 16.2 on Windows; target: Xtensa GCC 14.2 via ESP-IDF 5.4.5)

**Primary Dependencies**: C standard library only (`stdint.h`, `stdbool.h`, `stddef.h`, `stdio.h` for `snprintf`)

**Storage**: N/A

**Testing**: host CMake (≥ 3.16) + Ninja test executable using a minimal in-repo assertion runner (`test/test_runner.h`), run through `ctest`; no network needed

**Target Platform**: library compiled for esp32s3 (firmware) and x86-64 Windows/Linux (host tests)

**Project Type**: Embedded library component with host unit tests

**Performance Goals**: full test run < 10 s (SC-002); every call O(1), no allocation

**Constraints**: no LVGL/FreeRTOS/IDF includes (constitution II, FR-012); `-std=c11 -Wall -Wextra -Werror -pedantic` on host, `-Wall -Wextra -Werror` in the IDF build; no overflow for any `uint32_t` elapsed (FR-011)

**Scale/Scope**: ~150 lines of library code, ~30 named test cases with 150+ individual checks

## Constitution Check

*GATE: Must pass before Phase 0 research. Re-check after Phase 1 design.*

| Principle | Gate | Pre | Post |
|---|---|---|---|
| I. Spec-traceable delivery | Spec cites FR-1, FR-4, FR-5, FR-11–FR-13, FR-32, NFR-5, AC-26; slice ends testable (host) | PASS | PASS — every test names its spec scenario |
| II. Pure, tested core logic (NON-NEGOTIABLE) | Pure C11 in `components/brew_model`; host tests at every boundary; tests first | PASS | PASS — [contracts](contracts/brew_model-api.md) has no platform types; R2 enforces include check; tasks order tests before code |
| III. UI thread safety | No UI code | N/A | N/A |
| IV. Unmodified deps | No dependencies (no Unity download) | PASS | PASS |
| V. Resource discipline | No allocation, no storage | PASS | PASS |
| VI. Code quality gates | `-Werror` both builds; no Turkish strings in the model (they belong to `ui_strings.c`) | PASS | PASS |
| VII. Simplicity | Only what the spec lists; stateless functions | PASS | PASS |

No violations → Complexity Tracking empty.

## Project Structure

### Documentation (this feature)

```text
specs/003-brew-model/
├── spec.md
├── plan.md                       # this file
├── research.md                   # Phase 0
├── data-model.md                 # Phase 1: states, thresholds, rules
├── quickstart.md                 # Phase 1: how to build and run the tests
├── contracts/
│   └── brew_model-api.md         # public C API
├── checklists/requirements.md
└── tasks.md                      # /speckit-tasks
```

### Source Code (repository root)

```text
components/brew_model/
├── CMakeLists.txt                # if(ESP_PLATFORM) idf_component_register(...) else() add_library(...) — R1
├── include/
│   └── brew_model.h              # public API (contracts/brew_model-api.md)
├── brew_model.c                  # implementation
└── test/
    ├── CMakeLists.txt            # standalone host project: brew_model lib + test_brew_model exe + ctest
    ├── test_runner.h             # minimal assertion macros + summary (R3)
    ├── test_main.c               # runs every registered group, prints summary, exit code
    ├── test_state.c              # US1  (one file per user story, so groups can be written in parallel)
    ├── test_countdown.c          # US2
    ├── test_format.c             # US3
    ├── test_validation.c         # US4
    ├── test_alert.c              # US5
    └── README.md                 # configure / build / run commands (referenced from CLAUDE.md)
```

**Structure Decision**: One component as in `docs/design/technical-spec.md §3`; tests live in `components/brew_model/test/` as `CLAUDE.md` already references. The firmware build picks the component up automatically (all components in `components/` are built), which proves it compiles for the target; nothing calls it until slice 03.

## Implementation phases (for /speckit-tasks)

1. **Scaffold**: header with the full API and stub bodies (return safe defaults), host test project, dual-mode `CMakeLists.txt`; the test binary builds and the tests run red.
2. **Tests first** per user story (state, countdown/progress, format, validation, alert), each group red before its implementation.
3. **Implement** each group until green; keep host `-Werror -pedantic` clean.
4. **Firmware compile check**: `idf.py build` with the component present, zero app warnings.
5. **Docs**: `test/README.md`, results in quickstart.

## Complexity Tracking

None.
