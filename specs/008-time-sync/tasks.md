# Tasks: Internet Time Sync, Turkish Clock & Brew Resume (Slice 07)

**Input**: Design documents from `specs/008-time-sync/`
**Prerequisites**: `plan.md` (required), `spec.md` (required), `research.md`, `data-model.md`, `contracts/time-resume-api.md`, `quickstart.md`

**Tests**: Pure C11 brew-resume boundary arithmetic in `components/brew_model` follows mandatory TDD (write failing tests first → implement → green, Constitution II). On-device acceptance criteria (`AC-8`, `AC-20`, `AC-22`, `AC-23`, `AC-28`, `AC-29`, `D8`) are verified on hardware via `quickstart.md`.

**Organization**: Tasks are grouped by user story (`US1`–`US7`) from `spec.md` so each story is independently verifiable.

## Format: `[ID] [P?] [Story] Description`

- **[P]**: Can run in parallel (different files, no dependencies on incomplete tasks)
- **[Story]**: Which user story this task belongs to (`[US1]`–`[US7]`)
- Exact file paths are included in every task description.

---

## Phase 1: Setup (Shared Infrastructure)

**Purpose**: Configure dual SNTP servers, generate the small-seconds font reproducibly, and add Turkish calendar lookup tables.

- [X] T001 Update `sdkconfig.defaults` with `CONFIG_LWIP_SNTP_MAX_SERVERS=2` so both `pool.ntp.org` and `time.google.com` are active (`FR-16`, `research.md R1`)
- [X] T002 [P] Add `font_dmmono_16` (`DM Mono Medium 16`, `DIGITS`) to `tools/gen_fonts.mjs`, run `node tools/gen_fonts.mjs` to generate `components/ui/fonts/font_dmmono_16.c` and update `components/ui/fonts/README.md`, declare `font_dmmono_16` in `components/ui/ui_assets.h`, and add `"fonts/font_dmmono_16.c"` to `components/ui/CMakeLists.txt` (`research.md R5`, `Constitution VI`)
- [X] T003 [P] Add `ui_str_weekday[7]`, `ui_str_month[12]`, `UI_STR_DATE_FMT`, `UI_STR_CLOCK_HM_FMT`, and `UI_STR_CLOCK_SEC_FMT` to `components/ui/ui_strings.h` and `components/ui/ui_strings.c` (`contracts/time-resume-api.md §5`, `FR-2`, `FR-15`, `AC-8`)

---

## Phase 2: Foundational (Blocking Prerequisites)

**Purpose**: Pure host-tested brew-resume arithmetic, NVS persistence for `tz` & `brew_start`, and the Core-0 SNTP + TZ service.

**⚠️ CRITICAL**: No user story work can begin until this phase is complete.

- [X] T004 Write TDD host unit tests (red first) for `brew_resume_elapsed_s()` covering `saved <= 0`, `now < saved` (future), `elapsed == 0`, normal elapsed, `604800 s` (7-day boundary), `604801 s` (`7 d + 1 s`), and `NULL` output pointer in `components/brew_model/test/test_resume.c`, `components/brew_model/test/CMakeLists.txt`, and `components/brew_model/test/test_main.c` (`Constitution II`, `research.md R3`)
- [X] T005 Declare `BREW_RESUME_MAX_AGE_S` and `brew_resume_elapsed_s()` in `components/brew_model/include/brew_model.h`, implement pure C11 `brew_resume_elapsed_s()` in `components/brew_model/brew_model.c`, and run `cmake --build build-host` + `ctest --test-dir build-host` confirming red → green (`Constitution II`, `AC-26`)
- [X] T006 [P] Extend `components/settings/include/settings.h` and `components/settings/settings.c` with `SETTINGS_EVENT_TZ_CHANGED`, `SETTINGS_TZ_DEFAULT` (`"<+03>-3"`), `SETTINGS_TZ_MAX_LEN`, read-only NVS load of `tz` and `brew_start` (0 boot writes), `settings_get_tz()`, `settings_set_tz()`, `settings_get_brew_start()`, `settings_set_brew_start()`, and zero-write-when-absent `settings_clear_brew_start()` (`contracts/time-resume-api.md §2`, `FR-14`, `FR-17`, `NFR-3`, `AC-29`)
- [X] T007 Create `components/net/include/time_sync.h`, add `"time_sync.c"` + `REQUIRES settings` to `components/net/CMakeLists.txt`, and implement `components/net/time_sync.c` (`TIME_EVENT` base, `setenv("TZ")`/`tzset()` at boot and on `SETTINGS_EVENT_TZ_CHANGED` posting `TIME_EVENT_TZ_CHANGED`, single `esp_netif_sntp_init()` with `pool.ntp.org` + `time.google.com`, idempotent `NET_EVENT_GOT_IP` start/restart guarded by `s_sntp_started`, non-blocking `sync_cb` posting `TIME_EVENT_SYNCED`, `time_sync_is_valid()`, `time_sync_set_tz()`) (`contracts/time-resume-api.md §3`, `FR-16`, `FR-17`, `research.md R1–R2`)

