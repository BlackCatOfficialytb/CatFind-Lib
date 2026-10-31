"""CatFind Python conformance tests. Plain script, no pytest needed.

Run: python3 tests/test_catfind.py
"""

import os
import sys

sys.path.insert(0, os.path.dirname(os.path.dirname(os.path.abspath(__file__))))

import catfind
from catfind import (
    cat_adv_cp,
    cat_adaptive,
    cat_lite,
    cat_standard,
    cat_ultra,
    string_cat_adv_cp,
    string_cat_adaptive,
    string_cat_lite,
    string_cat_standard,
    string_cat_ultra,
)

CHECKS = 0
FAILS = 0


def check(cond, msg=""):
    global CHECKS, FAILS
    CHECKS += 1
    if not cond:
        FAILS += 1
        line = sys._getframe(1).f_lineno
        print(f"FAIL (line {line}){': ' + msg if msg else ''}")


def check_guaranteed(fn, name, a, absent):
    for v in a:
        r = fn(a, v)
        if r < 0 or r >= len(a) or a[r] != v:
            check(False, f"{name}: present value {v} not found correctly")
    for v in absent:
        check(fn(a, v) == -1, f"{name}: absent value {v} reported as found")


def make_arith(n, step, offset=0):
    return [offset + i * step for i in range(n)]


def run_numeric_tests():
    six = [1, 3, 5, 7, 9, 11]
    neg = [-100, -5, -2, 0, 3, 8]
    dup = [3, 3, 3, 7, 7, 9]
    one = [7]
    equal = [5, 5, 5]

    # small-array exact hits (0-based)
    check(cat_standard(six, 5) == 2)
    check(cat_standard(six, 7) == 3)
    check(cat_standard(six, 1) == 0)
    check(cat_standard(six, 11) == 5)
    check(cat_ultra(six, 5) == 2)
    check(cat_ultra(six, 11) == 5)
    check(cat_adaptive(six, 9) == 4)
    check(cat_adv_cp(six, 3) == 1)

    small_absent = [0, 2, 4, 6, 8, 10, 12, -3, 100]
    neg_absent = [1, 4, 6, 7, 9, 12, -3, 100]
    exp_absent = [3, 5, 6, 7, 9, 11, 13, 24]
    dup_absent = [1, 4, 5, 8, 10]

    check_guaranteed(cat_standard, "cat_standard", six, small_absent)
    check_guaranteed(cat_adaptive, "cat_adaptive", six, small_absent)
    check_guaranteed(cat_ultra, "cat_ultra", six, small_absent)
    check_guaranteed(cat_adv_cp, "cat_adv_cp", six, small_absent)
    check_guaranteed(cat_standard, "cat_standard", neg, neg_absent)
    check_guaranteed(cat_adaptive, "cat_adaptive", neg, neg_absent)
    check_guaranteed(cat_ultra, "cat_ultra", neg, neg_absent)
    check_guaranteed(cat_adv_cp, "cat_adv_cp", neg, neg_absent)
    check_guaranteed(cat_standard, "cat_standard", dup, dup_absent)
    check_guaranteed(cat_adaptive, "cat_adaptive", dup, dup_absent)
    check_guaranteed(cat_ultra, "cat_ultra", dup, dup_absent)
    check_guaranteed(cat_adv_cp, "cat_adv_cp", dup, dup_absent)

    # single element / all-equal arrays (no divide-by-zero)
    check(cat_standard(one, 7) == 0)
    check(cat_standard(one, 3) == -1)
    check(cat_standard(one, 9) == -1)
    check(cat_ultra(one, 7) == 0)
    check(cat_adaptive(one, 7) == 0)
    check(cat_adv_cp(one, 7) == 0)
    check(cat_lite(one, 7) == 0)
    for fn, name in ((cat_standard, "standard"), (cat_ultra, "ultra"),
                     (cat_adaptive, "adaptive"), (cat_adv_cp, "adv_cp"),
                     (cat_lite, "lite")):
        r = fn(equal, 5)
        check(r is not None and 0 <= r < len(equal) and equal[r] == 5,
              f"{name}(all-equal)")
    check(cat_standard(equal, 2) == -1)
    check(cat_ultra(equal, 9) == -1)
    check(cat_adaptive(equal, 4) == -1)
    check(cat_adv_cp(equal, 6) == -1)
    check(cat_lite(equal, 1) == -1)

    # uniform arithmetic arrays (cat_lite's home turf)
    n = 1000
    u = make_arith(n, 4)
    uniform_absent = make_arith(500, 4, 2)
    lite_absent = [2, 6, 999, 4 * 999 + 2]
    mid_absent = [1, 4 * 21 + 1, 4 * 500 + 3]
    check_guaranteed(cat_standard, "cat_standard(uniform)", u, uniform_absent)
    check_guaranteed(cat_adaptive, "cat_adaptive(uniform)", u, uniform_absent)
    check_guaranteed(cat_ultra, "cat_ultra(uniform)", u, uniform_absent)
    check_guaranteed(cat_adv_cp, "cat_adv_cp(uniform)", u, mid_absent)
    check_guaranteed(cat_lite, "cat_lite(uniform)", u, lite_absent)

    # exponential distribution (skip cat_lite by design)
    e = [2 ** k for k in range(0, 41)]
    check_guaranteed(cat_standard, "cat_standard(exponential)", e, exp_absent)
    check_guaranteed(cat_adaptive, "cat_adaptive(exponential)", e, exp_absent)
    check_guaranteed(cat_ultra, "cat_ultra(exponential)", e, exp_absent)
    check_guaranteed(cat_adv_cp, "cat_adv_cp(exponential)", e, exp_absent)

    # clustered duplicates
    c = [10] * 2000 + [40, 41, 43]
    clustered_absent = [9, 11, 39, 42, 44]
    check_guaranteed(cat_standard, "cat_standard(clustered)", c, clustered_absent)
    check_guaranteed(cat_adaptive, "cat_adaptive(clustered)", c, clustered_absent)
    check_guaranteed(cat_ultra, "cat_ultra(clustered)", c, clustered_absent)
    check_guaranteed(cat_adv_cp, "cat_adv_cp(clustered)", c, clustered_absent)

    # large uniform array incl. boundaries
    n = 100000
    big = make_arith(n, 3)
    big_absent = [1, 3 * 50000 + 1, -3, 3 * n]
    check_guaranteed(cat_lite, "cat_lite(big)", big, big_absent)
    check_guaranteed(cat_standard, "cat_standard(big)", big, big_absent)
    check_guaranteed(cat_adaptive, "cat_adaptive(big)", big, big_absent)
    check_guaranteed(cat_ultra, "cat_ultra(big)", big, big_absent)
    check_guaranteed(cat_adv_cp, "cat_adv_cp(big)", big, big_absent)

    # degenerate calls
    check(cat_standard([], 1) == -1)
    check(cat_ultra([], 1) == -1)
    check(cat_adaptive([], 1) == -1)
    check(cat_adv_cp([], 1) == -1)
    check(cat_lite([], 1) == -1)


