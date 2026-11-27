/*
 * Minimal host test runner (specs/003-brew-model/research.md R3).
 * Each test group file defines `void <group>_register(void)` that calls test_add() for its cases.
 * Exactly one translation unit (test_main.c) defines TEST_RUNNER_IMPLEMENTATION before including.
 */
#ifndef TEST_RUNNER_H
#define TEST_RUNNER_H

#include <stdint.h>
#include <stdio.h>
#include <string.h>

typedef void (*test_fn_t)(void);

void test_add(const char *name, test_fn_t fn);
int test_run_all(void);
void test_fail(const char *file, int line, const char *msg);

#define CHECK(cond)                                                                          \
    do {                                                                                     \
        if (!(cond)) {                                                                       \
            test_fail(__FILE__, __LINE__, "CHECK(" #cond ")");                               \
        }                                                                                    \
    } while (0)

#define CHECK_EQ_U32(actual, expected)                                                       \
    do {                                                                                     \
        unsigned long a_ = (unsigned long)(actual);                                          \
        unsigned long e_ = (unsigned long)(expected);                                        \
        if (a_ != e_) {                                                                      \
            char m_[160];                                                                    \
            snprintf(m_, sizeof m_, "%s == %lu, expected %lu", #actual, a_, e_);             \
            test_fail(__FILE__, __LINE__, m_);                                               \
        }                                                                                    \
    } while (0)

#define CHECK_EQ_INT(actual, expected)                                                       \
    do {                                                                                     \
        long a_ = (long)(actual);                                                            \
        long e_ = (long)(expected);                                                          \
        if (a_ != e_) {                                                                      \
            char m_[160];                                                                    \
            snprintf(m_, sizeof m_, "%s == %ld, expected %ld", #actual, a_, e_);             \
            test_fail(__FILE__, __LINE__, m_);                                               \
        }                                                                                    \
    } while (0)

#define CHECK_STR(actual, expected)                                                          \
    do {                                                                                     \
        const char *a_ = (actual);                                                           \
        const char *e_ = (expected);                                                         \
        if (a_ == NULL || strcmp(a_, e_) != 0) {                                             \
            char m_[160];                                                                    \
            snprintf(m_, sizeof m_, "%s == \"%s\", expected \"%s\"", #actual,                \
                     a_ ? a_ : "(null)", e_);                                                \
            test_fail(__FILE__, __LINE__, m_);                                               \
        }                                                                                    \
    } while (0)

#ifdef TEST_RUNNER_IMPLEMENTATION

#define TEST_MAX_CASES 128

static struct {
    const char *name;
    test_fn_t fn;
} s_cases[TEST_MAX_CASES];
static int s_case_count;
static const char *s_current;
static int s_current_failed;
static int s_check_failures;

void test_add(const char *name, test_fn_t fn)
{
    if (s_case_count < TEST_MAX_CASES) {
        s_cases[s_case_count].name = name;
        s_cases[s_case_count].fn = fn;
        s_case_count++;
    } else {
        fprintf(stderr, "too many test cases (max %d): %s\n", TEST_MAX_CASES, name);
    }
}

void test_fail(const char *file, int line, const char *msg)
{
    fprintf(stderr, "FAIL %s  %s:%d  %s\n", s_current ? s_current : "?", file, line, msg);
    s_current_failed = 1;
    s_check_failures++;
}

int test_run_all(void)
{
    int failed_cases = 0;
    for (int i = 0; i < s_case_count; i++) {
        s_current = s_cases[i].name;
        s_current_failed = 0;
        s_cases[i].fn();
        failed_cases += s_current_failed;
    }
    printf("%d tests, %d failures (%d failed checks)\n", s_case_count, failed_cases, s_check_failures);
    return failed_cases;
}

#endif /* TEST_RUNNER_IMPLEMENTATION */

#define TEST_REGISTER(fn) test_add(#fn, fn)

#endif /* TEST_RUNNER_H */
