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
# Writes tests/libm/P1/src/refs.c, the reference values of the libm test: many
# arguments for each function, and the exact results, which the package mpmath
# computes with 200 bits. The types of the tables are in refs.h. In this order:
#
#   ref_<name>, ref_<name>f    REF_COUNT arguments of each function in FUNCTIONS
#                              below, in double and in float
#   ref_lgamma_neg             negative arguments of lgamma()
#   ref_bessel                 arguments of the Bessel functions
#   ref_exp2 ... ref_tgammaf   those of LATE_FUNCTIONS
#   ref_tgamma_neg             negative arguments of tgamma()
#   ref_constants              pi, pi/2, pi/4 and 3*pi/4
#
# For a double function, the exact result is given as the sum of two doubles:
# the nearest double (high), and the double nearest to the rest (low). For a
# float function, one double is exact enough. All values are written as their
# bits, so that no conversion of the C compiler takes part.
#
# The arguments are random numbers. They are drawn in the same order at each
# run, and always from the same start (SEED), so the script always writes the
# same file. If you add or remove one call that draws a number, all arguments
# after it change. That is why new functions come at the end.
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
# Modified by Kirill Brazhnikov, 2026-12-25: refs.c is written only with
# --write; -h and --help show how to run it, also without mpmath, and so does
# any other call.
#
# Modified by Kirill Brazhnikov, 2026-12-26: written anew in simple steps with
# comments, for readers who know C better than Python.

import fractions
import os
import random
import struct
import sys

# The directory misc/scripts: the line "from common import ..." below looks
# there for the other script, as #include does with the option -I of a C
# compiler.
HERE = os.path.dirname(os.path.abspath(__file__))
sys.path[0] = os.path.join(HERE, '..', '..', 'misc', 'scripts')
# If make has started this script, Python keeps the compiled scripts in
# build/pycache. If somebody starts it by hand, Python doesn't keep them.
sys.dont_write_bytecode = sys.pycache_prefix is None

from common import command_line

HELP = '''\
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
'''

# This comes before mpmath is loaded, which only the build image has.
if __name__ == '__main__':
    command_line.show_help_if_asked(HELP)
    if sys.argv[1:] != ['--write']:
        sys.stderr.write(HELP)
        sys.exit(2)

try:
    import mpmath
except ImportError as error:
    sys.exit('gen_refs.py: %s (see --help)' % error)

OUTPUT = os.path.join(HERE, 'P1', 'src', 'refs.c')

SEED = 20261216             # the start of the random numbers
PRECISION = 200             # the bits with which mpmath computes
REF_COUNT = 40              # how many arguments each table has (refs.h)

# The two formats: double and float.
DOUBLE = 'd'
FLOAT = 'f'


# ----------------------------------------------------------------------------
# The limits of the arguments
# ----------------------------------------------------------------------------

# Each table has a value for each format.

# The arguments go up to 10 to the power of this.
MAX_POWER = {DOUBLE: 300, FLOAT: 37}

# Up to these limits, or from them on, the result is finite and a normal number.
# There is a margin.
HYPERBOLIC_MAX = {DOUBLE: 709.0, FLOAT: 88.0}       # sinh(), cosh()
EXP_MIN = {DOUBLE: -700.0, FLOAT: -87.0}            # exp(), expm1()
EXP_MAX = {DOUBLE: 709.0, FLOAT: 88.0}
EXP2_MIN = {DOUBLE: -1020.0, FLOAT: -125.0}
EXP2_MAX = {DOUBLE: 1023.0, FLOAT: 127.0}
ERFC_MAX = {DOUBLE: 26.0, FLOAT: 9.0}
TGAMMA_MAX = {DOUBLE: 171.5, FLOAT: 35.0}
# The largest number before the point of a negative argument of tgamma().
TGAMMA_NEGATIVE = {DOUBLE: 168, FLOAT: 33}
# The largest exponent of pow() for a negative base, up to 10.
POW_INTEGER = {DOUBLE: 300, FLOAT: 30}
# The arguments of lgamma() go up to 10 to the power of this.
LGAMMA_POWER = {DOUBLE: 300, FLOAT: 36}

# A zero of lgamma() between -3 and -2. Near it, the result loses the most
# digits.
LGAMMA_ZERO = -2.4570247382208006

