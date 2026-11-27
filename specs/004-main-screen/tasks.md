---
description: "Task list for the main screen (Slice 03)"
---

# Tasks: Main Screen (Slice 03)

**Input**: Design documents from `specs/004-main-screen/`

**Prerequisites**: [plan.md](plan.md), [spec.md](spec.md), [research.md](research.md), [data-model.md](data-model.md), [contracts/ui-api.md](contracts/ui-api.md), [quickstart.md](quickstart.md)

**Tests**: No new automated tests requested (UI on hardware). `brew_model` host tests must stay green; verification is `idf.py build` with zero app warnings plus the on-device checks in [quickstart.md](quickstart.md). Tasks marked **(device)** need the board and a human watching the screen.

**Design**: Design B · Gece Ocağı (decisions D0, switched on 2026-11-27 after T014; tasks T003–T006, T009, T010, T012 reopened and rewritten).

**Organization**: Phases follow spec priority: US1, US2, US3 (P1), US4, US5 (P2), US6 (P3). All story work edits `components/ui/ui_main.c`, so story phases are sequential.

**Ground rules for every task**
- ESP-IDF activation (one PowerShell call): `$env:IDF_TOOLS_PATH='D:\Prog\Espressif'; $env:PATH='D:\Prog\Espressif\tools\idf-python\3.11.2;'+$env:PATH; . D:\esp-idf-v5.4\export.ps1 *> $null`
- Flash: `idf.py -p COM7 flash` with the **native USB port unplugged** (slice 01 known limitation); boot log via the scratchpad `bootlog.py` script or `idf.py monitor`.
- Visual values (coordinates, sizes, colours, fonts) come from `docs/design/ui-spec.md` §1, §2, §3; texts from `docs/product/functional-spec.md §2` and [contracts/ui-api.md](contracts/ui-api.md) string keys. Do not invent values.
- Every `lv_*` call runs in the LVGL task (callbacks, `lv_timer`) or inside `ui_main_create()` under `board_lvgl_lock` (constitution III). State/countdown/format only via `brew_model` (constitution II).
- No Turkish literal outside `components/ui/ui_strings.c`. `-Wall -Wextra -Werror` on `ui` and `brew_timer`. TAG only in `.c` files that log.

## Format: `[ID] [P?] [Story] Description`

- **[P]**: Can run in parallel (different files, no dependencies on incomplete tasks)
- **[Story]**: US1–US6 from spec.md

---

## Phase 1: Setup (Asset tooling and generated assets)

**Purpose**: Reproducible fonts and images, committed as `.c` files (research R1–R4).

- [X] T001 Ask the user to confirm: commit `specs/004-main-screen/` on `main`, then create and switch to branch `004-main-screen`; confirm internet access is available for the font downloads (T003). Stop if not confirmed.
- [X] T002 [P] Create `tools/package.json` (`"private": true`, `"type": "module"`, devDependencies pinned to exact versions: `lv_font_conv` 1.5.2, `pngjs` 7.0.0), run `npm install --prefix tools` to produce `tools/package-lock.json`; add `tools/node_modules/` to `.gitignore`
- [X] T003 [P] Download the OFL font sources into `tools/fonts/` from **pinned commits** (research R2, Design B): `DMSans-Regular.ttf`, `DMSans-SemiBold.ttf`, `DMSans-Bold.ttf` from `googlefonts/dm-fonts` commit `4412393b7d2de9fe7a92064c2dce9b5af5d7fd26` (`Sans/fonts/ttf/`), `DMMono-Medium.ttf` from `google/fonts` commit `986a8089ce76db1064d1baf745dcde8cde756f45` (`ofl/dmmono/`), plus `OFL-DMSans.txt` and `OFL-DMMono.txt`; remove the Design A fonts (Inter, Space Grotesk) and their licenses; rewrite `tools/fonts/SOURCES.md` with exact URLs, commits and SHA-256. If a download fails, stop and ask the user (fallback: Montserrat from LVGL)
- [X] T004 Update `tools/gen_fonts.mjs` to the research R2 table (10 fonts: `font_dmsans_12b`, `font_dmsans_14`, `font_dmsans_14b`, `font_dmsans_15`, `font_dmsans_17sb` (+ FontAwesome `0xF04B`), `font_dmsans_31b`, `font_dmmono_14`, `font_dmmono_40`, `font_dmmono_46`, `font_icons_20`): keep SHA-256 verification against `tools/fonts/SOURCES.md`, FontAwesome from `managed_components/lvgl__lvgl/scripts/built_in_font/`, portable command lines in the output header; delete stale `components/ui/fonts/font_inter_*.c` and `font_grotesk_*.c`; regenerate `components/ui/fonts/README.md`
- [X] T005 Update `tools/gen_images.mjs` (research R4, Design B): keep the border flood fill + soft edge + un-premultiply; add an area-average **downscale to 156×156** on premultiplied colour; drop the logo (no `img_logo.c`; delete the stale file); `--preview` composites on the state `halo` colours from ui-spec §3.1; regenerate `components/ui/images/README.md`
- [X] T006 Run `node tools/gen_fonts.mjs` and `node tools/gen_images.mjs`; check every font contains all Turkish glyphs of the TR range (no missing-glyph warnings); view the `--preview` images on the dark halo colours (no white fringe); run both generators again and confirm byte-identical output

