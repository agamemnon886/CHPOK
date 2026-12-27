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
 * tanhf().
 * Modified by Kirill Brazhnikov, 2026-12-24: one space on each side of the
 * binary operators, also in the code that the comments quote; the bodies of if,
 * else and loops are in braces; if and else instead of the conditional
 * operator.
 * Modified by Kirill Brazhnikov, 2026-12-27: the comments use the present names
 * of the libraries.
 * The modifications are distributed under the POK licence
 * (BSD-2-Clause, see POK-LICENSE).
 */

/* s_tanhf.c -- float version of s_tanh.c.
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
 * tanhf() of libm (fdlibm, from Sun Microsystems).
 */

#include <math.h>
#include "math_private.h"

static const float one = 1.0, two = 2.0, tiny = 1.0e-30;

/**
 * @funcname tanhf
 *
 * @description
 * Computes the hyperbolic tangent of x, in float (C standard).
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
 * @row{tiny, const float, A constant of the algorithm}
 * @row{two, const float, A constant of the algorithm}
 * @endtable
 *
 * @locals
 * @table
 * @row{ix, int32_t, The bits of x without the sign bit}
 * @row{jx, int32_t, The bits of x}
 * @row{t, float, A temporary of the computation}
 * @row{z, float, A temporary of the computation}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBM_TANHF_TANHF_01}: If @p x is finite, @p tanhf() shall
 *   return the hyperbolic tangent of @p x, within 2 ulp of the exact value when
 *   the rounding direction is to nearest.
 *   @traced_from{SRQ_LIBM_HYP_006, SRQ_LIBM_GEN_007}
 *   @traces_to{LLRQ_LIBM_TANHF_TANHF_03, LLRQ_LIBM_TANHF_TANHF_04,
 *     LLRQ_LIBM_TANHF_TANHF_05, LLRQ_LIBM_TANHF_TANHF_06,
 *     LLRQ_LIBM_TANHF_TANHF_07, LLRQ_LIBM_TANHF_TANHF_08}
 * - @hlrid{HLRQ_LIBM_TANHF_TANHF_02}: If @p x is +0 or -0, @p tanhf() shall
 *   return @p x.
 *   @traced_from{SRQ_LIBM_HYP_006}
 *   @traces_to{LLRQ_LIBM_TANHF_TANHF_03}
 * - @hlrid{HLRQ_LIBM_TANHF_TANHF_03}: If @p x is an infinity, @p tanhf() shall
 *   return 1 with the sign of @p x.
 *   @traced_from{SRQ_LIBM_HYP_006}
 *   @traces_to{LLRQ_LIBM_TANHF_TANHF_01, LLRQ_LIBM_TANHF_TANHF_02}
 * - @hlrid{HLRQ_LIBM_TANHF_TANHF_04}: If @p x is a NaN, @p tanhf() shall return
 *   a NaN.
 *   @traced_from{SRQ_LIBM_HYP_006}
 *   @traces_to{LLRQ_LIBM_TANHF_TANHF_01, LLRQ_LIBM_TANHF_TANHF_02}
 *
 * @llr
 * - @llrid{LLRQ_LIBM_TANHF_TANHF_01}: If @p ix, the bits of @p x without its
 *   sign bit, is at least @p{0x7f800000} and @p jx, the bits of @p x, is not
 *   less than 0 (@p x is +infinity or a NaN), @p tanhf() shall return
 *   @p{one / x + one}.
 *   @traced_from{HLRQ_LIBM_TANHF_TANHF_03, HLRQ_LIBM_TANHF_TANHF_04}
 * - @llrid{LLRQ_LIBM_TANHF_TANHF_02}: If @p ix is at least @p{0x7f800000} and
 *   @p jx is less than 0 (@p x is -infinity or a NaN), @p tanhf() shall return
 *   @p{one / x - one}.
 *   @traced_from{HLRQ_LIBM_TANHF_TANHF_03, HLRQ_LIBM_TANHF_TANHF_04}
 * - @llrid{LLRQ_LIBM_TANHF_TANHF_03}: If @p ix is less than @p{0x24000000},
 *   @p tanhf() shall return @p{x * (one + x)}.
 *   @traced_from{HLRQ_LIBM_TANHF_TANHF_01, HLRQ_LIBM_TANHF_TANHF_02}
 * - @llrid{LLRQ_LIBM_TANHF_TANHF_04}: If @p ix is at least @p{0x3f800000} and
 *   less than @p{0x41b00000}, @p tanhf() shall call @p fabsf() once with @p x
 *   and @p expm1f() once with @p two times the result, and set @p z to @p{one -
 *   two / (t + two)}, with @p t the result of @p expm1f().
 *   @traced_from{HLRQ_LIBM_TANHF_TANHF_01}
 * - @llrid{LLRQ_LIBM_TANHF_TANHF_05}: If @p ix is at least @p{0x24000000} and
 *   less than @p{0x3f800000}, @p tanhf() shall call @p fabsf() once with @p x
 *   and @p expm1f() once with @p{-two} times the result, and set @p z to
 *   @p{-t / (t + two)}, with @p t the result of @p expm1f().
 *   @traced_from{HLRQ_LIBM_TANHF_TANHF_01}
 * - @llrid{LLRQ_LIBM_TANHF_TANHF_06}: If @p ix is at least @p{0x41b00000} and
 *   less than @p{0x7f800000}, @p tanhf() shall set @p z to @p{one - tiny}.
 *   @traced_from{HLRQ_LIBM_TANHF_TANHF_01}
 * - @llrid{LLRQ_LIBM_TANHF_TANHF_07}: If @p ix is at least @p{0x24000000} and
 *   less than @p{0x7f800000}, and @p jx is not less than 0, @p tanhf() shall
 *   return @p z.
 *   @traced_from{HLRQ_LIBM_TANHF_TANHF_01}
 * - @llrid{LLRQ_LIBM_TANHF_TANHF_08}: If @p ix is at least @p{0x24000000} and
 *   less than @p{0x7f800000}, and @p jx is less than 0, @p tanhf() shall return
 *   @p{-z}.
 *   @traced_from{HLRQ_LIBM_TANHF_TANHF_01}
 *
 * @design
 * 1. Use the macro @p GET_FLOAT_WORD() with the arguments @p jx and @p x.
 *    @llrref{LLRQ_LIBM_TANHF_TANHF_01}, @llrref{LLRQ_LIBM_TANHF_TANHF_02},
 *    @llrref{LLRQ_LIBM_TANHF_TANHF_03}, @llrref{LLRQ_LIBM_TANHF_TANHF_04},
 *    @llrref{LLRQ_LIBM_TANHF_TANHF_05}, @llrref{LLRQ_LIBM_TANHF_TANHF_06},
 *    @llrref{LLRQ_LIBM_TANHF_TANHF_07}, @llrref{LLRQ_LIBM_TANHF_TANHF_08}
 * 2. Set @p ix to @p{jx & 0x7fffffff}. @llrref{LLRQ_LIBM_TANHF_TANHF_01},
 *    @llrref{LLRQ_LIBM_TANHF_TANHF_02}, @llrref{LLRQ_LIBM_TANHF_TANHF_03},
 *    @llrref{LLRQ_LIBM_TANHF_TANHF_04}, @llrref{LLRQ_LIBM_TANHF_TANHF_05},
 *    @llrref{LLRQ_LIBM_TANHF_TANHF_06}, @llrref{LLRQ_LIBM_TANHF_TANHF_07},
 *    @llrref{LLRQ_LIBM_TANHF_TANHF_08}
 * 3. If @p ix is greater than or equal to @p{0x7f800000}:
 *    @llrref{LLRQ_LIBM_TANHF_TANHF_01}, @llrref{LLRQ_LIBM_TANHF_TANHF_02}
 *    1. If @p jx is greater than or equal to @p 0:
 *       @llrref{LLRQ_LIBM_TANHF_TANHF_01}
 *       1. Return @p{one / x + one}.
 *    2. Otherwise: @llrref{LLRQ_LIBM_TANHF_TANHF_02}
 *       1. Return @p{one / x - one}.
 * 4. If @p ix is less than @p{0x41b00000}: @llrref{LLRQ_LIBM_TANHF_TANHF_03},
 *    @llrref{LLRQ_LIBM_TANHF_TANHF_04}, @llrref{LLRQ_LIBM_TANHF_TANHF_05}
 *    1. If @p ix is less than @p{0x24000000}: @llrref{LLRQ_LIBM_TANHF_TANHF_03}
 *       1. Return @p{x * (one + x)}.
 *    2. If @p ix is greater than or equal to @p{0x3f800000}:
 *       @llrref{LLRQ_LIBM_TANHF_TANHF_04}
 *       1. Call @p expm1f() with the argument @p{two * fabsf(x)}, and store the
 *          result in @p t.
 *       2. Set @p z to @p{one - two / (t + two)}.
 *    3. Otherwise: @llrref{LLRQ_LIBM_TANHF_TANHF_05}
 *       1. Call @p expm1f() with the argument @p{-two * fabsf(x)}, and store
 *          the result in @p t.
 *       2. Set @p z to @p{-t / (t + two)}.
 * 5. Otherwise: @llrref{LLRQ_LIBM_TANHF_TANHF_06}
 *    1. Set @p z to @p{one - tiny}.
 * 6. If @p jx is greater than or equal to @p 0:
 *    @llrref{LLRQ_LIBM_TANHF_TANHF_07}
 *    1. Return @p z.
 * 7. Otherwise: @llrref{LLRQ_LIBM_TANHF_TANHF_08}
 *    1. Return @p{-z}.
 *
 * @calls
 * - expm1f()
 * - fabsf()
 */
float
tanhf(float x)
{
	float t,z;
	int32_t jx,ix;

	GET_FLOAT_WORD(jx,x);
	ix = jx & 0x7fffffff;

    /* x is INF or NaN */
	if(ix >= 0x7f800000) {
	    if (jx >= 0) {
		return one / x + one;    /* tanh(+-inf)=+-1 */
	    } else {
		return one / x - one;    /* tanh(NaN) = NaN */
	    }
	}

    /* |x| < 22 */
	if (ix < 0x41b00000) {		/* |x|<22 */
	    if (ix < 0x24000000) { 		/* |x|<2**-55 */
		return x * (one + x);    	/* tanh(small) = small */
	    }
	    if (ix >= 0x3f800000) {	/* |x|>=1  */
		t = expm1f(two * fabsf(x));
		z = one - two / (t + two);
	    } else {
	        t = expm1f(-two * fabsf(x));
	        z = -t / (t + two);
	    }
    /* |x| > 22, return +-1 */
	} else {
	    z = one - tiny;		/* raised inexact flag */
	}
	if (jx >= 0) {
	    return z;
	} else {
	    return -z;
	}
}
