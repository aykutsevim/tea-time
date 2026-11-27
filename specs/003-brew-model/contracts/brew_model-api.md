# Contract: `components/brew_model` public API

Header: `components/brew_model/include/brew_model.h`. Pure C11; includes only `<stdbool.h>`, `<stddef.h>`, `<stdint.h>`. All functions are stateless, reentrant, allocation-free, and defined for every input (invalid thresholds give safe, unspecified-but-bounded results; validation is the caller's gate).

```c
typedef enum {
    BREW_IDLE = 0, BREW_BREWING, BREW_FRESH, BREW_PERFECT, BREW_OVER, BREW_SPOILED,
    BREW_STATE_COUNT
} brew_state_t;

typedef struct {
    uint32_t t_fresh_s, t_perfect_s, t_over_s, t_spoiled_s;   /* cumulative from Start */
} brew_thresholds_t;

/* _INIT for static/const initialisers (a compound literal is not a constant expression in strict C11) */
#define BREW_THRESHOLDS_DEFAULT_INIT { 1500u, 2400u, 7200u, 10800u }
#define BREW_THRESHOLDS_DEFAULT ((brew_thresholds_t)BREW_THRESHOLDS_DEFAULT_INIT)

typedef enum {
    BREW_THRESHOLDS_OK = 0,
    BREW_THRESHOLDS_NOT_WHOLE_MINUTES,
    BREW_THRESHOLDS_OUT_OF_RANGE,
    BREW_THRESHOLDS_NOT_INCREASING,
} brew_thresholds_result_t;

/* Validation (spec FR-004, research R6). */
brew_thresholds_result_t brew_thresholds_check(const brew_thresholds_t *t);
bool brew_thresholds_valid(const brew_thresholds_t *t);            /* == (check == OK) */

/* State (FR-002). running == false -> BREW_IDLE. */
brew_state_t brew_state_for(bool running, uint32_t elapsed_s, const brew_thresholds_t *t);

/* Countdown (FR-005). Returns false (outputs untouched) when idle or SPOILED.
 * Either output pointer may be NULL. */
bool brew_time_to_next(bool running, uint32_t elapsed_s, const brew_thresholds_t *t,
                       uint32_t *remaining_s, brew_state_t *next);

/* Minutes for "N dk" (FR-006): 0 means "under one minute" (remaining_s < 60), else ceil(remaining_s / 60). */
uint32_t brew_remaining_minutes_ceil(uint32_t remaining_s);

/* Progress in the current stage, 0..1000 (FR-007). Idle 0, SPOILED 1000. */
uint16_t brew_stage_progress_permille(bool running, uint32_t elapsed_s, const brew_thresholds_t *t);

/* "MM:SS" / "H:MM:SS", capped at "99:59:59" (FR-008). Always NUL-terminates when len > 0;
 * writes nothing when buf == NULL or len == 0. Needs 9 bytes for the longest text. */
void brew_format_elapsed(uint32_t elapsed_s, char *buf, size_t len);
#define BREW_ELAPSED_TEXT_MAX 9

/* Stable ASCII id (FR-009): "IDLE","BREWING","FRESH","PERFECT","OVER_STEEPED","SPOILED"; "?" otherwise. */
const char *brew_state_name(brew_state_t s);

/* Alert helper (FR-010): newly entered running state on a forward change, else BREW_IDLE (= no alert). */
brew_state_t brew_alert_state(brew_state_t prev, brew_state_t now);
```

Naming: `BREW_OVER` is the spec's OVER_STEEPED state (enum name kept from `docs/design/technical-spec.md §4.1`); its `brew_state_name()` id is `"OVER_STEEPED"`.

## Guarantees

| # | Guarantee | Test group |
|---|---|---|
| C1 | At `elapsed == t_x` the later state applies | US1 boundaries |
| C2 | No overflow/division by zero for any `uint32_t` elapsed or threshold values | US1/US2 extremes |
| C3 | `brew_time_to_next` remaining ≥ 1 whenever it returns true | US2 |
| C4 | `brew_format_elapsed` never writes more than `len` bytes | US3 truncation |
| C5 | Validation reports the first failing rule in the order whole-minutes → range → increasing | US4 |
| C6 | Header compiles with no platform headers (host build) | build |

## Consumers (later slices)

`ui` (slice 03: state, countdown, progress, format), `settings` + overlay (04: check), `ui_alerts` (05: alert), `brew_timer` (07: none — elapsed only), `web` (08: check, state name).
