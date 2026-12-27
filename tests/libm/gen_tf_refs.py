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
# Writes tests/libm/P1/src/tf_refs.c, the reference values for the checks of the
# arithmetic of long double on arm64 (tf_test.c). The steps:
#
#   1. read_operands() reads tests/libm/tf_operands.txt: which operations are
#      checked, and with which operands
#   2. compute(), relation() and convert() find out what each of them has to
#      give: the result, the floating-point exceptions, and the high level
#      requirement (HLR) of the function that the case is for
#   3. main() writes all this as C tables
#
# The code under test isn't used for it: Python computes the exact result as a
# fraction of two integers of any size, and rounded() below rounds it as
# IEC 60559 requires. Tininess is detected before rounding, and the NaNs are
# those of arm64.
#
# Such a number (binary128) has 128 bits: the sign, 15 bits of the exponent and
# 112 bits of the fraction. In this script, "the bits" of a number are the
# integer that they make.
#
# Modified by Kirill Brazhnikov, 2026-12-25: tf_refs.c is written only with
# --write; -h and --help show how to run it, and so does any other call.
#
# Modified by Kirill Brazhnikov, 2026-12-26: written anew in simple steps with
# comments, for readers who know C better than Python.
#
# Modified by Kirill Brazhnikov, 2026-12-27: the comments use the present names
# of the libraries.

