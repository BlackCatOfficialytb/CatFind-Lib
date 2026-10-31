-- CatFind Lua conformance tests. Plain Lua, no framework.
-- Usage: lua lua/test_catfind.lua  (any dir, or run from lua/)

local dir = (arg and arg[0] or ""):match("^(.*)/[^/]+$") or "."
package.path = dir .. "/?.lua;" .. dir .. "/?/init.lua;" .. package.path

local catfind = require("catfind")

local checks, failures = 0, 0

local function check(cond)
    checks = checks + 1
    if not cond then
        failures = failures + 1
        print("FAIL line " .. tostring(debug and debug.getinfo(2, "l").currentline or "?"))
    end
end

local numeric_fns = {
    catfind.cat_lite, catfind.cat_standard, catfind.cat_adaptive,
    catfind.cat_ultra, catfind.cat_adv_cp,
}
local numeric_names = { "cat_lite", "cat_standard", "cat_adaptive", "cat_ultra", "cat_adv_cp" }

-- Every present value must be found (valid index, value matches);
-- every absent value must yield nil.
local function check_guaranteed(fn, name, a, absent)
    for _, v in ipairs(a) do
        checks = checks + 1
        local idx = fn(a, v)
        if not idx or idx < 1 or idx > #a or a[idx] ~= v then
            failures = failures + 1
            print("FAIL " .. name .. ": present value " .. tostring(v) .. " not found correctly")
        end
    end
    for _, v in ipairs(absent) do
        checks = checks + 1
        if fn(a, v) ~= nil then
            failures = failures + 1
            print("FAIL " .. name .. ": absent value " .. tostring(v) .. " reported as found")
        end
    end
end

local function make_arith(n, step, offset)
    local t = {}
    for i = 1, n do t[i] = offset + (i - 1) * step end
    return t
end

------------------------------------------------------------------------
-- Numeric tests
------------------------------------------------------------------------

local six = { 1, 3, 5, 7, 9, 11 }
local neg = { -100, -5, -2, 0, 3, 8 }
local dup = { 3, 3, 3, 7, 7, 9 }
local one = { 7 }
local equal = { 5, 5, 5 }

-- small-array exact hits (1-based)
check(catfind.cat_standard(six, 5) == 3)
check(catfind.cat_standard(six, 7) == 4)
check(catfind.cat_standard(six, 1) == 1)
check(catfind.cat_standard(six, 11) == 6)
check(catfind.cat_ultra(six, 5) == 3)
check(catfind.cat_ultra(six, 11) == 6)
check(catfind.cat_adaptive(six, 9) == 5)
check(catfind.cat_adv_cp(six, 3) == 2)

local small_present = { 1, 3, 5, 7, 9, 11 }
local small_absent = { 0, 2, 4, 6, 8, 10, 12, -3, 100 }
local neg_absent = { 1, 4, 6, 7, 9, 12, -3, 100 }
local exp_absent = { 3, 5, 6, 7, 9, 11, 13, 24 }
local dup_present = { 3, 7, 9 }
local dup_absent = { 1, 4, 5, 8, 10 }

check_guaranteed(catfind.cat_standard, "cat_standard", six, small_absent)
check_guaranteed(catfind.cat_adaptive, "cat_adaptive", six, small_absent)
check_guaranteed(catfind.cat_ultra, "cat_ultra", six, small_absent)
check_guaranteed(catfind.cat_adv_cp, "cat_adv_cp", six, small_absent)
check_guaranteed(catfind.cat_standard, "cat_standard", neg, neg_absent)
check_guaranteed(catfind.cat_adaptive, "cat_adaptive", neg, neg_absent)
check_guaranteed(catfind.cat_ultra, "cat_ultra", neg, neg_absent)
check_guaranteed(catfind.cat_adv_cp, "cat_adv_cp", neg, neg_absent)
check_guaranteed(catfind.cat_standard, "cat_standard", dup, dup_absent)
check_guaranteed(catfind.cat_adaptive, "cat_adaptive", dup, dup_absent)
check_guaranteed(catfind.cat_ultra, "cat_ultra", dup, dup_absent)
check_guaranteed(catfind.cat_adv_cp, "cat_adv_cp", dup, dup_absent)

-- single element and all-equal arrays (no divide-by-zero)
check(catfind.cat_standard(one, 7) == 1)
check(catfind.cat_standard(one, 3) == nil)
check(catfind.cat_standard(one, 9) == nil)
check(catfind.cat_ultra(one, 7) == 1)
check(catfind.cat_adaptive(one, 7) == 1)
check(catfind.cat_adv_cp(one, 7) == 1)
check(catfind.cat_lite(one, 7) == 1)
local r = catfind.cat_standard(equal, 5)
check(r ~= nil and equal[r] == 5)
r = catfind.cat_ultra(equal, 5)
check(r ~= nil and equal[r] == 5)
r = catfind.cat_adaptive(equal, 5)
check(r ~= nil and equal[r] == 5)
r = catfind.cat_adv_cp(equal, 5)
check(r ~= nil and equal[r] == 5)
r = catfind.cat_lite(equal, 5)
check(r ~= nil and equal[r] == 5)
check(catfind.cat_standard(equal, 2) == nil)
check(catfind.cat_ultra(equal, 9) == nil)
check(catfind.cat_adaptive(equal, 4) == nil)
check(catfind.cat_adv_cp(equal, 6) == nil)
check(catfind.cat_lite(equal, 1) == nil)

