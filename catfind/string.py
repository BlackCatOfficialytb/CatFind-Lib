"""
String support for CatFind.

Reshapes a string into CatFind's numeric format and searches it:

1. take the characters of ``s[start:end]`` (like Python slicing, with the
   library's special case ``end=-1`` meaning "to the end of the string"),
2. validate every character against ``string.printable`` unless
   ``non_printable_allowed`` is True (raises ``ValueError`` otherwise),
3. sort the ordinals and run one of the CatFind searching functions on them.

The returned index therefore refers to the **sorted ordinal list**, not to
the original string. Example: ``"catfind"`` sorted is ``a,c,d,f,i,n,t`` so
``string_cat_standard("catfind", "t") == 6``.
"""

from .find_method import cat_lite, cat_standard, cat_adaptive, cat_ultra, cat_adv_cp

# Kept as an explicit constant (with a stdlib check for exactness) instead of
# importing stdlib `string` at call time, so the module stays self-contained.
_PRINTABLE = (
    "0123456789"
    "abcdefghijklmnopqrstuvwxyz"
    "ABCDEFGHIJKLMNOPQRSTUVWXYZ"
    "!\"#$%&'()*+,-./:;<=>?@[\\]^_`{|}~"
    " \t\n\r\x0b\x0c"
)

try:
    import string as _stdlib_string
    assert _PRINTABLE == _stdlib_string.printable
except (ImportError, AssertionError):
    pass


def _string_to_ordinals(string, start, end, non_printable_allowed):
    """Convert a substring to a sorted list of ordinal values."""
    if end == -1:
        end = len(string)
    substring = string[start:end]
    ordinals = []
    for char in substring:
        if not non_printable_allowed and char not in _PRINTABLE:
            raise ValueError(f"Non-printable character found: {repr(char)}")
        ordinals.append(ord(char))
    ordinals.sort()
    return ordinals


def string_cat_lite(string: str, target: str, start: int = 0, end: int = -1, non_printable_allowed: bool = False):
    ordinals = _string_to_ordinals(string, start, end, non_printable_allowed)
    return cat_lite(ordinals, ord(target))


def string_cat_standard(string: str, target: str, start: int = 0, end: int = -1, non_printable_allowed: bool = False):
    ordinals = _string_to_ordinals(string, start, end, non_printable_allowed)
    return cat_standard(ordinals, ord(target))


def string_cat_adaptive(string: str, target: str, start: int = 0, end: int = -1, non_printable_allowed: bool = False):
    ordinals = _string_to_ordinals(string, start, end, non_printable_allowed)
    return cat_adaptive(ordinals, ord(target))


def string_cat_ultra(string: str, target: str, start: int = 0, end: int = -1, non_printable_allowed: bool = False):
    ordinals = _string_to_ordinals(string, start, end, non_printable_allowed)
    return cat_ultra(ordinals, ord(target))


def string_cat_adv_cp(string: str, target: str, start: int = 0, end: int = -1, non_printable_allowed: bool = False):
    ordinals = _string_to_ordinals(string, start, end, non_printable_allowed)
    return cat_adv_cp(ordinals, ord(target))
