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
 * __ieee754_coshf().
 * Modified by Kirill Brazhnikov, 2026-12-24: one space on each side of the
 * binary operators, also in the code that the comments quote; the bodies of if,
 * else and loops are in braces.
 * Modified by Kirill Brazhnikov, 2026-12-27: the comments use the present names
 * of the libraries.
 * The modifications are distributed under the POK licence
 * (BSD-2-Clause, see POK-LICENSE).
 */

/* e_coshf.c -- float version of e_cosh.c.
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
 * @p{__ieee754_coshf()} of libm (fdlibm, from Sun Microsystems).
 */
#include <math.h>
#include "math_private.h"

static const float huge = 1.0e30;
static const float one = 1.0, half = 0.5;

/**
 * @funcname __ieee754_coshf
 *
 * @description
 * Computes the hyperbolic cosine of x, in float: the IEEE 754 core of coshf().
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
 * @row{half, const float, A constant of the algorithm}
 * @row{huge, const float, A constant of the algorithm}
 * @row{one, const float, A constant of the algorithm}
 * @endtable
 *
 * @locals
 * @table
 * @row{ix, int32_t, The bits of x}
 * @row{t, float, A temporary of the computation}
 * @row{w, float, A temporary of the computation}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBM_E_COSHF___IEEE754_COSHF_01}: If @p x is finite and the
 *   magnitude of the hyperbolic cosine of @p x is not greater than the largest
 *   finite float, @p{__ieee754_coshf()} shall return the hyperbolic cosine of
 *   @p x, within 2 ulp of the exact value when the rounding direction is to
 *   nearest.
 *   @traced_from{SRQ_LIBM_HYP_004, SRQ_LIBM_GEN_007}
 *   @traces_to{LLRQ_LIBM_E_COSHF___IEEE754_COSHF_02,
 *     LLRQ_LIBM_E_COSHF___IEEE754_COSHF_03,
 *     LLRQ_LIBM_E_COSHF___IEEE754_COSHF_04,
 *     LLRQ_LIBM_E_COSHF___IEEE754_COSHF_05,
 *     LLRQ_LIBM_E_COSHF___IEEE754_COSHF_06}
 * - @hlrid{HLRQ_LIBM_E_COSHF___IEEE754_COSHF_02}: If @p x is +0 or -0,
 *   @p{__ieee754_coshf()} shall return 1.
 *   @traced_from{SRQ_LIBM_HYP_004}
 *   @traces_to{LLRQ_LIBM_E_COSHF___IEEE754_COSHF_02}
 * - @hlrid{HLRQ_LIBM_E_COSHF___IEEE754_COSHF_03}: If @p x is an infinity,
 *   @p{__ieee754_coshf()} shall return +infinity.
 *   @traced_from{SRQ_LIBM_HYP_004}
 *   @traces_to{LLRQ_LIBM_E_COSHF___IEEE754_COSHF_01}
 * - @hlrid{HLRQ_LIBM_E_COSHF___IEEE754_COSHF_04}: If @p x is a NaN,
 *   @p{__ieee754_coshf()} shall return a NaN.
 *   @traced_from{SRQ_LIBM_HYP_004}
 *   @traces_to{LLRQ_LIBM_E_COSHF___IEEE754_COSHF_01}
 * - @hlrid{HLRQ_LIBM_E_COSHF___IEEE754_COSHF_05}: If @p x is finite and the
 *   magnitude of the hyperbolic cosine of @p x is greater than the largest
 *   finite float, @p{__ieee754_coshf()} shall return @p{HUGE_VALF}, positive,
 *   and raise @p{FE_OVERFLOW}, when the rounding direction is to nearest.
 *   @traced_from{SRQ_LIBM_HYP_004}
 *   @traces_to{LLRQ_LIBM_E_COSHF___IEEE754_COSHF_07}
 *
 * @llr
 * - @llrid{LLRQ_LIBM_E_COSHF___IEEE754_COSHF_01}: If @p ix, the bits of @p x
 *   without its sign bit, is at least @p{0x7f800000} (@p x is an infinity or a
 *   NaN), @p{__ieee754_coshf()} shall return @p{x * x}.
 *   @traced_from{HLRQ_LIBM_E_COSHF___IEEE754_COSHF_03,
 *     HLRQ_LIBM_E_COSHF___IEEE754_COSHF_04}
 * - @llrid{LLRQ_LIBM_E_COSHF___IEEE754_COSHF_02}: If @p ix is less than
 *   @p{0x24000000}, @p{__ieee754_coshf()} shall call @p fabsf() once with @p x
 *   and @p expm1f() once with the result, and return @p{one + t}, with @p t the
 *   result of @p expm1f().
 *   @traced_from{HLRQ_LIBM_E_COSHF___IEEE754_COSHF_01,
 *     HLRQ_LIBM_E_COSHF___IEEE754_COSHF_02}
 * - @llrid{LLRQ_LIBM_E_COSHF___IEEE754_COSHF_03}: If @p ix is at least
 *   @p{0x24000000} and less than @p{0x3eb17218}, @p{__ieee754_coshf()} shall
 *   call @p fabsf() once with @p x and @p expm1f() once with the result, and
 *   return @p{one + (t * t) / (w + w)}, with @p t the result of @p expm1f() and
 *   @p w @p{one + t}.
 *   @traced_from{HLRQ_LIBM_E_COSHF___IEEE754_COSHF_01}
 * - @llrid{LLRQ_LIBM_E_COSHF___IEEE754_COSHF_04}: If @p ix is at least
 *   @p{0x3eb17218} and less than @p{0x41b00000}, @p{__ieee754_coshf()} shall
 *   call @p fabsf() once with @p x and @p{__ieee754_expf()} once with the
 *   result, and return @p{half * t + half / t}, with @p t the result of
 *   @p{__ieee754_expf()}.
 *   @traced_from{HLRQ_LIBM_E_COSHF___IEEE754_COSHF_01}
 * - @llrid{LLRQ_LIBM_E_COSHF___IEEE754_COSHF_05}: If @p ix is at least
 *   @p{0x41b00000} and less than @p{0x42b17180}, @p{__ieee754_coshf()} shall
 *   call @p fabsf() once with @p x and @p{__ieee754_expf()} once with the
 *   result, and return @p half times the result of @p{__ieee754_expf()}.
 *   @traced_from{HLRQ_LIBM_E_COSHF___IEEE754_COSHF_01}
 * - @llrid{LLRQ_LIBM_E_COSHF___IEEE754_COSHF_06}: If @p ix is at least
 *   @p{0x42b17180} and @p ix is not greater than @p{0x42b2d4fc},
 *   @p{__ieee754_coshf()} shall call @p fabsf() once with @p x and
 *   @p{__ieee754_expf()} once with @p half times the result, and return
 *   @p{t * w}, with @p w the result of @p{__ieee754_expf()} and @p t @p{half *
 *   w}.
 *   @traced_from{HLRQ_LIBM_E_COSHF___IEEE754_COSHF_01}
 * - @llrid{LLRQ_LIBM_E_COSHF___IEEE754_COSHF_07}: If @p ix is less than
 *   @p{0x7f800000} and @p ix is greater than @p{0x42b2d4fc},
 *   @p{__ieee754_coshf()} shall return @p{huge * huge}.
 *   @traced_from{HLRQ_LIBM_E_COSHF___IEEE754_COSHF_05}
 *
 * @design
 * 1. Use the macro @p GET_FLOAT_WORD() with the arguments @p ix and @p x.
 *    @llrref{LLRQ_LIBM_E_COSHF___IEEE754_COSHF_01},
 *    @llrref{LLRQ_LIBM_E_COSHF___IEEE754_COSHF_02},
 *    @llrref{LLRQ_LIBM_E_COSHF___IEEE754_COSHF_03},
 *    @llrref{LLRQ_LIBM_E_COSHF___IEEE754_COSHF_04},
 *    @llrref{LLRQ_LIBM_E_COSHF___IEEE754_COSHF_05},
 *    @llrref{LLRQ_LIBM_E_COSHF___IEEE754_COSHF_06},
 *    @llrref{LLRQ_LIBM_E_COSHF___IEEE754_COSHF_07}
 * 2. Keep only the bits @p{0x7fffffff} of @p ix.
 *    @llrref{LLRQ_LIBM_E_COSHF___IEEE754_COSHF_01},
 *    @llrref{LLRQ_LIBM_E_COSHF___IEEE754_COSHF_02},
 *    @llrref{LLRQ_LIBM_E_COSHF___IEEE754_COSHF_03},
 *    @llrref{LLRQ_LIBM_E_COSHF___IEEE754_COSHF_04},
 *    @llrref{LLRQ_LIBM_E_COSHF___IEEE754_COSHF_05},
 *    @llrref{LLRQ_LIBM_E_COSHF___IEEE754_COSHF_06},
 *    @llrref{LLRQ_LIBM_E_COSHF___IEEE754_COSHF_07}
 * 3. If @p ix is greater than or equal to @p{0x7f800000}:
 *    @llrref{LLRQ_LIBM_E_COSHF___IEEE754_COSHF_01}
 *    1. Return @p{x * x}.
 * 4. If @p ix is less than @p{0x3eb17218}:
 *    @llrref{LLRQ_LIBM_E_COSHF___IEEE754_COSHF_02},
 *    @llrref{LLRQ_LIBM_E_COSHF___IEEE754_COSHF_03}
 *    1. Call @p expm1f() with the argument @p{fabsf(x)}, and store the result
 *       in @p t.
 *    2. Set @p w to @p{one + t}.
 *    3. If @p ix is less than @p{0x24000000}:
 *       @llrref{LLRQ_LIBM_E_COSHF___IEEE754_COSHF_02}
 *       1. Return @p w.
 *    4. Return @p{one + (t * t) / (w + w)}.
 *       @llrref{LLRQ_LIBM_E_COSHF___IEEE754_COSHF_03}
 * 5. If @p ix is less than @p{0x41b00000}:
 *    @llrref{LLRQ_LIBM_E_COSHF___IEEE754_COSHF_04}
 *    1. Call @p{__ieee754_expf()} with the argument @p{fabsf(x)}, and store the
 *       result in @p t.
 *    2. Return @p{half * t + half / t}.
 * 6. If @p ix is less than @p{0x42b17180}:
 *    @llrref{LLRQ_LIBM_E_COSHF___IEEE754_COSHF_05}
 *    1. Return @p{half * __ieee754_expf(fabsf(x))}.
 * 7. If @p ix is less than or equal to @p{0x42b2d4fc}:
 *    @llrref{LLRQ_LIBM_E_COSHF___IEEE754_COSHF_06}
 *    1. Call @p{__ieee754_expf()} with the argument @p{half * fabsf(x)}, and
 *       store the result in @p w.
 *    2. Set @p t to @p{half * w}.
 *    3. Return @p{t * w}.
 * 8. Return @p{huge * huge}. @llrref{LLRQ_LIBM_E_COSHF___IEEE754_COSHF_07}
 *
 * @calls
 * - expm1f()
 * - fabsf()
 * - `__ieee754_expf()`
 */
