/* Quiet-hours window matching boundary tests (FR-34, SC-007, specs/006-sound-alerts/). */
#include "brew_model.h"
#include "test_runner.h"

static void quiet_disabled(void)
{
    CHECK(!brew_quiet_hours_active(false, 23u * 60u, 7u * 60u, 0u));
    CHECK(!brew_quiet_hours_active(false, 13u * 60u, 14u * 60u, 13u * 60u + 30u));
}

static void quiet_daytime_window(void)
{
    const uint16_t from = 13u * 60u; /* 13:00 */
    const uint16_t to = 14u * 60u;   /* 14:00 */
    CHECK(!brew_quiet_hours_active(true, from, to, from - 1u)); /* 12:59 */
    CHECK(brew_quiet_hours_active(true, from, to, from));       /* 13:00 */
    CHECK(brew_quiet_hours_active(true, from, to, to - 1u));    /* 13:59 */
    CHECK(!brew_quiet_hours_active(true, from, to, to));        /* 14:00 */
}

static void quiet_overnight_window(void)
{
    const uint16_t from = 23u * 60u; /* 23:00 */
    const uint16_t to = 7u * 60u;    /* 07:00 */
    CHECK(!brew_quiet_hours_active(true, from, to, from - 1u)); /* 22:59 */
    CHECK(brew_quiet_hours_active(true, from, to, from));       /* 23:00 */
    CHECK(brew_quiet_hours_active(true, from, to, 1439u));      /* 23:59 */
    CHECK(brew_quiet_hours_active(true, from, to, 0u));         /* 00:00 */
    CHECK(brew_quiet_hours_active(true, from, to, to - 1u));    /* 06:59 */
    CHECK(!brew_quiet_hours_active(true, from, to, to));        /* 07:00 */
    CHECK(!brew_quiet_hours_active(true, from, to, 12u * 60u)); /* 12:00 */
}

static void quiet_degenerate_and_invalid(void)
{
    /* Equal start and end -> inactive */
    CHECK(!brew_quiet_hours_active(true, 600u, 600u, 600u));
    CHECK(!brew_quiet_hours_active(true, 0u, 0u, 0u));
    /* Out-of-range minutes (>= 1440) -> false */
    CHECK(!brew_quiet_hours_active(true, 1440u, 420u, 0u));
    CHECK(!brew_quiet_hours_active(true, 1380u, 1440u, 1400u));
    CHECK(!brew_quiet_hours_active(true, 1380u, 420u, 1440u));
    CHECK(!brew_quiet_hours_active(true, 65535u, 420u, 0u));
}

void quiet_register(void)
{
    TEST_REGISTER(quiet_disabled);
    TEST_REGISTER(quiet_daytime_window);
    TEST_REGISTER(quiet_overnight_window);
    TEST_REGISTER(quiet_degenerate_and_invalid);
}
