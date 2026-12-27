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
 * Modified by Kirill Brazhnikov, 2026-12-18: the last interval of pone() and
 * qone() is chosen with a plain else (their callers give them an x of at least
 * 2), so that no path reads through the null pointers that p and q were set to
 * first; the headers of the two describe what they compute; high and low level
 * requirements of __ieee754_j1(), __ieee754_y1(), pone() and qone().
 * Modified by Kirill Brazhnikov, 2026-12-24: one space on each side of the
 * binary operators, also in the code that the comments quote; the bodies of if,
 * else and loops are in braces.
 * Modified by Kirill Brazhnikov, 2026-12-27: the comments use the present names
 * of the libraries.
 * The modifications are distributed under the POK licence
 * (BSD-2-Clause, see POK-LICENSE).
 */

/* @(#)e_j1.c 5.1 93/09/24 */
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
 * @p{__ieee754_j1()}, @p{__ieee754_y1()}, pone() and qone() of libm (fdlibm,
 * from Sun Microsystems).
 */
/* __ieee754_j1(x), __ieee754_y1(x)
 * Bessel function of the first and second kinds of order zero.
 * Method -- j1(x):
 *	1. For tiny x, we use j1(x) = x/2 - x^3/16 + x^5/384 - ...
 *	2. Reduce x to |x| since j1(x)=-j1(-x),  and
 *	   for x in (0,2)
 *		j1(x) = x/2 + x*z*R0/S0,  where z = x*x;
 *	   (precision:  |j1/x - 1/2 - R0/S0 |<2**-61.51 )
 *	   for x in (2,inf)
 * 		j1(x) = sqrt(2/(pi*x))*(p1(x)*cos(x1)-q1(x)*sin(x1))
 * 		y1(x) = sqrt(2/(pi*x))*(p1(x)*sin(x1)+q1(x)*cos(x1))
 * 	   where x1 = x-3*pi/4. It is better to compute sin(x1),cos(x1)
 *	   as follow:
 *		cos(x1) =  cos(x)cos(3pi/4)+sin(x)sin(3pi/4)
 *			=  1/sqrt(2) * (sin(x) - cos(x))
 *		sin(x1) =  sin(x)cos(3pi/4)-cos(x)sin(3pi/4)
 *			= -1/sqrt(2) * (sin(x) + cos(x))
 * 	   (To avoid cancellation, use
 *		sin(x) +- cos(x) = -cos(2x)/(sin(x) -+ cos(x))
 * 	    to compute the worse one.)
 *
 *	3 Special cases
 *		j1(nan)= nan
 *		j1(0) = 0
 *		j1(inf) = 0
 *
 * Method -- y1(x):
 *	1. screen out x<=0 cases: y1(0)=-inf, y1(x<0)=NaN
 *	2. For x<2.
 *	   Since
 *		y1(x) = 2/pi*(j1(x)*(ln(x/2)+Euler)-1/x-x/2+5/64*x^3-...)
 *	   therefore y1(x)-2/pi*j1(x)*ln(x)-1/x is an odd function.
 *	   We use the following function to approximate y1,
 *		y1(x) = x*U(z)/V(z) + (2/pi)*(j1(x)*ln(x)-1/x), z= x^2
 *	   where for x in [0,2] (abs err less than 2**-65.89)
 *		U(z) = U0[0] + U0[1]*z + ... + U0[4]*z^4
 *		V(z) = 1  + v0[0]*z + ... + v0[4]*z^5
 *	   Note: For tiny x, 1/x dominate y1 and hence
 *		y1(tiny) = -2/pi/tiny, (choose tiny<2**-54)
 *	3. For x>=2.
 * 		y1(x) = sqrt(2/(pi*x))*(p1(x)*sin(x1)+q1(x)*cos(x1))
 * 	   where x1 = x-3*pi/4. It is better to compute sin(x1),cos(x1)
 *	   by method mentioned above.
 */

#include <math.h>
#include "math_private.h"

static double pone(double), qone(double);

static const double
huge = 1e300,
one = 1.0,
invsqrtpi = 5.64189583547756279280e-01, /* 0x3FE20DD7, 0x50429B6D */
tpi = 6.36619772367581382433e-01, /* 0x3FE45F30, 0x6DC9C883 */
	/* R0/S0 on [0,2] */
r00 = -6.25000000000000000000e-02, /* 0xBFB00000, 0x00000000 */
r01 = 1.40705666955189706048e-03, /* 0x3F570D9F, 0x98472C61 */
r02 = -1.59955631084035597520e-05, /* 0xBEF0C5C6, 0xBA169668 */
r03 = 4.96727999609584448412e-08, /* 0x3E6AAAFA, 0x46CA0BD9 */
s01 = 1.91537599538363460805e-02, /* 0x3F939D0B, 0x12637E53 */
s02 = 1.85946785588630915560e-04, /* 0x3F285F56, 0xB9CDF664 */
s03 = 1.17718464042623683263e-06, /* 0x3EB3BFF8, 0x333F8498 */
s04 = 5.04636257076217042715e-09, /* 0x3E35AC88, 0xC97DFF2C */
s05 = 1.23542274426137913908e-11; /* 0x3DAB2ACF, 0xCFB97ED8 */

static const double zero = 0.0;