float
__ieee754_coshf(float x)
{
	float t,w;
	int32_t ix;

	GET_FLOAT_WORD(ix,x);
	ix &= 0x7fffffff;

    /* x is INF or NaN */
	if(ix >= 0x7f800000) {
	    return x * x;
	}

    /* |x| in [0,0.5*ln2], return 1+expm1(|x|)^2/(2*exp(|x|)) */
	if(ix < 0x3eb17218) {
	    t = expm1f(fabsf(x));
	    w = one + t;
	    if (ix < 0x24000000) {
		return w;	/* cosh(tiny) = 1 */
	    }
	    return one + (t * t) / (w + w);
	}

    /* |x| in [0.5*ln2,22], return (exp(|x|)+1/exp(|x|)/2; */
	if (ix < 0x41b00000) {
		t = __ieee754_expf(fabsf(x));
		return half * t + half / t;
	}

    /* |x| in [22, log(maxdouble)] return half*exp(|x|) */
	if (ix < 0x42b17180) {
	    return half * __ieee754_expf(fabsf(x));
	}

    /* |x| in [log(maxdouble), overflowthresold] */
	if (ix <= 0x42b2d4fc) {
	    w = __ieee754_expf(half * fabsf(x));
	    t = half * w;
	    return t * w;
	}

    /* |x| > overflowthresold, cosh(x) overflow */
	return huge * huge;
}
