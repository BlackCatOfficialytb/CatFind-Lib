//! # CatFind (Rust port)
//!
//! Fast search algorithms combining **Interpolation Search** with
//! **Exponential Probing**. Faithful port of the C core (`c/catfind.c`) and
//! the Python reference (`catfind/find_method.py`).
//!
//! All `cat_*` functions search a **sorted (ascending)** slice and return the
//! index of a matching element as [`Some`], or [`None`] when the target is
//! absent.
//!
//! Per-algorithm contracts (same as the other language ports):
//! - [`cat_lite`] - ultra fast, O(1)-ish on friendly data; *not* guaranteed
//!   to find every element on skewed distributions.
//! - [`cat_standard`] - interpolation jump + binary fallback (always correct).
//! - [`cat_adaptive`] - interpolation + pounce + exponential probing.
//! - [`cat_ultra`] - re-interpolating loop + adaptive gallop; the recommended
//!   general-purpose searcher.
//! - [`cat_adv_cp`] - compact competitive-programming flavor of adaptive.
//!
//! ## String support
//! [`string_cat_standard`] and friends mirror the Python reference: the
//! characters of the slice `s[start..end]` are validated against the
//! printable set (unless `non_printable_allowed`), sorted by code point, and
//! searched for the code point of `target`. The returned index refers to the
//! *sorted code point list*, not to the original string.
//!
//! Slice parameters use Python `str[start:end]` semantics with the library's
//! special case first: `end == -1` means "up to the end of the string", other
//! negative values stop `|end|` characters before the end, negative `start`
//! counts from the end, and out-of-range/empty slices search nothing.
//!
//! ```
//! use catfind::{cat_ultra, string_cat_standard};
//!
//! let data: Vec<i64> = (0..1000).map(|i| i * 3).collect();
//! assert_eq!(cat_ultra(&data, 999), Some(333));
//!
//! // sorted chars of "catfind" = a,c,d,f,i,n,t -> 't' is index 6
//! assert_eq!(string_cat_standard("catfind", 't', 0, -1, false), Ok(Some(6)));
//! ```

use std::fmt;

/// The C-ABI "not found" sentinel (used by the `cf_*` FFI surface).
pub const CF_NOT_FOUND: i64 = -1;
/// The C-ABI "invalid input" sentinel.
pub const CF_INVALID_INPUT: i64 = -2;

/// Error returned by the `string_cat_*` functions when a non-printable
/// character is present and `non_printable_allowed` is false.
/// Mirrors the Python reference's `ValueError`.
#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub struct NonPrintableError {
    /// Code point (U+ value) of the offending character.
    pub codepoint: u32,
}

impl fmt::Display for NonPrintableError {
    fn fmt(&self, f: &mut fmt::Formatter<'_>) -> fmt::Result {
        write!(f, "Non-printable character found: U+{:04X}", self.codepoint)
    }
}

impl std::error::Error for NonPrintableError {}

/// True iff the code point is in Python's `string.printable` set.
/// (ASCII 0x20..=0x7E plus tab, newline, vertical tab, form feed, carriage
/// return.)
fn is_printable_codepoint(cp: u32) -> bool {
    (0x20..=0x7e).contains(&cp)
        || matches!(cp, 0x09 | 0x0a | 0x0b | 0x0c | 0x0d)
}

/// Truncating interpolation of the first jump: pos = num*mul/den.
/// Callers guarantee `num >= 0`, `den > 0`; the i128 accumulation keeps the
/// product exact (Python parity without float rounding).
#[inline]
fn interp_lead(num: i64, mul: usize, den: i64, hi_bound: i64) -> usize {
    let v = ((num as i128) * (mul as i128) / (den as i128)) as i64;
    v.clamp(0, hi_bound) as usize
}

