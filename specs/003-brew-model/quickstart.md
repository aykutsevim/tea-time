# Quickstart: Validate the brew model

## Prerequisites

- Host C compiler + CMake ≥ 3.16 + Ninja on PATH. On this PC: MinGW-w64 GCC 16.2, CMake 4.4, Ninja 1.13 (WinLibs). On Linux: `gcc`/`clang`, `cmake`, `ninja`.
- For the firmware compile check only: ESP-IDF 5.4.x activated (see `CLAUDE.md` Commands).

## 1. Host tests (no device)

```powershell
cmake -S components/brew_model/test -B build-host -G Ninja
cmake --build build-host
ctest --test-dir build-host --output-on-failure
```

Expected: build with zero warnings (`-std=c11 -Wall -Wextra -Werror -pedantic`); the runner prints `N tests, 0 failures`; `ctest` reports 100 % passed; total time well under 10 s (SC-002, AC-26).

`build-host/` is git-ignored.

## 2. Purity check (SC-005, constitution II)

- The host build in §1 succeeding proves no platform headers are needed.
- `components/brew_model/include/brew_model.h` and `brew_model.c` contain no `#include` of `esp_*`, `freertos/*`, `lvgl*`, `driver/*`.

## 3. Firmware compile check

```powershell
idf.py build
```

Expected: success, zero warnings from `components/brew_model/` (the component is compiled for esp32s3 with `-Wall -Wextra -Werror`; nothing calls it yet).

## 4. Coverage of the spec

Each test case name starts with its user story (`us1_`, `us2_`, …) and the runner lists every case on failure. Check that every acceptance scenario in [spec.md](spec.md) has at least one case, and that the guarantees C1–C6 in [contracts/brew_model-api.md](contracts/brew_model-api.md) are exercised.

## 5. Record results

Append "## Results (date)" with the test count, failures, run time, and the firmware build outcome.

## Results (2026-11-27)

Host: MinGW-w64 GCC 16.2, CMake 4.4, Ninja 1.13 (Windows 11). Firmware: ESP-IDF v5.4.5, esp32s3.

| Check | Result | Evidence |
|---|---|---|
| §1 Host build, `-std=c11 -Wall -Wextra -Werror -pedantic` | PASS | 0 warnings |
| §1 Host tests | PASS | `38 tests, 0 failures (0 failed checks)`; 138 check statements (some in loops); `ctest` 100 % passed |
| §1 Run time < 10 s (SC-002) | PASS | `ctest` 0.03 s, 0.08 s wall clock |
| §2 Purity (SC-005) | PASS | header includes only `<stdbool.h>`, `<stddef.h>`, `<stdint.h>`; source adds only `<stdio.h>` |
| §3 Firmware compile check | PASS | `idf.py build` exit 0, `brew_model.c` compiled for esp32s3, 0 warnings in app components |
| §4 Coverage | PASS | every acceptance scenario of US1–US5 and guarantees C1–C6 has a case; one case added in review (`us1_threshold_change_recomputes`, spec edge case / FR-7) |

Red → green per story: US1 failed (5 failing checks) before `brew_state_for` was written; US2–US5 failed together (24 cases, 88 checks) before their implementation, while US1 stayed green.

Deviations from the plan found during implementation:
- `BREW_THRESHOLDS_DEFAULT` as a compound literal is not a constant initializer under `-pedantic` C11 → added `BREW_THRESHOLDS_DEFAULT_INIT` (brace form for static/const objects); contract and technical-spec §4.1 updated.
- Minutes rounding uses `r / 60 + (r % 60 != 0)` instead of `(r + 59) / 60`, which overflows near `UINT32_MAX` (caught by the planned extreme-value test).
