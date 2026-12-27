/*-
 * SPDX-License-Identifier: BSD-2-Clause
 *
 * Copyright (c) 2005 David Schultz <das@FreeBSD.ORG>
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
 * lib/msun/src/s_exp2f.c (main, 2813ca7d2514): TBLBITS and TBLSIZE are
 * EXP2F_TBLBITS and EXP2F_TBLSIZE of math_private.h; STRICT_ASSIGN(), a plain
 * assignment when FLT_EVAL_METHOD is 0, is written as one; the comment that
 * described the function is in its Doxygen header; the file and the function
 * have Doxygen headers, with their requirements.
 *
 * Modified by Kirill Brazhnikov, 2026-12-24: one space on each side of the
 * binary operators; the bodies of if, else and loops are in braces.
 *
 * Modified by Kirill Brazhnikov, 2026-12-27: the comments use the present names
 * of the libraries.
 */

/**
 * @file
 * exp2f() of libm (FreeBSD msun): 2 raised to the power x.
 */

#include <float.h>

#include <math.h>
#include "math_private.h"


static const float
    redux = 0x1.8p23f / EXP2F_TBLSIZE,
    P1 = 0x1.62e430p-1f,
    P2 = 0x1.ebfbe0p-3f,
    P3 = 0x1.c6b348p-5f,
    P4 = 0x1.3b2c9cp-7f;

static volatile float
    huge = 0x1p100f,
    twom100 = 0x1p-100f;

static const double exp2ft[EXP2F_TBLSIZE] = {
	0x1.6a09e667f3bcdp-1,
	0x1.7a11473eb0187p-1,
	0x1.8ace5422aa0dbp-1,
	0x1.9c49182a3f090p-1,
	0x1.ae89f995ad3adp-1,
	0x1.c199bdd85529cp-1,
	0x1.d5818dcfba487p-1,
	0x1.ea4afa2a490dap-1,
	0x1.0000000000000p+0,
	0x1.0b5586cf9890fp+0,
	0x1.172b83c7d517bp+0,
	0x1.2387a6e756238p+0,
	0x1.306fe0a31b715p+0,
	0x1.3dea64c123422p+0,
	0x1.4bfdad5362a27p+0,
	0x1.5ab07dd485429p+0,
};
	
