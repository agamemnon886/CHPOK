/*-
 * SPDX-License-Identifier: BSD-2-Clause
 *
 * Copyright (c) 2007 Steven G. Kargl
 * Copyright (C) 2026 Kirill Brazhnikov <agamemnon886@gmail.com>
 * All rights reserved.
 *
 * Redistribution and use in source and binary forms, with or without
 * modification, are permitted provided that the following conditions
 * are met:
 * 1. Redistributions of source code must retain the above copyright
 *    notice unmodified, this list of conditions, and the following
 *    disclaimer.
 * 2. Redistributions in binary form must reproduce the above copyright
 *    notice, this list of conditions and the following disclaimer in the
 *    documentation and/or other materials provided with the distribution.
 *
 * THIS SOFTWARE IS PROVIDED BY THE AUTHOR ``AS IS'' AND ANY EXPRESS OR
 * IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE IMPLIED WARRANTIES
 * OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE ARE DISCLAIMED.
 * IN NO EVENT SHALL THE AUTHOR BE LIABLE FOR ANY DIRECT, INDIRECT,
 * INCIDENTAL, SPECIAL, EXEMPLARY, OR CONSEQUENTIAL DAMAGES (INCLUDING, BUT
 * NOT LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES; LOSS OF USE,
 * DATA, OR PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY
 * THEORY OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT
 * (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE OF
 * THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
 *
 * Modified by Kirill Brazhnikov, 2026-12-19: ported from FreeBSD
 * lib/msun/src/e_sqrtl.c (main, 2813ca7d2514) to libpok's mathematical library,
 * as ld80/sqrtl.c: the code for the long double of x86_64 (the 80-bit extended
 * format, whose leading bit is explicit), built for that architecture only, the
 * code for the other format being in libpok/libm/ld128/sqrtl.c; the unions are
 * the typedef ieee_l2bits_t of libpok/libm/fpmath.h; the format switch
 * LDBL_MANT_DIG > 100 is resolved: the 106-bit estimate, which only binary128
 * needs, is left out; sqrtl() raises the inexact exception when the quotient by
 * the estimate is exact but not the estimate (the root is then not exact),
 * which FreeBSD's code doesn't; the pragma STDC FENV_ACCESS, which GCC ignores
 * with a warning, is left out (the library is compiled without optimization, so
 * that no operation moves across the calls of <fenv.h>); the comments that
 * described the functions are in their Doxygen headers; the alias of the
 * binary128 name (__weak_reference), which libpok doesn't have, is left out;
 * the file and the functions have Doxygen headers, with their requirements.
 *
 * Modified by Kirill Brazhnikov, 2026-12-24: the bodies of if, else and loops
 * are in braces.
 *
 * Modified by Kirill Brazhnikov, 2026-12-27: the comments use the present names
 * of the libraries.
 */

/**
 * @file
 * sqrtl() of libm for the long double of x86_64 (FreeBSD msun).
 */

#include <fenv.h>
#include <float.h>
#include <math.h>

#include "fpmath.h"

