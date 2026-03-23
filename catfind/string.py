from .find_method import cat_standard, cat_adaptive, cat_ultra
import string as strlib


def _string_to_ordinals(string, start, end, non_printable_allowed):
    """Convert a substring to a sorted list of ordinal values."""
    if end == -1:
        end = len(string)
    substring = string[start:end]
    ordinals = []
    for char in substring:
        if not non_printable_allowed and char not in strlib.printable:
            raise ValueError(f"Non-printable character found: {repr(char)}")
        ordinals.append(ord(char))
    ordinals.sort()
    return ordinals


def string_cat_standard(string: str, target: str, start: int = 0, end: int = -1, non_printable_allowed: bool = False):
    ordinals = _string_to_ordinals(string, start, end, non_printable_allowed)
    return cat_standard(ordinals, ord(target))


def string_cat_adaptive(string: str, target: str, start: int = 0, end: int = -1, non_printable_allowed: bool = False):
    ordinals = _string_to_ordinals(string, start, end, non_printable_allowed)
    return cat_adaptive(ordinals, ord(target))


def string_cat_ultra(string: str, target: str, start: int = 0, end: int = -1, non_printable_allowed: bool = False):
    ordinals = _string_to_ordinals(string, start, end, non_printable_allowed)
    return cat_ultra(ordinals, ord(target))
