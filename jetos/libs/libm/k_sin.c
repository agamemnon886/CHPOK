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
 * Created by julien on Sat Jan 31 20:12:07 2009 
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
 * __kernel_sin().
 * Modified by Kirill Brazhnikov, 2026-12-24: one space on each side of the
 * binary operators, also in the code that the comments quote; the bodies of if,
 * else and loops are in braces.
 * Modified by Kirill Brazhnikov, 2026-12-27: the comments use the present names
 * of the libraries.
 * The modifications are distributed under the POK licence
 * (BSD-2-Clause, see POK-LICENSE).
 */

/* @(#)k_sin.c 5.1 93/09/24 */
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
 * @p{__kernel_sin()} of libm (fdlibm, from Sun Microsystems).
 */

/* __kernel_sin( x, y, iy)
 * kernel sin function on [-pi/4, pi/4], pi/4 ~ 0.7854
 * Input x is assumed to be bounded by ~pi/4 in magnitude.
 * Input y is the tail of x.
 * Input iy indicates whether y is 0. (if iy=0, y assume to be 0).
 *
 * Algorithm
 *	1. Since sin(-x) = -sin(x), we need only to consider positive x.
 *	2. if x < 2^-27 (hx<0x3e400000 0), return x with inexact if x!=0.
 *	3. sin(x) is approximated by a polynomial of degree 13 on
 *	   [0,pi/4]
 *		  	         3            13
 *	   	sin(x) ~ x + S1*x + ... + S6*x
 *	   where
 *
 * 	|sin(x)         2     4     6     8     10     12  |     -58
 * 	|----- - (1+S1*x +S2*x +S3*x +S4*x +S5*x  +S6*x   )| <= 2
 * 	|  x 					           |
 *
 *	4. sin(x+y) = sin(x) + sin'(x')*y
 *		    ~ sin(x) + (1-x*x/2)*y
 *	   For better accuracy, let
 *		     3      2      2      2      2
 *		r = x *(S2+x *(S3+x *(S4+x *(S5+x *S6))))
 *	   then                   3    2
 *		sin(x) = x + (S1*x + (x *(r-y/2)+y))
 */

#include <math.h>
#include "math_private.h"

static const double
half = 5.00000000000000000000e-01, /* 0x3FE00000, 0x00000000 */
S1 = -1.66666666666666324348e-01, /* 0xBFC55555, 0x55555549 */
S2 = 8.33333333332248946124e-03, /* 0x3F811111, 0x1110F8A6 */
S3 = -1.98412698298579493134e-04, /* 0xBF2A01A0, 0x19C161D5 */
S4 = 2.75573137070700676789e-06, /* 0x3EC71DE3, 0x57B1FE7D */
S5 = -2.50507602534068634195e-08, /* 0xBE5AE5E6, 0x8A2B9CEB */
S6 = 1.58969099521155010221e-10; /* 0x3DE5D93A, 0x5ACFD57C */

