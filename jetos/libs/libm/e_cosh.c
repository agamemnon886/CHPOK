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
 * __ieee754_cosh().
 * Modified by Kirill Brazhnikov, 2026-12-24: one space on each side of the
 * binary operators, also in the code that the comments quote; the bodies of if,
 * else and loops are in braces.
 * Modified by Kirill Brazhnikov, 2026-12-27: the comments use the present names
 * of the libraries.
 * The modifications are distributed under the POK licence
 * (BSD-2-Clause, see POK-LICENSE).
 */

/* @(#)e_cosh.c 5.1 93/09/24 */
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
 * @p{__ieee754_cosh()} of libm (fdlibm, from Sun Microsystems).
 */
/* __ieee754_cosh(x)
 * Method :
 * mathematically cosh(x) if defined to be (exp(x)+exp(-x))/2
 *	1. Replace x by |x| (cosh(x) = cosh(-x)).
 *	2.
 *		                                        [ exp(x) - 1 ]^2
 *	    0        <= x <= ln2/2  :  cosh(x) := 1 + -------------------
 *			       			           2*exp(x)
 *
 *		                                  exp(x) +  1/exp(x)
 *	    ln2/2    <= x <= 22     :  cosh(x) := -------------------
 *			       			          2
 *	    22       <= x <= lnovft :  cosh(x) := exp(x)/2
 *	    lnovft   <= x <= ln2ovft:  cosh(x) := exp(x/2)/2 * exp(x/2)
 *	    ln2ovft  <  x	    :  cosh(x) := huge*huge (overflow)
 *
 * Special cases:
 *	cosh(x) is |x| if x is +INF, -INF, or NaN.
 *	only cosh(0)=1 is exact for finite x.
 */

#include "math_private.h"
#include <math.h>

static const double one = 1.0, half = 0.5, huge = 1.0e300;