# The least normal and the largest finite number, as exact fractions. A result
# outside isn't used.
TWO = fractions.Fraction(2)
LEAST_RESULT = {DOUBLE: TWO ** -1022, FLOAT: TWO ** -126}
LARGEST_RESULT = {DOUBLE: TWO ** 1024 - TWO ** 971,
                  FLOAT: TWO ** 128 - TWO ** 104}


# ----------------------------------------------------------------------------
# The random numbers
# ----------------------------------------------------------------------------

# Draws the random numbers. It has the functions of the class Random of Python:
#
#   random()            a number from 0 up to 1
#   uniform(low, high)  a number between low and high
#   randint(low, high)  an integer from low to high
#
# and the following ones, which use them.
class Numbers(random.Random):
    # Returns a number between 10 ** low and 10 ** high, so that each power of
    # 10 is as likely as the others.
    def power(self, low, high):
        return 10 ** self.uniform(low, high)

    # Returns a number with a random sign.
    def signed(self, number):
        if self.random() < 0.5:
            return number
        return -number

    # The two together.
    def signed_power(self, low, high):
        return self.signed(self.power(low, high))


# Draws an argument of a function that has one. Each function has several
# ranges, for example the numbers around 0 and the very large ones. A random
# number, share, decides from which of them the argument comes.
#
#   numbers    the random numbers (class Numbers)
#   name       the name of the function
#   form       the format: DOUBLE or FLOAT
def draw(numbers, name, form):
    power = MAX_POWER[form]
    share = numbers.random()

    if name in ('sin', 'cos', 'tan'):
        # A few periods, small numbers, larger ones, and very large ones: the
        # function has to find their place in the period.
        if share < 0.4:
            return numbers.uniform(-10.0, 10.0)
        if share < 0.6:
            return numbers.signed_power(-8, 0)
        if share < 0.8:
            return numbers.signed_power(1, 6)
        return numbers.signed_power(6, power)
    if name in ('asin', 'acos'):
        # All of the domain, small numbers, and numbers near its ends.
        if share < 0.6:
            return numbers.uniform(-1.0, 1.0)
        if share < 0.8:
            return numbers.signed_power(-10, 0)
        return numbers.signed(1.0 - numbers.power(-7, -1))
    if name in ('atan', 'asinh'):
        if share < 0.4:
            return numbers.uniform(-3.0, 3.0)
        return numbers.signed_power(-10, power)
    if name in ('sinh', 'cosh'):
        # Around 0, small numbers, and large ones, up to the last finite result.
        if share < 0.5:
            return numbers.uniform(-20.0, 20.0)
        if share < 0.7:
            return numbers.signed_power(-10, 0)
        return numbers.signed(numbers.uniform(20.0, HYPERBOLIC_MAX[form]))
    if name == 'tanh':
        # The result is nearly 1 for the numbers of the last range.
        if share < 0.6:
            return numbers.uniform(-5.0, 5.0)
        if share < 0.8:
            return numbers.signed_power(-10, 0)
        return numbers.signed(numbers.uniform(5.0, 30.0))
    if name == 'acosh':
        # Near 1, where its domain begins, and above.
        if share < 0.4:
            return 1.0 + numbers.power(-7, 0)
        return numbers.power(0, power)
    if name == 'atanh':
        if share < 0.6:
            return numbers.uniform(-1.0, 1.0)
        if share < 0.8:
            return numbers.signed_power(-10, 0)
        return numbers.signed(1.0 - numbers.power(-7, -1))
    if name in ('exp', 'expm1'):
        if share < 0.4:
            return numbers.uniform(-5.0, 5.0)
        if share < 0.6:
            return numbers.signed_power(-10, 0)
        return numbers.uniform(EXP_MIN[form], EXP_MAX[form])
    if name in ('log', 'log10', 'log2'):
        # Around 1, very near 1, where the result is small, and all others.
        if share < 0.4:
            return numbers.uniform(0.25, 4.0)
        if share < 0.5:
            return 1.0 + numbers.signed_power(-7, -1)
        return numbers.power(-power, power)
    if name == 'log1p':
        if share < 0.4:
            return numbers.uniform(-0.9, 3.0)
        if share < 0.7:
            return numbers.signed_power(-10, -1)
        return numbers.power(0, power)
    if name == 'cbrt':
        if share < 0.4:
            return numbers.uniform(-30.0, 30.0)
        return numbers.signed_power(-power, power)
    if name == 'sqrt':
        if share < 0.4:
            return numbers.uniform(0.0, 10.0)
        return numbers.power(-power, power)
    if name == 'erf':
        if share < 0.5:
            return numbers.uniform(-3.0, 3.0)
        if share < 0.7:
            return numbers.signed_power(-10, 0)
        return numbers.signed(numbers.uniform(3.0, 6.0))
    if name == 'erfc':
        # The result is nearly 2 in the third range, and tiny in the last one.
        if share < 0.4:
            return numbers.uniform(-3.0, 3.0)
        if share < 0.6:
            return numbers.signed_power(-10, 0)
        if share < 0.8:
            return -numbers.uniform(3.0, 6.0)
        return numbers.uniform(3.0, ERFC_MAX[form])
    if name == 'lgamma':
        # In the middle, near its zeros 1 and 2, small, large and negative. The
        # negative arguments of the double function have a table of their own.
        if share < 0.25:
            return numbers.uniform(0.05, 10.0)
        if share < 0.4:
            return 1.0 + numbers.signed_power(-7, -1)
        if share < 0.5:
            return 2.0 + numbers.signed_power(-7, -1)
        if share < 0.6:
            return numbers.power(-10, 0)
        if share < 0.8 or form == DOUBLE:
            return numbers.power(1, LGAMMA_POWER[form])
        return -numbers.uniform(0.01, 10.0)
    if name == 'lgamma_neg':
        # All, near an integer, where the result is large, near a zero, and
        # large ones.
        if share < 0.4:
            return -numbers.uniform(0.0, 10.0)
        if share < 0.6:
            integer = numbers.randint(1, 20)
            return -(integer + numbers.signed_power(-12, -1))
        if share < 0.8:
            return LGAMMA_ZERO + numbers.signed_power(-12, -3)
        return -numbers.uniform(10.0, 150.0)
    if name == 'exp2':
        if share < 0.4:
            return numbers.uniform(-10.0, 10.0)
        if share < 0.6:
            return numbers.signed_power(-10, 0)
        return numbers.uniform(EXP2_MIN[form], EXP2_MAX[form])
    if name == 'tgamma':
        # As for lgamma(). An integer that isn't positive has no result, so the
        # negative arguments stay away from it.
        if share < 0.3:
            return numbers.uniform(0.01, 10.0)
        if share < 0.45:
            return numbers.power(-10, 0)
        if share < 0.8 or form == DOUBLE:
            return numbers.uniform(10.0, TGAMMA_MAX[form])
        integer = numbers.randint(0, TGAMMA_NEGATIVE[form])
        return -(integer + numbers.uniform(0.01, 0.99))
    if name == 'tgamma_neg':
        # All, near an integer, small, and large ones, whose result is tiny.
        if share < 0.5:
            integer = numbers.randint(0, TGAMMA_NEGATIVE[form])
            return -(integer + numbers.uniform(0.001, 0.999))
        if share < 0.7:
            integer = numbers.randint(1, 20)
            return -(integer + numbers.signed_power(-12, -1))
        if share < 0.85:
            return -numbers.power(-10, 0)
        return -numbers.uniform(160.0, 170.5)
    sys.exit('gen_refs.py: no arguments for %s()' % name)


