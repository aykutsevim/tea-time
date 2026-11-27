---
description: "Task list for board bring-up and project skeleton (Slice 01)"
---

# Tasks: Board Bring-up and Project Skeleton (Slice 01)

**Input**: Design documents from `specs/002-board-bringup/`

**Prerequisites**: [plan.md](plan.md), [spec.md](spec.md), [research.md](research.md), [data-model.md](data-model.md), [contracts/board-api.md](contracts/board-api.md), [quickstart.md](quickstart.md)

**Tests**: No automated tests requested (no pure logic in this slice). Verification = `idf.py build` with zero app warnings + on-device checks from [quickstart.md](quickstart.md). Tasks marked **(device)** need the board connected and a human to observe the screen.

**Organization**: Phases follow spec priority: US1, US2, US5 (P1), then US3, US4 (P2).

**Ground rules for every task**
- Activate ESP-IDF 5.4.5 before any `idf.py` call (one PowerShell call):
  `$env:IDF_TOOLS_PATH='D:\Prog\Espressif'; $env:PATH='D:\Prog\Espressif\tools\idf-python\3.11.2;'+$env:PATH; . D:\esp-idf-v5.4\export.ps1 *> $null`
- Port, don't rewrite: start from the files in `docs/legacy/board_bringup/` (constitution IV, R1). Never edit `managed_components/`.
- `-Wall -Wextra -Werror` on `main` and `board` only; never add `-Wno-format` or global `-Wno-*` options (R9).
- Every `lv_*` call outside the LVGL task is wrapped in the LVGL lock (constitution III).
- Mark diagnostic code with `/* DIAG: remove in slice 03 */`.

## Format: `[ID] [P?] [Story] Description`

- **[P]**: Can run in parallel (different files, no dependencies on incomplete tasks)
- **[Story]**: US1â€“US5 from spec.md

---

## Phase 1: Setup (Project skeleton)

**Purpose**: An empty ESP-IDF project that configures for esp32s3 with the right flash, partitions and options.

- [X] T001 Ask the user to confirm: commit `.specify/memory/constitution.md` on `main` ("docs: ratify constitution v1.0.0"), then create and switch to branch `002-board-bringup`. Stop if not confirmed.
- [X] T002 [P] Create root `CMakeLists.txt`: `cmake_minimum_required(VERSION 3.16)`, `set(PROJECT_VER "0.1.0")`, `include($ENV{IDF_PATH}/tools/cmake/project.cmake)`, `project(tea_timer)`; no global compile options (legacy `-Wno-attributes` dropped, R9)
- [X] T003 [P] Create `partitions.csv` exactly as `docs/design/technical-spec.md Â§8` / [data-model.md](data-model.md) PartitionLayout (nvs, otadata, phy_init, ota_0, ota_1, storage)
- [X] T004 [P] Create `sdkconfig.defaults` per [research.md](research.md) R4: start from `docs/legacy/board_bringup/sdkconfig.defaults`, remove the demo/tea-timer/perf-monitor/8MB lines, add FLASHSIZE_16MB, SPIRAM_FETCH_INSTRUCTIONS, COMPILER_OPTIMIZATION_PERF, custom partition table (`partitions.csv`), LV_FONT_MONTSERRAT_14, I2C_SUPPRESS_DEPRECATE_WARN, SPIRAM_MEMTEST=n, BOOTLOADER_LOG_LEVEL_WARN, ESP_CONSOLE_UART_DEFAULT; keep the 80 MHz flash/PSRAM, CPU, cache, LVGL memory/font lines; use the legacy `CONFIG_EXAMPLE_LVGL_PORT_TASK_CORE=1` and `CONFIG_EXAMPLE_LVGL_PORT_AVOID_TEAR_ENABLE=y` names for now (renamed in T026)
- [X] T005 [P] Create `main/CMakeLists.txt`: `idf_component_register(SRCS "main.c" REQUIRES board nvs_flash esp_netif esp_event esp_timer esp_app_format)` then `target_compile_options(${COMPONENT_LIB} PRIVATE -Wall -Wextra -Werror)`
- [X] T006 Verify `.gitignore` already ignores `build/`, `sdkconfig`, `sdkconfig.old`, `managed_components/` and does not ignore `dependencies.lock`

