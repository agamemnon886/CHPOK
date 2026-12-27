/*-
 * SPDX-License-Identifier: BSD-2-Clause
 *
 * Copyright (c) 2005-2011 David Schultz <das@FreeBSD.ORG>
 * Copyright (C) 2026 Kirill Brazhnikov <agamemnon886@gmail.com>
 * All rights reserved.
 *
 * Redistribution and use in source and binary forms, with or without
 * modification, are permitted provided that the following conditions
 * are met:
 * 1. Redistributions of source code must retain the above copyright
 *    notice, this list of conditions and the following disclaimer.
 * 2. Redistributions in binary form must reproduce the above copyright
 *    notice, this list of conditions and the following disclaimer in the
 *    documentation and/or other materials provided with the distribution.
 *
 * THIS SOFTWARE IS PROVIDED BY THE AUTHOR AND CONTRIBUTORS ``AS IS'' AND
 * ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE
 * IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE
 * ARE DISCLAIMED.  IN NO EVENT SHALL THE AUTHOR OR CONTRIBUTORS BE LIABLE
 * FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR CONSEQUENTIAL
 * DAMAGES (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS
 * OR SERVICES; LOSS OF USE, DATA, OR PROFITS; OR BUSINESS INTERRUPTION)
 * HOWEVER CAUSED AND ON ANY THEORY OF LIABILITY, WHETHER IN CONTRACT, STRICT
 * LIABILITY, OR TORT (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY
 * OUT OF THE USE OF THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF
 * SUCH DAMAGE.
 *
 * Modified by Kirill Brazhnikov, 2026-12-19: ported from FreeBSD
 * lib/msun/src/s_fmaf.c (main, 2813ca7d2514): struct dd is libm_ddf_t of
 * math_private.h; _SLOW2SUM() and _MUL() of FreeBSD's math_private.h are
 * written out in dd_add() and dd_mul(), with the constant _CC as the local
 * split of dd_mul(); the pragma STDC FENV_ACCESS, which GCC ignores with a
 * warning, is left out (the library is compiled without optimization, so that
 * no operation moves across the calls of <fenv.h>); the switches
 * USE_BUILTIN_FMAF and _RENAME_FMAF, which no build defines, are left out; the
 * comments that described the functions are in their Doxygen headers; the file
 * and the functions have Doxygen headers, with their requirements.
 *
 * Modified by Kirill Brazhnikov, 2026-12-24: the bodies of if, else and loops
 * are in braces.
 *
 * Modified by Kirill Brazhnikov, 2026-12-27: the comments use the present names
 * of the libraries.
 */

/**
 * @file
 * fmaf() of libm (FreeBSD msun): x times y plus z, rounded once.
 */

#include <fenv.h>
#include <float.h>
#include <math.h>

#include "math_private.h"

/**
 * @funcname dd_add
 *
 * @description
 * Computes a plus b exactly, as libm_ddf_t: hi is the sum rounded to a float
 * and lo the error of that rounding (Knuth's two-sum), for any order of
 * magnitude of a and b. fmaf() calls it in the rounding direction to nearest,
 * with finite numbers.
 *
 * @params
 * @table
 * @row{a, float, [in] The first number.}
 * @row{b, float, [in] The second number.}
 * @endtable
 *
 * @return a plus b, exactly, as hi plus lo.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{ret, libm_ddf_t, The sum}
 * @row{t1, volatile float, The part of the rounded sum that comes from a
 *   (volatile, so that the compiler keeps the operations as written)}
 * @row{t2, float, The part of the rounded sum that comes from b}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBM_FMAF_DD_ADD_01}: If @p a and @p b are finite, their sum
 *   rounded to a float is finite and the rounding direction is to nearest,
 *   @p dd_add() shall return a pair whose @p hi is the sum rounded to a float
 *   and whose @p lo is the sum minus @p hi, exactly.
 *   @traced_from{SRQ_LIBM_MAXMIN_004}
 *   @traces_to{LLRQ_LIBM_FMAF_DD_ADD_01}
 *
 * @llr
 * - @llrid{LLRQ_LIBM_FMAF_DD_ADD_01}: @p dd_add() shall set @p{ret.hi} to
 *   @p{a + b}, @p t1 to @p{ret.hi - b}, @p t2 to @p{ret.hi - t1} and @p{ret.lo}
 *   to @p{(a - t1) + (b - t2)}, and return @p ret.
 *   @traced_from{HLRQ_LIBM_FMAF_DD_ADD_01}
 *
 * @design
 * 1. Set @p{ret.hi} to @p{a + b}. @llrref{LLRQ_LIBM_FMAF_DD_ADD_01}
 * 2. Set @p t1 to @p{ret.hi - b}. @llrref{LLRQ_LIBM_FMAF_DD_ADD_01}
 * 3. Set @p t2 to @p{ret.hi - t1}. @llrref{LLRQ_LIBM_FMAF_DD_ADD_01}
 * 4. Set @p{ret.lo} to @p{(a - t1) + (b - t2)}.
 *    @llrref{LLRQ_LIBM_FMAF_DD_ADD_01}
 * 5. Return @p{(ret)}. @llrref{LLRQ_LIBM_FMAF_DD_ADD_01}
 *
 * @calls
 * None.
 */
static inline libm_ddf_t
dd_add(float a, float b)
{
	libm_ddf_t ret;
	volatile float t1;
	float t2;

	ret.hi = a + b;
	t1 = ret.hi - b;
	t2 = ret.hi - t1;
	ret.lo = (a - t1) + (b - t2);
	return (ret);
}

