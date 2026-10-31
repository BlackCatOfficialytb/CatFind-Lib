--- CatFind for Lua
--- Fast search algorithms combining Interpolation Search with Exponential
--- Probing. Faithful Lua port of the C core / Python reference.
---
--- Numeric searchers (`cat_lite`, `cat_standard`, `cat_adaptive`,
--- `cat_ultra`, `cat_adv_cp`) search a *sorted ascending* table (1-based
--- Lua array) and return the **1-based index** of a matching element, or
--- `nil` when the target is absent.
---
--- String searchers (`string_cat_*`) mirror the Python reference: the
--- characters of the slice `s[start:self]` are validated against the
--- printable set, sorted by code point, and searched for the code point of
--- `target`. The returned index refers to the *sorted code point list*,
--- not to the original string. Slice arguments follow Python semantics:
--- `end == -1` means "to the end of the string" (the default), other
--- negative values count from the end, negative `start` counts from the
--- start of the string, and out-of-range/empty slices search nothing.
---
--- On Lua 5.3+/LuaJIT with `utf8` available strings are treated as Unicode
--- code points; on Lua 5.1/5.2 they are treated as bytes (ASCII).
---
--- Usage:
---   local catfind = require("catfind")
---   catfind.cat_ultra({ 1, 3, 5, 7, 9 }, 7)          --> 4
---   catfind.string_cat_standard("catfind", "t")     --> 7
---
--- License: CC0-1.0

local M = { _VERSION = "0.1.0" }

local floor = math.floor

-- Lua 5.3+ ships the `utf8` library; LuaJIT may too. Byte fallback below.
local ok, utf8lib = pcall(function() if utf8 then return utf8 end end)
local has_utf8 = ok and utf8lib ~= nil

------------------------------------------------------------------------
-- Numeric searchers (1-based Lua tables)
------------------------------------------------------------------------

--- 1. CatFind LITE (for competitive programming).
--- Ultra-minimal, O(1)-ish on friendly data. NOT guaranteed complete on
--- skewed distributions: use cat_standard/cat_ultra for full reliability.
function M.cat_lite(a, x)
    local n = #a
    if n == 0 or x < a[1] or x > a[n] then return nil end
    if a[1] == a[n] then return a[1] == x and 1 or nil end

    -- Interpolation jump.
    local p = floor((x - a[1]) * (n - 1) / (a[n] - a[1])) + 1
    if a[p] == x then return p end

    -- Small local scan (pounce).
    local d = a[p] < x and 1 or -1
    for i = 1, 31 do
        local curr = p + i * d
        if curr < 1 or curr > n then break end
        if a[curr] == x then return curr end
        if (d == 1 and a[curr] > x) or (d == -1 and a[curr] < x) then break end
    end
    return nil
end

--- 2. CatFind STANDARD: interpolation jump + binary fallback (always
--- correct).
function M.cat_standard(arr, target)
    local n = #arr
    if n == 0 then return nil end
    local v_min, v_max = arr[1], arr[n]
    if target < v_min or target > v_max then return nil end
    if v_max == v_min then return v_min == target and 1 or nil end

    -- Calculate jump position.
    local pos = floor((target - v_min) * (n - 1) / (v_max - v_min)) + 1
    if pos < 1 then pos = 1 elseif pos > n then pos = n end
    if arr[pos] == target then return pos end

    -- Binary search fallback on the remaining side.
    local l, r
    if arr[pos] < target then l, r = pos, n else l, r = 1, pos end
    while l <= r do
        local m = floor((l + r) / 2)
        if arr[m] == target then return m end
        if arr[m] < target then l = m + 1 else r = m - 1 end
    end
    return nil
end

--- 3. CatFind ADAPTIVE (ultimate version): immune to exponential/skewed
--- distributions.
function M.cat_adaptive(arr, target)
    local n = #arr
    if n == 0 then return nil end
    local lo, hi = 1, n
    local v_lo, v_hi = arr[1], arr[n]

    if target < v_lo or target > v_hi then return nil end
    -- All elements are the same or only one element.
    if v_hi == v_lo then return arr[1] == target and 1 or nil end

    -- Step 1: interpolation jump, clamped into [lo, hi].
    local pos = floor(lo + (hi - lo) * (target - v_lo) / (v_hi - v_lo))
    if pos < lo then pos = lo elseif pos > hi then pos = hi end

    if arr[pos] == target then return pos end

    -- Small local linear scan around pos (pounce).
    local POUNCE_RANGE = 5
    for i = 1, POUNCE_RANGE do
        if pos + i <= hi and arr[pos + i] == target then return pos + i end
        if pos - i >= lo and arr[pos - i] == target then return pos - i end
    end

    -- Step 2: exponential probing (adaptive pounce).
    local b = 1
    local l, r
    if arr[pos] < target then
        local c_lo, c_hi = pos, hi
        while c_lo + b <= c_hi and arr[c_lo + b] < target do
            c_lo = c_lo + b
            b = b * 2
        end
        l, r = c_lo, math.min(c_lo + b, c_hi)
    else
        local c_lo, c_hi = lo, pos
        while c_hi - b >= c_lo and arr[c_hi - b] > target do
            c_hi = c_hi - b
            b = b * 2
        end
        l, r = math.max(c_hi - b, c_lo), c_hi
    end

    -- Step 3: minimal binary search on the discovered tiny range.
    while l <= r do
        local m = floor((l + r) / 2)
        if arr[m] == target then return m end
        if arr[m] < target then l = m + 1 else r = m - 1 end
    end
    return nil
end

