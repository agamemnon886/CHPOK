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
 * Modified by Kirill Brazhnikov, 2026-12-16: ported from FreeBSD's
 * lib/msun/src/e_asinf.c (main, 2813ca7d2514): __ieee754_asinf() has FreeBSD's
 * code (a shorter rational approximation and the last step in double; the old
 * code was up to 2.7 ulp wrong); its Doxygen header and its high and low level
 * requirements are written anew.
 * Modified by Kirill Brazhnikov, 2026-12-24: one space on each side of the
 * binary operators, also in the code that the comments quote; the bodies of if,
 * else and loops are in braces.
 * Modified by Kirill Brazhnikov, 2026-12-27: the comments use the present names
 * of the libraries.
 * The modifications are distributed under the POK licence
 * (BSD-2-Clause, see POK-LICENSE).
 */

/* e_asinf.c -- float version of e_asin.c.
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
 * @p{__ieee754_asinf()} of libm (FreeBSD msun, from fdlibm of Sun
 * Microsystems).
 */

#include <math.h>
#include "math_private.h"

static const float
one = 1.0000000000e+00, /* 0x3F800000 */
huge = 1.000e+30;

/*
 * The coefficients for the rational approximation were generated over
 *  0x1p-12f <= x <= 0.5f.  The maximum error satisfies log2(e) < -30.084.
 */
static const float
pS0 = 1.66666672e-01f, /* 0x3e2aaaab */
pS1 = -1.19510300e-01f, /* 0xbdf4c1d1 */
pS2 = 5.47002675e-03f, /* 0x3bb33de9 */
qS1 = -1.16706085e+00f, /* 0xbf956240 */
qS2 = 2.90115148e-01f; /* 0x3e9489f9 */

static const double
pio2 = 1.570796326794896558e+00;