/**
 * @funcname __ieee754_j1
 *
 * @description
 * Computes the Bessel function of the first kind of order 1 of x: the IEEE 754
 * core of j1().
 *
 * @params
 * @table
 * @row{x, double, [in] The argument.}
 * @endtable
 *
 * @return The Bessel function of the first kind of order 1 of x.
 *
 * @globals
 * @table
 * @row{huge, const double, A constant of the algorithm}
 * @row{invsqrtpi, const double, A constant of the algorithm}
 * @row{one, const double, A constant of the algorithm}
 * @row{r00, const double, A constant of the algorithm}
 * @row{r01, const double, A constant of the algorithm}
 * @row{r02, const double, A constant of the algorithm}
 * @row{r03, const double, A constant of the algorithm}
 * @row{s01, const double, A constant of the algorithm}
 * @row{s02, const double, A constant of the algorithm}
 * @row{s03, const double, A constant of the algorithm}
 * @row{s04, const double, A constant of the algorithm}
 * @row{s05, const double, A constant of the algorithm}
 * @row{zero, const double, A constant of the algorithm}
 * @endtable
 *
 * @locals
 * @table
 * @row{c, double, A temporary of the computation}
 * @row{cc, double, A temporary of the computation}
 * @row{hx, int32_t, The high word of x}
 * @row{ix, int32_t, The high word of x without the sign bit}
 * @row{r, double, A temporary of the computation}
 * @row{s, double, A temporary of the computation}
 * @row{ss, double, A temporary of the computation}
 * @row{u, double, A temporary of the computation}
 * @row{v, double, A temporary of the computation}
 * @row{y, double, A temporary of the computation}
 * @row{z, double, A temporary of the computation}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBM_E_J1___IEEE754_J1_01}: If the magnitude of @p x is less
 *   than 0.5, @p{__ieee754_j1()} shall return the Bessel function of the first
 *   kind of order 1 of @p x within 1 ulp of the exact value when the rounding
 *   direction is to nearest.
 *   @traced_from{SRQ_LIBM_BESSEL_001, SRQ_LIBM_GEN_007}
 *   @traces_to{LLRQ_LIBM_E_J1___IEEE754_J1_02, LLRQ_LIBM_E_J1___IEEE754_J1_11,
 *     LLRQ_LIBM_E_J1___IEEE754_J1_12}
 * - @hlrid{HLRQ_LIBM_E_J1___IEEE754_J1_02}: If @p x is finite and its magnitude
 *   is at least 0.5, @p{__ieee754_j1()} shall return the Bessel function of the
 *   first kind of order 1 of @p x with an error not greater than 5 ulp of the
 *   larger of the magnitude of the exact value and @p{sqrt(2 / (pi * |x|))},
 *   the amplitude of its oscillation, when the rounding direction is to
 *   nearest.
 *   @traced_from{SRQ_LIBM_BESSEL_001, SRQ_LIBM_GEN_007}
 *   @traces_to{LLRQ_LIBM_E_J1___IEEE754_J1_02, LLRQ_LIBM_E_J1___IEEE754_J1_03,
 *     LLRQ_LIBM_E_J1___IEEE754_J1_04, LLRQ_LIBM_E_J1___IEEE754_J1_05,
 *     LLRQ_LIBM_E_J1___IEEE754_J1_06, LLRQ_LIBM_E_J1___IEEE754_J1_07,
 *     LLRQ_LIBM_E_J1___IEEE754_J1_08, LLRQ_LIBM_E_J1___IEEE754_J1_09,
 *     LLRQ_LIBM_E_J1___IEEE754_J1_10, LLRQ_LIBM_E_J1___IEEE754_J1_12}
 * - @hlrid{HLRQ_LIBM_E_J1___IEEE754_J1_03}: If @p x is +0 or -0,
 *   @p{__ieee754_j1()} shall return @p x.
 *   @traced_from{SRQ_LIBM_BESSEL_001}
 *   @traces_to{LLRQ_LIBM_E_J1___IEEE754_J1_02, LLRQ_LIBM_E_J1___IEEE754_J1_11}
 * - @hlrid{HLRQ_LIBM_E_J1___IEEE754_J1_04}: If @p x is +infinity,
 *   @p{__ieee754_j1()} shall return +0.
 *   @traced_from{SRQ_LIBM_BESSEL_001}
 *   @traces_to{LLRQ_LIBM_E_J1___IEEE754_J1_01}
 * - @hlrid{HLRQ_LIBM_E_J1___IEEE754_J1_05}: If @p x is -infinity,
 *   @p{__ieee754_j1()} shall return -0.
 *   @traced_from{SRQ_LIBM_BESSEL_001}
 *   @traces_to{LLRQ_LIBM_E_J1___IEEE754_J1_01}
 * - @hlrid{HLRQ_LIBM_E_J1___IEEE754_J1_06}: If @p x is a NaN,
 *   @p{__ieee754_j1()} shall return a NaN.
 *   @traced_from{SRQ_LIBM_BESSEL_001}
 *   @traces_to{LLRQ_LIBM_E_J1___IEEE754_J1_01}
 *
 * @llr
 * - @llrid{LLRQ_LIBM_E_J1___IEEE754_J1_01}: If @p ix, the high word of @p x
 *   without its sign bit, is at least @p{0x7ff00000} (@p x is an infinity or a
 *   NaN), @p{__ieee754_j1()} shall return @p{one / x}.
 *   @traced_from{HLRQ_LIBM_E_J1___IEEE754_J1_04,
 *     HLRQ_LIBM_E_J1___IEEE754_J1_05, HLRQ_LIBM_E_J1___IEEE754_J1_06}
 * - @llrid{LLRQ_LIBM_E_J1___IEEE754_J1_02}: If @p ix, the high word of @p x
 *   without its sign bit, is less than @p{0x7ff00000} (@p x is finite),
 *   @p{__ieee754_j1()} shall call @p fabs() once with @p x and set @p y to its
 *   result.
 *   @traced_from{HLRQ_LIBM_E_J1___IEEE754_J1_01,
 *     HLRQ_LIBM_E_J1___IEEE754_J1_02, HLRQ_LIBM_E_J1___IEEE754_J1_03}
 * - @llrid{LLRQ_LIBM_E_J1___IEEE754_J1_03}: If @p ix is at least @p{0x40000000}
 *   and less than @p{0x7ff00000} (the magnitude of @p x is at least 2 and
 *   finite), @p{__ieee754_j1()} shall call @p sin() and @p cos() once each with
 *   @p y, set @p s and @p c to their results, @p ss to @p{-s - c} and @p cc to
 *   @p{s - c}.
 *   @traced_from{HLRQ_LIBM_E_J1___IEEE754_J1_02}
 * - @llrid{LLRQ_LIBM_E_J1___IEEE754_J1_04}: If and only if @p ix is at least
 *   @p{0x40000000} and less than @p{0x7fe00000}, @p{__ieee754_j1()} shall call
 *   @p cos() once with @p{y + y} and set @p z to its result.
 *   @traced_from{HLRQ_LIBM_E_J1___IEEE754_J1_02}
 * - @llrid{LLRQ_LIBM_E_J1___IEEE754_J1_05}: If @p ix is at least @p{0x40000000}
 *   and less than @p{0x7fe00000} and @p{s * c} is greater than @p{zero},
 *   @p{__ieee754_j1()} shall set @p cc to @p{z / ss}.
 *   @traced_from{HLRQ_LIBM_E_J1___IEEE754_J1_02}
 * - @llrid{LLRQ_LIBM_E_J1___IEEE754_J1_06}: If @p ix is at least @p{0x40000000}
 *   and less than @p{0x7fe00000} and @p{s * c} is not greater than @p{zero},
 *   @p{__ieee754_j1()} shall set @p ss to @p{z / cc}.
 *   @traced_from{HLRQ_LIBM_E_J1___IEEE754_J1_02}
 * - @llrid{LLRQ_LIBM_E_J1___IEEE754_J1_07}: If @p ix is greater than
 *   @p{0x48000000} and less than @p{0x7ff00000}, @p{__ieee754_j1()} shall call
 *   @p sqrt() once with @p y and set @p z to @p{(invsqrtpi * cc) / sqrt(y)}.
 *   @traced_from{HLRQ_LIBM_E_J1___IEEE754_J1_02}
 * - @llrid{LLRQ_LIBM_E_J1___IEEE754_J1_08}: If @p ix is at least @p{0x40000000}
 *   and not greater than @p{0x48000000}, @p{__ieee754_j1()} shall call
 *   @p pone() and @p qone() once each with @p y, set @p u and @p v to their
 *   results, call @p sqrt() once with @p y and set @p z to
 *   @p{invsqrtpi * (u * cc - v * ss) / sqrt(y)}.
 *   @traced_from{HLRQ_LIBM_E_J1___IEEE754_J1_02}
 * - @llrid{LLRQ_LIBM_E_J1___IEEE754_J1_09}: If @p ix is at least @p{0x40000000}
 *   and less than @p{0x7ff00000} and @p hx, the high word of @p x, is less than
 *   0, @p{__ieee754_j1()} shall return @p{-z}.
 *   @traced_from{HLRQ_LIBM_E_J1___IEEE754_J1_02}
 * - @llrid{LLRQ_LIBM_E_J1___IEEE754_J1_10}: If @p ix is at least @p{0x40000000}
 *   and less than @p{0x7ff00000} and @p hx is not less than 0,
 *   @p{__ieee754_j1()} shall return @p z.
 *   @traced_from{HLRQ_LIBM_E_J1___IEEE754_J1_02}
 * - @llrid{LLRQ_LIBM_E_J1___IEEE754_J1_11}: If @p ix is less than
 *   @p{0x3e400000} (the magnitude of @p x is less than 2 raised to the power
 *   -27; @p{huge + x} is then greater than @p{one}), @p{__ieee754_j1()} shall
 *   return @p{0.5 * x}.
 *   @traced_from{HLRQ_LIBM_E_J1___IEEE754_J1_01,
 *     HLRQ_LIBM_E_J1___IEEE754_J1_03}
 * - @llrid{LLRQ_LIBM_E_J1___IEEE754_J1_12}: If @p ix is at least @p{0x3e400000}
 *   and less than @p{0x40000000}, @p{__ieee754_j1()} shall set @p z to @p{x *
 *   x}, @p r to @p{z * (r00 + z * (r01 + z * (r02 + z * r03)))} times @p x and
 *   @p s to @p{one + z * (s01 + z * (s02 + z * (s03 + z * (s04 + z * s05))))},
 *   and return @p{(x * 0.5 + r / s)}.
 *   @traced_from{HLRQ_LIBM_E_J1___IEEE754_J1_01,
 *     HLRQ_LIBM_E_J1___IEEE754_J1_02}
 *
 * @design
 * 1. Use the macro @p GET_HIGH_WORD() with the arguments @p hx and @p x.
 *    @llrref{LLRQ_LIBM_E_J1___IEEE754_J1_01},
 *    @llrref{LLRQ_LIBM_E_J1___IEEE754_J1_02},
 *    @llrref{LLRQ_LIBM_E_J1___IEEE754_J1_03},
 *    @llrref{LLRQ_LIBM_E_J1___IEEE754_J1_04},
 *    @llrref{LLRQ_LIBM_E_J1___IEEE754_J1_05},
 *    @llrref{LLRQ_LIBM_E_J1___IEEE754_J1_06},
 *    @llrref{LLRQ_LIBM_E_J1___IEEE754_J1_07},
 *    @llrref{LLRQ_LIBM_E_J1___IEEE754_J1_08},
 *    @llrref{LLRQ_LIBM_E_J1___IEEE754_J1_09},
 *    @llrref{LLRQ_LIBM_E_J1___IEEE754_J1_10},
 *    @llrref{LLRQ_LIBM_E_J1___IEEE754_J1_11},
 *    @llrref{LLRQ_LIBM_E_J1___IEEE754_J1_12}
 * 2. Set @p ix to @p{hx & 0x7fffffff}. @llrref{LLRQ_LIBM_E_J1___IEEE754_J1_01},
 *    @llrref{LLRQ_LIBM_E_J1___IEEE754_J1_02},
 *    @llrref{LLRQ_LIBM_E_J1___IEEE754_J1_03},
 *    @llrref{LLRQ_LIBM_E_J1___IEEE754_J1_04},
 *    @llrref{LLRQ_LIBM_E_J1___IEEE754_J1_05},
 *    @llrref{LLRQ_LIBM_E_J1___IEEE754_J1_06},
 *    @llrref{LLRQ_LIBM_E_J1___IEEE754_J1_07},
 *    @llrref{LLRQ_LIBM_E_J1___IEEE754_J1_08},
 *    @llrref{LLRQ_LIBM_E_J1___IEEE754_J1_09},
 *    @llrref{LLRQ_LIBM_E_J1___IEEE754_J1_10},
 *    @llrref{LLRQ_LIBM_E_J1___IEEE754_J1_11},
 *    @llrref{LLRQ_LIBM_E_J1___IEEE754_J1_12}
 * 3. If @p ix is greater than or equal to @p{0x7ff00000}:
 *    @llrref{LLRQ_LIBM_E_J1___IEEE754_J1_01}
 *    1. Return @p{one / x}.
 * 4. Call @p fabs() with the argument @p x, and store the result in @p y.
 *    @llrref{LLRQ_LIBM_E_J1___IEEE754_J1_02}
 * 5. If @p ix is greater than or equal to @p{0x40000000}:
 *    @llrref{LLRQ_LIBM_E_J1___IEEE754_J1_03},
 *    @llrref{LLRQ_LIBM_E_J1___IEEE754_J1_04},
 *    @llrref{LLRQ_LIBM_E_J1___IEEE754_J1_05},
 *    @llrref{LLRQ_LIBM_E_J1___IEEE754_J1_06},
 *    @llrref{LLRQ_LIBM_E_J1___IEEE754_J1_07},
 *    @llrref{LLRQ_LIBM_E_J1___IEEE754_J1_08},
 *    @llrref{LLRQ_LIBM_E_J1___IEEE754_J1_09},
 *    @llrref{LLRQ_LIBM_E_J1___IEEE754_J1_10}
 *    1. Call @p sin() with the argument @p y, and store the result in @p s.
 *       @llrref{LLRQ_LIBM_E_J1___IEEE754_J1_03}
 *    2. Call @p cos() with the argument @p y, and store the result in @p c.
 *       @llrref{LLRQ_LIBM_E_J1___IEEE754_J1_03}
 *    3. Set @p ss to @p{-s - c}. @llrref{LLRQ_LIBM_E_J1___IEEE754_J1_03}
 *    4. Set @p cc to @p{s - c}. @llrref{LLRQ_LIBM_E_J1___IEEE754_J1_03}
 *    5. If @p ix is less than @p{0x7fe00000}:
 *       @llrref{LLRQ_LIBM_E_J1___IEEE754_J1_04},
 *       @llrref{LLRQ_LIBM_E_J1___IEEE754_J1_05},
 *       @llrref{LLRQ_LIBM_E_J1___IEEE754_J1_06}
 *       1. Call @p cos() with the argument @p{y + y}, and store the result in
 *          @p z. @llrref{LLRQ_LIBM_E_J1___IEEE754_J1_04}
 *       2. If @p{(s * c)} is greater than @p{zero}:
 *          @llrref{LLRQ_LIBM_E_J1___IEEE754_J1_05}
 *          1. Set @p cc to @p{z / ss}.
 *       3. Otherwise: @llrref{LLRQ_LIBM_E_J1___IEEE754_J1_06}
 *          1. Set @p ss to @p{z / cc}.
 *    6. If @p ix is greater than @p{0x48000000}:
 *       @llrref{LLRQ_LIBM_E_J1___IEEE754_J1_07}
 *       1. Set @p z to @p{(invsqrtpi * cc) / sqrt(y)}.
 *    7. Otherwise: @llrref{LLRQ_LIBM_E_J1___IEEE754_J1_08}
 *       1. Call @p pone() with the argument @p y, and store the result in @p u.
 *       2. Call @p qone() with the argument @p y, and store the result in @p v.
 *       3. Set @p z to @p{invsqrtpi * (u * cc - v * ss) / sqrt(y)}.
 *    8. If @p hx is less than @p 0: @llrref{LLRQ_LIBM_E_J1___IEEE754_J1_09}
 *       1. Return @p{-z}.
 *    9. Otherwise: @llrref{LLRQ_LIBM_E_J1___IEEE754_J1_10}
 *       1. Return @p z.
 * 6. If @p ix is less than @p{0x3e400000}:
 *    @llrref{LLRQ_LIBM_E_J1___IEEE754_J1_11}
 *    1. If @p{huge + x} is greater than @p{one}:
 *       1. Return @p{0.5 * x}.
 * 7. Set @p z to @p{x * x}. @llrref{LLRQ_LIBM_E_J1___IEEE754_J1_12}
 * 8. Set @p r to @p{z * (r00 + z * (r01 + z * (r02 + z * r03)))}.
 *    @llrref{LLRQ_LIBM_E_J1___IEEE754_J1_12}
 * 9. Set @p s to @p{one + z * (s01 + z * (s02 + z * (s03 + z * (s04 + z *
 *    s05))))}. @llrref{LLRQ_LIBM_E_J1___IEEE754_J1_12}
 * 10. Multiply @p r by @p x. @llrref{LLRQ_LIBM_E_J1___IEEE754_J1_12}
 * 11. Return @p{(x * 0.5 + r / s)}. @llrref{LLRQ_LIBM_E_J1___IEEE754_J1_12}
 *
 * @calls
 * - fabs()
 * - sin()
 * - cos()
 * - sqrt()
 * - pone()
 * - qone()
 */
