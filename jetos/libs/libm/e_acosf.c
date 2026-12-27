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
 * __ieee754_acosf().
 * Modified by Kirill Brazhnikov, 2026-12-24: one space on each side of the
 * binary operators, also in the code that the comments quote; the bodies of if,
 * else and loops are in braces.
 * Modified by Kirill Brazhnikov, 2026-12-27: the comments use the present names
 * of the libraries.
 * The modifications are distributed under the POK licence
 * (BSD-2-Clause, see POK-LICENSE).
 */

/* e_acosf.c -- float version of e_acos.c.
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
 * @p{__ieee754_acosf()} of libm (fdlibm, from Sun Microsystems).
 */

#include "math_private.h"

static const float
one = 1.0000000000e+00, /* 0x3F800000 */
pi = 3.1415925026e+00, /* 0x40490fda */
pio2_hi = 1.5707962513e+00, /* 0x3fc90fda */
pio2_lo = 7.5497894159e-08, /* 0x33a22168 */
pS0 = 1.6666667163e-01, /* 0x3e2aaaab */
pS1 = -3.2556581497e-01, /* 0xbea6b090 */
pS2 = 2.0121252537e-01, /* 0x3e4e0aa8 */
pS3 = -4.0055535734e-02, /* 0xbd241146 */
pS4 = 7.9153501429e-04, /* 0x3a4f7f04 */
pS5 = 3.4793309169e-05, /* 0x3811ef08 */
qS1 = -2.4033949375e+00, /* 0xc019d139 */
qS2 = 2.0209457874e+00, /* 0x4001572d */
qS3 = -6.8828397989e-01, /* 0xbf303361 */
qS4 = 7.7038154006e-02; /* 0x3d9dc62e */