/**
 * @funcname inc
 *
 * @description
 * Computes x plus one unit in the last place: the next long double after x
 * toward +infinity, for a positive normal x whose result doesn't overflow.
 * sqrtl() rounds its result with it.
 *
 * @params
 * @table
 * @row{x, long double, [in] The number.}
 * @endtable
 *
 * @return The next long double after x toward +infinity.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{u, ieee_l2bits_t, @p x and its fields, then the result}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBM_SQRTL_X86_64_INC_01}: If @p x is positive, normal and less
 *   than the largest finite long double, @p inc() shall return the next long
 *   double after @p x toward +infinity.
 *   @traced_from{SRQ_LIBM_POW_005}
 *   @traces_to{LLRQ_LIBM_SQRTL_X86_64_INC_01, LLRQ_LIBM_SQRTL_X86_64_INC_02,
 *     LLRQ_LIBM_SQRTL_X86_64_INC_03}
 *
 * @llr
 * - @llrid{LLRQ_LIBM_SQRTL_X86_64_INC_01}: @p inc() shall set @p{u.e} to @p x,
 *   increment @p{u.bits.manl}, modulo 2 raised to the power of its width, and
 *   return @p{u.e}.
 *   @traced_from{HLRQ_LIBM_SQRTL_X86_64_INC_01}
 * - @llrid{LLRQ_LIBM_SQRTL_X86_64_INC_02}: If and only if @p{u.bits.manl} is 0
 *   after its increment, @p inc() shall increment @p{u.bits.manh}, modulo 2
 *   raised to the power of its width.
 *   @traced_from{HLRQ_LIBM_SQRTL_X86_64_INC_01}
 * - @llrid{LLRQ_LIBM_SQRTL_X86_64_INC_03}: If and only if @p{u.bits.manl} and
 *   @p{u.bits.manh} are 0 after their increments, @p inc() shall increment
 *   @p{u.bits.exp} and set the bits @p{LDBL_NBIT} (the leading bit) in
 *   @p{u.bits.manh}.
 *   @traced_from{HLRQ_LIBM_SQRTL_X86_64_INC_01}
 *
 * @design
 * 1. Set @p{u.e} to @p x. @llrref{LLRQ_LIBM_SQRTL_X86_64_INC_01}
 * 2. Increment @p{u.bits.manl}; if it is then equal to @p 0:
 *    @llrref{LLRQ_LIBM_SQRTL_X86_64_INC_01},
 *    @llrref{LLRQ_LIBM_SQRTL_X86_64_INC_02},
 *    @llrref{LLRQ_LIBM_SQRTL_X86_64_INC_03}
 *    1. Increment @p{u.bits.manh}; if it is then equal to @p 0:
 *       @llrref{LLRQ_LIBM_SQRTL_X86_64_INC_02},
 *       @llrref{LLRQ_LIBM_SQRTL_X86_64_INC_03}
 *       1. Increment @p{u.bits.exp}. @llrref{LLRQ_LIBM_SQRTL_X86_64_INC_03}
 *       2. Set the bits @p{LDBL_NBIT} in @p{u.bits.manh}.
 *          @llrref{LLRQ_LIBM_SQRTL_X86_64_INC_03}
 * 3. Return @p{(u.e)}. @llrref{LLRQ_LIBM_SQRTL_X86_64_INC_01}
 *
 * @calls
 * None.
 */
static inline long double
inc(long double x)
{
	ieee_l2bits_t u;

	u.e = x;
	if (++u.bits.manl == 0) {
		if (++u.bits.manh == 0) {
			u.bits.exp++;
			u.bits.manh |= LDBL_NBIT;
		}
	}
	return (u.e);
}

/**
 * @funcname dec
 *
 * @description
 * Computes x minus one unit in the last place: the next long double after x
 * toward 0, for a positive normal x whose result doesn't underflow. sqrtl()
 * rounds its result with it.
 *
 * @params
 * @table
 * @row{x, long double, [in] The number.}
 * @endtable
 *
 * @return The next long double after x toward 0.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{u, ieee_l2bits_t, @p x and its fields, then the result}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBM_SQRTL_X86_64_DEC_01}: If @p x is positive, normal and
 *   greater than the least normal long double, @p dec() shall return the next
 *   long double after @p x toward 0.
 *   @traced_from{SRQ_LIBM_POW_005}
 *   @traces_to{LLRQ_LIBM_SQRTL_X86_64_DEC_01, LLRQ_LIBM_SQRTL_X86_64_DEC_02,
 *     LLRQ_LIBM_SQRTL_X86_64_DEC_03}
 *
 * @llr
 * - @llrid{LLRQ_LIBM_SQRTL_X86_64_DEC_01}: @p dec() shall set @p{u.e} to @p x,
 *   decrement @p{u.bits.manl}, modulo 2 raised to the power of its width, and
 *   return @p{u.e}.
 *   @traced_from{HLRQ_LIBM_SQRTL_X86_64_DEC_01}
 * - @llrid{LLRQ_LIBM_SQRTL_X86_64_DEC_02}: If and only if @p{u.bits.manl} was 0
 *   before its decrement, @p dec() shall decrement @p{u.bits.manh}, modulo 2
 *   raised to the power of its width.
 *   @traced_from{HLRQ_LIBM_SQRTL_X86_64_DEC_01}
 * - @llrid{LLRQ_LIBM_SQRTL_X86_64_DEC_03}: If and only if @p{u.bits.manl} was 0
 *   and @p{u.bits.manh} was @p{LDBL_NBIT} before their decrements, @p dec()
 *   shall decrement @p{u.bits.exp} and set the bits @p{LDBL_NBIT} (the leading
 *   bit) in @p{u.bits.manh}.
 *   @traced_from{HLRQ_LIBM_SQRTL_X86_64_DEC_01}
 *
 * @design
 * 1. Set @p{u.e} to @p x. @llrref{LLRQ_LIBM_SQRTL_X86_64_DEC_01}
 * 2. If @p{u.bits.manl} is equal to @p 0 (then decrement it):
 *    @llrref{LLRQ_LIBM_SQRTL_X86_64_DEC_01},
 *    @llrref{LLRQ_LIBM_SQRTL_X86_64_DEC_02},
 *    @llrref{LLRQ_LIBM_SQRTL_X86_64_DEC_03}
 *    1. If @p{u.bits.manh} is equal to @p{LDBL_NBIT} (then decrement it):
 *       @llrref{LLRQ_LIBM_SQRTL_X86_64_DEC_02},
 *       @llrref{LLRQ_LIBM_SQRTL_X86_64_DEC_03}
 *       1. Decrement @p{u.bits.exp}. @llrref{LLRQ_LIBM_SQRTL_X86_64_DEC_03}
 *       2. Set the bits @p{LDBL_NBIT} in @p{u.bits.manh}.
 *          @llrref{LLRQ_LIBM_SQRTL_X86_64_DEC_03}
 * 3. Return @p{(u.e)}. @llrref{LLRQ_LIBM_SQRTL_X86_64_DEC_01}
 *
 * @calls
 * None.
 */