/**
 * @funcname add_adjusted
 *
 * @description
 * Computes a plus b rounded to a float, with a small tweak: if the sum is
 * inexact, the lowest bit of the result is made a sticky bit that sums up the
 * bits lost to rounding (the result is moved one unit in the last place toward
 * the exact sum when that bit is 0). This undoes the effect of a double
 * rounding when the result is added to a number of a greater exponent (see J.
 * Coonen, An Implementation Guide to a Proposed Standard for Floating-Point
 * Arithmetic, Computer, vol. 13, no. 1, January 1980).
 *
 * @params
 * @table
 * @row{a, float, [in] The first number.}
 * @row{b, float, [in] The second number.}
 * @endtable
 *
 * @return The sum, rounded, with its lowest bit a sticky bit.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{sum, libm_ddf_t, a plus b, exactly}
 * @row{hibits, uint32_t, The bits of the rounded sum}
 * @row{lobits, uint32_t, The bits of the error of the rounding}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBM_FMAF_ADD_ADJUSTED_01}: If @p a and @p b are finite, the
 *   magnitude of their sum is less than 2 and the rounding direction is to
 *   nearest and their sum is a float, @p add_adjusted() shall return the sum.
 *   @traced_from{SRQ_LIBM_MAXMIN_004}
 *   @traces_to{LLRQ_LIBM_FMAF_ADD_ADJUSTED_01, LLRQ_LIBM_FMAF_ADD_ADJUSTED_03}
 * - @hlrid{HLRQ_LIBM_FMAF_ADD_ADJUSTED_02}: If @p a and @p b are finite, the
 *   magnitude of their sum is less than 2 and the rounding direction is to
 *   nearest, their sum is not a float and the lowest bit of the fraction of the
 *   sum rounded to a float is 1, @p add_adjusted() shall return the sum rounded
 *   to a float.
 *   @traced_from{SRQ_LIBM_MAXMIN_004}
 *   @traces_to{LLRQ_LIBM_FMAF_ADD_ADJUSTED_01, LLRQ_LIBM_FMAF_ADD_ADJUSTED_03}
 * - @hlrid{HLRQ_LIBM_FMAF_ADD_ADJUSTED_03}: If @p a and @p b are finite, the
 *   magnitude of their sum is less than 2 and the rounding direction is to
 *   nearest, their sum is not a float and the lowest bit of the fraction of the
 *   sum rounded to a float is 0, @p add_adjusted() shall return the float next
 *   to that rounded sum in the direction of the sum, whose lowest bit is 1.
 *   @traced_from{SRQ_LIBM_MAXMIN_004}
 *   @traces_to{LLRQ_LIBM_FMAF_ADD_ADJUSTED_01, LLRQ_LIBM_FMAF_ADD_ADJUSTED_02}
 *
 * @llr
 * - @llrid{LLRQ_LIBM_FMAF_ADD_ADJUSTED_01}: @p add_adjusted() shall call
 *   @p dd_add() once with @p a and @p b and set @p sum to its result.
 *   @traced_from{HLRQ_LIBM_FMAF_ADD_ADJUSTED_01,
 *     HLRQ_LIBM_FMAF_ADD_ADJUSTED_02, HLRQ_LIBM_FMAF_ADD_ADJUSTED_03}
 * - @llrid{LLRQ_LIBM_FMAF_ADD_ADJUSTED_02}: If @p{sum.lo} is not 0 and the
 *   lowest bit of @p hibits, the bits of @p{sum.hi}, is 0, @p add_adjusted()
 *   shall add @p{1 - ((hibits ^ lobits) >> 30)}, modulo 2 raised to the power
 *   32, to @p hibits, with @p lobits the bits of @p{sum.lo}, and return the
 *   float whose bits are @p hibits.
 *   @traced_from{HLRQ_LIBM_FMAF_ADD_ADJUSTED_03}
 * - @llrid{LLRQ_LIBM_FMAF_ADD_ADJUSTED_03}: If @p{sum.lo} is 0, or the lowest
 *   bit of the bits of @p{sum.hi} is 1, @p add_adjusted() shall return
 *   @p{sum.hi}.
 *   @traced_from{HLRQ_LIBM_FMAF_ADD_ADJUSTED_01,
 *     HLRQ_LIBM_FMAF_ADD_ADJUSTED_02}
 *
 * @design
 * 1. Call @p dd_add() with the arguments @p a and @p b, and store the result in
 *    @p sum. @llrref{LLRQ_LIBM_FMAF_ADD_ADJUSTED_01}
 * 2. If @p{sum.lo} is not equal to @p 0:
 *    @llrref{LLRQ_LIBM_FMAF_ADD_ADJUSTED_02},
 *    @llrref{LLRQ_LIBM_FMAF_ADD_ADJUSTED_03}
 *    1. Use the macro @p GET_FLOAT_WORD() with the arguments @p hibits and
 *       @p sum.hi.
 *    2. If @p{(hibits & 1)} is equal to @p 0:
 *       @llrref{LLRQ_LIBM_FMAF_ADD_ADJUSTED_02}
 *       1. Use the macro @p GET_FLOAT_WORD() with the arguments @p lobits and
 *          @p sum.lo.
 *       2. Add @p{1 - ((hibits ^ lobits) >> 30)} to @p hibits.
 *       3. Use the macro @p SET_FLOAT_WORD() with the arguments @p{sum.hi} and
 *          @p hibits.
 * 3. Return @p{(sum.hi)}. @llrref{LLRQ_LIBM_FMAF_ADD_ADJUSTED_02},
 *    @llrref{LLRQ_LIBM_FMAF_ADD_ADJUSTED_03}
 *
 * @calls
 * - dd_add()
 */
static inline float
add_adjusted(float a, float b)
{
	libm_ddf_t sum;
	uint32_t hibits, lobits;

	sum = dd_add(a, b);
	if (sum.lo != 0) {
		GET_FLOAT_WORD(hibits, sum.hi);
		if ((hibits & 1) == 0) {
			/* hibits += (int)copysignf(1.0f, sum.hi * sum.lo); */
			GET_FLOAT_WORD(lobits, sum.lo);
			hibits += 1 - ((hibits ^ lobits) >> 30);
			SET_FLOAT_WORD(sum.hi, hibits);
		}
	}
	return (sum.hi);
}

/**
 * @funcname add_and_denormalize
 *
 * @description
 * Computes a plus b times 2 raised to the power scale with a single rounding,
 * for a result that is subnormal, without a double rounding: if the scaling
 * loses at least two bits, the first lost bit is a round bit and the lowest bit
 * of the rounded sum is made a sticky bit, so that the hardware breaks ties in
 * the right direction; if it loses only one, the tie is broken here.
 *
 * @params
 * @table
 * @row{a, float, [in] The first number.}
 * @row{b, float, [in] The second number.}
 * @row{scale, int, [in] The power of 2.}
 * @endtable
 *
 * @return (a + b) times 2 raised to the power scale, rounded once.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{sum, libm_ddf_t, a plus b, exactly}
 * @row{hibits, uint32_t, The bits of the rounded sum}
 * @row{lobits, uint32_t, The bits of the error of the rounding}
 * @row{bits_lost, int, The number of bits that the scaling loses}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBM_FMAF_ADD_AND_DENORMALIZE_01}: If @p a and @p b are finite,
 *   the rounding direction is to nearest and their sum times 2 raised to the
 *   power @p scale is less than the least normal float in magnitude,
 *   @p add_and_denormalize() shall return the sum times 2 raised to the power
 *   @p scale, rounded once to a float, to nearest.
 *   @traced_from{SRQ_LIBM_MAXMIN_004}
 *   @traces_to{LLRQ_LIBM_FMAF_ADD_AND_DENORMALIZE_01,
 *     LLRQ_LIBM_FMAF_ADD_AND_DENORMALIZE_02,
 *     LLRQ_LIBM_FMAF_ADD_AND_DENORMALIZE_03,
 *     LLRQ_LIBM_FMAF_ADD_AND_DENORMALIZE_05}
 * - @hlrid{HLRQ_LIBM_FMAF_ADD_AND_DENORMALIZE_02}: If @p a and @p b are finite,
 *   the rounding direction is to nearest and their sum times 2 raised to the
 *   power @p scale is less than the least normal float in magnitude, the sum is
 *   not a float and the exponent of the sum rounded to a float plus @p scale is
 *   the exponent of the least normal float (one bit is lost when the result is
 *   made subnormal), @p add_and_denormalize() shall raise @p{FE_UNDERFLOW}.
 *   @traced_from{SRQ_LIBM_MAXMIN_004}
 *   @traces_to{LLRQ_LIBM_FMAF_ADD_AND_DENORMALIZE_01,
 *     LLRQ_LIBM_FMAF_ADD_AND_DENORMALIZE_02,
 *     LLRQ_LIBM_FMAF_ADD_AND_DENORMALIZE_04}
 *
 * @llr
 * - @llrid{LLRQ_LIBM_FMAF_ADD_AND_DENORMALIZE_01}: @p add_and_denormalize()
 *   shall call @p dd_add() once with @p a and @p b and set @p sum to its
 *   result.
 *   @traced_from{HLRQ_LIBM_FMAF_ADD_AND_DENORMALIZE_01,
 *     HLRQ_LIBM_FMAF_ADD_AND_DENORMALIZE_02}
 * - @llrid{LLRQ_LIBM_FMAF_ADD_AND_DENORMALIZE_02}: If @p{sum.lo} is not 0,
 *   @p add_and_denormalize() shall set @p bits_lost to minus @p{(int)(hibits >>
 *   23) & 0xff} minus @p scale plus 1, with @p hibits the bits of @p{sum.hi}.
 *   @traced_from{HLRQ_LIBM_FMAF_ADD_AND_DENORMALIZE_01,
 *     HLRQ_LIBM_FMAF_ADD_AND_DENORMALIZE_02}
 * - @llrid{LLRQ_LIBM_FMAF_ADD_AND_DENORMALIZE_03}: If and only if @p{sum.lo} is
 *   not 0 and either @p bits_lost is not 1 and the lowest bit of @p hibits is
 *   0, or @p bits_lost is 1 and that bit is 1, @p add_and_denormalize() shall
 *   add @p{1 - (((hibits ^ lobits) >> 30) & 2)}, modulo 2 raised to the power
 *   32, to @p hibits, with @p lobits the bits of @p{sum.lo}, and set @p{sum.hi}
 *   to the float whose bits are @p hibits.
 *   @traced_from{HLRQ_LIBM_FMAF_ADD_AND_DENORMALIZE_01}
 * - @llrid{LLRQ_LIBM_FMAF_ADD_AND_DENORMALIZE_04}: If and only if @p{sum.lo} is
 *   not 0 and @p bits_lost is 1, @p add_and_denormalize() shall call
 *   @p feraiseexcept() once with @p{FE_UNDERFLOW}.
 *   @traced_from{HLRQ_LIBM_FMAF_ADD_AND_DENORMALIZE_02}
 * - @llrid{LLRQ_LIBM_FMAF_ADD_AND_DENORMALIZE_05}: @p add_and_denormalize()
 *   shall return the result of @p ldexpf() called once with @p{sum.hi} and
 *   @p scale.
 *   @traced_from{HLRQ_LIBM_FMAF_ADD_AND_DENORMALIZE_01}
 *
 * @design
 * 1. Call @p dd_add() with the arguments @p a and @p b, and store the result in
 *    @p sum. @llrref{LLRQ_LIBM_FMAF_ADD_AND_DENORMALIZE_01}
 * 2. If @p{sum.lo} is not equal to @p 0:
 *    @llrref{LLRQ_LIBM_FMAF_ADD_AND_DENORMALIZE_02},
 *    @llrref{LLRQ_LIBM_FMAF_ADD_AND_DENORMALIZE_03},
 *    @llrref{LLRQ_LIBM_FMAF_ADD_AND_DENORMALIZE_04}
 *    1. Use the macro @p GET_FLOAT_WORD() with the arguments @p hibits and
 *       @p sum.hi.
 *    2. Set @p bits_lost to @p{-((int)(hibits >> 23) & 0xff) - scale + 1}.
 *    3. If @p{(bits_lost != 1) ^ (int)(hibits & 1)} is true:
 *       @llrref{LLRQ_LIBM_FMAF_ADD_AND_DENORMALIZE_03}
 *       1. Use the macro @p GET_FLOAT_WORD() with the arguments @p lobits and
 *          @p sum.lo.
 *       2. Add @p{1 - (((hibits ^ lobits) >> 30) & 2)} to @p hibits.
 *       3. Use the macro @p SET_FLOAT_WORD() with the arguments @p{sum.hi} and
 *          @p hibits.
 *    4. If @p bits_lost is equal to @p 1:
 *       @llrref{LLRQ_LIBM_FMAF_ADD_AND_DENORMALIZE_04}
 *       1. Call @p feraiseexcept() with the argument @p{FE_UNDERFLOW}.
 * 3. Call @p ldexpf() with the arguments @p{sum.hi} and @p scale, and return
 *    its result. @llrref{LLRQ_LIBM_FMAF_ADD_AND_DENORMALIZE_05}
 *
 * @calls
 * - dd_add()
 * - feraiseexcept()
 * - ldexpf()
 */
