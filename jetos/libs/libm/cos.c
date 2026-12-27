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
 * namespace.h, which renamed cos() to _cos() for weak aliases that were never
 * defined, so that nothing could call cos(), is no longer included, and the
 * dead __weak_alias blocks are removed; the code is no longer under
 * POK_NEEDS_LIBMATH, which is always defined (the library is always built).
 * Modified by Kirill Brazhnikov, 2026-12-16: high and low level requirements of
 * cos().
 * Modified by Kirill Brazhnikov, 2026-12-24: one space on each side of the
 * binary operators, also in the code that the comments quote; the bodies of if,
 * else and loops are in braces.
 * Modified by Kirill Brazhnikov, 2026-12-27: the comments use the present names
 * of the libraries.
 * The modifications are distributed under the POK licence
 * (BSD-2-Clause, see POK-LICENSE).
 */

/* @(#)s_cos.c 5.1 93/09/24 */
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
 * cos() of libm (fdlibm, from Sun Microsystems).
 */
/* cos(x)
 * Return cosine function of x.
 *
 * kernel function:
 *	__kernel_sin		... sine function on [-pi/4,pi/4]
 *	__kernel_cos		... cosine function on [-pi/4,pi/4]
 *	__ieee754_rem_pio2	... argument reduction routine
 *
 * Method.
 *      Let S,C and T denote the sin, cos and tan respectively on
 *	[-PI/4, +PI/4]. Reduce the argument x to y1+y2 = x-k*pi/2
 *	in [-pi/4 , +pi/4], and let n = k mod 4.
 *	We have
 *
 *          n        sin(x)      cos(x)        tan(x)
 *     ----------------------------------------------------------
 *	    0	       S	   C		 T
 *	    1	       C	  -S		-1/T
 *	    2	      -S	  -C		 T
 *	    3	      -C	   S		-1/T
 *     ----------------------------------------------------------
 *
 * Special cases:
 *      Let trig be any of sin, cos, or tan.
 *      trig(+-INF)  is NaN, with signals;
 *      trig(NaN)    is that NaN;
 *
 * Accuracy:
 *	TRIG(x) returns trig(x) nearly rounded
 */
#include <math.h>
#include "math_private.h"