/// ------------------------------------------------------------------
/// 1. CAT LITE (for competitive programming)
/// ------------------------------------------------------------------
/// Ultra-minimal, priority on O(1)-ish raw speed on well-behaved data.
pub fn cat_lite(a: &[i64], x: i64) -> Option<usize> {
    let n = a.len();
    if n == 0 || x < a[0] || x > a[n - 1] {
        return None;
    }
    // All elements equal: interpolation would divide by zero.
    if a[0] == a[n - 1] {
        return if a[0] == x { Some(0) } else { None };
    }

    // Interpolation jump.
    let p = interp_lead(x - a[0], n - 1, a[n - 1] - a[0], n as i64 - 1);
    if a[p] == x {
        return Some(p);
    }

    // Small local scan (pounce).
    let d: i64 = if a[p] < x { 1 } else { -1 };
    for i in 1..32i64 {
        let curr = p as i64 + i * d;
        if curr < 0 || curr >= n as i64 {
            break;
        }
        let c = curr as usize;
        if a[c] == x {
            return Some(c);
        }
        if (d == 1 && a[c] > x) || (d == -1 && a[c] < x) {
            break;
        }
    }
    None
}

/// ------------------------------------------------------------------
/// 2. CAT STANDARD
/// ------------------------------------------------------------------
/// Interpolation jump + binary-search fallback. Always correct.
pub fn cat_standard(arr: &[i64], target: i64) -> Option<usize> {
    let n = arr.len();
    if n == 0 {
        return None;
    }
    let (v_min, v_max) = (arr[0], arr[n - 1]);
    if target < v_min || target > v_max {
        return None;
    }
    if v_max == v_min {
        return if v_min == target { Some(0) } else { None };
    }

    // Interpolation jump position.
    let pos = interp_lead(
        target - v_min,
        n - 1,
        v_max - v_min,
        n as i64 - 1,
    );
    if arr[pos] == target {
        return Some(pos);
    }

    // Binary search fallback on the remaining side for total reliability.
    let (mut l, mut r) = if arr[pos] < target { (pos, n - 1) } else { (0, pos) };
    while l <= r {
        let m = l + (r - l) / 2;
        if arr[m] == target {
            return Some(m);
        }
        if arr[m] < target {
            l = m + 1;
        } else {
            r = m - 1;
        }
    }
    None
}

/// ------------------------------------------------------------------
/// 3. CAT ADAPTIVE (ultimate version)
/// ------------------------------------------------------------------
/// Immune to exponential/skewed distributions.
pub fn cat_adaptive(arr: &[i64], target: i64) -> Option<usize> {
    let n = arr.len();
    if n == 0 {
        return None;
    }
    let lo = 0usize;
    let hi = n - 1;
    let (v_lo, v_hi) = (arr[0], arr[hi]);

    if target < v_lo || target > v_hi {
        return None;
    }
    // All elements are the same or only one element.
    if v_hi == v_lo {
        return if arr[0] == target { Some(0) } else { None };
    }

    // Step 1: interpolation jump, clamped into [lo, hi].
    let pos = interp_lead(
        target - v_lo,
        arr.len().saturating_sub(1),
        v_hi - v_lo,
        arr.len() as i64 - 1,
    )
    .min(hi);

    if arr[pos] == target {
        return Some(pos);
    }

    // Small local linear scan around `pos` (pounce).
    const POUNCE_RANGE: usize = 5;
    for i in 1..=POUNCE_RANGE {
        if pos + i <= hi && arr[pos + i] == target {
            return Some(pos + i);
        }
        if pos >= i && pos - i >= lo && arr[pos - i] == target {
            return Some(pos - i);
        }
    }

    // Step 2: exponential probing (adaptive pounce).
    let mut b: usize = 1;
    let (mut l, mut r);
    if arr[pos] < target {
        let mut c_lo = pos;
        let c_hi = hi;
        while c_lo + b <= c_hi && arr[c_lo + b] < target {
            c_lo += b;
            b <<= 1;
        }
        l = c_lo;
        r = (c_lo + b).min(c_hi);
    } else {
        let c_lo = lo;
        let mut c_hi = pos;
        while c_hi >= b && c_hi - b >= c_lo && arr[c_hi - b] > target {
            c_hi -= b;
            b <<= 1;
        }
        l = c_hi.saturating_sub(b).max(c_lo);
        r = c_hi;
    }

    // Step 3: minimal binary search on the discovered tiny range.
    while l <= r {
        let m = l + (r - l) / 2;
        if arr[m] == target {
            return Some(m);
        }
        if arr[m] < target {
            l = m + 1;
        } else {
            r = m - 1;
        }
    }
    None
}