**Checkpoint**: Host-tested resume math, NVS `tz`/`brew_start` APIs, and SNTP/TZ service are ready.

---

## Phase 3: User Story 1 & 2 - Unsynced Placeholders, Automatic SNTP Sync & 1 Hz Turkish Clock (Priority: P1) 🎯 MVP

**Goal**: Show unsynced header placeholders cleanly before sync (`FR-18`), sync automatically within 30 s of Wi-Fi IP (`FR-16`, `AC-20`), display local Turkish weekday/date + `HH:MM` with small `:SS` updated at 1 Hz without overlap or missing glyphs (`FR-15`, `AC-8`), and report live `time_synced`/`now` in `GET /api/status`.

**Independent Test**: Boot offline (verify `"Saat senkronize edilmedi"`, `"--"`, `"--:--"` and offline brewing); connect to internet Wi-Fi and verify local Turkish weekday/date and 1 Hz `HH:MM:SS` within 30 s plus `GET /api/status` ISO-8601 `now`.

- [X] T008 [US2] Wire `time_sync_start()` into `main/main.c` immediately after `settings_load()` (non-blocking, 0 NVS writes, applies TZ before UI starts, keeps boot `< 2 s`) (`FR-16`, `FR-17`, `NFR-2`, `AC-28`)
- [X] T009 [US1] Update `build_header()` in `components/ui/ui_main.c` with `48×56` (`ext_click_area = 4` → `56×64` touch targets) header icons at `x = 478, 526, 574`, and a right-aligned `LV_FLEX_FLOW_ROW` clock container (`x = 626`, `w = 150`) holding `s_clock` (`font_dmmono_40`) and `s_clock_sec` (`font_dmmono_16`, `UI_COLOR_MUTED`, hidden while unsynced), preserving unsynced placeholders (`"Saat senkronize edilmedi"`, `"--"`, `"--:--"`) (`FR-18`, `D3`, `D11`, `research.md R5`)
- [X] T010 [US2] Register `TIME_EVENT` atomic dirty flag in `components/ui/ui_main.c` and implement change-cached 1 Hz header Turkish weekday, date (`UI_STR_DATE_FMT`), and `HH:MM` + `:SS` clock updates in `refresh_timer_cb()` (touching widgets only when second/minute/day changes) (`FR-15`, `FR-16`, `AC-8`, `AC-20`, `research.md R6–R7`)
- [X] T011 [P] [US2] Update `handle_status_get()` in `components/web/web_server.c` to report `time_sync_is_valid()` for `"time_synced"` and local ISO-8601 `"YYYY-MM-DDTHH:MM:SS±HH:MM"` for `"now"` (or `null` when unsynced) (`FR-011`, `data-model.md §5`)

**Checkpoint**: Header transitions smoothly from unsynced placeholders to live 1 Hz Turkish date and clock within 30 s of IP assignment.

---

## Phase 4: User Story 3 - Persisted Time Zone Setting with Immediate Update (Priority: P1)

**Goal**: Updating the persisted POSIX time zone immediately updates the header weekday/date/clock and stage clock times within 1 second and survives reboots (`FR-17`).

**Independent Test**: Verify default `<+03>-3` gives Istanbul time with 0 boot writes; update via `time_sync_set_tz()` and verify immediate display refresh and reboot persistence.

