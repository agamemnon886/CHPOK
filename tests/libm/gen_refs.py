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
# Modified by Kirill Brazhnikov, 2026-12-17: references of exp(), expm1(),
# log(), log10(), log1p() and log2(), and of cbrt(), hypot(), pow() and
# sqrt().
# Modified by Kirill Brazhnikov, 2026-12-18: references of erf(), erfc()
# and lgamma(), and of lgamma() at negative arguments (ref_lgamma_neg),
# and of the Bessel functions j0(), j1(), jn(), y0(), y1() and yn()
# (ref_bessel), with the bounds of their HLRs.
# Modified by Kirill Brazhnikov, 2026-12-19: references of exp2() and
# tgamma(), and of tgamma() at negative arguments (ref_tgamma_neg), drawn
# after the others, so that their arguments stay the same.
#
# Writes tests/libm/P1/src/refs.c, the reference values of the libm test:
# for each function of REFS, in double and in float, REF_COUNT arguments
# drawn with a fixed seed from the ranges of the function, and the exact
# result that mpmath computes with 200 bits: rounded to a double plus the
# rest rounded to a double for a double function, rounded to a double for
# a float one. Also REF_COUNT negative arguments of lgamma() with its
# exact result and the largest of 1, the magnitude of that result and the
# magnitude of lgamma() of the opposite argument, rounded to a double (the
# bound of its HLR for a negative argument), and the constants pi, pi/2,
# pi/4 and 3*pi/4 rounded to a double and to a float. Then
# REF_BESSEL_COUNT arguments of the Bessel functions, grouped by function
# and HLR: the order, the argument, the HLR whose bound applies, the bound
# in ulp, the quantity whose ulp is the unit of the bound (the magnitude
# of the exact value, or the larger of it and sqrt(2/(pi*|x|)), the
# amplitude of the oscillation) and the exact result. Then the functions
# of LATE, as those of REFS, and REF_COUNT negative arguments of tgamma()
# with its exact result (ref_tgamma_neg). Each value is
# written as its bits, so that no conversion of the C compiler takes part.
# Run it in the build image, which has mpmath (misc/docker/Dockerfile),
# when the references change:
#
#     docker run --rm -v "$PWD:$PWD" -w "$PWD" chpok-build \
#         python3 tests/libm/gen_refs.py --write
#
# and commit the new refs.c with the test.
#
# Modified by Kirill Brazhnikov, 2026-12-25: refs.c is written only with
# --write; -h and --help show how to run it, also without mpmath, and so does
# any other call.

import fractions
import os
import random
import struct
import sys

HELP = """\
Usage: python3 tests/libm/gen_refs.py --write
       python3 tests/libm/gen_refs.py -h | --help

Writes tests/libm/P1/src/refs.c, the reference values of the libm test, which
mpmath computes. The arguments are drawn with a fixed seed: the same script
gives the same file.

Options:
  --write      write refs.c
  -h, --help   show this help

How to run it when the references change, from the top-level directory, in the
build image (chpok-build), which has mpmath:

    docker run --rm --user $(id -u):$(id -g) -v "$PWD:$PWD" -w "$PWD" \\
        chpok-build python3 tests/libm/gen_refs.py --write

Commit the new refs.c with the test.
"""

# Before the packages are imported, which only the build image has.
if __name__ == "__main__" and (
        sys.argv[1:] != ["--write"] or {"-h", "--help"}.intersection(sys.argv)):
    asked = bool({"-h", "--help"}.intersection(sys.argv))
    print(HELP, end="", file=sys.stdout if asked else sys.stderr)
    sys.exit(0 if asked else 2)

try:
    import mpmath
except ImportError as e:
    sys.exit("gen_refs.py: %s (see --help)" % e)

PREC = 200
REF_COUNT = 40
SEED = 20261216
OUT = os.path.join(os.path.dirname(os.path.abspath(__file__)),
                   "P1", "src", "refs.c")