/// ------------------------------------------------------------------
/// 4. CAT ULTRA (re-interpolating)
/// ------------------------------------------------------------------
/// Re-interpolates on every narrowed range (O(log log n) on uniform data)
/// with one adaptive gallop step when the interpolation lands badly.
pub fn cat_ultra(arr: &[i64], target: i64) -> Option<usize> {
    let n = arr.len();
    if n == 0 {
        return None;
    }

    let mut lo = 0usize;
    let mut hi = n - 1;

    if target < arr[lo] || target > arr[hi] {
        return None;
    }

    while lo <= hi {
        // Small range: gallop from the closer end (less overhead than
        // computing an interpolation).
        if hi - lo < 64 {
            if target - arr[lo] <= arr[hi] - target {
                while lo <= hi && arr[lo] < target {
                    lo += 1;
                }
                return if lo <= hi && arr[lo] == target { Some(lo) } else { None };
            } else {
                while hi >= lo && arr[hi] > target {
                    hi -= 1;
                }
                return if hi >= lo && arr[hi] == target { Some(hi) } else { None };
            }
        }

        let (v_lo, v_hi) = (arr[lo], arr[hi]);
        if v_lo == v_hi {
            return if v_lo == target { Some(lo) } else { None };
        }

        // Re-interpolate every iteration.
        let pos = interp_lead(
            target - v_lo,
            hi - lo,
            v_hi - v_lo,
            hi as i64 - lo as i64,
        ) + lo;

        let v = arr[pos];
        if v == target {
            return Some(pos);
        } else if v < target {
            lo = pos + 1;
            // ONE exponential doubling step to skip past the bad region.
            let mut gap: usize = 1;
            while lo + gap <= hi && arr[lo + gap] < target {
                lo += gap;
                gap <<= 1;
            }
        } else {
            if pos == 0 {
                return None; // hi = pos - 1 would underflow; Python treats -1 as empty
            }
            hi = pos - 1;
            let mut gap: usize = 1;
            while hi >= gap && hi - gap >= lo && arr[hi - gap] > target {
                hi -= gap;
                gap <<= 1;
            }
        }
    }
    None
}

/// ------------------------------------------------------------------
/// 5. CAT ADV CP (for competitive programming)
/// ------------------------------------------------------------------
/// The adaptive version compressed for fast coding in matches. Always
/// correct (binary fallback like cat_standard).
pub fn cat_adv_cp(a: &[i64], x: i64) -> Option<usize> {
    let n = a.len();
    if n == 0 || x < a[0] || x > a[n - 1] {
        return None;
    }
    if a[0] == a[n - 1] {
        return if a[0] == x { Some(0) } else { None };
    }

    let p = interp_lead(x - a[0], n - 1, a[n - 1] - a[0], n as i64 - 1);
    if a[p] == x {
        return Some(p);
    }

    let mut b: usize = 1;
    let (l, r);
    if a[p] < x {
        let mut l_probe = p;
        let r_probe = n - 1;
        while l_probe + b < r_probe && a[l_probe + b] < x {
            l_probe += b;
            b <<= 1;
        }
        l = l_probe;
        r = (l_probe + b).min(r_probe);
    } else {
        let l_probe = 0usize;
        let mut r_probe = p;
        while r_probe >= b && r_probe - b > l_probe && a[r_probe - b] > x {
            r_probe -= b;
            b <<= 1;
        }
        l = r_probe.saturating_sub(b).max(l_probe);
        r = r_probe;
    }

    let (mut l, mut r) = (l, r);
    while l <= r {
        let m = l + (r - l) / 2;
        if a[m] == x {
            return Some(m);
        }
        if a[m] < x {
            l = m + 1;
        } else {
            r = m - 1;
        }
    }
    None
}

/// ------------------------------------------------------------------
/// String support
/// ------------------------------------------------------------------