/**
 * @funcname exp2f
 *
 * @description
 * Computes 2 raised to the power x in float (C standard), by Tang's method of
 * tables (P. Tang, Table-driven Implementation of the Exponential Function in
 * IEEE Floating-Point Arithmetic, TOMS 15(2), 144-157, 1989): x is reduced to
 * k + i/16 + z, with |z| at most 1/32; 2 raised to the power i/16 comes from a
 * table and 2 raised to the power z from a polynomial of degree 4, in double,
 * and the product is scaled by 2 raised to the power k. FreeBSD gives an error
 * below 0.501 ulp.
 *
 * @params
 * @table
 * @row{x, float, [in] The power.}
 * @endtable
 *
 * @return 2 raised to the power x.
 *
 * @globals
 * @table
 * @row{redux, const float, 1.5 times 2 raised to the power 23, divided by the
 *   size of the table: x plus it rounds x to a multiple of 1/16}
 * @row{P1, const float, A coefficient of the polynomial of 2 raised to the
 *   power z}
 * @row{P2, const float, A coefficient of the polynomial}
 * @row{P3, const float, A coefficient of the polynomial}
 * @row{P4, const float, A coefficient of the polynomial}
 * @row{huge, volatile float, 2 raised to the power 100: its square overflows}
 * @row{twom100, volatile float, 2 raised to the power -100: its square
 *   underflows to 0}
 * @row{exp2ft, const double[], 2 raised to the power i/16 for i from -8 to 7}
 * @endtable
 *
 * @locals
 * @table
 * @row{tv, double, The entry of the table, then the result before the scaling}
 * @row{twopk, double, 2 raised to the power k >> 20}
 * @row{u, double, The entry of the table times z}
 * @row{z, double, The reduced argument}
 * @row{t, float, x rounded to a multiple of 1/16}
 * @row{hx, uint32_t, The bits of x}
 * @row{ix, uint32_t, The bits of x without its sign bit}
 * @row{i0, uint32_t, The index in the table}
 * @row{k, int32_t, The power of 2 of the scaling, times 2 raised to the power
 *   20}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBM_EXP2F_EXP2F_01}: If @p x is finite and 2 raised to the
 *   power @p x is not greater than the largest finite float, @p exp2f() shall
 *   return 2 raised to the power @p x within 2 ulp of the exact value when the
 *   rounding direction is to nearest.
 *   @traced_from{SRQ_LIBM_EXP_002, SRQ_LIBM_GEN_007}
 *   @traces_to{LLRQ_LIBM_EXP2F_EXP2F_04, LLRQ_LIBM_EXP2F_EXP2F_05,
 *     LLRQ_LIBM_EXP2F_EXP2F_06}
 * - @hlrid{HLRQ_LIBM_EXP2F_EXP2F_02}: If @p x is +0 or -0, @p exp2f() shall
 *   return 1.
 *   @traced_from{SRQ_LIBM_EXP_002}
 *   @traces_to{LLRQ_LIBM_EXP2F_EXP2F_05}
 * - @hlrid{HLRQ_LIBM_EXP2F_EXP2F_03}: If @p x is +infinity, @p exp2f() shall
 *   return +infinity.
 *   @traced_from{SRQ_LIBM_EXP_002}
 *   @traces_to{LLRQ_LIBM_EXP2F_EXP2F_01}
 * - @hlrid{HLRQ_LIBM_EXP2F_EXP2F_04}: If @p x is -infinity, @p exp2f() shall
 *   return +0.
 *   @traced_from{SRQ_LIBM_EXP_002}
 *   @traces_to{LLRQ_LIBM_EXP2F_EXP2F_02}
 * - @hlrid{HLRQ_LIBM_EXP2F_EXP2F_05}: If @p x is a NaN, @p exp2f() shall return
 *   a NaN.
 *   @traced_from{SRQ_LIBM_EXP_002}
 *   @traces_to{LLRQ_LIBM_EXP2F_EXP2F_01}
 * - @hlrid{HLRQ_LIBM_EXP2F_EXP2F_06}: If @p x is finite and 2 raised to the
 *   power @p x is greater than the largest finite float, @p exp2f() shall
 *   return @p{HUGE_VALF} and raise @p{FE_OVERFLOW}, when the rounding direction
 *   is to nearest.
 *   @traced_from{SRQ_LIBM_EXP_002}
 *   @traces_to{LLRQ_LIBM_EXP2F_EXP2F_03, LLRQ_LIBM_EXP2F_EXP2F_06}
 *
 * @llr
 * - @llrid{LLRQ_LIBM_EXP2F_EXP2F_01}: If @p ix is at least @p{0x7f800000} and
 *   the fraction bits of @p x are not 0 or its sign bit is clear (@p x is a NaN
 *   or +infinity), @p exp2f() shall return @p{x + x}.
 *   @traced_from{HLRQ_LIBM_EXP2F_EXP2F_03, HLRQ_LIBM_EXP2F_EXP2F_05}
 * - @llrid{LLRQ_LIBM_EXP2F_EXP2F_02}: If @p ix is at least @p{0x7f800000}, the
 *   fraction bits of @p x are 0 and its sign bit is set (@p x is -infinity),
 *   @p exp2f() shall return @p{0.0}.
 *   @traced_from{HLRQ_LIBM_EXP2F_EXP2F_04}
 * - @llrid{LLRQ_LIBM_EXP2F_EXP2F_03}: If @p ix is at least @p{0x43000000} and
 *   less than @p{0x7f800000} and @p x is at least @p{0x1.0p7f}, @p exp2f()
 *   shall return @p{huge * huge}.
 *   @traced_from{HLRQ_LIBM_EXP2F_EXP2F_06}
 * - @llrid{LLRQ_LIBM_EXP2F_EXP2F_04}: If @p ix is at least @p{0x43000000} and
 *   less than @p{0x7f800000} and @p x is not greater than @p{-0x1.2cp7f},
 *   @p exp2f() shall return @p{twom100 * twom100}.
 *   @traced_from{HLRQ_LIBM_EXP2F_EXP2F_01}
 * - @llrid{LLRQ_LIBM_EXP2F_EXP2F_05}: If @p ix, the bits of @p x without its
 *   sign bit, is not greater than @p{0x33000000}, @p exp2f() shall return
 *   @p{1.0f + x}.
 *   @traced_from{HLRQ_LIBM_EXP2F_EXP2F_01, HLRQ_LIBM_EXP2F_EXP2F_02}
 * - @llrid{LLRQ_LIBM_EXP2F_EXP2F_06}: If @p ix is greater than @p{0x33000000}
 *   and @p x is greater than @p{-0x1.2cp7f} and less than @p{0x1.0p7f},
 *   @p exp2f() shall set @p t to @p{x + redux}, @p i0 to the bits of @p t plus
 *   @p{EXP2F_TBLSIZE / 2}, @p k to @p{(i0 >> EXP2F_TBLBITS) << 20}, @p i0 to
 *   @p{i0 & (EXP2F_TBLSIZE - 1)}, @p t to @p{t - redux}, @p z to @p{x - t},
 *   @p twopk to the double whose high word is @p{0x3ff00000 + k} and whose low
 *   word is 0, @p tv to @p{exp2ft[i0]}, @p u to @p{tv * z} and @p tv to @p{tv +
 *   u * (P1 + z * P2) + u * (z * z) * (P3 + z * P4)}, and return @p{tv * twopk}
 *   converted to a float.
 *   @traced_from{HLRQ_LIBM_EXP2F_EXP2F_01, HLRQ_LIBM_EXP2F_EXP2F_06}
 *
 * @design
 * 1. Use the macro @p GET_FLOAT_WORD() with the arguments @p hx and @p x.
 *    @llrref{LLRQ_LIBM_EXP2F_EXP2F_01}, @llrref{LLRQ_LIBM_EXP2F_EXP2F_02},
 *    @llrref{LLRQ_LIBM_EXP2F_EXP2F_03}, @llrref{LLRQ_LIBM_EXP2F_EXP2F_04},
 *    @llrref{LLRQ_LIBM_EXP2F_EXP2F_05}, @llrref{LLRQ_LIBM_EXP2F_EXP2F_06}
 * 2. Set @p ix to @p{hx & 0x7fffffff}. @llrref{LLRQ_LIBM_EXP2F_EXP2F_01},
 *    @llrref{LLRQ_LIBM_EXP2F_EXP2F_02}, @llrref{LLRQ_LIBM_EXP2F_EXP2F_03},
 *    @llrref{LLRQ_LIBM_EXP2F_EXP2F_04}, @llrref{LLRQ_LIBM_EXP2F_EXP2F_05},
 *    @llrref{LLRQ_LIBM_EXP2F_EXP2F_06}
 * 3. If @p ix is greater than or equal to @p{0x43000000}:
 *    @llrref{LLRQ_LIBM_EXP2F_EXP2F_01}, @llrref{LLRQ_LIBM_EXP2F_EXP2F_02},
 *    @llrref{LLRQ_LIBM_EXP2F_EXP2F_03}, @llrref{LLRQ_LIBM_EXP2F_EXP2F_04}
 *    1. If @p ix is greater than or equal to @p{0x7f800000}:
 *       @llrref{LLRQ_LIBM_EXP2F_EXP2F_01}, @llrref{LLRQ_LIBM_EXP2F_EXP2F_02}
 *       1. If @p{(ix & 0x7fffff)} is not equal to @p 0 or @p{(hx & 0x80000000)}
 *          is equal to @p 0: @llrref{LLRQ_LIBM_EXP2F_EXP2F_01}
 *          1. Return @p{(x + x)}.
 *       2. Otherwise: @llrref{LLRQ_LIBM_EXP2F_EXP2F_02}
 *          1. Return @p{(0.0)}.
 *    2. If @p x is greater than or equal to @p{0x1.0p7f}:
 *       @llrref{LLRQ_LIBM_EXP2F_EXP2F_03}
 *       1. Return @p{(huge * huge)}.
 *    3. If @p x is less than or equal to @p{-0x1.2cp7f}:
 *       @llrref{LLRQ_LIBM_EXP2F_EXP2F_04}
 *       1. Return @p{(twom100 * twom100)}.
 * 4. Otherwise, if @p ix is less than or equal to @p{0x33000000}:
 *    @llrref{LLRQ_LIBM_EXP2F_EXP2F_05}
 *    1. Return @p{(1.0f + x)}.
 * 5. Set @p t to @p{x + redux}. @llrref{LLRQ_LIBM_EXP2F_EXP2F_06}
 * 6. Use the macro @p GET_FLOAT_WORD() with the arguments @p i0 and @p t.
 *    @llrref{LLRQ_LIBM_EXP2F_EXP2F_06}
 * 7. Add @p{EXP2F_TBLSIZE / 2} to @p i0. @llrref{LLRQ_LIBM_EXP2F_EXP2F_06}
 * 8. Set @p k to @p{(i0 >> EXP2F_TBLBITS) << 20}.
 *    @llrref{LLRQ_LIBM_EXP2F_EXP2F_06}
 * 9. Keep only the bits @p{EXP2F_TBLSIZE - 1} of @p i0.
 *    @llrref{LLRQ_LIBM_EXP2F_EXP2F_06}
 * 10. Subtract @p redux from @p t. @llrref{LLRQ_LIBM_EXP2F_EXP2F_06}
 * 11. Set @p z to @p{x - t}. @llrref{LLRQ_LIBM_EXP2F_EXP2F_06}
 * 12. Use the macro @p INSERT_WORDS() with the arguments @p twopk,
 *     @p{0x3ff00000 + k} and @p 0. @llrref{LLRQ_LIBM_EXP2F_EXP2F_06}
 * 13. Set @p tv to @p{exp2ft[i0]}. @llrref{LLRQ_LIBM_EXP2F_EXP2F_06}
 * 14. Set @p u to @p{tv * z}. @llrref{LLRQ_LIBM_EXP2F_EXP2F_06}
 * 15. Set @p tv to @p{tv + u * (P1 + z * P2) + u * (z * z) * (P3 + z * P4)}.
 *     @llrref{LLRQ_LIBM_EXP2F_EXP2F_06}
 * 16. Return @p{(tv * twopk)}. @llrref{LLRQ_LIBM_EXP2F_EXP2F_06}
 *
 * @calls
 * None.
 */