static inline float
add_and_denormalize(float a, float b, int scale)
{
	libm_ddf_t sum;
	uint32_t hibits, lobits;
	int bits_lost;

	sum = dd_add(a, b);

	/*
	 * If we are losing at least two bits of accuracy to denormalization,
	 * then the first lost bit becomes a round bit, and we adjust the
	 * lowest bit of sum.hi to make it a sticky bit summarizing all the
	 * bits in sum.lo. With the sticky bit adjusted, the hardware will
	 * break any ties in the correct direction.
	 *
	 * If we are losing only one bit to denormalization, however, we must
	 * break the ties manually.
	 */
	if (sum.lo != 0) {
		GET_FLOAT_WORD(hibits, sum.hi);
		bits_lost = -((int)(hibits >> 23) & 0xff) - scale + 1;
		if ((bits_lost != 1) ^ (int)(hibits & 1)) {
			/* hibits += (int)copysign(1.0, sum.hi * sum.lo) */
			GET_FLOAT_WORD(lobits, sum.lo);
			hibits += 1 - (((hibits ^ lobits) >> 30) & 2);
			SET_FLOAT_WORD(sum.hi, hibits);
		}
		if (bits_lost == 1) {
			feraiseexcept(FE_UNDERFLOW);
		}
	}
	return (ldexpf(sum.hi, scale));
}

/**
 * @funcname dd_mul
 *
 * @description
 * Computes a times b exactly, as libm_ddf_t, by Dekker's technique: each number
 * is split into two halves whose products are exact (T. Dekker, A
 * Floating-Point Technique for Extending the Available Precision, Numer. Math.
 * 18, 224-242, 1971). a and b are normal, so that nothing overflows or
 * underflows, and the rounding direction is to nearest.
 *
 * @params
 * @table
 * @row{a, float, [in] The first number.}
 * @row{b, float, [in] The second number.}
 * @endtable
 *
 * @return a times b, exactly, as hi plus lo.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{split, static const float, 2 raised to the power 12, plus 1: the product
 *   by it splits a float into two halves of 12 bits}
 * @row{ret, libm_ddf_t, The product}
 * @row{ha, float, The high half of a}
 * @row{hb, float, The high half of b}
 * @row{la, float, The low half of a}
 * @row{lb, float, The low half of b}
 * @row{t, float, A product used to split, then a sum of the products of a high
 *   and a low half}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBM_FMAF_DD_MUL_01}: If the magnitudes of @p a and @p b are at
 *   least 0.5 and less than 1 and the rounding direction is to nearest,
 *   @p dd_mul() shall return a pair whose @p hi and @p lo sum to the product of
 *   @p a and @p b, exactly, @p hi holding its 24 high-order bits.
 *   @traced_from{SRQ_LIBM_MAXMIN_004}
 *   @traces_to{LLRQ_LIBM_FMAF_DD_MUL_01}
 *
 * @llr
 * - @llrid{LLRQ_LIBM_FMAF_DD_MUL_01}: @p dd_mul() shall set @p t to @p{a *
 *   split}, @p ha to @p{t + (a - t)} and @p la to @p{a - ha}, then @p t to
 *   @p{b * split}, @p hb to @p{t + (b - t)} and @p lb to @p{b - hb}, then
 *   @p{ret.hi} to @p{a * b}, @p t to @p{ha * lb + (ha * hb - ret.hi)} and
 *   @p{ret.lo} to @p{la * lb + (la * hb + t)}, with @p split @p{0x1p12F + 1},
 *   and return @p ret.
 *   @traced_from{HLRQ_LIBM_FMAF_DD_MUL_01}
 *
 * @design
 * 1. Set @p t to @p{a * split}. @llrref{LLRQ_LIBM_FMAF_DD_MUL_01}
 * 2. Set @p ha to @p{t + (a - t)}. @llrref{LLRQ_LIBM_FMAF_DD_MUL_01}
 * 3. Set @p la to @p{a - ha}. @llrref{LLRQ_LIBM_FMAF_DD_MUL_01}
 * 4. Set @p t to @p{b * split}. @llrref{LLRQ_LIBM_FMAF_DD_MUL_01}
 * 5. Set @p hb to @p{t + (b - t)}. @llrref{LLRQ_LIBM_FMAF_DD_MUL_01}
 * 6. Set @p lb to @p{b - hb}. @llrref{LLRQ_LIBM_FMAF_DD_MUL_01}
 * 7. Set @p{ret.hi} to @p{a * b}. @llrref{LLRQ_LIBM_FMAF_DD_MUL_01}
 * 8. Set @p t to @p{ha * lb + (ha * hb - ret.hi)}.
 *    @llrref{LLRQ_LIBM_FMAF_DD_MUL_01}
 * 9. Set @p{ret.lo} to @p{la * lb + (la * hb + t)}.
 *    @llrref{LLRQ_LIBM_FMAF_DD_MUL_01}
 * 10. Return @p{(ret)}. @llrref{LLRQ_LIBM_FMAF_DD_MUL_01}
 *
 * @calls
 * None.
 */