/**
 * @funcname __ieee754_acosf
 *
 * @description
 * Computes the arc cosine of x, in float: the IEEE 754 core of acosf().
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
 * @row{one, const float, A constant of the algorithm}
 * @row{pS0, const float, A constant of the algorithm}
 * @row{pS1, const float, A constant of the algorithm}
 * @row{pS2, const float, A constant of the algorithm}
 * @row{pS3, const float, A constant of the algorithm}
 * @row{pS4, const float, A constant of the algorithm}
 * @row{pS5, const float, A constant of the algorithm}
 * @row{pi, const float, A constant of the algorithm}
 * @row{pio2_hi, const float, A constant of the algorithm}
 * @row{pio2_lo, const float, A constant of the algorithm}
 * @row{qS1, const float, A constant of the algorithm}
 * @row{qS2, const float, A constant of the algorithm}
 * @row{qS3, const float, A constant of the algorithm}
 * @row{qS4, const float, A constant of the algorithm}
 * @endtable
 *
 * @locals
 * @table
 * @row{c, float, A temporary of the computation}
 * @row{df, float, A temporary of the computation}
 * @row{hx, int32_t, The bits of x}
 * @row{idf, int32_t, The bits of df}
 * @row{ix, int32_t, The bits of x without the sign bit}
 * @row{p, float, A temporary of the computation}
 * @row{q, float, A temporary of the computation}
 * @row{r, float, A temporary of the computation}
 * @row{s, float, A temporary of the computation}
 * @row{w, float, A temporary of the computation}
 * @row{z, float, A temporary of the computation}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBM_E_ACOSF___IEEE754_ACOSF_01}: If @p x is in [-1, 1],
 *   @p{__ieee754_acosf()} shall return the arc cosine of @p x, in radians,
 *   within 2 ulp of the exact value when the rounding direction is to nearest.
 *   @traced_from{SRQ_LIBM_TRIG_001, SRQ_LIBM_GEN_007}
 *   @traces_to{LLRQ_LIBM_E_ACOSF___IEEE754_ACOSF_01,
 *     LLRQ_LIBM_E_ACOSF___IEEE754_ACOSF_02,
 *     LLRQ_LIBM_E_ACOSF___IEEE754_ACOSF_04,
 *     LLRQ_LIBM_E_ACOSF___IEEE754_ACOSF_05,
 *     LLRQ_LIBM_E_ACOSF___IEEE754_ACOSF_06,
 *     LLRQ_LIBM_E_ACOSF___IEEE754_ACOSF_07}
 * - @hlrid{HLRQ_LIBM_E_ACOSF___IEEE754_ACOSF_02}: If @p x is 1,
 *   @p{__ieee754_acosf()} shall return +0.
 *   @traced_from{SRQ_LIBM_TRIG_001}
 *   @traces_to{LLRQ_LIBM_E_ACOSF___IEEE754_ACOSF_01}
 * - @hlrid{HLRQ_LIBM_E_ACOSF___IEEE754_ACOSF_03}: If @p x is a number of
 *   magnitude greater than 1 or an infinity, @p{__ieee754_acosf()} shall return
 *   a NaN and raise @p{FE_INVALID}.
 *   @traced_from{SRQ_LIBM_TRIG_001}
 *   @traces_to{LLRQ_LIBM_E_ACOSF___IEEE754_ACOSF_03}
 * - @hlrid{HLRQ_LIBM_E_ACOSF___IEEE754_ACOSF_04}: If @p x is a NaN,
 *   @p{__ieee754_acosf()} shall return a NaN.
 *   @traced_from{SRQ_LIBM_TRIG_001}
 *   @traces_to{LLRQ_LIBM_E_ACOSF___IEEE754_ACOSF_03}
 *
 * @llr
 * - @llrid{LLRQ_LIBM_E_ACOSF___IEEE754_ACOSF_01}: If @p ix is @p{0x3f800000}
 *   (@p x is 1 or -1) and @p hx is greater than 0, @p{__ieee754_acosf()} shall
 *   return 0.
 *   @traced_from{HLRQ_LIBM_E_ACOSF___IEEE754_ACOSF_01,
 *     HLRQ_LIBM_E_ACOSF___IEEE754_ACOSF_02}
 * - @llrid{LLRQ_LIBM_E_ACOSF___IEEE754_ACOSF_02}: If @p ix is @p{0x3f800000}
 *   and @p hx is not greater than 0, @p{__ieee754_acosf()} shall return
 *   @p{pi + (float)2.0 * pio2_lo}.
 *   @traced_from{HLRQ_LIBM_E_ACOSF___IEEE754_ACOSF_01}
 * - @llrid{LLRQ_LIBM_E_ACOSF___IEEE754_ACOSF_03}: If @p ix is greater than
 *   @p{0x3f800000} (@p x is a number of magnitude greater than 1, an infinity
 *   or a NaN), @p{__ieee754_acosf()} shall return @p{(x - x) / (x - x)}.
 *   @traced_from{HLRQ_LIBM_E_ACOSF___IEEE754_ACOSF_03,
 *     HLRQ_LIBM_E_ACOSF___IEEE754_ACOSF_04}
 * - @llrid{LLRQ_LIBM_E_ACOSF___IEEE754_ACOSF_04}: If @p ix is not greater than
 *   @p{0x23000000}, @p{__ieee754_acosf()} shall return @p{pio2_hi + pio2_lo}.
 *   @traced_from{HLRQ_LIBM_E_ACOSF___IEEE754_ACOSF_01}
 * - @llrid{LLRQ_LIBM_E_ACOSF___IEEE754_ACOSF_05}: If @p ix is greater than
 *   @p{0x23000000} and less than @p{0x3f000000}, @p{__ieee754_acosf()} shall
 *   return @p{pio2_hi - (x - (pio2_lo - x * r))}, with @p r the quotient @p{p /
 *   q} of the polynomials @p p (of @p pS0 to @p pS5) and @p q (of @p one and
 *   @p qS1 to @p qS4) in @p z, the square of @p x.
 *   @traced_from{HLRQ_LIBM_E_ACOSF___IEEE754_ACOSF_01}
 * - @llrid{LLRQ_LIBM_E_ACOSF___IEEE754_ACOSF_06}: If @p ix is at least
 *   @p{0x3f000000}, @p x is less than 1 in magnitude and @p hx is less than 0,
 *   @p{__ieee754_acosf()} shall call @p{__ieee754_sqrtf()} once with @p z,
 *   @p{(one + x) * 0.5}, and return @p{pi - 2.0 * (s + w)}, with @p s the
 *   result and @p w @p{r * s - pio2_lo}, @p r the quotient of the polynomials
 *   in @p z.
 *   @traced_from{HLRQ_LIBM_E_ACOSF___IEEE754_ACOSF_01}
 * - @llrid{LLRQ_LIBM_E_ACOSF___IEEE754_ACOSF_07}: If @p ix is at least
 *   @p{0x3f000000}, @p x is less than 1 in magnitude and @p hx is not less than
 *   0, @p{__ieee754_acosf()} shall call @p{__ieee754_sqrtf()} once with @p z,
 *   @p{(one - x) * 0.5}, and return @p{2.0 * (df + w)}, with @p s the result,
 *   @p df, @p s with the low 12 bits of its bits set to 0, @p c @p{(z - df *
 *   df) / (s + df)} and @p w @p{r * s + c}, @p r the quotient of the
 *   polynomials in @p z.
 *   @traced_from{HLRQ_LIBM_E_ACOSF___IEEE754_ACOSF_01}
 *
 * @design
 * 1. Use the macro @p GET_FLOAT_WORD() with the arguments @p hx and @p x.
 *    @llrref{LLRQ_LIBM_E_ACOSF___IEEE754_ACOSF_01},
 *    @llrref{LLRQ_LIBM_E_ACOSF___IEEE754_ACOSF_02},
 *    @llrref{LLRQ_LIBM_E_ACOSF___IEEE754_ACOSF_03},
 *    @llrref{LLRQ_LIBM_E_ACOSF___IEEE754_ACOSF_04},
 *    @llrref{LLRQ_LIBM_E_ACOSF___IEEE754_ACOSF_05},
 *    @llrref{LLRQ_LIBM_E_ACOSF___IEEE754_ACOSF_06},
 *    @llrref{LLRQ_LIBM_E_ACOSF___IEEE754_ACOSF_07}
 * 2. Set @p ix to @p{hx & 0x7fffffff}.
 *    @llrref{LLRQ_LIBM_E_ACOSF___IEEE754_ACOSF_01},
 *    @llrref{LLRQ_LIBM_E_ACOSF___IEEE754_ACOSF_02},
 *    @llrref{LLRQ_LIBM_E_ACOSF___IEEE754_ACOSF_03},
 *    @llrref{LLRQ_LIBM_E_ACOSF___IEEE754_ACOSF_04},
 *    @llrref{LLRQ_LIBM_E_ACOSF___IEEE754_ACOSF_05},
 *    @llrref{LLRQ_LIBM_E_ACOSF___IEEE754_ACOSF_06},
 *    @llrref{LLRQ_LIBM_E_ACOSF___IEEE754_ACOSF_07}
 * 3. If @p ix is equal to @p{0x3f800000}:
 *    @llrref{LLRQ_LIBM_E_ACOSF___IEEE754_ACOSF_01},
 *    @llrref{LLRQ_LIBM_E_ACOSF___IEEE754_ACOSF_02}
 *    1. If @p hx is greater than @p 0:
 *       @llrref{LLRQ_LIBM_E_ACOSF___IEEE754_ACOSF_01}
 *       1. Return @p{0.0}.
 *    2. Otherwise: @llrref{LLRQ_LIBM_E_ACOSF___IEEE754_ACOSF_02}
 *       1. Return @p{pi + (float)2.0 * pio2_lo}.
 * 4. Otherwise, if @p ix is greater than @p{0x3f800000}:
 *    @llrref{LLRQ_LIBM_E_ACOSF___IEEE754_ACOSF_03}
 *    1. Return @p{(x - x) / (x - x)}.
 * 5. If @p ix is less than @p{0x3f000000}:
 *    @llrref{LLRQ_LIBM_E_ACOSF___IEEE754_ACOSF_04},
 *    @llrref{LLRQ_LIBM_E_ACOSF___IEEE754_ACOSF_05}
 *    1. If @p ix is less than or equal to @p{0x23000000}:
 *       @llrref{LLRQ_LIBM_E_ACOSF___IEEE754_ACOSF_04}
 *       1. Return @p{pio2_hi + pio2_lo}.
 *    2. Set @p z to @p{x * x}. @llrref{LLRQ_LIBM_E_ACOSF___IEEE754_ACOSF_05}
 *    3. Set @p p to @p{z * (pS0 + z * (pS1 + z * (pS2 + z * (pS3 + z * (pS4 +
 *       z * pS5)))))}.
 *    4. Set @p q to @p{one + z * (qS1 + z * (qS2 + z * (qS3 + z * qS4)))}.
 *    5. Set @p r to @p{p / q}.
 *    6. Return @p{pio2_hi - (x - (pio2_lo - x * r))}.
 * 6. Otherwise, if @p hx is less than @p 0:
 *    @llrref{LLRQ_LIBM_E_ACOSF___IEEE754_ACOSF_06}
 *    1. Set @p z to @p{(one + x) * (float)0.5}.
 *    2. Set @p p to @p{z * (pS0 + z * (pS1 + z * (pS2 + z * (pS3 + z * (pS4 +
 *       z * pS5)))))}.
 *    3. Set @p q to @p{one + z * (qS1 + z * (qS2 + z * (qS3 + z * qS4)))}.
 *    4. Call @p{__ieee754_sqrtf()} with the argument @p z, and store the result
 *       in @p s.
 *    5. Set @p r to @p{p / q}.
 *    6. Set @p w to @p{r * s - pio2_lo}.
 *    7. Return @p{pi - (float)2.0 * (s + w)}.
 * 7. Otherwise: @llrref{LLRQ_LIBM_E_ACOSF___IEEE754_ACOSF_07}
 *    1. Set @p z to @p{(one - x) * (float)0.5}.
 *    2. Call @p{__ieee754_sqrtf()} with the argument @p z, and store the result
 *       in @p s.
 *    3. Set @p df to @p s.
 *    4. Use the macro @p GET_FLOAT_WORD() with the arguments @p idf and @p df.
 *    5. Use the macro @p SET_FLOAT_WORD() with the arguments @p df and
 *       @p{idf & 0xfffff000}.
 *    6. Set @p c to @p{(z - df * df) / (s + df)}.
 *    7. Set @p p to @p{z * (pS0 + z * (pS1 + z * (pS2 + z * (pS3 + z * (pS4 +
 *       z * pS5)))))}.
 *    8. Set @p q to @p{one + z * (qS1 + z * (qS2 + z * (qS3 + z * qS4)))}.
 *    9. Set @p r to @p{p / q}.
 *    10. Set @p w to @p{r * s + c}.
 *    11. Return @p{(float)2.0 * (df + w)}.
 *
 * @calls
 * - `__ieee754_sqrtf()`
 */