double
__ieee754_j1(double x)
{
	double z, s,c,ss,cc,r,u,v,y;
	int32_t hx,ix;

	GET_HIGH_WORD(hx,x);
	ix = hx & 0x7fffffff;
	if(ix >= 0x7ff00000) {
	    return one / x;
	}
	y = fabs(x);
	if(ix >= 0x40000000) {	/* |x| >= 2.0 */
		s = sin(y);
		c = cos(y);
		ss = -s - c;
		cc = s - c;
		if(ix < 0x7fe00000) {  /* make sure y+y not overflow */
		    z = cos(y + y);
		    if ((s * c) > zero) {
			cc = z / ss;
		    } else {
			ss = z / cc;
		    }
		}
	/*
	 * j1(x) = 1/sqrt(pi) * (P(1,x)*cc - Q(1,x)*ss) / sqrt(x)
	 * y1(x) = 1/sqrt(pi) * (P(1,x)*ss + Q(1,x)*cc) / sqrt(x)
	 */
		if(ix > 0x48000000) {
		    z = (invsqrtpi * cc) / sqrt(y);
		} else {
		    u = pone(y); v = qone(y);
		    z = invsqrtpi * (u * cc - v * ss) / sqrt(y);
		}
		if(hx < 0) {
		    return -z;
		} else {
		    return  z;
		}
	}
	if(ix < 0x3e400000) {	/* |x|<2**-27 */
	    if(huge + x > one) {
		return 0.5 * x;/* inexact if x!=0 necessary */
	    }
	}
	z = x * x;
	r = z * (r00 + z * (r01 + z * (r02 + z * r03)));
	s = one + z * (s01 + z * (s02 + z * (s03 + z * (s04 + z * s05))));
	r *= x;
	return(x * 0.5 + r / s);
}

static const double U0[5] = {
 -1.96057090646238940668e-01, /* 0xBFC91866, 0x143CBC8A */
  5.04438716639811282616e-02, /* 0x3FA9D3C7, 0x76292CD1 */
 -1.91256895875763547298e-03, /* 0xBF5F55E5, 0x4844F50F */
  2.35252600561610495928e-05, /* 0x3EF8AB03, 0x8FA6B88E */
 -9.19099158039878874504e-08, /* 0xBE78AC00, 0x569105B8 */
};
static const double V0[5] = {
  1.99167318236649903973e-02, /* 0x3F94650D, 0x3F4DA9F0 */
  2.02552581025135171496e-04, /* 0x3F2A8C89, 0x6C257764 */
  1.35608801097516229404e-06, /* 0x3EB6C05A, 0x894E8CA6 */
  6.22741452364621501295e-09, /* 0x3E3ABF1D, 0x5BA69A86 */
  1.66559246207992079114e-11, /* 0x3DB25039, 0xDACA772A */
};

