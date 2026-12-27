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
 * Modified by Kirill Brazhnikov, 2026-12-06: <math.h> replaces <libm.h>;
 * namespace.h, which renamed sinf() to _sinf() for weak aliases that were
 * never defined, so that nothing could call sinf(), is no longer included,
 * and the dead __weak_alias blocks are removed; the code is no longer under
 * POK_NEEDS_LIBMATH, which is always defined (the library is always built).
 * Modified by Kirill Brazhnikov, 2026-12-16: ported from FreeBSD's
 * lib/msun/src/s_sinf.c (main, 2813ca7d2514): sinf() calls the kernels in
 * double after subtracting a multiple of pi/2 up to 9*pi/4 (the old code was up
 * to 400 ulp wrong above 1e4); its Doxygen header and its high and low level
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

/* s_sinf.c -- float version of s_sin.c.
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
 * sinf() of libm (FreeBSD msun, from fdlibm of Sun Microsystems).
 */

#include <math.h>
#include "math_private.h"

/* Small multiples of pi/2 rounded to double precision. */
static const double
s1pio2 = 1 * M_PI_2,			/* 0x3FF921FB, 0x54442D18 */
s2pio2 = 2 * M_PI_2,			/* 0x400921FB, 0x54442D18 */
s3pio2 = 3 * M_PI_2,			/* 0x4012D97C, 0x7F3321D2 */
s4pio2 = 4 * M_PI_2;			/* 0x401921FB, 0x54442D18 */