# The largest magnitude of an argument, by format.
BIG = {"d": 1e300, "f": 1e38}
# The largest argument of sinh() and cosh() whose result is finite, less a
# margin.
HYP_MAX = {"d": 709.0, "f": 88.0}
# The range of the arguments of exp() and expm1() whose result is finite
# and normal, less a margin.
EXP_MIN = {"d": -700.0, "f": -87.0}
EXP_MAX = {"d": 709.0, "f": 88.0}
# The least normal and the largest finite magnitude of a result, by
# format: a reference outside is drawn again.
RANGE = {"d": (fractions.Fraction(2) ** -1022,
               fractions.Fraction(2) ** 1024 - fractions.Fraction(2) ** 971),
         "f": (fractions.Fraction(2) ** -126,
               fractions.Fraction(2) ** 128 - fractions.Fraction(2) ** 104)}
# The largest magnitude of an integer exponent of pow() with a negative
# base whose result is finite for the bases drawn.
POW_INT = {"d": 300, "f": 30}
# The largest argument of erfc() whose result is a normal number, by
# format (rounded down).
ERFC_MAX = {"d": 26.0, "f": 9.0}
# The largest argument of lgamma() drawn, whose result is finite, by
# format.
LGAMMA_MAX = {"d": 300, "f": 36}
# The zero of lgamma() between -3 and -2, near which a negative argument
# loses the most digits.
LGAMMA_ZERO = -2.4570247382208006
# The range of the arguments of exp2() drawn, whose result is finite and
# normal, by format.
EXP2_MIN = {"d": -1020.0, "f": -125.0}
EXP2_MAX = {"d": 1023.0, "f": 127.0}
# The largest argument of tgamma() drawn, whose result is finite, by
# format, and the largest magnitude of a negative one.
TGAMMA_MAX = {"d": 171.5, "f": 35.0}
TGAMMA_NEG_MAX = {"d": 168, "f": 33}


def frac(v):
    """The exact value of the mpmath number v, as a fraction."""
    sign, man, exp, _ = v._mpf_
    f = fractions.Fraction(int(man)) * fractions.Fraction(2) ** int(exp)
    return -f if sign else f


def dbits(x):
    return struct.unpack("<Q", struct.pack("<d", x))[0]


def fbits(x):
    return struct.unpack("<I", struct.pack("<f", x))[0]


def to_float(x):
    """x rounded to a float (of the format float)."""
    return struct.unpack("<f", struct.pack("<f", x))[0]


def signed(rng, x):
    return x if rng.random() < 0.5 else -x


def logu(rng, lo, hi):
    """A number between lo and hi, uniform in its exponent."""
    return 10 ** rng.uniform(lo, hi)