/**
 * @funcname cos
 *
 * @description
 * Computes the cosine of x (C standard).
 *
 * @params
 * @table
 * @row{x, double, [in] The argument.}
 * @endtable
 *
 * @return The result.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{ix, int32_t, The high word of x}
 * @row{n, int32_t, A temporary of the computation}
 * @row{y, double[2], A temporary of the computation}
 * @row{z, double, A temporary of the computation}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBM_COS_COS_01}: If @p x is finite, @p cos() shall return the
 *   cosine of @p x, an angle in radians, within 2 ulp of the exact value when
 *   the rounding direction is to nearest.
 *   @traced_from{SRQ_LIBM_TRIG_005, SRQ_LIBM_GEN_007}
 *   @traces_to{LLRQ_LIBM_COS_COS_01, LLRQ_LIBM_COS_COS_03}
 * - @hlrid{HLRQ_LIBM_COS_COS_02}: If @p x is +0 or -0, @p cos() shall return 1.
 *   @traced_from{SRQ_LIBM_TRIG_005}
 *   @traces_to{LLRQ_LIBM_COS_COS_01}
 * - @hlrid{HLRQ_LIBM_COS_COS_03}: If @p x is an infinity, @p cos() shall return
 *   a NaN and raise @p{FE_INVALID}.
 *   @traced_from{SRQ_LIBM_TRIG_005}
 *   @traces_to{LLRQ_LIBM_COS_COS_02}
 * - @hlrid{HLRQ_LIBM_COS_COS_04}: If @p x is a NaN, @p cos() shall return a
 *   NaN.
 *   @traced_from{SRQ_LIBM_TRIG_005}
 *   @traces_to{LLRQ_LIBM_COS_COS_02}
 *
 * @llr
 * - @llrid{LLRQ_LIBM_COS_COS_01}: If @p ix, the high word of @p x without its
 *   sign bit, is not greater than @p{0x3fe921fb}, @p cos() shall call
 *   @p{__kernel_cos()} once with @p x and 0, and return its result.
 *   @traced_from{HLRQ_LIBM_COS_COS_01, HLRQ_LIBM_COS_COS_02}
 * - @llrid{LLRQ_LIBM_COS_COS_02}: If @p ix is at least @p{0x7ff00000} (@p x is
 *   an infinity or a NaN), @p cos() shall return @p{x - x}.
 *   @traced_from{HLRQ_LIBM_COS_COS_03, HLRQ_LIBM_COS_COS_04}
 * - @llrid{LLRQ_LIBM_COS_COS_03}: If @p ix is greater than @p{0x3fe921fb} and
 *   less than @p{0x7ff00000}, @p cos() shall call @p{__ieee754_rem_pio2()} once
 *   with @p x and @p y, and, with @p n the result, return the result of
 *   @p{__kernel_cos()} called once with @p{y[0]} and @p{y[1]} if @p{n & 3} is
 *   0, the negated result of @p{__kernel_sin()} called once with @p{y[0]},
 *   @p{y[1]} and 1 if it is 1, the negated result of @p{__kernel_cos()} if it
 *   is 2, and the result of @p{__kernel_sin()} if it is 3.
 *   @traced_from{HLRQ_LIBM_COS_COS_01}
 *
 * @design
 * 1. Set @p z to @p{0.0}. @llrref{LLRQ_LIBM_COS_COS_01},
 *    @llrref{LLRQ_LIBM_COS_COS_02}, @llrref{LLRQ_LIBM_COS_COS_03}
 * 2. Use the macro @p GET_HIGH_WORD() with the arguments @p ix and @p x.
 *    @llrref{LLRQ_LIBM_COS_COS_01}, @llrref{LLRQ_LIBM_COS_COS_02},
 *    @llrref{LLRQ_LIBM_COS_COS_03}
 * 3. Keep only the bits @p{0x7fffffff} of @p ix. @llrref{LLRQ_LIBM_COS_COS_01},
 *    @llrref{LLRQ_LIBM_COS_COS_02}, @llrref{LLRQ_LIBM_COS_COS_03}
 * 4. If @p ix is less than or equal to @p{0x3fe921fb}:
 *    @llrref{LLRQ_LIBM_COS_COS_01}
 *    1. Call @p{__kernel_cos()} with the arguments @p x and @p z, and return
 *       its result.
 * 5. Otherwise, if @p ix is greater than or equal to @p{0x7ff00000}:
 *    @llrref{LLRQ_LIBM_COS_COS_02}
 *    1. Return @p{x - x}.
 * 6. Otherwise: @llrref{LLRQ_LIBM_COS_COS_03}
 *    1. Call @p{__ieee754_rem_pio2()} with the arguments @p x and @p y, and
 *       store the result in @p n.
 *    2. Depending on @p{n & 3}:
 *       1. Case @p 0:
 *          1. Call @p{__kernel_cos()} with the arguments @p{y[0]} and @p{y[1]},
 *             and return its result.
 *       2. Case @p 1:
 *          1. Return @p{-__kernel_sin(y[0],y[1],1)}.
 *       3. Case @p 2:
 *          1. Return @p{-__kernel_cos(y[0],y[1])}.
 *       4. Otherwise (default):
 *          1. Call @p{__kernel_sin()} with the arguments @p{y[0]}, @p{y[1]} and
 *             @p 1, and return its result.
 *
 * @calls
 * - `__kernel_cos()`
 * - `__ieee754_rem_pio2()`
 * - `__kernel_sin()`
 */
double
cos(double x)
{
	double y[2],z = 0.0;
	int32_t n, ix;

    /* High word of x. */
	GET_HIGH_WORD(ix,x);

    /* |x| ~< pi/4 */
	ix &= 0x7fffffff;
	if(ix <= 0x3fe921fb) {
	    return __kernel_cos(x,z);
	}

    /* cos(Inf or NaN) is NaN */
	else if (ix >= 0x7ff00000) {
	    return x - x;
	}

    /* argument reduction needed */
	else {
	    n = __ieee754_rem_pio2(x,y);
	    switch(n & 3) {
		case 0: return  __kernel_cos(y[0],y[1]);
		case 1: return -__kernel_sin(y[0],y[1],1);
		case 2: return -__kernel_cos(y[0],y[1]);
		default:
		        return  __kernel_sin(y[0],y[1],1);
	    }
	}
}
