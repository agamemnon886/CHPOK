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
 * __ieee754_acos().
 * Modified by Kirill Brazhnikov, 2026-12-24: one space on each side of the
 * binary operators, also in the code that the comments quote; the bodies of if,
 * else and loops are in braces.
 * Modified by Kirill Brazhnikov, 2026-12-27: the comments use the present names
 * of the libraries.
 * The modifications are distributed under the POK licence
 * (BSD-2-Clause, see POK-LICENSE).
 */

/* @(#)e_acos.c 5.1 93/09/24 */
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
 * @p{__ieee754_acos()} of libm (fdlibm, from Sun Microsystems).
 */

/* __ieee754_acos(x)
 * Method :
 *	acos(x)  = pi/2 - asin(x)
 *	acos(-x) = pi/2 + asin(x)
 * For |x|<=0.5
 *	acos(x) = pi/2 - (x + x*x^2*R(x^2))	(see asin.c)
 * For x>0.5
 * 	acos(x) = pi/2 - (pi/2 - 2asin(sqrt((1-x)/2)))
 *		= 2asin(sqrt((1-x)/2))
 *		= 2s + 2s*z*R(z) 	...z=(1-x)/2, s=sqrt(z)
 *		= 2f + (2c + 2s*z*R(z))
 *     where f=hi part of s, and c = (z-f*f)/(s+f) is the correction term
 *     for f so that f+c ~ sqrt(z).
 * For x<-0.5
 *	acos(x) = pi - 2asin(sqrt((1-|x|)/2))
 *		= pi - 0.5*(s+s*z*R(z)), where z=(1-|x|)/2,s=sqrt(z)
 *
 * Special cases:
 *	if x is NaN, return x itself;
 *	if |x|>1, return NaN with invalid signal.
 *
 * Function needed: __ieee754_sqrt
 */

#include "math_private.h"

static const double
one = 1.00000000000000000000e+00, /* 0x3FF00000, 0x00000000 */
pi = 3.14159265358979311600e+00, /* 0x400921FB, 0x54442D18 */
pio2_hi = 1.57079632679489655800e+00, /* 0x3FF921FB, 0x54442D18 */
pio2_lo = 6.12323399573676603587e-17, /* 0x3C91A626, 0x33145C07 */
pS0 = 1.66666666666666657415e-01, /* 0x3FC55555, 0x55555555 */
pS1 = -3.25565818622400915405e-01, /* 0xBFD4D612, 0x03EB6F7D */
pS2 = 2.01212532134862925881e-01, /* 0x3FC9C155, 0x0E884455 */
pS3 = -4.00555345006794114027e-02, /* 0xBFA48228, 0xB5688F3B */
pS4 = 7.91534994289814532176e-04, /* 0x3F49EFE0, 0x7501B288 */
pS5 = 3.47933107596021167570e-05, /* 0x3F023DE1, 0x0DFDF709 */
qS1 = -2.40339491173441421878e+00, /* 0xC0033A27, 0x1C8A2D4B */
qS2 = 2.02094576023350569471e+00, /* 0x40002AE5, 0x9C598AC8 */
qS3 = -6.88283971605453293030e-01, /* 0xBFE6066C, 0x1B8D0159 */
qS4 = 7.70381505559019352791e-02; /* 0x3FB3B8C5, 0xB12E9282 */