def run_string_tests():
    # sorted chars of "catfind" = a,c,d,f,i,n,t (single occurrence)
    check(string_cat_standard("catfind", "t") == 6)
    check(string_cat_standard("catfind", "c") == 1)
    check(string_cat_standard("catfind", "z") == -1)

    fns = (string_cat_lite, string_cat_standard, string_cat_adaptive,
           string_cat_ultra, string_cat_adv_cp)

    for fn in fns:
        check(fn("catfind", "t") == 6)
        check(fn("catfind", "a") == 0)
        check(fn("catfind", "z") == -1)
        check(fn("catfind", "\x01") == -1)  # target not in string
        check(fn("banana", "n") >= 3)       # sorted: a,a,a,n,n,n
        check(fn("hello world", "w") == 10)
        check(fn("", "a") == -1)

    # duplicates: any matching index in the sorted block
    for fn in fns:
        idx = fn("banana", "a")
        check(idx is not None and 0 <= idx <= 2)

    # slice semantics
    for fn in fns:
        check(fn("hello world", "h", 0, 5) == 1)   # "hello"
        check(fn("hello world", "o", 0, 5) == 4)
        check(fn("hello world", "w", 0, 5) == -1)
        check(fn("abcdef", "c", 0, -3) == 2)       # "abc"
        check(fn("abcdef", "d", 0, -3) == -1)
        check(fn("abcdef", "d", -3, -1) == 0)      # "def"
        check(fn("abcdef", "f", -3, -1) == 2)
        check(fn("abcdef", "a", -3, -1) == -1)
        check(fn("abcdef", "a", 7, -1) == -1)      # clamped empty slice
        check(fn("abcdef", "a", 2, 2) == -1)       # empty slice
        check(fn("", "a", 0, -1) == -1)

    # printable validation mirrors the Python reference's ValueError
    try:
        string_cat_standard("a\x01b", "a", 0, -1, non_printable_allowed=False)
        check(False, "non-printable should raise ValueError")
    except ValueError as exc:
        check("Non-printable character found" in str(exc))
    check(string_cat_standard("a\x01b", "a", 0, -1, non_printable_allowed=True) == 1)
    check(string_cat_standard("a\tb", "\t", 0, -1,
                              non_printable_allowed=False) == 0)  # tab IS printable

    # ord() semantics: single character targets only
    try:
        string_cat_standard("cat", "xy")
        check(False, "multi-char target should raise ValueError")
    except (TypeError, ValueError):
        check(True)

    # unicode strings work when allowed (codepoints sorted)
    check(string_cat_standard("meow\u55b5", "m", 0, -1,
                              non_printable_allowed=True) == 1)


def main():
    run_numeric_tests()
    run_string_tests()
    check(catfind.__version__ == "0.1.0", "__version__")
    if FAILS:
        print(f"{FAILS}/{CHECKS} checks FAILED")
        sys.exit(1)
    print(f"PASS python: {CHECKS} checks")


if __name__ == "__main__":
    main()