/**
 * @funcname __ieee754_asinf
 *
 * @description
 * Computes the arc sine of @p x, in float, for @p asinf(): @p x itself for a
 * tiny @p x, a rational approximation for a magnitude below 0.5, and an
 * approximation in double through @p sqrt() of (1 - |@p x|)/2 above it.
 *
 * @params
 * @table
 * @row{x, float, [in] The argument.}
 * @endtable
 *
 * @return The arc sine of @p x, in radians, or a NaN.
 *
 * @globals
 * @table
 * @row{huge, const float, A constant of the algorithm}
 * @row{one, const float, A constant of the algorithm}
 * @row{pS0, const float, A constant of the algorithm}
 * @row{pS1, const float, A constant of the algorithm}
 * @row{pS2, const float, A constant of the algorithm}
 * @row{pio2, const double, A constant of the algorithm}
 * @row{qS1, const float, A constant of the algorithm}
 * @row{qS2, const float, A constant of the algorithm}
 * @endtable
 *
 * @locals
 * @table
 * @row{hx, int32_t, The bits of x}
 * @row{ix, int32_t, The bits of x without the sign bit}
 * @row{p, float, A temporary of the computation}
 * @row{q, float, A temporary of the computation}
 * @row{s, double, A temporary of the computation}
 * @row{t, float, A temporary of the computation}
 * @row{w, float, A temporary of the computation}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBM_E_ASINF___IEEE754_ASINF_01}: If @p x is in [-1, 1],
 *   @p{__ieee754_asinf()} shall return the arc sine of @p x, in radians, within
 *   2 ulp of the exact value when the rounding direction is to nearest.
 *   @traced_from{SRQ_LIBM_TRIG_002, SRQ_LIBM_GEN_007}
 *   @traces_to{LLRQ_LIBM_E_ASINF___IEEE754_ASINF_01,
 *     LLRQ_LIBM_E_ASINF___IEEE754_ASINF_03,
 *     LLRQ_LIBM_E_ASINF___IEEE754_ASINF_04,
 *     LLRQ_LIBM_E_ASINF___IEEE754_ASINF_05,
 *     LLRQ_LIBM_E_ASINF___IEEE754_ASINF_06}
 * - @hlrid{HLRQ_LIBM_E_ASINF___IEEE754_ASINF_02}: If @p x is +0 or -0,
 *   @p{__ieee754_asinf()} shall return @p x.
 *   @traced_from{SRQ_LIBM_TRIG_002}
 *   @traces_to{LLRQ_LIBM_E_ASINF___IEEE754_ASINF_03}
 * - @hlrid{HLRQ_LIBM_E_ASINF___IEEE754_ASINF_03}: If @p x is a number of
 *   magnitude greater than 1 or an infinity, @p{__ieee754_asinf()} shall return
 *   a NaN and raise @p{FE_INVALID}.
 *   @traced_from{SRQ_LIBM_TRIG_002}
 *   @traces_to{LLRQ_LIBM_E_ASINF___IEEE754_ASINF_02}
 * - @hlrid{HLRQ_LIBM_E_ASINF___IEEE754_ASINF_04}: If @p x is a NaN,
 *   @p{__ieee754_asinf()} shall return a NaN.
 *   @traced_from{SRQ_LIBM_TRIG_002}
 *   @traces_to{LLRQ_LIBM_E_ASINF___IEEE754_ASINF_02}
 *
 * @llr
 * - @llrid{LLRQ_LIBM_E_ASINF___IEEE754_ASINF_01}: If @p ix is @p{0x3f800000}
 *   (@p x is 1 or -1), @p{__ieee754_asinf()} shall return @p{x * pio2}.
 *   @traced_from{HLRQ_LIBM_E_ASINF___IEEE754_ASINF_01}
 * - @llrid{LLRQ_LIBM_E_ASINF___IEEE754_ASINF_02}: If @p ix is greater than
 *   @p{0x3f800000} (@p x is a number of magnitude greater than 1, an infinity
 *   or a NaN), @p{__ieee754_asinf()} shall return @p{(x - x) / (x - x)}.
 *   @traced_from{HLRQ_LIBM_E_ASINF___IEEE754_ASINF_03,
 *     HLRQ_LIBM_E_ASINF___IEEE754_ASINF_04}
 * - @llrid{LLRQ_LIBM_E_ASINF___IEEE754_ASINF_03}: If @p ix is less than
 *   @p{0x39800000} (@p{huge + x} is then greater than @p one),
 *   @p{__ieee754_asinf()} shall return @p x.
 *   @traced_from{HLRQ_LIBM_E_ASINF___IEEE754_ASINF_01,
 *     HLRQ_LIBM_E_ASINF___IEEE754_ASINF_02}
 * - @llrid{LLRQ_LIBM_E_ASINF___IEEE754_ASINF_04}: If @p ix is at least
 *   @p{0x39800000} and less than @p{0x3f000000}, @p{__ieee754_asinf()} shall
 *   return @p{x + x * w}, with @p w the quotient @p{p / q} of the polynomials
 *   @p p (of @p pS0 to @p pS2) and @p q (of @p one, @p qS1 and @p qS2) in @p t,
 *   the square of @p x.
 *   @traced_from{HLRQ_LIBM_E_ASINF___IEEE754_ASINF_01}
 * - @llrid{LLRQ_LIBM_E_ASINF___IEEE754_ASINF_05}: If @p ix is at least
 *   @p{0x3f000000} and less than @p{0x3f800000}, @p{__ieee754_asinf()} shall
 *   call @p fabsf() once with @p x and @p sqrt() once with @p t,
 *   @p{(one - fabsf(x)) * (float)0.5}, and set @p t to @p{pio2 - 2.0 * (s + s *
 *   w)}, with @p s the result and @p w the quotient of the polynomials in @p t.
 *   @traced_from{HLRQ_LIBM_E_ASINF___IEEE754_ASINF_01}
 * - @llrid{LLRQ_LIBM_E_ASINF___IEEE754_ASINF_06}: If @p ix is at least
 *   @p{0x3f000000} and less than @p{0x3f800000}, @p{__ieee754_asinf()} shall
 *   return @p t if @p hx is greater than 0, and @p{-t} if it is not.
 *   @traced_from{HLRQ_LIBM_E_ASINF___IEEE754_ASINF_01}
 *
 * @design
 * 1. Use the macro @p GET_FLOAT_WORD() with the arguments @p hx and @p x.
 *    @llrref{LLRQ_LIBM_E_ASINF___IEEE754_ASINF_01},
 *    @llrref{LLRQ_LIBM_E_ASINF___IEEE754_ASINF_02},
 *    @llrref{LLRQ_LIBM_E_ASINF___IEEE754_ASINF_03},
 *    @llrref{LLRQ_LIBM_E_ASINF___IEEE754_ASINF_04},
 *    @llrref{LLRQ_LIBM_E_ASINF___IEEE754_ASINF_05},
 *    @llrref{LLRQ_LIBM_E_ASINF___IEEE754_ASINF_06}
 * 2. Set @p ix to @p{hx & 0x7fffffff}.
 *    @llrref{LLRQ_LIBM_E_ASINF___IEEE754_ASINF_01},
 *    @llrref{LLRQ_LIBM_E_ASINF___IEEE754_ASINF_02},
 *    @llrref{LLRQ_LIBM_E_ASINF___IEEE754_ASINF_03},
 *    @llrref{LLRQ_LIBM_E_ASINF___IEEE754_ASINF_04},
 *    @llrref{LLRQ_LIBM_E_ASINF___IEEE754_ASINF_05},
 *    @llrref{LLRQ_LIBM_E_ASINF___IEEE754_ASINF_06}
 * 3. If @p ix is greater than or equal to @p{0x3f800000}:
 *    @llrref{LLRQ_LIBM_E_ASINF___IEEE754_ASINF_01},
 *    @llrref{LLRQ_LIBM_E_ASINF___IEEE754_ASINF_02}
 *    1. If @p ix is equal to @p{0x3f800000}:
 *       @llrref{LLRQ_LIBM_E_ASINF___IEEE754_ASINF_01}
 *       1. Return @p{x * pio2}.
 *    2. Return @p{(x - x) / (x - x)}.
 *       @llrref{LLRQ_LIBM_E_ASINF___IEEE754_ASINF_02}
 * 4. Otherwise, if @p ix is less than @p{0x3f000000}:
 *    @llrref{LLRQ_LIBM_E_ASINF___IEEE754_ASINF_03},
 *    @llrref{LLRQ_LIBM_E_ASINF___IEEE754_ASINF_04}
 *    1. If @p ix is less than @p{0x39800000}:
 *       @llrref{LLRQ_LIBM_E_ASINF___IEEE754_ASINF_03}
 *       1. If @p{huge + x} is greater than @p one:
 *          1. Return @p x.
 *    2. Set @p t to @p{x * x}. @llrref{LLRQ_LIBM_E_ASINF___IEEE754_ASINF_04}
 *    3. Set @p p to @p{t * (pS0 + t * (pS1 + t * pS2))}.
 *       @llrref{LLRQ_LIBM_E_ASINF___IEEE754_ASINF_04}
 *    4. Set @p q to @p{one + t * (qS1 + t * qS2)}.
 *       @llrref{LLRQ_LIBM_E_ASINF___IEEE754_ASINF_04}
 *    5. Set @p w to @p{p / q}. @llrref{LLRQ_LIBM_E_ASINF___IEEE754_ASINF_04}
 *    6. Return @p{x + x * w}. @llrref{LLRQ_LIBM_E_ASINF___IEEE754_ASINF_04}
 * 5. Call @p fabsf() with the argument @p x, and set @p w to @p one minus the
 *    result. @llrref{LLRQ_LIBM_E_ASINF___IEEE754_ASINF_05},
 *    @llrref{LLRQ_LIBM_E_ASINF___IEEE754_ASINF_06}
 * 6. Set @p t to @p{w * (float)0.5}.
 *    @llrref{LLRQ_LIBM_E_ASINF___IEEE754_ASINF_05},
 *    @llrref{LLRQ_LIBM_E_ASINF___IEEE754_ASINF_06}
 * 7. Set @p p to @p{t * (pS0 + t * (pS1 + t * pS2))}.
 *    @llrref{LLRQ_LIBM_E_ASINF___IEEE754_ASINF_05},
 *    @llrref{LLRQ_LIBM_E_ASINF___IEEE754_ASINF_06}
 * 8. Set @p q to @p{one + t * (qS1 + t * qS2)}.
 *    @llrref{LLRQ_LIBM_E_ASINF___IEEE754_ASINF_05},
 *    @llrref{LLRQ_LIBM_E_ASINF___IEEE754_ASINF_06}
 * 9. Call @p sqrt() with the argument @p t, and store the result in @p s.
 *    @llrref{LLRQ_LIBM_E_ASINF___IEEE754_ASINF_05},
 *    @llrref{LLRQ_LIBM_E_ASINF___IEEE754_ASINF_06}
 * 10. Set @p w to @p{p / q}. @llrref{LLRQ_LIBM_E_ASINF___IEEE754_ASINF_05},
 *     @llrref{LLRQ_LIBM_E_ASINF___IEEE754_ASINF_06}
 * 11. Set @p t to @p{pio2 - 2.0 * (s + s * w)}.
 *     @llrref{LLRQ_LIBM_E_ASINF___IEEE754_ASINF_05},
 *     @llrref{LLRQ_LIBM_E_ASINF___IEEE754_ASINF_06}
 * 12. If @p hx is greater than @p 0:
 *     @llrref{LLRQ_LIBM_E_ASINF___IEEE754_ASINF_06}
 *     1. Return @p t.
 * 13. Otherwise: @llrref{LLRQ_LIBM_E_ASINF___IEEE754_ASINF_06}
 *     1. Return @p{-t}.
 *
 * @calls
 * - fabsf()
 * - sqrt()
 */
