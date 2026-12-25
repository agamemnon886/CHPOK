#!/usr/bin/env python3
# Copyright (C) 2026 Kirill Brazhnikov <agamemnon886@gmail.com>
#
# Redistribution and use in source and binary forms, with or without
# modification, are permitted provided that the following conditions
# are met:
#
# 1. Redistributions of source code must retain the above copyright
#    notice, this list of conditions and the following disclaimer.
#
# 2. Redistributions in binary form must reproduce the above copyright
#    notice, this list of conditions and the following disclaimer in the
#    documentation and/or other materials provided with the distribution.
#
# THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS
# "AS IS" AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT
# LIMITED TO, THE IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR
# A PARTICULAR PURPOSE ARE DISCLAIMED. IN NO EVENT SHALL THE COPYRIGHT
# HOLDER OR CONTRIBUTORS BE LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL,
# SPECIAL, EXEMPLARY, OR CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT
# LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES; LOSS OF USE,
# DATA, OR PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY
# THEORY OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT
# (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE
# OF THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
#
# Writes tests/libm/P1/src/tf_refs.c, the reference values of the checks of
# the arithmetic of long double on arm64 (tf_test.c): for each operation of
# tests/libm/tf_operands.txt, its operands, the result, the floating-point
# exceptions and the HLR of the function that the case verifies, and for each
# pair of operands of the comparisons, how they compare. Then the operand, the
# result, the exceptions and the HLR of each conversion. The result is computed
# here with exact fractions and rounded as IEC 60559 requires, with tininess
# detected before rounding and the NaNs of arm64, and not with the code under
# test. Run it when the operands change:
#
#     python3 tests/libm/gen_tf_refs.py --write
#
# and commit the new tf_refs.c with them.
#
# Modified by Kirill Brazhnikov, 2026-12-25: tf_refs.c is written only with
# --write; -h and --help show how to run it, and so does any other call.

import collections
import fractions
import os
import sys

HELP = """\
Usage: python3 tests/libm/gen_tf_refs.py --write
       python3 tests/libm/gen_tf_refs.py -h | --help

Writes tests/libm/P1/src/tf_refs.c, the exact results of the operations of long
double in tests/libm/tf_operands.txt, for the test of libm on arm64.

Options:
  --write      write tf_refs.c
  -h, --help   show this help

How to run it when the operands change, from the top-level directory:

    python3 tests/libm/gen_tf_refs.py --write

Commit the new tf_refs.c with them.
"""

HERE = os.path.dirname(os.path.abspath(__file__))
OPERANDS = os.path.join(HERE, "tf_operands.txt")
OUT = os.path.join(HERE, "P1", "src", "tf_refs.c")
HEADER = os.path.join(HERE, "P1", "src", "tf_refs.h")

# The format binary128: the bits of the fraction, the largest biased
# exponent, the exponent of the least subnormal number, the quiet bit.
FRAC_BITS = 112
EXP_MAX = 0x7fff
LEAST = -16494
QUIET = 1 << (FRAC_BITS - 1)
SIGN_BIT = 1 << 127
INFINITY = EXP_MAX << FRAC_BITS
DEFAULT_NAN = INFINITY | QUIET

OPS = {"add": "TF_ADD", "sub": "TF_SUB", "mul": "TF_MUL", "div": "TF_DIV"}
DIRECTIONS = {"n": "FE_TONEAREST", "z": "FE_TOWARDZERO",
              "d": "FE_DOWNWARD", "u": "FE_UPWARD"}
# The numbers of the HLRs of each function, by the case they state.
HLRS = {
    "add": {"exact": 1, "inexact": 2, "infinite": 3, "largest": 4,
            "zeros": 5, "plus": 6, "minus": 7, "infinity": 8,
            "invalid": 9, "quiet": 10, "signaling": 11},
    "mul": {"exact": 1, "inexact": 2, "tiny": 3, "infinite": 4,
            "largest": 5, "zero": 6, "infinity": 7, "invalid": 8,
            "quiet": 9, "signaling": 10},
    "div": {"exact": 1, "inexact": 2, "tiny": 3, "infinite": 4,
            "largest": 5, "zero": 6, "infinity": 7, "pole": 8,
            "invalid": 9, "quiet": 10, "signaling": 11},
}
HLRS["sub"] = HLRS["add"]

# A binary format: the bits of its fraction, the exponent of its least
# subnormal number, the bits of its infinity and of its sign.
Format = collections.namedtuple("Format", "frac least infinity sign")
BINARY128 = Format(FRAC_BITS, LEAST, INFINITY, SIGN_BIT)
BINARY64 = Format(52, -1074, 0x7ff << 52, 1 << 63)
BINARY32 = Format(23, -149, 0xff << 23, 1 << 31)