def draw(rng, name, t):
    """An argument (or a pair) of the function name in the format t."""
    e = 300 if t == "d" else 37
    k = rng.random()
    if name in ("sin", "cos", "tan"):
        if k < 0.4:
            return rng.uniform(-10.0, 10.0)
        if k < 0.6:
            return signed(rng, logu(rng, -8, 0))
        if k < 0.8:
            return signed(rng, logu(rng, 1, 6))
        return signed(rng, logu(rng, 6, e))
    if name in ("asin", "acos"):
        if k < 0.6:
            return rng.uniform(-1.0, 1.0)
        if k < 0.8:
            return signed(rng, logu(rng, -10, 0))
        return signed(rng, 1.0 - logu(rng, -7, -1))
    if name in ("atan", "asinh"):
        if k < 0.4:
            return rng.uniform(-3.0, 3.0)
        return signed(rng, logu(rng, -10, e))
    if name == "atan2":
        return (signed(rng, logu(rng, -5, 5)), signed(rng, logu(rng, -5, 5)))
    if name in ("sinh", "cosh"):
        if k < 0.5:
            return rng.uniform(-20.0, 20.0)
        if k < 0.7:
            return signed(rng, logu(rng, -10, 0))
        return signed(rng, rng.uniform(20.0, HYP_MAX[t]))
    if name == "tanh":
        if k < 0.6:
            return rng.uniform(-5.0, 5.0)
        if k < 0.8:
            return signed(rng, logu(rng, -10, 0))
        return signed(rng, rng.uniform(5.0, 30.0))
    if name == "acosh":
        if k < 0.4:
            return 1.0 + logu(rng, -7, 0)
        return logu(rng, 0, e)
    if name == "atanh":
        if k < 0.6:
            return rng.uniform(-1.0, 1.0)
        if k < 0.8:
            return signed(rng, logu(rng, -10, 0))
        return signed(rng, 1.0 - logu(rng, -7, -1))
    if name in ("exp", "expm1"):
        if k < 0.4:
            return rng.uniform(-5.0, 5.0)
        if k < 0.6:
            return signed(rng, logu(rng, -10, 0))
        return rng.uniform(EXP_MIN[t], EXP_MAX[t])
    if name in ("log", "log10", "log2"):
        if k < 0.4:
            return rng.uniform(0.25, 4.0)
        if k < 0.5:
            return 1.0 + signed(rng, logu(rng, -7, -1))
        return logu(rng, -e, e)
    if name == "log1p":
        if k < 0.4:
            return rng.uniform(-0.9, 3.0)
        if k < 0.7:
            return signed(rng, logu(rng, -10, -1))
        return logu(rng, 0, e)
    if name == "cbrt":
        if k < 0.4:
            return rng.uniform(-30.0, 30.0)
        return signed(rng, logu(rng, -e, e))
    if name == "sqrt":
        if k < 0.4:
            return rng.uniform(0.0, 10.0)
        return logu(rng, -e, e)
    if name == "hypot":
        a = signed(rng, logu(rng, -e / 2, e / 2))
        return (a, signed(rng, abs(a) * logu(rng, -8, 8)))
    if name == "pow":
        if k < 0.4:
            return (rng.uniform(0.0, 10.0), rng.uniform(-30.0, 30.0))
        if k < 0.6:
            return (1.0 + signed(rng, logu(rng, -6, -2)),
                    signed(rng, logu(rng, 0, 4)))
        if k < 0.8:
            return (-rng.uniform(0.1, 10.0),
                    float(rng.randint(-POW_INT[t], POW_INT[t])))
        return (logu(rng, -e / 4, e / 4), rng.uniform(-2.0, 2.0))
    if name == "erf":
        if k < 0.5:
            return rng.uniform(-3.0, 3.0)
        if k < 0.7:
            return signed(rng, logu(rng, -10, 0))
        return signed(rng, rng.uniform(3.0, 6.0))
    if name == "erfc":
        if k < 0.4:
            return rng.uniform(-3.0, 3.0)
        if k < 0.6:
            return signed(rng, logu(rng, -10, 0))
        if k < 0.8:
            return -rng.uniform(3.0, 6.0)
        return rng.uniform(3.0, ERFC_MAX[t])
    if name == "lgamma":
        if k < 0.25:
            return rng.uniform(0.05, 10.0)
        if k < 0.4:
            return 1.0 + signed(rng, logu(rng, -7, -1))
        if k < 0.5:
            return 2.0 + signed(rng, logu(rng, -7, -1))
        if k < 0.6:
            return logu(rng, -10, 0)
        if k < 0.8 or t == "d":
            return logu(rng, 1, LGAMMA_MAX[t])
        return -rng.uniform(0.01, 10.0)
    if name == "exp2":
        if k < 0.4:
            return rng.uniform(-10.0, 10.0)
        if k < 0.6:
            return signed(rng, logu(rng, -10, 0))
        return rng.uniform(EXP2_MIN[t], EXP2_MAX[t])
    if name == "tgamma":
        if k < 0.3:
            return rng.uniform(0.01, 10.0)
        if k < 0.45:
            return logu(rng, -10, 0)
        if k < 0.8 or t == "d":
            return rng.uniform(10.0, TGAMMA_MAX[t])
        return -(rng.randint(0, TGAMMA_NEG_MAX[t]) + rng.uniform(0.01, 0.99))
    if name == "tgamma_neg":
        if k < 0.5:
            return -(rng.randint(0, TGAMMA_NEG_MAX[t]) +
                     rng.uniform(0.001, 0.999))
        if k < 0.7:
            return -(rng.randint(1, 20) + signed(rng, logu(rng, -12, -1)))
        if k < 0.85:
            return -logu(rng, -10, 0)
        return -rng.uniform(160.0, 170.5)
    if name == "lgamma_neg":
        if k < 0.4:
            return -rng.uniform(0.0, 10.0)
        if k < 0.6:
            return -(rng.randint(1, 20) + signed(rng, logu(rng, -12, -1)))
        if k < 0.8:
            return LGAMMA_ZERO + signed(rng, logu(rng, -12, -3))
        return -rng.uniform(10.0, 150.0)
    raise KeyError(name)


