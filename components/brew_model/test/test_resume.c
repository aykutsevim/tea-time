/* Brew power-cut resume arithmetic boundary tests (FR-14, specs/008-time-sync/). */
#include "brew_model.h"
#include "test_runner.h"

static void resume_absent_or_invalid_saved(void)
{
    uint32_t out = 1234u;
    CHECK(!brew_resume_elapsed_s(0, 1732800000LL, &out));
    CHECK(out == 1234u); /* untouched */
    CHECK(!brew_resume_elapsed_s(-100, 1732800000LL, &out));
    CHECK(out == 1234u);
}

static void resume_future_rejected(void)
{
    uint32_t out = 77u;
    CHECK(!brew_resume_elapsed_s(1732800001LL, 1732800000LL, &out));
    CHECK(out == 77u);
    CHECK(!brew_resume_elapsed_s(1732803600LL, 1732800000LL, &out));
    CHECK(out == 77u);
}

static void resume_valid_boundaries(void)
{
    uint32_t out = 999u;
    const int64_t t0 = 1732800000LL;

    /* 0 s elapsed */
    CHECK(brew_resume_elapsed_s(t0, t0, &out));
    CHECK(out == 0u);

    /* 7 minutes elapsed (AC-22: 5 min brewing + 2 min power cut) */
    CHECK(brew_resume_elapsed_s(t0, t0 + 420LL, &out));
    CHECK(out == 420u);

    /* Exact 7-day cap (604800 s) accepted */
    CHECK(brew_resume_elapsed_s(t0, t0 + (int64_t)BREW_RESUME_MAX_AGE_S, &out));
    CHECK(out == BREW_RESUME_MAX_AGE_S);

    /* NULL out pointer allowed */
    CHECK(brew_resume_elapsed_s(t0, t0 + 60LL, NULL));
}

static void resume_over_7_days_discarded(void)
{
    uint32_t out = 55u;
    const int64_t t0 = 1732800000LL;
    CHECK(!brew_resume_elapsed_s(t0, t0 + (int64_t)BREW_RESUME_MAX_AGE_S + 1LL, &out));
    CHECK(out == 55u);
    CHECK(!brew_resume_elapsed_s(t0, t0 + 30LL * 86400LL, &out));
    CHECK(out == 55u);
}

void resume_register(void)
{
    TEST_REGISTER(resume_absent_or_invalid_saved);
    TEST_REGISTER(resume_future_rejected);
    TEST_REGISTER(resume_valid_boundaries);
    TEST_REGISTER(resume_over_7_days_discarded);
}