# The conversions, by name: how tf_refs.h names them, and the format or the
# integer type (its bits, whether it is signed) on the other side.
CONVERSIONS = {
    "extsf": ("TF_EXTENDSF", BINARY32), "extdf": ("TF_EXTENDDF", BINARY64),
    "truncsf": ("TF_TRUNCSF", BINARY32), "truncdf": ("TF_TRUNCDF", BINARY64),
    "fixsi": ("TF_FIXSI", (32, True)), "fixdi": ("TF_FIXDI", (64, True)),
    "fixunssi": ("TF_FIXUNSSI", (32, False)),
    "fixunsdi": ("TF_FIXUNSDI", (64, False)),
    "floatsi": ("TF_FLOATSI", (32, True)),
    "floatdi": ("TF_FLOATDI", (64, True)),
    "floatunssi": ("TF_FLOATUNSSI", (32, False)),
    "floatunsdi": ("TF_FLOATUNSDI", (64, False)),
}
# The numbers of the HLRs of the conversions to float and double, by the case.
TRUNC_HLRS = {"exact": 1, "inexact": 2, "tiny": 3, "infinite": 4,
              "largest": 5, "infinity": 6, "quiet": 7, "signaling": 8}


def is_nan(x, fmt=BINARY128):
    """Tells whether the bits x are a NaN."""
    return (x & ~fmt.sign) > fmt.infinity


def is_signaling(x, fmt=BINARY128):
    """Tells whether the bits x are a signaling NaN."""
    return is_nan(x, fmt) and (x & (1 << (fmt.frac - 1))) == 0


def is_infinite(x, fmt=BINARY128):
    """Tells whether the bits x are an infinity."""
    return (x & ~fmt.sign) == fmt.infinity


def is_zero(x):
    """Tells whether the bits x are a zero."""
    return (x & ~SIGN_BIT) == 0


def value(x, fmt=BINARY128):
    """Returns the exact value of the finite number whose bits are x."""
    exp = (x & fmt.infinity) >> fmt.frac
    sig = x & ((1 << fmt.frac) - 1)
    if exp != 0:
        sig |= 1 << fmt.frac
        exp -= 1
    result = sig * fractions.Fraction(2) ** (fmt.least + exp)
    return -result if x & fmt.sign else result


def rounded(exact, direction, fmt=BINARY128):
    """Rounds exact, not 0, and returns the bits, the exceptions, the case."""
    sign = fmt.sign if exact < 0 else 0
    mag = abs(exact)
    # The exponent of the last bit of the significand.
    exp = (mag.numerator.bit_length() - mag.denominator.bit_length()
           - fmt.frac)
    while mag >= fractions.Fraction(2) ** (exp + fmt.frac + 1):
        exp += 1
    while mag < fractions.Fraction(2) ** (exp + fmt.frac):
        exp -= 1
    tiny = exp < fmt.least
    exp = max(exp, fmt.least)
    scaled = mag / fractions.Fraction(2) ** exp
    sig = scaled.numerator // scaled.denominator
    rest = scaled - sig
    away = "d" if sign else "u"
    half = fractions.Fraction(1, 2)
    if (direction == away and rest != 0) or (
            direction == "n"
            and (rest > half or (rest == half and sig & 1))):
        sig += 1
    # A carry out of the significand goes into the exponent.
    bits = ((exp - fmt.least) << fmt.frac) + sig
    if bits >= fmt.infinity:
        flags = ["FE_OVERFLOW", "FE_INEXACT"]
        if direction in ("n", away):
            return sign | fmt.infinity, flags, "infinite"
        return sign | (fmt.infinity - 1), flags, "largest"
    if rest == 0:
        return sign | bits, [], "exact"
    if tiny:
        return sign | bits, ["FE_UNDERFLOW", "FE_INEXACT"], "tiny"
    return sign | bits, ["FE_INEXACT"], "inexact"


def add(a, b, direction):
    """Returns the sum of two numbers that are no NaNs."""
    if is_infinite(a) or is_infinite(b):
        if is_infinite(a) and is_infinite(b) and a != b:
            return DEFAULT_NAN, ["FE_INVALID"], "invalid"
        return (a if is_infinite(a) else b), [], "infinity"
    if is_zero(a) and a == b:
        return a, [], "zeros"
    exact = value(a) + value(b)
    if exact == 0:
        if direction == "d":
            return SIGN_BIT, [], "minus"
        return 0, [], "plus"
    return rounded(exact, direction)


def mul(a, b, direction):
    """Returns the product of two numbers that are no NaNs."""
    sign = (a ^ b) & SIGN_BIT
    if is_infinite(a) or is_infinite(b):
        if is_zero(a) or is_zero(b):
            return DEFAULT_NAN, ["FE_INVALID"], "invalid"
        return sign | INFINITY, [], "infinity"
    if is_zero(a) or is_zero(b):
        return sign, [], "zero"
    return rounded(value(a) * value(b), direction)