def lgamma(v):
    """The natural logarithm of the magnitude of the gamma function."""
    return mpmath.re(mpmath.loggamma(v))


FUNCS = {"sin": mpmath.sin, "cos": mpmath.cos, "tan": mpmath.tan,
         "asin": mpmath.asin, "acos": mpmath.acos, "atan": mpmath.atan,
         "sinh": mpmath.sinh, "cosh": mpmath.cosh, "tanh": mpmath.tanh,
         "asinh": mpmath.asinh, "acosh": mpmath.acosh,
         "atanh": mpmath.atanh, "exp": mpmath.exp, "expm1": mpmath.expm1,
         "log": mpmath.log, "log10": mpmath.log10, "log1p": mpmath.log1p,
         "log2": lambda v: mpmath.log(v, 2), "sqrt": mpmath.sqrt,
         "cbrt": lambda v: mpmath.sign(v) * mpmath.cbrt(abs(v)),
         "erf": mpmath.erf, "erfc": mpmath.erfc, "lgamma": lgamma,
         "exp2": lambda v: mpmath.power(2, v), "tgamma": mpmath.gamma,
         "tgamma_neg": mpmath.gamma}
# The functions, in the order of their references in refs.c. A function
# is added at the end, so that the arguments of the others stay the same.
REFS = ["sin", "cos", "tan", "asin", "acos", "atan", "atan2", "sinh", "cosh",
        "tanh", "asinh", "acosh", "atanh", "exp", "expm1", "log", "log10",
        "log1p", "log2", "cbrt", "hypot", "pow", "sqrt", "erf", "erfc",
        "lgamma"]
# The functions drawn after the Bessel functions, in the same way.
LATE = ["exp2", "tgamma"]
# The functions of two arguments.
BINARY = {"atan2": mpmath.atan2, "hypot": mpmath.hypot,
          "pow": mpmath.power}


def exact(name, arg):
    if name in BINARY:
        return BINARY[name](mpmath.mpf(arg[0]), mpmath.mpf(arg[1]))
    return FUNCS[name](mpmath.mpf(arg))


def entries(rng, name, t):
    out = []
    while len(out) < REF_COUNT:
        arg = draw(rng, name, t)
        args = arg if isinstance(arg, tuple) else (arg, 0.0)
        if t == "f":
            args = tuple(to_float(a) for a in args)
        if name in ("asin", "acos", "atanh") and abs(args[0]) >= 1.0:
            continue
        if name == "acosh" and args[0] < 1.0:
            continue
        v = frac(exact(name, args if name in BINARY else args[0]))
        if v == 0 or abs(v) > RANGE[t][1] or abs(v) < RANGE[t][0]:
            continue
        hi = float(v)
        out.append((args, hi, float(v - fractions.Fraction(hi))))
    return out


def function_refs(rng, name, types):
    """The lines of refs.c of the references of the function name, in the
    formats types (d: ref_<name>, f: ref_<name>f)."""
    lines = []
    for t in types:
        fn = name + ("f" if t == "f" else "")
        rows = entries(rng, name, t)
        if t == "d":
            lines.append("const ref_double_t ref_%s[REF_COUNT] = {" % fn)
            for (y, x), hi, lo in rows:
                lines.append("    { 0x%016xU, 0x%016xU,"
                             % (dbits(y), dbits(x)))
                lines.append("      0x%016xU, 0x%016xU },"
                             % (dbits(hi), dbits(lo)))
        else:
            lines.append("const ref_float_t ref_%s[REF_COUNT] = {" % fn)
            for (y, x), hi, _ in rows:
                lines.append("    { 0x%08xU, 0x%08xU, 0x%016xU },"
                             % (fbits(y), fbits(x), dbits(hi)))
        lines.append("};")
        lines.append("")
    return lines


