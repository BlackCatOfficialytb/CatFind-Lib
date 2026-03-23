"""
CatFind - Fast search algorithms combining Interpolation Search with Exponential Probing.
"""

from .find_method import cat_lite, cat_standard, cat_adaptive, cat_ultra, cat_adv_cp
from .string import string_cat_standard, string_cat_adaptive, string_cat_ultra

__version__ = "0.0.2.dev20260321225600"
__all__ = [
    "cat_lite",
    "cat_standard",
    "cat_adaptive",
    "cat_ultra",
    "cat_adv_cp",
    "string_cat_standard",
    "string_cat_adaptive",
    "string_cat_ultra",
]