# Draws the two arguments of atan2(), hypot() or pow(), and returns the first
# and the second one. share is drawn for all three, although only pow() uses it:
# without it, all later numbers would change.
def draw_two(numbers, name, form):
    power = MAX_POWER[form]
    share = numbers.random()

    if name == 'atan2':
        first = numbers.signed_power(-5, 5)
        second = numbers.signed_power(-5, 5)
    elif name == 'hypot':
        # Up to half of the exponents: the result has to be finite. The two are
        # of different sizes, but not so much that one doesn't matter.
        first = numbers.signed_power(-power / 2, power / 2)
        second = numbers.signed(abs(first) * numbers.power(-8, 8))
    # The others are for pow(): the base and the exponent.
    elif share < 0.4:
        first = numbers.uniform(0.0, 10.0)
        second = numbers.uniform(-30.0, 30.0)
    elif share < 0.6:
        # A base near 1 and a large exponent.
        first = 1.0 + numbers.signed_power(-6, -2)
        second = numbers.signed_power(0, 4)
    elif share < 0.8:
        # A negative base: the exponent has to be an integer.
        first = -numbers.uniform(0.1, 10.0)
        second = float(numbers.randint(-POW_INTEGER[form], POW_INTEGER[form]))
    else:
        first = numbers.power(-power / 4, power / 4)
        second = numbers.uniform(-2.0, 2.0)
    return first, second