def main():
    mpmath.mp.prec = PREC
    rng = random.Random(SEED)
    lines = []
    for name in REFS:
        lines += function_refs(rng, name, ("d", "f"))
    lines.append("const ref_double_t ref_lgamma_neg[REF_COUNT] = {")
    for x, m, hi, lo in negative_lgamma(rng):
        lines.append("    { 0x%016xU, 0x%016xU," % (dbits(x), dbits(m)))
        lines.append("      0x%016xU, 0x%016xU }," % (dbits(hi), dbits(lo)))
    lines.append("};")
    lines.append("")
    consts = [("PI", mpmath.pi), ("PI_2", mpmath.pi / 2),
              ("PI_4", mpmath.pi / 4), ("PI3_4", 3 * mpmath.pi / 4)]
    bessel = bessel_refs(rng)
    lines.append("const ref_bessel_t ref_bessel[REF_BESSEL_COUNT] = {")
    for f, n, x, hlr, bound, scale, hi, lo in bessel:
        lines.append("    { %d, %d, %d, %d, 0x%016xU, 0x%016xU,"
                     % (f, n, hlr, bound, dbits(x), dbits(scale)))
        lines.append("      0x%016xU, 0x%016xU }," % (dbits(hi), dbits(lo)))
    lines.append("};")
    lines.append("")
    assert len(bessel) == sum(BESSEL_PER[b] * (len(BESSEL_ORDERS)
                                                if b[1] == "n" else 1)
                              for b in BESSEL)
    for name in LATE:
        lines += function_refs(rng, name, ("d", "f"))
    lines += function_refs(rng, "tgamma_neg", ("d",))
    lines.append("const ref_constant_t ref_constants[REF_CONSTANTS] = {")
    for name, v in consts:
        d = float(frac(v))
        f = fractions.Fraction(frac(v))
        # The float nearest to v: round the fraction to 24 bits.
        fl = to_float_exact(f)
        lines.append("    { 0x%016xU, 0x%08xU }, /* %s */"
                     % (dbits(d), fbits(fl), name))
    lines.append("};")
    with open(OUT, "w") as out:
        out.write(HEAD % (mpmath.__version__, SEED))
        out.write("\n".join(lines) + "\n")


# The Bessel functions in the order of BESSEL_FN in main.c, and the
# orders drawn for jn() and yn().
BESSEL = ["j0", "j1", "jn", "y0", "y1", "yn"]
BESSEL_ORDERS = [-1, 0, 1, 2, -3, 5, 10, -7, 50, 1000]
# The arguments of each Bessel function and of each order of jn() and yn().
BESSEL_PER = {"j0": 40, "j1": 40, "y0": 40, "y1": 40, "jn": 8, "yn": 8}
# The bound of the HLRs of j0(), j1(), y0(), y1() below 0.5 (HLR 01), and
# the bound from 0.5 up (HLR 02), in ulp.
BESSEL_SMALL = {"j0": 1, "j1": 1, "y0": 4, "y1": 3, "jn": 1, "yn": 4}
BESSEL_AMP = 5
# The magnitude of x below which the bound is relative to the value.
BESSEL_CUT = 0.5
# The largest magnitude of a result of yn() under HLR 03.
HALF_MAX = fractions.Fraction(RANGE["d"][1]) / 2


# The bits added to PREC for each bit of the exponent of the argument of a
# Bessel function (a large argument is reduced modulo pi, which takes as
# many more bits as its exponent, and the margin doubles them), and the
# extra bits of a second evaluation, which must agree with the first to
# PREC less BESSEL_SLACK bits.
BESSEL_PER_BIT = 2
BESSEL_EXTRA = 128
BESSEL_SLACK = 8


def bessel_exact(name, n, x):
    """The exact value of a Bessel function: evaluated at two precisions
    that grow with the magnitude of x, which are doubled until the two
    agree."""
    v = mpmath.mpf(x)
    fn = mpmath.besselj if name[0] == "j" else mpmath.bessely
    p = PREC + BESSEL_PER_BIT * max(0, int(mpmath.log(abs(v) + 1, 2)))
    while True:
        with mpmath.workprec(p):
            a = fn(n, v)
        with mpmath.workprec(p + BESSEL_EXTRA):
            b = fn(n, v)
        if abs(a - b) <= abs(b) * mpmath.mpf(2) ** (BESSEL_SLACK - PREC):
            return b
        p *= 2


