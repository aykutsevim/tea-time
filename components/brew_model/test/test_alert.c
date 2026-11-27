/* US5 — which alert to play after a state change; stable state names (specs/003-brew-model/spec.md). */
#include "brew_model.h"
#include "test_runner.h"

static void us5_forward_single(void)
{
    CHECK_EQ_INT(brew_alert_state(BREW_BREWING, BREW_FRESH), BREW_FRESH);
    CHECK_EQ_INT(brew_alert_state(BREW_FRESH, BREW_PERFECT), BREW_PERFECT);
    CHECK_EQ_INT(brew_alert_state(BREW_OVER, BREW_SPOILED), BREW_SPOILED);
}

static void us5_forward_jump(void)
{
    CHECK_EQ_INT(brew_alert_state(BREW_BREWING, BREW_OVER), BREW_OVER);
    CHECK_EQ_INT(brew_alert_state(BREW_BREWING, BREW_SPOILED), BREW_SPOILED);
}

static void us5_start(void)
{
    CHECK_EQ_INT(brew_alert_state(BREW_IDLE, BREW_BREWING), BREW_BREWING);
}

static void us5_no_alert(void)
{
    CHECK_EQ_INT(brew_alert_state(BREW_FRESH, BREW_FRESH), BREW_IDLE);     /* same state */
    CHECK_EQ_INT(brew_alert_state(BREW_PERFECT, BREW_FRESH), BREW_IDLE);   /* backwards */
    CHECK_EQ_INT(brew_alert_state(BREW_SPOILED, BREW_IDLE), BREW_IDLE);    /* reset */
    CHECK_EQ_INT(brew_alert_state(BREW_IDLE, BREW_IDLE), BREW_IDLE);
}

static void us5_out_of_range_enum(void)
{
    CHECK_EQ_INT(brew_alert_state(BREW_IDLE, BREW_STATE_COUNT), BREW_IDLE);
    CHECK_EQ_INT(brew_alert_state(BREW_IDLE, (brew_state_t)99), BREW_IDLE);
}

static void us5_names(void)
{
    CHECK_STR(brew_state_name(BREW_IDLE), "IDLE");
    CHECK_STR(brew_state_name(BREW_BREWING), "BREWING");
    CHECK_STR(brew_state_name(BREW_FRESH), "FRESH");
    CHECK_STR(brew_state_name(BREW_PERFECT), "PERFECT");
    CHECK_STR(brew_state_name(BREW_OVER), "OVER_STEEPED");
    CHECK_STR(brew_state_name(BREW_SPOILED), "SPOILED");
    CHECK_STR(brew_state_name(BREW_STATE_COUNT), "?");
    CHECK_STR(brew_state_name((brew_state_t)99), "?");
}

void alert_register(void)
{
    TEST_REGISTER(us5_forward_single);
    TEST_REGISTER(us5_forward_jump);
    TEST_REGISTER(us5_start);
    TEST_REGISTER(us5_no_alert);
    TEST_REGISTER(us5_out_of_range_enum);
    TEST_REGISTER(us5_names);
}