/**
 * @funcname sinf
 *
 * @description
 * Computes the sine of @p x, in float (C standard): @p x itself for a tiny
 * @p x, the kernels in double after subtracting a multiple of pi/2 up to
 * 9*pi/4, and after @p{__ieee754_rem_pio2f()} above it.
 *
 * @params
 * @table
 * @row{x, float, [in] The argument.}
 * @endtable
 *
 * @return The sine of @p x, or a NaN.
 *
 * @globals
 * @table
 * @row{s1pio2, const double, 1 times pi/2, rounded to a double}
 * @row{s2pio2, const double, 2 times pi/2, rounded to a double}
 * @row{s3pio2, const double, 3 times pi/2, rounded to a double}
 * @row{s4pio2, const double, 4 times pi/2, rounded to a double}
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
 * - @hlrid{HLRQ_LIBM_SINF_SINF_01}: If @p x is finite, @p sinf() shall return
 *   the sine of @p x, an angle in radians, within 2 ulp of the exact value when
 *   the rounding direction is to nearest.
 *   @traced_from{SRQ_LIBM_TRIG_006, SRQ_LIBM_GEN_007}
 *   @traces_to{LLRQ_LIBM_SINF_SINF_01, LLRQ_LIBM_SINF_SINF_02,
 *     LLRQ_LIBM_SINF_SINF_03, LLRQ_LIBM_SINF_SINF_04, LLRQ_LIBM_SINF_SINF_05,
 *     LLRQ_LIBM_SINF_SINF_06, LLRQ_LIBM_SINF_SINF_08, LLRQ_LIBM_SINF_SINF_09,
 *     LLRQ_LIBM_SINF_SINF_10}
 * - @hlrid{HLRQ_LIBM_SINF_SINF_02}: If @p x is +0 or -0, @p sinf() shall return
 *   @p x.
 *   @traced_from{SRQ_LIBM_TRIG_006}
 *   @traces_to{LLRQ_LIBM_SINF_SINF_01}
 * - @hlrid{HLRQ_LIBM_SINF_SINF_03}: If @p x is an infinity, @p sinf() shall
 *   return a NaN and raise @p{FE_INVALID}.
 *   @traced_from{SRQ_LIBM_TRIG_006}
 *   @traces_to{LLRQ_LIBM_SINF_SINF_07}
 * - @hlrid{HLRQ_LIBM_SINF_SINF_04}: If @p x is a NaN, @p sinf() shall return a
 *   NaN.
 *   @traced_from{SRQ_LIBM_TRIG_006}
 *   @traces_to{LLRQ_LIBM_SINF_SINF_07}
 *
 * @llr
 * - @llrid{LLRQ_LIBM_SINF_SINF_01}: If @p ix, the bits of @p x without its sign
 *   bit, is less than @p{0x39800000} (@p x converted to an int is then 0),
 *   @p sinf() shall return @p x.
 *   @traced_from{HLRQ_LIBM_SINF_SINF_01, HLRQ_LIBM_SINF_SINF_02}
 * - @llrid{LLRQ_LIBM_SINF_SINF_02}: If @p ix is at least @p{0x39800000} and not
 *   greater than @p{0x3f490fda}, @p sinf() shall call @p{__kernel_sindf()} once
 *   with @p x and return its result.
 *   @traced_from{HLRQ_LIBM_SINF_SINF_01}
 * - @llrid{LLRQ_LIBM_SINF_SINF_03}: If @p ix is greater than @p{0x3f490fda} and
 *   not greater than @p{0x4016cbe3}, @p sinf() shall call @p{__kernel_cosdf()}
 *   once with @p{x - s1pio2} and return its result if @p hx is greater than 0,
 *   and once with @p{x + s1pio2} and return its result negated if it is not.
 *   @traced_from{HLRQ_LIBM_SINF_SINF_01}
 * - @llrid{LLRQ_LIBM_SINF_SINF_04}: If @p ix is greater than @p{0x4016cbe3} and
 *   not greater than @p{0x407b53d1}, and @p hx is greater than 0, @p sinf()
 *   shall call @p{__kernel_sindf()} once with @p{s2pio2 - x}, and return its
 *   result.
 *   @traced_from{HLRQ_LIBM_SINF_SINF_01}
 * - @llrid{LLRQ_LIBM_SINF_SINF_05}: If @p ix is greater than @p{0x407b53d1} and
 *   not greater than @p{0x40afeddf}, @p sinf() shall call @p{__kernel_cosdf()}
 *   once with @p{x - s3pio2} and return its result negated if @p hx is greater
 *   than 0, and once with @p{x + s3pio2} and return its result if it is not.
 *   @traced_from{HLRQ_LIBM_SINF_SINF_01}
 * - @llrid{LLRQ_LIBM_SINF_SINF_06}: If @p ix is greater than @p{0x40afeddf} and
 *   not greater than @p{0x40e231d5}, and @p hx is greater than 0, @p sinf()
 *   shall call @p{__kernel_sindf()} once with @p{x - s4pio2}, and return its
 *   result.
 *   @traced_from{HLRQ_LIBM_SINF_SINF_01}
 * - @llrid{LLRQ_LIBM_SINF_SINF_07}: If @p ix is at least @p{0x7f800000} (@p x
 *   is an infinity or a NaN), @p sinf() shall return @p{x - x}.
 *   @traced_from{HLRQ_LIBM_SINF_SINF_03, HLRQ_LIBM_SINF_SINF_04}
 * - @llrid{LLRQ_LIBM_SINF_SINF_08}: If @p ix is greater than @p{0x40e231d5} and
 *   less than @p{0x7f800000}, @p sinf() shall call @p{__ieee754_rem_pio2f()}
 *   once with @p x and the address of @p y, and, with @p n the result, return
 *   the result of @p{__kernel_sindf()} called once with @p y if @p{n & 3} is 0,
 *   of @p{__kernel_cosdf()} called once with @p y if it is 1, of
 *   @p{__kernel_sindf()} called once with @p{-y} if it is 2, and the negated
 *   result of @p{__kernel_cosdf()} called once with @p y if it is 3.
 *   @traced_from{HLRQ_LIBM_SINF_SINF_01}
 * - @llrid{LLRQ_LIBM_SINF_SINF_09}: If @p ix is greater than @p{0x4016cbe3} and
 *   not greater than @p{0x407b53d1}, and @p hx is not greater than 0, @p sinf()
 *   shall call @p{__kernel_sindf()} once with @p{-s2pio2 - x}, and return its
 *   result.
 *   @traced_from{HLRQ_LIBM_SINF_SINF_01}
 * - @llrid{LLRQ_LIBM_SINF_SINF_10}: If @p ix is greater than @p{0x40afeddf} and
 *   not greater than @p{0x40e231d5}, and @p hx is not greater than 0, @p sinf()
 *   shall call @p{__kernel_sindf()} once with @p{x + s4pio2}, and return its
 *   result.
 *   @traced_from{HLRQ_LIBM_SINF_SINF_01}
 *
 * @design
 * 1. Use the macro @p GET_FLOAT_WORD() with the arguments @p hx and @p x.
 *    @llrref{LLRQ_LIBM_SINF_SINF_01}, @llrref{LLRQ_LIBM_SINF_SINF_02},
 *    @llrref{LLRQ_LIBM_SINF_SINF_03}, @llrref{LLRQ_LIBM_SINF_SINF_04},
 *    @llrref{LLRQ_LIBM_SINF_SINF_05}, @llrref{LLRQ_LIBM_SINF_SINF_06},
 *    @llrref{LLRQ_LIBM_SINF_SINF_07}, @llrref{LLRQ_LIBM_SINF_SINF_08},
 *    @llrref{LLRQ_LIBM_SINF_SINF_09}, @llrref{LLRQ_LIBM_SINF_SINF_10}
 * 2. Set @p ix to @p{hx & 0x7fffffff}. @llrref{LLRQ_LIBM_SINF_SINF_01},
 *    @llrref{LLRQ_LIBM_SINF_SINF_02}, @llrref{LLRQ_LIBM_SINF_SINF_03},
 *    @llrref{LLRQ_LIBM_SINF_SINF_04}, @llrref{LLRQ_LIBM_SINF_SINF_05},
 *    @llrref{LLRQ_LIBM_SINF_SINF_06}, @llrref{LLRQ_LIBM_SINF_SINF_07},
 *    @llrref{LLRQ_LIBM_SINF_SINF_08}, @llrref{LLRQ_LIBM_SINF_SINF_09},
 *    @llrref{LLRQ_LIBM_SINF_SINF_10}
 * 3. If @p ix is less than or equal to @p{0x3f490fda}:
 *    @llrref{LLRQ_LIBM_SINF_SINF_01}, @llrref{LLRQ_LIBM_SINF_SINF_02}
 *    1. If @p ix is less than @p{0x39800000}: @llrref{LLRQ_LIBM_SINF_SINF_01}
 *       1. If @p{((int)x)} is equal to @p 0:
 *          1. Return @p x.
 *    2. Call @p{__kernel_sindf()} with the argument @p x, and return its
 *       result. @llrref{LLRQ_LIBM_SINF_SINF_02}
 * 4. If @p ix is less than or equal to @p{0x407b53d1}:
 *    @llrref{LLRQ_LIBM_SINF_SINF_03}, @llrref{LLRQ_LIBM_SINF_SINF_04},
 *    @llrref{LLRQ_LIBM_SINF_SINF_09}
 *    1. If @p ix is less than or equal to @p{0x4016cbe3}:
 *       @llrref{LLRQ_LIBM_SINF_SINF_03}
 *       1. If @p hx is greater than @p 0:
 *          1. Call @p{__kernel_cosdf()} with the argument @p{x - s1pio2}, and
 *             return its result.
 *       2. Otherwise:
 *          1. Return @p{-__kernel_cosdf(x + s1pio2)}.
 *    2. Otherwise: @llrref{LLRQ_LIBM_SINF_SINF_04},
 *       @llrref{LLRQ_LIBM_SINF_SINF_09}
 *       1. If @p hx is greater than @p 0: @llrref{LLRQ_LIBM_SINF_SINF_04}
 *          1. Call @p{__kernel_sindf()} with the argument @p{s2pio2 - x}, and
 *             return its result.
 *       2. Otherwise: @llrref{LLRQ_LIBM_SINF_SINF_09}
 *          1. Call @p{__kernel_sindf()} with the argument @p{-s2pio2 - x}, and
 *             return its result.
 * 5. If @p ix is less than or equal to @p{0x40e231d5}:
 *    @llrref{LLRQ_LIBM_SINF_SINF_05}, @llrref{LLRQ_LIBM_SINF_SINF_06},
 *    @llrref{LLRQ_LIBM_SINF_SINF_10}
 *    1. If @p ix is less than or equal to @p{0x40afeddf}:
 *       @llrref{LLRQ_LIBM_SINF_SINF_05}
 *       1. If @p hx is greater than @p 0:
 *          1. Return @p{-__kernel_cosdf(x - s3pio2)}.
 *       2. Otherwise:
 *          1. Call @p{__kernel_cosdf()} with the argument @p{x + s3pio2}, and
 *             return its result.
 *    2. Otherwise: @llrref{LLRQ_LIBM_SINF_SINF_06},
 *       @llrref{LLRQ_LIBM_SINF_SINF_10}
 *       1. If @p hx is greater than @p 0: @llrref{LLRQ_LIBM_SINF_SINF_06}
 *          1. Call @p{__kernel_sindf()} with the argument @p{x - s4pio2}, and
 *             return its result.
 *       2. Otherwise: @llrref{LLRQ_LIBM_SINF_SINF_10}
 *          1. Call @p{__kernel_sindf()} with the argument @p{x + s4pio2}, and
 *             return its result.
 * 6. Otherwise, if @p ix is greater than or equal to @p{0x7f800000}:
 *    @llrref{LLRQ_LIBM_SINF_SINF_07}
 *    1. Return @p{x - x}.
 * 7. Otherwise: @llrref{LLRQ_LIBM_SINF_SINF_08}
 *    1. Call @p{__ieee754_rem_pio2f()} with the arguments @p x and @p{&y}, and
 *       store the result in @p n.
 *    2. Depending on @p{n & 3}:
 *       1. Case @p 0:
 *          1. Call @p{__kernel_sindf()} with the argument @p y, and return its
 *             result.
 *       2. Case @p 1:
 *          1. Call @p{__kernel_cosdf()} with the argument @p y, and return its
 *             result.
 *       3. Case @p 2:
 *          1. Call @p{__kernel_sindf()} with the argument @p{-y}, and return
 *             its result.
 *       4. Otherwise (default):
 *          1. Return @p{-__kernel_cosdf(y)}.
 *
 * @calls
 * - `__kernel_sindf()`
 * - `__kernel_cosdf()`
 * - `__ieee754_rem_pio2f()`
 */