# ----------------------------------------------------------------------------
# The conversions
# ----------------------------------------------------------------------------

# Returns the exact value of a number of mpmath, as a fraction.
def exact_value(number):
    # mpmath keeps it as sign, mantissa and exponent.
    sign, mantissa, exponent, bits = number._mpf_
    value = fractions.Fraction(int(mantissa)) * TWO ** int(exponent)
    if sign != 0:
        return -value
    return value


# Returns the bits of a double, or those of a float, as an integer. pack() and
# unpack() do what a union does in C.
def double_bits(x):
    return struct.unpack('<Q', struct.pack('<d', x))[0]


def float_bits(x):
    return struct.unpack('<I', struct.pack('<f', x))[0]


# Returns the float nearest to a double.
def to_float(x):
    return struct.unpack('<f', struct.pack('<f', x))[0]


# Returns the float nearest to a positive fraction. (To go through a double
# would round twice, and the second time from another number.)
def fraction_to_float(value):
    # Find the exponent: 2 ** exponent <= value < 2 ** (exponent + 1).
    exponent = 0
    while value >= TWO ** (exponent + 1):
        exponent += 1
    while value < TWO ** exponent:
        exponent -= 1
    # A float has 24 bits: 23 behind the first one.
    scale = TWO ** (23 - exponent)
    scaled = value * scale
    significand = int(scaled)
    rest = scaled - significand
    half = fractions.Fraction(1, 2)
    # To the nearest one; from the middle, to the one whose last bit is 0.
    if rest > half or (rest == half and significand % 2 == 1):
        significand += 1
    return float(significand / scale)


# An exact result as the sum of two doubles.
class Exact:
    def __init__(self, value):
        self.high = float(value)
        self.low = float(value - fractions.Fraction(self.high))


# ----------------------------------------------------------------------------
# The functions
# ----------------------------------------------------------------------------

# mpmath has these in another form.
def log2(x):
    return mpmath.log(x, 2)


def exp2(x):
    return mpmath.power(2, x)


def cbrt(x):
    return mpmath.sign(x) * mpmath.cbrt(abs(x))


# The logarithm of the magnitude of the gamma function: the real part of the
# complex logarithm.
def lgamma(x):
    return mpmath.re(mpmath.loggamma(x))


# The functions of mpmath with the exact results. A table can have functions, as
# an array of pointers to functions in C.
WITH_ONE_ARGUMENT = {
    'sin': mpmath.sin,
    'cos': mpmath.cos,
    'tan': mpmath.tan,
    'asin': mpmath.asin,
    'acos': mpmath.acos,
    'atan': mpmath.atan,
    'sinh': mpmath.sinh,
    'cosh': mpmath.cosh,
    'tanh': mpmath.tanh,
    'asinh': mpmath.asinh,
    'acosh': mpmath.acosh,
    'atanh': mpmath.atanh,
    'exp': mpmath.exp,
    'expm1': mpmath.expm1,
    'log': mpmath.log,
    'log10': mpmath.log10,
    'log1p': mpmath.log1p,
    'log2': log2,
    'sqrt': mpmath.sqrt,
    'cbrt': cbrt,
    'erf': mpmath.erf,
    'erfc': mpmath.erfc,
    'lgamma': lgamma,
    'exp2': exp2,
    'tgamma': mpmath.gamma,
    'tgamma_neg': mpmath.gamma,
}
WITH_TWO_ARGUMENTS = {
    'atan2': mpmath.atan2,
    'hypot': mpmath.hypot,
    'pow': mpmath.power,
}

# The functions in the order of their tables in refs.c. The Bessel functions
# come between the two lists.
FUNCTIONS = ['sin', 'cos', 'tan', 'asin', 'acos', 'atan', 'atan2', 'sinh',
             'cosh', 'tanh', 'asinh', 'acosh', 'atanh', 'exp', 'expm1', 'log',
             'log10', 'log1p', 'log2', 'cbrt', 'hypot', 'pow', 'sqrt', 'erf',
             'erfc', 'lgamma']
LATE_FUNCTIONS = ['exp2', 'tgamma']


# Returns whether a function has a result for an argument.
def is_in_domain(name, x):
    if name in ('asin', 'acos', 'atanh'):
        return abs(x) < 1.0
    if name == 'acosh':
        return x >= 1.0
    return True