/// Python-slice resolution of the start/end window (chars/back codepoints).
/// `end == -1` means "to the end"; other negatives count from the end.
fn slice_bounds(len: isize, start: isize, end: isize) -> (usize, usize) {
    let a = if start < 0 { len + start } else { start };
    let a = a.clamp(0, len);
    let b = if end == -1 {
        len // library special case
    } else if end < 0 {
        (len + end).max(0)
    } else {
        end.min(len)
    };
    let b = b.clamp(0, len);
    (a.max(0) as usize, b.max(0) as usize)
}

/// Collect and sort the code points of the requested slice, validating
/// printability when `non_printable_allowed` is false.
fn string_ordinals(
    s: &str,
    start: isize,
    end: isize,
    non_printable_allowed: bool,
) -> Result<Vec<i64>, NonPrintableError> {
    let chars: Vec<char> = s.chars().collect();
    let (a, b) = slice_bounds(chars.len() as isize, start, end);
    let mut out = Vec::with_capacity(b.saturating_sub(a));
    for &c in chars.get(a..b).unwrap_or(&[]) {
        let cp = c as u32;
        if !non_printable_allowed && !is_printable_codepoint(cp) {
            return Err(NonPrintableError { codepoint: cp });
        }
        out.push(cp as i64);
    }
    out.sort_unstable();
    Ok(out)
}

