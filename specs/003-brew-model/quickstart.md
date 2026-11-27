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
