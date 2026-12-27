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
 * __ieee754_acoshf().
 * Modified by Kirill Brazhnikov, 2026-12-24: one space on each side of the
 * binary operators, also in the code that the comments quote; the bodies of if,
 * else and loops are in braces.
 * Modified by Kirill Brazhnikov, 2026-12-27: the comments use the present names
 * of the libraries.
 * The modifications are distributed under the POK licence
 * (BSD-2-Clause, see POK-LICENSE).
 */

/* e_acoshf.c -- float version of e_acosh.c.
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
 * @p{__ieee754_acoshf()} of libm (fdlibm, from Sun Microsystems).
 */

#include <math.h>
#include "math_private.h"

static const float
one = 1.0,
ln2 = 6.9314718246e-01;  /* 0x3f317218 */

/**
 * @funcname __ieee754_acoshf
 *
 * @description
 * Computes the inverse hyperbolic cosine of x, in float: the IEEE 754 core of
 * acoshf().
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
 * @row{ln2, const float, A constant of the algorithm}
 * @row{one, const float, A constant of the algorithm}
 * @endtable
 *
 * @locals
 * @table
 * @row{hx, int32_t, The bits of x}
 * @row{t, float, A temporary of the computation}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBM_E_ACOSHF___IEEE754_ACOSHF_01}: If @p x is finite and not
 *   less than 1, @p{__ieee754_acoshf()} shall return the inverse hyperbolic
 *   cosine of @p x, within 2 ulp of the exact value when the rounding direction
 *   is to nearest.
 *   @traced_from{SRQ_LIBM_HYP_001, SRQ_LIBM_GEN_007}
 *   @traces_to{LLRQ_LIBM_E_ACOSHF___IEEE754_ACOSHF_03,
 *     LLRQ_LIBM_E_ACOSHF___IEEE754_ACOSHF_04,
 *     LLRQ_LIBM_E_ACOSHF___IEEE754_ACOSHF_05,
 *     LLRQ_LIBM_E_ACOSHF___IEEE754_ACOSHF_06}
 * - @hlrid{HLRQ_LIBM_E_ACOSHF___IEEE754_ACOSHF_02}: If @p x is 1,
 *   @p{__ieee754_acoshf()} shall return +0.
 *   @traced_from{SRQ_LIBM_HYP_001}
 *   @traces_to{LLRQ_LIBM_E_ACOSHF___IEEE754_ACOSHF_04}
 * - @hlrid{HLRQ_LIBM_E_ACOSHF___IEEE754_ACOSHF_03}: If @p x is +infinity,
 *   @p{__ieee754_acoshf()} shall return +infinity.
 *   @traced_from{SRQ_LIBM_HYP_001}
 *   @traces_to{LLRQ_LIBM_E_ACOSHF___IEEE754_ACOSHF_02}
 * - @hlrid{HLRQ_LIBM_E_ACOSHF___IEEE754_ACOSHF_04}: If @p x is less than 1,
 *   -infinity included, @p{__ieee754_acoshf()} shall return a NaN and raise
 *   @p{FE_INVALID}.
 *   @traced_from{SRQ_LIBM_HYP_001}
 *   @traces_to{LLRQ_LIBM_E_ACOSHF___IEEE754_ACOSHF_01}
 * - @hlrid{HLRQ_LIBM_E_ACOSHF___IEEE754_ACOSHF_05}: If @p x is a NaN,
 *   @p{__ieee754_acoshf()} shall return a NaN.
 *   @traced_from{SRQ_LIBM_HYP_001}
 *   @traces_to{LLRQ_LIBM_E_ACOSHF___IEEE754_ACOSHF_01,
 *     LLRQ_LIBM_E_ACOSHF___IEEE754_ACOSHF_02}
 *
 * @llr
 * - @llrid{LLRQ_LIBM_E_ACOSHF___IEEE754_ACOSHF_01}: If @p hx, the bits of @p x,
 *   is less than @p{0x3f800000} (@p x is less than 1, -infinity or a NaN with
 *   the sign bit set), @p{__ieee754_acoshf()} shall return @p{(x - x) / (x -
 *   x)}.
 *   @traced_from{HLRQ_LIBM_E_ACOSHF___IEEE754_ACOSHF_04,
 *     HLRQ_LIBM_E_ACOSHF___IEEE754_ACOSHF_05}
 * - @llrid{LLRQ_LIBM_E_ACOSHF___IEEE754_ACOSHF_02}: If @p hx is at least
 *   @p{0x7f800000} (@p x is +infinity or a NaN), @p{__ieee754_acoshf()} shall
 *   return @p{x + x}.
 *   @traced_from{HLRQ_LIBM_E_ACOSHF___IEEE754_ACOSHF_03,
 *     HLRQ_LIBM_E_ACOSHF___IEEE754_ACOSHF_05}
 * - @llrid{LLRQ_LIBM_E_ACOSHF___IEEE754_ACOSHF_03}: If @p hx is at least
 *   @p{0x4d800000} and less than @p{0x7f800000}, @p{__ieee754_acoshf()} shall
 *   call @p{__ieee754_logf()} once with @p x and return its result plus @p ln2.
 *   @traced_from{HLRQ_LIBM_E_ACOSHF___IEEE754_ACOSHF_01}
 * - @llrid{LLRQ_LIBM_E_ACOSHF___IEEE754_ACOSHF_04}: If @p hx is at least
 *   @p{0x3f800000} and less than @p{0x4d800000} and @p hx is @p{0x3f800000}
 *   (@p x is 1), @p{__ieee754_acoshf()} shall return 0.
 *   @traced_from{HLRQ_LIBM_E_ACOSHF___IEEE754_ACOSHF_01,
 *     HLRQ_LIBM_E_ACOSHF___IEEE754_ACOSHF_02}
 * - @llrid{LLRQ_LIBM_E_ACOSHF___IEEE754_ACOSHF_05}: If @p hx is greater than
 *   @p{0x40000000} and less than @p{0x4d800000}, @p{__ieee754_acoshf()} shall
 *   call @p{__ieee754_sqrtf()} once with @p{t - one} and @p{__ieee754_logf()}
 *   once with @p{2.0 * x - one / (x + s)}, with @p t the square of @p x and
 *   @p s the result of @p{__ieee754_sqrtf()}, and return the result of
 *   @p{__ieee754_logf()}.
 *   @traced_from{HLRQ_LIBM_E_ACOSHF___IEEE754_ACOSHF_01}
 * - @llrid{LLRQ_LIBM_E_ACOSHF___IEEE754_ACOSHF_06}: If @p hx is at least
 *   @p{0x3f800000} and not greater than @p{0x40000000} and @p x is not 1,
 *   @p{__ieee754_acoshf()} shall call @p sqrtf() once with @p{2.0 * t + t * t}
 *   and @p log1pf() once with @p{t + s}, with @p t @p{x - one} and @p s the
 *   result of @p sqrtf(), and return the result of @p log1pf().
 *   @traced_from{HLRQ_LIBM_E_ACOSHF___IEEE754_ACOSHF_01}
 *
 * @design
 * 1. Use the macro @p GET_FLOAT_WORD() with the arguments @p hx and @p x.
 *    @llrref{LLRQ_LIBM_E_ACOSHF___IEEE754_ACOSHF_01},
 *    @llrref{LLRQ_LIBM_E_ACOSHF___IEEE754_ACOSHF_02},
 *    @llrref{LLRQ_LIBM_E_ACOSHF___IEEE754_ACOSHF_03},
 *    @llrref{LLRQ_LIBM_E_ACOSHF___IEEE754_ACOSHF_04},
 *    @llrref{LLRQ_LIBM_E_ACOSHF___IEEE754_ACOSHF_05},
 *    @llrref{LLRQ_LIBM_E_ACOSHF___IEEE754_ACOSHF_06}
 * 2. If @p hx is less than @p{0x3f800000}:
 *    @llrref{LLRQ_LIBM_E_ACOSHF___IEEE754_ACOSHF_01}
 *    1. Return @p{(x - x) / (x - x)}.
 * 3. Otherwise, if @p hx is greater than or equal to @p{0x4d800000}:
 *    @llrref{LLRQ_LIBM_E_ACOSHF___IEEE754_ACOSHF_02},
 *    @llrref{LLRQ_LIBM_E_ACOSHF___IEEE754_ACOSHF_03}
 *    1. If @p hx is greater than or equal to @p{0x7f800000}:
 *       @llrref{LLRQ_LIBM_E_ACOSHF___IEEE754_ACOSHF_02}
 *       1. Return @p{x + x}.
 *    2. Otherwise: @llrref{LLRQ_LIBM_E_ACOSHF___IEEE754_ACOSHF_03}
 *       1. Return @p{__ieee754_logf(x) + ln2}.
 * 4. Otherwise, if @p hx is equal to @p{0x3f800000}:
 *    @llrref{LLRQ_LIBM_E_ACOSHF___IEEE754_ACOSHF_04}
 *    1. Return @p{0.0}.
 * 5. Otherwise, if @p hx is greater than @p{0x40000000}:
 *    @llrref{LLRQ_LIBM_E_ACOSHF___IEEE754_ACOSHF_05}
 *    1. Set @p t to @p{x * x}.
 *    2. Call @p{__ieee754_logf()} with the argument
 *       @p{(float)2.0 * x - one / (x + __ieee754_sqrtf(t - one))}, and return
 *       its result.
 * 6. Otherwise: @llrref{LLRQ_LIBM_E_ACOSHF___IEEE754_ACOSHF_06}
 *    1. Set @p t to @p{x - one}.
 *    2. Call @p log1pf() with the argument @p{t + sqrtf((float)2.0 * t + t *
 *       t)}, and return its result.
 *
 * @calls
 * - `__ieee754_logf()`
 * - `__ieee754_sqrtf()`
 * - log1pf()
 * - sqrtf()
 */
float
__ieee754_acoshf(float x)
{
	float t;
	int32_t hx;
	GET_FLOAT_WORD(hx,x);
	if(hx < 0x3f800000) {		/* x < 1 */
	    return (x - x) / (x - x);
	} else if(hx >= 0x4d800000) {	/* x > 2**28 */
	    if(hx >= 0x7f800000) {	/* x is inf of NaN */
	        return x + x;
	    } else {
		return __ieee754_logf(x) + ln2;	/* acosh(huge)=log(2x) */
	    }
	} else if (hx == 0x3f800000) {
	    return 0.0;			/* acosh(1) = 0 */
	} else if (hx > 0x40000000) {	/* 2**28 > x > 2 */
	    t = x * x;
	    return __ieee754_logf((float)2.0 * x -
		one / (x + __ieee754_sqrtf(t - one)));
	} else {			/* 1<x<2 */
	    t = x - one;
	    return log1pf(t + sqrtf((float)2.0 * t + t * t));
	}
}