float
exp2f(float x)
{
	double tv, twopk, u, z;
	float t;
	uint32_t hx, ix, i0;
	int32_t k;

	/* Filter out exceptional cases. */
	GET_FLOAT_WORD(hx, x);
	ix = hx & 0x7fffffff;		/* high word of |x| */
	if(ix >= 0x43000000) {			/* |x| >= 128 */
		if(ix >= 0x7f800000) {
			if ((ix & 0x7fffff) != 0 || (hx & 0x80000000) == 0) {
				return (x + x);	/* x is NaN or +Inf */
			} else { 
				return (0.0);	/* x is -Inf */
			}
		}
		if(x >= 0x1.0p7f) {
			return (huge * huge);	/* overflow */
		}
		if(x <= -0x1.2cp7f) {
			return (twom100 * twom100); /* underflow */
		}
	} else if (ix <= 0x33000000) {		/* |x| <= 0x1p-25 */
		return (1.0f + x);
	}

	/* Reduce x, computing z, i0, and k. */
	t = x + redux;
	GET_FLOAT_WORD(i0, t);
	i0 += EXP2F_TBLSIZE / 2;
	k = (i0 >> EXP2F_TBLBITS) << 20;
	i0 &= EXP2F_TBLSIZE - 1;
	t -= redux;
	z = x - t;
	INSERT_WORDS(twopk, 0x3ff00000 + k, 0);

	/* Compute r = exp2(y) = exp2ft[i0] * p(z). */
	tv = exp2ft[i0];
	u = tv * z;
	tv = tv + u * (P1 + z * P2) + u * (z * z) * (P3 + z * P4);

	/* Scale by 2**(k>>20). */
	return (tv * twopk);
}
