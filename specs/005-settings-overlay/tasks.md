---
description: "Task list for settings persistence and on-device overlay (Slice 04)"
---

# Tasks: Settings Persistence and On-Device Overlay (Slice 04)

**Input**: Design documents from `specs/005-settings-overlay/`

**Prerequisites**: [plan.md](plan.md), [spec.md](spec.md), [research.md](research.md), [data-model.md](data-model.md), [contracts/settings-api.md](contracts/settings-api.md), [quickstart.md](quickstart.md)

**Tests**: No new host unit tests requested (`components/brew_model` is unchanged and its existing host test suite must stay green — AC-26). Verification is zero-warning `idf.py build` (AC-27), static Constitution checks, and on-device validation of AC-8, AC-9, AC-10 (device), AC-11, AC-12 (device), and AC-29 in [quickstart.md](quickstart.md). Tasks marked **(device)** require the Waveshare ESP32-S3-Touch-LCD-4.3 board.

**Organization**: Tasks are organized by user story in spec priority order: US1–US4 (P1), US5–US6 (P2). Shared scaffolding and the `components/settings` NVS core live in Setup and Foundational phases.

**Ground rules for every task**:
- Activate ESP-IDF 5.4.x before building/flashing (see `CLAUDE.md` Commands); flash over the UART port with native USB unplugged.
- Follow `docs/design/ui-spec.md` §3, §5, §6, §7 and [data-model.md](data-model.md) §5 for exact coordinates, sizes (`520×360` card, `≥48×48` touch targets), and Design B colours.
- Every `lv_*` call runs on the LVGL task or under `board_lvgl_lock()` (Constitution III). `SETTINGS_EVENT` handlers never touch LVGL — they only set `atomic_bool s_settings_dirty`.
- NVS writes happen ONLY on **Kaydet** / **Varsayılan**, never on boot, idle, or brewing, and every write logs an `ESP_LOGI(TAG, "NVS write ...")` line (Constitution V, NFR-3, AC-29).
- All user-visible Turkish strings live solely in `components/ui/ui_strings.c`, using only glyphs present in the committed fonts (ASCII `-`/`+`, no U+2212 or U+2013 — research R5).
- `-Wall -Wextra -Werror` on `settings`, `ui`, and `main`; `PRIu32`/`PRId64` format specifiers; one `static const char *TAG` per `.c` file that logs (Constitution VI).

## Format: `[ID] [P?] [Story] Description`

- **[P]**: Can run in parallel (different files, no dependencies on incomplete tasks)
- **[Story]**: User story from `spec.md` (`US1`–`US6`)

---

## Phase 1: Setup (Component Scaffolding & Build Wiring)

**Purpose**: Create the `settings` component skeleton, wire component dependencies, and remove the obsolete slice 03 fast-thresholds Kconfig override.

- [X] T001 [P] Create `components/settings/CMakeLists.txt` (`SRCS "settings.c"`, `INCLUDE_DIRS "include"`, `REQUIRES brew_model esp_event`, `PRIV_REQUIRES nvs_flash`, `-Wall -Wextra -Werror`) and public header `components/settings/include/settings.h` per [contracts/settings-api.md](contracts/settings-api.md) (`SETTINGS_CFG_VER`, `SETTINGS_EVENT`, `settings_event_id_t`, `settings_load`, `settings_get_thresholds`, `settings_set_thresholds`, `settings_reset_thresholds`, `settings_get_sound`, `settings_set_sound`)
- [X] T002 [P] Update `main/CMakeLists.txt` (`REQUIRES += settings`) and `components/ui/CMakeLists.txt` (`SRCS += "ui_settings_overlay.c"`, `REQUIRES += settings`, `PRIV_REQUIRES += esp_event`); create private header `components/ui/ui_settings_overlay.h` declaring `void ui_settings_overlay_open(void);`
- [X] T003 [P] Remove `CONFIG_TEA_FAST_THRESHOLDS` from `components/ui/Kconfig` (research R4: thresholds are now persisted in `components/settings`)

---

## Phase 2: Foundational (Blocking Prerequisites)

**Purpose**: Implement the thread-safe NVS settings service, application startup load order, overlay Turkish string table, and Design B modal styles.

**⚠️ CRITICAL**: No user story work can begin until this phase is complete.