# The arguments of a function and its exact result.
class Reference:
    def __init__(self, first, second, result):
        self.first = first          # the first argument
        self.second = second        # the second one; 0 if there is only one
        self.result = result        # class Exact


# Draws the arguments of a function and computes the exact results.
#
#   returns    REF_COUNT references (class Reference)
def references_of(numbers, name, form):
    references = []
    while len(references) < REF_COUNT:
        if name in WITH_TWO_ARGUMENTS:
            first, second = draw_two(numbers, name, form)
        else:
            first = draw(numbers, name, form)
            second = 0.0
        if form == FLOAT:
            first = to_float(first)
            second = to_float(second)
        # An argument that can't be used is replaced by the next one.
        if not is_in_domain(name, first):
            continue
        if name in WITH_TWO_ARGUMENTS:
            function = WITH_TWO_ARGUMENTS[name]
            result = function(mpmath.mpf(first), mpmath.mpf(second))
        else:
            function = WITH_ONE_ARGUMENT[name]
            result = function(mpmath.mpf(first))
        value = exact_value(result)
        if (abs(value) < LEAST_RESULT[form]
                or abs(value) > LARGEST_RESULT[form]):
            continue
        references.append(Reference(first, second, Exact(value)))
    return references


# Returns the table of a function for refs.c.
def function_table(numbers, name, form):
    references = references_of(numbers, name, form)
    if form == DOUBLE:
        text = 'const ref_double_t ref_%s[REF_COUNT] = {\n' % name
        for reference in references:
            text += '    { 0x%016xU, 0x%016xU,\n' % (
                double_bits(reference.first), double_bits(reference.second))
            text += '      0x%016xU, 0x%016xU },\n' % (
                double_bits(reference.result.high),
                double_bits(reference.result.low))
    else:
        text = 'const ref_float_t ref_%sf[REF_COUNT] = {\n' % name
        for reference in references:
            text += '    { 0x%08xU, 0x%08xU, 0x%016xU },\n' % (
                float_bits(reference.first), float_bits(reference.second),
                double_bits(reference.result.high))
    return text + '};\n\n'


# Returns the table of the negative arguments of lgamma(). Its HLR gives the
# bound of the error for them as a multiple of a scale: the largest one of 1,
# the magnitude of the result, and that of lgamma() of the opposite argument.
def negative_lgamma_table(numbers):
    text = 'const ref_double_t ref_lgamma_neg[REF_COUNT] = {\n'
    count = 0
    while count < REF_COUNT:
        x = draw(numbers, 'lgamma_neg', DOUBLE)
        if x == int(x):
            # lgamma() is infinite for an integer.
            continue
        result = lgamma(mpmath.mpf(x))
        opposite = lgamma(mpmath.mpf(-x))
        scale = max(mpmath.mpf(1), abs(result), abs(opposite))
        exact = Exact(exact_value(result))
        text += '    { 0x%016xU, 0x%016xU,\n' % (
            double_bits(x), double_bits(float(exact_value(scale))))
        text += '      0x%016xU, 0x%016xU },\n' % (double_bits(exact.high),
                                                   double_bits(exact.low))
        count += 1
    return text + '};\n\n'


# ----------------------------------------------------------------------------
# The Bessel functions
# ----------------------------------------------------------------------------

# In the order of BESSEL_FN in main.c: the names begin with the kind, j or y,
# and end with the order, 0 or 1. jn() and yn() have the order as an argument.
BESSEL_FUNCTIONS = ['j0', 'j1', 'jn', 'y0', 'y1', 'yn']

# The orders for which jn() and yn() are checked.
BESSEL_ORDERS = [-1, 0, 1, 2, -3, 5, 10, -7, 50, 1000]

# How many arguments there are for each function, and for each order of jn() and
# yn().
BESSEL_COUNT = {'j0': 40, 'j1': 40, 'jn': 8, 'y0': 40, 'y1': 40, 'yn': 8}

# The HLRs give the bounds of the errors in ulp. For the orders -1, 0 and 1:
# below BESSEL_LIMIT, the bound of BESSEL_NEAR_0 holds, relative to the result
# (HLR 01); from there on, BESSEL_BOUND, relative to the larger one of the
# result and the amplitude (HLR 02). For the other orders, the limit is the
# order, and it is added to BESSEL_BOUND (HLRs 03 and 04).
BESSEL_LIMIT = 0.5
BESSEL_NEAR_0 = {'j0': 1, 'j1': 1, 'jn': 1, 'y0': 4, 'y1': 3, 'yn': 4}
BESSEL_BOUND = 5