/**
 * @funcname __ieee754_y1
 *
 * @description
 * Computes the Bessel function of the second kind of order 1 of x: the IEEE 754
 * core of y1().
 *
 * @params
 * @table
 * @row{x, double, [in] The argument.}
 * @endtable
 *
 * @return The Bessel function of the second kind of order 1 of x.
 *
 * @globals
 * @table
 * @row{U0, const double[5], A constant of the algorithm}
 * @row{V0, const double[5], A constant of the algorithm}
 * @row{invsqrtpi, const double, A constant of the algorithm}
 * @row{one, const double, A constant of the algorithm}
 * @row{tpi, const double, A constant of the algorithm}
 * @row{zero, const double, A constant of the algorithm}
 * @endtable
 *
 * @locals
 * @table
 * @row{c, double, A temporary of the computation}
 * @row{cc, double, A temporary of the computation}
 * @row{hx, int32_t, The high word of x}
 * @row{ix, int32_t, A temporary of the computation}
 * @row{lx, int32_t, The low word of x}
 * @row{s, double, A temporary of the computation}
 * @row{ss, double, A temporary of the computation}
 * @row{u, double, A temporary of the computation}
 * @row{v, double, A temporary of the computation}
 * @row{z, double, A temporary of the computation}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBM_E_J1___IEEE754_Y1_01}: If @p x is positive and less than
 *   0.5 and the magnitude of the Bessel function of the second kind of order 1
 *   of @p x is not greater than the largest finite double, @p{__ieee754_y1()}
 *   shall return that function within 3 ulp of the exact value when the
 *   rounding direction is to nearest.
 *   @traced_from{SRQ_LIBM_BESSEL_002, SRQ_LIBM_GEN_007}
 *   @traces_to{LLRQ_LIBM_E_J1___IEEE754_Y1_10, LLRQ_LIBM_E_J1___IEEE754_Y1_11}
 * - @hlrid{HLRQ_LIBM_E_J1___IEEE754_Y1_02}: If @p x is finite and at least 0.5,
 *   @p{__ieee754_y1()} shall return the Bessel function of the second kind of
 *   order 1 of @p x with an error not greater than 5 ulp of the larger of the
 *   magnitude of the exact value and @p{sqrt(2 / (pi * |x|))}, the amplitude of
 *   its oscillation, when the rounding direction is to nearest.
 *   @traced_from{SRQ_LIBM_BESSEL_002, SRQ_LIBM_GEN_007}
 *   @traces_to{LLRQ_LIBM_E_J1___IEEE754_Y1_04, LLRQ_LIBM_E_J1___IEEE754_Y1_05,
 *     LLRQ_LIBM_E_J1___IEEE754_Y1_06, LLRQ_LIBM_E_J1___IEEE754_Y1_07,
 *     LLRQ_LIBM_E_J1___IEEE754_Y1_08, LLRQ_LIBM_E_J1___IEEE754_Y1_09,
 *     LLRQ_LIBM_E_J1___IEEE754_Y1_11}
 * - @hlrid{HLRQ_LIBM_E_J1___IEEE754_Y1_03}: If @p x is +0 or -0,
 *   @p{__ieee754_y1()} shall return @p{-HUGE_VAL} and raise @p{FE_DIVBYZERO}.
 *   @traced_from{SRQ_LIBM_BESSEL_002}
 *   @traces_to{LLRQ_LIBM_E_J1___IEEE754_Y1_02}
 * - @hlrid{HLRQ_LIBM_E_J1___IEEE754_Y1_04}: If @p x is less than 0,
 *   @p{__ieee754_y1()} shall return a NaN and raise @p{FE_INVALID}.
 *   @traced_from{SRQ_LIBM_BESSEL_002}
 *   @traces_to{LLRQ_LIBM_E_J1___IEEE754_Y1_01, LLRQ_LIBM_E_J1___IEEE754_Y1_03}
 * - @hlrid{HLRQ_LIBM_E_J1___IEEE754_Y1_05}: If @p x is +infinity,
 *   @p{__ieee754_y1()} shall return +0.
 *   @traced_from{SRQ_LIBM_BESSEL_002}
 *   @traces_to{LLRQ_LIBM_E_J1___IEEE754_Y1_01}
 * - @hlrid{HLRQ_LIBM_E_J1___IEEE754_Y1_06}: If @p x is a NaN,
 *   @p{__ieee754_y1()} shall return a NaN.
 *   @traced_from{SRQ_LIBM_BESSEL_002}
 *   @traces_to{LLRQ_LIBM_E_J1___IEEE754_Y1_01}
 * - @hlrid{HLRQ_LIBM_E_J1___IEEE754_Y1_07}: If @p x is positive and the
 *   magnitude of the Bessel function of the second kind of order 1 of @p x is
 *   greater than the largest finite double, @p{__ieee754_y1()} shall return
 *   @p{-HUGE_VAL} and raise @p{FE_OVERFLOW}, when the rounding direction is to
 *   nearest.
 *   @traced_from{SRQ_LIBM_BESSEL_002}
 *   @traces_to{LLRQ_LIBM_E_J1___IEEE754_Y1_10}
 *
 * @llr
 * - @llrid{LLRQ_LIBM_E_J1___IEEE754_Y1_01}: If @p ix, the high word of @p x
 *   without its sign bit, is at least @p{0x7ff00000} (@p x is an infinity or a
 *   NaN), @p{__ieee754_y1()} shall return @p{one / (x + x * x)}.
 *   @traced_from{HLRQ_LIBM_E_J1___IEEE754_Y1_04,
 *     HLRQ_LIBM_E_J1___IEEE754_Y1_05, HLRQ_LIBM_E_J1___IEEE754_Y1_06}
 * - @llrid{LLRQ_LIBM_E_J1___IEEE754_Y1_02}: If @p{(ix | lx)}, the high word of
 *   @p x without its sign bit or'ed with its low word, is 0 (@p x is +0 or -0),
 *   @p{__ieee754_y1()} shall return @p{-one / zero}.
 *   @traced_from{HLRQ_LIBM_E_J1___IEEE754_Y1_03}
 * - @llrid{LLRQ_LIBM_E_J1___IEEE754_Y1_03}: If @p hx, the high word of @p x, is
 *   less than 0, @p x is not -0 and @p ix is less than @p{0x7ff00000} (@p x is
 *   negative and finite), @p{__ieee754_y1()} shall return @p{zero / zero}.
 *   @traced_from{HLRQ_LIBM_E_J1___IEEE754_Y1_04}
 * - @llrid{LLRQ_LIBM_E_J1___IEEE754_Y1_04}: If @p x is positive and finite and
 *   @p ix is at least @p{0x40000000} (@p x is at least 2), @p{__ieee754_y1()}
 *   shall call @p sin() and @p cos() once each with @p x, set @p s and @p c to
 *   their results, @p ss to @p{-s - c} and @p cc to @p{s - c}.
 *   @traced_from{HLRQ_LIBM_E_J1___IEEE754_Y1_02}
 * - @llrid{LLRQ_LIBM_E_J1___IEEE754_Y1_05}: If and only if @p x is positive and
 *   @p ix is at least @p{0x40000000} and less than @p{0x7fe00000},
 *   @p{__ieee754_y1()} shall call @p cos() once with @p{x + x} and set @p z to
 *   its result.
 *   @traced_from{HLRQ_LIBM_E_J1___IEEE754_Y1_02}
 * - @llrid{LLRQ_LIBM_E_J1___IEEE754_Y1_06}: If @p x is positive, @p ix is at
 *   least @p{0x40000000} and less than @p{0x7fe00000} and @p{s * c} is greater
 *   than @p{zero}, @p{__ieee754_y1()} shall set @p cc to @p{z / ss}.
 *   @traced_from{HLRQ_LIBM_E_J1___IEEE754_Y1_02}
 * - @llrid{LLRQ_LIBM_E_J1___IEEE754_Y1_07}: If @p x is positive, @p ix is at
 *   least @p{0x40000000} and less than @p{0x7fe00000} and @p{s * c} is not
 *   greater than @p{zero}, @p{__ieee754_y1()} shall set @p ss to @p{z / cc}.
 *   @traced_from{HLRQ_LIBM_E_J1___IEEE754_Y1_02}
 * - @llrid{LLRQ_LIBM_E_J1___IEEE754_Y1_08}: If @p x is positive and finite and
 *   @p ix is greater than @p{0x48000000}, @p{__ieee754_y1()} shall call
 *   @p sqrt() once with @p x and return @p{(invsqrtpi * ss) / sqrt(x)}.
 *   @traced_from{HLRQ_LIBM_E_J1___IEEE754_Y1_02}
 * - @llrid{LLRQ_LIBM_E_J1___IEEE754_Y1_09}: If @p x is positive and @p ix is at
 *   least @p{0x40000000} and not greater than @p{0x48000000},
 *   @p{__ieee754_y1()} shall call @p pone() and @p qone() once each with @p x,
 *   set @p u and @p v to their results, call @p sqrt() once with @p x and
 *   return @p{invsqrtpi * (u * ss + v * cc) / sqrt(x)}.
 *   @traced_from{HLRQ_LIBM_E_J1___IEEE754_Y1_02}
 * - @llrid{LLRQ_LIBM_E_J1___IEEE754_Y1_10}: If @p x is positive and @p ix is
 *   not greater than @p{0x3c900000} (@p x is not greater than 2 raised to the
 *   power -54), @p{__ieee754_y1()} shall return @p{(-tpi / x)}.
 *   @traced_from{HLRQ_LIBM_E_J1___IEEE754_Y1_01,
 *     HLRQ_LIBM_E_J1___IEEE754_Y1_07}
 * - @llrid{LLRQ_LIBM_E_J1___IEEE754_Y1_11}: If @p x is positive and @p ix is
 *   greater than @p{0x3c900000} and less than @p{0x40000000},
 *   @p{__ieee754_y1()} shall set @p z to @p{x * x}, @p u to
 *   @p{U0[0] + z * (U0[1] + z * (U0[2] + z * (U0[3] + z * U0[4])))} and @p v to
 *   @p{one + z * (V0[0] + z * (V0[1] + z * (V0[2] + z * (V0[3] + z *
 *   V0[4]))))}, call @p{__ieee754_j1()} and @p{__ieee754_log()} once each with
 *   @p x, and return @p{(x * (u / v) + tpi * (__ieee754_j1(x) *
 *   __ieee754_log(x) - one / x))}.
 *   @traced_from{HLRQ_LIBM_E_J1___IEEE754_Y1_01,
 *     HLRQ_LIBM_E_J1___IEEE754_Y1_02}
 *
 * @design
 * 1. Use the macro @p EXTRACT_WORDS() with the arguments @p hx, @p lx and @p x.
 *    @llrref{LLRQ_LIBM_E_J1___IEEE754_Y1_01},
 *    @llrref{LLRQ_LIBM_E_J1___IEEE754_Y1_02},
 *    @llrref{LLRQ_LIBM_E_J1___IEEE754_Y1_03},
 *    @llrref{LLRQ_LIBM_E_J1___IEEE754_Y1_04},
 *    @llrref{LLRQ_LIBM_E_J1___IEEE754_Y1_05},
 *    @llrref{LLRQ_LIBM_E_J1___IEEE754_Y1_06},
 *    @llrref{LLRQ_LIBM_E_J1___IEEE754_Y1_07},
 *    @llrref{LLRQ_LIBM_E_J1___IEEE754_Y1_08},
 *    @llrref{LLRQ_LIBM_E_J1___IEEE754_Y1_09},
 *    @llrref{LLRQ_LIBM_E_J1___IEEE754_Y1_10},
 *    @llrref{LLRQ_LIBM_E_J1___IEEE754_Y1_11}
 * 2. Set @p ix to @p{0x7fffffff & hx}. @llrref{LLRQ_LIBM_E_J1___IEEE754_Y1_01},
 *    @llrref{LLRQ_LIBM_E_J1___IEEE754_Y1_02},
 *    @llrref{LLRQ_LIBM_E_J1___IEEE754_Y1_03},
 *    @llrref{LLRQ_LIBM_E_J1___IEEE754_Y1_04},
 *    @llrref{LLRQ_LIBM_E_J1___IEEE754_Y1_05},
 *    @llrref{LLRQ_LIBM_E_J1___IEEE754_Y1_06},
 *    @llrref{LLRQ_LIBM_E_J1___IEEE754_Y1_07},
 *    @llrref{LLRQ_LIBM_E_J1___IEEE754_Y1_08},
 *    @llrref{LLRQ_LIBM_E_J1___IEEE754_Y1_09},
 *    @llrref{LLRQ_LIBM_E_J1___IEEE754_Y1_10},
 *    @llrref{LLRQ_LIBM_E_J1___IEEE754_Y1_11}
 * 3. If @p ix is greater than or equal to @p{0x7ff00000}:
 *    @llrref{LLRQ_LIBM_E_J1___IEEE754_Y1_01}
 *    1. Return @p{one / (x + x * x)}.
 * 4. If @p{(ix | lx)} is equal to @p 0: @llrref{LLRQ_LIBM_E_J1___IEEE754_Y1_02}
 *    1. Return @p{-one / zero}.
 * 5. If @p hx is less than @p 0: @llrref{LLRQ_LIBM_E_J1___IEEE754_Y1_03}
 *    1. Return @p{zero / zero}.
 * 6. If @p ix is greater than or equal to @p{0x40000000}:
 *    @llrref{LLRQ_LIBM_E_J1___IEEE754_Y1_04},
 *    @llrref{LLRQ_LIBM_E_J1___IEEE754_Y1_05},
 *    @llrref{LLRQ_LIBM_E_J1___IEEE754_Y1_06},
 *    @llrref{LLRQ_LIBM_E_J1___IEEE754_Y1_07},
 *    @llrref{LLRQ_LIBM_E_J1___IEEE754_Y1_08},
 *    @llrref{LLRQ_LIBM_E_J1___IEEE754_Y1_09}
 *    1. Call @p sin() with the argument @p x, and store the result in @p s.
 *       @llrref{LLRQ_LIBM_E_J1___IEEE754_Y1_04}
 *    2. Call @p cos() with the argument @p x, and store the result in @p c.
 *       @llrref{LLRQ_LIBM_E_J1___IEEE754_Y1_04}
 *    3. Set @p ss to @p{-s - c}. @llrref{LLRQ_LIBM_E_J1___IEEE754_Y1_04}
 *    4. Set @p cc to @p{s - c}. @llrref{LLRQ_LIBM_E_J1___IEEE754_Y1_04}
 *    5. If @p ix is less than @p{0x7fe00000}:
 *       @llrref{LLRQ_LIBM_E_J1___IEEE754_Y1_05},
 *       @llrref{LLRQ_LIBM_E_J1___IEEE754_Y1_06},
 *       @llrref{LLRQ_LIBM_E_J1___IEEE754_Y1_07}
 *       1. Call @p cos() with the argument @p{x + x}, and store the result in
 *          @p z. @llrref{LLRQ_LIBM_E_J1___IEEE754_Y1_05}
 *       2. If @p{(s * c)} is greater than @p{zero}:
 *          @llrref{LLRQ_LIBM_E_J1___IEEE754_Y1_06}
 *          1. Set @p cc to @p{z / ss}.
 *       3. Otherwise: @llrref{LLRQ_LIBM_E_J1___IEEE754_Y1_07}
 *          1. Set @p ss to @p{z / cc}.
 *    6. If @p ix is greater than @p{0x48000000}:
 *       @llrref{LLRQ_LIBM_E_J1___IEEE754_Y1_08}
 *       1. Set @p z to @p{(invsqrtpi * ss) / sqrt(x)}.
 *    7. Otherwise: @llrref{LLRQ_LIBM_E_J1___IEEE754_Y1_09}
 *       1. Call @p pone() with the argument @p x, and store the result in @p u.
 *       2. Call @p qone() with the argument @p x, and store the result in @p v.
 *       3. Set @p z to @p{invsqrtpi * (u * ss + v * cc) / sqrt(x)}.
 *    8. Return @p z. @llrref{LLRQ_LIBM_E_J1___IEEE754_Y1_08},
 *       @llrref{LLRQ_LIBM_E_J1___IEEE754_Y1_09}
 * 7. If @p ix is less than or equal to @p{0x3c900000}:
 *    @llrref{LLRQ_LIBM_E_J1___IEEE754_Y1_10}
 *    1. Return @p{(-tpi / x)}.
 * 8. Set @p z to @p{x * x}. @llrref{LLRQ_LIBM_E_J1___IEEE754_Y1_11}
 * 9. Set @p u to @p{U0[0] + z * (U0[1] + z * (U0[2] + z * (U0[3] + z *
 *    U0[4])))}. @llrref{LLRQ_LIBM_E_J1___IEEE754_Y1_11}
 * 10. Set @p v to @p{one + z * (V0[0] + z * (V0[1] + z * (V0[2] + z * (V0[3] +
 *     z * V0[4]))))}. @llrref{LLRQ_LIBM_E_J1___IEEE754_Y1_11}
 * 11. Return @p{(x * (u / v) + tpi * (__ieee754_j1(x) * __ieee754_log(x) -
 *     one / x))}. @llrref{LLRQ_LIBM_E_J1___IEEE754_Y1_11}
 *
 * @calls
 * - sin()
 * - cos()
 * - sqrt()
 * - pone()
 * - qone()
 * - `__ieee754_j1()`
 * - `__ieee754_log()`
 */
