/*
 * CatFind C conformance tests. Plain C99, no test framework.
 * Exits non-zero on the first batch of failures; prints PASS on success.
 */

#include "catfind.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int checks = 0;
static int failures = 0;

#define CHECK(cond)                                                        \
    do {                                                                   \
        checks++;                                                          \
        if (!(cond)) {                                                     \
            failures++;                                                    \
            printf("FAIL (%s:%d): %s\n", __FILE__, __LINE__, #cond);       \
        }                                                                  \
    } while (0)

typedef cf_int (*cf_numeric_fn)(const cf_int *, size_t, cf_int);

/* Every present value must be found (index valid, value matches);
 * every absent value must yield CF_NOT_FOUND. */
static void
check_guaranteed(cf_numeric_fn fn, const char *name, const cf_int *a, size_t n,
                 const cf_int *present, size_t np,
                 const cf_int *absent, size_t na)
{
    for (size_t i = 0; i < np; i++) {
        cf_int r = fn(a, n, present[i]);
        if (r < 0 || (size_t)r >= n || a[r] != present[i]) {
            failures++;
            printf("FAIL %s: present value %lld not found correctly\n",
                   name, (long long)present[i]);
        }
        checks++;
    }
    for (size_t i = 0; i < na; i++) {
        if (fn(a, n, absent[i]) != CF_NOT_FOUND) {
            failures++;
            printf("FAIL %s: absent value %lld reported as found\n",
                   name, (long long)absent[i]);
        }
        checks++;
    }
}

/* cat_lite trades completeness for speed: only check it on friendly data. */
static void
check_lite_friendly(const cf_int *a, size_t n,
                    const cf_int *present, size_t np,
                    const cf_int *absent, size_t na)
{
    check_guaranteed(cf_cat_lite, "cat_lite", a, n, present, np, absent, na);
}

static cf_int *make_arith(size_t n, cf_int step, cf_int offset)
{
    cf_int *a = (cf_int *)malloc(n * sizeof(cf_int));
    for (size_t i = 0; i < n; i++)
        a[i] = offset + (cf_int)i * step;
    return a;
}

static void run_numeric_tests(void)
{
    const cf_int six[]   = { 1, 3, 5, 7, 9, 11 };
    const cf_int neg[]   = { -100, -5, -2, 0, 3, 8 };
    const cf_int dup[]   = { 3, 3, 3, 7, 7, 9 };
    const cf_int one[]   = { 7 };
    const cf_int equal[] = { 5, 5, 5 };
    size_t six_n = sizeof(six) / sizeof(six[0]);
    size_t neg_n = sizeof(neg) / sizeof(neg[0]);
    size_t dup_n = sizeof(dup) / sizeof(dup[0]);

    /* small array: single-occurrence hits must give the exact index */
    CHECK(cf_cat_standard(six, six_n, 5) == 2);
    CHECK(cf_cat_standard(six, six_n, 7) == 3);
    CHECK(cf_cat_standard(six, six_n, 1) == 0);
    CHECK(cf_cat_standard(six, six_n, 11) == 5);
    CHECK(cf_cat_ultra(six, six_n, 5) == 2);
    CHECK(cf_cat_ultra(six, six_n, 11) == 5);
    CHECK(cf_cat_adaptive(six, six_n, 9) == 4);
    CHECK(cf_cat_adv_cp(six, six_n, 3) == 1);

    /* duplicates: any matching index is fine, value must match */
    cf_int dup_present[] = { 3, 7, 9 };
    cf_int dup_absent[]  = { 1, 4, 5, 8, 10 };
    cf_int small_present[] = { 1, 3, 5, 7, 9, 11 };
    cf_int small_absent[]  = { 0, 2, 4, 6, 8, 10, 12, -3, 100 };
    cf_int neg_absent[]    = { 1, 4, 6, 7, 9, 12, -3, 100 };
    cf_int exp_absent[]    = { 3, 5, 6, 7, 9, 11, 13, 24 };
    check_guaranteed(cf_cat_standard, "cat_standard", dup, dup_n,
                     dup_present, 3, dup_absent, 5);
    check_guaranteed(cf_cat_adaptive, "cat_adaptive", dup, dup_n,
                     dup_present, 3, dup_absent, 5);
    check_guaranteed(cf_cat_ultra, "cat_ultra", dup, dup_n,
                     dup_present, 3, dup_absent, 5);
    check_guaranteed(cf_cat_adv_cp, "cat_adv_cp", dup, dup_n,
                     dup_present, 3, dup_absent, 5);
    check_guaranteed(cf_cat_standard, "cat_standard", six, six_n,
                     small_present, 6, small_absent, 9);
    check_guaranteed(cf_cat_adaptive, "cat_adaptive", six, six_n,
                     small_present, 6, small_absent, 9);
    check_guaranteed(cf_cat_ultra, "cat_ultra", six, six_n,
                     small_present, 6, small_absent, 9);
    check_guaranteed(cf_cat_adv_cp, "cat_adv_cp", six, six_n,
                     small_present, 6, small_absent, 9);
    check_guaranteed(cf_cat_standard, "cat_standard", neg, neg_n,
                     neg, neg_n, neg_absent, 8);
    check_guaranteed(cf_cat_adaptive, "cat_adaptive", neg, neg_n,
                     neg, neg_n, neg_absent, 8);
    check_guaranteed(cf_cat_ultra, "cat_ultra", neg, neg_n,
                     neg, neg_n, neg_absent, 8);
    check_guaranteed(cf_cat_adv_cp, "cat_adv_cp", neg, neg_n,
                     neg, neg_n, neg_absent, 8);

    /* single element & all-equal arrays (div-by-zero regression) */
    CHECK(cf_cat_standard(one, 1, 7) == 0);
    CHECK(cf_cat_standard(one, 1, 3) == CF_NOT_FOUND);
    CHECK(cf_cat_standard(one, 1, 9) == CF_NOT_FOUND);
    CHECK(cf_cat_ultra(one, 1, 7) == 0);
    CHECK(cf_cat_adaptive(one, 1, 7) == 0);
    CHECK(cf_cat_adv_cp(one, 1, 7) == 0);
    CHECK(cf_cat_lite(one, 1, 7) == 0);
    {
        cf_int r = cf_cat_standard(equal, 3, 5);
        CHECK(r >= 0 && r < 3 && equal[r] == 5);
        r = cf_cat_ultra(equal, 3, 5);
        CHECK(r >= 0 && r < 3 && equal[r] == 5);
        r = cf_cat_adaptive(equal, 3, 5);
        CHECK(r >= 0 && r < 3 && equal[r] == 5);
        r = cf_cat_adv_cp(equal, 3, 5);
        CHECK(r >= 0 && r < 3 && equal[r] == 5);
        r = cf_cat_lite(equal, 3, 5);
        CHECK(r >= 0 && r < 3 && equal[r] == 5);
        CHECK(cf_cat_standard(equal, 3, 2) == CF_NOT_FOUND);
        CHECK(cf_cat_ultra(equal, 3, 9) == CF_NOT_FOUND);
        CHECK(cf_cat_adaptive(equal, 3, 4) == CF_NOT_FOUND);
        CHECK(cf_cat_adv_cp(equal, 3, 6) == CF_NOT_FOUND);
        CHECK(cf_cat_lite(equal, 3, 1) == CF_NOT_FOUND);
    }

    /* uniform arithmetic arrays (cat_lite's home turf) */
    {
        size_t n = 1000;
        cf_int *u = make_arith(n, 4, 0);
        cf_int *present = make_arith(n, 4, 0);        /* 0,4,8,... */
        cf_int *absent = make_arith(500, 4, 2);       /* 2,6,...   */
        cf_int u_absent_mid[3] = { 1, 4 * 21 + 1, 4 * 500 + 3 };
        cf_int lite_absent[4] = { 2, 6, 999, 4 * 999 + 2 };
        check_guaranteed(cf_cat_standard, "cat_standard(uniform)", u, n,
                         present, n, absent, 500);
        check_guaranteed(cf_cat_adaptive, "cat_adaptive(uniform)", u, n,
                         present, n, absent, 500);
        check_guaranteed(cf_cat_ultra, "cat_ultra(uniform)", u, n,
                         present, n, absent, 500);
        check_guaranteed(cf_cat_adv_cp, "cat_adv_cp(uniform)", u, n,
                         present, n, u_absent_mid, 3);
        check_lite_friendly(u, n, present, n, lite_absent, 4);
        free(u);
        free(present);
        free(absent);
    }

    /* exponential distribution: cat_adaptive/ultra/adv_cp stay correct;
     * cat_lite is skipped by design (documented tradeoff). */
    {
        size_t n = 41;
        cf_int e[41];
        for (size_t i = 0; i < n; i++)
            e[i] = (cf_int)1 << i;
        check_guaranteed(cf_cat_standard, "cat_standard(exponential)", e, n,
                         e, n, exp_absent, 8);
        check_guaranteed(cf_cat_adaptive, "cat_adaptive(exponential)", e, n,
                         e, n, exp_absent, 8);
        check_guaranteed(cf_cat_ultra, "cat_ultra(exponential)", e, n,
                         e, n, exp_absent, 8);
        check_guaranteed(cf_cat_adv_cp, "cat_adv_cp(exponential)", e, n,
                         e, n, exp_absent, 8);
    }

    /* clustered duplicates with far-away targets */
    {
        size_t n = 2003; /* 2000 tens, then 40..43 */
        cf_int *c = (cf_int *)malloc(n * sizeof(cf_int));
        for (size_t i = 0; i < 2000; i++)
            c[i] = 10;
        c[2000] = 40;
        c[2001] = 41;
        c[2002] = 43;
        cf_int present[5] = { 10, 40, 41, 43 };
        cf_int absent[5] = { 9, 11, 39, 42, 44 };
        check_guaranteed(cf_cat_standard, "cat_standard(clustered)", c, n,
                         present, 4, absent, 5);
        check_guaranteed(cf_cat_adaptive, "cat_adaptive(clustered)", c, n,
                         present, 4, absent, 5);
        check_guaranteed(cf_cat_ultra, "cat_ultra(clustered)", c, n,
                         present, 4, absent, 5);
        check_guaranteed(cf_cat_adv_cp, "cat_adv_cp(clustered)", c, n,
                         present, 4, absent, 5);
        free(c);
    }

    /* large uniform array inc. boundary targets */
    {
        size_t n = 100000;
        cf_int *big = make_arith(n, 3, 0);
        cf_int edge[2] = { 0, 3 * (cf_int)(n - 1) };
        cf_int absent[3] = { 1, 3 * 50000 + 1, 3 * (cf_int)n };
        check_guaranteed(cf_cat_standard, "cat_standard(big)", big, n,
                         edge, 2, absent, 3);
        check_guaranteed(cf_cat_adaptive, "cat_adaptive(big)", big, n,
                         edge, 2, absent, 3);
        check_guaranteed(cf_cat_ultra, "cat_ultra(big)", big, n,
                         edge, 2, absent, 3);
        check_guaranteed(cf_cat_adv_cp, "cat_adv_cp(big)", big, n,
                         edge, 2, absent, 3);
        check_lite_friendly(big, n, edge, 2, absent, 3);
        free(big);
    }

    /* degenerate calls */
    CHECK(cf_cat_standard(NULL, 0, 1) == CF_NOT_FOUND);
    CHECK(cf_cat_ultra(six, 0, 1) == CF_NOT_FOUND);
    CHECK(cf_cat_adaptive(NULL, 3, 1) == CF_NOT_FOUND);
    CHECK(cf_cat_adv_cp(six, 0, 1) == CF_NOT_FOUND);
    CHECK(cf_cat_lite(NULL, 3, 1) == CF_NOT_FOUND);
}

static void run_string_tests(void)
{
    static const char ctrl_bytes[] = { 'a', 'b', 0x01, 'c' };
    static const char ws_bytes[] = { 'a', '\t', 'b', '\n', 'c', '\x0b',
                                     'd', '\r', 'e', '\x0c' };
    static const char del_stx[] = { 0x01, 0x7f };

    /* Single-occurrence expectations match the Python reference:
     * sorted byte list of "catfind" = 97,99,100,102,105,110,116. */
    CHECK(cf_string_cat_standard("catfind", 7, 't', 0, -1, 0) == 6);
    CHECK(cf_string_cat_standard("catfind", 7, 'c', 0, -1, 0) == 1);
    CHECK(cf_string_cat_standard("catfind", 7, 'z', 0, -1, 0) == CF_NOT_FOUND);

    cf_int (*sf[5])(const char *, size_t, cf_int, long long, long long, int) = {
        cf_string_cat_lite, cf_string_cat_standard, cf_string_cat_adaptive,
        cf_string_cat_ultra, cf_string_cat_adv_cp
    };

    /* all flavors agree on "catfind" singletons and misses */
    for (int i = 0; i < 5; i++) {
        CHECK(sf[i]("catfind", 7, 't', 0, -1, 0) == 6);
        CHECK(sf[i]("catfind", 7, 'a', 0, -1, 0) == 0);
        CHECK(sf[i]("catfind", 7, 'z', 0, -1, 0) == CF_NOT_FOUND);
        CHECK(sf[i](ctrl_bytes, 4, 0x01, 0, -1, 0) == CF_INVALID_INPUT);
        CHECK(sf[i]("catfind", 7, 0x01, 0, -1, 0) == CF_NOT_FOUND);
        CHECK(sf[i]("banana", 6, 'n', 0, -1, 0) >= 3); /* sorted: 97x3 then 110x3 */
        CHECK(sf[i]("hello world", 11, 'w', 0, -1, 0) == 10);
        CHECK(sf[i]("", 0, 'a', 0, -1, 0) == CF_NOT_FOUND);
        CHECK(sf[i](NULL, 0, 'a', 0, -1, 0) == CF_NOT_FOUND);
        CHECK(sf[i](NULL, 4, 'a', 0, -1, 0) == CF_INVALID_INPUT);
        CHECK(sf[i]("abc", 3, (cf_int)256, 0, -1, 0) == CF_NOT_FOUND);
    }

    /* duplicate characters land on any matching ordinal */
    for (int i = 0; i < 5; i++) {
        cf_int r = sf[i]("banana", 6, 'a', 0, -1, 0);
        CHECK(r >= 0 && r < 3);
    }

    /* slice semantics */
    for (int i = 0; i < 5; i++) {
        /* "hello world"[0:5] = "hello"; sorted = 101,104,108,108,111 */
        CHECK(sf[i]("hello world", 11, 'h', 0, 5, 0) == 1);
        CHECK(sf[i]("hello world", 11, 'o', 0, 5, 0) == 4);
        CHECK(sf[i]("hello world", 11, 'w', 0, 5, 0) == CF_NOT_FOUND);
        /* negative end: "abcdef"[0:-3] = "abc" */
        CHECK(sf[i]("abcdef", 6, 'c', 0, -3, 0) == 2);
        CHECK(sf[i]("abcdef", 6, 'd', 0, -3, 0) == CF_NOT_FOUND);
        /* negative start: "abcdef"[-3:] = "def" */
        CHECK(sf[i]("abcdef", 6, 'd', -3, -1, 0) == 0);
        CHECK(sf[i]("abcdef", 6, 'f', -3, -1, 0) == 2);
        CHECK(sf[i]("abcdef", 6, 'a', -3, -1, 0) == CF_NOT_FOUND);
        /* out-of-range slice -> empty -> not found, not an error */
        CHECK(sf[i]("abcdef", 6, 'a', 7, -1, 0) == CF_NOT_FOUND);
        CHECK(sf[i]("abcdef", 6, 'a', 2, 2, 0) == CF_NOT_FOUND);
    }

    /* printable validation */
    CHECK(cf_string_ordinals(ctrl_bytes, 4, 0, -1, 0, NULL)
          == CF_INVALID_INPUT); /* 0x01 is not printable (NULL out: fails first) */
    CHECK(cf_string_ordinals(ctrl_bytes, 4, 2, -1, 0, NULL)
          == CF_INVALID_INPUT);
    {
        cf_int ord[10];
        long long count = cf_string_ordinals(ctrl_bytes, 4, 0, -1, 1, ord);
        CHECK(count == 4);
        /* sorted = 0x01, 'a', 'b', 'c' */
        CHECK(ord[0] == 0x01 && ord[1] == 'a' && ord[2] == 'b' && ord[3] == 'c');
        count = cf_string_ordinals("cat", 3, 0, -1, 0, ord);
        CHECK(count == 3 && ord[0] == 'a' && ord[1] == 'c' && ord[2] == 't');
        /* whitespace IS printable (Python string.printable) */
        count = cf_string_ordinals(ws_bytes, 10, 0, -1, 0, ord);
        CHECK(count == 10);
    }

    /* allowed control bytes are then searchable */
    CHECK(cf_string_cat_standard(del_stx, 2, 0x7f, 0, -1, 1) == 1);
}


int main(void)
{
    run_numeric_tests();
    run_string_tests();

    if (failures) {
        printf("%d/%d checks FAILED\n", failures, checks);
        return 1;
    }
    printf("PASS c: %d checks\n", checks);
    return 0;
}