float
sinf(float x)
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
	    return __kernel_sindf(x);
	}
	if(ix <= 0x407b53d1) {		/* |x| ~<= 5*pi/4 */
	    if(ix <= 0x4016cbe3) {	/* |x| ~<= 3pi/4 */
		if(hx > 0) {
		    return __kernel_cosdf(x - s1pio2);
		} else {
		    return -__kernel_cosdf(x + s1pio2);
		}
	    } else {
		if (hx > 0) {
		    return __kernel_sindf(s2pio2 - x);
		} else {
		    return __kernel_sindf(-s2pio2 - x);
		}
	    }
	}
	if(ix <= 0x40e231d5) {		/* |x| ~<= 9*pi/4 */
	    if(ix <= 0x40afeddf) {	/* |x| ~<= 7*pi/4 */
		if(hx > 0) {
		    return -__kernel_cosdf(x - s3pio2);
		} else {
		    return __kernel_cosdf(x + s3pio2);
		}
	    } else {
		if (hx > 0) {
		    return __kernel_sindf(x - s4pio2);
		} else {
		    return __kernel_sindf(x + s4pio2);
		}
	    }
	}

    /* sin(Inf or NaN) is NaN */
	else if (ix >= 0x7f800000) {
	    return x - x;
	}

    /* general argument reduction needed */
	else {
	    n = __ieee754_rem_pio2f(x,&y);
	    switch(n & 3) {
		case 0: return  __kernel_sindf(y);
		case 1: return  __kernel_cosdf(y);
		case 2: return  __kernel_sindf(-y);
		default:
			return -__kernel_cosdf(y);
	    }
	}
}