static inline libm_ddf_t
dd_mul(float a, float b)
{
	static const float split = 0x1p12F + 1;
	libm_ddf_t ret;
	float ha, hb, la, lb, t;

	t = a * split;
	ha = t + (a - t);
	la = a - ha;

	t = b * split;
	hb = t + (b - t);
	lb = b - hb;

	ret.hi = a * b;
	t = ha * lb + (ha * hb - ret.hi);
	ret.lo = la * lb + (la * hb + t);
	return (ret);
}

/**
 * @funcname fmaf
 *
 * @description
 * Computes x times y plus z with a single rounding (C standard). Zeros,
 * infinities and NaNs are handled first, by the operations themselves; a
 * product far below z gives z or its neighbour in the current rounding
 * direction. Otherwise the fractions of x and y are multiplied exactly as
 * libm_ddf_t and z, scaled to them, is added exactly, in the rounding direction
 * to nearest; the low parts are added with a sticky bit, and the result is
 * rounded once and scaled back, in the current rounding direction (see
 * add_adjusted() and add_and_denormalize()). FreeBSD notes that the technique,
 * adapted from Dekker, is sensitive to the rounding precision and slower than a
 * hardware instruction.
 *
 * @params
 * @table
 * @row{x, float, [in] The first factor.}
 * @row{y, float, [in] The second factor.}
 * @row{z, float, [in] The addend.}
 * @endtable
 *
 * @return x times y plus z, rounded once.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{xs, float, The fraction of x}
 * @row{ys, float, The fraction of y}
 * @row{zs, float, The fraction of z, then z scaled to x times y}
 * @row{adj, float, The sum of the low parts, with a sticky bit}
 * @row{ret, float, The result in a directed rounding direction}
 * @row{xy, libm_ddf_t, The product of the fractions, exactly}
 * @row{r, libm_ddf_t, The high part of the product plus zs, exactly}
 * @row{sum, libm_ddf_t, The sum of all the parts in a directed rounding
 *   direction}
 * @row{inexact, int, The flag of FE_INEXACT on entry: not 0 if it was set}
 * @row{oround, int, The rounding direction on entry}
 * @row{ex, int, The exponent of x}
 * @row{ey, int, The exponent of y}
 * @row{ez, int, The exponent of z}
 * @row{spread, int, The exponent of the product minus that of z, then the
 *   exponent of the product}
 * @row{vxs, volatile float, xs (volatile, a workaround for clang issue 8472)}
 * @row{vzs, volatile float, zs (volatile, a workaround for a common
 *   subexpression bug of GCC)}
 * @row{vlo, volatile float, sum.lo (volatile, a workaround for clang issue
 *   8472)}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBM_FMAF_FMAF_01}: If @p x, @p y and @p z are finite and @p x
 *   times @p y plus @p z, computed exactly, is not zero, @p fmaf() shall return
 *   it rounded once to a float in the current rounding direction.
 *   @traced_from{SRQ_LIBM_MAXMIN_004}
 *   @traces_to{LLRQ_LIBM_FMAF_FMAF_01, LLRQ_LIBM_FMAF_FMAF_02,
 *     LLRQ_LIBM_FMAF_FMAF_05, LLRQ_LIBM_FMAF_FMAF_08, LLRQ_LIBM_FMAF_FMAF_09,
 *     LLRQ_LIBM_FMAF_FMAF_10, LLRQ_LIBM_FMAF_FMAF_11, LLRQ_LIBM_FMAF_FMAF_12,
 *     LLRQ_LIBM_FMAF_FMAF_13, LLRQ_LIBM_FMAF_FMAF_14, LLRQ_LIBM_FMAF_FMAF_15,
 *     LLRQ_LIBM_FMAF_FMAF_16, LLRQ_LIBM_FMAF_FMAF_17, LLRQ_LIBM_FMAF_FMAF_20,
 *     LLRQ_LIBM_FMAF_FMAF_22, LLRQ_LIBM_FMAF_FMAF_23, LLRQ_LIBM_FMAF_FMAF_24}
 * - @hlrid{HLRQ_LIBM_FMAF_FMAF_02}: If @p x, @p y and @p z are finite and @p x
 *   times @p y plus @p z, computed exactly, is not a float, @p fmaf() shall
 *   raise @p{FE_INEXACT}.
 *   @traced_from{SRQ_LIBM_MAXMIN_004}
 *   @traces_to{LLRQ_LIBM_FMAF_FMAF_02, LLRQ_LIBM_FMAF_FMAF_05,
 *     LLRQ_LIBM_FMAF_FMAF_06, LLRQ_LIBM_FMAF_FMAF_17, LLRQ_LIBM_FMAF_FMAF_18,
 *     LLRQ_LIBM_FMAF_FMAF_20, LLRQ_LIBM_FMAF_FMAF_22, LLRQ_LIBM_FMAF_FMAF_23,
 *     LLRQ_LIBM_FMAF_FMAF_24}
 * - @hlrid{HLRQ_LIBM_FMAF_FMAF_03}: If @p x, @p y and @p z are finite and the
 *   result is subnormal or zero and not equal to @p x times @p y plus @p z,
 *   computed exactly, @p fmaf() shall raise @p{FE_UNDERFLOW}.
 *   @traced_from{SRQ_LIBM_MAXMIN_004}
 *   @traces_to{LLRQ_LIBM_FMAF_FMAF_02, LLRQ_LIBM_FMAF_FMAF_07,
 *     LLRQ_LIBM_FMAF_FMAF_20, LLRQ_LIBM_FMAF_FMAF_21, LLRQ_LIBM_FMAF_FMAF_23,
 *     LLRQ_LIBM_FMAF_FMAF_24}
 * - @hlrid{HLRQ_LIBM_FMAF_FMAF_04}: If @p x, @p y and @p z are finite and the
 *   magnitude of @p x times @p y plus @p z, computed exactly, is greater than
 *   the largest finite float and the result is an infinity, @p fmaf() shall
 *   raise @p{FE_OVERFLOW}.
 *   @traced_from{SRQ_LIBM_MAXMIN_004}
 *   @traces_to{LLRQ_LIBM_FMAF_FMAF_02, LLRQ_LIBM_FMAF_FMAF_20,
 *     LLRQ_LIBM_FMAF_FMAF_23}
 * - @hlrid{HLRQ_LIBM_FMAF_FMAF_05}: If @p x, @p y and @p z are finite and @p x
 *   times @p y plus @p z, computed exactly, is zero, @p fmaf() shall return -0
 *   if the product and @p z are both -0, or if they are not both +0 and the
 *   rounding direction is downward, and +0 otherwise.
 *   @traced_from{SRQ_LIBM_MAXMIN_004}
 *   @traces_to{LLRQ_LIBM_FMAF_FMAF_01, LLRQ_LIBM_FMAF_FMAF_19}
 * - @hlrid{HLRQ_LIBM_FMAF_FMAF_06}: If @p x, @p y or @p z is a NaN, @p fmaf()
 *   shall return a NaN.
 *   @traced_from{SRQ_LIBM_MAXMIN_004}
 *   @traces_to{LLRQ_LIBM_FMAF_FMAF_01, LLRQ_LIBM_FMAF_FMAF_02,
 *     LLRQ_LIBM_FMAF_FMAF_03, LLRQ_LIBM_FMAF_FMAF_04}
 * - @hlrid{HLRQ_LIBM_FMAF_FMAF_07}: If one of @p x and @p y is an infinity and
 *   the other is +0 or -0, and @p z is not a NaN, @p fmaf() shall return a NaN
 *   and raise @p{FE_INVALID}.
 *   @traced_from{SRQ_LIBM_MAXMIN_004}
 *   @traces_to{LLRQ_LIBM_FMAF_FMAF_01}
 * - @hlrid{HLRQ_LIBM_FMAF_FMAF_08}: If one of @p x and @p y is an infinity, the
 *   other is neither zero nor a NaN and @p z is an infinity of the sign
 *   opposite to that of their product, @p fmaf() shall return a NaN and raise
 *   @p{FE_INVALID}.
 *   @traced_from{SRQ_LIBM_MAXMIN_004}
 *   @traces_to{LLRQ_LIBM_FMAF_FMAF_03}
 * - @hlrid{HLRQ_LIBM_FMAF_FMAF_09}: If one of @p x and @p y is an infinity, the
 *   other is neither zero nor a NaN and @p z is finite or an infinity of the
 *   sign of their product, @p fmaf() shall return an infinity with the sign of
 *   the product.
 *   @traced_from{SRQ_LIBM_MAXMIN_004}
 *   @traces_to{LLRQ_LIBM_FMAF_FMAF_02, LLRQ_LIBM_FMAF_FMAF_03}
 * - @hlrid{HLRQ_LIBM_FMAF_FMAF_10}: If @p x and @p y are finite and @p z is an
 *   infinity, @p fmaf() shall return @p z.
 *   @traced_from{SRQ_LIBM_MAXMIN_004}
 *   @traces_to{LLRQ_LIBM_FMAF_FMAF_01, LLRQ_LIBM_FMAF_FMAF_04}
 *
 * @llr
 * - @llrid{LLRQ_LIBM_FMAF_FMAF_01}: If @p x or @p y is equal to 0, @p fmaf()
 *   shall return @p{x * y + z}.
 *   @traced_from{HLRQ_LIBM_FMAF_FMAF_01, HLRQ_LIBM_FMAF_FMAF_05,
 *     HLRQ_LIBM_FMAF_FMAF_06, HLRQ_LIBM_FMAF_FMAF_07, HLRQ_LIBM_FMAF_FMAF_10}
 * - @llrid{LLRQ_LIBM_FMAF_FMAF_02}: If @p x and @p y are not equal to 0 and
 *   @p z is equal to 0, @p fmaf() shall return @p{x * y}.
 *   @traced_from{HLRQ_LIBM_FMAF_FMAF_01, HLRQ_LIBM_FMAF_FMAF_02,
 *     HLRQ_LIBM_FMAF_FMAF_03, HLRQ_LIBM_FMAF_FMAF_04, HLRQ_LIBM_FMAF_FMAF_06,
 *     HLRQ_LIBM_FMAF_FMAF_09}
 * - @llrid{LLRQ_LIBM_FMAF_FMAF_03}: If @p x, @p y and @p z are not equal to 0
 *   and @p x or @p y is an infinity or a NaN, @p fmaf() shall return @p{x * y +
 *   z}.
 *   @traced_from{HLRQ_LIBM_FMAF_FMAF_06, HLRQ_LIBM_FMAF_FMAF_08,
 *     HLRQ_LIBM_FMAF_FMAF_09}
 * - @llrid{LLRQ_LIBM_FMAF_FMAF_04}: If @p x and @p y are finite and not 0 and
 *   @p z is not equal to 0 and is an infinity or a NaN, @p fmaf() shall return
 *   @p z.
 *   @traced_from{HLRQ_LIBM_FMAF_FMAF_06, HLRQ_LIBM_FMAF_FMAF_10}
 * - @llrid{LLRQ_LIBM_FMAF_FMAF_05}: If @p x, @p y and @p z are finite and not
 *   zero, @p fmaf() shall call @p frexpf() once with each of them, setting
 *   @p xs, @p ys and @p zs to the fractions and @p ex, @p ey and @p ez to the
 *   exponents, set @p oround to the result of @p fegetround() called once and
 *   @p spread to @p{ex + ey - ez}.
 *   @traced_from{HLRQ_LIBM_FMAF_FMAF_01, HLRQ_LIBM_FMAF_FMAF_02}
 * - @llrid{LLRQ_LIBM_FMAF_FMAF_06}: If @p x, @p y and @p z are finite and not
 *   zero and @p spread, @p{ex + ey - ez} (the exponents of the fractions of
 *   @p frexpf()), is less than @p{-FLT_MANT_DIG - 1}, @p fmaf() shall call
 *   @p feraiseexcept() once with @p{FE_INEXACT}.
 *   @traced_from{HLRQ_LIBM_FMAF_FMAF_02}
 * - @llrid{LLRQ_LIBM_FMAF_FMAF_07}: If and only if @p x, @p y and @p z are
 *   finite and not zero and @p spread, @p{ex + ey - ez} (the exponents of the
 *   fractions of @p frexpf()), is less than @p{-FLT_MANT_DIG - 1} and @p z is
 *   not normal, @p fmaf() shall call @p feraiseexcept() once with
 *   @p{FE_UNDERFLOW}.
 *   @traced_from{HLRQ_LIBM_FMAF_FMAF_03}
 * - @llrid{LLRQ_LIBM_FMAF_FMAF_08}: If @p x, @p y and @p z are finite and not
 *   zero and @p spread, @p{ex + ey - ez} (the exponents of the fractions of
 *   @p frexpf()), is less than @p{-FLT_MANT_DIG - 1} and @p oround is
 *   @p{FE_TONEAREST}, @p fmaf() shall return @p z.
 *   @traced_from{HLRQ_LIBM_FMAF_FMAF_01}
 * - @llrid{LLRQ_LIBM_FMAF_FMAF_09}: If @p x, @p y and @p z are finite and not
 *   zero and @p spread, @p{ex + ey - ez} (the exponents of the fractions of
 *   @p frexpf()), is less than @p{-FLT_MANT_DIG - 1}, @p oround is
 *   @p{FE_TOWARDZERO} and @p{(x > 0) ^ (y < 0) ^ (z < 0)} is 1, @p fmaf() shall
 *   return @p z.
 *   @traced_from{HLRQ_LIBM_FMAF_FMAF_01}
 * - @llrid{LLRQ_LIBM_FMAF_FMAF_10}: If @p x, @p y and @p z are finite and not
 *   zero and @p spread, @p{ex + ey - ez} (the exponents of the fractions of
 *   @p frexpf()), is less than @p{-FLT_MANT_DIG - 1}, @p oround is
 *   @p{FE_TOWARDZERO} and @p{(x > 0) ^ (y < 0) ^ (z < 0)} is 0, @p fmaf() shall
 *   return the result of @p nextafterf() called once with @p z and 0.
 *   @traced_from{HLRQ_LIBM_FMAF_FMAF_01}
 * - @llrid{LLRQ_LIBM_FMAF_FMAF_11}: If @p x, @p y and @p z are finite and not
 *   zero and @p spread, @p{ex + ey - ez} (the exponents of the fractions of
 *   @p frexpf()), is less than @p{-FLT_MANT_DIG - 1}, @p oround is
 *   @p{FE_DOWNWARD} and @p{(x > 0) ^ (y < 0)} is 1, @p fmaf() shall return
 *   @p z.
 *   @traced_from{HLRQ_LIBM_FMAF_FMAF_01}
 * - @llrid{LLRQ_LIBM_FMAF_FMAF_12}: If @p x, @p y and @p z are finite and not
 *   zero and @p spread, @p{ex + ey - ez} (the exponents of the fractions of
 *   @p frexpf()), is less than @p{-FLT_MANT_DIG - 1}, @p oround is
 *   @p{FE_DOWNWARD} and @p{(x > 0) ^ (y < 0)} is 0, @p fmaf() shall return the
 *   result of @p nextafterf() called once with @p z and @p{-INFINITY}.
 *   @traced_from{HLRQ_LIBM_FMAF_FMAF_01}
 * - @llrid{LLRQ_LIBM_FMAF_FMAF_13}: If @p x, @p y and @p z are finite and not
 *   zero and @p spread, @p{ex + ey - ez} (the exponents of the fractions of
 *   @p frexpf()), is less than @p{-FLT_MANT_DIG - 1}, @p oround is neither
 *   @p{FE_TONEAREST} nor @p{FE_TOWARDZERO} nor @p{FE_DOWNWARD} and @p{(x > 0) ^
 *   (y < 0)} is 1, @p fmaf() shall return the result of @p nextafterf() called
 *   once with @p z and @p{INFINITY}.
 *   @traced_from{HLRQ_LIBM_FMAF_FMAF_01}
 * - @llrid{LLRQ_LIBM_FMAF_FMAF_14}: If @p x, @p y and @p z are finite and not
 *   zero and @p spread, @p{ex + ey - ez} (the exponents of the fractions of
 *   @p frexpf()), is less than @p{-FLT_MANT_DIG - 1}, @p oround is neither
 *   @p{FE_TONEAREST} nor @p{FE_TOWARDZERO} nor @p{FE_DOWNWARD} and @p{(x > 0) ^
 *   (y < 0)} is 0, @p fmaf() shall return @p z.
 *   @traced_from{HLRQ_LIBM_FMAF_FMAF_01}
 * - @llrid{LLRQ_LIBM_FMAF_FMAF_15}: If @p x, @p y and @p z are finite and not
 *   zero and @p{ex + ey - ez} is at least @p{-FLT_MANT_DIG - 1} and @p spread
 *   is not greater than @p{FLT_MANT_DIG * 2}, @p fmaf() shall set @p zs to the
 *   result of @p ldexpf() called once with @p zs and @p{-spread}.
 *   @traced_from{HLRQ_LIBM_FMAF_FMAF_01}
 * - @llrid{LLRQ_LIBM_FMAF_FMAF_16}: If @p x, @p y and @p z are finite and not
 *   zero and @p{ex + ey - ez} is at least @p{-FLT_MANT_DIG - 1} and @p spread
 *   is greater than @p{FLT_MANT_DIG * 2}, @p fmaf() shall set @p zs to the
 *   result of @p copysignf() called once with @p{FLT_MIN} and @p zs.
 *   @traced_from{HLRQ_LIBM_FMAF_FMAF_01}
 * - @llrid{LLRQ_LIBM_FMAF_FMAF_17}: If @p x, @p y and @p z are finite and not
 *   zero and @p{ex + ey - ez} is at least @p{-FLT_MANT_DIG - 1}, @p fmaf()
 *   shall set @p inexact to the result of @p fetestexcept() called once with
 *   @p{FE_INEXACT}, call @p fesetround() once with @p{FE_TONEAREST}, set @p vxs
 *   to @p xs, @p xy to the result of @p dd_mul() called once with @p vxs and
 *   @p ys, @p r to the result of @p dd_add() called once with @p{xy.hi} and
 *   @p zs, and @p spread to @p{ex + ey}.
 *   @traced_from{HLRQ_LIBM_FMAF_FMAF_01, HLRQ_LIBM_FMAF_FMAF_02}
 * - @llrid{LLRQ_LIBM_FMAF_FMAF_18}: If and only if @p x, @p y and @p z are
 *   finite and not zero and @p{ex + ey - ez} is at least @p{-FLT_MANT_DIG - 1}
 *   and @p inexact is 0, @p fmaf() shall call @p feclearexcept() once with
 *   @p{FE_INEXACT}.
 *   @traced_from{HLRQ_LIBM_FMAF_FMAF_02}
 * - @llrid{LLRQ_LIBM_FMAF_FMAF_19}: If @p x, @p y and @p z are finite and not
 *   zero and @p{ex + ey - ez} is at least @p{-FLT_MANT_DIG - 1}, @p{r.hi} is
 *   equal to 0 and @p{xy.lo} is 0, @p fmaf() shall call @p fesetround() once
 *   with @p oround, set @p vzs to @p zs and return @p{xy.hi + vzs}.
 *   @traced_from{HLRQ_LIBM_FMAF_FMAF_05}
 * - @llrid{LLRQ_LIBM_FMAF_FMAF_20}: If @p x, @p y and @p z are finite and not
 *   zero and @p{ex + ey - ez} is at least @p{-FLT_MANT_DIG - 1}, @p{r.hi} or
 *   @p{xy.lo} is not 0 and @p oround is not @p{FE_TONEAREST}, @p fmaf() shall
 *   set @p sum to the result of @p dd_add() called once with @p{r.hi} and the
 *   result of @p add_adjusted() called once with @p{r.lo} and @p{xy.lo}, call
 *   @p fesetround() once with @p oround, set @p vlo to @p{sum.lo} and @p ret to
 *   the result of @p ldexpf() called once with @p{sum.hi + vlo} and @p spread,
 *   and return @p ret.
 *   @traced_from{HLRQ_LIBM_FMAF_FMAF_01, HLRQ_LIBM_FMAF_FMAF_02,
 *     HLRQ_LIBM_FMAF_FMAF_03, HLRQ_LIBM_FMAF_FMAF_04}
 * - @llrid{LLRQ_LIBM_FMAF_FMAF_21}: If and only if @p x, @p y and @p z are
 *   finite and not zero and @p{ex + ey - ez} is at least @p{-FLT_MANT_DIG - 1},
 *   @p{r.hi} or @p{xy.lo} is not 0, @p oround is not @p{FE_TONEAREST},
 *   @p{sum.lo} is not 0 and the magnitude of @p ret is less than @p{FLT_MIN},
 *   @p fmaf() shall call @p feraiseexcept() once with @p{FE_UNDERFLOW}.
 *   @traced_from{HLRQ_LIBM_FMAF_FMAF_03}
 * - @llrid{LLRQ_LIBM_FMAF_FMAF_22}: If @p x, @p y and @p z are finite and not
 *   zero and @p{ex + ey - ez} is at least @p{-FLT_MANT_DIG - 1}, @p{r.hi} or
 *   @p{xy.lo} is not 0 and @p oround is @p{FE_TONEAREST}, @p fmaf() shall set
 *   @p adj to the result of @p add_adjusted() called once with @p{r.lo} and
 *   @p{xy.lo}.
 *   @traced_from{HLRQ_LIBM_FMAF_FMAF_01, HLRQ_LIBM_FMAF_FMAF_02}
 * - @llrid{LLRQ_LIBM_FMAF_FMAF_23}: If @p x, @p y and @p z are finite and not
 *   zero and @p{ex + ey - ez} is at least @p{-FLT_MANT_DIG - 1}, @p{r.hi} or
 *   @p{xy.lo} is not 0, @p oround is @p{FE_TONEAREST} and @p spread plus the
 *   result of @p ilogbf() called once with @p{r.hi + adj} is greater than -127,
 *   @p fmaf() shall return the result of @p ldexpf() called once with @p{r.hi +
 *   adj} and @p spread.
 *   @traced_from{HLRQ_LIBM_FMAF_FMAF_01, HLRQ_LIBM_FMAF_FMAF_02,
 *     HLRQ_LIBM_FMAF_FMAF_03, HLRQ_LIBM_FMAF_FMAF_04}
 * - @llrid{LLRQ_LIBM_FMAF_FMAF_24}: If @p x, @p y and @p z are finite and not
 *   zero and @p{ex + ey - ez} is at least @p{-FLT_MANT_DIG - 1}, @p{r.hi} or
 *   @p{xy.lo} is not 0, @p oround is @p{FE_TONEAREST} and @p spread plus the
 *   result of @p ilogbf() called once with @p{r.hi + adj} is not greater than
 *   -127, @p fmaf() shall return the result of @p add_and_denormalize() called
 *   once with @p{r.hi}, @p adj and @p spread.
 *   @traced_from{HLRQ_LIBM_FMAF_FMAF_01, HLRQ_LIBM_FMAF_FMAF_02,
 *     HLRQ_LIBM_FMAF_FMAF_03}
 *
 * @design
 * 1. If @p x is equal to @p{0} or @p y is equal to @p{0}:
 *    @llrref{LLRQ_LIBM_FMAF_FMAF_01}
 *    1. Return @p{(x * y + z)}.
 * 2. If @p z is equal to @p{0}: @llrref{LLRQ_LIBM_FMAF_FMAF_02}
 *    1. Return @p{(x * y)}.
 * 3. If not (@p{isfinite(x)} holds) or not (@p{isfinite(y)} holds):
 *    @llrref{LLRQ_LIBM_FMAF_FMAF_03}
 *    1. Return @p{(x * y + z)}.
 * 4. If not (@p{isfinite(z)} holds): @llrref{LLRQ_LIBM_FMAF_FMAF_04}
 *    1. Return @p{(z)}.
 * 5. Call @p frexpf() with the arguments @p x and @p{&ex}, and store the result
 *    in @p xs. @llrref{LLRQ_LIBM_FMAF_FMAF_05}
 * 6. Call @p frexpf() with the arguments @p y and @p{&ey}, and store the result
 *    in @p ys. @llrref{LLRQ_LIBM_FMAF_FMAF_05}
 * 7. Call @p frexpf() with the arguments @p z and @p{&ez}, and store the result
 *    in @p zs. @llrref{LLRQ_LIBM_FMAF_FMAF_05}
 * 8. Call @p fegetround(), and store the result in @p oround.
 *    @llrref{LLRQ_LIBM_FMAF_FMAF_05}
 * 9. Set @p spread to @p{ex + ey - ez}. @llrref{LLRQ_LIBM_FMAF_FMAF_05}
 * 10. If @p spread is less than @p{-FLT_MANT_DIG - 1}:
 *     @llrref{LLRQ_LIBM_FMAF_FMAF_06}, @llrref{LLRQ_LIBM_FMAF_FMAF_07},
 *     @llrref{LLRQ_LIBM_FMAF_FMAF_08}, @llrref{LLRQ_LIBM_FMAF_FMAF_09},
 *     @llrref{LLRQ_LIBM_FMAF_FMAF_10}, @llrref{LLRQ_LIBM_FMAF_FMAF_11},
 *     @llrref{LLRQ_LIBM_FMAF_FMAF_12}, @llrref{LLRQ_LIBM_FMAF_FMAF_13},
 *     @llrref{LLRQ_LIBM_FMAF_FMAF_14}
 *     1. Call @p feraiseexcept() with the argument @p{FE_INEXACT}.
 *        @llrref{LLRQ_LIBM_FMAF_FMAF_06}
 *     2. If not (@p{isnormal(z)} holds): @llrref{LLRQ_LIBM_FMAF_FMAF_07}
 *        1. Call @p feraiseexcept() with the argument @p{FE_UNDERFLOW}.
 *     3. Depending on @p oround: @llrref{LLRQ_LIBM_FMAF_FMAF_08},
 *        @llrref{LLRQ_LIBM_FMAF_FMAF_09}, @llrref{LLRQ_LIBM_FMAF_FMAF_10},
 *        @llrref{LLRQ_LIBM_FMAF_FMAF_11}, @llrref{LLRQ_LIBM_FMAF_FMAF_12},
 *        @llrref{LLRQ_LIBM_FMAF_FMAF_13}, @llrref{LLRQ_LIBM_FMAF_FMAF_14}
 *        1. Case @p{FE_TONEAREST}: @llrref{LLRQ_LIBM_FMAF_FMAF_08}
 *           1. Return @p{(z)}.
 *        2. Case @p{FE_TOWARDZERO}: @llrref{LLRQ_LIBM_FMAF_FMAF_09},
 *           @llrref{LLRQ_LIBM_FMAF_FMAF_10}
 *           1. If @p{(x > 0) ^ (y < 0) ^ (z < 0)} is true:
 *              @llrref{LLRQ_LIBM_FMAF_FMAF_09}
 *              1. Return @p{(z)}.
 *           2. Otherwise: @llrref{LLRQ_LIBM_FMAF_FMAF_10}
 *              1. Call @p nextafterf() with the arguments @p z and @p 0, and
 *                 return its result.
 *        3. Case @p{FE_DOWNWARD}: @llrref{LLRQ_LIBM_FMAF_FMAF_11},
 *           @llrref{LLRQ_LIBM_FMAF_FMAF_12}
 *           1. If @p{(x > 0) ^ (y < 0)} is true:
 *              @llrref{LLRQ_LIBM_FMAF_FMAF_11}
 *              1. Return @p{(z)}.
 *           2. Otherwise: @llrref{LLRQ_LIBM_FMAF_FMAF_12}
 *              1. Call @p nextafterf() with the arguments @p z and
 *                 @p{-INFINITY}, and return its result.
 *        4. Otherwise (default): @llrref{LLRQ_LIBM_FMAF_FMAF_13},
 *           @llrref{LLRQ_LIBM_FMAF_FMAF_14}
 *           1. If @p{(x > 0) ^ (y < 0)} is true:
 *              @llrref{LLRQ_LIBM_FMAF_FMAF_13}
 *              1. Call @p nextafterf() with the arguments @p z and
 *                 @p{INFINITY}, and return its result.
 *           2. Otherwise: @llrref{LLRQ_LIBM_FMAF_FMAF_14}
 *              1. Return @p{(z)}.
 * 11. If @p spread is less than or equal to @p{FLT_MANT_DIG * 2}:
 *     @llrref{LLRQ_LIBM_FMAF_FMAF_15}
 *     1. Call @p ldexpf() with the arguments @p zs and @p{-spread}, and store
 *        the result in @p zs.
 * 12. Otherwise: @llrref{LLRQ_LIBM_FMAF_FMAF_16}
 *     1. Call @p copysignf() with the arguments @p{FLT_MIN} and @p zs, and
 *        store the result in @p zs.
 * 13. Call @p fetestexcept() with the argument @p{FE_INEXACT}, and store the
 *     result in @p inexact. @llrref{LLRQ_LIBM_FMAF_FMAF_17}
 * 14. Call @p fesetround() with the argument @p{FE_TONEAREST}.
 *     @llrref{LLRQ_LIBM_FMAF_FMAF_17}
 * 15. Set @p vxs to @p xs. @llrref{LLRQ_LIBM_FMAF_FMAF_17}
 * 16. Call @p dd_mul() with the arguments @p vxs and @p ys, and store the
 *     result in @p xy. @llrref{LLRQ_LIBM_FMAF_FMAF_17}
 * 17. Call @p dd_add() with the arguments @p{xy.hi} and @p zs, and store the
 *     result in @p r. @llrref{LLRQ_LIBM_FMAF_FMAF_17}
 * 18. If @p inexact is equal to @p 0: @llrref{LLRQ_LIBM_FMAF_FMAF_18}
 *     1. Call @p feclearexcept() with the argument @p{FE_INEXACT}.
 * 19. Set @p spread to @p{ex + ey}. @llrref{LLRQ_LIBM_FMAF_FMAF_17}
 * 20. If @p{r.hi} is equal to @p{0} and @p{xy.lo} is equal to @p 0:
 *     @llrref{LLRQ_LIBM_FMAF_FMAF_19}
 *     1. Call @p fesetround() with the argument @p oround.
 *     2. Set @p vzs to @p zs.
 *     3. Return @p{(xy.hi + vzs)}.
 * 21. If @p oround is not equal to @p{FE_TONEAREST}:
 *     @llrref{LLRQ_LIBM_FMAF_FMAF_20}, @llrref{LLRQ_LIBM_FMAF_FMAF_21}
 *     1. Call @p add_adjusted() with the arguments @p{r.lo} and @p{xy.lo}, call
 *        @p dd_add() with the arguments @p{r.hi} and its result, and store the
 *        result in @p sum. @llrref{LLRQ_LIBM_FMAF_FMAF_20}
 *     2. Call @p fesetround() with the argument @p oround.
 *        @llrref{LLRQ_LIBM_FMAF_FMAF_20}
 *     3. Set @p vlo to @p{sum.lo}. @llrref{LLRQ_LIBM_FMAF_FMAF_20}
 *     4. Call @p ldexpf() with the arguments @p{sum.hi + vlo} and @p spread,
 *        and store the result in @p ret. @llrref{LLRQ_LIBM_FMAF_FMAF_20}
 *     5. If @p{sum.lo} is not equal to @p 0 and @p{fabsf(ret)} is less than
 *        @p{FLT_MIN}: @llrref{LLRQ_LIBM_FMAF_FMAF_21}
 *        1. Call @p feraiseexcept() with the argument @p{FE_UNDERFLOW}.
 *     6. Return @p{(ret)}. @llrref{LLRQ_LIBM_FMAF_FMAF_20}
 * 22. Call @p add_adjusted() with the arguments @p{r.lo} and @p{xy.lo}, and
 *     store the result in @p adj. @llrref{LLRQ_LIBM_FMAF_FMAF_22}
 * 23. If @p{spread + ilogbf(r.hi + adj)} is greater than @p{-127}:
 *     @llrref{LLRQ_LIBM_FMAF_FMAF_23}
 *     1. Call @p ldexpf() with the arguments @p{r.hi + adj} and @p spread, and
 *        return its result.
 * 24. Otherwise: @llrref{LLRQ_LIBM_FMAF_FMAF_24}
 *     1. Call @p add_and_denormalize() with the arguments @p{r.hi}, @p adj and
 *        @p spread, and return its result.
 *
 * @calls
 * - `__isfinitef()`
 * - frexpf()
 * - fegetround()
 * - feraiseexcept()
 * - `__isnormalf()`
 * - nextafterf()
 * - ldexpf()
 * - copysignf()
 * - fetestexcept()
 * - fesetround()
 * - dd_mul()
 * - dd_add()
 * - feclearexcept()
 * - add_adjusted()
 * - fabsf()
 * - ilogbf()
 * - add_and_denormalize()
 */