def div(a, b, direction):
    """Returns the quotient of two numbers that are no NaNs."""
    sign = (a ^ b) & SIGN_BIT
    if (is_infinite(a) and is_infinite(b)) or (is_zero(a) and is_zero(b)):
        return DEFAULT_NAN, ["FE_INVALID"], "invalid"
    if is_infinite(a):
        return sign | INFINITY, [], "infinity"
    if is_zero(b):
        return sign | INFINITY, ["FE_DIVBYZERO"], "pole"
    if is_zero(a) or is_infinite(b):
        return sign, [], "zero"
    return rounded(value(a) / value(b), direction)


def compute(op, direction, a, b):
    """Returns the bits of the result, the exceptions and the HLR."""
    if is_signaling(a) or is_signaling(b):
        result = (a if is_signaling(a) else b) | QUIET
        flags, case = ["FE_INVALID"], "signaling"
    elif is_nan(a) or is_nan(b):
        result, flags, case = (a if is_nan(a) else b), [], "quiet"
    elif op == "add":
        result, flags, case = add(a, b, direction)
    elif op == "sub":
        result, flags, case = add(a, b ^ SIGN_BIT, direction)
    elif op == "mul":
        result, flags, case = mul(a, b, direction)
    else:
        result, flags, case = div(a, b, direction)
    return result, flags, HLRS[op][case]


def reformat(x, source, target):
    """Returns the bits of a NaN or an infinity, x, in another format."""
    sign = target.sign if x & source.sign else 0
    frac = x & ((1 << source.frac) - 1)
    if target.frac > source.frac:
        frac <<= target.frac - source.frac
    else:
        frac >>= source.frac - target.frac
    if is_nan(x, source):
        frac |= 1 << (target.frac - 1)
    return sign | target.infinity | frac


def extend(x, fmt):
    """Converts the number x of a narrower format to binary128."""
    if is_nan(x, fmt) or is_infinite(x, fmt):
        signaling = is_signaling(x, fmt)
        flags = ["FE_INVALID"] if signaling else []
        hlr = 3 if signaling else 2 if is_nan(x, fmt) else 1
        return reformat(x, fmt, BINARY128), flags, hlr
    exact = value(x, fmt)
    if exact == 0:
        return (SIGN_BIT if x & fmt.sign else 0), [], 1
    result, flags, _ = rounded(exact, "n")
    return result, flags, 1


def truncate(x, direction, fmt):
    """Converts the binary128 number x to a narrower format."""
    if is_nan(x) or is_infinite(x):
        case = ("signaling" if is_signaling(x) else
                "quiet" if is_nan(x) else "infinity")
        flags = ["FE_INVALID"] if case == "signaling" else []
        return reformat(x, BINARY128, fmt), flags, TRUNC_HLRS[case]
    if is_zero(x):
        return (fmt.sign if x & SIGN_BIT else 0), [], TRUNC_HLRS["exact"]
    result, flags, case = rounded(value(x), direction, fmt)
    return result, flags, TRUNC_HLRS[case]


def to_integer(x, bits, signed):
    """Converts the binary128 number x to an integer, toward zero."""
    low = -(1 << (bits - 1)) if signed else 0
    high = (1 << (bits - 1)) - 1 if signed else (1 << bits) - 1
    if is_nan(x):
        return 0, ["FE_INVALID"], 5
    negative = x & SIGN_BIT != 0
    if is_infinite(x):
        whole = low - 1 if negative else high + 1
        exact = True
    else:
        # int() rounds a fraction toward zero.
        whole = int(value(x))
        exact = whole == value(x)
    if whole > high:
        result, flags, hlr = high, ["FE_INVALID"], 3
    elif whole < low:
        result, flags, hlr = low, ["FE_INVALID"], 4
    elif exact:
        result, flags, hlr = whole, [], 1
    else:
        result, flags, hlr = whole, ["FE_INEXACT"], 2
    return result & ((1 << bits) - 1), flags, hlr


def from_integer(x, bits, signed):
    """Converts the integer whose bits are x to binary128."""
    number = x - (1 << bits) if signed and x >> (bits - 1) else x
    if number == 0:
        return 0, [], 1
    result, flags, _ = rounded(fractions.Fraction(number), "n")
    return result, flags, 1


def convert(name, direction, x):
    """Returns the bits of the result, the exceptions and the HLR."""
    other = CONVERSIONS[name][1]
    if name.startswith("ext"):
        return extend(x, other)
    if name.startswith("trunc"):
        return truncate(x, direction, other)
    if name.startswith("fix"):
        return to_integer(x, *other)
    return from_integer(x, *other)