double
__ieee754_y1(double x)
{
	double z, s,c,ss,cc,u,v;
	int32_t hx,ix,lx;

	EXTRACT_WORDS(hx,lx,x);
        ix = 0x7fffffff & hx;
    /* if Y1(NaN) is NaN, Y1(-inf) is NaN, Y1(inf) is 0 */
	if(ix >= 0x7ff00000) {
	    return  one / (x + x * x);
	}
        if((ix | lx) == 0) {
            return -one / zero;
        }
        if(hx < 0) {
            return zero / zero;
        }
        if(ix >= 0x40000000) {  /* |x| >= 2.0 */
                s = sin(x);
                c = cos(x);
                ss = -s - c;
                cc = s - c;
                if(ix < 0x7fe00000) {  /* make sure x+x not overflow */
                    z = cos(x + x);
                    if ((s * c) > zero) {
                        cc = z / ss;
                    } else {
                        ss = z / cc;
                    }
                }
        /* y1(x) = sqrt(2/(pi*x))*(p1(x)*sin(x0)+q1(x)*cos(x0))
         * where x0 = x-3pi/4
         *      Better formula:
         *              cos(x0) = cos(x)cos(3pi/4)+sin(x)sin(3pi/4)
         *                      =  1/sqrt(2) * (sin(x) - cos(x))
         *              sin(x0) = sin(x)cos(3pi/4)-cos(x)sin(3pi/4)
         *                      = -1/sqrt(2) * (cos(x) + sin(x))
         * To avoid cancellation, use
         *              sin(x) +- cos(x) = -cos(2x)/(sin(x) -+ cos(x))
         * to compute the worse one.
         */
                if(ix > 0x48000000) {
                    z = (invsqrtpi * ss) / sqrt(x);
                } else {
                    u = pone(x); v = qone(x);
                    z = invsqrtpi * (u * ss + v * cc) / sqrt(x);
                }
                return z;
        }
        if(ix <= 0x3c900000) {    /* x < 2**-54 */
            return(-tpi / x);
        }
        z = x * x;
        u = U0[0] + z * (U0[1] + z * (U0[2] + z * (U0[3] + z * U0[4])));
        v = one + z * (V0[0] + z * (V0[1] + z * (V0[2] + z * (V0[3] +
            z * V0[4]))));
        return(x * (u / v) + tpi * (__ieee754_j1(x) * __ieee754_log(x) -
            one / x));
}

