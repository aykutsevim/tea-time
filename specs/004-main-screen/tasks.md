---
description: "Task list for the main screen (Slice 03)"
---

# Tasks: Main Screen (Slice 03)

**Input**: Design documents from `specs/004-main-screen/`

**Prerequisites**: [plan.md](plan.md), [spec.md](spec.md), [research.md](research.md), [data-model.md](data-model.md), [contracts/ui-api.md](contracts/ui-api.md), [quickstart.md](quickstart.md)

**Tests**: No new automated tests requested (UI on hardware). `brew_model` host tests must stay green; verification is `idf.py build` with zero app warnings plus the on-device checks in [quickstart.md](quickstart.md). Tasks marked **(device)** need the board and a human watching the screen.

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

- [ ] T001 Ask the user to confirm: commit `specs/004-main-screen/` on `main`, then create and switch to branch `004-main-screen`; confirm internet access is available for the font downloads (T003). Stop if not confirmed.
- [ ] T002 [P] Create `tools/package.json` (`"private": true`, `"type": "module"`, devDependencies pinned to exact versions: `lv_font_conv` 1.5.2, `pngjs` 7.0.0), run `npm install --prefix tools` to produce `tools/package-lock.json`; add `tools/node_modules/` to `.gitignore`
- [ ] T003 [P] Download the OFL font sources into `tools/fonts/` from **pinned releases** (research R2): `Inter-Regular.ttf` and `Inter-Bold.ttf` from the `rsms/inter` release tag **v4.1** zip (static TTFs), `SpaceGrotesk-SemiBold.ttf` from `floriankarsten/space-grotesk` release tag **2.0.0** (`fonts/ttf/static/`; if that tag does not exist, use the newest tag and record it), plus their license files (`tools/fonts/OFL-Inter.txt`, `tools/fonts/OFL-SpaceGrotesk.txt`); write `tools/fonts/SOURCES.md` with exact URL, tag and SHA-256 of each file. If a download fails, stop and ask the user (fallback per research R2: Montserrat from LVGL)
- [ ] T004 Create `tools/gen_fonts.mjs` (research R2 table): verify each TTF's SHA-256 against `tools/fonts/SOURCES.md`; locate `managed_components/lvgl__lvgl/scripts/built_in_font/FontAwesome5-Solid+Brands+Regular.woff` (fail with "run idf.py build first" if missing); for each of the 7 fonts run `tools/node_modules/.bin/lv_font_conv` with `--format lvgl --bpp 4 --no-compress --lv-include lvgl.h --size N --font <ttf> --range <ranges> [--font <woff> --range 0xF04B] -o components/ui/fonts/<symbol>.c --lv-font-name <symbol>`; write `components/ui/fonts/README.md` listing every exact command line, the sources and the TR range
- [ ] T005 Create `tools/gen_images.mjs` (research R4): read the 4 tea PNGs and `rdc_partner_s.png` from `assets/images/` with `pngjs`; tea images: border flood fill over pixels with `min(r,g,b) >= 235`, soft alpha `a = clamp((255 - min(r,g,b)) * 255 / 20, 0, 255)` and un-premultiply against white for filled pixels, `a = 255` elsewhere; logo: own alpha; emit LVGL v8 `lv_img_dsc_t` with `LV_IMG_CF_TRUE_COLOR_ALPHA`, bytes per pixel `[rgb565 & 0xFF, rgb565 >> 8, a]`, `const uint8_t ... LV_ATTRIBUTE_LARGE_CONST`, 16 bytes per line in hex, header comment with source file and generator; outputs `components/ui/images/img_tea_idle.c` (cay_demle), `img_tea_brewing.c` (cay_acik), `img_tea_ready.c` (cay_standart), `img_tea_spoiled.c` (cay_zift), `img_logo.c` (rdc_partner_s); write `components/ui/images/README.md` (symbol ↔ PNG ↔ format ↔ size table, regeneration command)
- [ ] T006 Run `node tools/gen_fonts.mjs` and `node tools/gen_images.mjs`; run both again and confirm `git status` shows no difference between the two runs (deterministic); check generated sizes against plan (fonts ≈ 120 KB of C arrays' binary data, images 5 files)

**Checkpoint**: `components/ui/fonts/*.c` (7) and `components/ui/images/*.c` (5) exist with READMEs.

---

## Phase 2: Foundational (Components, screen skeleton)

**Purpose**: `brew_timer`, the `ui` component with strings/theme/assets, and a screen that shows the static idle layout. Blocks all stories.

- [ ] T007 [P] Create `components/brew_timer/` per [contracts/ui-api.md](contracts/ui-api.md): `CMakeLists.txt` (`idf_component_register(SRCS "brew_timer.c" INCLUDE_DIRS "include" PRIV_REQUIRES esp_timer)` + `-Wall -Wextra -Werror`), `include/brew_timer.h`, `brew_timer.c` with a static `{bool running; int64_t start_us;}` guarded by a `portMUX_TYPE` critical section; `brew_timer_elapsed_s()` = `(esp_timer_get_time() - start_us) / 1000000` clamped to `UINT32_MAX`, 0 when idle; start/reset are no-ops in the wrong state
- [ ] T008 [P] Create `components/ui/ui_strings.h` and `components/ui/ui_strings.c` with every key in [contracts/ui-api.md](contracts/ui-api.md) (state arrays indexed by `brew_state_t`, next/under-minute formats per state, idle hint, buttons with `LV_SYMBOL_PLAY`, elapsed suffix, header placeholders, footer stage names, "şu an", "+%u dk", "—", glyph test line); texts exactly as functional-spec §2, ui-spec §1–§2 and data-model; UTF-8 source
- [ ] T009 [P] Create `components/ui/ui_theme.h` and `components/ui/ui_theme.c`: neutral tokens from ui-spec §3.2 as `lv_color_t` getters or `#define` hex values, a `ui_state_colors_t {bar, deep, soft}` table for the 6 states from ui-spec §3.1, title colour per D4 mapping, and `ui_theme_init()` creating static styles (screen bg, header border, card circle, chip, buttons primary/secondary incl. `LV_STATE_DISABLED` look, bars track/indicator)
- [ ] T010 [P] Create `components/ui/ui_assets.h` declaring the 7 fonts and 5 images (contract), and `components/ui/Kconfig` with menu "Tea Timer UI": `TEA_FAST_THRESHOLDS`, `TEA_UI_FORCE_STATE` (int 0–6), `TEA_UI_ELAPSED_OFFSET_S` (int 0–359999), `TEA_UI_GLYPH_TEST`, `TEA_UI_PERF_LOG`, `TEA_UI_WHITE_IMAGE_CIRCLE` (all default off/0, help texts from the contract)
- [ ] T011 Create `components/ui/CMakeLists.txt`: SRCS `ui_main.c ui_strings.c ui_theme.c` plus `fonts/*.c` and `images/*.c` (explicit list), `INCLUDE_DIRS "include"`, `PRIV_INCLUDE_DIRS "."`, `REQUIRES board brew_model brew_timer`, `-Wall -Wextra -Werror` on the component lib; create `components/ui/include/ui.h` with `void ui_main_create(void);`
- [ ] T012 Create `components/ui/ui_main.c` skeleton: `TAG "ui"`, file-static widget handles, static thresholds (`BREW_THRESHOLDS_DEFAULT_INIT` or 60/120/180/240 with `CONFIG_TEA_FAST_THRESHOLDS`, validated with `brew_thresholds_valid()` and logged), `ui_main_create()` that calls `ui_theme_init()` and builds all widgets at ui-spec §1 coordinates with IDLE content: header (logo `img_logo`, dot, date label "Saat senkronize edilmedi", 3 icon buttons 56×56 with `font_icons_20` glyphs, clock "--:--"), main area (240 px circle + `lv_img`, chip with dot + label, title `font_inter_34b`, description `font_inter_17` wrapped, elapsed `font_grotesk_56` + suffix `font_inter_14`, next-line bar 96×6 + label `font_inter_14`, buttons per ui-spec §6 / FR-013: both **56 px high**, Sıfırla **180 px wide**, start button filling the remaining width of the text column (≈ 280 px with a 12 px gap), radius 14, label `font_inter_17`), footer 5 columns (bar 8 px; name, time and offset labels all `font_inter_14` — the current-stage name switches to `font_inter_13b` in US5; 1–2 px off the design sizes, research R2); disable scrolling on all containers; first-frame log from `LV_EVENT_DRAW_POST_END` on the screen (once)
- [ ] T013 Update `main/main.c`: remove the slice 01 touch readout, backlight test and placeholder screen code (FR-014, research R9); keep NVS/event loop/netif init, flash/partition logs and the `board_init` timing log; under `board_lvgl_lock(-1)` call `ui_main_create()`; update `main/CMakeLists.txt` REQUIRES to add `ui` (drop unused ones)
- [ ] T014 Build (`idf.py build`), fix all app warnings; **(device)** flash and confirm the static idle layout appears (no behaviour yet), first-frame log present; photograph and compare with the design canvas idle state

**Checkpoint**: idle screen visible on the device with the final layout.

---

## Phase 3: User Story 1 — Start a brew (Priority: P1) 🎯 MVP

**Goal**: Start button begins a brew; state, image, chip, title, description, colours and elapsed update live (AC-1, AC-2).

**Independent Test**: [quickstart.md](quickstart.md) §3 rows "Boot" and "Tap start".

- [ ] T015 [US1] In `components/ui/ui_main.c` implement the refresh function `ui_refresh(bool force)` and a 250 ms `lv_timer` calling it: read `brew_timer_running()`/`brew_timer_elapsed_s()`, compute state via `brew_state_for()`; maintain the RefreshCache from data-model (initialised to impossible values); on state change update image source (per data-model table), chip text/bg/text colour, dot colours, title text/colour, description, image circle bg (or white with `CONFIG_TEA_UI_WHITE_IMAGE_CIRCLE`), start button bg (`deep`), elapsed colour; on displayed-second change update elapsed text via `brew_format_elapsed()` (idle → "00:00")
- [ ] T016 [US1] In `components/ui/ui_main.c` add the start button `LV_EVENT_CLICKED` handler: if not running → `brew_timer_start()` then `ui_refresh(true)`; button enablement in the refresh: start enabled only when idle, Sıfırla enabled only when running (`lv_obj_add_state/clear_state(LV_STATE_DISABLED)`), updated only on running-flag change
- [ ] T017 [US1] Build, **(device)** flash with `CONFIG_TEA_FAST_THRESHOLDS=y` (local `sdkconfig` via `idf.py menuconfig`); verify AC-1 (idle screen) and AC-2 (start, counting at 1 Hz, button states); note results

**Checkpoint**: MVP — a brew can be started and is shown live.

---

## Phase 4: User Story 2 — State at a glance (Priority: P1)

**Goal**: Next line, stage bar, all six states correct incl. SPOILED and hours format (AC-3, AC-4, AC-5, AC-7).

**Independent Test**: [quickstart.md](quickstart.md) §3 rows t = 60/120/180/240 s, last minute, keep running.

- [ ] T018 [US2] In `components/ui/ui_main.c` implement the next line in `ui_refresh()`: idle → hide the bar, show `UI_STR_IDLE_HINT`; running non-SPOILED → `brew_time_to_next()` + `brew_remaining_minutes_ceil()` → `UI_STR_NEXT_FMT[state]` or `UI_STR_UNDER_MINUTE_FMT[state]` when 0, bar value `brew_stage_progress_permille()` (range 0–1000) with indicator colour `bar`; SPOILED → full bar in SPOILED `bar`, text `UI_STR_NEXT_SPOILED`; update text only when the minutes value or state changes, bar only when permille changes
- [ ] T019 [US2] In `components/ui/ui_main.c` implement `CONFIG_TEA_UI_FORCE_STATE` (research R8): when 1–6, the refresh uses `running = (n != 1)` and a sample elapsed in the middle of that state for the active thresholds instead of `brew_timer`; ignore button presses in that mode. Also implement `CONFIG_TEA_UI_ELAPSED_OFFSET_S`: when running, add the offset to `brew_timer_elapsed_s()` (saturating at `UINT32_MAX`) before every model call, so AC-5 can be checked in seconds (e.g. 3590 → 1:00:00 after 10 s)
- [ ] T020 [US2] Build, **(device)** flash with fast thresholds; run a full brew to SPOILED and verify AC-3 (each threshold ± 1 s: chip, title, description, colours, image), AC-4 (next text, "1 dk'dan az" in the last minute, bar; SPOILED "—"), AC-7 (keeps counting); verify AC-5 (59:59 → 1:00:00) with a build using `CONFIG_TEA_UI_ELAPSED_OFFSET_S=3590` (start a brew, watch 59:59 → 1:00:00 after ~10 s; with fast thresholds the state is SPOILED, which is fine for AC-5) — then set the offset back to 0; photograph all six states (FORCE_STATE builds) for SC-004

---

## Phase 5: User Story 3 — Reset (Priority: P1)

**Goal**: Sıfırla returns to idle within 1 s (AC-6).

**Independent Test**: [quickstart.md](quickstart.md) §3 row "Sıfırla".

- [ ] T021 [US3] In `components/ui/ui_main.c` add the Sıfırla `LV_EVENT_CLICKED` handler: if running → `brew_timer_reset()` then `ui_refresh(true)` (all idle values repainted: image, chip, texts, colours, "00:00", bar hidden, idle hint, buttons)
- [ ] T022 [US3] Build, **(device)** verify AC-6 from BREWING and from SPOILED, a new start after reset begins at 00:00, rapid double taps cause exactly one transition, and a reset tapped right at a threshold second (e.g. t = 60 s on fast thresholds) ends in the full idle state, never a mixed state (spec edge cases)

---

## Phase 6: User Story 4 — Turkish text (Priority: P2)

**Goal**: All glyphs render (AC-8).

**Independent Test**: inspect all six states; glyph test line.

- [ ] T023 [US4] In `components/ui/ui_main.c` add the `CONFIG_TEA_UI_GLYPH_TEST` label (`UI_STR_GLYPH_TEST`, `font_inter_17`, plus one line each in `font_inter_14`, `font_inter_13b`, `font_inter_34b`) placed over the footer
- [ ] T024 [US4] **(device)** build with `CONFIG_TEA_UI_GLYPH_TEST=y`, verify no boxes in any font; walk all six states (fast brew) and check every text incl. "DEMLENİYOR", "Artık İçme!", "Hâlâ güzel, içilir!", "Sıfırla" (AC-8); turn the option off again

---

## Phase 7: User Story 5 — Whole-brew timeline (Priority: P2)

**Goal**: Footer timeline per data-model FooterStage rules (D8).

**Independent Test**: [quickstart.md](quickstart.md) §3 rows "Boot" (footer), t = 240 s (footer full).

- [ ] T025 [US5] In `components/ui/ui_main.c` implement footer refresh: per stage compute role (done/current/future) and fill (0–1000) from elapsed and thresholds (stage 4 open-ended: current ⇒ 1000); bar value + indicator colour = stage `bar`; name style per role (current: `font_inter_13b` + `deep`; done: `text_button_secondary`; future: `muted`); offset label `UI_STR_NOW` when current else `"+%u dk"` (start offset in minutes); time label `UI_STR_NO_TIME`; set offsets once at create and when thresholds change; update each widget only on change (cache `footer_fill[5]`, `footer_role[5]`)
- [ ] T026 [US5] **(device)** verify US5 acceptance scenarios 1–3 (idle all empty with +0/+1/+2/+3/+4 dk on fast thresholds; running done/current/future; SPOILED all full, Zift current)

---

## Phase 8: User Story 6 — Header (Priority: P3)

**Goal**: Header placeholders with final look; icons inert (D2, D3, D11).

**Independent Test**: inspect header; tap each icon.

- [ ] T027 [US6] In `components/ui/ui_main.c` update the header dot colour on state change (`bar`); ensure the 3 icon buttons have no state-changing handlers, 56×56 hit areas (`lv_obj_set_size` 56×56, transparent bg, glyph centred), Wi-Fi glyph in `muted` ("not configured" look per ui-spec §2), mute/volume glyph shows `LV_SYMBOL_VOLUME_MAX` in `text_secondary` (sound on by default)
- [ ] T028 [US6] **(device)** verify US6 scenarios: logo, dot follows state colour, "Saat senkronize edilmedi" and "--:--", tapping icons does nothing and does not affect a running brew; measure touch targets (≥ 48×48, icons ≥ 56×56) for SC-007

---

## Phase 9: Polish & Cross-Cutting

- [ ] T029 [P] In `components/ui/ui_main.c` implement `CONFIG_TEA_UI_PERF_LOG`: time `ui_refresh()` with `esp_timer_get_time()`, keep max/sum/count, log once per minute `"refresh max %" PRId64 " us avg %" PRId64 " us"`
- [ ] T030 [P] Create `components/ui/README.md`: structure, how state flows (brew_timer → brew_model → refresh cache → widgets), Kconfig options, how to regenerate assets (`tools/`), string rule
- [ ] T031 Checks: `idf.py build` zero warnings in `main/`, `components/ui/`, `components/brew_timer/`; `brew_model` host tests green (`cmake --build build-host; ctest --test-dir build-host`); non-ASCII search over `components/ui/*.c`, `components/brew_timer/*.c`, `main/*.c` matches only `ui_strings.c`; `main/main.c` has no slice 01 diagnostics
- [ ] T032 **(device)** Responsiveness and timing (quickstart §5, SC-002, SC-003, SC-006): `CONFIG_TEA_UI_PERF_LOG=y` run (max ≪ 33 ms), 10-minute elapsed vs stopwatch (exactly 600 s), first-frame log + bootloader < 2 s, no visible flicker; readability check SC-008: a person 3 m from the screen names the current state correctly in ≥ 9 of 10 trials across the six states (FORCE_STATE builds or a live fast brew), recorded in the results; reset local `sdkconfig` debug options afterwards
- [ ] T033 Append "## Results (date)" to `specs/004-main-screen/quickstart.md`: every quickstart row PASS/FAIL, photos reference, perf numbers, boot time, which method was used for AC-5, deviations found during implementation
- [ ] T034 Update `docs/slices/03-main-screen.md` only if implementation deviated from its prompts in a way later slices must know (e.g. font list); run `powershell -ExecutionPolicy Bypass -File specs/001-handover-reorg/validate.ps1`; commit on `004-main-screen`; ask the user before merging into `main`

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
- Then US4 (glyph verification), US5 (footer), US6 (header polish), Polish.
- Commits: after Phase 1 (tooling + generated assets), after US3 (P1 complete), and at the end (T034).