float
__ieee754_acosf(float x)
{
	float z,p,q,r,w,s,c,df;
	int32_t hx,ix;
	GET_FLOAT_WORD(hx,x);
	ix = hx & 0x7fffffff;
	if(ix == 0x3f800000) {		/* |x|==1 */
	    if(hx > 0) {
		return 0.0;	/* acos(1) = 0  */
	    } else {
		return pi + (float)2.0 * pio2_lo;	/* acos(-1)= pi */
	    }
	} else if(ix > 0x3f800000) {	/* |x| >= 1 */
	    return (x - x) / (x - x);		/* acos(|x|>1) is NaN */
	}
	if(ix < 0x3f000000) {	/* |x| < 0.5 */
	    if(ix <= 0x23000000) {
		return pio2_hi + pio2_lo;/*if|x|<2**-57*/
	    }
	    z = x * x;
	    p = z * (pS0 + z * (pS1 + z * (pS2 + z * (pS3 + z * (pS4 +
		z * pS5)))));
	    q = one + z * (qS1 + z * (qS2 + z * (qS3 + z * qS4)));
	    r = p / q;
	    return pio2_hi - (x - (pio2_lo - x * r));
	} else  if (hx < 0) {		/* x < -0.5 */
	    z = (one + x) * (float)0.5;
	    p = z * (pS0 + z * (pS1 + z * (pS2 + z * (pS3 + z * (pS4 +
		z * pS5)))));
	    q = one + z * (qS1 + z * (qS2 + z * (qS3 + z * qS4)));
	    s = __ieee754_sqrtf(z);
	    r = p / q;
	    w = r * s - pio2_lo;
	    return pi - (float)2.0 * (s + w);
	} else {			/* x > 0.5 */
	    int32_t idf;
	    z = (one - x) * (float)0.5;
	    s = __ieee754_sqrtf(z);
	    df = s;
	    GET_FLOAT_WORD(idf,df);
	    SET_FLOAT_WORD(df,idf & 0xfffff000);
	    c = (z - df * df) / (s + df);
	    p = z * (pS0 + z * (pS1 + z * (pS2 + z * (pS3 + z * (pS4 +
		z * pS5)))));
	    q = one + z * (qS1 + z * (qS2 + z * (qS3 + z * qS4)));
	    r = p / q;
	    w = r * s + c;
	    return (float)2.0 * (df + w);
	}
}