static inline long double
dec(long double x)
{
	ieee_l2bits_t u;

	u.e = x;
	if (u.bits.manl-- == 0) {
		if (u.bits.manh-- == LDBL_NBIT) {
			u.bits.exp--;
			u.bits.manh |= LDBL_NBIT;
		}
	}
	return (u.e);
}

/**
 * @funcname sqrtl
 *
 * @description
 * Computes the square root of x (C standard), for the long double of x86_64
 * (the 80-bit extended format, whose significand holds its leading bit),
 * correctly rounded in the current rounding direction: a double estimate from
 * sqrt() is refined by Newton's iteration, then rounded by comparing it with
 * the quotient of x by it, computed in the rounding direction toward zero, with
 * the exceptions held. FreeBSD notes that the method is slow but simple and
 * portable, and that a hardware instruction is better where there is one.
 *
 * @params
 * @table
 * @row{x, long double, [in] The argument.}
 * @endtable
 *
 * @return The square root of x, x for +0, -0 and +infinity, or a NaN.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{u, ieee_l2bits_t, @p x and its fields, then the estimate and the result}
 * @row{k, int, The exponent of @p x less that of its reduced value, an even
 *   number whose half scales the root}
 * @row{r, int, The rounding direction on entry}
 * @row{lo, long double, The low bits of the reduced @p x divided by the
 *   estimate}
 * @row{xn, long double, The estimate, then the quotient of @p x by it}
 * @row{env, fenv_t, The environment on entry}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBM_SQRTL_X86_64_SQRTL_01}: If @p x is positive and finite,
 *   @p sqrtl() shall return the square root of @p x, rounded to a long double
 *   in the current rounding direction.
 *   @traced_from{SRQ_LIBM_POW_005}
 *   @traces_to{LLRQ_LIBM_SQRTL_X86_64_SQRTL_01,
 *     LLRQ_LIBM_SQRTL_X86_64_SQRTL_05, LLRQ_LIBM_SQRTL_X86_64_SQRTL_06,
 *     LLRQ_LIBM_SQRTL_X86_64_SQRTL_07, LLRQ_LIBM_SQRTL_X86_64_SQRTL_08,
 *     LLRQ_LIBM_SQRTL_X86_64_SQRTL_09, LLRQ_LIBM_SQRTL_X86_64_SQRTL_10,
 *     LLRQ_LIBM_SQRTL_X86_64_SQRTL_11, LLRQ_LIBM_SQRTL_X86_64_SQRTL_12,
 *     LLRQ_LIBM_SQRTL_X86_64_SQRTL_13, LLRQ_LIBM_SQRTL_X86_64_SQRTL_14,
 *     LLRQ_LIBM_SQRTL_X86_64_SQRTL_15, LLRQ_LIBM_SQRTL_X86_64_SQRTL_16}
 * - @hlrid{HLRQ_LIBM_SQRTL_X86_64_SQRTL_02}: If @p x is +0 or -0, @p sqrtl()
 *   shall return @p x.
 *   @traced_from{SRQ_LIBM_POW_005}
 *   @traces_to{LLRQ_LIBM_SQRTL_X86_64_SQRTL_01,
 *     LLRQ_LIBM_SQRTL_X86_64_SQRTL_03}
 * - @hlrid{HLRQ_LIBM_SQRTL_X86_64_SQRTL_03}: If @p x is +infinity, @p sqrtl()
 *   shall return +infinity.
 *   @traced_from{SRQ_LIBM_POW_005}
 *   @traces_to{LLRQ_LIBM_SQRTL_X86_64_SQRTL_01,
 *     LLRQ_LIBM_SQRTL_X86_64_SQRTL_02}
 * - @hlrid{HLRQ_LIBM_SQRTL_X86_64_SQRTL_04}: If @p x is negative, -infinity
 *   included, @p sqrtl() shall return a NaN and raise @p{FE_INVALID}.
 *   @traced_from{SRQ_LIBM_POW_005}
 *   @traces_to{LLRQ_LIBM_SQRTL_X86_64_SQRTL_01,
 *     LLRQ_LIBM_SQRTL_X86_64_SQRTL_02, LLRQ_LIBM_SQRTL_X86_64_SQRTL_04}
 * - @hlrid{HLRQ_LIBM_SQRTL_X86_64_SQRTL_05}: If @p x is a NaN, @p sqrtl() shall
 *   return a NaN.
 *   @traced_from{SRQ_LIBM_POW_005}
 *   @traces_to{LLRQ_LIBM_SQRTL_X86_64_SQRTL_01,
 *     LLRQ_LIBM_SQRTL_X86_64_SQRTL_02}
 * - @hlrid{HLRQ_LIBM_SQRTL_X86_64_SQRTL_06}: If @p x is positive and finite and
 *   its square root is not a long double, @p sqrtl() shall raise
 *   @p{FE_INEXACT}.
 *   @traced_from{SRQ_LIBM_POW_005}
 *   @traces_to{LLRQ_LIBM_SQRTL_X86_64_SQRTL_01,
 *     LLRQ_LIBM_SQRTL_X86_64_SQRTL_05, LLRQ_LIBM_SQRTL_X86_64_SQRTL_06,
 *     LLRQ_LIBM_SQRTL_X86_64_SQRTL_07, LLRQ_LIBM_SQRTL_X86_64_SQRTL_08,
 *     LLRQ_LIBM_SQRTL_X86_64_SQRTL_09, LLRQ_LIBM_SQRTL_X86_64_SQRTL_10,
 *     LLRQ_LIBM_SQRTL_X86_64_SQRTL_12, LLRQ_LIBM_SQRTL_X86_64_SQRTL_16}
 *
 * @llr
 * - @llrid{LLRQ_LIBM_SQRTL_X86_64_SQRTL_01}: @p sqrtl() shall set @p{u.e} to
 *   @p x.
 *   @traced_from{HLRQ_LIBM_SQRTL_X86_64_SQRTL_01,
 *     HLRQ_LIBM_SQRTL_X86_64_SQRTL_02, HLRQ_LIBM_SQRTL_X86_64_SQRTL_03,
 *     HLRQ_LIBM_SQRTL_X86_64_SQRTL_04, HLRQ_LIBM_SQRTL_X86_64_SQRTL_05,
 *     HLRQ_LIBM_SQRTL_X86_64_SQRTL_06}
 * - @llrid{LLRQ_LIBM_SQRTL_X86_64_SQRTL_02}: If @p{u.bits.exp} is
 *   @p{LDBL_MAX_EXP * 2 - 1} (@p x is an infinity or a NaN), @p sqrtl() shall
 *   return @p{x * x + x}.
 *   @traced_from{HLRQ_LIBM_SQRTL_X86_64_SQRTL_03,
 *     HLRQ_LIBM_SQRTL_X86_64_SQRTL_04, HLRQ_LIBM_SQRTL_X86_64_SQRTL_05}
 * - @llrid{LLRQ_LIBM_SQRTL_X86_64_SQRTL_03}: If @p{u.bits.exp} is not
 *   @p{LDBL_MAX_EXP * 2 - 1} and @p{(u.bits.manh | u.bits.manl | u.bits.exp)}
 *   is 0 (@p x is +0 or -0), @p sqrtl() shall return @p x.
 *   @traced_from{HLRQ_LIBM_SQRTL_X86_64_SQRTL_02}
 * - @llrid{LLRQ_LIBM_SQRTL_X86_64_SQRTL_04}: If @p x is finite and not zero and
 *   @p{u.bits.sign} is not 0 (@p x is negative), @p sqrtl() shall return
 *   @p{(x - x) / (x - x)}.
 *   @traced_from{HLRQ_LIBM_SQRTL_X86_64_SQRTL_04}
 * - @llrid{LLRQ_LIBM_SQRTL_X86_64_SQRTL_05}: If @p x is positive, finite and
 *   not zero, @p sqrtl() shall call @p feholdexcept() once with the address of
 *   @p env.
 *   @traced_from{HLRQ_LIBM_SQRTL_X86_64_SQRTL_01,
 *     HLRQ_LIBM_SQRTL_X86_64_SQRTL_06}
 * - @llrid{LLRQ_LIBM_SQRTL_X86_64_SQRTL_06}: If @p x is positive, finite and
 *   not zero and @p{u.bits.exp} is 0 (@p x is subnormal), @p sqrtl() shall
 *   multiply @p{u.e} by @p{0x1.0p514} and set @p k to -514.
 *   @traced_from{HLRQ_LIBM_SQRTL_X86_64_SQRTL_01,
 *     HLRQ_LIBM_SQRTL_X86_64_SQRTL_06}
 * - @llrid{LLRQ_LIBM_SQRTL_X86_64_SQRTL_07}: If @p x is positive, finite and
 *   not zero and @p{u.bits.exp} is not 0, @p sqrtl() shall set @p k to 0.
 *   @traced_from{HLRQ_LIBM_SQRTL_X86_64_SQRTL_01,
 *     HLRQ_LIBM_SQRTL_X86_64_SQRTL_06}
 * - @llrid{LLRQ_LIBM_SQRTL_X86_64_SQRTL_08}: If @p x is positive, finite and
 *   not zero and @p{(u.bits.exp - 0x3ffe) & 1} is not 0, @p sqrtl() shall add
 *   @p{u.bits.exp - 0x3fff} to @p k and set @p{u.bits.exp} to @p{0x3fff}.
 *   @traced_from{HLRQ_LIBM_SQRTL_X86_64_SQRTL_01,
 *     HLRQ_LIBM_SQRTL_X86_64_SQRTL_06}
 * - @llrid{LLRQ_LIBM_SQRTL_X86_64_SQRTL_09}: If @p x is positive, finite and
 *   not zero and @p{(u.bits.exp - 0x3ffe) & 1} is 0, @p sqrtl() shall add
 *   @p{u.bits.exp - 0x4000} to @p k and set @p{u.bits.exp} to @p{0x4000}.
 *   @traced_from{HLRQ_LIBM_SQRTL_X86_64_SQRTL_01,
 *     HLRQ_LIBM_SQRTL_X86_64_SQRTL_06}
 * - @llrid{LLRQ_LIBM_SQRTL_X86_64_SQRTL_10}: If @p x is positive, finite and
 *   not zero, @p sqrtl() shall set @p xn to the result of @p sqrt() called once
 *   with @p{u.e}, set @p lo to @p{u.e}, @p{u.bits.manl} to 0, @p lo to @p{(lo -
 *   u.e) / xn}, @p xn to @p{xn + (u.e / xn)} and @p{u.e} to @p{xn + lo}, add
 *   @p{(k >> 1) - 1} to @p{u.bits.exp}, call @p feclearexcept() once with
 *   @p{FE_INEXACT}, set @p r to the result of @p fegetround() called once, call
 *   @p fesetround() once with @p{FE_TOWARDZERO} and set @p xn to @p{x / u.e}.
 *   @traced_from{HLRQ_LIBM_SQRTL_X86_64_SQRTL_01,
 *     HLRQ_LIBM_SQRTL_X86_64_SQRTL_06}
 * - @llrid{LLRQ_LIBM_SQRTL_X86_64_SQRTL_11}: If @p x is positive, finite and
 *   not zero, @p fetestexcept() called once with @p{FE_INEXACT} returns 0 and
 *   @p xn is equal to @p{u.e}, @p sqrtl() shall call @p fesetenv() once with
 *   the address of @p env and return @p{u.e}.
 *   @traced_from{HLRQ_LIBM_SQRTL_X86_64_SQRTL_01}
 * - @llrid{LLRQ_LIBM_SQRTL_X86_64_SQRTL_12}: If @p x is positive, finite and
 *   not zero, @p fetestexcept() called once with @p{FE_INEXACT} returns 0 and
 *   @p xn is not equal to @p{u.e}, @p sqrtl() shall set @p xn to the result of
 *   @p dec() called once with @p xn and call @p feraiseexcept() once with
 *   @p{FE_INEXACT}.
 *   @traced_from{HLRQ_LIBM_SQRTL_X86_64_SQRTL_01,
 *     HLRQ_LIBM_SQRTL_X86_64_SQRTL_06}
 * - @llrid{LLRQ_LIBM_SQRTL_X86_64_SQRTL_13}: If @p x is positive, finite and
 *   not zero, the quotient is not returned (LLR 11) and @p r is
 *   @p{FE_TONEAREST}, @p sqrtl() shall set @p xn to the result of @p inc()
 *   called once with @p xn.
 *   @traced_from{HLRQ_LIBM_SQRTL_X86_64_SQRTL_01}
 * - @llrid{LLRQ_LIBM_SQRTL_X86_64_SQRTL_14}: If @p x is positive, finite and
 *   not zero, the quotient is not returned (LLR 11) and @p r is @p{FE_UPWARD},
 *   @p sqrtl() shall set @p{u.e} to the result of @p inc() called once with
 *   @p{u.e} and @p xn to the result of @p inc() called once with @p xn.
 *   @traced_from{HLRQ_LIBM_SQRTL_X86_64_SQRTL_01}
 * - @llrid{LLRQ_LIBM_SQRTL_X86_64_SQRTL_15}: If @p x is positive, finite and
 *   not zero, the quotient is not returned (LLR 11) and @p r is neither
 *   @p{FE_TONEAREST} nor @p{FE_UPWARD}, @p sqrtl() shall leave @p xn and
 *   @p{u.e} as they are.
 *   @traced_from{HLRQ_LIBM_SQRTL_X86_64_SQRTL_01}
 * - @llrid{LLRQ_LIBM_SQRTL_X86_64_SQRTL_16}: If @p x is positive, finite and
 *   not zero and the quotient is not returned (LLR 11), @p sqrtl() shall set
 *   @p{u.e} to @p{u.e + xn}, call @p feupdateenv() once with the address of
 *   @p env, decrement @p{u.bits.exp} and return @p{u.e}.
 *   @traced_from{HLRQ_LIBM_SQRTL_X86_64_SQRTL_01,
 *     HLRQ_LIBM_SQRTL_X86_64_SQRTL_06}
 *
 * @design
 * 1. Set @p{u.e} to @p x. @llrref{LLRQ_LIBM_SQRTL_X86_64_SQRTL_01},
 *    @llrref{LLRQ_LIBM_SQRTL_X86_64_SQRTL_02},
 *    @llrref{LLRQ_LIBM_SQRTL_X86_64_SQRTL_03},
 *    @llrref{LLRQ_LIBM_SQRTL_X86_64_SQRTL_04},
 *    @llrref{LLRQ_LIBM_SQRTL_X86_64_SQRTL_05},
 *    @llrref{LLRQ_LIBM_SQRTL_X86_64_SQRTL_06},
 *    @llrref{LLRQ_LIBM_SQRTL_X86_64_SQRTL_07},
 *    @llrref{LLRQ_LIBM_SQRTL_X86_64_SQRTL_08},
 *    @llrref{LLRQ_LIBM_SQRTL_X86_64_SQRTL_09},
 *    @llrref{LLRQ_LIBM_SQRTL_X86_64_SQRTL_10},
 *    @llrref{LLRQ_LIBM_SQRTL_X86_64_SQRTL_11},
 *    @llrref{LLRQ_LIBM_SQRTL_X86_64_SQRTL_12},
 *    @llrref{LLRQ_LIBM_SQRTL_X86_64_SQRTL_13},
 *    @llrref{LLRQ_LIBM_SQRTL_X86_64_SQRTL_14},
 *    @llrref{LLRQ_LIBM_SQRTL_X86_64_SQRTL_15},
 *    @llrref{LLRQ_LIBM_SQRTL_X86_64_SQRTL_16}
 * 2. If @p{u.bits.exp} is equal to @p{LDBL_MAX_EXP * 2 - 1}:
 *    @llrref{LLRQ_LIBM_SQRTL_X86_64_SQRTL_02}
 *    1. Return @p{(x * x + x)}.
 * 3. If @p{(u.bits.manh | u.bits.manl | u.bits.exp)} is equal to @p 0:
 *    @llrref{LLRQ_LIBM_SQRTL_X86_64_SQRTL_03}
 *    1. Return @p{(x)}.
 * 4. If @p{u.bits.sign} is not equal to @p 0:
 *    @llrref{LLRQ_LIBM_SQRTL_X86_64_SQRTL_04}
 *    1. Return @p{((x - x) / (x - x))}.
 * 5. Call @p feholdexcept() with the argument @p{&env}.
 *    @llrref{LLRQ_LIBM_SQRTL_X86_64_SQRTL_05}
 * 6. If @p{u.bits.exp} is equal to @p 0:
 *    @llrref{LLRQ_LIBM_SQRTL_X86_64_SQRTL_06}
 *    1. Multiply @p{u.e} by @p{0x1.0p514}.
 *    2. Set @p k to @p -514.
 * 7. Otherwise: @llrref{LLRQ_LIBM_SQRTL_X86_64_SQRTL_07}
 *    1. Set @p k to @p 0.
 * 8. If @p{(u.bits.exp - 0x3ffe) & 1} is not equal to @p 0:
 *    @llrref{LLRQ_LIBM_SQRTL_X86_64_SQRTL_08}
 *    1. Add @p{u.bits.exp - 0x3fff} to @p k.
 *    2. Set @p{u.bits.exp} to @p{0x3fff}.
 * 9. Otherwise: @llrref{LLRQ_LIBM_SQRTL_X86_64_SQRTL_09}
 *    1. Add @p{u.bits.exp - 0x4000} to @p k.
 *    2. Set @p{u.bits.exp} to @p{0x4000}.
 * 10. Call @p sqrt() with the argument @p{u.e}, and store the result in @p xn.
 *     @llrref{LLRQ_LIBM_SQRTL_X86_64_SQRTL_10}
 * 11. Set @p lo to @p{u.e}. @llrref{LLRQ_LIBM_SQRTL_X86_64_SQRTL_10}
 * 12. Set @p{u.bits.manl} to @p 0. @llrref{LLRQ_LIBM_SQRTL_X86_64_SQRTL_10}
 * 13. Set @p lo to @p{(lo - u.e) / xn}.
 *     @llrref{LLRQ_LIBM_SQRTL_X86_64_SQRTL_10}
 * 14. Set @p xn to @p{xn + (u.e / xn)}.
 *     @llrref{LLRQ_LIBM_SQRTL_X86_64_SQRTL_10}
 * 15. Set @p{u.e} to @p{xn + lo}. @llrref{LLRQ_LIBM_SQRTL_X86_64_SQRTL_10}
 * 16. Add @p{(k >> 1) - 1} to @p{u.bits.exp}.
 *     @llrref{LLRQ_LIBM_SQRTL_X86_64_SQRTL_10}
 * 17. Call @p feclearexcept() with the argument @p{FE_INEXACT}.
 *     @llrref{LLRQ_LIBM_SQRTL_X86_64_SQRTL_10}
 * 18. Call @p fegetround(), and store the result in @p r.
 *     @llrref{LLRQ_LIBM_SQRTL_X86_64_SQRTL_10}
 * 19. Call @p fesetround() with the argument @p{FE_TOWARDZERO}.
 *     @llrref{LLRQ_LIBM_SQRTL_X86_64_SQRTL_10}
 * 20. Set @p xn to @p{x / u.e}. @llrref{LLRQ_LIBM_SQRTL_X86_64_SQRTL_10}
 * 21. Call @p fetestexcept() with the argument @p{FE_INEXACT}; if its result is
 *     equal to @p 0: @llrref{LLRQ_LIBM_SQRTL_X86_64_SQRTL_11},
 *     @llrref{LLRQ_LIBM_SQRTL_X86_64_SQRTL_12}
 *     1. If @p xn is equal to @p{u.e}: @llrref{LLRQ_LIBM_SQRTL_X86_64_SQRTL_11}
 *        1. Call @p fesetenv() with the argument @p{&env}.
 *        2. Return @p{(u.e)}.
 *     2. Call @p dec() with the argument @p xn, and store the result in @p xn.
 *        @llrref{LLRQ_LIBM_SQRTL_X86_64_SQRTL_12}
 *     3. Call @p feraiseexcept() with the argument @p{FE_INEXACT}.
 *        @llrref{LLRQ_LIBM_SQRTL_X86_64_SQRTL_12}
 * 22. If @p r is equal to @p{FE_TONEAREST}:
 *     @llrref{LLRQ_LIBM_SQRTL_X86_64_SQRTL_13}
 *     1. Call @p inc() with the argument @p xn, and store the result in @p xn.
 * 23. Otherwise, if @p r is equal to @p{FE_UPWARD}:
 *     @llrref{LLRQ_LIBM_SQRTL_X86_64_SQRTL_14},
 *     @llrref{LLRQ_LIBM_SQRTL_X86_64_SQRTL_15}
 *     1. Call @p inc() with the argument @p{u.e}, and store the result in
 *        @p{u.e}. @llrref{LLRQ_LIBM_SQRTL_X86_64_SQRTL_14}
 *     2. Call @p inc() with the argument @p xn, and store the result in @p xn.
 *        @llrref{LLRQ_LIBM_SQRTL_X86_64_SQRTL_14}
 * 24. Set @p{u.e} to @p{u.e + xn}. @llrref{LLRQ_LIBM_SQRTL_X86_64_SQRTL_16}
 * 25. Call @p feupdateenv() with the argument @p{&env}.
 *     @llrref{LLRQ_LIBM_SQRTL_X86_64_SQRTL_16}
 * 26. Decrement @p{u.bits.exp}. @llrref{LLRQ_LIBM_SQRTL_X86_64_SQRTL_16}
 * 27. Return @p{(u.e)}. @llrref{LLRQ_LIBM_SQRTL_X86_64_SQRTL_16}
 *
 * @calls
 * - feholdexcept()
 * - sqrt()
 * - feclearexcept()
 * - fegetround()
 * - fesetround()
 * - fetestexcept()
 * - fesetenv()
 * - dec()
 * - feraiseexcept()
 * - inc()
 * - feupdateenv()
 */