**Checkpoint**: files exist; nothing builds yet (no `board` component).

---

## Phase 2: Foundational (Port as-is, step 1)

**Purpose**: The legacy display/touch/LVGL code compiles in `components/board` with minimal edits, and `board_init()` brings the panel up. Blocks every story.

- [X] T007 Create `components/board/idf_component.yml`: `dependencies: { idf: ">=5.4.0", lvgl/lvgl: { version: "~8.4.0", public: true }, espressif/esp_lcd_touch_gt911: "^1" }` (R3)
- [X] T008 Copy `docs/legacy/board_bringup/Kconfig.projbuild` to `components/board/Kconfig`; change only the top menu title from "Example Configuration" to "Board" (symbols unchanged, R5)
- [X] T009 [P] Copy `docs/legacy/board_bringup/lvgl_port.c` and `lvgl_port.h` to `components/board/lvgl_port.c` and `components/board/lvgl_port.h` as-is; only T014 (minimal warning fixes), T019 (NULL touch guard) and T026 (Kconfig rename) may change them later
- [X] T010 [P] Copy `docs/legacy/board_bringup/waveshare_rgb_lcd_port.c` â†’ `components/board/board_lcd.c` and `waveshare_rgb_lcd_port.h` â†’ `components/board/board_lcd_priv.h`; minimal compile edits only: remove `#include "lv_demos.h"`, remove `example_lvgl_demo_ui()` and its chart helpers (`draw_event_cb`, `add_data`), move `static const char *TAG` from the header into `board_lcd.c` as `"board"` (B12), keep everything else (init order, timings, CH422G bytes)
- [X] T011 Create `components/board/include/board.h` with the step-1 public API: `esp_err_t board_init(void)` (wraps the legacy `waveshare_esp32_s3_rgb_lcd_init()`), `bool board_lvgl_lock(int timeout_ms)`, `void board_lvgl_unlock(void)` (wrap `lvgl_port_lock/unlock`), `BOARD_LCD_H_RES 800`, `BOARD_LCD_V_RES 480`; implement the wrappers at the end of `components/board/board_lcd.c`
- [X] T012 Create `components/board/CMakeLists.txt`: `idf_component_register(SRCS "board_lcd.c" "lvgl_port.c" INCLUDE_DIRS "include" PRIV_INCLUDE_DIRS "." REQUIRES esp_lcd PRIV_REQUIRES driver esp_timer)` and `target_compile_options(${COMPONENT_LIB} PRIVATE -Wall -Wextra -Werror)`. Do not list the registry components in REQUIRES: the component manager adds the `idf_component.yml` dependencies automatically (LVGL as public, so `main` can include `lvgl.h`)
- [X] T013 Create minimal `main/main.c`: `TAG "main"`; `nvs_flash_init()` with erase-and-retry on `ESP_ERR_NVS_NO_FREE_PAGES` / `ESP_ERR_NVS_NEW_VERSION_FOUND`; `esp_event_loop_create_default()`; `esp_netif_init()`; call `board_init()` and log (not abort) a non-`ESP_OK` result, so a partial init still shows the screen (T019, T035)
- [X] T014 Run `idf.py set-target esp32s3` then `idf.py build`; fix every warning/error in `main/` and `components/board/` with the smallest change (e.g. `(void)arg;` for unused parameters, `static` for file-local functions, `PRIu32` formats); never touch `managed_components/`
- [X] T015 Confirm `dependencies.lock` was generated at the repo root with `lvgl/lvgl` 8.4.x and `espressif/esp_lcd_touch_gt911` 1.x and no absolute paths

**Checkpoint**: `idf.py build` succeeds with zero warnings in app components.

---

## Phase 3: User Story 1 â€” Screen comes up clean (Priority: P1) ðŸŽ¯ MVP

**Goal**: "Tea Timer" + version within 2 s of power-on, stable picture (FR-001, FR-002, FR-014, AC-28).