- [X] T004 Implement `components/settings/settings.c` per [contracts/settings-api.md](contracts/settings-api.md) §1 and [data-model.md](data-model.md) §1–§2: `TAG "settings"`, `ESP_EVENT_DEFINE_BASE(SETTINGS_EVENT)`, statically allocated FreeRTOS mutex (`xSemaphoreCreateMutexStatic`), `settings_load()` opening NVS namespace `"teatimer"` with `NVS_READONLY` only (0 writes on missing/corrupt/`cfg_ver != 1`; loads 4 thresholds as an all-or-nothing group validated via `brew_thresholds_valid()` and `snd_en` independently under `cfg_ver == 1`), `settings_get_thresholds()`, `settings_set_thresholds()` (validate via `brew_thresholds_valid()` first → `NVS_READWRITE` → write `cfg_ver` + 4 keys + single `nvs_commit()` → `ESP_LOGI` write log → update memory under mutex → `esp_event_post(SETTINGS_EVENT, SETTINGS_EVENT_THRESHOLDS_CHANGED)` outside mutex), `settings_reset_thresholds()` (delegates to `settings_set_thresholds(&BREW_THRESHOLDS_DEFAULT)`, preserving `snd_en`), `settings_get_sound()`, and `settings_set_sound()` (`cfg_ver` + `snd_en` + single `nvs_commit()` + `ESP_LOGI` write log + `SETTINGS_EVENT_SOUND_CHANGED`)
- [X] T005 Update `main/main.c` to `#include "settings.h"` and call `ESP_ERROR_CHECK(settings_load());` after `esp_netif_init()` and before `board_init()` per [contracts/settings-api.md](contracts/settings-api.md) §4 and `docs/design/technical-spec.md §5`
- [X] T006 [P] Add all Slice 04 Turkish strings to `components/ui/ui_strings.h` and `components/ui/ui_strings.c` per [contracts/settings-api.md](contracts/settings-api.md) §3 (`UI_STR_SETTINGS_TITLE`, `ui_str_settings_row[4]`, `UI_STR_SETTINGS_MIN_FMT`, `UI_STR_SETTINGS_MINUS`, `UI_STR_SETTINGS_PLUS`, `UI_STR_SETTINGS_SOUND`, `UI_STR_SETTINGS_BTN_DEFAULT`, `UI_STR_SETTINGS_BTN_CANCEL`, `UI_STR_SETTINGS_BTN_SAVE`, `UI_STR_SETTINGS_ERR_ORDER`, `UI_STR_SETTINGS_ERR_RANGE`, `UI_STR_SETTINGS_ERR_WHOLE` — ASCII `"-"`/`"+"` and verified Turkish glyphs only, research R5)
- [X] T007 [P] Add shared overlay styles to `components/ui/ui_theme.h` and `components/ui/ui_theme.c`: backdrop (`#000000`, `LV_OPA_50`), modal card (`UI_COLOR_CARD`, radius 14, 1 px `UI_COLOR_LINE` border), spinner buttons (Design B outline/dark surface, radius 10), and switch indicator/knob colours (`UI_COLOR_OUTLINE` off, `UI_COLOR_OK` or state accent on, `UI_COLOR_TEXT_PRIMARY` knob)

**Checkpoint**: Foundation ready — `settings` persists and notifies cleanly, startup loads settings before UI, and all overlay strings and styles exist.

---

## Phase 3: User Story 1 — Edit brew intervals in the on-device overlay (Priority: P1) 🎯 MVP

**Goal**: Tapping the header gear icon opens a single centred `520×360` **"Demleme Süreleri"** modal overlay over a dimmed backdrop blocking main-screen touches, with four threshold rows (**Taze**, **Tam dem**, **Fazla demli**, **Zift**), `−`/`+` buttons (≥48×48 px, ±1 min tap, long-press auto-repeat switching to ±5 min after 2 s, clamped to bounds), **Kaydet** to save and close, and **İptal** to discard and close with zero NVS writes (FR-001, FR-002, FR-003, FR-006, FR-007, FR-014, FR-015).

**Independent Test**: [quickstart.md](quickstart.md) §3 rows 1, 2, 3, 5.

