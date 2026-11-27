/* US2 — countdown and progress toward the next stage (specs/003-brew-model/spec.md). */
#include "brew_model.h"
#include "test_runner.h"

static const brew_thresholds_t DEF = BREW_THRESHOLDS_DEFAULT_INIT;

static void us2_start(void)
{
    uint32_t rem = 0;
    brew_state_t next = BREW_IDLE;
    CHECK(brew_time_to_next(true, 0u, &DEF, &rem, &next));
    CHECK_EQ_U32(rem, 1500u);
    CHECK_EQ_INT(next, BREW_FRESH);
    CHECK_EQ_U32(brew_remaining_minutes_ceil(rem), 25u);
    CHECK_EQ_U32(brew_stage_progress_permille(true, 0u, &DEF), 0u);
}

static void us2_half_brewing(void)
{
    CHECK_EQ_U32(brew_stage_progress_permille(true, 750u, &DEF), 500u);
}

static void us2_enter_fresh(void)
{
    uint32_t rem = 0;
    brew_state_t next = BREW_IDLE;
    CHECK(brew_time_to_next(true, 1500u, &DEF, &rem, &next));
    CHECK_EQ_U32(rem, 900u);
    CHECK_EQ_INT(next, BREW_PERFECT);
    CHECK_EQ_U32(brew_stage_progress_permille(true, 1500u, &DEF), 0u);
}

static void us2_stage_ends(void)
{
    /* elapsed = t_next - 1: remaining 1, progress rounded down (tasks T013). */
    const uint32_t e[4] = { 1499u, 2399u, 7199u, 10799u };
    const brew_state_t nx[4] = { BREW_FRESH, BREW_PERFECT, BREW_OVER, BREW_SPOILED };
    const unsigned pm[4] = { 999u, 998u, 999u, 999u };
    for (int i = 0; i < 4; i++) {
        uint32_t rem = 0;
        brew_state_t next = BREW_IDLE;
        CHECK(brew_time_to_next(true, e[i], &DEF, &rem, &next));
        CHECK_EQ_U32(rem, 1u);
        CHECK_EQ_INT(next, nx[i]);
        CHECK_EQ_U32(brew_stage_progress_permille(true, e[i], &DEF), pm[i]);
    }
}

static void us2_each_stage_next(void)
{
    uint32_t rem = 0;
    brew_state_t next = BREW_IDLE;
    CHECK(brew_time_to_next(true, 2400u, &DEF, &rem, &next));
    CHECK_EQ_U32(rem, 4800u);
    CHECK_EQ_INT(next, BREW_OVER);
    CHECK(brew_time_to_next(true, 7200u, &DEF, &rem, &next));
    CHECK_EQ_U32(rem, 3600u);
    CHECK_EQ_INT(next, BREW_SPOILED);
}

static void us2_minutes_rounding(void)
{
    /* Spec US2 scenario 4 and ui-spec §2: 0 = "under one minute". */
    CHECK_EQ_U32(brew_remaining_minutes_ceil(61u), 2u);
    CHECK_EQ_U32(brew_remaining_minutes_ceil(60u), 1u);
    CHECK_EQ_U32(brew_remaining_minutes_ceil(59u), 0u);
    CHECK_EQ_U32(brew_remaining_minutes_ceil(1u), 0u);
    CHECK_EQ_U32(brew_remaining_minutes_ceil(3600u), 60u);
    CHECK_EQ_U32(brew_remaining_minutes_ceil(UINT32_MAX), 71582789u); /* ceil((2^32-1)/60), no overflow */
}

static void us2_spoiled_no_next(void)
{
    uint32_t rem = 12345u;
    brew_state_t next = BREW_BREWING;
    CHECK(!brew_time_to_next(true, 10800u, &DEF, &rem, &next));
    CHECK_EQ_U32(rem, 12345u); /* untouched */
    CHECK_EQ_INT(next, BREW_BREWING);
    CHECK_EQ_U32(brew_stage_progress_permille(true, 10800u, &DEF), 1000u);
    CHECK_EQ_U32(brew_stage_progress_permille(true, UINT32_MAX, &DEF), 1000u);
}

static void us2_idle_no_next(void)
{
    uint32_t rem = 7u;
    brew_state_t next = BREW_FRESH;
    CHECK(!brew_time_to_next(false, 100u, &DEF, &rem, &next));
    CHECK_EQ_U32(rem, 7u);
    CHECK_EQ_INT(next, BREW_FRESH);
    CHECK_EQ_U32(brew_stage_progress_permille(false, 100u, &DEF), 0u);
}

static void us2_null_outputs(void)
{
    uint32_t rem = 0;
    brew_state_t next = BREW_IDLE;
    CHECK(brew_time_to_next(true, 100u, &DEF, NULL, NULL));
    CHECK(brew_time_to_next(true, 100u, &DEF, &rem, NULL));
    CHECK_EQ_U32(rem, 1400u);
    CHECK(brew_time_to_next(true, 100u, &DEF, NULL, &next));
    CHECK_EQ_INT(next, BREW_FRESH);
    CHECK(!brew_time_to_next(true, 100u, NULL, &rem, &next));
}

static void us2_extremes(void)
{
    /* Zero-length stages (only with invalid thresholds): no division by zero, progress 1000. */
    const brew_thresholds_t equal = { 600u, 600u, 600u, 1200u };
    CHECK_EQ_U32(brew_stage_progress_permille(true, 600u, &equal), 0u); /* PERFECT stage 600..600 skipped -> OVER 600..1200 */
    const brew_thresholds_t zero = { 0u, 0u, 0u, 0u };
    CHECK_EQ_U32(brew_stage_progress_permille(true, 0u, &zero), 1000u);
    const brew_thresholds_t huge = { 1u, 2u, 3u, UINT32_MAX };
    CHECK_EQ_U32(brew_stage_progress_permille(true, UINT32_MAX - 1u, &huge), 999u);
    uint32_t rem = 0;
    CHECK(brew_time_to_next(true, 3u, &huge, &rem, NULL));
    CHECK_EQ_U32(rem, UINT32_MAX - 3u);
}

void countdown_register(void)
{
    TEST_REGISTER(us2_start);
    TEST_REGISTER(us2_half_brewing);
    TEST_REGISTER(us2_enter_fresh);
    TEST_REGISTER(us2_stage_ends);
    TEST_REGISTER(us2_each_stage_next);
    TEST_REGISTER(us2_minutes_rounding);
    TEST_REGISTER(us2_spoiled_no_next);
    TEST_REGISTER(us2_idle_no_next);
    TEST_REGISTER(us2_null_outputs);
    TEST_REGISTER(us2_extremes);
}
