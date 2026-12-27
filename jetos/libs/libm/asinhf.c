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
 * Modified by Kirill Brazhnikov, 2026-12-16: high and low level requirements of
 * asinhf().
 * Modified by Kirill Brazhnikov, 2026-12-24: one space on each side of the
 * binary operators, also in the code that the comments quote; the bodies of if,
 * else and loops are in braces.
 * Modified by Kirill Brazhnikov, 2026-12-27: the comments use the present names
 * of the libraries.
 * The modifications are distributed under the POK licence
 * (BSD-2-Clause, see POK-LICENSE).
 */

/* s_asinhf.c -- float version of s_asinh.c.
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
 * asinhf() of libm (fdlibm, from Sun Microsystems).
 */

#include <types.h>
#include <math.h>
#include "math_private.h"

static const float
one = 1.0000000000e+00, /* 0x3F800000 */
ln2 = 6.9314718246e-01, /* 0x3f317218 */
huge = 1.0000000000e+30;

/**
 * @funcname asinhf
 *
 * @description
 * Computes the inverse hyperbolic sine of x, in float (C standard).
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
 * @row{huge, const float, A constant of the algorithm}
 * @row{ln2, const float, A constant of the algorithm}
 * @row{one, const float, A constant of the algorithm}
 * @endtable
 *
 * @locals
 * @table
 * @row{hx, int32_t, The bits of x}
 * @row{ix, int32_t, The bits of x without the sign bit}
 * @row{t, float, A temporary of the computation}
 * @row{w, float, A temporary of the computation}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBM_ASINHF_ASINHF_01}: If @p x is finite, @p asinhf() shall
 *   return the inverse hyperbolic sine of @p x, within 2 ulp of the exact value
 *   when the rounding direction is to nearest.
 *   @traced_from{SRQ_LIBM_HYP_002, SRQ_LIBM_GEN_007}
 *   @traces_to{LLRQ_LIBM_ASINHF_ASINHF_02, LLRQ_LIBM_ASINHF_ASINHF_03,
 *     LLRQ_LIBM_ASINHF_ASINHF_04, LLRQ_LIBM_ASINHF_ASINHF_05,
 *     LLRQ_LIBM_ASINHF_ASINHF_06}
 * - @hlrid{HLRQ_LIBM_ASINHF_ASINHF_02}: If @p x is +0 or -0, @p asinhf() shall
 *   return @p x.
 *   @traced_from{SRQ_LIBM_HYP_002}
 *   @traces_to{LLRQ_LIBM_ASINHF_ASINHF_02}
 * - @hlrid{HLRQ_LIBM_ASINHF_ASINHF_03}: If @p x is an infinity, @p asinhf()
 *   shall return @p x.
 *   @traced_from{SRQ_LIBM_HYP_002}
 *   @traces_to{LLRQ_LIBM_ASINHF_ASINHF_01}
 * - @hlrid{HLRQ_LIBM_ASINHF_ASINHF_04}: If @p x is a NaN, @p asinhf() shall
 *   return a NaN.
 *   @traced_from{SRQ_LIBM_HYP_002}
 *   @traces_to{LLRQ_LIBM_ASINHF_ASINHF_01}
 *
 * @llr
 * - @llrid{LLRQ_LIBM_ASINHF_ASINHF_01}: If @p ix, the bits of @p x without its
 *   sign bit, is at least @p{0x7f800000} (@p x is an infinity or a NaN),
 *   @p asinhf() shall return @p{x + x}.
 *   @traced_from{HLRQ_LIBM_ASINHF_ASINHF_03, HLRQ_LIBM_ASINHF_ASINHF_04}
 * - @llrid{LLRQ_LIBM_ASINHF_ASINHF_02}: If @p ix is less than @p{0x31800000}
 *   (@p{huge + x} is then greater than @p one), @p asinhf() shall return @p x.
 *   @traced_from{HLRQ_LIBM_ASINHF_ASINHF_01, HLRQ_LIBM_ASINHF_ASINHF_02}
 * - @llrid{LLRQ_LIBM_ASINHF_ASINHF_03}: If @p ix is greater than @p{0x4d800000}
 *   and less than @p{0x7f800000}, @p asinhf() shall call @p fabsf() once with
 *   @p x and @p{__ieee754_logf()} once with the result, and set @p w to the
 *   result of @p{__ieee754_logf()} plus @p ln2.
 *   @traced_from{HLRQ_LIBM_ASINHF_ASINHF_01}
 * - @llrid{LLRQ_LIBM_ASINHF_ASINHF_04}: If @p ix is greater than @p{0x40000000}
 *   and not greater than @p{0x4d800000}, @p asinhf() shall call @p fabsf() once
 *   with @p x, @p{__ieee754_sqrtf()} once with @p{x * x + one} and
 *   @p{__ieee754_logf()} once with @p{2.0 * t + one / (s + t)}, and set @p w to
 *   the result of @p{__ieee754_logf()}, with @p t the result of @p fabsf() and
 *   @p s that of @p{__ieee754_sqrtf()}.
 *   @traced_from{HLRQ_LIBM_ASINHF_ASINHF_01}
 * - @llrid{LLRQ_LIBM_ASINHF_ASINHF_05}: If @p ix is at least @p{0x31800000} and
 *   not greater than @p{0x40000000}, @p asinhf() shall call
 *   @p{__ieee754_sqrtf()} once with @p{one + t}, @p fabsf() once with @p x and
 *   @p log1pf() once with @p{fabsf(x) + t / (one + s)}, and set @p w to the
 *   result of @p log1pf(), with @p t the square of @p x and @p s the result of
 *   @p{__ieee754_sqrtf()}.
 *   @traced_from{HLRQ_LIBM_ASINHF_ASINHF_01}
 * - @llrid{LLRQ_LIBM_ASINHF_ASINHF_06}: If @p ix is at least @p{0x31800000} and
 *   less than @p{0x7f800000}, @p asinhf() shall return @p w if @p hx is greater
 *   than 0, and @p{-w} if it is not.
 *   @traced_from{HLRQ_LIBM_ASINHF_ASINHF_01}
 *
 * @design
 * 1. Use the macro @p GET_FLOAT_WORD() with the arguments @p hx and @p x.
 *    @llrref{LLRQ_LIBM_ASINHF_ASINHF_01}, @llrref{LLRQ_LIBM_ASINHF_ASINHF_02},
 *    @llrref{LLRQ_LIBM_ASINHF_ASINHF_03}, @llrref{LLRQ_LIBM_ASINHF_ASINHF_04},
 *    @llrref{LLRQ_LIBM_ASINHF_ASINHF_05}, @llrref{LLRQ_LIBM_ASINHF_ASINHF_06}
 * 2. Set @p ix to @p{hx & 0x7fffffff}. @llrref{LLRQ_LIBM_ASINHF_ASINHF_01},
 *    @llrref{LLRQ_LIBM_ASINHF_ASINHF_02}, @llrref{LLRQ_LIBM_ASINHF_ASINHF_03},
 *    @llrref{LLRQ_LIBM_ASINHF_ASINHF_04}, @llrref{LLRQ_LIBM_ASINHF_ASINHF_05},
 *    @llrref{LLRQ_LIBM_ASINHF_ASINHF_06}
 * 3. If @p ix is greater than or equal to @p{0x7f800000}:
 *    @llrref{LLRQ_LIBM_ASINHF_ASINHF_01}
 *    1. Return @p{x + x}.
 * 4. If @p ix is less than @p{0x31800000}: @llrref{LLRQ_LIBM_ASINHF_ASINHF_02}
 *    1. If @p{huge + x} is greater than @p{one}:
 *       1. Return @p x.
 * 5. If @p ix is greater than @p{0x4d800000}:
 *    @llrref{LLRQ_LIBM_ASINHF_ASINHF_03}
 *    1. Set @p w to @p{__ieee754_logf(fabsf(x)) + ln2}.
 * 6. Otherwise, if @p ix is greater than @p{0x40000000}:
 *    @llrref{LLRQ_LIBM_ASINHF_ASINHF_04}, @llrref{LLRQ_LIBM_ASINHF_ASINHF_05}
 *    1. Call @p fabsf() with the argument @p x, and store the result in @p t.
 *       @llrref{LLRQ_LIBM_ASINHF_ASINHF_04}
 *    2. Call @p{__ieee754_logf()} with the argument
 *       @p{(float)2.0 * t + one / (__ieee754_sqrtf(x * x + one) + t)}, and
 *       store the result in @p w. @llrref{LLRQ_LIBM_ASINHF_ASINHF_04}
 * 7. Otherwise: @llrref{LLRQ_LIBM_ASINHF_ASINHF_05}
 *    1. Set @p t to @p{x * x}.
 *    2. Call @p log1pf() with the argument
 *       @p{fabsf(x) + t / (one + __ieee754_sqrtf(one + t))}, and store the
 *       result in @p w.
 * 8. If @p hx is greater than @p 0: @llrref{LLRQ_LIBM_ASINHF_ASINHF_06}
 *    1. Return @p w.
 * 9. Otherwise: @llrref{LLRQ_LIBM_ASINHF_ASINHF_06}
 *    1. Return @p{-w}.
 *
 * @calls
 * - `__ieee754_logf()`
 * - fabsf()
 * - `__ieee754_sqrtf()`
 * - log1pf()
 */
float
asinhf(float x)
{
	float t,w;
	int32_t hx,ix;
	GET_FLOAT_WORD(hx,x);
	ix = hx & 0x7fffffff;
	if(ix >= 0x7f800000) {
	    return x + x;	/* x is inf or NaN */
	}
	if(ix < 0x31800000) {	/* |x|<2**-28 */
	    if(huge + x > one) {
		return x;	/* return x inexact except 0 */
	    }
	}
	if(ix > 0x4d800000) {	/* |x| > 2**28 */
	    w = __ieee754_logf(fabsf(x)) + ln2;
	} else if (ix > 0x40000000) {	/* 2**28 > |x| > 2.0 */
	    t = fabsf(x);
	    w = __ieee754_logf((float)2.0 * t +
		one / (__ieee754_sqrtf(x * x + one) + t));
	} else {		/* 2.0 > |x| > 2**-28 */
	    t = x * x;
	    w = log1pf(fabsf(x) + t / (one + __ieee754_sqrtf(one + t)));
	}
	if(hx > 0) {
	    return w;
	} else {
	    return -w;
	}
}