**Independent Test**: [quickstart.md](quickstart.md) Â§2 and Â§3.1 â€” log shows first-frame time and 16 MB flash; 10 stopwatch power cycles < 2 s; 5 min stable picture.

- [X] T016 [US1] In `main/main.c` add `create_placeholder_screen()` called under `board_lvgl_lock(-1)`: light background, title label "Tea Timer" (Montserrat 24, centred near top), version label from `esp_app_get_description()->version` (Montserrat 16) below it
- [X] T017 [US1] In `main/main.c` log `"board_init done at %" PRId64 " ms"` right after `board_init()` returns (contract G2), then, still under the lock and after creating the screen, call `lv_refr_now(NULL)` and log `ESP_LOGI(TAG, "first frame at %" PRId64 " ms", esp_timer_get_time() / 1000)` (R6)
- [X] T018 [US1] In `main/main.c` log at start, from the app (the bootloader is at WARN level, R4, so its own flash/partition lines are hidden): the flash size (`esp_flash_get_size(NULL, &size)` â†’ `"flash size: %" PRIu32 " MB"`), every partition (iterate `esp_partition_find(ESP_PARTITION_TYPE_ANY, ESP_PARTITION_SUBTYPE_ANY, NULL)` â†’ `"partition %s type %d sub %d offset 0x%" PRIx32 " size 0x%" PRIx32`), and the running partition label (`esp_ota_get_running_partition()`); add `spi_flash` and `app_update` to `main` REQUIRES in `main/CMakeLists.txt`
- [X] T019 [US1] In `components/board/board_lcd.c` make a touch-controller init failure non-fatal: replace the `ESP_ERROR_CHECK` around GT911 creation with an error log and pass `NULL` touch handle to `lvgl_port_init` (verify `lvgl_port_init` skips indev registration when `tp_handle == NULL`; add that guard in `components/board/lvgl_port.c` if missing) (spec edge case, contract `board_init`)
- [X] T020 [US1] Build, then **(device)** `idf.py -p <PORT> flash monitor`; check quickstart Â§2 (16 MB, partitions, first-frame log, screen content) and Â§3.1 (5 min stable); stopwatch 10 power cycles; optionally one power cycle from a USB power bank with no host (spec edge case); note results
- [X] T021 [US1] Commit "board: port legacy display/touch/LVGL bring-up (step 1)" â€” includes `dependencies.lock`

**Checkpoint**: MVP â€” the board shows a clean placeholder screen within budget.

---

## Phase 4: User Story 2 â€” Touch works across the screen (Priority: P1)

**Goal**: Touch readout proves full-area accurate touch (FR-003, FR-004).

**Independent Test**: [quickstart.md](quickstart.md) Â§3.2â€“3.3 â€” corners and centre within 20 px; continuous drag follows without tearing.

- [X] T022 [US2] In `main/main.c` add a touch readout label (Montserrat 20, bottom-left) and register `LV_EVENT_PRESSING` and `LV_EVENT_RELEASED` callbacks on the active screen (make the screen clickable): on PRESSING read `lv_indev_get_point(lv_indev_get_act(), &p)` and set `"x=%d y=%d"` only if the point changed; on RELEASED append " (released)"; mark `/* DIAG: remove in slice 03 */`
- [X] T023 [US2] Build, **(device)** flash, run quickstart Â§3.2 (1 min drag) and Â§3.3 (4 corners + centre within 20 px); note results

**Checkpoint**: touch verified on the step-1 port.

---

## Phase 5: User Story 5 â€” Portable, clean build (Priority: P1)

**Goal**: The step-2 refactor: clean `board_` API, per-file tags, consistent Kconfig, portable build (FR-008, FR-009, FR-011, FR-013, B11, B12).

**Independent Test**: [quickstart.md](quickstart.md) Â§1 and Â§5 â€” fresh clone builds with zero app warnings; lock file clean; no demo symbols in the map file.

