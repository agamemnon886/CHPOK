/*
 *                               POK header
 * 
 * The following file is a part of the POK project. Any modification should
 * made according to the POK licence. You CANNOT use this file or a part of
 * this file is this part of a file for your own project
 *
 * For more information on the POK licence, please see our LICENCE FILE
 *
 * Please follow the coding guidelines described in doc/CODING_GUIDELINES
 *
 *                                      Copyright (c) 2007-2009 POK team 
 *
 * Created by julien on Fri Jan 30 14:41:34 2009 
 *
 * Copyright (C) 2026 Kirill Brazhnikov <agamemnon886@gmail.com>
 * Modified by Kirill Brazhnikov, 2026-11-09: Doxygen headers for the file
 * and its functions.
 * Modified by Kirill Brazhnikov, 2026-11-14: The function headers no longer
 * have a step for the declaration of a local variable; the @locals table
 * describes it, and an initialized one is set in a step.
 * Modified by Kirill Brazhnikov, 2026-12-05: the Doxygen comments are written
 * with the commands of misc/docs/Doxyfile.common (README.md, "Commands"):
 * code as @p, the tables as @table and @row (@params_macro and @d for
 * macros), the trace lists as @traced_from and @traces_to, the names in
 * @funcname, @typename, @macroname and @calls without backticks.
 * Modified by Kirill Brazhnikov, 2026-12-06: <math.h> replaces <libm.h>; the
 * code is no longer under POK_NEEDS_LIBMATH, which is always defined (the
 * library is always built).
 * Modified by Kirill Brazhnikov, 2026-12-17: ported from FreeBSD's
 * lib/msun/src/e_log10f.c (main, 2813ca7d2514): __ieee754_log10f() calls
 * __kernel_log1pf() and adds its parts in extra precision, instead of
 * multiplying the natural logarithm by 1/ln(10) (the old code was up to 2.1 ulp
 * wrong); FreeBSD's branch for a float_t wider than float, which
 * FLT_EVAL_METHOD 0 never takes, is left out; its Doxygen header and its high
 * and low level requirements are written anew.
 * Modified by Kirill Brazhnikov, 2026-12-24: one space on each side of the
 * binary operators, also in the code that the comments quote; the bodies of if,
 * else and loops are in braces.
 * Modified by Kirill Brazhnikov, 2026-12-27: the comments use the present names
 * of the libraries.
 * The modifications are distributed under the POK licence
 * (BSD-2-Clause, see POK-LICENSE).
 */

/* e_log10f.c -- float version of e_log10.c.
 * Conversion to float by Ian Lance Taylor, Cygnus Support, ian@cygnus.com.
 */

/*
 * ====================================================
 * Copyright (C) 1993 by Sun Microsystems, Inc. All rights reserved.
 *
 * Developed at SunPro, a Sun Microsystems, Inc. business.
 * Permission to use, copy, modify, and distribute this
 * software is freely granted, provided that this notice
 * is preserved.
 * ====================================================
 */

/**
 * @file
 * @p{__ieee754_log10f()} of libm (FreeBSD msun, from fdlibm
 * of Sun Microsystems).
 */

#include "math_private.h"

static const float
two25 = 3.3554432000e+07, /* 0x4c000000 */
ivln10hi = 4.3432617188e-01, /* 0x3ede6000 */
ivln10lo = -3.1689971365e-05, /* 0xb804ead9 */
log10_2hi = 3.0102920532e-01, /* 0x3e9a2080 */
log10_2lo = 7.9034151668e-07; /* 0x355427db */

static const float zero = 0.0;
static volatile float vzero = 0.0;

