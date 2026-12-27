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
 * __ieee754_acosh().
 * Modified by Kirill Brazhnikov, 2026-12-24: one space on each side of the
 * binary operators, also in the code that the comments quote; the bodies of if,
 * else and loops are in braces.
 * Modified by Kirill Brazhnikov, 2026-12-27: the comments use the present names
 * of the libraries.
 * The modifications are distributed under the POK licence
 * (BSD-2-Clause, see POK-LICENSE).
 */

/* @(#)e_acosh.c 5.1 93/09/24 */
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
 * @p{__ieee754_acosh()} of libm (fdlibm, from Sun Microsystems).
 */
/* __ieee754_acosh(x)
 * Method :
 *	Based on
 *		acosh(x) = log [ x + sqrt(x*x-1) ]
 *	we have
 *		acosh(x) := log(x)+ln2,	if x is large; else
 *		acosh(x) := log(2x-1/(sqrt(x*x-1)+x)) if x>2; else
 *		acosh(x) := log1p(t+sqrt(2.0*t+t*t)); where t=x-1.
 *
 * Special cases:
 *	acosh(x) is NaN with signal if x<1.
 *	acosh(NaN) is NaN without signal.
 */

#include <math.h>
#include "math_private.h"

static const double
one = 1.0,
ln2 = 6.93147180559945286227e-01;  /* 0x3FE62E42, 0xFEFA39EF */