- [X] T024 [US5] In `components/board/board_lcd.c` rename legacy symbols: `waveshare_esp32_s3_rgb_lcd_init` â†’ `static board_lcd_init`, `waveshare_esp32_s3_touch_reset` â†’ `static board_touch_reset`, `i2c_master_init` â†’ `static board_i2c_init`, `gpio_init` â†’ `static board_gpio_init`, `example_lvgl_lock/unlock` declarations removed (the `board_lvgl_*` wrappers stay public), `wavesahre_rgb_lcd_bl_on/off` removed (replaced in T030); `EXAMPLE_*` macros â†’ `BOARD_*` in `components/board/board_lcd_priv.h`
- [X] T025 [US5] Make `board_init()` in `components/board/board_lcd.c` the single public entry (calls `board_lcd_init`), returning `esp_err_t` instead of aborting where the legacy code used `ESP_ERROR_CHECK` on recoverable steps; keep `ESP_ERROR_CHECK` only where the device cannot continue (panel creation)
- [X] T026 [US5] Rename Kconfig symbols in `components/board/Kconfig` from `EXAMPLE_LVGL_PORT_*` / `EXAMPLE_LCD_RGB_BOUNCE_BUFFER_HEIGHT` to `BOARD_LVGL_PORT_*` / `BOARD_LCD_RGB_BOUNCE_BUFFER_HEIGHT` (table in [data-model.md](data-model.md) BoardConfig); update every `CONFIG_EXAMPLE_*` use in `components/board/lvgl_port.h`, `components/board/lvgl_port.c`, `components/board/board_lcd_priv.h`, and the two lines in `sdkconfig.defaults`
- [X] T027 [US5] Delete the local `sdkconfig`, run `idf.py fullclean` and `idf.py build`; confirm zero warnings in `main/` and `components/board/` and that the generated `sdkconfig` contains `CONFIG_BOARD_LVGL_PORT_TASK_CORE=1` and `CONFIG_BOARD_LVGL_PORT_AVOID_TEAR_MODE=3`
- [X] T028 [US5] Check quickstart Â§5.2â€“5.3: `dependencies.lock` has no absolute paths; search `build/tea_timer.map` for `lv_demo` â†’ no matches
- [ ] T029 [US5] Clean-clone build check (quickstart Â§5.1): `git clone` the branch into the scratchpad directory, activate IDF, `idf.py build`; record time and warning count; delete the clone afterwards. This stands in for SC-004's "second machine" (it proves no absolute paths and no local edits); record in the results that a build on a second PC is still an open manual check

**Checkpoint**: clean API and portable build; display/touch re-verified in T034.

---

## Phase 6: User Story 3 â€” Backlight switchable by firmware (Priority: P2)

**Goal**: Shadow-byte CH422G API and backlight control (FR-005, FR-012, B14 part 1).

**Independent Test**: [quickstart.md](quickstart.md) Â§3.4 â€” Backlight test button turns the screen off and back on after ~3 s.

- [X] T030 [US3] Create `components/board/include/board_exio.h` and `components/board/board_exio.c` per [contracts/board-api.md](contracts/board-api.md): `board_exio_bit_t` enum, static shadow byte, static mutex (`xSemaphoreCreateMutex`), `board_exio_init()` (private: CH422G output mode `0x24`â†`0x01`), `board_exio_set(bit, level)` (lock, read-modify-write, one write of the byte to `0x38`, unlock), `board_exio_get()`, `board_exio_state()`; TAG `"board_exio"`; add `board_exio.c` to SRCS in `components/board/CMakeLists.txt`
- [X] T031 [US3] Replace the magic-byte writes in `components/board/board_lcd.c` `board_touch_reset()` with `board_exio_*` calls, keeping the legacy sequence (R7): output mode â†’ DISP=1, LCD_RST=1, TP_RST=0 (legacy also had USB_SEL=1, SD_CS=0 at this point; set them in T035) â†’ GPIO4 low â†’ delay â†’ TP_RST=1 â†’ delay
- [X] T032 [US3] Add `esp_err_t board_backlight_set(bool on)` to `components/board/include/board.h` and implement in `components/board/board_lcd.c` as `board_exio_set(BOARD_EXIO_DISP, on)`
- [X] T033 [US3] In `main/main.c` add a "Backlight test" button (bottom-right, â‰¥ 180Ã—56): on click `board_backlight_set(false)` and create a one-shot 3 s `lv_timer` that calls `board_backlight_set(true)` and deletes itself (R8); mark DIAG
- [X] T034 [US3] Build, **(device)** flash; re-run quickstart Â§2â€“Â§3 (regression after the refactor) and Â§3.4 (backlight test); note results