- [X] T008 [US1] Create `components/ui/ui_settings_overlay.c` implementing `ui_settings_overlay_open()` on `lv_layer_top()`: `TAG "ui_settings"`, file-static `s_backdrop` single-instance guard (FR-015), `800×480` clickable backdrop blocking background taps (FR-001), centred `520×360` modal card (`pad_hor 20`, `pad_ver 8`, `pad_row 2`, 1 px border → `478×342` content box, `340 px` content height) per [data-model.md](data-model.md) §5, title `"Demleme Süreleri"` (`font_dmsans_17sb`, `21 px`), working copy `s_work_thr` / `s_orig_thr` loaded from `settings_get_thresholds()`, four `48 px` rows (`Taze`, `Tam dem`, `Fazla demli`, `Zift` in `font_dmsans_15`, `52×48` `-` button, `88 px` `font_dmmono_14` `"%u dk"` value label, `52×48` `+` button), reserved `17 px` danger error label (`font_dmsans_14`), `48 px` action row with **İptal** (`104×48`) and **Kaydet** (`116×48`), and `close_overlay()` deleting `s_backdrop` and resetting `s_backdrop = NULL`
- [X] T009 [US1] In `components/ui/ui_settings_overlay.c`, implement spinner event handling (`LV_EVENT_PRESSED`, `LV_EVENT_SHORT_CLICKED`, `LV_EVENT_LONG_PRESSED`, `LV_EVENT_LONG_PRESSED_REPEAT` per research R7): store `esp_timer_get_time()` on press, adjust ±1 min on short click / initial long press, switch to ±5 min once held ≥ 2,000,000 µs, clamp to `[1, 600]` for `Taze` and `[1, 1440]` for rows 1–3 without wrapping, and update the row's `"%u dk"` label; implement **İptal** (close with 0 NVS writes) and **Kaydet** (call `settings_set_thresholds(&s_work_thr)` if thresholds changed, log `ESP_LOGI` when no settings changed and skip NVS write, then close)
- [X] T010 [US1] In `components/ui/ui_main.c`, attach a `gear_cb` (`LV_EVENT_CLICKED`, guarded with `#if CONFIG_TEA_UI_FORCE_STATE == 0` for consistency with `start_cb`/`reset_cb`) directly to the gear `icon_button()` inside `build_header()` calling `ui_settings_overlay_open()` (avoiding an unused file-static handle under `-Werror`)

**Checkpoint**: User Story 1 functional — gear icon opens the overlay, all four intervals can be edited with short tap and accelerated long-press, **Kaydet** persists and closes, **İptal** discards cleanly.

---

## Phase 4: User Story 2 — Reject invalid interval sets before saving (Priority: P1)

**Goal**: Live validation via `brew_thresholds_check()` disables **Kaydet** and shows a danger-red Turkish error line whenever ordering or range is invalid; fixing the set clears the error and re-enables **Kaydet**; invalid or partial sets are never saved (FR-004, FR-005, AC-10).

**Independent Test**: [quickstart.md](quickstart.md) §3 rows 4–5.

- [X] T011 [US2] In `components/ui/ui_settings_overlay.c`, add `update_validation()` called on overlay open and after every spinner adjustment: evaluate `brew_thresholds_check(&s_work_thr)`, map `BREW_THRESHOLDS_NOT_INCREASING` / `BREW_THRESHOLDS_OUT_OF_RANGE` / `BREW_THRESHOLDS_NOT_WHOLE_MINUTES` to `UI_STR_SETTINGS_ERR_*` in `UI_COLOR_DANGER` and add `LV_STATE_DISABLED` to **Kaydet** (plus `UI_COLOR_FAINT` disabled label colour), and on `BREW_THRESHOLDS_OK` clear error text to `""` and clear `LV_STATE_DISABLED`; guard the **Kaydet** callback with `brew_thresholds_valid(&s_work_thr)` so invalid sets never reach `settings_set_thresholds()`

**Checkpoint**: User Story 2 functional — AC-10 on-device validation prevents invalid saves and shows clear Turkish error feedback.

---

## Phase 5: User Story 3 — Persist saved settings across reboot and update the stage list (Priority: P1)

**Goal**: Main screen initializes `s_thr` from `settings_get_thresholds()`, subscribes to `SETTINGS_EVENT` via `atomic_bool s_settings_dirty`, refreshes stage list `+N dk` offsets within ≤250 ms via the 250 ms `lv_timer`, and preserves saved values across power cycles with zero boot writes (FR-006, FR-009, FR-012, AC-9, AC-29).

**Independent Test**: [quickstart.md](quickstart.md) §2 and §3 rows 6–7.

