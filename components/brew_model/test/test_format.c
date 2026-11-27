/* US3 — elapsed-time text (specs/003-brew-model/spec.md). */
#include <string.h>

#include "brew_model.h"
#include "test_runner.h"

static const char *fmt(uint32_t s)
{
    static char buf[BREW_ELAPSED_TEXT_MAX];
    brew_format_elapsed(s, buf, sizeof buf);
    return buf;
}

static void us3_below_hour(void)
{
    CHECK_STR(fmt(0u), "00:00");
    CHECK_STR(fmt(59u), "00:59");
    CHECK_STR(fmt(61u), "01:01");
    CHECK_STR(fmt(3599u), "59:59");
}

static void us3_hours(void)
{
    CHECK_STR(fmt(3600u), "1:00:00");
    CHECK_STR(fmt(3661u), "1:01:01");
    CHECK_STR(fmt(35999u), "9:59:59");
    CHECK_STR(fmt(359999u), "99:59:59");
}

static void us3_cap(void)
{
    CHECK_STR(fmt(360000u), "99:59:59");
    CHECK_STR(fmt(UINT32_MAX), "99:59:59");
}

static void us3_truncation(void)
{
    char buf[8];
    memset(buf, '#', sizeof buf);
    brew_format_elapsed(3661u, buf, 4u); /* "1:01:01" truncated to 3 chars + NUL */
    CHECK_STR(buf, "1:0");
    for (size_t i = 4; i < sizeof buf; i++) {
        CHECK_EQ_INT(buf[i], '#'); /* nothing written past len */
    }
}

static void us3_zero_len_and_null(void)
{
    char buf[4] = { 'x', 'y', 'z', '\0' };
    brew_format_elapsed(61u, buf, 0u);
    CHECK_STR(buf, "xyz");
    brew_format_elapsed(61u, NULL, 10u); /* must not crash */
    CHECK(1);
}

static void us3_max_len_constant(void)
{
    char buf[BREW_ELAPSED_TEXT_MAX];
    brew_format_elapsed(359999u, buf, sizeof buf);
    CHECK_STR(buf, "99:59:59");
    CHECK_EQ_U32(strlen("99:59:59") + 1u, (unsigned)BREW_ELAPSED_TEXT_MAX);
}

void format_register(void)
{
    TEST_REGISTER(us3_below_hour);
    TEST_REGISTER(us3_hours);
    TEST_REGISTER(us3_cap);
    TEST_REGISTER(us3_truncation);
    TEST_REGISTER(us3_zero_len_and_null);
    TEST_REGISTER(us3_max_len_constant);
}