--- 4. CatFind ULTRA: re-interpolates on every narrowed range
--- (O(log log n) on uniform data). The recommended general searcher.
function M.cat_ultra(arr, target)
    local n = #arr
    if n == 0 then return nil end

    local lo, hi = 1, n
    if target < arr[lo] or target > arr[hi] then return nil end

    while lo <= hi do
        -- Small range: gallop from the closer end.
        if hi - lo < 64 then
            if target - arr[lo] <= arr[hi] - target then
                while lo <= hi and arr[lo] < target do lo = lo + 1 end
                if lo <= hi and arr[lo] == target then return lo end
                return nil
            else
                while hi >= lo and arr[hi] > target do hi = hi - 1 end
                if hi >= lo and arr[hi] == target then return hi end
                return nil
            end
        end

        local v_lo, v_hi = arr[lo], arr[hi]
        if v_lo == v_hi then return v_lo == target and lo or nil end

        -- Re-interpolate every iteration.
        local pos = lo + floor((target - v_lo) * (hi - lo) / (v_hi - v_lo))
        if pos < lo then pos = lo elseif pos > hi then pos = hi end

        local v = arr[pos]
        if v == target then
            return pos
        elseif v < target then
            lo = pos + 1
            -- One exponential doubling step skips ahead faster than
            -- re-interpolating back into the same bad region.
            local gap = 1
            while lo + gap <= hi and arr[lo + gap] < target do
                lo = lo + gap
                gap = gap * 2
            end
        else
            hi = pos - 1
            local gap = 1
            while hi - gap >= lo and arr[hi - gap] > target do
                hi = hi - gap
                gap = gap * 2
            end
        end
    end
    return nil
end

--- 5. CatFind ADV CP: the adaptive version compressed for fast coding in
--- competitive matches. Always correct (binary fallback included).
function M.cat_adv_cp(a, x)
    local n = #a
    if n == 0 or x < a[1] or x > a[n] then return nil end
    if a[1] == a[n] then return a[1] == x and 1 or nil end

    local p = floor((x - a[1]) * (n - 1) / (a[n] - a[1])) + 1
    if a[p] == x then return p end

    local b = 1
    local l, r
    if a[p] < x then
        local L, R = p, n
        while L + b < R and a[L + b] < x do
            L = L + b
            b = b * 2
        end
        l, r = L, math.min(L + b, R)
    else
        local L, R = 1, p
        while R - b > L and a[R - b] > x do
            R = R - b
            b = b * 2
        end
        l, r = math.max(R - b, L), R
    end

    while l <= r do
        local m = floor((l + r) / 2)
        if a[m] == x then return m end
        if a[m] < x then l = m + 1 else r = m - 1 end
    end
    return nil
end

------------------------------------------------------------------------
-- String support
------------------------------------------------------------------------

-- The exact set of Python's `string.printable` (ASCII 32..126 plus tab,
-- LF, VT, FF, CR).
local function is_printable_codepoint(cp)
    return (cp >= 32 and cp <= 126) or cp == 9 or cp == 10 or cp == 11 or cp == 12 or cp == 13
end

-- Convert `s` to a list of code points (chars for Lua 5.1 byte fallback).
local function to_codepoints(s)
    local cps = {}
    if has_utf8 then
        for _, c in utf8lib.codes(s) do
            cps[#cps + 1] = c
        end
    else
        for i = 1, #s do
            cps[i] = s:byte(i)
        end
    end
    return cps
end

-- Single-character target string -> code point (mirrors Python's ord()).
local function char_to_codepoint(target)
    if has_utf8 then
        local len = utf8lib.len(target)
        if len ~= 1 then
            error("ord() expected a single character, got len " .. tostring(len), 2)
        end
        return utf8lib.codepoint(target)
    else
        if #target ~= 1 then
            error("ord() expected a single character, got len " .. #target, 2)
        end
        return target:byte()
    end
end

-- Python slice resolution of [start:end] over a slice length `n`.
local function slice_bounds(n, start_, end_)
    local a = start_ < 0 and (n + start_) or start_
    if a < 0 then a = 0 elseif a > n then a = n end
    local b
    if end_ == -1 then
        b = n -- library special case: -1 means "to the end"
    elseif end_ < 0 then
        b = n + end_
        if b < 0 then b = 0 end
    else
        b = end_
        if b > n then b = n end
    end
    return a, b
end

-- Sorted list of code points of s[start:end], validated like Python.
local function string_ordinals(s, start_, end_, non_printable_allowed)
    local cps = to_codepoints(s)
    local n = #cps
    local a, b = slice_bounds(n, start_ or 0, end_ or -1)
    local out = {}
    for i = a + 1, b do
        local cp = cps[i]
        if not non_printable_allowed and not is_printable_codepoint(cp) then
            error(string.format("Non-printable character found: U+%04X", cp), 2)
        end
        out[#out + 1] = cp
    end
    table.sort(out)
    return out
end

local function make_string_searcher(numeric)
    return function(s, target, start_, end_, non_printable_allowed)
        if type(s) ~= "string" then
            error("bad argument #1 to 'string_cat_*' (string expected)", 2)
        end
        local t = char_to_codepoint(target)
        local ordinals = string_ordinals(s, start_ or 0, end_ or -1,
                                         non_printable_allowed)
        return numeric(ordinals, t)
    end
end

M.string_cat_lite     = make_string_searcher(M.cat_lite)
M.string_cat_standard = make_string_searcher(M.cat_standard)
M.string_cat_adaptive = make_string_searcher(M.cat_adaptive)
M.string_cat_ultra    = make_string_searcher(M.cat_ultra)
M.string_cat_adv_cp   = make_string_searcher(M.cat_adv_cp)

M._DESCRIPTION = "CatFind: interpolation search + exponential probing (Lua)"
return M