long double
sqrtl(long double x)
{
	ieee_l2bits_t u;
	int k, r;
	long double lo, xn;
	fenv_t env;

	u.e = x;

	/* If x = NaN, then sqrt(x) = NaN. */
	/* If x = Inf, then sqrt(x) = Inf. */
	/* If x = -Inf, then sqrt(x) = NaN. */
	if (u.bits.exp == LDBL_MAX_EXP * 2 - 1) {
		return (x * x + x);
	}

	/* If x = +-0, then sqrt(x) = +-0. */
	if ((u.bits.manh | u.bits.manl | u.bits.exp) == 0) {
		return (x);
	}

	/* If x < 0, then raise invalid and return NaN */
	if (u.bits.sign) {
		return ((x - x) / (x - x));
	}

	feholdexcept(&env);

	if (u.bits.exp == 0) {
		/* Adjust subnormal numbers. */
		u.e *= 0x1.0p514;
		k = -514;
	} else {
		k = 0;
	}
	/*
	 * u.e is a normal number, so break it into u.e = e*2^n where
	 * u.e = (2*e)*2^2k for odd n and u.e = (4*e)*2^2k for even n.
	 */
	if ((u.bits.exp - 0x3ffe) & 1) {	/* n is odd.     */
		k += u.bits.exp - 0x3fff;	/* 2k = n - 1.   */
		u.bits.exp = 0x3fff;		/* u.e in [1,2). */
	} else {
		k += u.bits.exp - 0x4000;	/* 2k = n - 2.   */
		u.bits.exp = 0x4000;		/* u.e in [2,4). */
	}

	/*
	 * Newton's iteration.
	 * Split u.e into a high and low part to achieve additional precision.
	 */
	xn = sqrt(u.e);			/* 53-bit estimate of sqrtl(x). */
	lo = u.e;
	u.bits.manl = 0;		/* Zero out lower bits. */
	lo = (lo - u.e) / xn;		/* Low bits divided by xn. */
	xn = xn + (u.e / xn);		/* High portion of estimate. */
	u.e = xn + lo;			/* Combine everything. */
	u.bits.exp += (k >> 1) - 1;

	feclearexcept(FE_INEXACT);
	r = fegetround();
	fesetround(FE_TOWARDZERO);	/* Set to round-toward-zero. */
	xn = x / u.e;			/* Chopped quotient (inexact?). */

	if (!fetestexcept(FE_INEXACT)) { /* Quotient is exact. */
		if (xn == u.e) {
			fesetenv(&env);
			return (u.e);
		}
		/* Round correctly for inputs like x = y**2 - ulp. */
		xn = dec(xn);		/* xn = xn - ulp. */
		/* The root is not exact: raise inexact. */
		feraiseexcept(FE_INEXACT);
	}

	if (r == FE_TONEAREST) {
		xn = inc(xn);		/* xn = xn + ulp. */
	} else if (r == FE_UPWARD) {
		u.e = inc(u.e);		/* u.e = u.e + ulp. */
		xn = inc(xn);		/* xn  = xn + ulp. */
	}
	u.e = u.e + xn;				/* Chopped sum. */
	feupdateenv(&env);	/* Restore env and raise inexact */
	u.bits.exp--;
	return (u.e);
}