/**
 * @funcname __ieee754_acosh
 *
 * @description
 * Computes the inverse hyperbolic cosine of x: the IEEE 754 core of acosh().
 *
 * @params
 * @table
 * @row{x, double, [in] The argument.}
 * @endtable
 *
 * @return The result.
 *
 * @globals
 * @table
 * @row{ln2, const double, A constant of the algorithm}
 * @row{one, const double, A constant of the algorithm}
 * @endtable
 *
 * @locals
 * @table
 * @row{hx, int32_t, The high word of x}
 * @row{lx, uint32_t, The low word of x}
 * @row{t, double, A temporary of the computation}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBM_E_ACOSH___IEEE754_ACOSH_01}: If @p x is finite and not
 *   less than 1, @p{__ieee754_acosh()} shall return the inverse hyperbolic
 *   cosine of @p x, within 2 ulp of the exact value when the rounding direction
 *   is to nearest.
 *   @traced_from{SRQ_LIBM_HYP_001, SRQ_LIBM_GEN_007}
 *   @traces_to{LLRQ_LIBM_E_ACOSH___IEEE754_ACOSH_03,
 *     LLRQ_LIBM_E_ACOSH___IEEE754_ACOSH_04,
 *     LLRQ_LIBM_E_ACOSH___IEEE754_ACOSH_05,
 *     LLRQ_LIBM_E_ACOSH___IEEE754_ACOSH_06}
 * - @hlrid{HLRQ_LIBM_E_ACOSH___IEEE754_ACOSH_02}: If @p x is 1,
 *   @p{__ieee754_acosh()} shall return +0.
 *   @traced_from{SRQ_LIBM_HYP_001}
 *   @traces_to{LLRQ_LIBM_E_ACOSH___IEEE754_ACOSH_04}
 * - @hlrid{HLRQ_LIBM_E_ACOSH___IEEE754_ACOSH_03}: If @p x is +infinity,
 *   @p{__ieee754_acosh()} shall return +infinity.
 *   @traced_from{SRQ_LIBM_HYP_001}
 *   @traces_to{LLRQ_LIBM_E_ACOSH___IEEE754_ACOSH_02}
 * - @hlrid{HLRQ_LIBM_E_ACOSH___IEEE754_ACOSH_04}: If @p x is less than 1,
 *   -infinity included, @p{__ieee754_acosh()} shall return a NaN and raise
 *   @p{FE_INVALID}.
 *   @traced_from{SRQ_LIBM_HYP_001}
 *   @traces_to{LLRQ_LIBM_E_ACOSH___IEEE754_ACOSH_01}
 * - @hlrid{HLRQ_LIBM_E_ACOSH___IEEE754_ACOSH_05}: If @p x is a NaN,
 *   @p{__ieee754_acosh()} shall return a NaN.
 *   @traced_from{SRQ_LIBM_HYP_001}
 *   @traces_to{LLRQ_LIBM_E_ACOSH___IEEE754_ACOSH_01,
 *     LLRQ_LIBM_E_ACOSH___IEEE754_ACOSH_02}
 *
 * @llr
 * - @llrid{LLRQ_LIBM_E_ACOSH___IEEE754_ACOSH_01}: If @p hx, the high word of
 *   @p x, is less than @p{0x3ff00000} (@p x is less than 1, -infinity or a NaN
 *   with the sign bit set), @p{__ieee754_acosh()} shall return @p{(x - x) /
 *   (x - x)}.
 *   @traced_from{HLRQ_LIBM_E_ACOSH___IEEE754_ACOSH_04,
 *     HLRQ_LIBM_E_ACOSH___IEEE754_ACOSH_05}
 * - @llrid{LLRQ_LIBM_E_ACOSH___IEEE754_ACOSH_02}: If @p hx is at least
 *   @p{0x7ff00000} (@p x is +infinity or a NaN), @p{__ieee754_acosh()} shall
 *   return @p{x + x}.
 *   @traced_from{HLRQ_LIBM_E_ACOSH___IEEE754_ACOSH_03,
 *     HLRQ_LIBM_E_ACOSH___IEEE754_ACOSH_05}
 * - @llrid{LLRQ_LIBM_E_ACOSH___IEEE754_ACOSH_03}: If @p hx is at least
 *   @p{0x41b00000} and less than @p{0x7ff00000}, @p{__ieee754_acosh()} shall
 *   call @p{__ieee754_log()} once with @p x and return its result plus @p ln2.
 *   @traced_from{HLRQ_LIBM_E_ACOSH___IEEE754_ACOSH_01}
 * - @llrid{LLRQ_LIBM_E_ACOSH___IEEE754_ACOSH_04}: If @p hx is at least
 *   @p{0x3ff00000} and less than @p{0x41b00000} and @p{((hx - 0x3ff00000) |
 *   lx)} is 0 (@p x is 1), @p{__ieee754_acosh()} shall return 0.
 *   @traced_from{HLRQ_LIBM_E_ACOSH___IEEE754_ACOSH_01,
 *     HLRQ_LIBM_E_ACOSH___IEEE754_ACOSH_02}
 * - @llrid{LLRQ_LIBM_E_ACOSH___IEEE754_ACOSH_05}: If @p hx is greater than
 *   @p{0x40000000} and less than @p{0x41b00000}, @p{__ieee754_acosh()} shall
 *   call @p{__ieee754_sqrt()} once with @p{t - one} and @p{__ieee754_log()}
 *   once with @p{2.0 * x - one / (x + s)}, with @p t the square of @p x and
 *   @p s the result of @p{__ieee754_sqrt()}, and return the result of
 *   @p{__ieee754_log()}.
 *   @traced_from{HLRQ_LIBM_E_ACOSH___IEEE754_ACOSH_01}
 * - @llrid{LLRQ_LIBM_E_ACOSH___IEEE754_ACOSH_06}: If @p hx is at least
 *   @p{0x3ff00000} and not greater than @p{0x40000000} and @p x is not 1,
 *   @p{__ieee754_acosh()} shall call @p sqrt() once with @p{2.0 * t + t * t}
 *   and @p log1p() once with @p{t + s}, with @p t @p{x - one} and @p s the
 *   result of @p sqrt(), and return the result of @p log1p().
 *   @traced_from{HLRQ_LIBM_E_ACOSH___IEEE754_ACOSH_01}
 *
 * @design
 * 1. Use the macro @p EXTRACT_WORDS() with the arguments @p hx, @p lx and @p x.
 *    @llrref{LLRQ_LIBM_E_ACOSH___IEEE754_ACOSH_01},
 *    @llrref{LLRQ_LIBM_E_ACOSH___IEEE754_ACOSH_02},
 *    @llrref{LLRQ_LIBM_E_ACOSH___IEEE754_ACOSH_03},
 *    @llrref{LLRQ_LIBM_E_ACOSH___IEEE754_ACOSH_04},
 *    @llrref{LLRQ_LIBM_E_ACOSH___IEEE754_ACOSH_05},
 *    @llrref{LLRQ_LIBM_E_ACOSH___IEEE754_ACOSH_06}
 * 2. If @p hx is less than @p{0x3ff00000}:
 *    @llrref{LLRQ_LIBM_E_ACOSH___IEEE754_ACOSH_01}
 *    1. Return @p{(x - x) / (x - x)}.
 * 3. Otherwise, if @p hx is greater than or equal to @p{0x41b00000}:
 *    @llrref{LLRQ_LIBM_E_ACOSH___IEEE754_ACOSH_02},
 *    @llrref{LLRQ_LIBM_E_ACOSH___IEEE754_ACOSH_03}
 *    1. If @p hx is greater than or equal to @p{0x7ff00000}:
 *       @llrref{LLRQ_LIBM_E_ACOSH___IEEE754_ACOSH_02}
 *       1. Return @p{x + x}.
 *    2. Otherwise: @llrref{LLRQ_LIBM_E_ACOSH___IEEE754_ACOSH_03}
 *       1. Return @p{__ieee754_log(x) + ln2}.
 * 4. Otherwise, if @p{((hx - 0x3ff00000) | lx)} is equal to @p 0:
 *    @llrref{LLRQ_LIBM_E_ACOSH___IEEE754_ACOSH_04}
 *    1. Return @p{0.0}.
 * 5. Otherwise, if @p hx is greater than @p{0x40000000}:
 *    @llrref{LLRQ_LIBM_E_ACOSH___IEEE754_ACOSH_05}
 *    1. Set @p t to @p{x * x}.
 *    2. Call @p{__ieee754_log()} with the argument
 *       @p{2.0 * x - one / (x + __ieee754_sqrt(t - one))}, and return its
 *       result.
 * 6. Otherwise: @llrref{LLRQ_LIBM_E_ACOSH___IEEE754_ACOSH_06}
 *    1. Set @p t to @p{x - one}.
 *    2. Call @p log1p() with the argument @p{t + sqrt(2.0 * t + t * t)}, and
 *       return its result.
 *
 * @calls
 * - `__ieee754_log()`
 * - `__ieee754_sqrt()`
 * - log1p()
 * - sqrt()
 */
double
__ieee754_acosh(double x)
{
	double t;
	int32_t hx;
	uint32_t lx;
	EXTRACT_WORDS(hx,lx,x);
	if(hx < 0x3ff00000) {		/* x < 1 */
	    return (x - x) / (x - x);
	} else if(hx >= 0x41b00000) {	/* x > 2**28 */
	    if(hx >= 0x7ff00000) {	/* x is inf of NaN */
	        return x + x;
	    } else {
		return __ieee754_log(x) + ln2;	/* acosh(huge)=log(2x) */
	    }
	} else if(((hx - 0x3ff00000) | lx) == 0) {
	    return 0.0;			/* acosh(1) = 0 */
	} else if (hx > 0x40000000) {	/* 2**28 > x > 2 */
	    t = x * x;
	    return __ieee754_log(2.0 * x - one / (x + __ieee754_sqrt(t - one)));
	} else {			/* 1<x<2 */
	    t = x - one;
	    return log1p(t + sqrt(2.0 * t + t * t));
	}
}
