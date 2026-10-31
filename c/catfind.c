/*
 * CatFind - Fast search: Interpolation Search + Exponential Probing.
 * C core implementation. Faithful port of the Python reference (catfind/
 * find_method.py), with exact integer math (128-bit products) so results
 * never depend on floating point rounding.
 */

#include "catfind.h"

#include <stdlib.h>

/* Wide accumulator for interpolation products, avoids overflow and
 * (unlike the Python float math) is exact. */
#if defined(__SIZEOF_INT128__)
typedef __int128 cf_wide;
#else
typedef long double cf_wide; /* fallback: same truncation semantics */
#endif

/* ---------------------------------------------------------------- */
/* 1. CF LITE (for competitive programming)                          */
/* ---------------------------------------------------------------- */
cf_int cf_cat_lite(const cf_int *a, size_t n, cf_int x)
{
    if (!a || n == 0 || x < a[0] || x > a[n - 1])
        return CF_NOT_FOUND;

    /* All elements equal: interpolation would divide by zero. */
    if (a[0] == a[n - 1])
        return (a[0] == x) ? 0 : CF_NOT_FOUND;

    /* Interpolation jump. */
    cf_int p = (cf_int)(((cf_wide)(x - a[0]) * (cf_wide)(cf_int)(n - 1)) /
                        (cf_wide)(a[n - 1] - a[0]));
    if (p < 0) p = 0;
    else if (p > (cf_int)n - 1) p = (cf_int)n - 1;

    if (a[p] == x)
        return p;

    /* Small local scan (pounce) - usually enough for uniform data. */
    cf_int d = (a[p] < x) ? 1 : -1;
    for (cf_int i = 1; i <= 31; i++) {
        cf_int curr = p + i * d;
        if (curr < 0 || curr >= (cf_int)n)
            break;
        if (a[curr] == x)
            return curr;
        if ((d == 1 && a[curr] > x) || (d == -1 && a[curr] < x))
            break;
    }
    return CF_NOT_FOUND;
}

/* ---------------------------------------------------------------- */
/* 2. CF STANDARD                                                    */
/* ---------------------------------------------------------------- */
cf_int cf_cat_standard(const cf_int *arr, size_t n, cf_int target)
{
    if (!arr || n == 0)
        return CF_NOT_FOUND;

    cf_int v_min = arr[0], v_max = arr[n - 1];
    if (target < v_min || target > v_max)
        return CF_NOT_FOUND;
    if (v_max == v_min)
        return (v_min == target) ? 0 : CF_NOT_FOUND;

    /* Interpolation jump position. */
    cf_int pos = (cf_int)(((cf_wide)(target - v_min) * (cf_wide)(cf_int)(n - 1)) /
                          (cf_wide)(v_max - v_min));
    if (pos < 0) pos = 0;
    else if (pos > (cf_int)n - 1) pos = (cf_int)n - 1;
    if (arr[pos] == target)
        return pos;

    /* Binary search fallback on the remaining side for total reliability. */
    cf_int l, r;
    if (arr[pos] < target) { l = pos; r = (cf_int)n - 1; }
    else                   { l = 0;     r = pos; }
    while (l <= r) {
        cf_int m = l + (r - l) / 2;
        if (arr[m] == target) return m;
        if (arr[m] < target) l = m + 1;
        else r = m - 1;
    }
    return CF_NOT_FOUND;
}

/* ---------------------------------------------------------------- */
/* 3. CF ADAPTIVE (ultimate version)                                 */
/* ---------------------------------------------------------------- */
cf_int cf_cat_adaptive(const cf_int *arr, size_t n, cf_int target)
{
    if (!arr || n == 0)
        return CF_NOT_FOUND;

    cf_int lo = 0, hi = (cf_int)n - 1;
    cf_int v_lo = arr[0], v_hi = arr[hi];
    if (target < v_lo || target > v_hi)
        return CF_NOT_FOUND;
    if (v_hi == v_lo) /* all elements are the same or only one element */
        return (arr[0] == target) ? 0 : CF_NOT_FOUND;

    /* Step 1: interpolation jump. */
    cf_int pos = lo + (cf_int)(((cf_wide)(hi - lo) * (cf_wide)(target - v_lo)) /
                               (cf_wide)(v_hi - v_lo));
    if (pos < lo) pos = lo;
    else if (pos > hi) pos = hi;

    if (arr[pos] == target)
        return pos;

    /* Small local linear scan around `pos` (pounce). */
    const cf_int POUNCE_RANGE = 5;
    for (cf_int i = 1; i <= POUNCE_RANGE; i++) {
        if (pos + i <= hi && arr[pos + i] == target) return pos + i;
        if (pos - i >= lo && arr[pos - i] == target) return pos - i;
    }

    /* Step 2: exponential probing (adaptive pounce). */
    cf_int b = 1, l, r;
    if (arr[pos] < target) {
        cf_int c_lo = pos, c_hi = hi;
        while (c_lo + b <= c_hi && arr[c_lo + b] < target) {
            c_lo += b;
            b <<= 1;
        }
        l = c_lo;
        r = (c_lo + b < c_hi) ? (c_lo + b) : c_hi;
    } else {
        cf_int c_lo = lo, c_hi = pos;
        while (c_hi - b >= c_lo && arr[c_hi - b] > target) {
            c_hi -= b;
            b <<= 1;
        }
        l = (c_hi - b > c_lo) ? (c_hi - b) : c_lo;
        r = c_hi;
    }

    /* Step 3: minimal binary search on the discovered tiny range. */
    while (l <= r) {
        cf_int m = l + (r - l) / 2;
        if (arr[m] == target) return m;
        if (arr[m] < target) l = m + 1;
        else r = m - 1;
    }
    return CF_NOT_FOUND;
}