/* For x >= 8, the asymptotic expansions of pone is
 *	1 + 15/128 s^2 - 4725/2^15 s^4 - ...,	where s = 1/x.
 * We approximate pone by
 * 	pone(x) = 1 + (R/S)
 * where  R = pr0 + pr1*s^2 + pr2*s^4 + ... + pr5*s^10
 * 	  S = 1 + ps0*s^2 + ... + ps4*s^10
 * and
 *	| pone(x)-1-R/S | <= 2  ** ( -60.06)
 */

static const double pr8[6] = { /* for x in [inf, 8]=1/[0,0.125] */
  0.00000000000000000000e+00, /* 0x00000000, 0x00000000 */
  1.17187499999988647970e-01, /* 0x3FBDFFFF, 0xFFFFFCCE */
  1.32394806593073575129e+01, /* 0x402A7A9D, 0x357F7FCE */
  4.12051854307378562225e+02, /* 0x4079C0D4, 0x652EA590 */
  3.87474538913960532227e+03, /* 0x40AE457D, 0xA3A532CC */
  7.91447954031891731574e+03, /* 0x40BEEA7A, 0xC32782DD */
};
static const double ps8[5] = {
  1.14207370375678408436e+02, /* 0x405C8D45, 0x8E656CAC */
  3.65093083420853463394e+03, /* 0x40AC85DC, 0x964D274F */
  3.69562060269033463555e+04, /* 0x40E20B86, 0x97C5BB7F */
  9.76027935934950801311e+04, /* 0x40F7D42C, 0xB28F17BB */
  3.08042720627888811578e+04, /* 0x40DE1511, 0x697A0B2D */
};

static const double pr5[6] = { /* for x in [8,4.5454]=1/[0.125,0.22001] */
  1.31990519556243522749e-11, /* 0x3DAD0667, 0xDAE1CA7D */
  1.17187493190614097638e-01, /* 0x3FBDFFFF, 0xE2C10043 */
  6.80275127868432871736e+00, /* 0x401B3604, 0x6E6315E3 */
  1.08308182990189109773e+02, /* 0x405B13B9, 0x452602ED */
  5.17636139533199752805e+02, /* 0x40802D16, 0xD052D649 */
  5.28715201363337541807e+02, /* 0x408085B8, 0xBB7E0CB7 */
};
static const double ps5[5] = {
  5.92805987221131331921e+01, /* 0x404DA3EA, 0xA8AF633D */
  9.91401418733614377743e+02, /* 0x408EFB36, 0x1B066701 */
  5.35326695291487976647e+03, /* 0x40B4E944, 0x5706B6FB */
  7.84469031749551231769e+03, /* 0x40BEA4B0, 0xB8A5BB15 */
  1.50404688810361062679e+03, /* 0x40978030, 0x036F5E51 */
};

static const double pr3[6] = {
  3.02503916137373618024e-09, /* 0x3E29FC21, 0xA7AD9EDD */
  1.17186865567253592491e-01, /* 0x3FBDFFF5, 0x5B21D17B */
  3.93297750033315640650e+00, /* 0x400F76BC, 0xE85EAD8A */
  3.51194035591636932736e+01, /* 0x40418F48, 0x9DA6D129 */
  9.10550110750781271918e+01, /* 0x4056C385, 0x4D2C1837 */
  4.85590685197364919645e+01, /* 0x4048478F, 0x8EA83EE5 */
};
static const double ps3[5] = {
  3.47913095001251519989e+01, /* 0x40416549, 0xA134069C */
  3.36762458747825746741e+02, /* 0x40750C33, 0x07F1A75F */
  1.04687139975775130551e+03, /* 0x40905B7C, 0x5037D523 */
  8.90811346398256432622e+02, /* 0x408BD67D, 0xA32E31E9 */
  1.03787932439639277504e+02, /* 0x4059F26D, 0x7C2EED53 */
};

static const double pr2[6] = {/* for x in [2.8570,2]=1/[0.3499,0.5] */
  1.07710830106873743082e-07, /* 0x3E7CE9D4, 0xF65544F4 */
  1.17176219462683348094e-01, /* 0x3FBDFF42, 0xBE760D83 */
  2.36851496667608785174e+00, /* 0x4002F2B7, 0xF98FAEC0 */
  1.22426109148261232917e+01, /* 0x40287C37, 0x7F71A964 */
  1.76939711271687727390e+01, /* 0x4031B1A8, 0x177F8EE2 */
  5.07352312588818499250e+00, /* 0x40144B49, 0xA574C1FE */
};
static const double ps2[5] = {
  2.14364859363821409488e+01, /* 0x40356FBD, 0x8AD5ECDC */
  1.25290227168402751090e+02, /* 0x405F5293, 0x14F92CD5 */
  2.32276469057162813669e+02, /* 0x406D08D8, 0xD5A2DBD9 */
  1.17679373287147100768e+02, /* 0x405D6B7A, 0xDA1884A9 */
  8.36463893371618283368e+00, /* 0x4020BAB1, 0xF44E5192 */
};

