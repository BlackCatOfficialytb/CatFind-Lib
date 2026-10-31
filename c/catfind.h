/*
 * CatFind - Fast search: Interpolation Search + Exponential Probing.
 * https://github.com/BlackCatOfficialytb/CatFind-Lib
 *
 * C99, zero dependencies. Works from C and from C++ (see the thin
 * `catfind.hpp` convenience header). The Rust crate, Lua module and Python
 * package in this repository are all faithful ports of this same logic.
 *
 * All cf_cat_* functions search a **sorted (ascending)** array and return
 * the 0-based index of a matching element, or a negative status code:
 *
 *   CF_NOT_FOUND     (-1)  target is not in the array
 *   CF_INVALID_INPUT (-2)  invalid arguments (NULL where a value is
 *                          required, or a non-printable character in string
 *                          search while non_printable_allowed was 0)
 *   CF_OUT_OF_MEMORY (-3)  allocation failure during string search
 *
 * Notes per algorithm:
 *   cf_cat_lite     - ultra-fast, O(1)-ish; NOT guaranteed to find every
 *                     element on adversarial (skewed) distributions. Best
 *                     for uniform data / competitive programming.
 *   cf_cat_standard - interpolation jump + binary fallback (always correct).
 *   cf_cat_adaptive - interpolation + pounce + exponential probing
 *                     (immune to skewed distributions, always correct).
 *   cf_cat_ultra    - re-interpolating loop + adaptive gallop; the
 *                     recommended general-purpose searcher.
 *   cf_cat_adv_cp   - compact competitive-programming flavor of adaptive.
 */

#ifndef CATFIND_H
#define CATFIND_H

#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

#define CATFIND_VERSION_MAJOR 0
#define CATFIND_VERSION_MINOR 1
#define CATFIND_VERSION_PATCH 0
#define CATFIND_VERSION_STRING "0.1.0"

/* The value/index type. */
typedef long long cf_int;

/* Status codes (returned instead of an index). */
#define CF_NOT_FOUND       ((long long)-1)
#define CF_INVALID_INPUT   ((long long)-2)
#define CF_OUT_OF_MEMORY   ((long long)-3)

/* ------------------------------------------------------------------ */
/* Numeric search. `arr` must be sorted ascending, with `n` elements.  */
/* Return: 0-based index of one matching element, or CF_NOT_FOUND.     */
/* ------------------------------------------------------------------ */
cf_int cf_cat_lite(const cf_int *a, size_t n, cf_int x);
cf_int cf_cat_standard(const cf_int *arr, size_t n, cf_int target);
cf_int cf_cat_adaptive(const cf_int *arr, size_t n, cf_int target);
cf_int cf_cat_ultra(const cf_int *arr, size_t n, cf_int target);
cf_int cf_cat_adv_cp(const cf_int *a, size_t n, cf_int x);

/* ------------------------------------------------------------------ */
/* String support ("search, but for cats who type strings").           */
/*                                                                     */
/* Like the Python reference implementation: the characters of the     */
/* slice s[start:end] are (1) validated against the printable set      */
/* when non_printable_allowed == 0, (2) sorted by ordinal, and (3)     */
/* searched for the ordinal of `target`. The returned index refers to  */
/* the SORTED ordinal list, NOT to the original string.                */
/*                                                                     */
/* C strings are bytes, so ordinals are byte values 0..255; any        */
/* `target` outside that range can simply never be found and yields    */
/* CF_NOT_FOUND. (The Rust and Lua ports work on Unicode code points   */
/* instead.)                                                          */
/*                                                                     */
/* Slice semantics (matching Python [start:end] slicing, with the      */
/* library's special case first):                                      */
/*   end == -1  -> stop at the end of the string (whole string)        */
/*   end <  -1  -> stop at len + end   (e.g. -3 = 3 bytes before EOF)  */
/*   start < 0  -> start at len + start                                */
/*   out of range and empty slices are clamped into an empty search.   */
/* ------------------------------------------------------------------ */

/*
 * Build the sorted ordinal list of s[start:end] into `out`.
 * `out` must have capacity of at least `len` entries.
 * Returns the number of ordinals written (>= 0), or CF_INVALID_INPUT.
 */
long long cf_string_ordinals(const char *s, size_t len,
                             long long start, long long end,
                             int non_printable_allowed, cf_int *out);

/* String flavors of every searcher. Returns an index into the sorted
 * ordinals, or a CF_* status code (CF_NOT_FOUND also covers "empty
 * slice / ordinal not present"). */
cf_int cf_string_cat_lite(const char *s, size_t len, cf_int target,
                          long long start, long long end,
                          int non_printable_allowed);
cf_int cf_string_cat_standard(const char *s, size_t len, cf_int target,
                              long long start, long long end,
                              int non_printable_allowed);
cf_int cf_string_cat_adaptive(const char *s, size_t len, cf_int target,
                              long long start, long long end,
                              int non_printable_allowed);
cf_int cf_string_cat_ultra(const char *s, size_t len, cf_int target,
                           long long start, long long end,
                           int non_printable_allowed);
cf_int cf_string_cat_adv_cp(const char *s, size_t len, cf_int target,
                            long long start, long long end,
                            int non_printable_allowed);

#ifdef __cplusplus
} /* extern "C" */
#endif

#endif /* CATFIND_H */
