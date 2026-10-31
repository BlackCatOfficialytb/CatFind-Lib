"""
CatFind - Fast search algorithms combining Interpolation Search with Exponential Probing.

Pure-Python core; the same algorithms are also shipped as a C/C++ library
(`c/`), a Rust crate (`rust/`) and a Lua module (`lua/`). See the README.
"""

from .find_method import cat_lite, cat_standard, cat_adaptive, cat_ultra, cat_adv_cp
from .string import (
    string_cat_lite,
    string_cat_standard,
    string_cat_adaptive,
    string_cat_ultra,
    string_cat_adv_cp,
)

__version__ = "0.1.0"
__all__ = [
    "cat_lite",
    "cat_standard",
    "cat_adaptive",
    "cat_ultra",
    "cat_adv_cp",
    "string_cat_lite",
    "string_cat_standard",
    "string_cat_adaptive",
    "string_cat_ultra",
    "string_cat_adv_cp",
]
