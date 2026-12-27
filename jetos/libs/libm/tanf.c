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
 * lib/msun/src/s_tanf.c (main, 2813ca7d2514): tanf() calls the kernel in double
 * after subtracting a multiple of pi/2 up to 9*pi/4 (the old code was up to 450
 * ulp wrong above 1e4); its Doxygen header and its high and low level
 * requirements are written anew.
 * Modified by Kirill Brazhnikov, 2026-12-24: one space on each side of the
 * binary operators, also in the code that the comments quote; the bodies of if,
 * else and loops are in braces; if and else instead of the conditional
 * operator.
 * Modified by Kirill Brazhnikov, 2026-12-27: the comments use the present names
 * of the libraries.
 * The modifications are distributed under the POK licence
 * (BSD-2-Clause, see POK-LICENSE).
 */

/* s_tanf.c -- float version of s_tan.c.
 * Conversion to float by Ian Lance Taylor, Cygnus Support, ian@cygnus.com.
 * Optimized by Bruce D. Evans.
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
 * tanf() of libm (FreeBSD msun, from fdlibm of Sun Microsystems).
 */

#include <math.h>
#include "math_private.h"

/* Small multiples of pi/2 rounded to double precision. */
static const double
t1pio2 = 1 * M_PI_2,			/* 0x3FF921FB, 0x54442D18 */
t2pio2 = 2 * M_PI_2,			/* 0x400921FB, 0x54442D18 */
t3pio2 = 3 * M_PI_2,			/* 0x4012D97C, 0x7F3321D2 */
t4pio2 = 4 * M_PI_2;			/* 0x401921FB, 0x54442D18 */