**Checkpoint**: `components/ui/fonts/*.c` (7) and `components/ui/images/*.c` (5) exist with READMEs.

---

## Phase 2: Foundational (Components, screen skeleton)

**Purpose**: `brew_timer`, the `ui` component with strings/theme/assets, and a screen that shows the static idle layout. Blocks all stories.

- [X] T007 [P] Create `components/brew_timer/` per [contracts/ui-api.md](contracts/ui-api.md): `CMakeLists.txt` (`idf_component_register(SRCS "brew_timer.c" INCLUDE_DIRS "include" PRIV_REQUIRES esp_timer)` + `-Wall -Wextra -Werror`), `include/brew_timer.h`, `brew_timer.c` with a static `{bool running; int64_t start_us;}` guarded by a `portMUX_TYPE` critical section; `brew_timer_elapsed_s()` = `(esp_timer_get_time() - start_us) / 1000000` clamped to `UINT32_MAX`, 0 when idle; start/reset are no-ops in the wrong state
- [X] T008 [P] Create `components/ui/ui_strings.h` and `components/ui/ui_strings.c` with every key in [contracts/ui-api.md](contracts/ui-api.md) (state arrays indexed by `brew_state_t`, next/under-minute formats per state, idle hint, buttons with `LV_SYMBOL_PLAY`, elapsed suffix, header placeholders, footer stage names, "şu an", "+%u dk", "—", glyph test line); texts exactly as functional-spec §2, ui-spec §1–§2 and data-model; UTF-8 source
- [X] T009 [P] Create `components/ui/ui_theme.h` and `components/ui/ui_theme.c`: neutral tokens from ui-spec §3.2 (Design B dark palette), a `ui_state_colors_t {bar, dim, text, halo, btn_text}` table for the 6 states from ui-spec §3.1, chip colour (state `text`, SPOILED `danger`), and `ui_theme_init()` creating static styles (dark screen bg, header separator, halo circle, pill buttons with `LV_STATE_DISABLED` look: bg `outline`, text `faint`; Sıfırla outline style; arc track/indicator; list row; icon button)
- [X] T010 [P] Create `components/ui/ui_assets.h` declaring the 10 fonts and 4 images (contract), and `components/ui/Kconfig` with menu "Tea Timer UI": `TEA_FAST_THRESHOLDS`, `TEA_UI_FORCE_STATE` (int 0–6), `TEA_UI_ELAPSED_OFFSET_S` (int 0–359999), `TEA_UI_GLYPH_TEST`, `TEA_UI_PERF_LOG` (all default off/0, help texts from the contract)
- [X] T011 Create `components/ui/CMakeLists.txt`: SRCS `ui_main.c ui_strings.c ui_theme.c` plus `fonts/*.c` and `images/*.c` (explicit list), `INCLUDE_DIRS "include"`, `PRIV_INCLUDE_DIRS "."`, `REQUIRES board brew_model brew_timer`, `-Wall -Wextra -Werror` on the component lib; create `components/ui/include/ui.h` with `void ui_main_create(void);`
- [X] T012 Create `components/ui/ui_main.c` skeleton for **Design B** (ui-spec §1): `TAG "ui"`, file-static widget handles, static thresholds (`BREW_THRESHOLDS_DEFAULT_INIT` or 60/120/180/240 with `CONFIG_TEA_FAST_THRESHOLDS`, validated and logged), `ui_main_create()` that calls `ui_theme_init()` and builds at ui-spec §1 coordinates with IDLE content: **left column** — ring box (34, 63) 280×280 with 5 `lv_arc` (research R5: 260×260, width 12, background angles per stage, range 0–1000, knob removed, not clickable, track `dim` / indicator `bar` per stage), hidden 22 px marker, 180 px halo circle with 156 px `lv_img`, start button 166×56 (pill, `font_dmsans_17sb`, `UI_STR_BTN_START`) and Sıfırla 104×56 at y 365; **right column** (x 352–776) — header row: weekday label `font_dmsans_14` "Saat senkronize edilmedi", date label `font_dmsans_17sb` "--", clock `font_dmmono_40` "--:--" right-aligned at x 776, gear/sound/Wi-Fi icon buttons 56×56 (`font_icons_20`, boxes y 30–86) left of the clock, 1 px separator at y 86; chip row (warning icon hidden + label `font_dmsans_12b`, letter space 2), title `font_dmsans_31b`, description `font_dmsans_15` wrapped to 424 px, elapsed row (`font_dmmono_46` "00:00" + suffix `font_dmsans_14`), next line `font_dmsans_14`; **stage list** — 5 rows 424×25 (gap 2, radius 8, pad 0 10) bottom-aligned at y 456, each with dot 10×10 (border 2), name `font_dmsans_14`, offset `font_dmmono_14`, time `font_dmmono_14` in 50 px right-aligned; disable scrolling on all containers; first-frame log from `LV_EVENT_DRAW_POST_END` on the screen (once)
- [X] T013 Update `main/main.c`: remove the slice 01 touch readout, backlight test and placeholder screen code (FR-014, research R9); keep NVS/event loop/netif init, flash/partition logs and the `board_init` timing log; under `board_lvgl_lock(-1)` call `ui_main_create()`; update `main/CMakeLists.txt` REQUIRES to add `ui` (drop unused ones)
- [X] T014 Build (`idf.py build`), fix all app warnings; **(device)** flash and confirm the static idle layout appears (no behaviour yet), first-frame log present; photograph and compare with the design canvas idle state