- [X] T012 [US3] Handle `TIME_EVENT_TZ_CHANGED` (and `SETTINGS_EVENT_TZ_CHANGED`) in `components/ui/ui_main.c` by incrementing a TZ generation counter and invalidating cached date/clock/stage-time keys so the next 250 ms refresh redraws local time immediately (`FR-17`, `research.md R6`)

**Checkpoint**: Any TZ change applies across header and stage list within 1 second.

---

## Phase 5: User Story 4 & 5 - Synced Brew Power-Cut Resume & Unsynced Brew Non-Persistence (Priority: P1)

**Goal**: Persist `brew_start` once on synced Start, erase on Reset, resume silently with `elapsed = now − start` after power loss (`FR-14`, `FR-32`, `AC-22`), discard future/`> 7 d` timestamps, and perform 0 NVS writes / no resume when started unsynced (`AC-23`, `AC-29`).

**Independent Test**: Start synced brew → power-cycle after 5 min (+2 min off) → resumes at ~7 min with no beep/toast → Sıfırla + reboot stays IDLE; start unsynced brew → 0 NVS writes → reboot stays IDLE.

- [X] T013 [US4] Update `components/brew_timer/CMakeLists.txt` (`REQUIRES brew_model settings net`, `PRIV_REQUIRES esp_event`), `components/brew_timer/include/brew_timer.h` (`brew_timer_init()`, `brew_timer_start_epoch()`), and `components/brew_timer/brew_timer.c`: persist `brew_start` on Start ONLY when `time_sync_is_valid()` (0 writes when unsynced, `US5`), clear via `settings_clear_brew_start()` on Reset, resume silently (`s_resumed = true`) on the FIRST `TIME_EVENT_SYNCED` guarded by one-shot `s_boot_resume_done` (so hourly resyncs perform 0 NVS writes and never erase active synced brews), discard future/`> 7 d` or stale pre-reboot timestamps only when `s_running && s_start_epoch == 0`, and expose `brew_timer_start_epoch()` (deriving `now - elapsed` without NVS writes on late mid-brew sync) (`FR-14`, `FR-32`, `AC-22`, `AC-23`, `research.md R4`)
- [X] T014 [US4] Call `brew_timer_init()` in `main/main.c` right after `time_sync_start()` (still before UI starts, non-blocking) so `brew_timer` receives `TIME_EVENT_SYNCED` and `ui_main.c` + `ui_alerts.c` (`brew_timer_take_resumed()`) resume silently (`FR-14`, `FR-32`, `AC-22`)

**Checkpoint**: Synced brews survive power cuts silently; unsynced brews write nothing to NVS and never break across reboots.

---

## Phase 6: User Story 6 - Real Clock Times in Stage List (Priority: P2)

**Goal**: Display local 24-hour `HH:MM` start times in the 5-row stage list while brewing with a valid clock, updating on threshold or TZ edits, and showing `"—"` when idle or unsynced (`D8`, `docs/design/ui-spec.md §1.2`).

**Independent Test**: Confirm `"—"` while unsynced or idle; start synced brew and confirm all 5 rows show `start + threshold` (`HH:MM`); edit thresholds in overlay and confirm immediate recomputation; press **Sıfırla** and confirm return to `"—"`.

- [X] T015 [US6] Implement change-cached stage list clock times (`s_row_time[0..4]`) in `components/ui/ui_main.c` using `brew_timer_start_epoch()` + `localtime_r()` (`UI_STR_CLOCK_HM_FMT`) when running and `time_sync_is_valid()`, invalidating on threshold or TZ changes and showing `UI_STR_NO_TIME` (`"—"`) when idle or unsynced (`D8`, `data-model.md §4`)

**Checkpoint**: Stage list shows live local `HH:MM` schedule whenever a brew runs with a valid clock.

---

## Phase 7: User Story 7 - Quiet-Hours Activation Once Clock Is Valid (Priority: P3)

**Goal**: Unify the quiet-hours clock-validity check in `ui_alerts.c` with `time_sync_is_valid()` so quiet hours activate seamlessly once SNTP syncs (`FR-34`).

**Independent Test**: Verify `ui_alerts.c` compiles cleanly with `time_sync_is_valid()` and obeys quiet hours only when `time_sync_is_valid()` is true.

