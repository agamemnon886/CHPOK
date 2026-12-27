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
 * __ieee754_sinh().
 * Modified by Kirill Brazhnikov, 2026-12-24: one space on each side of the
 * binary operators, also in the code that the comments quote; the bodies of if,
 * else and loops are in braces.
 * Modified by Kirill Brazhnikov, 2026-12-27: the comments use the present names
 * of the libraries.
 * The modifications are distributed under the POK licence
 * (BSD-2-Clause, see POK-LICENSE).
 */

/* @(#)e_sinh.c 5.1 93/09/24 */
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
 * @p{__ieee754_sinh()} of libm (fdlibm, from Sun Microsystems).
 */
/* __ieee754_sinh(x)
 * Method :
 * mathematically sinh(x) if defined to be (exp(x)-exp(-x))/2
 *	1. Replace x by |x| (sinh(-x) = -sinh(x)).
 *	2.
 *		                                    E + E/(E+1)
 *	    0        <= x <= 22     :  sinh(x) := --------------, E=expm1(x)
 *			       			        2
 *
 *	    22       <= x <= lnovft :  sinh(x) := exp(x)/2
 *	    lnovft   <= x <= ln2ovft:  sinh(x) := exp(x/2)/2 * exp(x/2)
 *	    ln2ovft  <  x	    :  sinh(x) := x*shuge (overflow)
 *
 * Special cases:
 *	sinh(x) is |x| if x is +INF, -INF, or NaN.
 *	only sinh(0)=0 is exact for finite x.
 */

#include <math.h>
#include "math_private.h"

static const double one = 1.0, shuge = 1.0e307;

