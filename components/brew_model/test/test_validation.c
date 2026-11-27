/* US4 — threshold validation (specs/003-brew-model/spec.md, research R6). */
#include "brew_model.h"
#include "test_runner.h"

static brew_thresholds_result_t chk(uint32_t f, uint32_t p, uint32_t o, uint32_t s)
{
    const brew_thresholds_t t = { f, p, o, s };
    return brew_thresholds_check(&t);
}

static void us4_defaults_ok(void)
{
    const brew_thresholds_t d = BREW_THRESHOLDS_DEFAULT;
    CHECK_EQ_INT(brew_thresholds_check(&d), BREW_THRESHOLDS_OK);
    CHECK_EQ_U32(d.t_fresh_s, 1500u);
    CHECK_EQ_U32(d.t_perfect_s, 2400u);
    CHECK_EQ_U32(d.t_over_s, 7200u);
    CHECK_EQ_U32(d.t_spoiled_s, 10800u);
}

static void us4_fast_set_ok(void)
{
    CHECK_EQ_INT(chk(60u, 120u, 180u, 240u), BREW_THRESHOLDS_OK);
}

static void us4_limits_ok(void)
{
    CHECK_EQ_INT(chk(36000u, 36060u, 36120u, 86400u), BREW_THRESHOLDS_OK); /* fresh 600, spoiled 1440 min */
    CHECK_EQ_INT(chk(60u, 120u, 180u, 86400u), BREW_THRESHOLDS_OK);
}

static void us4_not_increasing(void)
{
    CHECK_EQ_INT(chk(2400u, 2400u, 7200u, 10800u), BREW_THRESHOLDS_NOT_INCREASING); /* equal fresh/perfect */
    CHECK_EQ_INT(chk(1500u, 7200u, 7200u, 10800u), BREW_THRESHOLDS_NOT_INCREASING); /* equal perfect/over */
    CHECK_EQ_INT(chk(1500u, 2400u, 10800u, 10800u), BREW_THRESHOLDS_NOT_INCREASING); /* equal over/spoiled */
    CHECK_EQ_INT(chk(2400u, 1500u, 7200u, 10800u), BREW_THRESHOLDS_NOT_INCREASING); /* decreasing */
    CHECK_EQ_INT(chk(1500u, 7200u, 2400u, 10800u), BREW_THRESHOLDS_NOT_INCREASING);
    CHECK_EQ_INT(chk(1500u, 2400u, 10800u, 7200u), BREW_THRESHOLDS_NOT_INCREASING);
}

static void us4_out_of_range(void)
{
    CHECK_EQ_INT(chk(0u, 2400u, 7200u, 10800u), BREW_THRESHOLDS_OUT_OF_RANGE);      /* fresh 0 min */
    CHECK_EQ_INT(chk(36060u, 36120u, 36180u, 86400u), BREW_THRESHOLDS_OUT_OF_RANGE); /* fresh 601 min */
    CHECK_EQ_INT(chk(1500u, 2400u, 7200u, 86460u), BREW_THRESHOLDS_OUT_OF_RANGE);   /* spoiled 1441 min */
}

static void us4_not_whole_minutes(void)
{
    CHECK_EQ_INT(chk(1530u, 2400u, 7200u, 10800u), BREW_THRESHOLDS_NOT_WHOLE_MINUTES);
    CHECK_EQ_INT(chk(1500u, 1530u + 900u, 7200u, 10800u), BREW_THRESHOLDS_NOT_WHOLE_MINUTES);
    CHECK_EQ_INT(chk(1500u, 2400u, 7230u, 10800u), BREW_THRESHOLDS_NOT_WHOLE_MINUTES);
    CHECK_EQ_INT(chk(1500u, 2400u, 7200u, 10830u), BREW_THRESHOLDS_NOT_WHOLE_MINUTES);
}

static void us4_order_of_checks(void)
{
    /* non-minute AND decreasing -> NOT_WHOLE_MINUTES (checked first) */
    CHECK_EQ_INT(chk(2430u, 1500u, 7200u, 10800u), BREW_THRESHOLDS_NOT_WHOLE_MINUTES);
    /* out of range AND decreasing -> OUT_OF_RANGE (checked second) */
    CHECK_EQ_INT(chk(0u, 0u, 0u, 0u), BREW_THRESHOLDS_OUT_OF_RANGE);
    CHECK_EQ_INT(chk(1500u, 2400u, 90000u, 86460u), BREW_THRESHOLDS_OUT_OF_RANGE);
}

static void us4_valid_wrapper(void)
{
    const brew_thresholds_t ok = BREW_THRESHOLDS_DEFAULT_INIT;
    const brew_thresholds_t bad = { 2400u, 1500u, 7200u, 10800u };
    CHECK(brew_thresholds_valid(&ok));
    CHECK(!brew_thresholds_valid(&bad));
}

static void us4_null(void)
{
    CHECK(brew_thresholds_check(NULL) != BREW_THRESHOLDS_OK);
    CHECK(!brew_thresholds_valid(NULL));
}

void validation_register(void)
{
    TEST_REGISTER(us4_defaults_ok);
    TEST_REGISTER(us4_fast_set_ok);
    TEST_REGISTER(us4_limits_ok);
    TEST_REGISTER(us4_not_increasing);
    TEST_REGISTER(us4_out_of_range);
    TEST_REGISTER(us4_not_whole_minutes);
    TEST_REGISTER(us4_order_of_checks);
    TEST_REGISTER(us4_valid_wrapper);
    TEST_REGISTER(us4_null);
}
