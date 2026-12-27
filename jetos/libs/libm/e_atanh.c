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
 * __ieee754_atanh().
 * Modified by Kirill Brazhnikov, 2026-12-24: one space on each side of the
 * binary operators, also in the code that the comments quote; the bodies of if,
 * else and loops are in braces.
 * Modified by Kirill Brazhnikov, 2026-12-27: the comments use the present names
 * of the libraries.
 * The modifications are distributed under the POK licence
 * (BSD-2-Clause, see POK-LICENSE).
 */

/* @(#)e_atanh.c 5.1 93/09/24 */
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
 * @p{__ieee754_atanh()} of libm (fdlibm, from Sun Microsystems).
 */
/* __ieee754_atanh(x)
 * Method :
 *    1.Reduced x to positive by atanh(-x) = -atanh(x)
 *    2.For x>=0.5
 *                  1              2x                          x
 *	atanh(x) = --- * log(1 + -------) = 0.5 * log1p(2 * --------)
 *                  2             1 - x                      1 - x
 *
 * 	For x<0.5
 *	atanh(x) = 0.5*log1p(2x+2x*x/(1-x))
 *
 * Special cases:
 *	atanh(x) is NaN if |x| > 1 with signal;
 *	atanh(NaN) is that NaN with no signal;
 *	atanh(+-1) is +-INF with signal.
 *
 */

#include <math.h>
#include "math_private.h"

static const double one = 1.0, huge = 1e300;

static const double zero = 0.0;