**Checkpoint**: idle screen visible on the device with the final layout.

---

## Phase 3: User Story 1 — Start a brew (Priority: P1) 🎯 MVP

**Goal**: Start button begins a brew; state, image, chip, title, description, colours and elapsed update live (AC-1, AC-2).

**Independent Test**: [quickstart.md](quickstart.md) §3 rows "Boot" and "Tap start".

- [X] T015 [US1] In `components/ui/ui_main.c` implement the refresh function `ui_refresh(bool force)` and a 250 ms `lv_timer` calling it: read `brew_timer_running()`/`brew_timer_elapsed_s()`, compute state via `brew_state_for()`; maintain the RefreshCache from data-model (initialised to impossible values); on state change update image source, halo colour, chip text/colour (SPOILED: `danger` + show warning icon), title text/colour (state `text`), description, start button bg (`bar`) and text colour (state button-text), elapsed colour (`text_primary` running / `faint` idle); on displayed-second change update elapsed text via `brew_format_elapsed()` (idle → "00:00")
- [X] T016 [US1] In `components/ui/ui_main.c` add the start button `LV_EVENT_CLICKED` handler: if not running → `brew_timer_start()` then `ui_refresh(true)`; button enablement in the refresh: start enabled only when idle, Sıfırla enabled only when running (`lv_obj_add_state/clear_state(LV_STATE_DISABLED)`), updated only on running-flag change
- [X] T017 [US1] Build, **(device)** flash with `CONFIG_TEA_FAST_THRESHOLDS=y` (local `sdkconfig` via `idf.py menuconfig`); verify AC-1 (idle screen) and AC-2 (start, counting at 1 Hz, button states); note results

**Checkpoint**: MVP — a brew can be started and is shown live.

---

## Phase 4: User Story 2 — State at a glance (Priority: P1)

**Goal**: Next line, stage bar, all six states correct incl. SPOILED and hours format (AC-3, AC-4, AC-5, AC-7).

**Independent Test**: [quickstart.md](quickstart.md) §3 rows t = 60/120/180/240 s, last minute, keep running.