float
fmaf(float x, float y, float z)
{
	float xs, ys, zs, adj, ret;
	libm_ddf_t xy, r, sum;
	int inexact, oround;
	int ex, ey, ez;
	int spread;

	/*
	 * Handle special cases. The order of operations and the particular
	 * return values here are crucial in handling special cases involving
	 * infinities, NaNs, overflows, and signed zeroes correctly.
	 */
	if (x == 0 || y == 0) {
		return (x * y + z);
	}
	if (z == 0) {
		return (x * y);
	}
	if (!isfinite(x) || !isfinite(y)) {
		return (x * y + z);
	}
	if (!isfinite(z)) {
		return (z);
	}

	xs = frexpf(x, &ex);
	ys = frexpf(y, &ey);
	zs = frexpf(z, &ez);
	oround = fegetround();
	spread = ex + ey - ez;

	/*
	 * If x * y and z are many orders of magnitude apart, the scaling
	 * will overflow, so we handle these cases specially.  Rounding
	 * modes other than FE_TONEAREST are painful.  Here |x * y| is
	 * below ulp(z) / 4, which is half of the spacing below |z| when
	 * |z| is a power of two.
	 */
	if (spread < -FLT_MANT_DIG - 1) {
		feraiseexcept(FE_INEXACT);
		if (!isnormal(z)) {
			feraiseexcept(FE_UNDERFLOW);
		}
		switch (oround) {
		case FE_TONEAREST:
			return (z);
		case FE_TOWARDZERO:
			if ((x > 0) ^ (y < 0) ^ (z < 0)) {
				return (z);
			} else {
				return (nextafterf(z, 0));
			}
		case FE_DOWNWARD:
			if ((x > 0) ^ (y < 0)) {
				return (z);
			} else {
				return (nextafterf(z, -INFINITY));
			}
		default:	/* FE_UPWARD */
			if ((x > 0) ^ (y < 0)) {
				return (nextafterf(z, INFINITY));
			} else {
				return (z);
			}
		}
	}
	if (spread <= FLT_MANT_DIG * 2) {
		zs = ldexpf(zs, -spread);
	} else {
		zs = copysignf(FLT_MIN, zs);
	}

	inexact = fetestexcept(FE_INEXACT);
	fesetround(FE_TONEAREST);
	/* work around clang issue #8472 */
	volatile float vxs = xs;

	/*
	 * Basic approach for round-to-nearest:
	 *
	 *     (xy.hi, xy.lo) = x * y		(exact)
	 *     (r.hi, r.lo)   = xy.hi + z	(exact)
	 *     adj = xy.lo + r.lo		(inexact; low bit is sticky)
	 *     result = r.hi + adj		(correctly rounded)
	 */
	xy = dd_mul(vxs, ys);
	r = dd_add(xy.hi, zs);

	/*
	 * dd_mul() and dd_add() are exact, but raise FE_INEXACT when x*y
	 * or xy.hi + zs does not fit in a float.  The operations
	 * below raise it when x*y + z is inexact.
	 */
	if (inexact == 0) {
		feclearexcept(FE_INEXACT);
	}

	spread = ex + ey;

	if (r.hi == 0 && xy.lo == 0) {
		/*
		 * When the addends cancel to 0, ensure that the result has
		 * the correct sign.
		 */
		fesetround(oround);
		volatile float vzs = zs; /* XXX gcc CSE bug workaround */
		return (xy.hi + vzs);
	}

	if (oround != FE_TONEAREST) {
		/*
		 * There is no need to worry about double rounding in directed
		 * rounding modes.  But if the sum is inexact and lands on a
		 * subnormal, ldexpf() is exact and does not raise FE_UNDERFLOW.
		 */
		sum = dd_add(r.hi, add_adjusted(r.lo, xy.lo));
		fesetround(oround);
		/* work around clang issue #8472 */
		volatile float vlo = sum.lo;
		ret = ldexpf(sum.hi + vlo, spread);
		if (sum.lo != 0 && fabsf(ret) < FLT_MIN) {
			feraiseexcept(FE_UNDERFLOW);
		}
		return (ret);
	}

	adj = add_adjusted(r.lo, xy.lo);

	/* After cancellation, r.hi can be normal while the sum is not. */
	if (spread + ilogbf(r.hi + adj) > -127) {
		return (ldexpf(r.hi + adj, spread));
	} else {
		return (add_and_denormalize(r.hi, adj, spread));
	}
}