def relation(a, b):
    """Returns how the number a compares with b, as tf_refs.h names it."""
    if is_signaling(a) or is_signaling(b):
        return "TF_SIGNALING"
    if is_nan(a) or is_nan(b):
        return "TF_QUIET"
    if is_infinite(a) or is_infinite(b):
        # An infinity is beyond every finite number.
        x, y = [(-1 if n & SIGN_BIT else 1) if is_infinite(n) else 0
                for n in (a, b)]
    else:
        x, y = value(a), value(b)
    if x < y:
        return "TF_LESS"
    return "TF_GREATER" if x > y else "TF_EQUAL"


def words(x):
    """Writes the bits x as the C initializer of a tf_bits_t."""
    return "{0x%016xU, 0x%016xU}" % (x >> 64, x & ((1 << 64) - 1))


def read_operands():
    """Returns the operations, comparisons, conversions of tf_operands.txt."""
    with open(OPERANDS, encoding="ascii") as source:
        lines = [line.split() for line in source if line[0] != "#"]
    cases = [(line[0], line[1], int(line[2], 16), int(line[3], 16))
             for line in lines if line[0] in OPS]
    pairs = [(int(line[1], 16), int(line[2], 16))
             for line in lines if line[0] == "cmp"]
    conversions = [(line[0], line[1], int(line[2], 16))
                   for line in lines if line[0] in CONVERSIONS]
    if len(cases) + len(pairs) + len(conversions) != len(lines):
        sys.exit("tf_operands.txt has a line of another kind")
    return cases, pairs, conversions


def licence():
    """Returns the licence of this script as a C comment."""
    with open(os.path.abspath(__file__), encoding="ascii") as source:
        lines = source.read().split("\n")[1:]
    end = next(i for i, line in enumerate(lines) if "SUCH DAMAGE" in line)
    return "\n".join(["/*"] + [(" *" + line[1:]) for line in lines[:end + 1]]
                     + [" */"])


def main():
    """Writes tf_refs.c."""
    cases, pairs, conversions = read_operands()
    with open(HEADER, encoding="ascii") as header:
        text = header.read()
    for name, table in (("TF_CASES", cases), ("TF_PAIRS", pairs),
                        ("TF_CONVERSIONS", conversions)):
        if "#define %s %dU\n" % (name, len(table)) not in text:
            sys.exit("%s of tf_refs.h is not %d" % (name, len(table)))
    out = [licence(), """
/*
 * The references of the checks of the arithmetic, the comparisons and the
 * conversions of long double on arm64: GENERATED by tests/libm/gen_tf_refs.py
 * from tests/libm/tf_operands.txt, DO NOT MODIFY.
 *
 * MISRA C:2025 Rule 21.12 deviation (this file): the references name the
 * rounding directions and the exceptions of libpok's <fenv.h>.
 */

#include <fenv.h>
#include <float.h>
#include "tf_refs.h"

#if LDBL_MANT_DIG == TF_MANT_DIG
"""]
    out.append("const tf_case_t tf_cases[TF_CASES] = {")
    for op, rnd, a, b in cases:
        result, flags, hlr = compute(op, rnd, a, b)
        out.append("    {%s, %s, %d," % (OPS[op], DIRECTIONS[rnd], hlr))
        out.append("     %s," % words(a))
        out.append("     %s," % words(b))
        out.append("     %s," % words(result))
        out.append("     %s}," % (" | ".join(flags) or "0"))
    out.append("};")
    out.append("")
    out.append("const tf_pair_t tf_pairs[TF_PAIRS] = {")
    for a, b in pairs:
        out.append("    {%s," % relation(a, b))
        out.append("     %s," % words(a))
        out.append("     %s}," % words(b))
    out.append("};")
    out.append("")
    out.append("const tf_conversion_t tf_conversions[TF_CONVERSIONS] = {")
    for name, rnd, x in conversions:
        result, flags, hlr = convert(name, rnd, x)
        out.append("    {%s, %s, %d," % (CONVERSIONS[name][0],
                                          DIRECTIONS[rnd], hlr))
        out.append("     %s," % words(x))
        out.append("     %s," % words(result))
        out.append("     %s}," % (" | ".join(flags) or "0"))
    out.append("};")
    out.append("#endif")
    with open(OUT, "w", encoding="ascii") as target:
        target.write("\n".join(out) + "\n")


if __name__ == "__main__":
    if {"-h", "--help"}.intersection(sys.argv):
        print(HELP, end="")
        sys.exit(0)
    if sys.argv[1:] != ["--write"]:
        print(HELP, end="", file=sys.stderr)
        sys.exit(2)
    main()
