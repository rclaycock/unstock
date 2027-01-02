# SPDX-License-Identifier: GPL-3.0-or-later
"""Offline layout checks adapted from Stack Builder 53. No code generation."""
from math import isfinite

MAX_WORDS = 80896
FIXED = {22: 1, 23: 1, 24: 1, 25: 1, 26: 1, 27: 2, 30: 16400, 31: 1}


def validate(controls, initial, code, words, output):
    """Return state size in float words. Raise ValueError on a bad layout."""
    def integer(value):
        return type(value) is int and -2147483648 <= value <= 2147483647

    if not all(map(integer, (controls, words, output))):
        raise ValueError("Expected integer dimensions")
    if not isinstance(initial, list) or not 0 <= controls < len(initial) <= words <= MAX_WORDS:
        raise ValueError("Invalid memory size")
    if not all(type(x) in (int, float) and abs(x) <= 16777215 and isfinite(x) for x in initial):
        raise ValueError("Invalid initial value")
    if not isinstance(code, list) or not code or len(code) % 7 or not all(map(integer, code)):
        raise ValueError("Expected seven integers per node")
    if not controls + len(code) // 7 == output < len(initial):
        raise ValueError("Invalid final output")

    cursor = len(initial)
    for index in range(0, len(code), 7):
        op, a, b, c, start, size, dest = code[index:index+7]
        if not 0 <= op <= 33 or dest != controls + 1 + index // 7:
            raise ValueError("Invalid operation or destination")
        if not all(0 <= slot < len(initial) for slot in (a, b, c)):
            raise ValueError("Input outside value area")
        if start != cursor or start + size > words:
            raise ValueError("State gap, overlap or overflow")
        if op == 29:
            if size < 99:
                raise ValueError("Variable state too short")
        elif size != FIXED.get(op, 0):
            raise ValueError("Wrong state size for operation")
        cursor += size
    if cursor != words:
        raise ValueError("Unused state words")
    return cursor - len(initial)