/**
 * @funcname pone
 *
 * @description
 * Computes P1(x) for an @p x not less than 2, the factor of the cosine in the
 * asymptotic form of the Bessel function of the first kind of order 1, @p{J1(x)
 * = sqrt(2 / (pi * x)) * (P1(x) * cos(x - 3 * pi / 4) - Q1(x) * sin(x - 3 *
 * pi / 4))}, and of the second kind, with a rational approximation in @p{1 /
 * (x * x)} on four intervals of @p x; @p{__ieee754_j1()} and @p{__ieee754_y1()}
 * call it.
 *
 * @params
 * @table
 * @row{x, double, [in] The argument.}
 * @endtable
 *
 * @return P1(x).
 *
 * @globals
 * @table
 * @row{one, const double, A constant of the algorithm}
 * @row{pr2, const double[6], A constant of the algorithm}
 * @row{pr3, const double[6], A constant of the algorithm}
 * @row{pr5, const double[6], A constant of the algorithm}
 * @row{pr8, const double[6], A constant of the algorithm}
 * @row{ps2, const double[5], A constant of the algorithm}
 * @row{ps3, const double[5], A constant of the algorithm}
 * @row{ps5, const double[5], A constant of the algorithm}
 * @row{ps8, const double[5], A constant of the algorithm}
 * @endtable
 *
 * @locals
 * @table
 * @row{ix, int32_t, The high word of x without its sign bit}
 * @row{p, const double *, The coefficients of the numerator for the interval of
 *   x}
 * @row{q, const double *, The coefficients of the denominator for the interval
 *   of x}
 * @row{r, double, The numerator}
 * @row{s, double, The denominator}
 * @row{z, double, The reciprocal of the square of x}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBM_E_J1_PONE_01}: If @p x is finite and at least 2, @p pone()
 *   shall return P1(x) within 1 ulp of the exact value when the rounding
 *   direction is to nearest, where P1(x) is
 *   @p{sqrt(pi * x / 2) * (J1(x) * cos(x - 3 * pi / 4) + Y1(x) * sin(x - 3 *
 *   pi / 4))} with J1 and Y1, the Bessel functions of the first and second
 *   kinds of order 1.
 *   @traced_from{SRQ_LIBM_BESSEL_001, SRQ_LIBM_BESSEL_002, SRQ_LIBM_GEN_007}
 *   @traces_to{LLRQ_LIBM_E_J1_PONE_01, LLRQ_LIBM_E_J1_PONE_02,
 *     LLRQ_LIBM_E_J1_PONE_03, LLRQ_LIBM_E_J1_PONE_04, LLRQ_LIBM_E_J1_PONE_05}
 *
 * @llr
 * - @llrid{LLRQ_LIBM_E_J1_PONE_01}: If @p ix, the high word of @p x without its
 *   sign bit, is at least @p{0x40200000} (@p x is at least 8), @p pone() shall
 *   set @p p to @p{pr8} and @p q to @p{ps8}.
 *   @traced_from{HLRQ_LIBM_E_J1_PONE_01}
 * - @llrid{LLRQ_LIBM_E_J1_PONE_02}: If @p ix, the high word of @p x without its
 *   sign bit, is at least @p{0x40122E8B} and less than @p{0x40200000},
 *   @p pone() shall set @p p to @p{pr5} and @p q to @p{ps5}.
 *   @traced_from{HLRQ_LIBM_E_J1_PONE_01}
 * - @llrid{LLRQ_LIBM_E_J1_PONE_03}: If @p ix, the high word of @p x without its
 *   sign bit, is at least @p{0x4006DB6D} and less than @p{0x40122E8B},
 *   @p pone() shall set @p p to @p{pr3} and @p q to @p{ps3}.
 *   @traced_from{HLRQ_LIBM_E_J1_PONE_01}
 * - @llrid{LLRQ_LIBM_E_J1_PONE_04}: If @p ix, the high word of @p x without its
 *   sign bit, is less than @p{0x4006DB6D}, @p pone() shall set @p p to @p{pr2}
 *   and @p q to @p{ps2}.
 *   @traced_from{HLRQ_LIBM_E_J1_PONE_01}
 * - @llrid{LLRQ_LIBM_E_J1_PONE_05}: @p pone() shall set @p z to @p{one / (x *
 *   x)}, @p r to @p{p[0] + z * (p[1] + z * (p[2] + z * (p[3] + z * (p[4] + z *
 *   p[5]))))} and @p s to @p{one + z * (q[0] + z * (q[1] + z * (q[2] + z *
 *   (q[3] + z * q[4]))))}, and return @p{one + r / s}.
 *   @traced_from{HLRQ_LIBM_E_J1_PONE_01}
 *
 * @design
 * 1. Use the macro @p GET_HIGH_WORD() with the arguments @p ix and @p x.
 *    @llrref{LLRQ_LIBM_E_J1_PONE_01}, @llrref{LLRQ_LIBM_E_J1_PONE_02},
 *    @llrref{LLRQ_LIBM_E_J1_PONE_03}, @llrref{LLRQ_LIBM_E_J1_PONE_04},
 *    @llrref{LLRQ_LIBM_E_J1_PONE_05}
 * 2. Keep only the bits @p{0x7fffffff} of @p ix.
 *    @llrref{LLRQ_LIBM_E_J1_PONE_01}, @llrref{LLRQ_LIBM_E_J1_PONE_02},
 *    @llrref{LLRQ_LIBM_E_J1_PONE_03}, @llrref{LLRQ_LIBM_E_J1_PONE_04},
 *    @llrref{LLRQ_LIBM_E_J1_PONE_05}
 * 3. If @p ix is greater than or equal to @p{0x40200000}:
 *    @llrref{LLRQ_LIBM_E_J1_PONE_01}
 *    1. Set @p p to @p{pr8}.
 *    2. Set @p q to @p{ps8}.
 * 4. Otherwise, if @p ix is greater than or equal to @p{0x40122E8B}:
 *    @llrref{LLRQ_LIBM_E_J1_PONE_02}
 *    1. Set @p p to @p{pr5}.
 *    2. Set @p q to @p{ps5}.
 * 5. Otherwise, if @p ix is greater than or equal to @p{0x4006DB6D}:
 *    @llrref{LLRQ_LIBM_E_J1_PONE_03}
 *    1. Set @p p to @p{pr3}.
 *    2. Set @p q to @p{ps3}.
 * 6. Otherwise: @llrref{LLRQ_LIBM_E_J1_PONE_04}
 *    1. Set @p p to @p{pr2}.
 *    2. Set @p q to @p{ps2}.
 * 7. Set @p z to @p{one / (x * x)}. @llrref{LLRQ_LIBM_E_J1_PONE_05}
 * 8. Set @p r to @p{p[0] + z * (p[1] + z * (p[2] + z * (p[3] + z * (p[4] + z *
 *    p[5]))))}. @llrref{LLRQ_LIBM_E_J1_PONE_05}
 * 9. Set @p s to @p{one + z * (q[0] + z * (q[1] + z * (q[2] + z * (q[3] + z *
 *    q[4]))))}. @llrref{LLRQ_LIBM_E_J1_PONE_05}
 * 10. Return @p{one + r / s}. @llrref{LLRQ_LIBM_E_J1_PONE_05}
 *
 * @calls
 * None.
 */
static double
pone(double x)
{
	const double *p,*q;
	double z,r,s;
        int32_t ix;

	GET_HIGH_WORD(ix,x);
	ix &= 0x7fffffff;
        if(ix >= 0x40200000)     {p = pr8; q = ps8;}
        else if(ix >= 0x40122E8B){p = pr5; q = ps5;}
        else if(ix >= 0x4006DB6D){p = pr3; q = ps3;}
        else {p = pr2; q = ps2;}	/* ix >= 0x40000000 */
        z = one / (x * x);
        r = p[0] + z * (p[1] + z * (p[2] + z * (p[3] + z * (p[4] + z * p[5]))));
        s = one + z * (q[0] + z * (q[1] + z * (q[2] + z * (q[3] + z * q[4]))));
        return one + r / s;
}


/* For x >= 8, the asymptotic expansions of qone is
 *	3/8 s - 105/1024 s^3 - ..., where s = 1/x.
 * We approximate pone by
 * 	qone(x) = s*(0.375 + (R/S))
 * where  R = qr1*s^2 + qr2*s^4 + ... + qr5*s^10
 * 	  S = 1 + qs1*s^2 + ... + qs6*s^12
 * and
 *	| qone(x)/s -0.375-R/S | <= 2  ** ( -61.13)
 */

static const double qr8[6] = { /* for x in [inf, 8]=1/[0,0.125] */
  0.00000000000000000000e+00, /* 0x00000000, 0x00000000 */
 -1.02539062499992714161e-01, /* 0xBFBA3FFF, 0xFFFFFDF3 */
 -1.62717534544589987888e+01, /* 0xC0304591, 0xA26779F7 */
 -7.59601722513950107896e+02, /* 0xC087BCD0, 0x53E4B576 */
 -1.18498066702429587167e+04, /* 0xC0C724E7, 0x40F87415 */
 -4.84385124285750353010e+04, /* 0xC0E7A6D0, 0x65D09C6A */
};
static const double qs8[6] = {
  1.61395369700722909556e+02, /* 0x40642CA6, 0xDE5BCDE5 */
  7.82538599923348465381e+03, /* 0x40BE9162, 0xD0D88419 */
  1.33875336287249578163e+05, /* 0x4100579A, 0xB0B75E98 */
  7.19657723683240939863e+05, /* 0x4125F653, 0x72869C19 */
  6.66601232617776375264e+05, /* 0x412457D2, 0x7719AD5C */
 -2.94490264303834643215e+05, /* 0xC111F969, 0x0EA5AA18 */
};

static const double qr5[6] = { /* for x in [8,4.5454]=1/[0.125,0.22001] */
 -2.08979931141764104297e-11, /* 0xBDB6FA43, 0x1AA1A098 */
 -1.02539050241375426231e-01, /* 0xBFBA3FFF, 0xCB597FEF */
 -8.05644828123936029840e+00, /* 0xC0201CE6, 0xCA03AD4B */
 -1.83669607474888380239e+02, /* 0xC066F56D, 0x6CA7B9B0 */
 -1.37319376065508163265e+03, /* 0xC09574C6, 0x6931734F */
 -2.61244440453215656817e+03, /* 0xC0A468E3, 0x88FDA79D */
};
static const double qs5[6] = {
  8.12765501384335777857e+01, /* 0x405451B2, 0xFF5A11B2 */
  1.99179873460485964642e+03, /* 0x409F1F31, 0xE77BF839 */
  1.74684851924908907677e+04, /* 0x40D10F1F, 0x0D64CE29 */
  4.98514270910352279316e+04, /* 0x40E8576D, 0xAABAD197 */
  2.79480751638918118260e+04, /* 0x40DB4B04, 0xCF7C364B */
 -4.71918354795128470869e+03, /* 0xC0B26F2E, 0xFCFFA004 */
};

static const double qr3[6] = {
 -5.07831226461766561369e-09, /* 0xBE35CFA9, 0xD38FC84F */
 -1.02537829820837089745e-01, /* 0xBFBA3FEB, 0x51AEED54 */
 -4.61011581139473403113e+00, /* 0xC01270C2, 0x3302D9FF */
 -5.78472216562783643212e+01, /* 0xC04CEC71, 0xC25D16DA */
 -2.28244540737631695038e+02, /* 0xC06C87D3, 0x4718D55F */
 -2.19210128478909325622e+02, /* 0xC06B66B9, 0x5F5C1BF6 */
};
static const double qs3[6] = {
  4.76651550323729509273e+01, /* 0x4047D523, 0xCCD367E4 */
  6.73865112676699709482e+02, /* 0x40850EEB, 0xC031EE3E */
  3.38015286679526343505e+03, /* 0x40AA684E, 0x448E7C9A */
  5.54772909720722782367e+03, /* 0x40B5ABBA, 0xA61D54A6 */
  1.90311919338810798763e+03, /* 0x409DBC7A, 0x0DD4DF4B */
 -1.35201191444307340817e+02, /* 0xC060E670, 0x290A311F */
};

