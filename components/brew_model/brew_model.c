/*
 * Brew state model — see include/brew_model.h and specs/003-brew-model/
 * (data-model.md for the rules, research.md R5–R7 for arithmetic and ordering).
 * Pure C11: no platform headers, no allocation, no logging (constitution II, VI).
 */
#include <stdio.h>

#include "brew_model.h"

#define SECONDS_PER_MINUTE 60u
#define MINUTES_PER_DAY    1440u
#define FRESH_MIN_S        (1u * SECONDS_PER_MINUTE)    /* 1 min    (FR-4) */
#define FRESH_MAX_S        (600u * SECONDS_PER_MINUTE)  /* 600 min  (FR-4) */
#define SPOILED_MAX_S      (1440u * SECONDS_PER_MINUTE) /* 1440 min (FR-4) */
#define ELAPSED_CAP_S      359999u                       /* 99:59:59 (FR-12) */

/* ---- Validation (US4) ------------------------------------------------------------------------- */

brew_thresholds_result_t brew_thresholds_check(const brew_thresholds_t *t)
{
    if (t == NULL) {
        return BREW_THRESHOLDS_OUT_OF_RANGE;
    }
    /* Order matters (research R6): whole minutes -> range -> increasing. */
    if ((t->t_fresh_s % SECONDS_PER_MINUTE) != 0u || (t->t_perfect_s % SECONDS_PER_MINUTE) != 0u ||
        (t->t_over_s % SECONDS_PER_MINUTE) != 0u || (t->t_spoiled_s % SECONDS_PER_MINUTE) != 0u) {
        return BREW_THRESHOLDS_NOT_WHOLE_MINUTES;
    }
    if (t->t_fresh_s < FRESH_MIN_S || t->t_fresh_s > FRESH_MAX_S || t->t_spoiled_s > SPOILED_MAX_S) {
        return BREW_THRESHOLDS_OUT_OF_RANGE;
    }
    if (!(t->t_fresh_s < t->t_perfect_s && t->t_perfect_s < t->t_over_s && t->t_over_s < t->t_spoiled_s)) {
        return BREW_THRESHOLDS_NOT_INCREASING;
    }
    return BREW_THRESHOLDS_OK;
}

bool brew_thresholds_valid(const brew_thresholds_t *t)
{
    return brew_thresholds_check(t) == BREW_THRESHOLDS_OK;
}

/* ---- State (US1) ------------------------------------------------------------------------------ */

brew_state_t brew_state_for(bool running, uint32_t elapsed_s, const brew_thresholds_t *t)
{
    if (!running || t == NULL) {
        return BREW_IDLE;
    }
    /* From the top: at a threshold the later state applies (research R5). */
    if (elapsed_s >= t->t_spoiled_s) {
        return BREW_SPOILED;
    }
    if (elapsed_s >= t->t_over_s) {
        return BREW_OVER;
    }
    if (elapsed_s >= t->t_perfect_s) {
        return BREW_PERFECT;
    }
    if (elapsed_s >= t->t_fresh_s) {
        return BREW_FRESH;
    }
    return BREW_BREWING;
}

/* ---- Countdown and progress (US2) ------------------------------------------------------------- */

/* Start/end of the stage the brew is in, and the state reached at its end.
 * Returns false when there is no running stage with an end (idle, SPOILED, NULL thresholds). */
static bool current_stage(bool running, uint32_t elapsed_s, const brew_thresholds_t *t,
                          uint32_t *start, uint32_t *end, brew_state_t *next)
{
    switch (brew_state_for(running, elapsed_s, t)) {
    case BREW_BREWING:
        *start = 0u;
        *end = t->t_fresh_s;
        *next = BREW_FRESH;
        return true;
    case BREW_FRESH:
        *start = t->t_fresh_s;
        *end = t->t_perfect_s;
        *next = BREW_PERFECT;
        return true;
    case BREW_PERFECT:
        *start = t->t_perfect_s;
        *end = t->t_over_s;
        *next = BREW_OVER;
        return true;
    case BREW_OVER:
        *start = t->t_over_s;
        *end = t->t_spoiled_s;
        *next = BREW_SPOILED;
        return true;
    default:
        return false;
    }
}