/**
 * @funcname __ieee754_sinh
 *
 * @description
 * Computes the hyperbolic sine of x: the IEEE 754 core of sinh().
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
 * @row{one, const double, A constant of the algorithm}
 * @row{shuge, const double, A constant of the algorithm}
 * @endtable
 *
 * @locals
 * @table
 * @row{h, double, A temporary of the computation}
 * @row{ix, int32_t, The high word of x without the sign bit}
 * @row{jx, int32_t, The high word of x}
 * @row{lx, uint32_t, The low word of x}
 * @row{t, double, A temporary of the computation}
 * @row{w, double, A temporary of the computation}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBM_E_SINH___IEEE754_SINH_01}: If @p x is finite and the
 *   magnitude of the hyperbolic sine of @p x is not greater than the largest
 *   finite double, @p{__ieee754_sinh()} shall return the hyperbolic sine of
 *   @p x, within 2 ulp of the exact value when the rounding direction is to
 *   nearest.
 *   @traced_from{SRQ_LIBM_HYP_005, SRQ_LIBM_GEN_007}
 *   @traces_to{LLRQ_LIBM_E_SINH___IEEE754_SINH_02,
 *     LLRQ_LIBM_E_SINH___IEEE754_SINH_03, LLRQ_LIBM_E_SINH___IEEE754_SINH_04,
 *     LLRQ_LIBM_E_SINH___IEEE754_SINH_05, LLRQ_LIBM_E_SINH___IEEE754_SINH_06}
 * - @hlrid{HLRQ_LIBM_E_SINH___IEEE754_SINH_02}: If @p x is +0 or -0,
 *   @p{__ieee754_sinh()} shall return @p x.
 *   @traced_from{SRQ_LIBM_HYP_005}
 *   @traces_to{LLRQ_LIBM_E_SINH___IEEE754_SINH_02}
 * - @hlrid{HLRQ_LIBM_E_SINH___IEEE754_SINH_03}: If @p x is an infinity,
 *   @p{__ieee754_sinh()} shall return @p x.
 *   @traced_from{SRQ_LIBM_HYP_005}
 *   @traces_to{LLRQ_LIBM_E_SINH___IEEE754_SINH_01}
 * - @hlrid{HLRQ_LIBM_E_SINH___IEEE754_SINH_04}: If @p x is a NaN,
 *   @p{__ieee754_sinh()} shall return a NaN.
 *   @traced_from{SRQ_LIBM_HYP_005}
 *   @traces_to{LLRQ_LIBM_E_SINH___IEEE754_SINH_01}
 * - @hlrid{HLRQ_LIBM_E_SINH___IEEE754_SINH_05}: If @p x is finite and the
 *   magnitude of the hyperbolic sine of @p x is greater than the largest finite
 *   double, @p{__ieee754_sinh()} shall return @p{HUGE_VAL}, with the sign of
 *   @p x, and raise @p{FE_OVERFLOW}, when the rounding direction is to nearest.
 *   @traced_from{SRQ_LIBM_HYP_005}
 *   @traces_to{LLRQ_LIBM_E_SINH___IEEE754_SINH_07}
 *
 * @llr
 * - @llrid{LLRQ_LIBM_E_SINH___IEEE754_SINH_01}: If @p ix, the high word of @p x
 *   without its sign bit, is at least @p{0x7ff00000} (@p x is an infinity or a
 *   NaN), @p{__ieee754_sinh()} shall return @p{x + x}.
 *   @traced_from{HLRQ_LIBM_E_SINH___IEEE754_SINH_03,
 *     HLRQ_LIBM_E_SINH___IEEE754_SINH_04}
 * - @llrid{LLRQ_LIBM_E_SINH___IEEE754_SINH_02}: If @p ix is less than
 *   @p{0x3e300000} (@p{shuge + x} is then greater than @p one),
 *   @p{__ieee754_sinh()} shall return @p x.
 *   @traced_from{HLRQ_LIBM_E_SINH___IEEE754_SINH_01,
 *     HLRQ_LIBM_E_SINH___IEEE754_SINH_02}
 * - @llrid{LLRQ_LIBM_E_SINH___IEEE754_SINH_03}: If @p ix is at least
 *   @p{0x3e300000} and less than @p{0x3ff00000}, @p{__ieee754_sinh()} shall
 *   call @p fabs() once with @p x and @p expm1() once with the result, and
 *   return @p{h * (2.0 * t - t * t / (t + one))}, with @p t the result of
 *   @p expm1(), with @p h 0.5 if @p jx is not less than 0 and -0.5 if it is.
 *   @traced_from{HLRQ_LIBM_E_SINH___IEEE754_SINH_01}
 * - @llrid{LLRQ_LIBM_E_SINH___IEEE754_SINH_04}: If @p ix is at least
 *   @p{0x3ff00000} and less than @p{0x40360000}, @p{__ieee754_sinh()} shall
 *   call @p fabs() once with @p x and @p expm1() once with the result, and
 *   return @p{h * (t + t / (t + one))}, with @p t the result of @p expm1(),
 *   with @p h 0.5 if @p jx is not less than 0 and -0.5 if it is.
 *   @traced_from{HLRQ_LIBM_E_SINH___IEEE754_SINH_01}
 * - @llrid{LLRQ_LIBM_E_SINH___IEEE754_SINH_05}: If @p ix is at least
 *   @p{0x40360000} and less than @p{0x40862E42}, @p{__ieee754_sinh()} shall
 *   call @p fabs() once with @p x and @p{__ieee754_exp()} once with the result,
 *   and return @p h times the result of @p{__ieee754_exp()}, with @p h 0.5 if
 *   @p jx is not less than 0 and -0.5 if it is.
 *   @traced_from{HLRQ_LIBM_E_SINH___IEEE754_SINH_01}
 * - @llrid{LLRQ_LIBM_E_SINH___IEEE754_SINH_06}: If @p ix is at least
 *   @p{0x40862E42} and @p ix is less than @p{0x408633CE}, or is @p{0x408633ce}
 *   and @p lx, the low word of @p x, is not greater than
 *   @p{(uint32_t)0x8fb9f87d}, @p{__ieee754_sinh()} shall call @p fabs() once
 *   with @p x and @p{__ieee754_exp()} once with half the result, and return
 *   @p{t * w}, with @p w the result of @p{__ieee754_exp()} and @p t @p{h * w},
 *   with @p h 0.5 if @p jx is not less than 0 and -0.5 if it is.
 *   @traced_from{HLRQ_LIBM_E_SINH___IEEE754_SINH_01}
 * - @llrid{LLRQ_LIBM_E_SINH___IEEE754_SINH_07}: If @p ix is less than
 *   @p{0x7ff00000} and @p ix is greater than @p{0x408633CE}, or is
 *   @p{0x408633ce} and @p lx is greater than @p{(uint32_t)0x8fb9f87d},
 *   @p{__ieee754_sinh()} shall return @p{x * shuge}.
 *   @traced_from{HLRQ_LIBM_E_SINH___IEEE754_SINH_05}
 *
 * @design
 * 1. Use the macro @p GET_HIGH_WORD() with the arguments @p jx and @p x.
 *    @llrref{LLRQ_LIBM_E_SINH___IEEE754_SINH_01},
 *    @llrref{LLRQ_LIBM_E_SINH___IEEE754_SINH_02},
 *    @llrref{LLRQ_LIBM_E_SINH___IEEE754_SINH_03},
 *    @llrref{LLRQ_LIBM_E_SINH___IEEE754_SINH_04},
 *    @llrref{LLRQ_LIBM_E_SINH___IEEE754_SINH_05},
 *    @llrref{LLRQ_LIBM_E_SINH___IEEE754_SINH_06},
 *    @llrref{LLRQ_LIBM_E_SINH___IEEE754_SINH_07}
 * 2. Set @p ix to @p{jx & 0x7fffffff}.
 *    @llrref{LLRQ_LIBM_E_SINH___IEEE754_SINH_01},
 *    @llrref{LLRQ_LIBM_E_SINH___IEEE754_SINH_02},
 *    @llrref{LLRQ_LIBM_E_SINH___IEEE754_SINH_03},
 *    @llrref{LLRQ_LIBM_E_SINH___IEEE754_SINH_04},
 *    @llrref{LLRQ_LIBM_E_SINH___IEEE754_SINH_05},
 *    @llrref{LLRQ_LIBM_E_SINH___IEEE754_SINH_06},
 *    @llrref{LLRQ_LIBM_E_SINH___IEEE754_SINH_07}
 * 3. If @p ix is greater than or equal to @p{0x7ff00000}:
 *    @llrref{LLRQ_LIBM_E_SINH___IEEE754_SINH_01}
 *    1. Return @p{x + x}.
 * 4. Set @p h to @p{0.5}. @llrref{LLRQ_LIBM_E_SINH___IEEE754_SINH_03},
 *    @llrref{LLRQ_LIBM_E_SINH___IEEE754_SINH_04},
 *    @llrref{LLRQ_LIBM_E_SINH___IEEE754_SINH_05},
 *    @llrref{LLRQ_LIBM_E_SINH___IEEE754_SINH_06},
 *    @llrref{LLRQ_LIBM_E_SINH___IEEE754_SINH_07}
 * 5. If @p jx is less than @p 0: @llrref{LLRQ_LIBM_E_SINH___IEEE754_SINH_03},
 *    @llrref{LLRQ_LIBM_E_SINH___IEEE754_SINH_04},
 *    @llrref{LLRQ_LIBM_E_SINH___IEEE754_SINH_05},
 *    @llrref{LLRQ_LIBM_E_SINH___IEEE754_SINH_06},
 *    @llrref{LLRQ_LIBM_E_SINH___IEEE754_SINH_07}
 *    1. Set @p h to @p{-h}.
 * 6. If @p ix is less than @p{0x40360000}:
 *    @llrref{LLRQ_LIBM_E_SINH___IEEE754_SINH_02},
 *    @llrref{LLRQ_LIBM_E_SINH___IEEE754_SINH_03},
 *    @llrref{LLRQ_LIBM_E_SINH___IEEE754_SINH_04}
 *    1. If @p ix is less than @p{0x3e300000}:
 *       @llrref{LLRQ_LIBM_E_SINH___IEEE754_SINH_02}
 *       1. If @p{shuge + x} is greater than @p{one}:
 *          1. Return @p x.
 *    2. Call @p expm1() with the argument @p{fabs(x)}, and store the result in
 *       @p t. @llrref{LLRQ_LIBM_E_SINH___IEEE754_SINH_03},
 *       @llrref{LLRQ_LIBM_E_SINH___IEEE754_SINH_04}
 *    3. If @p ix is less than @p{0x3ff00000}:
 *       @llrref{LLRQ_LIBM_E_SINH___IEEE754_SINH_03}
 *       1. Return @p{h * (2.0 * t - t * t / (t + one))}.
 *    4. Return @p{h * (t + t / (t + one))}.
 *       @llrref{LLRQ_LIBM_E_SINH___IEEE754_SINH_04}
 * 7. If @p ix is less than @p{0x40862E42}:
 *    @llrref{LLRQ_LIBM_E_SINH___IEEE754_SINH_05}
 *    1. Return @p{h * __ieee754_exp(fabs(x))}.
 * 8. Use the macro @p GET_LOW_WORD() with the arguments @p lx and @p x.
 *    @llrref{LLRQ_LIBM_E_SINH___IEEE754_SINH_06},
 *    @llrref{LLRQ_LIBM_E_SINH___IEEE754_SINH_07}
 * 9. If @p ix is less than @p{0x408633CE} or (@p ix is equal to @p{0x408633ce}
 *    and @p lx is less than or equal to @p{(uint32_t)0x8fb9f87d}):
 *    @llrref{LLRQ_LIBM_E_SINH___IEEE754_SINH_06}
 *    1. Call @p{__ieee754_exp()} with the argument @p{0.5 * fabs(x)}, and store
 *       the result in @p w.
 *    2. Set @p t to @p{h * w}.
 *    3. Return @p{t * w}.
 * 10. Return @p{x * shuge}. @llrref{LLRQ_LIBM_E_SINH___IEEE754_SINH_07}
 *
 * @calls
 * - expm1()
 * - fabs()
 * - `__ieee754_exp()`
 */