# yn() gets very large near 0. The largest result that is used for the orders
# other than -1, 0 and 1.
YN_LARGEST = LARGEST_RESULT[DOUBLE] / 2

# The precision for a Bessel function: a large argument is reduced modulo pi,
# which needs as many more bits as its exponent has. So this many bits are added
# for each bit of the exponent, twice as many as necessary. A second computation
# has 128 bits more. The two have to agree in all bits of PRECISION but 8.
BESSEL_BITS = 2
BESSEL_MORE_BITS = 128
BESSEL_MARGIN = 8


# An argument of a Bessel function and what the test has to know about it.
class BesselReference:
    def __init__(self, function, order, x, hlr, bound, scale, result):
        self.function = function    # its number in BESSEL_FUNCTIONS
        self.order = order
        self.x = x
        self.hlr = hlr              # the number of the HLR
        self.bound = bound          # its bound, in ulp of the scale
        self.scale = scale
        self.result = result        # the exact result (class Exact)


# Computes the exact value of a Bessel function.
#
#   name       its name
#   order      its order
#   x          the argument
#   returns    the value, as a number of mpmath
def bessel(name, order, x):
    x = mpmath.mpf(x)
    if name[0] == 'j':
        function = mpmath.besselj
    else:
        function = mpmath.bessely
    exponent = int(mpmath.log(abs(x) + 1, 2))
    precision = PRECISION + BESSEL_BITS * max(0, exponent)
    while True:
        # In a block "with mpmath.workprec(n)", mpmath computes with n bits.
        with mpmath.workprec(precision):
            first = function(order, x)
        with mpmath.workprec(precision + BESSEL_MORE_BITS):
            second = function(order, x)
        largest_error = abs(second) * mpmath.mpf(2) ** (BESSEL_MARGIN
                                                        - PRECISION)
        if abs(first - second) <= largest_error:
            return second
        precision *= 2


# A Bessel function with its order. bessel_zero() needs a function that only has
# the argument x: that is value() of this structure.
class BesselFunction:
    def __init__(self, name, order):
        self.name = name
        self.order = order

    def value(self, x):
        return bessel(self.name, self.order, x)


# Finds a zero of a Bessel function.
#
#   start      where Newton's method starts
#   returns    the zero that it finds, as a double
def bessel_zero(name, order, start):
    function = BesselFunction(name, order)
    return float(mpmath.findroot(function.value, start, verify=False))


# Returns the limit between the arguments near 0 and the others.
def bessel_limit(order):
    if abs(order) <= 1:
        return BESSEL_LIMIT
    return float(abs(order))


# Draws an argument of a Bessel function.
#
#   index      its number: an even one is for the arguments near 0, an odd one
#              for the others
#   returns    the argument, a double
def draw_bessel(numbers, name, order, index):
    limit = bessel_limit(order)
    # This is the logarithm to the base 2, although power() below takes an
    # exponent of 10. So these arguments aren't always on the right side of the
    # limit. This is no harm, because bessel_reference() looks at the argument
    # itself, and another formula would change all references.
    limit_power = mpmath.log(limit, 2)

    if index % 2 == 0:
        if numbers.random() < 0.5:
            x = numbers.uniform(0.0, limit)
        else:
            x = numbers.power(-60, limit_power)
    else:
        if numbers.random() < 0.4:
            x = limit + numbers.uniform(0.0, 40.0 + 3.0 * limit)
        elif numbers.random() < 0.5:
            # Next to a zero, where the relative error gets large.
            start = mpmath.mpf(limit + numbers.uniform(1.0, 30.0))
            zero = bessel_zero(name, order, start)
            x = max(zero, limit) * (1.0 + numbers.uniform(-1e-15, 1e-15))
        else:
            x = numbers.power(limit_power, 60)

    # Only the functions j have a result for a negative argument.
    if name[0] == 'j' and numbers.random() < 0.5:
        x = -x
    return float(x)


