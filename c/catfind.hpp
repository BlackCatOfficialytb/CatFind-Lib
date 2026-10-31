/*
 * CatFind - C++ convenience header over the C core (catfind.h).
 * Adds std::vector / std::string_view overloads, default arguments for the
 * string searchers, and named status codes.
 */

#ifndef CATFIND_HPP
#define CATFIND_HPP

#include "catfind.h"

#include <cstddef>
#include <string>
#include <string_view>
#include <vector>

namespace catfind {

inline constexpr long long NotFound      = CF_NOT_FOUND;
inline constexpr long long InvalidInput  = CF_INVALID_INPUT;
inline constexpr long long OutOfMemory   = CF_OUT_OF_MEMORY;

/* Inline version of the library. */
inline constexpr const char *Version = CATFIND_VERSION_STRING;

/* ------------------------------------------------------------------ */
/* Numeric searchers over std::vector (array must be sorted ascending). */
/* Return: 0-based index of a matching element, or NotFound.            */
/* ------------------------------------------------------------------ */
inline long long cat_lite(const std::vector<long long> &a, long long x) {
    return cf_cat_lite(a.data(), a.size(), x);
}

inline long long cat_standard(const std::vector<long long> &arr, long long target) {
    return cf_cat_standard(arr.data(), arr.size(), target);
}

inline long long cat_adaptive(const std::vector<long long> &arr, long long target) {
    return cf_cat_adaptive(arr.data(), arr.size(), target);
}

inline long long cat_ultra(const std::vector<long long> &arr, long long target) {
    return cf_cat_ultra(arr.data(), arr.size(), target);
}

inline long long cat_adv_cp(const std::vector<long long> &a, long long x) {
    return cf_cat_adv_cp(a.data(), a.size(), x);
}

/* Raw pointer flavors for C-with-classes users. */
inline long long cat_lite(const long long *a, std::size_t n, long long x) {
    return cf_cat_lite(a, n, x);
}
inline long long cat_standard(const long long *arr, std::size_t n, long long target) {
    return cf_cat_standard(arr, n, target);
}
inline long long cat_adaptive(const long long *arr, std::size_t n, long long target) {
    return cf_cat_adaptive(arr, n, target);
}
inline long long cat_ultra(const long long *arr, std::size_t n, long long target) {
    return cf_cat_ultra(arr, n, target);
}
inline long long cat_adv_cp(const long long *a, std::size_t n, long long x) {
    return cf_cat_adv_cp(a, n, x);
}

/* ------------------------------------------------------------------ */
/* String searchers. Ordinals are byte values in C++; the returned     */
/* index refers to the sorted byte list of s[start:end], mirroring the */
/* Python reference implementation.                                    */
/* ------------------------------------------------------------------ */
inline long long string_cat_lite(std::string_view s, char target,
                                 long long start = 0, long long end = -1,
                                 bool non_printable_allowed = false) {
    return cf_string_cat_lite(s.data(), s.size(),
                              (long long)(unsigned char)target,
                              start, end, non_printable_allowed ? 1 : 0);
}

inline long long string_cat_standard(std::string_view s, char target,
                                     long long start = 0, long long end = -1,
                                     bool non_printable_allowed = false) {
    return cf_string_cat_standard(s.data(), s.size(),
                                  (long long)(unsigned char)target,
                                  start, end, non_printable_allowed ? 1 : 0);
}

inline long long string_cat_adaptive(std::string_view s, char target,
                                     long long start = 0, long long end = -1,
                                     bool non_printable_allowed = false) {
    return cf_string_cat_adaptive(s.data(), s.size(),
                                  (long long)(unsigned char)target,
                                  start, end, non_printable_allowed ? 1 : 0);
}

inline long long string_cat_ultra(std::string_view s, char target,
                                  long long start = 0, long long end = -1,
                                  bool non_printable_allowed = false) {
    return cf_string_cat_ultra(s.data(), s.size(),
                               (long long)(unsigned char)target,
                               start, end, non_printable_allowed ? 1 : 0);
}

inline long long string_cat_adv_cp(std::string_view s, char target,
                                   long long start = 0, long long end = -1,
                                   bool non_printable_allowed = false) {
    return cf_string_cat_adv_cp(s.data(), s.size(),
                                (long long)(unsigned char)target,
                                start, end, non_printable_allowed ? 1 : 0);
}

} /* namespace catfind */

#endif /* CATFIND_HPP */
