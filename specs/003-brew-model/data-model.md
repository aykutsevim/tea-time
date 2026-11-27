# Data Model: Brew State Model

All values are plain C types; nothing is stored.

## brew_state_t

| Value | Name (`brew_state_name`) | Entered when (running) | Next state |
|---|---|---|---|
| `BREW_IDLE` (0) | `"IDLE"` | not running | — |
| `BREW_BREWING` (1) | `"BREWING"` | `0 ≤ e < t_fresh` | FRESH at `t_fresh` |
| `BREW_FRESH` (2) | `"FRESH"` | `t_fresh ≤ e < t_perfect` | PERFECT at `t_perfect` |
| `BREW_PERFECT` (3) | `"PERFECT"` | `t_perfect ≤ e < t_over` | OVER_STEEPED at `t_over` |
| `BREW_OVER` (4) | `"OVER_STEEPED"` | `t_over ≤ e < t_spoiled` | SPOILED at `t_spoiled` |
| `BREW_SPOILED` (5) | `"SPOILED"` | `e ≥ t_spoiled` | — |
| `BREW_STATE_COUNT` (6) | `"?"` for out-of-range values | — | — |

Enum order = time order (used by the alert helper, research R7). Names match the web API `state` field in `docs/design/technical-spec.md §4.5`.

## brew_thresholds_t

| Field | Unit | Default | Rule (research R6) |
|---|---|---|---|
| `t_fresh_s` | s | 1500 (25 min) | multiple of 60; 60 … 36000 |
| `t_perfect_s` | s | 2400 (40 min) | multiple of 60; > `t_fresh_s` |
| `t_over_s` | s | 7200 (120 min) | multiple of 60; > `t_perfect_s` |
| `t_spoiled_s` | s | 10800 (180 min) | multiple of 60; > `t_over_s`; ≤ 86400 |

Fast test set (acceptance criteria): 60 / 120 / 180 / 240 s.

## brew_thresholds_result_t

| Value | Meaning | Checked |
|---|---|---|
| `BREW_THRESHOLDS_OK` | valid | — |
| `BREW_THRESHOLDS_NOT_WHOLE_MINUTES` | a value is not a multiple of 60 s | first |
| `BREW_THRESHOLDS_OUT_OF_RANGE` | fresh < 1 or > 600 min, or spoiled > 1440 min | second |
| `BREW_THRESHOLDS_NOT_INCREASING` | ordering violated (equal or decreasing) | third |

## Derived values (per query)

| Value | Defined when | Rule |
|---|---|---|
| remaining seconds | running and not SPOILED | `t_next − e` (≥ 1) |
| next state | running and not SPOILED | state after the current one |
| remaining minutes | remaining given | `< 60 s → 0` ("under one minute"), else ceil |
| stage progress | always | IDLE 0; SPOILED 1000; else `(e − start)·1000 / (end − start)` rounded down, clamped; zero-length stage → 1000 |
| elapsed text | always | `"MM:SS"` (< 3600 s), `"H:MM:SS"` (≥ 3600 s), cap 359999 s = `"99:59:59"` |
| alert state | prev, now | `now` if running state and `now > prev`, else `BREW_IDLE` (no alert) |