/**
 * @funcname __ieee754_acos
 *
 * @description
 * Computes the arc cosine of x: the IEEE 754 core of acos().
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
 * @row{pS0, const double, A constant of the algorithm}
 * @row{pS1, const double, A constant of the algorithm}
 * @row{pS2, const double, A constant of the algorithm}
 * @row{pS3, const double, A constant of the algorithm}
 * @row{pS4, const double, A constant of the algorithm}
 * @row{pS5, const double, A constant of the algorithm}
 * @row{pi, const double, A constant of the algorithm}
 * @row{pio2_hi, const double, A constant of the algorithm}
 * @row{pio2_lo, const double, A constant of the algorithm}
 * @row{qS1, const double, A constant of the algorithm}
 * @row{qS2, const double, A constant of the algorithm}
 * @row{qS3, const double, A constant of the algorithm}
 * @row{qS4, const double, A constant of the algorithm}
 * @endtable
 *
 * @locals
 * @table
 * @row{c, double, A temporary of the computation}
 * @row{df, double, A temporary of the computation}
 * @row{hx, int32_t, The high word of x}
 * @row{ix, int32_t, The high word of x without the sign bit}
 * @row{lx, uint32_t, The low word of x}
 * @row{p, double, A temporary of the computation}
 * @row{q, double, A temporary of the computation}
 * @row{r, double, A temporary of the computation}
 * @row{s, double, A temporary of the computation}
 * @row{w, double, A temporary of the computation}
 * @row{z, double, A temporary of the computation}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBM_E_ACOS___IEEE754_ACOS_01}: If @p x is in [-1, 1],
 *   @p{__ieee754_acos()} shall return the arc cosine of @p x, in radians,
 *   within 2 ulp of the exact value when the rounding direction is to nearest.
 *   @traced_from{SRQ_LIBM_TRIG_001, SRQ_LIBM_GEN_007}
 *   @traces_to{LLRQ_LIBM_E_ACOS___IEEE754_ACOS_01,
 *     LLRQ_LIBM_E_ACOS___IEEE754_ACOS_02, LLRQ_LIBM_E_ACOS___IEEE754_ACOS_04,
 *     LLRQ_LIBM_E_ACOS___IEEE754_ACOS_05, LLRQ_LIBM_E_ACOS___IEEE754_ACOS_06,
 *     LLRQ_LIBM_E_ACOS___IEEE754_ACOS_07}
 * - @hlrid{HLRQ_LIBM_E_ACOS___IEEE754_ACOS_02}: If @p x is 1,
 *   @p{__ieee754_acos()} shall return +0.
 *   @traced_from{SRQ_LIBM_TRIG_001}
 *   @traces_to{LLRQ_LIBM_E_ACOS___IEEE754_ACOS_01}
 * - @hlrid{HLRQ_LIBM_E_ACOS___IEEE754_ACOS_03}: If @p x is a number of
 *   magnitude greater than 1 or an infinity, @p{__ieee754_acos()} shall return
 *   a NaN and raise @p{FE_INVALID}.
 *   @traced_from{SRQ_LIBM_TRIG_001}
 *   @traces_to{LLRQ_LIBM_E_ACOS___IEEE754_ACOS_03}
 * - @hlrid{HLRQ_LIBM_E_ACOS___IEEE754_ACOS_04}: If @p x is a NaN,
 *   @p{__ieee754_acos()} shall return a NaN.
 *   @traced_from{SRQ_LIBM_TRIG_001}
 *   @traces_to{LLRQ_LIBM_E_ACOS___IEEE754_ACOS_03}
 *
 * @llr
 * - @llrid{LLRQ_LIBM_E_ACOS___IEEE754_ACOS_01}: If @p ix is at least
 *   @p{0x3ff00000} and @p{((ix - 0x3ff00000) | lx)} is 0 (@p x is 1 or -1) and
 *   @p hx is greater than 0, @p{__ieee754_acos()} shall return 0.
 *   @traced_from{HLRQ_LIBM_E_ACOS___IEEE754_ACOS_01,
 *     HLRQ_LIBM_E_ACOS___IEEE754_ACOS_02}
 * - @llrid{LLRQ_LIBM_E_ACOS___IEEE754_ACOS_02}: If @p ix is at least
 *   @p{0x3ff00000} and @p{((ix - 0x3ff00000) | lx)} is 0 and @p hx is not
 *   greater than 0, @p{__ieee754_acos()} shall return @p{pi + 2.0 * pio2_lo}.
 *   @traced_from{HLRQ_LIBM_E_ACOS___IEEE754_ACOS_01}
 * - @llrid{LLRQ_LIBM_E_ACOS___IEEE754_ACOS_03}: If @p ix is at least
 *   @p{0x3ff00000} and @p{((ix - 0x3ff00000) | lx)} is not 0 (@p x is a number
 *   of magnitude greater than 1, an infinity or a NaN), @p{__ieee754_acos()}
 *   shall return @p{(x - x) / (x - x)}.
 *   @traced_from{HLRQ_LIBM_E_ACOS___IEEE754_ACOS_03,
 *     HLRQ_LIBM_E_ACOS___IEEE754_ACOS_04}
 * - @llrid{LLRQ_LIBM_E_ACOS___IEEE754_ACOS_04}: If @p ix is not greater than
 *   @p{0x3c600000}, @p{__ieee754_acos()} shall return @p{pio2_hi + pio2_lo}.
 *   @traced_from{HLRQ_LIBM_E_ACOS___IEEE754_ACOS_01}
 * - @llrid{LLRQ_LIBM_E_ACOS___IEEE754_ACOS_05}: If @p ix is greater than
 *   @p{0x3c600000} and less than @p{0x3fe00000}, @p{__ieee754_acos()} shall
 *   return @p{pio2_hi - (x - (pio2_lo - x * r))}, with @p r the quotient @p{p /
 *   q} of the polynomials @p p (of @p pS0 to @p pS5) and @p q (of @p one and
 *   @p qS1 to @p qS4) in @p z, the square of @p x.
 *   @traced_from{HLRQ_LIBM_E_ACOS___IEEE754_ACOS_01}
 * - @llrid{LLRQ_LIBM_E_ACOS___IEEE754_ACOS_06}: If @p ix is at least
 *   @p{0x3fe00000}, @p x is less than 1 in magnitude and @p hx is less than 0,
 *   @p{__ieee754_acos()} shall call @p{__ieee754_sqrt()} once with @p z,
 *   @p{(one + x) * 0.5}, and return @p{pi - 2.0 * (s + w)}, with @p s the
 *   result and @p w @p{r * s - pio2_lo}, @p r the quotient of the polynomials
 *   in @p z.
 *   @traced_from{HLRQ_LIBM_E_ACOS___IEEE754_ACOS_01}
 * - @llrid{LLRQ_LIBM_E_ACOS___IEEE754_ACOS_07}: If @p ix is at least
 *   @p{0x3fe00000}, @p x is less than 1 in magnitude and @p hx is not less than
 *   0, @p{__ieee754_acos()} shall call @p{__ieee754_sqrt()} once with @p z,
 *   @p{(one - x) * 0.5}, and return @p{2.0 * (df + w)}, with @p s the result,
 *   @p df, @p s with its low word set to 0, @p c @p{(z - df * df) / (s + df)}
 *   and @p w @p{r * s + c}, @p r the quotient of the polynomials in @p z.
 *   @traced_from{HLRQ_LIBM_E_ACOS___IEEE754_ACOS_01}
 *
 * @design
 * 1. Use the macro @p GET_HIGH_WORD() with the arguments @p hx and @p x.
 *    @llrref{LLRQ_LIBM_E_ACOS___IEEE754_ACOS_01},
 *    @llrref{LLRQ_LIBM_E_ACOS___IEEE754_ACOS_02},
 *    @llrref{LLRQ_LIBM_E_ACOS___IEEE754_ACOS_03},
 *    @llrref{LLRQ_LIBM_E_ACOS___IEEE754_ACOS_04},
 *    @llrref{LLRQ_LIBM_E_ACOS___IEEE754_ACOS_05},
 *    @llrref{LLRQ_LIBM_E_ACOS___IEEE754_ACOS_06},
 *    @llrref{LLRQ_LIBM_E_ACOS___IEEE754_ACOS_07}
 * 2. Set @p ix to @p{hx & 0x7fffffff}.
 *    @llrref{LLRQ_LIBM_E_ACOS___IEEE754_ACOS_01},
 *    @llrref{LLRQ_LIBM_E_ACOS___IEEE754_ACOS_02},
 *    @llrref{LLRQ_LIBM_E_ACOS___IEEE754_ACOS_03},
 *    @llrref{LLRQ_LIBM_E_ACOS___IEEE754_ACOS_04},
 *    @llrref{LLRQ_LIBM_E_ACOS___IEEE754_ACOS_05},
 *    @llrref{LLRQ_LIBM_E_ACOS___IEEE754_ACOS_06},
 *    @llrref{LLRQ_LIBM_E_ACOS___IEEE754_ACOS_07}
 * 3. If @p ix is greater than or equal to @p{0x3ff00000}:
 *    @llrref{LLRQ_LIBM_E_ACOS___IEEE754_ACOS_01},
 *    @llrref{LLRQ_LIBM_E_ACOS___IEEE754_ACOS_02},
 *    @llrref{LLRQ_LIBM_E_ACOS___IEEE754_ACOS_03}
 *    1. Use the macro @p GET_LOW_WORD() with the arguments @p lx and @p x.
 *    2. If @p{((ix - 0x3ff00000) | lx)} is equal to @p 0:
 *       1. If @p hx is greater than @p 0:
 *          @llrref{LLRQ_LIBM_E_ACOS___IEEE754_ACOS_01}
 *          1. Return @p{0.0}.
 *       2. Otherwise: @llrref{LLRQ_LIBM_E_ACOS___IEEE754_ACOS_02}
 *          1. Return @p{pi + 2.0 * pio2_lo}.
 *    3. Return @p{(x - x) / (x - x)}.
 *       @llrref{LLRQ_LIBM_E_ACOS___IEEE754_ACOS_03}
 * 4. If @p ix is less than @p{0x3fe00000}:
 *    @llrref{LLRQ_LIBM_E_ACOS___IEEE754_ACOS_04},
 *    @llrref{LLRQ_LIBM_E_ACOS___IEEE754_ACOS_05}
 *    1. If @p ix is less than or equal to @p{0x3c600000}:
 *       @llrref{LLRQ_LIBM_E_ACOS___IEEE754_ACOS_04}
 *       1. Return @p{pio2_hi + pio2_lo}.
 *    2. Set @p z to @p{x * x}. @llrref{LLRQ_LIBM_E_ACOS___IEEE754_ACOS_05}
 *    3. Set @p p to @p{z * (pS0 + z * (pS1 + z * (pS2 + z * (pS3 + z * (pS4 +
 *       z * pS5)))))}.
 *    4. Set @p q to @p{one + z * (qS1 + z * (qS2 + z * (qS3 + z * qS4)))}.
 *    5. Set @p r to @p{p / q}.
 *    6. Return @p{pio2_hi - (x - (pio2_lo - x * r))}.
 * 5. Otherwise, if @p hx is less than @p 0:
 *    @llrref{LLRQ_LIBM_E_ACOS___IEEE754_ACOS_06}
 *    1. Set @p z to @p{(one + x) * 0.5}.
 *    2. Set @p p to @p{z * (pS0 + z * (pS1 + z * (pS2 + z * (pS3 + z * (pS4 +
 *       z * pS5)))))}.
 *    3. Set @p q to @p{one + z * (qS1 + z * (qS2 + z * (qS3 + z * qS4)))}.
 *    4. Call @p{__ieee754_sqrt()} with the argument @p z, and store the result
 *       in @p s.
 *    5. Set @p r to @p{p / q}.
 *    6. Set @p w to @p{r * s - pio2_lo}.
 *    7. Return @p{pi - 2.0 * (s + w)}.
 * 6. Otherwise: @llrref{LLRQ_LIBM_E_ACOS___IEEE754_ACOS_07}
 *    1. Set @p z to @p{(one - x) * 0.5}.
 *    2. Call @p{__ieee754_sqrt()} with the argument @p z, and store the result
 *       in @p s.
 *    3. Set @p df to @p s.
 *    4. Use the macro @p SET_LOW_WORD() with the arguments @p df and @p 0.
 *    5. Set @p c to @p{(z - df * df) / (s + df)}.
 *    6. Set @p p to @p{z * (pS0 + z * (pS1 + z * (pS2 + z * (pS3 + z * (pS4 +
 *       z * pS5)))))}.
 *    7. Set @p q to @p{one + z * (qS1 + z * (qS2 + z * (qS3 + z * qS4)))}.
 *    8. Set @p r to @p{p / q}.
 *    9. Set @p w to @p{r * s + c}.
 *    10. Return @p{2.0 * (df + w)}.
 *
 * @calls
 * - `__ieee754_sqrt()`
 */