- [X] T016 [P] [US7] Replace the local `CLOCK_VALID_EPOCH` check in `components/ui/ui_alerts.c` with `time_sync_is_valid()` from `time_sync.h` (`FR-34`)

**Checkpoint**: Single source of truth for clock validity across `brew_timer`, `ui_main`, `ui_alerts`, and `web_server`.

---

## Phase 8: Polish & Cross-Cutting Concerns

**Purpose**: Documentation, host tests, zero-warning build, static Constitution audits, and on-device verification (`AC-8`, `AC-20`, `AC-22`, `AC-23`, `AC-26`–`AC-29`, `D8`).

- [X] T017 [P] Update component documentation in `components/settings/README.md`, `components/net/README.md`, and `components/ui/README.md` to cover `tz`/`brew_start` NVS keys, `time_sync`, 1 Hz Turkish header clock, and stage list clock times
- [X] T018 Run host unit tests (`cmake --build build-host` + `ctest --test-dir build-host --output-on-failure --verbose`), run `idf.py build` verifying zero compiler warnings across all app components, and run static Constitution audits (pure `brew_model`, zero `lv_*` outside `components/ui/`, zero non-ASCII UI literals outside `ui_strings.c`, untouched `components/board/` and `managed_components/`) (`AC-26`, `AC-27`, `AC-30`)
- [X] T019 Flash firmware on `COM7` and execute `specs/008-time-sync/quickstart.md` scenarios (`AC-8`, `AC-20`, `AC-22`, `AC-23`, `AC-28`, `AC-29`, `D8`), recording results in `specs/008-time-sync/quickstart.md`

---

## Dependencies & Execution Order

### Phase Dependencies

- **Phase 1 (Setup)**: Starts immediately (`T001`, `T002`, `T003` run in parallel).
- **Phase 2 (Foundational)**: Depends on Phase 1 (`T004` → `T005` strict TDD; `T006` parallel with `T004`/`T005`; `T007` depends on `T006`). **BLOCKS all user stories.**
- **Phase 3 (US1 & US2 - P1 🎯 MVP)**: Depends on Phase 2 (`T008`, `T009` → `T010`; `T011` parallel).
- **Phase 4 (US3 - P1)**: Depends on `T010` (`T012`).
- **Phase 5 (US4 & US5 - P1)**: Depends on `T005`, `T006`, `T007` (`T013` → `T014`).
- **Phase 6 (US6 - P2)**: Depends on `T010`, `T013` (`T015`).
- **Phase 7 (US7 - P3)**: Depends on `T007` (`T016` parallel with `T013`–`T015`).
- **Phase 8 (Polish)**: Depends on all stories complete (`T017` parallel; then `T018` → `T019`).

### Parallel Opportunities

```text
# Phase 1 parallel batch:
T001 sdkconfig.defaults
T002 tools/gen_fonts.mjs -> components/ui/fonts/font_dmmono_16.c + ui_assets.h + CMakeLists.txt
T003 components/ui/ui_strings.h + ui_strings.c

# Phase 2 parallel batch (TDD tests + settings):
T004 components/brew_model/test/test_resume.c
T006 components/settings/include/settings.h + settings.c

# Phase 3–7 parallel batch (after Foundational):
T011 components/web/web_server.c
T013 components/brew_timer/brew_timer.c/.h
T016 components/ui/ui_alerts.c
```

## Implementation Strategy

1. **Setup + TDD Core (`T001`–`T007`)**: Generate `font_dmmono_16`, add Turkish calendar strings, write failing `test_resume.c` → implement `brew_resume_elapsed_s()` → confirm `ctest` green, implement `settings` `tz`/`brew_start` and `net/time_sync`.
2. **Core Runtime & Web (`T008`, `T011`, `T013`, `T014`, `T016`)**: Wire `brew_timer` persistence/resume, `main.c` startup order, `web_server.c` ISO-8601 `now`, and `ui_alerts.c` clock-valid gate.
3. **UI Clock & Stage Schedule (`T009`, `T010`, `T012`, `T015`)**: Update header layout with `HH:MM` + small `:SS`, live 1 Hz Turkish weekday/date, TZ refresh, and real stage clock times.
4. **Verify (`T017`–`T019`)**: Docs, host tests, zero-warning build, static Constitution check, flash `COM7`, and run `quickstart.md` checks.