- [X] T018 [US2] In `components/ui/ui_main.c` implement the next line and the current-stage ring progress in `ui_refresh()`: idle → `UI_STR_IDLE_HINT`; running non-SPOILED → `brew_time_to_next()` + `brew_remaining_minutes_ceil()` → `ui_str_next_fmt[state]` or `ui_str_next_under_minute[state]` when 0; SPOILED → `UI_STR_NEXT_SPOILED`; current stage arc value = `brew_stage_progress_permille()`, marker positioned at `marker_angle` (data-model) and shown while running, border colour = state `bar`; update the text only when minutes or state change, arc/marker only when permille changes
- [X] T019 [US2] In `components/ui/ui_main.c` implement `CONFIG_TEA_UI_FORCE_STATE` (research R8): when 1–6, the refresh uses `running = (n != 1)` and a sample elapsed in the middle of that state for the active thresholds instead of `brew_timer`; ignore button presses in that mode. Also implement `CONFIG_TEA_UI_ELAPSED_OFFSET_S`: when running, add the offset to `brew_timer_elapsed_s()` (saturating at `UINT32_MAX`) before every model call, so AC-5 can be checked in seconds (e.g. 3590 → 1:00:00 after 10 s)
- [X] T020 [US2] Build, **(device)** flash with fast thresholds; run a full brew to SPOILED and verify AC-3 (each threshold ± 1 s: chip, title, description, colours, image), AC-4 (next text, "1 dk'dan az" in the last minute, bar; SPOILED "—"), AC-7 (keeps counting); verify AC-5 (59:59 → 1:00:00) with a build using `CONFIG_TEA_UI_ELAPSED_OFFSET_S=3590` (start a brew, watch 59:59 → 1:00:00 after ~10 s; with fast thresholds the state is SPOILED, which is fine for AC-5) — then set the offset back to 0; photograph all six states (FORCE_STATE builds) for SC-004

---

## Phase 5: User Story 3 — Reset (Priority: P1)

**Goal**: Sıfırla returns to idle within 1 s (AC-6).

**Independent Test**: [quickstart.md](quickstart.md) §3 row "Sıfırla".

- [X] T021 [US3] In `components/ui/ui_main.c` add the Sıfırla `LV_EVENT_CLICKED` handler: if running → `brew_timer_reset()` then `ui_refresh(true)` (all idle values repainted: image, chip, texts, colours, "00:00", bar hidden, idle hint, buttons)
- [X] T022 [US3] Build, **(device)** verify AC-6 from BREWING and from SPOILED, a new start after reset begins at 00:00, rapid double taps cause exactly one transition, and a reset tapped right at a threshold second (e.g. t = 60 s on fast thresholds) ends in the full idle state, never a mixed state (spec edge cases)

---

## Phase 6: User Story 4 — Turkish text (Priority: P2)

**Goal**: All glyphs render (AC-8).

**Independent Test**: inspect all six states; glyph test line.

- [X] T023 [US4] In `components/ui/ui_main.c` add the `CONFIG_TEA_UI_GLYPH_TEST` label (`UI_STR_GLYPH_TEST` in every DM Sans font and in `font_dmmono_14`) placed over the stage list
- [X] T024 [US4] **(device)** build with `CONFIG_TEA_UI_GLYPH_TEST=y`, verify no boxes in any font; walk all six states (fast brew) and check every text incl. "DEMLENİYOR", "Artık İçme!", "Hâlâ güzel, içilir!", "Sıfırla" (AC-8); turn the option off again

---

## Phase 7: User Story 5 — Ring and stage list (Priority: P2)

**Goal**: Ring arcs and the 5-row stage list per data-model Stage rules (D8).

**Independent Test**: [quickstart.md](quickstart.md) §3 rows "Boot" (ring and list), t = 240 s (ring full, Zift current).

- [X] T025 [US5] In `components/ui/ui_main.c` implement ring + stage list refresh (data-model Stage rules): per stage compute role (done/current/future) and fill (0–1000) from elapsed and thresholds (stage 4 open-ended: current ⇒ 1000); arc value = fill; list row: dot filled (bg `bar`) when done/current else hollow, name font/colour per role (current `font_dmsans_14b` + state `text`; done `text_done`; future `muted`), row bg `row_hi` for current, offset `UI_STR_NOW` ("şimdi") when current else `"+%u dk"`, time `UI_STR_NO_TIME` with colour per role; set offsets once at create; update each widget only on change (cache `stage_fill[5]`, `stage_role[5]`)
- [X] T026 [US5] **(device)** verify US5 acceptance scenarios 1–3 (idle all empty with +0/+1/+2/+3/+4 dk on fast thresholds; running done/current/future; SPOILED all full, Zift current)