/**
 * @funcname __kernel_sin
 *
 * @description
 * The kernel sine of x + y on [-pi/4, pi/4] (y is the tail of x).
 *
 * @params
 * @table
 * @row{x, double, [in] The argument.}
 * @row{y, double, [in] The tail of x.}
 * @row{iy, int, [in] 0 if y is 0.}
 * @endtable
 *
 * @return The sine.
 *
 * @globals
 * @table
 * @row{S1, const double, A constant of the algorithm}
 * @row{S2, const double, A constant of the algorithm}
 * @row{S3, const double, A constant of the algorithm}
 * @row{S4, const double, A constant of the algorithm}
 * @row{S5, const double, A constant of the algorithm}
 * @row{S6, const double, A constant of the algorithm}
 * @row{half, const double, A constant of the algorithm}
 * @endtable
 *
 * @locals
 * @table
 * @row{ix, int32_t, The high word of x}
 * @row{r, double, A temporary of the computation}
 * @row{v, double, A temporary of the computation}
 * @row{z, double, A temporary of the computation}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBM_K_SIN___KERNEL_SIN_01}: If @p y is 0 or less in magnitude
 *   than half an ulp of @p x, and the magnitude of @p x is not greater than
 *   0x1.921fcp-1 (just above pi/4), and @p y is 0 if @p iy is 0,
 *   @p{__kernel_sin()} shall return the sine of @p x + @p y within 1 ulp of the
 *   exact value when the rounding direction is to nearest.
 *   @traced_from{SRQ_LIBM_TRIG_005, SRQ_LIBM_TRIG_006, SRQ_LIBM_GEN_007}
 *   @traces_to{LLRQ_LIBM_K_SIN___KERNEL_SIN_01,
 *     LLRQ_LIBM_K_SIN___KERNEL_SIN_02, LLRQ_LIBM_K_SIN___KERNEL_SIN_03}
 * - @hlrid{HLRQ_LIBM_K_SIN___KERNEL_SIN_02}: If @p x is +0 or -0,
 *   @p{__kernel_sin()} shall return @p x.
 *   @traced_from{SRQ_LIBM_TRIG_005, SRQ_LIBM_TRIG_006}
 *   @traces_to{LLRQ_LIBM_K_SIN___KERNEL_SIN_01}
 *
 * @llr
 * - @llrid{LLRQ_LIBM_K_SIN___KERNEL_SIN_01}: If @p ix, the high word of @p x
 *   without its sign bit, is less than @p{0x3e400000} (@p x converted to an int
 *   is then 0), @p{__kernel_sin()} shall return @p x.
 *   @traced_from{HLRQ_LIBM_K_SIN___KERNEL_SIN_01,
 *     HLRQ_LIBM_K_SIN___KERNEL_SIN_02}
 * - @llrid{LLRQ_LIBM_K_SIN___KERNEL_SIN_02}: If @p ix is at least
 *   @p{0x3e400000} and @p iy is 0, @p{__kernel_sin()} shall return
 *   @p{x + v * (S1 + z * r)}, with @p z the square of @p x, @p v @p{z * x} and
 *   @p r the polynomial of @p S2 to @p S6 in @p z.
 *   @traced_from{HLRQ_LIBM_K_SIN___KERNEL_SIN_01}
 * - @llrid{LLRQ_LIBM_K_SIN___KERNEL_SIN_03}: If @p ix is at least
 *   @p{0x3e400000} and @p iy is not 0, @p{__kernel_sin()} shall return
 *   @p{x - ((z * (half * y - v * r) - y) - v * S1)}, with @p z, @p v and @p r
 *   as when @p iy is 0.
 *   @traced_from{HLRQ_LIBM_K_SIN___KERNEL_SIN_01}
 *
 * @design
 * 1. Use the macro @p GET_HIGH_WORD() with the arguments @p ix and @p x.
 *    @llrref{LLRQ_LIBM_K_SIN___KERNEL_SIN_01},
 *    @llrref{LLRQ_LIBM_K_SIN___KERNEL_SIN_02},
 *    @llrref{LLRQ_LIBM_K_SIN___KERNEL_SIN_03}
 * 2. Keep only the bits @p{0x7fffffff} of @p ix.
 *    @llrref{LLRQ_LIBM_K_SIN___KERNEL_SIN_01},
 *    @llrref{LLRQ_LIBM_K_SIN___KERNEL_SIN_02},
 *    @llrref{LLRQ_LIBM_K_SIN___KERNEL_SIN_03}
 * 3. If @p ix is less than @p{0x3e400000}:
 *    @llrref{LLRQ_LIBM_K_SIN___KERNEL_SIN_01}
 *    1. If @p{(int)x} is equal to @p 0:
 *       1. Return @p x.
 * 4. Set @p z to @p{x * x}. @llrref{LLRQ_LIBM_K_SIN___KERNEL_SIN_02},
 *    @llrref{LLRQ_LIBM_K_SIN___KERNEL_SIN_03}
 * 5. Set @p v to @p{z * x}. @llrref{LLRQ_LIBM_K_SIN___KERNEL_SIN_02},
 *    @llrref{LLRQ_LIBM_K_SIN___KERNEL_SIN_03}
 * 6. Set @p r to @p{S2 + z * (S3 + z * (S4 + z * (S5 + z * S6)))}.
 *    @llrref{LLRQ_LIBM_K_SIN___KERNEL_SIN_02},
 *    @llrref{LLRQ_LIBM_K_SIN___KERNEL_SIN_03}
 * 7. If @p iy is equal to @p 0: @llrref{LLRQ_LIBM_K_SIN___KERNEL_SIN_02}
 *    1. Return @p{x + v * (S1 + z * r)}.
 * 8. Otherwise: @llrref{LLRQ_LIBM_K_SIN___KERNEL_SIN_03}
 *    1. Return @p{x - ((z * (half * y - v * r) - y) - v * S1)}.
 *
 * @calls
 * None.
 */
double
__kernel_sin(double x, double y, int iy)
{
	double z,r,v;
	int32_t ix;
	GET_HIGH_WORD(ix,x);
	ix &= 0x7fffffff;			/* high word of x */
	if(ix < 0x3e400000) {			/* |x| < 2**-27 */
	    if((int)x == 0) {			/* generate inexact */
		return x;
	    }
	}
	z = x * x;
	v = z * x;
	r = S2 + z * (S3 + z * (S4 + z * (S5 + z * S6)));
	if(iy == 0) {
	    return x + v * (S1 + z * r);
	} else {
	    return x - ((z * (half * y - v * r) - y) - v * S1);
	}
}