/**
 * @funcname __ieee754_atanh
 *
 * @description
 * Computes the inverse hyperbolic tangent of x: the IEEE 754 core of atanh().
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
 * @row{huge, const double, A constant of the algorithm}
 * @row{one, const double, A constant of the algorithm}
 * @row{zero, const double, A constant of the algorithm}
 * @endtable
 *
 * @locals
 * @table
 * @row{hx, int32_t, The high word of x}
 * @row{ix, int32_t, The high word of x without the sign bit}
 * @row{lx, uint32_t, The low word of x}
 * @row{t, double, A temporary of the computation}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBM_E_ATANH___IEEE754_ATANH_01}: If the magnitude of @p x is
 *   less than 1, @p{__ieee754_atanh()} shall return the inverse hyperbolic
 *   tangent of @p x, within 2 ulp of the exact value when the rounding
 *   direction is to nearest.
 *   @traced_from{SRQ_LIBM_HYP_003, SRQ_LIBM_GEN_007}
 *   @traces_to{LLRQ_LIBM_E_ATANH___IEEE754_ATANH_03,
 *     LLRQ_LIBM_E_ATANH___IEEE754_ATANH_04,
 *     LLRQ_LIBM_E_ATANH___IEEE754_ATANH_05,
 *     LLRQ_LIBM_E_ATANH___IEEE754_ATANH_06}
 * - @hlrid{HLRQ_LIBM_E_ATANH___IEEE754_ATANH_02}: If @p x is +0 or -0,
 *   @p{__ieee754_atanh()} shall return @p x.
 *   @traced_from{SRQ_LIBM_HYP_003}
 *   @traces_to{LLRQ_LIBM_E_ATANH___IEEE754_ATANH_03}
 * - @hlrid{HLRQ_LIBM_E_ATANH___IEEE754_ATANH_03}: If @p x is 1 or -1,
 *   @p{__ieee754_atanh()} shall return @p{HUGE_VAL} with the sign of @p x and
 *   raise @p{FE_DIVBYZERO}.
 *   @traced_from{SRQ_LIBM_HYP_003}
 *   @traces_to{LLRQ_LIBM_E_ATANH___IEEE754_ATANH_02}
 * - @hlrid{HLRQ_LIBM_E_ATANH___IEEE754_ATANH_04}: If @p x is a number of
 *   magnitude greater than 1 or an infinity, @p{__ieee754_atanh()} shall return
 *   a NaN and raise @p{FE_INVALID}.
 *   @traced_from{SRQ_LIBM_HYP_003}
 *   @traces_to{LLRQ_LIBM_E_ATANH___IEEE754_ATANH_01}
 * - @hlrid{HLRQ_LIBM_E_ATANH___IEEE754_ATANH_05}: If @p x is a NaN,
 *   @p{__ieee754_atanh()} shall return a NaN.
 *   @traced_from{SRQ_LIBM_HYP_003}
 *   @traces_to{LLRQ_LIBM_E_ATANH___IEEE754_ATANH_01}
 *
 * @llr
 * - @llrid{LLRQ_LIBM_E_ATANH___IEEE754_ATANH_01}: If @p{(ix | ((lx | (-lx)) >>
 *   31))} is greater than @p{0x3ff00000} (@p x is a number of magnitude greater
 *   than 1, an infinity or a NaN; @p ix is the high word of @p x without its
 *   sign bit), @p{__ieee754_atanh()} shall return @p{(x - x) / (x - x)}.
 *   @traced_from{HLRQ_LIBM_E_ATANH___IEEE754_ATANH_04,
 *     HLRQ_LIBM_E_ATANH___IEEE754_ATANH_05}
 * - @llrid{LLRQ_LIBM_E_ATANH___IEEE754_ATANH_02}: If @p{(ix | ((lx | (-lx)) >>
 *   31))} is not greater than @p{0x3ff00000} and @p ix is @p{0x3ff00000} (@p x
 *   is 1 or -1), @p{__ieee754_atanh()} shall return @p{x / zero}.
 *   @traced_from{HLRQ_LIBM_E_ATANH___IEEE754_ATANH_03}
 * - @llrid{LLRQ_LIBM_E_ATANH___IEEE754_ATANH_03}: If @p ix is less than
 *   @p{0x3e300000} and @p{(huge + x)} is greater than @p zero,
 *   @p{__ieee754_atanh()} shall return @p x.
 *   @traced_from{HLRQ_LIBM_E_ATANH___IEEE754_ATANH_01,
 *     HLRQ_LIBM_E_ATANH___IEEE754_ATANH_02}
 * - @llrid{LLRQ_LIBM_E_ATANH___IEEE754_ATANH_04}: If @p ix is at least
 *   @p{0x3e300000} and less than @p{0x3fe00000}, @p{__ieee754_atanh()} shall
 *   call @p log1p() once with @p{t + t * x / (one - x)}, with @p x its
 *   magnitude and @p t @p{x + x}, and set @p t to half the result.
 *   @traced_from{HLRQ_LIBM_E_ATANH___IEEE754_ATANH_01}
 * - @llrid{LLRQ_LIBM_E_ATANH___IEEE754_ATANH_05}: If @p ix is at least
 *   @p{0x3fe00000} and less than @p{0x3ff00000}, @p{__ieee754_atanh()} shall
 *   call @p log1p() once with @p{(x + x) / (one - x)}, with @p x its magnitude,
 *   and set @p t to half the result.
 *   @traced_from{HLRQ_LIBM_E_ATANH___IEEE754_ATANH_01}
 * - @llrid{LLRQ_LIBM_E_ATANH___IEEE754_ATANH_06}: If @p ix is at least
 *   @p{0x3e300000} and less than @p{0x3ff00000}, @p{__ieee754_atanh()} shall
 *   return @p t if @p hx is not less than 0, and @p{-t} if it is.
 *   @traced_from{HLRQ_LIBM_E_ATANH___IEEE754_ATANH_01}
 *
 * @design
 * 1. Use the macro @p EXTRACT_WORDS() with the arguments @p hx, @p lx and @p x.
 *    @llrref{LLRQ_LIBM_E_ATANH___IEEE754_ATANH_01},
 *    @llrref{LLRQ_LIBM_E_ATANH___IEEE754_ATANH_02},
 *    @llrref{LLRQ_LIBM_E_ATANH___IEEE754_ATANH_03},
 *    @llrref{LLRQ_LIBM_E_ATANH___IEEE754_ATANH_04},
 *    @llrref{LLRQ_LIBM_E_ATANH___IEEE754_ATANH_05},
 *    @llrref{LLRQ_LIBM_E_ATANH___IEEE754_ATANH_06}
 * 2. Set @p ix to @p{hx & 0x7fffffff}.
 *    @llrref{LLRQ_LIBM_E_ATANH___IEEE754_ATANH_01},
 *    @llrref{LLRQ_LIBM_E_ATANH___IEEE754_ATANH_02},
 *    @llrref{LLRQ_LIBM_E_ATANH___IEEE754_ATANH_03},
 *    @llrref{LLRQ_LIBM_E_ATANH___IEEE754_ATANH_04},
 *    @llrref{LLRQ_LIBM_E_ATANH___IEEE754_ATANH_05},
 *    @llrref{LLRQ_LIBM_E_ATANH___IEEE754_ATANH_06}
 * 3. If @p{(ix | ((lx | (-lx)) >> 31))} is greater than @p{0x3ff00000}:
 *    @llrref{LLRQ_LIBM_E_ATANH___IEEE754_ATANH_01}
 *    1. Return @p{(x - x) / (x - x)}.
 * 4. If @p ix is equal to @p{0x3ff00000}:
 *    @llrref{LLRQ_LIBM_E_ATANH___IEEE754_ATANH_02}
 *    1. Return @p{x / zero}.
 * 5. If @p ix is less than @p{0x3e300000} and @p{(huge + x)} is greater than
 *    @p{zero}: @llrref{LLRQ_LIBM_E_ATANH___IEEE754_ATANH_03}
 *    1. Return @p x.
 * 6. Use the macro @p SET_HIGH_WORD() with the arguments @p x and @p ix.
 *    @llrref{LLRQ_LIBM_E_ATANH___IEEE754_ATANH_04},
 *    @llrref{LLRQ_LIBM_E_ATANH___IEEE754_ATANH_05}
 * 7. If @p ix is less than @p{0x3fe00000}:
 *    @llrref{LLRQ_LIBM_E_ATANH___IEEE754_ATANH_04}
 *    1. Set @p t to @p{x + x}.
 *    2. Set @p t to @p{0.5 * log1p(t + t * x / (one - x))}.
 * 8. Otherwise: @llrref{LLRQ_LIBM_E_ATANH___IEEE754_ATANH_05}
 *    1. Set @p t to @p{0.5 * log1p((x + x) / (one - x))}.
 * 9. If @p hx is greater than or equal to @p 0:
 *    @llrref{LLRQ_LIBM_E_ATANH___IEEE754_ATANH_06}
 *    1. Return @p t.
 * 10. Otherwise: @llrref{LLRQ_LIBM_E_ATANH___IEEE754_ATANH_06}
 *     1. Return @p{-t}.
 *
 * @calls
 * - log1p()
 */
double
__ieee754_atanh(double x)
{
	double t;
	int32_t hx,ix;
	uint32_t lx;
	EXTRACT_WORDS(hx,lx,x);
	ix = hx & 0x7fffffff;
	if ((ix | ((lx | (-lx)) >> 31)) > 0x3ff00000) { /* |x|>1 */
	    return (x - x) / (x - x);
	}
	if(ix == 0x3ff00000) {
	    return x / zero;
	}
	if(ix < 0x3e300000 && (huge + x) > zero) {
	    return x;	/* x<2**-28 */
	}
	SET_HIGH_WORD(x,ix);
	if(ix < 0x3fe00000) {		/* x < 0.5 */
	    t = x + x;
	    t = 0.5 * log1p(t + t * x / (one - x));
	} else {
	    t = 0.5 * log1p((x + x) / (one - x));
	}
	if(hx >= 0) {
	    return t;
	} else {
	    return -t;
	}
}
