# Slice 02 — Brew model (M2)

**Feature short name:** `brew-model` · **Depends on:** 00 · **Parallel with:** 01 (no hardware needed)
**Goal:** all brew-state logic as a pure, host-tested C library that the UI, settings, web and sound slices consume.
**Requirements:** FR-1, FR-4 (limits), FR-5, FR-11, FR-12, FR-13 (remaining time / progress), NFR-5; AC-26; supports AC-3, AC-4, AC-5, AC-7. Fixes B1 (no tick wrap in logic), B8 (idle is "not running"), B9.

## `/speckit-specify` prompt

```text
Feature: the brew state model for the Tea Timer — the rules that turn "how long since the tea was brewed" into a brew state, a countdown to the next state, a stage progress value, and an elapsed-time text.

Why: in the legacy app this logic was mixed into UI callbacks, used a millisecond tick that wraps after ~49 days, and could not be tested. Every other feature (screen, settings, sound alerts, web page, brew resume) depends on these rules being exactly right at every boundary.

Behaviour to specify (source: docs/product/functional-spec.md §2–§4):
- Six states: IDLE (not running), BREWING, FRESH, PERFECT, OVER_STEEPED, SPOILED. While running, the state is a pure function of elapsed seconds and four cumulative thresholds measured from Start: fresh, perfect, over, spoiled (FR-1). Idle is "not running", never a threshold.
- A threshold set is valid only if fresh < perfect < over < spoiled, each a whole number of minutes, fresh/perfect/over between 1 and 600 min and spoiled at most 1440 min (reading of the FR-4 table; confirm in /speckit-clarify) (FR-4, FR-5). Invalid sets are rejected as a whole. Defaults are 25 / 40 / 120 / 180 minutes.
- For every running state except SPOILED: the seconds remaining until the next threshold and which state comes next; in SPOILED (and IDLE) there is no next state (FR-13).
- Progress inside the current stage as 0–1000 (per mille); SPOILED reports full (FR-13).
- Remaining-time label value: whole minutes rounded up, and a distinct "under 1 minute" case when less than 60 s remain (docs/design/ui-spec.md §2).
- Elapsed text: "MM:SS" below one hour, "H:MM:SS" from one hour, capped at 99:59:59; the timer keeps counting past SPOILED (FR-11, FR-12).
- Exact boundary semantics: at elapsed == threshold the new state applies (e.g. elapsed = fresh → FRESH; fresh − 1 s → BREWING).
- A helper that, given a previous and a new state, tells which state transitions were crossed, so the sound feature can play only the final state's pattern when several states are skipped (FR-32).

Acceptance: AC-26 (host tests pass), and the model must make AC-3, AC-4, AC-5 and AC-7 in docs/product/acceptance-criteria.md achievable. Test cases from docs/design/technical-spec.md §9: each threshold −1 s / 0 / +1 s; validation (equal, decreasing, out of range, zero); formatting (59:59 → 1:00:00, cap at 99:59:59).

Out of scope: timekeeping (monotonic or wall clock), persistence, UI, sound.
```

## `/speckit-plan` prompt

```text
Implementation plan for brew-model:

- Location: components/brew_model/ as an ESP-IDF component (CMakeLists.txt with idf_component_register, no REQUIRES) that is ALSO buildable as a plain CMake library on the host. Pure C11, only <stdint.h>, <stdbool.h>, <stddef.h>, <stdio.h>/<string.h> for formatting. No LVGL, FreeRTOS or ESP-IDF headers (constitution principle II).
- Public API (brew_model.h) — start from docs/design/technical-spec.md §4.1 and keep names:
  brew_state_t {BREW_IDLE, BREW_BREWING, BREW_FRESH, BREW_PERFECT, BREW_OVER, BREW_SPOILED, BREW_STATE_COUNT}
  brew_thresholds_t {t_fresh_s, t_perfect_s, t_over_s, t_spoiled_s}
  BREW_THRESHOLDS_DEFAULT macro/const (1500, 2400, 7200, 10800)
  bool brew_thresholds_valid(const brew_thresholds_t*)  (+ optional enum reason code for UI/web error messages)
  brew_state_t brew_state_for(bool running, uint32_t elapsed_s, const brew_thresholds_t*)
  bool brew_time_to_next(uint32_t elapsed_s, const brew_thresholds_t*, uint32_t *remaining_s, brew_state_t *next)
  uint16_t brew_stage_progress_permille(uint32_t elapsed_s, const brew_thresholds_t*)
  uint32_t brew_remaining_minutes_ceil(uint32_t remaining_s)  (0 means "under 1 min" flag handled by caller, or return a struct)
  void brew_format_elapsed(uint32_t elapsed_s, char *buf, size_t len)
  const char *brew_state_name(brew_state_t)  (stable ASCII ids for the web API: "IDLE","BREWING","FRESH","PERFECT","OVER_STEEPED","SPOILED")
  brew_state_t brew_alert_state_for_transition(brew_state_t prev, brew_state_t now)  (returns the final state entered if a forward transition occurred, else BREW_IDLE/none)
- Elapsed is uint32 seconds supplied by the caller (the runtime computes it from esp_timer_get_time int64 µs in slice 03), so tick wrap (B1) cannot reach the model.
- Tests: components/brew_model/test/ with a host CMake project (Unity fetched via FetchContent, or a minimal assert runner with no downloads) — choose the option that builds offline on Windows with MinGW/MSVC and on Linux; document in components/brew_model/test/README.md (commands to configure, build, run). Also register the same tests for idf.py's linux target only if trivial; host CMake is the primary path.
- Test matrix: every threshold −1/0/+1 s for state, time_to_next and progress; idle with any elapsed; elapsed beyond spoiled and at UINT32_MAX; validation cases (equal, decreasing, below min, above max, non-minute multiples, defaults valid); format cases (0 → 00:00, 59:59, 3600 → 1:00:00, 35999, 359999 → cap 99:59:59); remaining-minutes ceil (1 s → under-1-min, 60 s → 1, 61 s → 2); transition helper (BREWING→FRESH, BREWING→OVER returns OVER, same state returns none, backwards returns none).
- Compile flags in the host build: -std=c11 -Wall -Wextra -Werror -pedantic.
```

## Notes for tasks / implement
- Write tests first (constitution II); tasks should show red → green.
- No UI strings in this component: the UI maps states to Turkish text in slice 03.

## Done when
- Host test run passes (record the command and output in `quickstart.md`); the component also compiles inside the IDF project from slice 01 (if 01 is merged).
