# brew_model host tests

Unit tests for `components/brew_model` (pure C11 brew state logic). They run on the development PC; no device, ESP-IDF or network needed.

Spec and rules: `specs/003-brew-model/` (spec.md, data-model.md, contracts/brew_model-api.md).

## What is tested

| File | Spec story | Covers |
|---|---|---|
| `test_state.c` | US1 | state at every threshold (−1 s / 0 / +1 s), idle, far past spoiled, invalid thresholds |
| `test_countdown.c` | US2 | remaining seconds, next state, "N dk" rounding, 0–1000 stage progress, extremes |
| `test_format.c` | US3 | `MM:SS` / `H:MM:SS`, cap `99:59:59`, truncation, zero-length buffer |
| `test_validation.c` | US4 | defaults, limits, not increasing / out of range / not whole minutes, check order |
| `test_alert.c` | US5 | alert after a state change, stable state names |

## Prerequisites

- A host C compiler (GCC or Clang), CMake ≥ 3.16, Ninja.
- Windows: e.g. WinLibs MinGW-w64 (`winget install BrechtSanders.WinLibs.POSIX.UCRT`), which ships GCC, CMake and Ninja. Linux: `gcc cmake ninja-build`.

## Run (from the repository root)

```sh
cmake -S components/brew_model/test -B build-host -G Ninja
cmake --build build-host
ctest --test-dir build-host --output-on-failure
```

Expected: no compiler warnings (`-std=c11 -Wall -Wextra -Werror -pedantic`), the runner prints `N tests, 0 failures (0 failed checks)`, and `ctest` reports 100 % passed. Run the binary directly (`build-host/test_brew_model`) to see each failing check with file and line.

`build-host/` is git-ignored.

## Add a test

1. Write a `static void usN_short_name(void)` function in the matching group file, using `CHECK`, `CHECK_EQ_U32`, `CHECK_EQ_INT` or `CHECK_STR` from `test_runner.h`.
2. Register it in that file's `<group>_register()` with `TEST_REGISTER(usN_short_name);`.
3. Rebuild and run. Write the test first and see it fail before changing `brew_model.c` (constitution II).

A new group file also needs a `<group>_register()` call in `test_main.c` and an entry in `CMakeLists.txt`.