# Computes what the test has to know about an argument of a Bessel function.
#
#   returns    the reference (class BesselReference), or None if the argument
#              can't be used
def bessel_reference(name, order, x):
    if x == 0.0 or (name[0] == 'y' and x < 0.0):
        return None
    result = bessel(name, order, x)
    value = exact_value(result)
    largest = LARGEST_RESULT[DOUBLE]
    if name == 'yn' and abs(order) > 1:
        largest = YN_LARGEST
    if abs(value) > largest:
        return None

    is_near_0 = abs(x) < bessel_limit(order)
    if abs(order) <= 1:
        if is_near_0:
            hlr = 1
            bound = BESSEL_NEAR_0[name]
        else:
            hlr = 2
            bound = BESSEL_BOUND
    else:
        bound = abs(order) + BESSEL_BOUND
        if is_near_0:
            hlr = 3
        else:
            hlr = 4

    scale = abs(result)
    if not is_near_0:
        # The function goes up and down between plus and minus this amplitude.
        amplitude = mpmath.sqrt(2 / (mpmath.pi * abs(mpmath.mpf(x))))
        scale = max(scale, amplitude)
    return BesselReference(BESSEL_FUNCTIONS.index(name), order, x, hlr, bound,
                           float(exact_value(scale)), Exact(value))


# Returns the number of the HLR of a reference. sort() below puts the references
# in the order of what this function returns.
def hlr_of(reference):
    return reference.hlr


# Draws the arguments of a Bessel function and computes what belongs to them.
#
#   returns    the references (class BesselReference), in the order of the HLRs
def bessel_references(numbers, name):
    if name[1] == 'n':
        orders = BESSEL_ORDERS
    else:
        orders = [int(name[1])]
    references = []
    for order in orders:
        count = 0
        while count < BESSEL_COUNT[name]:
            x = draw_bessel(numbers, name, order, count)
            reference = bessel_reference(name, order, x)
            if reference is not None:
                references.append(reference)
                count += 1
    # References with the same HLR stay in their order.
    references.sort(key=hlr_of)
    return references


# Returns the table of the Bessel functions for refs.c.
def bessel_table(numbers):
    text = 'const ref_bessel_t ref_bessel[REF_BESSEL_COUNT] = {\n'
    for name in BESSEL_FUNCTIONS:
        for reference in bessel_references(numbers, name):
            text += '    { %d, %d, %d, %d, 0x%016xU, 0x%016xU,\n' % (
                reference.function, reference.order, reference.hlr,
                reference.bound, double_bits(reference.x),
                double_bits(reference.scale))
            text += '      0x%016xU, 0x%016xU },\n' % (
                double_bits(reference.result.high),
                double_bits(reference.result.low))
    return text + '};\n\n'


# ----------------------------------------------------------------------------
# The file
# ----------------------------------------------------------------------------

# The start of refs.c.
START = '''\
/*
 * Generated by tests/libm/gen_refs.py (mpmath %s, seed %d): do not
 * edit, run the script again. The reference values of the libm test (see
 * refs.h).
 */

#include "refs.h"

'''


# Returns the table of the constants for refs.c: each one rounded to a double
# and to a float.
def constant_table():
    constants = [
        ('PI', mpmath.pi),
        ('PI_2', mpmath.pi / 2),
        ('PI_4', mpmath.pi / 4),
        ('PI3_4', 3 * mpmath.pi / 4),
    ]
    text = 'const ref_constant_t ref_constants[REF_CONSTANTS] = {\n'
    for name, number in constants:
        value = exact_value(number)
        text += '    { 0x%016xU, 0x%08xU }, /* %s */\n' % (
            double_bits(float(value)), float_bits(fraction_to_float(value)),
            name)
    return text + '};\n'


# Writes refs.c. The tables are made in the order in which they are written:
# another order would change the random numbers.
def main():
    mpmath.mp.prec = PRECISION
    numbers = Numbers(SEED)

    text = START % (mpmath.__version__, SEED)
    for name in FUNCTIONS:
        text += function_table(numbers, name, DOUBLE)
        text += function_table(numbers, name, FLOAT)
    text += negative_lgamma_table(numbers)
    text += bessel_table(numbers)
    for name in LATE_FUNCTIONS:
        text += function_table(numbers, name, DOUBLE)
        text += function_table(numbers, name, FLOAT)
    text += function_table(numbers, 'tgamma_neg', DOUBLE)
    text += constant_table()
    with open(OUTPUT, 'w', encoding='ascii') as file:
        file.write(text)


if __name__ == '__main__':
    main()