def bessel_x(rng, name, n, k):
    """An argument of the Bessel function name of order n: below the cut
    (|n|, or 0.5 for an order of -1, 0 or 1) if k is even, above if not."""
    cut = BESSEL_CUT if abs(n) <= 1 else float(abs(n))
    if k % 2 == 0:
        if rng.random() < 0.5:
            x = rng.uniform(0.0, cut)
        else:
            x = logu(rng, -60, mpmath.log(cut, 2))
    elif rng.random() < 0.4:
        x = cut + rng.uniform(0.0, 40.0 + 3.0 * cut)
    elif rng.random() < 0.5:
        # Next to a zero of the function, where its relative error grows:
        # the zero that Newton's method finds from a point above the cut.
        z = float(mpmath.findroot(lambda t: bessel_exact(name, n, t),
                                  mpmath.mpf(cut + rng.uniform(1.0, 30.0)),
                                  verify=False))
        x = max(z, cut) * (1.0 + rng.uniform(-1e-15, 1e-15))
    else:
        x = logu(rng, mpmath.log(cut, 2), 60)
    if name[0] == "j" and rng.random() < 0.5:
        x = -x
    # A double: the exact value is that of the argument written in refs.c.
    return float(x)


def bessel_refs(rng):
    """The references of the Bessel functions: (function, n, x, hlr, bound,
    scale, hi, lo), grouped by function and HLR."""
    out = []
    for f, name in enumerate(BESSEL):
        orders = BESSEL_ORDERS if name[1] == "n" else [int(name[1])]
        rows = []
        for n in orders:
            k = 0
            while k < BESSEL_PER[name]:
                x = bessel_x(rng, name, n, k)
                if x == 0.0 or (name[0] == "y" and x < 0.0):
                    continue
                v = bessel_exact(name, n, x)
                fv = frac(v)
                if abs(fv) > (HALF_MAX if name == "yn" and abs(n) > 1
                              else RANGE["d"][1]):
                    continue
                small = abs(x) < (BESSEL_CUT if abs(n) <= 1 else abs(n))
                if abs(n) <= 1:
                    hlr = 1 if small else 2
                    bound = BESSEL_SMALL[name] if small else BESSEL_AMP
                else:
                    hlr = 3 if small else 4
                    bound = abs(n) + BESSEL_AMP
                amp = mpmath.sqrt(2 / (mpmath.pi * abs(mpmath.mpf(x))))
                scale = abs(v) if small else max(abs(v), amp)
                hi = float(fv)
                rows.append((f, n, x, hlr, bound, float(frac(scale)), hi,
                             float(fv - fractions.Fraction(hi))))
                k += 1
        out += sorted(rows, key=lambda r: r[3])
    return out


def negative_lgamma(rng):
    """REF_COUNT negative arguments of lgamma() (not integers), each with
    the largest of 1, the magnitude of the result and the magnitude of
    lgamma() of the opposite argument, and the exact result as hi plus
    lo."""
    out = []
    while len(out) < REF_COUNT:
        x = draw(rng, "lgamma_neg", "d")
        if x == int(x):
            continue
        v = lgamma(mpmath.mpf(x))
        m = max(mpmath.mpf(1), abs(v), abs(lgamma(mpmath.mpf(-x))))
        f = frac(v)
        hi = float(f)
        out.append((x, float(frac(m)), hi, float(f - fractions.Fraction(hi))))
    return out


def to_float_exact(f):
    """The float nearest to the positive fraction f, ties to even."""
    e = 0
    while f >= 2 ** (e + 1):
        e += 1
    while f < 2 ** e:
        e -= 1
    scale = fractions.Fraction(2) ** (23 - e)
    m = f * scale
    n = int(m)
    r = m - n
    if r > fractions.Fraction(1, 2) or (r == fractions.Fraction(1, 2) and
                                        n % 2 == 1):
        n += 1
    return float(fractions.Fraction(n) / scale)


HEAD = """/*
 * Generated by tests/libm/gen_refs.py (mpmath %s, seed %d): do not
 * edit, run the script again. The reference values of the libm test (see
 * refs.h).
 */

#include "refs.h"

"""

if __name__ == "__main__":
    main()
