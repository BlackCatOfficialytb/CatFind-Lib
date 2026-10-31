# CatFind

> yea i totally just made a new find module that's faster than binary search. i swear i made it.

**CatFind** is a fast search algorithm combining **Interpolation Search** with
**Exponential Probing** (the adaptive part fixes the O(n) worst case that pure
interpolation search hits on exponential/skewed data). One algorithm, five
languages:

| Language | Location | Package form |
|----------|----------|--------------|
| Python (reference) | `catfind/` | `pip install catfind` |
| C | `c/catfind.c` + `c/catfind.h` | `libcatfind.a` / `libcatfind.so` |
| C++ | `c/catfind.hpp` (thin header over the C core) | same lib + header |
| Rust | `rust/` | `catfind` crate (`rlib` + `cdylib`) |
| Lua | `lua/catfind.lua` | single-file module (`require "catfind"`) |

**Every language supports strings.** See [String support](#string-support).

## How it works

Basically, it combines the Interpolation Search + Hash-like Exponential Probing,
that fixes the O(n) worst cases when Exponential cases happen (the Adaptive one).
`cat_ultra` re-interpolates on every narrowed range — that's what makes
interpolation search O(log log n) on uniform data instead of O(log n).

## The functions

All searchers work on a **sorted (ascending)** integer array and return the
index of one matching element, or the language's "not found":

- Python / C / Rust FFI: 0-based index, `-1` when absent.
- Rust: `Option<usize>` (`None` when absent), string variants return
  `Result<Option<usize>, NonPrintableError>`.
- Lua: 1-based index, `nil` when absent.

| Function | Behavior | Always correct? |
|----------|----------|-----------------|
| `cat_lite` | interpolation jump + 31-step "pounce"; ultra-minimal, O(1)-ish on friendly data | **no** — may miss on skewed distributions (classic CP tradeoff) |
| `cat_standard` | interpolation jump + binary-search fallback | yes |
| `cat_adaptive` | jump + ±5 pounce + exponential probing + binary fallback, immune to skew | yes |
| `cat_ultra` | re-interpolating loop + one adaptive gallop step; the recommended general searcher | yes |
| `cat_adv_cp` | compact adaptive for competitive programming | yes |
| `string_cat_*` | the same five algorithms applied to the sorted ordinals of a string's characters | same as their numeric counterpart |

```python
import catfind
catfind.cat_ultra(list(range(0, 100000, 3)), 99999)   # -> 33333
```

## String support

The string functions reshape a string into CatFind's numeric format:

1. take the characters of the slice `s[start:end]`,
2. validate every character against Python's `string.printable` set
   (unless `non_printable_allowed` is set), 
3. sort the ordinals and search for the ordinal of the `target` character.

**The returned index refers to the sorted ordinal list, not to the original
string.** Example: `"catfind"` sorted is `a,c,d,f,i,n,t`, so
`string_cat_standard("catfind", "t") == 6` (Python / C / Rust FFI) or `7`
(Lua, 1-based).

Slice rules (mirroring the Python reference, same in every language):

- `end == -1` → search the whole string (this is the default),
- other negative `end` → stop `|end|` characters before the end of the string
  (`"abcdef"[0:-3]` = `"abc"`),
- negative `start` → count from the end of the string (`"abcdef"[-3:]` = `"def"`),
- out-of-range / empty slices are clamped into an empty (never-matching) search.

Error behavior: Python raises `ValueError`, C & the Rust FFI return
`-2 (CF_INVALID_INPUT)`, Rust returns `Err(NonPrintableError)`, Lua raises a
Lua error. (Whitespace like `"\t"` **is** printable — it's in
`string.printable`.)

Encodings: Python and Rust (`&str`) are Unicode code point based; Lua uses
code points when the `utf8` library exists (Lua 5.3+) and bytes otherwise
(ASCII); C is byte based (`char`), which covers ASCII and any byte-oriented
use case. Pass `non_printable_allowed = true` to work with arbitrary
byte/code point content:

```python
string_cat_standard("meow\u55b5", "m", non_printable_allowed=True)  # -> 1
```

```c
cf_string_cat_ultra("catfind", 7, 't', 0, -1, 0); /* -> 6 */
```

## Quick start

### Python

```python
import catfind
catfind.cat_lite(a, x)                 # fastest, friendly data
catfind.cat_ultra(a, x)                # recommended general purpose
catfind.string_cat_standard("catfind", "t")   # -> 6
```

Install: `pip install catfind`

### C

```c
#include "catfind.h"

long long arr[] = { 1, 3, 5, 7, 9, 11 };
cf_int i = cf_cat_ultra(arr, 6, 7);      /* -> 3 (0-based index) */
cf_int j = cf_string_cat_standard("catfind", 7, 't', 0, -1, 0);  /* -> 6 */
```

Build & install:

```sh
make -C c            # libcatfind.a, libcatfind.so + test binaries
cc myapp.c -Ic c/catfind.c -o myapp   # or link against libcatfind.so
```

### C++

```cpp
#include "catfind.hpp"

std::vector<long long> arr{ 1, 3, 5, 7, 9, 11 };
long long i = catfind::cat_ultra(arr, 7);          // -> 3
long long j = catfind::string_cat_standard("catfind", 't');  // -> 6
```

### Rust

```rust
use catfind::{cat_ultra, string_cat_standard};

let data: Vec<i64> = (0..1000).map(|i| i * 3).collect();
assert_eq!(cat_ultra(&data, 999), Some(333));

// sorted chars of "catfind" = a,c,d,f,i,n,t
assert_eq!(string_cat_standard("catfind", 't', 0, -1, false), Ok(Some(6)));
```

Add the path dependency from another crate:
`catfind = { path = "path/to/CatFind-Lib/rust" }`

The crate also builds a `cdylib` exporting the C ABI (`cf_cat_*`,
`cf_string_cat_*`) identical to `c/catfind.h`, so any language that can
`dlopen` may use the Rust build directly.

### Lua

```lua
local catfind = require("catfind")
catfind.cat_ultra({ 1, 3, 5, 7, 9 }, 7)        --> 4 (1-based)
catfind.string_cat_standard("catfind", "t")    --> 7
```

Copy `lua/catfind.lua` into your project (Lua 5.1 ... Lua 5.4 friendly).

## Build & test

```sh
make            # builds c/libcatfind.a + c/libcatfind.so
make test       # runs all five language test suites:
                #   c:      c/test_catfind(.c)  (~7k checks)
                #   c++:    c/test_catfindpp    (32 checks)
                #   rust:   cargo test          (14 tests + doctests)
                #   lua:    lua5.4 & lua5.1 conformance suite
                #   python: tests/test_catfind.py
```

## The story

On a beautiful day in March 2026 — specifically the 20th — after the midterm
exams, I was trying to make things and started from Interpolation Search.
I quickly noticed that when the list is an exponent of anything (like 10), it
cooked. So I googled and found hash search is faster but slower when preparing.
Then I thought: if we combine them together, how fast would it be? So I jumped
into Gemini and cooked until I made this (I didn't vibe-code it — I just used
it as a tool to make the better code and benchmark it). The other languages
are faithful ports of the Python/C logic with per-language tests.

## Benchmarking

<img width="2190" height="732" alt="bench1" src="https://github.com/user-attachments/assets/5cc27283-22bc-4173-a8c2-323e66c68413" />
<img width="2190" height="732" alt="bench2" src="https://github.com/user-attachments/assets/599e5c52-cac2-44e0-9dbc-c38a47c51fb8" />

## License

You are f**king allowed to use full of them (CC0-1.0).

## Contact

Discord: dsc.gg/blackcatofficial Or dsc.gg/quackcommunity

Email: quanvm0501alt1@tutamail.com