---

## Phase 8: User Story 6 — Header row (Priority: P3)

**Goal**: Header row placeholders with final look; gear/sound/Wi-Fi inert; no logo (D2, D3, D11).

**Independent Test**: inspect header; tap each icon.

- [X] T027 [US6] In `components/ui/ui_main.c` finish the header row: no logo (D2); gear (`LV_SYMBOL_SETTINGS`, `text_secondary`), sound (`LV_SYMBOL_VOLUME_MAX`, `text_secondary`, sound on by default) and Wi-Fi (`LV_SYMBOL_WIFI`, `muted` = "not configured" look) as 56×56 transparent touch areas with no state-changing handlers; weekday line "Saat senkronize edilmedi", date "--", clock "--:--"
- [X] T028 [US6] **(device)** verify US6 scenarios: no logo, weekday/date/clock placeholders, tapping each icon does nothing and does not affect a running brew; measure touch targets (≥ 48×48, icons ≥ 56×56) for SC-007

---

## Phase 9: Polish & Cross-Cutting

- [X] T029 [P] In `components/ui/ui_main.c` implement `CONFIG_TEA_UI_PERF_LOG`: time `ui_refresh()` with `esp_timer_get_time()`, keep max/sum/count, log once per minute `"refresh max %" PRId64 " us avg %" PRId64 " us"`
- [X] T030 [P] Create `components/ui/README.md`: structure, how state flows (brew_timer → brew_model → refresh cache → widgets), Kconfig options, how to regenerate assets (`tools/`), string rule
- [X] T031 Checks: `idf.py build` zero warnings in `main/`, `components/ui/`, `components/brew_timer/`; `brew_model` host tests green (`cmake --build build-host; ctest --test-dir build-host`); search for string literals containing non-ASCII characters in all app sources matches only `ui_strings.c` (comments excluded); `main/main.c` has no slice 01 diagnostics
- [X] T032 **(device)** Responsiveness and timing (quickstart §5, SC-002, SC-003, SC-006): `CONFIG_TEA_UI_PERF_LOG=y` run (max ≪ 33 ms), 10-minute elapsed vs stopwatch (exactly 600 s), first-frame log + bootloader < 2 s, no visible flicker; readability check SC-008: a person 3 m from the screen names the current state correctly in ≥ 9 of 10 trials across the six states (FORCE_STATE builds or a live fast brew), recorded in the results; reset local `sdkconfig` debug options afterwards
- [X] T033 Append "## Results (date)" to `specs/004-main-screen/quickstart.md`: every quickstart row PASS/FAIL, photos reference, perf numbers, boot time, which method was used for AC-5, deviations found during implementation
- [X] T034 Update `docs/slices/03-main-screen.md` only if implementation deviated from its prompts in a way later slices must know (e.g. font list); run `powershell -ExecutionPolicy Bypass -File specs/001-handover-reorg/validate.ps1`; commit on `004-main-screen`; ask the user before merging into `main`

---

## Dependencies & Execution Order

- **Setup (T001–T006)** → **Foundational (T007–T014)** → stories.
- Stories are sequential because they all edit `components/ui/ui_main.c`: **US1 → US2 → US3 → US4 → US5 → US6** (US2 needs US1's refresh; US3 needs the refresh's forced path).
- **Polish** after US6.

```
Setup → Foundational → US1 → US2 → US3 → US4 → US5 → US6 → Polish
```

## Parallel Opportunities

- **Setup**: T002 and T003 (different files); T004 and T005 can be written in parallel after T002 (different scripts).
- **Foundational**: T007, T008, T009, T010 (separate files/components) before T011–T014.
- **Polish**: T029 and T030.
- Device checks (T017, T020, T022, T024, T026, T028, T032) can be batched into fewer flashing sessions if preferred.

## Implementation Strategy

- **MVP** = Setup + Foundational + US1: the real screen on the device, start a brew and watch it live.
- Then US2 (all states + next line), US3 (reset) — the P1 product is complete after US3.
- Then US4 (glyph verification), US5 (ring + stage list), US6 (header row), Polish.
- Commits: after Phase 1 (tooling + generated assets), after US3 (P1 complete), and at the end (T034).