float
__ieee754_asinf(float x)
{
	double s;
	float t,w,p,q;
	int32_t hx,ix;
	GET_FLOAT_WORD(hx,x);
	ix = hx & 0x7fffffff;
	if(ix >= 0x3f800000) {		/* |x| >= 1 */
	    if(ix == 0x3f800000) {		/* |x| == 1 */
		return x * pio2; /* asin(+-1) = +-pi/2 with inexact */
	    }
	    return (x - x) / (x - x);		/* asin(|x|>1) is NaN */
	} else if (ix < 0x3f000000) {	/* |x|<0.5 */
	    if(ix < 0x39800000) {		/* |x| < 2**-12 */
		if(huge + x > one) {
		    return x;/* return x with inexact if x!=0*/
		}
	    }
	    t = x * x;
	    p = t * (pS0 + t * (pS1 + t * pS2));
	    q = one + t * (qS1 + t * qS2);
	    w = p / q;
	    return x + x * w;
	}
	/* 1> |x|>= 0.5 */
	w = one - fabsf(x);
	t = w * (float)0.5;
	p = t * (pS0 + t * (pS1 + t * pS2));
	q = one + t * (qS1 + t * qS2);
	s = sqrt(t);
	w = p / q;
	t = pio2 - 2.0 * (s + s * w);
	if(hx > 0) {
	    return t;
	} else {
	    return -t;
	}
}