double
__ieee754_acos(double x)
{
	double z,p,q,r,w,s,c,df;
	int32_t hx,ix;
	GET_HIGH_WORD(hx,x);
	ix = hx & 0x7fffffff;
	if(ix >= 0x3ff00000) {	/* |x| >= 1 */
	    uint32_t lx;
	    GET_LOW_WORD(lx,x);
	    if(((ix - 0x3ff00000) | lx) == 0) {	/* |x|==1 */
		if(hx > 0) {
		    return 0.0;		/* acos(1) = 0  */
		} else {
		    return pi + 2.0 * pio2_lo;	/* acos(-1)= pi */
		}
	    }
	    return (x - x) / (x - x);		/* acos(|x|>1) is NaN */
	}
	if(ix < 0x3fe00000) {	/* |x| < 0.5 */
	    if(ix <= 0x3c600000) {
		return pio2_hi + pio2_lo;/*if|x|<2**-57*/
	    }
	    z = x * x;
	    p = z * (pS0 + z * (pS1 + z * (pS2 + z * (pS3 + z * (pS4 +
		z * pS5)))));
	    q = one + z * (qS1 + z * (qS2 + z * (qS3 + z * qS4)));
	    r = p / q;
	    return pio2_hi - (x - (pio2_lo - x * r));
	} else  if (hx < 0) {		/* x < -0.5 */
	    z = (one + x) * 0.5;
	    p = z * (pS0 + z * (pS1 + z * (pS2 + z * (pS3 + z * (pS4 +
		z * pS5)))));
	    q = one + z * (qS1 + z * (qS2 + z * (qS3 + z * qS4)));
	    s = __ieee754_sqrt(z);
	    r = p / q;
	    w = r * s - pio2_lo;
	    return pi - 2.0 * (s + w);
	} else {			/* x > 0.5 */
	    z = (one - x) * 0.5;
	    s = __ieee754_sqrt(z);
	    df = s;
	    SET_LOW_WORD(df,0);
	    c = (z - df * df) / (s + df);
	    p = z * (pS0 + z * (pS1 + z * (pS2 + z * (pS3 + z * (pS4 +
		z * pS5)))));
	    q = one + z * (qS1 + z * (qS2 + z * (qS3 + z * qS4)));
	    r = p / q;
	    w = r * s + c;
	    return 2.0 * (df + w);
	}
}
