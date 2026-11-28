/*
 * Brew state model — pure C11, no platform dependencies (constitution II).
 * Contract: specs/003-brew-model/contracts/brew_model-api.md
 * Rules:    specs/003-brew-model/data-model.md, docs/product/functional-spec.md §2–§4
 *
 * All functions are stateless, reentrant and allocation-free, and defined for every input.
 * With invalid thresholds the results are bounded but unspecified: validate first.
 */
#pragma once

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* Enum order equals time order. BREW_OVER is the spec's OVER_STEEPED state. */
typedef enum {
    BREW_IDLE = 0,
    BREW_BREWING,
    BREW_FRESH,
    BREW_PERFECT,
    BREW_OVER,
    BREW_SPOILED,
    BREW_STATE_COUNT
} brew_state_t;

/* Thresholds in seconds, cumulative from Start. */
typedef struct {
    uint32_t t_fresh_s;
    uint32_t t_perfect_s;
    uint32_t t_over_s;
    uint32_t t_spoiled_s;
} brew_thresholds_t;

/* Defaults 25 / 40 / 120 / 180 min (FR-4).
 * _INIT is a brace initializer usable for static/const objects; the plain form is a value expression. */
#define BREW_THRESHOLDS_DEFAULT_INIT { 1500u, 2400u, 7200u, 10800u }
#define BREW_THRESHOLDS_DEFAULT ((brew_thresholds_t)BREW_THRESHOLDS_DEFAULT_INIT)

typedef enum {
    BREW_THRESHOLDS_OK = 0,
    BREW_THRESHOLDS_NOT_WHOLE_MINUTES, /* a value is not a multiple of 60 s (checked first) */
    BREW_THRESHOLDS_OUT_OF_RANGE,      /* fresh < 1 or > 600 min, spoiled > 1440 min (second) */
    BREW_THRESHOLDS_NOT_INCREASING,    /* fresh < perfect < over < spoiled violated (third) */
} brew_thresholds_result_t;

/* Longest elapsed text "99:59:59" plus NUL. */
#define BREW_ELAPSED_TEXT_MAX 9

/* Validation: returns the first failing rule. NULL -> BREW_THRESHOLDS_OUT_OF_RANGE. */
brew_thresholds_result_t brew_thresholds_check(const brew_thresholds_t *t);

/* true when brew_thresholds_check(t) == BREW_THRESHOLDS_OK. */
bool brew_thresholds_valid(const brew_thresholds_t *t);

/* State: not running -> BREW_IDLE; at a threshold the later state applies. NULL t -> BREW_IDLE. */
brew_state_t brew_state_for(bool running, uint32_t elapsed_s, const brew_thresholds_t *t);

/* Seconds until the next state and which state that is. Returns false (outputs untouched)
 * when not running or SPOILED. Either output pointer may be NULL. Remaining is >= 1 when true. */
bool brew_time_to_next(bool running, uint32_t elapsed_s, const brew_thresholds_t *t,
                       uint32_t *remaining_s, brew_state_t *next);

/* Minutes for "N dk": 0 means "under one minute" (remaining_s < 60), else ceil(remaining_s / 60). */
uint32_t brew_remaining_minutes_ceil(uint32_t remaining_s);

/* Progress in the current stage 0..1000, rounded down. Not running -> 0, SPOILED -> 1000. */
uint16_t brew_stage_progress_permille(bool running, uint32_t elapsed_s, const brew_thresholds_t *t);

/* "MM:SS" below one hour, "H:MM:SS" from one hour, capped at "99:59:59".
 * Writes at most len bytes, always NUL-terminated when len > 0; nothing when buf == NULL or len == 0. */
void brew_format_elapsed(uint32_t elapsed_s, char *buf, size_t len);

/* Stable ASCII id: "IDLE", "BREWING", "FRESH", "PERFECT", "OVER_STEEPED", "SPOILED"; "?" otherwise. */
const char *brew_state_name(brew_state_t s);

/* Newly entered running state on a forward change (now > prev), else BREW_IDLE (= no alert). */
brew_state_t brew_alert_state(brew_state_t prev, brew_state_t now);

/* True if local time now_min (0..1439) falls inside quiet hours [from_min, to_min).
 * Supports overnight wrap-around (from_min > to_min, e.g. 23:00..07:00).
 * Returns false if !enabled, from_min == to_min, or any minute >= 1440. */
bool brew_quiet_hours_active(bool enabled, uint16_t from_min, uint16_t to_min, uint16_t now_min);

/* Maximum age (7 days = 604800 s) for resuming a persisted brew after power loss (FR-14). */
#define BREW_RESUME_MAX_AGE_S (7u * 24u * 3600u)

/* Validate and compute elapsed seconds for resuming a persisted brew from saved_start_epoch at now_epoch.
 * Returns true iff saved_start_epoch > 0, now_epoch >= saved_start_epoch, and
 * (now_epoch - saved_start_epoch) <= BREW_RESUME_MAX_AGE_S; writes elapsed seconds to *out_elapsed_s
 * (when non-NULL). Returns false (leaving *out_elapsed_s untouched) for absent, future, or > 7 d timestamps. */
bool brew_resume_elapsed_s(int64_t saved_start_epoch, int64_t now_epoch, uint32_t *out_elapsed_s);

#ifdef __cplusplus
}
#endif