**Checkpoint**: backlight works through the shadow-byte API; no regression.

---

## Phase 7: User Story 4 â€” Both USB-C ports usable (Priority: P2)

**Goal**: Final EXIO state `0x1E` â€” USB mode, SD deselected (FR-006, FR-007, B14 part 2, contract G1).

**Independent Test**: [quickstart.md](quickstart.md) Â§4 â€” PC detects the native port 3/3 times; log shows `EXIO state 0x1E`.

- [X] T035 [US4] In `components/board/board_lcd.c` set the final state explicitly at the end of `board_touch_reset()`: `SD_CS=1`, `USB_SEL=0`, then log `ESP_LOGI(TAG, "EXIO state 0x%02X", board_exio_state())`; if the state is not `0x1E`, `board_init()` logs an error and returns `ESP_ERR_INVALID_STATE` after finishing the rest of init (display still usable; `main.c` logs the error instead of aborting) â€” per [contracts/board-api.md](contracts/board-api.md) G1
- [X] T036 [US4] Build, **(device)** flash over the UART port (auto reset) **with the native USB-C port also plugged into the PC** (spec edge case: both work, flashing undisturbed); confirm the log line `EXIO state 0x1E`; then unplug/replug the native USB-C port 3 times and confirm a USB device appears each time (quickstart Â§4)
- [ ] T037 [US4] Commit "board: board_ API, CH422G shadow byte, USB mode (step 2)"

**Checkpoint**: all five stories verified.

---

## Phase 8: Polish & Cross-Cutting

- [ ] T038 [P] Add `components/board/README.md`: purpose, public API pointer to `include/board.h`, origin (`docs/legacy/board_bringup/`), what changed vs legacy (renames, B12, B14 shadow byte, final `0x1E`), Kconfig menu "Board"
- [ ] T039 [P] Update `CLAUDE.md` "Commands" with the ESP-IDF activation line used in this repo (IDF 5.4.x, `export.ps1`), without machine-specific paths beyond a placeholder `<IDF_PATH>`
- [ ] T040 Append "## Results (date)" to `specs/002-board-bringup/quickstart.md` with every check from Â§1â€“Â§5: PASS/FAIL, 10 boot times, corner offsets, USB attempts, clean-clone time
- [ ] T041 Run `powershell -ExecutionPolicy Bypass -File specs/001-handover-reorg/validate.ps1` (docs still consistent) and commit "slice 01: docs and results"; ask the user before merging `002-board-bringup` into `main`

---

## Dependencies & Execution Order

- **Setup (T001â€“T006)** â†’ **Foundational (T007â€“T015)** â†’ stories.
- **US1** first (MVP; T019 also hardens init). **US2** needs US1's screen. **US5** (refactor) after US1 + US2 are verified on the step-1 port (R1 bisect point = commit T021).
- **US3** needs US5's renamed `board_lcd.c`. **US4** needs US3's EXIO API.
- **Polish** after US4.

```
Setup â†’ Foundational â†’ US1 â†’ US2 â†’ US5 â†’ US3 â†’ US4 â†’ Polish
```

The order is linear by design: each step changes the same few files (`board_lcd.c`, `main.c`), and the two-step port needs a verified checkpoint before refactoring.

## Parallel Opportunities

- **Setup**: T002, T003, T004, T005 (separate files).
- **Foundational**: T009 and T010 (separate files).
- **Polish**: T038, T039.
- Device checks (T020, T023, T034, T036) can be batched into one flashing session if the user prefers, at the cost of a weaker bisect point.

## Implementation Strategy

- **MVP** = Setup + Foundational + US1 (commit T021): proven display on a clean project.
- Then US2 (touch), US5 (clean API + portable build), US3 (backlight via shadow byte), US4 (USB mode), Polish.
- Commits: T021 (step 1, known-good), T037 (step 2), T041 (docs/results). Each is flashable.