import fractions
import os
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
'''

OPERANDS = os.path.join(HERE, 'tf_operands.txt')
OUTPUT = os.path.join(HERE, 'P1', 'src', 'tf_refs.c')
HEADER = os.path.join(HERE, 'P1', 'src', 'tf_refs.h')

HALF = fractions.Fraction(1, 2)


# ----------------------------------------------------------------------------
# The types
# ----------------------------------------------------------------------------

# A binary format of floating-point numbers.
class Format:
    def __init__(self, bits, fraction_bits, least):
        self.fraction_bits = fraction_bits
        # The exponent of the least number above 0, which is 2 ** least.
        self.least = least
        # The bit of the sign: the highest one.
        self.sign = 1 << (bits - 1)
        # The bits of infinity: the exponent has only ones, and the fraction is
        # 0. With another fraction, they are a NaN.
        self.infinity = self.sign - (1 << fraction_bits)
        # The highest bit of the fraction: it makes a NaN a quiet one.
        self.quiet = 1 << (fraction_bits - 1)


# long double on arm64, double and float.
BINARY128 = Format(128, 112, -16494)
BINARY64 = Format(64, 52, -1074)
BINARY32 = Format(32, 23, -149)

# The NaN that arm64 gives if an operation isn't defined, such as 0 / 0.
DEFAULT_NAN = BINARY128.infinity | BINARY128.quiet


# An integer type.
class Integer:
    def __init__(self, bits, is_signed):
        self.bits = bits
        self.is_signed = is_signed


# What an operation gives.
class Result:
    def __init__(self, bits, exceptions, case):
        self.bits = bits                    # the result
        # The exceptions that it raises: their names in <fenv.h>.
        self.exceptions = exceptions
        # Which case of the requirements it is: a name in HLRS below.
        self.case = case


# ----------------------------------------------------------------------------
# The names
# ----------------------------------------------------------------------------

# The operations with two operands, as tf_operands.txt and tf_refs.h name them.
OPERATIONS = {'add': 'TF_ADD', 'sub': 'TF_SUB', 'mul': 'TF_MUL',
              'div': 'TF_DIV'}

# The rounding directions, as tf_operands.txt and <fenv.h> name them.
DIRECTIONS = {'n': 'FE_TONEAREST', 'z': 'FE_TOWARDZERO', 'd': 'FE_DOWNWARD',
              'u': 'FE_UPWARD'}


# A conversion between long double and another type.
class Conversion:
    def __init__(self, c_name, kind, other):
        self.c_name = c_name        # its name in tf_refs.h
        self.kind = kind            # one of the four kinds below
        self.other = other          # the other type (class Format or Integer)


# The kinds of conversions: from a smaller format, to a smaller format, to an
# integer and from an integer.
EXTEND = 'extend'
TRUNCATE = 'truncate'
TO_INTEGER = 'to integer'
FROM_INTEGER = 'from integer'

# The conversions, by their names in tf_operands.txt.
CONVERSIONS = {
    'extsf': Conversion('TF_EXTENDSF', EXTEND, BINARY32),
    'extdf': Conversion('TF_EXTENDDF', EXTEND, BINARY64),
    'truncsf': Conversion('TF_TRUNCSF', TRUNCATE, BINARY32),
    'truncdf': Conversion('TF_TRUNCDF', TRUNCATE, BINARY64),
    'fixsi': Conversion('TF_FIXSI', TO_INTEGER, Integer(32, True)),
    'fixdi': Conversion('TF_FIXDI', TO_INTEGER, Integer(64, True)),
    'fixunssi': Conversion('TF_FIXUNSSI', TO_INTEGER, Integer(32, False)),
    'fixunsdi': Conversion('TF_FIXUNSDI', TO_INTEGER, Integer(64, False)),
    'floatsi': Conversion('TF_FLOATSI', FROM_INTEGER, Integer(32, True)),
    'floatdi': Conversion('TF_FLOATDI', FROM_INTEGER, Integer(64, True)),
    'floatunssi': Conversion('TF_FLOATUNSSI', FROM_INTEGER, Integer(32, False)),
    'floatunsdi': Conversion('TF_FLOATUNSDI', FROM_INTEGER, Integer(64, False)),
}

# The numbers of the HLRs of each function, by the case that they are for. The
# cases of a finite result come from rounded(); the others are named in the
# functions below.
HLRS = {
    'add': {'exact': 1, 'inexact': 2, 'infinite': 3, 'largest': 4,
            'zeros': 5, 'plus': 6, 'minus': 7, 'infinity': 8,
            'invalid': 9, 'quiet': 10, 'signaling': 11},
    'mul': {'exact': 1, 'inexact': 2, 'tiny': 3, 'infinite': 4,
            'largest': 5, 'zero': 6, 'infinity': 7, 'invalid': 8,
            'quiet': 9, 'signaling': 10},
    'div': {'exact': 1, 'inexact': 2, 'tiny': 3, 'infinite': 4,
            'largest': 5, 'zero': 6, 'infinity': 7, 'pole': 8,
            'invalid': 9, 'quiet': 10, 'signaling': 11},
    EXTEND: {'exact': 1, 'infinity': 1, 'quiet': 2, 'signaling': 3},
    TRUNCATE: {'exact': 1, 'inexact': 2, 'tiny': 3, 'infinite': 4,
               'largest': 5, 'infinity': 6, 'quiet': 7, 'signaling': 8},
    TO_INTEGER: {'exact': 1, 'inexact': 2, 'above': 3, 'below': 4, 'nan': 5},
    FROM_INTEGER: {'exact': 1},
}
# A subtraction is an addition with the other sign.
HLRS['sub'] = HLRS['add']


# ----------------------------------------------------------------------------
# The bits of a number
# ----------------------------------------------------------------------------

# These functions tell what the bits x are, in a format.
def is_nan(x, form):
    return (x & ~form.sign) > form.infinity


def is_signaling(x, form):
    return is_nan(x, form) and x & form.quiet == 0


def is_infinite(x, form):
    return (x & ~form.sign) == form.infinity


def is_zero(x, form):
    return (x & ~form.sign) == 0


# Returns 2 ** exponent as an exact fraction. The exponent may be negative.
def power_of_2(exponent):
    return fractions.Fraction(2) ** exponent


# Returns the exact value of a finite number, as a fraction.
#
#   x       its bits
#   form    its format
def value(x, form):
    exponent = (x & form.infinity) >> form.fraction_bits
    significand = x & ((1 << form.fraction_bits) - 1)
    if exponent != 0:
        # A normal number has one more bit, which isn't stored. The exponents 0
        # and 1 stand for the same power of 2.
        significand |= 1 << form.fraction_bits
        exponent -= 1
    result = significand * power_of_2(form.least + exponent)
    if x & form.sign != 0:
        return -result
    return result


# Rounds a number to a format.
#
#   exact        the number, a fraction that isn't 0
#   direction    the rounding direction: a letter of DIRECTIONS
#   form         the format
#   returns      the result (class Result)
def rounded(exact, direction, form):
    sign = 0
    # The direction that leads away from zero.
    away = 'u'
    if exact < 0:
        sign = form.sign
        away = 'd'
    magnitude = abs(exact)

    # Write it as significand * 2 ** exponent, where the significand has all
    # bits of the format before the point. The lengths of the two integers of
    # the fraction give the exponent, but it can be wrong by one.
    exponent = (magnitude.numerator.bit_length()
                - magnitude.denominator.bit_length() - form.fraction_bits)
    while magnitude >= power_of_2(exponent + form.fraction_bits + 1):
        exponent += 1
    while magnitude < power_of_2(exponent + form.fraction_bits):
        exponent -= 1
    # A subnormal number has the least exponent, and fewer bits. arm64 looks at
    # this before it rounds; the standard also allows it afterwards.
    is_tiny = exponent < form.least
    if is_tiny:
        exponent = form.least
    scaled = magnitude / power_of_2(exponent)
    significand = scaled.numerator // scaled.denominator
    rest = scaled - significand             # what is behind the point

    # Is the next larger significand the right one?
    if direction == away:
        is_next = rest != 0
    elif direction == 'n':
        # The nearest one; from the middle, the one whose last bit is 0.
        is_next = rest > HALF or (rest == HALF and significand % 2 == 1)
    else:
        is_next = False
    if is_next:
        significand += 1

    # Put the exponent in front of the fraction. The highest bit of a normal
    # significand isn't stored: in this sum, it makes the exponent larger by 1.
    # The format wants it so, because the exponent 0 is for the subnormal
    # numbers, which don't have this bit. If the last step has made the
    # significand one bit longer, the exponent gets larger in the same way.
    bits = ((exponent - form.least) << form.fraction_bits) + significand

    if bits >= form.infinity:
        exceptions = ['FE_OVERFLOW', 'FE_INEXACT']
        if direction == 'n' or direction == away:
            return Result(sign | form.infinity, exceptions, 'infinite')
        # The largest finite number.
        return Result(sign | (form.infinity - 1), exceptions, 'largest')
    if rest == 0:
        return Result(sign | bits, [], 'exact')
    if is_tiny:
        return Result(sign | bits, ['FE_UNDERFLOW', 'FE_INEXACT'], 'tiny')
    return Result(sign | bits, ['FE_INEXACT'], 'inexact')


# ----------------------------------------------------------------------------
# The operations with two operands
# ----------------------------------------------------------------------------

# Each of the next three functions computes the result (class Result) for two
# operands that are no NaNs.
#
#   a, b         their bits
#   direction    the rounding direction
def add(a, b, direction):
    form = BINARY128
    if is_infinite(a, form) and is_infinite(b, form) and a != b:
        # Infinity minus infinity.
        return Result(DEFAULT_NAN, ['FE_INVALID'], 'invalid')
    if is_infinite(a, form):
        return Result(a, [], 'infinity')
    if is_infinite(b, form):
        return Result(b, [], 'infinity')
    if is_zero(a, form) and a == b:
        # Two zeros with the same sign.
        return Result(a, [], 'zeros')
    exact = value(a, form) + value(b, form)
    if exact == 0:
        # The sign of this zero depends on the rounding direction.
        if direction == 'd':
            return Result(form.sign, [], 'minus')
        return Result(0, [], 'plus')
    return rounded(exact, direction, form)


def multiply(a, b, direction):
    form = BINARY128
    sign = (a ^ b) & form.sign
    has_zero = is_zero(a, form) or is_zero(b, form)
    if is_infinite(a, form) or is_infinite(b, form):
        if has_zero:
            return Result(DEFAULT_NAN, ['FE_INVALID'], 'invalid')
        return Result(sign | form.infinity, [], 'infinity')
    if has_zero:
        return Result(sign, [], 'zero')
    return rounded(value(a, form) * value(b, form), direction, form)


def divide(a, b, direction):
    form = BINARY128
    sign = (a ^ b) & form.sign
    if is_infinite(a, form) and is_infinite(b, form):
        return Result(DEFAULT_NAN, ['FE_INVALID'], 'invalid')
    if is_zero(a, form) and is_zero(b, form):
        return Result(DEFAULT_NAN, ['FE_INVALID'], 'invalid')
    if is_infinite(a, form):
        return Result(sign | form.infinity, [], 'infinity')
    if is_zero(b, form):
        return Result(sign | form.infinity, ['FE_DIVBYZERO'], 'pole')
    if is_zero(a, form) or is_infinite(b, form):
        return Result(sign, [], 'zero')
    return rounded(value(a, form) / value(b, form), direction, form)


# Computes the result of an operation (class Result).
#
#   name    its name in tf_operands.txt
def compute(name, direction, a, b):
    form = BINARY128
    # The result with a NaN is this NaN, made quiet. A signaling one goes first,
    # then the first operand.
    if is_signaling(a, form):
        return Result(a | form.quiet, ['FE_INVALID'], 'signaling')
    if is_signaling(b, form):
        return Result(b | form.quiet, ['FE_INVALID'], 'signaling')
    if is_nan(a, form):
        return Result(a, [], 'quiet')
    if is_nan(b, form):
        return Result(b, [], 'quiet')

    if name == 'add':
        return add(a, b, direction)
    if name == 'sub':
        # ^ changes the sign of b.
        return add(a, b ^ form.sign, direction)
    if name == 'mul':
        return multiply(a, b, direction)
    return divide(a, b, direction)


# Returns the place of a number for a comparison in which an infinity takes
# part: -1 and 1 for the two infinities, and 0 for a finite number.
def place(x):
    if not is_infinite(x, BINARY128):
        return 0
    if x & BINARY128.sign != 0:
        return -1
    return 1


# Returns how two numbers compare, as tf_refs.h names it.
def relation(a, b):
    form = BINARY128
    if is_signaling(a, form) or is_signaling(b, form):
        return 'TF_SIGNALING'
    if is_nan(a, form) or is_nan(b, form):
        return 'TF_QUIET'
    if is_infinite(a, form) or is_infinite(b, form):
        x = place(a)
        y = place(b)
    else:
        x = value(a, form)
        y = value(b, form)
    if x < y:
        return 'TF_LESS'
    if x > y:
        return 'TF_GREATER'
    return 'TF_EQUAL'


# ----------------------------------------------------------------------------
# The conversions
# ----------------------------------------------------------------------------

# Converts a NaN or an infinity to another format: the highest bits of its
# fraction stay, and a NaN becomes a quiet one.
#
#   x          its bits
#   source     its format
#   target     the other format
#   returns    the result (class Result)
def convert_special(x, source, target):
    fraction = x & ((1 << source.fraction_bits) - 1)
    if target.fraction_bits > source.fraction_bits:
        fraction <<= target.fraction_bits - source.fraction_bits
    else:
        fraction >>= source.fraction_bits - target.fraction_bits
    bits = target.infinity | fraction
    if x & source.sign != 0:
        bits |= target.sign

    if is_signaling(x, source):
        return Result(bits | target.quiet, ['FE_INVALID'], 'signaling')
    if is_nan(x, source):
        return Result(bits | target.quiet, [], 'quiet')
    return Result(bits, [], 'infinity')


# Converts a number to another format.
#
#   returns    the result (class Result)
def convert_format(x, source, target, direction):
    if is_nan(x, source) or is_infinite(x, source):
        return convert_special(x, source, target)
    if is_zero(x, source):
        if x & source.sign != 0:
            return Result(target.sign, [], 'exact')
        return Result(0, [], 'exact')
    return rounded(value(x, source), direction, target)


# Converts a long double to an integer, as C does it: without what is behind
# the point.
#
#   x          its bits
#   integer    the type (class Integer)
#   returns    the result (class Result); an integer that is too large or too
#              small becomes the largest or the least one of the type
def convert_to_integer(x, integer):
    if integer.is_signed:
        least = -(1 << (integer.bits - 1))
        largest = (1 << (integer.bits - 1)) - 1
    else:
        least = 0
        largest = (1 << integer.bits) - 1

    if is_nan(x, BINARY128):
        return Result(0, ['FE_INVALID'], 'nan')
    if is_infinite(x, BINARY128):
        # place() is 1 or -1: further than each integer of the type.
        whole = place(x) * (1 << integer.bits)
        is_exact = True
    else:
        exact = value(x, BINARY128)
        # int() leaves out what is behind the point.
        whole = int(exact)
        is_exact = whole == exact

    if whole > largest:
        result = Result(largest, ['FE_INVALID'], 'above')
    elif whole < least:
        result = Result(least, ['FE_INVALID'], 'below')
    elif is_exact:
        result = Result(whole, [], 'exact')
    else:
        result = Result(whole, ['FE_INEXACT'], 'inexact')
    # The bits of a negative integer: its two's complement.
    result.bits &= (1 << integer.bits) - 1
    return result


# Converts an integer to a long double, which has enough bits for each of them.
#
#   x          the bits of the integer
#   integer    its type (class Integer)
#   returns    the result (class Result)
def convert_from_integer(x, integer):
    number = x
    if integer.is_signed and x >> (integer.bits - 1) != 0:
        # The highest bit is set: it is negative.
        number = x - (1 << integer.bits)
    if number == 0:
        return Result(0, [], 'exact')
    return rounded(fractions.Fraction(number), 'n', BINARY128)


# Computes the result of a conversion (class Result).
#
#   name    its name in tf_operands.txt
#   x       the bits of the operand
def convert(name, direction, x):
    conversion = CONVERSIONS[name]
    if conversion.kind == EXTEND:
        return convert_format(x, conversion.other, BINARY128, direction)
    if conversion.kind == TRUNCATE:
        return convert_format(x, BINARY128, conversion.other, direction)
    if conversion.kind == TO_INTEGER:
        return convert_to_integer(x, conversion.other)
    return convert_from_integer(x, conversion.other)


# ----------------------------------------------------------------------------
# The files
# ----------------------------------------------------------------------------

# What tf_operands.txt has: three lists. Each element is a list of the words of
# a line, in which the bits of the operands are numbers.
class Operands:
    def __init__(self):
        self.operations = []        # name, rounding direction, a, b
        self.pairs = []             # a, b: they are compared
        self.conversions = []       # name, rounding direction, x


# Reads tf_operands.txt.
#
#   returns    its contents (class Operands)
def read_operands():
    operands = Operands()
    with open(OPERANDS, encoding='ascii') as file:
        for line in file:
            if line.startswith('#'):
                continue
            words = line.split()
            # int(text, 16) reads a hexadecimal number.
            if len(words) == 4 and words[0] in OPERATIONS:
                operands.operations.append([words[0], words[1],
                                            int(words[2], 16),
                                            int(words[3], 16)])
            elif len(words) == 3 and words[0] == 'cmp':
                operands.pairs.append([int(words[1], 16), int(words[2], 16)])
            elif len(words) == 3 and words[0] in CONVERSIONS:
                operands.conversions.append([words[0], words[1],
                                             int(words[2], 16)])
            else:
                sys.exit('tf_operands.txt has a line of another kind')
    return operands


# Checks that tf_refs.h has the right size of a table.
#
#   text      the text of tf_refs.h
#   name      the macro with the size
#   number    the number of the elements
def check_size(text, name, number):
    if '#define %s %dU\n' % (name, number) not in text:
        sys.exit('%s of tf_refs.h is not %d' % (name, number))


# Returns the bits of a number as the C initializer of a tf_bits_t: the upper
# and the lower half.
def bits_text(x):
    return '{0x%016xU, 0x%016xU}' % (x >> 64, x & ((1 << 64) - 1))


# Returns exceptions as C code.
def exceptions_text(exceptions):
    if len(exceptions) == 0:
        return '0'
    # "FE_OVERFLOW | FE_INEXACT"
    return ' | '.join(exceptions)


# Returns the licence of this script, the lines at its start, as a C comment.
def licence():
    text = '/*\n'
    with open(os.path.abspath(__file__), encoding='ascii') as file:
        for line in file:
            # Put " *" in the place of "#".
            text += ' *' + line[1:]
            if 'SUCH DAMAGE' in line:
                break
    return text + ' */\n'


# The start of tf_refs.c, after the licence.
START = '''
/*
 * The references of the checks of the arithmetic, the comparisons and the
 * conversions of long double on arm64: GENERATED by tests/libm/gen_tf_refs.py
 * from tests/libm/tf_operands.txt, DO NOT MODIFY.
 *
 * MISRA C:2025 Rule 21.12 deviation (this file): the references name the
 * rounding directions and the exceptions of libm's <fenv.h>.
 */