- [X] T012 [US3] In `components/ui/ui_main.c`, replace `static const brew_thresholds_t s_thr` and `#if CONFIG_TEA_FAST_THRESHOLDS` with mutable `static brew_thresholds_t s_thr` initialized via `settings_get_thresholds(&s_thr)` in `ui_main_create()` before `build_list()` and `ui_refresh(true)`
- [X] T013 [US3] In `components/ui/ui_main.c`, add `#include <stdatomic.h>`, `#include "esp_event.h"`, `#include "settings.h"`, and `static atomic_bool s_settings_dirty`; register `esp_event_handler_register(SETTINGS_EVENT, ESP_EVENT_ANY_ID, on_settings_event, NULL)` in `ui_main_create()` where `on_settings_event()` ONLY sets `atomic_store(&s_settings_dirty, true)` (Constitution III); in `refresh_timer_cb()` check `if (atomic_exchange(&s_settings_dirty, false))` to reload `settings_get_thresholds(&s_thr)` and call `ui_refresh(true)` so stage list `+N dk` offsets update within ≤250 ms

**Checkpoint**: User Story 3 functional — AC-9 stage list updates immediately and survives power cycles; zero boot writes.

---

## Phase 6: User Story 4 — Apply threshold changes live to a running brew (Priority: P1)

**Goal**: Saving or resetting thresholds while a brew runs re-evaluates brew state, chip, title, description, image, colours, ring arcs, marker, countdown, and stage list from existing `brew_timer` elapsed time within 1 s without restarting or resetting the timer (FR-010, AC-11).

**Independent Test**: [quickstart.md](quickstart.md) §3 rows 8–9.

- [X] T014 [US4] In `components/ui/ui_main.c`, extending `T013`'s `s_settings_dirty` refresh path, log reloaded thresholds at `ESP_LOGI` and verify `ui_refresh(true)` cleanly handles forward, backward, and multi-stage jumps during a running brew (`s_cache` invalidation updating `state`, `remaining_min`, `marker_deg`, `fill[]`, `role[]`, and non-current stage `+N dk` offsets against `s_thr` without calling `brew_timer_start()` or `brew_timer_reset()`)

**Checkpoint**: All P1 user stories (US1–US4) complete — full on-device editing, validation, persistence, and live re-evaluation.

---

## Phase 7: User Story 5 — Restore default intervals (Priority: P2)

**Goal**: Pressing **Varsayılan** restores `25 / 40 / 120 / 180` minutes in NVS, closes the overlay, updates the main screen and any running brew within 1 s, and leaves the saved sound preference unchanged (FR-008, AC-12).

**Independent Test**: [quickstart.md](quickstart.md) §3 row 10.

- [X] T015 [US5] In `components/ui/ui_settings_overlay.c`, add the **Varsayılan** button (`132×48`, `ui_style_btn_outline`) on the left of the action row with a flex-grow spacer before **İptal** and **Kaydet**, and attach its `LV_EVENT_CLICKED` callback to call `settings_reset_thresholds()` and `close_overlay()` (enabled regardless of validation state; does not call `settings_set_sound()`)

**Checkpoint**: User Story 5 functional — AC-12 one-tap default restore works and survives reboot.

---

## Phase 8: User Story 6 — Persist sound alert preference in the overlay (Priority: P2)

**Goal**: The overlay displays a **"Sesli uyarı"** on/off switch (≥48×48 touch target, default on, no Test button) persisted on **Kaydet** and discarded on **İptal** (FR-011).

**Independent Test**: [quickstart.md](quickstart.md) §3 rows 1, 6, 7, 10.

- [X] T016 [US6] In `components/ui/ui_settings_overlay.c`, add the `48 px` sound row between the error line and action row: `"Sesli uyarı"` label (`font_dmsans_15`, flex-grow) and `lv_switch` (`56×30`, `lv_obj_set_ext_click_area(sw, 10)` for `76×50` touch target, Test button omitted in slice 04); initialize `s_work_sound = s_orig_sound = settings_get_sound()`, set initial `LV_STATE_CHECKED` accordingly, track `LV_EVENT_VALUE_CHANGED`, and in the **Kaydet** callback call `settings_set_sound(s_work_sound)` if `s_work_sound != s_orig_sound`

**Checkpoint**: All 6 user stories implemented — overlay matches `docs/design/ui-spec.md §5` (minus slice 05 Test button).

---

## Phase 9: Polish, Build Gates & Device Validation

**Purpose**: Documentation, static Constitution checks, zero-warning build, host tests, and full hardware verification of AC-8, AC-9, AC-10 (device), AC-11, AC-12 (device), and AC-29.

