#ifndef TEST_FRAMEWORK_H
#define TEST_FRAMEWORK_H

#include <stdio.h>

/* Minimal dependency-free test harness. Counters live in test_main.c. */
extern int tests_run;
extern int tests_failed;

#define CHECK(cond, msg)                                                        \
    do {                                                                        \
        tests_run++;                                                            \
        if (!(cond)) {                                                          \
            tests_failed++;                                                     \
            printf("  [FAIL] %s (%s:%d): %s\n", __func__, __FILE__, __LINE__,   \
                   msg);                                                        \
        }                                                                       \
    } while (0)

#define CHECK_INT_EQ(actual, expected, msg)                                     \
    do {                                                                        \
        tests_run++;                                                            \
        long _a = (long) (actual);                                              \
        long _e = (long) (expected);                                            \
        if (_a != _e) {                                                         \
            tests_failed++;                                                     \
            printf("  [FAIL] %s (%s:%d): %s (attendu %ld, obtenu %ld)\n",       \
                   __func__, __FILE__, __LINE__, msg, _e, _a);                  \
        }                                                                       \
    } while (0)

#define RUN_SUITE(fn)                                                           \
    do {                                                                        \
        printf("== %s ==\n", #fn);                                              \
        fn();                                                                   \
    } while (0)

#endif /* TEST_FRAMEWORK_H */