/**
 * @funcname __ieee754_log10f
 *
 * @description
 * Computes the base 10 logarithm of x, in float: the IEEE 754 core of log10f().
 *
 * @params
 * @table
 * @row{x, float, [in] The argument.}
 * @endtable
 *
 * @return The result.
 *
 * @globals
 * @table
 * @row{two25, const float, 2 raised to the power 25, which makes a subnormal x
 *   normal}
 * @row{ivln10hi, const float, The high part of 1/ln(10)}
 * @row{ivln10lo, const float, The low part of 1/ln(10)}
 * @row{log10_2hi, const float, The high part of log10(2)}
 * @row{log10_2lo, const float, The low part of log10(2)}
 * @row{zero, const float, 0, for the NaN of a negative x}
 * @row{vzero, volatile float, 0, read at run time for the division by zero of
 *   log(0)}
 * @endtable
 *
 * @locals
 * @table
 * @row{f, float, x reduced to [sqrt(2)/2, sqrt(2)], minus 1}
 * @row{hfsq, float, Half the square of f}
 * @row{hi, float, The high part of f - hfsq}
 * @row{hx, int32_t, The bits of x, then of hi}
 * @row{i, int32_t, The bit that tells whether x is halved}
 * @row{k, int32_t, The power of 2 taken out of x}
 * @row{lo, float, The low part of the logarithm of 1 + f}
 * @row{r, float, The result of the kernel}
 * @row{y, float, k as a float}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBM_E_LOG10F___IEEE754_LOG10F_01}: If @p x is positive and
 *   finite, @p{__ieee754_log10f()} shall return the base-10 logarithm of @p x
 *   within 2 ulp of the exact value when the rounding direction is to nearest.
 *   @traced_from{SRQ_LIBM_EXP_008, SRQ_LIBM_GEN_007}
 *   @traces_to{LLRQ_LIBM_E_LOG10F___IEEE754_LOG10F_03,
 *     LLRQ_LIBM_E_LOG10F___IEEE754_LOG10F_06}
 * - @hlrid{HLRQ_LIBM_E_LOG10F___IEEE754_LOG10F_02}: If @p x is 1,
 *   @p{__ieee754_log10f()} shall return +0.
 *   @traced_from{SRQ_LIBM_EXP_008}
 *   @traces_to{LLRQ_LIBM_E_LOG10F___IEEE754_LOG10F_05}
 * - @hlrid{HLRQ_LIBM_E_LOG10F___IEEE754_LOG10F_03}: If @p x is +0 or -0,
 *   @p{__ieee754_log10f()} shall return @p{-HUGE_VALF} and raise
 *   @p{FE_DIVBYZERO}.
 *   @traced_from{SRQ_LIBM_EXP_008}
 *   @traces_to{LLRQ_LIBM_E_LOG10F___IEEE754_LOG10F_01}
 * - @hlrid{HLRQ_LIBM_E_LOG10F___IEEE754_LOG10F_04}: If @p x is negative,
 *   -infinity included, @p{__ieee754_log10f()} shall return a NaN and raise
 *   @p{FE_INVALID}.
 *   @traced_from{SRQ_LIBM_EXP_008}
 *   @traces_to{LLRQ_LIBM_E_LOG10F___IEEE754_LOG10F_02}
 * - @hlrid{HLRQ_LIBM_E_LOG10F___IEEE754_LOG10F_05}: If @p x is +infinity,
 *   @p{__ieee754_log10f()} shall return +infinity.
 *   @traced_from{SRQ_LIBM_EXP_008}
 *   @traces_to{LLRQ_LIBM_E_LOG10F___IEEE754_LOG10F_04}
 * - @hlrid{HLRQ_LIBM_E_LOG10F___IEEE754_LOG10F_06}: If @p x is a NaN,
 *   @p{__ieee754_log10f()} shall return a NaN.
 *   @traced_from{SRQ_LIBM_EXP_008}
 *   @traces_to{LLRQ_LIBM_E_LOG10F___IEEE754_LOG10F_02,
 *     LLRQ_LIBM_E_LOG10F___IEEE754_LOG10F_04}
 *
 * @llr
 * - @llrid{LLRQ_LIBM_E_LOG10F___IEEE754_LOG10F_01}: If @p hx, the bits of @p x,
 *   is less than @p{0x00800000} and @p{(hx & 0x7fffffff)} is 0 (@p x is +0 or
 *   -0), @p{__ieee754_log10f()} shall return @p{-two25 / vzero}.
 *   @traced_from{HLRQ_LIBM_E_LOG10F___IEEE754_LOG10F_03}
 * - @llrid{LLRQ_LIBM_E_LOG10F___IEEE754_LOG10F_02}: If @p hx, the bits of @p x,
 *   is less than 0 and @p{(hx & 0x7fffffff)} is not 0 (@p x is negative,
 *   -infinity or a NaN with its sign bit set), @p{__ieee754_log10f()} shall
 *   return @p{(x - x) / zero}.
 *   @traced_from{HLRQ_LIBM_E_LOG10F___IEEE754_LOG10F_04,
 *     HLRQ_LIBM_E_LOG10F___IEEE754_LOG10F_06}
 * - @llrid{LLRQ_LIBM_E_LOG10F___IEEE754_LOG10F_03}: If @p hx, the bits of @p x,
 *   is at least 0 and less than @p{0x00800000} and @p{(hx & 0x7fffffff)} is not
 *   0 (@p x is subnormal), @p{__ieee754_log10f()} shall subtract 25 from @p k,
 *   multiply @p x by @p{two25} and set @p hx to the bits of the product.
 *   @traced_from{HLRQ_LIBM_E_LOG10F___IEEE754_LOG10F_01}
 * - @llrid{LLRQ_LIBM_E_LOG10F___IEEE754_LOG10F_04}: If @p hx, the bits of
 *   @p x,, after the scaling of a subnormal @p x, is at least @p{0x7f800000}
 *   (@p x is +infinity or a NaN without its sign bit), @p{__ieee754_log10f()}
 *   shall return @p{x + x}.
 *   @traced_from{HLRQ_LIBM_E_LOG10F___IEEE754_LOG10F_05,
 *     HLRQ_LIBM_E_LOG10F___IEEE754_LOG10F_06}
 * - @llrid{LLRQ_LIBM_E_LOG10F___IEEE754_LOG10F_05}: If @p hx is @p{0x3f800000}
 *   (@p x is 1), @p{__ieee754_log10f()} shall return @p zero.
 *   @traced_from{HLRQ_LIBM_E_LOG10F___IEEE754_LOG10F_02}
 * - @llrid{LLRQ_LIBM_E_LOG10F___IEEE754_LOG10F_06}: If @p x is positive, finite
 *   and not 1, @p{__ieee754_log10f()} shall add @p{(hx >> 23) - 127} to @p k, 0
 *   before, keep only the bits @p{0x007fffff} of @p hx, set @p i to
 *   @p{(hx + (0x4afb0d)) & 0x800000}, set the bits of @p x to
 *   @p{hx | (i ^ 0x3f800000)}, add @p{(i >> 23)} to @p k, set @p y to @p k
 *   converted to a float, @p f to @p{x - (float)1.0} and @p hfsq to
 *   @p{(float)0.5 * f * f}, call @p{__kernel_log1pf()} once with @p f, and set
 *   @p hi to @p{f - hfsq} with its bits masked with @p{0xfffff000} and @p lo to
 *   @p{(f - hi) - hfsq + r}, with @p r the result, and return @p{y *
 *   log10_2lo + (lo + hi) * ivln10lo + lo * ivln10hi + hi * ivln10hi + y *
 *   log10_2hi}.
 *   @traced_from{HLRQ_LIBM_E_LOG10F___IEEE754_LOG10F_01}
 *
 * @design
 * 1. Use the macro @p GET_FLOAT_WORD() with the arguments @p hx and @p x.
 *    @llrref{LLRQ_LIBM_E_LOG10F___IEEE754_LOG10F_01},
 *    @llrref{LLRQ_LIBM_E_LOG10F___IEEE754_LOG10F_02},
 *    @llrref{LLRQ_LIBM_E_LOG10F___IEEE754_LOG10F_03},
 *    @llrref{LLRQ_LIBM_E_LOG10F___IEEE754_LOG10F_04},
 *    @llrref{LLRQ_LIBM_E_LOG10F___IEEE754_LOG10F_05},
 *    @llrref{LLRQ_LIBM_E_LOG10F___IEEE754_LOG10F_06}
 * 2. Set @p k to @p 0. @llrref{LLRQ_LIBM_E_LOG10F___IEEE754_LOG10F_01},
 *    @llrref{LLRQ_LIBM_E_LOG10F___IEEE754_LOG10F_02},
 *    @llrref{LLRQ_LIBM_E_LOG10F___IEEE754_LOG10F_03},
 *    @llrref{LLRQ_LIBM_E_LOG10F___IEEE754_LOG10F_04},
 *    @llrref{LLRQ_LIBM_E_LOG10F___IEEE754_LOG10F_05},
 *    @llrref{LLRQ_LIBM_E_LOG10F___IEEE754_LOG10F_06}
 * 3. If @p hx is less than @p{0x00800000}:
 *    @llrref{LLRQ_LIBM_E_LOG10F___IEEE754_LOG10F_01},
 *    @llrref{LLRQ_LIBM_E_LOG10F___IEEE754_LOG10F_02},
 *    @llrref{LLRQ_LIBM_E_LOG10F___IEEE754_LOG10F_03}
 *    1. If @p{(hx & 0x7fffffff)} is equal to @p 0:
 *       @llrref{LLRQ_LIBM_E_LOG10F___IEEE754_LOG10F_01}
 *       1. Return @p{-two25 / vzero}.
 *    2. If @p hx is less than @p 0:
 *       @llrref{LLRQ_LIBM_E_LOG10F___IEEE754_LOG10F_02}
 *       1. Return @p{(x - x) / zero}.
 *    3. Subtract @p 25 from @p k.
 *       @llrref{LLRQ_LIBM_E_LOG10F___IEEE754_LOG10F_03}
 *    4. Multiply @p x by @p two25.
 *       @llrref{LLRQ_LIBM_E_LOG10F___IEEE754_LOG10F_03}
 *    5. Use the macro @p GET_FLOAT_WORD() with the arguments @p hx and @p x.
 *       @llrref{LLRQ_LIBM_E_LOG10F___IEEE754_LOG10F_03}
 * 4. If @p hx is greater than or equal to @p{0x7f800000}:
 *    @llrref{LLRQ_LIBM_E_LOG10F___IEEE754_LOG10F_04}
 *    1. Return @p{x + x}.
 * 5. If @p hx is equal to @p{0x3f800000}:
 *    @llrref{LLRQ_LIBM_E_LOG10F___IEEE754_LOG10F_05}
 *    1. Return @p zero.
 * 6. Add @p{(hx >> 23) - 127} to @p k.
 *    @llrref{LLRQ_LIBM_E_LOG10F___IEEE754_LOG10F_06}
 * 7. Keep only the bits @p{0x007fffff} of @p hx.
 *    @llrref{LLRQ_LIBM_E_LOG10F___IEEE754_LOG10F_06}
 * 8. Set @p i to @p{(hx + (0x4afb0d)) & 0x800000}.
 *    @llrref{LLRQ_LIBM_E_LOG10F___IEEE754_LOG10F_06}
 * 9. Use the macro @p SET_FLOAT_WORD() with the arguments @p x and
 *    @p{hx | (i ^ 0x3f800000)}. @llrref{LLRQ_LIBM_E_LOG10F___IEEE754_LOG10F_06}
 * 10. Add @p{(i >> 23)} to @p k.
 *     @llrref{LLRQ_LIBM_E_LOG10F___IEEE754_LOG10F_06}
 * 11. Set @p y to @p{(float)k}. @llrref{LLRQ_LIBM_E_LOG10F___IEEE754_LOG10F_06}
 * 12. Set @p f to @p{x - (float)1.0}.
 *     @llrref{LLRQ_LIBM_E_LOG10F___IEEE754_LOG10F_06}
 * 13. Set @p hfsq to @p{(float)0.5 * f * f}.
 *     @llrref{LLRQ_LIBM_E_LOG10F___IEEE754_LOG10F_06}
 * 14. Call @p{__kernel_log1pf()} with the argument @p f, and store the result
 *     in @p r. @llrref{LLRQ_LIBM_E_LOG10F___IEEE754_LOG10F_06}
 * 15. Set @p hi to @p{f - hfsq}.
 *     @llrref{LLRQ_LIBM_E_LOG10F___IEEE754_LOG10F_06}
 * 16. Use the macro @p GET_FLOAT_WORD() with the arguments @p hx and @p hi.
 *     @llrref{LLRQ_LIBM_E_LOG10F___IEEE754_LOG10F_06}
 * 17. Use the macro @p SET_FLOAT_WORD() with the arguments @p hi and
 *     @p{hx & 0xfffff000}. @llrref{LLRQ_LIBM_E_LOG10F___IEEE754_LOG10F_06}
 * 18. Set @p lo to @p{(f - hi) - hfsq + r}.
 *     @llrref{LLRQ_LIBM_E_LOG10F___IEEE754_LOG10F_06}
 * 19. Return @p{y * log10_2lo + (lo + hi) * ivln10lo + lo * ivln10hi + hi *
 *     ivln10hi + y * log10_2hi}.
 *     @llrref{LLRQ_LIBM_E_LOG10F___IEEE754_LOG10F_06}
 *
 * @calls
 * - `__kernel_log1pf()`
 */