macro_rules! string_searcher {
    ($(#[$doc:meta])* $name:ident => $numeric:ident) => {
        $(#[$doc])*
        pub fn $name(
            s: &str,
            target: char,
            start: isize,
            end: isize,
            non_printable_allowed: bool,
        ) -> Result<Option<usize>, NonPrintableError> {
            let ordinals = string_ordinals(s, start, end, non_printable_allowed)?;
            Ok($crate::$numeric(&ordinals, target as u32 as i64))
        }
    };
}

string_searcher! {
    /// Search the code point of `target` among the sorted characters of
    /// `s[start..end]`. See module docs for slice semantics. Uses
    /// [`cat_lite`] (fast; not guaranteed complete on skewed distributions).
    string_cat_lite => cat_lite
}
string_searcher! {
    /// Search the code point of `target` among the sorted characters of
    /// `s[start..end]` using [`cat_standard`].
    string_cat_standard => cat_standard
}
string_searcher! {
    /// Search the code point of `target` among the sorted characters of
    /// `s[start..end]` using [`cat_adaptive`].
    string_cat_adaptive => cat_adaptive
}
string_searcher! {
    /// Search the code point of `target` among the sorted characters of
    /// `s[start..end]` using [`cat_ultra`].
    string_cat_ultra => cat_ultra
}
string_searcher! {
    /// Search the code point of `target` among the sorted characters of
    /// `s[start..end]` using [`cat_adv_cp`].
    string_cat_adv_cp => cat_adv_cp
}

/// ------------------------------------------------------------------
/// C ABI (cdylib) - mirrors c/catfind.h so other languages can dlopen the
/// Rust build. Returns CF_NOT_FOUND (-1) when absent, CF_INVALID_INPUT (-2)
/// on invalid input (e.g. invalid UTF-8 or disallowed non-printable).
/// ------------------------------------------------------------------

macro_rules! cf_numeric {
    ($name:ident, $inner:ident) => {
        #[no_mangle]
        pub extern "C" fn $name(arr: *const i64, n: usize, target: i64) -> i64 {
            if arr.is_null() {
                return CF_NOT_FOUND;
            }
            let arr = unsafe { std::slice::from_raw_parts(arr, n) };
            match $inner(arr, target) {
                Some(i) => i as i64,
                None => CF_NOT_FOUND,
            }
        }
    };
}

cf_numeric!(cf_cat_lite, cat_lite);
cf_numeric!(cf_cat_standard, cat_standard);
cf_numeric!(cf_cat_adaptive, cat_adaptive);
cf_numeric!(cf_cat_ultra, cat_ultra);
cf_numeric!(cf_cat_adv_cp, cat_adv_cp);

macro_rules! cf_string {
    ($name:ident, $inner:ident) => {
        /// # Safety
        /// `s` must point to `len` bytes of valid UTF-8 when `len > 0`.
        #[no_mangle]
        pub unsafe extern "C" fn $name(
            s: *const u8,
            len: usize,
            target: u32,
            start: isize,
            end: isize,
            non_printable_allowed: i32,
        ) -> i64 {
            if len == 0 {
                return CF_NOT_FOUND;
            }
            if s.is_null() {
                return CF_INVALID_INPUT;
            }
            let bytes = std::slice::from_raw_parts(s, len);
            match std::str::from_utf8(bytes) {
                Ok(text) => {
                    let t = match char::from_u32(target) {
                        Some(c) => c,
                        None => return CF_NOT_FOUND, // no such code point exists
                    };
                    match $inner(text, t, start, end, non_printable_allowed != 0) {
                        Ok(Some(i)) => i as i64,
                        Ok(None) => CF_NOT_FOUND,
                        Err(_) => CF_INVALID_INPUT,
                    }
                }
                Err(_) => CF_INVALID_INPUT,
            }
        }
    };
}

cf_string!(cf_string_cat_lite, string_cat_lite);
cf_string!(cf_string_cat_standard, string_cat_standard);
cf_string!(cf_string_cat_adaptive, string_cat_adaptive);
cf_string!(cf_string_cat_ultra, string_cat_ultra);
cf_string!(cf_string_cat_adv_cp, string_cat_adv_cp);

/* ------------------------------------------------------------------ */
/* Tests                                                               */
/* ------------------------------------------------------------------ */

#[cfg(test)]
fn check_guaranteed<F>(f: F, name: &str, a: &[i64], absent: &[i64])
where
    F: Fn(&[i64], i64) -> Option<usize>,
{
    for &v in a {
        match f(a, v) {
            Some(idx) => {
                assert!(idx < a.len() && a[idx] == v, "{}: {} wrong index", name, v)
            }
            None => panic!("{}: {} should be found", name, v),
        }
    }
    for &v in absent {
        assert_eq!(f(a, v), None, "{}: {} should be absent", name, v);
    }
}

#[cfg(test)]
mod tests {
    use super::*;

    #[test]
    fn small_array_exact_hits() {
        let six = [1, 3, 5, 7, 9, 11];
        assert_eq!(cat_standard(&six, 5), Some(2));
        assert_eq!(cat_standard(&six, 7), Some(3));
        assert_eq!(cat_standard(&six, 1), Some(0));
        assert_eq!(cat_standard(&six, 11), Some(5));
        assert_eq!(cat_ultra(&six, 5), Some(2));
        assert_eq!(cat_ultra(&six, 11), Some(5));
        assert_eq!(cat_adaptive(&six, 9), Some(4));
        assert_eq!(cat_adv_cp(&six, 3), Some(1));
    }

    #[test]
    fn duplicates_value_correct() {
        let dup = [3, 3, 3, 7, 7, 9];
        let absent = [1, 4, 5, 8, 10];
        check_guaranteed(cat_standard, "standard", &dup, &absent);
        check_guaranteed(cat_adaptive, "adaptive", &dup, &absent);
        check_guaranteed(cat_ultra, "ultra", &dup, &absent);
        check_guaranteed(cat_adv_cp, "adv_cp", &dup, &absent);
    }

    #[test]
    fn negatives_value_correct() {
        let neg = [-100, -5, -2, 0, 3, 8];
        let absent = [1, 4, 6, 7, 9, 12, -3, 100];
        check_guaranteed(cat_standard, "standard", &neg, &absent);
        check_guaranteed(cat_adaptive, "adaptive", &neg, &absent);
        check_guaranteed(cat_ultra, "ultra", &neg, &absent);
        check_guaranteed(cat_adv_cp, "adv_cp", &neg, &absent);
    }

    #[test]
    fn single_and_all_equal_no_div_zero() {
        let one = [7];
        assert_eq!(cat_standard(&one, 7), Some(0));
        assert_eq!(cat_standard(&one, 3), None);
        assert_eq!(cat_ultra(&one, 7), Some(0));
        assert_eq!(cat_adaptive(&one, 7), Some(0));
        assert_eq!(cat_adv_cp(&one, 7), Some(0));
        assert_eq!(cat_lite(&one, 7), Some(0));

        let eq = [5, 5, 5];
        assert_eq!(cat_standard(&eq, 5), Some(0));
        assert_eq!(cat_ultra(&eq, 5), Some(0));
        assert_eq!(cat_adaptive(&eq, 5), Some(0));
        assert_eq!(cat_adv_cp(&eq, 5), Some(0));
        assert_eq!(cat_lite(&eq, 5), Some(0));
        assert_eq!(cat_standard(&eq, 2), None);
        assert_eq!(cat_ultra(&eq, 9), None);
        assert_eq!(cat_adaptive(&eq, 4), None);
        assert_eq!(cat_adv_cp(&eq, 6), None);
        assert_eq!(cat_lite(&eq, 1), None);
    }

    #[test]
    fn uniform_arrays() {
        let n = 1000usize;
        let u: Vec<i64> = (0..n).map(|i| i as i64 * 4).collect();
        let absent: Vec<i64> = (0..500).map(|i| i as i64 * 4 + 2).collect();
        check_guaranteed(cat_standard, "standard", &u, &absent);
        check_guaranteed(cat_adaptive, "adaptive", &u, &absent);
        check_guaranteed(cat_ultra, "ultra", &u, &absent);
        check_guaranteed(cat_adv_cp, "adv_cp", &u, &absent);
        // cat_lite's home turf: uniform data
        check_guaranteed(cat_lite, "lite", &u, &absent);
    }

    #[test]
    fn exponential_arrays() {
        let e: Vec<i64> = (0..=40).map(|k| 1i64 << k).collect();
        let absent = [3i64, 5, 6, 7, 9, 100, 1 << 41, -(1 << 10)];
        // cat_lite is intentionally left out: not guaranteed complete here.
        check_guaranteed(cat_standard, "standard", &e, &absent);
        check_guaranteed(cat_adaptive, "adaptive", &e, &absent);
        check_guaranteed(cat_ultra, "ultra", &e, &absent);
        check_guaranteed(cat_adv_cp, "adv_cp", &e, &absent);
    }

    #[test]
    fn clustered_arrays() {
        let mut c = vec![10i64; 2000];
        c.extend_from_slice(&[40, 41, 43]);
        let absent = [9i64, 11, 39, 42, 44];
        check_guaranteed(cat_standard, "standard", &c, &absent);
        check_guaranteed(cat_adaptive, "adaptive", &c, &absent);
        check_guaranteed(cat_ultra, "ultra", &c, &absent);
        check_guaranteed(cat_adv_cp, "adv_cp", &c, &absent);
    }

    #[test]
    fn large_uniform_boundaries() {
        let n = 100_000usize;
        let big: Vec<i64> = (0..n).map(|i| i as i64 * 3).collect();
        let absent = [1i64, 3 * 50_000 + 1, -3, 3 * n as i64];
        check_guaranteed(cat_standard, "standard", &big, &absent);
        check_guaranteed(cat_adaptive, "adaptive", &big, &absent);
        check_guaranteed(cat_ultra, "ultra", &big, &absent);
        check_guaranteed(cat_adv_cp, "adv_cp", &big, &absent);
        check_guaranteed(cat_lite, "lite", &big, &absent);
    }

    #[test]
    fn empty_and_bad_input() {
        assert_eq!(cat_standard(&[], 1), None);
        assert_eq!(cat_ultra(&[], 1), None);
        assert_eq!(cat_adaptive(&[], 1), None);
        assert_eq!(cat_adv_cp(&[], 1), None);
        assert_eq!(cat_lite(&[], 1), None);
    }

    #[test]
    fn string_singletons() {
        // sorted chars of "catfind": a,c,d,f,i,n,t
        assert_eq!(string_cat_standard("catfind", 't', 0, -1, false), Ok(Some(6)));
        assert_eq!(string_cat_standard("catfind", 'c', 0, -1, false), Ok(Some(1)));
        assert_eq!(string_cat_standard("catfind", 'z', 0, -1, false), Ok(None));
        // every flavor agrees on this single-occurrence index
        assert_eq!(string_cat_lite("catfind", 't', 0, -1, false), Ok(Some(6)));
        assert_eq!(string_cat_adaptive("catfind", 't', 0, -1, false), Ok(Some(6)));
        assert_eq!(string_cat_ultra("catfind", 't', 0, -1, false), Ok(Some(6)));
        assert_eq!(string_cat_adv_cp("catfind", 't', 0, -1, false), Ok(Some(6)));
        // "hello world" contains a space; space is printable
        assert_eq!(string_cat_standard("hello world", 'w', 0, -1, false), Ok(Some(10)));
        // duplicates: any index into the sorted 'n' block (110)
        match string_cat_standard("banana", 'n', 0, -1, false) {
            Ok(Some(i)) => assert!((3..=5).contains(&i)),
            other => panic!("unexpected: {:?}", other),
        }
    }

    #[test]
    fn string_slices() {
        assert_eq!(string_cat_standard("hello world", 'h', 0, 5, false), Ok(Some(1)));
        assert_eq!(string_cat_standard("hello world", 'w', 0, 5, false), Ok(None));
        assert_eq!(string_cat_standard("abcdef", 'c', 0, -3, false), Ok(Some(2)));
        assert_eq!(string_cat_standard("abcdef", 'd', 0, -3, false), Ok(None));
        assert_eq!(string_cat_standard("abcdef", 'd', -3, -1, false), Ok(Some(0)));
        assert_eq!(string_cat_standard("abcdef", 'f', -3, -1, false), Ok(Some(2)));
        assert_eq!(string_cat_standard("abcdef", 'a', 7, -1, false), Ok(None));
        assert_eq!(string_cat_standard("abcdef", 'a', 2, 2, false), Ok(None));
        assert_eq!(string_cat_standard("", 'a', 0, -1, false), Ok(None));
    }

    #[test]
    fn string_printable_rules() {
        // tab/whitespace are printable
        assert_eq!(string_cat_standard("a\tb", '\t', 0, -1, false), Ok(Some(0)));
        // control char in the string -> error, matches Python ValueError
        let err = string_cat_standard("a\u{1}b", 'a', 0, -1, false).unwrap_err();
        assert_eq!(err.codepoint, 1);
        assert_eq!(err.to_string(), "Non-printable character found: U+0001");
        // ...and is fine when allowed
        assert_eq!(string_cat_standard("a\u{1}b", 'a', 0, -1, true), Ok(Some(1)));
        // DEL 0x7f is not printable (0x7e is the top of the ASCII block)
        assert!(string_cat_standard("\u{7f}", 'a', 0, -1, false).is_err());
        // unicode works when allowed (sorted codepoints e,o,w,喵)
        assert_eq!(string_cat_standard("meow\u{55b5}", 'm', 0, -1, true), Ok(Some(1)));
        assert!(string_cat_standard("meow\u{55b5}", 'm', 0, -1, false).is_err());
    }

    #[test]
    fn ffi_numeric_smoke() {
        let arr = [1i64, 3, 5, 7, 9, 11];
        assert_eq!(cf_cat_standard(arr.as_ptr(), arr.len(), 5), 2);
        assert_eq!(cf_cat_standard(arr.as_ptr(), arr.len(), 4), CF_NOT_FOUND);
        assert_eq!(cf_cat_ultra(arr.as_ptr(), arr.len(), 11), 5);
        assert_eq!(cf_cat_lite(arr.as_ptr(), arr.len(), 1), 0);
        assert_eq!(cf_cat_adaptive(arr.as_ptr(), arr.len(), 9), 4);
        assert_eq!(cf_cat_adv_cp(arr.as_ptr(), arr.len(), 3), 1);
    }

    #[test]
    fn ffi_string_smoke() {
        let text = "catfind";
        unsafe {
            assert_eq!(
                cf_string_cat_standard(
                    text.as_ptr(),
                    text.len(),
                    't' as u32,
                    0,
                    -1,
                    0
                ),
                6
            );
            assert_eq!(
                cf_string_cat_ultra(text.as_ptr(), text.len(), 'z' as u32, 0, -1, 0),
                CF_NOT_FOUND
            );
            assert_eq!(
                cf_string_cat_standard(text.as_ptr(), text.len(), 't' as u32, 0, 2, 0),
                CF_NOT_FOUND
            );
        }
    }
}