bool brew_time_to_next(bool running, uint32_t elapsed_s, const brew_thresholds_t *t,
                       uint32_t *remaining_s, brew_state_t *next)
{
    uint32_t start;
    uint32_t end;
    brew_state_t nx;
    if (!current_stage(running, elapsed_s, t, &start, &end, &nx)) {
        return false;
    }
    /* In a running stage elapsed < end, so this is >= 1 and cannot wrap. */
    if (remaining_s != NULL) {
        *remaining_s = end - elapsed_s;
    }
    if (next != NULL) {
        *next = nx;
    }
    return true;
}

uint32_t brew_remaining_minutes_ceil(uint32_t remaining_s)
{
    if (remaining_s < SECONDS_PER_MINUTE) {
        return 0u; /* "under one minute" */
    }
    /* ceil without (r + 59), which would overflow near UINT32_MAX */
    return remaining_s / SECONDS_PER_MINUTE + ((remaining_s % SECONDS_PER_MINUTE) != 0u ? 1u : 0u);
}

uint16_t brew_stage_progress_permille(bool running, uint32_t elapsed_s, const brew_thresholds_t *t)
{
    if (brew_state_for(running, elapsed_s, t) == BREW_SPOILED) {
        return 1000u;
    }
    uint32_t start;
    uint32_t end;
    brew_state_t nx;
    if (!current_stage(running, elapsed_s, t, &start, &end, &nx)) {
        return 0u; /* idle */
    }
    /* elapsed in [start, end) here, so end > start (no zero-length stage) — guard anyway. */
    if (end <= start) {
        return 1000u;
    }
    uint64_t p = ((uint64_t)(elapsed_s - start) * 1000u) / (uint64_t)(end - start);
    return (uint16_t)(p > 1000u ? 1000u : p);
}

/* ---- Elapsed text (US3) ----------------------------------------------------------------------- */

void brew_format_elapsed(uint32_t elapsed_s, char *buf, size_t len)
{
    if (buf == NULL || len == 0u) {
        return;
    }
    uint32_t s = elapsed_s > ELAPSED_CAP_S ? ELAPSED_CAP_S : elapsed_s;
    unsigned h = (unsigned)(s / 3600u);
    unsigned m = (unsigned)((s % 3600u) / 60u);
    unsigned sec = (unsigned)(s % 60u);
    if (h == 0u) {
        snprintf(buf, len, "%02u:%02u", m, sec);
    } else {
        snprintf(buf, len, "%u:%02u:%02u", h, m, sec);
    }
}

/* ---- Names and alerts (US5) ------------------------------------------------------------------- */

const char *brew_state_name(brew_state_t s)
{
    static const char *const names[BREW_STATE_COUNT] = {
        [BREW_IDLE] = "IDLE",       [BREW_BREWING] = "BREWING", [BREW_FRESH] = "FRESH",
        [BREW_PERFECT] = "PERFECT", [BREW_OVER] = "OVER_STEEPED", [BREW_SPOILED] = "SPOILED",
    };
    if ((unsigned)s >= (unsigned)BREW_STATE_COUNT) {
        return "?";
    }
    return names[s];
}

brew_state_t brew_alert_state(brew_state_t prev, brew_state_t now)
{
    /* Enum order == time order (research R7): forward into a running state alerts once. */
    if ((unsigned)now >= (unsigned)BREW_BREWING && (unsigned)now <= (unsigned)BREW_SPOILED &&
        (unsigned)now > (unsigned)prev) {
        return now;
    }
    return BREW_IDLE;
}

bool brew_quiet_hours_active(bool enabled, uint16_t from_min, uint16_t to_min, uint16_t now_min)
{
    if (!enabled || from_min >= MINUTES_PER_DAY || to_min >= MINUTES_PER_DAY ||
        now_min >= MINUTES_PER_DAY || from_min == to_min) {
        return false;
    }
    if (from_min < to_min) {
        return now_min >= from_min && now_min < to_min;
    }
    return now_min >= from_min || now_min < to_min;
}

bool brew_resume_elapsed_s(int64_t saved_start_epoch, int64_t now_epoch, uint32_t *out_elapsed_s)
{
    if (saved_start_epoch <= 0 || now_epoch < saved_start_epoch) {
        return false;
    }
    int64_t diff = now_epoch - saved_start_epoch;
    if (diff > (int64_t)BREW_RESUME_MAX_AGE_S) {
        return false;
    }
    if (out_elapsed_s != NULL) {
        *out_elapsed_s = (uint32_t)diff;
    }
    return true;
}
