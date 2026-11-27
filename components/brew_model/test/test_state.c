/* US1 — correct brew state at every moment (specs/003-brew-model/spec.md). */
#include "brew_model.h"
#include "test_runner.h"

static const brew_thresholds_t DEF = BREW_THRESHOLDS_DEFAULT_INIT;
static const brew_thresholds_t FAST = { 60u, 120u, 180u, 240u };

static void us1_idle_any_elapsed(void)
{
    CHECK_EQ_INT(brew_state_for(false, 0u, &DEF), BREW_IDLE);
    CHECK_EQ_INT(brew_state_for(false, 1500u, &DEF), BREW_IDLE);
    CHECK_EQ_INT(brew_state_for(false, UINT32_MAX, &DEF), BREW_IDLE);
}

static void us1_default_boundaries(void)
{
    /* Spec US1 scenario 2: each threshold belongs to the later state. */
    CHECK_EQ_INT(brew_state_for(true, 1499u, &DEF), BREW_BREWING);
    CHECK_EQ_INT(brew_state_for(true, 1500u, &DEF), BREW_FRESH);
    CHECK_EQ_INT(brew_state_for(true, 2399u, &DEF), BREW_FRESH);
    CHECK_EQ_INT(brew_state_for(true, 2400u, &DEF), BREW_PERFECT);
    CHECK_EQ_INT(brew_state_for(true, 7199u, &DEF), BREW_PERFECT);
    CHECK_EQ_INT(brew_state_for(true, 7200u, &DEF), BREW_OVER);
    CHECK_EQ_INT(brew_state_for(true, 10799u, &DEF), BREW_OVER);
    CHECK_EQ_INT(brew_state_for(true, 10800u, &DEF), BREW_SPOILED);
    /* +1 s past each threshold */
    CHECK_EQ_INT(brew_state_for(true, 1501u, &DEF), BREW_FRESH);
    CHECK_EQ_INT(brew_state_for(true, 2401u, &DEF), BREW_PERFECT);
    CHECK_EQ_INT(brew_state_for(true, 7201u, &DEF), BREW_OVER);
    CHECK_EQ_INT(brew_state_for(true, 10801u, &DEF), BREW_SPOILED);
}

static void us1_zero_is_brewing(void)
{
    CHECK_EQ_INT(brew_state_for(true, 0u, &DEF), BREW_BREWING);
    CHECK_EQ_INT(brew_state_for(true, 0u, &FAST), BREW_BREWING);
}

static void us1_fast_boundaries(void)
{
    const brew_state_t before[4] = { BREW_BREWING, BREW_FRESH, BREW_PERFECT, BREW_OVER };
    const brew_state_t at[4] = { BREW_FRESH, BREW_PERFECT, BREW_OVER, BREW_SPOILED };
    const uint32_t th[4] = { FAST.t_fresh_s, FAST.t_perfect_s, FAST.t_over_s, FAST.t_spoiled_s };
    for (int i = 0; i < 4; i++) {
        CHECK_EQ_INT(brew_state_for(true, th[i] - 1u, &FAST), before[i]);
        CHECK_EQ_INT(brew_state_for(true, th[i], &FAST), at[i]);
        CHECK_EQ_INT(brew_state_for(true, th[i] + 1u, &FAST), at[i]);
    }
}

static void us1_far_past_spoiled(void)
{
    CHECK_EQ_INT(brew_state_for(true, 2592000u, &DEF), BREW_SPOILED); /* 30 days */
    CHECK_EQ_INT(brew_state_for(true, UINT32_MAX, &DEF), BREW_SPOILED);
}

static void us1_invalid_thresholds_safe(void)
{
    const brew_thresholds_t equal = { 600u, 600u, 600u, 600u };
    const brew_thresholds_t zero = { 0u, 0u, 0u, 0u };
    brew_state_t s = brew_state_for(true, 300u, &equal);
    CHECK(s >= BREW_IDLE && s < BREW_STATE_COUNT);
    s = brew_state_for(true, 0u, &zero);
    CHECK(s >= BREW_IDLE && s < BREW_STATE_COUNT);
    CHECK_EQ_INT(brew_state_for(true, 100u, NULL), BREW_IDLE);
}

static void us1_threshold_change_recomputes(void)
{
    /* Spec edge case / FR-7: the model is stateless, the next query uses the new thresholds. */
    const brew_thresholds_t shorter = { 1500u, 1800u, 7200u, 10800u };
    const brew_thresholds_t longer = { 2400u, 3000u, 7200u, 10800u };
    CHECK_EQ_INT(brew_state_for(true, 2000u, &DEF), BREW_FRESH);
    CHECK_EQ_INT(brew_state_for(true, 2000u, &shorter), BREW_PERFECT); /* forward jump (AC-11) */
    CHECK_EQ_INT(brew_state_for(true, 2000u, &longer), BREW_BREWING);  /* backwards is valid */
}

void state_register(void)
{
    TEST_REGISTER(us1_threshold_change_recomputes);
    TEST_REGISTER(us1_idle_any_elapsed);
    TEST_REGISTER(us1_default_boundaries);
    TEST_REGISTER(us1_zero_is_brewing);
    TEST_REGISTER(us1_fast_boundaries);
    TEST_REGISTER(us1_far_past_spoiled);
    TEST_REGISTER(us1_invalid_thresholds_safe);
}