#include <fenv.h>
#include <float.h>
#include "tf_refs.h"

#if LDBL_MANT_DIG == TF_MANT_DIG

'''


# Returns the table of the operations.
def operations_table(operations):
    text = 'const tf_case_t tf_cases[TF_CASES] = {\n'
    for name, direction, a, b in operations:
        result = compute(name, direction, a, b)
        text += '    {%s, %s, %d,\n' % (
            OPERATIONS[name], DIRECTIONS[direction], HLRS[name][result.case])
        text += '     %s,\n' % bits_text(a)
        text += '     %s,\n' % bits_text(b)
        text += '     %s,\n' % bits_text(result.bits)
        text += '     %s},\n' % exceptions_text(result.exceptions)
    return text + '};\n'


# Returns the table of the comparisons.
def pairs_table(pairs):
    text = 'const tf_pair_t tf_pairs[TF_PAIRS] = {\n'
    for a, b in pairs:
        text += '    {%s,\n' % relation(a, b)
        text += '     %s,\n' % bits_text(a)
        text += '     %s},\n' % bits_text(b)
    return text + '};\n'


# Returns the table of the conversions.
def conversions_table(conversions):
    text = 'const tf_conversion_t tf_conversions[TF_CONVERSIONS] = {\n'
    for name, direction, x in conversions:
        conversion = CONVERSIONS[name]
        result = convert(name, direction, x)
        text += '    {%s, %s, %d,\n' % (
            conversion.c_name, DIRECTIONS[direction],
            HLRS[conversion.kind][result.case])
        text += '     %s,\n' % bits_text(x)
        text += '     %s,\n' % bits_text(result.bits)
        text += '     %s},\n' % exceptions_text(result.exceptions)
    return text + '};\n'


# Writes tf_refs.c.
def main():
    operands = read_operands()
    with open(HEADER, encoding='ascii') as file:
        header = file.read()
    check_size(header, 'TF_CASES', len(operands.operations))
    check_size(header, 'TF_PAIRS', len(operands.pairs))
    check_size(header, 'TF_CONVERSIONS', len(operands.conversions))

    text = licence() + START
    text += operations_table(operands.operations) + '\n'
    text += pairs_table(operands.pairs) + '\n'
    text += conversions_table(operands.conversions)
    text += '#endif\n'
    with open(OUTPUT, 'w', encoding='ascii') as file:
        file.write(text)


if __name__ == '__main__':
    command_line.show_help_if_asked(HELP)
    if sys.argv[1:] != ['--write']:
        sys.stderr.write(HELP)
        sys.exit(2)
    main()