double
__ieee754_sinh(double x)
{
	double t,w,h;
	int32_t ix,jx;
	uint32_t lx;

    /* High word of |x|. */
	GET_HIGH_WORD(jx,x);
	ix = jx & 0x7fffffff;

    /* x is INF or NaN */
	if(ix >= 0x7ff00000) {
	    return x + x;
	}

	h = 0.5;
	if (jx < 0) {
	    h = -h;
	}
    /* |x| in [0,22], return sign(x)*0.5*(E+E/(E+1))) */
	if (ix < 0x40360000) {		/* |x|<22 */
	    if (ix < 0x3e300000) { 		/* |x|<2**-28 */
		if(shuge + x > one) {
		    return x;/* sinh(tiny) = tiny with inexact */
		}
	    }
	    t = expm1(fabs(x));
	    if(ix < 0x3ff00000) {
		return h * (2.0 * t - t * t / (t + one));
	    }
	    return h * (t + t / (t + one));
	}

    /* |x| in [22, log(maxdouble)] return 0.5*exp(|x|) */
	if (ix < 0x40862E42) {
	    return h * __ieee754_exp(fabs(x));
	}

    /* |x| in [log(maxdouble), overflowthresold] */
	GET_LOW_WORD(lx,x);
	if (ix < 0x408633CE || ((ix == 0x408633ce) &&
	    (lx <= (uint32_t)0x8fb9f87d))) {
	    w = __ieee754_exp(0.5 * fabs(x));
	    t = h * w;
	    return t * w;
	}

    /* |x| > overflowthresold, sinh(x) overflow */
	return x * shuge;
}