/**
 * @funcname __ieee754_cosh
 *
 * @description
 * Computes the hyperbolic cosine of x: the IEEE 754 core of cosh().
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
 * @row{half, const double, A constant of the algorithm}
 * @row{huge, const double, A constant of the algorithm}
 * @row{one, const double, A constant of the algorithm}
 * @endtable
 *
 * @locals
 * @table
 * @row{ix, int32_t, The high word of x}
 * @row{lx, uint32_t, The low word of x}
 * @row{t, double, A temporary of the computation}
 * @row{w, double, A temporary of the computation}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBM_E_COSH___IEEE754_COSH_01}: If @p x is finite and the
 *   magnitude of the hyperbolic cosine of @p x is not greater than the largest
 *   finite double, @p{__ieee754_cosh()} shall return the hyperbolic cosine of
 *   @p x, within 2 ulp of the exact value when the rounding direction is to
 *   nearest.
 *   @traced_from{SRQ_LIBM_HYP_004, SRQ_LIBM_GEN_007}
 *   @traces_to{LLRQ_LIBM_E_COSH___IEEE754_COSH_02,
 *     LLRQ_LIBM_E_COSH___IEEE754_COSH_03, LLRQ_LIBM_E_COSH___IEEE754_COSH_04,
 *     LLRQ_LIBM_E_COSH___IEEE754_COSH_05, LLRQ_LIBM_E_COSH___IEEE754_COSH_06}
 * - @hlrid{HLRQ_LIBM_E_COSH___IEEE754_COSH_02}: If @p x is +0 or -0,
 *   @p{__ieee754_cosh()} shall return 1.
 *   @traced_from{SRQ_LIBM_HYP_004}
 *   @traces_to{LLRQ_LIBM_E_COSH___IEEE754_COSH_02}
 * - @hlrid{HLRQ_LIBM_E_COSH___IEEE754_COSH_03}: If @p x is an infinity,
 *   @p{__ieee754_cosh()} shall return +infinity.
 *   @traced_from{SRQ_LIBM_HYP_004}
 *   @traces_to{LLRQ_LIBM_E_COSH___IEEE754_COSH_01}
 * - @hlrid{HLRQ_LIBM_E_COSH___IEEE754_COSH_04}: If @p x is a NaN,
 *   @p{__ieee754_cosh()} shall return a NaN.
 *   @traced_from{SRQ_LIBM_HYP_004}
 *   @traces_to{LLRQ_LIBM_E_COSH___IEEE754_COSH_01}
 * - @hlrid{HLRQ_LIBM_E_COSH___IEEE754_COSH_05}: If @p x is finite and the
 *   magnitude of the hyperbolic cosine of @p x is greater than the largest
 *   finite double, @p{__ieee754_cosh()} shall return @p{HUGE_VAL}, positive,
 *   and raise @p{FE_OVERFLOW}, when the rounding direction is to nearest.
 *   @traced_from{SRQ_LIBM_HYP_004}
 *   @traces_to{LLRQ_LIBM_E_COSH___IEEE754_COSH_07}
 *
 * @llr
 * - @llrid{LLRQ_LIBM_E_COSH___IEEE754_COSH_01}: If @p ix, the high word of @p x
 *   without its sign bit, is at least @p{0x7ff00000} (@p x is an infinity or a
 *   NaN), @p{__ieee754_cosh()} shall return @p{x * x}.
 *   @traced_from{HLRQ_LIBM_E_COSH___IEEE754_COSH_03,
 *     HLRQ_LIBM_E_COSH___IEEE754_COSH_04}
 * - @llrid{LLRQ_LIBM_E_COSH___IEEE754_COSH_02}: If @p ix is less than
 *   @p{0x3c800000}, @p{__ieee754_cosh()} shall call @p fabs() once with @p x
 *   and @p expm1() once with the result, and return @p{one + t}, with @p t the
 *   result of @p expm1().
 *   @traced_from{HLRQ_LIBM_E_COSH___IEEE754_COSH_01,
 *     HLRQ_LIBM_E_COSH___IEEE754_COSH_02}
 * - @llrid{LLRQ_LIBM_E_COSH___IEEE754_COSH_03}: If @p ix is at least
 *   @p{0x3c800000} and less than @p{0x3fd62e43}, @p{__ieee754_cosh()} shall
 *   call @p fabs() once with @p x and @p expm1() once with the result, and
 *   return @p{one + (t * t) / (w + w)}, with @p t the result of @p expm1() and
 *   @p w @p{one + t}.
 *   @traced_from{HLRQ_LIBM_E_COSH___IEEE754_COSH_01}
 * - @llrid{LLRQ_LIBM_E_COSH___IEEE754_COSH_04}: If @p ix is at least
 *   @p{0x3fd62e43} and less than @p{0x40360000}, @p{__ieee754_cosh()} shall
 *   call @p fabs() once with @p x and @p{__ieee754_exp()} once with the result,
 *   and return @p{half * t + half / t}, with @p t the result of
 *   @p{__ieee754_exp()}.
 *   @traced_from{HLRQ_LIBM_E_COSH___IEEE754_COSH_01}
 * - @llrid{LLRQ_LIBM_E_COSH___IEEE754_COSH_05}: If @p ix is at least
 *   @p{0x40360000} and less than @p{0x40862E42}, @p{__ieee754_cosh()} shall
 *   call @p fabs() once with @p x and @p{__ieee754_exp()} once with the result,
 *   and return @p half times the result of @p{__ieee754_exp()}.
 *   @traced_from{HLRQ_LIBM_E_COSH___IEEE754_COSH_01}
 * - @llrid{LLRQ_LIBM_E_COSH___IEEE754_COSH_06}: If @p ix is at least
 *   @p{0x40862E42} and @p ix is less than @p{0x408633CE}, or is @p{0x408633ce}
 *   and @p lx, the low word of @p x, is not greater than
 *   @p{(uint32_t)0x8fb9f87d}, @p{__ieee754_cosh()} shall call @p fabs() once
 *   with @p x and @p{__ieee754_exp()} once with @p half times the result, and
 *   return @p{t * w}, with @p w the result of @p{__ieee754_exp()} and @p t
 *   @p{half * w}.
 *   @traced_from{HLRQ_LIBM_E_COSH___IEEE754_COSH_01}
 * - @llrid{LLRQ_LIBM_E_COSH___IEEE754_COSH_07}: If @p ix is less than
 *   @p{0x7ff00000} and @p ix is greater than @p{0x408633CE}, or is
 *   @p{0x408633ce} and @p lx is greater than @p{(uint32_t)0x8fb9f87d},
 *   @p{__ieee754_cosh()} shall return @p{huge * huge}.
 *   @traced_from{HLRQ_LIBM_E_COSH___IEEE754_COSH_05}
 *
 * @design
 * 1. Use the macro @p GET_HIGH_WORD() with the arguments @p ix and @p x.
 *    @llrref{LLRQ_LIBM_E_COSH___IEEE754_COSH_01},
 *    @llrref{LLRQ_LIBM_E_COSH___IEEE754_COSH_02},
 *    @llrref{LLRQ_LIBM_E_COSH___IEEE754_COSH_03},
 *    @llrref{LLRQ_LIBM_E_COSH___IEEE754_COSH_04},
 *    @llrref{LLRQ_LIBM_E_COSH___IEEE754_COSH_05},
 *    @llrref{LLRQ_LIBM_E_COSH___IEEE754_COSH_06},
 *    @llrref{LLRQ_LIBM_E_COSH___IEEE754_COSH_07}
 * 2. Keep only the bits @p{0x7fffffff} of @p ix.
 *    @llrref{LLRQ_LIBM_E_COSH___IEEE754_COSH_01},
 *    @llrref{LLRQ_LIBM_E_COSH___IEEE754_COSH_02},
 *    @llrref{LLRQ_LIBM_E_COSH___IEEE754_COSH_03},
 *    @llrref{LLRQ_LIBM_E_COSH___IEEE754_COSH_04},
 *    @llrref{LLRQ_LIBM_E_COSH___IEEE754_COSH_05},
 *    @llrref{LLRQ_LIBM_E_COSH___IEEE754_COSH_06},
 *    @llrref{LLRQ_LIBM_E_COSH___IEEE754_COSH_07}
 * 3. If @p ix is greater than or equal to @p{0x7ff00000}:
 *    @llrref{LLRQ_LIBM_E_COSH___IEEE754_COSH_01}
 *    1. Return @p{x * x}.
 * 4. If @p ix is less than @p{0x3fd62e43}:
 *    @llrref{LLRQ_LIBM_E_COSH___IEEE754_COSH_02},
 *    @llrref{LLRQ_LIBM_E_COSH___IEEE754_COSH_03}
 *    1. Call @p expm1() with the argument @p{fabs(x)}, and store the result in
 *       @p t.
 *    2. Set @p w to @p{one + t}.
 *    3. If @p ix is less than @p{0x3c800000}:
 *       @llrref{LLRQ_LIBM_E_COSH___IEEE754_COSH_02}
 *       1. Return @p w.
 *    4. Return @p{one + (t * t) / (w + w)}.
 *       @llrref{LLRQ_LIBM_E_COSH___IEEE754_COSH_03}
 * 5. If @p ix is less than @p{0x40360000}:
 *    @llrref{LLRQ_LIBM_E_COSH___IEEE754_COSH_04}
 *    1. Call @p{__ieee754_exp()} with the argument @p{fabs(x)}, and store the
 *       result in @p t.
 *    2. Return @p{half * t + half / t}.
 * 6. If @p ix is less than @p{0x40862E42}:
 *    @llrref{LLRQ_LIBM_E_COSH___IEEE754_COSH_05}
 *    1. Return @p{half * __ieee754_exp(fabs(x))}.
 * 7. Use the macro @p GET_LOW_WORD() with the arguments @p lx and @p x.
 *    @llrref{LLRQ_LIBM_E_COSH___IEEE754_COSH_06},
 *    @llrref{LLRQ_LIBM_E_COSH___IEEE754_COSH_07}
 * 8. If @p ix is less than @p{0x408633CE} or (@p ix is equal to @p{0x408633ce}
 *    and @p lx is less than or equal to @p{(uint32_t)0x8fb9f87d}):
 *    @llrref{LLRQ_LIBM_E_COSH___IEEE754_COSH_06}
 *    1. Call @p{__ieee754_exp()} with the argument @p{half * fabs(x)}, and
 *       store the result in @p w.
 *    2. Set @p t to @p{half * w}.
 *    3. Return @p{t * w}.
 * 9. Return @p{huge * huge}. @llrref{LLRQ_LIBM_E_COSH___IEEE754_COSH_07}
 *
 * @calls
 * - expm1()
 * - fabs()
 * - `__ieee754_exp()`
 */