-- uniform arithmetic arrays (cat_lite's home turf)
do
    local n = 1000
    local u = make_arith(n, 4, 0)
    local absent = make_arith(500, 4, 2)
    local lite_absent = { 2, 6, 999, 4 * 999 + 2 }
    local mid_absent = { 1, 4 * 21 + 1, 4 * 500 + 3 }
    check_guaranteed(catfind.cat_standard, "cat_standard(uniform)", u, absent)
    check_guaranteed(catfind.cat_adaptive, "cat_adaptive(uniform)", u, absent)
    check_guaranteed(catfind.cat_ultra, "cat_ultra(uniform)", u, absent)
    check_guaranteed(catfind.cat_adv_cp, "cat_adv_cp(uniform)", u, mid_absent)
    check_guaranteed(catfind.cat_lite, "cat_lite(uniform)", u, lite_absent)
end

-- exponential distribution (skip cat_lite by design)
do
    local e = {}
    for k = 0, 40 do e[k + 1] = 2 ^ k end
    check_guaranteed(catfind.cat_standard, "cat_standard(exponential)", e, exp_absent)
    check_guaranteed(catfind.cat_adaptive, "cat_adaptive(exponential)", e, exp_absent)
    check_guaranteed(catfind.cat_ultra, "cat_ultra(exponential)", e, exp_absent)
    check_guaranteed(catfind.cat_adv_cp, "cat_adv_cp(exponential)", e, exp_absent)
end

-- clustered duplicates
do
    local c = {}
    for i = 1, 2000 do c[i] = 10 end
    c[2001] = 40
    c[2002] = 41
    c[2003] = 43
    local clustered_absent = { 9, 11, 39, 42, 44 }
    check_guaranteed(catfind.cat_standard, "cat_standard(clustered)", c, clustered_absent)
    check_guaranteed(catfind.cat_adaptive, "cat_adaptive(clustered)", c, clustered_absent)
    check_guaranteed(catfind.cat_ultra, "cat_ultra(clustered)", c, clustered_absent)
    check_guaranteed(catfind.cat_adv_cp, "cat_adv_cp(clustered)", c, clustered_absent)
end

-- large uniform array incl. boundaries
do
    local n = 100000
    local big = make_arith(n, 3, 0)
    local edges = { 0, 3 * (n - 1) }
    local big_absent = { 1, 3 * 50000 + 1, -3, 3 * n }
    check_guaranteed(catfind.cat_standard, "cat_standard(big)", big, big_absent)
    check_guaranteed(catfind.cat_adaptive, "cat_adaptive(big)", big, big_absent)
    check_guaranteed(catfind.cat_ultra, "cat_ultra(big)", big, big_absent)
    check_guaranteed(catfind.cat_adv_cp, "cat_adv_cp(big)", big, big_absent)
    check_guaranteed(catfind.cat_lite, "cat_lite(big)", big, big_absent)
end

print("lua(" .. _VERSION .. "): " .. checks - failures .. "/" .. checks .. " numeric checks passed")

------------------------------------------------------------------------
-- String tests (same running counters as above)
------------------------------------------------------------------------

-- sorted code points of "catfind" = a,c,d,f,i,n,t (single-occurrence)
check(catfind.string_cat_standard("catfind", "t") == 7) -- 1-based
check(catfind.string_cat_standard("catfind", "c") == 2)
check(catfind.string_cat_standard("catfind", "z") == nil)

local string_fns = {
    catfind.string_cat_lite, catfind.string_cat_standard,
    catfind.string_cat_adaptive, catfind.string_cat_ultra,
    catfind.string_cat_adv_cp,
}

for i = 1, 5 do
    local fn = string_fns[i]
    check(fn("catfind", "t") == 7)
    check(fn("catfind", "a") == 1)
    check(fn("catfind", "z") == nil)
    check(fn("catfind", "\1") == nil)          -- target ordinal 1 not in "catfind"
    check(fn("banana", "n") >= 4)              -- sorted: a,a,a,n,n,n
    check(fn("hello world", "w") == 11)
    check(fn("", "a") == nil)
end

-- duplicates: any matching index in the sorted block
for i = 1, 5 do
    local idx = string_fns[i]("banana", "a")
    check(idx ~= nil and idx >= 1 and idx <= 3)
end

-- slice semantics (1-based positions, Python-like clamping)
for i = 1, 5 do
    local fn = string_fns[i]
    check(fn("hello world", "h", 0, 5) == 2)   -- "hello"
    check(fn("hello world", "o", 0, 5) == 5)
    check(fn("hello world", "w", 0, 5) == nil)
    check(fn("abcdef", "c", 0, -3) == 3)       -- "abc"
    check(fn("abcdef", "d", 0, -3) == nil)
    check(fn("abcdef", "d", -3, -1) == 1)      -- "def"
    check(fn("abcdef", "f", -3, -1) == 3)
    check(fn("abcdef", "a", -3, -1) == nil)
    check(fn("abcdef", "a", 7, -1) == nil)     -- out of range -> empty
    check(fn("abcdef", "a", 2, 2) == nil)      -- empty slice
end

-- printable validation (mirrors Python's string.printable)
local function pcall_err(fn, ...)
    local ok, err = pcall(fn, ...)
    return ok, err
end
local _, err = pcall_err(catfind.string_cat_standard, "a\1b", "a", 0, -1, false)
check(err ~= nil and err:find("Non%-printable") ~= nil, "non-printable raised")
check(catfind.string_cat_standard("a\1b", "a", 0, -1, true) == 2)
check(catfind.string_cat_standard("a\tb", "\t", 0, -1, false) == 1) -- tab IS printable
check(catfind.string_cat_standard("", "a", 0, -1, false) == nil)

-- ord() style target validation
local ok_len = pcall(catfind.string_cat_standard, "cat", "xy")
check(ok_len == false, "multi-char target is an error")

if failures > 0 then
    print(string.format("FAIL lua(%s): %d/%d string checks failed", _VERSION, failures, checks))
    os.exit(1)
end
print(string.format("PASS lua(%s): %d string checks", _VERSION, checks))
