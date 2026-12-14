/*
 * Tiny self-written test helper for Ishidatami (no external framework).
 *
 * A test file defines cases with TEST(name) { ... } and lists them in main():
 *
 *     int main(int argc, char **argv)
 *     {
 *         static const it_case cases[] = { IT_CASE(first), IT_CASE(second) };
 *         return it_main("test_x", cases, sizeof cases / sizeof cases[0], argc, argv);
 *     }
 *
 * With no argument every case runs; with a case name only that one runs. CMake registers
 * every TEST() of a file as its own CTest test by scanning the source, so each case is a
 * separate CTest entry. A case fails when any IT_CHECK* in it fails.
 */
#ifndef ISHIDATAMI_TEST_H
#define ISHIDATAMI_TEST_H

#include "chakai_fake.h"

#include <stdio.h>
#include <string.h>

typedef struct {
    const char *name;
    void (*fn)(void);
} it_case;

static int it_failures = 0; /* failed checks in the running case */

#define TEST(name) static void name(void)
#define IT_CASE(name) { #name, name }

#define IT_CHECK(cond) \
    do { \
        if (!(cond)) { \
            it_failures++; \
            fprintf(stderr, "%s:%d: CHECK FAILED: %s\n", __FILE__, __LINE__, #cond); \
        } \
    } while (0)

#define IT_CHECK_EQ(actual, expected) \
    do { \
        long long it_a = (long long)(actual); \
        long long it_e = (long long)(expected); \
        if (it_a != it_e) { \
            it_failures++; \
            fprintf(stderr, "%s:%d: CHECK FAILED: %s == %s (got %lld, expected %lld)\n", \
                    __FILE__, __LINE__, #actual, #expected, it_a, it_e); \
        } \
    } while (0)

/* Compare two strings; on a mismatch print both with ESC shown as \e. */
#define IT_CHECK_STR(actual, expected) \
    do { \
        const char *it_sa = (actual); \
        const char *it_se = (expected); \
        if (it_sa == NULL || strcmp(it_sa, it_se) != 0) { \
            char it_va[2048]; \
            char it_ve[2048]; \
            it_failures++; \
            cf_visible(it_sa, it_va, sizeof it_va); \
            cf_visible(it_se, it_ve, sizeof it_ve); \
            fprintf(stderr, "%s:%d: CHECK FAILED: %s\n   got:      %s\n   expected: %s\n", \
                    __FILE__, __LINE__, #actual, it_va, it_ve); \
        } \
    } while (0)

#define ESC "\x1b"

static inline int it_run_case(const it_case *c)
{
    it_failures = 0;
    c->fn();
    if (it_failures != 0) {
        printf("[FAIL] %s (%d failed checks)\n", c->name, it_failures);
        return 1;
    }
    printf("[ OK ] %s\n", c->name);
    return 0;
}

static inline int it_main(const char *suite, const it_case *cases, size_t n, int argc, char **argv)
{
    size_t i;
    int failed = 0;

    if (argc > 1) {
        for (i = 0; i < n; i++) {
            if (strcmp(cases[i].name, argv[1]) == 0) {
                return it_run_case(&cases[i]);
            }
        }
        fprintf(stderr, "%s: unknown test case \"%s\" (not listed in main?)\n", suite, argv[1]);
        return 2;
    }
    for (i = 0; i < n; i++) {
        failed += it_run_case(&cases[i]);
    }
    printf("%s: %d of %d cases failed\n", suite, failed, (int)n);
    return failed != 0;
}

#endif /* ISHIDATAMI_TEST_H */