double
__ieee754_cosh(double x)
{
	double t,w;
	int32_t ix;
	uint32_t lx;

    /* High word of |x|. */
	GET_HIGH_WORD(ix,x);
	ix &= 0x7fffffff;

    /* x is INF or NaN */
	if(ix >= 0x7ff00000) {
	    return x * x;
	}

    /* |x| in [0,0.5*ln2], return 1+expm1(|x|)^2/(2*exp(|x|)) */
	if(ix < 0x3fd62e43) {
	    t = expm1(fabs(x));
	    w = one + t;
	    if (ix < 0x3c800000) {
		return w;	/* cosh(tiny) = 1 */
	    }
	    return one + (t * t) / (w + w);
	}

    /* |x| in [0.5*ln2,22], return (exp(|x|)+1/exp(|x|)/2; */
	if (ix < 0x40360000) {
		t = __ieee754_exp(fabs(x));
		return half * t + half / t;
	}

    /* |x| in [22, log(maxdouble)] return half*exp(|x|) */
	if (ix < 0x40862E42) {
	    return half * __ieee754_exp(fabs(x));
	}

    /* |x| in [log(maxdouble), overflowthresold] */
	GET_LOW_WORD(lx,x);
	if (ix < 0x408633CE ||
	      ((ix == 0x408633ce) && (lx <= (uint32_t)0x8fb9f87d))) {
	    w = __ieee754_exp(half * fabs(x));
	    t = half * w;
	    return t * w;
	}

    /* |x| > overflowthresold, cosh(x) overflow */
	return huge * huge;
}