/* ---------------------------------------------------------------- */
/* 4. CF ULTRA (re-interpolating)                                    */
/* ---------------------------------------------------------------- */
cf_int cf_cat_ultra(const cf_int *arr, size_t n, cf_int target)
{
    if (!arr || n == 0)
        return CF_NOT_FOUND;

    cf_int lo = 0, hi = (cf_int)n - 1;
    if (target < arr[lo] || target > arr[hi])
        return CF_NOT_FOUND;

    while (lo <= hi) {
        /* Small range: gallop from the closer end (less overhead than
         * computing an interpolation). */
        if (hi - lo < 64) {
            if (target - arr[lo] <= arr[hi] - target) {
                while (lo <= hi && arr[lo] < target) lo++;
                return (lo <= hi && arr[lo] == target) ? lo : CF_NOT_FOUND;
            } else {
                while (hi >= lo && arr[hi] > target) hi--;
                return (hi >= lo && arr[hi] == target) ? hi : CF_NOT_FOUND;
            }
        }

        cf_int v_lo = arr[lo], v_hi = arr[hi];
        if (v_lo == v_hi)
            return (v_lo == target) ? lo : CF_NOT_FOUND;

        /* Re-interpolate every iteration - this is what makes it
         * O(log log n) on uniform data instead of O(log n). */
        cf_int pos = lo + (cf_int)(((cf_wide)(target - v_lo) * (cf_wide)(hi - lo)) /
                                   (cf_wide)(v_hi - v_lo));
        if (pos < lo) pos = lo;
        else if (pos > hi) pos = hi;

        cf_int v = arr[pos];
        if (v == target)
            return pos;

        if (v < target) {
            lo = pos + 1;
            /* One exponential doubling step skips ahead faster than
             * re-interpolating into the same bad region. */
            cf_int gap = 1;
            while (lo + gap <= hi && arr[lo + gap] < target) {
                lo += gap;
                gap <<= 1;
            }
        } else {
            hi = pos - 1;
            cf_int gap = 1;
            while (hi - gap >= lo && arr[hi - gap] > target) {
                hi -= gap;
                gap <<= 1;
            }
        }
    }
    return CF_NOT_FOUND;
}

/* ---------------------------------------------------------------- */
/* 5. CF ADV CP (compact adaptive)                                   */
/* ---------------------------------------------------------------- */
cf_int cf_cat_adv_cp(const cf_int *a, size_t n, cf_int x)
{
    if (!a || n == 0 || x < a[0] || x > a[n - 1])
        return CF_NOT_FOUND;
    if (a[0] == a[n - 1])
        return (a[0] == x) ? 0 : CF_NOT_FOUND; /* avoid div by zero */

    cf_int r = (cf_int)n - 1;
    cf_int p = (cf_int)(((cf_wide)(x - a[0]) * (cf_wide)r) /
                        (cf_wide)(a[r] - a[0]));
    if (p < 0) p = 0;
    else if (p > r) p = r;
    if (a[p] == x)
        return p;

    cf_int b = 1, lo, hi;
    if (a[p] < x) {
        cf_int L = p, R = r;
        while (L + b < R && a[L + b] < x) {
            L += b;
            b <<= 1;
        }
        lo = L;
        hi = (L + b < R) ? (L + b) : R;
    } else {
        cf_int L = 0, R = p;
        while (R - b > L && a[R - b] > x) {
            R -= b;
            b <<= 1;
        }
        lo = (R - b > L) ? (R - b) : L;
        hi = R;
    }
    while (lo <= hi) {
        cf_int m = lo + (hi - lo) / 2;
        if (a[m] == x) return m;
        if (a[m] < x) lo = m + 1;
        else hi = m - 1;
    }
    return CF_NOT_FOUND;
}