- [X] T017 [P] Create `components/settings/README.md` documenting NVS namespace `"teatimer"`, active and reserved keys, mutex thread-safety, `SETTINGS_EVENT` flow, and flash-wear rule (NFR-3); update `components/ui/README.md` to document `ui_settings_overlay.c`, removal of `CONFIG_TEA_FAST_THRESHOLDS`, and `SETTINGS_EVENT` → `s_settings_dirty` refresh
- [X] T018 Run build and static checks ([quickstart.md](quickstart.md) §1): `idf.py build` with zero warnings in `main/`, `components/settings/`, `components/ui/`, `components/brew_timer/` (AC-27); run `brew_model` host tests (`cmake -S components/brew_model/test -B build-host; cmake --build build-host; ctest --test-dir build-host --output-on-failure`, AC-26); verify non-ASCII string literals appear only in `components/ui/ui_strings.c` (Constitution VI); verify zero `lv_*` calls in `components/settings/` or `on_settings_event()` (Constitution III); verify zero forbidden includes in `components/brew_model/` (Constitution II)
- [X] T019 **(device)** Flash and run the clean-flash boot check and all 11 acceptance checks in [quickstart.md](quickstart.md) §2–§3: boot defaults with 0 NVS writes & first frame < 2 s (SC-008), Turkish glyphs & touch targets (AC-8, SC-007), ±1/±5 min repeat & < 30 s edit (SC-002), invalid-set blocking & error line (AC-10, SC-003), save + stage list update + 3 power cycles (AC-9, SC-004), live forward & backward re-evaluation during running brew without timer reset (AC-11, SC-005), **Varsayılan** restore preserving sound flag (AC-12), and 10-minute idle + brewing log audit showing 0 NVS writes (AC-29, SC-006)
- [X] T020 Append `## Results (YYYY-MM-DD)` to `specs/005-settings-overlay/quickstart.md` with pass/fail and evidence for every row; run `powershell -ExecutionPolicy Bypass -File specs/001-handover-reorg/validate.ps1` if any `docs/` file was modified; ask the user before committing or merging `005-settings-overlay` into `main`

---

## Dependencies & Execution Order

### Phase Dependencies

- **Phase 1 (Setup, T001–T003)**: No dependencies — all three tasks run in parallel.
- **Phase 2 (Foundational, T004–T007)**: Depends on Phase 1 — BLOCKS all user stories. `T006` and `T007` run in parallel with `T004`–`T005`.
- **Phases 3–8 (User Stories, T008–T016)**: Depend on Phase 2.
  - `US1 (T008–T010)` → `US2 (T011)` → `US5 (T015)` → `US6 (T016)` edit `components/ui/ui_settings_overlay.c` sequentially.
  - `US3 (T012–T013)` → `US4 (T014)` edit `components/ui/ui_main.c` and can run in parallel with `US1`/`US2` once Phase 2 completes (only `T010` touches `ui_main.c` for the gear button).
- **Phase 9 (Polish & Validation, T017–T020)**: Depends on Phases 3–8 (`T017` can be drafted in parallel before `T018`–`T020`).

```text
Phase 1 (T001–T003)
   └─► Phase 2 (T004–T007)
          ├─► US1 (T008–T010) ─► US2 (T011) ─► US5 (T015) ─► US6 (T016)
          └─► US3 (T012–T013) ─► US4 (T014)
                                                 └─► Phase 9 (T017–T020)
```

### Parallel Opportunities

```text
# Phase 1 — run all 3 in parallel:
T001: components/settings/CMakeLists.txt + include/settings.h
T002: main/CMakeLists.txt + components/ui/CMakeLists.txt + ui_settings_overlay.h
T003: components/ui/Kconfig

# Phase 2 — run in parallel:
T004 → T005: components/settings/settings.c → main/main.c
T006: components/ui/ui_strings.h/.c
T007: components/ui/ui_theme.h/.c

# After Phase 2 — two independent file tracks:
Track A (overlay): T008 → T009 → T011 → T015 → T016 (components/ui/ui_settings_overlay.c)
Track B (main UI): T012 → T013 → T014 → T010        (components/ui/ui_main.c)
```

---

## Implementation Strategy

- **MVP (Setup + Foundational + US1–US4, T001–T014)**: Delivers all P1 stories — complete on-device interval editing, validation, NVS persistence across reboots, stage list updates, and live re-evaluation of running brews.
- **Complete Slice 04 (+ US5–US6 + Polish, T015–T020)**: Adds one-tap **Varsayılan** default restore, **Sesli uyarı** persistence (ahead of slice 05), documentation, build/static gates, and full hardware acceptance run.
- **Verification cadence**: Run `idf.py build` after Phase 2, after Phase 6 (P1 complete), and in Phase 9 (`T018`) before flashing for `T019`.