static const double qr2[6] = {/* for x in [2.8570,2]=1/[0.3499,0.5] */
 -1.78381727510958865572e-07, /* 0xBE87F126, 0x44C626D2 */
 -1.02517042607985553460e-01, /* 0xBFBA3E8E, 0x9148B010 */
 -2.75220568278187460720e+00, /* 0xC0060484, 0x69BB4EDA */
 -1.96636162643703720221e+01, /* 0xC033A9E2, 0xC168907F */
 -4.23253133372830490089e+01, /* 0xC04529A3, 0xDE104AAA */
 -2.13719211703704061733e+01, /* 0xC0355F36, 0x39CF6E52 */
};
static const double qs2[6] = {
  2.95333629060523854548e+01, /* 0x403D888A, 0x78AE64FF */
  2.52981549982190529136e+02, /* 0x406F9F68, 0xDB821CBA */
  7.57502834868645436472e+02, /* 0x4087AC05, 0xCE49A0F7 */
  7.39393205320467245656e+02, /* 0x40871B25, 0x48D4C029 */
  1.55949003336666123687e+02, /* 0x40637E5E, 0x3C3ED8D4 */
 -4.95949898822628210127e+00, /* 0xC013D686, 0xE71BE86B */
};

/**
 * @funcname qone
 *
 * @description
 * Computes Q1(x) for an @p x not less than 2, the factor of the sine in the
 * asymptotic form of the Bessel function of the first kind of order 1, @p{J1(x)
 * = sqrt(2 / (pi * x)) * (P1(x) * cos(x - 3 * pi / 4) - Q1(x) * sin(x - 3 *
 * pi / 4))}, and of the second kind, with a rational approximation in @p{1 /
 * (x * x)} on four intervals of @p x; @p{__ieee754_j1()} and @p{__ieee754_y1()}
 * call it.
 *
 * @params
 * @table
 * @row{x, double, [in] The argument.}
 * @endtable
 *
 * @return Q1(x).
 *
 * @globals
 * @table
 * @row{one, const double, A constant of the algorithm}
 * @row{qr2, const double[6], A constant of the algorithm}
 * @row{qr3, const double[6], A constant of the algorithm}
 * @row{qr5, const double[6], A constant of the algorithm}
 * @row{qr8, const double[6], A constant of the algorithm}
 * @row{qs2, const double[6], A constant of the algorithm}
 * @row{qs3, const double[6], A constant of the algorithm}
 * @row{qs5, const double[6], A constant of the algorithm}
 * @row{qs8, const double[6], A constant of the algorithm}
 * @endtable
 *
 * @locals
 * @table
 * @row{ix, int32_t, The high word of x without its sign bit}
 * @row{p, const double *, The coefficients of the numerator for the interval of
 *   x}
 * @row{q, const double *, The coefficients of the denominator for the interval
 *   of x}
 * @row{r, double, The numerator}
 * @row{s, double, The denominator}
 * @row{z, double, The reciprocal of the square of x}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBM_E_J1_QONE_01}: If @p x is finite and at least 2, @p qone()
 *   shall return Q1(x) within 2 ulp of the exact value when the rounding
 *   direction is to nearest, where Q1(x) is
 *   @p{sqrt(pi * x / 2) * (Y1(x) * cos(x - 3 * pi / 4) - J1(x) * sin(x - 3 *
 *   pi / 4))} with J1 and Y1, the Bessel functions of the first and second
 *   kinds of order 1.
 *   @traced_from{SRQ_LIBM_BESSEL_001, SRQ_LIBM_BESSEL_002, SRQ_LIBM_GEN_007}
 *   @traces_to{LLRQ_LIBM_E_J1_QONE_01, LLRQ_LIBM_E_J1_QONE_02,
 *     LLRQ_LIBM_E_J1_QONE_03, LLRQ_LIBM_E_J1_QONE_04, LLRQ_LIBM_E_J1_QONE_05}
 *
 * @llr
 * - @llrid{LLRQ_LIBM_E_J1_QONE_01}: If @p ix, the high word of @p x without its
 *   sign bit, is at least @p{0x40200000} (@p x is at least 8), @p qone() shall
 *   set @p p to @p{qr8} and @p q to @p{qs8}.
 *   @traced_from{HLRQ_LIBM_E_J1_QONE_01}
 * - @llrid{LLRQ_LIBM_E_J1_QONE_02}: If @p ix, the high word of @p x without its
 *   sign bit, is at least @p{0x40122E8B} and less than @p{0x40200000},
 *   @p qone() shall set @p p to @p{qr5} and @p q to @p{qs5}.
 *   @traced_from{HLRQ_LIBM_E_J1_QONE_01}
 * - @llrid{LLRQ_LIBM_E_J1_QONE_03}: If @p ix, the high word of @p x without its
 *   sign bit, is at least @p{0x4006DB6D} and less than @p{0x40122E8B},
 *   @p qone() shall set @p p to @p{qr3} and @p q to @p{qs3}.
 *   @traced_from{HLRQ_LIBM_E_J1_QONE_01}
 * - @llrid{LLRQ_LIBM_E_J1_QONE_04}: If @p ix, the high word of @p x without its
 *   sign bit, is less than @p{0x4006DB6D}, @p qone() shall set @p p to @p{qr2}
 *   and @p q to @p{qs2}.
 *   @traced_from{HLRQ_LIBM_E_J1_QONE_01}
 * - @llrid{LLRQ_LIBM_E_J1_QONE_05}: @p qone() shall set @p z to @p{one / (x *
 *   x)}, @p r to @p{p[0] + z * (p[1] + z * (p[2] + z * (p[3] + z * (p[4] + z *
 *   p[5]))))} and @p s to @p{one + z * (q[0] + z * (q[1] + z * (q[2] + z *
 *   (q[3] + z * (q[4] + z * q[5])))))}, and return @p{(.375 + r / s) / x}.
 *   @traced_from{HLRQ_LIBM_E_J1_QONE_01}
 *
 * @design
 * 1. Use the macro @p GET_HIGH_WORD() with the arguments @p ix and @p x.
 *    @llrref{LLRQ_LIBM_E_J1_QONE_01}, @llrref{LLRQ_LIBM_E_J1_QONE_02},
 *    @llrref{LLRQ_LIBM_E_J1_QONE_03}, @llrref{LLRQ_LIBM_E_J1_QONE_04},
 *    @llrref{LLRQ_LIBM_E_J1_QONE_05}
 * 2. Keep only the bits @p{0x7fffffff} of @p ix.
 *    @llrref{LLRQ_LIBM_E_J1_QONE_01}, @llrref{LLRQ_LIBM_E_J1_QONE_02},
 *    @llrref{LLRQ_LIBM_E_J1_QONE_03}, @llrref{LLRQ_LIBM_E_J1_QONE_04},
 *    @llrref{LLRQ_LIBM_E_J1_QONE_05}
 * 3. If @p ix is greater than or equal to @p{0x40200000}:
 *    @llrref{LLRQ_LIBM_E_J1_QONE_01}
 *    1. Set @p p to @p{qr8}.
 *    2. Set @p q to @p{qs8}.
 * 4. Otherwise, if @p ix is greater than or equal to @p{0x40122E8B}:
 *    @llrref{LLRQ_LIBM_E_J1_QONE_02}
 *    1. Set @p p to @p{qr5}.
 *    2. Set @p q to @p{qs5}.
 * 5. Otherwise, if @p ix is greater than or equal to @p{0x4006DB6D}:
 *    @llrref{LLRQ_LIBM_E_J1_QONE_03}
 *    1. Set @p p to @p{qr3}.
 *    2. Set @p q to @p{qs3}.
 * 6. Otherwise: @llrref{LLRQ_LIBM_E_J1_QONE_04}
 *    1. Set @p p to @p{qr2}.
 *    2. Set @p q to @p{qs2}.
 * 7. Set @p z to @p{one / (x * x)}. @llrref{LLRQ_LIBM_E_J1_QONE_05}
 * 8. Set @p r to @p{p[0] + z * (p[1] + z * (p[2] + z * (p[3] + z * (p[4] + z *
 *    p[5]))))}. @llrref{LLRQ_LIBM_E_J1_QONE_05}
 * 9. Set @p s to @p{one + z * (q[0] + z * (q[1] + z * (q[2] + z * (q[3] + z *
 *    (q[4] + z * q[5])))))}. @llrref{LLRQ_LIBM_E_J1_QONE_05}
 * 10. Return @p{(.375 + r / s) / x}. @llrref{LLRQ_LIBM_E_J1_QONE_05}
 *
 * @calls
 * None.
 */
static double
qone(double x)
{
	const double *p,*q;
	double  s,r,z;
	int32_t ix;

	GET_HIGH_WORD(ix,x);
	ix &= 0x7fffffff;
	if(ix >= 0x40200000)     {p = qr8; q = qs8;}
	else if(ix >= 0x40122E8B){p = qr5; q = qs5;}
	else if(ix >= 0x4006DB6D){p = qr3; q = qs3;}
	else {p = qr2; q = qs2;}	/* ix >= 0x40000000 */
	z = one / (x * x);
	r = p[0] + z * (p[1] + z * (p[2] + z * (p[3] + z * (p[4] + z * p[5]))));
	s = one + z * (q[0] + z * (q[1] + z * (q[2] + z * (q[3] + z * (q[4] +
	    z * q[5])))));
	return (.375 + r / s) / x;
}
