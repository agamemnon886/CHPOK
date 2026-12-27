/* Correctly rounded powl function for binary80 values.

Copyright (c) 2024-2025 Sélène Corbineau and Paul Zimmermann
Copyright (C) 2026 Kirill Brazhnikov <agamemnon886@gmail.com>

This file is part of the CORE-MATH project
(https://core-math.gitlabpages.inria.fr/).

Permission is hereby granted, free of charge, to any person obtaining a copy
of this software and associated documentation files (the "Software"), to deal
in the Software without restriction, including without limitation the rights
to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
copies of the Software, and to permit persons to whom the Software is
furnished to do so, subject to the following conditions:

The above copyright notice and this permission notice shall be included in all
copies or substantial portions of the Software.

THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
SOFTWARE.

Modified by Kirill Brazhnikov, 2026-12-19: ported from CORE-MATH
src/binary80/pow/powl.c, with qint.h, powl_tables.h and powl_exact.h (git
master, cloned 2026-12-19), to libpok's mathematical library, as ld80/powl.c:
the code for the long double of x86_64 (the 80-bit extended format), built for
that architecture only, the code for the other format being in
libpok/libm/ld128/powl.c (from FreeBSD); cr_powl() is powl(); fixed: a quiet
NaN argument raised FE_INVALID, which only a signaling NaN raises (C, Annex
F), and it no longer does; fixed in qint_subnormalize(): with an exponent of
-16446, shiftby is 0 after its 64 are taken, and the words were shifted left
by 64 - shiftby, by 64, which C leaves undefined (x86_64 shifts by 0); they
are shifted by 63 - shiftby and then by 1, which gives 0 for shiftby 0; the
headers are in this file: the functions and constants of qint.h, the tables of
powl_tables.h and the functions of powl_exact.h, all static, and the types of
the four files (b80u80_t, b64u64_t, u128, uint128_t, qint64_t, f64_u, lut_t,
corr_t) are those of libpok/libm/math_private.h; the switches are resolved:
CORE_MATH_SUPPORT_ERRNO is not defined (the functions of libpok's libm report
errors with the exceptions), CORE_MATH_FAIL_QUIET is defined (no message and
exit() for an unexpected worst case: the result rounded is returned),
ACCURATE_ONLY is not defined, and the exception flags and the rounding
direction are taken with fegetexceptflag(), fesetexceptflag() and fegetround()
of libpok's fenv, CORE-MATH's code for other architectures, rather than with
the SSE control register (the comment on the flags of the x87 unit, which
fegetexceptflag() covers, is left out); the pragmas FENV_ACCESS and GCC
diagnostic, which GCC ignores, are left out, and so is print_qint() of qint.h
(under #if 0), and the functions and constants of qint.h that powl() doesn't
use (addu_128(), subu_128(), cmpu(), mul_qint_33(), mul_qint_31(),
mul_qint_21(), mul_qint_2(), ONE_Q, M_ONE_Q, LOG2_Q and LOG2_INV_Q); the
comments that described the functions are in their Doxygen headers, the lines
past 80 columns are broken (a comment after the code on a line of its own
above it); the file and the functions have Doxygen headers, with their
requirements.

Modified by Kirill Brazhnikov, 2026-12-24: the conditional expressions with
constants on both sides, which clang computes both, and those of the same block
are if statements, with their bodies in braces. One space on each side of the
binary operators, also in the code that the comments quote; the bodies of if,
else and loops are in braces; if and else instead of the conditional operator.

Modified by Kirill Brazhnikov, 2026-12-25: add_qint() and add_qint_22() exchange
the operands instead of calling themselves with them exchanged (no recursion).

Modified by Kirill Brazhnikov, 2026-12-27: the comments use the present names of
the libraries.
*/

/* Correctly-rounded power function for two binary64 values.

Copyright (c) 2022-2025 CERN and Inria
Authors: Tom Hubrecht and Paul Zimmermann

This file is part of the CORE-MATH project
(https://core-math.gitlabpages.inria.fr/).

Permission is hereby granted, free of charge, to any person obtaining a copy
of this software and associated documentation files (the "Software"), to deal
in the Software without restriction, including without limitation the rights
to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
copies of the Software, and to permit persons to whom the Software is
furnished to do so, subject to the following conditions:

The above copyright notice and this permission notice shall be included in all
copies or substantial portions of the Software.

THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
SOFTWARE.
*/

/* This code assumes "long double" corresponds to the 80-bit double extended
   format.

   References:
   [1] Note on FastTwoSum with Directed Roundings, Sélène Corbineau and Paul
       Zimmermann, July 2024, https://inria.hal.science/hal-03798376.
   [2] An efficient rounding boundary test for pow(x,y) in double precision,
       Christoph Lauter and Vincent Lefèvre, IEEE Transactions on Computers,
       vol. 58, nb. 2, pages 197-207, 2009.
 */

/**
 * @file
 * powl() of libm for the long double of x86_64 (CORE-MATH, correctly rounded).
 */

#include <fenv.h>
#include <float.h>
#include <math.h>
#include <stdbool.h>
#include <stdint.h>

#include "fpmath.h"
#include "math_private.h"

/**
 * @funcname get_flag
 *
 * @description
 * Returns the state of every floating-point exception flag, for set_flag() to
 * restore it: powl() takes it before its fast path and restores it when the
 * result turns out exact, so that it raises no inexact exception for an exact
 * result (CORE-MATH's code for other architectures than x86_64, with JetOS's
 * fenv, which covers the flags of the SSE and of the x87 units).
 *
 * @return The state of the exception flags.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{flag, fexcept_t, The state of the flags}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBM_POWL_X86_64_GET_FLAG_01}: @p get_flag() shall return the
 *   state of every floating-point exception flag, in the form that
 *   @p set_flag() restores.
 *   @traced_from{SRQ_LIBM_POW_004}
 *   @traces_to{LLRQ_LIBM_POWL_X86_64_GET_FLAG_01}
 *
 * @llr
 * - @llrid{LLRQ_LIBM_POWL_X86_64_GET_FLAG_01}: @p get_flag() shall call
 *   @p fegetexceptflag() once with @p{&flag} and @p{FE_ALL_EXCEPT}, and return
 *   @p flag.
 *   @traced_from{HLRQ_LIBM_POWL_X86_64_GET_FLAG_01}
 *
 * @design
 * 1. Call @p fegetexceptflag() with the arguments @p{&flag} and
 *    @p{FE_ALL_EXCEPT}. @llrref{LLRQ_LIBM_POWL_X86_64_GET_FLAG_01}
 * 2. Return @p flag. @llrref{LLRQ_LIBM_POWL_X86_64_GET_FLAG_01}
 *
 * @calls
 * - fegetexceptflag()
 */
static fexcept_t
get_flag (void)
{
  fexcept_t flag;
  fegetexceptflag (&flag, FE_ALL_EXCEPT);
  return flag;
}

/**
 * @funcname set_flag
 *
 * @description
 * Sets every floating-point exception flag to its state in flag, as get_flag()
 * took it (CORE-MATH's code for other architectures than x86_64, with JetOS's
 * fenv).
 *
 * @params
 * @table
 * @row{flag, fexcept_t, [in] The state of the flags, from @p get_flag().}
 * @endtable
 *
 * @globals
 * None.
 *
 * @locals
 * None.
 *
 * @hlr
 * - @hlrid{HLRQ_LIBM_POWL_X86_64_SET_FLAG_01}: @p set_flag() shall set every
 *   floating-point exception flag to its state in @p flag.
 *   @traced_from{SRQ_LIBM_POW_004}
 *   @traces_to{LLRQ_LIBM_POWL_X86_64_SET_FLAG_01}
 *
 * @llr
 * - @llrid{LLRQ_LIBM_POWL_X86_64_SET_FLAG_01}: @p set_flag() shall call
 *   @p fesetexceptflag() once with @p{&flag} and @p{FE_ALL_EXCEPT}.
 *   @traced_from{HLRQ_LIBM_POWL_X86_64_SET_FLAG_01}
 *
 * @design
 * 1. Call @p fesetexceptflag() with the arguments @p{&flag} and
 *    @p{FE_ALL_EXCEPT}. @llrref{LLRQ_LIBM_POWL_X86_64_SET_FLAG_01}
 *
 * @calls
 * - fesetexceptflag()
 */
static void
set_flag (fexcept_t flag)
{
  fesetexceptflag (&flag, FE_ALL_EXCEPT);
}

/**
 * @funcname cmp
 *
 * @description
 * Compares the signed integers a and b: 1 if a is greater, 0 if they are equal,
 * -1 if a is less (the exponents of two qint64_t numbers in cmp_qint()).
 *
 * @params
 * @table
 * @row{a, int64_t, [in] The first integer.}
 * @row{b, int64_t, [in] The second integer.}
 * @endtable
 *
 * @return 1, 0 or -1.
 *
 * @globals
 * None.
 *
 * @locals
 * None.
 *
 * @hlr
 * - @hlrid{HLRQ_LIBM_POWL_X86_64_CMP_01}: If @p a is greater than @p b,
 *   @p cmp() shall return 1.
 *   @traced_from{SRQ_LIBM_POW_004}
 *   @traces_to{LLRQ_LIBM_POWL_X86_64_CMP_01}
 * - @hlrid{HLRQ_LIBM_POWL_X86_64_CMP_02}: If @p a is equal to @p b, @p cmp()
 *   shall return 0.
 *   @traced_from{SRQ_LIBM_POW_004}
 *   @traces_to{LLRQ_LIBM_POWL_X86_64_CMP_01}
 * - @hlrid{HLRQ_LIBM_POWL_X86_64_CMP_03}: If @p a is less than @p b, @p cmp()
 *   shall return -1.
 *   @traced_from{SRQ_LIBM_POW_004}
 *   @traces_to{LLRQ_LIBM_POWL_X86_64_CMP_01}
 *
 * @llr
 * - @llrid{LLRQ_LIBM_POWL_X86_64_CMP_01}: @p cmp() shall return @p{(a > b) - (a
 *   < b)}.
 *   @traced_from{HLRQ_LIBM_POWL_X86_64_CMP_01, HLRQ_LIBM_POWL_X86_64_CMP_02,
 *     HLRQ_LIBM_POWL_X86_64_CMP_03}
 *
 * @design
 * 1. Return @p{(a > b) - (a < b)}. @llrref{LLRQ_LIBM_POWL_X86_64_CMP_01}
 *
 * @calls
 * None.
 */
static inline signed char cmp (int64_t a, int64_t b) {
  return (a > b) - (a < b);
}

/**
 * @funcname addu128
 *
 * @description
 * Adds the unsigned 128-bit integers a and b modulo 2^128, stores the sum at r
 * and returns the carry.
 *
 * @params
 * @table
 * @row{a, u128, [in] The first integer.}
 * @row{b, u128, [in] The second integer.}
 * @row{r, u128 *, [out] Where the sum goes.}
 * @endtable
 *
 * @return 1 if the sum is 2^128 or more (a carry), 0 if not.
 *
 * @globals
 * None.
 *
 * @locals
 * None.
 *
 * @hlr
 * - @hlrid{HLRQ_LIBM_POWL_X86_64_ADDU128_01}: If @p a plus @p b is less than 2
 *   raised to the power 128, @p addu128() shall store the sum at @p r and
 *   return 0.
 *   @traced_from{SRQ_LIBM_POW_004}
 *   @traces_to{LLRQ_LIBM_POWL_X86_64_ADDU128_01,
 *     LLRQ_LIBM_POWL_X86_64_ADDU128_03}
 * - @hlrid{HLRQ_LIBM_POWL_X86_64_ADDU128_02}: If @p a plus @p b is at least 2
 *   raised to the power 128, @p addu128() shall store the sum minus 2 raised to
 *   the power 128 at @p r and return 1.
 *   @traced_from{SRQ_LIBM_POW_004}
 *   @traces_to{LLRQ_LIBM_POWL_X86_64_ADDU128_01,
 *     LLRQ_LIBM_POWL_X86_64_ADDU128_02}
 *
 * @llr
 * - @llrid{LLRQ_LIBM_POWL_X86_64_ADDU128_01}: @p addu128() shall set @p{*r} to
 *   @p{a + b}, modulo 2 raised to the power 128.
 *   @traced_from{HLRQ_LIBM_POWL_X86_64_ADDU128_01,
 *     HLRQ_LIBM_POWL_X86_64_ADDU128_02}
 * - @llrid{LLRQ_LIBM_POWL_X86_64_ADDU128_02}: If @p{*r} is then less than @p a,
 *   @p addu128() shall return 1.
 *   @traced_from{HLRQ_LIBM_POWL_X86_64_ADDU128_02}
 * - @llrid{LLRQ_LIBM_POWL_X86_64_ADDU128_03}: If @p{*r} is then not less than
 *   @p a, @p addu128() shall return 0.
 *   @traced_from{HLRQ_LIBM_POWL_X86_64_ADDU128_01}
 *
 * @design
 * 1. Set @p{*r} to @p{a + b}. @llrref{LLRQ_LIBM_POWL_X86_64_ADDU128_01}
 * 2. Return @p{*r < a}: @p 1 if @p{*r} is less than @p a, and @p 0 if it is
 *    not. @llrref{LLRQ_LIBM_POWL_X86_64_ADDU128_02},
 *    @llrref{LLRQ_LIBM_POWL_X86_64_ADDU128_03}
 *
 * @calls
 * None.
 */
static inline int addu128 (u128 a, u128 b, u128 *r) {
  *r = a + b;
  // Return the carry
  return *r < a;
}

/**
 * @funcname subu128
 *
 * @description
 * Subtracts the unsigned 128-bit integer b from a modulo 2^128, stores the
 * difference at r and returns the borrow.
 *
 * @params
 * @table
 * @row{a, u128, [in] The first integer.}
 * @row{b, u128, [in] The integer subtracted.}
 * @row{r, u128 *, [out] Where the difference goes.}
 * @endtable
 *
 * @return 1 if b is greater than a (a borrow), 0 if not.
 *
 * @globals
 * None.
 *
 * @locals
 * None.
 *
 * @hlr
 * - @hlrid{HLRQ_LIBM_POWL_X86_64_SUBU128_01}: If @p a is at least @p b,
 *   @p subu128() shall store @p a minus @p b at @p r and return 0.
 *   @traced_from{SRQ_LIBM_POW_004}
 *   @traces_to{LLRQ_LIBM_POWL_X86_64_SUBU128_01,
 *     LLRQ_LIBM_POWL_X86_64_SUBU128_03}
 * - @hlrid{HLRQ_LIBM_POWL_X86_64_SUBU128_02}: If @p a is less than @p b,
 *   @p subu128() shall store @p a minus @p b plus 2 raised to the power 128 at
 *   @p r and return 1.
 *   @traced_from{SRQ_LIBM_POW_004}
 *   @traces_to{LLRQ_LIBM_POWL_X86_64_SUBU128_01,
 *     LLRQ_LIBM_POWL_X86_64_SUBU128_02}
 *
 * @llr
 * - @llrid{LLRQ_LIBM_POWL_X86_64_SUBU128_01}: @p subu128() shall set @p{*r} to
 *   @p{a - b}, modulo 2 raised to the power 128.
 *   @traced_from{HLRQ_LIBM_POWL_X86_64_SUBU128_01,
 *     HLRQ_LIBM_POWL_X86_64_SUBU128_02}
 * - @llrid{LLRQ_LIBM_POWL_X86_64_SUBU128_02}: If @p{*r} is then greater than
 *   @p a, @p subu128() shall return 1.
 *   @traced_from{HLRQ_LIBM_POWL_X86_64_SUBU128_02}
 * - @llrid{LLRQ_LIBM_POWL_X86_64_SUBU128_03}: If @p{*r} is then not greater
 *   than @p a, @p subu128() shall return 0.
 *   @traced_from{HLRQ_LIBM_POWL_X86_64_SUBU128_01}
 *
 * @design
 * 1. Set @p{*r} to @p{a - b}. @llrref{LLRQ_LIBM_POWL_X86_64_SUBU128_01}
 * 2. Return @p{*r > a}: @p 1 if @p{*r} is greater than @p a, and @p 0 if it is
 *    not. @llrref{LLRQ_LIBM_POWL_X86_64_SUBU128_02},
 *    @llrref{LLRQ_LIBM_POWL_X86_64_SUBU128_03}
 *
 * @calls
 * None.
 */
static inline int subu128 (u128 a, u128 b, u128 *r) {
  *r = a - b;
  // Return the borrow
  return *r > a;
}

/*
  Constants
*/

// this encodes 0 (exact)
static const qint64_t ZERO_Q = {
    .hh = 0x0, .hl = 0x0, .lh = 0x0, .ll = 0x0, .ex = 0, .sgn = 0x0};

/*
  Base functions
*/

/**
 * @funcname cp_qint
 *
 * @description
 * Copies the qint64_t number at a to r: its exponent, the two halves of its
 * significand and its sign.
 *
 * @params
 * @table
 * @row{r, qint64_t *, [out] Where the copy goes.}
 * @row{a, const qint64_t *, [in] The number.}
 * @endtable
 *
 * @globals
 * None.
 *
 * @locals
 * None.
 *
 * @hlr
 * - @hlrid{HLRQ_LIBM_POWL_X86_64_CP_QINT_01}: @p cp_qint() shall store at @p r
 *   the number at @p a: its exponent, its significand and its sign.
 *   @traced_from{SRQ_LIBM_POW_004}
 *   @traces_to{LLRQ_LIBM_POWL_X86_64_CP_QINT_01}
 *
 * @llr
 * - @llrid{LLRQ_LIBM_POWL_X86_64_CP_QINT_01}: @p cp_qint() shall set @p{r->ex}
 *   to @p{a->ex}, @p{r->rh} to @p{a->rh}, @p{r->rl} to @p{a->rl} and @p{r->sgn}
 *   to @p{a->sgn}.
 *   @traced_from{HLRQ_LIBM_POWL_X86_64_CP_QINT_01}
 *
 * @design
 * 1. Set @p{r->ex} to @p{a->ex}. @llrref{LLRQ_LIBM_POWL_X86_64_CP_QINT_01}
 * 2. Set @p{r->rh} to @p{a->rh}. @llrref{LLRQ_LIBM_POWL_X86_64_CP_QINT_01}
 * 3. Set @p{r->rl} to @p{a->rl}. @llrref{LLRQ_LIBM_POWL_X86_64_CP_QINT_01}
 * 4. Set @p{r->sgn} to @p{a->sgn}. @llrref{LLRQ_LIBM_POWL_X86_64_CP_QINT_01}
 *
 * @calls
 * None.
 */
static inline void cp_qint (qint64_t *r, const qint64_t *a) {
  r->ex = a->ex;
  r->rh = a->rh;
  r->rl = a->rl;
  r->sgn = a->sgn;
}

/**
 * @funcname fast_extract
 *
 * @description
 * Extracts the exponent and the significand of the double x: e the unbiased
 * exponent, m the 52 bits of the fraction plus 2^52 (the leading bit) for a
 * normal number, the fraction alone for a zero or a subnormal number.
 *
 * @params
 * @table
 * @row{e, int64_t *, [out] Where the exponent goes.}
 * @row{m, uint64_t *, [out] Where the significand goes.}
 * @row{x, double, [in] The double.}
 * @endtable
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{_x, f64_u, @p x and its 64 bits}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBM_POWL_X86_64_FAST_EXTRACT_01}: If @p x is not zero or
 *   subnormal, @p fast_extract() shall store at @p e the exponent of @p x (its
 *   biased exponent minus 1023) and at @p m the 52 bits of its fraction plus 2
 *   raised to the power 52.
 *   @traced_from{SRQ_LIBM_POW_004}
 *   @traces_to{LLRQ_LIBM_POWL_X86_64_FAST_EXTRACT_01,
 *     LLRQ_LIBM_POWL_X86_64_FAST_EXTRACT_02,
 *     LLRQ_LIBM_POWL_X86_64_FAST_EXTRACT_04}
 * - @hlrid{HLRQ_LIBM_POWL_X86_64_FAST_EXTRACT_02}: If @p x is zero or
 *   subnormal, @p fast_extract() shall store at @p e -1023 and at @p m the 52
 *   bits of the fraction of @p x.
 *   @traced_from{SRQ_LIBM_POW_004}
 *   @traces_to{LLRQ_LIBM_POWL_X86_64_FAST_EXTRACT_01,
 *     LLRQ_LIBM_POWL_X86_64_FAST_EXTRACT_03,
 *     LLRQ_LIBM_POWL_X86_64_FAST_EXTRACT_04}
 *
 * @llr
 * - @llrid{LLRQ_LIBM_POWL_X86_64_FAST_EXTRACT_01}: @p fast_extract() shall set
 *   @p{_x.f} to @p x and @p{*e} to @p{(_x.u >> 52) & 0x7ff}.
 *   @traced_from{HLRQ_LIBM_POWL_X86_64_FAST_EXTRACT_01,
 *     HLRQ_LIBM_POWL_X86_64_FAST_EXTRACT_02}
 * - @llrid{LLRQ_LIBM_POWL_X86_64_FAST_EXTRACT_02}: If @p{*e} is then not 0,
 *   @p fast_extract() shall set @p{*m} to @p{(_x.u & (~0ull >> 12)) + (1ull <<
 *   52)}.
 *   @traced_from{HLRQ_LIBM_POWL_X86_64_FAST_EXTRACT_01}
 * - @llrid{LLRQ_LIBM_POWL_X86_64_FAST_EXTRACT_03}: If @p{*e} is then 0,
 *   @p fast_extract() shall set @p{*m} to @p{_x.u & (~0ull >> 12)}.
 *   @traced_from{HLRQ_LIBM_POWL_X86_64_FAST_EXTRACT_02}
 * - @llrid{LLRQ_LIBM_POWL_X86_64_FAST_EXTRACT_04}: @p fast_extract() shall then
 *   set @p{*e} to @p{*e - 0x3ff}.
 *   @traced_from{HLRQ_LIBM_POWL_X86_64_FAST_EXTRACT_01,
 *     HLRQ_LIBM_POWL_X86_64_FAST_EXTRACT_02}
 *
 * @design
 * 1. Set @p{_x.f} to @p x. @llrref{LLRQ_LIBM_POWL_X86_64_FAST_EXTRACT_01}
 * 2. Set @p{*e} to @p{(_x.u >> 52) & 0x7ff}.
 *    @llrref{LLRQ_LIBM_POWL_X86_64_FAST_EXTRACT_01}
 * 3. If @p{*e} is not equal to @p 0:
 *    @llrref{LLRQ_LIBM_POWL_X86_64_FAST_EXTRACT_02}
 *    1. Set @p{*m} to @p{(_x.u & (~0ull >> 12)) + (1ull << 52)}.
 * 4. Otherwise: @llrref{LLRQ_LIBM_POWL_X86_64_FAST_EXTRACT_03}
 *    1. Set @p{*m} to @p{_x.u & (~0ull >> 12)}.
 * 5. Set @p{*e} to @p{*e - 0x3ff}.
 *    @llrref{LLRQ_LIBM_POWL_X86_64_FAST_EXTRACT_04}
 *
 * @calls
 * None.
 */
static inline void fast_extract (int64_t *e, uint64_t *m, double x) {
  f64_u _x = {.f = x};

  *e = (_x.u >> 52) & 0x7ff;
  if (*e != 0) {
    *m = (_x.u & (~0ull >> 12)) + (1ull << 52);
  } else {
    *m = _x.u & (~0ull >> 12);
  }
  *e = *e - 0x3ff;
}

/**
 * @funcname qint_fromd
 *
 * @description
 * Converts the double b to the qint64_t number at a, exactly: the significand
 * of b, from fast_extract(), shifted so that the upper bit of hh is set (for a
 * nonzero b), the exponent lowered by the extra shift of a subnormal b, the
 * lower words 0.
 *
 * @params
 * @table
 * @row{a, qint64_t *, [out] Where the number goes.}
 * @row{b, double, [in] The double.}
 * @endtable
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{t, uint32_t, The number of leading zero bits of the significand}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBM_POWL_X86_64_QINT_FROMD_01}: If @p b is a nonzero finite
 *   double, @p qint_fromd() shall store at @p a the value of @p b exactly, its
 *   significand with the upper bit of hh set.
 *   @traced_from{SRQ_LIBM_POW_004}
 *   @traces_to{LLRQ_LIBM_POWL_X86_64_QINT_FROMD_01,
 *     LLRQ_LIBM_POWL_X86_64_QINT_FROMD_02, LLRQ_LIBM_POWL_X86_64_QINT_FROMD_04,
 *     LLRQ_LIBM_POWL_X86_64_QINT_FROMD_05, LLRQ_LIBM_POWL_X86_64_QINT_FROMD_06,
 *     LLRQ_LIBM_POWL_X86_64_QINT_FROMD_07}
 * - @hlrid{HLRQ_LIBM_POWL_X86_64_QINT_FROMD_02}: If @p b is +0 or -0,
 *   @p qint_fromd() shall store at @p a a zero (its four words of significand
 *   0).
 *   @traced_from{SRQ_LIBM_POW_004}
 *   @traces_to{LLRQ_LIBM_POWL_X86_64_QINT_FROMD_01,
 *     LLRQ_LIBM_POWL_X86_64_QINT_FROMD_03, LLRQ_LIBM_POWL_X86_64_QINT_FROMD_04,
 *     LLRQ_LIBM_POWL_X86_64_QINT_FROMD_06, LLRQ_LIBM_POWL_X86_64_QINT_FROMD_07}
 *
 * @llr
 * - @llrid{LLRQ_LIBM_POWL_X86_64_QINT_FROMD_01}: @p qint_fromd() shall call
 *   @p fast_extract() once with @p{&a->ex}, @p{&a->hh} and @p b.
 *   @traced_from{HLRQ_LIBM_POWL_X86_64_QINT_FROMD_01,
 *     HLRQ_LIBM_POWL_X86_64_QINT_FROMD_02}
 * - @llrid{LLRQ_LIBM_POWL_X86_64_QINT_FROMD_02}: If @p{a->hh} is then not 0,
 *   @p qint_fromd() shall set @p t to the number of its leading zero bits
 *   (@p{__builtin_clzll (a->hh)}).
 *   @traced_from{HLRQ_LIBM_POWL_X86_64_QINT_FROMD_01}
 * - @llrid{LLRQ_LIBM_POWL_X86_64_QINT_FROMD_03}: If @p{a->hh} is then 0,
 *   @p qint_fromd() shall set @p t to 0.
 *   @traced_from{HLRQ_LIBM_POWL_X86_64_QINT_FROMD_02}
 * - @llrid{LLRQ_LIBM_POWL_X86_64_QINT_FROMD_04}: @p qint_fromd() shall set
 *   @p{a->sgn} to 1 if @p b is less than 0.0, and to 0 if it is not.
 *   @traced_from{HLRQ_LIBM_POWL_X86_64_QINT_FROMD_01,
 *     HLRQ_LIBM_POWL_X86_64_QINT_FROMD_02}
 * - @llrid{LLRQ_LIBM_POWL_X86_64_QINT_FROMD_05}: If @p t is greater than 11,
 *   @p qint_fromd() shall set @p{a->ex} to @p{a->ex - (t - 12)}.
 *   @traced_from{HLRQ_LIBM_POWL_X86_64_QINT_FROMD_01}
 * - @llrid{LLRQ_LIBM_POWL_X86_64_QINT_FROMD_06}: If @p t is not greater than
 *   11, @p qint_fromd() shall leave @p{a->ex} as it is.
 *   @traced_from{HLRQ_LIBM_POWL_X86_64_QINT_FROMD_01,
 *     HLRQ_LIBM_POWL_X86_64_QINT_FROMD_02}
 * - @llrid{LLRQ_LIBM_POWL_X86_64_QINT_FROMD_07}: @p qint_fromd() shall then set
 *   @p{a->hh} to @p{a->hh << t} and @p{a->lh}, @p{a->hl} and @p{a->ll} to 0.
 *   @traced_from{HLRQ_LIBM_POWL_X86_64_QINT_FROMD_01,
 *     HLRQ_LIBM_POWL_X86_64_QINT_FROMD_02}
 *
 * @design
 * 1. Call @p fast_extract() with the arguments @p{&a->ex}, @p{&a->hh} and @p b.
 *    @llrref{LLRQ_LIBM_POWL_X86_64_QINT_FROMD_01}
 * 2. If @p{a->hh} is not equal to @p 0:
 *    @llrref{LLRQ_LIBM_POWL_X86_64_QINT_FROMD_02}
 *    1. Set @p t to @p{__builtin_clzll (a->hh)}.
 * 3. Otherwise: @llrref{LLRQ_LIBM_POWL_X86_64_QINT_FROMD_03}
 *    1. Set @p t to @p 0.
 * 4. Set @p{a->sgn} to @p 1 if @p b is less than @p{0.0}, and to @p 0 if it is
 *    not. @llrref{LLRQ_LIBM_POWL_X86_64_QINT_FROMD_04}
 * 5. If @p t is greater than @p 11:
 *    @llrref{LLRQ_LIBM_POWL_X86_64_QINT_FROMD_05},
 *    @llrref{LLRQ_LIBM_POWL_X86_64_QINT_FROMD_06}
 *    1. Set @p{a->ex} to @p{a->ex - (t - 12)}.
 *       @llrref{LLRQ_LIBM_POWL_X86_64_QINT_FROMD_05}
 * 6. Set @p{a->hh} to @p{a->hh << t}.
 *    @llrref{LLRQ_LIBM_POWL_X86_64_QINT_FROMD_07}
 * 7. Set @p{a->lh} to @p 0. @llrref{LLRQ_LIBM_POWL_X86_64_QINT_FROMD_07}
 * 8. Set @p{a->hl} to @p 0. @llrref{LLRQ_LIBM_POWL_X86_64_QINT_FROMD_07}
 * 9. Set @p{a->ll} to @p 0. @llrref{LLRQ_LIBM_POWL_X86_64_QINT_FROMD_07}
 *
 * @calls
 * - fast_extract()
 */
static inline void qint_fromd (qint64_t *a, double b) {
  fast_extract (&a->ex, &a->hh, b);

  /* |b| = 2^(ex-52)*hi */

  uint32_t t;

  if (a->hh != 0) {
    t = __builtin_clzll (a->hh);
  } else {
    t = 0;
  }

  a->sgn = b < 0.0;
  if (t > 11) {
    a->ex = a->ex - (t - 12);
  }
  a->hh = a->hh << t;
  a->lh = 0;
  a->hl = 0;
  a->ll = 0;
  /* b = 2^ex*hh/2^64 where 1 <= hh/2^63 < 2 */
}

/**
 * @funcname qint_fromld
 *
 * @description
 * Converts the nonzero long double x to the qint64_t number at a, exactly: its
 * sign, its unbiased exponent and its significand, shifted so that the upper
 * bit of hh is set (a subnormal x has its exponent lowered by the shift), the
 * lower words 0.
 *
 * @params
 * @table
 * @row{a, qint64_t *, [out] Where the number goes.}
 * @row{x, long double, [in] The long double, finite and not zero.}
 * @endtable
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{cvt_x, b80u80_t, @p x and its fields}
 * @row{shiftamnt, int, The number of leading zero bits of the significand}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBM_POWL_X86_64_QINT_FROMLD_01}: If @p x is a nonzero finite
 *   long double, @p qint_fromld() shall store at @p a the value of @p x
 *   exactly, its significand with the upper bit of hh set.
 *   @traced_from{SRQ_LIBM_POW_004}
 *   @traces_to{LLRQ_LIBM_POWL_X86_64_QINT_FROMLD_01}
 *
 * @llr
 * - @llrid{LLRQ_LIBM_POWL_X86_64_QINT_FROMLD_01}: @p qint_fromld() shall set
 *   @p{cvt_x.f} to @p x, @p{a->sgn} to @p{cvt_x.e >> 15}, @p{a->ex} to
 *   @p{(cvt_x.e & 0x7fff) - 16383}, @p{a->hh} to @p{cvt_x.m}, @p shiftamnt to
 *   the number of leading zero bits of @p{a->hh} (@p{__builtin_clzll(a->hh)}),
 *   @p{a->hh} to @p{a->hh << shiftamnt}, @p{a->ex} to @p{a->ex - shiftamnt},
 *   and @p{a->hl}, @p{a->lh} and @p{a->ll} to 0.
 *   @traced_from{HLRQ_LIBM_POWL_X86_64_QINT_FROMLD_01}
 *
 * @design
 * 1. Set @p{cvt_x.f} to @p x. @llrref{LLRQ_LIBM_POWL_X86_64_QINT_FROMLD_01}
 * 2. Set @p{a->sgn} to @p{cvt_x.e >> 15}.
 *    @llrref{LLRQ_LIBM_POWL_X86_64_QINT_FROMLD_01}
 * 3. Set @p{a->ex} to @p{(cvt_x.e & 0x7fff) - 16383}.
 *    @llrref{LLRQ_LIBM_POWL_X86_64_QINT_FROMLD_01}
 * 4. Set @p{a->hh} to @p{cvt_x.m}.
 *    @llrref{LLRQ_LIBM_POWL_X86_64_QINT_FROMLD_01}
 * 5. Set @p shiftamnt to @p{__builtin_clzll(a->hh)}.
 *    @llrref{LLRQ_LIBM_POWL_X86_64_QINT_FROMLD_01}
 * 6. Set @p{a->hh} to @p{a->hh << shiftamnt}.
 *    @llrref{LLRQ_LIBM_POWL_X86_64_QINT_FROMLD_01}
 * 7. Set @p{a->ex} to @p{a->ex - shiftamnt}.
 *    @llrref{LLRQ_LIBM_POWL_X86_64_QINT_FROMLD_01}
 * 8. Set @p{a->ll} to @p 0, then @p{a->lh} to @p{a->ll}, then @p{a->hl} to
 *    @p{a->lh}. @llrref{LLRQ_LIBM_POWL_X86_64_QINT_FROMLD_01}
 *
 * @calls
 * None.
 */
static inline void qint_fromld(qint64_t* a, long double x) {
	b80u80_t cvt_x = {.f = x};
	a->sgn = cvt_x.e >> 15;
	a->ex = (cvt_x.e & 0x7fff) - 16383;
	a->hh = cvt_x.m;
	int shiftamnt = __builtin_clzll(a->hh);
	a->hh <<= shiftamnt;
	a->ex -= shiftamnt; // Subnormal handling
	a->hl = a->lh = a->ll = 0;
}

/**
 * @funcname qint_fromdd
 *
 * @description
 * Converts the double-double h + l to the qint64_t number at a: h, unless it is
 * 0 (then l alone, with qint_fromd()), gives the sign, the exponent and the
 * upper 53 bits of the significand; l, unless its exponent field is 0, is added
 * to or taken from the significand, shifted by the difference of the exponents,
 * the result renormalized by one bit when the sum carries and by its leading
 * zeros when the difference changes sign. CORE-MATH notes that h and l are not
 * subnormal, that h is 0 or at least l in magnitude, that their exponents
 * differ by at most 75, and that the conversion is exact when they differ by
 * less than 75 and within 2^-129 of the sum when they differ by 75.
 *
 * @params
 * @table
 * @row{a, qint64_t *, [out] Where the number goes.}
 * @row{h, double, [in] The upper part.}
 * @row{l, double, [in] The lower part.}
 * @endtable
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{u, f64_u, @p h, then @p l, and its 64 bits}
 * @row{ax, uint64_t, The bits of @p h without its sign}
 * @row{bx, uint64_t, The bits of @p l without its sign}
 * @row{exp, int64_t, The exponent of @p h}
 * @row{mantissa, unsigned __int128, The significand of @p h, in the upper bits}
 * @row{de, int, The difference of the exponents of @p h and @p l}
 * @row{mantissa_b, unsigned __int128, The significand of @p l, aligned with
 *   that of @p h}
 * @row{new_mantissa, unsigned __int128, The significand of the sum}
 * @row{shiftamnt, unsigned, The number of leading zero bits of the significand
 *   of the difference (one in each of the two branches that set it)}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBM_POWL_X86_64_QINT_FROMDD_01}: If @p h is +0 or -0,
 *   @p qint_fromdd() shall store at @p a the value of @p l exactly.
 *   @traced_from{SRQ_LIBM_POW_004}
 *   @traces_to{LLRQ_LIBM_POWL_X86_64_QINT_FROMDD_01,
 *     LLRQ_LIBM_POWL_X86_64_QINT_FROMDD_02}
 * - @hlrid{HLRQ_LIBM_POWL_X86_64_QINT_FROMDD_02}: If @p h is a normal double
 *   and @p l is 0 or a normal double of a magnitude not greater than that of
 *   @p h whose exponent is less than that of @p h by less than 75,
 *   @p qint_fromdd() shall store at @p a the sum @p h + @p l exactly.
 *   @traced_from{SRQ_LIBM_POW_004}
 *   @traces_to{LLRQ_LIBM_POWL_X86_64_QINT_FROMDD_01,
 *     LLRQ_LIBM_POWL_X86_64_QINT_FROMDD_03,
 *     LLRQ_LIBM_POWL_X86_64_QINT_FROMDD_04,
 *     LLRQ_LIBM_POWL_X86_64_QINT_FROMDD_05,
 *     LLRQ_LIBM_POWL_X86_64_QINT_FROMDD_06,
 *     LLRQ_LIBM_POWL_X86_64_QINT_FROMDD_07,
 *     LLRQ_LIBM_POWL_X86_64_QINT_FROMDD_08,
 *     LLRQ_LIBM_POWL_X86_64_QINT_FROMDD_09,
 *     LLRQ_LIBM_POWL_X86_64_QINT_FROMDD_10,
 *     LLRQ_LIBM_POWL_X86_64_QINT_FROMDD_11}
 * - @hlrid{HLRQ_LIBM_POWL_X86_64_QINT_FROMDD_03}: If @p h is a normal double
 *   and @p l a normal double whose exponent is less than that of @p h by 75,
 *   @p qint_fromdd() shall store at @p a the sum @p h + @p l within 2 raised to
 *   the power -129 of its magnitude.
 *   @traced_from{SRQ_LIBM_POW_004}
 *   @traces_to{LLRQ_LIBM_POWL_X86_64_QINT_FROMDD_01,
 *     LLRQ_LIBM_POWL_X86_64_QINT_FROMDD_03,
 *     LLRQ_LIBM_POWL_X86_64_QINT_FROMDD_04,
 *     LLRQ_LIBM_POWL_X86_64_QINT_FROMDD_05,
 *     LLRQ_LIBM_POWL_X86_64_QINT_FROMDD_09,
 *     LLRQ_LIBM_POWL_X86_64_QINT_FROMDD_10,
 *     LLRQ_LIBM_POWL_X86_64_QINT_FROMDD_11}
 *
 * @llr
 * - @llrid{LLRQ_LIBM_POWL_X86_64_QINT_FROMDD_01}: @p qint_fromdd() shall set
 *   @p{u.f} to @p h, @p{a->sgn} to @p{u.u >> 63}, @p{a->rl} to 0, @p ax to
 *   @p{u.u & (-1ll ^ (1ull << 63))}, @p{u.f} to @p l and @p bx to @p{u.u &
 *   (-1ll ^ (1ull << 63))}.
 *   @traced_from{HLRQ_LIBM_POWL_X86_64_QINT_FROMDD_01,
 *     HLRQ_LIBM_POWL_X86_64_QINT_FROMDD_02,
 *     HLRQ_LIBM_POWL_X86_64_QINT_FROMDD_03}
 * - @llrid{LLRQ_LIBM_POWL_X86_64_QINT_FROMDD_02}: If @p ax is 0,
 *   @p qint_fromdd() shall call @p qint_fromd() once with @p a and @p l, and
 *   return.
 *   @traced_from{HLRQ_LIBM_POWL_X86_64_QINT_FROMDD_01}
 * - @llrid{LLRQ_LIBM_POWL_X86_64_QINT_FROMDD_03}: If @p ax is not 0,
 *   @p qint_fromdd() shall set @p exp to @p{(ax >> 52) - 1023}, @p{a->ex} to
 *   @p exp, @p mantissa to @p{(1ull << 63) | (ax << 11)} shifted left by 64
 *   bits and @p{a->rh} to @p mantissa.
 *   @traced_from{HLRQ_LIBM_POWL_X86_64_QINT_FROMDD_02,
 *     HLRQ_LIBM_POWL_X86_64_QINT_FROMDD_03}
 * - @llrid{LLRQ_LIBM_POWL_X86_64_QINT_FROMDD_04}: If and only if @p ax is not 0
 *   and @p{bx >> 52} is not 0, @p qint_fromdd() shall then set @p de to
 *   @p{(ax >> 52) - (bx >> 52)} and @p mantissa_b to @p{(1ull << 52) | (bx &
 *   ((1ull << 52) - 1))} shifted left by @p{75 - de} bits.
 *   @traced_from{HLRQ_LIBM_POWL_X86_64_QINT_FROMDD_02,
 *     HLRQ_LIBM_POWL_X86_64_QINT_FROMDD_03}
 * - @llrid{LLRQ_LIBM_POWL_X86_64_QINT_FROMDD_05}: If @p ax is not 0, @p{bx >>
 *   52} is not 0 and @p{(u.u >> 63) ^ a->sgn} is not 0 (@p h and @p l have
 *   different signs), @p qint_fromdd() shall then set @p new_mantissa to
 *   @p{mantissa - mantissa_b}.
 *   @traced_from{HLRQ_LIBM_POWL_X86_64_QINT_FROMDD_02,
 *     HLRQ_LIBM_POWL_X86_64_QINT_FROMDD_03}
 * - @llrid{LLRQ_LIBM_POWL_X86_64_QINT_FROMDD_06}: If @p ax is not 0, @p{bx >>
 *   52} is not 0, @p h and @p l have different signs and @p new_mantissa is
 *   then greater than @p mantissa, @p qint_fromdd() shall then set @p{a->sgn}
 *   to @p{a->sgn ^ 1} and @p new_mantissa to @p{-new_mantissa}.
 *   @traced_from{HLRQ_LIBM_POWL_X86_64_QINT_FROMDD_02}
 * - @llrid{LLRQ_LIBM_POWL_X86_64_QINT_FROMDD_07}: If @p ax is not 0, @p{bx >>
 *   52} is not 0, @p h and @p l have different signs, @p new_mantissa is
 *   greater than @p mantissa and @p{new_mantissa >> 64} is then not 0,
 *   @p qint_fromdd() shall then set @p shiftamnt to the number of leading zero
 *   bits of @p{new_mantissa >> 64}, @p new_mantissa to @p{new_mantissa <<
 *   shiftamnt} and @p{a->ex} to @p{a->ex - shiftamnt}.
 *   @traced_from{HLRQ_LIBM_POWL_X86_64_QINT_FROMDD_02}
 * - @llrid{LLRQ_LIBM_POWL_X86_64_QINT_FROMDD_08}: If @p ax is not 0, @p{bx >>
 *   52} is not 0, @p h and @p l have different signs, @p new_mantissa is
 *   greater than @p mantissa and @p{new_mantissa >> 64} is then 0,
 *   @p qint_fromdd() shall then set @p shiftamnt to the number of leading zero
 *   bits of @p{(unsigned long long)new_mantissa} plus 64, @p new_mantissa to
 *   @p{new_mantissa << shiftamnt} and @p{a->ex} to @p{a->ex - shiftamnt}.
 *   @traced_from{HLRQ_LIBM_POWL_X86_64_QINT_FROMDD_02}
 * - @llrid{LLRQ_LIBM_POWL_X86_64_QINT_FROMDD_09}: If @p ax is not 0, @p{bx >>
 *   52} is not 0 and @p{(u.u >> 63) ^ a->sgn} is 0 (@p h and @p l have the same
 *   sign), @p qint_fromdd() shall then set @p new_mantissa to @p{mantissa +
 *   mantissa_b}.
 *   @traced_from{HLRQ_LIBM_POWL_X86_64_QINT_FROMDD_02,
 *     HLRQ_LIBM_POWL_X86_64_QINT_FROMDD_03}
 * - @llrid{LLRQ_LIBM_POWL_X86_64_QINT_FROMDD_10}: If @p ax is not 0, @p{bx >>
 *   52} is not 0, @p h and @p l have the same sign and @p new_mantissa is then
 *   less than @p mantissa (the sum carried), @p qint_fromdd() shall then set
 *   @p{a->ex} to @p{a->ex + 1} and @p new_mantissa to @p{new_mantissa >> 1}
 *   with its upper bit, @p{(unsigned __int128)(1) << 127}, set.
 *   @traced_from{HLRQ_LIBM_POWL_X86_64_QINT_FROMDD_02,
 *     HLRQ_LIBM_POWL_X86_64_QINT_FROMDD_03}
 * - @llrid{LLRQ_LIBM_POWL_X86_64_QINT_FROMDD_11}: If @p ax is not 0 and
 *   @p{bx >> 52} is not 0, @p qint_fromdd() shall then set @p{a->rh} to
 *   @p new_mantissa.
 *   @traced_from{HLRQ_LIBM_POWL_X86_64_QINT_FROMDD_02,
 *     HLRQ_LIBM_POWL_X86_64_QINT_FROMDD_03}
 *
 * @design
 * 1. Set @p{u.f} to @p h. @llrref{LLRQ_LIBM_POWL_X86_64_QINT_FROMDD_01}
 * 2. Set @p{a->sgn} to @p{u.u >> 63}.
 *    @llrref{LLRQ_LIBM_POWL_X86_64_QINT_FROMDD_01}
 * 3. Set @p{a->rl} to @p 0. @llrref{LLRQ_LIBM_POWL_X86_64_QINT_FROMDD_01}
 * 4. Set @p ax to @p{u.u & (-1ll ^ (1ull << 63))}.
 *    @llrref{LLRQ_LIBM_POWL_X86_64_QINT_FROMDD_01}
 * 5. Set @p{u.f} to @p l. @llrref{LLRQ_LIBM_POWL_X86_64_QINT_FROMDD_01}
 * 6. Set @p bx to @p{u.u & (-1ll ^ (1ull << 63))}.
 *    @llrref{LLRQ_LIBM_POWL_X86_64_QINT_FROMDD_01}
 * 7. If @p ax is equal to @p 0: @llrref{LLRQ_LIBM_POWL_X86_64_QINT_FROMDD_02}
 *    1. Call @p qint_fromd() with the arguments @p a and @p l.
 *    2. Return.
 * 8. Set @p exp to @p{(ax >> 52) - 1023}.
 *    @llrref{LLRQ_LIBM_POWL_X86_64_QINT_FROMDD_03}
 * 9. Set @p{a->ex} to @p exp. @llrref{LLRQ_LIBM_POWL_X86_64_QINT_FROMDD_03}
 * 10. Set @p mantissa to @p{(1ull << 63) | (ax << 11)}.
 *     @llrref{LLRQ_LIBM_POWL_X86_64_QINT_FROMDD_03}
 * 11. Set @p mantissa to @p{mantissa << 64}.
 *     @llrref{LLRQ_LIBM_POWL_X86_64_QINT_FROMDD_03}
 * 12. Set @p{a->rh} to @p mantissa.
 *     @llrref{LLRQ_LIBM_POWL_X86_64_QINT_FROMDD_03}
 * 13. If @p{bx >> 52} is not equal to @p 0:
 *     @llrref{LLRQ_LIBM_POWL_X86_64_QINT_FROMDD_04},
 *     @llrref{LLRQ_LIBM_POWL_X86_64_QINT_FROMDD_05},
 *     @llrref{LLRQ_LIBM_POWL_X86_64_QINT_FROMDD_06},
 *     @llrref{LLRQ_LIBM_POWL_X86_64_QINT_FROMDD_07},
 *     @llrref{LLRQ_LIBM_POWL_X86_64_QINT_FROMDD_08},
 *     @llrref{LLRQ_LIBM_POWL_X86_64_QINT_FROMDD_09},
 *     @llrref{LLRQ_LIBM_POWL_X86_64_QINT_FROMDD_10},
 *     @llrref{LLRQ_LIBM_POWL_X86_64_QINT_FROMDD_11}
 *     1. Set @p de to @p{(ax >> 52) - (bx >> 52)}.
 *        @llrref{LLRQ_LIBM_POWL_X86_64_QINT_FROMDD_04}
 *     2. Set @p mantissa_b to @p{(1ull << 52) | (bx & ((1ull << 52) - 1))}.
 *        @llrref{LLRQ_LIBM_POWL_X86_64_QINT_FROMDD_04}
 *     3. Set @p mantissa_b to @p{mantissa_b << (75 - de)}.
 *        @llrref{LLRQ_LIBM_POWL_X86_64_QINT_FROMDD_04}
 *     4. If @p{(u.u >> 63) ^ a->sgn} is not equal to @p 0:
 *        @llrref{LLRQ_LIBM_POWL_X86_64_QINT_FROMDD_05},
 *        @llrref{LLRQ_LIBM_POWL_X86_64_QINT_FROMDD_06},
 *        @llrref{LLRQ_LIBM_POWL_X86_64_QINT_FROMDD_07},
 *        @llrref{LLRQ_LIBM_POWL_X86_64_QINT_FROMDD_08}
 *        1. Set @p new_mantissa to @p{mantissa - mantissa_b}.
 *           @llrref{LLRQ_LIBM_POWL_X86_64_QINT_FROMDD_05}
 *        2. If @p new_mantissa is greater than @p mantissa:
 *           @llrref{LLRQ_LIBM_POWL_X86_64_QINT_FROMDD_06},
 *           @llrref{LLRQ_LIBM_POWL_X86_64_QINT_FROMDD_07},
 *           @llrref{LLRQ_LIBM_POWL_X86_64_QINT_FROMDD_08}
 *           1. Set @p{a->sgn} to @p{a->sgn ^ 1}.
 *              @llrref{LLRQ_LIBM_POWL_X86_64_QINT_FROMDD_06}
 *           2. Set @p new_mantissa to @p{-new_mantissa}.
 *              @llrref{LLRQ_LIBM_POWL_X86_64_QINT_FROMDD_06}
 *           3. If @p{new_mantissa >> 64} is not equal to @p 0:
 *              @llrref{LLRQ_LIBM_POWL_X86_64_QINT_FROMDD_07}
 *              1. Set @p shiftamnt to @p{__builtin_clzll((new_mantissa >>
 *                 64))}.
 *              2. Set @p new_mantissa to @p{new_mantissa << shiftamnt}.
 *              3. Set @p{a->ex} to @p{a->ex - shiftamnt}.
 *           4. Otherwise: @llrref{LLRQ_LIBM_POWL_X86_64_QINT_FROMDD_08}
 *              1. Set @p shiftamnt to @p{__builtin_clzll((unsigned long
 *                 long)new_mantissa) + 64}.
 *              2. Set @p new_mantissa to @p{new_mantissa << shiftamnt}.
 *              3. Set @p{a->ex} to @p{a->ex - shiftamnt}.
 *     5. Otherwise: @llrref{LLRQ_LIBM_POWL_X86_64_QINT_FROMDD_09},
 *        @llrref{LLRQ_LIBM_POWL_X86_64_QINT_FROMDD_10}
 *        1. Set @p new_mantissa to @p{mantissa + mantissa_b}.
 *           @llrref{LLRQ_LIBM_POWL_X86_64_QINT_FROMDD_09}
 *        2. If @p new_mantissa is less than @p mantissa:
 *           @llrref{LLRQ_LIBM_POWL_X86_64_QINT_FROMDD_10}
 *           1. Set @p{a->ex} to @p{a->ex + 1}.
 *           2. Set @p new_mantissa to @p{new_mantissa >> 1}.
 *           3. Set @p new_mantissa to @p{new_mantissa | (unsigned __int128)(1)
 *              << 127}.
 *     6. Set @p{a->rh} to @p new_mantissa.
 *        @llrref{LLRQ_LIBM_POWL_X86_64_QINT_FROMDD_11}
 *
 * @calls
 * - qint_fromd()
 */
static inline void qint_fromdd(qint64_t* a, double h, double l) {
	f64_u u = {.f = h};
	a->sgn = u.u >> 63;
	a->rl = 0;

	uint64_t ax = u.u & (-1ll ^ (1ull << 63));
	u.f = l;
	uint64_t bx = u.u & (-1ll ^ (1ull << 63));

	if(__builtin_expect(ax == 0, 0)) {
		qint_fromd(a, l);
		return;
	}

	int64_t exp = (ax >> 52) - 1023;
	a->ex = exp;
	unsigned __int128 mantissa = (1ull << 63) | (ax << 11);
	mantissa <<= 64;
	a->rh = mantissa;

	if(__builtin_expect(bx >> 52 != 0, 1)) { // bx != 0
		int de = (ax >> 52) - (bx >> 52);
		unsigned __int128 mantissa_b = (1ull << 52) |
		    (bx & ((1ull << 52) - 1));
		mantissa_b <<= 75 - de;

		unsigned __int128 new_mantissa;
		if((u.u >> 63) ^ a->sgn) {
			new_mantissa = mantissa - mantissa_b;
			// underflow
			if(__builtin_expect(new_mantissa > mantissa, 0)) {
				a->sgn ^= 1;
				// Positive mantissa
				new_mantissa = -new_mantissa;
				// Renormalize
				if(new_mantissa >> 64) {
					unsigned shiftamnt =
					    __builtin_clzll((
					    new_mantissa >> 64));
					new_mantissa <<= shiftamnt;
					a->ex -= shiftamnt;
				} else {
					unsigned shiftamnt =
					    __builtin_clzll((
					    unsigned long long)new_mantissa) +
					    64;
					new_mantissa <<= shiftamnt;
					a->ex -= shiftamnt;
				}
			}
		} else {
			new_mantissa = mantissa + mantissa_b;
			// overflow
			if(__builtin_expect(new_mantissa < mantissa, 0)) {
				a->ex += 1;
				new_mantissa >>= 1;
	      // If exponent difference is exactly 75, this may contribute 1 ulp
	      // of
	      // error.
				new_mantissa |= (unsigned __int128)(1) << 127;
			}
		}
		a->rh = new_mantissa;
	}
}

/**
 * @funcname qint_fromsi
 *
 * @description
 * Converts the signed integer d to the qint64_t number at a, exactly: 0 for 0,
 * else its sign, its magnitude shifted so that the upper bit of hh is set, and
 * the exponent of its leading bit.
 *
 * @params
 * @table
 * @row{a, qint64_t *, [out] Where the number goes.}
 * @row{d, int32_t, [in] The integer, greater than the least int32_t.}
 * @endtable
 *
 * @globals
 * @table
 * @row{ZERO_Q, const qint64_t, 0, as a qint64_t number}
 * @endtable
 *
 * @locals
 * @table
 * @row{shiftamnt, unsigned, The number of leading zero bits of the magnitude of
 *   @p d}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBM_POWL_X86_64_QINT_FROMSI_01}: If @p d is 0,
 *   @p qint_fromsi() shall store 0 at @p a.
 *   @traced_from{SRQ_LIBM_POW_004}
 *   @traces_to{LLRQ_LIBM_POWL_X86_64_QINT_FROMSI_01}
 * - @hlrid{HLRQ_LIBM_POWL_X86_64_QINT_FROMSI_02}: If @p d is not 0 and greater
 *   than the least int32_t, @p qint_fromsi() shall store at @p a the value of
 *   @p d exactly, its significand with the upper bit of hh set.
 *   @traced_from{SRQ_LIBM_POW_004}
 *   @traces_to{LLRQ_LIBM_POWL_X86_64_QINT_FROMSI_02,
 *     LLRQ_LIBM_POWL_X86_64_QINT_FROMSI_03,
 *     LLRQ_LIBM_POWL_X86_64_QINT_FROMSI_04}
 *
 * @llr
 * - @llrid{LLRQ_LIBM_POWL_X86_64_QINT_FROMSI_01}: If @p d is 0,
 *   @p qint_fromsi() shall call @p cp_qint() once with @p a and @p{&ZERO_Q},
 *   and return.
 *   @traced_from{HLRQ_LIBM_POWL_X86_64_QINT_FROMSI_01}
 * - @llrid{LLRQ_LIBM_POWL_X86_64_QINT_FROMSI_02}: If @p d is not 0,
 *   @p qint_fromsi() shall set @p{a->sgn} to 1 if @p d is less than 0, and to 0
 *   if it is not.
 *   @traced_from{HLRQ_LIBM_POWL_X86_64_QINT_FROMSI_02}
 * - @llrid{LLRQ_LIBM_POWL_X86_64_QINT_FROMSI_03}: If and only if @p d is not 0
 *   and @p{a->sgn} is then not 0, @p qint_fromsi() shall set @p d to @p{-d}.
 *   @traced_from{HLRQ_LIBM_POWL_X86_64_QINT_FROMSI_02}
 * - @llrid{LLRQ_LIBM_POWL_X86_64_QINT_FROMSI_04}: If @p d is not 0,
 *   @p qint_fromsi() shall then set @p shiftamnt to the number of leading zero
 *   bits of @p d (@p{__builtin_clz(d)}), @p{a->hh} to @p{(uint64_t) d << (32 +
 *   shiftamnt)}, @p{a->ex} to @p{31 - shiftamnt}, and @p{a->hl}, @p{a->lh} and
 *   @p{a->ll} to 0.
 *   @traced_from{HLRQ_LIBM_POWL_X86_64_QINT_FROMSI_02}
 *
 * @design
 * 1. If @p d is equal to @p 0: @llrref{LLRQ_LIBM_POWL_X86_64_QINT_FROMSI_01}
 *    1. Call @p cp_qint() with the arguments @p a and @p{&ZERO_Q}.
 *    2. Return.
 * 2. Set @p{a->sgn} to @p 1 if @p d is less than @p 0, and to @p 0 if it is
 *    not. @llrref{LLRQ_LIBM_POWL_X86_64_QINT_FROMSI_02}
 * 3. If @p{a->sgn} is not equal to @p 0:
 *    @llrref{LLRQ_LIBM_POWL_X86_64_QINT_FROMSI_03}
 *    1. Set @p d to @p{-d}.
 * 4. Set @p shiftamnt to @p{__builtin_clz(d)}.
 *    @llrref{LLRQ_LIBM_POWL_X86_64_QINT_FROMSI_04}
 * 5. Set @p{a->hh} to @p{(uint64_t) d << (32 + shiftamnt)}.
 *    @llrref{LLRQ_LIBM_POWL_X86_64_QINT_FROMSI_04}
 * 6. Set @p{a->ex} to @p{31 - shiftamnt}.
 *    @llrref{LLRQ_LIBM_POWL_X86_64_QINT_FROMSI_04}
 * 7. Set @p{a->ll} to @p 0, then @p{a->lh} to @p{a->ll}, then @p{a->hl} to
 *    @p{a->lh}. @llrref{LLRQ_LIBM_POWL_X86_64_QINT_FROMSI_04}
 *
 * @calls
 * - cp_qint()
 */
static inline void qint_fromsi(qint64_t* a, int32_t d) {
	if(__builtin_expect(d == 0, 0)) {
		cp_qint(a, &ZERO_Q);
		return;
	}

	a->sgn = d < 0;
	if(a->sgn) {
		d = -d;
	}
	unsigned shiftamnt = __builtin_clz(d);
	a->hh = (uint64_t) d << (32 + shiftamnt);
	a->ex = 31 - shiftamnt; // If shiftamnt == 31 then a->ex = 0
	a->hl = a->lh = a->ll = 0;
}

/**
 * @funcname qint_subnormalize
 *
 * @description
 * Prepares the qint64_t number at x, the result of the accurate path, for
 * qint_told(): a zero keeps its sign; a number whose exponent is -16383 or
 * less, the range of the subnormal long doubles, is shifted right so that its
 * exponent is -16383 (one less than the true one, so that qint_told() treats it
 * as a normal number), the bits shifted out of ll going to extralow (with the
 * last bit kept, for the directed roundings; CORE-MATH notes an error of at
 * most 2^-255 of |x|); another number is copied with extralow 0. x has an
 * exponent of at least -16447.
 *
 * @params
 * @table
 * @row{a, qint64_t *, [out] Where the number goes.}
 * @row{extralow, uint64_t *, [out] Where the bits shifted out of ll go, with
 *   the weight ll/2^64.}
 * @row{x, const qint64_t *, [in] The number, of exponent at least -16447.}
 * @endtable
 *
 * @globals
 * @table
 * @row{ZERO_Q, const qint64_t, 0, as a qint64_t number}
 * @endtable
 *
 * @locals
 * @table
 * @row{shiftby, int, The number of bits by which the significand is shifted}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBM_POWL_X86_64_QINT_SUBNORMALIZE_01}: If the significand of
 *   @p x is 0, @p qint_subnormalize() shall store at @p a a zero with the sign
 *   of @p x.
 *   @traced_from{SRQ_LIBM_POW_004}
 *   @traces_to{LLRQ_LIBM_POWL_X86_64_QINT_SUBNORMALIZE_01}
 * - @hlrid{HLRQ_LIBM_POWL_X86_64_QINT_SUBNORMALIZE_02}: If the exponent of @p x
 *   is from -16447 to -16383 and its significand is not 0,
 *   @p qint_subnormalize() shall store at @p a the number at @p x with the
 *   exponent -16383 and its significand shifted right by 1 more than -16383
 *   minus its exponent, and at @p extralow the bits shifted out of its lowest
 *   word (with the last of them for a shift of 65), within 2 raised to the
 *   power -255 of its magnitude.
 *   @traced_from{SRQ_LIBM_POW_004}
 *   @traces_to{LLRQ_LIBM_POWL_X86_64_QINT_SUBNORMALIZE_02,
 *     LLRQ_LIBM_POWL_X86_64_QINT_SUBNORMALIZE_03,
 *     LLRQ_LIBM_POWL_X86_64_QINT_SUBNORMALIZE_04}
 * - @hlrid{HLRQ_LIBM_POWL_X86_64_QINT_SUBNORMALIZE_03}: If the exponent of @p x
 *   is greater than -16383 and its significand is not 0, @p qint_subnormalize()
 *   shall store at @p a the number at @p x and 0 at @p extralow.
 *   @traced_from{SRQ_LIBM_POW_004}
 *   @traces_to{LLRQ_LIBM_POWL_X86_64_QINT_SUBNORMALIZE_05}
 *
 * @llr
 * - @llrid{LLRQ_LIBM_POWL_X86_64_QINT_SUBNORMALIZE_01}: If @p{x->hh} is 0,
 *   @p qint_subnormalize() shall call @p cp_qint() once with @p a and
 *   @p{&ZERO_Q}, set @p{a->sgn} to @p{x->sgn}, and return.
 *   @traced_from{HLRQ_LIBM_POWL_X86_64_QINT_SUBNORMALIZE_01}
 * - @llrid{LLRQ_LIBM_POWL_X86_64_QINT_SUBNORMALIZE_02}: If @p{x->hh} is not 0
 *   and @p{x->ex} is not greater than -16383, @p qint_subnormalize() shall set
 *   @p shiftby to @p{-x->ex - 16383 + 1} and @p{a->ex} to -16383.
 *   @traced_from{HLRQ_LIBM_POWL_X86_64_QINT_SUBNORMALIZE_02}
 * - @llrid{LLRQ_LIBM_POWL_X86_64_QINT_SUBNORMALIZE_03}: If @p{x->hh} is not 0,
 *   @p{x->ex} is not greater than -16383 and @p shiftby is at least 64,
 *   @p qint_subnormalize() shall then set @p shiftby to @p{shiftby - 64},
 *   @p{a->hh} to 0, @p{a->hl} to @p{x->hh >> shiftby}, @p{a->lh} to @p{((x->hh
 *   << (63 - shiftby)) << 1) | (x->hl >> shiftby)}, @p{a->ll} to @p{((x->hl <<
 *   (63 - shiftby)) << 1) | (x->lh >> shiftby)}, @p{*extralow} to @p{((x->lh <<
 *   (63 - shiftby)) << 1) | (x->ll >> shiftby) | (x->ll & 1)}, and @p{a->sgn}
 *   to @p{x->sgn}, and return.
 *   @traced_from{HLRQ_LIBM_POWL_X86_64_QINT_SUBNORMALIZE_02}
 * - @llrid{LLRQ_LIBM_POWL_X86_64_QINT_SUBNORMALIZE_04}: If @p{x->hh} is not 0,
 *   @p{x->ex} is not greater than -16383 and @p shiftby is less than 64,
 *   @p qint_subnormalize() shall then set @p{a->hh} to @p{x->hh >> shiftby},
 *   @p{a->hl} to @p{(x->hh << (64 - shiftby)) | (x->hl >> shiftby)}, @p{a->lh}
 *   to @p{(x->hl << (64 - shiftby)) | (x->lh >> shiftby)}, @p{a->ll} to
 *   @p{(x->lh << (64 - shiftby)) | (x->ll >> shiftby)}, @p{*extralow} to
 *   @p{x->ll << (64 - shiftby)} and @p{a->sgn} to @p{x->sgn}, and return.
 *   @traced_from{HLRQ_LIBM_POWL_X86_64_QINT_SUBNORMALIZE_02}
 * - @llrid{LLRQ_LIBM_POWL_X86_64_QINT_SUBNORMALIZE_05}: If @p{x->hh} is not 0
 *   and @p{x->ex} is greater than -16383, @p qint_subnormalize() shall call
 *   @p cp_qint() once with @p a and @p x, and set @p{*extralow} to 0.
 *   @traced_from{HLRQ_LIBM_POWL_X86_64_QINT_SUBNORMALIZE_03}
 *
 * @design
 * 1. If @p{x->hh} is equal to @p 0:
 *    @llrref{LLRQ_LIBM_POWL_X86_64_QINT_SUBNORMALIZE_01}
 *    1. Call @p cp_qint() with the arguments @p a and @p{&ZERO_Q}.
 *    2. Set @p{a->sgn} to @p{x->sgn}.
 *    3. Return.
 * 2. If @p{x->ex} is less than or equal to @p -16383:
 *    @llrref{LLRQ_LIBM_POWL_X86_64_QINT_SUBNORMALIZE_02},
 *    @llrref{LLRQ_LIBM_POWL_X86_64_QINT_SUBNORMALIZE_03},
 *    @llrref{LLRQ_LIBM_POWL_X86_64_QINT_SUBNORMALIZE_04}
 *    1. Set @p shiftby to @p{-x->ex - 16383 + 1}.
 *       @llrref{LLRQ_LIBM_POWL_X86_64_QINT_SUBNORMALIZE_02}
 *    2. Set @p{a->ex} to @p -16383.
 *       @llrref{LLRQ_LIBM_POWL_X86_64_QINT_SUBNORMALIZE_02}
 *    3. If @p shiftby is greater than or equal to @p 64:
 *       @llrref{LLRQ_LIBM_POWL_X86_64_QINT_SUBNORMALIZE_03}
 *       1. Set @p shiftby to @p{shiftby - 64}.
 *       2. Set @p{a->hh} to @p 0.
 *       3. Set @p{a->hl} to @p{x->hh >> shiftby}.
 *       4. Set @p{a->lh} to @p{((x->hh << (63 - shiftby)) << 1) | (x->hl >>
 *          shiftby)}.
 *       5. Set @p{a->ll} to @p{((x->hl << (63 - shiftby)) << 1) | (x->lh >>
 *          shiftby)}.
 *       6. Set @p{*extralow} to @p{((x->lh << (63 - shiftby)) << 1) | (x->ll >>
 *          shiftby) | (x->ll & 1)}.
 *       7. Set @p{a->sgn} to @p{x->sgn}.
 *       8. Return.
 *    4. Set @p{a->hh} to @p{x->hh >> shiftby}.
 *       @llrref{LLRQ_LIBM_POWL_X86_64_QINT_SUBNORMALIZE_04}
 *    5. Set @p{a->hl} to @p{(x->hh << (64 - shiftby)) | (x->hl >> shiftby)}.
 *       @llrref{LLRQ_LIBM_POWL_X86_64_QINT_SUBNORMALIZE_04}
 *    6. Set @p{a->lh} to @p{(x->hl << (64 - shiftby)) | (x->lh >> shiftby)}.
 *       @llrref{LLRQ_LIBM_POWL_X86_64_QINT_SUBNORMALIZE_04}
 *    7. Set @p{a->ll} to @p{(x->lh << (64 - shiftby)) | (x->ll >> shiftby)}.
 *       @llrref{LLRQ_LIBM_POWL_X86_64_QINT_SUBNORMALIZE_04}
 *    8. Set @p{*extralow} to @p{x->ll << (64 - shiftby)}.
 *       @llrref{LLRQ_LIBM_POWL_X86_64_QINT_SUBNORMALIZE_04}
 *    9. Set @p{a->sgn} to @p{x->sgn}.
 *       @llrref{LLRQ_LIBM_POWL_X86_64_QINT_SUBNORMALIZE_04}
 *    10. Return. @llrref{LLRQ_LIBM_POWL_X86_64_QINT_SUBNORMALIZE_04}
 * 3. Call @p cp_qint() with the arguments @p a and @p x.
 *    @llrref{LLRQ_LIBM_POWL_X86_64_QINT_SUBNORMALIZE_05}
 * 4. Set @p{*extralow} to @p 0.
 *    @llrref{LLRQ_LIBM_POWL_X86_64_QINT_SUBNORMALIZE_05}
 *
 * @calls
 * - cp_qint()
 */
static void qint_subnormalize(qint64_t* a, uint64_t* extralow, const qint64_t*
    x) {
	if(__builtin_expect(!x->hh, 0)) {
		cp_qint(a, &ZERO_Q);
		a->sgn = x->sgn;
		return;
	}

	if(__builtin_expect(x->ex <= -16383, 0)) { // subnormal number
		int shiftby = -x->ex - 16383 + 1; // 1 <= shiftby <= 65
		/* Put in a->ex the real exponent shifted by one
		   (it should be -16382), so that qint_told() does not have to
		   distinguish between normal and subnormal numbers. */
		a->ex = -16383;
		if(__builtin_expect(shiftby >= 64, 0)) { // shiftby = 64 or 65
			shiftby -= 64; // now shiftby = 0 or 1
			a->hh = 0;
			a->hl = x->hh >> shiftby;
			a->lh = ((x->hh << (63 - shiftby)) << 1) |
			    (x->hl >> shiftby);
			a->ll = ((x->hl << (63 - shiftby)) << 1) |
			    (x->lh >> shiftby);
			*extralow = ((x->lh << (63 - shiftby)) << 1) | (x->ll >>
			shiftby) | (x->ll & 1);
			// If shiftby = 0, the last part does nothing. If
			// shiftby = 1 it ensures
			// that we can correctly compute directed roundings. In
			// any case, since
			// we lose a bit, this introduces error 2^-255|x|.
			a->sgn = x->sgn;

			return;
		}

		// Here 1 <= shiftby < 64
		a->hh = x->hh >> shiftby;
		a->hl = (x->hh << (64 - shiftby)) | (x->hl >> shiftby);
		a->lh = (x->hl << (64 - shiftby)) | (x->lh >> shiftby);
		a->ll = (x->lh << (64 - shiftby)) | (x->ll >> shiftby);
		*extralow = x->ll << (64 - shiftby);
		a->sgn = x->sgn;

		return;
	}
	cp_qint(a, x);
	*extralow = 0;
}

/**
 * @funcname qint_told
 *
 * @description
 * Rounds the qint64_t number at a, prepared by qint_subnormalize() (exponent at
 * least -16383, extralow the bits below ll), to a long double in the rounding
 * direction rm, with the sign given by invert, and tells whether the rounding
 * may be wrong: hh is rounded (to nearest with ties to even, or away from zero
 * for the direction that goes away from zero), a carry out of hh renormalized,
 * the smallest normal exponent restored (-16382) for a subnormal number that
 * rounds up to it, and the long double built from hh and the exponent; then the
 * distance d of the rest to the rounding boundary is compared with the error
 * bound of the accurate path (2^-234.861 of the result, as eps, from hh), *hard
 * being set when d is within it (the rounding test d + eps < 2*eps on 192
 * bits); an exponent of 16384 or more gives an infinity, which overflows.
 *
 * @params
 * @table
 * @row{a, qint64_t *, [in,out] The number, rounded in place.}
 * @row{extralow, uint64_t, [in] The bits below @p{a->ll}.}
 * @row{rm, unsigned, [in] The rounding direction (@p{FE_TONEAREST},
 *   @p{FE_UPWARD}, @p{FE_DOWNWARD} or @p{FE_TOWARDZERO}).}
 * @row{invert, bool, [in] True if the result is negative.}
 * @row{hard, bool *, [out] Where true goes if the rounding may be wrong, false
 *   if not.}
 * @endtable
 *
 * @return The number rounded to a long double, or an infinity.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{f, bool, True if the rounding may carry out of hh}
 * @row{v, b80u80_t, The rounded long double}
 * @row{sign_bit, static const int[], 0 and the sign bit of the field e of
 *   b80u80_t, by @p invert}
 * @row{original_hl, uint64_t, @p{a->hl} after the rounding, before its shift}
 * @row{d, unsigned __int128, The distance of the rest to the rounding boundary,
 *   in units of 2^-128 ulp, then 2^-192 ulp}
 * @row{d_extra, uint64_t, The bits of the distance below @p d}
 * @row{eps, unsigned __int128, The error bound, scaled as @p d}
 * @row{eps_extra, uint64_t, The bits of the error bound below @p eps}
 * @row{d_plus_eps_extra, uint64_t, The lower bits of d + eps}
 * @row{d_plus_eps, unsigned __int128, The upper bits of d + eps}
 * @row{eps2_extra, uint64_t, The lower bits of 2*eps}
 * @row{eps2, unsigned __int128, The upper bits of 2*eps}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBM_POWL_X86_64_QINT_TOLD_01}: If the number at @p a rounded
 *   in the direction @p rm has an exponent less than 16384, @p qint_told()
 *   shall return it rounded to a long double in the direction @p rm, negative
 *   if @p invert is true and positive if it is not.
 *   @traced_from{SRQ_LIBM_POW_004}
 *   @traces_to{LLRQ_LIBM_POWL_X86_64_QINT_TOLD_01,
 *     LLRQ_LIBM_POWL_X86_64_QINT_TOLD_02, LLRQ_LIBM_POWL_X86_64_QINT_TOLD_03,
 *     LLRQ_LIBM_POWL_X86_64_QINT_TOLD_04, LLRQ_LIBM_POWL_X86_64_QINT_TOLD_05,
 *     LLRQ_LIBM_POWL_X86_64_QINT_TOLD_06, LLRQ_LIBM_POWL_X86_64_QINT_TOLD_07,
 *     LLRQ_LIBM_POWL_X86_64_QINT_TOLD_18}
 * - @hlrid{HLRQ_LIBM_POWL_X86_64_QINT_TOLD_02}: If the number at @p a rounded
 *   in the direction @p rm has an exponent of 16384 or more, @p qint_told()
 *   shall return -infinity if @p invert is true and +infinity if it is not, and
 *   raise @p{FE_OVERFLOW}.
 *   @traced_from{SRQ_LIBM_POW_004}
 *   @traces_to{LLRQ_LIBM_POWL_X86_64_QINT_TOLD_01,
 *     LLRQ_LIBM_POWL_X86_64_QINT_TOLD_02, LLRQ_LIBM_POWL_X86_64_QINT_TOLD_04,
 *     LLRQ_LIBM_POWL_X86_64_QINT_TOLD_05, LLRQ_LIBM_POWL_X86_64_QINT_TOLD_17}
 * - @hlrid{HLRQ_LIBM_POWL_X86_64_QINT_TOLD_03}: If the distance of the number
 *   at @p a, with @p extralow, to the rounding boundary of @p rm is not greater
 *   than 2 raised to the power -234 of its magnitude (the bound of the accurate
 *   path), @p qint_told() shall store true at @p hard.
 *   @traced_from{SRQ_LIBM_POW_004}
 *   @traces_to{LLRQ_LIBM_POWL_X86_64_QINT_TOLD_08,
 *     LLRQ_LIBM_POWL_X86_64_QINT_TOLD_09, LLRQ_LIBM_POWL_X86_64_QINT_TOLD_11,
 *     LLRQ_LIBM_POWL_X86_64_QINT_TOLD_12, LLRQ_LIBM_POWL_X86_64_QINT_TOLD_13,
 *     LLRQ_LIBM_POWL_X86_64_QINT_TOLD_14, LLRQ_LIBM_POWL_X86_64_QINT_TOLD_15}
 * - @hlrid{HLRQ_LIBM_POWL_X86_64_QINT_TOLD_04}: If the distance of the number
 *   at @p a, with @p extralow, to the rounding boundary of @p rm is greater
 *   than 2 raised to the power -234 of its magnitude, @p qint_told() shall
 *   store false at @p hard.
 *   @traced_from{SRQ_LIBM_POW_004}
 *   @traces_to{LLRQ_LIBM_POWL_X86_64_QINT_TOLD_08,
 *     LLRQ_LIBM_POWL_X86_64_QINT_TOLD_09, LLRQ_LIBM_POWL_X86_64_QINT_TOLD_10,
 *     LLRQ_LIBM_POWL_X86_64_QINT_TOLD_11, LLRQ_LIBM_POWL_X86_64_QINT_TOLD_12,
 *     LLRQ_LIBM_POWL_X86_64_QINT_TOLD_13, LLRQ_LIBM_POWL_X86_64_QINT_TOLD_14,
 *     LLRQ_LIBM_POWL_X86_64_QINT_TOLD_16}
 *
 * @llr
 * - @llrid{LLRQ_LIBM_POWL_X86_64_QINT_TOLD_01}: @p qint_told() shall set @p f
 *   to false.
 *   @traced_from{HLRQ_LIBM_POWL_X86_64_QINT_TOLD_01,
 *     HLRQ_LIBM_POWL_X86_64_QINT_TOLD_02}
 * - @llrid{LLRQ_LIBM_POWL_X86_64_QINT_TOLD_02}: If @p rm is @p{FE_TONEAREST},
 *   @p qint_told() shall set @p{a->hh} to @p{a->hh + (a->hl >> 63)}, @p f to
 *   @p{a->hl >> 63} and @p{a->hl} to @p{a->hl ^ ((uint64_t) 1 << 63)}.
 *   @traced_from{HLRQ_LIBM_POWL_X86_64_QINT_TOLD_01,
 *     HLRQ_LIBM_POWL_X86_64_QINT_TOLD_02}
 * - @llrid{LLRQ_LIBM_POWL_X86_64_QINT_TOLD_03}: If @p rm is @p{FE_TONEAREST},
 *   and @p{a->hl}, @p{a->lh}, @p{a->ll} and @p extralow are then 0 and
 *   @p{a->hh & 1} is not 0 (a tie rounded to odd), @p qint_told() shall then
 *   set @p{a->hh} to @p{a->hh - 1} and @p f to false.
 *   @traced_from{HLRQ_LIBM_POWL_X86_64_QINT_TOLD_01}
 * - @llrid{LLRQ_LIBM_POWL_X86_64_QINT_TOLD_04}: If @p rm is not
 *   @p{FE_TONEAREST}, and either @p rm is @p{FE_UPWARD} and @p invert is false,
 *   or @p rm is @p{FE_DOWNWARD} and @p invert is true, @p qint_told() shall set
 *   @p{a->hh} to @p{a->hh + 1} if @p{a->hl}, @p{a->lh}, @p{a->ll} or
 *   @p extralow is not 0 and to @p{a->hh + 0} if they are 0, and @p f to true.
 *   @traced_from{HLRQ_LIBM_POWL_X86_64_QINT_TOLD_01,
 *     HLRQ_LIBM_POWL_X86_64_QINT_TOLD_02}
 * - @llrid{LLRQ_LIBM_POWL_X86_64_QINT_TOLD_05}: If and only if @p f is then
 *   true and @p{a->hh} is 0 (the rounding carried out of hh), @p qint_told()
 *   shall set @p{a->hh} to @p{(uint64_t) 1 << 63}, @p extralow to
 *   @p{(extralow >> 1) | (a->ll << 63)}, @p{a->ll} to @p{(a->ll >> 1) | (a->lh
 *   << 63)}, @p{a->lh} to @p{(a->lh >> 1) | (a->hl << 63)}, @p{a->hl} to
 *   @p{(a->hl >> 1) | (a->hl & ((uint64_t)1 << 63))} and @p{a->ex} to
 *   @p{a->ex + 1}.
 *   @traced_from{HLRQ_LIBM_POWL_X86_64_QINT_TOLD_01,
 *     HLRQ_LIBM_POWL_X86_64_QINT_TOLD_02}
 * - @llrid{LLRQ_LIBM_POWL_X86_64_QINT_TOLD_06}: If and only if @p{a->hh >> 63}
 *   is then not 0 and @p{a->ex} is -16383, @p qint_told() shall set @p{a->ex}
 *   to -16382.
 *   @traced_from{HLRQ_LIBM_POWL_X86_64_QINT_TOLD_01}
 * - @llrid{LLRQ_LIBM_POWL_X86_64_QINT_TOLD_07}: @p qint_told() shall then set
 *   @p{v.m} to @p{a->hh}, @p{v.e} to @p{a->ex + 16383 + sign_bit[invert]}
 *   (@p sign_bit being @p 0 and @p{1 << 15}) and @p original_hl to @p{a->hl}.
 *   @traced_from{HLRQ_LIBM_POWL_X86_64_QINT_TOLD_01}
 * - @llrid{LLRQ_LIBM_POWL_X86_64_QINT_TOLD_08}: If and only if @p rm is
 *   @p{FE_TONEAREST}, @p qint_told() shall then set @p{a->hl} to @p{(a->hl
 *   << 1) | (a->lh >> 63)}, @p{a->lh} to @p{(a->lh << 1) | (a->ll >> 63)},
 *   @p{a->ll} to @p{(a->ll << 1) | (extralow >> 63)} and @p extralow to
 *   @p{extralow << 1}.
 *   @traced_from{HLRQ_LIBM_POWL_X86_64_QINT_TOLD_03,
 *     HLRQ_LIBM_POWL_X86_64_QINT_TOLD_04}
 * - @llrid{LLRQ_LIBM_POWL_X86_64_QINT_TOLD_09}: @p qint_told() shall then set
 *   @p d to @p{((unsigned __int128) a->hl << 64) + a->lh}.
 *   @traced_from{HLRQ_LIBM_POWL_X86_64_QINT_TOLD_03,
 *     HLRQ_LIBM_POWL_X86_64_QINT_TOLD_04}
 * - @llrid{LLRQ_LIBM_POWL_X86_64_QINT_TOLD_10}: If @p d is not 0 and @p{d + 1}
 *   is not 0, @p qint_told() shall store false at @p hard.
 *   @traced_from{HLRQ_LIBM_POWL_X86_64_QINT_TOLD_04}
 * - @llrid{LLRQ_LIBM_POWL_X86_64_QINT_TOLD_11}: If @p d is 0 or @p{d + 1} is 0,
 *   @p qint_told() shall set @p d to @p{(d << 64) + a->ll}, @p d_extra to
 *   @p extralow, @p eps to @p{((unsigned __int128)(a->hh) << 64) + original_hl}
 *   and @p eps_extra to 0.
 *   @traced_from{HLRQ_LIBM_POWL_X86_64_QINT_TOLD_03,
 *     HLRQ_LIBM_POWL_X86_64_QINT_TOLD_04}
 * - @llrid{LLRQ_LIBM_POWL_X86_64_QINT_TOLD_12}: If @p d is 0 or @p{d + 1} is 0
 *   and @p rm is @p{FE_TONEAREST}, @p qint_told() shall then set @p eps_extra
 *   to @p{(uint64_t)(eps >> (105 - 64))} and @p eps to @p{eps >> 105}.
 *   @traced_from{HLRQ_LIBM_POWL_X86_64_QINT_TOLD_03,
 *     HLRQ_LIBM_POWL_X86_64_QINT_TOLD_04}
 * - @llrid{LLRQ_LIBM_POWL_X86_64_QINT_TOLD_13}: If @p d is 0 or @p{d + 1} is 0
 *   and @p rm is not @p{FE_TONEAREST}, @p qint_told() shall then set
 *   @p eps_extra to @p{(uint64_t) (eps >> (106 - 64))} and @p eps to @p{eps >>
 *   106}.
 *   @traced_from{HLRQ_LIBM_POWL_X86_64_QINT_TOLD_03,
 *     HLRQ_LIBM_POWL_X86_64_QINT_TOLD_04}
 * - @llrid{LLRQ_LIBM_POWL_X86_64_QINT_TOLD_14}: If @p d is 0 or @p{d + 1} is 0,
 *   @p qint_told() shall then set @p eps_extra to @p{eps_extra + 1},
 *   @p d_plus_eps_extra to @p{eps_extra + d_extra}, @p d_plus_eps to @p{d +
 *   eps} plus 1 if @p d_plus_eps_extra is less than @p eps_extra (the carry),
 *   @p eps2_extra to @p{eps_extra << 1} and @p eps2 to @p{(eps << 1) |
 *   (eps_extra >> 63)}.
 *   @traced_from{HLRQ_LIBM_POWL_X86_64_QINT_TOLD_03,
 *     HLRQ_LIBM_POWL_X86_64_QINT_TOLD_04}
 * - @llrid{LLRQ_LIBM_POWL_X86_64_QINT_TOLD_15}: If @p d is 0 or @p{d + 1} is 0,
 *   and either @p d_plus_eps is less than @p eps2, or @p d_plus_eps is @p eps2
 *   and @p d_plus_eps_extra is less than @p eps2_extra, @p qint_told() shall
 *   then store true at @p hard.
 *   @traced_from{HLRQ_LIBM_POWL_X86_64_QINT_TOLD_03}
 * - @llrid{LLRQ_LIBM_POWL_X86_64_QINT_TOLD_16}: If @p d is 0 or @p{d + 1} is 0,
 *   and @p d_plus_eps is not less than @p eps2, and either @p d_plus_eps is not
 *   @p eps2 or @p d_plus_eps_extra is not less than @p eps2_extra,
 *   @p qint_told() shall then store false at @p hard.
 *   @traced_from{HLRQ_LIBM_POWL_X86_64_QINT_TOLD_04}
 * - @llrid{LLRQ_LIBM_POWL_X86_64_QINT_TOLD_17}: If @p{a->ex} is then at least
 *   16384, @p qint_told() shall return @p{-0x1p16383L - 0x1p16383L} if
 *   @p invert is true and @p{0x1p16383L + 0x1p16383L} if it is not.
 *   @traced_from{HLRQ_LIBM_POWL_X86_64_QINT_TOLD_02}
 * - @llrid{LLRQ_LIBM_POWL_X86_64_QINT_TOLD_18}: If @p{a->ex} is then less than
 *   16384, @p qint_told() shall return @p{v.f}.
 *   @traced_from{HLRQ_LIBM_POWL_X86_64_QINT_TOLD_01}
 *
 * @design
 * 1. Set @p f to @p false. @llrref{LLRQ_LIBM_POWL_X86_64_QINT_TOLD_01}
 * 2. If @p rm is equal to @p{FE_TONEAREST}:
 *    @llrref{LLRQ_LIBM_POWL_X86_64_QINT_TOLD_02},
 *    @llrref{LLRQ_LIBM_POWL_X86_64_QINT_TOLD_03}
 *    1. Set @p{a->hh} to @p{a->hh + (a->hl >> 63)}.
 *       @llrref{LLRQ_LIBM_POWL_X86_64_QINT_TOLD_02}
 *    2. Set @p f to @p{a->hl >> 63}.
 *       @llrref{LLRQ_LIBM_POWL_X86_64_QINT_TOLD_02}
 *    3. Set @p{a->hl} to @p{a->hl ^ ((uint64_t) 1 << 63)}.
 *       @llrref{LLRQ_LIBM_POWL_X86_64_QINT_TOLD_02}
 *    4. If @p{a->hl} is equal to @p 0, @p{a->lh} is equal to @p 0, @p{a->ll} is
 *       equal to @p 0, @p extralow is equal to @p 0 and @p{a->hh & 1} is not
 *       equal to @p 0: @llrref{LLRQ_LIBM_POWL_X86_64_QINT_TOLD_03}
 *       1. Set @p{a->hh} to @p{a->hh - 1}.
 *       2. Set @p f to @p false.
 * 3. Otherwise, if @p rm is equal to @p{FE_UPWARD} and @p invert is false, or
 *    @p rm is equal to @p{FE_DOWNWARD} and @p invert is true:
 *    @llrref{LLRQ_LIBM_POWL_X86_64_QINT_TOLD_04}
 *    1. Set @p{a->hh} to @p{a->hh + 1} if @p{a->hl}, @p{a->lh}, @p{a->ll} or
 *       @p extralow is not equal to @p 0, and to @p{a->hh + 0} if not.
 *    2. Set @p f to @p true.
 * 4. If @p f is true and @p{a->hh} is equal to @p 0:
 *    @llrref{LLRQ_LIBM_POWL_X86_64_QINT_TOLD_05}
 *    1. Set @p{a->hh} to @p{(uint64_t) 1 << 63}.
 *    2. Set @p extralow to @p{(extralow >> 1) | (a->ll << 63)}.
 *    3. Set @p{a->ll} to @p{(a->ll >> 1) | (a->lh << 63)}.
 *    4. Set @p{a->lh} to @p{(a->lh >> 1) | (a->hl << 63)}.
 *    5. Set @p{a->hl} to @p{(a->hl >> 1) | (a->hl & ((uint64_t)1 << 63))}.
 *    6. Set @p{a->ex} to @p{a->ex + 1}.
 * 5. If @p{a->hh >> 63} is not equal to @p 0 and @p{a->ex} is equal to
 *    @p -16383: @llrref{LLRQ_LIBM_POWL_X86_64_QINT_TOLD_06}
 *    1. Set @p{a->ex} to @p -16382.
 * 6. Set @p{v.m} to @p{a->hh}. @llrref{LLRQ_LIBM_POWL_X86_64_QINT_TOLD_07}
 * 7. Set @p{v.e} to @p{a->ex + 16383}.
 *    @llrref{LLRQ_LIBM_POWL_X86_64_QINT_TOLD_07}
 * 8. Set @p{v.e} to @p{v.e + sign_bit[invert]}.
 *    @llrref{LLRQ_LIBM_POWL_X86_64_QINT_TOLD_07}
 * 9. Set @p original_hl to @p{a->hl}.
 *    @llrref{LLRQ_LIBM_POWL_X86_64_QINT_TOLD_07}
 * 10. If @p rm is equal to @p{FE_TONEAREST}:
 *     @llrref{LLRQ_LIBM_POWL_X86_64_QINT_TOLD_08}
 *     1. Set @p{a->hl} to @p{(a->hl << 1) | (a->lh >> 63)}.
 *     2. Set @p{a->lh} to @p{(a->lh << 1) | (a->ll >> 63)}.
 *     3. Set @p{a->ll} to @p{(a->ll << 1) | (extralow >> 63)}.
 *     4. Set @p extralow to @p{extralow << 1}.
 * 11. Set @p d to @p{((unsigned __int128) a->hl << 64) + a->lh}.
 *     @llrref{LLRQ_LIBM_POWL_X86_64_QINT_TOLD_09}
 * 12. If @p d is not equal to @p 0 and @p{d + 1} is not equal to @p 0:
 *     @llrref{LLRQ_LIBM_POWL_X86_64_QINT_TOLD_10}
 *     1. Set @p{*hard} to @p false.
 * 13. Otherwise: @llrref{LLRQ_LIBM_POWL_X86_64_QINT_TOLD_11},
 *     @llrref{LLRQ_LIBM_POWL_X86_64_QINT_TOLD_12},
 *     @llrref{LLRQ_LIBM_POWL_X86_64_QINT_TOLD_13},
 *     @llrref{LLRQ_LIBM_POWL_X86_64_QINT_TOLD_14},
 *     @llrref{LLRQ_LIBM_POWL_X86_64_QINT_TOLD_15},
 *     @llrref{LLRQ_LIBM_POWL_X86_64_QINT_TOLD_16}
 *     1. Set @p d to @p{(d << 64) + a->ll}.
 *        @llrref{LLRQ_LIBM_POWL_X86_64_QINT_TOLD_11}
 *     2. Set @p d_extra to @p extralow.
 *        @llrref{LLRQ_LIBM_POWL_X86_64_QINT_TOLD_11}
 *     3. Set @p eps to @p{((unsigned __int128)(a->hh) << 64) + original_hl}.
 *        @llrref{LLRQ_LIBM_POWL_X86_64_QINT_TOLD_11}
 *     4. Set @p eps_extra to @p 0. @llrref{LLRQ_LIBM_POWL_X86_64_QINT_TOLD_11}
 *     5. If @p rm is equal to @p{FE_TONEAREST}:
 *        @llrref{LLRQ_LIBM_POWL_X86_64_QINT_TOLD_12}
 *        1. Set @p eps_extra to @p{(uint64_t)(eps >> (105 - 64))}.
 *        2. Set @p eps to @p{eps >> 105}.
 *     6. Otherwise: @llrref{LLRQ_LIBM_POWL_X86_64_QINT_TOLD_13}
 *        1. Set @p eps_extra to @p{(uint64_t) (eps >> (106 - 64))}.
 *        2. Set @p eps to @p{eps >> 106}.
 *     7. Set @p eps_extra to @p{eps_extra + 1}.
 *        @llrref{LLRQ_LIBM_POWL_X86_64_QINT_TOLD_14}
 *     8. Set @p d_plus_eps_extra to @p{eps_extra + d_extra}.
 *        @llrref{LLRQ_LIBM_POWL_X86_64_QINT_TOLD_14}
 *     9. Set @p d_plus_eps to @p{d + eps}.
 *        @llrref{LLRQ_LIBM_POWL_X86_64_QINT_TOLD_14}
 *     10. If @p d_plus_eps_extra is less than @p eps_extra:
 *         @llrref{LLRQ_LIBM_POWL_X86_64_QINT_TOLD_14}
 *         1. Set @p d_plus_eps to @p{d_plus_eps + 1}.
 *     11. Set @p eps2_extra to @p{eps_extra << 1}.
 *         @llrref{LLRQ_LIBM_POWL_X86_64_QINT_TOLD_14}
 *     12. Set @p eps2 to @p{(eps << 1) | (eps_extra >> 63)}.
 *         @llrref{LLRQ_LIBM_POWL_X86_64_QINT_TOLD_14}
 *     13. Set @p{*hard} to @p true if @p d_plus_eps is less than @p eps2, or
 *         @p d_plus_eps is equal to @p eps2 and @p d_plus_eps_extra is less
 *         than @p eps2_extra, and to @p false if not.
 *         @llrref{LLRQ_LIBM_POWL_X86_64_QINT_TOLD_15},
 *         @llrref{LLRQ_LIBM_POWL_X86_64_QINT_TOLD_16}
 * 14. If @p{a->ex} is greater than or equal to @p 16384:
 *     @llrref{LLRQ_LIBM_POWL_X86_64_QINT_TOLD_17}
 *     1. If @p invert is true:
 *        1. Return @p{-0x1p16383L - 0x1p16383L}.
 *     2. Otherwise:
 *        1. Return @p{0x1p16383L + 0x1p16383L}.
 * 15. Return @p{v.f}. @llrref{LLRQ_LIBM_POWL_X86_64_QINT_TOLD_18}
 *
 * @calls
 * None.
 */
static long double qint_told(qint64_t* a, uint64_t extralow,
                      unsigned rm, bool invert, bool* hard) {
	bool f = false; // true iff overflow is possible
	if(rm == FE_TONEAREST) {
		a->hh += a->hl >> 63;
		f = a->hl >> 63; // round bit
		a->hl ^= (uint64_t) 1 << 63;
		if(a->hl == 0 && a->lh == 0 && a->ll == 0 && extralow == 0 &&
		    (a->hh & 1)) {
			// We were on the rounding boundary and rounded away
			// instead of to zero
			a->hh -= 1;
			f = false;
		}
	} else if((rm == FE_UPWARD && !invert) ||
	    (rm == FE_DOWNWARD && invert)) {
		// The special handling of extralow described above ensures this
		// is
		// correct in all cases.
		a->hh += a->hl || a->lh || a->ll || extralow;
		f = true;
	}

	// Note that hl || lh || ll holds the distance from the rounding
	// boundary, with same sign as hh

	if(__builtin_expect(f && (a->hh == 0), 0)) { // overflow
			a->hh = (uint64_t) 1 << 63;
			extralow = (extralow >> 1) | (a->ll << 63);
			a->ll = (a->ll >> 1) | (a->lh << 63);
			a->lh = (a->lh >> 1) | (a->hl << 63);
			// Sign extend
			a->hl = (a->hl >> 1) | (a->hl & ((uint64_t)1 << 63));
			a->ex++;
	}

	/* If we "overflowed" here, we are back to the smallest normal number.
	Undo
	   the exponent shift by 1 which was done by qint_subnormalize()
	   to correctly encode this smallest normal number
	*/
	if(__builtin_expect((a->hh >> 63) && a->ex == -16383, 0)) {
		a->ex = -16382;
	}

	b80u80_t v;
	v.m = a->hh;         // significand
	v.e = a->ex + 16383; // biased exponent
	static const int sign_bit[] = {0, 1 << 15};
	v.e += sign_bit[invert];

	uint64_t original_hl = a->hl;
	if(rm == FE_TONEAREST) {
		/* We shift the rounding part, so that for rm==FE_TONEAREST, it
		   represents the cfrac of the distance to the closest rounding
		   boundary
		   (midpoint OR exact).
		   The following arguments assume that we are in a directed
		   rounding mode.
		   They still hold for rm==FE_TONEAREST because then we shift
		   left a's
		   rounding part AND epsilon. (So the net effect is only a
		   wraparound at the
		   midpoint).
		*/
		a->hl = (a->hl << 1) | (a->lh >> 63);
		a->lh = (a->lh << 1) | (a->ll >> 63);
		a->ll = (a->ll << 1) | (extralow >> 63);
		extralow = extralow << 1;
	}

	/* cfrac(d/2^128) is the signed distance to the rounding boundary,
	   in terms of ulp(v), with error less than 1/2^-128, where cfrac()
	   is the centered fractional part. */
	unsigned __int128 d = ((unsigned __int128) a->hl << 64) + a->lh;

	/* The relative error is bounded by 2^-234.861 (see analysis of
	   cr_powl in powl.c) thus by 2^(64-234.861) = 2^-170.861 ulp(v).
	   Therefore, if d != 0 and d != -1, then the rounding test must pass
	   because this implies that the distance to the rounding boundary is
	   at least (1-2^-128)/2^128 ulp > 2^-170.861 ulp for a normal result.
	   If we are in the denormal range, d has even more relative weight
	   and this stays true.
	*/
	if(__builtin_expect(d != 0 && d + 1 != 0, 1)) {
		*hard = false;
	} else {
		/* d||d_extra holds the 192 low bits of the fractional part. The
		higher
		   bits are all 0 or all 1.
		*/
		d = (d << 64) + a->ll;
		uint64_t d_extra = extralow;

	  /* cfrac(d/2^128)/2^64 is the signed distance to the rounding
	     boundary, in terms of ulp(v) */
		unsigned __int128 eps = ((unsigned __int128)(a->hh) << 64) +
		    original_hl;
		uint64_t eps_extra = 0;

		/* Not counting the lower limbs, the error bound is
		   2^-234.861*|v| <= 2^-234.861 * hh * ulp(v),
		   where hh is interpreted as a 64-bit integer.
		   To align with d, which is the signed distance in terms of
		   2^-192 ulp(v), we have multiply by 2^192 and divide by
		   ulp(v):
		   2^192 * 2^-234.861 * hh = 2^-42.861 * hh,
		   where hh is interpreted as a 64-bit integer.
		   In terms of eps which is a 128-bit integer this yields:
		   2^-64 * 2^-42.861 * eps < 2^-106 * eps
		   We scale accordingly.
		*/

		/* If rm==FE_TONEAREST, because of the wraparound behavior we
		introduced,
		   we only shift by 105 bits.
		*/
		if(rm == FE_TONEAREST) {
			eps_extra = (uint64_t)(eps >> (105 - 64));
			eps >>= 105;
		} else {
			eps_extra = (uint64_t) (eps >> (106 - 64));
			eps >>= 106;
		}

		eps_extra += 1; // Make sure we over-approximate eps.

		/* The scaling introduces an error at most 1 lsb of eps_extra.
		   Assume we are in a directed rounding mode.
		   We know that initially a's MSB is at most at position 65
		   counting
		   from the highest bit of the mantissa. Therefore 1 lsb of
		   eps_extra
		   has relative weight 2^(-255 - 64 + 65) = 2^-254.

		   Failure of the rounding test therefore implies that
		   |z - r| <= (2^-234 + 2^-254)|z|.

		   If rm==FE_TONEAREST, the same bound applies by noticing that
		   given our
		   scalings, we introduced a relative error half that of the
		   directed case.
		*/

		/* Implements the usual rounding test d + eps <= 2*eps on 192
		bits */
		uint64_t d_plus_eps_extra = eps_extra + d_extra; 
		unsigned __int128 d_plus_eps = d + eps;
		if (d_plus_eps_extra < eps_extra) {
			d_plus_eps++; // carry in eps_extra + d_extra
		}

		uint64_t eps2_extra = eps_extra << 1;
		unsigned __int128 eps2 = (eps << 1) | (eps_extra >> 63);
		// eps2 + eps2_extra/2^64 = 2*(eps + eps_extra/2^64)

		*hard = (d_plus_eps < eps2) ||
		        (d_plus_eps == eps2 && d_plus_eps_extra < eps2_extra);
	}

	if(__builtin_expect(a->ex >= 16384, 0)) {// overflow case
	  if(invert) {
	    return -0x1p16383L - 0x1p16383L;
	  } else {
	    return 0x1p16383L + 0x1p16383L;
	  }
	}
	return v.f;
}

/**
 * @funcname cmpu128
 *
 * @description
 * Compares the unsigned 128-bit integers a and b: 1 if a is greater, 0 if they
 * are equal, -1 if a is less.
 *
 * @params
 * @table
 * @row{a, u128, [in] The first integer.}
 * @row{b, u128, [in] The second integer.}
 * @endtable
 *
 * @return 1, 0 or -1.
 *
 * @globals
 * None.
 *
 * @locals
 * None.
 *
 * @hlr
 * - @hlrid{HLRQ_LIBM_POWL_X86_64_CMPU128_01}: If @p a is greater than @p b,
 *   @p cmpu128() shall return 1.
 *   @traced_from{SRQ_LIBM_POW_004}
 *   @traces_to{LLRQ_LIBM_POWL_X86_64_CMPU128_01}
 * - @hlrid{HLRQ_LIBM_POWL_X86_64_CMPU128_02}: If @p a is equal to @p b,
 *   @p cmpu128() shall return 0.
 *   @traced_from{SRQ_LIBM_POW_004}
 *   @traces_to{LLRQ_LIBM_POWL_X86_64_CMPU128_01}
 * - @hlrid{HLRQ_LIBM_POWL_X86_64_CMPU128_03}: If @p a is less than @p b,
 *   @p cmpu128() shall return -1.
 *   @traced_from{SRQ_LIBM_POW_004}
 *   @traces_to{LLRQ_LIBM_POWL_X86_64_CMPU128_01}
 *
 * @llr
 * - @llrid{LLRQ_LIBM_POWL_X86_64_CMPU128_01}: @p cmpu128() shall return @p{(a >
 *   b) - (a < b)}.
 *   @traced_from{HLRQ_LIBM_POWL_X86_64_CMPU128_01,
 *     HLRQ_LIBM_POWL_X86_64_CMPU128_02, HLRQ_LIBM_POWL_X86_64_CMPU128_03}
 *
 * @design
 * 1. Return @p{(a > b) - (a < b)}. @llrref{LLRQ_LIBM_POWL_X86_64_CMPU128_01}
 *
 * @calls
 * None.
 */
static inline int cmpu128 (u128 a, u128 b) { return (a > b) - (a < b); }

/**
 * @funcname cmp_qint
 *
 * @description
 * Compares the absolute values of the normalized qint64_t numbers at a and b: 1
 * if |a| is greater, 0 if they are equal, -1 if |a| is less (the exponents
 * first, then the significands).
 *
 * @params
 * @table
 * @row{a, const qint64_t *, [in] The first number.}
 * @row{b, const qint64_t *, [in] The second number.}
 * @endtable
 *
 * @return 1, 0 or -1.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{c, signed char, The result of the last comparison}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBM_POWL_X86_64_CMP_QINT_01}: If the absolute value of the
 *   number at @p a is greater than that at @p b, @p cmp_qint() shall return 1.
 *   @traced_from{SRQ_LIBM_POW_004}
 *   @traces_to{LLRQ_LIBM_POWL_X86_64_CMP_QINT_01,
 *     LLRQ_LIBM_POWL_X86_64_CMP_QINT_02, LLRQ_LIBM_POWL_X86_64_CMP_QINT_03}
 * - @hlrid{HLRQ_LIBM_POWL_X86_64_CMP_QINT_02}: If the absolute values of the
 *   numbers at @p a and @p b are equal, @p cmp_qint() shall return 0.
 *   @traced_from{SRQ_LIBM_POW_004}
 *   @traces_to{LLRQ_LIBM_POWL_X86_64_CMP_QINT_01,
 *     LLRQ_LIBM_POWL_X86_64_CMP_QINT_02, LLRQ_LIBM_POWL_X86_64_CMP_QINT_03}
 * - @hlrid{HLRQ_LIBM_POWL_X86_64_CMP_QINT_03}: If the absolute value of the
 *   number at @p a is less than that at @p b, @p cmp_qint() shall return -1.
 *   @traced_from{SRQ_LIBM_POW_004}
 *   @traces_to{LLRQ_LIBM_POWL_X86_64_CMP_QINT_01,
 *     LLRQ_LIBM_POWL_X86_64_CMP_QINT_02, LLRQ_LIBM_POWL_X86_64_CMP_QINT_03}
 *
 * @llr
 * - @llrid{LLRQ_LIBM_POWL_X86_64_CMP_QINT_01}: If @p cmp(), called once with
 *   @p{a->ex} and @p{b->ex}, returns a value other than 0, @p cmp_qint() shall
 *   return it without calling @p cmpu128().
 *   @traced_from{HLRQ_LIBM_POWL_X86_64_CMP_QINT_01,
 *     HLRQ_LIBM_POWL_X86_64_CMP_QINT_02, HLRQ_LIBM_POWL_X86_64_CMP_QINT_03}
 * - @llrid{LLRQ_LIBM_POWL_X86_64_CMP_QINT_02}: If @p cmp() returns 0 and
 *   @p cmpu128(), called with @p{a->rh} and @p{b->rh}, returns a value other
 *   than 0, @p cmp_qint() shall return it, calling @p cmpu128() once.
 *   @traced_from{HLRQ_LIBM_POWL_X86_64_CMP_QINT_01,
 *     HLRQ_LIBM_POWL_X86_64_CMP_QINT_02, HLRQ_LIBM_POWL_X86_64_CMP_QINT_03}
 * - @llrid{LLRQ_LIBM_POWL_X86_64_CMP_QINT_03}: If @p cmp() returns 0 and
 *   @p cmpu128(), called with @p{a->rh} and @p{b->rh}, returns 0, @p cmp_qint()
 *   shall return the result of @p cmpu128() called once with @p{a->rl} and
 *   @p{b->rl}.
 *   @traced_from{HLRQ_LIBM_POWL_X86_64_CMP_QINT_01,
 *     HLRQ_LIBM_POWL_X86_64_CMP_QINT_02, HLRQ_LIBM_POWL_X86_64_CMP_QINT_03}
 *
 * @design
 * 1. Call @p cmp() with the arguments @p{a->ex} and @p{b->ex}, and store the
 *    result in @p c. @llrref{LLRQ_LIBM_POWL_X86_64_CMP_QINT_01},
 *    @llrref{LLRQ_LIBM_POWL_X86_64_CMP_QINT_02},
 *    @llrref{LLRQ_LIBM_POWL_X86_64_CMP_QINT_03}
 * 2. If @p c is equal to @p 0: @llrref{LLRQ_LIBM_POWL_X86_64_CMP_QINT_02},
 *    @llrref{LLRQ_LIBM_POWL_X86_64_CMP_QINT_03}
 *    1. Call @p cmpu128() with the arguments @p{a->rh} and @p{b->rh}, and store
 *       the result in @p c.
 * 3. If @p c is equal to @p 0: @llrref{LLRQ_LIBM_POWL_X86_64_CMP_QINT_03}
 *    1. Call @p cmpu128() with the arguments @p{a->rl} and @p{b->rl}, and store
 *       the result in @p c.
 * 4. Return @p c. @llrref{LLRQ_LIBM_POWL_X86_64_CMP_QINT_01},
 *    @llrref{LLRQ_LIBM_POWL_X86_64_CMP_QINT_02},
 *    @llrref{LLRQ_LIBM_POWL_X86_64_CMP_QINT_03}
 *
 * @calls
 * - cmp()
 * - cmpu128()
 */
static inline signed char cmp_qint(const qint64_t *a, const qint64_t *b) {
  signed char c = cmp(a->ex, b->ex);

  if (c == 0) {
    c = cmpu128(a->rh, b->rh);
  }
  if (c == 0) {
    c = cmpu128(a->rl, b->rl);
  }
  return c;
}

/**
 * @funcname cmp_qint_22
 *
 * @description
 * Compares the absolute values of the normalized qint64_t numbers at a and b by
 * their exponents and the upper two words of their significands (hh and hl): 1
 * if |a| is greater, 0 if they are equal, -1 if |a| is less (the exponents
 * first, then the significands).
 *
 * @params
 * @table
 * @row{a, const qint64_t *, [in] The first number.}
 * @row{b, const qint64_t *, [in] The second number.}
 * @endtable
 *
 * @return 1, 0 or -1.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{c, signed char, The result of the last comparison}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBM_POWL_X86_64_CMP_QINT_22_01}: If the absolute value of the
 *   number at @p a is greater than that at @p b (by their exponents, hh and
 *   hl), @p cmp_qint_22() shall return 1.
 *   @traced_from{SRQ_LIBM_POW_004}
 *   @traces_to{LLRQ_LIBM_POWL_X86_64_CMP_QINT_22_01,
 *     LLRQ_LIBM_POWL_X86_64_CMP_QINT_22_02}
 * - @hlrid{HLRQ_LIBM_POWL_X86_64_CMP_QINT_22_02}: If the absolute values of the
 *   numbers at @p a and @p b are equal (their exponents, hh and hl),
 *   @p cmp_qint_22() shall return 0.
 *   @traced_from{SRQ_LIBM_POW_004}
 *   @traces_to{LLRQ_LIBM_POWL_X86_64_CMP_QINT_22_01,
 *     LLRQ_LIBM_POWL_X86_64_CMP_QINT_22_02}
 * - @hlrid{HLRQ_LIBM_POWL_X86_64_CMP_QINT_22_03}: If the absolute value of the
 *   number at @p a is less than that at @p b (by their exponents, hh and hl),
 *   @p cmp_qint_22() shall return -1.
 *   @traced_from{SRQ_LIBM_POW_004}
 *   @traces_to{LLRQ_LIBM_POWL_X86_64_CMP_QINT_22_01,
 *     LLRQ_LIBM_POWL_X86_64_CMP_QINT_22_02}
 *
 * @llr
 * - @llrid{LLRQ_LIBM_POWL_X86_64_CMP_QINT_22_01}: If @p cmp(), called once with
 *   @p{a->ex} and @p{b->ex}, returns a value other than 0, @p cmp_qint_22()
 *   shall return it without calling @p cmpu128().
 *   @traced_from{HLRQ_LIBM_POWL_X86_64_CMP_QINT_22_01,
 *     HLRQ_LIBM_POWL_X86_64_CMP_QINT_22_02,
 *     HLRQ_LIBM_POWL_X86_64_CMP_QINT_22_03}
 * - @llrid{LLRQ_LIBM_POWL_X86_64_CMP_QINT_22_02}: If @p cmp() returns 0,
 *   @p cmp_qint_22() shall return the result of @p cmpu128(), called once with
 *   @p{a->rh} and @p{b->rh}.
 *   @traced_from{HLRQ_LIBM_POWL_X86_64_CMP_QINT_22_01,
 *     HLRQ_LIBM_POWL_X86_64_CMP_QINT_22_02,
 *     HLRQ_LIBM_POWL_X86_64_CMP_QINT_22_03}
 *
 * @design
 * 1. Call @p cmp() with the arguments @p{a->ex} and @p{b->ex}, and store the
 *    result in @p c. @llrref{LLRQ_LIBM_POWL_X86_64_CMP_QINT_22_01},
 *    @llrref{LLRQ_LIBM_POWL_X86_64_CMP_QINT_22_02}
 * 2. If @p c is equal to @p 0: @llrref{LLRQ_LIBM_POWL_X86_64_CMP_QINT_22_02}
 *    1. Call @p cmpu128() with the arguments @p{a->rh} and @p{b->rh}, and store
 *       the result in @p c.
 * 3. Return @p c. @llrref{LLRQ_LIBM_POWL_X86_64_CMP_QINT_22_01},
 *    @llrref{LLRQ_LIBM_POWL_X86_64_CMP_QINT_22_02}
 *
 * @calls
 * - cmp()
 * - cmpu128()
 */
static inline signed char cmp_qint_22(const qint64_t *a, const qint64_t *b) {
  signed char c = cmp(a->ex, b->ex);

  if (c == 0) {
    c = cmpu128(a->rh, b->rh);
  }
  return c;
}

/**
 * @funcname add_qint
 *
 * @description
 * Adds the qint64_t numbers at a and b and stores the sum at r, within 2 ulp of
 * its 256-bit significand (CORE-MATH): a zero operand gives the other one;
 * equal magnitudes give 0 or twice a; a smaller |a| has the operands exchanged;
 * then b is shifted right by the difference of the exponents and added to or
 * subtracted from a on 256 bits, the result renormalized: a
 * carry shifts it right by one bit, a cancellation shifts a and b left by the
 * leading zeros of the difference and subtracts again, so that the bits of b
 * dropped by the first shift are used. The sum is exact when Sterbenz's lemma
 * applies (opposite signs and |a|/2 <= |b| <= |a|).
 *
 * @params
 * @table
 * @row{r, qint64_t *, [out] Where the sum goes.}
 * @row{a, const qint64_t *, [in] The first number.}
 * @row{b, const qint64_t *, [in] The second number.}
 * @endtable
 *
 * @globals
 * @table
 * @row{ZERO_Q, const qint64_t, 0, as a qint64_t number}
 * @endtable
 *
 * @locals
 * @table
 * @row{greater, const qint64_t *, The number with the greater magnitude, if it
 *   is @p b}
 * @row{ah, u128, The upper half of the significand of @p a}
 * @row{al, u128, The lower half of the significand of @p a}
 * @row{bh, u128, The upper half of the significand of @p b, aligned}
 * @row{bl, u128, The lower half of the significand of @p b, aligned}
 * @row{m_ex, int64_t, The exponent of @p a}
 * @row{k, int64_t, The difference of the exponents of @p a and @p b}
 * @row{sgn, unsigned char, The sign of @p a, that of the sum}
 * @row{ex, uint64_t, The number of leading zero bits of the difference}
 * @row{ch, u128, The upper half of the significand of the sum}
 * @row{cl, u128, The lower half of the significand of the sum}
 * @row{chh, uint64_t, The upper 64 bits of @p ch}
 * @row{clh, uint64_t, The upper 64 bits of @p cl}
 * @row{sh, int, The shift of @p b for the second subtraction: @p{ex - k}}
 * @row{j, int, @p{-sh}, the shift to the right}
 * @row{cy, char, The carry of the addition}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBM_POWL_X86_64_ADD_QINT_01}: If the significand of the number
 *   at @p a is 0, @p add_qint() shall store at @p r the number at @p b.
 *   @traced_from{SRQ_LIBM_POW_004}
 *   @traces_to{LLRQ_LIBM_POWL_X86_64_ADD_QINT_01}
 * - @hlrid{HLRQ_LIBM_POWL_X86_64_ADD_QINT_02}: If the significand of the number
 *   at @p a is not 0 and that of the number at @p b is 0, @p add_qint() shall
 *   store at @p r the number at @p a.
 *   @traced_from{SRQ_LIBM_POW_004}
 *   @traces_to{LLRQ_LIBM_POWL_X86_64_ADD_QINT_02}
 * - @hlrid{HLRQ_LIBM_POWL_X86_64_ADD_QINT_03}: If the numbers at @p a and @p b
 *   have nonzero significands, equal absolute values and different signs,
 *   @p add_qint() shall store 0 at @p r.
 *   @traced_from{SRQ_LIBM_POW_004}
 *   @traces_to{LLRQ_LIBM_POWL_X86_64_ADD_QINT_03}
 * - @hlrid{HLRQ_LIBM_POWL_X86_64_ADD_QINT_04}: If the numbers at @p a and @p b
 *   have nonzero significands, equal absolute values and the same sign,
 *   @p add_qint() shall store at @p r their sum, twice the number at @p a,
 *   exactly.
 *   @traced_from{SRQ_LIBM_POW_004}
 *   @traces_to{LLRQ_LIBM_POWL_X86_64_ADD_QINT_04}
 * - @hlrid{HLRQ_LIBM_POWL_X86_64_ADD_QINT_05}: If the numbers at @p a and @p b
 *   have nonzero significands and different absolute values, @p add_qint()
 *   shall store at @p r their sum, within 2 ulp of its 256-bit significand,
 *   exactly when they have different signs and the smaller magnitude is at
 *   least half the greater.
 *   @traced_from{SRQ_LIBM_POW_004, SRQ_LIBM_GEN_007}
 *   @traces_to{LLRQ_LIBM_POWL_X86_64_ADD_QINT_05,
 *     LLRQ_LIBM_POWL_X86_64_ADD_QINT_06, LLRQ_LIBM_POWL_X86_64_ADD_QINT_07,
 *     LLRQ_LIBM_POWL_X86_64_ADD_QINT_08, LLRQ_LIBM_POWL_X86_64_ADD_QINT_09,
 *     LLRQ_LIBM_POWL_X86_64_ADD_QINT_10, LLRQ_LIBM_POWL_X86_64_ADD_QINT_11,
 *     LLRQ_LIBM_POWL_X86_64_ADD_QINT_12, LLRQ_LIBM_POWL_X86_64_ADD_QINT_13,
 *     LLRQ_LIBM_POWL_X86_64_ADD_QINT_14, LLRQ_LIBM_POWL_X86_64_ADD_QINT_15,
 *     LLRQ_LIBM_POWL_X86_64_ADD_QINT_16, LLRQ_LIBM_POWL_X86_64_ADD_QINT_17,
 *     LLRQ_LIBM_POWL_X86_64_ADD_QINT_18, LLRQ_LIBM_POWL_X86_64_ADD_QINT_19,
 *     LLRQ_LIBM_POWL_X86_64_ADD_QINT_20, LLRQ_LIBM_POWL_X86_64_ADD_QINT_21,
 *     LLRQ_LIBM_POWL_X86_64_ADD_QINT_22, LLRQ_LIBM_POWL_X86_64_ADD_QINT_23,
 *     LLRQ_LIBM_POWL_X86_64_ADD_QINT_24, LLRQ_LIBM_POWL_X86_64_ADD_QINT_25,
 *     LLRQ_LIBM_POWL_X86_64_ADD_QINT_26, LLRQ_LIBM_POWL_X86_64_ADD_QINT_27,
 *     LLRQ_LIBM_POWL_X86_64_ADD_QINT_28}
 *
 * @llr
 * - @llrid{LLRQ_LIBM_POWL_X86_64_ADD_QINT_01}: If the significand of @p a is 0
 *   (@p{a->rh} and @p{a->rl} are 0), @p add_qint() shall call @p cp_qint() once
 *   with @p r and @p b, and return.
 *   @traced_from{HLRQ_LIBM_POWL_X86_64_ADD_QINT_01}
 * - @llrid{LLRQ_LIBM_POWL_X86_64_ADD_QINT_02}: If the significand of @p a is
 *   not 0 and that of @p b is 0, @p add_qint() shall call @p cp_qint() once
 *   with @p r and @p a, and return.
 *   @traced_from{HLRQ_LIBM_POWL_X86_64_ADD_QINT_02}
 * - @llrid{LLRQ_LIBM_POWL_X86_64_ADD_QINT_03}: If @p a and @p b have nonzero
 *   significands, @p cmp_qint() called once with @p a and @p b returns 0 and
 *   @p{a->sgn ^ b->sgn} is not 0, @p add_qint() shall call @p cp_qint() once
 *   with @p r and @p{&ZERO_Q}, and return.
 *   @traced_from{HLRQ_LIBM_POWL_X86_64_ADD_QINT_03}
 * - @llrid{LLRQ_LIBM_POWL_X86_64_ADD_QINT_04}: If @p a and @p b have nonzero
 *   significands, @p cmp_qint() called once with @p a and @p b returns 0 and
 *   @p{a->sgn ^ b->sgn} is 0, @p add_qint() shall call @p cp_qint() once with
 *   @p r and @p a, set @p{r->ex} to @p{r->ex + 1}, and return.
 *   @traced_from{HLRQ_LIBM_POWL_X86_64_ADD_QINT_04}
 * - @llrid{LLRQ_LIBM_POWL_X86_64_ADD_QINT_05}: If @p a and @p b have nonzero
 *   significands and @p cmp_qint() called once with @p a and @p b returns -1,
 *   @p add_qint() shall do with @p a and @p b exchanged what it does if
 *   @p cmp_qint() returns 1.
 *   @traced_from{HLRQ_LIBM_POWL_X86_64_ADD_QINT_05}
 * - @llrid{LLRQ_LIBM_POWL_X86_64_ADD_QINT_06}: If @p a and @p b have nonzero
 *   significands and @p cmp_qint() called with @p a and @p b returns 1
 *   (|a| > |b|), @p add_qint() shall set @p ah to @p{a->rh}, @p al to
 *   @p{a->rl}, @p bh to @p{b->rh}, @p bl to @p{b->rl}, @p m_ex to @p{a->ex} and
 *   @p k to @p{a->ex - b->ex}.
 *   @traced_from{HLRQ_LIBM_POWL_X86_64_ADD_QINT_05}
 * - @llrid{LLRQ_LIBM_POWL_X86_64_ADD_QINT_07}: If @p a and @p b have nonzero
 *   significands and @p cmp_qint() called with @p a and @p b returns 1 (|a| >
 *   |b|), and @p k is at least 128 and less than 256, @p add_qint() shall then
 *   set @p bl to @p{bh >> (k - 128)} and @p bh to 0.
 *   @traced_from{HLRQ_LIBM_POWL_X86_64_ADD_QINT_05}
 * - @llrid{LLRQ_LIBM_POWL_X86_64_ADD_QINT_08}: If @p a and @p b have nonzero
 *   significands and @p cmp_qint() called with @p a and @p b returns 1
 *   (|a| > |b|), and @p k is greater than 0 and less than 128, @p add_qint()
 *   shall then set @p bl to @p{(bl >> k) | (bh << (128 - k))} and @p bh to
 *   @p{bh >> k}.
 *   @traced_from{HLRQ_LIBM_POWL_X86_64_ADD_QINT_05}
 * - @llrid{LLRQ_LIBM_POWL_X86_64_ADD_QINT_09}: If @p a and @p b have nonzero
 *   significands and @p cmp_qint() called with @p a and @p b returns 1
 *   (|a| > |b|), @p add_qint() shall then set @p sgn to @p{a->sgn} and
 *   @p{r->ex} to @p m_ex.
 *   @traced_from{HLRQ_LIBM_POWL_X86_64_ADD_QINT_05}
 * - @llrid{LLRQ_LIBM_POWL_X86_64_ADD_QINT_10}: If @p a and @p b have nonzero
 *   significands and @p cmp_qint() called with @p a and @p b returns 1 (|a| >
 *   |b|), and @p{a->sgn ^ b->sgn} is not 0 (different signs), @p add_qint()
 *   shall then set @p ch to @p{ah - bh}, call @p subu128() once with @p al,
 *   @p bl and @p{&cl} and set @p ch to @p{ch - 1} if it returns a value other
 *   than 0, and set @p chh to @p{ch >> 64}, @p clh to @p{cl >> 64} and @p ex to
 *   the number of leading zero bits of the 256-bit number of @p ch and @p cl.
 *   @traced_from{HLRQ_LIBM_POWL_X86_64_ADD_QINT_05}
 * - @llrid{LLRQ_LIBM_POWL_X86_64_ADD_QINT_11}: If @p a and @p b have nonzero
 *   significands and @p cmp_qint() called with @p a and @p b returns 1
 *   (|a| > |b|), and @p{a->sgn ^ b->sgn} is not 0 (different signs), and @p ex
 *   is then at least 128, @p add_qint() shall then set @p ah to @p{al << (ex -
 *   128)} and @p al to 0.
 *   @traced_from{HLRQ_LIBM_POWL_X86_64_ADD_QINT_05}
 * - @llrid{LLRQ_LIBM_POWL_X86_64_ADD_QINT_12}: If @p a and @p b have nonzero
 *   significands and @p cmp_qint() called with @p a and @p b returns 1
 *   (|a| > |b|), and @p{a->sgn ^ b->sgn} is not 0 (different signs), and @p ex
 *   is then greater than 0 and less than 128, @p add_qint() shall then set
 *   @p ah to @p{(ah << ex) | (al >> (128 - ex))} and @p al to @p{al << ex}.
 *   @traced_from{HLRQ_LIBM_POWL_X86_64_ADD_QINT_05}
 * - @llrid{LLRQ_LIBM_POWL_X86_64_ADD_QINT_13}: If @p a and @p b have nonzero
 *   significands and @p cmp_qint() called with @p a and @p b returns 1
 *   (|a| > |b|), and @p{a->sgn ^ b->sgn} is not 0 (different signs), and @p ex
 *   is then greater than 0, @p add_qint() shall then set @p sh to @p{ex - k},
 *   @p bh to @p{b->rh} and @p bl to @p{b->rl}.
 *   @traced_from{HLRQ_LIBM_POWL_X86_64_ADD_QINT_05}
 * - @llrid{LLRQ_LIBM_POWL_X86_64_ADD_QINT_14}: If @p a and @p b have nonzero
 *   significands and @p cmp_qint() called with @p a and @p b returns 1
 *   (|a| > |b|), and @p{a->sgn ^ b->sgn} is not 0 (different signs), @p ex is
 *   greater than 0 and @p sh is at least 128, @p add_qint() shall then set
 *   @p bh to @p{bl << (sh - 128)} and @p bl to 0.
 *   @traced_from{HLRQ_LIBM_POWL_X86_64_ADD_QINT_05}
 * - @llrid{LLRQ_LIBM_POWL_X86_64_ADD_QINT_15}: If @p a and @p b have nonzero
 *   significands and @p cmp_qint() called with @p a and @p b returns 1
 *   (|a| > |b|), and @p{a->sgn ^ b->sgn} is not 0 (different signs), @p ex is
 *   greater than 0 and @p sh is greater than 0 and less than 128, @p add_qint()
 *   shall then set @p bh to @p{(bh << sh) | (bl >> (128 - sh))} and @p bl to
 *   @p{bl << sh}.
 *   @traced_from{HLRQ_LIBM_POWL_X86_64_ADD_QINT_05}
 * - @llrid{LLRQ_LIBM_POWL_X86_64_ADD_QINT_16}: If @p a and @p b have nonzero
 *   significands and @p cmp_qint() called with @p a and @p b returns 1
 *   (|a| > |b|), and @p{a->sgn ^ b->sgn} is not 0 (different signs), @p ex is
 *   greater than 0, @p sh is less than 0 and @p j, @p{-sh}, is at least 128,
 *   @p add_qint() shall then set @p bl to @p{bh >> (j - 128)} and @p bh to 0.
 *   @traced_from{HLRQ_LIBM_POWL_X86_64_ADD_QINT_05}
 * - @llrid{LLRQ_LIBM_POWL_X86_64_ADD_QINT_17}: If @p a and @p b have nonzero
 *   significands and @p cmp_qint() called with @p a and @p b returns 1
 *   (|a| > |b|), and @p{a->sgn ^ b->sgn} is not 0 (different signs), @p ex is
 *   greater than 0, @p sh is less than 0 and @p j, @p{-sh}, is less than 128,
 *   @p add_qint() shall then set @p bl to @p{(bh << (128 - j)) | (bl >> j)} and
 *   @p bh to @p{bh >> j}.
 *   @traced_from{HLRQ_LIBM_POWL_X86_64_ADD_QINT_05}
 * - @llrid{LLRQ_LIBM_POWL_X86_64_ADD_QINT_18}: If @p a and @p b have nonzero
 *   significands and @p cmp_qint() called with @p a and @p b returns 1 (|a| >
 *   |b|), and @p{a->sgn ^ b->sgn} is not 0 (different signs), and @p ex was
 *   greater than 0, @p add_qint() shall then set @p{r->ex} to @p{r->ex - ex},
 *   @p ch to @p{ah - bh}, call @p subu128() once with @p al, @p bl and @p{&cl}
 *   and set @p ch to @p{ch - 1} if it returns a value other than 0, and set
 *   @p chh to @p{ch >> 64}, @p clh to @p{cl >> 64} and @p ex to the number of
 *   leading zero bits of the 256-bit number of @p ch and @p cl.
 *   @traced_from{HLRQ_LIBM_POWL_X86_64_ADD_QINT_05}
 * - @llrid{LLRQ_LIBM_POWL_X86_64_ADD_QINT_19}: If @p a and @p b have nonzero
 *   significands and @p cmp_qint() called with @p a and @p b returns 1
 *   (|a| > |b|), and @p{a->sgn ^ b->sgn} is not 0 (different signs), and @p ex
 *   is then not 0, @p add_qint() shall then set @p ch to @p{(ch << ex) | (cl >>
 *   (128 - ex))} and @p cl to @p{cl << ex}.
 *   @traced_from{HLRQ_LIBM_POWL_X86_64_ADD_QINT_05}
 * - @llrid{LLRQ_LIBM_POWL_X86_64_ADD_QINT_20}: If @p a and @p b have nonzero
 *   significands and @p cmp_qint() called with @p a and @p b returns 1
 *   (|a| > |b|), and @p{a->sgn ^ b->sgn} is not 0 (different signs),
 *   @p add_qint() shall then set @p{r->ex} to @p{r->ex - ex}.
 *   @traced_from{HLRQ_LIBM_POWL_X86_64_ADD_QINT_05}
 * - @llrid{LLRQ_LIBM_POWL_X86_64_ADD_QINT_21}: If @p a and @p b have nonzero
 *   significands and @p cmp_qint() called with @p a and @p b returns 1
 *   (|a| > |b|), and @p{a->sgn ^ b->sgn} is 0 (the same sign), @p add_qint()
 *   shall set @p cy to the result of @p addu128() called once with @p ah, @p bh
 *   and @p{&ch}, then call @p addu128() once with @p al, @p bl and @p{&cl}, and
 *   if it returns a value other than 0, set @p ch to @p{ch + 1} and @p cy to
 *   @p{cy + 1} if @p ch is then 0 and to @p{cy + 0} if it is not.
 *   @traced_from{HLRQ_LIBM_POWL_X86_64_ADD_QINT_05}
 * - @llrid{LLRQ_LIBM_POWL_X86_64_ADD_QINT_22}: If @p a and @p b have nonzero
 *   significands and @p cmp_qint() called with @p a and @p b returns 1
 *   (|a| > |b|), and @p{a->sgn ^ b->sgn} is 0 (the same sign), and @p cy is
 *   then not 0, @p add_qint() shall then set @p cl to @p{(ch << 127) | (cl >>
 *   1)}, @p ch to @p{((u128)1 << 127) | (ch >> 1)} and @p{r->ex} to @p{r->ex +
 *   1}.
 *   @traced_from{HLRQ_LIBM_POWL_X86_64_ADD_QINT_05}
 * - @llrid{LLRQ_LIBM_POWL_X86_64_ADD_QINT_23}: If @p a and @p b have nonzero
 *   significands and @p cmp_qint() called with @p a and @p b returns 1
 *   (|a| > |b|), @p add_qint() shall then set @p{r->sgn} to @p sgn, @p{r->rh}
 *   to @p ch and @p{r->rl} to @p cl.
 *   @traced_from{HLRQ_LIBM_POWL_X86_64_ADD_QINT_05}
 * - @llrid{LLRQ_LIBM_POWL_X86_64_ADD_QINT_24}: If @p a and @p b have nonzero
 *   significands and @p cmp_qint() called with @p a and @p b returns 1 (|a| >
 *   |b|), and @p k is at least 256, @p add_qint() shall then set @p bl and
 *   @p bh to 0.
 *   @traced_from{HLRQ_LIBM_POWL_X86_64_ADD_QINT_05}
 * - @llrid{LLRQ_LIBM_POWL_X86_64_ADD_QINT_25}: If @p chh is not 0,
 *   @p add_qint() shall take @p{__builtin_clzll(chh)} as the number of leading
 *   zero bits of the 256-bit number of @p ch and @p cl.
 *   @traced_from{HLRQ_LIBM_POWL_X86_64_ADD_QINT_05}
 * - @llrid{LLRQ_LIBM_POWL_X86_64_ADD_QINT_26}: If @p chh is 0 and @p ch is not
 *   0, @p add_qint() shall take 64 plus @p{__builtin_clzll(ch)} as the number
 *   of leading zero bits of the 256-bit number of @p ch and @p cl.
 *   @traced_from{HLRQ_LIBM_POWL_X86_64_ADD_QINT_05}
 * - @llrid{LLRQ_LIBM_POWL_X86_64_ADD_QINT_27}: If @p ch is 0 and @p clh is not
 *   0, @p add_qint() shall take 128 plus @p{__builtin_clzll(clh)} as the number
 *   of leading zero bits of the 256-bit number of @p ch and @p cl.
 *   @traced_from{HLRQ_LIBM_POWL_X86_64_ADD_QINT_05}
 * - @llrid{LLRQ_LIBM_POWL_X86_64_ADD_QINT_28}: If @p ch and @p clh are 0,
 *   @p add_qint() shall take 192 plus @p{__builtin_clzll(cl)} as the number of
 *   leading zero bits of the 256-bit number of @p ch and @p cl.
 *   @traced_from{HLRQ_LIBM_POWL_X86_64_ADD_QINT_05}
 *
 * @design
 * 1. If @p{a->rh} is equal to @p 0 and @p{a->rl} is equal to @p 0:
 *    @llrref{LLRQ_LIBM_POWL_X86_64_ADD_QINT_01}
 *    1. Call @p cp_qint() with the arguments @p r and @p b.
 *    2. Return.
 * 2. If @p{b->rh} is equal to @p 0 and @p{b->rl} is equal to @p 0:
 *    @llrref{LLRQ_LIBM_POWL_X86_64_ADD_QINT_02}
 *    1. Call @p cp_qint() with the arguments @p r and @p a.
 *    2. Return.
 * 3. Depending on the result of @p cmp_qint() called with the arguments @p a
 *    and @p b: @llrref{LLRQ_LIBM_POWL_X86_64_ADD_QINT_03},
 *    @llrref{LLRQ_LIBM_POWL_X86_64_ADD_QINT_04},
 *    @llrref{LLRQ_LIBM_POWL_X86_64_ADD_QINT_05}
 *    1. Case @p 0: @llrref{LLRQ_LIBM_POWL_X86_64_ADD_QINT_03},
 *       @llrref{LLRQ_LIBM_POWL_X86_64_ADD_QINT_04}
 *       1. If @p{a->sgn ^ b->sgn} is not equal to @p 0:
 *          @llrref{LLRQ_LIBM_POWL_X86_64_ADD_QINT_03}
 *          1. Call @p cp_qint() with the arguments @p r and @p{&ZERO_Q}.
 *          2. Return.
 *       2. Call @p cp_qint() with the arguments @p r and @p a.
 *          @llrref{LLRQ_LIBM_POWL_X86_64_ADD_QINT_04}
 *       3. Set @p{r->ex} to @p{r->ex + 1}.
 *          @llrref{LLRQ_LIBM_POWL_X86_64_ADD_QINT_04}
 *       4. Return. @llrref{LLRQ_LIBM_POWL_X86_64_ADD_QINT_04}
 *    2. Case @p -1: @llrref{LLRQ_LIBM_POWL_X86_64_ADD_QINT_05}
 *       1. Set @p greater to @p b.
 *       2. Set @p b to @p a.
 *       3. Set @p a to @p greater.
 * 4. Set @p ah to @p{a->rh}. @llrref{LLRQ_LIBM_POWL_X86_64_ADD_QINT_06}
 * 5. Set @p al to @p{a->rl}. @llrref{LLRQ_LIBM_POWL_X86_64_ADD_QINT_06}
 * 6. Set @p bh to @p{b->rh}. @llrref{LLRQ_LIBM_POWL_X86_64_ADD_QINT_06}
 * 7. Set @p bl to @p{b->rl}. @llrref{LLRQ_LIBM_POWL_X86_64_ADD_QINT_06}
 * 8. Set @p m_ex to @p{a->ex}. @llrref{LLRQ_LIBM_POWL_X86_64_ADD_QINT_06}
 * 9. Set @p k to @p{a->ex - b->ex}. @llrref{LLRQ_LIBM_POWL_X86_64_ADD_QINT_06}
 * 10. If @p k is greater than @p 0: @llrref{LLRQ_LIBM_POWL_X86_64_ADD_QINT_07},
 *     @llrref{LLRQ_LIBM_POWL_X86_64_ADD_QINT_08},
 *     @llrref{LLRQ_LIBM_POWL_X86_64_ADD_QINT_24}
 *     1. If @p k is greater than or equal to @p 128:
 *        @llrref{LLRQ_LIBM_POWL_X86_64_ADD_QINT_07},
 *        @llrref{LLRQ_LIBM_POWL_X86_64_ADD_QINT_24}
 *        1. If @p k is less than @p 256:
 *           @llrref{LLRQ_LIBM_POWL_X86_64_ADD_QINT_07}
 *           1. Set @p bl to @p{bh >> (k - 128)}.
 *        2. Otherwise: @llrref{LLRQ_LIBM_POWL_X86_64_ADD_QINT_24}
 *           1. Set @p bl to @p 0.
 *        3. Set @p bh to @p 0.
 *     2. Otherwise: @llrref{LLRQ_LIBM_POWL_X86_64_ADD_QINT_08}
 *        1. Set @p bl to @p{(bl >> k) | (bh << (128 - k))}.
 *        2. Set @p bh to @p{bh >> k}.
 * 11. Set @p sgn to @p{a->sgn}. @llrref{LLRQ_LIBM_POWL_X86_64_ADD_QINT_09}
 * 12. Set @p{r->ex} to @p m_ex. @llrref{LLRQ_LIBM_POWL_X86_64_ADD_QINT_09}
 * 13. If @p{a->sgn ^ b->sgn} is not equal to @p 0:
 *     @llrref{LLRQ_LIBM_POWL_X86_64_ADD_QINT_10},
 *     @llrref{LLRQ_LIBM_POWL_X86_64_ADD_QINT_11},
 *     @llrref{LLRQ_LIBM_POWL_X86_64_ADD_QINT_12},
 *     @llrref{LLRQ_LIBM_POWL_X86_64_ADD_QINT_13},
 *     @llrref{LLRQ_LIBM_POWL_X86_64_ADD_QINT_14},
 *     @llrref{LLRQ_LIBM_POWL_X86_64_ADD_QINT_15},
 *     @llrref{LLRQ_LIBM_POWL_X86_64_ADD_QINT_16},
 *     @llrref{LLRQ_LIBM_POWL_X86_64_ADD_QINT_17},
 *     @llrref{LLRQ_LIBM_POWL_X86_64_ADD_QINT_18},
 *     @llrref{LLRQ_LIBM_POWL_X86_64_ADD_QINT_19},
 *     @llrref{LLRQ_LIBM_POWL_X86_64_ADD_QINT_20}
 *     1. Set @p ch to @p{ah - bh}. @llrref{LLRQ_LIBM_POWL_X86_64_ADD_QINT_10}
 *     2. If @p subu128() called with the arguments @p al, @p bl and @p{&cl}
 *        returns a value not equal to @p 0:
 *        @llrref{LLRQ_LIBM_POWL_X86_64_ADD_QINT_10}
 *        1. Set @p ch to @p{ch - 1}.
 *     3. Set @p chh to @p{ch >> 64}. @llrref{LLRQ_LIBM_POWL_X86_64_ADD_QINT_10}
 *     4. Set @p clh to @p{cl >> 64}. @llrref{LLRQ_LIBM_POWL_X86_64_ADD_QINT_10}
 *     5. If @p chh is not equal to @p 0:
 *        @llrref{LLRQ_LIBM_POWL_X86_64_ADD_QINT_10},
 *        @llrref{LLRQ_LIBM_POWL_X86_64_ADD_QINT_25}
 *        1. Set @p ex to @p{__builtin_clzll(chh)}.
 *     6. Otherwise, if @p ch is not equal to @p 0:
 *        @llrref{LLRQ_LIBM_POWL_X86_64_ADD_QINT_10},
 *        @llrref{LLRQ_LIBM_POWL_X86_64_ADD_QINT_26}
 *        1. Set @p ex to @p{64 + __builtin_clzll(ch)}.
 *     7. Otherwise, if @p clh is not equal to @p 0:
 *        @llrref{LLRQ_LIBM_POWL_X86_64_ADD_QINT_10},
 *        @llrref{LLRQ_LIBM_POWL_X86_64_ADD_QINT_27}
 *        1. Set @p ex to @p{64 + (64 + __builtin_clzll(clh))}.
 *     8. Otherwise: @llrref{LLRQ_LIBM_POWL_X86_64_ADD_QINT_10},
 *        @llrref{LLRQ_LIBM_POWL_X86_64_ADD_QINT_28}
 *        1. Set @p ex to @p{64 + (64 + (64 + __builtin_clzll(cl)))}.
 *     9. If @p ex is greater than @p 0:
 *        @llrref{LLRQ_LIBM_POWL_X86_64_ADD_QINT_11},
 *        @llrref{LLRQ_LIBM_POWL_X86_64_ADD_QINT_12},
 *        @llrref{LLRQ_LIBM_POWL_X86_64_ADD_QINT_13},
 *        @llrref{LLRQ_LIBM_POWL_X86_64_ADD_QINT_14},
 *        @llrref{LLRQ_LIBM_POWL_X86_64_ADD_QINT_15},
 *        @llrref{LLRQ_LIBM_POWL_X86_64_ADD_QINT_16},
 *        @llrref{LLRQ_LIBM_POWL_X86_64_ADD_QINT_17},
 *        @llrref{LLRQ_LIBM_POWL_X86_64_ADD_QINT_18}
 *        1. If @p ex is greater than or equal to @p 128:
 *           @llrref{LLRQ_LIBM_POWL_X86_64_ADD_QINT_11}
 *           1. Set @p ah to @p{al << (ex - 128)}.
 *           2. Set @p al to @p 0.
 *        2. Otherwise: @llrref{LLRQ_LIBM_POWL_X86_64_ADD_QINT_12}
 *           1. Set @p ah to @p{(ah << ex) | (al >> (128 - ex))}.
 *           2. Set @p al to @p{al << ex}.
 *        3. Set @p sh to @p{ex - k}. @llrref{LLRQ_LIBM_POWL_X86_64_ADD_QINT_13}
 *        4. Set @p bh to @p{b->rh}. @llrref{LLRQ_LIBM_POWL_X86_64_ADD_QINT_13}
 *        5. Set @p bl to @p{b->rl}. @llrref{LLRQ_LIBM_POWL_X86_64_ADD_QINT_13}
 *        6. If @p sh is greater than or equal to @p 0:
 *           @llrref{LLRQ_LIBM_POWL_X86_64_ADD_QINT_14},
 *           @llrref{LLRQ_LIBM_POWL_X86_64_ADD_QINT_15}
 *           1. If @p sh is greater than or equal to @p 128:
 *              @llrref{LLRQ_LIBM_POWL_X86_64_ADD_QINT_14}
 *              1. Set @p bh to @p{bl << (sh - 128)}.
 *              2. Set @p bl to @p 0.
 *           2. Otherwise, if @p sh is greater than @p 0:
 *              @llrref{LLRQ_LIBM_POWL_X86_64_ADD_QINT_15}
 *              1. Set @p bh to @p{(bh << sh) | (bl >> (128 - sh))}.
 *              2. Set @p bl to @p{bl << sh}.
 *        7. Otherwise: @llrref{LLRQ_LIBM_POWL_X86_64_ADD_QINT_16},
 *           @llrref{LLRQ_LIBM_POWL_X86_64_ADD_QINT_17}
 *           1. Set @p j to @p{-sh}.
 *           2. If @p j is greater than or equal to @p 128:
 *              @llrref{LLRQ_LIBM_POWL_X86_64_ADD_QINT_16}
 *              1. Set @p bl to @p{bh >> (j - 128)}.
 *              2. Set @p bh to @p 0.
 *           3. Otherwise: @llrref{LLRQ_LIBM_POWL_X86_64_ADD_QINT_17}
 *              1. Set @p bl to @p{(bh << (128 - j)) | (bl >> j)}.
 *              2. Set @p bh to @p{bh >> j}.
 *        8. Set @p{r->ex} to @p{r->ex - ex}.
 *           @llrref{LLRQ_LIBM_POWL_X86_64_ADD_QINT_18}
 *        9. Set @p ch to @p{ah - bh}.
 *           @llrref{LLRQ_LIBM_POWL_X86_64_ADD_QINT_18}
 *        10. If @p subu128() called with the arguments @p al, @p bl and @p{&cl}
 *            returns a value not equal to @p 0:
 *            @llrref{LLRQ_LIBM_POWL_X86_64_ADD_QINT_18}
 *            1. Set @p ch to @p{ch - 1}.
 *        11. Set @p chh to @p{ch >> 64}.
 *            @llrref{LLRQ_LIBM_POWL_X86_64_ADD_QINT_18}
 *        12. Set @p clh to @p{cl >> 64}.
 *            @llrref{LLRQ_LIBM_POWL_X86_64_ADD_QINT_18}
 *        13. If @p chh is not equal to @p 0:
 *            @llrref{LLRQ_LIBM_POWL_X86_64_ADD_QINT_18},
 *            @llrref{LLRQ_LIBM_POWL_X86_64_ADD_QINT_25}
 *            1. Set @p ex to @p{__builtin_clzll(chh)}.
 *        14. Otherwise, if @p ch is not equal to @p 0:
 *            @llrref{LLRQ_LIBM_POWL_X86_64_ADD_QINT_18},
 *            @llrref{LLRQ_LIBM_POWL_X86_64_ADD_QINT_26}
 *            1. Set @p ex to @p{64 + __builtin_clzll(ch)}.
 *        15. Otherwise, if @p clh is not equal to @p 0:
 *            @llrref{LLRQ_LIBM_POWL_X86_64_ADD_QINT_18},
 *            @llrref{LLRQ_LIBM_POWL_X86_64_ADD_QINT_27}
 *            1. Set @p ex to @p{64 + (64 + __builtin_clzll(clh))}.
 *        16. Otherwise: @llrref{LLRQ_LIBM_POWL_X86_64_ADD_QINT_18},
 *            @llrref{LLRQ_LIBM_POWL_X86_64_ADD_QINT_28}
 *            1. Set @p ex to @p{64 + (64 + (64 + __builtin_clzll(cl)))}.
 *     10. If @p ex is not equal to @p 0:
 *         @llrref{LLRQ_LIBM_POWL_X86_64_ADD_QINT_19}
 *         1. Set @p ch to @p{(ch << ex) | (cl >> (128 - ex))}.
 *         2. Set @p cl to @p{cl << ex}.
 *     11. Set @p{r->ex} to @p{r->ex - ex}.
 *         @llrref{LLRQ_LIBM_POWL_X86_64_ADD_QINT_20}
 * 14. Otherwise: @llrref{LLRQ_LIBM_POWL_X86_64_ADD_QINT_21},
 *     @llrref{LLRQ_LIBM_POWL_X86_64_ADD_QINT_22}
 *     1. Call @p addu128() with the arguments @p ah, @p bh and @p{&ch}, and
 *        store the result in @p cy. @llrref{LLRQ_LIBM_POWL_X86_64_ADD_QINT_21}
 *     2. If @p addu128() called with the arguments @p al, @p bl and @p{&cl}
 *        returns a value not equal to @p 0:
 *        @llrref{LLRQ_LIBM_POWL_X86_64_ADD_QINT_21}
 *        1. Set @p ch to @p{ch + 1}.
 *        2. Set @p cy to @p{cy + 1} if @p ch is equal to @p 0, and to @p{cy +
 *           0} if it is not.
 *     3. If @p cy is not equal to @p 0:
 *        @llrref{LLRQ_LIBM_POWL_X86_64_ADD_QINT_22}
 *        1. Set @p cl to @p{(ch << 127) | (cl >> 1)}.
 *        2. Set @p ch to @p{((u128)1 << 127) | (ch >> 1)}.
 *        3. Set @p{r->ex} to @p{r->ex + 1}.
 * 15. Set @p{r->sgn} to @p sgn. @llrref{LLRQ_LIBM_POWL_X86_64_ADD_QINT_23}
 * 16. Set @p{r->rh} to @p ch. @llrref{LLRQ_LIBM_POWL_X86_64_ADD_QINT_23}
 * 17. Set @p{r->rl} to @p cl. @llrref{LLRQ_LIBM_POWL_X86_64_ADD_QINT_23}
 *
 * @calls
 * - cp_qint()
 * - cmp_qint()
 * - subu128()
 * - addu128()
 */
static inline void
add_qint (qint64_t *r, const qint64_t *a, const qint64_t *b) {
  if (a->rh == 0 && a->rl == 0) {
    cp_qint (r, b); // exact
    return;
  }

    if (b->rh == 0 && b->rl == 0) {
    cp_qint (r, a); // exact
    return;
  }

  /* compare the absolute values of a and b */
  switch (cmp_qint (a, b)) {
  case 0: /* |a| = |b| */
    if (a->sgn ^ b->sgn) { /* signs differ */
      cp_qint (r, &ZERO_Q); // exact
      return;
    }

    cp_qint (r, a);
    r->ex++; // exact
    return;

  case -1: { /* |a| < |b|: the sum of b and a is the same */
    /* MISRA C:2025 Rule 17.8 deviation: the operands are exchanged in the
     * parameters, so that the code below stays that of CORE-MATH. */
    const qint64_t *greater = b;
    b = a;
    a = greater;
    break;
  }
  }

  // From now on, |A| > |B|

  u128 ah = a->rh, al = a->rl, bh = b->rh, bl = b->rl;

  int64_t m_ex = a->ex;
  int64_t k = a->ex - b->ex;

  if (k > 0) {
    if (k >= 128) {
      if (k < 256) {
        bl = bh >> (k - 128);
      } else {
        bl = 0;
      }
      bh = 0;
    } else { /* 1 <= k <= 127 */
      bl = (bl >> k) | (bh << (128 - k));
      bh = bh >> k;
    }
  }

  /* now we have to add (ah,al) + (bh,bl), with error <= 1 ulp
     corresponding to the ignored part of (bh,bl) */

  unsigned char sgn = a->sgn;
  uint64_t ex;
  u128 ch, cl;

  r->ex = m_ex;

  if (a->sgn ^ b->sgn) { // subtraction case
    /* a and b have different signs: C = A + (-B) */
    ch = ah - bh;

    if (subu128 (al, bl, &cl)) {
      ch --;
    }
    /* we cannot have C=0 since |A| > |B| */
    uint64_t chh = ch >> 64, clh = cl >> 64;
    if (chh != 0) {
      ex = __builtin_clzll(chh);
    } else if (ch != 0) {
      ex = 64 + __builtin_clzll(ch);
    } else if (clh != 0) {
      ex = 64 + (64 + __builtin_clzll(clh));
    } else {
      ex = 64 + (64 + (64 + __builtin_clzll(cl)));
    }
    /* ex < 256 since |A| > |B| */

    /* If ex=0 or ex=1, the rounding error is bounded by 2 ulps. */
    if (ex > 0)
      {
        /* shift A by ex bits to the left, and B by ex-k bits to the left */
        if (ex >= 128)
          {
            ah = al << (ex - 128);
            al = 0;
          }
        else /* 1 <= ex < 128 */
          {
            ah = (ah << ex) | (al >> (128 - ex));
            al = al << ex;
          }
        int sh = ex - k;
        bh = b->rh;
        bl = b->rl;
        if (sh >= 0) {
          if (sh >= 128) {
            bh = bl << (sh - 128);
            bl = 0;
          }
          else if (sh > 0) { /* 1 <= sh < 128 */
            bh = (bh << sh) | (bl >> (128 - sh));
            bl = bl << sh;
          }
        }
        else { /* sh < 0: shift b by -sh bits to the right */
          int j = -sh;
          if (j >= 128) {
            bl = bh >> (j - 128);
            bh = 0;
          }
          else { /* 0 < j < 128 (j cannot be 0 since sh < 0) */
            bl = (bh << (128 - j)) | (bl >> j);
            bh = bh >> j;
          }
        }
        r->ex -= ex;
        ch = ah - bh;

        if (subu128 (al, bl, &cl)) {
          ch --;
        }
        /* we cannot have C=0 since |A| > |B| */
        chh = ch >> 64;
        clh = cl >> 64;
        if (chh != 0) {
          ex = __builtin_clzll(chh);
        } else if (ch != 0) {
          ex = 64 + __builtin_clzll(ch);
        } else if (clh != 0) {
          ex = 64 + (64 + __builtin_clzll(clh));
        } else {
          ex = 64 + (64 + (64 + __builtin_clzll(cl)));
        }
      }
    if (ex) {
      ch = (ch << ex) | (cl >> (128 - ex));
      cl = cl << ex;
    }
    r->ex -= ex;
    /* We distinguish three cases according to the first value of ex:
       If ex=0, the error is bounded by 1 ulp (ignored part of B).
       If ex=1, the error is bounded by 2 ulps (ignored part of B
         multiplied by 2).
       In the case ex>1, the error is bounded by 1 ulp (truncated part of B),
       which might be multiplied by 2 if the final value of ex is 1.
    */
  } else { // addition case
    char cy = addu128 (ah, bh, &ch);

    if (addu128 (al, bl, &cl)) {
      cy += !(++ch);
    }

    /* 0 <= cy <= 1 */

    if (cy) { // carry in the 256-bit addition
      cl = (ch << 127) | (cl >> 1);
      ch = ((u128)1 << 127) | (ch >> 1);
      r->ex ++;
    }
    /* In the addition case, the rounding error is bounded by 1 ulp. */
  }

  r->sgn = sgn;
  r->rh = ch;
  r->rl = cl;
}

/**
 * @funcname add_qint_22
 *
 * @description
 * Adds the qint64_t numbers at a and b on the upper two words of their
 * significands (hh and hl, the lower ones ignored) and stores the sum at r,
 * with its lower words 0, within 2 ulp of a 128-bit significand (CORE-MATH), as
 * add_qint() does on 256 bits: zero operands, equal magnitudes and a
 * smaller |a| first, then b shifted by the difference of the exponents and
 * added or subtracted, the result renormalized.
 *
 * @params
 * @table
 * @row{r, qint64_t *, [out] Where the sum goes.}
 * @row{a, const qint64_t *, [in] The first number.}
 * @row{b, const qint64_t *, [in] The second number.}
 * @endtable
 *
 * @globals
 * @table
 * @row{ZERO_Q, const qint64_t, 0, as a qint64_t number}
 * @endtable
 *
 * @locals
 * @table
 * @row{greater, const qint64_t *, The number with the greater magnitude, if it
 *   is @p b}
 * @row{ah, u128, The upper half of the significand of @p a}
 * @row{bh, u128, The upper half of the significand of @p b, aligned}
 * @row{m_ex, int64_t, The exponent of @p a}
 * @row{k, uint64_t, The difference of the exponents of @p a and @p b}
 * @row{sgn, unsigned char, The sign of @p a, that of the sum}
 * @row{ex, uint64_t, The number of leading zero bits of the difference}
 * @row{ch, u128, The upper half of the significand of the sum}
 * @row{chh, uint64_t, The upper 64 bits of @p ch}
 * @row{cy, char, The carry of the addition}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBM_POWL_X86_64_ADD_QINT_22_01}: If the upper 128-bit
 *   significand of the number at @p a is 0, @p add_qint_22() shall store at
 *   @p r the number at @p b.
 *   @traced_from{SRQ_LIBM_POW_004}
 *   @traces_to{LLRQ_LIBM_POWL_X86_64_ADD_QINT_22_01}
 * - @hlrid{HLRQ_LIBM_POWL_X86_64_ADD_QINT_22_02}: If the upper 128-bit
 *   significand of the number at @p a is not 0 and that of the number at @p b
 *   is 0, @p add_qint_22() shall store at @p r the number at @p a.
 *   @traced_from{SRQ_LIBM_POW_004}
 *   @traces_to{LLRQ_LIBM_POWL_X86_64_ADD_QINT_22_02}
 * - @hlrid{HLRQ_LIBM_POWL_X86_64_ADD_QINT_22_03}: If the numbers at @p a and
 *   @p b have nonzero upper 128-bit significands, equal absolute values and
 *   different signs, @p add_qint_22() shall store 0 at @p r.
 *   @traced_from{SRQ_LIBM_POW_004}
 *   @traces_to{LLRQ_LIBM_POWL_X86_64_ADD_QINT_22_03}
 * - @hlrid{HLRQ_LIBM_POWL_X86_64_ADD_QINT_22_04}: If the numbers at @p a and
 *   @p b have nonzero upper 128-bit significands, equal absolute values and the
 *   same sign, @p add_qint_22() shall store at @p r their sum, twice the number
 *   at @p a, exactly.
 *   @traced_from{SRQ_LIBM_POW_004}
 *   @traces_to{LLRQ_LIBM_POWL_X86_64_ADD_QINT_22_04}
 * - @hlrid{HLRQ_LIBM_POWL_X86_64_ADD_QINT_22_05}: If the numbers at @p a and
 *   @p b have nonzero upper 128-bit significands and different absolute values,
 *   @p add_qint_22() shall store at @p r their sum, within 2 ulp of a 128-bit
 *   significand.
 *   @traced_from{SRQ_LIBM_POW_004, SRQ_LIBM_GEN_007}
 *   @traces_to{LLRQ_LIBM_POWL_X86_64_ADD_QINT_22_05,
 *     LLRQ_LIBM_POWL_X86_64_ADD_QINT_22_06,
 *     LLRQ_LIBM_POWL_X86_64_ADD_QINT_22_07,
 *     LLRQ_LIBM_POWL_X86_64_ADD_QINT_22_08,
 *     LLRQ_LIBM_POWL_X86_64_ADD_QINT_22_09,
 *     LLRQ_LIBM_POWL_X86_64_ADD_QINT_22_10,
 *     LLRQ_LIBM_POWL_X86_64_ADD_QINT_22_11,
 *     LLRQ_LIBM_POWL_X86_64_ADD_QINT_22_12,
 *     LLRQ_LIBM_POWL_X86_64_ADD_QINT_22_13,
 *     LLRQ_LIBM_POWL_X86_64_ADD_QINT_22_14,
 *     LLRQ_LIBM_POWL_X86_64_ADD_QINT_22_15,
 *     LLRQ_LIBM_POWL_X86_64_ADD_QINT_22_16}
 *
 * @llr
 * - @llrid{LLRQ_LIBM_POWL_X86_64_ADD_QINT_22_01}: If the significand of @p a is
 *   0 (@p{a->rh} is 0), @p add_qint_22() shall call @p cp_qint() once with @p r
 *   and @p b, and return.
 *   @traced_from{HLRQ_LIBM_POWL_X86_64_ADD_QINT_22_01}
 * - @llrid{LLRQ_LIBM_POWL_X86_64_ADD_QINT_22_02}: If the significand of @p a is
 *   not 0 and that of @p b is 0, @p add_qint_22() shall call @p cp_qint() once
 *   with @p r and @p a, and return.
 *   @traced_from{HLRQ_LIBM_POWL_X86_64_ADD_QINT_22_02}
 * - @llrid{LLRQ_LIBM_POWL_X86_64_ADD_QINT_22_03}: If @p a and @p b have nonzero
 *   significands, @p cmp_qint_22() called once with @p a and @p b returns 0 and
 *   @p{a->sgn ^ b->sgn} is not 0, @p add_qint_22() shall call @p cp_qint() once
 *   with @p r and @p{&ZERO_Q}, and return.
 *   @traced_from{HLRQ_LIBM_POWL_X86_64_ADD_QINT_22_03}
 * - @llrid{LLRQ_LIBM_POWL_X86_64_ADD_QINT_22_04}: If @p a and @p b have nonzero
 *   significands, @p cmp_qint_22() called once with @p a and @p b returns 0 and
 *   @p{a->sgn ^ b->sgn} is 0, @p add_qint_22() shall call @p cp_qint() once
 *   with @p r and @p a, set @p{r->ex} to @p{r->ex + 1}, and return.
 *   @traced_from{HLRQ_LIBM_POWL_X86_64_ADD_QINT_22_04}
 * - @llrid{LLRQ_LIBM_POWL_X86_64_ADD_QINT_22_05}: If @p a and @p b have nonzero
 *   significands and @p cmp_qint_22() called once with @p a and @p b returns
 *   -1, @p add_qint_22() shall do with @p a and @p b exchanged what it does if
 *   @p cmp_qint_22() returns 1.
 *   @traced_from{HLRQ_LIBM_POWL_X86_64_ADD_QINT_22_05}
 * - @llrid{LLRQ_LIBM_POWL_X86_64_ADD_QINT_22_06}: If @p a and @p b have nonzero
 *   significands and @p cmp_qint_22() called with @p a and @p b returns 1
 *   (|a| > |b|), @p add_qint_22() shall set @p ah to @p{a->rh}, @p bh to
 *   @p{b->rh}, @p m_ex to @p{a->ex}, @p k to @p{a->ex - b->ex} (as a uint64_t),
 *   @p sgn to @p{a->sgn} and @p{r->ex} to @p m_ex.
 *   @traced_from{HLRQ_LIBM_POWL_X86_64_ADD_QINT_22_05}
 * - @llrid{LLRQ_LIBM_POWL_X86_64_ADD_QINT_22_07}: If @p a and @p b have nonzero
 *   significands and @p cmp_qint_22() called with @p a and @p b returns 1
 *   (|a| > |b|), and @p{a->sgn ^ b->sgn} is not 0 (different signs),
 *   @p add_qint_22() shall then set @p ch to @p{ah - bh}, @p chh to @p{ch >>
 *   64} and @p ex to the number of leading zero bits of @p ch.
 *   @traced_from{HLRQ_LIBM_POWL_X86_64_ADD_QINT_22_05}
 * - @llrid{LLRQ_LIBM_POWL_X86_64_ADD_QINT_22_08}: If @p a and @p b have nonzero
 *   significands and @p cmp_qint_22() called with @p a and @p b returns 1
 *   (|a| > |b|), and @p{a->sgn ^ b->sgn} is not 0 (different signs), and @p ex
 *   is then greater than 0, @p add_qint_22() shall then set @p ah to @p{ah <<
 *   ex}, @p bh to @p{b->rh << (ex - k)} if @p ex is at least @p k and to
 *   @p{b->rh >> (k - ex)} if it is not, @p{r->ex} to @p{r->ex - ex}, @p ch to
 *   @p{ah - bh}, @p chh to @p{ch >> 64} and @p ex to the number of leading zero
 *   bits of @p ch.
 *   @traced_from{HLRQ_LIBM_POWL_X86_64_ADD_QINT_22_05}
 * - @llrid{LLRQ_LIBM_POWL_X86_64_ADD_QINT_22_09}: If @p a and @p b have nonzero
 *   significands and @p cmp_qint_22() called with @p a and @p b returns 1
 *   (|a| > |b|), and @p{a->sgn ^ b->sgn} is not 0 (different signs),
 *   @p add_qint_22() shall then set @p ch to @p{ch << ex} and @p{r->ex} to
 *   @p{r->ex - ex}.
 *   @traced_from{HLRQ_LIBM_POWL_X86_64_ADD_QINT_22_05}
 * - @llrid{LLRQ_LIBM_POWL_X86_64_ADD_QINT_22_10}: If @p a and @p b have nonzero
 *   significands and @p cmp_qint_22() called with @p a and @p b returns 1
 *   (|a| > |b|), and @p{a->sgn ^ b->sgn} is 0 (the same sign), @p add_qint_22()
 *   shall set @p cy to the result of @p addu128() called once with @p ah, @p bh
 *   and @p{&ch}.
 *   @traced_from{HLRQ_LIBM_POWL_X86_64_ADD_QINT_22_05}
 * - @llrid{LLRQ_LIBM_POWL_X86_64_ADD_QINT_22_11}: If @p a and @p b have nonzero
 *   significands and @p cmp_qint_22() called with @p a and @p b returns 1
 *   (|a| > |b|), and @p{a->sgn ^ b->sgn} is 0 (the same sign), and @p cy is
 *   then not 0, @p add_qint_22() shall then set @p ch to @p{((u128) 1 << 127) |
 *   (ch >> 1)} and @p{r->ex} to @p{r->ex + 1}.
 *   @traced_from{HLRQ_LIBM_POWL_X86_64_ADD_QINT_22_05}
 * - @llrid{LLRQ_LIBM_POWL_X86_64_ADD_QINT_22_12}: If @p a and @p b have nonzero
 *   significands and @p cmp_qint_22() called with @p a and @p b returns 1
 *   (|a| > |b|), @p add_qint_22() shall then set @p{r->sgn} to @p sgn,
 *   @p{r->rh} to @p ch and @p{r->rl} to 0.
 *   @traced_from{HLRQ_LIBM_POWL_X86_64_ADD_QINT_22_05}
 * - @llrid{LLRQ_LIBM_POWL_X86_64_ADD_QINT_22_13}: If @p a and @p b have nonzero
 *   significands and @p cmp_qint_22() called with @p a and @p b returns 1
 *   (|a| > |b|), and @p k is at least 128, @p add_qint_22() shall then set
 *   @p bh to 0.
 *   @traced_from{HLRQ_LIBM_POWL_X86_64_ADD_QINT_22_05}
 * - @llrid{LLRQ_LIBM_POWL_X86_64_ADD_QINT_22_14}: If @p a and @p b have nonzero
 *   significands and @p cmp_qint_22() called with @p a and @p b returns 1
 *   (|a| > |b|), and @p k is greater than 0 and less than 128, @p add_qint_22()
 *   shall then set @p bh to @p{bh >> k}.
 *   @traced_from{HLRQ_LIBM_POWL_X86_64_ADD_QINT_22_05}
 * - @llrid{LLRQ_LIBM_POWL_X86_64_ADD_QINT_22_15}: If @p chh is not 0,
 *   @p add_qint_22() shall take @p{__builtin_clzll(chh)} as the number of
 *   leading zero bits of @p ch.
 *   @traced_from{HLRQ_LIBM_POWL_X86_64_ADD_QINT_22_05}
 * - @llrid{LLRQ_LIBM_POWL_X86_64_ADD_QINT_22_16}: If @p chh is 0,
 *   @p add_qint_22() shall take 64 plus @p{__builtin_clzll(ch)} as the number
 *   of leading zero bits of @p ch.
 *   @traced_from{HLRQ_LIBM_POWL_X86_64_ADD_QINT_22_05}
 *
 * @design
 * 1. If @p{a->rh} is equal to @p 0:
 *    @llrref{LLRQ_LIBM_POWL_X86_64_ADD_QINT_22_01}
 *    1. Call @p cp_qint() with the arguments @p r and @p b.
 *    2. Return.
 * 2. If @p{b->rh} is equal to @p 0:
 *    @llrref{LLRQ_LIBM_POWL_X86_64_ADD_QINT_22_02}
 *    1. Call @p cp_qint() with the arguments @p r and @p a.
 *    2. Return.
 * 3. Depending on the result of @p cmp_qint_22() called with the arguments @p a
 *    and @p b: @llrref{LLRQ_LIBM_POWL_X86_64_ADD_QINT_22_03},
 *    @llrref{LLRQ_LIBM_POWL_X86_64_ADD_QINT_22_04},
 *    @llrref{LLRQ_LIBM_POWL_X86_64_ADD_QINT_22_05}
 *    1. Case @p 0: @llrref{LLRQ_LIBM_POWL_X86_64_ADD_QINT_22_03},
 *       @llrref{LLRQ_LIBM_POWL_X86_64_ADD_QINT_22_04}
 *       1. If @p{a->sgn ^ b->sgn} is not equal to @p 0:
 *          @llrref{LLRQ_LIBM_POWL_X86_64_ADD_QINT_22_03}
 *          1. Call @p cp_qint() with the arguments @p r and @p{&ZERO_Q}.
 *          2. Return.
 *       2. Call @p cp_qint() with the arguments @p r and @p a.
 *          @llrref{LLRQ_LIBM_POWL_X86_64_ADD_QINT_22_04}
 *       3. Set @p{r->ex} to @p{r->ex + 1}.
 *          @llrref{LLRQ_LIBM_POWL_X86_64_ADD_QINT_22_04}
 *       4. Return. @llrref{LLRQ_LIBM_POWL_X86_64_ADD_QINT_22_04}
 *    2. Case @p -1: @llrref{LLRQ_LIBM_POWL_X86_64_ADD_QINT_22_05}
 *       1. Set @p greater to @p b.
 *       2. Set @p b to @p a.
 *       3. Set @p a to @p greater.
 * 4. Set @p ah to @p{a->rh}. @llrref{LLRQ_LIBM_POWL_X86_64_ADD_QINT_22_06}
 * 5. Set @p bh to @p{b->rh}. @llrref{LLRQ_LIBM_POWL_X86_64_ADD_QINT_22_06}
 * 6. Set @p m_ex to @p{a->ex}. @llrref{LLRQ_LIBM_POWL_X86_64_ADD_QINT_22_06}
 * 7. Set @p k to @p{a->ex - b->ex}.
 *    @llrref{LLRQ_LIBM_POWL_X86_64_ADD_QINT_22_06}
 * 8. If @p k is greater than @p 0:
 *    @llrref{LLRQ_LIBM_POWL_X86_64_ADD_QINT_22_06}
 *    1. If @p k is greater than or equal to @p 128:
 *       @llrref{LLRQ_LIBM_POWL_X86_64_ADD_QINT_22_13}
 *       1. Set @p bh to @p 0.
 *    2. Otherwise: @llrref{LLRQ_LIBM_POWL_X86_64_ADD_QINT_22_14}
 *       1. Set @p bh to @p{bh >> k}.
 * 9. Set @p sgn to @p{a->sgn}. @llrref{LLRQ_LIBM_POWL_X86_64_ADD_QINT_22_06}
 * 10. Set @p{r->ex} to @p m_ex. @llrref{LLRQ_LIBM_POWL_X86_64_ADD_QINT_22_06}
 * 11. If @p{a->sgn ^ b->sgn} is not equal to @p 0:
 *     @llrref{LLRQ_LIBM_POWL_X86_64_ADD_QINT_22_07},
 *     @llrref{LLRQ_LIBM_POWL_X86_64_ADD_QINT_22_08},
 *     @llrref{LLRQ_LIBM_POWL_X86_64_ADD_QINT_22_09}
 *     1. Set @p ch to @p{ah - bh}.
 *        @llrref{LLRQ_LIBM_POWL_X86_64_ADD_QINT_22_07}
 *     2. Set @p chh to @p{ch >> 64}.
 *        @llrref{LLRQ_LIBM_POWL_X86_64_ADD_QINT_22_07}
 *     3. If @p chh is not equal to @p 0:
 *        @llrref{LLRQ_LIBM_POWL_X86_64_ADD_QINT_22_07},
 *        @llrref{LLRQ_LIBM_POWL_X86_64_ADD_QINT_22_15}
 *        1. Set @p ex to @p{__builtin_clzll(chh)}.
 *     4. Otherwise: @llrref{LLRQ_LIBM_POWL_X86_64_ADD_QINT_22_07},
 *        @llrref{LLRQ_LIBM_POWL_X86_64_ADD_QINT_22_16}
 *        1. Set @p ex to @p{64 + __builtin_clzll(ch)}.
 *     5. If @p ex is greater than @p 0:
 *        @llrref{LLRQ_LIBM_POWL_X86_64_ADD_QINT_22_08}
 *        1. Set @p ah to @p{ah << ex}.
 *        2. If @p ex is greater than or equal to @p k:
 *           1. Set @p bh to @p{b->rh << (ex - k)}.
 *        3. Otherwise:
 *           1. Set @p bh to @p{b->rh >> (k - ex)}.
 *        4. Set @p{r->ex} to @p{r->ex - ex}.
 *        5. Set @p ch to @p{ah - bh}.
 *        6. Set @p chh to @p{ch >> 64}.
 *        7. If @p chh is not equal to @p 0:
 *           @llrref{LLRQ_LIBM_POWL_X86_64_ADD_QINT_22_08},
 *           @llrref{LLRQ_LIBM_POWL_X86_64_ADD_QINT_22_15}
 *           1. Set @p ex to @p{__builtin_clzll(chh)}.
 *        8. Otherwise: @llrref{LLRQ_LIBM_POWL_X86_64_ADD_QINT_22_08},
 *           @llrref{LLRQ_LIBM_POWL_X86_64_ADD_QINT_22_16}
 *           1. Set @p ex to @p{64 + __builtin_clzll(ch)}.
 *     6. Set @p ch to @p{ch << ex}.
 *        @llrref{LLRQ_LIBM_POWL_X86_64_ADD_QINT_22_09}
 *     7. Set @p{r->ex} to @p{r->ex - ex}.
 *        @llrref{LLRQ_LIBM_POWL_X86_64_ADD_QINT_22_09}
 * 12. Otherwise: @llrref{LLRQ_LIBM_POWL_X86_64_ADD_QINT_22_10},
 *     @llrref{LLRQ_LIBM_POWL_X86_64_ADD_QINT_22_11}
 *     1. Call @p addu128() with the arguments @p ah, @p bh and @p{&ch}, and
 *        store the result in @p cy.
 *        @llrref{LLRQ_LIBM_POWL_X86_64_ADD_QINT_22_10}
 *     2. If @p cy is not equal to @p 0:
 *        @llrref{LLRQ_LIBM_POWL_X86_64_ADD_QINT_22_11}
 *        1. Set @p ch to @p{((u128) 1 << 127) | (ch >> 1)}.
 *        2. Set @p{r->ex} to @p{r->ex + 1}.
 * 13. Set @p{r->sgn} to @p sgn. @llrref{LLRQ_LIBM_POWL_X86_64_ADD_QINT_22_12}
 * 14. Set @p{r->rh} to @p ch. @llrref{LLRQ_LIBM_POWL_X86_64_ADD_QINT_22_12}
 * 15. Set @p{r->rl} to @p 0. @llrref{LLRQ_LIBM_POWL_X86_64_ADD_QINT_22_12}
 *
 * @calls
 * - cp_qint()
 * - cmp_qint_22()
 * - addu128()
 */
static inline void
add_qint_22 (qint64_t *r, const qint64_t *a, const qint64_t *b) {
  if (a->rh == 0) {
    cp_qint (r, b); // exact
    return;
  }

    if (b->rh == 0) {
    cp_qint (r, a); // exact
    return;
  }

  /* compare the absolute values of a and b */
  switch (cmp_qint_22 (a, b)) {
  case 0: /* |a| = |b| */
    if (a->sgn ^ b->sgn) { /* signs differ */
      cp_qint (r, &ZERO_Q); // exact
      return;
    }

    cp_qint (r, a);
    r->ex++; // exact
    return;

  case -1: { /* |a| < |b|: the sum of b and a is the same */
    /* MISRA C:2025 Rule 17.8 deviation: the operands are exchanged in the
     * parameters, so that the code below stays that of CORE-MATH. */
    const qint64_t *greater = b;
    b = a;
    a = greater;
    break;
  }
  }

  // From now on, |A| > |B|

  u128 ah = a->rh, bh = b->rh;

  int64_t m_ex = a->ex;
  uint64_t k = a->ex - b->ex;

  if (k > 0) {
    if (k >= 128) {
      bh = 0;
    } else {
      bh = bh >> k;
    }
  }

  /* now we have to add ah + bh, with error <= 1 ulp
     corresponding to the ignored part of bh */

  unsigned char sgn = a->sgn;
  uint64_t ex;
  u128 ch;

  r->ex = m_ex;

  if (a->sgn ^ b->sgn) { // subtraction case
    /* a and b have different signs: C = A + (-B) */
    ch = ah - bh;

    /* we cannot have ch=0 since |A| > |B| */
    uint64_t chh = ch >> 64;
    if (chh != 0) {
      ex = __builtin_clzll(chh);
    } else {
      ex = 64 + __builtin_clzll(ch);
    }

    /* ex < 128 since |A| > |B| */

    if (ex > 0)
      {
        /* shift A and B by ex bits to the left */
        ah = ah << ex;
        /* for B, we have to shift by k bits to the right and ex to the left */
        if (ex >= k) {
          bh = b->rh << (ex - k); // since ex < 128, the shift is well defined
        } else {
          bh = b->rh >> (k - ex);
        }
        /* since k < 128 (otherwise bh=0 and ch=ah thus ex=0), this shift is
           also well defined */
        r->ex -= ex;
        ch = ah - bh;

        /* we cannot have C=0 since |A| > |B| */
        chh = ch >> 64;
        if (chh != 0) {
          ex = __builtin_clzll(chh);
        } else {
          ex = 64 + __builtin_clzll(ch);
        }
        /* rounding error is bounded by 1 ulp(128) */
      }
    ch = ch << ex;
    /* if ex=1, the rounding error is multiplied by 2, thus < 2 ulp(128) */
    r->ex -= ex;
  } else { // addition case
    char cy = addu128 (ah, bh, &ch);

    if (cy) { // carry in the 128-bit addition
      ch = ((u128) 1 << 127) | (ch >> 1);
      r->ex ++;
    }
    /* In the addition case, the rounding error is bounded by 1 ulp(128) */
  }

  r->sgn = sgn;
  r->rh = ch;
  r->rl = 0;
}

/**
 * @funcname mul_qint
 *
 * @description
 * Multiplies the normalized qint64_t numbers at a and b and stores the product
 * at r, within 14 ulp of its 256-bit significand (CORE-MATH): the products of
 * the 64-bit words of the significands of degree 3 to 6 (the upper ones) are
 * added with their carries, those of lower degree and the lower halves of those
 * of degree 3 being left out (7 ulp), and the sum is shifted left by one bit
 * when its upper bit is 0 (14 ulp).
 *
 * @params
 * @table
 * @row{r, qint64_t *, [out] Where the product goes.}
 * @row{a, const qint64_t *, [in] The first number, normalized.}
 * @row{b, const qint64_t *, [in] The second number, normalized.}
 * @endtable
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{r33, u128, The product of word hh of @p a and word hh of @p b}
 * @row{r32, u128, The product of word hh of @p a and word hl of @p b}
 * @row{r23, u128, The product of word hl of @p a and word hh of @p b}
 * @row{r31, u128, The product of word hh of @p a and word lh of @p b}
 * @row{r13, u128, The product of word lh of @p a and word hh of @p b}
 * @row{r22, u128, The product of word hl of @p a and word hl of @p b}
 * @row{r30, u128, The product of word hh of @p a and word ll of @p b}
 * @row{r03, u128, The product of word ll of @p a and word hh of @p b}
 * @row{r21, u128, The product of word hl of @p a and word lh of @p b}
 * @row{r12, u128, The product of word lh of @p a and word hl of @p b}
 * @row{t6, u128, The upper 128 bits of the product}
 * @row{t5, u128, The next 64 bits of the product, then 128}
 * @row{t4, u128, The next 64 bits of the product}
 * @row{t3, u128, The sum of the upper halves of the products of degree 3}
 * @row{c5, u128, The carries into @p t6 from @p t5}
 * @row{c4, u128, The carries out of @p t4}
 * @row{ex, uint64_t, 1 if the product is less than 2, 0 if not}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBM_POWL_X86_64_MUL_QINT_01}: If the numbers at @p a and @p b
 *   are normalized, @p mul_qint() shall store at @p r their product,
 *   normalized, within 14 ulp of its 256-bit significand.
 *   @traced_from{SRQ_LIBM_POW_004, SRQ_LIBM_GEN_007}
 *   @traces_to{LLRQ_LIBM_POWL_X86_64_MUL_QINT_01,
 *     LLRQ_LIBM_POWL_X86_64_MUL_QINT_02, LLRQ_LIBM_POWL_X86_64_MUL_QINT_03,
 *     LLRQ_LIBM_POWL_X86_64_MUL_QINT_04}
 *
 * @llr
 * - @llrid{LLRQ_LIBM_POWL_X86_64_MUL_QINT_01}: @p mul_qint() shall set @p r33
 *   to @p{(u128)(a->hh) * (u128)(b->hh)}, @p r32 to @p{(u128)(a->hh) *
 *   (u128)(b->hl)}, @p r23 to @p{(u128)(a->hl) * (u128)(b->hh)}, @p r31 to
 *   @p{(u128)(a->hh) * (u128)(b->lh)}, @p r13 to @p{(u128)(a->lh) *
 *   (u128)(b->hh)}, @p r22 to @p{(u128)(a->hl) * (u128)(b->hl)}, @p r30 to
 *   @p{(u128)(a->hh) * (u128)(b->ll)}, @p r03 to @p{(u128)(a->ll) *
 *   (u128)(b->hh)}, @p r21 to @p{(u128)(a->hl) * (u128)(b->lh)}, @p r12 to
 *   @p{(u128)(a->lh) * (u128)(b->hl)}, @p t3 to @p{(r12 >> 64) + (r21 >> 64) +
 *   (r03 >> 64) + (r30 >> 64)}, then, calling @p addu128() five times, @p t4 to
 *   @p{r22 + t3 + r13 + r31} modulo 2 raised to the power 128 with its carries
 *   in @p c4 (@p r22 and @p t3, then @p r13, then @p r31), @p t5 to @p{r23 +
 *   (t4 >> 64) + r32} modulo 2 raised to the power 128 with its carries in
 *   @p c5 (@p r23 and @p{t4 >> 64}, then @p r32), @p t6 to @p{r33 + ((c5
 *   << 64) | (t5 >> 64)) + c4}, @p ex to 1 if the upper bit of @p t6 is 0 and
 *   to 0 if it is not (@p{!(t6 >> 127)}), and @p t5 to @p{(t5 << 64) | (t4 &
 *   (u128) 0xffffffffffffffff)}.
 *   @traced_from{HLRQ_LIBM_POWL_X86_64_MUL_QINT_01}
 * - @llrid{LLRQ_LIBM_POWL_X86_64_MUL_QINT_02}: If @p ex is then 1 (the upper
 *   bit of @p t6 is 0), @p mul_qint() shall set @p{r->rh} to @p{(t6 << 1) |
 *   (t5 >> 127)} and @p{r->rl} to @p{t5 << 1}.
 *   @traced_from{HLRQ_LIBM_POWL_X86_64_MUL_QINT_01}
 * - @llrid{LLRQ_LIBM_POWL_X86_64_MUL_QINT_03}: If @p ex is then 0 (the upper
 *   bit of @p t6 is 1), @p mul_qint() shall set @p{r->rh} to @p t6 and
 *   @p{r->rl} to @p t5.
 *   @traced_from{HLRQ_LIBM_POWL_X86_64_MUL_QINT_01}
 * - @llrid{LLRQ_LIBM_POWL_X86_64_MUL_QINT_04}: @p mul_qint() shall then set
 *   @p{r->ex} to @p{a->ex + b->ex + 1 - ex} and @p{r->sgn} to @p{a->sgn ^
 *   b->sgn}.
 *   @traced_from{HLRQ_LIBM_POWL_X86_64_MUL_QINT_01}
 *
 * @design
 * 1. Set @p r33 to @p{(u128)(a->hh) * (u128)(b->hh)}.
 *    @llrref{LLRQ_LIBM_POWL_X86_64_MUL_QINT_01}
 * 2. Set @p r32 to @p{(u128)(a->hh) * (u128)(b->hl)}.
 *    @llrref{LLRQ_LIBM_POWL_X86_64_MUL_QINT_01}
 * 3. Set @p r23 to @p{(u128)(a->hl) * (u128)(b->hh)}.
 *    @llrref{LLRQ_LIBM_POWL_X86_64_MUL_QINT_01}
 * 4. Set @p r31 to @p{(u128)(a->hh) * (u128)(b->lh)}.
 *    @llrref{LLRQ_LIBM_POWL_X86_64_MUL_QINT_01}
 * 5. Set @p r13 to @p{(u128)(a->lh) * (u128)(b->hh)}.
 *    @llrref{LLRQ_LIBM_POWL_X86_64_MUL_QINT_01}
 * 6. Set @p r22 to @p{(u128)(a->hl) * (u128)(b->hl)}.
 *    @llrref{LLRQ_LIBM_POWL_X86_64_MUL_QINT_01}
 * 7. Set @p r30 to @p{(u128)(a->hh) * (u128)(b->ll)}.
 *    @llrref{LLRQ_LIBM_POWL_X86_64_MUL_QINT_01}
 * 8. Set @p r03 to @p{(u128)(a->ll) * (u128)(b->hh)}.
 *    @llrref{LLRQ_LIBM_POWL_X86_64_MUL_QINT_01}
 * 9. Set @p r21 to @p{(u128)(a->hl) * (u128)(b->lh)}.
 *    @llrref{LLRQ_LIBM_POWL_X86_64_MUL_QINT_01}
 * 10. Set @p r12 to @p{(u128)(a->lh) * (u128)(b->hl)}.
 *     @llrref{LLRQ_LIBM_POWL_X86_64_MUL_QINT_01}
 * 11. Set @p t3 to @p{(r12 >> 64) + (r21 >> 64) + (r03 >> 64) + (r30 >> 64)}.
 *     @llrref{LLRQ_LIBM_POWL_X86_64_MUL_QINT_01}
 * 12. Call @p addu128() with the arguments @p r22, @p t3 and @p{&t4}, and store
 *     the result in @p c4. @llrref{LLRQ_LIBM_POWL_X86_64_MUL_QINT_01}
 * 13. Call @p addu128() with the arguments @p r13, @p t4 and @p{&t4}, and set
 *     @p c4 to @p c4 plus its result.
 *     @llrref{LLRQ_LIBM_POWL_X86_64_MUL_QINT_01}
 * 14. Call @p addu128() with the arguments @p r31, @p t4 and @p{&t4}, and set
 *     @p c4 to @p c4 plus its result.
 *     @llrref{LLRQ_LIBM_POWL_X86_64_MUL_QINT_01}
 * 15. Call @p addu128() with the arguments @p r23, @p{t4 >> 64} and @p{&t5},
 *     and store the result in @p c5. @llrref{LLRQ_LIBM_POWL_X86_64_MUL_QINT_01}
 * 16. Call @p addu128() with the arguments @p r32, @p t5 and @p{&t5}, and set
 *     @p c5 to @p c5 plus its result.
 *     @llrref{LLRQ_LIBM_POWL_X86_64_MUL_QINT_01}
 * 17. Set @p t6 to @p{r33 + ((c5 << 64) | (t5 >> 64)) + c4}.
 *     @llrref{LLRQ_LIBM_POWL_X86_64_MUL_QINT_01}
 * 18. Set @p ex to @p{!(t6 >> 127)}: @p 1 if @p{t6 >> 127} is equal to @p 0,
 *     and @p 0 if it is not. @llrref{LLRQ_LIBM_POWL_X86_64_MUL_QINT_01}
 * 19. Set @p t5 to @p{(t5 << 64) | (t4 & (u128) 0xffffffffffffffff)}.
 *     @llrref{LLRQ_LIBM_POWL_X86_64_MUL_QINT_01}
 * 20. If @p ex is not equal to @p 0: @llrref{LLRQ_LIBM_POWL_X86_64_MUL_QINT_02}
 *     1. Set @p{r->rh} to @p{(t6 << 1) | (t5 >> 127)}.
 *     2. Set @p{r->rl} to @p{t5 << 1}.
 * 21. Otherwise: @llrref{LLRQ_LIBM_POWL_X86_64_MUL_QINT_03}
 *     1. Set @p{r->rh} to @p t6.
 *     2. Set @p{r->rl} to @p t5.
 * 22. Set @p{r->ex} to @p{a->ex + b->ex + 1 - ex}.
 *     @llrref{LLRQ_LIBM_POWL_X86_64_MUL_QINT_04}
 * 23. Set @p{r->sgn} to @p{a->sgn ^ b->sgn}.
 *     @llrref{LLRQ_LIBM_POWL_X86_64_MUL_QINT_04}
 *
 * @calls
 * - addu128()
 */
static inline void
mul_qint (qint64_t *r, const qint64_t *a, const qint64_t *b) {
  u128 r33 = (u128)(a->hh) * (u128)(b->hh);

  u128 r32 = (u128)(a->hh) * (u128)(b->hl);
  u128 r23 = (u128)(a->hl) * (u128)(b->hh);

  u128 r31 = (u128)(a->hh) * (u128)(b->lh);
  u128 r13 = (u128)(a->lh) * (u128)(b->hh);
  u128 r22 = (u128)(a->hl) * (u128)(b->hl);

  u128 r30 = (u128)(a->hh) * (u128)(b->ll);
  u128 r03 = (u128)(a->ll) * (u128)(b->hh);
  u128 r21 = (u128)(a->hl) * (u128)(b->lh);
  u128 r12 = (u128)(a->lh) * (u128)(b->hl);

  u128 t6, t5, t4, t3;
  u128 c5, c4;

  t3 = (r12 >> 64) + (r21 >> 64) + (r03 >> 64) + (r30 >> 64);
  /* no overflow since each term is < 2^64, thus the sum < 2^66 */

  /* t3 is the sum of the terms of "degree" 3 divided by 2^64 */

  c4 = addu128 (r22, t3, &t4);
  c4 += addu128 (r13, t4, &t4);
  c4 += addu128 (r31, t4, &t4);

  /* (c4:1,t4:128) is the sum of the terms of "degree" 3 and 4 */

  c5 = addu128 (r23, t4 >> 64, &t5);
  c5 += addu128 (r32, t5, &t5);

  /* (c5:1,t5:128,low(t4):64) is the sum of the terms of "degree" 3 to 5 */

  t6 = r33 + ((c5 << 64) | (t5 >> 64)) + c4;

  /* (t6:128,low(t5):64,low(t4):64) is the sum of the terms of "degree" 3-6 */

  /* No carry can happen since the full product of the significands is
     bounded by 2^512.
     The approximated sum is:
     t6 (128 bits) + low(t5) (64 bits) + low(t4) (64 bits) + low(t3) (64 bits)
     with error bounded by:
     * 3*(B-1)^2/B^2 ulp for the neglected terms of "degree" 2: r20 + r11 + r02
     * 2*(B-1)^2/B^3 ulp for the neglected terms of "degree" 1: r10 + r01
     * 1*(B-1)^2/B^4 ulp for the neglected term of "degree" 0: r00
     * 1 ulp for each of the neglected low parts of r12, r21, r03 and r30
       thus 4 ulps in total
     The sum of the first three terms is less than 3, thus bounded by 3 ulps.
     This yields an error bound of 7 ulps so far.
  */

  uint64_t ex = !(t6 >> 127);

  t5 = (t5 << 64) | (t4 & (u128) 0xffffffffffffffff);
  if (ex) { /* ex=1 */
    r->rh = (t6 << 1) | (t5 >> 127);
    r->rl = t5 << 1;
    /* the previous rounding error is multiplied by 2, thus < 14 ulps now */
  }
  else { /* ex=0 */
    r->rh = t6;
    r->rl = t5;
    /* error < 7 ulps */
  }

  r->ex = a->ex + b->ex + 1 - ex;

  r->sgn = a->sgn ^ b->sgn;
}

/**
 * @funcname mul_qint_41
 *
 * @description
 * Multiplies the normalized qint64_t number at a by the upper word hh of the
 * significand of b (its other words ignored) and stores the product at r,
 * within 2 ulp of its 256-bit significand (CORE-MATH), as mul_qint() does: the
 * lower half of the product of ll and hh is left out.
 *
 * @params
 * @table
 * @row{r, qint64_t *, [out] Where the product goes.}
 * @row{a, const qint64_t *, [in] The first number, normalized.}
 * @row{b, const qint64_t *, [in] The second number, normalized.}
 * @endtable
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{r33, u128, The product of word hh of @p a and word hh of @p b}
 * @row{r23, u128, The product of word hl of @p a and word hh of @p b}
 * @row{r13, u128, The product of word lh of @p a and word hh of @p b}
 * @row{r03, u128, The product of word ll of @p a and word hh of @p b}
 * @row{t6, u128, The upper 128 bits of the product}
 * @row{t5, u128, The next 64 bits of the product, then 128}
 * @row{t4, u128, The next 64 bits of the product}
 * @row{t3, u128, The upper half of @p r03}
 * @row{c5, u128, The carry into @p t6 from @p t5}
 * @row{c4, u128, The carry out of @p t4}
 * @row{ex, uint64_t, 1 if the product is less than 2, 0 if not}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBM_POWL_X86_64_MUL_QINT_41_01}: If the numbers at @p a and
 *   @p b are normalized, @p mul_qint_41() shall store at @p r the product of
 *   the number at @p a and the upper word of the significand of @p b with its
 *   exponent and sign, normalized, within 2 ulp of its 256-bit significand.
 *   @traced_from{SRQ_LIBM_POW_004, SRQ_LIBM_GEN_007}
 *   @traces_to{LLRQ_LIBM_POWL_X86_64_MUL_QINT_41_01,
 *     LLRQ_LIBM_POWL_X86_64_MUL_QINT_41_02,
 *     LLRQ_LIBM_POWL_X86_64_MUL_QINT_41_03,
 *     LLRQ_LIBM_POWL_X86_64_MUL_QINT_41_04}
 *
 * @llr
 * - @llrid{LLRQ_LIBM_POWL_X86_64_MUL_QINT_41_01}: @p mul_qint_41() shall set
 *   @p r33 to @p{(u128)(a->hh) * (u128)(b->hh)}, @p r23 to @p{(u128)(a->hl) *
 *   (u128)(b->hh)}, @p r13 to @p{(u128)(a->lh) * (u128)(b->hh)}, @p r03 to
 *   @p{(u128)(a->ll) * (u128)(b->hh)}, @p t3 to @p{r03 >> 64}, then, calling
 *   @p addu128() twice, @p t4 to @p{r13 + t3} modulo 2 raised to the power 128
 *   with its carry in @p c4, @p t5 to @p{r23 + (t4 >> 64)} modulo 2 raised to
 *   the power 128 with its carry in @p c5, @p t6 to @p{r33 + ((c5 << 64) |
 *   (t5 >> 64)) + c4}, @p ex to 1 if the upper bit of @p t6 is 0 and to 0 if it
 *   is not (@p{!(t6 >> 127)}), and @p t5 to @p{(t5 << 64) | (t4 & (u128)
 *   0xffffffffffffffff)}.
 *   @traced_from{HLRQ_LIBM_POWL_X86_64_MUL_QINT_41_01}
 * - @llrid{LLRQ_LIBM_POWL_X86_64_MUL_QINT_41_02}: If @p ex is then 1 (the upper
 *   bit of @p t6 is 0), @p mul_qint_41() shall set @p{r->rh} to @p{(t6 << 1) |
 *   (t5 >> 127)} and @p{r->rl} to @p{t5 << 1}.
 *   @traced_from{HLRQ_LIBM_POWL_X86_64_MUL_QINT_41_01}
 * - @llrid{LLRQ_LIBM_POWL_X86_64_MUL_QINT_41_03}: If @p ex is then 0 (the upper
 *   bit of @p t6 is 1), @p mul_qint_41() shall set @p{r->rh} to @p t6 and
 *   @p{r->rl} to @p t5.
 *   @traced_from{HLRQ_LIBM_POWL_X86_64_MUL_QINT_41_01}
 * - @llrid{LLRQ_LIBM_POWL_X86_64_MUL_QINT_41_04}: @p mul_qint_41() shall then
 *   set @p{r->ex} to @p{a->ex + b->ex + 1 - ex} and @p{r->sgn} to @p{a->sgn ^
 *   b->sgn}.
 *   @traced_from{HLRQ_LIBM_POWL_X86_64_MUL_QINT_41_01}
 *
 * @design
 * 1. Set @p r33 to @p{(u128)(a->hh) * (u128)(b->hh)}.
 *    @llrref{LLRQ_LIBM_POWL_X86_64_MUL_QINT_41_01}
 * 2. Set @p r23 to @p{(u128)(a->hl) * (u128)(b->hh)}.
 *    @llrref{LLRQ_LIBM_POWL_X86_64_MUL_QINT_41_01}
 * 3. Set @p r13 to @p{(u128)(a->lh) * (u128)(b->hh)}.
 *    @llrref{LLRQ_LIBM_POWL_X86_64_MUL_QINT_41_01}
 * 4. Set @p r03 to @p{(u128)(a->ll) * (u128)(b->hh)}.
 *    @llrref{LLRQ_LIBM_POWL_X86_64_MUL_QINT_41_01}
 * 5. Set @p t3 to @p{r03 >> 64}. @llrref{LLRQ_LIBM_POWL_X86_64_MUL_QINT_41_01}
 * 6. Call @p addu128() with the arguments @p r13, @p t3 and @p{&t4}, and store
 *    the result in @p c4. @llrref{LLRQ_LIBM_POWL_X86_64_MUL_QINT_41_01}
 * 7. Call @p addu128() with the arguments @p r23, @p{t4 >> 64} and @p{&t5}, and
 *    store the result in @p c5. @llrref{LLRQ_LIBM_POWL_X86_64_MUL_QINT_41_01}
 * 8. Set @p t6 to @p{r33 + ((c5 << 64) | (t5 >> 64)) + c4}.
 *    @llrref{LLRQ_LIBM_POWL_X86_64_MUL_QINT_41_01}
 * 9. Set @p ex to @p{!(t6 >> 127)}: @p 1 if @p{t6 >> 127} is equal to @p 0, and
 *    @p 0 if it is not. @llrref{LLRQ_LIBM_POWL_X86_64_MUL_QINT_41_01}
 * 10. Set @p t5 to @p{(t5 << 64) | (t4 & (u128) 0xffffffffffffffff)}.
 *     @llrref{LLRQ_LIBM_POWL_X86_64_MUL_QINT_41_01}
 * 11. If @p ex is not equal to @p 0:
 *     @llrref{LLRQ_LIBM_POWL_X86_64_MUL_QINT_41_02}
 *     1. Set @p{r->rh} to @p{(t6 << 1) | (t5 >> 127)}.
 *     2. Set @p{r->rl} to @p{t5 << 1}.
 * 12. Otherwise: @llrref{LLRQ_LIBM_POWL_X86_64_MUL_QINT_41_03}
 *     1. Set @p{r->rh} to @p t6.
 *     2. Set @p{r->rl} to @p t5.
 * 13. Set @p{r->ex} to @p{a->ex + b->ex + 1 - ex}.
 *     @llrref{LLRQ_LIBM_POWL_X86_64_MUL_QINT_41_04}
 * 14. Set @p{r->sgn} to @p{a->sgn ^ b->sgn}.
 *     @llrref{LLRQ_LIBM_POWL_X86_64_MUL_QINT_41_04}
 *
 * @calls
 * - addu128()
 */
static inline void
mul_qint_41 (qint64_t *r, const qint64_t *a, const qint64_t *b) {
  u128 r33 = (u128)(a->hh) * (u128)(b->hh);

  u128 r23 = (u128)(a->hl) * (u128)(b->hh);

  u128 r13 = (u128)(a->lh) * (u128)(b->hh);

  u128 r03 = (u128)(a->ll) * (u128)(b->hh);

  u128 t6, t5, t4, t3;
  u128 c5, c4;

  t3 = r03 >> 64;

  /* t3 is the term of "degree" 3 divided by 2^64 */

  c4 = addu128 (r13, t3, &t4);

  /* (c4:1,t4:128) is the sum of the terms of "degree" 3 and 4 */

  c5 = addu128 (r23, t4 >> 64, &t5);

  /* (c5:1,t5:128,low(t4):64) is the sum of the terms of "degree" 3 to 5 */

  t6 = r33 + ((c5 << 64) | (t5 >> 64)) + c4;

  /* (t6:128,low(t5):64,low(t4):64) is the sum of the terms of "degree" 3-6 */

  /* No carry can happen since the full product of the significands is
     bounded by 2^512.
     The approximated sum is:
     t6 (128 bits) + low(t5) (64 bits) + low(t4) (64 bits) + low(t3) (64 bits)
     with error bounded by 1 ulp for the neglected low part of r03.
  */

  uint64_t ex = !(t6 >> 127);

  t5 = (t5 << 64) | (t4 & (u128) 0xffffffffffffffff);
  if (ex) { /* ex=1 */
    r->rh = (t6 << 1) | (t5 >> 127);
    r->rl = t5 << 1;
    /* the previous rounding error is multiplied by 2, thus < 2 ulps now */
  }
  else { /* ex=0 */
    r->rh = t6;
    r->rl = t5;
    /* error < 1 ulp */
  }

  r->ex = a->ex + b->ex + 1 - ex;

  r->sgn = a->sgn ^ b->sgn;
}

/**
 * @funcname mul_qint_22
 *
 * @description
 * Multiplies the upper two words (hh and hl) of the significands of the
 * normalized qint64_t numbers at a and b, the other words ignored, and stores
 * the product, exact on 256 bits, at r (CORE-MATH).
 *
 * @params
 * @table
 * @row{r, qint64_t *, [out] Where the product goes.}
 * @row{a, const qint64_t *, [in] The first number, normalized.}
 * @row{b, const qint64_t *, [in] The second number, normalized.}
 * @endtable
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{r33, u128, The product of word hh of @p a and word hh of @p b}
 * @row{r32, u128, The product of word hh of @p a and word hl of @p b}
 * @row{r23, u128, The product of word hl of @p a and word hh of @p b}
 * @row{r22, u128, The product of word hl of @p a and word hl of @p b}
 * @row{t6, u128, The upper 128 bits of the product}
 * @row{t5, u128, The next 64 bits of the product, then 128}
 * @row{t4, u128, The next 64 bits of the product}
 * @row{c5, u128, The carries into @p t6 from @p t5}
 * @row{ex, uint64_t, 1 if the product is less than 2, 0 if not}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBM_POWL_X86_64_MUL_QINT_22_01}: If the numbers at @p a and
 *   @p b are normalized, @p mul_qint_22() shall store at @p r the product of
 *   the numbers made of their exponents, signs and the upper two words of their
 *   significands, exactly.
 *   @traced_from{SRQ_LIBM_POW_004}
 *   @traces_to{LLRQ_LIBM_POWL_X86_64_MUL_QINT_22_01,
 *     LLRQ_LIBM_POWL_X86_64_MUL_QINT_22_02,
 *     LLRQ_LIBM_POWL_X86_64_MUL_QINT_22_03,
 *     LLRQ_LIBM_POWL_X86_64_MUL_QINT_22_04}
 *
 * @llr
 * - @llrid{LLRQ_LIBM_POWL_X86_64_MUL_QINT_22_01}: @p mul_qint_22() shall set
 *   @p r33 to @p{(u128)(a->hh) * (u128)(b->hh)}, @p r32 to @p{(u128)(a->hh) *
 *   (u128)(b->hl)}, @p r23 to @p{(u128)(a->hl) * (u128)(b->hh)}, @p r22 to
 *   @p{(u128)(a->hl) * (u128)(b->hl)}, @p t4 to @p r22, then, calling
 *   @p addu128() twice, @p t5 to @p{r23 + (t4 >> 64) + r32} modulo 2 raised to
 *   the power 128 with its carries in @p c5 (@p r23 and @p{t4 >> 64}, then
 *   @p r32), @p t6 to @p{r33 + ((c5 << 64) | (t5 >> 64))}, @p ex to 1 if the
 *   upper bit of @p t6 is 0 and to 0 if it is not (@p{!(t6 >> 127)}), and @p t5
 *   to @p{(t5 << 64) | (t4 & (u128) 0xffffffffffffffff)}.
 *   @traced_from{HLRQ_LIBM_POWL_X86_64_MUL_QINT_22_01}
 * - @llrid{LLRQ_LIBM_POWL_X86_64_MUL_QINT_22_02}: If @p ex is then 1 (the upper
 *   bit of @p t6 is 0), @p mul_qint_22() shall set @p{r->rh} to @p{(t6 << 1) |
 *   (t5 >> 127)} and @p{r->rl} to @p{t5 << 1}.
 *   @traced_from{HLRQ_LIBM_POWL_X86_64_MUL_QINT_22_01}
 * - @llrid{LLRQ_LIBM_POWL_X86_64_MUL_QINT_22_03}: If @p ex is then 0 (the upper
 *   bit of @p t6 is 1), @p mul_qint_22() shall set @p{r->rh} to @p t6 and
 *   @p{r->rl} to @p t5.
 *   @traced_from{HLRQ_LIBM_POWL_X86_64_MUL_QINT_22_01}
 * - @llrid{LLRQ_LIBM_POWL_X86_64_MUL_QINT_22_04}: @p mul_qint_22() shall then
 *   set @p{r->ex} to @p{a->ex + b->ex + 1 - ex} and @p{r->sgn} to @p{a->sgn ^
 *   b->sgn}.
 *   @traced_from{HLRQ_LIBM_POWL_X86_64_MUL_QINT_22_01}
 *
 * @design
 * 1. Set @p r33 to @p{(u128)(a->hh) * (u128)(b->hh)}.
 *    @llrref{LLRQ_LIBM_POWL_X86_64_MUL_QINT_22_01}
 * 2. Set @p r32 to @p{(u128)(a->hh) * (u128)(b->hl)}.
 *    @llrref{LLRQ_LIBM_POWL_X86_64_MUL_QINT_22_01}
 * 3. Set @p r23 to @p{(u128)(a->hl) * (u128)(b->hh)}.
 *    @llrref{LLRQ_LIBM_POWL_X86_64_MUL_QINT_22_01}
 * 4. Set @p r22 to @p{(u128)(a->hl) * (u128)(b->hl)}.
 *    @llrref{LLRQ_LIBM_POWL_X86_64_MUL_QINT_22_01}
 * 5. Set @p t4 to @p r22. @llrref{LLRQ_LIBM_POWL_X86_64_MUL_QINT_22_01}
 * 6. Call @p addu128() with the arguments @p r23, @p{t4 >> 64} and @p{&t5}, and
 *    store the result in @p c5. @llrref{LLRQ_LIBM_POWL_X86_64_MUL_QINT_22_01}
 * 7. Call @p addu128() with the arguments @p r32, @p t5 and @p{&t5}, and set
 *    @p c5 to @p c5 plus its result.
 *    @llrref{LLRQ_LIBM_POWL_X86_64_MUL_QINT_22_01}
 * 8. Set @p t6 to @p{r33 + ((c5 << 64) | (t5 >> 64))}.
 *    @llrref{LLRQ_LIBM_POWL_X86_64_MUL_QINT_22_01}
 * 9. Set @p ex to @p{!(t6 >> 127)}: @p 1 if @p{t6 >> 127} is equal to @p 0, and
 *    @p 0 if it is not. @llrref{LLRQ_LIBM_POWL_X86_64_MUL_QINT_22_01}
 * 10. Set @p t5 to @p{(t5 << 64) | (t4 & (u128) 0xffffffffffffffff)}.
 *     @llrref{LLRQ_LIBM_POWL_X86_64_MUL_QINT_22_01}
 * 11. If @p ex is not equal to @p 0:
 *     @llrref{LLRQ_LIBM_POWL_X86_64_MUL_QINT_22_02}
 *     1. Set @p{r->rh} to @p{(t6 << 1) | (t5 >> 127)}.
 *     2. Set @p{r->rl} to @p{t5 << 1}.
 * 12. Otherwise: @llrref{LLRQ_LIBM_POWL_X86_64_MUL_QINT_22_03}
 *     1. Set @p{r->rh} to @p t6.
 *     2. Set @p{r->rl} to @p t5.
 * 13. Set @p{r->ex} to @p{a->ex + b->ex + 1 - ex}.
 *     @llrref{LLRQ_LIBM_POWL_X86_64_MUL_QINT_22_04}
 * 14. Set @p{r->sgn} to @p{a->sgn ^ b->sgn}.
 *     @llrref{LLRQ_LIBM_POWL_X86_64_MUL_QINT_22_04}
 *
 * @calls
 * - addu128()
 */
static inline void
mul_qint_22 (qint64_t *r, const qint64_t *a, const qint64_t *b) {
  u128 r33 = (u128)(a->hh) * (u128)(b->hh);

  u128 r32 = (u128)(a->hh) * (u128)(b->hl);
  u128 r23 = (u128)(a->hl) * (u128)(b->hh);

  u128 r22 = (u128)(a->hl) * (u128)(b->hl);

  u128 t6, t5, t4;
  u128 c5;

  t4 = r22;

  c5 = addu128 (r23, t4 >> 64, &t5);
  c5 += addu128 (r32, t5, &t5);

  /* (c5:1,t5:128,low(t4):64) is the sum of the terms of "degree" 3 to 5 */

  t6 = r33 + ((c5 << 64) | (t5 >> 64));

  /* (t6:128,low(t5):64,low(t4):64) is the sum of the terms of "degree" 3-6 */

  /* No carry can happen since the full product of the significands is
     bounded by 2^512.
     The exact sum is:
     t6 (128 bits) + low(t5) (64 bits) + low(t4) (64 bits)
  */

  uint64_t ex = !(t6 >> 127);

  t5 = (t5 << 64) | (t4 & (u128) 0xffffffffffffffff);
  if (ex) { /* ex=1 */
    r->rh = (t6 << 1) | (t5 >> 127);
    r->rl = t5 << 1;
  }
  else { /* ex=0 */
    r->rh = t6;
    r->rl = t5;
  }

  r->ex = a->ex + b->ex + 1 - ex;

  r->sgn = a->sgn ^ b->sgn;
}

/**
 * @funcname mul_qint_11
 *
 * @description
 * Multiplies the upper words hh of the significands of the normalized qint64_t
 * numbers at a and b, the other words ignored, and stores the product, exact on
 * 128 bits, at r (CORE-MATH).
 *
 * @params
 * @table
 * @row{r, qint64_t *, [out] Where the product goes.}
 * @row{a, const qint64_t *, [in] The first number, normalized.}
 * @row{b, const qint64_t *, [in] The second number, normalized.}
 * @endtable
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{t6, u128, The product of the upper words}
 * @row{ex, uint64_t, 1 if the product is less than 2, 0 if not}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBM_POWL_X86_64_MUL_QINT_11_01}: If the numbers at @p a and
 *   @p b are normalized, @p mul_qint_11() shall store at @p r the product of
 *   the numbers made of their exponents, signs and the upper words of their
 *   significands, exactly.
 *   @traced_from{SRQ_LIBM_POW_004}
 *   @traces_to{LLRQ_LIBM_POWL_X86_64_MUL_QINT_11_01}
 *
 * @llr
 * - @llrid{LLRQ_LIBM_POWL_X86_64_MUL_QINT_11_01}: @p mul_qint_11() shall set
 *   @p t6 to @p{(u128)(a->hh) * (u128)(b->hh)}, @p ex to 1 if the upper bit of
 *   @p t6 is 0 and to 0 if it is not (@p{!(t6 >> 127)}), @p{r->rh} to @p{t6 <<
 *   ex}, @p{r->rl} to 0, @p{r->ex} to @p{a->ex + b->ex + 1 - ex} and @p{r->sgn}
 *   to @p{a->sgn ^ b->sgn}.
 *   @traced_from{HLRQ_LIBM_POWL_X86_64_MUL_QINT_11_01}
 *
 * @design
 * 1. Set @p t6 to @p{(u128)(a->hh) * (u128)(b->hh)}.
 *    @llrref{LLRQ_LIBM_POWL_X86_64_MUL_QINT_11_01}
 * 2. Set @p ex to @p{!(t6 >> 127)}: @p 1 if @p{t6 >> 127} is equal to @p 0, and
 *    @p 0 if it is not. @llrref{LLRQ_LIBM_POWL_X86_64_MUL_QINT_11_01}
 * 3. Set @p{r->rh} to @p{t6 << ex}.
 *    @llrref{LLRQ_LIBM_POWL_X86_64_MUL_QINT_11_01}
 * 4. Set @p{r->rl} to @p 0. @llrref{LLRQ_LIBM_POWL_X86_64_MUL_QINT_11_01}
 * 5. Set @p{r->ex} to @p{a->ex + b->ex + 1 - ex}.
 *    @llrref{LLRQ_LIBM_POWL_X86_64_MUL_QINT_11_01}
 * 6. Set @p{r->sgn} to @p{a->sgn ^ b->sgn}.
 *    @llrref{LLRQ_LIBM_POWL_X86_64_MUL_QINT_11_01}
 *
 * @calls
 * None.
 */
static inline void
mul_qint_11 (qint64_t *r, const qint64_t *a, const qint64_t *b) {
  u128 t6 = (u128)(a->hh) * (u128)(b->hh);
  uint64_t ex = !(t6 >> 127);

  /* ex can be 0 or 1 */

  r->rh = t6 << ex;
  r->rl = 0;
  r->ex = a->ex + b->ex + 1 - ex;
  r->sgn = a->sgn ^ b->sgn;
}

/**
 * @funcname get_rounding_mode
 *
 * @description
 * Returns the current rounding direction (CORE-MATH's code for other
 * architectures than x86_64: fegetround() of JetOS's fenv).
 *
 * @return The rounding direction: @p{FE_TONEAREST}, @p{FE_UPWARD},
 * @p{FE_DOWNWARD} or @p{FE_TOWARDZERO}.
 *
 * @globals
 * None.
 *
 * @locals
 * None.
 *
 * @hlr
 * - @hlrid{HLRQ_LIBM_POWL_X86_64_GET_ROUNDING_MODE_01}: @p get_rounding_mode()
 *   shall return the current rounding direction.
 *   @traced_from{SRQ_LIBM_POW_004}
 *   @traces_to{LLRQ_LIBM_POWL_X86_64_GET_ROUNDING_MODE_01}
 *
 * @llr
 * - @llrid{LLRQ_LIBM_POWL_X86_64_GET_ROUNDING_MODE_01}: @p get_rounding_mode()
 *   shall call @p fegetround() once and return its result.
 *   @traced_from{HLRQ_LIBM_POWL_X86_64_GET_ROUNDING_MODE_01}
 *
 * @design
 * 1. Call @p fegetround(), and return its result.
 *    @llrref{LLRQ_LIBM_POWL_X86_64_GET_ROUNDING_MODE_01}
 *
 * @calls
 * - fegetround()
 */
static inline int get_rounding_mode (void)
{
  return fegetround ();
}

/**
 * @funcname split
 *
 * @description
 * Splits |x|, for a long double x of exponent 0 (1 <= |x| < 2), into two
 * doubles: rh, the upper 33 bits of its significand, and rl, the lower 31,
 * with |x| = rh + rl exactly (1 <= rh <= 2, rl < 2^-32): each part is put into
 * the fraction of a double whose exponent gives its lowest bit its weight
 * (2^-63, 2^-32) and the implicit bit is taken away (2^-11, 2^20).
 *
 * @params
 * @table
 * @row{rh, double *, [out] Where the upper part goes.}
 * @row{rl, double *, [out] Where the lower part goes.}
 * @row{x, long double, [in] The long double, of exponent 0.}
 * @endtable
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{cvt_x, b80u80_t, @p x and its fields}
 * @row{cvt_w, b64u64_t, A double built from its bits}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBM_POWL_X86_64_SPLIT_01}: If the magnitude of @p x is in [1,
 *   2), @p split() shall store at @p rh the magnitude of @p x with its lower 31
 *   bits 0 and at @p rl those 31 bits, so that their sum is the magnitude of
 *   @p x exactly.
 *   @traced_from{SRQ_LIBM_POW_004}
 *   @traces_to{LLRQ_LIBM_POWL_X86_64_SPLIT_01}
 *
 * @llr
 * - @llrid{LLRQ_LIBM_POWL_X86_64_SPLIT_01}: @p split() shall set @p{cvt_x.f} to
 *   @p x, @p{cvt_w.u} to @p{(0x3f4ull << (64 - 12)) | (cvt_x.m & ((1ull
 *   << 31) - 1ull))}, @p{*rl} to @p{cvt_w.f - 0x1p-11}, @p{cvt_w.u} to
 *   @p{(0x413ull << (64 - 12)) | (cvt_x.m >> 31)} and @p{*rh} to @p{cvt_w.f -
 *   0x1p20}.
 *   @traced_from{HLRQ_LIBM_POWL_X86_64_SPLIT_01}
 *
 * @design
 * 1. Set @p{cvt_x.f} to @p x. @llrref{LLRQ_LIBM_POWL_X86_64_SPLIT_01}
 * 2. Set @p{cvt_w.u} to @p{(0x3f4ull << (64 - 12)) | (cvt_x.m & ((1ull << 31) -
 *    1ull))}. @llrref{LLRQ_LIBM_POWL_X86_64_SPLIT_01}
 * 3. Set @p{*rl} to @p{cvt_w.f - 0x1p-11}.
 *    @llrref{LLRQ_LIBM_POWL_X86_64_SPLIT_01}
 * 4. Set @p{cvt_w.u} to @p{(0x413ull << (64 - 12)) | (cvt_x.m >> 31)}.
 *    @llrref{LLRQ_LIBM_POWL_X86_64_SPLIT_01}
 * 5. Set @p{*rh} to @p{cvt_w.f - 0x1p20}.
 *    @llrref{LLRQ_LIBM_POWL_X86_64_SPLIT_01}
 *
 * @calls
 * None.
 */
static inline
void split(double* rh, double* rl, long double x) {
	b80u80_t cvt_x; cvt_x.f = x;
	b64u64_t cvt_w;

	// Keep low 31 bits of x's mantissa. Since the lowest bit should have
	// weight 2^-63, the exponent should be set to -11 (that is, 0x3f4)
	cvt_w.u = (0x3f4ull << (64 - 12)) | (cvt_x.m & ((1ull << 31) - 1ull));
	*rl = cvt_w.f - 0x1p-11;

	// Lowest bit here has weight 2^(-63 + 31) = 2^-32, so exponent should
	// be
	// -32 + 52, i.e. 20, or 0x413. Note how the explicit 1 bit of x helps
	// here.
	cvt_w.u = (0x413ull << (64 - 12)) | (cvt_x.m >> 31);
	*rh = cvt_w.f - 0x1p20;
}

/**
 * @funcname fast_two_sum
 *
 * @description
 * Computes a + b as the double-double rh + rl (Dekker's Fast2Sum): rh the
 * rounded sum, rl the rounding error; for a = 0 or |a| >= |b| (or ulp(a) >=
 * ulp(b)), |rl| <= 2^-52 |rh| and |rh + rl - (a + b)| <= 2^-105 |rh| in any
 * rounding direction (CORE-MATH, after S. Corbineau and P. Zimmermann, Note on
 * FastTwoSum with Directed Roundings, 2024).
 *
 * @params
 * @table
 * @row{rh, double *, [out] Where the upper part of the result goes.}
 * @row{rl, double *, [out] Where the lower part goes.}
 * @row{a, double, [in] The first term.}
 * @row{b, double, [in] The second term.}
 * @endtable
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{e, double, The part of @p b in the rounded sum}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBM_POWL_X86_64_FAST_TWO_SUM_01}: If @p a is 0 or not less
 *   than @p b in magnitude, @p fast_two_sum() shall store at @p rh the sum
 *   @p a + @p b rounded and at @p rl a double such that the sum of the two is
 *   within 2 raised to the power -105 of @p rh of @p a + @p b.
 *   @traced_from{SRQ_LIBM_POW_004}
 *   @traces_to{LLRQ_LIBM_POWL_X86_64_FAST_TWO_SUM_01}
 *
 * @llr
 * - @llrid{LLRQ_LIBM_POWL_X86_64_FAST_TWO_SUM_01}: @p fast_two_sum() shall set
 *   @p{*rh} to @p{a + b}, @p e to @p{*rh - a} and @p{*rl} to @p{b - e}.
 *   @traced_from{HLRQ_LIBM_POWL_X86_64_FAST_TWO_SUM_01}
 *
 * @design
 * 1. Set @p{*rh} to @p{a + b}. @llrref{LLRQ_LIBM_POWL_X86_64_FAST_TWO_SUM_01}
 * 2. Set @p e to @p{*rh - a}. @llrref{LLRQ_LIBM_POWL_X86_64_FAST_TWO_SUM_01}
 * 3. Set @p{*rl} to @p{b - e}. @llrref{LLRQ_LIBM_POWL_X86_64_FAST_TWO_SUM_01}
 *
 * @calls
 * None.
 */
static inline
void fast_two_sum(double* rh, double* rl, double a, double b) {
	*rh = a + b;
	double e = *rh - a;
	*rl = b - e;
}

/**
 * @funcname two_sum
 *
 * @description
 * Computes a + b as the double-double rh + rl (Knuth's TwoSum): rh the rounded
 * sum, rl the rounding error, exact when the rounding direction is to nearest,
 * whatever the magnitudes of a and b.
 *
 * @params
 * @table
 * @row{rh, double *, [out] Where the upper part of the result goes.}
 * @row{rl, double *, [out] Where the lower part goes.}
 * @row{a, double, [in] The first term.}
 * @row{b, double, [in] The second term.}
 * @endtable
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{ap, double, The part of @p a in the rounded sum}
 * @row{bp, double, The part of @p b in the rounded sum}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBM_POWL_X86_64_TWO_SUM_01}: @p two_sum() shall store at @p rh
 *   the sum @p a + @p b rounded and at @p rl its rounding error, so that the
 *   sum of the two is @p a + @p b exactly when the rounding direction is to
 *   nearest.
 *   @traced_from{SRQ_LIBM_POW_004}
 *   @traces_to{LLRQ_LIBM_POWL_X86_64_TWO_SUM_01}
 *
 * @llr
 * - @llrid{LLRQ_LIBM_POWL_X86_64_TWO_SUM_01}: @p two_sum() shall set @p{*rh} to
 *   @p{a + b}, @p ap to @p{*rh - b}, @p bp to @p{*rh - ap} and @p{*rl} to
 *   @p{(a - ap) + (b - bp)}.
 *   @traced_from{HLRQ_LIBM_POWL_X86_64_TWO_SUM_01}
 *
 * @design
 * 1. Set @p{*rh} to @p{a + b}. @llrref{LLRQ_LIBM_POWL_X86_64_TWO_SUM_01}
 * 2. Set @p ap to @p{*rh - b}. @llrref{LLRQ_LIBM_POWL_X86_64_TWO_SUM_01}
 * 3. Set @p bp to @p{*rh - ap}. @llrref{LLRQ_LIBM_POWL_X86_64_TWO_SUM_01}
 * 4. Set @p{*rl} to @p{(a - ap) + (b - bp)}.
 *    @llrref{LLRQ_LIBM_POWL_X86_64_TWO_SUM_01}
 *
 * @calls
 * None.
 */
static inline
void two_sum(double* rh, double* rl, double a, double b) {
	*rh = a + b;
	double ap = *rh - b;
	double bp = *rh - ap;
	*rl = (a - ap) + (b - bp);
}

/**
 * @funcname high_sum
 *
 * @description
 * Computes an approximation of a + bh + bl as the double-double rh + rl:
 * fast_two_sum() of a and bh, its error added to bl (a = 0 or |a| >= |bh|).
 *
 * @params
 * @table
 * @row{rh, double *, [out] Where the upper part of the result goes.}
 * @row{rl, double *, [out] Where the lower part goes.}
 * @row{a, double, [in] The first term.}
 * @row{bh, double, [in] The upper part of the second term.}
 * @row{bl, double, [in] The lower part of the second term.}
 * @endtable
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{e, double, The rounding error of a + bh}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBM_POWL_X86_64_HIGH_SUM_01}: If @p a is 0 or not less than
 *   @p bh in magnitude, @p high_sum() shall store at @p rh the sum @p a + @p bh
 *   rounded and at @p rl the sum of @p bl and its rounding error, rounded.
 *   @traced_from{SRQ_LIBM_POW_004}
 *   @traces_to{LLRQ_LIBM_POWL_X86_64_HIGH_SUM_01}
 *
 * @llr
 * - @llrid{LLRQ_LIBM_POWL_X86_64_HIGH_SUM_01}: @p high_sum() shall call
 *   @p fast_two_sum() once with @p rh, @p{&e}, @p a and @p bh, and set @p{*rl}
 *   to @p{bl + e}.
 *   @traced_from{HLRQ_LIBM_POWL_X86_64_HIGH_SUM_01}
 *
 * @design
 * 1. Call @p fast_two_sum() with the arguments @p rh, @p{&e}, @p a and @p bh.
 *    @llrref{LLRQ_LIBM_POWL_X86_64_HIGH_SUM_01}
 * 2. Set @p{*rl} to @p{bl + e}. @llrref{LLRQ_LIBM_POWL_X86_64_HIGH_SUM_01}
 *
 * @calls
 * - fast_two_sum()
 */
static inline
void high_sum(double* rh, double* rl, double a, double bh, double bl) {
	double e;
	fast_two_sum(rh, &e, a, bh);
	*rl = bl + e;
}

/**
 * @funcname a_mul
 *
 * @description
 * Computes a*b exactly as the double-double rh + rl: rh the rounded product, rl
 * its rounding error, from a fused multiply-add (__builtin_fma(), the fma() of
 * this libm on x86_64).
 *
 * @params
 * @table
 * @row{rh, double *, [out] Where the upper part of the result goes.}
 * @row{rl, double *, [out] Where the lower part goes.}
 * @row{a, double, [in] The first factor.}
 * @row{b, double, [in] The second factor.}
 * @endtable
 *
 * @globals
 * None.
 *
 * @locals
 * None.
 *
 * @hlr
 * - @hlrid{HLRQ_LIBM_POWL_X86_64_A_MUL_01}: If the product of @p a and @p b
 *   does not underflow, @p a_mul() shall store at @p rh the product rounded and
 *   at @p rl its rounding error, so that the sum of the two is the product
 *   exactly.
 *   @traced_from{SRQ_LIBM_POW_004}
 *   @traces_to{LLRQ_LIBM_POWL_X86_64_A_MUL_01}
 *
 * @llr
 * - @llrid{LLRQ_LIBM_POWL_X86_64_A_MUL_01}: @p a_mul() shall set @p{*rh} to
 *   @p{a * b} and @p{*rl} to @p{__builtin_fma(a,b,-*rh)}, @p a times @p b minus
 *   @p{*rh} with one rounding.
 *   @traced_from{HLRQ_LIBM_POWL_X86_64_A_MUL_01}
 *
 * @design
 * 1. Set @p{*rh} to @p{a * b}. @llrref{LLRQ_LIBM_POWL_X86_64_A_MUL_01}
 * 2. Set @p{*rl} to @p{__builtin_fma(a,b,-*rh)}.
 *    @llrref{LLRQ_LIBM_POWL_X86_64_A_MUL_01}
 *
 * @calls
 * None.
 */
static inline
void a_mul(double* rh, double* rl, double a, double b) {
	*rh = a * b;
	*rl = __builtin_fma(a,b,-*rh);
}

/**
 * @funcname d_mul
 *
 * @description
 * Computes an approximation of (ah + al)(bh + bl) - al*bl as the double-double
 * rh + rl: the exact product of ah and bh from a_mul(), its error plus al*bh
 * plus ah*bl with two fused multiply-adds.
 *
 * @params
 * @table
 * @row{rh, double *, [out] Where the upper part of the result goes.}
 * @row{rl, double *, [out] Where the lower part goes.}
 * @row{ah, double, [in] The upper part of the first factor.}
 * @row{al, double, [in] The lower part of the first factor.}
 * @row{bh, double, [in] The upper part of the second factor.}
 * @row{bl, double, [in] The lower part of the second factor.}
 * @endtable
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{p, double, The rounding error of ah*bh}
 * @row{q, double, @p p plus al*bh}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBM_POWL_X86_64_D_MUL_01}: @p d_mul() shall store at @p rh the
 *   product of @p ah and @p bh rounded and at @p rl its rounding error plus
 *   @p al times @p bh plus @p ah times @p bl, with a rounding at each fused
 *   multiply-add.
 *   @traced_from{SRQ_LIBM_POW_004}
 *   @traces_to{LLRQ_LIBM_POWL_X86_64_D_MUL_01}
 *
 * @llr
 * - @llrid{LLRQ_LIBM_POWL_X86_64_D_MUL_01}: @p d_mul() shall call @p a_mul()
 *   once with @p rh, @p{&p}, @p ah and @p bh, and set @p q to
 *   @p{__builtin_fma(al, bh, p)} and @p{*rl} to @p{__builtin_fma(ah, bl, q)}.
 *   @traced_from{HLRQ_LIBM_POWL_X86_64_D_MUL_01}
 *
 * @design
 * 1. Call @p a_mul() with the arguments @p rh, @p{&p}, @p ah and @p bh.
 *    @llrref{LLRQ_LIBM_POWL_X86_64_D_MUL_01}
 * 2. Set @p q to @p{__builtin_fma(al, bh, p)}.
 *    @llrref{LLRQ_LIBM_POWL_X86_64_D_MUL_01}
 * 3. Set @p{*rl} to @p{__builtin_fma(ah, bl, q)}.
 *    @llrref{LLRQ_LIBM_POWL_X86_64_D_MUL_01}
 *
 * @calls
 * - a_mul()
 */
static inline
void d_mul(double* rh, double* rl, double ah, double al,
                                   double bh, double bl) {
	double p;
	a_mul(rh, &p, ah, bh); // exact
	double q = __builtin_fma(al, bh, p);
	*rl = __builtin_fma(ah, bl, q);
}

/* For 0 <= i < 128, r1[i] is a 9-bit approximation of 1/x for
   l[i] <= x < h[i], with l[i] = 1 + i/2^7 and
   h[i] = 1 + (i+1)/2^7 and
   z[i]+mlogrh[i] + mlogrl[i] is a double-double approximation of -log2(r1[i]),
   with relative error < 2^-107.22.
   Also we have |r1[i]*x - 1| <= 2^-7 for l[i] <= x < h[i].
   This table is build with routine get_coarsetbl(m=9,L=7)
   from file powl.sage.
*/
static const _Alignas(16)
lut_t coarse[128] = {
{0x1p+0, 0x0p+0, 0x0p+0,0},//0x1p-7
{0x1.fap-1, 0x1.16a21e20a0a45p-6, 0x1.79268271cbde1p-63,0},//0x1.06p-8
{0x1.f6p-1, 0x1.d23afc49139f9p-6, -0x1.90c94610afb5fp-60,0},//0x1.14p-8
{0x1.f2p-1, 0x1.47aa07357704fp-5, 0x1.5a51cc6227b89p-60,0},//0x1.2ap-8
{0x1.efp-1, 0x1.8f135b8107912p-5, -0x1.8afdf33294c96p-59,0},//0x1.2bp-8
{0x1.ebp-1, 0x1.eef792508b69dp-5, 0x1.84dcc96e6c77ap-59,0},//0x1.02p-8
{0x1.e7p-1, 0x1.27d24bae824dbp-4, -0x1.effaf024a8bedp-59,0},//0x1.16p-8
{0x1.e4p-1, 0x1.4c560fe68af88p-4, 0x1.c141e66faaaadp-61,0},//0x1.2p-8
{0x1.ep-1, 0x1.7d60496cfbb4cp-4, 0x1.9ced1447e30adp-58,0},//0x1p-8
{0x1.ddp-1, 0x1.a26ccd9981853p-4, -0x1.d9af608a7a4d8p-58,0},//0x1.22p-8
{0x1.d9p-1, 0x1.d4300a2524d41p-4, 0x1.dacd2ed722083p-58,0},//0x1.06p-8
{0x1.d6p-1, 0x1.f9c95dc1d1165p-4, -0x1.6cd4d2ae3a2f6p-60,0},//0x1.08p-8
{0x1.d2p-1, 0x1.162593186da7p-3, -0x1.df0fdbc295d19p-58,0},//0x1.28p-8
{0x1.cfp-1, 0x1.293ac3dc1a668p-3, 0x1.979619fe2f08ap-57,0},//0x1.fap-9
{0x1.ccp-1, 0x1.3c6fb650cde51p-3, -0x1.7a6ed4e1b0936p-57,0},//0x1.e8p-9
{0x1.c9p-1, 0x1.4fc4d4d9bb313p-3, 0x1.7c2c3172b86afp-57,0},//0x1.1p-8
{0x1.c6p-1, 0x1.633a8bf437ce1p-3, 0x1.54fae008fbb59p-60,0},//0x1.26p-8
{0x1.c2p-1, 0x1.7d60496cfbb4cp-3, 0x1.9ced1447e30adp-57,0},//0x1.1ep-8
{0x1.bfp-1, 0x1.9123c1528c6cep-3, -0x1.0b273219ed335p-59,0},//0x1.12p-8
{0x1.bcp-1, 0x1.a5094b54d2828p-3, 0x1.013b6eaceb921p-57,0},//0x1.0cp-8
{0x1.b9p-1, 0x1.b9115db83a3ddp-3, 0x1.69a95f528f2c7p-58,0},//0x1.0cp-8
{0x1.b6p-1, 0x1.cd3c712d31109p-3, 0x1.92eeaf409cc88p-58,0},//0x1.12p-8
{0x1.b3p-1, 0x1.e18b00e13123dp-3, 0x1.9bf75f08df8fbp-61,0},//0x1.1ep-8
{0x1.b1p-1, 0x1.ef28aacd72231p-3, 0x1.06313e79cf1dcp-58,0},//0x1.18p-8
{0x1.aep-1, 0x1.01d9bbcfa61d4p-2, 0x1.768994400ca0ap-56,0},//0x1.fcp-9
{0x1.abp-1, 0x1.0c318aedff3cp-2, 0x1.d99b6125b9d35p-56,0},//0x1.bcp-9
{0x1.a8p-1, 0x1.169c05363f158p-2, 0x1.c8d43e017579bp-56,0},//0x1.ep-9
{0x1.a5p-1, 0x1.21196e87473d1p-2, -0x1.343f87991ca1fp-56,0},//0x1.19p-8
{0x1.a3p-1, 0x1.28225bb5e64a4p-2, -0x1.7154f4085d044p-58,0},//0x1.eep-9
{0x1.ap-1, 0x1.32bfee370ee68p-2, 0x1.968925e378d68p-56,0},//0x1.cp-9
{0x1.9dp-1, 0x1.3d712bf9c9defp-2, -0x1.9cee46ebe3a2dp-57,0},//0x1.1ap-8
{0x1.9bp-1, 0x1.449d115ef7d87p-2, 0x1.b1edc2a4a845dp-56,0},//0x1.cp-9
{0x1.98p-1, 0x1.4f6fbb2cec598p-2, 0x1.e393a16b94b52p-56,0},//0x1p-8
{0x1.96p-1, 0x1.56b22e6b578e5p-2, -0x1.8d86531d55da2p-56,0},//0x1.d8p-9
{0x1.93p-1, 0x1.61a717cac1983p-2, 0x1.15f01e8fdf6adp-58,0},//0x1.f4p-9
{0x1.91p-1, 0x1.6900a8836d0d5p-2, 0x1.d3cd794eee08bp-60,0},//0x1.c8p-9
{0x1.8ep-1, 0x1.7418acebbf18fp-2, -0x1.26bfff0133975p-56,0},//0x1.08p-8
{0x1.8cp-1, 0x1.7b89f02cf2aadp-2, 0x1.8f89e2eb553b2p-57,0},//0x1.9p-9
{0x1.8ap-1, 0x1.8304d90c11fd3p-2, 0x1.51d58525aad39p-57,0},//0x1.06p-8
{0x1.87p-1, 0x1.8e4f83fa145eep-2, -0x1.40df0e173c574p-56,0},//0x1.dep-9
{0x1.85p-1, 0x1.95e2f9b51f04ep-2, 0x1.793366c239cadp-57,0},//0x1.9ap-9
{0x1.83p-1, 0x1.9d806ebc9921cp-2, -0x1.cf91d2080a35bp-56,0},//0x1.fcp-9
{0x1.8p-1, 0x1.a8ff971810a5ep-2, 0x1.817fd3b7d7e5dp-58,0},//0x1p-8
{0x1.7ep-1, 0x1.b0b67f4f4681p-2, -0x1.5e13b838eba7dp-59,0},//0x1.acp-9
{0x1.7cp-1, 0x1.b877c57b1b07p-2, -0x1.01d98c3531027p-58,0},//0x1.98p-9
{0x1.7ap-1, 0x1.c043859e2fdb3p-2, 0x1.edf515c63dd87p-56,0},//0x1.d8p-9
{0x1.78p-1, 0x1.c819dc2d45fe4p-2, 0x1.c4aec56233279p-57,0},//0x1.08p-8
{0x1.75p-1, 0x1.d3ef776d43ff4p-2, -0x1.e2b378ff59cbbp-59,0},//0x1.05p-8
{0x1.73p-1, 0x1.dbe0c58c3cff2p-2, -0x1.6a568b022e9a3p-56,0},//0x1.ep-9
{0x1.71p-1, 0x1.e3dd1156507dep-2, -0x1.3aeabca24fd25p-57,0},//0x1.bep-9
{0x1.6fp-1, 0x1.ebe47960e3c08p-2, 0x1.ff93949a1897dp-56,0},//0x1.a4p-9
{0x1.6dp-1, 0x1.f3f71cc1b629cp-2, -0x1.f4c8f8f9cbfe1p-56,0},//0x1.92p-9
{0x1.6bp-1, 0x1.fc151b11b364p-2, 0x1.b9a81085cd3b3p-58,0},//0x1.88p-9
{0x1.69p-1, -0x1.fbc16b902680ap-2, -0x1.1d46ccc53c278p-57,1},//0x1.86p-9
{0x1.67p-1, -0x1.f38c567bcc541p-2, 0x1.780e41697a095p-57,1},//0x1.8cp-9
{0x1.65p-1, -0x1.eb4b847d15bcep-2, -0x1.4f9727980f5edp-56,1},//0x1.9ap-9
{0x1.63p-1, -0x1.e2fed3d097298p-2, -0x1.be44aae7442abp-59,1},//0x1.bp-9
{0x1.61p-1, -0x1.daa6222064fb9p-2, -0x1.274a5715611b7p-62,1},//0x1.cep-9
{0x1.5fp-1, -0x1.d2414c80bf27dp-2, -0x1.4856fb52a53d2p-56,1},//0x1.f4p-9
{0x1.5ep-1, -0x1.ce0a4923a587dp-2, 0x1.b517ae88c2fd3p-57,1},//0x1.08p-8
{0x1.5cp-1, -0x1.c592fad295b56p-2, -0x1.f9fb952bbbcccp-56,1},//0x1.d8p-9
{0x1.5ap-1, -0x1.bd0f2e9e79031p-2, 0x1.52ef4c737fba5p-56,1},//0x1.98p-9
{0x1.58p-1, -0x1.b47ebf73882a1p-2, 0x1.6fae441c09d76p-56,1},//0x1.6p-9
{0x1.56p-1, -0x1.abe18797f1f49p-2, 0x1.e5b8daaa73a43p-58,1},//0x1.acp-9
{0x1.54p-1, -0x1.a33760a7f6051p-2, 0x1.8a0efca1a184fp-56,1},//0x1p-8
{0x1.53p-1, -0x1.9edd6759b25ep-2, 0x1.dc938c18e544dp-56,1},//0x1.ccp-9
{0x1.51p-1, -0x1.961f90527409cp-2, 0x1.cc298a148e6cap-56,1},//0x1.66p-9
{0x1.4fp-1, -0x1.8d54673b5c372p-2, 0x1.530bdb6949302p-56,1},//0x1.a6p-9
{0x1.4ep-1, -0x1.88e9c72e0b226p-2, 0x1.6d266d6cdc959p-56,1},//0x1.06p-8
{0x1.4cp-1, -0x1.800a563161c54p-2, -0x1.9575b04fa6fbdp-57,1},//0x1.9p-9
{0x1.4ap-1, -0x1.771d2ba7efb3cp-2, 0x1.b90132aeddb58p-58,1},//0x1.88p-9
{0x1.48p-1, -0x1.6e221cd9d0cdep-2, -0x1.5e35482d13dc1p-56,1},//0x1.08p-8
{0x1.47p-1, -0x1.699f5248cd4b8p-2, -0x1.a3152150d2dbfp-56,1},//0x1.7ep-9
{0x1.45p-1, -0x1.608f1b42948aep-2, 0x1.a43fc62b7e69p-56,1},//0x1.a6p-9
{0x1.44p-1, -0x1.5c01a39fbd688p-2, 0x1.817fd3b7d7e5dp-56,1},//0x1.d8p-9
{0x1.42p-1, -0x1.52dbdfc4c96b3p-2, -0x1.f73d83987f26dp-56,1},//0x1.54p-9
{0x1.4p-1, -0x1.49a784bcd1b8bp-2, 0x1.b6d40900b2502p-62,1},//0x1p-8
{0x1.3fp-1, -0x1.4507cfedd4fc4p-2, 0x1.aca97d800ce47p-56,1},//0x1.64p-9
{0x1.3dp-1, -0x1.3bbd3a0a1dcfbp-2, 0x1.a9f3c8bc9672ep-56,1},//0x1.d4p-9
{0x1.3cp-1, -0x1.37124cea4cdedp-2, 0x1.3376649b4fc09p-57,1},//0x1.8p-9
{0x1.3ap-1, -0x1.2db10fc4d9aafp-2, -0x1.bc4de8f631bcfp-56,1},//0x1.cp-9
{0x1.39p-1, -0x1.28fab35b32683p-2, -0x1.8c0e85a908be6p-56,1},//0x1.84p-9
{0x1.37p-1, -0x1.1f825f6d88e13p-2, -0x1.5f43469fbe6eap-57,1},//0x1.c4p-9
{0x1.36p-1, -0x1.1ac05b291f07p-2, -0x1.4a31ce1b7e328p-56,1},//0x1.7p-9
{0x1.34p-1, -0x1.11307dad30b76p-2, 0x1.a7b47d2c352d9p-57,1},//0x1.ep-9
{0x1.33p-1, -0x1.0c62975542a8fp-2, 0x1.6c13816f9f48p-56,1},//0x1.44p-9
{0x1.32p-1, -0x1.0790adbb03009p-2, -0x1.bc0c69a675517p-56,1},//0x1.fcp-9
{0x1.3p-1, -0x1.fbc16b902680ap-3, -0x1.1d46ccc53c278p-58,1},//0x1.6p-9
{0x1.2fp-1, -0x1.f205339208f27p-3, -0x1.1dd4a99cc633bp-57,1},//0x1.aep-9
{0x1.2dp-1, -0x1.de73fe3b1480fp-3, 0x1.e41bd8c32e1bep-59,1},//0x1.b6p-9
{0x1.2cp-1, -0x1.d49ee4c32597p-3, 0x1.b85a54d7ee2fdp-58,1},//0x1.48p-9
{0x1.2bp-1, -0x1.cac163c770dc9p-3, 0x1.a4ecd69d3b872p-57,1},//0x1.e8p-9
{0x1.29p-1, -0x1.b6ecf175f95e9p-3, -0x1.afb63338bed1fp-57,1},//0x1.88p-9
{0x1.28p-1, -0x1.acf5e2db4ec94p-3, 0x1.01ee1343fe7cap-59,1},//0x1.6p-9
{0x1.27p-1, -0x1.a2f632320b86bp-3, 0x1.ae3bd6c6d42fp-58,1},//0x1.f2p-9
{0x1.25p-1, -0x1.8edcae8352b6cp-3, 0x1.28caf799ad993p-57,1},//0x1.8ap-9
{0x1.24p-1, -0x1.84c2bd02f03b3p-3, 0x1.16edb88c4e2b5p-62,1},//0x1.48p-9
{0x1.23p-1, -0x1.7a9fec7d05ddfp-3, 0x1.d0364be23e873p-60,1},//0x1.ccp-9
{0x1.21p-1, -0x1.663f6fac91316p-3, -0x1.f3314e0985116p-57,1},//0x1.bcp-9
{0x1.2p-1, -0x1.5c01a39fbd688p-3, 0x1.817fd3b7d7e5dp-57,1},//0x1.4p-9
{0x1.1fp-1, -0x1.51bab907a5c8ap-3, -0x1.22c022616fdffp-57,1},//0x1.76p-9
{0x1.1ep-1, -0x1.476a9f983f74dp-3, -0x1.89c74a0b21fb6p-58,1},//0x1.e8p-9
{0x1.1cp-1, -0x1.32ae9e278ae1ap-3, -0x1.f51f2c075a74cp-59,1},//0x1.bp-9
{0x1.1bp-1, -0x1.284294b07a64p-3, 0x1.ca25d54d6f775p-57,1},//0x1.46p-9
{0x1.1ap-1, -0x1.1dcd197552b7bp-3, -0x1.7a9150c1e0e58p-57,1},//0x1.54p-9
{0x1.19p-1, -0x1.134e1b489062ep-3, 0x1.94b7dfe0d99a5p-64,1},//0x1.b4p-9
{0x1.17p-1, -0x1.fc66a0f0b00a5p-4, 0x1.becb2e71abdc8p-58,1},//0x1.f4p-9
{0x1.16p-1, -0x1.e72ec117fa5b2p-4, -0x1.cbdb5d9dc29f2p-60,1},//0x1.9cp-9
{0x1.15p-1, -0x1.d1e34e35b82dap-4, -0x1.342ce3cc8f2f9p-58,1},//0x1.48p-9
{0x1.14p-1, -0x1.bc84240adabbap-4, -0x1.8ecb169b9465fp-58,1},//0x1.3p-9
{0x1.13p-1, -0x1.a7111df348494p-4, 0x1.4bba7e1c43d2cp-60,1},//0x1.7ap-9
{0x1.12p-1, -0x1.918a16e46335bp-4, 0x1.463736dac9317p-58,1},//0x1.cp-9
{0x1.1p-1, -0x1.663f6fac91316p-4, -0x1.f3314e0985116p-58,1},//0x1p-8
{0x1.0fp-1, -0x1.507b836033bb7p-4, 0x1.58696424b2e96p-59,1},//0x1.c2p-9
{0x1.0ep-1, -0x1.3aa2fdd27f1c3p-4, 0x1.3fd9776f25acfp-59,1},//0x1.88p-9
{0x1.0dp-1, -0x1.24b5b7e135a3dp-4, 0x1.d974c32ba8269p-58,1},//0x1.52p-9
{0x1.0cp-1, -0x1.0eb389fa29f9bp-4, 0x1.30c22d15199b8p-58,1},//0x1.2p-9
{0x1.0bp-1, -0x1.f1389833253ap-5, 0x1.78cbe51121a94p-59,1},//0x1.24p-9
{0x1.0ap-1, -0x1.c4dfab90aab5fp-5, 0x1.60e0f2c3388fp-62,1},//0x1.4cp-9
{0x1.09p-1, -0x1.985bfc3495194p-5, -0x1.82838ed43de84p-59,1},//0x1.7p-9
{0x1.08p-1, -0x1.6bad3758efd87p-5, -0x1.89b03784b5be1p-60,1},//0x1.9p-9
{0x1.07p-1, -0x1.3ed3094685a26p-5, -0x1.013a5b81fc494p-60,1},//0x1.acp-9
{0x1.06p-1, -0x1.11cd1d5133413p-5, 0x1.27ebafb056cb9p-61,1},//0x1.c4p-9
{0x1.05p-1, -0x1.c9363ba850f86p-6, -0x1.99ba03dc5d34fp-60,1},//0x1.d8p-9
{0x1.04p-1, -0x1.6e79685c2d22ap-6, 0x1.d6476077b9fbdp-60,1},//0x1.e8p-9
{0x1.03p-1, -0x1.1363117a97b0cp-6, -0x1.2ed069b244452p-60,1},//0x1.f4p-9
{0x1.02p-1, -0x1.6fe50b6ef0851p-7, -0x1.fe38dec005e54p-61,1},//0x1.fcp-9
{0x1p-1, 0x0p+0, 0x0p+0,1},//0x1p-8
};

/* For 0 <= i < 128, r2[i] is a 13-bit approximation of 1/x for
   l[i] <= x < h[i], where l[i] = 1 + i*2^-12, h[i] = 1 + (i+1)*2^-12
   for 0 <= i < 32, and l[i] = 1 - 2^-7 + (i-64)*2^-13,
   h[i] = 1 - 2^-7 + (i+1-64)*2^-13 for 64 <= i < 128
   (the entries for 32 <= i < 64 are not used).
   mlogrh[i] + mlogrl[i] is a double-double approximation of -log2(r2[i]),
   with relative error < 2^-107.27.
   Also we have |r2[i]*x - 1| <= 2^-12 for l[i] <= x < h[i].
   This table is build with routine get_finetbl(m=13,L=7)
   from file powl.sage.
   The comment entries at the end of each line are the values of l[i] and h[i],
   and the value of i.
*/
static const _Alignas(16)
lut_t fine[128] = {
{0x1p+0, 0x0p+0, 0x0p+0, 0}, //0x1p+0,0x1.001p+0(0x0)
// 0x1.001p+0,0x1.002p+0(0x1)
{0x1.ffdp-1, 0x1.150c5586012b8p-11, 0x1.09d379fa18c5dp-67, 0},
// 0x1.002p+0,0x1.003p+0(0x2)
{0x1.ffbp-1, 0x1.cdcda8e93107fp-11, 0x1.f183ca5b21bfep-65, 0},
// 0x1.003p+0,0x1.004p+0(0x3)
{0x1.ff9p-1, 0x1.434d4546227fcp-10, 0x1.236028e962f8p-64, 0},
// 0x1.004p+0,0x1.005p+0(0x4)
{0x1.ff7p-1, 0x1.9fb97df0b0cc2p-10, -0x1.2f249a6b923ap-64, 0},
// 0x1.005p+0,0x1.006p+0(0x5)
{0x1.ff5p-1, 0x1.fc2b7f2d786a5p-10, -0x1.ca7604812d77bp-64, 0},
// 0x1.006p+0,0x1.007p+0(0x6)
{0x1.ff3p-1, 0x1.2c51a4dae8915p-9, -0x1.e033bcac726d3p-63, 0},
// 0x1.007p+0,0x1.008p+0(0x7)
{0x1.ff1p-1, 0x1.5a906f219ac67p-9, 0x1.fa94c99761b8fp-64, 0},
// 0x1.008p+0,0x1.009p+0(0x8)
{0x1.fefp-1, 0x1.88d21ec7a18cdp-9, 0x1.50bf7b995b49ap-63, 0},
// 0x1.009p+0,0x1.00ap+0(0x9)
{0x1.fedp-1, 0x1.b716b429dd0d3p-9, -0x1.a05d0d4461ea9p-64, 0},
// 0x1.00ap+0,0x1.00bp+0(0xa)
{0x1.febp-1, 0x1.e55e2fa53ee53p-9, -0x1.1fc262efaad6cp-63, 0},
// 0x1.00bp+0,0x1.00cp+0(0xb)
{0x1.fe9p-1, 0x1.09d448cb6515fp-8, -0x1.8c482d244d426p-62, 0},
// 0x1.00cp+0,0x1.00dp+0(0xc)
{0x1.fe7p-1, 0x1.20faed2dc9bafp-8, -0x1.8e20466b03b1dp-63, 0},
// 0x1.00dp+0,0x1.00ep+0(0xd)
{0x1.fe5p-1, 0x1.38230528606dp-8, 0x1.092c038f19ee9p-62, 0},
// 0x1.00ep+0,0x1.00fp+0(0xe)
{0x1.fe3p-1, 0x1.4f4c90e9c4fadp-8, 0x1.b286672a7ab55p-64, 0},
// 0x1.00fp+0,0x1.01p+0(0xf)
{0x1.fe1p-1, 0x1.667790a09bf86p-8, 0x1.e2125cd190b4p-62, 0},
// 0x1.01p+0,0x1.011p+0(0x10)
{0x1.fdfp-1, 0x1.7da4047b92c18p-8, -0x1.3d51cb91dcd91p-62, 0},
// 0x1.011p+0,0x1.012p+0(0x11)
{0x1.fddp-1, 0x1.94d1eca95f7bap-8, -0x1.add4dd2830534p-62, 0},
// 0x1.012p+0,0x1.013p+0(0x12)
{0x1.fdbp-1, 0x1.ac014958c1186p-8, -0x1.04dbf411afc28p-62, 0},
// 0x1.013p+0,0x1.014p+0(0x13)
{0x1.fd9p-1, 0x1.c3321ab87f57ap-8, -0x1.20c3f7a0c05b9p-64, 0},
// 0x1.014p+0,0x1.015p+0(0x14)
{0x1.fd7p-1, 0x1.da6460f76ac9bp-8, 0x1.a71bce779c2f7p-62, 0},
// 0x1.015p+0,0x1.016p+0(0x15)
{0x1.fd5p-1, 0x1.f1981c445cd1ap-8, 0x1.ce4b718bc4d8cp-62, 0},
// 0x1.016p+0,0x1.017p+0(0x16)
{0x1.fd3p-1, 0x1.0466a6671bd3bp-7, -0x1.f1dd3ec6238d1p-63, 0},
// 0x1.017p+0,0x1.018p+0(0x17)
{0x1.fd1p-1, 0x1.1001f961f32cfp-7, 0x1.a4f4bcc23842bp-66, 0},
// 0x1.018p+0,0x1.019p+0(0x18)
{0x1.fcfp-1, 0x1.1b9e072a2e68dp-7, -0x1.f883c01149a56p-62, 0},
// 0x1.019p+0,0x1.01ap+0(0x19)
{0x1.fcdp-1, 0x1.273acfd74be94p-7, -0x1.8738012fcfb2cp-62, 0},
// 0x1.01ap+0,0x1.01bp+0(0x1a)
{0x1.fcbp-1, 0x1.32d85380ce7f2p-7, 0x1.3205b7ef063f7p-61, 0},
// 0x1.01bp+0,0x1.01cp+0(0x1b)
{0x1.fc9p-1, 0x1.3e76923e3d6b7p-7, -0x1.93b476a7d157cp-61, 0},
// 0x1.01cp+0,0x1.01dp+0(0x1c)
{0x1.fc7p-1, 0x1.4a158c2724601p-7, 0x1.f9f06455adecp-62, 0},
// 0x1.01dp+0,0x1.01ep+0(0x1d)
{0x1.fc5p-1, 0x1.55b5415313817p-7, -0x1.d870d040a42aap-62, 0},
// 0x1.01ep+0,0x1.01fp+0(0x1e)
{0x1.fc3p-1, 0x1.6155b1d99f672p-7, -0x1.572a1b6cd63cfp-61, 0},
// 0x1.01fp+0,0x1.02p+0(0x1f)
{0x1.fc1p-1, 0x1.6cf6ddd2611d4p-7, 0x1.3d979ddf4746cp-61, 0},
{0,0,0,0}, // unused
{0,0,0,0}, // unused
{0,0,0,0}, // unused
{0,0,0,0}, // unused
{0,0,0,0}, // unused
{0,0,0,0}, // unused
{0,0,0,0}, // unused
{0,0,0,0}, // unused
{0,0,0,0}, // unused
{0,0,0,0}, // unused
{0,0,0,0}, // unused
{0,0,0,0}, // unused
{0,0,0,0}, // unused
{0,0,0,0}, // unused
{0,0,0,0}, // unused
{0,0,0,0}, // unused
{0,0,0,0}, // unused
{0,0,0,0}, // unused
{0,0,0,0}, // unused
{0,0,0,0}, // unused
{0,0,0,0}, // unused
{0,0,0,0}, // unused
{0,0,0,0}, // unused
{0,0,0,0}, // unused
{0,0,0,0}, // unused
{0,0,0,0}, // unused
{0,0,0,0}, // unused
{0,0,0,0}, // unused
{0,0,0,0}, // unused
{0,0,0,0}, // unused
{0,0,0,0}, // unused
{0,0,0,0}, // unused
// 0x1.fcp-1,0x1.fc1p-1(0x40)
{0x1.02p+0, -0x1.6fe50b6ef0851p-7, -0x1.fe38dec005e54p-61, 0},
// 0x1.fc1p-1,0x1.fc2p-1(0x41)
{0x1.01fp+0, -0x1.6470f448fb051p-7, 0x1.8e540bc781d41p-61, 0},
// 0x1.fc2p-1,0x1.fc3p-1(0x42)
{0x1.01fp+0, -0x1.6470f448fb051p-7, 0x1.8e540bc781d41p-61, 0},
// 0x1.fc3p-1,0x1.fc4p-1(0x43)
{0x1.01ep+0, -0x1.58fc273c52cc4p-7, 0x1.894a67f33bffcp-62, 0},
// 0x1.fc4p-1,0x1.fc5p-1(0x44)
{0x1.01ep+0, -0x1.58fc273c52cc4p-7, 0x1.894a67f33bffcp-62, 0},
// 0x1.fc5p-1,0x1.fc6p-1(0x45)
{0x1.01dp+0, -0x1.4d86a43264a3cp-7, -0x1.0244c310c007bp-62, 0},
// 0x1.fc6p-1,0x1.fc7p-1(0x46)
{0x1.01dp+0, -0x1.4d86a43264a3cp-7, -0x1.0244c310c007bp-62, 0},
// 0x1.fc7p-1,0x1.fc8p-1(0x47)
{0x1.01cp+0, -0x1.42106b1499209p-7, 0x1.eb240444ece78p-62, 0},
// 0x1.fc8p-1,0x1.fc9p-1(0x48)
{0x1.01cp+0, -0x1.42106b1499209p-7, 0x1.eb240444ece78p-62, 0},
// 0x1.fc9p-1,0x1.fcap-1(0x49)
{0x1.01bp+0, -0x1.36997bcc54a26p-7, -0x1.71334e8e83316p-61, 0},
// 0x1.fcap-1,0x1.fcbp-1(0x4a)
{0x1.01bp+0, -0x1.36997bcc54a26p-7, -0x1.71334e8e83316p-61, 0},
// 0x1.fcbp-1,0x1.fccp-1(0x4b)
{0x1.01ap+0, -0x1.2b21d642f752ep-7, -0x1.3e302631f59aep-61, 0},
// 0x1.fccp-1,0x1.fcdp-1(0x4c)
{0x1.01ap+0, -0x1.2b21d642f752ep-7, -0x1.3e302631f59aep-61, 0},
// 0x1.fcdp-1,0x1.fcep-1(0x4d)
{0x1.019p+0, -0x1.1fa97a61dd246p-7, 0x1.f3ba803d25558p-66, 0},
// 0x1.fcep-1,0x1.fcfp-1(0x4e)
{0x1.019p+0, -0x1.1fa97a61dd246p-7, 0x1.f3ba803d25558p-66, 0},
// 0x1.fcfp-1,0x1.fdp-1(0x4f)
{0x1.018p+0, -0x1.143068125dd0ep-7, 0x1.04f44238bc778p-65, 0},
// 0x1.fdp-1,0x1.fd1p-1(0x50)
{0x1.018p+0, -0x1.143068125dd0ep-7, 0x1.04f44238bc778p-65, 0},
// 0x1.fd1p-1,0x1.fd2p-1(0x51)
{0x1.017p+0, -0x1.08b69f3dccd91p-7, -0x1.6ac13536c8bbcp-61, 0},
// 0x1.fd2p-1,0x1.fd3p-1(0x52)
{0x1.017p+0, -0x1.08b69f3dccd91p-7, -0x1.6ac13536c8bbcp-61, 0},
// 0x1.fd3p-1,0x1.fd4p-1(0x53)
{0x1.016p+0, -0x1.fa783f9af306ap-8, 0x1.c0241958bacc5p-62, 0},
// 0x1.fd4p-1,0x1.fd5p-1(0x54)
{0x1.016p+0, -0x1.fa783f9af306ap-8, 0x1.c0241958bacc5p-62, 0},
// 0x1.fd5p-1,0x1.fd6p-1(0x55)
{0x1.015p+0, -0x1.e381d3555db4cp-8, 0x1.dd4fb2903732p-62, 0},
// 0x1.fd6p-1,0x1.fd7p-1(0x56)
{0x1.015p+0, -0x1.e381d3555db4cp-8, 0x1.dd4fb2903732p-62, 0},
// 0x1.fd7p-1,0x1.fd8p-1(0x57)
{0x1.014p+0, -0x1.cc89f97d67594p-8, 0x1.b7e678c26f70dp-62, 0},
// 0x1.fd8p-1,0x1.fd9p-1(0x58)
{0x1.014p+0, -0x1.cc89f97d67594p-8, 0x1.b7e678c26f70dp-62, 0},
// 0x1.fd9p-1,0x1.fdap-1(0x59)
{0x1.013p+0, -0x1.b590b1e59515bp-8, 0x1.572d272c24846p-63, 0},
// 0x1.fdap-1,0x1.fdbp-1(0x5a)
{0x1.013p+0, -0x1.b590b1e59515bp-8, 0x1.572d272c24846p-63, 0},
// 0x1.fdbp-1,0x1.fdcp-1(0x5b)
{0x1.012p+0, -0x1.9e95fc60638e7p-8, 0x1.3dbbb11c10fefp-64, 0},
// 0x1.fdcp-1,0x1.fddp-1(0x5c)
{0x1.012p+0, -0x1.9e95fc60638e7p-8, 0x1.3dbbb11c10fefp-64, 0},
// 0x1.fddp-1,0x1.fdep-1(0x5d)
{0x1.011p+0, -0x1.8799d8c046e88p-8, -0x1.29fd6ab7d79b7p-64, 0},
// 0x1.fdep-1,0x1.fdfp-1(0x5e)
{0x1.011p+0, -0x1.8799d8c046e88p-8, -0x1.29fd6ab7d79b7p-64, 0},
// 0x1.fdfp-1,0x1.fep-1(0x5f)
{0x1.01p+0, -0x1.709c46d7aac77p-8, -0x1.2b66f4924be11p-62, 0},
// 0x1.fep-1,0x1.fe1p-1(0x60)
{0x1.01p+0, -0x1.709c46d7aac77p-8, -0x1.2b66f4924be11p-62, 0},
// 0x1.fe1p-1,0x1.fe2p-1(0x61)
{0x1.00fp+0, -0x1.599d4678f24b4p-8, -0x1.e3dc463e109b4p-62, 0},
// 0x1.fe2p-1,0x1.fe3p-1(0x62)
{0x1.00fp+0, -0x1.599d4678f24b4p-8, -0x1.e3dc463e109b4p-62, 0},
// 0x1.fe3p-1,0x1.fe4p-1(0x63)
{0x1.00ep+0, -0x1.429cd776780e4p-8, -0x1.cdbb4dd53c3bbp-62, 0},
// 0x1.fe4p-1,0x1.fe5p-1(0x64)
{0x1.00ep+0, -0x1.429cd776780e4p-8, -0x1.cdbb4dd53c3bbp-62, 0},
// 0x1.fe5p-1,0x1.fe6p-1(0x65)
{0x1.00dp+0, -0x1.2b9af9a28e22fp-8, -0x1.1e2e767561e5cp-65, 0},
// 0x1.fe6p-1,0x1.fe7p-1(0x66)
{0x1.00dp+0, -0x1.2b9af9a28e22fp-8, -0x1.1e2e767561e5cp-65, 0},
// 0x1.fe7p-1,0x1.fe8p-1(0x67)
{0x1.00cp+0, -0x1.1497accf7e11dp-8, 0x1.1160c482db0e6p-66, 0},
// 0x1.fe8p-1,0x1.fe9p-1(0x68)
{0x1.00cp+0, -0x1.1497accf7e11dp-8, 0x1.1160c482db0e6p-66, 0},
// 0x1.fe9p-1,0x1.feap-1(0x69)
{0x1.00bp+0, -0x1.fb25e19f11aecp-9, 0x1.b6f37deb3137p-65, 0},
// 0x1.feap-1,0x1.febp-1(0x6a)
{0x1.00bp+0, -0x1.fb25e19f11aecp-9, 0x1.b6f37deb3137p-65, 0},
// 0x1.febp-1,0x1.fecp-1(0x6b)
{0x1.00ap+0, -0x1.cd198ae9cdc3dp-9, 0x1.144bb17b9ac9cp-63, 0},
// 0x1.fecp-1,0x1.fedp-1(0x6c)
{0x1.00ap+0, -0x1.cd198ae9cdc3dp-9, 0x1.144bb17b9ac9cp-63, 0},
// 0x1.fedp-1,0x1.feep-1(0x6d)
{0x1.009p+0, -0x1.9f0a5523901ebp-9, 0x1.60545d61b9512p-63, 0},
// 0x1.feep-1,0x1.fefp-1(0x6e)
{0x1.009p+0, -0x1.9f0a5523901ebp-9, 0x1.60545d61b9512p-63, 0},
// 0x1.fefp-1,0x1.ffp-1(0x6f)
{0x1.008p+0, -0x1.70f83ff0a7565p-9, 0x1.ce2b9892e27e9p-64, 0},
// 0x1.ffp-1,0x1.ff1p-1(0x70)
{0x1.008p+0, -0x1.70f83ff0a7565p-9, 0x1.ce2b9892e27e9p-64, 0},
// 0x1.ff1p-1,0x1.ff2p-1(0x71)
{0x1.007p+0, -0x1.42e34af550d87p-9, 0x1.574c3ce9b89b1p-63, 0},
// 0x1.ff2p-1,0x1.ff3p-1(0x72)
{0x1.007p+0, -0x1.42e34af550d87p-9, 0x1.574c3ce9b89b1p-63, 0},
// 0x1.ff3p-1,0x1.ff4p-1(0x73)
{0x1.006p+0, -0x1.14cb75d5b8e54p-9, 0x1.3ab2c932b8b0ap-64, 0},
// 0x1.ff4p-1,0x1.ff5p-1(0x74)
{0x1.006p+0, -0x1.14cb75d5b8e54p-9, 0x1.3ab2c932b8b0ap-64, 0},
// 0x1.ff5p-1,0x1.ff6p-1(0x75)
{0x1.005p+0, -0x1.cd61806bf5166p-10, -0x1.460b177a58742p-64, 0},
// 0x1.ff6p-1,0x1.ff7p-1(0x76)
{0x1.005p+0, -0x1.cd61806bf5166p-10, -0x1.460b177a58742p-64, 0},
// 0x1.ff7p-1,0x1.ff8p-1(0x77)
{0x1.004p+0, -0x1.712653743f454p-10, -0x1.fa9f94392637bp-66, 0},
// 0x1.ff8p-1,0x1.ff9p-1(0x78)
{0x1.004p+0, -0x1.712653743f454p-10, -0x1.fa9f94392637bp-66, 0},
// 0x1.ff9p-1,0x1.ffap-1(0x79)
{0x1.003p+0, -0x1.14e5640c4193p-10, 0x1.3db883c072f72p-64, 0},
// 0x1.ffap-1,0x1.ffbp-1(0x7a)
{0x1.003p+0, -0x1.14e5640c4193p-10, 0x1.3db883c072f72p-64, 0},
// 0x1.ffbp-1,0x1.ffcp-1(0x7b)
{0x1.002p+0, -0x1.713d62f7957c3p-11, -0x1.5ea75a74def03p-68, 0},
// 0x1.ffcp-1,0x1.ffdp-1(0x7c)
{0x1.002p+0, -0x1.713d62f7957c3p-11, -0x1.5ea75a74def03p-68, 0},
// 0x1.ffdp-1,0x1.ffep-1(0x7d)
{0x1.001p+0, -0x1.7148ec2a1bfc9p-12, 0x1.c7bc3fe53cd94p-66, 0},
{0x1p+0, 0x0p+0, 0x0p+0, 0}, //0x1.ffep-1,0x1.fffp-1(0x7e)
{0x1p+0, 0x0p+0, 0x0p+0, 0}, //0x1.fffp-1,0x1p+0(0x7f)
};

/* acc_coarsetbl[i] holds a tint approximating -log2(coarsetbl[i].r * 2^z[i])
   with relative error at most 2^-256, where z[i] = coarsetbl[i].z */
static const qint64_t acc_coarsetbl[128] = {
    {.hh = 0x0, .hl = 0x0, .lh = 0x0, .ll = 0x0, .ex = 0, .sgn = 0x0},
    {.hh = 0x8b510f105052285e, .hl = 0x49a09c72f783d310, .lh =
        0x4c914d6a61f49b08, .ll = 0xfc7d870b752b078d, .ex = -6, .sgn = 0x0},
    {.hh = 0xe91d7e2489cfc4de, .hl = 0x6d73dea0942a7bca, .lh =
        0xeda21a30e2f3919f, .ll = 0x2a2fa6a536f0a452, .ex = -6, .sgn = 0x0},
    {.hh = 0xa3d5039abb82795a, .hl = 0x51cc6227b892ff8c, .lh =
        0x35a59ca13fd6e924, .ll = 0xbbdf8233d87d5bc0, .ex = -5, .sgn = 0x0},
    {.hh = 0xc789adc083c88cea, .hl = 0x4199ad66d4606b1, .lh =
        0x1f3cf089b6f60e93, .ll = 0x7028f86ad900887d, .ex = -5, .sgn = 0x0},
    {.hh = 0xf77bc92845b4eb09, .hl = 0xb992dcd8ef4b5434, .lh =
        0x956b49a6fb8e9178, .ll = 0xa36713991634e90c, .ex = -5, .sgn = 0x0},
    {.hh = 0x93e925d74126d610, .hl = 0x50fdb57412a4804, .lh =
        0x6d477eabaf9e7231, .ll = 0x8e1aba642aea3e99, .ex = -4, .sgn = 0x0},
    {.hh = 0xa62b07f3457c4070, .hl = 0x50799beaaab2940c, .lh =
        0x18cf448bef176a47, .ll = 0x5a862230522a2ea1, .ex = -4, .sgn = 0x0},
    {.hh = 0xbeb024b67dda6339, .hl = 0xda288fc615a727db, .lh =
        0xaad60b1bf6bcd429, .ll = 0xe9fded86733d3ca7, .ex = -4, .sgn = 0x0},
    {.hh = 0xd13666ccc0c2944c, .hl = 0xa13eeb0b64fdd38f, .lh =
        0xb851b68e7a69121f, .ll = 0x3482a3e6ffb85d19, .ex = -4, .sgn = 0x0},
    {.hh = 0xea180512926a0bb5, .hl = 0x9a5dae441067744d, .lh =
        0x672772d3e3fef542, .ll = 0xefa2f5f77af0e9d, .ex = -4, .sgn = 0x0},
    {.hh = 0xfce4aee0e88b2749, .hl = 0x9596a8e2e84c8f45, .lh =
        0x7c3feaa2020e02ee, .ll = 0x96924afd238c8c90, .ex = -4, .sgn = 0x0},
    {.hh = 0x8b12c98c36d37e20, .hl = 0xf0243d6a2e6be6ae, .lh =
        0x365c895bab1cf0fd, .ll = 0x726bc0758570d265, .ex = -3, .sgn = 0x0},
    {.hh = 0x949d61ee0d33432f, .hl = 0x2c33fc5e114dc8d3, .lh =
        0x3239b5517d75afd2, .ll = 0xc91ae4316704c75f, .ex = -3, .sgn = 0x0},
    {.hh = 0x9e37db2866f2850b, .hl = 0x22563c9ed9462091, .lh =
        0x6c98f8a6d53de3e6, .ll = 0x2d83604d2ba27b79, .ex = -3, .sgn = 0x0},
    {.hh = 0xa7e26a6cdd989af8, .hl = 0x5862e570d5efa0fc, .lh =
        0xda477320a297d13d, .ll = 0x77c9171c423196e, .ex = -3, .sgn = 0x0},
    {.hh = 0xb19d45fa1be70855, .hl = 0x3eb8023eed65d601, .lh =
        0x656701a2001a0791, .ll = 0x8ceeaa12e75b6fc4, .ex = -3, .sgn = 0x0},
    {.hh = 0xbeb024b67dda6339, .hl = 0xda288fc615a727db, .lh =
        0xaad60b1bf6bcd429, .ll = 0xe9fded86733d3ca7, .ex = -3, .sgn = 0x0},
    {.hh = 0xc891e0a946366f7a, .hl = 0x6c66f30966572dc5, .lh =
        0x630fb7044d829560, .ll = 0xdd6311f99f92e6c0, .ex = -3, .sgn = 0x0},
    {.hh = 0xd284a5aa69414202, .hl = 0x76dd59d7241fa312, .lh =
        0x681a6e20d4a0b338, .ll = 0xb8b88c3ad31b5684, .ex = -3, .sgn = 0x0},
    {.hh = 0xdc88aedc1d1ee969, .hl = 0xa95f528f2c754f3d, .lh =
        0x122ba0a2e1a73fa6, .ll = 0x42224ca9e7cc3674, .ex = -3, .sgn = 0x0},
    {.hh = 0xe69e389698884992, .hl = 0xeeaf409cc886903f, .lh =
        0x80ca8b19889a5864, .ll = 0xe8b8ee0c0e5af23e, .ex = -3, .sgn = 0x0},
    {.hh = 0xf0c580709891e833, .hl = 0x7eebe11bf1f5f771, .lh =
        0xbe09d3d540a66df8, .ll = 0x74d922c3804f9985, .ex = -3, .sgn = 0x0},
    {.hh = 0xf7945566b9118906, .hl = 0x313e79cf1dc34ffd, .lh =
        0x42635886323b20aa, .ll = 0xc9481f9c6393327d, .ex = -3, .sgn = 0x0},
    {.hh = 0x80ecdde7d30ea2ed, .hl = 0x132880194144b02b, .lh =
        0xb4d4431bd7f6593, .ll = 0xab8638dbc6a50eb, .ex = -2, .sgn = 0x0},
    {.hh = 0x8618c576ff9e03b3, .hl = 0x36c24b73a6a84832, .lh =
        0x3ef893cb05109d79, .ll = 0xf75050e9572d685, .ex = -2, .sgn = 0x0},
    {.hh = 0x8b4e029b1f8ac391, .hl = 0xa87c02eaf36e2c28, .lh =
        0x81e4083228010589, .ll = 0xbcb6ea2e57d71f23, .ex = -2, .sgn = 0x0},
    {.hh = 0x908cb743a39e8597, .hl = 0x80f0cdc6bc25e9ff, .lh =
        0x60480710cfcc2ca8, .ll = 0xdc4f2d74ffc7277c, .ex = -2, .sgn = 0x0},
    {.hh = 0x94112ddaf3251f47, .hl = 0x5585fbd17de382f1, .lh =
        0x7a743db94d036e6b, .ll = 0x56556c26c58d246e, .ex = -2, .sgn = 0x0},
    {.hh = 0x995ff71b8773432d, .hl = 0x124bc6f1acf95dc3, .lh =
        0xc616f85adff31270, .ll = 0xd154b69f22fa89fd, .ex = -2, .sgn = 0x0},
    {.hh = 0x9eb895fce4ef7663, .hl = 0x11b9141c5d31ad80, .lh =
        0xac1494e36fb0f309, .ll = 0x9269dde3c74632de, .ex = -2, .sgn = 0x0},
    {.hh = 0xa24e88af7bec3b63, .hl = 0xdb8549508ba15e1c, .lh =
        0x9b4f95dc7d59bdcf, .ll = 0xa0a55416e9662026, .ex = -2, .sgn = 0x0},
    {.hh = 0xa7b7dd96762cc3c7, .hl = 0x2742d7296a39eed6, .lh =
        0x217738c357a7a04e, .ll = 0x75ec4ed1b7686124, .ex = -2, .sgn = 0x0},
    {.hh = 0xab591735abc724e4, .hl = 0xf359c5544bc5e133, .lh =
        0x82c21c939fc1325c, .ll = 0x4840c9c4e9400f24, .ex = -2, .sgn = 0x0},
    {.hh = 0xb0d38be560cc188a, .hl = 0xf80f47efb56b351b, .lh =
        0xb89314b60711018b, .ll = 0x5fdc3cf6a285d2e9, .ex = -2, .sgn = 0x0},
    {.hh = 0xb4805441b686a83a, .hl = 0x79af29ddc116c801, .lh =
        0x6eeebf9673787119, .ll = 0xeaf8f616803038fd, .ex = -2, .sgn = 0x0},
    {.hh = 0xba0c5675df8c75b2, .hl = 0x8001fd98d1557c71, .lh =
        0x1482ec1ef7ca2f90, .ll = 0xc72a5b83070a1c9e, .ex = -2, .sgn = 0x0},
    {.hh = 0xbdc4f8167955698f, .hl = 0x89e2eb553b279b3c, .lh =
        0xef4a4e02f47c2c46, .ll = 0xfbba8311725c3df8, .ex = -2, .sgn = 0x0},
    {.hh = 0xc1826c8608fe9951, .hl = 0xd58525aad392ca4f, .lh =
        0xcfd080244236ad39, .ll = 0xbe059904992c5eba, .ex = -2, .sgn = 0x0},
    {.hh = 0xc727c1fd0a2f6d7e, .hl = 0x41e3d18751733527, .lh =
        0xed0e324fc4975d37, .ll = 0x122e8396b06a4fb7, .ex = -2, .sgn = 0x0},
    {.hh = 0xcaf17cda8f827179, .hl = 0x3366c239cacf7517, .lh =
        0x590817d4082d70cf, .ll = 0x342c821049a4393, .ex = -2, .sgn = 0x0},
    {.hh = 0xcec0375e4c90dc60, .hl = 0xdc5befeb9494d34d, .lh =
        0x42e05994f1b60f05, .ll = 0xa8d7865d3bbd75f7, .ex = -2, .sgn = 0x0},
    {.hh = 0xd47fcb8c0852f0c0, .hl = 0xbfe9dbebf2e8a45d, .lh =
        0xb61832b8bb4c9f7f, .ll = 0x834df65b40b7c12, .ex = -2, .sgn = 0x0},
    {.hh = 0xd85b3fa7a3407fa8, .hl = 0x7b11f1c5160c515c, .lh =
        0xf4b1772f673312a, .ll = 0x17edfe2b4d4e3835, .ex = -2, .sgn = 0x0},
    {.hh = 0xdc3be2bd8d837f7f, .hl = 0x1339e5677ec44dd0, .lh = 0xc794a2efbe7ab6,
        .ll = 0xa71b9c0fc3f1447, .ex = -2, .sgn = 0x0},
    {.hh = 0xe021c2cf17ed9bdb, .hl = 0xea2b8c7bb0ee9c8a, .lh =
        0xb0bb4d9a2f030ee7, .ll = 0xa0f251f5e20a05c1, .ex = -2, .sgn = 0x0},
    {.hh = 0xe40cee16a2ff21c4, .hl = 0xaec562332791fe38, .lh =
        0x2a72aa9a3e20eb30, .ll = 0x3359f6c3601f500c, .ex = -2, .sgn = 0x0},
    {.hh = 0xe9f7bbb6a1ff9f87, .hl = 0x5321c0298d15f3d2, .lh =
        0x624494be0ef7c695, .ll = 0x6b13b4ac9757705c, .ex = -2, .sgn = 0x0},
    {.hh = 0xedf062c61e7f8d2b, .hl = 0x52e9fba2cba2db9a, .lh =
        0x1056bda2251e35f4, .ll = 0x450a9df31dbeb0ae, .ex = -2, .sgn = 0x0},
    {.hh = 0xf1ee88ab283eeec5, .hl = 0x15435db02db326a2, .lh =
        0x2d1e5b6b25da63fa, .ll = 0xc8bb7f9b8e8a3761, .ex = -2, .sgn = 0x0},
    {.hh = 0xf5f23cb071e043ff, .hl = 0x272934312fad34bd, .lh =
        0x1a452045d680aa7c, .ll = 0xe00f6738f7c5458d, .ex = -2, .sgn = 0x0},
    {.hh = 0xf9fb8e60db14dc16, .hl = 0x6e0e0c6803dbc95b, .lh =
        0x3eea62e24b63223e, .ll = 0xde72339c3be5d025, .ex = -2, .sgn = 0x0},
    {.hh = 0xfe0a8d88d9b200dc, .hl = 0xd40842e69d954960, .lh =
        0xbc4c03dbb7127a10, .ll = 0xded667f1c89607ba, .ex = -2, .sgn = 0x0},
    {.hh = 0xfde0b5c81340511d, .hl = 0x46ccc53c2779af92, .lh =
        0x67ab76d6a54835aa, .ll = 0xcfb1c475d9097da1, .ex = -2, .sgn = 0x1},
    {.hh = 0xf9c62b3de62a0687, .hl = 0xf1be9685f6adf04a, .lh =
        0xeab1edd281db7846, .ll = 0xcd4feb19320ee0cb, .ex = -2, .sgn = 0x1},
    {.hh = 0xf5a5c23e8ade729f, .hl = 0x2e4f301ebd9161b8, .lh =
        0x501611ccab3b2f47, .ll = 0x1bffd6982b00d51, .ex = -2, .sgn = 0x1},
    {.hh = 0xf17f69e84b94c06f, .hl = 0x912ab9d10aad739d, .lh =
        0x205efb04d957b161, .ll = 0x398375ed28b6e5f9, .ex = -2, .sgn = 0x1},
    {.hh = 0xed531110327dc809, .hl = 0x3a52b8ab08db739b, .lh =
        0x76c249f482761e55, .ll = 0x8a86f75d382c61d3, .ex = -2, .sgn = 0x1},
    {.hh = 0xe920a6405f93ea90, .hl = 0xadf6a54a7a4cb523, .lh =
        0x17a06f7aee270f12, .ll = 0x160cab2fc0e301cd, .ex = -2, .sgn = 0x1},
    {.hh = 0xe7052491d2c3e64a, .hl = 0xe851773d02c9055c, .lh =
        0x852aa737e1da47e, .ll = 0x931714436890c845, .ex = -2, .sgn = 0x1},
    {.hh = 0xe2c97d694adab3f3, .hl = 0xf72a5777998629e0, .lh =
        0x55986623a20f5e8f, .ll = 0x37de0a9a289c0655, .ex = -2, .sgn = 0x1},
    {.hh = 0xde87974f3c81855a, .hl = 0x216719008b614534, .lh =
        0x88bf5b6cc1f08423, .ll = 0xed612d66a752f2f2, .ex = -2, .sgn = 0x1},
    {.hh = 0xda3f5fb9c4150520, .hl = 0xa377c7ec513c756e, .lh =
        0x29500bdc84e32ff8, .ll = 0x6792386e2c59822d, .ex = -2, .sgn = 0x1},
    {.hh = 0xd5f0c3cbf8fa470d, .hl = 0x2392aac62deb8f0d, .lh =
        0xc7a555f9dc0adbd7, .ll = 0x576f236f846dc6ad, .ex = -2, .sgn = 0x1},
    {.hh = 0xd19bb053fb0284eb, .hl = 0xe206bcbcf62d8fee, .lh =
        0x6003a9e7214269a5, .ll = 0x1ffdf49813df47d6, .ex = -2, .sgn = 0x1},
    {.hh = 0xcf6eb3acd92efc46, .hl = 0xd8e7ce35765cbcd4, .lh =
        0xc0fd57324b61c2f2, .ll = 0x1d82505fc51b97c, .ex = -2, .sgn = 0x1},
    {.hh = 0xcb0fc8293a04dc67, .hl = 0xacebd6e326ca9f2c, .lh =
        0xb42a6c6c030003b2, .ll = 0x20b668cabdc98bc9, .ex = -2, .sgn = 0x1},
    {.hh = 0xc6aa339dae1b8d59, .hl = 0xe8492d6d9fc1bb34, .lh =
        0x3d8cce6ab957aede, .ll = 0xbd323b060c96ea5e, .ex = -2, .sgn = 0x1},
    {.hh = 0xc474e39705912d25, .hl = 0xb3252646d4dd5887, .lh =
        0xd8edb8fe65f8cedf, .ll = 0x3b1397df90ec5633, .ex = -2, .sgn = 0x1},
    {.hh = 0xc0052b18b0e2a195, .hl = 0x75b04fa6fbd6446c, .lh =
        0x2f637f249351c25a, .ll = 0x70b8ef1f38fbd09a, .ex = -2, .sgn = 0x1},
    {.hh = 0xbb8e95d3f7d9df23, .hl = 0x7f66a891253fe387, .lh =
        0x923094a7846dddac, .ll = 0x9a2fc05858eb6b02, .ex = -2, .sgn = 0x1},
    {.hh = 0xb7110e6ce866f2bc, .hl = 0x6a905a27b81e2219, .lh =
        0x3f120a0650bedb03, .ll = 0x47ae3f2fd98cc0c3, .ex = -2, .sgn = 0x1},
    {.hh = 0xb4cfa92466a5c346, .hl = 0x2a42a1a5b7dbe193, .lh =
        0xc9e1a4c22a4ae43a, .ll = 0xb35f8d2691102ee1, .ex = -2, .sgn = 0x1},
    {.hh = 0xb0478da14a456cb7, .hl = 0x8073a9032e045709, .lh =
        0xd0ae67889b47c278, .ll = 0x4a1611690b7dcfd3, .ex = -2, .sgn = 0x1},
    {.hh = 0xae00d1cfdeb43cfd, .hl = 0x589050345d6e89, .lh = 0x279f351d12cd8203,
        .ll = 0xdf2c82692fd20fb9, .ex = -2, .sgn = 0x1},
    {.hh = 0xa96defe264b59bee, .hl = 0x7b0730fe4da965de, .lh =
        0xefde1e4adaa6732d, .ll = 0xd33538108d0b03d0, .ex = -2, .sgn = 0x1},
    {.hh = 0xa4d3c25e68dc57f2, .hl = 0x495fb7fa6d7eda66, .lh =
        0xcb62aff1bd9d6a74, .ll = 0x8db56404173c2ce8, .ex = -2, .sgn = 0x1},
    {.hh = 0xa283e7f6ea7e1ca6, .hl = 0xad04ffe637187bbc, .lh =
        0x8896b04adf7910c5, .ll = 0x54c225b9d2623c93, .ex = -2, .sgn = 0x1},
    {.hh = 0x9dde9d050ee7d4ac, .hl = 0x186e86d31a4ea054, .lh =
        0x2e101e04ff719f2d, .ll = 0x51e68780318a2e3d, .ex = -2, .sgn = 0x1},
    {.hh = 0x9b892675266f66cc, .hl = 0x899b64b03f7230dc, .lh =
        0x826ede8c25a96173, .ll = 0x4a0fa2d8242f7100, .ex = -2, .sgn = 0x1},
    {.hh = 0x96d887e26cd57b78, .hl = 0x9bd1ec6379e6e3b8, .lh =
        0xe2ce02e2f9138241, .ll = 0x5635b04e24698a94, .ex = -2, .sgn = 0x1},
    {.hh = 0x947d59ad99341b18, .hl = 0x1d0b52117cb07dce, .lh =
        0x1691cb8928b8232a, .ll = 0x8aff2d7d8fa56579, .ex = -2, .sgn = 0x1},
    {.hh = 0x8fc12fb6c470995f, .hl = 0x43469fbe6e9880c3, .lh =
        0xa7e9e3dc01672bba, .ll = 0x5d84af52ef73054e, .ex = -2, .sgn = 0x1},
    {.hh = 0x8d602d948f838294, .hl = 0x639c36fc650d030e, .lh =
        0xd8e69396967f7b59, .ll = 0xff2dddac97b0e3fc, .ex = -2, .sgn = 0x1},
    {.hh = 0x88983ed6985bae58, .hl = 0x4b82d3cad274fe0c, .lh =
        0xee7361fe84ffe24c, .ll = 0x8c5b87f52fd328a1, .ex = -2, .sgn = 0x1},
    {.hh = 0x86314baaa1547527, .hl = 0xd8fd20c17007a8c1, .lh =
        0x3f2559b463e86050, .ll = 0xf0f1e920bda74c47, .ex = -2, .sgn = 0x1},
    {.hh = 0x83c856dd81804b78, .hl = 0x18d34ceaa2dd6ccc, .lh =
        0x28709483ed0bc032, .ll = 0x81ded1c8948c22ca, .ex = -2, .sgn = 0x1},
    {.hh = 0xfde0b5c81340511d, .hl = 0x46ccc53c2779af92, .lh =
        0x67ab76d6a54835aa, .ll = 0xcfb1c475d9097da1, .ex = -3, .sgn = 0x1},
    {.hh = 0xf90299c904793a3b, .hl = 0xa953398c67527c59, .lh =
        0xce01e8f809fb6dd5, .ll = 0xaafae855a5c9c6e, .ex = -3, .sgn = 0x1},
    {.hh = 0xef39ff1d8a40770d, .hl = 0xf2139e68f20f8bf9, .lh =
        0x35baacd90f8bff1b, .ll = 0xbe7d0952cce3e144, .ex = -3, .sgn = 0x1},
    {.hh = 0xea4f726192cb7e47, .hl = 0xa5ab2811d02a20df, .lh =
        0xc15a5a557fdc6ad4, .ll = 0x266bd144f4d9bb7d, .ex = -3, .sgn = 0x1},
    {.hh = 0xe560b1e3b86e44b6, .hl = 0x2652c588f1c96f19, .lh =
        0x7073b6bfefa1224f, .ll = 0x14686a6c5ff016bd, .ex = -3, .sgn = 0x1},
    {.hh = 0xdb7678bafcaf4b5f, .hl = 0x6c66717da3df80ca, .lh =
        0xb53afe88a06e6873, .ll = 0xf8213b11b3308bed, .ex = -3, .sgn = 0x1},
    {.hh = 0xd67af16da7649f7f, .hl = 0x8f65e00c1b1a5a9, .lh = 0x415f750a1f88bc5,
        .ll = 0x57b1329094fba1a0, .ex = -3, .sgn = 0x1},
    {.hh = 0xd17b191905c35651, .hl = 0xc429392bd103b8af, .lh =
        0x5b81a0fc96134fab, .ll = 0x73e73ca2bbb172b, .ex = -3, .sgn = 0x1},
    {.hh = 0xc76e5741a95b5dae, .hl = 0x6a10cca4cda6f56f, .lh =
        0x7a4193f151aebc12, .ll = 0x247c2a5430ef3b53, .ex = -3, .sgn = 0x1},
    {.hh = 0xc2615e81781d97ee, .hl = 0x9124773b1d4ab87b, .lh =
        0xeb65da57edfee699, .ll = 0x27b0d0bf59bc05e6, .ex = -3, .sgn = 0x1},
    {.hh = 0xbd4ff63e82eef78b, .hl = 0xf26d07705e32dc2c, .lh =
        0x2f869c118767d779, .ll = 0x5199734daf39c6dd, .ex = -3, .sgn = 0x1},
    {.hh = 0xb31fb7d64898b3e6, .hl = 0x629c130a22bad61e, .lh =
        0x5283e7d58e93fcc2, .ll = 0x4922424ff28c6bb8, .ex = -3, .sgn = 0x1},
    {.hh = 0xae00d1cfdeb43cfd, .hl = 0x589050345d6e89, .lh = 0x279f351d12cd8203,
        .ll = 0xdf2c82692fd20fb9, .ex = -3, .sgn = 0x1},
    {.hh = 0xa8dd5c83d2e45245, .hl = 0x8044c2dfbfd2e54f, .lh =
        0x613ea92ca7435531, .ll = 0x7eb516d6274a5e70, .ex = -3, .sgn = 0x1},
    {.hh = 0xa3b54fcc1fba6989, .hl = 0xc74a0b21fb609f75, .lh =
        0x6d9e3e274454008c, .ll = 0x86b50a35a580605e, .ex = -3, .sgn = 0x1},
    {.hh = 0x99574f13c570d0fa, .hl = 0x8f9603ad3a5d326c, .lh =
        0xa9f8962637748dd9, .ll = 0x579c23d222f57221, .ex = -3, .sgn = 0x1},
    {.hh = 0x94214a583d31fc6b, .hl = 0xb455652111619632, .lh =
        0xea3495efa5929e30, .ll = 0xe169eb9dd3e73455, .ex = -3, .sgn = 0x1},
    {.hh = 0x8ee68cbaa95bdaf5, .hl = 0x22a183c1cb0abad4, .lh =
        0x3eea455a0d24eaa1, .ll = 0x88e253add7aa67c4, .ex = -3, .sgn = 0x1},
    {.hh = 0x89a70da448316ff9, .hl = 0xad20807c9996bec9, .lh =
        0xede2c27d582dd47a, .ll = 0x70dca895b48a5463, .ex = -3, .sgn = 0x1},
    {.hh = 0xfe33507858052482, .hl = 0x69a31ca846f37fb2, .lh =
        0x854df8cd8923479d, .ll = 0x843aeb746176fbc0, .ex = -4, .sgn = 0x1},
    {.hh = 0xf397608bfd2d90e5, .hl = 0xedaecee14f902752, .lh =
        0xa1dc5b384b68c4f1, .ll = 0xe668d05cea069df1, .ex = -4, .sgn = 0x1},
    {.hh = 0xe8f1a71adc16d268, .hl = 0x59c7991e5f2c5786, .lh =
        0x582d052e2de438ae, .ll = 0xf70b7be656258b60, .ex = -4, .sgn = 0x1},
    {.hh = 0xde4212056d5dd31d, .hl = 0x962d3728cbd5c3cb, .lh =
        0x20e2840871dc1065, .ll = 0x4d5031be7b9c6526, .ex = -4, .sgn = 0x1},
    {.hh = 0xd3888ef9a4249f5a, .hl = 0x22c0f1de169d8930, .lh =
        0x4eaddd47f55f9e80, .ll = 0xc0680f0890cc4ff1, .ex = -4, .sgn = 0x1},
    {.hh = 0xc8c50b72319ad573, .hl = 0x91924a6d9d1d1904, .lh =
        0x6b227370f7cb86bd, .ll = 0x9e3e2d3b2a956fb0, .ex = -4, .sgn = 0x1},
    {.hh = 0xb31fb7d64898b3e6, .hl = 0x629c130a22bad61e, .lh =
        0x5283e7d58e93fcc2, .ll = 0x4922424ff28c6bb8, .ex = -4, .sgn = 0x1},
    {.hh = 0xa83dc1b019ddb6a7, .hl = 0x969bdb4d16a214f6, .lh =
        0x3ca4d4f86091cf70, .ll = 0xc31c3c6b7edfcc63, .ex = -4, .sgn = 0x1},
    {.hh = 0x9d517ee93f8e16c0, .hl = 0x268890da5313b536, .lh =
        0xa4685f1e2ede2fdd, .ll = 0xd45b174bec66e2cb, .ex = -4, .sgn = 0x1},
    {.hh = 0x925adbf09ad1e44d, .hl = 0x1679a8afb2d05b6d, .lh =
        0xce48ee52e2ee9669, .ll = 0x801fecf7d206315f, .ex = -4, .sgn = 0x1},
    {.hh = 0x8759c4fd14fcd59e, .hl = 0x7ba5d5ccc90b8335, .lh =
        0xc8a879e3eee911a8, .ll = 0xbdf35c07d56af5d8, .ex = -4, .sgn = 0x1},
    {.hh = 0xf89c4c19929cfd0e, .hl = 0x6835ddbcad87b2fa, .lh =
        0xf2b454af3b147ac4, .ll = 0xdefd67e78ed844d5, .ex = -5, .sgn = 0x1},
    {.hh = 0xe26fd5c8555af7a7, .hl = 0xc7c34f31dc4142bd, .lh =
        0x2b182fdaac375356, .ll = 0xfc2973b134e96a2a, .ex = -5, .sgn = 0x1},
    {.hh = 0xcc2dfe1a4a8ca305, .hl = 0x71da87bd08571f2, .lh =
        0x4bf53dfcace32756, .ll = 0x87f3ceadfb286e2c, .ex = -5, .sgn = 0x1},
    {.hh = 0xb5d69bac77ec3989, .hl = 0xb03784b5be084906, .lh =
        0x366f25ae368399c0, .ll = 0x63d2e2a20d79f0d0, .ex = -5, .sgn = 0x1},
    {.hh = 0x9f6984a342d13101, .hl = 0x3a5b81fc4947a943, .lh =
        0x22e98e9e253de6b8, .ll = 0xc75aa2526d8be845, .ex = -5, .sgn = 0x1},
    {.hh = 0x88e68ea899a0976c, .hl = 0xa2827d49a3a979b, .lh =
        0x57feea297d30b994, .ll = 0xd512972bdccecec0, .ex = -5, .sgn = 0x1},
    {.hh = 0xe49b1dd4287c3333, .hl = 0x7407b8ba69d85829, .lh =
        0xf80336ae6c2bf102, .ll = 0xfa92b3474908a437, .ex = -6, .sgn = 0x1},
    {.hh = 0xb73cb42e16914c53, .hl = 0x713f108c0857ca30, .lh =
        0x54bb796ddaa5803b, .ll = 0xc60ad64f441a2eb2, .ex = -6, .sgn = 0x1},
    {.hh = 0x89b188bd4bd8625d, .hl = 0xa0d364888a42362f, .lh =
        0x398463853df15782, .ll = 0x384e58384963f44d, .ex = -6, .sgn = 0x1},
    {.hh = 0xb7f285b778428bfc, .hl = 0x71bd800bca7a220e, .lh =
        0x66fb247932d20f2b, .ll = 0xebab210f09c0c362, .ex = -7, .sgn = 0x1},
    {.hh = 0x0, .hl = 0x0, .lh = 0x0, .ll = 0x0, .ex = 0, .sgn = 0x0},
};

/* acc_finetbl[i] holds a tint approximating -log2(finetbl[i].r) with
relative error at most 2^-256.
*/
static const qint64_t acc_finetbl[128] = {
    {.hh = 0x0, .hl = 0x0, .lh = 0x0, .ll = 0x0, .ex = 0, .sgn = 0x0},
    {.hh = 0x8a862ac30095c084, .hl = 0xe9bcfd0c62eaa2ca, .lh =
        0x6c5f92c172efd68a, .ll = 0x502850f96434c589, .ex = -11, .sgn = 0x0},
    {.hh = 0xe6e6d4749883fbe3, .hl = 0x794b6437fb56343, .lh =
        0xade811ee20b6fe4d, .ll = 0xd617a08e3d85ccd8, .ex = -11, .sgn = 0x0},
    {.hh = 0xa1a6a2a3113fe246, .hl = 0xc051d2c5f00a9bb8, .lh =
        0x8fd0beffa5503d2f, .ll = 0xd33fb64b52a8d967, .ex = -10, .sgn = 0x0},
    {.hh = 0xcfdcbef858660da1, .hl = 0xb6cb28db8c065b43, .lh =
        0xf7b1e1944191f5d5, .ll = 0x93cfa9fae2cce33d, .ex = -10, .sgn = 0x0},
    {.hh = 0xfe15bf96bc35246b, .hl = 0x13f6fda510aeec3b, .lh =
        0x47a3ae2ce8279293, .ll = 0x46c6ee6ef425fe50, .ex = -10, .sgn = 0x0},
    {.hh = 0x9628d26d7448a43f, .hl = 0x9886a71b25a2085d, .lh =
        0x2e5489158ce705ac, .ll = 0x94e04246af8813e5, .ex = -9, .sgn = 0x0},
    {.hh = 0xad483790cd6339fa, .hl = 0x94c99761b8eab3d7, .lh =
        0xb5815e95a8e6aec9, .ll = 0x99c6616deccf1fa5, .ex = -9, .sgn = 0x0},
    {.hh = 0xc4690f63d0c66aa1, .hl = 0x7ef732b69334cf4f, .lh =
        0xac7dad2d3d236e18, .ll = 0x9ad568a03bbba711, .ex = -9, .sgn = 0x0},
    {.hh = 0xdb8b5a14ee86965f, .hl = 0xa2f2bb9e156b0f36, .lh =
        0xb54cc772d936de6d, .ll = 0xf013e48d739f19a1, .ex = -9, .sgn = 0x0},
    {.hh = 0xf2af17d29f7295c0, .hl = 0x7b3a20aa5289695e, .lh =
        0xabd229732ebe993, .ll = 0xde30213971b61242, .ex = -9, .sgn = 0x0},
    {.hh = 0x84ea2465b28af4e7, .hl = 0x6fa5b7657b3239a7, .lh =
        0x64bfff3025d02e24, .ll = 0xf2d6d2dfa3544bdc, .ex = -8, .sgn = 0x0},
    {.hh = 0x907d7696e4dd7671, .hl = 0xdfb994fc4e2917de, .lh = 0xec9f7e33764623,
        .ll = 0xfd3adb284633f890, .ex = -8, .sgn = 0x0},
    {.hh = 0x9c11829430368212, .hl = 0x58071e33dd1dc498, .lh =
        0x540c5013b92ac19a, .ll = 0xbce78f6115a12afb, .ex = -8, .sgn = 0x0},
    {.hh = 0xa7a64874e27d68d9, .hl = 0x4333953d5aa887d4, .lh =
        0x670877f99d2c08dd, .ll = 0xc73c26a70efe5ca4, .ex = -8, .sgn = 0x0},
    {.hh = 0xb33bc8504dfc33c4, .hl = 0x24b9a32167f99c98, .lh =
        0xc34fb78004d80001, .ll = 0xa266fd7d00d3a88f, .ex = -8, .sgn = 0x0},
    {.hh = 0xbed2023dc960bd85, .hl = 0x5c68dc464dd695f5, .lh =
        0x5c388629c2d5235f, .ll = 0xdf0714cb5f56f6c2, .ex = -8, .sgn = 0x0},
    {.hh = 0xca68f654afbdcca4, .hl = 0x5645af9f5973e9d1, .lh =
        0xbcacb6adb9f3f551, .ll = 0x8ba6d07d37389125, .ex = -8, .sgn = 0x0},
    {.hh = 0xd600a4ac608c2df6, .hl = 0x4817dca07af21877, .lh =
        0x8f928b05438f9d2c, .ll = 0xf50bfedc58f37567, .ex = -8, .sgn = 0x0},
    {.hh = 0xe1990d5c3fabcf6f, .hl = 0x9e042f9fd2388be3, .lh =
        0x87baa1d89d8c90dd, .ll = 0x670c834c7672f8ef, .ex = -8, .sgn = 0x0},
    {.hh = 0xed32307bb564db4e, .hl = 0x379cef385edf3672, .lh =
        0xdcd60e719fa118d7, .ll = 0x405e03fd31a344ac, .ex = -8, .sgn = 0x0},
    {.hh = 0xf8cc0e222e68d39c, .hl = 0x96e31789b174973f, .lh =
        0x5781793da345ed21, .ll = 0xdfb06d5244d4d9d8, .ex = -8, .sgn = 0x0},
    {.hh = 0x823353338de9d707, .hl = 0x11609cee397740f2, .lh =
        0xcb7a740b83b62ad7, .ll = 0x35af8cc38ba918c, .ex = -7, .sgn = 0x0},
    {.hh = 0x8800fcb0f996781a, .hl = 0x4f4bcc23842b04a6, .lh =
        0xeede69b0dc464df4, .ll = 0xbb2f6fe3ef7980e0, .ex = -7, .sgn = 0x0},
    {.hh = 0x8dcf039517346607, .hl = 0x7c3feeb65aa00327, .lh =
        0x4a2e2d5b30a8c268, .ll = 0xf3c134e74ecce6e1, .ex = -7, .sgn = 0x0},
    {.hh = 0x939d67eba5f49e78, .hl = 0xc7fed0304d420e7e, .lh =
        0x44f4bff0c9bc956, .ll = 0x369a322f9a2c786b, .ex = -7, .sgn = 0x0},
    {.hh = 0x996c29c0673f9264, .hl = 0xb6fde0c7ed42b4d, .lh =
        0x599f87e8e2add80c, .ll = 0x91165550b3cb82f8, .ex = -7, .sgn = 0x0},
    {.hh = 0x9f3b491f1eb5b4d8, .hl = 0x9712b05d5084f6f3, .lh =
        0x24a21b33f0944f70, .ll = 0xbf78fc6d2cce8f72, .ex = -7, .sgn = 0x0},
    {.hh = 0xa50ac613923009f9, .hl = 0xf06455adebff9dcf, .lh =
        0x20e7b0fe3e8e5406, .ll = 0x6d65a53fd72821fc, .ex = -7, .sgn = 0x0},
    {.hh = 0xaadaa0a989c0b627, .hl = 0x8f2fbf5bd55f7e91, .lh =
        0xf4440a79030b6602, .ll = 0xd2b98aba34237aff, .ex = -7, .sgn = 0x0},
    {.hh = 0xb0aad8eccfb38d51, .hl = 0xabc9265386172074, .lh =
        0x3669e5af860ce188, .ll = 0xbf192b97198ba344, .ex = -7, .sgn = 0x0},
    {.hh = 0xb67b6ee9308ea27b, .hl = 0x2f3bbe8e8d72abec, .lh =
        0x2465c504fd423f43, .ll = 0x18cb456a71a50d87, .ex = -7, .sgn = 0x0},
    {.hh = 0x0, .hl = 0x0, .lh = 0x0, .ll = 0x0, .ex = 0, .sgn = 0x0},
    {.hh = 0x0, .hl = 0x0, .lh = 0x0, .ll = 0x0, .ex = 0, .sgn = 0x0},
    {.hh = 0x0, .hl = 0x0, .lh = 0x0, .ll = 0x0, .ex = 0, .sgn = 0x0},
    {.hh = 0x0, .hl = 0x0, .lh = 0x0, .ll = 0x0, .ex = 0, .sgn = 0x0},
    {.hh = 0x0, .hl = 0x0, .lh = 0x0, .ll = 0x0, .ex = 0, .sgn = 0x0},
    {.hh = 0x0, .hl = 0x0, .lh = 0x0, .ll = 0x0, .ex = 0, .sgn = 0x0},
    {.hh = 0x0, .hl = 0x0, .lh = 0x0, .ll = 0x0, .ex = 0, .sgn = 0x0},
    {.hh = 0x0, .hl = 0x0, .lh = 0x0, .ll = 0x0, .ex = 0, .sgn = 0x0},
    {.hh = 0x0, .hl = 0x0, .lh = 0x0, .ll = 0x0, .ex = 0, .sgn = 0x0},
    {.hh = 0x0, .hl = 0x0, .lh = 0x0, .ll = 0x0, .ex = 0, .sgn = 0x0},
    {.hh = 0x0, .hl = 0x0, .lh = 0x0, .ll = 0x0, .ex = 0, .sgn = 0x0},
    {.hh = 0x0, .hl = 0x0, .lh = 0x0, .ll = 0x0, .ex = 0, .sgn = 0x0},
    {.hh = 0x0, .hl = 0x0, .lh = 0x0, .ll = 0x0, .ex = 0, .sgn = 0x0},
    {.hh = 0x0, .hl = 0x0, .lh = 0x0, .ll = 0x0, .ex = 0, .sgn = 0x0},
    {.hh = 0x0, .hl = 0x0, .lh = 0x0, .ll = 0x0, .ex = 0, .sgn = 0x0},
    {.hh = 0x0, .hl = 0x0, .lh = 0x0, .ll = 0x0, .ex = 0, .sgn = 0x0},
    {.hh = 0x0, .hl = 0x0, .lh = 0x0, .ll = 0x0, .ex = 0, .sgn = 0x0},
    {.hh = 0x0, .hl = 0x0, .lh = 0x0, .ll = 0x0, .ex = 0, .sgn = 0x0},
    {.hh = 0x0, .hl = 0x0, .lh = 0x0, .ll = 0x0, .ex = 0, .sgn = 0x0},
    {.hh = 0x0, .hl = 0x0, .lh = 0x0, .ll = 0x0, .ex = 0, .sgn = 0x0},
    {.hh = 0x0, .hl = 0x0, .lh = 0x0, .ll = 0x0, .ex = 0, .sgn = 0x0},
    {.hh = 0x0, .hl = 0x0, .lh = 0x0, .ll = 0x0, .ex = 0, .sgn = 0x0},
    {.hh = 0x0, .hl = 0x0, .lh = 0x0, .ll = 0x0, .ex = 0, .sgn = 0x0},
    {.hh = 0x0, .hl = 0x0, .lh = 0x0, .ll = 0x0, .ex = 0, .sgn = 0x0},
    {.hh = 0x0, .hl = 0x0, .lh = 0x0, .ll = 0x0, .ex = 0, .sgn = 0x0},
    {.hh = 0x0, .hl = 0x0, .lh = 0x0, .ll = 0x0, .ex = 0, .sgn = 0x0},
    {.hh = 0x0, .hl = 0x0, .lh = 0x0, .ll = 0x0, .ex = 0, .sgn = 0x0},
    {.hh = 0x0, .hl = 0x0, .lh = 0x0, .ll = 0x0, .ex = 0, .sgn = 0x0},
    {.hh = 0x0, .hl = 0x0, .lh = 0x0, .ll = 0x0, .ex = 0, .sgn = 0x0},
    {.hh = 0x0, .hl = 0x0, .lh = 0x0, .ll = 0x0, .ex = 0, .sgn = 0x0},
    {.hh = 0x0, .hl = 0x0, .lh = 0x0, .ll = 0x0, .ex = 0, .sgn = 0x0},
    {.hh = 0x0, .hl = 0x0, .lh = 0x0, .ll = 0x0, .ex = 0, .sgn = 0x0},
    {.hh = 0xb7f285b778428bfc, .hl = 0x71bd800bca7a220e, .lh =
        0x66fb247932d20f2b, .ll = 0xebab210f09c0c362, .ex = -7, .sgn = 0x1},
    {.hh = 0xb2387a247d8284e3, .hl = 0x57e870fc57e499a4, .lh =
        0x636a285aa4f40f4d, .ll = 0x566ce48b7a855936, .ex = -7, .sgn = 0x1},
    {.hh = 0xb2387a247d8284e3, .hl = 0x57e870fc57e499a4, .lh =
        0x636a285aa4f40f4d, .ll = 0x566ce48b7a855936, .ex = -7, .sgn = 0x1},
    {.hh = 0xac7e139e29661e76, .hl = 0xb5980cc40038da56, .lh =
        0x124ed60116edd69d, .ll = 0x75464e82713eeb61, .ex = -7, .sgn = 0x1},
    {.hh = 0xac7e139e29661e76, .hl = 0xb5980cc40038da56, .lh =
        0x124ed60116edd69d, .ll = 0x75464e82713eeb61, .ex = -7, .sgn = 0x1},
    {.hh = 0xa6c352193251e102, .hl = 0x44c310c007b30aa5, .lh =
        0x1ebe915ff51652b6, .ll = 0xb3510c10ec789a54, .ex = -7, .sgn = 0x1},
    {.hh = 0xa6c352193251e102, .hl = 0x44c310c007b30aa5, .lh =
        0x1ebe915ff51652b6, .ll = 0xb3510c10ec789a54, .ex = -7, .sgn = 0x1},
    {.hh = 0xa108358a4c904614, .hl = 0xdbfbbb13187aa419, .lh =
        0x39951be9b663b6d6, .ll = 0x83f85d146176e716, .ex = -7, .sgn = 0x1},
    {.hh = 0xa108358a4c904614, .hl = 0xdbfbbb13187aa419, .lh =
        0x39951be9b663b6d6, .ll = 0x83f85d146176e716, .ex = -7, .sgn = 0x1},
    {.hh = 0x9b4cbde62a5132e2, .hl = 0x669d1d0662ca1ff6, .lh =
        0x5cdd3405cd1f6a0a, .ll = 0x1fb503d4e23c8b1e, .ex = -7, .sgn = 0x1},
    {.hh = 0x9b4cbde62a5132e2, .hl = 0x669d1d0662ca1ff6, .lh =
        0x5cdd3405cd1f6a0a, .ll = 0x1fb503d4e23c8b1e, .ex = -7, .sgn = 0x1},
    {.hh = 0x9590eb217ba9727c, .hl = 0x604c63eb35c13aee, .lh =
        0xa8db3c930bf84b62, .ll = 0x6b669dbbcc034bcd, .ex = -7, .sgn = 0x1},
    {.hh = 0x9590eb217ba9727c, .hl = 0x604c63eb35c13aee, .lh =
        0xa8db3c930bf84b62, .ll = 0x6b669dbbcc034bcd, .ex = -7, .sgn = 0x1},
    {.hh = 0x8fd4bd30ee922fe0, .hl = 0xc457fc2daaa8520c, .lh =
        0xff24b543efd19790, .ll = 0x123a1c21d1f4880a, .ex = -7, .sgn = 0x1},
    {.hh = 0x8fd4bd30ee922fe0, .hl = 0xc457fc2daaa8520c, .lh =
        0xff24b543efd19790, .ll = 0x123a1c21d1f4880a, .ex = -7, .sgn = 0x1},
    {.hh = 0x8a1834092ee86fdf, .hl = 0x6177b8e871103a55, .lh =
        0xf9d8117f0decd0b7, .ll = 0xb53f291134c8ed97, .ex = -7, .sgn = 0x1},
    {.hh = 0x8a1834092ee86fdf, .hl = 0x6177b8e871103a55, .lh =
        0xf9d8117f0decd0b7, .ll = 0xb53f291134c8ed97, .ex = -7, .sgn = 0x1},
    {.hh = 0x845b4f9ee66c8ad5, .hl = 0x826a6d91778376ef, .lh =
        0xad22810102c2d786, .ll = 0xc63cde57a4952c15, .ex = -7, .sgn = 0x1},
    {.hh = 0x845b4f9ee66c8ad5, .hl = 0x826a6d91778376ef, .lh =
        0xad22810102c2d786, .ll = 0xc63cde57a4952c15, .ex = -7, .sgn = 0x1},
    {.hh = 0xfd3c1fcd79834c7f, .hl = 0xb7cd4e8a6759dd18, .lh =
        0x2b38fbde45913eba, .ll = 0xf83efa3b888eddea, .ex = -8, .sgn = 0x1},
    {.hh = 0xfd3c1fcd79834c7f, .hl = 0xb7cd4e8a6759dd18, .lh =
        0x2b38fbde45913eba, .ll = 0xf83efa3b888eddea, .ex = -8, .sgn = 0x1},
    {.hh = 0xf1c0e9aaaeda5c45, .hl = 0x609adf919c095106, .lh =
        0x30f8e22370cca02, .ll = 0xac9dac562c5d78eb, .ex = -8, .sgn = 0x1},
    {.hh = 0xf1c0e9aaaeda5c45, .hl = 0x609adf919c095106, .lh =
        0x30f8e22370cca02, .ll = 0xac9dac562c5d78eb, .ex = -8, .sgn = 0x1},
    {.hh = 0xe644fcbeb3ac9c90, .hl = 0x330e7b211e535367, .lh =
        0xa3eb3dd356f3d057, .ll = 0xb40152fe8f73d339, .ex = -8, .sgn = 0x1},
    {.hh = 0xe644fcbeb3ac9c90, .hl = 0x330e7b211e535367, .lh =
        0xa3eb3dd356f3d057, .ll = 0xb40152fe8f73d339, .ex = -8, .sgn = 0x1},
    {.hh = 0xdac858f2ca8ad6a8, .hl = 0xd2d8d3db7ba4fdea, .lh = 0x1306ae0cb59b7c,
        .ll = 0x85a85eeee42a8d6e, .ex = -8, .sgn = 0x1},
    {.hh = 0xdac858f2ca8ad6a8, .hl = 0xd2d8d3db7ba4fdea, .lh = 0x1306ae0cb59b7c,
        .ll = 0x85a85eeee42a8d6e, .ex = -8, .sgn = 0x1},
    {.hh = 0xcf4afe3031c73761, .hl = 0x222771f780842123, .lh =
        0x9b4a3499f7c927ae, .ll = 0xe9c201fa0623d166, .ex = -8, .sgn = 0x1},
    {.hh = 0xcf4afe3031c73761, .hl = 0x222771f780842123, .lh =
        0x9b4a3499f7c927ae, .ll = 0xe9c201fa0623d166, .ex = -8, .sgn = 0x1},
    {.hh = 0xc3ccec6023744094, .hl = 0xfeb55bebcdb9b189, .lh =
        0xaaf83f8e06b618da, .ll = 0xf5fe1eed75dec965, .ex = -8, .sgn = 0x1},
    {.hh = 0xc3ccec6023744094, .hl = 0xfeb55bebcdb9b189, .lh =
        0xaaf83f8e06b618da, .ll = 0xf5fe1eed75dec965, .ex = -8, .sgn = 0x1},
    {.hh = 0xb84e236bd563ba56, .hl = 0xcde92497c21d6f04, .lh =
        0x4ff1f978abf5506e, .ll = 0xaa4a93db4258ac62, .ex = -8, .sgn = 0x1},
    {.hh = 0xb84e236bd563ba56, .hl = 0xcde92497c21d6f04, .lh =
        0x4ff1f978abf5506e, .ll = 0xaa4a93db4258ac62, .ex = -8, .sgn = 0x1},
    {.hh = 0xaccea33c7925a3c7, .hl = 0xb88c7c21367036fe, .lh =
        0x51bcc70bebdc51ac, .ll = 0x6ccaa3c73a26d80f, .ex = -8, .sgn = 0x1},
    {.hh = 0xaccea33c7925a3c7, .hl = 0xb88c7c21367036fe, .lh =
        0x51bcc70bebdc51ac, .ll = 0x6ccaa3c73a26d80f, .ex = -8, .sgn = 0x1},
    {.hh = 0xa14e6bbb3c07239b, .hl = 0x769baa78775f128c, .lh =
        0x4c6855010eb293b, .ll = 0x4403fb4b7583309f, .ex = -8, .sgn = 0x1},
    {.hh = 0xa14e6bbb3c07239b, .hl = 0x769baa78775f128c, .lh =
        0x4c6855010eb293b, .ll = 0x4403fb4b7583309f, .ex = -8, .sgn = 0x1},
    {.hh = 0x95cd7cd147117847, .hl = 0x8b9d9d5879701c9a, .lh =
        0x73cacda7f09b3b64, .ll = 0x1db3dfaeabc23522, .ex = -8, .sgn = 0x1},
    {.hh = 0x95cd7cd147117847, .hl = 0x8b9d9d5879701c9a, .lh =
        0x73cacda7f09b3b64, .ll = 0x1db3dfaeabc23522, .ex = -8, .sgn = 0x1},
    {.hh = 0x8a4bd667bf08e7dd, .hl = 0xd3e76fa49e34c62f, .lh =
        0x15f98c516d93c09e, .ll = 0x2ebb0e404d39c0b8, .ex = -8, .sgn = 0x1},
    {.hh = 0x8a4bd667bf08e7dd, .hl = 0xd3e76fa49e34c62f, .lh =
        0x15f98c516d93c09e, .ll = 0x2ebb0e404d39c0b8, .ex = -8, .sgn = 0x1},
    {.hh = 0xfd92f0cf88d75f24, .hl = 0x86410a676480a5a6, .lh =
        0xfee24bf355f62327, .ll = 0xbe2995707812c6f6, .ex = -9, .sgn = 0x1},
    {.hh = 0xfd92f0cf88d75f24, .hl = 0x86410a676480a5a6, .lh =
        0xfee24bf355f62327, .ll = 0xbe2995707812c6f6, .ex = -9, .sgn = 0x1},
    {.hh = 0xe68cc574e6e1e5d7, .hl = 0x689d08ca6c7c3eb1, .lh =
        0x349279c75256d20b, .ll = 0xb8057e2cd419f1fc, .ex = -9, .sgn = 0x1},
    {.hh = 0xe68cc574e6e1e5d7, .hl = 0x689d08ca6c7c3eb1, .lh =
        0x349279c75256d20b, .ll = 0xb8057e2cd419f1fc, .ex = -9, .sgn = 0x1},
    {.hh = 0xcf852a91c80f553f, .hl = 0x57453c8d5dc64ce0, .lh =
        0xf788997112090a4a, .ll = 0x4ebbfb4570a3329e, .ex = -9, .sgn = 0x1},
    {.hh = 0xcf852a91c80f553f, .hl = 0x57453c8d5dc64ce0, .lh =
        0xf788997112090a4a, .ll = 0x4ebbfb4570a3329e, .ex = -9, .sgn = 0x1},
    {.hh = 0xb87c1ff853ab2631, .hl = 0xd4676d1d81755808, .lh =
        0xc691a0905f1e2c27, .ll = 0x9d2204e831254d6e, .ex = -9, .sgn = 0x1},
    {.hh = 0xb87c1ff853ab2631, .hl = 0xd4676d1d81755808, .lh =
        0xc691a0905f1e2c27, .ll = 0x9d2204e831254d6e, .ex = -9, .sgn = 0x1},
    {.hh = 0xa171a57aa86c3551, .hl = 0x67862c8ec9dcd60d, .lh =
        0x50c1583992a610d4, .ll = 0xcdc386af31a4e7ca, .ex = -9, .sgn = 0x1},
    {.hh = 0xa171a57aa86c3551, .hl = 0x67862c8ec9dcd60d, .lh =
        0x50c1583992a610d4, .ll = 0xcdc386af31a4e7ca, .ex = -9, .sgn = 0x1},
    {.hh = 0x8a65baeadc729ec5, .hl = 0x4d36cd474f65a317, .lh =
        0x570a4455dd16cf44, .ll = 0xf530b2a948060f3f, .ex = -9, .sgn = 0x1},
    {.hh = 0x8a65baeadc729ec5, .hl = 0x4d36cd474f65a317, .lh =
        0x570a4455dd16cf44, .ll = 0xf530b2a948060f3f, .ex = -9, .sgn = 0x1},
    {.hh = 0xe6b0c035fa8b328c, .hl = 0x162ef4b0e838c363, .lh =
        0x28150da572dd7ffe, .ll = 0x1d583fe495f2d584, .ex = -10, .sgn = 0x1},
    {.hh = 0xe6b0c035fa8b328c, .hl = 0x162ef4b0e838c363, .lh =
        0x28150da572dd7ffe, .ll = 0x1d583fe495f2d584, .ex = -10, .sgn = 0x1},
    {.hh = 0xb89329ba1fa2a0fd, .hl = 0x4fca1c931bd6e6d5, .lh =
        0xd769e9cbf9afec63, .ll = 0x19073808051a937c, .ex = -10, .sgn = 0x1},
    {.hh = 0xb89329ba1fa2a0fd, .hl = 0x4fca1c931bd6e6d5, .lh =
        0xd769e9cbf9afec63, .ll = 0x19073808051a937c, .ex = -10, .sgn = 0x1},
    {.hh = 0x8a72b20620c97d84, .hl = 0x8ef87f1a11cdb726, .lh =
        0xb79c7bae6fd7c1be, .ll = 0x19131acd5bca3a62, .ex = -10, .sgn = 0x1},
    {.hh = 0x8a72b20620c97d84, .hl = 0x8ef87f1a11cdb726, .lh =
        0xb79c7bae6fd7c1be, .ll = 0x19131acd5bca3a62, .ex = -10, .sgn = 0x1},
    {.hh = 0xb89eb17bcabe1857, .hl = 0xa9d69d37bc0a5bac, .lh =
        0xf4107fa9468ea43, .ll = 0x5da5fc4298448794, .ex = -11, .sgn = 0x1},
    {.hh = 0xb89eb17bcabe1857, .hl = 0xa9d69d37bc0a5bac, .lh =
        0xf4107fa9468ea43, .ll = 0x5da5fc4298448794, .ex = -11, .sgn = 0x1},
    {.hh = 0xb8a476150dfe4470, .hl = 0x878035864d84b319, .lh =
        0xdbd937b5fab3906, .ll = 0x7b827a4de8bde1b7, .ex = -12, .sgn = 0x1},
    {.hh = 0x0, .hl = 0x0, .lh = 0x0, .ll = 0x0, .ex = 0, .sgn = 0x0},
    {.hh = 0x0, .hl = 0x0, .lh = 0x0, .ll = 0x0, .ex = 0, .sgn = 0x0},
};

/* t0[i] is a double-double approximation of 2^(i/2^20)
   with absolute error less than 2^-107 */
_Alignas(16) static const double t0[32][2] = {
   {0x1p+0, 0x0p+0},
   {0x1.00000b1721bdp+0, -0x1.b31303b78afcbp-55},
   {0x1.0000162e43f5p+0, -0x1.f3be7c7f49f19p-54},
   {0x1.0000214566a7fp+0, 0x1.656c292b5fbf1p-55},
   {0x1.00002c5c89d5fp+0, -0x1.c9ad941ba99ffp-55},
   {0x1.00003773ad7eep+0, 0x1.46efec33f13d8p-54},
   {0x1.0000428ad1a2ep+0, -0x1.914187f0dd6eep-55},
   {0x1.00004da1f641dp+0, 0x1.db985450c12b8p-55},
   {0x1.000058b91b5bdp+0, -0x1.9474449f85921p-54},
   {0x1.000063d040f0cp+0, -0x1.38342ddcff839p-56},
   {0x1.00006ee76700bp+0, 0x1.84adb511b1f9bp-55},
   {0x1.000079fe8d8bap+0, 0x1.9e0c725732612p-54},
   {0x1.00008515b491ap+0, -0x1.b9973f0700531p-54},
   {0x1.0000902cdc129p+0, -0x1.433f347dc5b72p-54},
   {0x1.00009b44040e8p+0, -0x1.fb2cd1d4bcb48p-55},
   {0x1.0000a65b2c857p+0, -0x1.ce8fae3689858p-55},
   {0x1.0000b17255776p+0, -0x1.fdfcf3a05ada9p-55},
   {0x1.0000bc897ee45p+0, -0x1.43654bba06cc7p-54},
   {0x1.0000c7a0a8cc4p+0, -0x1.b327477af948p-54},
   {0x1.0000d2b7d32f2p+0, 0x1.b310985998c3ep-54},
   {0x1.0000ddcefe0d1p+0, 0x1.e12eb27e260dbp-55},
   {0x1.0000e8e62966p+0, 0x1.b0802fe7cf65ap-60},
   {0x1.0000f3fd5539fp+0, -0x1.091a6b8bd2cep-54},
   {0x1.0000ff148188dp+0, 0x1.c2571a0472bcp-54},
   {0x1.00010a2bae52cp+0, 0x1.a9ae5c9baf091p-56},
   {0x1.00011542db97bp+0, -0x1.0f87ee5f25c56p-54},
   {0x1.0001205a09579p+0, 0x1.55d18f46462bp-54},
   {0x1.00012b7137928p+0, -0x1.90cba8180959p-56},
   {0x1.0001368866486p+0, 0x1.c3bfabad94de8p-54},
   {0x1.0001419f95795p+0, -0x1.880d4cf4cfe93p-57},
   {0x1.00014cb6c5253p+0, 0x1.bede1c249162bp-54},
   {0x1.000157cdf54c2p+0, -0x1.ad2ff3ac0a8b3p-56},
};

/* t1[i] is a double-double approximation of 2^(i/2^15)
   with absolute error less than 2^-107 */
_Alignas(16) static const double t1[32][2] = {
   {0x1p+0, 0x0p+0},
   {0x1.000162e525eep+0, 0x1.51d5115f56655p-54},
   {0x1.0002c5cc37da9p+0, 0x1.247426170d232p-54},
   {0x1.000428b535c85p+0, 0x1.fb74d9ea60832p-54},
   {0x1.00058ba01fbap+0, -0x1.a4a4d4cad39fep-54},
   {0x1.0006ee8cf5b22p+0, 0x1.932ef86740288p-55},
   {0x1.0008517bb7b38p+0, -0x1.9bcb5db05e94p-57},
   {0x1.0009b46c65c0bp+0, 0x1.eb71a14c21e8bp-54},
   {0x1.000b175effdc7p+0, 0x1.ae8e38c59c72ap-54},
   {0x1.000c7a5386096p+0, 0x1.9efe59410befap-54},
   {0x1.000ddd49f84a3p+0, 0x1.1b41ae4029256p-56},
   {0x1.000f404256a18p+0, 0x1.87fa20970e17ap-57},
   {0x1.0010a33ca112p+0, -0x1.68ddbffb2ac39p-58},
   {0x1.00120638d79e5p+0, 0x1.fcfcbaad3ac82p-54},
   {0x1.00136936fa493p+0, 0x1.f2be4da91d517p-55},
   {0x1.0014cc3709154p+0, -0x1.257410422c2fdp-55},
   {0x1.00162f3904052p+0, -0x1.7b5d0d58ea8f4p-58},
   {0x1.0017923ceb1b8p+0, 0x1.f5e282a52dbd9p-55},
   {0x1.0018f542be5b1p+0, 0x1.36ad1777e482p-54},
   {0x1.001a584a7dc68p+0, -0x1.a447def06db7ep-55},
   {0x1.001bbb5429606p+0, 0x1.73c902846716ep-54},
   {0x1.001d1e5fc12b8p+0, -0x1.6354c4339b91p-54},
   {0x1.001e816d452a6p+0, 0x1.3da68462bd1e4p-54},
   {0x1.001fe47cb55fdp+0, -0x1.334e0c9692b31p-58},
   {0x1.0021478e11ce6p+0, 0x1.4115cb6b16a8ep-54},
   {0x1.0022aaa15a78dp+0, -0x1.6c81d3063bdb2p-57},
   {0x1.00240db68f61cp+0, -0x1.c65136ca57a55p-54},
   {0x1.002570cdb08bdp+0, -0x1.ded5dcc6c5bd4p-55},
   {0x1.0026d3e6bdf9bp+0, 0x1.e3a2b72b6b281p-55},
   {0x1.00283701b7ae2p+0, -0x1.870119822944dp-54},
   {0x1.00299a1e9dabbp+0, -0x1.bd5a8a6af3c4ep-54},
   {0x1.002afd3d6ff51p+0, -0x1.13c6aeb99597p-54},
};

/* t2[i] is a double-double approximation of 2^(i/2^10)
   with absolute error less than 2^-107 */
_Alignas(16) static const double t2[32][2] = {
   {0x1p+0, 0x0p+0},
   {0x1.002c605e2e8cfp+0, -0x1.d7c96f201bb2fp-55},
   {0x1.0058c86da1c0ap+0, -0x1.5e00e62d6b30dp-56},
   {0x1.0085382faef83p+0, 0x1.da93f90835f75p-56},
   {0x1.00b1afa5abcbfp+0, -0x1.4f6b2a7609f71p-55},
   {0x1.00de2ed0ee0f5p+0, -0x1.406ac4e81a645p-57},
   {0x1.010ab5b2cbd11p+0, 0x1.c1d0660524e08p-54},
   {0x1.0137444c9b5b5p+0, -0x1.2b6aeb6176892p-56},
   {0x1.0163da9fb3335p+0, 0x1.b61299ab8cdb7p-54},
   {0x1.019078ad6a19fp+0, -0x1.008eff5142bf9p-56},
   {0x1.01bd1e77170b4p+0, 0x1.5e7626621eb5bp-56},
   {0x1.01e9cbfe113efp+0, -0x1.c11f5239bf535p-55},
   {0x1.02168143b0281p+0, -0x1.2bf310fc54eb6p-55},
   {0x1.02433e494b755p+0, -0x1.314aa16278aa3p-54},
   {0x1.027003103b10ep+0, -0x1.082ef51b61d7ep-56},
   {0x1.029ccf99d720ap+0, 0x1.64cbba902ca27p-58},
   {0x1.02c9a3e778061p+0, -0x1.19083535b085dp-56},
   {0x1.02f67ffa765e6p+0, -0x1.b8db0e9dbd87ep-55},
   {0x1.032363d42b027p+0, 0x1.fea8d61ed6016p-54},
   {0x1.03504f75ef071p+0, 0x1.bc2ee8e5799acp-54},
   {0x1.037d42e11bbccp+0, 0x1.56811eeade11ap-57},
   {0x1.03aa3e170aafep+0, -0x1.f1a93c1b824d3p-54},
   {0x1.03d7411915a8ap+0, 0x1.b7c00e7b751dap-54},
   {0x1.04044be896ab6p+0, 0x1.9dc3add8f9c02p-54},
   {0x1.04315e86e7f85p+0, -0x1.0a31c1977c96ep-54},
   {0x1.045e78f5640b9p+0, 0x1.35bc86af4ee9ap-56},
   {0x1.048b9b35659d8p+0, 0x1.21cd53d5e8b66p-57},
   {0x1.04b8c54847a28p+0, -0x1.e7992580447bp-56},
   {0x1.04e5f72f654b1p+0, 0x1.4c3793aa0d08dp-55},
   {0x1.051330ec1a03fp+0, 0x1.79a8be239ca45p-54},
   {0x1.0540727fc1762p+0, -0x1.abcae24b819dfp-54},
   {0x1.056dbbebb786bp+0, 0x1.06c87433776c9p-55},
};

/* t3[i] is a double-double approximation of 2^(i/2^5)
   with absolute error less than 2^-107 */
_Alignas(16)
static const double t3[32][2] = {
   {0x1p+0, 0x0p+0},
   {0x1.059b0d3158574p+0, 0x1.d73e2a475b465p-55},
   {0x1.0b5586cf9890fp+0, 0x1.8a62e4adc610bp-54},
   {0x1.11301d0125b51p+0, -0x1.6c51039449b3ap-54},
   {0x1.172b83c7d517bp+0, -0x1.19041b9d78a76p-55},
   {0x1.1d4873168b9aap+0, 0x1.e016e00a2643cp-54},
   {0x1.2387a6e756238p+0, 0x1.9b07eb6c70573p-54},
   {0x1.29e9df51fdee1p+0, 0x1.612e8afad1255p-55},
   {0x1.306fe0a31b715p+0, 0x1.6f46ad23182e4p-55},
   {0x1.371a7373aa9cbp+0, -0x1.63aeabf42eae2p-54},
   {0x1.3dea64c123422p+0, 0x1.ada0911f09ebcp-55},
   {0x1.44e086061892dp+0, 0x1.89b7a04ef80dp-59},
   {0x1.4bfdad5362a27p+0, 0x1.d4397afec42e2p-56},
   {0x1.5342b569d4f82p+0, -0x1.07abe1db13cadp-55},
   {0x1.5ab07dd485429p+0, 0x1.6324c054647adp-54},
   {0x1.6247eb03a5585p+0, -0x1.383c17e40b497p-54},
   {0x1.6a09e667f3bcdp+0, -0x1.bdd3413b26456p-54},
   {0x1.71f75e8ec5f74p+0, -0x1.16e4786887a99p-55},
   {0x1.7a11473eb0187p+0, -0x1.41577ee04992fp-55},
   {0x1.82589994cce13p+0, -0x1.d4c1dd41532d8p-54},
   {0x1.8ace5422aa0dbp+0, 0x1.6e9f156864b27p-54},
   {0x1.93737b0cdc5e5p+0, -0x1.75fc781b57ebcp-57},
   {0x1.9c49182a3f09p+0, 0x1.c7c46b071f2bep-56},
   {0x1.a5503b23e255dp+0, -0x1.d2f6edb8d41e1p-54},
   {0x1.ae89f995ad3adp+0, 0x1.7a1cd345dcc81p-54},
   {0x1.b7f76f2fb5e47p+0, -0x1.5584f7e54ac3bp-56},
   {0x1.c199bdd85529cp+0, 0x1.11065895048ddp-55},
   {0x1.cb720dcef9069p+0, 0x1.503cbd1e949dbp-56},
   {0x1.d5818dcfba487p+0, 0x1.2ed02d75b3707p-55},
   {0x1.dfc97337b9b5fp+0, -0x1.1a5cd4f184b5cp-54},
   {0x1.ea4afa2a490dap+0, -0x1.e9c23179c2893p-54},
   {0x1.f50765b6e454p+0, 0x1.9d3e12dd8a18bp-54},
};

/* For 0 <= i < 32, let (h, l) denote t0_corr[i]. Then 
   2^(i/2^20)*2^(h/2^-167)*2^(l/2^(-167-126))*2^eps = t0[i]
	 for some eps satisfying |eps| <= 2^-294.064,
         and where l denotes lh*2^64 + ll.
	 Furthermore :
	   - h may be signed, l is not
	   - |h| < 2^61
	   - |l| < 2^126
  Table generated by corr_tk(k=0) from powl.sage.
*/
static const corr_t t0_corr[32] = {
   {.h = 0LL,.lh = 0ULL,.ll = 0ULL},
   {.h = 774929132767867848LL,.lh = 1877417623945036096ULL,
       .ll = 2946102060019946640ULL},
   {.h = 1152983087779699084LL,.lh = 2854112676240020970ULL,
       .ll = 3486792221048696928ULL},
   {.h = 411479515052328607LL,.lh = 3461372359994950289ULL,
       .ll = 12152312648290311971ULL},
   {.h = 430489315293535351LL,.lh = 1304363903236854336ULL,
       .ll = 14851609239966531299ULL},
   {.h = 1567191953159852675LL,.lh = 4143902603473940408ULL,
       .ll = 16353543234576344964ULL},
   {.h = 193532155547004167LL,.lh = 2953378289009346596ULL,
       .ll = 673337807639235256ULL},
   {.h = -459684616915234986LL,.lh = 292091744314364626ULL,
       .ll = 5385086044652010622ULL},
   {.h = -1081731661819227306LL,.lh = 4167479800343936943ULL,
       .ll = 12635046618239985139ULL},
   {.h = 403814243698214526LL,.lh = 278569040164944092ULL,
       .ll = 17660525355986562313ULL},
   {.h = 555070806723885411LL,.lh = 2248257256854233118ULL,
       .ll = 17663579771879729817ULL},
   {.h = -407470032062119841LL,.lh = 1857294676771971437ULL,
       .ll = 13195107672451562259ULL},
   {.h = -1063427881900495373LL,.lh = 2963675100164639311ULL,
       .ll = 3462274273898311817ULL},
   {.h = -423382515246486031LL,.lh = 329378069527744126ULL,
       .ll = 2537249758277897189ULL},
   {.h = 440261468897549132LL,.lh = 1558056522350020454ULL,
       .ll = 6310835967003904796ULL},
   {.h = -742659601358045413LL,.lh = 4515058680046460125ULL,
       .ll = 13918117927443431125ULL},
   {.h = 77157518026342326LL,.lh = 3021537648705645327ULL,
       .ll = 17407997819184859975ULL},
   {.h = 826111294894068145LL,.lh = 1828098466315393397ULL,
       .ll = 8834480979744875422ULL},
   {.h = -838411632912129652LL,.lh = 3155534129043983369ULL,
       .ll = 18154696080117488242ULL},
   {.h = 1652397245814591285LL,.lh = 286192135387568950ULL,
       .ll = 15186312101125587588ULL},
   {.h = -306699853796005661LL,.lh = 2119012223438506862ULL,
       .ll = 1231966673515674499ULL},
   {.h = -3644671385737491LL,.lh = 1953199599587706369ULL,
       .ll = 13095817821484027179ULL},
   {.h = 401458940920939123LL,.lh = 603430287886083932ULL,
       .ll = 7452633664463290281ULL},
   {.h = -735396084717356438LL,.lh = 4324740189561577495ULL,
       .ll = 16216502057870408483ULL},
   {.h = 272037800551873727LL,.lh = 2355714735010911589ULL,
       .ll = 2910903783960484167ULL},
   {.h = -729907917177577149LL,.lh = 1287765903212814545ULL,
       .ll = 8344584172273110709ULL},
   {.h = 410449045200200515LL,.lh = 206050814502223634ULL,
       .ll = 15736071637589171320ULL},
   {.h = 381051676181877819LL,.lh = 3076490124979304507ULL,
       .ll = 3520072396569624453ULL},
   {.h = -1582054453251485069LL,.lh = 524480126911522609ULL,
       .ll = 8296779138412573297ULL},
   {.h = 79750016149675063LL,.lh = 4242381716696743401ULL,
       .ll = 282803620515757307ULL},
   {.h = -600563029754532991LL,.lh = 1930698367164787072ULL,
       .ll = 3628592756075222996ULL},
   {.h = -292580942853584671LL,.lh = 332452509863185593ULL,
       .ll = 14405767013311328059ULL},
};

/* For 0 <= i < 32, let (h, l) denote t1_corr[i]. Then 
   2^(i/2^15)*2^(h/2^-167)*2^(l/2^(-167-126))*2^eps = t2[i]
	 for some eps satisfying |eps| <= 2^-294.003.
	 Furthermore :
	   - h may be signed, l is not
	   - |h| < 2^61
	   - |l| < 2^126
  Table generated by corr_tk(k=1) from powl.sage.
*/
static const corr_t t1_corr[32] = {
   {.h = 0LL,.lh = 0ULL,.ll = 0ULL},
   {.h = 1188953751062791134LL,.lh = 2086390938573950067ULL,
       .ll = 4826928784532323317ULL},
   {.h = 1200389652625304084LL,.lh = 2685434046295363506ULL,
       .ll = 15420523437626342ULL},
   {.h = -262518421427856831LL,.lh = 370061188545645089ULL,
       .ll = 4789785131903739441ULL},
   {.h = -908785239346841084LL,.lh = 569295103404623815ULL,
       .ll = 9269529158181861301ULL},
   {.h = -269435382309264733LL,.lh = 376243117343056489ULL,
       .ll = 1550763655202437534ULL},
   {.h = 21766436124569359LL,.lh = 3424377584541956478ULL,
       .ll = 17671383104086764196ULL},
   {.h = -435358558109268233LL,.lh = 3022457375774224007ULL,
       .ll = 7794973847800415989ULL},
   {.h = -1018110162167119661LL,.lh = 1507442351835637750ULL,
       .ll = 14689795751289072121ULL},
   {.h = -1023552101470246661LL,.lh = 3916829430730806602ULL,
       .ll = 6951684205434248043ULL},
   {.h = -191443270819959372LL,.lh = 80570590733043138ULL,
       .ll = 17190356786238666267ULL},
   {.h = -150406130943380018LL,.lh = 2673858577758106594ULL,
       .ll = 14119339113821199808ULL},
   {.h = -23466250249022719LL,.lh = 2853918773925218492ULL,
       .ll = 17696018260859624766ULL},
   {.h = -1047390836450858784LL,.lh = 3865978597360116630ULL,
       .ll = 15500526870105070121ULL},
   {.h = 692913748158290335LL,.lh = 48225857049655798ULL,
       .ll = 14840543958109069277ULL},
   {.h = -561814798314761789LL,.lh = 3010485976946184646ULL,
       .ll = 8819873022417789679ULL},
   {.h = -98619637063377440LL,.lh = 4441957806117115117ULL,
       .ll = 3120479350716796085ULL},
   {.h = -249870542080734769LL,.lh = 3398325503434046707ULL,
       .ll = 17551487887720366469ULL},
   {.h = 634295850579542383LL,.lh = 3308853313819620192ULL,
       .ll = 7993625654491051464ULL},
   {.h = 65417985188852312LL,.lh = 483096963561942340ULL,
       .ll = 12962680571670057447ULL},
   {.h = -614426543014302436LL,.lh = 2959377363482573051ULL,
       .ll = 8593076768362713803ULL},
   {.h = -120634774829195467LL,.lh = 2952588742932461954ULL,
       .ll = 4601605825241518030ULL},
   {.h = 650954664248522803LL,.lh = 2812558602123452894ULL,
       .ll = 11640820773396380270ULL},
   {.h = 40401537892522165LL,.lh = 1390447014275346772ULL,
       .ll = 9517543706821362178ULL},
   {.h = -140444997293478671LL,.lh = 3223338636967069385ULL,
       .ll = 6705968974674712053ULL},
   {.h = 90807363200474862LL,.lh = 3426000142274961548ULL,
       .ll = 4684375371610364606ULL},
   {.h = -45104394707644236LL,.lh = 1113926508569668020ULL,
       .ll = 5643244807667921623ULL},
   {.h = 56086847392660778LL,.lh = 440343167786255728ULL,
       .ll = 17726412119615946138ULL},
   {.h = 313968424617421027LL,.lh = 1388509411243765078ULL,
       .ll = 6480652115689029191ULL},
   {.h = 859153589799647659LL,.lh = 4058183983073243992ULL,
       .ll = 13755433644881233825ULL},
   {.h = 1433175892871988186LL,.lh = 481220814130565949ULL,
       .ll = 10568594051040564370ULL},
   {.h = 1274706280519865680LL,.lh = 2043227249338976831ULL,
       .ll = 2220543334117998846ULL},
};

/* For 0 <= i < 32, let (h, l) denote t2_corr[i]. Then 
   2^(i/2^10)*2^(h/2^-167)*2^(l/2^(-167-126))*2^eps = t2[i]
	 for some eps satisfying |eps| <= 2^-294.051.
	 Furthermore :
	   - h may be signed, l is not
	   - |h| < 2^61
	   - |l| < 2^126
  Table generated by corr_tk(k=2) from powl.sage.
*/
static const corr_t t2_corr[32] = {
   {.h = 0LL,.lh = 0ULL,.ll = 0ULL},
   {.h = -188307883512772844LL,.lh = 2410844611908356161ULL,
       .ll = 3259474191313504333ULL},
   {.h = 30899402473242025LL,.lh = 99506931431156031ULL,
       .ll = 9115491649412450447ULL},
   {.h = -183084639610094399LL,.lh = 316406921196805977ULL,
       .ll = 15807824707186179010ULL},
   {.h = 177126679395176436LL,.lh = 2493466133869669288ULL,
       .ll = 14014745001407256872ULL},
   {.h = 93711878749387220LL,.lh = 814518508474159762ULL,
       .ll = 17118407983521651530ULL},
   {.h = -1516806312206829980LL,.lh = 1055629578944731337ULL,
       .ll = 3972137515475016116ULL},
   {.h = -24941479673346993LL,.lh = 1662386239127867813ULL,
       .ll = 8836118942562781912ULL},
   {.h = -722608765708183549LL,.lh = 3992200137705468115ULL,
       .ll = 3070148369932205617ULL},
   {.h = 280612129753096217LL,.lh = 915955601849647438ULL,
       .ll = 7336019846715816097ULL},
   {.h = 258264642599563278LL,.lh = 3739827987035027307ULL,
       .ll = 3070153845635869456ULL},
   {.h = 575970606347324151LL,.lh = 3539738491708450130ULL,
       .ll = 3985292187679621297ULL},
   {.h = -659504653164687154LL,.lh = 1634604970579418053ULL,
       .ll = 14865027500063008369ULL},
   {.h = 366989966692612624LL,.lh = 2276009490437258263ULL,
       .ll = 12698362779344005483ULL},
   {.h = -316381934404329247LL,.lh = 1990354443775676678ULL,
       .ll = 3990420129654373517ULL},
   {.h = -69850577703358217LL,.lh = 606211083069833436ULL,
       .ll = 10836831226689198039ULL},
   {.h = 321786155128740907LL,.lh = 619734742249425359ULL,
       .ll = 2614880292394325790ULL},
   {.h = 695201931622403780LL,.lh = 2367943190397363748ULL,
       .ll = 16157159210176547445ULL},
   {.h = -1059086935495191657LL,.lh = 4391608553143888379ULL,
       .ll = 10428413797829054458ULL},
   {.h = -918375444553218847LL,.lh = 3692879288808004408ULL,
       .ll = 7442162413167536634ULL},
   {.h = -110202101002749059LL,.lh = 4176510134762466156ULL,
       .ll = 13200978654128253757ULL},
   {.h = -676287131838980318LL,.lh = 86315641924652997ULL,
       .ll = 6305117425079219000ULL},
   {.h = 1596739555728066819LL,.lh = 3256238251107249571ULL,
       .ll = 14488885967158892366ULL},
   {.h = -370995194150133280LL,.lh = 13028588970736891ULL,
       .ll = 11997346769447419934ULL},
   {.h = 80144785045674986LL,.lh = 2994342203253780641ULL,
       .ll = 7669120248247274852ULL},
   {.h = -126712138571263884LL,.lh = 2875272507626330788ULL,
       .ll = 2300033439168195317ULL},
   {.h = -14589956054825194LL,.lh = 1936388569361743967ULL,
       .ll = 1720456326551757696ULL},
   {.h = -142616120879745389LL,.lh = 1375004853685207001ULL,
       .ll = 5270073902699376551ULL},
   {.h = 806088904884413571LL,.lh = 2109369290898968069ULL,
       .ll = 13975569175908520449ULL},
   {.h = -1590384436753558841LL,.lh = 301871397133273971ULL,
       .ll = 2237600872356608982ULL},
   {.h = -509185878654638947LL,.lh = 2394733518962377818ULL,
       .ll = 1221069478597070359ULL},
   {.h = 448804372824836685LL,.lh = 2881204071100539228ULL,
       .ll = 1878524264513842465ULL},
};

/* For 0 <= i < 32, let (h, l) denote t2_corr[i]. Then 
   2^(i/2^10)*2^(h/2^-167)*2^(l/2^(-167-126))*2^eps = t2[i]
	 for some eps satisfying |eps| <= 2^-294.057.
	 Furthermore :
	   - h may be signed, l is not
	   - |h| < 2^61
	   - |l| < 2^126
  Table generated by corr_tk(k=3) from powl.sage.
*/
static const corr_t t3_corr[32] = {
   {.h = 0LL,.lh = 0ULL,.ll = 0ULL},
   {.h = -208226367701282158LL,.lh = 1881570934240644082ULL,
       .ll = 15338819650725614653ULL},
   {.h = 1119274665622562301LL,.lh = 2517131680502636761ULL,
       .ll = 9378771030972421185ULL},
   {.h = -629168700988933009LL,.lh = 739493678094436468ULL,
       .ll = 7285546516964456887ULL},
   {.h = -499197934480165415LL,.lh = 2698125982893885588ULL,
       .ll = 12015933767608214597ULL},
   {.h = -357393333899758965LL,.lh = 2801229783848713977ULL,
       .ll = 2674411754993612838ULL},
   {.h = 475748881828669037LL,.lh = 2409886748982518349ULL,
       .ll = 2106396925452827155ULL},
   {.h = -166913298225837269LL,.lh = 2340580690462637113ULL,
       .ll = 13729683591743264762ULL},
   {.h = -259165434006226852LL,.lh = 1601131655016755876ULL,
       .ll = 3107479007111675603ULL},
   {.h = -1047620489869692439LL,.lh = 3872804356043530363ULL,
       .ll = 10942914093977802813ULL},
   {.h = 502979394423616205LL,.lh = 851717704527474417ULL,
       .ll = 6995383462306494888ULL},
   {.h = 10670118888958124LL,.lh = 2613337229448379932ULL,
       .ll = 16921086789830932861ULL},
   {.h = -35104003081013887LL,.lh = 2438831117652664538ULL,
       .ll = 18434283172698894815ULL},
   {.h = -155187790775441390LL,.lh = 3792271529799350494ULL,
       .ll = 12066909573461054687ULL},
   {.h = 446556360731515709LL,.lh = 2629004368722206680ULL,
       .ll = 5407469421139352287ULL},
   {.h = -102570831938393666LL,.lh = 144654838951527966ULL,
       .ll = 8494382579545102407ULL},
   {.h = -789823721317163766LL,.lh = 2941246313035683936ULL,
       .ll = 17617563917519369003ULL},
   {.h = 331110760208688850LL,.lh = 2014295525521940319ULL,
       .ll = 240982654137616228ULL},
   {.h = 22141420441671789LL,.lh = 3029582134116773332ULL,
       .ll = 11451783793520962921ULL},
   {.h = -36516181296444371LL,.lh = 1235474536028442665ULL,
       .ll = 10180433785616392820ULL},
   {.h = 160299981716298225LL,.lh = 702717725859271960ULL,
       .ll = 18364202384433195573ULL},
   {.h = -93145740376935802LL,.lh = 2231567242581460491ULL,
       .ll = 5607261700634016052ULL},
   {.h = -179259222679467842LL,.lh = 2856992477232342896ULL,
       .ll = 611472291143024564ULL},
   {.h = 110503065377981329LL,.lh = 3201046376444073516ULL,
       .ll = 961354040646285774ULL},
   {.h = -818994019092100952LL,.lh = 1330825122818542156ULL,
       .ll = 15419063310223941516ULL},
   {.h = -100749619560038133LL,.lh = 3302455342723020156ULL,
       .ll = 17662084632639004973ULL},
   {.h = -189552648221788760LL,.lh = 2584278066041020632ULL,
       .ll = 9391744468253842460ULL},
   {.h = -213804761512417499LL,.lh = 3118190346710438594ULL,
       .ll = 16041918579043621716ULL},
   {.h = 94550045031401536LL,.lh = 4641018140424848ULL,
       .ll = 1501664960935400521ULL},
   {.h = -761190116124262793LL,.lh = 505424527786331920ULL,
       .ll = 14732173486610909752ULL},
   {.h = 430896508243880519LL,.lh = 3478349114999142212ULL,
       .ll = 16444891105338311032ULL},
   {.h = 132833613503630502LL,.lh = 1258898424917789488ULL,
       .ll = 7728941749525249307ULL},
};

/**
 * @funcname polyeval
 *
 * @description
 * Computes log2(1 + x), for x = xh + xl, as the double-double rh + rl
 * (CORE-MATH): log2(1 + x)/x/(1/ln 2) is approximated by a polynomial p of
 * degree 7 (an error of 2^-105.879, from powl.sollya), c0 + c1*x = 1 - x/2 and
 * c2 + c3*x in double-double, c4 to c7 in double, x^2 in double-double and x^4
 * in double, and the result is (1/ln 2)*x, as the double-double ln2invh +
 * ln2invl times x, times p(x). For |x|, |xh| <= 2^-11.999 and |xl| <=
 * 2^-52 |xh|, the error is at most 2^-98.285 of the result and |rl| <=
 * 2^-48.946 |rh| (CORE-MATH's analysis, in the comments of the code).
 *
 * @params
 * @table
 * @row{rh, double *, [out] Where the upper part of the result goes.}
 * @row{rl, double *, [out] Where the lower part goes.}
 * @row{xh, double, [in] The upper part of the argument.}
 * @row{xl, double, [in] The lower part of the argument.}
 * @endtable
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{ln2invh, static const double, The upper part of 1/ln 2}
 * @row{ln2invl, static const double, The rest of 1/ln 2}
 * @row{scaleh, double, The upper part of x/ln 2}
 * @row{scalel, double, The lower part of x/ln 2}
 * @row{ord01h, double, The upper part of 1 - x/2, then of the terms of degree
 *   0, 1 and 4 to 7}
 * @row{ord01l, double, Its lower part}
 * @row{ord23h, double, The upper part of c2 + c3*x, then of x^2*(c2 + c3*x),
 *   then of p(x)}
 * @row{ord23l, double, Its lower part}
 * @row{xsqh, double, The upper part of x^2}
 * @row{xsql, double, The lower part of x^2}
 * @row{x4, double, x^4}
 * @row{acc, double, c4 + c5*x, then c4 + ... + c7*x^3}
 * @row{bcc, double, c6 + c7*x}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBM_POWL_X86_64_POLYEVAL_01}: If the sum @p x of @p xh and
 *   @p xl and @p xh are not greater than 2 raised to the power -11.999 in
 *   magnitude and @p xl is not greater than 2 raised to the power -52 of @p xh,
 *   @p polyeval() shall store at @p rh and @p rl two doubles whose sum is the
 *   base 2 logarithm of 1 + @p x within 2 raised to the power -98.285 of its
 *   magnitude, @p rl not greater than 2 raised to the power -48.946 of @p rh.
 *   @traced_from{SRQ_LIBM_POW_004}
 *   @traces_to{LLRQ_LIBM_POWL_X86_64_POLYEVAL_01}
 *
 * @llr
 * - @llrid{LLRQ_LIBM_POWL_X86_64_POLYEVAL_01}: @p polyeval() shall, in this
 *   order, call @p d_mul() with the arguments @p{&scaleh}, @p{&scalel},
 *   @p ln2invh, @p ln2invl, @p xh and @p xl; set @p ord01h to @p{-xh / 2}; set
 *   @p ord01l to @p{-xl / 2}; call @p high_sum() with the arguments
 *   @p{&ord01h}, @p{&ord01l}, @p{1.0}, @p ord01h and @p ord01l; set @p ord23h
 *   to @p{-xh / 4}; set @p ord23l to @p{__builtin_fma(-xl, 1. / 4,
 *   0x1.55555a5b705aap-56)}; call @p high_sum() with the arguments @p{&ord23h},
 *   @p{&ord23l}, @p{0x1.5555555555555p-2}, @p ord23h and @p ord23l; call
 *   @p d_mul() with the arguments @p{&xsqh}, @p{&xsql}, @p xh, @p xl, @p xh and
 *   @p xl; call @p d_mul() with the arguments @p{&ord23h}, @p{&ord23l},
 *   @p ord23h, @p ord23l, @p xsqh and @p xsql; set @p x4 to @p{xsqh * xsqh};
 *   set @p acc to @p{__builtin_fma(xh, -0x1.555555555554dp-3,
 *   0x1.999999999998ap-3)}; set @p bcc to @p{__builtin_fma(xh,
 *   -0x1.0000014f8ec21p-3, 0x1.24924ad7557bep-3)}; set @p acc to
 *   @p{__builtin_fma(xsqh, bcc, acc)}; set @p ord01l to @p{__builtin_fma(x4,
 *   acc, ord01l)}; call @p high_sum() with the arguments @p{&ord23h},
 *   @p{&ord23l}, @p ord01h, @p ord23h and @p ord23l; set @p ord23l to
 *   @p{ord23l + ord01l}; call @p d_mul() with the arguments @p rh, @p rl,
 *   @p scaleh, @p scalel, @p ord23h and @p ord23l.
 *   @traced_from{HLRQ_LIBM_POWL_X86_64_POLYEVAL_01}
 *
 * @design
 * 1. Call @p d_mul() with the arguments @p{&scaleh}, @p{&scalel}, @p ln2invh,
 *    @p ln2invl, @p xh and @p xl. @llrref{LLRQ_LIBM_POWL_X86_64_POLYEVAL_01}
 * 2. Set @p ord01h to @p{-xh / 2}. @llrref{LLRQ_LIBM_POWL_X86_64_POLYEVAL_01}
 * 3. Set @p ord01l to @p{-xl / 2}. @llrref{LLRQ_LIBM_POWL_X86_64_POLYEVAL_01}
 * 4. Call @p high_sum() with the arguments @p{&ord01h}, @p{&ord01l}, @p{1.0},
 *    @p ord01h and @p ord01l. @llrref{LLRQ_LIBM_POWL_X86_64_POLYEVAL_01}
 * 5. Set @p ord23h to @p{-xh / 4}. @llrref{LLRQ_LIBM_POWL_X86_64_POLYEVAL_01}
 * 6. Set @p ord23l to @p{__builtin_fma(-xl, 1. / 4, 0x1.55555a5b705aap-56)}.
 *    @llrref{LLRQ_LIBM_POWL_X86_64_POLYEVAL_01}
 * 7. Call @p high_sum() with the arguments @p{&ord23h}, @p{&ord23l},
 *    @p{0x1.5555555555555p-2}, @p ord23h and @p ord23l.
 *    @llrref{LLRQ_LIBM_POWL_X86_64_POLYEVAL_01}
 * 8. Call @p d_mul() with the arguments @p{&xsqh}, @p{&xsql}, @p xh, @p xl,
 *    @p xh and @p xl. @llrref{LLRQ_LIBM_POWL_X86_64_POLYEVAL_01}
 * 9. Call @p d_mul() with the arguments @p{&ord23h}, @p{&ord23l}, @p ord23h,
 *    @p ord23l, @p xsqh and @p xsql. @llrref{LLRQ_LIBM_POWL_X86_64_POLYEVAL_01}
 * 10. Set @p x4 to @p{xsqh * xsqh}. @llrref{LLRQ_LIBM_POWL_X86_64_POLYEVAL_01}
 * 11. Set @p acc to @p{__builtin_fma(xh, -0x1.555555555554dp-3,
 *     0x1.999999999998ap-3)}. @llrref{LLRQ_LIBM_POWL_X86_64_POLYEVAL_01}
 * 12. Set @p bcc to @p{__builtin_fma(xh, -0x1.0000014f8ec21p-3,
 *     0x1.24924ad7557bep-3)}. @llrref{LLRQ_LIBM_POWL_X86_64_POLYEVAL_01}
 * 13. Set @p acc to @p{__builtin_fma(xsqh, bcc, acc)}.
 *     @llrref{LLRQ_LIBM_POWL_X86_64_POLYEVAL_01}
 * 14. Set @p ord01l to @p{__builtin_fma(x4, acc, ord01l)}.
 *     @llrref{LLRQ_LIBM_POWL_X86_64_POLYEVAL_01}
 * 15. Call @p high_sum() with the arguments @p{&ord23h}, @p{&ord23l},
 *     @p ord01h, @p ord23h and @p ord23l.
 *     @llrref{LLRQ_LIBM_POWL_X86_64_POLYEVAL_01}
 * 16. Set @p ord23l to @p{ord23l + ord01l}.
 *     @llrref{LLRQ_LIBM_POWL_X86_64_POLYEVAL_01}
 * 17. Call @p d_mul() with the arguments @p rh, @p rl, @p scaleh, @p scalel,
 *     @p ord23h and @p ord23l. @llrref{LLRQ_LIBM_POWL_X86_64_POLYEVAL_01}
 *
 * @calls
 * - d_mul()
 * - high_sum()
 */
static inline
void polyeval(double* rh, double* rl, double xh, double xl) {
	/* We approximate log2(1 + x)/x/(ln2invh + ln2invl) by
	   a polynomial c0 + c1*x + ... + c7*x^7 (see powl.sollya).
	   This polynomial, say p(x), has intrinsic relative error 2^-105.879:
	   log2(1 + x)/x/(ln2invh + ln2invl) = p(x) * (1 + eps1), thus
	   log2(1 + x) = (ln2invh + ln2invl) * x * p(x) * (1 + eps1)
	   with |eps1| < 2^-105.879.
	*/
	static const double ln2invh = 0x1.71547652b82fep+0,
	                    ln2invl = 0x1.777d0ffda0d24p-56;
	// ln2invh + ln2invl = 1/log(2) * (1 + e) with |e| < 2^-110.066
	double scaleh, scalel;
	d_mul(&scaleh, &scalel, ln2invh, ln2invl, xh, xl);
	/* Expanding the d_mul call we get that:
             with ah=ln2invh, al=ln2invl, bh=xh, bl=xl:
	   - |p| <= 2^-52|ah*bh|
	   - |al*bh+p| <= 2^-55.976|ah*bh| + 2^-52|ah*bh| so that
	     |q| <= 2^-51.911|ah*bh| and q's rounding error is
	     at most 2^-103.911|ah*bh|.
	   - |ah*bl+q| <= 2^-52|ah*bh| + 2^-51.911|ah*bh| so that
	     |scalel| <= 2^-50.954|ah*bh| and scalel's rounding error is
	     at most 2^-102.954|ah*bh|.
	   - the error neglecting |al*bl| is at most 2^-52*2^-55.976|ah*bh|
	   The total relative error in terms of |ah*bh| is thus at most
	     (1 + 2^-103.911) * (1 + 2^-102.954) * (1 + 2^-107.979) - 1
             <= 2^-102.325.
	   Expressing the error relative to ln2inv*x, we get a relative error
           at most 2^-102.324:
           scaleh + scalel = (ln2invh + ln2invl) * x * (1 + eps2)
           with |eps2| < 2^-102.324.
	*/

	// compute c0 + c1*x = 1 - x/2
	double ord01h, ord01l;
	ord01h = -xh / 2; ord01l = -xl / 2; // Exact since c1=-1/2
	high_sum(&ord01h, &ord01l, 1.0, ord01h, ord01l);
	/* Expanding the high_sum call we get that :
	   - the fast_two_sum incurs an error <= 2^-105(1 + 2^-11.999)
	                                      <= 2^-104.999
	     and its' low value is at most ulp(1 + 2^-11.999) = 2^-52.
	   - the final sum has value <= 2^-11.999*2^-52+2^-52 <= 2^-51.999;
             this implies a rounding error <= ulp(2^-51.999) = 2^-104.
	   Therefore, at output we have |ord01h| <= 1 + 2^-11.998,
	   |ord01l| <= 2^-51.999 and the total error on c0 + c1*x is
	   at most 2^-104.999 + 2^-104 < 2^-103.414:
	   ord01h + ord01l = c0 + c1*x + eps01 with |eps01| < 2^-103.414.
	*/

	// compute c2 + c3*x = 0x1.555555555555555555696dc16a8p-2 - x/4
	double ord23h, ord23l;
	ord23h = -xh / 4; /*c3 = -1/4*/
	ord23l = __builtin_fma(-xl, 1. / 4, 0x1.55555a5b705aap-56); /*c2l*/
	/*c2h*/
	high_sum(&ord23h, &ord23l, 0x1.5555555555555p-2, ord23h, ord23l);
	/* We compute that
	    |-xl/4 + c2l| <= 2^-11.999*2^-52/4 + 2^-55.584 <= 2^-55.582.
	   Therefore after the fma |ord23l| <= 2^-55.581 and the associated
	   rounding error is at most ulp(2^-55.581) = 2^-108.

	   Expanding the high_sum call we get that :
	   - the fast_two_sum incurs an error of 2^-105(2^-1.584 + 2^-13.999)
	     <= 2^-106.583 and its low value is at most
	     ulp(2^-1.584 + 2^-13.999) = 2^-54.
	   - the final sum has value at most 2^-55.581 + 2^-54 <= 2^-53.583;
	     this implies a rounding error of at most ulp(2^-53.583) = 2^-106.
	   At output we thus have |ord23h| <= 2^-1.583, |ord23l| <= 2^-53.582
	   and the total error on c2 + c3*x is at most
	      2^-108 + 2^-106.583 + 2^-106 <= 2^-105.060:
	   ord23h + ord23l = c2 + c3*x + eps23 with |eps23| < 2^-105.060.
	*/

	// approximate x^2
	double xsqh, xsql;
	d_mul(&xsqh, &xsql, xh, xl, xh, xl);
	/* Expanding the d_mul call we get that :
	   - |p| <= ulp(xh^2) <= 2^-76
	   - |xl*xh+p| <= 2^-52|xh^2| + 2^-76 <= 2^-74.998
	     so that q's rounding error is at most ulp(2^-74.998) = 2^-127
	   - |xh*xl+q| <= 2^-52|xh^2| + 2^-74.998 <= 2^-74.413
	     so that the rounding error on xsql is at most ulp(2^-74.413) =
	     2^-127
	   - the error made by neglecting xl^2 is at most 2^-104|xh^2| <=
	   2^-127.998
	   The total error is thus at most:
	     2^-127 + 2^-127 + 2^-127.998 <= 2^-125.677:
	   |xsqh + xsql - x^2| <= 2^-125.677.
	   Also, at output we have |xsqh| <= 2^-23.997 and |xsql| <= 2^-74.413.
	*/

	// multiply c2+c3*x by x^2
	d_mul(&ord23h, &ord23l, ord23h, ord23l, xsqh, xsql);
	/* Recall we have |ord23h_old| <= 2^-1.583, |ord23l| <= 2^-53.582,
	   |xsqh| <= 2^-23.997, |xsql| <= 2^-74.413.
	   Expanding the d_mul call we get that:
	   - |ord23h| <= |ord23h_old * xsqh| <= 2^-1.583 * 2^-23.997 <=
	   2^-25.579
	   - |p| <= 2^-52 * (2^-1.583*2^-23.997) <= 2^-77.580.
	   - |al*bh + p| <= 2^-53.582*2^-23.997 + 2^-77.580 <= 2^-76.579,
	      so that |q| <= 2^-76.578 and the associated rounding error is
	      at most ulp(2^-76.578) = 2^-129.
	   - |ah*bl + q| <= 2^-1.583*2^-74.413 + 2^-76.578 <= 2^-75.257.
	      Therefore at output |ord23l| <= 2^-75.256) and the associated
	      rounding error is at most ulp(2^-75.256) = 2^-128.
	   - the error made by neglecting ord23l*xsql is at most
	      2^-53.582*2^-74.413 <= 2^-127.995.
	   Propagating the errors on x^2 and c2 + c3*x gives an intrinsic error
	   of
	   at most :
	     (c2 + 2^-11.999*|c3|) * 2^-125.677 + eps23 * 2^(-11.999*2)
	     + eps23 * 2^-125.677 <= 2^-126.896
	   The total absolute error computing x^2(c2 + c3*x) is thus bounded by
	     2^-129+2^-128+2^-127.995+2^-126.896 <= 2^-125.781:
	   |ord23h + ord23l - (c2*x^2 + c3*x^3)| < 2^-125.781
	*/

	double x4 = xsqh * xsqh;
	/* Neglecting 2*xsqh*xsql + xsql^2 creates an error of at most
	   2*2^-23.997*2^-74.413 + 2^(-74.413*2) <= 2^-97.409.
	   Also, |xsqh*xsqh| <= 2^(-23.997*2) <= 2^-47.994. Therefore,
	   the rounding error of the product is <= ulp(2^-47.994) = 2^-100.

	   We obtain that |x4| <= 2^-47.993
	   and that |x4 - x^4| <= 2^-97.409 + 2^-100 + |(xsqh+xsql)^2 - x^4|
	                       <= 2^-97.187 + |(xsqh+xsql) + x^2||(xsqh+xsql) -
	                       x^2|
	                       <= 2^-97.187 + (2*(2^-11.999)^2 +
	                       2^-125.677)*2^-125.41
	                       <= 2^-97.186
	*/

	double acc = __builtin_fma(xh, -0x1.555555555554dp-3/*c5*/,
	                                0x1.999999999998ap-3/*c4*/);
	double bcc = __builtin_fma(xh, -0x1.0000014f8ec21p-3/*c7*/,
	                                0x1.24924ad7557bep-3/*c6*/);
	/* We compute that |xh*c5 + c4| <= 2^-2.3216. This implies that
	   |acc| <= 2^-2.321 and that its rounding error is at most
	   ulp(2^-2.321) = 2^-55.
	   Neglecting xl*c5 incurs an error of at most 2^-64*2^-2.584 <=
	   2^-66.584.
	   The total error computing c4 + c5x is thus at most
	     2^-55+2^-66.584 <= 2^-54.999:
           |acc - (c4+c5*x)| < 2^-54.999.

	   In the same way, we compute that |xh*c7 + c6| <= 2^-2.807, which
	   implies |bcc| <= 2^-2.806 and its rounding error is at most
	   ulp(2^-2.806) = 2^-55.
	   Neglecting xl*c7 incurs an error of at most 2^-64*2^-2.999 <=
	   2^-66.999.
	   The total error computing c6 + c7x is thus at most
	     2^-55+2^-66.999 <= 2^-54.999:
	   |bcc - (c6+c7*x)| < 2^-54.999.
	*/

	// approximate c4+c5*x+c6*x^2+c7*x^3
	acc = __builtin_fma(xsqh, bcc, acc);
	/* We compute that |xsqh*bcc + acc| <= 2^-23.997*2^-2.806+2^-2.321
	   <= 2^-2.320.
	   This ensures that at output, |acc| <= 2^-2.319. Also, the rounding
	   error is at most ulp(2^-2.319) = 2^-55.
	   Since |xsqh+xsql - x^2| <= 2^-125.677, we have
	   |xsqh - x^2| <= 2^-125.677+2^-74.413 <= 2^-74.412.
	   We thus get:
	   |acc - (c4+c5*x+c6*x^2+c7*x^3)|
	   <= |acc - (xsqh*bcc+acc_old)| + |xsqh*bcc - (c6*x^2+c7*x^3)|
	      + |acc_old - (c4+c5*x)|
	   <= 2^-55 + |xsqh-x^2|*|bcc| + x^2*|bcc - (c6+c7*x)| + 2^-54.999
	   <= 2^-55 + 2^-74.412*2^-2.806 + 2^-23.998*2^-54.999 + 2^-54.999
	   <= 2^-53.999.
	*/

	ord01l = __builtin_fma(x4, acc, ord01l);
	/* We have |x4 - x| <= 2^-97.186
                   |acc - (c4+c5*x+c6*x^2+c7*x^3)| <= 2^-53.999 and
             ord01h + ord01l = c0 + c1*x + eps01 with |eps01| < 2^-103.414.
	   We compute that |x4*acc+ord01l|<=2^-47.993*2^-2.319+2^-51.999
           <= 2^-49.921.
	   This implies that at output |ord01l| <= 2^-49.920 and that the
	   rounding error is at most ulp(2^-49.921) = 2^-102.
	   We deduce with ord01l_old denoting the previous value of ord01l:
	   |ord01h + ord01l - (c0 + c1*x + x^4*(c4+c5*x+c6*x^2+c7*x^3))|
	   <= 2^-103.414 [approximation error on ord01h + ord01l_old]
	    + 2^-102     [rounding error on ord01l]
	    + |x4*acc - x^4*(c4+c5*x+c6*x^2+c7*x^3)|
	   <= 2^-103.414 + 2^-102 + |x4-x^4|*|acc|
	    + x^4*|acc-(c4+c5*x+c6*x^2+c7*x^3)|
	   <= 2^-103.414 + 2^-102 + 2^-97.186*2^-2.319 + 2^-47.996*2^-53.999
	   <= 2^-98.997.
	*/

	high_sum(&ord23h, &ord23l, ord01h, ord23h, ord23l);
	ord23l += ord01l;
	/* At input, ord01h + ord01l approximates
	   c0 + c1*x + x^4*(c4+c5*x+c6*x^2+c7*x^3) with error <= 2^-98.997,
	   with |ord01h| <= 1 + 2^-11.998, |ord01l| <= 2^-49.920,
	   and ord23h + ord23l approximates c2*x^2 + c3*x^3 with error
	   <= 2^-125.781 (the error eps01 on ord01h + ord01l_old was already
	   taken into account above), with |ord23h| <= 2^-25.579, |ord23l| <=
	   2^-75.255,
	   This yields a total intrinsic error of
	   2^-98.997 + 2^-125.781 <= 2^-98.996.

	   Expanding high_sum, we see that the fast_two_sum incurs an error at
	   most
	   2^-105(1 + 2^-12.998 + 2^-25.579) <= 2^-104.999. We also see that
	   |ord23h| <= 1.001 at output, and the fast_two_sum's low value
	   is at most ulp(1.001) = 2^-52. The final sum has absolute value at
	   most
	   2^-75.255 + 2^-52 <= 2^-51.999. This ensures that |ord23l| <=
	   2^-51.998
	   after the high_sum and that the associated rounding error is at most
	   ulp(2^-51.998) = 2^-104.

	   Given that |ord01l| <= 2^-49.920 we get that the sum |ord23l +
	   ord01l| is
	   at most 2^-51.998 + 2^-49.920 <= 2^-49.613.
	   This ensures that at output |ord23l| <= 2^-49.613
	   and that the sum's rounding error is at most ulp(2^-49.613) = 2^-102.

	   The total accumulated error is therefore at most
	   2^-98.996 + 2^-104.999 + 2^-104 + 2^-102 <= 2^-98.767:

	   |ord23h + ord23l - p(x)| <= 2^-98.767
	   where p(x) = c0 + c1*x + c2*x^2 + c3*x^3 + c4*x^4 + c5*x^5 + c6*x^6 +
	   c7*x^7.

	   The value ord23h + ord23l approximates log2(1 + x)/(ln2inv*x), which
	   is positive and decreasing by concavity. We can check that it's value
	   at x = 2^-11.999 is at least .9998. Therefore, the absolute error
	   above
	   translates to a relative error <= 2^-98.767/.9998 <= 2^-98.766.
	   Taking into
	   account to the polynomial's intrinsic relative error of 2^-105.879,
	   we ensure
	   that we have computed log2(1+xr)/(ln2inv*xr) with relative error at
	   most
	   (1 + 2^-105.879) * (1 + 2^-98.766) - 1 <= 2^-98.755. */

	d_mul(rh, rl, scaleh, scalel, ord23h, ord23l);
	/* Recall scaleh + scalel approximates ln2inv*x with relative error
	   at most 2^-102.324, with |scalel| <= 2^-50.954|scaleh|,
	   and ord23h + ord23l approximates log2(1 + x)/(ln2inv*x)
	   with relative error <= 2^-98.755, with |ord23h| < 1.001, |ord23l| <=
	   2^-49.613.
	   Propagating each term's relative errors we get a total intrinsic
	   relative
	   error of (1 + 2^-102.324)*(1 + 2^-98.755) - 1 <= 2^-98.638.
	   Expanding the d_mul call we get :
	     - |p| <= 2^-52*|scaleh|*1.001
	     - |scalel*ord23h + p| <= (2^-50.954+2^-52)*1.001*|scaleh|. This
	     ensures
	       that |q| <= 2^-50.382|scaleh| and that the rounding error is
	       bounded by
	       2^-102.382|scaleh|.
	     - |scaleh*ord23l + q| <= (2^-49.613 + 2^-50.382)|scaleh|. This
	     ensures
	       that |rl| <= 2^-48.946|scaleh| and that the final rounding error
	       is
	       at most 2^-100.946|scaleh|.
	  The total rounding error is thus at most
	    (2^-102.382+2^-100.946)|scaleh| <= 2^-100.492|scaleh|:
	    rh + rl = (scaleh + scalel) * (ord23h + ord23l) + eps1 * |scaleh|
	    with |eps1| <= 2^-100.492.

	  Since |scalel| <= 2^-50.954|scaleh|, we deduce with scale := scaleh +
	  scalel:
	    rh + rl = scale * (ord23h + ord23l) + eps2 * |scale|
	    with |eps2| <= |eps1|/(1-2^-50.954) <= 2^-100.491.

	  Since |ord23h + ord23l| >= 0.999, we deduce with ord23 := ord23h +
	  ord23l:

	    rh + rl = scale * ord23 + eps3 * |scale*ord23|
	    with |eps3| <= |eps2|/0.999 <= 2^-100.489.

	  Now scale = (ln2invh + ln2invl) * x * (1 + eps) with |eps| <
	  2^-102.324,
	  and ord23 = log2(1 + x)/(ln2inv*x) * (1 + eps) with |eps| < 2^-98.755,
	  thus:
	  scale * ord23 = log2(1+x) * (1 + eps4) with
	  |eps4| <= (1 + 2^-102.324) * (1 + 2^-98.755) - 1 <= 2^-98.638.

	  It follows:
	    rh + rl = log2(1+x) * (1 + eps4) + eps3 * log2(1+x) * (1 + eps4)
	            = log2(1+x) * (1 + eps5)
	    with |eps5| <= |eps4| + |eps3| * (1 + |eps4|)
	                <= 2^-98.285.
	  We also have the postcondition |rl| <= 2^-48.946|rh|.
	*/
}

/**
 * @funcname compute_log2pow
 *
 * @description
 * Computes y*log2|x|, for the fast path of powl(), as the double-double rh + rl
 * (CORE-MATH): x = 2^e * m with m in [1, 2), split into two doubles; m is
 * reduced twice by the 9-bit approximations r1 and r2 of its inverse from the
 * tables coarse (by its upper 7 bits) and fine (by the next ones), so that
 * log2|x| = e - log2 r1 - log2 r2 + log2(1 + (m*r1*r2 - 1)), the logarithms of
 * the tables being double-doubles and log2(1 + x) that of polyeval(); y is
 * split into two doubles (its upper 53 bits and its lower 11) and multiplied.
 * For 2^-80 <= |y| < 2^78 and a normal x, |rh + rl - y*log2|x|| <
 * 2^-97.286 |rh| with |rl| <= 2^-48.262 |rh| (CORE-MATH).
 *
 * @params
 * @table
 * @row{rh, double *, [out] Where the upper part of the result goes.}
 * @row{rl, double *, [out] Where the lower part goes.}
 * @row{x, long double, [in] The base, a normal number.}
 * @row{y, long double, [in] The exponent.}
 * @endtable
 *
 * @globals
 * @table
 * @row{coarse, const lut_t[128], The first reduction of the logarithm, by the
 *   upper 7 bits of the significand}
 * @row{fine, const lut_t[128], The second reduction of the logarithm}
 * @endtable
 *
 * @locals
 * @table
 * @row{cvt_x, b80u80_t, @p x and its fields, then the significand of @p x with
 *   the exponent 0}
 * @row{extra_int, int, The exponent of @p x, then minus the integer part of
 *   log2(r1)}
 * @row{xh, double, The upper part of the significand of @p x, reduced}
 * @row{xl, double, Its lower part}
 * @row{l, lut_t, The entry of @p coarse}
 * @row{r1, double, The first approximation of 1/m}
 * @row{mlogr1h, double, The upper part of -log2(r1)}
 * @row{mlogr1l, double, Its lower part}
 * @row{cvt_xh, b64u64_t, @p xh and its bits}
 * @row{l2, lut_t, The entry of @p fine}
 * @row{r2, double, The second approximation}
 * @row{mlogr2h, double, The upper part of -log2(r2)}
 * @row{mlogr2l, double, Its lower part}
 * @row{mlogrh, double, The upper part of extra_int - log2(r1)}
 * @row{mlogrl, double, Its lower part}
 * @row{mlogr12h, double, The upper part of e - log2(r1) - log2(r2)}
 * @row{mlogr12l, double, Its lower part}
 * @row{cvt_y, b80u80_t, @p y and its fields}
 * @row{cvt_w, b64u64_t, A double built from the bits of @p y}
 * @row{cvt_aux, b64u64_t, The implicit bit of the lower part, taken away}
 * @row{yh, double, The upper 53 bits of @p y}
 * @row{yl, double, The lower 11 bits of @p y}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBM_POWL_X86_64_COMPUTE_LOG2POW_01}: If @p y is not less than
 *   2 raised to the power -80 and less than 2 raised to the power 78 in
 *   magnitude and @p x is a normal number, @p compute_log2pow() shall store at
 *   @p rh and @p rl two doubles whose sum is @p y times the base 2 logarithm of
 *   the magnitude of @p x within 2 raised to the power -97.286 of @p rh, @p rl
 *   not greater than 2 raised to the power -48.262 of @p rh.
 *   @traced_from{SRQ_LIBM_POW_004}
 *   @traces_to{LLRQ_LIBM_POWL_X86_64_COMPUTE_LOG2POW_01}
 *
 * @llr
 * - @llrid{LLRQ_LIBM_POWL_X86_64_COMPUTE_LOG2POW_01}: @p compute_log2pow()
 *   shall, in this order, set @p{cvt_x.f} to @p x; set @p extra_int to
 *   @p{(cvt_x.e & 0x7fff) - 16383}; set @p{cvt_x.e} to @p 16383; set @p x to
 *   @p{cvt_x.f}; call @p split() with the arguments @p{&xh}, @p{&xl} and @p x;
 *   set @p l to @p{coarse[cvt_x.m >> 56 & 0x7f]}; set @p r1 to @p{l.r}; set
 *   @p mlogr1h to @p{l.mlogrh}; set @p mlogr1l to @p{l.mlogrl}; set
 *   @p extra_int to @p{extra_int + l.z}; set @p xh to @p{xh * r1}; set @p xl to
 *   @p{xl * r1}; set @p{cvt_xh.f} to @p xh; set @p l2 to
 *   @p{fine[(cvt_xh.u >> 40) & 0x7f]}; set @p r2 to @p{l2.r}; set @p mlogr2h to
 *   @p{l2.mlogrh}; set @p mlogr2l to @p{l2.mlogrl}; call @p high_sum() with the
 *   arguments @p{&mlogrh}, @p{&mlogrl}, @p extra_int, @p mlogr1h and
 *   @p mlogr1l; call @p high_sum() with the arguments @p{&mlogr12h},
 *   @p{&mlogr12l}, @p mlogrh, @p mlogr2h and @p mlogr2l; set @p mlogr12l to
 *   @p{mlogr12l + mlogrl}; call @p fast_two_sum() with the arguments
 *   @p{&mlogr12h}, @p{&mlogr12l}, @p mlogr12h and @p mlogr12l; set @p xh to
 *   @p{__builtin_fma(r2, xh, -1)}; set @p xl to @p{xl * r2}; call @p two_sum()
 *   with the arguments @p{&xh}, @p{&xl}, @p xh and @p xl; call @p polyeval()
 *   with the arguments @p rh, @p rl, @p xh and @p xl; call @p high_sum() with
 *   the arguments @p rh, @p rl, @p mlogr12h, @p{*rh} and @p{*rl}; set @p{*rl}
 *   to @p{*rl + mlogr12l}; set @p{cvt_y.f} to @p y; set @p{cvt_w.u} to
 *   @p{((cvt_y.e & 0x8000ull) << (63 - 15)) | (((cvt_y.e & 0x7fffull) +
 *   (1023ull - 16383ull)) << (64 - 12)) | ((cvt_y.m >> 11) & ~(1ull << 52))};
 *   set @p yh to @p{cvt_w.f}; set @p{cvt_w.u} to @p{((cvt_y.e & 0x8000ull) <<
 *   (63 - 15)) | (((cvt_y.e & 0x7fffull) + (1023ull - 16383ull - 11)) << (64 -
 *   12)) | (cvt_y.m & ((1ull << 11) - 1ull))}; set @p{cvt_aux.u} to
 *   @p{((cvt_y.e & 0x8000ull) << (63 - 15)) | (((cvt_y.e & 0x7fffull) +
 *   (1023ull - 16383ull - 11)) << (64 - 12))}; set @p yl to @p{cvt_w.f -
 *   cvt_aux.f}; call @p d_mul() with the arguments @p rh, @p rl, @p yh, @p yl,
 *   @p{*rh} and @p{*rl}.
 *   @traced_from{HLRQ_LIBM_POWL_X86_64_COMPUTE_LOG2POW_01}
 *
 * @design
 * 1. Set @p{cvt_x.f} to @p x. @llrref{LLRQ_LIBM_POWL_X86_64_COMPUTE_LOG2POW_01}
 * 2. Set @p extra_int to @p{(cvt_x.e & 0x7fff) - 16383}.
 *    @llrref{LLRQ_LIBM_POWL_X86_64_COMPUTE_LOG2POW_01}
 * 3. Set @p{cvt_x.e} to @p 16383.
 *    @llrref{LLRQ_LIBM_POWL_X86_64_COMPUTE_LOG2POW_01}
 * 4. Set @p x to @p{cvt_x.f}. @llrref{LLRQ_LIBM_POWL_X86_64_COMPUTE_LOG2POW_01}
 * 5. Call @p split() with the arguments @p{&xh}, @p{&xl} and @p x.
 *    @llrref{LLRQ_LIBM_POWL_X86_64_COMPUTE_LOG2POW_01}
 * 6. Set @p l to @p{coarse[cvt_x.m >> 56 & 0x7f]}.
 *    @llrref{LLRQ_LIBM_POWL_X86_64_COMPUTE_LOG2POW_01}
 * 7. Set @p r1 to @p{l.r}. @llrref{LLRQ_LIBM_POWL_X86_64_COMPUTE_LOG2POW_01}
 * 8. Set @p mlogr1h to @p{l.mlogrh}.
 *    @llrref{LLRQ_LIBM_POWL_X86_64_COMPUTE_LOG2POW_01}
 * 9. Set @p mlogr1l to @p{l.mlogrl}.
 *    @llrref{LLRQ_LIBM_POWL_X86_64_COMPUTE_LOG2POW_01}
 * 10. Set @p extra_int to @p{extra_int + l.z}.
 *     @llrref{LLRQ_LIBM_POWL_X86_64_COMPUTE_LOG2POW_01}
 * 11. Set @p xh to @p{xh * r1}.
 *     @llrref{LLRQ_LIBM_POWL_X86_64_COMPUTE_LOG2POW_01}
 * 12. Set @p xl to @p{xl * r1}.
 *     @llrref{LLRQ_LIBM_POWL_X86_64_COMPUTE_LOG2POW_01}
 * 13. Set @p{cvt_xh.f} to @p xh.
 *     @llrref{LLRQ_LIBM_POWL_X86_64_COMPUTE_LOG2POW_01}
 * 14. Set @p l2 to @p{fine[(cvt_xh.u >> 40) & 0x7f]}.
 *     @llrref{LLRQ_LIBM_POWL_X86_64_COMPUTE_LOG2POW_01}
 * 15. Set @p r2 to @p{l2.r}. @llrref{LLRQ_LIBM_POWL_X86_64_COMPUTE_LOG2POW_01}
 * 16. Set @p mlogr2h to @p{l2.mlogrh}.
 *     @llrref{LLRQ_LIBM_POWL_X86_64_COMPUTE_LOG2POW_01}
 * 17. Set @p mlogr2l to @p{l2.mlogrl}.
 *     @llrref{LLRQ_LIBM_POWL_X86_64_COMPUTE_LOG2POW_01}
 * 18. Call @p high_sum() with the arguments @p{&mlogrh}, @p{&mlogrl},
 *     @p extra_int, @p mlogr1h and @p mlogr1l.
 *     @llrref{LLRQ_LIBM_POWL_X86_64_COMPUTE_LOG2POW_01}
 * 19. Call @p high_sum() with the arguments @p{&mlogr12h}, @p{&mlogr12l},
 *     @p mlogrh, @p mlogr2h and @p mlogr2l.
 *     @llrref{LLRQ_LIBM_POWL_X86_64_COMPUTE_LOG2POW_01}
 * 20. Set @p mlogr12l to @p{mlogr12l + mlogrl}.
 *     @llrref{LLRQ_LIBM_POWL_X86_64_COMPUTE_LOG2POW_01}
 * 21. Call @p fast_two_sum() with the arguments @p{&mlogr12h}, @p{&mlogr12l},
 *     @p mlogr12h and @p mlogr12l.
 *     @llrref{LLRQ_LIBM_POWL_X86_64_COMPUTE_LOG2POW_01}
 * 22. Set @p xh to @p{__builtin_fma(r2, xh, -1)}.
 *     @llrref{LLRQ_LIBM_POWL_X86_64_COMPUTE_LOG2POW_01}
 * 23. Set @p xl to @p{xl * r2}.
 *     @llrref{LLRQ_LIBM_POWL_X86_64_COMPUTE_LOG2POW_01}
 * 24. Call @p two_sum() with the arguments @p{&xh}, @p{&xl}, @p xh and @p xl.
 *     @llrref{LLRQ_LIBM_POWL_X86_64_COMPUTE_LOG2POW_01}
 * 25. Call @p polyeval() with the arguments @p rh, @p rl, @p xh and @p xl.
 *     @llrref{LLRQ_LIBM_POWL_X86_64_COMPUTE_LOG2POW_01}
 * 26. Call @p high_sum() with the arguments @p rh, @p rl, @p mlogr12h, @p{*rh}
 *     and @p{*rl}. @llrref{LLRQ_LIBM_POWL_X86_64_COMPUTE_LOG2POW_01}
 * 27. Set @p{*rl} to @p{*rl + mlogr12l}.
 *     @llrref{LLRQ_LIBM_POWL_X86_64_COMPUTE_LOG2POW_01}
 * 28. Set @p{cvt_y.f} to @p y.
 *     @llrref{LLRQ_LIBM_POWL_X86_64_COMPUTE_LOG2POW_01}
 * 29. Set @p{cvt_w.u} to @p{((cvt_y.e & 0x8000ull) << (63 - 15)) |
 *     (((cvt_y.e & 0x7fffull) + (1023ull - 16383ull)) << (64 - 12)) |
 *     ((cvt_y.m >> 11) & ~(1ull << 52))}.
 *     @llrref{LLRQ_LIBM_POWL_X86_64_COMPUTE_LOG2POW_01}
 * 30. Set @p yh to @p{cvt_w.f}.
 *     @llrref{LLRQ_LIBM_POWL_X86_64_COMPUTE_LOG2POW_01}
 * 31. Set @p{cvt_w.u} to @p{((cvt_y.e & 0x8000ull) << (63 - 15)) |
 *     (((cvt_y.e & 0x7fffull) + (1023ull - 16383ull - 11)) << (64 - 12)) |
 *     (cvt_y.m & ((1ull << 11) - 1ull))}.
 *     @llrref{LLRQ_LIBM_POWL_X86_64_COMPUTE_LOG2POW_01}
 * 32. Set @p{cvt_aux.u} to @p{((cvt_y.e & 0x8000ull) << (63 - 15)) |
 *     (((cvt_y.e & 0x7fffull) + (1023ull - 16383ull - 11)) << (64 - 12))}.
 *     @llrref{LLRQ_LIBM_POWL_X86_64_COMPUTE_LOG2POW_01}
 * 33. Set @p yl to @p{cvt_w.f - cvt_aux.f}.
 *     @llrref{LLRQ_LIBM_POWL_X86_64_COMPUTE_LOG2POW_01}
 * 34. Call @p d_mul() with the arguments @p rh, @p rl, @p yh, @p yl, @p{*rh}
 *     and @p{*rl}. @llrref{LLRQ_LIBM_POWL_X86_64_COMPUTE_LOG2POW_01}
 *
 * @calls
 * - split()
 * - high_sum()
 * - fast_two_sum()
 * - two_sum()
 * - polyeval()
 * - d_mul()
 */
static inline
void compute_log2pow(double* rh, double* rl, long double x, long double y) {
	b80u80_t cvt_x = {.f = x};
	int extra_int = (cvt_x.e & 0x7fff) - 16383;
	// -16382 <= extra_int <= 16383
	cvt_x.e = 16383; // New wanted exponent
	x = cvt_x.f;
	// original x = 2^extra_int * x

	double xh, xl; // a (resp b) bits
	split(&xh, &xl, x);
	// x = xh + xl with xh on 33 bits and xl on 31 bits, |xl| < 2^-32

	// Uses the high 7 bits of x's mantissa.
	lut_t l = coarse[cvt_x.m >> 56 & 0x7f];

	/* We always have |x*r1 - 1| <= 0x1p-7. The term l.z is chosen such that
	   l.z+mlogr1h + mlogr1 approximates -log2(r1) with
	   relative error < 2^-107.22. Note that |mlogr1h+mlogr1l| < .5
	   The tables are constructed in such a way that r fits in 9 bits.
	*/
	double r1 = l.r;
	double mlogr1h = l.mlogrh;
	double mlogr1l = l.mlogrl;
	extra_int += l.z;

	xh *= r1; xl *= r1;
	/* The above multiplications are exact.
	   Since xh, xl did fit in 33 and 31 bits respectively,
	   and r1 fits in 9 bits, now xh fits in 42 bits, and xl in 40.
	   More precisely the initial xh was a multiple of 2^-32.
	   Since r1 is a multiple of 2^-9 then the new value of xh is a
	   multiple of 2^-41.
	   Since we had |rl| < 2^-32 and |r1| <= 1, we still have |rl| < 2^-32.
	*/

	/* Note that now |xh - 1| <= 1p-7
	   Therefore, xh's mantissa (seen as a 53-bit integer) is either
	   1.00000 00p or 1.11111 1q.
	   We skip the upper 6 bits of the mantissa and use the next 7 bits
	   to index another lookup table. A quarter of the table is wasted!

	   We're looking at 1 + 2^-12*k, 1 + 2^-12*(k+1) for 0 <= k < 32.
	   Else we're looking at 1 - 2^-6 + 2^-13*k', 1 - 2^-6 + 2^-13*(k'+1)
	   for 64 <= k' < 128.
	*/

	b64u64_t cvt_xh = {.f = xh};
	lut_t l2 = fine[(cvt_xh.u >> 40) & 0x7f]; // k' = (cvt_xh.u>>40) & 0x7f
	// bit 52 goes to 6+5 = 11. Bits 11 - 8
	double r2 = l2.r;
	double mlogr2h = l2.mlogrh;
	double mlogr2l = l2.mlogrl;
	/* The fine table is built in such a way that :
	   i)  |r2*xh - 1| <= 2^-12
	   ii) r2 fits in 13 bits
	   iii) mlogr2h + mlogr2l approximates -log2(r2) with
	        relative error at most 2^-107.27
	   iv) |mlogr2h+mlogr2l| < 2^-6.47
	       Since r2 is a multiple of 2^-13, xh*r2 is a multiple of 2^-54,
	       and since |r2*xh - 1| <= 2^-12, then r2*xh - 1 is representable
	       exactly on 42 bits.
	*/

	double mlogrh, mlogrl;
	high_sum(&mlogrh, &mlogrl, extra_int, mlogr1h, mlogr1l);
	/* Since |mlogr1h + mlogr1l| < .5, we indeed have extra_int = 0 or
	   |extra_int| > |mlogr1h|. If extra_int=0 everything is exact,
	   and we get mlogrh=mlogr1h, mlogrl=mlogr1l.
	   Assume |extra_int| >= 1. Expanding the high_sum call, this implies
	   that the fast_two_sum introduces an error <= 2^-105|mlogrh| and
	   that the low part of its result is at most 2^-52|mlogrh|. Notice
	   that |mlogrh| >= .5 > |mlogr1h| so that
	   2^-52|mlogrh| >= 2^-52|mlogr1h| >= |mlogr1l|.
	   This implies that the "rl" sum of high_sum (i.e., mlogrl)
	   is at most 2^-51|mlogrh| and that its rounding error is
	   at most 2^-103|mlogrh|.

	   The total rounding error is at most
	   (2^-103+2^-105)|mlogrh| <= 2^-102.678 |mlogrh|:         
	   |mlogrh + mlogrl - (extra_int + mlogr1h + mlogr1l)|
	   <= 2^-102.678 |mlogrh|.

	   If one performs an exhaustive search on all possible values
	   of extra_int (-16382 to 16383), on all rounding modes, and
	   on all values of mlogr1h/mlogr1l, we obtain that the maximal
	   relative error is bounded by 2^-105.003 |mlogrh|
	   (see function analyse_first_high_sum() in powl.sage).
	*/

        double mlogr12h, mlogr12l;
	high_sum(&mlogr12h, &mlogr12l, mlogrh, mlogr2h, mlogr2l);
	mlogr12l += mlogrl;
	/* Let us prove that unless it is zero, |mlogrh| is in the same binade
	   of |mlogr2h| or in a larger binade (so that the fast_two_sum
	   condition is fulfilled).
	   If extra_int != 0, this is obvious because |mlogrh+mlogrl| >= .5,
	   and |mlogr2h| < 2^-6.47.
	   Assume extra_int = 0. Then mlogrh = mlogr1h and looking at the
	   tables we see that mlogr1h = 0 or
	   |mlogr1h| >= 0x1.6fe50b6ef0851p-7 >= |mlogr2h| which allows us to
	   conclude.

	   The accompanying program high_sum.c, compiled with -DMODE=0, gives
	   the following upper-bounds (all attained for extra_int=0):
    
	   |mlogrh/mlogr12h|  < 1.951
	   |mlogr1h/mlogr12h| < 1.951
	   |mlogr2h/mlogr12h| <= 1

	   Expanding high_sum(), let t the low part of the fast_two_sum() call.
	   As above the fast_two_sum yields an error <= 2^-105 |mlogr12h|
	   and |t| <= 2^-52 |mlogr12h|.
	   In the last sum of the fast_two_sum(), notice that
	   |mlogr2l| <= 2^-53 |mlogr2h| <= 2^-53 * |mlogr12h|,
	   where we used the above bound |mlogr2h/mlogr12h| <= 1.

	   Therefore, |mlogr2l + t| <= (2^-53 + 2^-52) |mlogr12h|
	                            <= 2^-51.415 |mlogr12h|.
	   This implies that |mlogr12l| <= 2^-51.415 |mlogr12h| and that the
	   rounding error of the high_sum's final sum is
	   at most 2^-103.415 |mlogr12h|.

	   Note that the following sum mlogr12l + mlogrl is at most
	     |mlogr12l| + 2^-51 |mlogrh| <= (2^-51.415 + 1.951 * 2^-51)
	     |mlogr12h|
	   (where |mlogrl| <= 2^-51|mlogrh| was proven in the analysis of
	   the first high_sum, and |mlogrh/mlogr12h| < 1.951 from the above
	   bounds), we thus get:
	     |mlogr12l| <= 2^-49.566 |mlogr12h| and a rounding error
	   of at most 2^-101.566 |mlogr12h|.

	   These steps of computation created an error at most
	     (2^-105 + 2^-103.415 + 2^-101.566) |mlogr12h| < 2^-101.111
	     |mlogr12h|
	   Propagating the previous absolute errors gives:
	   2^-102.678 |mlogrh| + 2^-107.22 |mlogr1h| + 2^-107.27 |mlogr2h|
	   where 2^-102.678 |mlogrh| comes from the first high_sum() call,
	   2^-107.22 |mlogr1h| comes from the accuracy of the coarse[] table,
	   and 2^-107.27 |mlogr2h| comes from the accuracy of the fine[] table.
	   Using the above bounds, this yields a relative error bound of:
	     (1.951 * (2^-102.678 + 2^-107.22) + 1 * 2^-107.27) |mlogr12h|
	     < 2^-101.624 |mlogr12h|
	   We thus get a total relative error of at most:
	   (2^-101.111 + 2^-101.624) < 2^-100.344 |mlogr12h|:

	   |mlogr12h + mlogr12l - (extra_int - log2(r1) - log2(r2))|
	   < 2^-100.344 |mlogr12h|.

	   However, a better bound is obtained by brute force,
	   by trying all the values of extra_int, r1, r2 and all
	   rounding modes. This is done in the accompanying high_sum.c
	   program, which yields the bound (with -DMODE=1):
	   |mlogr12h + mlogr12l - (extra_int - log2(r1) - log2(r2))|
	   < 2^-103.446 |mlogr12h|.

	   Additionally, this program also shows:
	   |mlogr12l/mlogr12h| < 2^-47.961.
	*/

	fast_two_sum(&mlogr12h, &mlogr12l, mlogr12h, mlogr12l);
	/* This renormalization incurs a relative error at most 2^-105.
           The total relative error becomes at most:
           (1 + 2^-103.446) * (1 + 2^-105) - 1 < 2^-103.023. This ensures
	   |mlogr12l| <= 2^-52 |mlogr12h|.
	*/

	// |xh| <= 1p-12
	xh = __builtin_fma(r2, xh, -1); xl *= r2;
	/* The product old_xl * r2 is exact since old_xl fits in 40 bits
	   and r2 in 13 bits.
	   We know that xh is a multiple of 2^-41. Since r2 is a multiple of
	   2^-13, then r2*xh is a multiple of 2^-54, and so is r2*xh - 1.
	   Since |r2*xh - 1| <= 2^-12, r2*xh - 1 fits in 42 bits,
	   and thus the above fma() is exact too.
	   Moreover since old_xl fits in 40 bits, and r2 in 13 bits,
	   then xl fits in 53 bits, thus old_xl * r2 is exact
	   and both operations are exact. */

	two_sum(&xh, &xl, xh, xl); // We probably cannot use Fast2Sum
	/* At input, we have |xh| <= 1p-12 and |xl| < 2^-32. Therefore at
	   output we have |xh| <= 2^-11.999, |xl| <= ulp(xh) <= 2^-64 and 
	   xr = xh + xl is such that |xr| <= 2^-11.999.

	   We use two_sum because we have no guarantees on the relative
	   sizes of xh and xl. However, since we know |xl| < 2^-32 at input,
	   if the Fast2Sum condition is not fulfilled, this would mean
	   |xh| < 2^-33,
	   Theorem 2 from reference [1] than says that if we used Fast2Sum,
	   the rounding error would be less than 3 2^-53 |xh|, thus less than
	   3 * 2^-53 * (2^-33 + 2^-32) < 2^-82.830.
	*/

	polyeval(rh, rl, xh, xl);
	/* By polyeval's error analysis, rh + rl gets an estimate of log2(1+x)
	   with relative error at most 2^-98.285, and |rl| <= 2^-48.946 |rh|.
	   Since |x| < 2^-11.999, it follows |rh| < 2^-11.470.
	*/

	high_sum(rh, rl, mlogr12h, *rh, *rl);
	*rl += mlogr12l;
	/* Let us call rh', rl' the results of the computation, rh and rl the
	inputs.
	   Note that if mlogr12h != 0, then the program high_sum.c with MODE=3
	   shows that |mlogr12h| >= 0x1.7148ec2a1bfc8p-12.
	   Since |rh| < 2^-11.470 < 0x1.8p-12, this implies mlogr12h is 0 or
	   lies in the same binade than rh, or in a larger binade.
	   Thus the fast_two_sum() condition in high_sum() is fulfilled.

	   Expanding the high_sum call and calling t the fast_two_sum result's
	   low part, fast_two_sum() yields a rounding error <= 2^-105|rh'|
	   and |t| <= 2^-52|rh'|. In the last sum inside high_sum(), notice
	   that |rl + t| <= 2^-48.946 |rh| + 2^-52|rh'|. Now, since
	   |rh| < 1.002 |rh'| (see max_rh_over_rh_prime_all() in powl.sage),
	   we have |rl + t| <= (2^-48.946 * 1.002 + 2^-52)|rh'|.
	   This shows that after high_sum(), |rl'| <= 2^-48.779|rh'| and that
	   the associated rounding error is at most
	   2^-105 |rh'| + 2^-52 |rl'| <= (2^-105 + 2^-52*2^-48.779) |rh'|
	   <= 2^-100.703 |rh'|.

	   Since |rl'| <= 2^-48.779|rh'|, |mlogr12l| <= 2^-52 |mlogr12h|,
	   and the routine max_mlogr12h_over_rh_prime_all() in powl.sage
	   shows that |mlogr12h| < 2.002 |rh'|,
	   the sum rl' + mlogr12l is thus at most
	     2^-48.779|rh'| + 2.002*2^-52|rh'| <= 2^-48.498|rh'|
	   which implies that in the end |rl'| <= 2^-48.497|rh'| and that the
	   associated rounding error is at most 2^-100.497|rh'|.

	   These steps of computation created an error at most
	     (2^-105 + 2^-100.703 + 2^-100.497)|rh'| <= 2^-99.562|rh'|:
	     |rh' + rl' - (mlogr12h + rh + rl)| <= 2^-99.562 |rh'|.

	   We had a relative error <= 2^-103.023 on mlogr12h + mlogr12l:
	   |mlogr12h + mlogr12l - (extra_int - log2(r1) - log2(r2))|
	   < 2^-103.023 |mlogr12h|
	   which since |mlogr12h/rh'| <= 2.002 translates to
	   2.002*2^-103.023. And we had a relative error <= 2^-98.285 on rh +
	       rl:
	   |rh + rl - log2(1+x)| <= 2^-98.285 |rh|
	   which since |rh/rh'| <= 1.002 translates to 1.002*2^-98.285.

	   In summary we get:
	   |rh' + rl' - (extra_int - log2(r1) - log2(r2) + log2(1+xr))|
	   <= eps * rh'
	   with |eps| <= (1 + 2^-99.562) * (1 + 2.002*2^-103.023)
	              * (1 + 1.002*2^-98.285) - 1 <= 2^-97.710.
	   The total relative error computing log2(x) is therefore at most
	   2^-97.710. Also, |rl'| <= 2^-48.497|rh'|.
	*/

	b80u80_t cvt_y; cvt_y.f = y;
	b64u64_t cvt_w, cvt_aux;

	/* Split y into yh + yl, where |yl| < ulp(yh). We exploit the fact that
	y
	   is a normal number.
	*/

	cvt_w.u = ((cvt_y.e & 0x8000ull) << (63 - 15)) |
	    (((cvt_y.e & 0x7fffull) + (1023ull - 16383ull)) << (64 - 12)) |
		// Explicitely remove leading 1 bit
		((cvt_y.m >> 11) & ~(1ull << 52));
	double yh = cvt_w.f;

	/* The bottom bit of y's mantissa has weight e - 63, were e is y's
	exponent.
	   Therefore, the exponent of yl should (at first) be e - 63 + 52 = e -
	       11
	*/
	cvt_w.u = ((cvt_y.e & 0x8000ull) << (63 - 15)) |
	    (((cvt_y.e & 0x7fffull) + (1023ull - 16383ull - 11)) << (64 - 12)) |
	    (cvt_y.m & ((1ull << 11) - 1ull));

	// Replicate parasitic implicit leading bit
	cvt_aux.u = ((cvt_y.e & 0x8000ull) << (63 - 15)) |
	    (((cvt_y.e & 0x7fffull) + (1023ull - 16383ull - 11)) << (64 - 12));
	// Remove implicit one introduced before
	double yl = cvt_w.f - cvt_aux.f;

	d_mul(rh, rl, yh, yl, *rh, *rl);
	/* Let us call again rh', rl' the output values for rh and rl,
	   and rh and rl the input values. The relative error on log2(1 + x)
	   propagates, creating an intrinsic relative error of 2^-97.710.
	   Expanding the d_mul call, we see that |p| <= 2^-52|yh*rh|; then
	     - |yl*rh + p| <= 2^-52|yh*rh| + 2^-52|yh*rh| <= 2^-51|yh*rh|.
	       This ensures |q| <= 2^-51|yh*rh|. Also, the associated
	       rounding error is at most 2^-103|yh*rh|.
	     - |yh*rl + q| <= (2^-48.497 + 2^-51)|yh*rh|. This ensures that 
	       |rl'| <= 2^-48.262|rh'| and that the associated rounding error
	       is at most 2^-100.262|rh'|.
	     - the error produced by neglecting |yl*rl| is at most
	       2^-52*2^-48.497|yh*rh|.
	   The total error of this d_mul() is thus at most:
	   (2^-103 + 2^-100.262 + 2^-52*2^-48.497) |yh*rh| <= 2^-99.262 |yh*rh|
	   Adding the relative error on rh+rl we get:
	   rh' + rl' - y * log2(x) = eps * rh'
	   with |eps| <= (1 + 2^-97.710) * (1 + 2^-99.262) - 1 <= 2^-97.286.
	   We also have |rl'| <= 2^-48.262|rh'|.
	*/
}

/**
 * @funcname exp2d
 *
 * @description
 * Computes 2^(xh + xl), for the fast path of powl(), as 2^e * (resh + resl), e
 * being returned (CORE-MATH): xh + C, C = 1.5*2^32, rounds xh to a multiple r
 * of 2^-20 whose integer part is e and whose 20 bits of fraction index four
 * tables of 2^(i/2^20), 2^(i/2^15), 2^(i/2^10) and 2^(i/2^5) (double-doubles,
 * multiplied); the rest x = xh - r + xl gives 2^x = 1 + c1*x + c2*x^2 + c3*x^3
 * (c1 = ln 2 in double-double), multiplied by the product of the tables.
 * When |xh| < 2^-20, there is no reduction and e is 0. For |xl| <=
 * 2^-48.262 |xh| and |xh| < 16446.1, 2^e * (resh + resl) = 2^(xh + xl) * (1 +
 * eps) with |eps| <= 2^-85.010, 0.499 < |resh| < 2.004 and |resl| <= 2^-47.638
 * (CORE-MATH).
 *
 * @params
 * @table
 * @row{resh, double *, [out] Where the upper part of the result goes.}
 * @row{resl, double *, [out] Where the lower part goes.}
 * @row{xh, double, [in] The upper part of the argument.}
 * @row{xl, double, [in] The lower part of the argument.}
 * @endtable
 *
 * @return The power of 2 e of the result.
 *
 * @globals
 * @table
 * @row{t0, const double[32][2], 2^(i/2^20) for i from 0 to 31, as
 *   double-doubles}
 * @row{t1, const double[32][2], 2^(i/2^15) for i from 0 to 31}
 * @row{t2, const double[32][2], 2^(i/2^10) for i from 0 to 31}
 * @row{t3, const double[32][2], 2^(i/2^5) for i from 0 to 31}
 * @endtable
 *
 * @locals
 * @table
 * @row{cvt, b64u64_t, @p xh and its fields}
 * @row{do_red, bool, True if @p xh is at least 2^-20 in magnitude}
 * @row{C, static const double, 1.5*2^32, whose ulp is 2^-20}
 * @row{y, b64u64_t, @p xh + @p C and its bits}
 * @row{fracpart, uint64_t, The bits of @p y: the multiple of 2^-20 in the lower
 *   20 bits and above}
 * @row{extra_exponent, int16_t, The integer part of @p xh, rounded}
 * @row{rem, double, The rest of @p xh}
 * @row{i0, int, The index of @p t0}
 * @row{i1, int, The index of @p t1}
 * @row{i2, int, The index of @p t2}
 * @row{i3, int, The index of @p t3}
 * @row{frcp_acc0_l, double, The lower part of the product of the entries of
 *   @p t0 and @p t1}
 * @row{frcp_acc0_h, double, Its upper part}
 * @row{frcp_acc2_h, double, The upper part of the product of the entries of
 *   @p t2 and @p t3}
 * @row{frcp_acc2_l, double, Its lower part}
 * @row{xs_pow2_h, double, The upper part of the product of the four entries}
 * @row{xs_pow2_l, double, Its lower part}
 * @row{xsq, double, The square of the rest}
 * @row{orders23, double, The terms of degree 2 and 3}
 * @row{order1h, double, The upper part of the term of degree 1}
 * @row{order1l, double, Its lower part}
 * @row{coeff1h, static const double, The upper part of ln 2}
 * @row{coeff1l, static const double, The rest of ln 2}
 * @row{finalh, double, The upper part of the result}
 * @row{finall, double, Its lower part}
 * @row{tmp, double, The rounding error of the second sum}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBM_POWL_X86_64_EXP2D_01}: If @p xh is not less than 2 raised
 *   to the power -20 and less than 16446.1 in magnitude and @p xl is not
 *   greater than 2 raised to the power -48.262 of @p xh, @p exp2d() shall store
 *   at @p resh and @p resl two doubles and return an integer e such that 2
 *   raised to the power e times the sum of the doubles is 2 raised to the power
 *   @p xh + @p xl within 2 raised to the power -85.010 of its magnitude.
 *   @traced_from{SRQ_LIBM_POW_004}
 *   @traces_to{LLRQ_LIBM_POWL_X86_64_EXP2D_01, LLRQ_LIBM_POWL_X86_64_EXP2D_02,
 *     LLRQ_LIBM_POWL_X86_64_EXP2D_03, LLRQ_LIBM_POWL_X86_64_EXP2D_04,
 *     LLRQ_LIBM_POWL_X86_64_EXP2D_06}
 * - @hlrid{HLRQ_LIBM_POWL_X86_64_EXP2D_02}: If @p xh is less than 2 raised to
 *   the power -20 in magnitude and @p xl is not greater than 2 raised to the
 *   power -48.262 of @p xh, @p exp2d() shall store at @p resh and @p resl two
 *   doubles whose sum is 2 raised to the power @p xh + @p xl within 2 raised to
 *   the power -85.010 of its magnitude, and return 0.
 *   @traced_from{SRQ_LIBM_POW_004}
 *   @traces_to{LLRQ_LIBM_POWL_X86_64_EXP2D_01, LLRQ_LIBM_POWL_X86_64_EXP2D_03,
 *     LLRQ_LIBM_POWL_X86_64_EXP2D_05, LLRQ_LIBM_POWL_X86_64_EXP2D_06}
 *
 * @llr
 * - @llrid{LLRQ_LIBM_POWL_X86_64_EXP2D_01}: @p exp2d() shall set @p{cvt.f} to
 *   @p xh, @p do_red to true if @p{cvt.e} is at least @p{-20 + 0x3ff} and to
 *   false if it is not, @p{y.f} to @p{xh + C}, @p fracpart to @p{y.u} and
 *   @p extra_exponent to @p{y.u >> 20}.
 *   @traced_from{HLRQ_LIBM_POWL_X86_64_EXP2D_01,
 *     HLRQ_LIBM_POWL_X86_64_EXP2D_02}
 * - @llrid{LLRQ_LIBM_POWL_X86_64_EXP2D_02}: If and only if @p do_red is true,
 *   @p exp2d() shall then set @p rem to @p{xh - (y.f - C)} and call
 *   @p fast_two_sum() once with @p{&xh}, @p{&xl}, @p rem and @p xl.
 *   @traced_from{HLRQ_LIBM_POWL_X86_64_EXP2D_01}
 * - @llrid{LLRQ_LIBM_POWL_X86_64_EXP2D_03}: @p exp2d() shall then, in this
 *   order, set @p i0 to @p{fracpart & 0x1f}; set @p i1 to @p{(fracpart >> 5) &
 *   0x1f}; set @p i2 to @p{(fracpart >> 10) & 0x1f}; set @p i3 to
 *   @p{(fracpart >> 15) & 0x1f}; call @p d_mul() with the arguments
 *   @p{&frcp_acc0_h}, @p{&frcp_acc0_l}, @p{t0[i0][0]}, @p{t0[i0][1]},
 *   @p{t1[i1][0]} and @p{t1[i1][1]}; call @p d_mul() with the arguments
 *   @p{&frcp_acc2_h}, @p{&frcp_acc2_l}, @p{t2[i2][0]}, @p{t2[i2][1]},
 *   @p{t3[i3][0]} and @p{t3[i3][1]}; call @p d_mul() with the arguments
 *   @p{&xs_pow2_h}, @p{&xs_pow2_l}, @p frcp_acc0_h, @p frcp_acc0_l,
 *   @p frcp_acc2_h and @p frcp_acc2_l; set @p xsq to @p{xh * xh}; set
 *   @p orders23 to @p{xsq * __builtin_fma(xh,0x1.c6b08d704a1cdp-5,
 *   0x1.ebfbdff82c696p-3)}; call @p d_mul() with the arguments @p{&order1h},
 *   @p{&order1l}, @p coeff1h, @p coeff1l, @p xh and @p xl; call
 *   @p fast_two_sum() with the arguments @p{&finalh}, @p{&finall}, @p 1 and
 *   @p orders23; call @p fast_two_sum() with the arguments @p{&finalh},
 *   @p{&tmp}, @p finalh and @p order1h; set @p finall to @p{tmp + (finall +
 *   order1l)}.
 *   @traced_from{HLRQ_LIBM_POWL_X86_64_EXP2D_01,
 *     HLRQ_LIBM_POWL_X86_64_EXP2D_02}
 * - @llrid{LLRQ_LIBM_POWL_X86_64_EXP2D_04}: If @p do_red is true, @p exp2d()
 *   shall then call @p d_mul() once with @p{&finalh}, @p{&finall}, @p finalh,
 *   @p finall, @p xs_pow2_h and @p xs_pow2_l.
 *   @traced_from{HLRQ_LIBM_POWL_X86_64_EXP2D_01}
 * - @llrid{LLRQ_LIBM_POWL_X86_64_EXP2D_05}: If @p do_red is false, @p exp2d()
 *   shall then set @p extra_exponent to 0.
 *   @traced_from{HLRQ_LIBM_POWL_X86_64_EXP2D_02}
 * - @llrid{LLRQ_LIBM_POWL_X86_64_EXP2D_06}: @p exp2d() shall then set @p{*resh}
 *   to @p finalh and @p{*resl} to @p finall, and return @p extra_exponent.
 *   @traced_from{HLRQ_LIBM_POWL_X86_64_EXP2D_01,
 *     HLRQ_LIBM_POWL_X86_64_EXP2D_02}
 *
 * @design
 * 1. Set @p{cvt.f} to @p xh. @llrref{LLRQ_LIBM_POWL_X86_64_EXP2D_01}
 * 2. Set @p do_red to @p true if @p{cvt.e} is greater than or equal to @p{-20 +
 *    0x3ff}, and to @p false if it is not.
 *    @llrref{LLRQ_LIBM_POWL_X86_64_EXP2D_01}
 * 3. Set @p{y.f} to @p{xh + C}. @llrref{LLRQ_LIBM_POWL_X86_64_EXP2D_01}
 * 4. Set @p fracpart to @p{y.u}. @llrref{LLRQ_LIBM_POWL_X86_64_EXP2D_01}
 * 5. Set @p extra_exponent to @p{y.u >> 20}.
 *    @llrref{LLRQ_LIBM_POWL_X86_64_EXP2D_01}
 * 6. If @p do_red is true: @llrref{LLRQ_LIBM_POWL_X86_64_EXP2D_02}
 *    1. Set @p rem to @p{xh - (y.f - C)}.
 *    2. Call @p fast_two_sum() with the arguments @p{&xh}, @p{&xl}, @p rem and
 *       @p xl.
 * 7. Set @p i0 to @p{fracpart & 0x1f}. @llrref{LLRQ_LIBM_POWL_X86_64_EXP2D_03}
 * 8. Set @p i1 to @p{(fracpart >> 5) & 0x1f}.
 *    @llrref{LLRQ_LIBM_POWL_X86_64_EXP2D_03}
 * 9. Set @p i2 to @p{(fracpart >> 10) & 0x1f}.
 *    @llrref{LLRQ_LIBM_POWL_X86_64_EXP2D_03}
 * 10. Set @p i3 to @p{(fracpart >> 15) & 0x1f}.
 *     @llrref{LLRQ_LIBM_POWL_X86_64_EXP2D_03}
 * 11. Call @p d_mul() with the arguments @p{&frcp_acc0_h}, @p{&frcp_acc0_l},
 *     @p{t0[i0][0]}, @p{t0[i0][1]}, @p{t1[i1][0]} and @p{t1[i1][1]}.
 *     @llrref{LLRQ_LIBM_POWL_X86_64_EXP2D_03}
 * 12. Call @p d_mul() with the arguments @p{&frcp_acc2_h}, @p{&frcp_acc2_l},
 *     @p{t2[i2][0]}, @p{t2[i2][1]}, @p{t3[i3][0]} and @p{t3[i3][1]}.
 *     @llrref{LLRQ_LIBM_POWL_X86_64_EXP2D_03}
 * 13. Call @p d_mul() with the arguments @p{&xs_pow2_h}, @p{&xs_pow2_l},
 *     @p frcp_acc0_h, @p frcp_acc0_l, @p frcp_acc2_h and @p frcp_acc2_l.
 *     @llrref{LLRQ_LIBM_POWL_X86_64_EXP2D_03}
 * 14. Set @p xsq to @p{xh * xh}. @llrref{LLRQ_LIBM_POWL_X86_64_EXP2D_03}
 * 15. Set @p orders23 to @p{xsq * __builtin_fma(xh,0x1.c6b08d704a1cdp-5,
 *     0x1.ebfbdff82c696p-3)}. @llrref{LLRQ_LIBM_POWL_X86_64_EXP2D_03}
 * 16. Call @p d_mul() with the arguments @p{&order1h}, @p{&order1l},
 *     @p coeff1h, @p coeff1l, @p xh and @p xl.
 *     @llrref{LLRQ_LIBM_POWL_X86_64_EXP2D_03}
 * 17. Call @p fast_two_sum() with the arguments @p{&finalh}, @p{&finall}, @p 1
 *     and @p orders23. @llrref{LLRQ_LIBM_POWL_X86_64_EXP2D_03}
 * 18. Call @p fast_two_sum() with the arguments @p{&finalh}, @p{&tmp},
 *     @p finalh and @p order1h. @llrref{LLRQ_LIBM_POWL_X86_64_EXP2D_03}
 * 19. Set @p finall to @p{tmp + (finall + order1l)}.
 *     @llrref{LLRQ_LIBM_POWL_X86_64_EXP2D_03}
 * 20. If @p do_red is true: @llrref{LLRQ_LIBM_POWL_X86_64_EXP2D_04}
 *     1. Call @p d_mul() with the arguments @p{&finalh}, @p{&finall},
 *        @p finalh, @p finall, @p xs_pow2_h and @p xs_pow2_l.
 * 21. Otherwise: @llrref{LLRQ_LIBM_POWL_X86_64_EXP2D_05}
 *     1. Set @p extra_exponent to @p 0.
 * 22. Set @p{*resh} to @p finalh. @llrref{LLRQ_LIBM_POWL_X86_64_EXP2D_06}
 * 23. Set @p{*resl} to @p finall. @llrref{LLRQ_LIBM_POWL_X86_64_EXP2D_06}
 * 24. Return @p extra_exponent. @llrref{LLRQ_LIBM_POWL_X86_64_EXP2D_06}
 *
 * @calls
 * - fast_two_sum()
 * - d_mul()
 */
static inline
int exp2d(double* resh, double* resl, double xh, double xl) {
	b64u64_t cvt = {.f = xh};
	bool do_red = cvt.e >= -20 + 0x3ff;
        // do_red is true iff |xh| >= 2^-20

	static const double C = 0x1.8p+32; // ulp(C) = 2^-20
	b64u64_t y = {.f = xh + C};
	uint64_t fracpart = y.u;
	int16_t extra_exponent = y.u >> 20;

	// r = y.f - C is the rounding of xh to an integer multiple of 2^-20
	// extra_exponent is the integer part of r
	// and the low 20 bits of fracpart are the fractional part of r

	if(__builtin_expect(do_red, 1)) {
		double rem = xh - (y.f - C); // rem = xh - r
		fast_two_sum (&xh,&xl,rem,xl);
		/* Let xh_old/xl_old be the old values to xh and xl, and xh/xl
		the
		   new values. Note that we can have |rem| < |xl_old| here.
		   We have |rem| < 2^-20 and |xl_old| <=
		       2^-48.262*16446.1 < 2^-34.256.
		   Therefore |rem+xl_old| <= 2^-20 + 2^-34.256 which ensures
		   |xh| <= 2^-19.9994.
		   If rem = 0 or ulp(rem) >= ulp(xl_old),
		       then the pre-condition of
		   fast_two_sum() is fulfilled, the rounding error is at most
		   2^-105|xh| <= 2^-124.9994 and |xl| < ulp(xh) <= 2^-72.
		   If this is not the case, since |xl_old|
		       < 2^-34.256 we must have
		   |rem| < 2^-35 which implies |xh| < 2^-33.580,
		       and the rounding
		   error is at most 3 * 2^-53 * |xh|
		       < 2^-84.995 (see Theorem 2 from
		   reference [1]).
		   We also have |xl| <= 2^-72 in that case too, since
		   |xh - (rem + xl_old)| < ulp(xh) <= 2^-86, and
		   |xh + xl - (rem + xl_old)| < 2^-84.995, thus by the triangle
		   inequality |xl| < 2^-86 + 2^-84.995 < 2^-84.411.
		*/
	}

	/* If do_red=0 we had |xh| < 2^-20 thus
	   |xl| < 2^-48.262*2^-20 <= 2^-68.262,
	   and xh = xh_old, xl = xl_old, r = 0. In summary, in all cases
	   we have (with r=0 in case do_red=0):
	   |xh + xl - (xh_old + xl_old - frac(r))| < 2^-84.995
	   thus: 2^(frac(r) + xh + xl) = 2^(xh_old + xl_old) * (1 + rho1)
	   with |rho1| < 2^(2^-84.995) - 1 < 2^-85.523,
	   and |xh| <= 2^-19.9994, |xl| < 2^-68.262. */

	int i0 = fracpart & 0x1f;
	int i1 = (fracpart >> 5) & 0x1f;
	int i2 = (fracpart >> 10) & 0x1f;
	int i3 = (fracpart >> 15) & 0x1f;

	double frcp_acc0_l, frcp_acc0_h, frcp_acc2_h, frcp_acc2_l;
	double xs_pow2_h, xs_pow2_l;

	d_mul(&frcp_acc0_h, &frcp_acc0_l,
		t0[i0][0], t0[i0][1],   // 2^(i0/2^20)
		t1[i1][0], t1[i1][1]);  // 2^(i1/2^15)
	d_mul(&frcp_acc2_h, &frcp_acc2_l,
		t2[i2][0], t2[i2][1],   // 2^(i2/2^10)
		t3[i3][0], t3[i3][1]);  // 2^(i3/2^5)
	d_mul(&xs_pow2_h, &xs_pow2_l, frcp_acc0_h, frcp_acc0_l,
		frcp_acc2_h, frcp_acc2_l);
	/* This step introduces a relative error rho2 (see the analysis
	   in fastpath() from expl.c), since the tables t0, t1, t2, t3
	   are the same as for expl:
	   xs_pow2_h + xs_pow2_l = 2^frac(r) * (1 + rho2)
	   with |rho2| < 2^-99.1. Moreover, |xs_pow2_l| <= 2^-48.2 and
	   1 <= |xs_pow2_h| < 2 (1 <= |xs_pow2_h| comes from the fact
	   that all tables t0, t1, t2, t3 are >= 1). */

	/* Evaluating the Taylor polynomial for 2^xr where xr = xh + xl.
	   If do_red is true, then |xh| <= 2^-19.9994 and |xl| <= 2^-72 so that
	   |xr| <= 2^-19.999.
	   If do_red is false, we have |xr| < 2^-20 + 2^-68.262 <= 2^-19.999,
	   and |xl| <= 2^-68.262.

	   Over the interval [-2^-19.999, 2^-19.999] the polynomial used has
	   absolute error <= 2^-89.218 (same polynomial as in expl.c).
	*/

	double xsq = xh * xh;
	/* Neglecting 2*xl*xh + xl^2 brings an error of at most
	   |2*xl*xh + xl^2| <= 2 * 2^-68.262 * 2^-19.999 + 2^(-68.262*2)
	                    <= 2^-87.260.
	   Since |xh| <= 2^-19.999, we have |xh*xh| <= 2^-39.998. The rounding
	   error on xsq is therefore at most ulp(2^-39.998) = 2^-92, and
	     |xsq| <= 2^-39.998 + 2^-92 <= 2^-39.997.
	   We have thus |xsq - xr^2| <= 2^-87.260 + 2^-92 <= 2^-87.206.
	*/
	double orders23 = xsq * __builtin_fma(xh,0x1.c6b08d704a1cdp-5,
		0x1.ebfbdff82c696p-3);

	/* We note A = 0x1.c6b08d704a1cdp-5 and B = 0x1.ebfbdff82c696p-3.
	   Analyzing the fma call:
	   Neglecting xl * A imparts an error bounded by
	     |A * xl| <= A*2^-68.262 <= 2^-72.433.
	   Since |xh| <= 2^-19.999, |A*xh+B| <= 2^-19.999*A + B < 1/4 - 0.008.
	   This implies that the fma's result is strictly less than 1/4.
	   The rounding error of the fma is therefore at most ulp(1/8) = 2^-55.
	   The total error evaluating Axr+B is thus at most
	         2^-55 + 2^-72.433 <= 2^-54.999.

	   Given the errors on each factor, the product xsq * fma() carries an
	   intrinsic error
	     |xr|^2*2^-54.999 + 2^-84.995*|Axr+B| + 2^-84.995*2^-54.999
	   Since |xr|<= 2^-19.999 we check that |Axr+B| <= 2^-2.057 and thus
	   the error is at most 2^-87.046.

	   Since |xsq| <= 2^-39.997 and |A*xh+B| < 1/4 - 0.008, the product
	   is bounded by 2^-39.997 * (1/4 - 0.008) < 2^-42.04. The rounding
	   error on orders23 is thus at most ulp(2^-42.04) = 2^-95.
	   Therefore |orders23| <= 2^-42.04 + 2^-95 < 2^-42.03.
	   The total error on orders23 is at most 2^-87.046+2^-95 <= 2^-87.040.
	*/

	double order1h, order1l;
	static const double coeff1h = 0x1.62e42fefa39efp-1;
	static const double coeff1l = 0x1.abc9e3b369936p-56;
	// 0x1.62e42fefa39ef35793c766d326cp-1 = coeff1h + coeff1l
	d_mul(&order1h, &order1l, coeff1h, coeff1l, xh, xl);
	/* Let's expand the d_mul call.
	   Since |coeff1h| < 2^-0.5287 and |xh| <= 2^-19.999 we have
	   |ah*bh| <= 2^-20.527. This implies
	   |order1h| < 2^-20.5 and |s| < ulp(2^-20.5) = 2^-73.
	   Since |coeff1l| <= 2^-55.25, we compute that
	     |coeff1l*xh + s| <= 2^-55.25*2^-19.999 + 2^-73 <= 2^-72.724.
	   This ensures that the rounding error computing t is at most
	   ulp(2^-72.724) = 2^-125 and that |t| <= 2^-72.7.
	   Since |coeff1h| <= 2^-0.528 and |xl| < 2^-68.262, we compute that
	     |coeff1h*xl + t| <= 2^-0.528 * 2^-68.262 + 2^-72.7 <= 2^-68.697.
	   The rounding error on order1l is therefore at most ulp(2^-68.697)
	   = 2^-121. We also get |order1l| < 2^-68.6.
	   The total rounding error is at most 2^-125 + 2^-121 <= 2^-120.912.

	   The error due to neglecting xl*coeff1l is at most
	     |xl*coeff1l| <= 2^-68.262 * 2^-55.25 <= 2^-123.512.
	   The total error on order1 is at most
	   2^-120.912 + 2^-123.512 <= 2^-120.691:
	   |order1h + order1l - (coeff1h + coeff1l) * (xh + xl)| < 2^-120.691.
	*/
	double finalh, finall;
	fast_two_sum(&finalh, &finall, 1, orders23);
	/* Since |orders23| < 2^-42.03, clearly |finalh| < 2, so that
	   |finalh| <= 1 + 2^-42.03 + ulp(1) <= 2^0.001.
	   The arguments are in the right order, so this fast_two_sum
	   introduces an error at most 2^-105*2^0.001 <= 2^-104.999.
	   Also since |finalh| < 2 we get |finall| < ulp(1) = 2^-52.
	*/

	double tmp;
	fast_two_sum(&finalh, &tmp, finalh, order1h);
	/* At input we have 1/2 < |finalh| < 2^0.001 and |order1h| < 2^-20.5,
	   which ensures that the order is respected.
	   Furthermore |finalh+order1h| <= 2^0.001 + 2^-20.5 < 2^0.002. This
	   ensures that the error is bounded by 2^-105*2^0.002 <= 2^-104.998.
	   Also, we get for the new value of finalh:
	   0.499 < |finalh| <= 1.002 and |tmp| <= ulp(1.002) = 2^-52.
	*/

	finall = tmp + (finall + order1l);
	/* At input, we have |finall| < 2^-52 and |order1l| <= 2^-68.6.
	   Therefore the internal sum is strictly bounded by 2^-51.9 and has
	   rounding error at most ulp(2^-51.9) = 2^-104.
	   Calling S the intermediate result, since |tmp| <= 2^-52 we have
	   |tmp + S| < 2^-52 + 2^-51.9 < 2^-50.9, which ensures a
	   rounding error of at most ulp(2^-50.9) = 2^-103 and that the
	   new value of finall satisfies:
	   |finall| < 2^-50.9 + 2^-103 <= 2^-50.8.
	   The total rounding error here is 2^-104 + 2^-103 <= 2^-102.415.
	*/

	/* Summing up the errors we get :
	   - 2^-87.040  computing orders23,
	   - 2^-120.691 computing order1,
	   - 2^-104.999 in the first fast_two_sum,
	   - 2^-104.998 in the second fast_two_sum,
	   - 2^-102.415 in the last sum.
	  The polynomial itself was only precise to 2^-89.218. Therefore,
	  we have computed 2^xr with error at most :
	   2^-87.040 + 2^-120.691 + 2^-104.999 + 2^-104.998 + 2^-102.415
	   + 2^-89.218 <= 2^-86.7519.
	   Since xr >= -2^-19.999, this gives a relative error rho3 less than
	   2^-86.7519/2^(-2^-19.999) < 2^-86.7518:
	   finalh + finall = 2^xr * (1 + rho3) with |rho3| < 2^-86.7518
	*/
	if(__builtin_expect(do_red,1)) {
		d_mul(&finalh, &finall, finalh, finall, xs_pow2_h, xs_pow2_l);
	  /* We have xs_pow2_h + xs_pow2_l = 2^frac(r) * (1 + rho2)
	     with |rho2| < 2^-99.1, and
	     finalh + finall = 2^xr * (1 + rho3) with |rho3| < 2^-86.7518.
	     The intrinsic relative error of the product is at most
	     (1 + rho2) * (1 + rho3) - 1 <= 2^-99.1 + 2^-86.7518
	                                  + 2^-99.1*2^-86.7518 <= 2^-86.7515

	     Expanding the d_mul call, we see that:
	     Since |finalh*xs_pow2_h| < 1.002*2 = 2.004,
	     |s| <= ulp(2.004) = 2^-51. Then, since
	     |finall*xs_pow2_h + s| <= 2^-50.8 * 2 + 2^-51 <= 2^-49.278 we get
	     |t| <= 2^-49.277 and that the rounding error on t is at most
	     ulp(2^-49.278) = 2^-102.
	     We compute |finalh*xs_pow2_l + t| <= 1.004*2^-48.2+2^-49.277
	     <= 2^-47.636. This ensures that the rounding error computing
	     *lo is less than ulp(2^-47.636) = 2^-100.
	     The total rounding error is therefore at most
	     2^-102 + 2^-100 <= 2^-99.678.
	     The error due to neglecting xs_pow2_l * finall is at most
	     |xs_pow2_l * finall| <= 2^-48.2 * 2^-50.8 <= 2^-99, thus adding
	     it yields an error < 2^-99.678 + 2^-99 <= 2^-98.299.

	     Since the product should be at least exp(-2^-19.999), this
	     translates to an additional relative error
	     rho4 <= 2^-98.299/2^(-2^-19.999), so rho4 <= 2^-98.298.
	     Taking into account rho1, the total relative error is thus at most
	     (1 + 2^-86.7515)(1 + rho1)(1 + rho4) - 1 <= 2^-85.010:
	     |finalh + finall - 2^frac(r) * 2^xr| < 2^-85.010.

	     Moreover since 0.499 < |finalh_old| <= 1.002 and
	     1 <= xs_pow2_h < 2, we deduce 0.499 < |finalh| < 2.004.
	  */
	} else {
		/* The only error made is rho3, the total relative error
		   is at most 2^-86.7518. */
		extra_exponent = 0;
	}
	*resh = finalh;
	*resl = finall;
	return extra_exponent;
}

/**
 * @funcname fastpath_roundtest
 *
 * @description
 * Rounds the result 2^extra_exp * (rh + rl) of the fast path of powl() to a
 * long double in the current rounding direction, with the sign given by invert,
 * and tells whether the rounding may be wrong (CORE-MATH): rh + rl,
 * renormalized, gives a 64-bit significand mh (rh and the upper bits of rl,
 * aligned) and the bits below it, ml; a result below the normal range is
 * shifted right (one below half the smallest subnormal number is rounded
 * directly); mh is rounded (to nearest by the bit below it, or up for the
 * direction away from zero), a carry renormalized, and fail is set when ml is
 * within the error bound eps (2^-83.287 of the result, scaled from mh) of the
 * rounding boundary. A result of exponent 32767 or more overflows to an
 * infinity, a subnormal one raises the underflow exception. CORE-MATH assumes
 * 0.499 < |rh| < 2.004 and |rl| <= 2^-47.638.
 *
 * @params
 * @table
 * @row{rh, double, [in] The upper part of the significand of the result.}
 * @row{rl, double, [in] Its lower part.}
 * @row{extra_exp, int, [in] The power of 2 of the result.}
 * @row{invert, bool, [in] True if the result is negative.}
 * @row{fail, bool *, [out] Where true goes if the rounding may be wrong, false
 *   if not.}
 * @endtable
 *
 * @return The result rounded to a long double, an infinity on overflow, or a
 * value to be replaced when fail is true.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{rm, unsigned, The rounding direction}
 * @row{th, b64u64_t, @p rh and its bits}
 * @row{tl, b64u64_t, @p rl and its bits}
 * @row{eh, long long, The exponent field of @p rh}
 * @row{el, long long, The lower 10 bits of the exponent field of @p rl}
 * @row{de, long long, The difference of the exponents}
 * @row{ml, long long, The significand of @p rl with its sign, then the bits
 *   below the 64-bit significand}
 * @row{sgnl, long long, 0 if @p rl is positive, -1 if it is negative}
 * @row{mlt, int64_t, The part of @p rl added to the 64-bit significand}
 * @row{sh, long long, The shift of the significand of @p rl}
 * @row{mh, uint64_t, The 64-bit significand of the result}
 * @row{eps, int64_t, The error bound, in units of the lower bits}
 * @row{wanted_exponent, int, The biased exponent of the result}
 * @row{shiftby, int, The shift of a result below the normal range}
 * @row{oldmh, uint64_t, @p mh before the rounding}
 * @row{v, b80u80_t, The rounded long double}
 * @row{b1, bool, True if the rounding may be wrong}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBM_POWL_X86_64_FASTPATH_ROUNDTEST_01}: If the result 2 raised
 *   to the power @p extra_exp times @p rh + @p rl, rounded in the current
 *   direction, is a normal or subnormal long double and its distance to the
 *   rounding boundary is greater than its error bound (2 raised to the power
 *   -83.287 of it), @p fastpath_roundtest() shall store false at @p fail and
 *   return it rounded, negative if @p invert is true and positive if it is not.
 *   @traced_from{SRQ_LIBM_POW_004}
 *   @traces_to{LLRQ_LIBM_POWL_X86_64_FASTPATH_ROUNDTEST_01,
 *     LLRQ_LIBM_POWL_X86_64_FASTPATH_ROUNDTEST_02,
 *     LLRQ_LIBM_POWL_X86_64_FASTPATH_ROUNDTEST_03,
 *     LLRQ_LIBM_POWL_X86_64_FASTPATH_ROUNDTEST_04,
 *     LLRQ_LIBM_POWL_X86_64_FASTPATH_ROUNDTEST_05,
 *     LLRQ_LIBM_POWL_X86_64_FASTPATH_ROUNDTEST_06,
 *     LLRQ_LIBM_POWL_X86_64_FASTPATH_ROUNDTEST_07,
 *     LLRQ_LIBM_POWL_X86_64_FASTPATH_ROUNDTEST_09,
 *     LLRQ_LIBM_POWL_X86_64_FASTPATH_ROUNDTEST_10,
 *     LLRQ_LIBM_POWL_X86_64_FASTPATH_ROUNDTEST_11,
 *     LLRQ_LIBM_POWL_X86_64_FASTPATH_ROUNDTEST_12,
 *     LLRQ_LIBM_POWL_X86_64_FASTPATH_ROUNDTEST_13,
 *     LLRQ_LIBM_POWL_X86_64_FASTPATH_ROUNDTEST_14,
 *     LLRQ_LIBM_POWL_X86_64_FASTPATH_ROUNDTEST_15,
 *     LLRQ_LIBM_POWL_X86_64_FASTPATH_ROUNDTEST_16,
 *     LLRQ_LIBM_POWL_X86_64_FASTPATH_ROUNDTEST_19}
 * - @hlrid{HLRQ_LIBM_POWL_X86_64_FASTPATH_ROUNDTEST_02}: If the distance of the
 *   result to the rounding boundary is not greater than its error bound and the
 *   result is not below half the smallest subnormal number,
 *   @p fastpath_roundtest() shall store true at @p fail.
 *   @traced_from{SRQ_LIBM_POW_004}
 *   @traces_to{LLRQ_LIBM_POWL_X86_64_FASTPATH_ROUNDTEST_01,
 *     LLRQ_LIBM_POWL_X86_64_FASTPATH_ROUNDTEST_02,
 *     LLRQ_LIBM_POWL_X86_64_FASTPATH_ROUNDTEST_03,
 *     LLRQ_LIBM_POWL_X86_64_FASTPATH_ROUNDTEST_04,
 *     LLRQ_LIBM_POWL_X86_64_FASTPATH_ROUNDTEST_05,
 *     LLRQ_LIBM_POWL_X86_64_FASTPATH_ROUNDTEST_06,
 *     LLRQ_LIBM_POWL_X86_64_FASTPATH_ROUNDTEST_07,
 *     LLRQ_LIBM_POWL_X86_64_FASTPATH_ROUNDTEST_09,
 *     LLRQ_LIBM_POWL_X86_64_FASTPATH_ROUNDTEST_10,
 *     LLRQ_LIBM_POWL_X86_64_FASTPATH_ROUNDTEST_11,
 *     LLRQ_LIBM_POWL_X86_64_FASTPATH_ROUNDTEST_12,
 *     LLRQ_LIBM_POWL_X86_64_FASTPATH_ROUNDTEST_13,
 *     LLRQ_LIBM_POWL_X86_64_FASTPATH_ROUNDTEST_14,
 *     LLRQ_LIBM_POWL_X86_64_FASTPATH_ROUNDTEST_16,
 *     LLRQ_LIBM_POWL_X86_64_FASTPATH_ROUNDTEST_19}
 * - @hlrid{HLRQ_LIBM_POWL_X86_64_FASTPATH_ROUNDTEST_03}: If the result,
 *   rounded, is greater than the largest finite long double in magnitude and
 *   its distance to the rounding boundary is greater than its error bound,
 *   @p fastpath_roundtest() shall store false at @p fail, return -infinity if
 *   @p invert is true and +infinity if it is not, and raise @p{FE_OVERFLOW}.
 *   @traced_from{SRQ_LIBM_POW_004}
 *   @traces_to{LLRQ_LIBM_POWL_X86_64_FASTPATH_ROUNDTEST_01,
 *     LLRQ_LIBM_POWL_X86_64_FASTPATH_ROUNDTEST_02,
 *     LLRQ_LIBM_POWL_X86_64_FASTPATH_ROUNDTEST_03,
 *     LLRQ_LIBM_POWL_X86_64_FASTPATH_ROUNDTEST_04,
 *     LLRQ_LIBM_POWL_X86_64_FASTPATH_ROUNDTEST_05,
 *     LLRQ_LIBM_POWL_X86_64_FASTPATH_ROUNDTEST_06,
 *     LLRQ_LIBM_POWL_X86_64_FASTPATH_ROUNDTEST_11,
 *     LLRQ_LIBM_POWL_X86_64_FASTPATH_ROUNDTEST_12,
 *     LLRQ_LIBM_POWL_X86_64_FASTPATH_ROUNDTEST_13,
 *     LLRQ_LIBM_POWL_X86_64_FASTPATH_ROUNDTEST_14,
 *     LLRQ_LIBM_POWL_X86_64_FASTPATH_ROUNDTEST_16,
 *     LLRQ_LIBM_POWL_X86_64_FASTPATH_ROUNDTEST_17}
 * - @hlrid{HLRQ_LIBM_POWL_X86_64_FASTPATH_ROUNDTEST_04}: If the result is less
 *   than half the smallest subnormal long double in magnitude,
 *   @p fastpath_roundtest() shall store false at @p fail and return 2 raised to
 *   the power -16447, negative if @p invert is true, rounded in the current
 *   direction (0 or the smallest subnormal number) with the exceptions of that
 *   rounding.
 *   @traced_from{SRQ_LIBM_POW_004}
 *   @traces_to{LLRQ_LIBM_POWL_X86_64_FASTPATH_ROUNDTEST_01,
 *     LLRQ_LIBM_POWL_X86_64_FASTPATH_ROUNDTEST_02,
 *     LLRQ_LIBM_POWL_X86_64_FASTPATH_ROUNDTEST_03,
 *     LLRQ_LIBM_POWL_X86_64_FASTPATH_ROUNDTEST_04,
 *     LLRQ_LIBM_POWL_X86_64_FASTPATH_ROUNDTEST_05,
 *     LLRQ_LIBM_POWL_X86_64_FASTPATH_ROUNDTEST_06,
 *     LLRQ_LIBM_POWL_X86_64_FASTPATH_ROUNDTEST_07,
 *     LLRQ_LIBM_POWL_X86_64_FASTPATH_ROUNDTEST_08}
 * - @hlrid{HLRQ_LIBM_POWL_X86_64_FASTPATH_ROUNDTEST_05}: If the result,
 *   rounded, is a subnormal long double and its distance to the rounding
 *   boundary is greater than its error bound, @p fastpath_roundtest() shall
 *   raise @p{FE_UNDERFLOW}.
 *   @traced_from{SRQ_LIBM_POW_004}
 *   @traces_to{LLRQ_LIBM_POWL_X86_64_FASTPATH_ROUNDTEST_01,
 *     LLRQ_LIBM_POWL_X86_64_FASTPATH_ROUNDTEST_02,
 *     LLRQ_LIBM_POWL_X86_64_FASTPATH_ROUNDTEST_03,
 *     LLRQ_LIBM_POWL_X86_64_FASTPATH_ROUNDTEST_04,
 *     LLRQ_LIBM_POWL_X86_64_FASTPATH_ROUNDTEST_05,
 *     LLRQ_LIBM_POWL_X86_64_FASTPATH_ROUNDTEST_06,
 *     LLRQ_LIBM_POWL_X86_64_FASTPATH_ROUNDTEST_07,
 *     LLRQ_LIBM_POWL_X86_64_FASTPATH_ROUNDTEST_09,
 *     LLRQ_LIBM_POWL_X86_64_FASTPATH_ROUNDTEST_10,
 *     LLRQ_LIBM_POWL_X86_64_FASTPATH_ROUNDTEST_11,
 *     LLRQ_LIBM_POWL_X86_64_FASTPATH_ROUNDTEST_12,
 *     LLRQ_LIBM_POWL_X86_64_FASTPATH_ROUNDTEST_13,
 *     LLRQ_LIBM_POWL_X86_64_FASTPATH_ROUNDTEST_14,
 *     LLRQ_LIBM_POWL_X86_64_FASTPATH_ROUNDTEST_16,
 *     LLRQ_LIBM_POWL_X86_64_FASTPATH_ROUNDTEST_18,
 *     LLRQ_LIBM_POWL_X86_64_FASTPATH_ROUNDTEST_19}
 *
 * @llr
 * - @llrid{LLRQ_LIBM_POWL_X86_64_FASTPATH_ROUNDTEST_01}:
 *   @p fastpath_roundtest() shall, in this order, call @p get_rounding_mode(),
 *   and store the result in @p rm; call @p fast_two_sum() with the arguments
 *   @p{&rh}, @p{&rl}, @p rh and @p rl; set @p{th.f} to @p rh; set @p{tl.f} to
 *   @p rl; set @p eh to @p{th.u >> 52}; set @p el to @p{(tl.u >> 52) & 0x3ff};
 *   set @p de to @p{eh - el}; set @p ml to @p{(tl.u & ~(0xfffull << 52)) |
 *   1ll << 52}; set @p sgnl to @p{-(tl.u >> 63)}; set @p ml to @p{(ml ^ sgnl) -
 *   sgnl}; set @p sh to @p{de - 11}.
 *   @traced_from{HLRQ_LIBM_POWL_X86_64_FASTPATH_ROUNDTEST_01,
 *     HLRQ_LIBM_POWL_X86_64_FASTPATH_ROUNDTEST_02,
 *     HLRQ_LIBM_POWL_X86_64_FASTPATH_ROUNDTEST_03,
 *     HLRQ_LIBM_POWL_X86_64_FASTPATH_ROUNDTEST_04,
 *     HLRQ_LIBM_POWL_X86_64_FASTPATH_ROUNDTEST_05}
 * - @llrid{LLRQ_LIBM_POWL_X86_64_FASTPATH_ROUNDTEST_02}: If @p sh is greater
 *   than 63, @p fastpath_roundtest() shall then set @p mlt to @p sgnl, and
 *   @p ml to @p sgnl if @p{sh - 64} is greater than 63 and to @p{ml >> (sh -
 *   64)} if it is not.
 *   @traced_from{HLRQ_LIBM_POWL_X86_64_FASTPATH_ROUNDTEST_01,
 *     HLRQ_LIBM_POWL_X86_64_FASTPATH_ROUNDTEST_02,
 *     HLRQ_LIBM_POWL_X86_64_FASTPATH_ROUNDTEST_03,
 *     HLRQ_LIBM_POWL_X86_64_FASTPATH_ROUNDTEST_04,
 *     HLRQ_LIBM_POWL_X86_64_FASTPATH_ROUNDTEST_05}
 * - @llrid{LLRQ_LIBM_POWL_X86_64_FASTPATH_ROUNDTEST_03}: If @p sh is not
 *   greater than 63, @p fastpath_roundtest() shall then set @p mlt to
 *   @p{ml >> sh} and @p ml to @p{(uint64_t)ml << (64 - sh)}.
 *   @traced_from{HLRQ_LIBM_POWL_X86_64_FASTPATH_ROUNDTEST_01,
 *     HLRQ_LIBM_POWL_X86_64_FASTPATH_ROUNDTEST_02,
 *     HLRQ_LIBM_POWL_X86_64_FASTPATH_ROUNDTEST_03,
 *     HLRQ_LIBM_POWL_X86_64_FASTPATH_ROUNDTEST_04,
 *     HLRQ_LIBM_POWL_X86_64_FASTPATH_ROUNDTEST_05}
 * - @llrid{LLRQ_LIBM_POWL_X86_64_FASTPATH_ROUNDTEST_04}:
 *   @p fastpath_roundtest() shall then set @p mh to @p{((th.u << 11) |
 *   1ull << 63) + mlt}.
 *   @traced_from{HLRQ_LIBM_POWL_X86_64_FASTPATH_ROUNDTEST_01,
 *     HLRQ_LIBM_POWL_X86_64_FASTPATH_ROUNDTEST_02,
 *     HLRQ_LIBM_POWL_X86_64_FASTPATH_ROUNDTEST_03,
 *     HLRQ_LIBM_POWL_X86_64_FASTPATH_ROUNDTEST_04,
 *     HLRQ_LIBM_POWL_X86_64_FASTPATH_ROUNDTEST_05}
 * - @llrid{LLRQ_LIBM_POWL_X86_64_FASTPATH_ROUNDTEST_05}: If and only if
 *   @p{mh >> 63} is then 0, @p fastpath_roundtest() shall set @p mh to @p{mh <<
 *   1 | (uint64_t)ml >> 63}, @p ml to @p{(uint64_t)ml << 1} and @p extra_exp to
 *   @p{extra_exp - 1}.
 *   @traced_from{HLRQ_LIBM_POWL_X86_64_FASTPATH_ROUNDTEST_01,
 *     HLRQ_LIBM_POWL_X86_64_FASTPATH_ROUNDTEST_02,
 *     HLRQ_LIBM_POWL_X86_64_FASTPATH_ROUNDTEST_03,
 *     HLRQ_LIBM_POWL_X86_64_FASTPATH_ROUNDTEST_04,
 *     HLRQ_LIBM_POWL_X86_64_FASTPATH_ROUNDTEST_05}
 * - @llrid{LLRQ_LIBM_POWL_X86_64_FASTPATH_ROUNDTEST_06}:
 *   @p fastpath_roundtest() shall then set @p eps to @p{(mh >> (83 - 64))} and
 *   @p wanted_exponent to @p{extra_exp + 0x3c00 + eh}.
 *   @traced_from{HLRQ_LIBM_POWL_X86_64_FASTPATH_ROUNDTEST_01,
 *     HLRQ_LIBM_POWL_X86_64_FASTPATH_ROUNDTEST_02,
 *     HLRQ_LIBM_POWL_X86_64_FASTPATH_ROUNDTEST_03,
 *     HLRQ_LIBM_POWL_X86_64_FASTPATH_ROUNDTEST_04,
 *     HLRQ_LIBM_POWL_X86_64_FASTPATH_ROUNDTEST_05}
 * - @llrid{LLRQ_LIBM_POWL_X86_64_FASTPATH_ROUNDTEST_07}: If @p wanted_exponent
 *   is not greater than 0, @p fastpath_roundtest() shall then set @p shiftby to
 *   @p{1 - wanted_exponent}, and, if @p shiftby is at least 64, @p ml to
 *   @p{mh >> (shiftby - 64)}, @p mh to 0 and @p eps to 1.
 *   @traced_from{HLRQ_LIBM_POWL_X86_64_FASTPATH_ROUNDTEST_01,
 *     HLRQ_LIBM_POWL_X86_64_FASTPATH_ROUNDTEST_02,
 *     HLRQ_LIBM_POWL_X86_64_FASTPATH_ROUNDTEST_04,
 *     HLRQ_LIBM_POWL_X86_64_FASTPATH_ROUNDTEST_05}
 * - @llrid{LLRQ_LIBM_POWL_X86_64_FASTPATH_ROUNDTEST_08}: If @p wanted_exponent
 *   is not greater than 0 and @p shiftby is greater than 65,
 *   @p fastpath_roundtest() shall then store false at @p fail and return
 *   @p{-0x1p-16445L * .25L} if @p invert is true and @p{0x1p-16445L * 0.25L} if
 *   it is not.
 *   @traced_from{HLRQ_LIBM_POWL_X86_64_FASTPATH_ROUNDTEST_04}
 * - @llrid{LLRQ_LIBM_POWL_X86_64_FASTPATH_ROUNDTEST_09}: If @p wanted_exponent
 *   is not greater than 0 and @p shiftby is less than 64,
 *   @p fastpath_roundtest() shall then set @p ml to @p{((uint64_t)ml >>
 *   shiftby) | (mh << (64 - shiftby))}, @p mh to @p{mh >> shiftby} and @p eps
 *   to @p{(eps >> shiftby) + 1}.
 *   @traced_from{HLRQ_LIBM_POWL_X86_64_FASTPATH_ROUNDTEST_01,
 *     HLRQ_LIBM_POWL_X86_64_FASTPATH_ROUNDTEST_02,
 *     HLRQ_LIBM_POWL_X86_64_FASTPATH_ROUNDTEST_05}
 * - @llrid{LLRQ_LIBM_POWL_X86_64_FASTPATH_ROUNDTEST_10}: If @p wanted_exponent
 *   is not greater than 0 and @p shiftby is not greater than 65,
 *   @p fastpath_roundtest() shall then set @p wanted_exponent to 0.
 *   @traced_from{HLRQ_LIBM_POWL_X86_64_FASTPATH_ROUNDTEST_01,
 *     HLRQ_LIBM_POWL_X86_64_FASTPATH_ROUNDTEST_02,
 *     HLRQ_LIBM_POWL_X86_64_FASTPATH_ROUNDTEST_05}
 * - @llrid{LLRQ_LIBM_POWL_X86_64_FASTPATH_ROUNDTEST_11}: If @p wanted_exponent
 *   is greater than 0, or @p wanted_exponent is not greater than 0 and
 *   @p shiftby is not greater than 65, @p fastpath_roundtest() shall then set
 *   @p oldmh to @p mh.
 *   @traced_from{HLRQ_LIBM_POWL_X86_64_FASTPATH_ROUNDTEST_01,
 *     HLRQ_LIBM_POWL_X86_64_FASTPATH_ROUNDTEST_02,
 *     HLRQ_LIBM_POWL_X86_64_FASTPATH_ROUNDTEST_03,
 *     HLRQ_LIBM_POWL_X86_64_FASTPATH_ROUNDTEST_05}
 * - @llrid{LLRQ_LIBM_POWL_X86_64_FASTPATH_ROUNDTEST_12}: If, in the case of LLR
 *   11, @p rm is @p{FE_TONEAREST}, @p fastpath_roundtest() shall then set @p mh
 *   to @p{mh + ((uint64_t)ml >> 63)}, @p ml to @p{(uint64_t)ml << 1} and @p eps
 *   to @p{eps << 1}.
 *   @traced_from{HLRQ_LIBM_POWL_X86_64_FASTPATH_ROUNDTEST_01,
 *     HLRQ_LIBM_POWL_X86_64_FASTPATH_ROUNDTEST_02,
 *     HLRQ_LIBM_POWL_X86_64_FASTPATH_ROUNDTEST_03,
 *     HLRQ_LIBM_POWL_X86_64_FASTPATH_ROUNDTEST_05}
 * - @llrid{LLRQ_LIBM_POWL_X86_64_FASTPATH_ROUNDTEST_13}: If, in the case of LLR
 *   11, @p rm is not @p{FE_TONEAREST}, and either @p rm is @p{FE_UPWARD} and
 *   @p invert is false, or @p rm is @p{FE_DOWNWARD} and @p invert is true,
 *   @p fastpath_roundtest() shall then set @p mh to @p{mh + 1}.
 *   @traced_from{HLRQ_LIBM_POWL_X86_64_FASTPATH_ROUNDTEST_01,
 *     HLRQ_LIBM_POWL_X86_64_FASTPATH_ROUNDTEST_02,
 *     HLRQ_LIBM_POWL_X86_64_FASTPATH_ROUNDTEST_03,
 *     HLRQ_LIBM_POWL_X86_64_FASTPATH_ROUNDTEST_05}
 * - @llrid{LLRQ_LIBM_POWL_X86_64_FASTPATH_ROUNDTEST_14}: If and only if, in the
 *   case of LLR 11, @p mh is then less than @p oldmh (the rounding carried out
 *   of @p mh), @p fastpath_roundtest() shall set @p ml to @p{ml / 2}, @p eps to
 *   @p{eps >> 1}, @p mh to @p{(uint64_t) 1 << 63} and @p wanted_exponent to
 *   @p{wanted_exponent + 1}.
 *   @traced_from{HLRQ_LIBM_POWL_X86_64_FASTPATH_ROUNDTEST_01,
 *     HLRQ_LIBM_POWL_X86_64_FASTPATH_ROUNDTEST_02,
 *     HLRQ_LIBM_POWL_X86_64_FASTPATH_ROUNDTEST_03,
 *     HLRQ_LIBM_POWL_X86_64_FASTPATH_ROUNDTEST_05}
 * - @llrid{LLRQ_LIBM_POWL_X86_64_FASTPATH_ROUNDTEST_15}: If and only if, in the
 *   case of LLR 11, @p{mh >> 63} is then not 0 and @p wanted_exponent is 0 (a
 *   subnormal result rounded up to the smallest normal number),
 *   @p fastpath_roundtest() shall set @p wanted_exponent to 1.
 *   @traced_from{HLRQ_LIBM_POWL_X86_64_FASTPATH_ROUNDTEST_01}
 * - @llrid{LLRQ_LIBM_POWL_X86_64_FASTPATH_ROUNDTEST_16}: In the case of LLR 11,
 *   @p fastpath_roundtest() shall then set @p{v.m} to @p mh, @p{v.e} to
 *   @p wanted_exponent plus @p{1 << 15} if @p invert is true and plus 0 if it
 *   is not, @p b1 to true if @p{(uint64_t)ml + eps} is not greater than
 *   @p{(uint64_t)(2 * eps)} and to false if it is, and @p{*fail} to @p b1.
 *   @traced_from{HLRQ_LIBM_POWL_X86_64_FASTPATH_ROUNDTEST_01,
 *     HLRQ_LIBM_POWL_X86_64_FASTPATH_ROUNDTEST_02,
 *     HLRQ_LIBM_POWL_X86_64_FASTPATH_ROUNDTEST_03,
 *     HLRQ_LIBM_POWL_X86_64_FASTPATH_ROUNDTEST_05}
 * - @llrid{LLRQ_LIBM_POWL_X86_64_FASTPATH_ROUNDTEST_17}: If, in the case of LLR
 *   11, @p wanted_exponent is then at least 32767 and @p{*fail} is false,
 *   @p fastpath_roundtest() shall return @p{-0x1p16383L - 0x1p16383L} if
 *   @p invert is true and @p{0x1p16383L + 0x1p16383L} if it is not.
 *   @traced_from{HLRQ_LIBM_POWL_X86_64_FASTPATH_ROUNDTEST_03}
 * - @llrid{LLRQ_LIBM_POWL_X86_64_FASTPATH_ROUNDTEST_18}: If and only if, in the
 *   case of LLR 11, @p wanted_exponent is then 0 and @p{*fail} is false,
 *   @p fastpath_roundtest() shall call @p feraiseexcept() once with
 *   @p{FE_UNDERFLOW}.
 *   @traced_from{HLRQ_LIBM_POWL_X86_64_FASTPATH_ROUNDTEST_05}
 * - @llrid{LLRQ_LIBM_POWL_X86_64_FASTPATH_ROUNDTEST_19}: If, in the case of LLR
 *   11, @p wanted_exponent is less than 32767 or @p{*fail} is true,
 *   @p fastpath_roundtest() shall return @p{v.f}.
 *   @traced_from{HLRQ_LIBM_POWL_X86_64_FASTPATH_ROUNDTEST_01,
 *     HLRQ_LIBM_POWL_X86_64_FASTPATH_ROUNDTEST_02,
 *     HLRQ_LIBM_POWL_X86_64_FASTPATH_ROUNDTEST_05}
 *
 * @design
 * 1. Call @p get_rounding_mode(), and store the result in @p rm.
 *    @llrref{LLRQ_LIBM_POWL_X86_64_FASTPATH_ROUNDTEST_01}
 * 2. Call @p fast_two_sum() with the arguments @p{&rh}, @p{&rl}, @p rh and
 *    @p rl. @llrref{LLRQ_LIBM_POWL_X86_64_FASTPATH_ROUNDTEST_01}
 * 3. Set @p{th.f} to @p rh.
 *    @llrref{LLRQ_LIBM_POWL_X86_64_FASTPATH_ROUNDTEST_01}
 * 4. Set @p{tl.f} to @p rl.
 *    @llrref{LLRQ_LIBM_POWL_X86_64_FASTPATH_ROUNDTEST_01}
 * 5. Set @p eh to @p{th.u >> 52}.
 *    @llrref{LLRQ_LIBM_POWL_X86_64_FASTPATH_ROUNDTEST_01}
 * 6. Set @p el to @p{(tl.u >> 52) & 0x3ff}.
 *    @llrref{LLRQ_LIBM_POWL_X86_64_FASTPATH_ROUNDTEST_01}
 * 7. Set @p de to @p{eh - el}.
 *    @llrref{LLRQ_LIBM_POWL_X86_64_FASTPATH_ROUNDTEST_01}
 * 8. Set @p ml to @p{(tl.u & ~(0xfffull << 52)) | 1ll << 52}.
 *    @llrref{LLRQ_LIBM_POWL_X86_64_FASTPATH_ROUNDTEST_01}
 * 9. Set @p sgnl to @p{-(tl.u >> 63)}.
 *    @llrref{LLRQ_LIBM_POWL_X86_64_FASTPATH_ROUNDTEST_01}
 * 10. Set @p ml to @p{(ml ^ sgnl) - sgnl}.
 *     @llrref{LLRQ_LIBM_POWL_X86_64_FASTPATH_ROUNDTEST_01}
 * 11. Set @p sh to @p{de - 11}.
 *     @llrref{LLRQ_LIBM_POWL_X86_64_FASTPATH_ROUNDTEST_01}
 * 12. If @p sh is greater than @p 63:
 *     @llrref{LLRQ_LIBM_POWL_X86_64_FASTPATH_ROUNDTEST_02}
 *     1. Set @p mlt to @p sgnl.
 *     2. If @p{sh - 64} is greater than @p 63:
 *        1. Set @p ml to @p sgnl.
 *     3. Otherwise:
 *        1. Set @p ml to @p{ml >> (sh - 64)}.
 * 13. Otherwise: @llrref{LLRQ_LIBM_POWL_X86_64_FASTPATH_ROUNDTEST_03}
 *     1. Set @p mlt to @p{ml >> sh}.
 *     2. Set @p ml to @p{(uint64_t)ml << (64 - sh)}.
 * 14. Set @p mh to @p{((th.u << 11) | 1ull << 63)}.
 *     @llrref{LLRQ_LIBM_POWL_X86_64_FASTPATH_ROUNDTEST_04}
 * 15. Set @p mh to @p{mh + mlt}.
 *     @llrref{LLRQ_LIBM_POWL_X86_64_FASTPATH_ROUNDTEST_04}
 * 16. If @p{mh >> 63} is equal to @p 0:
 *     @llrref{LLRQ_LIBM_POWL_X86_64_FASTPATH_ROUNDTEST_05}
 *     1. Set @p mh to @p{mh << 1 | (uint64_t)ml >> 63}.
 *     2. Set @p ml to @p{(uint64_t)ml << 1}.
 *     3. Set @p extra_exp to @p{extra_exp - 1}.
 * 17. Set @p eps to @p{(mh >> (83 - 64))}.
 *     @llrref{LLRQ_LIBM_POWL_X86_64_FASTPATH_ROUNDTEST_06}
 * 18. Set @p wanted_exponent to @p{extra_exp + 0x3c00 + eh}.
 *     @llrref{LLRQ_LIBM_POWL_X86_64_FASTPATH_ROUNDTEST_06}
 * 19. If @p wanted_exponent is less than or equal to @p 0:
 *     @llrref{LLRQ_LIBM_POWL_X86_64_FASTPATH_ROUNDTEST_07},
 *     @llrref{LLRQ_LIBM_POWL_X86_64_FASTPATH_ROUNDTEST_08},
 *     @llrref{LLRQ_LIBM_POWL_X86_64_FASTPATH_ROUNDTEST_09},
 *     @llrref{LLRQ_LIBM_POWL_X86_64_FASTPATH_ROUNDTEST_10}
 *     1. Set @p shiftby to @p{1 - wanted_exponent}.
 *        @llrref{LLRQ_LIBM_POWL_X86_64_FASTPATH_ROUNDTEST_07}
 *     2. If @p shiftby is greater than or equal to @p 64:
 *        @llrref{LLRQ_LIBM_POWL_X86_64_FASTPATH_ROUNDTEST_07},
 *        @llrref{LLRQ_LIBM_POWL_X86_64_FASTPATH_ROUNDTEST_08}
 *        1. Set @p ml to @p{mh >> (shiftby - 64)}.
 *           @llrref{LLRQ_LIBM_POWL_X86_64_FASTPATH_ROUNDTEST_07}
 *        2. Set @p mh to @p 0.
 *           @llrref{LLRQ_LIBM_POWL_X86_64_FASTPATH_ROUNDTEST_07}
 *        3. Set @p eps to @p 1.
 *           @llrref{LLRQ_LIBM_POWL_X86_64_FASTPATH_ROUNDTEST_07}
 *        4. If @p shiftby is greater than @p 65:
 *           @llrref{LLRQ_LIBM_POWL_X86_64_FASTPATH_ROUNDTEST_08}
 *           1. Set @p{*fail} to @p false.
 *           2. If @p invert is true:
 *              1. Return @p{-0x1p-16445L * .25L}.
 *           3. Otherwise:
 *              1. Return @p{0x1p-16445L * 0.25L}.
 *     3. Otherwise: @llrref{LLRQ_LIBM_POWL_X86_64_FASTPATH_ROUNDTEST_09}
 *        1. Set @p ml to @p{(uint64_t)ml >> shiftby}.
 *        2. Set @p ml to @p{ml | mh << (64 - shiftby)}.
 *        3. Set @p mh to @p{mh >> shiftby}.
 *        4. Set @p eps to @p{eps >> shiftby}.
 *        5. Set @p eps to @p{eps + 1}.
 *     4. Set @p wanted_exponent to @p 0.
 *        @llrref{LLRQ_LIBM_POWL_X86_64_FASTPATH_ROUNDTEST_10}
 * 20. Set @p oldmh to @p mh.
 *     @llrref{LLRQ_LIBM_POWL_X86_64_FASTPATH_ROUNDTEST_11}
 * 21. If @p rm is equal to @p{FE_TONEAREST}:
 *     @llrref{LLRQ_LIBM_POWL_X86_64_FASTPATH_ROUNDTEST_12}
 *     1. Set @p mh to @p{mh + ((uint64_t)ml >> 63)}.
 *     2. Set @p ml to @p{(uint64_t)ml << 1}.
 *     3. Set @p eps to @p{eps << 1}.
 * 22. Otherwise, if @p rm is equal to @p{FE_UPWARD} and @p invert is false, or
 *     @p rm is equal to @p{FE_DOWNWARD} and @p invert is true:
 *     @llrref{LLRQ_LIBM_POWL_X86_64_FASTPATH_ROUNDTEST_13}
 *     1. Set @p mh to @p{mh + 1}.
 * 23. If @p mh is less than @p oldmh:
 *     @llrref{LLRQ_LIBM_POWL_X86_64_FASTPATH_ROUNDTEST_14}
 *     1. Set @p ml to @p{ml / 2}.
 *     2. Set @p eps to @p{eps >> 1}.
 *     3. Set @p mh to @p{(uint64_t) 1 << 63}.
 *     4. Set @p wanted_exponent to @p{wanted_exponent + 1}.
 * 24. If @p{mh >> 63} is not equal to @p 0 and @p wanted_exponent is equal to
 *     @p 0: @llrref{LLRQ_LIBM_POWL_X86_64_FASTPATH_ROUNDTEST_15}
 *     1. Set @p wanted_exponent to @p 1.
 * 25. Set @p{v.m} to @p mh.
 *     @llrref{LLRQ_LIBM_POWL_X86_64_FASTPATH_ROUNDTEST_16}
 * 26. Set @p{v.e} to @p wanted_exponent.
 *     @llrref{LLRQ_LIBM_POWL_X86_64_FASTPATH_ROUNDTEST_16}
 * 27. If @p invert is true:
 *     @llrref{LLRQ_LIBM_POWL_X86_64_FASTPATH_ROUNDTEST_16}
 *     1. Set @p{v.e} to @p{v.e + (1 << 15)}.
 * 28. Set @p b1 to @p true if @p{(uint64_t)ml + eps} is less than or equal to
 *     @p{(uint64_t)(2 * eps)}, and to @p false if it is not.
 *     @llrref{LLRQ_LIBM_POWL_X86_64_FASTPATH_ROUNDTEST_16}
 * 29. Set @p{*fail} to @p b1.
 *     @llrref{LLRQ_LIBM_POWL_X86_64_FASTPATH_ROUNDTEST_16}
 * 30. If @p wanted_exponent is greater than or equal to @p 32767 and @p{*fail}
 *     is false: @llrref{LLRQ_LIBM_POWL_X86_64_FASTPATH_ROUNDTEST_17}
 *     1. If @p invert is true:
 *        1. Return @p{-0x1p16383L - 0x1p16383L}.
 *     2. Otherwise:
 *        1. Return @p{0x1p16383L + 0x1p16383L}.
 * 31. If @p wanted_exponent is equal to @p 0 and @p{*fail} is false:
 *     @llrref{LLRQ_LIBM_POWL_X86_64_FASTPATH_ROUNDTEST_18}
 *     1. Call @p feraiseexcept() with the argument @p{FE_UNDERFLOW}.
 * 32. Return @p{v.f}. @llrref{LLRQ_LIBM_POWL_X86_64_FASTPATH_ROUNDTEST_19}
 *
 * @calls
 * - get_rounding_mode()
 * - fast_two_sum()
 * - feraiseexcept()
 */
static
long double fastpath_roundtest(double rh, double rl, int extra_exp,
                               bool invert, bool* fail) {
	unsigned rm = get_rounding_mode();
	// The fast_two_sum precondition is satisfied
	fast_two_sum(&rh, &rl, rh, rl);

	b64u64_t th = {.f = rh}, tl = {.f = rl};
	long long eh = th.u >> 52, el = (tl.u >> 52) & 0x3ff, de = eh - el;
	// the high part is always positive, the low part can be positive or
	// negative
	// represent the mantissa of the low part in two's complement format
	long long ml = (tl.u & ~(0xfffull << 52)) | 1ll << 52,
	    sgnl = -(tl.u >> 63);
	ml = (ml ^ sgnl) - sgnl;
	int64_t mlt;
	long long sh = de - 11;
	if(__builtin_expect(sh > 63,0)){
		mlt = sgnl;
		if(__builtin_expect(sh - 64 > 63,0)) {
			ml = sgnl;
		} else {
			ml >>= sh - 64;
		}
	} else {
		mlt = ml >> sh;
		ml = (uint64_t)ml << (64 - sh);
	}

	// construct the mantissa of the long double number
	uint64_t mh = ((th.u << 11) | 1ull << 63);

	mh += mlt;
	if(__builtin_expect(!(mh >> 63),0)){ // the low part is negative and
	                                   // can unset the msb so shift the
	                                   // number back
		mh = mh << 1 | (uint64_t)ml >> 63;
		ml = (uint64_t)ml << 1;
		extra_exp--;
	}
	int64_t eps = (mh >> (83 - 64));
	// 83 comes from |eps| < 2^-83.287 and the fast_two_sum's error

	int wanted_exponent = extra_exp + 0x3c00 + eh;

	if(__builtin_expect(wanted_exponent <= 0, 0)) { // underflow case
		int shiftby = 1 - wanted_exponent;

		if(__builtin_expect(shiftby >= 64, 0)) {	
			ml = mh >> (shiftby - 64); mh = 0; eps = 1;
			if(__builtin_expect(shiftby > 65, 0)) {
				*fail = false;
				if(invert) {
					return -0x1p-16445L * .25L;
				} else {
					return 0x1p-16445L * 0.25L;
				}
			}
			// This overestimates epsilon, which is safe
		} else {
			ml = (uint64_t)ml >> shiftby;
			ml |= mh << (64 - shiftby);
			mh >>= shiftby;
			eps >>= shiftby;
			eps += 1;
		}
		wanted_exponent = 0;
	}

	uint64_t oldmh = mh; // For overflow detection
	if(rm == FE_TONEAREST){ // round to nearest
		mh += (uint64_t)ml >> 63; // add the round bit
		ml = (uint64_t)ml << 1;
                eps <<= 1;
		/* Multiplying ml by 2 we discard the round bit,
		   thus the rounding test will fail even if we are
		   near an exact value. The reason is that when x^y
		   is exact, we should reset the inexact flag. Since
		   testing whether x^y is exact is expensive, we delegate
		   this case to the accurate path. Thus we sacrifice
		   x^y exact to make the average case faster. */
	} else if((rm == FE_UPWARD && !invert) ||
	    (rm == FE_DOWNWARD && invert)) {
		mh += 1;
		// This is as if ml had a trailing 1.
		// We are not precise up to an LSB of ml anyway.
	}

	// This branch can only be taken if wanted_exponent != 0
	// Else we simply cannot have an overflow
	if(__builtin_expect(mh < oldmh, 0)) {
		ml = ml / 2; // Signed semantics matter
		eps >>= 1;
		mh = (uint64_t) 1 << 63;
		wanted_exponent++;
	}

	// We had a denormal but rounding made it into the smallest normal
	if(__builtin_expect((mh >> 63) && !wanted_exponent, 0)) {
		wanted_exponent = 1;
	}

	b80u80_t v;
	v.m = mh; // mantissa
	v.e = wanted_exponent; // exponent
	if(__builtin_expect(invert, 0)) {v.e += (1 << 15);}
	bool b1 = (uint64_t)ml + eps <= (uint64_t)(2 * eps);
	*fail = b1;

	// Denormals *inside* the computation don't seem to be a problem
	// given the error analysis (we used absolute bounds mostly)

	// Infinity output case, when we know we won't take the accurate path
	if(__builtin_expect(wanted_exponent >= 32767 && !*fail, 0)) {
		if(invert) {
			return -0x1p16383L - 0x1p16383L;
		} else {
			return 0x1p16383L + 0x1p16383L;
		}
	}

	// inexact underflow case
	if (__builtin_expect (wanted_exponent == 0 && !*fail, 0)) {
	  feraiseexcept (FE_UNDERFLOW);
	}

	return v.f;
}

/**
 * @funcname q_logpoly
 *
 * @description
 * Computes log2(1 + x) for the qint64_t number at x, |x| < 2^-11.999 fitting in
 * 128 bits, as a qint64_t number at r (CORE-MATH): a polynomial of degree 19 in
 * x with the coefficients P[0] to P[18] (P[18] being 1/ln 2), evaluated by
 * Horner's scheme, the first terms with the upper words only (mul_qint_11(),
 * then add_qint_22() and mul_qint_22() for P[1] to P[7]) and the others on 256
 * bits (add_qint() and mul_qint()); the error is at most 2^-249.997 of the
 * result (CORE-MATH's analyze_logpoly()).
 *
 * @params
 * @table
 * @row{r, qint64_t *, [out] Where the result goes.}
 * @row{x, const qint64_t *, [in] The argument.}
 * @endtable
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{P, static const qint64_t[19], The coefficients of the polynomial, the
 *   highest degree first}
 * @row{i, int, The index of the coefficient (one in each loop)}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBM_POWL_X86_64_Q_LOGPOLY_01}: If the magnitude of the number
 *   at @p x is less than 2 raised to the power -11.999 and its significand fits
 *   in 128 bits, @p q_logpoly() shall store at @p r the base 2 logarithm of 1
 *   plus it, within 2 raised to the power -249.997 of its magnitude.
 *   @traced_from{SRQ_LIBM_POW_004}
 *   @traces_to{LLRQ_LIBM_POWL_X86_64_Q_LOGPOLY_01,
 *     LLRQ_LIBM_POWL_X86_64_Q_LOGPOLY_02, LLRQ_LIBM_POWL_X86_64_Q_LOGPOLY_03}
 *
 * @llr
 * - @llrid{LLRQ_LIBM_POWL_X86_64_Q_LOGPOLY_01}: @p q_logpoly() shall call
 *   @p mul_qint_11() once with @p r, @p x and @p{&P[0]}.
 *   @traced_from{HLRQ_LIBM_POWL_X86_64_Q_LOGPOLY_01}
 * - @llrid{LLRQ_LIBM_POWL_X86_64_Q_LOGPOLY_02}: @p q_logpoly() shall then, for
 *   @p i from 1 to 7, call @p add_qint_22() once with @p r, @p{&P[i]} and @p r,
 *   and then @p mul_qint_22() once with @p r, @p r and @p x.
 *   @traced_from{HLRQ_LIBM_POWL_X86_64_Q_LOGPOLY_01}
 * - @llrid{LLRQ_LIBM_POWL_X86_64_Q_LOGPOLY_03}: @p q_logpoly() shall then, for
 *   @p i from 8 to 18, call @p add_qint() once with @p r, @p{&P[i]} and @p r,
 *   and then @p mul_qint() once with @p r, @p r and @p x.
 *   @traced_from{HLRQ_LIBM_POWL_X86_64_Q_LOGPOLY_01}
 *
 * @design
 * 1. Call @p mul_qint_11() with the arguments @p r, @p x and @p{&P[0]}.
 *    @llrref{LLRQ_LIBM_POWL_X86_64_Q_LOGPOLY_01}
 * 2. Set @p i to @p 1; then while @p i is less than or equal to @p 7, repeat
 *    (after each pass: increment @p i):
 *    @llrref{LLRQ_LIBM_POWL_X86_64_Q_LOGPOLY_02}
 *    1. Call @p add_qint_22() with the arguments @p r, @p{&P[i]} and @p r.
 *    2. Call @p mul_qint_22() with the arguments @p r, @p r and @p x.
 * 3. Set @p i to @p 8; then while @p i is less than or equal to @p 18, repeat
 *    (after each pass: increment @p i):
 *    @llrref{LLRQ_LIBM_POWL_X86_64_Q_LOGPOLY_03}
 *    1. Call @p add_qint() with the arguments @p r, @p{&P[i]} and @p r.
 *    2. Call @p mul_qint() with the arguments @p r, @p r and @p x.
 *
 * @calls
 * - mul_qint_11()
 * - add_qint_22()
 * - mul_qint_22()
 * - add_qint()
 * - mul_qint()
 */
inline static
void q_logpoly(qint64_t* r, const qint64_t* x) {
	/* We use a naïve Horner scheme as a placeholder,
	   can most definitely be improved.
	   Coefficients for log2(1 + x)/x
	   Minimax polynomial of degree 18 from accurate_log2.sollya,
	   with maximal relative error < 2^-250.299.
	*/
	static const qint64_t P[19] = {
		/* degree 18 */
		{.hh = 0x9b81e344cc4acd3f, .hl = 0x0, .lh = 0x0, .ll = 0x0,
		    .ex = -4, .sgn = 0x0},
		/* degree 17 */
		{.hh = 0xa4258caa93661016, .hl = 0x0, .lh = 0x0, .ll = 0x0,
		    .ex = -4, .sgn = 0x1},
		/* degree 16 */
		{.hh = 0xadcd64dba1f4c039, .hl = 0x2cdde110238be8d8, .lh = 0x0,
		    .ll = 0x0, .ex = -4, .sgn = 0x0},
		/* degree 15 */
		{.hh = 0xb8aa3b295c127161, .hl = 0xfba1b1615d052d58, .lh = 0x0,
		    .ll = 0x0, .ex = -4, .sgn = 0x1},
		/* degree 14 */
		{.hh = 0xc4f9d8b4a67fefb7, .hl = 0x3425410828a24674, .lh = 0x0,
		    .ll = 0x0, .ex = -4, .sgn = 0x0},
		/* degree 13 */
		{.hh = 0xd30bb153d6f6c9fb, .hl = 0x28e9fdc71f70e43e, .lh = 0x0,
		    .ll = 0x0, .ex = -4, .sgn = 0x1},
		/* degree 12 */
		{.hh = 0xe347ab4698bb00e7, .hl = 0x11e274b19fcf82ca, .lh = 0x0,
		    .ll = 0x0, .ex = -4, .sgn = 0x0},
		/* degree 11 */
		{.hh = 0xf6384ee1d01feba4, .hl = 0xfe0aa911f62b593b, .lh = 0x0,
		    .ll = 0x0, .ex = -4, .sgn = 0x1},
		/* degree 10 */
		{.hh = 0x864d424ca0116942, .hl = 0xb91d166906a0e72e, .lh =
		    0xfbc828ff26a1984a, .ll = 0x4e591874ecaec24e, .ex = -3,
		    .sgn = 0x0},
		/* degree 9 */
		{.hh = 0x93bb62877cdff3c9, .hl = 0x653998a6ba7dcc66, .lh =
		    0x16bdfd507a428b04, .ll = 0x41d10daaa8adc41c, .ex = -3,
		    .sgn = 0x1},
		/* degree 8 */
		{.hh = 0xa42589ebe01547c3, .hl = 0x54071b63eba83796, .lh =
		    0x2686f8891574e5f5, .ll = 0x4a2c567591c942f9, .ex = -3,
		    .sgn = 0x0},
		/* degree 7 */
		{.hh = 0xb8aa3b295c17f0bb, .hl = 0xbe87fed0691d3e88, .lh =
		    0xeb574d0da8d33458, .ll = 0x9fa51eba24fafe8, .ex = -3,
		    .sgn = 0x1},
		/* degree 6 */
		{.hh = 0xd30bb153d6f6c9fb, .hl = 0x22e490ee2efcd9c1, .lh =
		    0xcf6430a218437c7, .ll = 0x94f364a4987e6e8, .ex = -3, .sgn =
		    0x0},
 		/* degree 5 */
 		{.hh = 0xf6384ee1d01feba4, .hl = 0xfe0aa915e17c5361, .lh =
 		    0x39c9f8e1273cd88d, .ll = 0x96a06e6ed417ed99, .ex = -3,
 		    .sgn = 0x1},
		/* degree 4 */
		{.hh = 0x93bb62877cdff3c9, .hl = 0x653998a6ba7dcba0, .lh =
		    0xbc45fbba4abaaead, .ll = 0x3dee003a9576c9a2, .ex = -2,
		    .sgn = 0x0},
		/* degree 3 */
		{.hh = 0xb8aa3b295c17f0bb, .hl = 0xbe87fed0691d3e88, .lh =
		    0xeb577aa8dd695a58, .ll = 0x8afb83221b9653eb, .ex = -2,
		    .sgn = 0x1},
		/* degree 2 */
		{.hh = 0xf6384ee1d01feba4, .hl = 0xfe0aa915e17c5361, .lh =
		    0x39c9f8e127372320, .ll = 0xb986c890fa1e97e5, .ex = -2,
		    .sgn = 0x0},
		/* degree 1 */
		{.hh = 0xb8aa3b295c17f0bb, .hl = 0xbe87fed0691d3e88, .lh =
		    0xeb577aa8dd695a58, .ll = 0x8b25166cd1fa0378, .ex = -1,
		    .sgn = 0x1},
		/* degree 0 */
		{.hh = 0xb8aa3b295c17f0bb, .hl = 0xbe87fed0691d3e88, .lh =
		    0xeb577aa8dd695a58, .ll = 0x8b25166cd1a13248, .ex = 0,
		    .sgn = 0x0},
	};

	mul_qint_11(r, x, &P[0]); // Relative error ~2^-64 here is fine
	/* mul_qint_11 is exact when its inputs have only one limb, but here x
	might have
	   up to 75 bits, thus the relative error is < 2^-63 */

	for(int i = 1; i <= 7; i++) {
		add_qint_22(r, &P[i], r);
		mul_qint_22(r, r, x);
	}

	for(int i = 8; i <= 18; i++) {
			add_qint(r, &P[i], r);
			mul_qint(r, r, x);
	}
}

/**
 * @funcname q_log2pow
 *
 * @description
 * Computes y*log2|x|, for the accurate path of powl(), as a qint64_t number at
 * r (CORE-MATH), as compute_log2pow() does but on 256 bits: x = 2^e * m (a
 * subnormal x normalized first), m reduced by the entries r1 and r2 of the
 * tables coarse and fine, -log2(r1) and -log2(r2) taken from the 256-bit tables
 * acc_coarsetbl and acc_finetbl and added to e, log2(1 + (m*r1*r2 - 1)) from
 * q_logpoly(), and the sum multiplied by y. For a nonzero x (negative only with
 * an integer y) and 2^-80 <= |y| < 2^78, the error is at most 2^-249.064 of the
 * result (CORE-MATH).
 *
 * @params
 * @table
 * @row{r, qint64_t *, [out] Where the result goes.}
 * @row{x, long double, [in] The base, nonzero and finite.}
 * @row{y, long double, [in] The exponent.}
 * @endtable
 *
 * @globals
 * @table
 * @row{coarse, const lut_t[128], The first reduction of the logarithm}
 * @row{fine, const lut_t[128], The second reduction of the logarithm}
 * @row{acc_coarsetbl, const qint64_t[128], -log2(r1) of @p coarse, on 256 bits}
 * @row{acc_finetbl, const qint64_t[128], -log2(r2) of @p fine, on 256 bits}
 * @endtable
 *
 * @locals
 * @table
 * @row{cvt_x, b80u80_t, @p x and its fields, then the significand of @p x with
 *   the exponent 0}
 * @row{extra_int, int, The exponent of @p x, then minus the integer part of
 *   log2(r1)}
 * @row{shiftamnt, int, The number of leading zero bits of the significand of
 *   @p x (not 0 for a subnormal @p x)}
 * @row{xh, double, The upper part of the significand of @p x, reduced}
 * @row{xl, double, Its lower part}
 * @row{i1, int, The index of @p coarse}
 * @row{l, lut_t, The entry of @p coarse}
 * @row{cvt_xh, b64u64_t, @p xh and its bits}
 * @row{i2, int, The index of @p fine}
 * @row{l2, lut_t, The entry of @p fine}
 * @row{reducted, qint64_t[1], The reduced argument m*r1*r2 - 1}
 * @row{eint, qint64_t[1], @p extra_int}
 * @row{mlogr, qint64_t[1], e - log2(r1)}
 * @row{mlogr12, qint64_t[1], e - log2(r1) - log2(r2)}
 * @row{q_y, qint64_t[1], @p y}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBM_POWL_X86_64_Q_LOG2POW_01}: If @p x is a nonzero finite
 *   long double, negative only when @p y is an integer, and @p y is not less
 *   than 2 raised to the power -80 and less than 2 raised to the power 78 in
 *   magnitude, @p q_log2pow() shall store at @p r @p y times the base 2
 *   logarithm of the magnitude of @p x, within 2 raised to the power -249.064
 *   of its magnitude.
 *   @traced_from{SRQ_LIBM_POW_004}
 *   @traces_to{LLRQ_LIBM_POWL_X86_64_Q_LOG2POW_01,
 *     LLRQ_LIBM_POWL_X86_64_Q_LOG2POW_02, LLRQ_LIBM_POWL_X86_64_Q_LOG2POW_03,
 *     LLRQ_LIBM_POWL_X86_64_Q_LOG2POW_04}
 *
 * @llr
 * - @llrid{LLRQ_LIBM_POWL_X86_64_Q_LOG2POW_01}: @p q_log2pow() shall set
 *   @p{cvt_x.f} to @p x, @p extra_int to @p{(cvt_x.e & 0x7fff) - 16383} and
 *   @p shiftamnt to the number of leading zero bits of @p{cvt_x.m}
 *   (@p{__builtin_clzll(cvt_x.m)}).
 *   @traced_from{HLRQ_LIBM_POWL_X86_64_Q_LOG2POW_01}
 * - @llrid{LLRQ_LIBM_POWL_X86_64_Q_LOG2POW_02}: If @p shiftamnt is not 0 (@p x
 *   is subnormal), @p q_log2pow() shall then set @p extra_int to @p{extra_int -
 *   (shiftamnt - 1)}.
 *   @traced_from{HLRQ_LIBM_POWL_X86_64_Q_LOG2POW_01}
 * - @llrid{LLRQ_LIBM_POWL_X86_64_Q_LOG2POW_03}: If @p shiftamnt is 0,
 *   @p q_log2pow() shall then leave @p extra_int as it is.
 *   @traced_from{HLRQ_LIBM_POWL_X86_64_Q_LOG2POW_01}
 * - @llrid{LLRQ_LIBM_POWL_X86_64_Q_LOG2POW_04}: @p q_log2pow() shall then, in
 *   this order, set @p{cvt_x.m} to @p{cvt_x.m << shiftamnt}; set @p{cvt_x.e} to
 *   @p 16383; set @p x to @p{cvt_x.f}; call @p split() with the arguments
 *   @p{&xh}, @p{&xl} and @p x; set @p i1 to @p{cvt_x.m >> 56 & 0x7f}; set @p l
 *   to @p{coarse[i1]}; set @p extra_int to @p{extra_int + l.z}; set @p xh to
 *   @p{xh * l.r}; set @p xl to @p{xl * l.r}; set @p{cvt_xh.f} to @p xh; set
 *   @p i2 to @p{(cvt_xh.u >> 40) & 0x7f}; set @p l2 to @p{fine[i2]}; set @p xh
 *   to @p{__builtin_fma(l2.r, xh, -1)}; set @p xl to @p{xl * l2.r}; call
 *   @p two_sum() with the arguments @p{&xh}, @p{&xl}, @p xh and @p xl; call
 *   @p qint_fromdd() with the arguments @p reducted, @p xh and @p xl; call
 *   @p qint_fromsi() with the arguments @p eint and @p extra_int; call
 *   @p add_qint() with the arguments @p mlogr, @p{&acc_coarsetbl[i1]} and
 *   @p eint; call @p add_qint() with the arguments @p mlogr12,
 *   @p{&acc_finetbl[i2]} and @p mlogr; call @p qint_fromld() with the arguments
 *   @p q_y and @p y; call @p q_logpoly() with the arguments @p r and
 *   @p reducted; call @p add_qint() with the arguments @p r, @p mlogr12 and
 *   @p r; call @p mul_qint_41() with the arguments @p r, @p r and @p q_y.
 *   @traced_from{HLRQ_LIBM_POWL_X86_64_Q_LOG2POW_01}
 *
 * @design
 * 1. Set @p{cvt_x.f} to @p x. @llrref{LLRQ_LIBM_POWL_X86_64_Q_LOG2POW_01}
 * 2. Set @p extra_int to @p{(cvt_x.e & 0x7fff) - 16383}.
 *    @llrref{LLRQ_LIBM_POWL_X86_64_Q_LOG2POW_01}
 * 3. Set @p shiftamnt to @p{__builtin_clzll(cvt_x.m)}.
 *    @llrref{LLRQ_LIBM_POWL_X86_64_Q_LOG2POW_01}
 * 4. If @p shiftamnt is not equal to @p 0:
 *    @llrref{LLRQ_LIBM_POWL_X86_64_Q_LOG2POW_02},
 *    @llrref{LLRQ_LIBM_POWL_X86_64_Q_LOG2POW_03}
 *    1. Subtract @p{shiftamnt - 1} from @p extra_int.
 *       @llrref{LLRQ_LIBM_POWL_X86_64_Q_LOG2POW_02}
 * 5. Set @p{cvt_x.m} to @p{cvt_x.m << shiftamnt}.
 *    @llrref{LLRQ_LIBM_POWL_X86_64_Q_LOG2POW_04}
 * 6. Set @p{cvt_x.e} to @p 16383. @llrref{LLRQ_LIBM_POWL_X86_64_Q_LOG2POW_04}
 * 7. Set @p x to @p{cvt_x.f}. @llrref{LLRQ_LIBM_POWL_X86_64_Q_LOG2POW_04}
 * 8. Call @p split() with the arguments @p{&xh}, @p{&xl} and @p x.
 *    @llrref{LLRQ_LIBM_POWL_X86_64_Q_LOG2POW_04}
 * 9. Set @p i1 to @p{cvt_x.m >> 56 & 0x7f}.
 *    @llrref{LLRQ_LIBM_POWL_X86_64_Q_LOG2POW_04}
 * 10. Set @p l to @p{coarse[i1]}. @llrref{LLRQ_LIBM_POWL_X86_64_Q_LOG2POW_04}
 * 11. Set @p extra_int to @p{extra_int + l.z}.
 *     @llrref{LLRQ_LIBM_POWL_X86_64_Q_LOG2POW_04}
 * 12. Set @p xh to @p{xh * l.r}. @llrref{LLRQ_LIBM_POWL_X86_64_Q_LOG2POW_04}
 * 13. Set @p xl to @p{xl * l.r}. @llrref{LLRQ_LIBM_POWL_X86_64_Q_LOG2POW_04}
 * 14. Set @p{cvt_xh.f} to @p xh. @llrref{LLRQ_LIBM_POWL_X86_64_Q_LOG2POW_04}
 * 15. Set @p i2 to @p{(cvt_xh.u >> 40) & 0x7f}.
 *     @llrref{LLRQ_LIBM_POWL_X86_64_Q_LOG2POW_04}
 * 16. Set @p l2 to @p{fine[i2]}. @llrref{LLRQ_LIBM_POWL_X86_64_Q_LOG2POW_04}
 * 17. Set @p xh to @p{__builtin_fma(l2.r, xh, -1)}.
 *     @llrref{LLRQ_LIBM_POWL_X86_64_Q_LOG2POW_04}
 * 18. Set @p xl to @p{xl * l2.r}. @llrref{LLRQ_LIBM_POWL_X86_64_Q_LOG2POW_04}
 * 19. Call @p two_sum() with the arguments @p{&xh}, @p{&xl}, @p xh and @p xl.
 *     @llrref{LLRQ_LIBM_POWL_X86_64_Q_LOG2POW_04}
 * 20. Call @p qint_fromdd() with the arguments @p reducted, @p xh and @p xl.
 *     @llrref{LLRQ_LIBM_POWL_X86_64_Q_LOG2POW_04}
 * 21. Call @p qint_fromsi() with the arguments @p eint and @p extra_int.
 *     @llrref{LLRQ_LIBM_POWL_X86_64_Q_LOG2POW_04}
 * 22. Call @p add_qint() with the arguments @p mlogr, @p{&acc_coarsetbl[i1]}
 *     and @p eint. @llrref{LLRQ_LIBM_POWL_X86_64_Q_LOG2POW_04}
 * 23. Call @p add_qint() with the arguments @p mlogr12, @p{&acc_finetbl[i2]}
 *     and @p mlogr. @llrref{LLRQ_LIBM_POWL_X86_64_Q_LOG2POW_04}
 * 24. Call @p qint_fromld() with the arguments @p q_y and @p y.
 *     @llrref{LLRQ_LIBM_POWL_X86_64_Q_LOG2POW_04}
 * 25. Call @p q_logpoly() with the arguments @p r and @p reducted.
 *     @llrref{LLRQ_LIBM_POWL_X86_64_Q_LOG2POW_04}
 * 26. Call @p add_qint() with the arguments @p r, @p mlogr12 and @p r.
 *     @llrref{LLRQ_LIBM_POWL_X86_64_Q_LOG2POW_04}
 * 27. Call @p mul_qint_41() with the arguments @p r, @p r and @p q_y.
 *     @llrref{LLRQ_LIBM_POWL_X86_64_Q_LOG2POW_04}
 *
 * @calls
 * - split()
 * - two_sum()
 * - qint_fromdd()
 * - qint_fromsi()
 * - add_qint()
 * - qint_fromld()
 * - q_logpoly()
 * - mul_qint_41()
 */
inline static
void q_log2pow(qint64_t* r, long double x, long double y) {
	b80u80_t cvt_x = {.f = x};
	int extra_int = (cvt_x.e & 0x7fff) - 16383;
	// We know x is not 0 so not UB
	int shiftamnt = __builtin_clzll(cvt_x.m);

	if (shiftamnt != 0) {
	  extra_int -= shiftamnt - 1;
	}
	cvt_x.m <<= shiftamnt; // Handle denormals
	cvt_x.e = 16383; // new wanted exponent
	x = cvt_x.f; // original x = 2^extra_int * x

	/* Really, this is the same as in the fastpath. Try to merge to reduce
	   code cache footprint ?
	*/
	double xh, xl; // 33 and 31 bits
	split(&xh, &xl, x);
	// x = xh + xl with 1 <= |xh| <= 2 and |xl| < 2^-32
	// since 1 <= |x| < 2, xl is multiple of 2^-63

	// Uses the high 7 bits of x's mantissa.
	int i1 = cvt_x.m >> 56 & 0x7f; // index in the coarse[] table
	lut_t l = coarse[i1];
	extra_int += l.z;
	xh *= l.r; xl *= l.r; // exact (see compute_log2pow)

	b64u64_t cvt_xh = {.f = xh};
	int i2 = (cvt_xh.u >> 40) & 0x7f; // index in the fine[] table
	lut_t l2 = fine[i2];
	// bit 52 goes to 6+5 = 11. Bits 11 - 8
	xh = __builtin_fma(l2.r, xh, -1); xl *= l2.r;
	/* The above operations are exact (see the analysis in compute_log2pow).
	*/

	two_sum(&xh, &xl, xh, xl);

	qint64_t reducted[1];
	qint_fromdd(reducted, xh, xl);
	/* From the fastpath we know that we should have |reducted| <=
	2^-11.999.

	   Since the original xl was multiple of 2^-63, r1 is multiple of 2^-9
	   and r2 is multiple of 2^13, xl is a multiple of 2^-63*2^-9*2^-13 =
	       2^-85.
	   Furthermore, since the original xl satisfied |xl| < 2^-32, r1 <=
	       1 and r2 <= 2,
	   xl is at most 2*2^-32 = 2^-31. On the other hand, xh is a multiple of
	   2^-32*2^-9*2^-13 = 2^-54, and is at most 2^-12.
	   This ensures that when xh != 0 and xl != 0, the exponent difference
	   between xh and xl is at most 85 - 12 = 73, so that qint_fromdd's
	   precondition applies; computing reducted is exact.
	   Also, reducted must be a multiple of 2^-85
	   which is less than 2^-11.999 therefore reducted fits in 128 bits.
	*/

	qint64_t eint[1];
	qint_fromsi(eint, extra_int); // eint = extra_int

	qint64_t mlogr[1];
	add_qint(mlogr, &acc_coarsetbl[i1], eint);
	// mlogr approximates extra_int - log2(2^z*r1)

	qint64_t mlogr12[1];
	add_qint(mlogr12, &acc_finetbl[i2], mlogr);
	// mlogr12 approximates extra_int - log2(2^z*r1) - log2(r2)

	/* We have log2(x)= reduction + log2(1 + xr) */

	/* Since the accurate tables merely extend the precision of the fast
	   tables, the ratios computed by high_sum.c (-DMODE=0) stay valid.
	   By analogy to the fastpath, let us call mlogr1 and mlogr2 the values
	   looked up from the coarse and fine table respectively.

	   We then know that
	     |mlogr/mlogr12|  < 1.951
	     |mlogr2/mlogr12| <= 1
	   Furthermore, since |mlogr1| < .5 it is straightforward to see that
	     |mlogr| >= |mlogr1| (if eint=0, then mlogr=mlogr1).
	   The total relative error computing mlogr is 2^-254 due to rounding
	   errors and (at most) 2^-256 relative error due mlogr1's error:
	   this yields a relative error < 2^-254+2^-256 < 2^-253.7.
	   The total relative error of mlogr2 is also <= 2^-256.
	   This gives a relative error bound on mlogr12 as follows :
	   2^-254 + 2^-256*|mlogr2/mlogr12| + 2^-253.7*|mlogr/mlogr12|
	   <= 2^-254 + 2^-256*1 + 2^-253.7*1.951
	   <= 2^-252.131
	   We thus have an error on mlogr12 which is <= 2^-252.131 |mlogr12|.
	*/

	qint64_t q_y[1];
	qint_fromld(q_y, y); // exact

	q_logpoly(r, reducted);
	/* As mentioned in q_logpoly(), the relative error on the result is
	   at most 2^-249.997:
	   r = log2(1+reducted) * (1 + eps) with |eps| <= 2^-249.997
	*/

	add_qint(r, mlogr12, r);
	/* Let us call r_in/r_out the values of r as input/output.
	   From max_rh_over_rh_prime_all() in powl.sage, we have here
	   |mlogr12/r_out| <= 2.002 and |r_in/r_out| <= 1.002.
	   The relative errors 2^-252.131 on mlogr12 and 2^-249.997 on r,
	   together with the sum's rounding error, yield an error bound of
	     |r_out|*(2^-254 + 2.002*2^-252.131 + 1.002*2^-249.997)
	     <= |r_out|*2^-249.392
	   The total relative error computing log2(x) is therefore at most
	   2^-249.392:
	   r = log2(x) * (1 + eps) with |eps| <= 2^-249.392.
	*/

	mul_qint_41(r, r, q_y);
	/* The product imparts an additional relative rounding error of 2^-254.
	   The total relative error computing y log2(x) is thus at most
	     (1 + 2^-249.392) * (1 + 2^-254) - 1 < 2^-249.334 */
}

/**
 * @funcname q_exp2xs
 *
 * @description
 * Computes 2^(f/2^20), for the 20-bit fraction f of fracpart (its lower 20
 * bits), as a qint64_t number at r times 2^corr (CORE-MATH): f is split into
 * four indices of 5 bits, whose double-double powers of 2 from the tables t0 to
 * t3 are converted (qint_fromdd()) and multiplied; the corrections of the
 * tables t0_corr to t3_corr (the rest of each power beyond its double-double,
 * as a fixed-point number) are added into corr. Then r*2^corr = 2^(f/2^20)*(1 +
 * e) with |e| < 2^-251.192 and |corr| < 2^-103 (CORE-MATH).
 *
 * @params
 * @table
 * @row{r, qint64_t *, [out] Where the product of the powers goes.}
 * @row{fracpart, uint64_t, [in] The fraction f in its lower 20 bits.}
 * @row{corr, qint64_t *, [out] Where the correction goes.}
 * @endtable
 *
 * @globals
 * @table
 * @row{t0, const double[32][2], 2^(i/2^20) as double-doubles}
 * @row{t1, const double[32][2], 2^(i/2^15) as double-doubles}
 * @row{t2, const double[32][2], 2^(i/2^10) as double-doubles}
 * @row{t3, const double[32][2], 2^(i/2^5) as double-doubles}
 * @row{t0_corr, const corr_t[32], The corrections of @p t0}
 * @row{t1_corr, const corr_t[32], The corrections of @p t1}
 * @row{t2_corr, const corr_t[32], The corrections of @p t2}
 * @row{t3_corr, const corr_t[32], The corrections of @p t3}
 * @row{ZERO_Q, const qint64_t, 0, as a qint64_t number}
 * @endtable
 *
 * @locals
 * @table
 * @row{i0, int, The index of @p t0}
 * @row{i1, int, The index of @p t1}
 * @row{i2, int, The index of @p t2}
 * @row{i3, int, The index of @p t3}
 * @row{tmp0, qint64_t[1], The entry of @p t0}
 * @row{tmp1, qint64_t[1], The entry of @p t1}
 * @row{tmp2, qint64_t[1], The entry of @p t2}
 * @row{tmp3, qint64_t[1], The entry of @p t3}
 * @row{corr0, corr_t, The entry of @p t0_corr}
 * @row{corr1, corr_t, The entry of @p t1_corr}
 * @row{corr2, corr_t, The entry of @p t2_corr}
 * @row{corr3, corr_t, The entry of @p t3_corr}
 * @row{exponent, int, The exponent of the fixed-point correction}
 * @row{corr_h, int64_t, The upper 64 bits of the sum of the corrections}
 * @row{corr_l, unsigned __int128, Its lower 128 bits}
 * @row{sgn, int, 1 if the correction is negative, 0 if not}
 * @row{shift, int, The number of leading zero bits of @p corr_h}
 * @row{acc0, qint64_t[1], The product of the entries of @p t0 and @p t1}
 * @row{acc1, qint64_t[1], The product of the entries of @p t2 and @p t3}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBM_POWL_X86_64_Q_EXP2XS_01}: @p q_exp2xs() shall store at
 *   @p r and @p corr two numbers such that @p r times 2 raised to the power
 *   @p corr is 2 raised to the power f/2^20, f being the lower 20 bits of
 *   @p fracpart, within 2 raised to the power -251.192 of its magnitude,
 *   @p corr being less than 2 raised to the power -103 in magnitude.
 *   @traced_from{SRQ_LIBM_POW_004}
 *   @traces_to{LLRQ_LIBM_POWL_X86_64_Q_EXP2XS_01,
 *     LLRQ_LIBM_POWL_X86_64_Q_EXP2XS_02, LLRQ_LIBM_POWL_X86_64_Q_EXP2XS_03,
 *     LLRQ_LIBM_POWL_X86_64_Q_EXP2XS_04, LLRQ_LIBM_POWL_X86_64_Q_EXP2XS_05}
 *
 * @llr
 * - @llrid{LLRQ_LIBM_POWL_X86_64_Q_EXP2XS_01}: @p q_exp2xs() shall, in this
 *   order, set @p i0 to @p{fracpart & 0x1f}; set @p i1 to @p{(fracpart >> 5) &
 *   0x1f}; set @p i2 to @p{(fracpart >> 10) & 0x1f}; set @p i3 to
 *   @p{(fracpart >> 15) & 0x1f}; call @p qint_fromdd() with the arguments
 *   @p tmp0, @p{t0[i0][0]} and @p{t0[i0][1]}; set @p corr0 to @p{t0_corr[i0]};
 *   call @p qint_fromdd() with the arguments @p tmp1, @p{t1[i1][0]} and
 *   @p{t1[i1][1]}; set @p corr1 to @p{t1_corr[i1]}; call @p qint_fromdd() with
 *   the arguments @p tmp2, @p{t2[i2][0]} and @p{t2[i2][1]}; set @p corr2 to
 *   @p{t2_corr[i2]}; call @p qint_fromdd() with the arguments @p tmp3,
 *   @p{t3[i3][0]} and @p{t3[i3][1]}; set @p corr3 to @p{t3_corr[i3]}; set
 *   @p exponent to @p -104; set @p corr_h to @p{corr0.h + corr1.h + corr2.h +
 *   corr3.h}; set @p corr_l to @p{corr0.l + corr1.l + corr2.l + corr3.l}; set
 *   @p corr_h to @p{corr_h + (unsigned) (corr_l >> 126)}; set @p corr_l to
 *   @p{corr_l << 2}; set @p sgn to @p 1 if @p corr_h is less than @p 0, and to
 *   @p 0 if it is not.
 *   @traced_from{HLRQ_LIBM_POWL_X86_64_Q_EXP2XS_01}
 * - @llrid{LLRQ_LIBM_POWL_X86_64_Q_EXP2XS_02}: If and only if @p sgn is not 0,
 *   @p q_exp2xs() shall then set @p corr_h to @p{-corr_h - 1} and @p corr_l to
 *   @p{-corr_l}.
 *   @traced_from{HLRQ_LIBM_POWL_X86_64_Q_EXP2XS_01}
 * - @llrid{LLRQ_LIBM_POWL_X86_64_Q_EXP2XS_03}: If @p corr_h is then 0,
 *   @p q_exp2xs() shall call @p cp_qint() once with @p corr and @p{&ZERO_Q}.
 *   @traced_from{HLRQ_LIBM_POWL_X86_64_Q_EXP2XS_01}
 * - @llrid{LLRQ_LIBM_POWL_X86_64_Q_EXP2XS_04}: If @p corr_h is then not 0,
 *   @p q_exp2xs() shall set @p shift to @p{__builtin_clzll(corr_h)}; set
 *   @p corr_h to @p{(uint64_t)corr_h << shift}; set @p corr_h to @p{corr_h |
 *   (corr_l >> (128 - shift))} if and only if @p shift is not 0; set @p corr_l
 *   to @p{corr_l << shift}; set @p{corr->hh} to @p corr_h; set @p{corr->hl} to
 *   @p{corr_l >> 64}; set @p{corr->lh} to @p{(uint64_t) corr_l}; set
 *   @p{corr->ll} to @p 0; set @p{corr->sgn} to @p sgn; set @p{corr->ex} to
 *   @p{exponent - shift}.
 *   @traced_from{HLRQ_LIBM_POWL_X86_64_Q_EXP2XS_01}
 * - @llrid{LLRQ_LIBM_POWL_X86_64_Q_EXP2XS_05}: @p q_exp2xs() shall then, in
 *   this order, call @p mul_qint_22() with the arguments @p acc0, @p tmp0 and
 *   @p tmp1; call @p mul_qint_22() with the arguments @p acc1, @p tmp2 and
 *   @p tmp3; call @p mul_qint() with the arguments @p r, @p acc0 and @p acc1.
 *   @traced_from{HLRQ_LIBM_POWL_X86_64_Q_EXP2XS_01}
 *
 * @design
 * 1. Set @p i0 to @p{fracpart & 0x1f}.
 *    @llrref{LLRQ_LIBM_POWL_X86_64_Q_EXP2XS_01}
 * 2. Set @p i1 to @p{(fracpart >> 5) & 0x1f}.
 *    @llrref{LLRQ_LIBM_POWL_X86_64_Q_EXP2XS_01}
 * 3. Set @p i2 to @p{(fracpart >> 10) & 0x1f}.
 *    @llrref{LLRQ_LIBM_POWL_X86_64_Q_EXP2XS_01}
 * 4. Set @p i3 to @p{(fracpart >> 15) & 0x1f}.
 *    @llrref{LLRQ_LIBM_POWL_X86_64_Q_EXP2XS_01}
 * 5. Call @p qint_fromdd() with the arguments @p tmp0, @p{t0[i0][0]} and
 *    @p{t0[i0][1]}. @llrref{LLRQ_LIBM_POWL_X86_64_Q_EXP2XS_01}
 * 6. Set @p corr0 to @p{t0_corr[i0]}.
 *    @llrref{LLRQ_LIBM_POWL_X86_64_Q_EXP2XS_01}
 * 7. Call @p qint_fromdd() with the arguments @p tmp1, @p{t1[i1][0]} and
 *    @p{t1[i1][1]}. @llrref{LLRQ_LIBM_POWL_X86_64_Q_EXP2XS_01}
 * 8. Set @p corr1 to @p{t1_corr[i1]}.
 *    @llrref{LLRQ_LIBM_POWL_X86_64_Q_EXP2XS_01}
 * 9. Call @p qint_fromdd() with the arguments @p tmp2, @p{t2[i2][0]} and
 *    @p{t2[i2][1]}. @llrref{LLRQ_LIBM_POWL_X86_64_Q_EXP2XS_01}
 * 10. Set @p corr2 to @p{t2_corr[i2]}.
 *     @llrref{LLRQ_LIBM_POWL_X86_64_Q_EXP2XS_01}
 * 11. Call @p qint_fromdd() with the arguments @p tmp3, @p{t3[i3][0]} and
 *     @p{t3[i3][1]}. @llrref{LLRQ_LIBM_POWL_X86_64_Q_EXP2XS_01}
 * 12. Set @p corr3 to @p{t3_corr[i3]}.
 *     @llrref{LLRQ_LIBM_POWL_X86_64_Q_EXP2XS_01}
 * 13. Set @p exponent to @p -104. @llrref{LLRQ_LIBM_POWL_X86_64_Q_EXP2XS_01}
 * 14. Set @p corr_h to @p{corr0.h + corr1.h + corr2.h + corr3.h}.
 *     @llrref{LLRQ_LIBM_POWL_X86_64_Q_EXP2XS_01}
 * 15. Set @p corr_l to @p{corr0.l + corr1.l + corr2.l + corr3.l}.
 *     @llrref{LLRQ_LIBM_POWL_X86_64_Q_EXP2XS_01}
 * 16. Set @p corr_h to @p{corr_h + (unsigned) (corr_l >> 126)}.
 *     @llrref{LLRQ_LIBM_POWL_X86_64_Q_EXP2XS_01}
 * 17. Set @p corr_l to @p{corr_l << 2}.
 *     @llrref{LLRQ_LIBM_POWL_X86_64_Q_EXP2XS_01}
 * 18. Set @p sgn to @p 1 if @p corr_h is less than @p 0, and to @p 0 if it is
 *     not. @llrref{LLRQ_LIBM_POWL_X86_64_Q_EXP2XS_01}
 * 19. If @p sgn is not equal to @p 0:
 *     @llrref{LLRQ_LIBM_POWL_X86_64_Q_EXP2XS_02}
 *     1. Set @p corr_h to @p{-corr_h - 1}.
 *     2. Set @p corr_l to @p{-corr_l}.
 * 20. If @p corr_h is equal to @p 0: @llrref{LLRQ_LIBM_POWL_X86_64_Q_EXP2XS_03}
 *     1. Call @p cp_qint() with the arguments @p corr and @p{&ZERO_Q}.
 * 21. Otherwise: @llrref{LLRQ_LIBM_POWL_X86_64_Q_EXP2XS_04}
 *     1. Set @p shift to @p{__builtin_clzll(corr_h)}.
 *     2. Set @p corr_h to @p{(uint64_t)corr_h << shift}.
 *     3. If @p shift is not equal to @p 0:
 *        1. Set the bits @p{corr_l >> (128 - shift)} in @p corr_h.
 *     4. Set @p corr_l to @p{corr_l << shift}.
 *     5. Set @p{corr->hh} to @p corr_h.
 *     6. Set @p{corr->hl} to @p{corr_l >> 64}.
 *     7. Set @p{corr->lh} to @p{(uint64_t) corr_l}.
 *     8. Set @p{corr->ll} to @p 0.
 *     9. Set @p{corr->sgn} to @p sgn.
 *     10. Set @p{corr->ex} to @p{exponent - shift}.
 * 22. Call @p mul_qint_22() with the arguments @p acc0, @p tmp0 and @p tmp1.
 *     @llrref{LLRQ_LIBM_POWL_X86_64_Q_EXP2XS_05}
 * 23. Call @p mul_qint_22() with the arguments @p acc1, @p tmp2 and @p tmp3.
 *     @llrref{LLRQ_LIBM_POWL_X86_64_Q_EXP2XS_05}
 * 24. Call @p mul_qint() with the arguments @p r, @p acc0 and @p acc1.
 *     @llrref{LLRQ_LIBM_POWL_X86_64_Q_EXP2XS_05}
 *
 * @calls
 * - qint_fromdd()
 * - cp_qint()
 * - mul_qint_22()
 * - mul_qint()
 */
inline static
void q_exp2xs(qint64_t* r, uint64_t fracpart, qint64_t* corr) {
	int i0 = fracpart & 0x1f;
	int i1 = (fracpart >> 5) & 0x1f;
	int i2 = (fracpart >> 10) & 0x1f;
	int i3 = (fracpart >> 15) & 0x1f;

	qint64_t tmp0[1], tmp1[1], tmp2[1], tmp3[1];
	qint_fromdd(tmp0, t0[i0][0], t0[i0][1]); corr_t corr0 = t0_corr[i0];
	qint_fromdd(tmp1, t1[i1][0], t1[i1][1]); corr_t corr1 = t1_corr[i1];
	qint_fromdd(tmp2, t2[i2][0], t2[i2][1]); corr_t corr2 = t2_corr[i2];
	qint_fromdd(tmp3, t3[i3][0], t3[i3][1]); corr_t corr3 = t3_corr[i3];
	/* Given the tables' construction, we have
	   2^(f/2^20)*2^corr0*...*2^corr3 = tmp0*...*tmp3*2^e0 with
	   |e0| <= 2^-294.064 + 2^-294.003 + 2^-294.051 + 2^-294.057
	        <= 2^-292.043 
	*/

	// as an unsigned value, MSB of corr_h has weight 2^-167*2^63 = 2^-104
	int exponent = -104;
	int64_t  corr_h = corr0.h + corr1.h + corr2.h + corr3.h;
	// no overflow in corr_h since each |corri.h| < 2^61
	unsigned __int128 corr_l = corr0.l + corr1.l + corr2.l + corr3.l;
	// no overflow in corr_l since each |corri.l| < 2^126

	corr_h += (unsigned) (corr_l >> 126); // add carry
	// by inspecting the corri.h values, we see
	// |corri.h| <= 1652397245814591285 thus no overflow is possible above
	corr_l <<= 2; // shift out overlap

	// the correction term is 2^exponent/2^63*(corr_h + corr_l/2^128)

	int sgn = corr_h < 0;
	if(sgn) {
	// Convert to sign and magnitude. Can be seen as a 196 2s complement
	// mantissa being inverted
		 corr_h = -corr_h - 1;
		 corr_l = -corr_l;
		/* The routine check_trivialzeroes() in powl.sage checks
		   that corr_l=0 can only happen for i0=i1=i2=i3=0,
		   thus here corr_l <> 0 and subtracting 1 to corr_h is right.
		*/
	}

	/* We use the fact that if corr_h == 0, then the whole reduction was
	   trivial. This is proven by check_trivialzeroes() in powl.sage */
	if(__builtin_expect(corr_h == 0, 0)) {
		cp_qint(corr, &ZERO_Q);
	} else {
		// Convert corr_h and corr_l to a qint
		int shift = __builtin_clzll(corr_h);
		corr_h = (uint64_t)corr_h << shift;
		if (shift != 0) {
			corr_h |= corr_l >> (128 - shift);
		}
		corr_l <<= shift;
		corr->hh = corr_h;
		corr->hl = corr_l >> 64;
		corr->lh = (uint64_t) corr_l;
		corr->ll = 0;
		corr->sgn = sgn;
		corr->ex = exponent - shift;
	}

	qint64_t acc0[1], acc1[1];
	mul_qint_22(acc0, tmp0, tmp1);
	mul_qint_22(acc1, tmp2, tmp3);
	// The products above are exact
	mul_qint(r, acc0, acc1);
	/* This product introduces an error <= 14 ulps, i.e. a relative error
	   |r - tmp0*...*tmp3| <= 14*|r|*2^-255.

	   Therefore
	   |r - 2^(f/2^20)*2^-corr| <= |r - tmp0*...tmp3| + |(2^e0 -
	   1)*tmp0...tmp3|
	                            <= 14*2^-255|r| + |2^e0-1|(1 + 14*2^-255)|r|
	   This gives a total relative error of at most
	     14*2^-255 + (1 + 14*2^-255)*(2^(2^-292.043) - 1) < 2^-251.192
	*/
}

/**
 * @funcname q_exp2poly
 *
 * @description
 * Computes 2^x for the qint64_t number at x, |x| < 2^-20 + 2^-103, as a
 * qint64_t number at r (CORE-MATH): a polynomial of degree 10 with the
 * coefficients Q[0] to Q[10] (Q[10] being 1), evaluated by Horner's scheme, the
 * first terms with the upper words only (mul_qint_11(), then add_qint_22() and
 * mul_qint_22() for Q[1] to Q[4]) and the others on 256 bits; the error is at
 * most 2^-253.896 of the result (CORE-MATH's accurate_analysis.sage).
 *
 * @params
 * @table
 * @row{r, qint64_t *, [out] Where the result goes.}
 * @row{x, const qint64_t *, [in] The argument.}
 * @endtable
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{Q, static const qint64_t[11], The coefficients of the polynomial, the
 *   highest degree first}
 * @row{i, int, The index of the coefficient (one in each loop)}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBM_POWL_X86_64_Q_EXP2POLY_01}: If the magnitude of the number
 *   at @p x is less than 2 raised to the power -20 plus 2 raised to the power
 *   -103, @p q_exp2poly() shall store at @p r 2 raised to the power of it,
 *   within 2 raised to the power -253.896 of its magnitude.
 *   @traced_from{SRQ_LIBM_POW_004}
 *   @traces_to{LLRQ_LIBM_POWL_X86_64_Q_EXP2POLY_01,
 *     LLRQ_LIBM_POWL_X86_64_Q_EXP2POLY_02, LLRQ_LIBM_POWL_X86_64_Q_EXP2POLY_03,
 *     LLRQ_LIBM_POWL_X86_64_Q_EXP2POLY_04}
 *
 * @llr
 * - @llrid{LLRQ_LIBM_POWL_X86_64_Q_EXP2POLY_01}: @p q_exp2poly() shall call
 *   @p mul_qint_11() once with @p r, @p{&Q[0]} and @p x.
 *   @traced_from{HLRQ_LIBM_POWL_X86_64_Q_EXP2POLY_01}
 * - @llrid{LLRQ_LIBM_POWL_X86_64_Q_EXP2POLY_02}: @p q_exp2poly() shall then,
 *   for @p i from 1 to 4, call @p add_qint_22() once with @p r, @p{&Q[i]} and
 *   @p r, and then @p mul_qint_22() once with @p r, @p r and @p x.
 *   @traced_from{HLRQ_LIBM_POWL_X86_64_Q_EXP2POLY_01}
 * - @llrid{LLRQ_LIBM_POWL_X86_64_Q_EXP2POLY_03}: @p q_exp2poly() shall then,
 *   for @p i from 5 to 9, call @p add_qint() once with @p r, @p{&Q[i]} and
 *   @p r, and then @p mul_qint() once with @p r, @p r and @p x.
 *   @traced_from{HLRQ_LIBM_POWL_X86_64_Q_EXP2POLY_01}
 * - @llrid{LLRQ_LIBM_POWL_X86_64_Q_EXP2POLY_04}: @p q_exp2poly() shall then
 *   call @p add_qint() once with @p r, @p{&Q[10]} and @p r.
 *   @traced_from{HLRQ_LIBM_POWL_X86_64_Q_EXP2POLY_01}
 *
 * @design
 * 1. Call @p mul_qint_11() with the arguments @p r, @p{&Q[0]} and @p x.
 *    @llrref{LLRQ_LIBM_POWL_X86_64_Q_EXP2POLY_01}
 * 2. Set @p i to @p 1; then while @p i is less than or equal to @p 4, repeat
 *    (after each pass: increment @p i):
 *    @llrref{LLRQ_LIBM_POWL_X86_64_Q_EXP2POLY_02}
 *    1. Call @p add_qint_22() with the arguments @p r, @p{&Q[i]} and @p r.
 *    2. Call @p mul_qint_22() with the arguments @p r, @p r and @p x.
 * 3. Set @p i to @p 5; then while @p i is less than or equal to @p 9, repeat
 *    (after each pass: increment @p i):
 *    @llrref{LLRQ_LIBM_POWL_X86_64_Q_EXP2POLY_03}
 *    1. Call @p add_qint() with the arguments @p r, @p{&Q[i]} and @p r.
 *    2. Call @p mul_qint() with the arguments @p r, @p r and @p x.
 * 4. Call @p add_qint() with the arguments @p r, @p{&Q[10]} and @p r.
 *    @llrref{LLRQ_LIBM_POWL_X86_64_Q_EXP2POLY_04}
 *
 * @calls
 * - mul_qint_11()
 * - add_qint_22()
 * - mul_qint_22()
 * - add_qint()
 * - mul_qint()
 */
inline static
void q_exp2poly(qint64_t* r, const qint64_t* x) {
	/* This is a polynomial of degree 10 approximating 2^x on
	   [-2^-20-2^-103,2^-20+2^-103] with relative error bounded by
	   2^-261.066.
	   It was generated by Sollya (cf accurate_exp2.sollya).
	   Polynomial output with output_exppoly() from powl.sage.
	*/
	static const qint64_t Q[11] = {
    {.hh = 0xf267a8ac5c749bda, .hl = 0x0, .lh = 0x0, .ll = 0x0, .ex = -28,
        .sgn = 0x0},
    {.hh = 0xda929e9caf40bee9, .hl = 0x28ba755cfbeb15af, .lh = 0x0, .ll = 0x0,
        .ex = -24, .sgn = 0x0},
    {.hh = 0xb160111d2e411fec, .hl = 0x7ff30374d01cdca8, .lh = 0x0, .ll = 0x0,
        .ex = -20, .sgn = 0x0},
    {.hh = 0xffe5fe2c45863435, .hl = 0x8a8e64398706e1c3, .lh = 0x0, .ll = 0x0,
        .ex = -17, .sgn = 0x0},
    {.hh = 0xa184897c363c3b7a, .hl = 0x58544c3591a0f9f6, .lh =
        0x62916db41ee8676d, .ll = 0x9a0f49f2428577c7, .ex = -13, .sgn = 0x0},
    {.hh = 0xaec3ff3c53398883, .hl = 0x8bfb4d28a5f61982, .lh =
        0xbb69ccdf430a035d, .ll = 0xc86feff9c6e5d36f, .ex = -10, .sgn = 0x0},
    {.hh = 0x9d955b7dd273b94e, .hl = 0x65df05a9f7562839, .lh =
        0x23c7529f31c88ec9, .ll = 0x10b5dbd81066669c, .ex = -7, .sgn = 0x0},
    {.hh = 0xe35846b82505fc59, .hl = 0x9d3b15d995e96f74, .lh =
        0xf5c47444da0110e2, .ll = 0x5a29dd80d795db82, .ex = -5, .sgn = 0x0},
    {.hh = 0xf5fdeffc162c7543, .hl = 0x78b583764b9afe55, .lh =
        0x1d13a8e186734ea6, .ll = 0x15f49ddd89a9bc73, .ex = -3, .sgn = 0x0},
    {.hh = 0xb17217f7d1cf79ab, .hl = 0xc9e3b39803f2f6af, .lh =
        0x40f343267298b62d, .ll = 0x8a0d175b8bb03a5a, .ex = -1, .sgn = 0x0},
    {.hh = 0x8000000000000000, .hl = 0x0, .lh = 0x0, .ll = 0x0, .ex = 0, .sgn =
        0x0},
	};

	mul_qint_11(r, &Q[0], x); // relative error of 2^-64 is fine here

	for(int i = 1; i <= 4; ++i) {
		add_qint_22(r, &Q[i], r);
		mul_qint_22(r, r, x);
	}

	for(int i = 5; i <= 9; i++) {
		add_qint(r, &Q[i], r);
		mul_qint(r, r, x);
	}

	add_qint(r, &Q[10], r);
}

/**
 * @funcname q_exp2
 *
 * @description
 * Computes 2^x for the qint64_t number at x, |x| < 2^15, as a qint64_t number
 * at r (CORE-MATH): x is rounded toward zero to a multiple xs of 2^-20 (0
 * when |x| < 2^-20), whose integer part is the power of 2 of the result and
 * whose fraction gives 2^(f/2^20) from q_exp2xs() (for a negative x, the
 * fraction 1 - f and the integer part one less); the rest x - xs, less the
 * correction of q_exp2xs(), gives the other factor from q_exp2poly(). The error
 * is at most 2^-250.085 of the result (CORE-MATH).
 *
 * @params
 * @table
 * @row{r, qint64_t *, [out] Where the result goes.}
 * @row{x, const qint64_t *, [in] The argument.}
 * @endtable
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{xs, uint64_t, |x| rounded toward zero to a multiple of 2^-20, times
 *   2^20}
 * @row{reducted, qint64_t[1], -xs with the sign of x, then x minus it, the
 *   rest}
 * @row{extra_exp, int, The power of 2 of the result}
 * @row{fracpart, uint64_t, The fraction of the power of 2, in units of 2^-20}
 * @row{corr, qint64_t[1], The correction of @p q_exp2xs()}
 * @row{exp2frac, qint64_t[1], 2^(f/2^20), from @p q_exp2xs()}
 * @row{exp2red, qint64_t[1], 2 raised to the power of the rest}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBM_POWL_X86_64_Q_EXP2_01}: If the magnitude of the number at
 *   @p x is less than 2 raised to the power 15, @p q_exp2() shall store at @p r
 *   2 raised to the power of it, within 2 raised to the power -250.085 of its
 *   magnitude.
 *   @traced_from{SRQ_LIBM_POW_004}
 *   @traces_to{LLRQ_LIBM_POWL_X86_64_Q_EXP2_01,
 *     LLRQ_LIBM_POWL_X86_64_Q_EXP2_02, LLRQ_LIBM_POWL_X86_64_Q_EXP2_03,
 *     LLRQ_LIBM_POWL_X86_64_Q_EXP2_04, LLRQ_LIBM_POWL_X86_64_Q_EXP2_05,
 *     LLRQ_LIBM_POWL_X86_64_Q_EXP2_06, LLRQ_LIBM_POWL_X86_64_Q_EXP2_07,
 *     LLRQ_LIBM_POWL_X86_64_Q_EXP2_08}
 *
 * @llr
 * - @llrid{LLRQ_LIBM_POWL_X86_64_Q_EXP2_01}: @p q_exp2() shall then set
 *   @p{reducted->hl}, @p{reducted->lh} and @p{reducted->ll} to 0,
 *   @p{reducted->sgn} to @p{x->sgn ^ 1} and @p{reducted->ex} to @p{x->ex}, and
 *   call @p add_qint() once with @p reducted, @p x and @p reducted.
 *   @traced_from{HLRQ_LIBM_POWL_X86_64_Q_EXP2_01}
 * - @llrid{LLRQ_LIBM_POWL_X86_64_Q_EXP2_02}: If @p{x->sgn} is not 0,
 *   @p q_exp2() shall then set @p fracpart to @p{(1 << 20) - xs}.
 *   @traced_from{HLRQ_LIBM_POWL_X86_64_Q_EXP2_01}
 * - @llrid{LLRQ_LIBM_POWL_X86_64_Q_EXP2_03}: If @p{x->sgn} is not 0 and @p{xs &
 *   0xfffff} is not 0, @p q_exp2() shall then set @p extra_exp to
 *   @p{-(xs >> 20) - 1}.
 *   @traced_from{HLRQ_LIBM_POWL_X86_64_Q_EXP2_01}
 * - @llrid{LLRQ_LIBM_POWL_X86_64_Q_EXP2_04}: If @p{x->sgn} is not 0 and @p{xs &
 *   0xfffff} is 0, @p q_exp2() shall then set @p extra_exp to @p{-(xs >> 20)}.
 *   @traced_from{HLRQ_LIBM_POWL_X86_64_Q_EXP2_01}
 * - @llrid{LLRQ_LIBM_POWL_X86_64_Q_EXP2_05}: If @p{x->sgn} is 0, @p q_exp2()
 *   shall then set @p extra_exp to @p{xs >> 20} and @p fracpart to @p xs.
 *   @traced_from{HLRQ_LIBM_POWL_X86_64_Q_EXP2_01}
 * - @llrid{LLRQ_LIBM_POWL_X86_64_Q_EXP2_06}: @p q_exp2() shall then, in this
 *   order, call @p q_exp2xs() with the arguments @p exp2frac, @p fracpart and
 *   @p corr; set @p{corr->sgn} to @p{corr->sgn ^ 1}; call @p add_qint() with
 *   the arguments @p reducted, @p corr and @p reducted; call @p q_exp2poly()
 *   with the arguments @p exp2red and @p reducted; call @p mul_qint() with the
 *   arguments @p r, @p exp2red and @p exp2frac; set @p{r->ex} to @p{r->ex +
 *   extra_exp}.
 *   @traced_from{HLRQ_LIBM_POWL_X86_64_Q_EXP2_01}
 * - @llrid{LLRQ_LIBM_POWL_X86_64_Q_EXP2_07}: If @p{x->ex} is at least -20,
 *   @p q_exp2() shall set @p xs to @p{x->hh >> (43 - x->ex)} and
 *   @p{reducted->hh} to @p{xs << (43 - x->ex)}.
 *   @traced_from{HLRQ_LIBM_POWL_X86_64_Q_EXP2_01}
 * - @llrid{LLRQ_LIBM_POWL_X86_64_Q_EXP2_08}: If @p{x->ex} is less than -20,
 *   @p q_exp2() shall set @p xs and @p{reducted->hh} to 0.
 *   @traced_from{HLRQ_LIBM_POWL_X86_64_Q_EXP2_01}
 *
 * @design
 * 1. If @p{x->ex} is greater than or equal to @p -20:
 *    @llrref{LLRQ_LIBM_POWL_X86_64_Q_EXP2_07}
 *    1. Set @p xs to @p{x->hh >> (43 - x->ex)}.
 *    2. Set @p{reducted->hh} to @p{xs << (43 - x->ex)}.
 * 2. Otherwise: @llrref{LLRQ_LIBM_POWL_X86_64_Q_EXP2_08}
 *    1. Set @p xs to @p 0.
 *    2. Set @p{reducted->hh} to @p 0.
 * 3. Set @p{reducted->ll} to @p 0, then @p{reducted->lh} to @p{reducted->ll},
 *    then @p{reducted->hl} to @p{reducted->lh}.
 *    @llrref{LLRQ_LIBM_POWL_X86_64_Q_EXP2_01}
 * 4. Set @p{reducted->sgn} to @p{x->sgn ^ 1}.
 *    @llrref{LLRQ_LIBM_POWL_X86_64_Q_EXP2_01}
 * 5. Set @p{reducted->ex} to @p{x->ex}.
 *    @llrref{LLRQ_LIBM_POWL_X86_64_Q_EXP2_01}
 * 6. Call @p add_qint() with the arguments @p reducted, @p x and @p reducted.
 *    @llrref{LLRQ_LIBM_POWL_X86_64_Q_EXP2_01}
 * 7. If @p{x->sgn} is not equal to @p 0:
 *    @llrref{LLRQ_LIBM_POWL_X86_64_Q_EXP2_02},
 *    @llrref{LLRQ_LIBM_POWL_X86_64_Q_EXP2_03},
 *    @llrref{LLRQ_LIBM_POWL_X86_64_Q_EXP2_04}
 *    1. Set @p fracpart to @p{(1 << 20) - xs}.
 *       @llrref{LLRQ_LIBM_POWL_X86_64_Q_EXP2_02}
 *    2. If @p{xs & 0xfffff} is not equal to @p 0:
 *       @llrref{LLRQ_LIBM_POWL_X86_64_Q_EXP2_03}
 *       1. Set @p extra_exp to @p{-(xs >> 20) - 1}.
 *    3. Otherwise: @llrref{LLRQ_LIBM_POWL_X86_64_Q_EXP2_04}
 *       1. Set @p extra_exp to @p{-(xs >> 20)}.
 * 8. Otherwise: @llrref{LLRQ_LIBM_POWL_X86_64_Q_EXP2_05}
 *    1. Set @p extra_exp to @p{xs >> 20}.
 *    2. Set @p fracpart to @p xs.
 * 9. Call @p q_exp2xs() with the arguments @p exp2frac, @p fracpart and
 *    @p corr. @llrref{LLRQ_LIBM_POWL_X86_64_Q_EXP2_06}
 * 10. Set @p{corr->sgn} to @p{corr->sgn ^ 1}.
 *     @llrref{LLRQ_LIBM_POWL_X86_64_Q_EXP2_06}
 * 11. Call @p add_qint() with the arguments @p reducted, @p corr and
 *     @p reducted. @llrref{LLRQ_LIBM_POWL_X86_64_Q_EXP2_06}
 * 12. Call @p q_exp2poly() with the arguments @p exp2red and @p reducted.
 *     @llrref{LLRQ_LIBM_POWL_X86_64_Q_EXP2_06}
 * 13. Call @p mul_qint() with the arguments @p r, @p exp2red and @p exp2frac.
 *     @llrref{LLRQ_LIBM_POWL_X86_64_Q_EXP2_06}
 * 14. Set @p{r->ex} to @p{r->ex + extra_exp}.
 *     @llrref{LLRQ_LIBM_POWL_X86_64_Q_EXP2_06}
 *
 * @calls
 * - add_qint()
 * - q_exp2xs()
 * - q_exp2poly()
 * - mul_qint()
 */
inline static
void q_exp2(qint64_t* r, const qint64_t* x) {
	uint64_t xs;
	// xs = trunc(2^20*x), with low bit of xs having weight 2^-20,
	// and xs having the same (implicit) sign as x

	qint64_t reducted[1];
	if(x->ex >= -20) {
		xs = x->hh >> (43 - x->ex);
		reducted->hh = xs << (43 - x->ex);
	} else {
		xs = 0;
		reducted->hh = 0;
	}
	reducted->hl = reducted->lh = reducted->ll = 0;
	reducted->sgn = x->sgn ^ 1;
	reducted->ex = x->ex;
	// reducted = -xs/2^20
        
	add_qint(reducted, x, reducted);
	// now x = xs/2^20 + reducted
	// With inlining, probably almost as fast as doing it by hand
	// Note that this is exact and that at output, we have
	// |reducted| < 2^-20

	/* Split xs * (-1)^x->sgn into entire part and fractional part.
	   If x >= 0 this is straightforward.
	   If x < 0, then we need to split -xs.
	   Calling e0 = xs>>20 and f0 = xs&0xfffff we have
	   xs = 2^20*e0 + f0 so -xs = 2^20*(-e0-1) + (2^20 - f0),
	   unless f0 == 0 in which case we need to split like 2^20*(-e0) + 0.
	*/
	int extra_exp;
	uint64_t fracpart;
	if(x->sgn) {
		// Only the low bits matter, notice that 0 -> 0.
		fracpart = (1 << 20) - xs;
		if(__builtin_expect(xs & 0xfffff, 1)) {
			extra_exp = -(xs >> 20) - 1;
		} else {
			extra_exp = -(xs >> 20); // case low(fracpart) = 0
		}
	} else {
		extra_exp = xs >> 20;
		fracpart = xs;
	}
	// now xs/2^20 * (-1)^x->sgn = extra_exp + low(fracpart)/2^20
	// with 0 <= low(fracpart) < 2^20

	qint64_t corr[1], exp2frac[1];
	q_exp2xs(exp2frac, fracpart, corr);
	// 2^(low(fracpart)/2^20) * 2^corr = exp2frac * (1 + e)
	// with |e| < 2^-251.192

	/* Now we have to multiply exp2frac by 2^reducted and divide
	   by 2^corr, thus multiply by 2^(reducted-corr) */
	corr->sgn ^= 1;
	add_qint(reducted, corr, reducted);
	/* Remark that the result is at most 2^-20 + 2^-103 < 2^-19.999.
	   Therefore the addition's rounding error is at most
	   2*ulp_256(2^-19.999) = 2^-274.
	*/

	qint64_t exp2red[1];
	q_exp2poly(exp2red, reducted);
	/* The polynomial evaluation incurs a relative error <= 2^-253.896:
	   exp2red = 2^reducted * (1 + eps) with |eps| <= 2^-253.896.
	*/

	mul_qint(r, exp2red, exp2frac);
	r->ex += extra_exp;
	/* We have the following errors:
	       * relative error < 14*2^-255 < 2^-251.192 for the product
	         exp2red*exp2frac
	       * relative error < 2^-253.896 for the approximation of 2^reducted
	       * absolute error < 2^-274 on the computation of reducted, which
	         translates into a relative error 2^(2^-274)-1 < 2^-274.528
	       * a relative error < 2^-251.192 for the approximation exp2frac
	   This yields a total relative error bounded by:
	   (1 + 2^-251.192)^2 * (1 + 2^-253.896) * (1 + 2^-274.528) - 1
	   <= 2^-250.085.
	*/
}

/**
 * @funcname q_extract
 *
 * @description
 * Extracts the odd integer m and the exponent e such that |x| = m*2^e, for a
 * nonzero finite long double x (CORE-MATH): the trailing zero bits of the
 * significand are shifted out, the exponent of a subnormal number being -16382.
 *
 * @params
 * @table
 * @row{e, int64_t *, [out] Where the exponent goes.}
 * @row{m, uint64_t *, [out] Where the odd integer goes.}
 * @row{x, long double, [in] The long double, finite and not zero.}
 * @endtable
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{cvt_x, const b80u80_t, @p x and its fields}
 * @row{shift, int, The number of trailing zero bits of the significand}
 * @row{exponent, int, The exponent of @p x}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBM_POWL_X86_64_Q_EXTRACT_01}: If @p x is a nonzero finite
 *   long double, @p q_extract() shall store at @p m an odd integer and at @p e
 *   an integer such that the magnitude of @p x is @p m times 2 raised to the
 *   power @p e.
 *   @traced_from{SRQ_LIBM_POW_004}
 *   @traces_to{LLRQ_LIBM_POWL_X86_64_Q_EXTRACT_01,
 *     LLRQ_LIBM_POWL_X86_64_Q_EXTRACT_02, LLRQ_LIBM_POWL_X86_64_Q_EXTRACT_03}
 *
 * @llr
 * - @llrid{LLRQ_LIBM_POWL_X86_64_Q_EXTRACT_01}: @p q_extract() shall set
 *   @p{cvt_x.f} to @p x, @p shift to the number of trailing zero bits of
 *   @p{cvt_x.m} (@p{__builtin_ctzll(cvt_x.m)}) and @p exponent to
 *   @p{(cvt_x.e & 0x7fff) - 16383}.
 *   @traced_from{HLRQ_LIBM_POWL_X86_64_Q_EXTRACT_01}
 * - @llrid{LLRQ_LIBM_POWL_X86_64_Q_EXTRACT_02}: If and only if @p exponent is
 *   then -16383, @p q_extract() shall set @p exponent to -16382.
 *   @traced_from{HLRQ_LIBM_POWL_X86_64_Q_EXTRACT_01}
 * - @llrid{LLRQ_LIBM_POWL_X86_64_Q_EXTRACT_03}: @p q_extract() shall then set
 *   @p{*e} to @p{exponent - (63 - shift)} and @p{*m} to @p{cvt_x.m >> shift}.
 *   @traced_from{HLRQ_LIBM_POWL_X86_64_Q_EXTRACT_01}
 *
 * @design
 * 1. Set @p{cvt_x.f} to @p x. @llrref{LLRQ_LIBM_POWL_X86_64_Q_EXTRACT_01}
 * 2. Set @p shift to @p{__builtin_ctzll(cvt_x.m)}.
 *    @llrref{LLRQ_LIBM_POWL_X86_64_Q_EXTRACT_01}
 * 3. Set @p exponent to @p{(cvt_x.e & 0x7fff) - 16383}.
 *    @llrref{LLRQ_LIBM_POWL_X86_64_Q_EXTRACT_01}
 * 4. If @p exponent is equal to @p -16383:
 *    @llrref{LLRQ_LIBM_POWL_X86_64_Q_EXTRACT_02}
 *    1. Set @p exponent to @p{exponent + 1}.
 * 5. Set @p{*e} to @p{exponent - (63 - shift)}.
 *    @llrref{LLRQ_LIBM_POWL_X86_64_Q_EXTRACT_03}
 * 6. Set @p{*m} to @p{cvt_x.m >> shift}.
 *    @llrref{LLRQ_LIBM_POWL_X86_64_Q_EXTRACT_03}
 *
 * @calls
 * None.
 */
static inline
void q_extract(int64_t* e, uint64_t* m, long double x) {
	const b80u80_t cvt_x = {.f = x};
	int shift = __builtin_ctzll(cvt_x.m);
	int exponent = (cvt_x.e & 0x7fff) - 16383;	
	if(exponent == -16383) {exponent++;}

	*e = exponent - (63 - shift);
	*m = cvt_x.m >> shift;
}

/**
 * @funcname q_extract65
 *
 * @description
 * Rounds the qint64_t number at z to the nearest number with a 65-bit
 * significand (ties away from zero) and stores at e the exponent of its lowest
 * bit that is 1 (CORE-MATH).
 *
 * @params
 * @table
 * @row{e, int64_t *, [out] Where the exponent goes.}
 * @row{z, const qint64_t *, [in] The number, normalized.}
 * @endtable
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{l, uint64_t, The lower 64 bits of the significand rounded to 65 bits}
 * @row{h, uint64_t, Its upper bit (and a carry)}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBM_POWL_X86_64_Q_EXTRACT65_01}: If the number at @p z is
 *   normalized, @p q_extract65() shall store at @p e the exponent of the lowest
 *   bit that is 1 of it rounded to a 65-bit significand, ties away from zero.
 *   @traced_from{SRQ_LIBM_POW_004}
 *   @traces_to{LLRQ_LIBM_POWL_X86_64_Q_EXTRACT65_01,
 *     LLRQ_LIBM_POWL_X86_64_Q_EXTRACT65_02,
 *     LLRQ_LIBM_POWL_X86_64_Q_EXTRACT65_03,
 *     LLRQ_LIBM_POWL_X86_64_Q_EXTRACT65_04}
 *
 * @llr
 * - @llrid{LLRQ_LIBM_POWL_X86_64_Q_EXTRACT65_01}: @p q_extract65() shall set
 *   @p l to @p{(z->hl >> 62) | (z->hh << 2)} and @p h to @p{z->hh >> 62}.
 *   @traced_from{HLRQ_LIBM_POWL_X86_64_Q_EXTRACT65_01}
 * - @llrid{LLRQ_LIBM_POWL_X86_64_Q_EXTRACT65_02}: If and only if @p{l & 1} is
 *   not 0, @p q_extract65() shall then set @p l to @p{l + 1}, and @p h to
 *   @p{h + 1} if @p l is then 0.
 *   @traced_from{HLRQ_LIBM_POWL_X86_64_Q_EXTRACT65_01}
 * - @llrid{LLRQ_LIBM_POWL_X86_64_Q_EXTRACT65_03}: If @p l is then 0,
 *   @p q_extract65() shall set @p{*e} to @p{z->ex + __builtin_ctzll(h) - 1}.
 *   @traced_from{HLRQ_LIBM_POWL_X86_64_Q_EXTRACT65_01}
 * - @llrid{LLRQ_LIBM_POWL_X86_64_Q_EXTRACT65_04}: If @p l is then not 0,
 *   @p q_extract65() shall set @p{*e} to @p{z->ex + __builtin_ctzll(l) - 65}.
 *   @traced_from{HLRQ_LIBM_POWL_X86_64_Q_EXTRACT65_01}
 *
 * @design
 * 1. Set @p l to @p{(z->hl >> 62) | (z->hh << 2)}.
 *    @llrref{LLRQ_LIBM_POWL_X86_64_Q_EXTRACT65_01}
 * 2. Set @p h to @p{z->hh >> 62}. @llrref{LLRQ_LIBM_POWL_X86_64_Q_EXTRACT65_01}
 * 3. If @p{l & 1} is not equal to @p 0:
 *    @llrref{LLRQ_LIBM_POWL_X86_64_Q_EXTRACT65_02}
 *    1. Set @p l to @p{l + 1}.
 *    2. If @p l is equal to @p 0:
 *       1. Set @p h to @p{h + 1}.
 * 4. If @p l is equal to @p 0: @llrref{LLRQ_LIBM_POWL_X86_64_Q_EXTRACT65_03}
 *    1. Set @p{*e} to @p{z->ex + __builtin_ctzll(h) - 1}.
 * 5. Otherwise: @llrref{LLRQ_LIBM_POWL_X86_64_Q_EXTRACT65_04}
 *    1. Set @p{*e} to @p{z->ex + __builtin_ctzll(l) - 65}.
 *
 * @calls
 * None.
 */
static inline
void q_extract65(int64_t* e, const qint64_t* z) {
	uint64_t l = (z->hl >> 62) | (z->hh << 2), h = z->hh >> 62;
	// now h has 2 bits and l has 64 bits, thus 66 bits in total
	if(l & 1) {l += 1; if(l == 0) {h++;}}

	if(l == 0) { // Bit 1 of h has weight z->ex
		*e = z->ex + __builtin_ctzll(h) - 1;
	} else {
		*e = z->ex + __builtin_ctzll(l) - 65;
	}
}

/**
 * @funcname check_rb
 *
 * @description
 * Tells whether x^y is exact or the midpoint of two long doubles with an
 * unbounded exponent range, from an approximation z of it within 2^-234.862
 * (CORE-MATH, after C. Lauter and V. Lefevre, An efficient rounding boundary
 * test for pow(x,y) in double precision, IEEE Transactions on Computers 58(2),
 * 2009): with |x| = m*2^E and |y| = n*2^F (m and n odd), x^y is such a number
 * only if m = 1 and E*y is an integer, or y is a positive integer of at most 41
 * or a small dyadic fraction whose power of the odd part m is a 65-bit number,
 * the lowest bit of z rounded to 65 bits then being at the exponent E*y.
 *
 * @params
 * @table
 * @row{x, long double, [in] The base, finite and not zero.}
 * @row{y, long double, [in] The exponent, finite and not zero.}
 * @row{z, const qint64_t *, [in] The approximation of the power.}
 * @endtable
 *
 * @return True if the power is exact or a midpoint, false if not.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{m, uint64_t, The odd part of |x|}
 * @row{E, int64_t, The exponent of |x| with @p m}
 * @row{n, uint64_t, The odd part of |y|}
 * @row{F, int64_t, The exponent of |y| with @p n}
 * @row{off, int64_t, The exponent of the lowest bit of the power, @p{n * (E >>
 *   (-F))}}
 * @row{G, int64_t, The exponent of the lowest bit of @p z rounded to 65 bits}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBM_POWL_X86_64_CHECK_RB_01}: If @p x raised to the power @p y
 *   is a long double or the midpoint of two long doubles, with an unbounded
 *   exponent range, and @p z is within 2 raised to the power -234.862 of it,
 *   @p check_rb() shall return true.
 *   @traced_from{SRQ_LIBM_POW_004}
 *   @traces_to{LLRQ_LIBM_POWL_X86_64_CHECK_RB_01,
 *     LLRQ_LIBM_POWL_X86_64_CHECK_RB_02, LLRQ_LIBM_POWL_X86_64_CHECK_RB_04,
 *     LLRQ_LIBM_POWL_X86_64_CHECK_RB_09, LLRQ_LIBM_POWL_X86_64_CHECK_RB_10}
 * - @hlrid{HLRQ_LIBM_POWL_X86_64_CHECK_RB_02}: If @p x raised to the power @p y
 *   is neither a long double nor the midpoint of two long doubles, with an
 *   unbounded exponent range, @p check_rb() shall return false.
 *   @traced_from{SRQ_LIBM_POW_004}
 *   @traces_to{LLRQ_LIBM_POWL_X86_64_CHECK_RB_01,
 *     LLRQ_LIBM_POWL_X86_64_CHECK_RB_03, LLRQ_LIBM_POWL_X86_64_CHECK_RB_04,
 *     LLRQ_LIBM_POWL_X86_64_CHECK_RB_05, LLRQ_LIBM_POWL_X86_64_CHECK_RB_06,
 *     LLRQ_LIBM_POWL_X86_64_CHECK_RB_07, LLRQ_LIBM_POWL_X86_64_CHECK_RB_08,
 *     LLRQ_LIBM_POWL_X86_64_CHECK_RB_09}
 *
 * @llr
 * - @llrid{LLRQ_LIBM_POWL_X86_64_CHECK_RB_01}: @p check_rb() shall call
 *   @p q_extract() once with @p{&E}, @p{&m} and @p x, and once with @p{&F},
 *   @p{&n} and @p y.
 *   @traced_from{HLRQ_LIBM_POWL_X86_64_CHECK_RB_01,
 *     HLRQ_LIBM_POWL_X86_64_CHECK_RB_02}
 * - @llrid{LLRQ_LIBM_POWL_X86_64_CHECK_RB_02}: If @p m is 1 and @p F is at
 *   least 0, @p check_rb() shall then return true.
 *   @traced_from{HLRQ_LIBM_POWL_X86_64_CHECK_RB_01}
 * - @llrid{LLRQ_LIBM_POWL_X86_64_CHECK_RB_03}: If @p m is 1 and @p F is not
 *   greater than -31, @p check_rb() shall then return false.
 *   @traced_from{HLRQ_LIBM_POWL_X86_64_CHECK_RB_02}
 * - @llrid{LLRQ_LIBM_POWL_X86_64_CHECK_RB_04}: If @p m is 1 and @p F is greater
 *   than -31 and less than 0, @p check_rb() shall then return true if @p{E &
 *   (((int64_t)1 << (-F)) - 1)} is 0 and false if it is not.
 *   @traced_from{HLRQ_LIBM_POWL_X86_64_CHECK_RB_01,
 *     HLRQ_LIBM_POWL_X86_64_CHECK_RB_02}
 * - @llrid{LLRQ_LIBM_POWL_X86_64_CHECK_RB_05}: If @p m is not 1 and @p y is
 *   less than 0, @p check_rb() shall then return false.
 *   @traced_from{HLRQ_LIBM_POWL_X86_64_CHECK_RB_02}
 * - @llrid{LLRQ_LIBM_POWL_X86_64_CHECK_RB_06}: If @p m is not 1, @p y is not
 *   less than 0, and @p F is greater than 5, @p n is greater than 41, or @p F
 *   is at least 0 and @p{n * (1 << F)} is greater than 41, @p check_rb() shall
 *   then return false.
 *   @traced_from{HLRQ_LIBM_POWL_X86_64_CHECK_RB_02}
 * - @llrid{LLRQ_LIBM_POWL_X86_64_CHECK_RB_07}: If @p m is not 1, @p y is not
 *   less than 0, @p F is not greater than 5, @p n is not greater than 41, and
 *   either @p F is less than 0 or @p{n * (1 << F)} is not greater than 41 and
 *   @p F is less than -5, @p check_rb() shall then return false.
 *   @traced_from{HLRQ_LIBM_POWL_X86_64_CHECK_RB_02}
 * - @llrid{LLRQ_LIBM_POWL_X86_64_CHECK_RB_08}: If @p m is not 1, @p y is not
 *   less than 0, @p F is not greater than 5, @p n is not greater than 41, and
 *   either @p F is less than 0 or @p{n * (1 << F)} is not greater than 41, @p F
 *   is not less than -5 and less than 0 and @p{E & (((int64_t)1 << (-F)) - 1)}
 *   is not 0, @p check_rb() shall then return false.
 *   @traced_from{HLRQ_LIBM_POWL_X86_64_CHECK_RB_02}
 * - @llrid{LLRQ_LIBM_POWL_X86_64_CHECK_RB_09}: If @p m is not 1, @p y is not
 *   less than 0, @p F is not greater than 5, @p n is not greater than 41, and
 *   either @p F is less than 0 or @p{n * (1 << F)} is not greater than 41, @p F
 *   is not less than -5 and less than 0 and @p{E & (((int64_t)1 << (-F)) - 1)}
 *   is 0, @p check_rb() shall then set @p off to @p{n * (E >> (-F))}, call
 *   @p q_extract65() once with @p{&G} and @p z, and return false if @p G is not
 *   @p off and true if it is.
 *   @traced_from{HLRQ_LIBM_POWL_X86_64_CHECK_RB_01,
 *     HLRQ_LIBM_POWL_X86_64_CHECK_RB_02}
 * - @llrid{LLRQ_LIBM_POWL_X86_64_CHECK_RB_10}: If @p m is not 1, @p y is not
 *   less than 0, @p F is not greater than 5, @p n is not greater than 41, and
 *   either @p F is less than 0 or @p{n * (1 << F)} is not greater than 41 and
 *   @p F is at least 0, @p check_rb() shall then return true.
 *   @traced_from{HLRQ_LIBM_POWL_X86_64_CHECK_RB_01}
 *
 * @design
 * 1. Call @p q_extract() with the arguments @p{&E}, @p{&m} and @p x.
 *    @llrref{LLRQ_LIBM_POWL_X86_64_CHECK_RB_01}
 * 2. Call @p q_extract() with the arguments @p{&F}, @p{&n} and @p y.
 *    @llrref{LLRQ_LIBM_POWL_X86_64_CHECK_RB_01}
 * 3. If @p m is equal to @p 1: @llrref{LLRQ_LIBM_POWL_X86_64_CHECK_RB_02},
 *    @llrref{LLRQ_LIBM_POWL_X86_64_CHECK_RB_03},
 *    @llrref{LLRQ_LIBM_POWL_X86_64_CHECK_RB_04}
 *    1. If @p F is greater than or equal to @p 0:
 *       @llrref{LLRQ_LIBM_POWL_X86_64_CHECK_RB_02}
 *       1. Return @p true.
 *    2. If @p F is less than or equal to @p -31:
 *       @llrref{LLRQ_LIBM_POWL_X86_64_CHECK_RB_03}
 *       1. Return @p false.
 *    3. Return @p true if @p{E & (((int64_t)1 << (-F)) - 1)} is equal to @p 0,
 *       and @p false if it is not. @llrref{LLRQ_LIBM_POWL_X86_64_CHECK_RB_04}
 * 4. If @p y is less than @p 0: @llrref{LLRQ_LIBM_POWL_X86_64_CHECK_RB_05}
 *    1. Return @p false.
 * 5. If @p F is greater than @p 5, or @p n is greater than @p 41, or @p F is
 *    greater than or equal to @p 0 and @p{n * (1 << F)} is greater than @p 41:
 *    @llrref{LLRQ_LIBM_POWL_X86_64_CHECK_RB_06}
 *    1. Return @p false.
 * 6. If @p F is less than @p -5: @llrref{LLRQ_LIBM_POWL_X86_64_CHECK_RB_07}
 *    1. Return @p false.
 * 7. If @p F is less than @p 0: @llrref{LLRQ_LIBM_POWL_X86_64_CHECK_RB_08},
 *    @llrref{LLRQ_LIBM_POWL_X86_64_CHECK_RB_09}
 *    1. If @p{E & (((int64_t)1 << (-F)) - 1)} is not equal to @p 0:
 *       @llrref{LLRQ_LIBM_POWL_X86_64_CHECK_RB_08}
 *       1. Return @p false.
 *    2. Set @p off to @p{n * (E >> (-F))}.
 *       @llrref{LLRQ_LIBM_POWL_X86_64_CHECK_RB_09}
 *    3. Call @p q_extract65() with the arguments @p{&G} and @p z.
 *       @llrref{LLRQ_LIBM_POWL_X86_64_CHECK_RB_09}
 *    4. If @p G is not equal to @p off:
 *       @llrref{LLRQ_LIBM_POWL_X86_64_CHECK_RB_09}
 *       1. Return @p false.
 * 8. Return @p true. @llrref{LLRQ_LIBM_POWL_X86_64_CHECK_RB_09},
 *    @llrref{LLRQ_LIBM_POWL_X86_64_CHECK_RB_10}
 *
 * @calls
 * - q_extract()
 * - q_extract65()
 */
static
bool check_rb(long double x, long double y, const qint64_t* z) {
	uint64_t m;
	int64_t E;
	q_extract(&E, &m, x); // |x| = m*2^E

	uint64_t n;
	int64_t F;
	q_extract(&F, &n, y); // |y| = n*2^F

	if (m == 1) { // This is exact iff E*n*2^F is in Z, that is 2^-F | E
		if(F >= 0) {
			return true;
		}
		if(F <= -31) {
			return false;
		}
		// Lower |F| bits of E must be 0 if exact.
		return !(E & (((int64_t)1 << (-F)) - 1));
	}

	/* x is not a power of 2 */	
	if(y < 0) {
		return false;
	}
	/* Since m is odd >= 3, the numerator of x^y contains some non-zero
	   power of m, thus cannot be a power of 2 */

	if(F > 5 || n > 41 || (F >= 0 && (n * (1 << F) > 41))) {
          return false; // y>41
	}
	/* If F > 5, then m^(2^F) >= 3^(2^6) which does not fit in 65 bits.
	   If n > 41, then m^n >= 3^42 which does not fit in 65 bits.
	   If F >= 0 and n*2^F > 41, then y is integer and m^y >= 3^42 too.
	*/

	if (F < -5) {
		return false;
	}
	/* We would have to extract at least 6 times an exact square root
	   from m, which is not possible for m < 2^64. */

	if(F < 0) {
		/* Since |x| = m*2^E with m odd, we have to be able to extract
		|F|
		   times an exact square root from m, and |F|
		       times an exact square
		   root from 2^E. The second condition requires 2^|F|
		       divides E. */
		if(E & (((int64_t)1 << (-F)) - 1)) {
			return false;
		}
		// 2^|F| does not divide E
		// Cannot overflow given the ranges.
		int64_t off = n * (E >> (-F));
		int64_t G;
		q_extract65(&G, z);
		// Finds G such that round65(z) = 2^G*k for some odd k
		if(G != off) {
			return false;
		}
		// The test 2^(G - E*y)k in 2Z + 1 in detectRoundingBoundaryCase
		// [2] becomes
		// G == E*y.
	}

	return true;
}

/**
 * @funcname exactify
 *
 * @description
 * Replaces the qint64_t number at a, which approximates a rounding boundary (a
 * number with a 65-bit significand) and is not subnormalized, by that boundary
 * exactly (CORE-MATH): its significand is rounded to 65 bits by the bit below
 * them (a carry out of hh renormalized), and the bits below them cleared.
 *
 * @params
 * @table
 * @row{a, qint64_t *, [in,out] The number, replaced in place.}
 * @endtable
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{oldhl, uint64_t, @p{a->hl} before the rounding}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBM_POWL_X86_64_EXACTIFY_01}: If the number at @p a is within
 *   2 raised to the power -66 of its magnitude of a number with a 65-bit
 *   significand, @p exactify() shall store that number at @p a.
 *   @traced_from{SRQ_LIBM_POW_004}
 *   @traces_to{LLRQ_LIBM_POWL_X86_64_EXACTIFY_01,
 *     LLRQ_LIBM_POWL_X86_64_EXACTIFY_02, LLRQ_LIBM_POWL_X86_64_EXACTIFY_03,
 *     LLRQ_LIBM_POWL_X86_64_EXACTIFY_04}
 *
 * @llr
 * - @llrid{LLRQ_LIBM_POWL_X86_64_EXACTIFY_01}: If and only if
 *   @p{(a->hl >> 62) & 1} is not 0, @p exactify() shall set @p oldhl to
 *   @p{a->hl} and @p{a->hl} to @p{a->hl + (1ull << 63)}.
 *   @traced_from{HLRQ_LIBM_POWL_X86_64_EXACTIFY_01}
 * - @llrid{LLRQ_LIBM_POWL_X86_64_EXACTIFY_02}: If @p{(a->hl >> 62) & 1} is not
 *   0 and @p{a->hl} is then less than @p oldhl, @p exactify() shall then set
 *   @p{a->hh} to @p{a->hh + 1}.
 *   @traced_from{HLRQ_LIBM_POWL_X86_64_EXACTIFY_01}
 * - @llrid{LLRQ_LIBM_POWL_X86_64_EXACTIFY_03}: If @p{(a->hl >> 62) & 1} is not
 *   0 and @p{a->hh} is then 0, @p exactify() shall then set @p{a->hh} to
 *   @p{1ull << 63} and @p{a->ex} to @p{a->ex + 1}.
 *   @traced_from{HLRQ_LIBM_POWL_X86_64_EXACTIFY_01}
 * - @llrid{LLRQ_LIBM_POWL_X86_64_EXACTIFY_04}: @p exactify() shall then set
 *   @p{a->hl} to @p{a->hl & 1ull << 63}, and @p{a->ll} and @p{a->lh} to 0.
 *   @traced_from{HLRQ_LIBM_POWL_X86_64_EXACTIFY_01}
 *
 * @design
 * 1. If @p{(a->hl >> 62) & 1} is not equal to @p 0:
 *    @llrref{LLRQ_LIBM_POWL_X86_64_EXACTIFY_01},
 *    @llrref{LLRQ_LIBM_POWL_X86_64_EXACTIFY_02},
 *    @llrref{LLRQ_LIBM_POWL_X86_64_EXACTIFY_03}
 *    1. Set @p oldhl to @p{a->hl}. @llrref{LLRQ_LIBM_POWL_X86_64_EXACTIFY_01}
 *    2. Set @p{a->hl} to @p{a->hl + (1ull << 63)}.
 *       @llrref{LLRQ_LIBM_POWL_X86_64_EXACTIFY_01}
 *    3. If @p{a->hl} is less than @p oldhl:
 *       @llrref{LLRQ_LIBM_POWL_X86_64_EXACTIFY_02}
 *       1. Set @p{a->hh} to @p{a->hh + 1}.
 *    4. If @p{a->hh} is equal to @p 0:
 *       @llrref{LLRQ_LIBM_POWL_X86_64_EXACTIFY_03}
 *       1. Set @p{a->hh} to @p{1ull << 63}.
 *       2. Set @p{a->ex} to @p{a->ex + 1}.
 * 2. Set @p{a->hl} to @p{a->hl & 1ull << 63}.
 *    @llrref{LLRQ_LIBM_POWL_X86_64_EXACTIFY_04}
 * 3. Set @p{a->ll} to @p 0, then @p{a->lh} to @p{a->ll}.
 *    @llrref{LLRQ_LIBM_POWL_X86_64_EXACTIFY_04}
 *
 * @calls
 * None.
 */
static inline
void exactify(qint64_t* a) {
	if((a->hl >> 62) & 1) {
		uint64_t oldhl = a->hl;
		a->hl += (1ull << 63);
		if(a->hl < oldhl) {
			a->hh++;
		}

		if(__builtin_expect(!a->hh, 0)) {
			a->hh = 1ull << 63;
			a->ex++;
		}
	}
	a->hl &= 1ull << 63; a->lh = a->ll = 0;
}

/**
 * @funcname is_integer
 *
 * @description
 * Tells whether the long double x is an integer (CORE-MATH): true from the
 * exponent 63 on (an ulp of 1 or more, with the infinities and the NaNs), for 0
 * and not for the other numbers less than 1 in magnitude, and otherwise when
 * the bits of the significand below the units are 0.
 *
 * @params
 * @table
 * @row{x, long double, [in] The long double.}
 * @endtable
 *
 * @return True if x is an integer, an infinity or a NaN, false if not.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{cvt, const b80u80_t, @p x and its fields}
 * @row{e, int, The exponent of @p x}
 * @row{u, uint64_t, The bits of the significand below the units}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBM_POWL_X86_64_IS_INTEGER_01}: If @p x is an integer (0
 *   included), an infinity or a NaN, @p is_integer() shall return true.
 *   @traced_from{SRQ_LIBM_POW_004}
 *   @traces_to{LLRQ_LIBM_POWL_X86_64_IS_INTEGER_01,
 *     LLRQ_LIBM_POWL_X86_64_IS_INTEGER_02, LLRQ_LIBM_POWL_X86_64_IS_INTEGER_03,
 *     LLRQ_LIBM_POWL_X86_64_IS_INTEGER_05}
 * - @hlrid{HLRQ_LIBM_POWL_X86_64_IS_INTEGER_02}: If @p x is finite and not an
 *   integer, @p is_integer() shall return false.
 *   @traced_from{SRQ_LIBM_POW_004}
 *   @traces_to{LLRQ_LIBM_POWL_X86_64_IS_INTEGER_01,
 *     LLRQ_LIBM_POWL_X86_64_IS_INTEGER_04, LLRQ_LIBM_POWL_X86_64_IS_INTEGER_06}
 *
 * @llr
 * - @llrid{LLRQ_LIBM_POWL_X86_64_IS_INTEGER_01}: @p is_integer() shall set
 *   @p{cvt.f} to @p x and @p e to @p{(cvt.e & 0x7fff) - 16383}.
 *   @traced_from{HLRQ_LIBM_POWL_X86_64_IS_INTEGER_01,
 *     HLRQ_LIBM_POWL_X86_64_IS_INTEGER_02}
 * - @llrid{LLRQ_LIBM_POWL_X86_64_IS_INTEGER_02}: If @p e is at least 63,
 *   @p is_integer() shall then return true.
 *   @traced_from{HLRQ_LIBM_POWL_X86_64_IS_INTEGER_01}
 * - @llrid{LLRQ_LIBM_POWL_X86_64_IS_INTEGER_03}: If @p e is not greater than -1
 *   and @p{cvt.m} is 0, @p is_integer() shall then return true.
 *   @traced_from{HLRQ_LIBM_POWL_X86_64_IS_INTEGER_01}
 * - @llrid{LLRQ_LIBM_POWL_X86_64_IS_INTEGER_04}: If @p e is not greater than -1
 *   and @p{cvt.m} is not 0, @p is_integer() shall then return false.
 *   @traced_from{HLRQ_LIBM_POWL_X86_64_IS_INTEGER_02}
 * - @llrid{LLRQ_LIBM_POWL_X86_64_IS_INTEGER_05}: If @p e is greater than -1 and
 *   less than 63 and @p{cvt.m << (e + 1)} is 0, @p is_integer() shall then
 *   return true, having set @p u to it.
 *   @traced_from{HLRQ_LIBM_POWL_X86_64_IS_INTEGER_01}
 * - @llrid{LLRQ_LIBM_POWL_X86_64_IS_INTEGER_06}: If @p e is greater than -1 and
 *   less than 63 and @p{cvt.m << (e + 1)} is not 0, @p is_integer() shall then
 *   return false, having set @p u to it.
 *   @traced_from{HLRQ_LIBM_POWL_X86_64_IS_INTEGER_02}
 *
 * @design
 * 1. Set @p{cvt.f} to @p x. @llrref{LLRQ_LIBM_POWL_X86_64_IS_INTEGER_01}
 * 2. Set @p e to @p{(cvt.e & 0x7fff) - 16383}.
 *    @llrref{LLRQ_LIBM_POWL_X86_64_IS_INTEGER_01}
 * 3. If @p e is greater than or equal to @p 63:
 *    @llrref{LLRQ_LIBM_POWL_X86_64_IS_INTEGER_02}
 *    1. Return @p true.
 * 4. Otherwise: @llrref{LLRQ_LIBM_POWL_X86_64_IS_INTEGER_03},
 *    @llrref{LLRQ_LIBM_POWL_X86_64_IS_INTEGER_04},
 *    @llrref{LLRQ_LIBM_POWL_X86_64_IS_INTEGER_05},
 *    @llrref{LLRQ_LIBM_POWL_X86_64_IS_INTEGER_06}
 *    1. If @p e is less than or equal to @p -1:
 *       @llrref{LLRQ_LIBM_POWL_X86_64_IS_INTEGER_03},
 *       @llrref{LLRQ_LIBM_POWL_X86_64_IS_INTEGER_04}
 *       1. Return @p true if @p{cvt.m} is equal to @p 0, and @p false if it is
 *          not.
 *    2. Otherwise: @llrref{LLRQ_LIBM_POWL_X86_64_IS_INTEGER_05},
 *       @llrref{LLRQ_LIBM_POWL_X86_64_IS_INTEGER_06}
 *       1. Set @p u to @p{cvt.m << (e + 1)}.
 *       2. Return @p true if @p u is equal to @p 0, and @p false if it is not.
 *
 * @calls
 * None.
 */
inline static
bool is_integer(long double x) {
	const b80u80_t cvt = {.f = x};
	int e = (cvt.e & 0x7fff) - 16383; // 2^e <= |x| < 2^(e+1)
	if (e >= 63) {
		return true; // ulp(x) >= ulp(2^63) = 1 thus x is integer
	} else {
		if (e <= -1) {
			return cvt.m == 0; // |x| < 1
		}
		// bit 0 of cvt.m has weight 2^(e-63)
		// thus bit 62-e corresponds to weight 1/2
		// we need the low 63-e bits to equal 000...000
		// now 0 <= e <= 62
		else {
			uint64_t u = cvt.m << (e + 1);
			return u == 0;
		}
	}
}

/**
 * @funcname is_odd_integer
 *
 * @description
 * Tells whether the long double x is an odd integer (CORE-MATH): not from the
 * exponent 64 on (an ulp of 2 or more) nor below 1 in magnitude, and otherwise
 * when the bit of the units is the last that is 1 of the significand.
 *
 * @params
 * @table
 * @row{x, long double, [in] The long double.}
 * @endtable
 *
 * @return True if x is an odd integer, false if not.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{cvt, const b80u80_t, @p x and its fields}
 * @row{e, int, The exponent of @p x}
 * @row{u, uint64_t, The significand from the bit of the units on}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBM_POWL_X86_64_IS_ODD_INTEGER_01}: If @p x is an odd integer,
 *   @p is_odd_integer() shall return true.
 *   @traced_from{SRQ_LIBM_POW_004}
 *   @traces_to{LLRQ_LIBM_POWL_X86_64_IS_ODD_INTEGER_01,
 *     LLRQ_LIBM_POWL_X86_64_IS_ODD_INTEGER_03}
 * - @hlrid{HLRQ_LIBM_POWL_X86_64_IS_ODD_INTEGER_02}: If @p x is not an odd
 *   integer, @p is_odd_integer() shall return false.
 *   @traced_from{SRQ_LIBM_POW_004}
 *   @traces_to{LLRQ_LIBM_POWL_X86_64_IS_ODD_INTEGER_01,
 *     LLRQ_LIBM_POWL_X86_64_IS_ODD_INTEGER_02,
 *     LLRQ_LIBM_POWL_X86_64_IS_ODD_INTEGER_04}
 *
 * @llr
 * - @llrid{LLRQ_LIBM_POWL_X86_64_IS_ODD_INTEGER_01}: @p is_odd_integer() shall
 *   set @p{cvt.f} to @p x and @p e to @p{(cvt.e & 0x7fff) - 16383}.
 *   @traced_from{HLRQ_LIBM_POWL_X86_64_IS_ODD_INTEGER_01,
 *     HLRQ_LIBM_POWL_X86_64_IS_ODD_INTEGER_02}
 * - @llrid{LLRQ_LIBM_POWL_X86_64_IS_ODD_INTEGER_02}: If @p e is at least 64, or
 *   not greater than -1, @p is_odd_integer() shall then return false.
 *   @traced_from{HLRQ_LIBM_POWL_X86_64_IS_ODD_INTEGER_02}
 * - @llrid{LLRQ_LIBM_POWL_X86_64_IS_ODD_INTEGER_03}: If @p e is greater than -1
 *   and less than 64 and @p{cvt.m << e} is @p{(uint64_t) 1 << 63},
 *   @p is_odd_integer() shall then return true, having set @p u to it.
 *   @traced_from{HLRQ_LIBM_POWL_X86_64_IS_ODD_INTEGER_01}
 * - @llrid{LLRQ_LIBM_POWL_X86_64_IS_ODD_INTEGER_04}: If @p e is greater than -1
 *   and less than 64 and @p{cvt.m << e} is not @p{(uint64_t) 1 << 63},
 *   @p is_odd_integer() shall then return false, having set @p u to it.
 *   @traced_from{HLRQ_LIBM_POWL_X86_64_IS_ODD_INTEGER_02}
 *
 * @design
 * 1. Set @p{cvt.f} to @p x. @llrref{LLRQ_LIBM_POWL_X86_64_IS_ODD_INTEGER_01}
 * 2. Set @p e to @p{(cvt.e & 0x7fff) - 16383}.
 *    @llrref{LLRQ_LIBM_POWL_X86_64_IS_ODD_INTEGER_01}
 * 3. If @p e is greater than or equal to @p 64:
 *    @llrref{LLRQ_LIBM_POWL_X86_64_IS_ODD_INTEGER_02}
 *    1. Return @p false.
 * 4. Otherwise: @llrref{LLRQ_LIBM_POWL_X86_64_IS_ODD_INTEGER_02},
 *    @llrref{LLRQ_LIBM_POWL_X86_64_IS_ODD_INTEGER_03},
 *    @llrref{LLRQ_LIBM_POWL_X86_64_IS_ODD_INTEGER_04}
 *    1. If @p e is less than or equal to @p -1:
 *       @llrref{LLRQ_LIBM_POWL_X86_64_IS_ODD_INTEGER_02}
 *       1. Return @p false.
 *    2. Otherwise: @llrref{LLRQ_LIBM_POWL_X86_64_IS_ODD_INTEGER_03},
 *       @llrref{LLRQ_LIBM_POWL_X86_64_IS_ODD_INTEGER_04}
 *       1. Set @p u to @p{cvt.m << e}.
 *       2. Return @p true if @p u is equal to @p{(uint64_t) 1 << 63}, and
 *          @p false if it is not.
 *
 * @calls
 * None.
 */
inline static
bool is_odd_integer(long double x) {
	const b80u80_t cvt = {.f = x};
	int e = (cvt.e & 0x7fff) - 16383; // 2^e <= |x| < 2^(e+1)
	if (e >= 64) {
		return false; // ulp(x) >= ulp(2^64) = 2 thus x is even
	} else {
		if (e <= -1) {
			return false; // |x| < 1
		}
		// bit 0 of cvt.m has weight 2^(e-63)
		// thus bit 63-e corresponds to weight 1
		// we need the low 64-e bits to equal 1000...000
		// now 0 <= e <= 63
		else {
			uint64_t u = cvt.m << e;
			return u == (uint64_t) 1 << 63;
		}
	}
}

/**
 * @funcname _isnan
 *
 * @description
 * Tells whether the long double x is a NaN (CORE-MATH): its exponent field all
 * ones and its significand, without the bit of the units, not 0.
 *
 * @params
 * @table
 * @row{x, long double, [in] The long double.}
 * @endtable
 *
 * @return 1 if x is a NaN, 0 if not.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{v, const b80u80_t, @p x and its fields}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBM_POWL_X86_64__ISNAN_01}: If @p x is a NaN, @p{_isnan()}
 *   shall return 1.
 *   @traced_from{SRQ_LIBM_POW_004}
 *   @traces_to{LLRQ_LIBM_POWL_X86_64__ISNAN_01,
 *     LLRQ_LIBM_POWL_X86_64__ISNAN_02}
 * - @hlrid{HLRQ_LIBM_POWL_X86_64__ISNAN_02}: If @p x is not a NaN, @p{_isnan()}
 *   shall return 0.
 *   @traced_from{SRQ_LIBM_POW_004}
 *   @traces_to{LLRQ_LIBM_POWL_X86_64__ISNAN_01,
 *     LLRQ_LIBM_POWL_X86_64__ISNAN_03}
 *
 * @llr
 * - @llrid{LLRQ_LIBM_POWL_X86_64__ISNAN_01}: @p{_isnan()} shall set @p{v.f} to
 *   @p x.
 *   @traced_from{HLRQ_LIBM_POWL_X86_64__ISNAN_01,
 *     HLRQ_LIBM_POWL_X86_64__ISNAN_02}
 * - @llrid{LLRQ_LIBM_POWL_X86_64__ISNAN_02}: If @p{v.e & 0x7fff} is @p{0x7fff}
 *   and @p{v.m << 1} is not 0, @p{_isnan()} shall then return 1.
 *   @traced_from{HLRQ_LIBM_POWL_X86_64__ISNAN_01}
 * - @llrid{LLRQ_LIBM_POWL_X86_64__ISNAN_03}: If @p{v.e & 0x7fff} is not
 *   @p{0x7fff} or @p{v.m << 1} is 0, @p{_isnan()} shall then return 0.
 *   @traced_from{HLRQ_LIBM_POWL_X86_64__ISNAN_02}
 *
 * @design
 * 1. Set @p{v.f} to @p x. @llrref{LLRQ_LIBM_POWL_X86_64__ISNAN_01}
 * 2. Return @p 1 if @p{v.e & 0x7fff} is equal to @p{0x7fff} and @p{v.m << 1} is
 *    not equal to @p 0, and @p 0 if not.
 *    @llrref{LLRQ_LIBM_POWL_X86_64__ISNAN_02},
 *    @llrref{LLRQ_LIBM_POWL_X86_64__ISNAN_03}
 *
 * @calls
 * None.
 */
inline static
int _isnan(long double x) {
	const b80u80_t v = {.f = x};
	return ((v.e & 0x7fff) == 0x7fff && (v.m << 1));
}

/**
 * @funcname _issnan
 *
 * @description
 * Tells whether the long double x is a signaling NaN (CORE-MATH): a NaN
 * (_isnan()) whose bit below the bit of the units, the quiet bit, is 0.
 *
 * @params
 * @table
 * @row{x, long double, [in] The long double.}
 * @endtable
 *
 * @return 1 if x is a signaling NaN, 0 if not.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{v, const b80u80_t, @p x and its fields}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBM_POWL_X86_64__ISSNAN_01}: If @p x is a signaling NaN,
 *   @p{_issnan()} shall return 1.
 *   @traced_from{SRQ_LIBM_POW_004}
 *   @traces_to{LLRQ_LIBM_POWL_X86_64__ISSNAN_01,
 *     LLRQ_LIBM_POWL_X86_64__ISSNAN_02}
 * - @hlrid{HLRQ_LIBM_POWL_X86_64__ISSNAN_02}: If @p x is not a signaling NaN,
 *   @p{_issnan()} shall return 0.
 *   @traced_from{SRQ_LIBM_POW_004}
 *   @traces_to{LLRQ_LIBM_POWL_X86_64__ISSNAN_01,
 *     LLRQ_LIBM_POWL_X86_64__ISSNAN_03}
 *
 * @llr
 * - @llrid{LLRQ_LIBM_POWL_X86_64__ISSNAN_01}: @p{_issnan()} shall set @p{v.f}
 *   to @p x and call @p{_isnan()} once with @p x.
 *   @traced_from{HLRQ_LIBM_POWL_X86_64__ISSNAN_01,
 *     HLRQ_LIBM_POWL_X86_64__ISSNAN_02}
 * - @llrid{LLRQ_LIBM_POWL_X86_64__ISSNAN_02}: If @p{_isnan()} returns a value
 *   other than 0 and @p{(int64_t)(v.m << 1)} is greater than 0, @p{_issnan()}
 *   shall return 1.
 *   @traced_from{HLRQ_LIBM_POWL_X86_64__ISSNAN_01}
 * - @llrid{LLRQ_LIBM_POWL_X86_64__ISSNAN_03}: If @p{_isnan()} returns 0, or
 *   @p{(int64_t)(v.m << 1)} is not greater than 0, @p{_issnan()} shall
 *   return 0.
 *   @traced_from{HLRQ_LIBM_POWL_X86_64__ISSNAN_02}
 *
 * @design
 * 1. Set @p{v.f} to @p x. @llrref{LLRQ_LIBM_POWL_X86_64__ISSNAN_01}
 * 2. Call @p{_isnan()} with the argument @p x; return @p 1 if its result is not
 *    equal to @p 0 and @p{(int64_t)(v.m << 1)} is greater than @p 0, and @p 0
 *    if not. @llrref{LLRQ_LIBM_POWL_X86_64__ISSNAN_01},
 *    @llrref{LLRQ_LIBM_POWL_X86_64__ISSNAN_02},
 *    @llrref{LLRQ_LIBM_POWL_X86_64__ISSNAN_03}
 *
 * @calls
 * - `_isnan()`
 */
inline static
int _issnan(long double x) {
	const b80u80_t v = {.f = x};
	return _isnan(x) && ((int64_t)(v.m << 1) > 0);
}

/**
 * @funcname accurate_path
 *
 * @description
 * Computes x^y on 256 bits, for powl() when its fast path fails or x is
 * subnormal (CORE-MATH): y*log2|x| with q_log2pow(), its exponent 15 or more
 * giving an overflow or an underflow, then 2 raised to it with q_exp2() (an
 * exponent of -16448 or less underflows); the result is subnormalized and
 * rounded with qint_told() in the current direction. When qint_told() finds the
 * rounding hard and check_rb() finds x^y exact or a midpoint, the result is
 * made exactly that boundary (exactify()) and rounded again, the exception
 * flags of before the fast path (inex) being restored if it is exact and
 * normal; otherwise the result is inexact, and underflows if it is subnormal.
 *
 * @params
 * @table
 * @row{x, long double, [in] The base.}
 * @row{y, long double, [in] The exponent.}
 * @row{inex, fexcept_t, [in] The exception flags before the fast path, from
 *   @p get_flag().}
 * @row{invert, bool, [in] True if the result is negative.}
 * @endtable
 *
 * @return x raised to the power y, rounded, or an infinity, or 0 or the
 * smallest subnormal number.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{q_r, qint64_t[1], y*log2|x|, then x^y}
 * @row{limit, long double, The value whose product underflows or overflows,
 *   with the sign of the result}
 * @row{rm, unsigned, The rounding direction}
 * @row{subqr, qint64_t[1], The result, subnormalized}
 * @row{extralow, uint64_t[1], The bits below the result}
 * @row{exact_if_hard, bool, True if x^y is exact or a midpoint}
 * @row{hard, bool, True if the rounding may be wrong}
 * @row{r, long double, The result, rounded}
 * @row{cvt_r, b80u80_t, @p r and its fields}
 * @row{restore_flags, bool, True if the result is exact and normal}
 * @row{cvt, b80u80_t, The returned long double and its fields (one in each of
 *   the two branches that return)}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBM_POWL_X86_64_ACCURATE_PATH_01}: If @p x raised to the power
 *   @p y is neither exact nor the midpoint of two long doubles and its exponent
 *   is from -16447 to 32767, @p accurate_path() shall return it rounded in the
 *   current rounding direction, negative if @p invert is true and positive if
 *   it is not, and raise @p{FE_INEXACT}, and @p{FE_UNDERFLOW} too if the result
 *   is subnormal.
 *   @traced_from{SRQ_LIBM_POW_004}
 *   @traces_to{LLRQ_LIBM_POWL_X86_64_ACCURATE_PATH_01,
 *     LLRQ_LIBM_POWL_X86_64_ACCURATE_PATH_04,
 *     LLRQ_LIBM_POWL_X86_64_ACCURATE_PATH_06,
 *     LLRQ_LIBM_POWL_X86_64_ACCURATE_PATH_11}
 * - @hlrid{HLRQ_LIBM_POWL_X86_64_ACCURATE_PATH_02}: If @p x raised to the power
 *   @p y is exact or the midpoint of two long doubles, @p accurate_path() shall
 *   return it rounded in the current direction, with the sign given by
 *   @p invert, and set the exception flags to @p inex if the result is an exact
 *   normal long double.
 *   @traced_from{SRQ_LIBM_POW_004}
 *   @traces_to{LLRQ_LIBM_POWL_X86_64_ACCURATE_PATH_01,
 *     LLRQ_LIBM_POWL_X86_64_ACCURATE_PATH_04,
 *     LLRQ_LIBM_POWL_X86_64_ACCURATE_PATH_06,
 *     LLRQ_LIBM_POWL_X86_64_ACCURATE_PATH_07,
 *     LLRQ_LIBM_POWL_X86_64_ACCURATE_PATH_08,
 *     LLRQ_LIBM_POWL_X86_64_ACCURATE_PATH_09,
 *     LLRQ_LIBM_POWL_X86_64_ACCURATE_PATH_10}
 * - @hlrid{HLRQ_LIBM_POWL_X86_64_ACCURATE_PATH_03}: If @p y times the base 2
 *   logarithm of the magnitude of @p x is at least 2 raised to the power 15,
 *   @p accurate_path() shall return 2 raised to the power 16384, negative if
 *   @p invert is true, rounded (an infinity, raising @p{FE_OVERFLOW}, when the
 *   rounding direction is to nearest).
 *   @traced_from{SRQ_LIBM_POW_004}
 *   @traces_to{LLRQ_LIBM_POWL_X86_64_ACCURATE_PATH_01,
 *     LLRQ_LIBM_POWL_X86_64_ACCURATE_PATH_03,
 *     LLRQ_LIBM_POWL_X86_64_ACCURATE_PATH_13}
 * - @hlrid{HLRQ_LIBM_POWL_X86_64_ACCURATE_PATH_04}: If @p y times the base 2
 *   logarithm of the magnitude of @p x is not greater than -2 raised to the
 *   power 15, or @p x raised to the power @p y is less than 2 raised to the
 *   power -16447, @p accurate_path() shall return 2 raised to the power -16447,
 *   negative if @p invert is true, rounded (0, raising @p{FE_UNDERFLOW}, when
 *   the rounding direction is to nearest).
 *   @traced_from{SRQ_LIBM_POW_004}
 *   @traces_to{LLRQ_LIBM_POWL_X86_64_ACCURATE_PATH_01,
 *     LLRQ_LIBM_POWL_X86_64_ACCURATE_PATH_02,
 *     LLRQ_LIBM_POWL_X86_64_ACCURATE_PATH_04,
 *     LLRQ_LIBM_POWL_X86_64_ACCURATE_PATH_05,
 *     LLRQ_LIBM_POWL_X86_64_ACCURATE_PATH_12,
 *     LLRQ_LIBM_POWL_X86_64_ACCURATE_PATH_14}
 *
 * @llr
 * - @llrid{LLRQ_LIBM_POWL_X86_64_ACCURATE_PATH_01}: @p accurate_path() shall
 *   call @p q_log2pow() once with @p q_r, @p x and @p y.
 *   @traced_from{HLRQ_LIBM_POWL_X86_64_ACCURATE_PATH_01,
 *     HLRQ_LIBM_POWL_X86_64_ACCURATE_PATH_02,
 *     HLRQ_LIBM_POWL_X86_64_ACCURATE_PATH_03,
 *     HLRQ_LIBM_POWL_X86_64_ACCURATE_PATH_04}
 * - @llrid{LLRQ_LIBM_POWL_X86_64_ACCURATE_PATH_02}: If @p{q_r->ex} is at least
 *   15 and @p{q_r->sgn} is not 0, and @p invert is true, @p accurate_path()
 *   shall return @p{-0x1p-16445L * .25L}.
 *   @traced_from{HLRQ_LIBM_POWL_X86_64_ACCURATE_PATH_04}
 * - @llrid{LLRQ_LIBM_POWL_X86_64_ACCURATE_PATH_03}: If @p{q_r->ex} is at least
 *   15 and @p{q_r->sgn} is 0, and @p invert is true, @p accurate_path() shall
 *   return @p{-0x1p16383L * 2L}.
 *   @traced_from{HLRQ_LIBM_POWL_X86_64_ACCURATE_PATH_03}
 * - @llrid{LLRQ_LIBM_POWL_X86_64_ACCURATE_PATH_04}: If @p{q_r->ex} is less than
 *   15, @p accurate_path() shall call @p q_exp2() once with @p q_r and @p q_r,
 *   and set @p rm to the result of @p get_rounding_mode(), called once.
 *   @traced_from{HLRQ_LIBM_POWL_X86_64_ACCURATE_PATH_01,
 *     HLRQ_LIBM_POWL_X86_64_ACCURATE_PATH_02,
 *     HLRQ_LIBM_POWL_X86_64_ACCURATE_PATH_04}
 * - @llrid{LLRQ_LIBM_POWL_X86_64_ACCURATE_PATH_05}: If @p{q_r->ex} is less than
 *   15 and @p{q_r->ex} is then not greater than -16448, and @p invert is true,
 *   @p accurate_path() shall return @p{-0x1p-16445L * .25L}.
 *   @traced_from{HLRQ_LIBM_POWL_X86_64_ACCURATE_PATH_04}
 * - @llrid{LLRQ_LIBM_POWL_X86_64_ACCURATE_PATH_06}: If @p{q_r->ex} is less than
 *   15 and @p{q_r->ex} is then greater than -16448 after @p q_exp2(),
 *   @p accurate_path() shall then set @p{extralow[0]} to 0, call
 *   @p qint_subnormalize() once with @p subqr, @p extralow and @p q_r, set
 *   @p exact_if_hard to the result of @p check_rb() called once with @p x, @p y
 *   and @p q_r, @p hard to false, @p r to the result of @p qint_told() called
 *   once with @p subqr, @p{*extralow}, @p rm, @p invert and @p{&hard}, and
 *   @p{cvt_r.f} to @p r.
 *   @traced_from{HLRQ_LIBM_POWL_X86_64_ACCURATE_PATH_01,
 *     HLRQ_LIBM_POWL_X86_64_ACCURATE_PATH_02}
 * - @llrid{LLRQ_LIBM_POWL_X86_64_ACCURATE_PATH_07}: If @p{q_r->ex} is less than
 *   15 and @p{q_r->ex} is then greater than -16448 after @p q_exp2(), and
 *   @p hard and @p exact_if_hard are true, @p accurate_path() shall then call
 *   @p exactify() once with @p q_r and @p qint_subnormalize() once with
 *   @p subqr, @p extralow and @p q_r, and set @p restore_flags to true if
 *   @p{cvt_r.e & 0x7fff} is not @p{0x7fff} and @p{subqr->hl} and @p{subqr->lh}
 *   are 0, and to false if not.
 *   @traced_from{HLRQ_LIBM_POWL_X86_64_ACCURATE_PATH_02}
 * - @llrid{LLRQ_LIBM_POWL_X86_64_ACCURATE_PATH_08}: If @p{q_r->ex} is less than
 *   15 and @p{q_r->ex} is then greater than -16448 after @p q_exp2(), and
 *   @p hard and @p exact_if_hard are true, and @p restore_flags is true,
 *   @p accurate_path() shall then call @p set_flag() once with @p inex.
 *   @traced_from{HLRQ_LIBM_POWL_X86_64_ACCURATE_PATH_02}
 * - @llrid{LLRQ_LIBM_POWL_X86_64_ACCURATE_PATH_09}: If @p{q_r->ex} is less than
 *   15 and @p{q_r->ex} is then greater than -16448 after @p q_exp2(), and
 *   @p hard and @p exact_if_hard are true, and @p restore_flags is false,
 *   @p accurate_path() shall then call @p feraiseexcept() once with
 *   @p{FE_INEXACT}.
 *   @traced_from{HLRQ_LIBM_POWL_X86_64_ACCURATE_PATH_02}
 * - @llrid{LLRQ_LIBM_POWL_X86_64_ACCURATE_PATH_10}: If @p{q_r->ex} is less than
 *   15 and @p{q_r->ex} is then greater than -16448 after @p q_exp2(), and
 *   @p hard and @p exact_if_hard are true, @p accurate_path() shall then set
 *   @p{cvt.f} to the result of @p qint_told() called once with @p subqr,
 *   @p{*extralow}, @p rm, @p invert and @p{&hard}, call @p feraiseexcept() once
 *   with @p{FE_UNDERFLOW} if and only if @p{cvt.e & 0x7fff} is 0 and
 *   @p restore_flags is false, and return @p{cvt.f}.
 *   @traced_from{HLRQ_LIBM_POWL_X86_64_ACCURATE_PATH_02}
 * - @llrid{LLRQ_LIBM_POWL_X86_64_ACCURATE_PATH_11}: If @p{q_r->ex} is less than
 *   15 and @p{q_r->ex} is then greater than -16448 after @p q_exp2(), and
 *   @p hard or @p exact_if_hard is false, @p accurate_path() shall then set
 *   @p{cvt.f} to @p r, call @p feraiseexcept() once with @p{FE_INEXACT}, and
 *   once with @p{FE_UNDERFLOW} if and only if @p{cvt.e & 0x7fff} is 0, and
 *   return @p r.
 *   @traced_from{HLRQ_LIBM_POWL_X86_64_ACCURATE_PATH_01}
 * - @llrid{LLRQ_LIBM_POWL_X86_64_ACCURATE_PATH_12}: If @p{q_r->ex} is less than
 *   15 and @p{q_r->ex} is then not greater than -16448, and @p invert is false,
 *   @p accurate_path() shall return @p{0x1p-16445L * .25L}.
 *   @traced_from{HLRQ_LIBM_POWL_X86_64_ACCURATE_PATH_04}
 * - @llrid{LLRQ_LIBM_POWL_X86_64_ACCURATE_PATH_13}: If @p{q_r->ex} is at least
 *   15 and @p{q_r->sgn} is 0, and @p invert is false, @p accurate_path() shall
 *   return @p{0x1p16383L * 2L}.
 *   @traced_from{HLRQ_LIBM_POWL_X86_64_ACCURATE_PATH_03}
 * - @llrid{LLRQ_LIBM_POWL_X86_64_ACCURATE_PATH_14}: If @p{q_r->ex} is at least
 *   15 and @p{q_r->sgn} is not 0, and @p invert is false, @p accurate_path()
 *   shall return @p{0x1p-16445L * .25L}.
 *   @traced_from{HLRQ_LIBM_POWL_X86_64_ACCURATE_PATH_04}
 *
 * @design
 * 1. Call @p q_log2pow() with the arguments @p q_r, @p x and @p y.
 *    @llrref{LLRQ_LIBM_POWL_X86_64_ACCURATE_PATH_01}
 * 2. If @p{q_r->ex} is greater than or equal to @p 15:
 *    @llrref{LLRQ_LIBM_POWL_X86_64_ACCURATE_PATH_02},
 *    @llrref{LLRQ_LIBM_POWL_X86_64_ACCURATE_PATH_03},
 *    @llrref{LLRQ_LIBM_POWL_X86_64_ACCURATE_PATH_13},
 *    @llrref{LLRQ_LIBM_POWL_X86_64_ACCURATE_PATH_14}
 *    1. If @p{q_r->sgn} is not equal to @p 0:
 *       @llrref{LLRQ_LIBM_POWL_X86_64_ACCURATE_PATH_02},
 *       @llrref{LLRQ_LIBM_POWL_X86_64_ACCURATE_PATH_14}
 *       1. If @p invert is true:
 *          @llrref{LLRQ_LIBM_POWL_X86_64_ACCURATE_PATH_02}
 *          1. Set @p limit to @p{-0x1p-16445L}.
 *       2. Otherwise: @llrref{LLRQ_LIBM_POWL_X86_64_ACCURATE_PATH_14}
 *          1. Set @p limit to @p{0x1p-16445L}.
 *       3. Return @p{limit * .25L}.
 *          @llrref{LLRQ_LIBM_POWL_X86_64_ACCURATE_PATH_02},
 *          @llrref{LLRQ_LIBM_POWL_X86_64_ACCURATE_PATH_14}
 *    2. Otherwise: @llrref{LLRQ_LIBM_POWL_X86_64_ACCURATE_PATH_03},
 *       @llrref{LLRQ_LIBM_POWL_X86_64_ACCURATE_PATH_13}
 *       1. If @p invert is true:
 *          @llrref{LLRQ_LIBM_POWL_X86_64_ACCURATE_PATH_03}
 *          1. Set @p limit to @p{-0x1p16383L}.
 *       2. Otherwise: @llrref{LLRQ_LIBM_POWL_X86_64_ACCURATE_PATH_13}
 *          1. Set @p limit to @p{0x1p16383L}.
 *       3. Return @p{limit * 2L}.
 *          @llrref{LLRQ_LIBM_POWL_X86_64_ACCURATE_PATH_03},
 *          @llrref{LLRQ_LIBM_POWL_X86_64_ACCURATE_PATH_13}
 * 3. Call @p q_exp2() with the arguments @p q_r and @p q_r.
 *    @llrref{LLRQ_LIBM_POWL_X86_64_ACCURATE_PATH_04}
 * 4. Call @p get_rounding_mode(), and store the result in @p rm.
 *    @llrref{LLRQ_LIBM_POWL_X86_64_ACCURATE_PATH_04}
 * 5. If @p{q_r->ex} is less than or equal to @p -16448:
 *    @llrref{LLRQ_LIBM_POWL_X86_64_ACCURATE_PATH_05},
 *    @llrref{LLRQ_LIBM_POWL_X86_64_ACCURATE_PATH_12}
 *    1. If @p invert is true: @llrref{LLRQ_LIBM_POWL_X86_64_ACCURATE_PATH_05}
 *       1. Set @p limit to @p{-0x1p-16445L}.
 *    2. Otherwise: @llrref{LLRQ_LIBM_POWL_X86_64_ACCURATE_PATH_12}
 *       1. Set @p limit to @p{0x1p-16445L}.
 *    3. Return @p{limit * .25L}.
 *       @llrref{LLRQ_LIBM_POWL_X86_64_ACCURATE_PATH_05},
 *       @llrref{LLRQ_LIBM_POWL_X86_64_ACCURATE_PATH_12}
 * 6. Set @p{extralow[0]} to @p 0.
 *    @llrref{LLRQ_LIBM_POWL_X86_64_ACCURATE_PATH_06}
 * 7. Call @p qint_subnormalize() with the arguments @p subqr, @p extralow and
 *    @p q_r. @llrref{LLRQ_LIBM_POWL_X86_64_ACCURATE_PATH_06}
 * 8. Call @p check_rb() with the arguments @p x, @p y and @p q_r, and store the
 *    result in @p exact_if_hard.
 *    @llrref{LLRQ_LIBM_POWL_X86_64_ACCURATE_PATH_06}
 * 9. Set @p hard to @p false. @llrref{LLRQ_LIBM_POWL_X86_64_ACCURATE_PATH_06}
 * 10. Call @p qint_told() with the arguments @p subqr, @p{*extralow}, @p rm,
 *     @p invert and @p{&hard}, and store the result in @p r.
 *     @llrref{LLRQ_LIBM_POWL_X86_64_ACCURATE_PATH_06}
 * 11. Set @p{cvt_r.f} to @p r. @llrref{LLRQ_LIBM_POWL_X86_64_ACCURATE_PATH_06}
 * 12. If @p hard is true and @p exact_if_hard is true:
 *     @llrref{LLRQ_LIBM_POWL_X86_64_ACCURATE_PATH_07},
 *     @llrref{LLRQ_LIBM_POWL_X86_64_ACCURATE_PATH_08},
 *     @llrref{LLRQ_LIBM_POWL_X86_64_ACCURATE_PATH_09},
 *     @llrref{LLRQ_LIBM_POWL_X86_64_ACCURATE_PATH_10}
 *     1. Call @p exactify() with the argument @p q_r.
 *        @llrref{LLRQ_LIBM_POWL_X86_64_ACCURATE_PATH_07}
 *     2. Call @p qint_subnormalize() with the arguments @p subqr, @p extralow
 *        and @p q_r. @llrref{LLRQ_LIBM_POWL_X86_64_ACCURATE_PATH_07}
 *     3. Set @p restore_flags to @p true if @p{cvt_r.e & 0x7fff} is not equal
 *        to @p{0x7fff}, @p{subqr->hl} is equal to @p 0 and @p{subqr->lh} is
 *        equal to @p 0, and to @p false if not.
 *        @llrref{LLRQ_LIBM_POWL_X86_64_ACCURATE_PATH_07}
 *     4. If @p restore_flags is true:
 *        @llrref{LLRQ_LIBM_POWL_X86_64_ACCURATE_PATH_08}
 *        1. Call @p set_flag() with the argument @p inex.
 *     5. Otherwise: @llrref{LLRQ_LIBM_POWL_X86_64_ACCURATE_PATH_09}
 *        1. Call @p feraiseexcept() with the argument @p{FE_INEXACT}.
 *     6. Call @p qint_told() with the arguments @p subqr, @p{*extralow}, @p rm,
 *        @p invert and @p{&hard}, and store the result in @p{cvt.f}.
 *        @llrref{LLRQ_LIBM_POWL_X86_64_ACCURATE_PATH_10}
 *     7. If @p{cvt.e & 0x7fff} is equal to @p 0 and @p restore_flags is false:
 *        @llrref{LLRQ_LIBM_POWL_X86_64_ACCURATE_PATH_10}
 *        1. Call @p feraiseexcept() with the argument @p{FE_UNDERFLOW}.
 *     8. Return @p{cvt.f}. @llrref{LLRQ_LIBM_POWL_X86_64_ACCURATE_PATH_10}
 * 13. Otherwise: @llrref{LLRQ_LIBM_POWL_X86_64_ACCURATE_PATH_11}
 *     1. Set @p{cvt.f} to @p r.
 *     2. Call @p feraiseexcept() with the argument @p{FE_INEXACT}.
 *     3. If @p{cvt.e & 0x7fff} is equal to @p 0:
 *        1. Call @p feraiseexcept() with the argument @p{FE_UNDERFLOW}.
 *     4. Return @p r.
 *
 * @calls
 * - q_log2pow()
 * - q_exp2()
 * - get_rounding_mode()
 * - qint_subnormalize()
 * - check_rb()
 * - qint_told()
 * - exactify()
 * - set_flag()
 * - feraiseexcept()
 */
__attribute__((cold))
static
long double accurate_path(long double x, long double y, fexcept_t inex,
    bool invert) {
	long double limit;
	qint64_t q_r[1]; q_log2pow(q_r, x, y);
	// q_r = y*log2|x| * (1 + eps_log) with |eps_log| < 2^-249.334

	if(q_r->ex >= 15) {
		// |q_r| >= 2^15 thus |y*log2|x|| >= 2^15/(1 + 2^-249.334) >
		// 32767
		if(q_r->sgn) { // y*log2|x| < -32768: underflow
			if (invert) {
				limit = -0x1p-16445L;
			} else {
				limit = 0x1p-16445L;
			}
			return limit * .25L;
		} else { // y*log2|x| > 32767: overflow
			if (invert) {
				limit = -0x1p16383L;
			} else {
				limit = 0x1p16383L;
			}
			return limit * 2L;
		}
	}

	q_exp2(q_r, q_r);
	/* q_r = 2^(q_r_in) * (1 + eps_exp) with |eps_exp| < 2^-250.085
	   and since q_r_in = y*log2|x| * (1 + eps_log)
	   with |eps_log| < 2^-249.334, and |q_r_in| < 2^15,
	   we have:
	   q_r_in = y*log2|x| + eps with |eps| < 2^15*|eps_log| < 2^-234.334,

	   thus q_r = |x|^y * (1 + eps_pow)

	   with |eps_pow| = |(1 + eps_exp) * 2^eps - 1| < 2^-234.862
	*/

	unsigned rm = get_rounding_mode();

	qint64_t subqr[1];
	if(q_r->ex <= -16448) { 
		/* If q_r->ex = -16447 we may still really have exponent -16446
		because
		   of errors, then round to 1p-16445.
		*/
		if (invert) {
			limit = -0x1p-16445L;
		} else {
			limit = 0x1p-16445L;
		}
		return limit * .25L;
	}

	uint64_t extralow[1] = {0};
	// Extra-low limb to avoid loss of precision
	// when the final result is denormal. 
	qint_subnormalize(subqr, extralow, q_r);
	// In corner cases, qint_subnormalize creates a relative error 2^-255.
	// This
	// implies that the total relative error is at most
	// 2^-234.862 + 2^-255 + 2^-255 * 2^-234.862 <= 2^-234.861

	bool exact_if_hard = __builtin_expect(check_rb(x,y,q_r),0);
	bool hard = false;
	long double r = qint_told(subqr, *extralow, rm, invert, &hard);
	b80u80_t cvt_r = {.f = r};

	/* Assume that (x,y) is a hard case in the sense that the accurate path
	   rounding test fails. Assume further that (x,y) is potentially exact
	   or
	   midpoint, i.e. is in the set S defined in reference [2] for double
	   precision. For extended double the inputs (x,y) such that x^y is
	   exact or midpoint satisfy necessarily one of the following:

	   (a) x=2^k and y integer
	   (b) y integer, 2 <= y <= 41 (2 <= y <= 40 if x^y is exact)
	   (c) x=m*2^E and y=n*2^F with -5 <= F <= -1 and 3 <= n <= 41,
	       n odd (with n <= 40 if x^y is exact)

	   Let us note z the approximation we computed. We know that for some
	   rounding
	   boundary r, |z - r| <= (2^-234 + 2^-254)|z| because the rounding test
	   failed. We also know that |z - x^y| <= 2^-234.861|z|. Thus we have
	   x^y = z * (1 + eps) with |eps| <= 2^-234.861, or |x^y/z - 1| <=
	   2^-234.861.
	   This implies that |x^y - r| <= (2^-234.861 + 2^-234 + 2^-254)|z|, or
	   |x^y - r| <= (2^-234.861+2^-234+2^-254)/(1-2^-234.861) |x^y|
	             <= 2^-233.367 |x^y|.

	   If we list with BaCSeL all cases where |x^y - r| <= 2^-233.367 |x^y|,
	   we may be able to certify that in all these cases, x^y is exact. When
	   run with parameter m, BaCSeL will output all pairs (x,y) in S at
	   distance
	   less than 2^-m ulp(r') from a rounding boundary r'.
	   Since |x^y - r| <= 2^-233.367 |x^y| implies |x^y - r| <= 2^-169.367
	   ulp(r),
	   taking m=169 ensures we miss no hard case in S.
	   (It is obvious that r = r' whenever the discussed situation arises.
	   The argument above applies even when x^y is subnormal. Indeed,
	   subnormal
	   rounding boundaries are a subset of the boundaries considered by
	   BaCSeL.)
	*/

	if(hard && exact_if_hard) {
		/* If we are here, then either the rounding mode is not
		FE_TONEAREST
		   and we are on an exact number, or rm ==
		       FE_TONEAREST and we are near a
		   rounding boundary. 
		*/

		exactify(q_r);
		// Makes an exact rounding boundary out of q_r on unbounded
		// exponent range

		qint_subnormalize(subqr,extralow, q_r);

		bool restore_flags = ((cvt_r.e & 0x7fff) != 0x7fff) &&
		    !subqr->hl && !subqr->lh;
		// restore the inexact flag
		if( restore_flags ) {
			set_flag (inex);
		} else {
			feraiseexcept(FE_INEXACT);
		}

		/* If the result overflows, even if it would be exact with an
		unbounded
		   exponent range,
		       the inexact flag must not be cleared. The mantissa checks
		   are there to check if the result is exact even accounting for
		   subnormalization.
		*/
		b80u80_t cvt = {.f = qint_told(subqr,*extralow, rm, invert,
		    &hard)};
		// We return a non-exact subnormal
		if((cvt.e & 0x7fff) == 0 && !restore_flags) {
			feraiseexcept(FE_UNDERFLOW);
		}

		return cvt.f;
	}

	else {
		b80u80_t cvt = {.f = r};
		feraiseexcept(FE_INEXACT);
		if((cvt.e & 0x7fff) == 0) { // We return a non-exact subnormal
			feraiseexcept(FE_UNDERFLOW);
		}
		return r;
	}

}

/**
 * @funcname powl
 *
 * @description
 * Computes x raised to the power y (C standard), for the long double of x86_64
 * (the 80-bit extended format), correctly rounded (CORE-MATH, S. Corbineau and
 * P. Zimmermann): the special values first (a negative x needs an integer y,
 * whose parity gives the sign; infinities, zeros, NaNs, |y| of 2^78 or more or
 * below 2^-80, for which x^y overflows, underflows or rounds to 1); then a fast
 * path in double-double arithmetic, y*log2|x| (compute_log2pow()) and its power
 * of 2 (exp2d()), rounded with a rounding test (fastpath_roundtest()); when the
 * test fails or x is subnormal, the accurate path on 256 bits
 * (accurate_path()), with the exact cases found by Lefevre's test (check_rb()).
 * A quiet NaN raises no exception; a signaling NaN gives a NaN and raises the
 * invalid exception.
 *
 * @params
 * @table
 * @row{x, long double, [in] The base.}
 * @row{y, long double, [in] The exponent.}
 * @endtable
 *
 * @return x raised to the power y, rounded, an infinity on overflow, or a NaN.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{cvt_x, const b80u80_t, @p x and its fields}
 * @row{cvt_y, const b80u80_t, @p y and its fields}
 * @row{x_exp, int, The exponent of @p x}
 * @row{y_exp, int, The exponent of @p y}
 * @row{invert, bool, True if the result is negative}
 * @row{sign, long double, The sign of the result: 1 or -1}
 * @row{inf, static const long double, +infinity}
 * @row{lt1, bool, True if |x|^y is less than 1 (or |x| is 1)}
 * @row{inex, const fexcept_t, The exception flags before the fast path}
 * @row{r, long double, The result of the fast path}
 * @row{rh, double, The upper part of y*log2|x|}
 * @row{rl, double, Its lower part}
 * @row{rhsq, double, The square of @p rh}
 * @row{resh, double, The upper part of the power of 2}
 * @row{resl, double, Its lower part}
 * @row{extra_exponent, int, The power of 2 of the result}
 * @row{fail, bool, True if the rounding of the fast path may be wrong}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBM_POWL_X86_64_POWL_01}: If @p x and @p y are finite, @p x is
 *   positive, or negative with @p y an integer, and the magnitude of @p x
 *   raised to the power @p y is not greater than the largest finite long
 *   double, @p powl() shall return @p x raised to the power @p y correctly
 *   rounded (within 0.5 ulp of the exact value) when the rounding direction is
 *   to nearest.
 *   @traced_from{SRQ_LIBM_POW_004, SRQ_LIBM_GEN_007}
 *   @traces_to{LLRQ_LIBM_POWL_X86_64_POWL_01, LLRQ_LIBM_POWL_X86_64_POWL_05,
 *     LLRQ_LIBM_POWL_X86_64_POWL_19, LLRQ_LIBM_POWL_X86_64_POWL_21,
 *     LLRQ_LIBM_POWL_X86_64_POWL_22, LLRQ_LIBM_POWL_X86_64_POWL_23,
 *     LLRQ_LIBM_POWL_X86_64_POWL_24, LLRQ_LIBM_POWL_X86_64_POWL_25,
 *     LLRQ_LIBM_POWL_X86_64_POWL_26, LLRQ_LIBM_POWL_X86_64_POWL_28,
 *     LLRQ_LIBM_POWL_X86_64_POWL_29, LLRQ_LIBM_POWL_X86_64_POWL_30,
 *     LLRQ_LIBM_POWL_X86_64_POWL_31}
 * - @hlrid{HLRQ_LIBM_POWL_X86_64_POWL_02}: If @p y is +0 or -0 and @p x is not
 *   a signaling NaN, @p powl() shall return 1, also if @p x is a quiet NaN.
 *   @traced_from{SRQ_LIBM_POW_004}
 *   @traces_to{LLRQ_LIBM_POWL_X86_64_POWL_01, LLRQ_LIBM_POWL_X86_64_POWL_07,
 *     LLRQ_LIBM_POWL_X86_64_POWL_13, LLRQ_LIBM_POWL_X86_64_POWL_22}
 * - @hlrid{HLRQ_LIBM_POWL_X86_64_POWL_03}: If @p x is +1 and @p y is not a
 *   signaling NaN, @p powl() shall return 1, also if @p y is a quiet NaN.
 *   @traced_from{SRQ_LIBM_POW_004}
 *   @traces_to{LLRQ_LIBM_POWL_X86_64_POWL_01, LLRQ_LIBM_POWL_X86_64_POWL_17,
 *     LLRQ_LIBM_POWL_X86_64_POWL_22}
 * - @hlrid{HLRQ_LIBM_POWL_X86_64_POWL_04}: If @p x or @p y is a quiet NaN,
 *   neither is a signaling NaN, @p x is not +1 and @p y is not zero, @p powl()
 *   shall return a NaN.
 *   @traced_from{SRQ_LIBM_POW_004}
 *   @traces_to{LLRQ_LIBM_POWL_X86_64_POWL_01, LLRQ_LIBM_POWL_X86_64_POWL_03,
 *     LLRQ_LIBM_POWL_X86_64_POWL_09, LLRQ_LIBM_POWL_X86_64_POWL_12,
 *     LLRQ_LIBM_POWL_X86_64_POWL_18}
 * - @hlrid{HLRQ_LIBM_POWL_X86_64_POWL_05}: If @p x is finite and negative and
 *   @p y is finite and not an integer, @p powl() shall return a NaN and raise
 *   @p{FE_INVALID}.
 *   @traced_from{SRQ_LIBM_POW_004}
 *   @traces_to{LLRQ_LIBM_POWL_X86_64_POWL_01, LLRQ_LIBM_POWL_X86_64_POWL_04}
 * - @hlrid{HLRQ_LIBM_POWL_X86_64_POWL_06}: If @p x is +0 or -0 and @p y is a
 *   negative odd integer, @p powl() shall return @p{HUGE_VALL} with the sign of
 *   @p x and raise @p{FE_DIVBYZERO}.
 *   @traced_from{SRQ_LIBM_POW_004}
 *   @traces_to{LLRQ_LIBM_POWL_X86_64_POWL_01, LLRQ_LIBM_POWL_X86_64_POWL_05,
 *     LLRQ_LIBM_POWL_X86_64_POWL_14, LLRQ_LIBM_POWL_X86_64_POWL_15,
 *     LLRQ_LIBM_POWL_X86_64_POWL_33}
 * - @hlrid{HLRQ_LIBM_POWL_X86_64_POWL_07}: If @p x is +0 or -0 and @p y is
 *   finite, negative and not an odd integer, @p powl() shall return
 *   @p{HUGE_VALL} and raise @p{FE_DIVBYZERO}.
 *   @traced_from{SRQ_LIBM_POW_004}
 *   @traces_to{LLRQ_LIBM_POWL_X86_64_POWL_01, LLRQ_LIBM_POWL_X86_64_POWL_14,
 *     LLRQ_LIBM_POWL_X86_64_POWL_15, LLRQ_LIBM_POWL_X86_64_POWL_33}
 * - @hlrid{HLRQ_LIBM_POWL_X86_64_POWL_08}: If @p x is +0 or -0 and @p y is
 *   -infinity, @p powl() shall return +infinity.
 *   @traced_from{SRQ_LIBM_POW_004}
 *   @traces_to{LLRQ_LIBM_POWL_X86_64_POWL_01, LLRQ_LIBM_POWL_X86_64_POWL_15,
 *     LLRQ_LIBM_POWL_X86_64_POWL_33}
 * - @hlrid{HLRQ_LIBM_POWL_X86_64_POWL_09}: If @p x is +0 or -0 and @p y is a
 *   positive odd integer, @p powl() shall return @p x.
 *   @traced_from{SRQ_LIBM_POW_004}
 *   @traces_to{LLRQ_LIBM_POWL_X86_64_POWL_01, LLRQ_LIBM_POWL_X86_64_POWL_05,
 *     LLRQ_LIBM_POWL_X86_64_POWL_15, LLRQ_LIBM_POWL_X86_64_POWL_33}
 * - @hlrid{HLRQ_LIBM_POWL_X86_64_POWL_10}: If @p x is +0 or -0 and @p y is
 *   positive and not an odd integer, +infinity included, @p powl() shall return
 *   +0.
 *   @traced_from{SRQ_LIBM_POW_004}
 *   @traces_to{LLRQ_LIBM_POWL_X86_64_POWL_01, LLRQ_LIBM_POWL_X86_64_POWL_15,
 *     LLRQ_LIBM_POWL_X86_64_POWL_33}
 * - @hlrid{HLRQ_LIBM_POWL_X86_64_POWL_11}: If @p x is -1 and @p y is an
 *   infinity, @p powl() shall return 1.
 *   @traced_from{SRQ_LIBM_POW_004}
 *   @traces_to{LLRQ_LIBM_POWL_X86_64_POWL_01, LLRQ_LIBM_POWL_X86_64_POWL_19}
 * - @hlrid{HLRQ_LIBM_POWL_X86_64_POWL_12}: If the magnitude of @p x is less
 *   than 1 and @p y is -infinity, @p powl() shall return +infinity.
 *   @traced_from{SRQ_LIBM_POW_004}
 *   @traces_to{LLRQ_LIBM_POWL_X86_64_POWL_01, LLRQ_LIBM_POWL_X86_64_POWL_20}
 * - @hlrid{HLRQ_LIBM_POWL_X86_64_POWL_13}: If the magnitude of @p x is greater
 *   than 1 and @p y is -infinity, @p powl() shall return +0.
 *   @traced_from{SRQ_LIBM_POW_004}
 *   @traces_to{LLRQ_LIBM_POWL_X86_64_POWL_01, LLRQ_LIBM_POWL_X86_64_POWL_20}
 * - @hlrid{HLRQ_LIBM_POWL_X86_64_POWL_14}: If the magnitude of @p x is less
 *   than 1 and @p y is +infinity, @p powl() shall return +0.
 *   @traced_from{SRQ_LIBM_POW_004}
 *   @traces_to{LLRQ_LIBM_POWL_X86_64_POWL_01, LLRQ_LIBM_POWL_X86_64_POWL_20}
 * - @hlrid{HLRQ_LIBM_POWL_X86_64_POWL_15}: If the magnitude of @p x is greater
 *   than 1 and @p y is +infinity, @p powl() shall return +infinity.
 *   @traced_from{SRQ_LIBM_POW_004}
 *   @traces_to{LLRQ_LIBM_POWL_X86_64_POWL_01, LLRQ_LIBM_POWL_X86_64_POWL_20}
 * - @hlrid{HLRQ_LIBM_POWL_X86_64_POWL_16}: If @p x is an infinity and @p y is a
 *   negative odd integer, @p powl() shall return 0 with the sign of @p x.
 *   @traced_from{SRQ_LIBM_POW_004}
 *   @traces_to{LLRQ_LIBM_POWL_X86_64_POWL_01, LLRQ_LIBM_POWL_X86_64_POWL_05,
 *     LLRQ_LIBM_POWL_X86_64_POWL_10, LLRQ_LIBM_POWL_X86_64_POWL_32}
 * - @hlrid{HLRQ_LIBM_POWL_X86_64_POWL_17}: If @p x is an infinity and @p y is
 *   negative and not an odd integer, -infinity included, @p powl() shall return
 *   +0.
 *   @traced_from{SRQ_LIBM_POW_004}
 *   @traces_to{LLRQ_LIBM_POWL_X86_64_POWL_01, LLRQ_LIBM_POWL_X86_64_POWL_10,
 *     LLRQ_LIBM_POWL_X86_64_POWL_32}
 * - @hlrid{HLRQ_LIBM_POWL_X86_64_POWL_18}: If @p x is an infinity and @p y is a
 *   positive odd integer, @p powl() shall return @p x.
 *   @traced_from{SRQ_LIBM_POW_004}
 *   @traces_to{LLRQ_LIBM_POWL_X86_64_POWL_01, LLRQ_LIBM_POWL_X86_64_POWL_05,
 *     LLRQ_LIBM_POWL_X86_64_POWL_10, LLRQ_LIBM_POWL_X86_64_POWL_32}
 * - @hlrid{HLRQ_LIBM_POWL_X86_64_POWL_19}: If @p x is an infinity and @p y is
 *   positive and not an odd integer, +infinity included, @p powl() shall return
 *   +infinity.
 *   @traced_from{SRQ_LIBM_POW_004}
 *   @traces_to{LLRQ_LIBM_POWL_X86_64_POWL_01, LLRQ_LIBM_POWL_X86_64_POWL_10,
 *     LLRQ_LIBM_POWL_X86_64_POWL_32}
 * - @hlrid{HLRQ_LIBM_POWL_X86_64_POWL_20}: If @p x and @p y are finite and the
 *   magnitude of @p x raised to the power @p y is greater than the largest
 *   finite long double, @p powl() shall return @p{HUGE_VALL} with the sign of
 *   @p x raised to the power @p y and raise @p{FE_OVERFLOW}, when the rounding
 *   direction is to nearest.
 *   @traced_from{SRQ_LIBM_POW_004}
 *   @traces_to{LLRQ_LIBM_POWL_X86_64_POWL_01, LLRQ_LIBM_POWL_X86_64_POWL_21,
 *     LLRQ_LIBM_POWL_X86_64_POWL_24, LLRQ_LIBM_POWL_X86_64_POWL_25,
 *     LLRQ_LIBM_POWL_X86_64_POWL_27, LLRQ_LIBM_POWL_X86_64_POWL_29,
 *     LLRQ_LIBM_POWL_X86_64_POWL_30, LLRQ_LIBM_POWL_X86_64_POWL_31}
 * - @hlrid{HLRQ_LIBM_POWL_X86_64_POWL_21}: If @p x or @p y is a signaling NaN,
 *   @p powl() shall return a NaN and raise @p{FE_INVALID}.
 *   @traced_from{SRQ_LIBM_POW_004}
 *   @traces_to{LLRQ_LIBM_POWL_X86_64_POWL_01, LLRQ_LIBM_POWL_X86_64_POWL_02,
 *     LLRQ_LIBM_POWL_X86_64_POWL_06, LLRQ_LIBM_POWL_X86_64_POWL_08,
 *     LLRQ_LIBM_POWL_X86_64_POWL_11, LLRQ_LIBM_POWL_X86_64_POWL_16}
 *
 * @llr
 * - @llrid{LLRQ_LIBM_POWL_X86_64_POWL_01}: @p powl() shall set @p{cvt_x.f} to
 *   @p x, @p{cvt_y.f} to @p y, @p x_exp to @p{(cvt_x.e & 0x7fff) - 16383},
 *   @p y_exp to @p{(cvt_y.e & 0x7fff) - 16383}, @p invert to false, @p sign to
 *   1.0 and @p lt1 to @p{(x_exp < 0) ^ (cvt_y.e >> 15)}.
 *   @traced_from{HLRQ_LIBM_POWL_X86_64_POWL_01, HLRQ_LIBM_POWL_X86_64_POWL_02,
 *     HLRQ_LIBM_POWL_X86_64_POWL_03, HLRQ_LIBM_POWL_X86_64_POWL_04,
 *     HLRQ_LIBM_POWL_X86_64_POWL_05, HLRQ_LIBM_POWL_X86_64_POWL_06,
 *     HLRQ_LIBM_POWL_X86_64_POWL_07, HLRQ_LIBM_POWL_X86_64_POWL_08,
 *     HLRQ_LIBM_POWL_X86_64_POWL_09, HLRQ_LIBM_POWL_X86_64_POWL_10,
 *     HLRQ_LIBM_POWL_X86_64_POWL_11, HLRQ_LIBM_POWL_X86_64_POWL_12,
 *     HLRQ_LIBM_POWL_X86_64_POWL_13, HLRQ_LIBM_POWL_X86_64_POWL_14,
 *     HLRQ_LIBM_POWL_X86_64_POWL_15, HLRQ_LIBM_POWL_X86_64_POWL_16,
 *     HLRQ_LIBM_POWL_X86_64_POWL_17, HLRQ_LIBM_POWL_X86_64_POWL_18,
 *     HLRQ_LIBM_POWL_X86_64_POWL_19, HLRQ_LIBM_POWL_X86_64_POWL_20,
 *     HLRQ_LIBM_POWL_X86_64_POWL_21}
 * - @llrid{LLRQ_LIBM_POWL_X86_64_POWL_02}: If @p{cvt_x.e >> 15} is not 0 (the
 *   sign bit of @p x is set), and @p{_isnan()} and @p{_issnan()} called once
 *   with @p y return values other than 0, @p powl() shall call
 *   @p feraiseexcept() once with @p{FE_INVALID} and return a quiet NaN
 *   (@p{__builtin_nanl("")}).
 *   @traced_from{HLRQ_LIBM_POWL_X86_64_POWL_21}
 * - @llrid{LLRQ_LIBM_POWL_X86_64_POWL_03}: If @p{cvt_x.e >> 15} is not 0 (the
 *   sign bit of @p x is set), @p{_isnan()} called with @p y returns a value
 *   other than 0 and @p{_issnan()} called once with @p y returns 0, @p powl()
 *   shall return a quiet NaN (@p{__builtin_nanl("")}).
 *   @traced_from{HLRQ_LIBM_POWL_X86_64_POWL_04}
 * - @llrid{LLRQ_LIBM_POWL_X86_64_POWL_04}: If @p{cvt_x.e >> 15} is not 0 (the
 *   sign bit of @p x is set), @p y is not a NaN, @p is_integer() called once
 *   with @p y returns false, and @p x_exp is not @p{0x7fff - 16383} and
 *   @p{cvt_x.m} is not 0 (@p x is finite and not zero), @p powl() shall call
 *   @p feraiseexcept() once with @p{FE_INVALID} and return a quiet NaN
 *   (@p{__builtin_nanl("")}).
 *   @traced_from{HLRQ_LIBM_POWL_X86_64_POWL_05}
 * - @llrid{LLRQ_LIBM_POWL_X86_64_POWL_05}: If and only if @p{cvt_x.e >> 15} is
 *   not 0 (the sign bit of @p x is set), @p y is not a NaN, either
 *   @p is_integer() returns true for @p y or @p x is not finite and nonzero,
 *   and @p is_odd_integer() called once with @p y returns true, @p powl() shall
 *   set @p invert to true and @p sign to -1.0.
 *   @traced_from{HLRQ_LIBM_POWL_X86_64_POWL_01, HLRQ_LIBM_POWL_X86_64_POWL_06,
 *     HLRQ_LIBM_POWL_X86_64_POWL_09, HLRQ_LIBM_POWL_X86_64_POWL_16,
 *     HLRQ_LIBM_POWL_X86_64_POWL_18}
 * - @llrid{LLRQ_LIBM_POWL_X86_64_POWL_06}: If @p x_exp is @p{0x7fff - 16383}
 *   (@p x is an infinity or a NaN), the sign bit of @p x is 0 or @p y is not a
 *   NaN, and @p{_issnan()} called once with @p x returns a value other than 0,
 *   @p powl() shall call @p feraiseexcept() once with @p{FE_INVALID} and return
 *   a quiet NaN (@p{__builtin_nanl("")}).
 *   @traced_from{HLRQ_LIBM_POWL_X86_64_POWL_21}
 * - @llrid{LLRQ_LIBM_POWL_X86_64_POWL_07}: If @p x_exp is @p{0x7fff - 16383}
 *   (@p x is an infinity or a NaN), the sign bit of @p x is 0 or @p y is not a
 *   NaN, @p x is not a signaling NaN and @p{cvt_y.m} is 0 (@p y is zero),
 *   @p powl() shall return 1.
 *   @traced_from{HLRQ_LIBM_POWL_X86_64_POWL_02}
 * - @llrid{LLRQ_LIBM_POWL_X86_64_POWL_08}: If @p x_exp is @p{0x7fff - 16383}
 *   (@p x is an infinity or a NaN), the sign bit of @p x is 0 or @p y is not a
 *   NaN, @p x is not a signaling NaN, @p{cvt_y.m} is not 0, @p{_isnan()}
 *   returns a value other than 0 for @p x or for @p y, and @p{_issnan()} called
 *   once with @p y returns a value other than 0, @p powl() shall call
 *   @p feraiseexcept() once with @p{FE_INVALID} and return a quiet NaN
 *   (@p{__builtin_nanl("")}).
 *   @traced_from{HLRQ_LIBM_POWL_X86_64_POWL_21}
 * - @llrid{LLRQ_LIBM_POWL_X86_64_POWL_09}: If @p x_exp is @p{0x7fff - 16383}
 *   (@p x is an infinity or a NaN), the sign bit of @p x is 0 or @p y is not a
 *   NaN, @p x is not a signaling NaN, @p{cvt_y.m} is not 0, @p{_isnan()}
 *   returns a value other than 0 for @p x or for @p y, and @p{_issnan()} called
 *   once with @p y returns 0, @p powl() shall return a quiet NaN
 *   (@p{__builtin_nanl("")}).
 *   @traced_from{HLRQ_LIBM_POWL_X86_64_POWL_04}
 * - @llrid{LLRQ_LIBM_POWL_X86_64_POWL_10}: If @p x_exp is @p{0x7fff - 16383}
 *   (@p x is an infinity or a NaN), @p x and @p y are not NaNs and @p y is not
 *   zero, and @p lt1 is true, @p powl() shall return @p{sign * 0L}.
 *   @traced_from{HLRQ_LIBM_POWL_X86_64_POWL_16, HLRQ_LIBM_POWL_X86_64_POWL_17,
 *     HLRQ_LIBM_POWL_X86_64_POWL_18, HLRQ_LIBM_POWL_X86_64_POWL_19}
 * - @llrid{LLRQ_LIBM_POWL_X86_64_POWL_11}: If @p x_exp is not @p{0x7fff -
 *   16383} and @p{cvt_x.m} is 0 (@p x is +0 or -0), the sign bit of @p x is 0
 *   or @p y is not a NaN, and @p{_isnan()} and @p{_issnan()} called once with
 *   @p y return values other than 0, @p powl() shall call @p feraiseexcept()
 *   once with @p{FE_INVALID} and return a quiet NaN (@p{__builtin_nanl("")}).
 *   @traced_from{HLRQ_LIBM_POWL_X86_64_POWL_21}
 * - @llrid{LLRQ_LIBM_POWL_X86_64_POWL_12}: If @p x_exp is not @p{0x7fff -
 *   16383} and @p{cvt_x.m} is 0 (@p x is +0 or -0), the sign bit of @p x is 0
 *   or @p y is not a NaN, @p{_isnan()} called with @p y returns a value other
 *   than 0 and @p{_issnan()} called once with @p y returns 0, @p powl() shall
 *   return a quiet NaN (@p{__builtin_nanl("")}).
 *   @traced_from{HLRQ_LIBM_POWL_X86_64_POWL_04}
 * - @llrid{LLRQ_LIBM_POWL_X86_64_POWL_13}: If @p x_exp is not @p{0x7fff -
 *   16383} and @p{cvt_x.m} is 0 (@p x is +0 or -0), @p y is not a NaN and
 *   @p{cvt_y.m} is 0, @p powl() shall return 1.
 *   @traced_from{HLRQ_LIBM_POWL_X86_64_POWL_02}
 * - @llrid{LLRQ_LIBM_POWL_X86_64_POWL_14}: If and only if @p x_exp is not
 *   @p{0x7fff - 16383} and @p{cvt_x.m} is 0 (@p x is +0 or -0), @p y is not a
 *   NaN, @p{cvt_y.m} is not 0, @p{cvt_y.e >> 15} is not 0 and @p{cvt_y.e} is
 *   not @p{0xffff} (@p y is negative and not -infinity), @p powl() shall call
 *   @p feraiseexcept() once with @p{FE_DIVBYZERO}.
 *   @traced_from{HLRQ_LIBM_POWL_X86_64_POWL_06, HLRQ_LIBM_POWL_X86_64_POWL_07}
 * - @llrid{LLRQ_LIBM_POWL_X86_64_POWL_15}: If @p x_exp is not @p{0x7fff -
 *   16383} and @p{cvt_x.m} is 0 (@p x is +0 or -0), @p y is not a NaN and
 *   @p{cvt_y.m} is not 0, and @p lt1 is true, @p powl() shall then return
 *   @p{sign * 0L}.
 *   @traced_from{HLRQ_LIBM_POWL_X86_64_POWL_06, HLRQ_LIBM_POWL_X86_64_POWL_07,
 *     HLRQ_LIBM_POWL_X86_64_POWL_08, HLRQ_LIBM_POWL_X86_64_POWL_09,
 *     HLRQ_LIBM_POWL_X86_64_POWL_10}
 * - @llrid{LLRQ_LIBM_POWL_X86_64_POWL_16}: If @p x_exp is not @p{0x7fff -
 *   16383} and @p{cvt_x.m} is not 0 (@p x is finite and not zero), the sign bit
 *   of @p x is 0, or @p y is not a NaN and @p is_integer() returns true for
 *   @p y, and @p y_exp is at least 78 and @p{_issnan()} called once with @p y
 *   returns a value other than 0, @p powl() shall call @p feraiseexcept() once
 *   with @p{FE_INVALID} and return a quiet NaN (@p{__builtin_nanl("")}).
 *   @traced_from{HLRQ_LIBM_POWL_X86_64_POWL_21}
 * - @llrid{LLRQ_LIBM_POWL_X86_64_POWL_17}: If @p x_exp is not @p{0x7fff -
 *   16383} and @p{cvt_x.m} is not 0 (@p x is finite and not zero), the sign bit
 *   of @p x is 0, or @p y is not a NaN and @p is_integer() returns true for
 *   @p y, and @p y_exp is at least 78, @p y is not a signaling NaN and @p x is
 *   1, @p powl() shall return 1.
 *   @traced_from{HLRQ_LIBM_POWL_X86_64_POWL_03}
 * - @llrid{LLRQ_LIBM_POWL_X86_64_POWL_18}: If @p x_exp is not @p{0x7fff -
 *   16383} and @p{cvt_x.m} is not 0 (@p x is finite and not zero), the sign bit
 *   of @p x is 0, or @p y is not a NaN and @p is_integer() returns true for
 *   @p y, and @p y_exp is at least 78, @p y is not a signaling NaN, @p x is not
 *   1 and @p{_isnan()} called once with @p y returns a value other than 0,
 *   @p powl() shall return a quiet NaN (@p{__builtin_nanl("")}).
 *   @traced_from{HLRQ_LIBM_POWL_X86_64_POWL_04}
 * - @llrid{LLRQ_LIBM_POWL_X86_64_POWL_19}: If @p x_exp is not @p{0x7fff -
 *   16383} and @p{cvt_x.m} is not 0 (@p x is finite and not zero), the sign bit
 *   of @p x is 0, or @p y is not a NaN and @p is_integer() returns true for
 *   @p y, and @p y_exp is at least 78, @p x is not 1, @p y is not a NaN and
 *   @p x is -1, @p powl() shall return @p sign.
 *   @traced_from{HLRQ_LIBM_POWL_X86_64_POWL_01, HLRQ_LIBM_POWL_X86_64_POWL_11}
 * - @llrid{LLRQ_LIBM_POWL_X86_64_POWL_20}: If @p x_exp is not @p{0x7fff -
 *   16383} and @p{cvt_x.m} is not 0 (@p x is finite and not zero), the sign bit
 *   of @p x is 0, or @p y is not a NaN and @p is_integer() returns true for
 *   @p y, and @p y_exp is at least 78, @p x is not 1 or -1, @p y is not a NaN
 *   and @p y_exp is @p{0x7fff - 16383} (@p y is an infinity), @p powl() shall
 *   return @p{sign * 0L} if @p lt1 is true and @p{sign * inf} if it is not.
 *   @traced_from{HLRQ_LIBM_POWL_X86_64_POWL_12, HLRQ_LIBM_POWL_X86_64_POWL_13,
 *     HLRQ_LIBM_POWL_X86_64_POWL_14, HLRQ_LIBM_POWL_X86_64_POWL_15}
 * - @llrid{LLRQ_LIBM_POWL_X86_64_POWL_21}: If @p x_exp is not @p{0x7fff -
 *   16383} and @p{cvt_x.m} is not 0 (@p x is finite and not zero), the sign bit
 *   of @p x is 0, or @p y is not a NaN and @p is_integer() returns true for
 *   @p y, and @p y_exp is at least 78, @p x is not 1 or -1 and @p y is finite,
 *   @p powl() shall return @p{(sign * 0x1p-16445L) * .25L} if @p lt1 is true
 *   and @p{(sign * 0x1p16383L) * 2L} if it is not.
 *   @traced_from{HLRQ_LIBM_POWL_X86_64_POWL_01, HLRQ_LIBM_POWL_X86_64_POWL_20}
 * - @llrid{LLRQ_LIBM_POWL_X86_64_POWL_22}: If @p x_exp is not @p{0x7fff -
 *   16383} and @p{cvt_x.m} is not 0 (@p x is finite and not zero), the sign bit
 *   of @p x is 0, or @p y is not a NaN and @p is_integer() returns true for
 *   @p y, and @p y_exp is not greater than -81, and either @p{cvt_y.m} is 0 or
 *   @p x is 1, @p powl() shall return 1.
 *   @traced_from{HLRQ_LIBM_POWL_X86_64_POWL_01, HLRQ_LIBM_POWL_X86_64_POWL_02,
 *     HLRQ_LIBM_POWL_X86_64_POWL_03}
 * - @llrid{LLRQ_LIBM_POWL_X86_64_POWL_23}: If @p x_exp is not @p{0x7fff -
 *   16383} and @p{cvt_x.m} is not 0 (@p x is finite and not zero), the sign bit
 *   of @p x is 0, or @p y is not a NaN and @p is_integer() returns true for
 *   @p y, and @p y_exp is not greater than -81, @p{cvt_y.m} is not 0 and @p x
 *   is not 1, @p powl() shall return @p{1. - 0x1p-16445L} if @p lt1 is true and
 *   @p{1. + 0x1p-16445L} if it is not.
 *   @traced_from{HLRQ_LIBM_POWL_X86_64_POWL_01}
 * - @llrid{LLRQ_LIBM_POWL_X86_64_POWL_24}: If @p x_exp is not @p{0x7fff -
 *   16383} and @p{cvt_x.m} is not 0 (@p x is finite and not zero), the sign bit
 *   of @p x is 0, or @p y is not a NaN and @p is_integer() returns true for
 *   @p y, and @p y_exp is greater than -81 and less than 78, @p powl() shall
 *   set @p inex to the result of @p get_flag(), called once.
 *   @traced_from{HLRQ_LIBM_POWL_X86_64_POWL_01, HLRQ_LIBM_POWL_X86_64_POWL_20}
 * - @llrid{LLRQ_LIBM_POWL_X86_64_POWL_25}: If @p x_exp is not @p{0x7fff -
 *   16383} and @p{cvt_x.m} is not 0 (@p x is finite and not zero), the sign bit
 *   of @p x is 0, or @p y is not a NaN and @p is_integer() returns true for
 *   @p y, and @p y_exp is greater than -81 and less than 78, and @p{cvt_x.m >>
 *   63} is not 0 (@p x is normal), @p powl() shall then call
 *   @p compute_log2pow() once with @p{&rh}, @p{&rl}, @p x and @p y, and set
 *   @p rhsq to @p{rh * rh}.
 *   @traced_from{HLRQ_LIBM_POWL_X86_64_POWL_01, HLRQ_LIBM_POWL_X86_64_POWL_20}
 * - @llrid{LLRQ_LIBM_POWL_X86_64_POWL_26}: If @p x_exp is not @p{0x7fff -
 *   16383} and @p{cvt_x.m} is not 0 (@p x is finite and not zero), the sign bit
 *   of @p x is 0, or @p y is not a NaN and @p is_integer() returns true for
 *   @p y, and @p y_exp is greater than -81 and less than 78, and @p{cvt_x.m >>
 *   63} is not 0 (@p x is normal), and @p rhsq is then not greater than
 *   @p{0x1p-132}, @p powl() shall return @p{sign * 1.L + sign * rh}.
 *   @traced_from{HLRQ_LIBM_POWL_X86_64_POWL_01}
 * - @llrid{LLRQ_LIBM_POWL_X86_64_POWL_27}: If @p x_exp is not @p{0x7fff -
 *   16383} and @p{cvt_x.m} is not 0 (@p x is finite and not zero), the sign bit
 *   of @p x is 0, or @p y is not a NaN and @p is_integer() returns true for
 *   @p y, and @p y_exp is greater than -81 and less than 78, and @p{cvt_x.m >>
 *   63} is not 0 (@p x is normal), @p rhsq is then at least @p{16447 * 16447}
 *   and @p rh is greater than 0, @p powl() shall return @p{sign * 0x1p16383L +
 *   sign * 0x1p16383L}.
 *   @traced_from{HLRQ_LIBM_POWL_X86_64_POWL_20}
 * - @llrid{LLRQ_LIBM_POWL_X86_64_POWL_28}: If @p x_exp is not @p{0x7fff -
 *   16383} and @p{cvt_x.m} is not 0 (@p x is finite and not zero), the sign bit
 *   of @p x is 0, or @p y is not a NaN and @p is_integer() returns true for
 *   @p y, and @p y_exp is greater than -81 and less than 78, and @p{cvt_x.m >>
 *   63} is not 0 (@p x is normal), @p rhsq is then at least @p{16447 * 16447}
 *   and @p rh is not greater than 0, @p powl() shall return @p{(sign *
 *   0x1p-16445L) * .25L}.
 *   @traced_from{HLRQ_LIBM_POWL_X86_64_POWL_01}
 * - @llrid{LLRQ_LIBM_POWL_X86_64_POWL_29}: If @p x_exp is not @p{0x7fff -
 *   16383} and @p{cvt_x.m} is not 0 (@p x is finite and not zero), the sign bit
 *   of @p x is 0, or @p y is not a NaN and @p is_integer() returns true for
 *   @p y, and @p y_exp is greater than -81 and less than 78, and @p{cvt_x.m >>
 *   63} is not 0 (@p x is normal), and @p rhsq is then greater than
 *   @p{0x1p-132} and less than @p{16447 * 16447}, @p powl() shall set
 *   @p extra_exponent to the result of @p exp2d() called once with @p{&resh},
 *   @p{&resl}, @p rh and @p rl, @p fail to false, and @p r to the result of
 *   @p fastpath_roundtest() called once with @p resh, @p resl,
 *   @p extra_exponent, @p invert and @p{&fail}.
 *   @traced_from{HLRQ_LIBM_POWL_X86_64_POWL_01, HLRQ_LIBM_POWL_X86_64_POWL_20}
 * - @llrid{LLRQ_LIBM_POWL_X86_64_POWL_30}: If, in the case of LLR 29, @p fail
 *   is then false, @p powl() shall return @p r.
 *   @traced_from{HLRQ_LIBM_POWL_X86_64_POWL_01, HLRQ_LIBM_POWL_X86_64_POWL_20}
 * - @llrid{LLRQ_LIBM_POWL_X86_64_POWL_31}: If @p x_exp is not @p{0x7fff -
 *   16383} and @p{cvt_x.m} is not 0 (@p x is finite and not zero), the sign bit
 *   of @p x is 0, or @p y is not a NaN and @p is_integer() returns true for
 *   @p y, and @p y_exp is greater than -81 and less than 78, and either
 *   @p{cvt_x.m >> 63} is 0 (@p x is subnormal) or, in the case of LLR 29,
 *   @p fail is then true, @p powl() shall call @p accurate_path() once with
 *   @p x, @p y, @p inex and @p invert, and return its result.
 *   @traced_from{HLRQ_LIBM_POWL_X86_64_POWL_01, HLRQ_LIBM_POWL_X86_64_POWL_20}
 * - @llrid{LLRQ_LIBM_POWL_X86_64_POWL_32}: If @p x_exp is @p{0x7fff - 16383}
 *   (@p x is an infinity or a NaN), @p x and @p y are not NaNs and @p y is not
 *   zero, and @p lt1 is false, @p powl() shall return @p{sign * inf}.
 *   @traced_from{HLRQ_LIBM_POWL_X86_64_POWL_16, HLRQ_LIBM_POWL_X86_64_POWL_17,
 *     HLRQ_LIBM_POWL_X86_64_POWL_18, HLRQ_LIBM_POWL_X86_64_POWL_19}
 * - @llrid{LLRQ_LIBM_POWL_X86_64_POWL_33}: If @p x_exp is not @p{0x7fff -
 *   16383} and @p{cvt_x.m} is 0 (@p x is +0 or -0), @p y is not a NaN and
 *   @p{cvt_y.m} is not 0, and @p lt1 is false, @p powl() shall then return
 *   @p{sign * inf}.
 *   @traced_from{HLRQ_LIBM_POWL_X86_64_POWL_06, HLRQ_LIBM_POWL_X86_64_POWL_07,
 *     HLRQ_LIBM_POWL_X86_64_POWL_08, HLRQ_LIBM_POWL_X86_64_POWL_09,
 *     HLRQ_LIBM_POWL_X86_64_POWL_10}
 *
 * @design
 * 1. Set @p{cvt_x.f} to @p x. @llrref{LLRQ_LIBM_POWL_X86_64_POWL_01}
 * 2. Set @p{cvt_y.f} to @p y. @llrref{LLRQ_LIBM_POWL_X86_64_POWL_01}
 * 3. Set @p x_exp to @p{(cvt_x.e & 0x7fff) - 16383}.
 *    @llrref{LLRQ_LIBM_POWL_X86_64_POWL_01}
 * 4. Set @p y_exp to @p{(cvt_y.e & 0x7fff) - 16383}.
 *    @llrref{LLRQ_LIBM_POWL_X86_64_POWL_01}
 * 5. Set @p invert to @p false. @llrref{LLRQ_LIBM_POWL_X86_64_POWL_01}
 * 6. Set @p sign to @p{1.0L}. @llrref{LLRQ_LIBM_POWL_X86_64_POWL_01}
 * 7. Set @p lt1 to @p{(x_exp < 0) ^ (cvt_y.e >> 15)}.
 *    @llrref{LLRQ_LIBM_POWL_X86_64_POWL_01}
 * 8. If @p{cvt_x.e >> 15} is not equal to @p 0:
 *    @llrref{LLRQ_LIBM_POWL_X86_64_POWL_02},
 *    @llrref{LLRQ_LIBM_POWL_X86_64_POWL_03},
 *    @llrref{LLRQ_LIBM_POWL_X86_64_POWL_04},
 *    @llrref{LLRQ_LIBM_POWL_X86_64_POWL_05}
 *    1. If @p{_isnan()} called with the argument @p y returns a value not equal
 *       to @p 0: @llrref{LLRQ_LIBM_POWL_X86_64_POWL_02},
 *       @llrref{LLRQ_LIBM_POWL_X86_64_POWL_03}
 *       1. If @p{_issnan()} called with the argument @p y returns a value not
 *          equal to @p 0: @llrref{LLRQ_LIBM_POWL_X86_64_POWL_02}
 *          1. Call @p feraiseexcept() with the argument @p{FE_INVALID}.
 *       2. Return @p{__builtin_nanl("")}.
 *    2. If @p is_integer() called with the argument @p y returns @p false,
 *       @p{cvt_x.m} is not equal to @p 0 and @p x_exp is not equal to
 *       @p{0x7fff - 16383}: @llrref{LLRQ_LIBM_POWL_X86_64_POWL_04}
 *       1. Call @p feraiseexcept() with the argument @p{FE_INVALID}.
 *       2. Return @p{__builtin_nanl("")}.
 *    3. If @p is_odd_integer() called with the argument @p y returns @p true:
 *       @llrref{LLRQ_LIBM_POWL_X86_64_POWL_05}
 *       1. Set @p invert to @p true.
 *       2. Set @p sign to @p{-1.0L}.
 * 9. If @p x_exp is equal to @p{0x7fff - 16383}:
 *    @llrref{LLRQ_LIBM_POWL_X86_64_POWL_06},
 *    @llrref{LLRQ_LIBM_POWL_X86_64_POWL_07},
 *    @llrref{LLRQ_LIBM_POWL_X86_64_POWL_08},
 *    @llrref{LLRQ_LIBM_POWL_X86_64_POWL_09},
 *    @llrref{LLRQ_LIBM_POWL_X86_64_POWL_10},
 *    @llrref{LLRQ_LIBM_POWL_X86_64_POWL_32}
 *    1. If @p{_issnan()} called with the argument @p x returns a value not
 *       equal to @p 0: @llrref{LLRQ_LIBM_POWL_X86_64_POWL_06}
 *       1. Call @p feraiseexcept() with the argument @p{FE_INVALID}.
 *       2. Return @p{__builtin_nanl("")}.
 *    2. If @p{cvt_y.m} is equal to @p 0: @llrref{LLRQ_LIBM_POWL_X86_64_POWL_07}
 *       1. Return @p 1L.
 *    3. If @p{_isnan()} called with the argument @p x, or with the argument
 *       @p y, returns a value not equal to @p 0:
 *       @llrref{LLRQ_LIBM_POWL_X86_64_POWL_08},
 *       @llrref{LLRQ_LIBM_POWL_X86_64_POWL_09}
 *       1. If @p{_issnan()} called with the argument @p y returns a value not
 *          equal to @p 0: @llrref{LLRQ_LIBM_POWL_X86_64_POWL_08}
 *          1. Call @p feraiseexcept() with the argument @p{FE_INVALID}.
 *       2. Return @p{__builtin_nanl("")}.
 *    4. If @p lt1 is true: @llrref{LLRQ_LIBM_POWL_X86_64_POWL_10}
 *       1. Return @p{sign * 0L}.
 *    5. Otherwise: @llrref{LLRQ_LIBM_POWL_X86_64_POWL_32}
 *       1. Return @p{sign * inf}.
 * 10. Otherwise, if @p{cvt_x.m} is equal to @p 0:
 *     @llrref{LLRQ_LIBM_POWL_X86_64_POWL_11},
 *     @llrref{LLRQ_LIBM_POWL_X86_64_POWL_12},
 *     @llrref{LLRQ_LIBM_POWL_X86_64_POWL_13},
 *     @llrref{LLRQ_LIBM_POWL_X86_64_POWL_14},
 *     @llrref{LLRQ_LIBM_POWL_X86_64_POWL_15},
 *     @llrref{LLRQ_LIBM_POWL_X86_64_POWL_33}
 *     1. If @p{_isnan()} called with the argument @p y returns a value not
 *        equal to @p 0: @llrref{LLRQ_LIBM_POWL_X86_64_POWL_11},
 *        @llrref{LLRQ_LIBM_POWL_X86_64_POWL_12}
 *        1. If @p{_issnan()} called with the argument @p y returns a value not
 *           equal to @p 0: @llrref{LLRQ_LIBM_POWL_X86_64_POWL_11}
 *           1. Call @p feraiseexcept() with the argument @p{FE_INVALID}.
 *        2. Return @p{__builtin_nanl("")}.
 *     2. If @p{cvt_y.m} is equal to @p 0:
 *        @llrref{LLRQ_LIBM_POWL_X86_64_POWL_13}
 *        1. Return @p 1L.
 *     3. If @p{cvt_y.e >> 15} is not equal to @p 0 and @p{cvt_y.e} is not equal
 *        to @p{0xffff}: @llrref{LLRQ_LIBM_POWL_X86_64_POWL_14}
 *        1. Call @p feraiseexcept() with the argument @p{FE_DIVBYZERO}.
 *     4. If @p lt1 is true: @llrref{LLRQ_LIBM_POWL_X86_64_POWL_15}
 *        1. Return @p{sign * 0L}.
 *     5. Otherwise: @llrref{LLRQ_LIBM_POWL_X86_64_POWL_33}
 *        1. Return @p{sign * inf}.
 * 11. Otherwise, if @p y_exp is greater than or equal to @p 78:
 *     @llrref{LLRQ_LIBM_POWL_X86_64_POWL_16},
 *     @llrref{LLRQ_LIBM_POWL_X86_64_POWL_17},
 *     @llrref{LLRQ_LIBM_POWL_X86_64_POWL_18},
 *     @llrref{LLRQ_LIBM_POWL_X86_64_POWL_19},
 *     @llrref{LLRQ_LIBM_POWL_X86_64_POWL_20},
 *     @llrref{LLRQ_LIBM_POWL_X86_64_POWL_21}
 *     1. If @p{_issnan()} called with the argument @p y returns a value not
 *        equal to @p 0: @llrref{LLRQ_LIBM_POWL_X86_64_POWL_16}
 *        1. Call @p feraiseexcept() with the argument @p{FE_INVALID}.
 *        2. Return @p{__builtin_nanl("")}.
 *     2. If @p x is equal to @p{1.L}: @llrref{LLRQ_LIBM_POWL_X86_64_POWL_17}
 *        1. Return @p{1.L}.
 *     3. If @p{_isnan()} called with the argument @p y returns a value not
 *        equal to @p 0: @llrref{LLRQ_LIBM_POWL_X86_64_POWL_18}
 *        1. Return @p{__builtin_nanl("")}.
 *     4. If @p x is equal to @p{-1.L}: @llrref{LLRQ_LIBM_POWL_X86_64_POWL_19}
 *        1. Return @p sign.
 *     5. If @p y_exp is equal to @p{0x7fff - 16383}:
 *        @llrref{LLRQ_LIBM_POWL_X86_64_POWL_20}
 *        1. If @p lt1 is true:
 *           1. Return @p{sign * 0L}.
 *        2. Otherwise:
 *           1. Return @p{sign * inf}.
 *     6. Otherwise: @llrref{LLRQ_LIBM_POWL_X86_64_POWL_21}
 *        1. If @p lt1 is true:
 *           1. Return @p{(sign * 0x1p-16445L) * .25L}.
 *        2. Otherwise:
 *           1. Return @p{(sign * 0x1p16383L) * 2L}.
 * 12. Otherwise, if @p y_exp is less than or equal to @p -81:
 *     @llrref{LLRQ_LIBM_POWL_X86_64_POWL_22},
 *     @llrref{LLRQ_LIBM_POWL_X86_64_POWL_23}
 *     1. If @p{cvt_y.m} is equal to @p 0 or @p x is equal to @p{1.L}:
 *        @llrref{LLRQ_LIBM_POWL_X86_64_POWL_22}
 *        1. Return @p{1.L}.
 *     2. Otherwise: @llrref{LLRQ_LIBM_POWL_X86_64_POWL_23}
 *        1. If @p lt1 is true:
 *           1. Return @p{1. - 0x1p-16445L}.
 *        2. Otherwise:
 *           1. Return @p{1. + 0x1p-16445L}.
 * 13. Call @p get_flag(), and store the result in @p inex.
 *     @llrref{LLRQ_LIBM_POWL_X86_64_POWL_24}
 * 14. If @p{cvt_x.m >> 63} is not equal to @p 0:
 *     @llrref{LLRQ_LIBM_POWL_X86_64_POWL_25},
 *     @llrref{LLRQ_LIBM_POWL_X86_64_POWL_26},
 *     @llrref{LLRQ_LIBM_POWL_X86_64_POWL_27},
 *     @llrref{LLRQ_LIBM_POWL_X86_64_POWL_28},
 *     @llrref{LLRQ_LIBM_POWL_X86_64_POWL_29},
 *     @llrref{LLRQ_LIBM_POWL_X86_64_POWL_30}
 *     1. Call @p compute_log2pow() with the arguments @p{&rh}, @p{&rl}, @p x
 *        and @p y. @llrref{LLRQ_LIBM_POWL_X86_64_POWL_25}
 *     2. Set @p rhsq to @p{rh * rh}. @llrref{LLRQ_LIBM_POWL_X86_64_POWL_25}
 *     3. If @p rhsq is less than or equal to @p{0x1p-132}:
 *        @llrref{LLRQ_LIBM_POWL_X86_64_POWL_26}
 *        1. Return @p{sign * 1.L + sign * rh}.
 *     4. Otherwise, if @p rhsq is greater than or equal to @p{(16447 * 16447)}:
 *        @llrref{LLRQ_LIBM_POWL_X86_64_POWL_27},
 *        @llrref{LLRQ_LIBM_POWL_X86_64_POWL_28}
 *        1. If @p rh is greater than @p 0:
 *           @llrref{LLRQ_LIBM_POWL_X86_64_POWL_27}
 *           1. Return @p{sign * 0x1p16383L + sign * 0x1p16383L}.
 *        2. Otherwise: @llrref{LLRQ_LIBM_POWL_X86_64_POWL_28}
 *           1. Return @p{(sign * 0x1p-16445L) * .25L}.
 *     5. Otherwise: @llrref{LLRQ_LIBM_POWL_X86_64_POWL_29},
 *        @llrref{LLRQ_LIBM_POWL_X86_64_POWL_30}
 *        1. Call @p exp2d() with the arguments @p{&resh}, @p{&resl}, @p rh and
 *           @p rl, and store the result in @p extra_exponent.
 *           @llrref{LLRQ_LIBM_POWL_X86_64_POWL_29}
 *        2. Set @p fail to @p false. @llrref{LLRQ_LIBM_POWL_X86_64_POWL_29}
 *        3. Call @p fastpath_roundtest() with the arguments @p resh, @p resl,
 *           @p extra_exponent, @p invert and @p{&fail}, and store the result in
 *           @p r. @llrref{LLRQ_LIBM_POWL_X86_64_POWL_29}
 *        4. If @p fail is false: @llrref{LLRQ_LIBM_POWL_X86_64_POWL_30}
 *           1. Return @p r.
 * 15. Call @p accurate_path() with the arguments @p x, @p y, @p inex and
 *     @p invert, and return its result. @llrref{LLRQ_LIBM_POWL_X86_64_POWL_31}
 *
 * @calls
 * - `_isnan()`
 * - `_issnan()`
 * - feraiseexcept()
 * - is_integer()
 * - is_odd_integer()
 * - get_flag()
 * - compute_log2pow()
 * - exp2d()
 * - fastpath_roundtest()
 * - accurate_path()
 */
long double powl(long double x, long double y) {
	const b80u80_t cvt_x = {.f = x}, cvt_y = {.f = y};
	int x_exp = (cvt_x.e & 0x7fff) - 16383;
	int y_exp = (cvt_y.e & 0x7fff) - 16383;

	bool invert = false;     // true iff x^y < 0
	long double sign = 1.0L; // sign of x^y
	/* Both these variables hold the same information, but 
	   invert is more convenient for conditionals (in the rounding tests)
	   whereas sign is more convenient during special value handling.
	*/

	static const long double inf = __builtin_infl();
	bool lt1 = (x_exp < 0) ^ (cvt_y.e >> 15);
	// If lt1 is set, then |x|^y < 1.
	// If lt1 is not set, then either |x|^y > 1 or |x|==1

	/* x is negative */
	if(__builtin_expect(cvt_x.e >> 15, 0)) {
		if(_isnan(y)) {
			if(_issnan(y)) {
				feraiseexcept(FE_INVALID);
			}
			return __builtin_nanl("");
		}
		if(__builtin_expect(!is_integer(y) && cvt_x.m && x_exp !=
		    0x7fff - 16383
		                    ,0)) {
			feraiseexcept(FE_INVALID);
			return __builtin_nanl("");
		}

		if(is_odd_integer(y)) {
			invert = true;
			sign = -1.0L;
		}
	}

	// x is either (s)NaN or +-infty
	if(__builtin_expect(x_exp == 0x7fff - 16383, 0)) {
		if(_issnan(x)) {
			feraiseexcept(FE_INVALID);
			return __builtin_nanl("");
		}
		if(!cvt_y.m) {return 1L;}
		if(_isnan(x) || _isnan(y)) {
			if(_issnan(y)) {
				feraiseexcept(FE_INVALID);
			}
			return __builtin_nanl("");
		}
		// Here x == +-infty and y != 0
		if (lt1) {
			return sign * 0L;
		} else {
			return sign * inf;
		}
	}
	// From now on, x is normal
	else if(__builtin_expect(!cvt_x.m, 0)) { // x == +-0
		if(_isnan(y)) {if(_issnan(y)) {feraiseexcept(
		    FE_INVALID);} return __builtin_nanl("");}
		if(!cvt_y.m) {return 1L;} // y == 0
		if(cvt_y.e >> 15 && cvt_y.e != 0xffff) {
		  feraiseexcept(FE_DIVBYZERO);
		}
		if (lt1) {
			return sign * 0L;
		} else {
			return sign * inf;
		}
	}

	/* For |y| >= 2^78, and |x| <> 1, the smallest value of
	   |y * log2(x)| is attained for x = 1 - 2^-64, and is > 23637,
	   thus |x^y| is smaller than the smallest positive subnormal
	   2^-16445, or largest than MAX_LDBL = 2^16384*(1-2^-64).
	   Here y is either +-inf, (s)NaN, or very large.
	*/
	else if(__builtin_expect(y_exp >= 78, 0)) {
		if(_issnan(y)) {feraiseexcept(
		    FE_INVALID); return __builtin_nanl("");}
		if(x == 1.L) {return 1.L;}
		if(_isnan(y)) {return __builtin_nanl("");}
		if(x == -1.L) {return sign;}
		// y == +-infty
		if(y_exp == 0x7fff - 16383) {
			if(lt1) {
				return sign * 0L;
			} else {
				return sign * inf;
			}
		} else {
			if(lt1) {
				return (sign * 0x1p-16445L) * .25L;
			} else {
				return (sign * 0x1p16383L) * 2L;
			}
		}
	} else if(__builtin_expect(y_exp <= -81, 0)) {
		/* For y_exp <= -81, we have |y| < 2^-80,
		thus since |log2(x)| <= 16445, we have |y*log2(x)| <
		0x1.00f4p-66.
		Since for |t| <= 0x1.71547652b82fe176p-65, 2^t rounds to 1
		to nearest, we can deduce the correct rounding. */
		if(!cvt_y.m || x == 1.L) {
			return 1.L;
		} else { // Here we know sign == 1.
			if(lt1) {
				return 1. - 0x1p-16445L;
			} else {
				return 1. + 0x1p-16445L;
			}
		}
	}

	const fexcept_t inex = get_flag();

	// now -80 <= y_exp <= 77 thus 2^-80 <= |y| < 2^78
	// Automatic giveup if x subnormal
	if(__builtin_expect(cvt_x.m >> 63, 1)) {
		long double r;
		double rh, rl;
		compute_log2pow(&rh, &rl, x, y);
                // rh + rl = y * log2(x) * (1 + eps1) with
                // |eps1| <= 2^-97.286 |rh| and |rl| <= 2^-48.262 |rh|
		double rhsq = rh * rh;
		/* This implies |rh| <= 1p-66;
		   Since |rl| <= 2^-48.262 |rh|,
		   |y * log2(x)| < 2^-66 * (1+2^-48.262) * (1+2^-97.286)
		   < 2^-65, and exp(+/-2^-65) rounds to 1 to nearest,
		   thus by monotonicity of rounding x^y rounds to 1
		   to nearest. */
		if(__builtin_expect(rhsq <= 0x1p-132, 0)) {
			return sign * 1.L + sign * rh;
		} else if(__builtin_expect(rhsq >= (16447 * 16447), 0)) {
		/* If |rh| >= 16447, then |rh + rl| > 164456.9 and depending on
		the
		   sign of rh we can deduce the correctly rounded result.
		*/
			if(rh > 0) {
				return sign * 0x1p16383L + sign * 0x1p16383L;
			} else {
				return (sign * 0x1p-16445L) * .25L;
			}
		} else {
			// rh + rl approximates y*log2(x)
			double resh, resl;
			int extra_exponent = exp2d(&resh, &resl, rh, rl);
			/* 2^extra_exponent * (resh + resl)
			   = 2^(rh + rl) * (1 + eps2) with |eps2| <= 2^-85.010,
			   0.499 < |resh| < 2.004, |resl| <= 2^-47.638.
			   Since rh + rl = y * log2(x) * (1 + eps1) with
			   |eps1| <= 2^-97.286,
			   and |rh+rl| < 16446.1 * (1 + 2^-48.262),
			   we deduce |y * log2(x)| < 16446.2, thus
			   rh + rl = y * log2(x) + eps1_abs
			   with |eps1_abs| < 16446.2 * 2^-97.286 < 2^-83.280.
			   It follows:
			   2^extra_exponent * (resh + resl)
			   = x^y * 2^eps1_abs * (1 + eps2)
			   = x^y * (1 + eps)
			   with |eps| < 2^eps1_abs * (1 + eps2) - 1 < 2^-83.287
*/

			bool fail = false;
			r = fastpath_roundtest(resh, resl, extra_exponent,
			    invert, &fail);
			if(__builtin_expect(!fail, 1)) {	
				return r;
			}
		}
	} // Fastpath failed or x was subnormal
	return accurate_path(x, y, inex, invert);
}