/**
 * @funcname tanf
 *
 * @description
 * Computes the tangent of @p x, in float (C standard): @p x itself for a tiny
 * @p x, the kernel in double after subtracting a multiple of pi/2 up to 9*pi/4,
 * and after @p{__ieee754_rem_pio2f()} above it.
 *
 * @params
 * @table
 * @row{x, float, [in] The argument.}
 * @endtable
 *
 * @return The tangent of @p x, or a NaN.
 *
 * @globals
 * @table
 * @row{t1pio2, const double, 1 times pi/2, rounded to a double}
 * @row{t2pio2, const double, 2 times pi/2, rounded to a double}
 * @row{t3pio2, const double, 3 times pi/2, rounded to a double}
 * @row{t4pio2, const double, 4 times pi/2, rounded to a double}
 * @endtable
 *
 * @locals
 * @table
 * @row{hx, int32_t, The bits of x}
 * @row{ix, int32_t, The bits of x without the sign bit}
 * @row{n, int32_t, The quotient of the reduction}
 * @row{y, double, The remainder of the reduction}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBM_TANF_TANF_01}: If @p x is finite, @p tanf() shall return
 *   the tangent of @p x, an angle in radians, within 2 ulp of the exact value
 *   when the rounding direction is to nearest.
 *   @traced_from{SRQ_LIBM_TRIG_007, SRQ_LIBM_GEN_007}
 *   @traces_to{LLRQ_LIBM_TANF_TANF_01, LLRQ_LIBM_TANF_TANF_02,
 *     LLRQ_LIBM_TANF_TANF_03, LLRQ_LIBM_TANF_TANF_04, LLRQ_LIBM_TANF_TANF_05,
 *     LLRQ_LIBM_TANF_TANF_06, LLRQ_LIBM_TANF_TANF_08, LLRQ_LIBM_TANF_TANF_09,
 *     LLRQ_LIBM_TANF_TANF_10, LLRQ_LIBM_TANF_TANF_11, LLRQ_LIBM_TANF_TANF_12}
 * - @hlrid{HLRQ_LIBM_TANF_TANF_02}: If @p x is +0 or -0, @p tanf() shall return
 *   @p x.
 *   @traced_from{SRQ_LIBM_TRIG_007}
 *   @traces_to{LLRQ_LIBM_TANF_TANF_01}
 * - @hlrid{HLRQ_LIBM_TANF_TANF_03}: If @p x is an infinity, @p tanf() shall
 *   return a NaN and raise @p{FE_INVALID}.
 *   @traced_from{SRQ_LIBM_TRIG_007}
 *   @traces_to{LLRQ_LIBM_TANF_TANF_07}
 * - @hlrid{HLRQ_LIBM_TANF_TANF_04}: If @p x is a NaN, @p tanf() shall return a
 *   NaN.
 *   @traced_from{SRQ_LIBM_TRIG_007}
 *   @traces_to{LLRQ_LIBM_TANF_TANF_07}
 *
 * @llr
 * - @llrid{LLRQ_LIBM_TANF_TANF_01}: If @p ix, the bits of @p x without its sign
 *   bit, is less than @p{0x39800000} (@p x converted to an int is then 0),
 *   @p tanf() shall return @p x.
 *   @traced_from{HLRQ_LIBM_TANF_TANF_01, HLRQ_LIBM_TANF_TANF_02}
 * - @llrid{LLRQ_LIBM_TANF_TANF_02}: If @p ix is at least @p{0x39800000} and not
 *   greater than @p{0x3f490fda}, @p tanf() shall call @p{__kernel_tandf()} once
 *   with @p x and 1 and return its result.
 *   @traced_from{HLRQ_LIBM_TANF_TANF_01}
 * - @llrid{LLRQ_LIBM_TANF_TANF_03}: If @p ix is greater than @p{0x3f490fda} and
 *   not greater than @p{0x4016cbe3}, and @p hx is greater than 0, @p tanf()
 *   shall call @p{__kernel_tandf()} once with @p{x - t1pio2} and -1, and return
 *   its result.
 *   @traced_from{HLRQ_LIBM_TANF_TANF_01}
 * - @llrid{LLRQ_LIBM_TANF_TANF_04}: If @p ix is greater than @p{0x4016cbe3} and
 *   not greater than @p{0x407b53d1}, and @p hx is greater than 0, @p tanf()
 *   shall call @p{__kernel_tandf()} once with @p{x - t2pio2} and 1, and return
 *   its result.
 *   @traced_from{HLRQ_LIBM_TANF_TANF_01}
 * - @llrid{LLRQ_LIBM_TANF_TANF_05}: If @p ix is greater than @p{0x407b53d1} and
 *   not greater than @p{0x40afeddf}, and @p hx is greater than 0, @p tanf()
 *   shall call @p{__kernel_tandf()} once with @p{x - t3pio2} and -1, and return
 *   its result.
 *   @traced_from{HLRQ_LIBM_TANF_TANF_01}
 * - @llrid{LLRQ_LIBM_TANF_TANF_06}: If @p ix is greater than @p{0x40afeddf} and
 *   not greater than @p{0x40e231d5}, and @p hx is greater than 0, @p tanf()
 *   shall call @p{__kernel_tandf()} once with @p{x - t4pio2} and 1, and return
 *   its result.
 *   @traced_from{HLRQ_LIBM_TANF_TANF_01}
 * - @llrid{LLRQ_LIBM_TANF_TANF_07}: If @p ix is at least @p{0x7f800000} (@p x
 *   is an infinity or a NaN), @p tanf() shall return @p{x - x}.
 *   @traced_from{HLRQ_LIBM_TANF_TANF_03, HLRQ_LIBM_TANF_TANF_04}
 * - @llrid{LLRQ_LIBM_TANF_TANF_08}: If @p ix is greater than @p{0x40e231d5} and
 *   less than @p{0x7f800000}, @p tanf() shall call @p{__ieee754_rem_pio2f()}
 *   once with @p x and the address of @p y, and, with @p n the result, return
 *   the result of @p{__kernel_tandf()} called once with @p y and
 *   @p{1 - ((n & 1) << 1)} (1 for an even @p n, -1 for an odd one).
 *   @traced_from{HLRQ_LIBM_TANF_TANF_01}
 * - @llrid{LLRQ_LIBM_TANF_TANF_09}: If @p ix is greater than @p{0x3f490fda} and
 *   not greater than @p{0x4016cbe3}, and @p hx is not greater than 0, @p tanf()
 *   shall call @p{__kernel_tandf()} once with @p{x + t1pio2} and -1, and return
 *   its result.
 *   @traced_from{HLRQ_LIBM_TANF_TANF_01}
 * - @llrid{LLRQ_LIBM_TANF_TANF_10}: If @p ix is greater than @p{0x4016cbe3} and
 *   not greater than @p{0x407b53d1}, and @p hx is not greater than 0, @p tanf()
 *   shall call @p{__kernel_tandf()} once with @p{x + t2pio2} and 1, and return
 *   its result.
 *   @traced_from{HLRQ_LIBM_TANF_TANF_01}
 * - @llrid{LLRQ_LIBM_TANF_TANF_11}: If @p ix is greater than @p{0x407b53d1} and
 *   not greater than @p{0x40afeddf}, and @p hx is not greater than 0, @p tanf()
 *   shall call @p{__kernel_tandf()} once with @p{x + t3pio2} and -1, and return
 *   its result.
 *   @traced_from{HLRQ_LIBM_TANF_TANF_01}
 * - @llrid{LLRQ_LIBM_TANF_TANF_12}: If @p ix is greater than @p{0x40afeddf} and
 *   not greater than @p{0x40e231d5}, and @p hx is not greater than 0, @p tanf()
 *   shall call @p{__kernel_tandf()} once with @p{x + t4pio2} and 1, and return
 *   its result.
 *   @traced_from{HLRQ_LIBM_TANF_TANF_01}
 *
 * @design
 * 1. Use the macro @p GET_FLOAT_WORD() with the arguments @p hx and @p x.
 *    @llrref{LLRQ_LIBM_TANF_TANF_01}, @llrref{LLRQ_LIBM_TANF_TANF_02},
 *    @llrref{LLRQ_LIBM_TANF_TANF_03}, @llrref{LLRQ_LIBM_TANF_TANF_04},
 *    @llrref{LLRQ_LIBM_TANF_TANF_05}, @llrref{LLRQ_LIBM_TANF_TANF_06},
 *    @llrref{LLRQ_LIBM_TANF_TANF_07}, @llrref{LLRQ_LIBM_TANF_TANF_08},
 *    @llrref{LLRQ_LIBM_TANF_TANF_09}, @llrref{LLRQ_LIBM_TANF_TANF_10},
 *    @llrref{LLRQ_LIBM_TANF_TANF_11}, @llrref{LLRQ_LIBM_TANF_TANF_12}
 * 2. Set @p ix to @p{hx & 0x7fffffff}. @llrref{LLRQ_LIBM_TANF_TANF_01},
 *    @llrref{LLRQ_LIBM_TANF_TANF_02}, @llrref{LLRQ_LIBM_TANF_TANF_03},
 *    @llrref{LLRQ_LIBM_TANF_TANF_04}, @llrref{LLRQ_LIBM_TANF_TANF_05},
 *    @llrref{LLRQ_LIBM_TANF_TANF_06}, @llrref{LLRQ_LIBM_TANF_TANF_07},
 *    @llrref{LLRQ_LIBM_TANF_TANF_08}, @llrref{LLRQ_LIBM_TANF_TANF_09},
 *    @llrref{LLRQ_LIBM_TANF_TANF_10}, @llrref{LLRQ_LIBM_TANF_TANF_11},
 *    @llrref{LLRQ_LIBM_TANF_TANF_12}
 * 3. If @p ix is less than or equal to @p{0x3f490fda}:
 *    @llrref{LLRQ_LIBM_TANF_TANF_01}, @llrref{LLRQ_LIBM_TANF_TANF_02}
 *    1. If @p ix is less than @p{0x39800000}: @llrref{LLRQ_LIBM_TANF_TANF_01}
 *       1. If @p{((int)x)} is equal to @p 0:
 *          1. Return @p x.
 *    2. Call @p{__kernel_tandf()} with the arguments @p x and @p 1, and return
 *       its result. @llrref{LLRQ_LIBM_TANF_TANF_02}
 * 4. If @p ix is less than or equal to @p{0x407b53d1}:
 *    @llrref{LLRQ_LIBM_TANF_TANF_03}, @llrref{LLRQ_LIBM_TANF_TANF_04},
 *    @llrref{LLRQ_LIBM_TANF_TANF_09}, @llrref{LLRQ_LIBM_TANF_TANF_10}
 *    1. If @p ix is less than or equal to @p{0x4016cbe3}:
 *       @llrref{LLRQ_LIBM_TANF_TANF_03}, @llrref{LLRQ_LIBM_TANF_TANF_09}
 *       1. If @p hx is greater than @p 0: @llrref{LLRQ_LIBM_TANF_TANF_03}
 *          1. Call @p{__kernel_tandf()} with the arguments @p{x - t1pio2} and
 *             @p -1, and return its result.
 *       2. Otherwise: @llrref{LLRQ_LIBM_TANF_TANF_09}
 *          1. Call @p{__kernel_tandf()} with the arguments @p{x + t1pio2} and
 *             @p -1, and return its result.
 *    2. Otherwise: @llrref{LLRQ_LIBM_TANF_TANF_04},
 *       @llrref{LLRQ_LIBM_TANF_TANF_10}
 *       1. If @p hx is greater than @p 0: @llrref{LLRQ_LIBM_TANF_TANF_04}
 *          1. Call @p{__kernel_tandf()} with the arguments @p{x - t2pio2} and
 *             @p 1, and return its result.
 *       2. Otherwise: @llrref{LLRQ_LIBM_TANF_TANF_10}
 *          1. Call @p{__kernel_tandf()} with the arguments @p{x + t2pio2} and
 *             @p 1, and return its result.
 * 5. If @p ix is less than or equal to @p{0x40e231d5}:
 *    @llrref{LLRQ_LIBM_TANF_TANF_05}, @llrref{LLRQ_LIBM_TANF_TANF_06},
 *    @llrref{LLRQ_LIBM_TANF_TANF_11}, @llrref{LLRQ_LIBM_TANF_TANF_12}
 *    1. If @p ix is less than or equal to @p{0x40afeddf}:
 *       @llrref{LLRQ_LIBM_TANF_TANF_05}, @llrref{LLRQ_LIBM_TANF_TANF_11}
 *       1. If @p hx is greater than @p 0: @llrref{LLRQ_LIBM_TANF_TANF_05}
 *          1. Call @p{__kernel_tandf()} with the arguments @p{x - t3pio2} and
 *             @p -1, and return its result.
 *       2. Otherwise: @llrref{LLRQ_LIBM_TANF_TANF_11}
 *          1. Call @p{__kernel_tandf()} with the arguments @p{x + t3pio2} and
 *             @p -1, and return its result.
 *    2. Otherwise: @llrref{LLRQ_LIBM_TANF_TANF_06},
 *       @llrref{LLRQ_LIBM_TANF_TANF_12}
 *       1. If @p hx is greater than @p 0: @llrref{LLRQ_LIBM_TANF_TANF_06}
 *          1. Call @p{__kernel_tandf()} with the arguments @p{x - t4pio2} and
 *             @p 1, and return its result.
 *       2. Otherwise: @llrref{LLRQ_LIBM_TANF_TANF_12}
 *          1. Call @p{__kernel_tandf()} with the arguments @p{x + t4pio2} and
 *             @p 1, and return its result.
 * 6. Otherwise, if @p ix is greater than or equal to @p{0x7f800000}:
 *    @llrref{LLRQ_LIBM_TANF_TANF_07}
 *    1. Return @p{x - x}.
 * 7. Otherwise: @llrref{LLRQ_LIBM_TANF_TANF_08}
 *    1. Call @p{__ieee754_rem_pio2f()} with the arguments @p x and @p{&y}, and
 *       store the result in @p n.
 *    2. Call @p{__kernel_tandf()} with the arguments @p y and @p{1 -
 *       ((n & 1) << 1)}, and return its result.
 *
 * @calls
 * - `__kernel_tandf()`
 * - `__ieee754_rem_pio2f()`
 */