/* ---------------------------------------------------------------- */
/* String support                                                    */
/* ---------------------------------------------------------------- */

/* Exactly the set of Python's `string.printable`. */
static int cf_is_printable_byte(unsigned char c)
{
    return (c >= 0x20u && c <= 0x7Eu) ||
           c == 0x09 || c == 0x0A || c == 0x0B || c == 0x0C || c == 0x0D;
}

long long cf_string_ordinals(const char *s, size_t len,
                             long long start, long long end,
                             int non_printable_allowed, cf_int *out)
{
    if (!out)
        return CF_INVALID_INPUT;
    if (!s) {
        if (len > 0)
            return CF_INVALID_INPUT;
        return 0; /* empty string: zero ordinals */
    }

    /* Python slice semantics for the boundaries. */
    size_t S, E;
    if (start < 0) {
        long long a0 = (long long)len + start;
        S = (a0 < 0) ? 0 : (size_t)a0;
    } else {
        S = ((size_t)start > len) ? len : (size_t)start;
    }
    if (end == -1) {
        E = len; /* library special case: -1 means "to the end" */
    } else if (end >= 0) {
        E = ((size_t)end > len) ? len : (size_t)end;
    } else {
        long long b0 = (long long)len + end;
        E = (b0 < 0) ? 0 : (size_t)b0;
    }
    if (S > E)
        S = E; /* empty slice, not an error */

    if (!non_printable_allowed) {
        for (size_t i = S; i < E; i++) {
            if (!cf_is_printable_byte((unsigned char)s[i]))
                return CF_INVALID_INPUT;
        }
    }

    /* Counting sort of byte ordinals (values 0..255). */
    size_t counts[256];
    for (int i = 0; i < 256; i++)
        counts[i] = 0;
    for (size_t i = S; i < E; i++)
        counts[(unsigned char)s[i]]++;

    size_t k = 0;
    for (int b = 0; b < 256; b++) {
        for (size_t j = 0; j < counts[b]; j++)
            out[k++] = (cf_int)b;
    }
    return (long long)(E - S);
}

typedef cf_int (*cf_search_fn)(const cf_int *, size_t, cf_int);

static cf_int cf_string_dispatch(const char *s, size_t len, cf_int target,
                                 long long start, long long end,
                                 int non_printable_allowed, cf_search_fn fn)
{
    if (!s && len > 0)
        return CF_INVALID_INPUT;
    if (len == 0)
        return CF_NOT_FOUND;
    if (target < 0 || target > 255)
        return CF_NOT_FOUND; /* bytes only exist in 0..255 */

    cf_int *ord = (cf_int *)malloc(len * sizeof(cf_int));
    if (!ord)
        return CF_OUT_OF_MEMORY;

    long long count = cf_string_ordinals(s, len, start, end,
                                         non_printable_allowed, ord);
    cf_int result;
    if (count < 0)
        result = count;
    else if (count == 0)
        result = CF_NOT_FOUND;
    else
        result = fn(ord, (size_t)count, target);

    free(ord);
    return result;
}

cf_int cf_string_cat_lite(const char *s, size_t len, cf_int target,
                          long long start, long long end,
                          int non_printable_allowed)
{
    return cf_string_dispatch(s, len, target, start, end,
                              non_printable_allowed, cf_cat_lite);
}

cf_int cf_string_cat_standard(const char *s, size_t len, cf_int target,
                              long long start, long long end,
                              int non_printable_allowed)
{
    return cf_string_dispatch(s, len, target, start, end,
                              non_printable_allowed, cf_cat_standard);
}

cf_int cf_string_cat_adaptive(const char *s, size_t len, cf_int target,
                              long long start, long long end,
                              int non_printable_allowed)
{
    return cf_string_dispatch(s, len, target, start, end,
                              non_printable_allowed, cf_cat_adaptive);
}

cf_int cf_string_cat_ultra(const char *s, size_t len, cf_int target,
                           long long start, long long end,
                           int non_printable_allowed)
{
    return cf_string_dispatch(s, len, target, start, end,
                              non_printable_allowed, cf_cat_ultra);
}

cf_int cf_string_cat_adv_cp(const char *s, size_t len, cf_int target,
                            long long start, long long end,
                            int non_printable_allowed)
{
    return cf_string_dispatch(s, len, target, start, end,
                              non_printable_allowed, cf_cat_adv_cp);
}