float
__ieee754_log10f(float x)
{
	float f,hfsq,hi,lo,r,y;
	int32_t i,k,hx;

	GET_FLOAT_WORD(hx,x);

	k = 0;
	if (hx < 0x00800000) {			/* x < 2**-126  */
	    if ((hx & 0x7fffffff) == 0) {
		return -two25 / vzero;		/* log(+-0)=-inf */
	    }
	    if (hx < 0) {
		return (x - x) / zero;	/* log(-#) = NaN */
	    }
	    k -= 25; x *= two25; /* subnormal number, scale up x */
	    GET_FLOAT_WORD(hx,x);
	}
	if (hx >= 0x7f800000) {
	    return x + x;
	}
	if (hx == 0x3f800000) {
	    return zero;			/* log(1) = +0 */
	}
	k += (hx >> 23) - 127;
	hx &= 0x007fffff;
	i = (hx + (0x4afb0d)) & 0x800000;
	SET_FLOAT_WORD(x,hx | (i ^ 0x3f800000));	/* normalize x or x/2 */
	k += (i >> 23);
	y = (float)k;
	f = x - (float)1.0;
	hfsq = (float)0.5 * f * f;
	r = __kernel_log1pf(f);

	/* See e_log2f.c and e_log2.c of FreeBSD for details. */
	hi = f - hfsq;
	GET_FLOAT_WORD(hx,hi);
	SET_FLOAT_WORD(hi,hx & 0xfffff000);
	lo = (f - hi) - hfsq + r;
	return y * log10_2lo + (lo + hi) * ivln10lo + lo * ivln10hi +
	    hi * ivln10hi + y * log10_2hi;
}