float
tanf(float x)
{
	double y;
	int32_t n, hx, ix;

	GET_FLOAT_WORD(hx,x);
	ix = hx & 0x7fffffff;

	if(ix <= 0x3f490fda) {		/* |x| ~<= pi/4 */
	    if(ix < 0x39800000) {		/* |x| < 2**-12 */
		if(((int)x) == 0) {
		    return x;	/* x with inexact if x != 0 */
		}
	    }
	    return __kernel_tandf(x,1);
	}
	if(ix <= 0x407b53d1) {		/* |x| ~<= 5*pi/4 */
	    if(ix <= 0x4016cbe3) {		/* |x| ~<= 3pi/4 */
		if (hx > 0) {
		    return __kernel_tandf(x - t1pio2, -1);
		} else {
		    return __kernel_tandf(x + t1pio2, -1);
		}
	    } else {
		if (hx > 0) {
		    return __kernel_tandf(x - t2pio2, 1);
		} else {
		    return __kernel_tandf(x + t2pio2, 1);
		}
	    }
	}
	if(ix <= 0x40e231d5) {		/* |x| ~<= 9*pi/4 */
	    if(ix <= 0x40afeddf) {		/* |x| ~<= 7*pi/4 */
		if (hx > 0) {
		    return __kernel_tandf(x - t3pio2, -1);
		} else {
		    return __kernel_tandf(x + t3pio2, -1);
		}
	    } else {
		if (hx > 0) {
		    return __kernel_tandf(x - t4pio2, 1);
		} else {
		    return __kernel_tandf(x + t4pio2, 1);
		}
	    }
	}

    /* tan(Inf or NaN) is NaN */
	else if (ix >= 0x7f800000) {
	    return x - x;
	}

    /* general argument reduction needed */
	else {
	    n = __ieee754_rem_pio2f(x,&y);
	    /* integer parameter: 1 -- n even; -1 -- n odd */
	    return __kernel_tandf(y,1 - ((n & 1) << 1));
	}
}
