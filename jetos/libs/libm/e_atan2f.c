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
 * __ieee754_atan2f(); from FreeBSD's lib/msun/src/e_atan2f.c (main,
 * 2813ca7d2514): pi is the float nearest to pi and pi_lo the rest (the
 * results pi and -pi were 1 ulp low), tiny and pi_lo are volatile, a
 * quotient above 2^26 (not 2^60) gives pi/2 with only the sign of y kept,
 * one below -2^26 with a negative x gives 0, and z is negated for a
 * negative y with the minus operator.
 * Modified by Kirill Brazhnikov, 2026-12-24: one space on each side of the
 * binary operators, also in the code that the comments quote; the bodies of if,
 * else and loops are in braces; if and else instead of the conditional
 * operator.
 * Modified by Kirill Brazhnikov, 2026-12-27: the comments use the present names
 * of the libraries.
 * The modifications are distributed under the POK licence
 * (BSD-2-Clause, see POK-LICENSE).
 */

/* e_atan2f.c -- float version of e_atan2.c.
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
 * @p{__ieee754_atan2f()} of libm (fdlibm, from Sun Microsystems, with FreeBSD's
 * fixes).
 */
#include <math.h>
#include "math_private.h"

static volatile float
tiny = 1.0e-30;
static const float
zero = 0.0,
pi_o_4 = 7.8539818525e-01, /* 0x3f490fdb */
pi_o_2 = 1.5707963705e+00, /* 0x3fc90fdb */
pi = 3.1415927410e+00; /* 0x40490fdb */
static volatile float
pi_lo = -8.7422776573e-08; /* 0xb3bbbd2e */

/**
 * @funcname __ieee754_atan2f
 *
 * @description
 * Computes the arc tangent of y/x, in the quadrant of (x, y), in float: the
 * IEEE 754 core of atan2f().
 *
 * @params
 * @table
 * @row{y, float, [in] The ordinate of the point, the numerator.}
 * @row{x, float, [in] The abscissa of the point, the denominator.}
 * @endtable
 *
 * @return The result.
 *
 * @globals
 * @table
 * @row{pi, const float, pi rounded to a float}
 * @row{pi_lo, volatile float, pi less pi rounded to a float}
 * @row{pi_o_2, const float, A constant of the algorithm}
 * @row{pi_o_4, const float, A constant of the algorithm}
 * @row{tiny, volatile float, A tiny number, added to raise the inexact
 *   exception}
 * @row{zero, const float, A constant of the algorithm}
 * @endtable
 *
 * @locals
 * @table
 * @row{hx, int32_t, The bits of x}
 * @row{hy, int32_t, The bits of y}
 * @row{ix, int32_t, The bits of x without the sign bit}
 * @row{iy, int32_t, The bits of y without the sign bit}
 * @row{k, int32_t, A temporary of the computation}
 * @row{m, int32_t, A temporary of the computation}
 * @row{z, float, A temporary of the computation}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBM_E_ATAN2F___IEEE754_ATAN2F_01}: If @p y and @p x are finite
 *   and not both zero, @p{__ieee754_atan2f()} shall return the arc tangent of
 *   @p y divided by @p x, in radians, in the quadrant of the point (@p x,
 *   @p y), within 2 ulp of the exact value when the rounding direction is to
 *   nearest.
 *   @traced_from{SRQ_LIBM_TRIG_004, SRQ_LIBM_GEN_007}
 *   @traces_to{LLRQ_LIBM_E_ATAN2F___IEEE754_ATAN2F_02,
 *     LLRQ_LIBM_E_ATAN2F___IEEE754_ATAN2F_05,
 *     LLRQ_LIBM_E_ATAN2F___IEEE754_ATAN2F_09,
 *     LLRQ_LIBM_E_ATAN2F___IEEE754_ATAN2F_10,
 *     LLRQ_LIBM_E_ATAN2F___IEEE754_ATAN2F_11}
 * - @hlrid{HLRQ_LIBM_E_ATAN2F___IEEE754_ATAN2F_02}: If @p y is +0 or -0 and
 *   @p x is +0 or positive, @p{__ieee754_atan2f()} shall return @p y.
 *   @traced_from{SRQ_LIBM_TRIG_004}
 *   @traces_to{LLRQ_LIBM_E_ATAN2F___IEEE754_ATAN2F_02,
 *     LLRQ_LIBM_E_ATAN2F___IEEE754_ATAN2F_03}
 * - @hlrid{HLRQ_LIBM_E_ATAN2F___IEEE754_ATAN2F_03}: If @p y is +0 or -0 and
 *   @p x is -0 or negative, @p{__ieee754_atan2f()} shall return pi rounded to a
 *   float, with the sign of @p y, when the rounding direction is to nearest.
 *   @traced_from{SRQ_LIBM_TRIG_004}
 *   @traces_to{LLRQ_LIBM_E_ATAN2F___IEEE754_ATAN2F_04}
 * - @hlrid{HLRQ_LIBM_E_ATAN2F___IEEE754_ATAN2F_04}: If @p y is an infinity and
 *   @p x is finite, @p{__ieee754_atan2f()} shall return pi/2 rounded to a
 *   float, with the sign of @p y, when the rounding direction is to nearest.
 *   @traced_from{SRQ_LIBM_TRIG_004}
 *   @traces_to{LLRQ_LIBM_E_ATAN2F___IEEE754_ATAN2F_02,
 *     LLRQ_LIBM_E_ATAN2F___IEEE754_ATAN2F_05,
 *     LLRQ_LIBM_E_ATAN2F___IEEE754_ATAN2F_08,
 *     LLRQ_LIBM_E_ATAN2F___IEEE754_ATAN2F_11,
 *     LLRQ_LIBM_E_ATAN2F___IEEE754_ATAN2F_12}
 * - @hlrid{HLRQ_LIBM_E_ATAN2F___IEEE754_ATAN2F_05}: If @p y is finite and @p x
 *   is +infinity, @p{__ieee754_atan2f()} shall return 0 with the sign of @p y.
 *   @traced_from{SRQ_LIBM_TRIG_004}
 *   @traces_to{LLRQ_LIBM_E_ATAN2F___IEEE754_ATAN2F_03,
 *     LLRQ_LIBM_E_ATAN2F___IEEE754_ATAN2F_07}
 * - @hlrid{HLRQ_LIBM_E_ATAN2F___IEEE754_ATAN2F_06}: If @p y is finite and @p x
 *   is -infinity, @p{__ieee754_atan2f()} shall return pi rounded to a float,
 *   with the sign of @p y, when the rounding direction is to nearest.
 *   @traced_from{SRQ_LIBM_TRIG_004}
 *   @traces_to{LLRQ_LIBM_E_ATAN2F___IEEE754_ATAN2F_04,
 *     LLRQ_LIBM_E_ATAN2F___IEEE754_ATAN2F_07}
 * - @hlrid{HLRQ_LIBM_E_ATAN2F___IEEE754_ATAN2F_07}: If @p y is an infinity and
 *   @p x is +infinity, @p{__ieee754_atan2f()} shall return pi/4 rounded to a
 *   float, with the sign of @p y, when the rounding direction is to nearest.
 *   @traced_from{SRQ_LIBM_TRIG_004}
 *   @traces_to{LLRQ_LIBM_E_ATAN2F___IEEE754_ATAN2F_06}
 * - @hlrid{HLRQ_LIBM_E_ATAN2F___IEEE754_ATAN2F_08}: If @p y is an infinity and
 *   @p x is -infinity, @p{__ieee754_atan2f()} shall return 3*pi/4 rounded to a
 *   float, with the sign of @p y, when the rounding direction is to nearest.
 *   @traced_from{SRQ_LIBM_TRIG_004}
 *   @traces_to{LLRQ_LIBM_E_ATAN2F___IEEE754_ATAN2F_06}
 * - @hlrid{HLRQ_LIBM_E_ATAN2F___IEEE754_ATAN2F_09}: If @p y or @p x is a NaN,
 *   @p{__ieee754_atan2f()} shall return a NaN.
 *   @traced_from{SRQ_LIBM_TRIG_004}
 *   @traces_to{LLRQ_LIBM_E_ATAN2F___IEEE754_ATAN2F_01}
 *
 * @llr
 * - @llrid{LLRQ_LIBM_E_ATAN2F___IEEE754_ATAN2F_01}: If @p ix or @p iy is
 *   greater than @p{0x7f800000} (@p x or @p y is a NaN), @p{__ieee754_atan2f()}
 *   shall return @p{x + y}.
 *   @traced_from{HLRQ_LIBM_E_ATAN2F___IEEE754_ATAN2F_09}
 * - @llrid{LLRQ_LIBM_E_ATAN2F___IEEE754_ATAN2F_02}: If @p x and @p y are not
 *   NaNs and @p hx is @p{0x3f800000} (@p x is 1), @p{__ieee754_atan2f()} shall
 *   call @p atanf() once with @p y and return its result.
 *   @traced_from{HLRQ_LIBM_E_ATAN2F___IEEE754_ATAN2F_01,
 *     HLRQ_LIBM_E_ATAN2F___IEEE754_ATAN2F_02,
 *     HLRQ_LIBM_E_ATAN2F___IEEE754_ATAN2F_04}
 * - @llrid{LLRQ_LIBM_E_ATAN2F___IEEE754_ATAN2F_03}: If @p x and @p y are not
 *   NaNs, @p x is not 1 and @p iy is 0 (@p y is 0) and @p m
 *   (@p{((hy >> 31) & 1) | ((hx >> 30) & 2)}) is 0 or 1, @p{__ieee754_atan2f()}
 *   shall return @p y.
 *   @traced_from{HLRQ_LIBM_E_ATAN2F___IEEE754_ATAN2F_02,
 *     HLRQ_LIBM_E_ATAN2F___IEEE754_ATAN2F_05}
 * - @llrid{LLRQ_LIBM_E_ATAN2F___IEEE754_ATAN2F_04}: If @p x and @p y are not
 *   NaNs, @p x is not 1, @p iy is 0 and @p m (@p{((hy >> 31) & 1) |
 *   ((hx >> 30) & 2)}) is 2, @p{__ieee754_atan2f()} shall return @p{pi + tiny},
 *   and if it is 3, @p{-pi - tiny}.
 *   @traced_from{HLRQ_LIBM_E_ATAN2F___IEEE754_ATAN2F_03,
 *     HLRQ_LIBM_E_ATAN2F___IEEE754_ATAN2F_06}
 * - @llrid{LLRQ_LIBM_E_ATAN2F___IEEE754_ATAN2F_05}: If @p x and @p y are not
 *   NaNs, @p x is not 1, @p y is not 0 and @p ix is 0 (@p x is 0), and @p hy is
 *   less than 0, @p{__ieee754_atan2f()} shall return @p{-pi_o_2 - tiny}.
 *   @traced_from{HLRQ_LIBM_E_ATAN2F___IEEE754_ATAN2F_01,
 *     HLRQ_LIBM_E_ATAN2F___IEEE754_ATAN2F_04}
 * - @llrid{LLRQ_LIBM_E_ATAN2F___IEEE754_ATAN2F_06}: If @p x and @p y are not
 *   NaNs, @p x is not 1, @p y and @p x are not 0, and @p ix and @p iy are
 *   @p{0x7f800000} (both are infinities), @p{__ieee754_atan2f()} shall return
 *   @p{pi_o_4 + tiny}, @p{-pi_o_4 - tiny}, @p{3.0 * pi_o_4 + tiny} or
 *   @p{-3.0 * pi_o_4 - tiny} for @p m (@p{((hy >> 31) & 1) | ((hx >> 30) & 2)})
 *   0, 1, 2 or 3.
 *   @traced_from{HLRQ_LIBM_E_ATAN2F___IEEE754_ATAN2F_07,
 *     HLRQ_LIBM_E_ATAN2F___IEEE754_ATAN2F_08}
 * - @llrid{LLRQ_LIBM_E_ATAN2F___IEEE754_ATAN2F_07}: If @p x and @p y are not
 *   NaNs, @p x is not 1, @p y and @p x are not 0, @p ix is @p{0x7f800000} and
 *   @p iy is not (@p x is an infinity and @p y finite), @p{__ieee754_atan2f()}
 *   shall return @p zero, @p{-zero}, @p{pi + tiny} or @p{-pi - tiny} for @p m
 *   (@p{((hy >> 31) & 1) | ((hx >> 30) & 2)}) 0, 1, 2 or 3.
 *   @traced_from{HLRQ_LIBM_E_ATAN2F___IEEE754_ATAN2F_05,
 *     HLRQ_LIBM_E_ATAN2F___IEEE754_ATAN2F_06}
 * - @llrid{LLRQ_LIBM_E_ATAN2F___IEEE754_ATAN2F_08}: If @p x and @p y are not
 *   NaNs, @p x is not 1, @p y and @p x are not 0, @p ix is not @p{0x7f800000}
 *   and @p iy is (@p y is an infinity and @p x finite), and @p hy is less than
 *   0, @p{__ieee754_atan2f()} shall return @p{-pi_o_2 - tiny}.
 *   @traced_from{HLRQ_LIBM_E_ATAN2F___IEEE754_ATAN2F_04}
 * - @llrid{LLRQ_LIBM_E_ATAN2F___IEEE754_ATAN2F_09}: If @p x and @p y are finite
 *   and not 0 and @p x is not 1, @p{__ieee754_atan2f()} shall set @p z to
 *   @p{pi_o_2 + (float)0.5 * pi_lo} and keep only the bit 1 of @p m
 *   (@p{((hy >> 31) & 1) | ((hx >> 30) & 2)}) if @p k, @p{(iy - ix) >> 23}, is
 *   greater than 26, set @p z to 0 if @p k is less than -26 and @p hx is less
 *   than 0, and set @p z to the result of @p atanf(), called once with the
 *   result of @p fabsf() for @p{y / x}, if neither holds.
 *   @traced_from{HLRQ_LIBM_E_ATAN2F___IEEE754_ATAN2F_01}
 * - @llrid{LLRQ_LIBM_E_ATAN2F___IEEE754_ATAN2F_10}: If @p x and @p y are finite
 *   and not 0 and @p x is not 1, @p{__ieee754_atan2f()} shall return @p z if
 *   @p m (@p{((hy >> 31) & 1) | ((hx >> 30) & 2)}) is 0, @p{-z} if it is 1,
 *   @p{pi - (z - pi_lo)} if it is 2, and @p{(z - pi_lo) - pi} if it is 3.
 *   @traced_from{HLRQ_LIBM_E_ATAN2F___IEEE754_ATAN2F_01}
 * - @llrid{LLRQ_LIBM_E_ATAN2F___IEEE754_ATAN2F_11}: If @p x and @p y are not
 *   NaNs, @p x is not 1, @p y is not 0 and @p ix is 0 (@p x is 0), and @p hy is
 *   not less than 0, @p{__ieee754_atan2f()} shall return @p{pi_o_2 + tiny}.
 *   @traced_from{HLRQ_LIBM_E_ATAN2F___IEEE754_ATAN2F_01,
 *     HLRQ_LIBM_E_ATAN2F___IEEE754_ATAN2F_04}
 * - @llrid{LLRQ_LIBM_E_ATAN2F___IEEE754_ATAN2F_12}: If @p x and @p y are not
 *   NaNs, @p x is not 1, @p y and @p x are not 0, @p ix is not @p{0x7f800000}
 *   and @p iy is (@p y is an infinity and @p x finite), and @p hy is not less
 *   than 0, @p{__ieee754_atan2f()} shall return @p{pi_o_2 + tiny}.
 *   @traced_from{HLRQ_LIBM_E_ATAN2F___IEEE754_ATAN2F_04}
 *
 * @design
 * 1. Use the macro @p GET_FLOAT_WORD() with the arguments @p hx and @p x.
 *    @llrref{LLRQ_LIBM_E_ATAN2F___IEEE754_ATAN2F_01},
 *    @llrref{LLRQ_LIBM_E_ATAN2F___IEEE754_ATAN2F_02},
 *    @llrref{LLRQ_LIBM_E_ATAN2F___IEEE754_ATAN2F_03},
 *    @llrref{LLRQ_LIBM_E_ATAN2F___IEEE754_ATAN2F_04},
 *    @llrref{LLRQ_LIBM_E_ATAN2F___IEEE754_ATAN2F_05},
 *    @llrref{LLRQ_LIBM_E_ATAN2F___IEEE754_ATAN2F_06},
 *    @llrref{LLRQ_LIBM_E_ATAN2F___IEEE754_ATAN2F_07},
 *    @llrref{LLRQ_LIBM_E_ATAN2F___IEEE754_ATAN2F_08},
 *    @llrref{LLRQ_LIBM_E_ATAN2F___IEEE754_ATAN2F_09},
 *    @llrref{LLRQ_LIBM_E_ATAN2F___IEEE754_ATAN2F_10},
 *    @llrref{LLRQ_LIBM_E_ATAN2F___IEEE754_ATAN2F_11},
 *    @llrref{LLRQ_LIBM_E_ATAN2F___IEEE754_ATAN2F_12}
 * 2. Set @p ix to @p{hx & 0x7fffffff}.
 *    @llrref{LLRQ_LIBM_E_ATAN2F___IEEE754_ATAN2F_01},
 *    @llrref{LLRQ_LIBM_E_ATAN2F___IEEE754_ATAN2F_02},
 *    @llrref{LLRQ_LIBM_E_ATAN2F___IEEE754_ATAN2F_03},
 *    @llrref{LLRQ_LIBM_E_ATAN2F___IEEE754_ATAN2F_04},
 *    @llrref{LLRQ_LIBM_E_ATAN2F___IEEE754_ATAN2F_05},
 *    @llrref{LLRQ_LIBM_E_ATAN2F___IEEE754_ATAN2F_06},
 *    @llrref{LLRQ_LIBM_E_ATAN2F___IEEE754_ATAN2F_07},
 *    @llrref{LLRQ_LIBM_E_ATAN2F___IEEE754_ATAN2F_08},
 *    @llrref{LLRQ_LIBM_E_ATAN2F___IEEE754_ATAN2F_09},
 *    @llrref{LLRQ_LIBM_E_ATAN2F___IEEE754_ATAN2F_10},
 *    @llrref{LLRQ_LIBM_E_ATAN2F___IEEE754_ATAN2F_11},
 *    @llrref{LLRQ_LIBM_E_ATAN2F___IEEE754_ATAN2F_12}
 * 3. Use the macro @p GET_FLOAT_WORD() with the arguments @p hy and @p y.
 *    @llrref{LLRQ_LIBM_E_ATAN2F___IEEE754_ATAN2F_01},
 *    @llrref{LLRQ_LIBM_E_ATAN2F___IEEE754_ATAN2F_02},
 *    @llrref{LLRQ_LIBM_E_ATAN2F___IEEE754_ATAN2F_03},
 *    @llrref{LLRQ_LIBM_E_ATAN2F___IEEE754_ATAN2F_04},
 *    @llrref{LLRQ_LIBM_E_ATAN2F___IEEE754_ATAN2F_05},
 *    @llrref{LLRQ_LIBM_E_ATAN2F___IEEE754_ATAN2F_06},
 *    @llrref{LLRQ_LIBM_E_ATAN2F___IEEE754_ATAN2F_07},
 *    @llrref{LLRQ_LIBM_E_ATAN2F___IEEE754_ATAN2F_08},
 *    @llrref{LLRQ_LIBM_E_ATAN2F___IEEE754_ATAN2F_09},
 *    @llrref{LLRQ_LIBM_E_ATAN2F___IEEE754_ATAN2F_10},
 *    @llrref{LLRQ_LIBM_E_ATAN2F___IEEE754_ATAN2F_11},
 *    @llrref{LLRQ_LIBM_E_ATAN2F___IEEE754_ATAN2F_12}
 * 4. Set @p iy to @p{hy & 0x7fffffff}.
 *    @llrref{LLRQ_LIBM_E_ATAN2F___IEEE754_ATAN2F_01},
 *    @llrref{LLRQ_LIBM_E_ATAN2F___IEEE754_ATAN2F_02},
 *    @llrref{LLRQ_LIBM_E_ATAN2F___IEEE754_ATAN2F_03},
 *    @llrref{LLRQ_LIBM_E_ATAN2F___IEEE754_ATAN2F_04},
 *    @llrref{LLRQ_LIBM_E_ATAN2F___IEEE754_ATAN2F_05},
 *    @llrref{LLRQ_LIBM_E_ATAN2F___IEEE754_ATAN2F_06},
 *    @llrref{LLRQ_LIBM_E_ATAN2F___IEEE754_ATAN2F_07},
 *    @llrref{LLRQ_LIBM_E_ATAN2F___IEEE754_ATAN2F_08},
 *    @llrref{LLRQ_LIBM_E_ATAN2F___IEEE754_ATAN2F_09},
 *    @llrref{LLRQ_LIBM_E_ATAN2F___IEEE754_ATAN2F_10},
 *    @llrref{LLRQ_LIBM_E_ATAN2F___IEEE754_ATAN2F_11},
 *    @llrref{LLRQ_LIBM_E_ATAN2F___IEEE754_ATAN2F_12}
 * 5. If @p ix is greater than @p{0x7f800000} or @p iy is greater than
 *    @p{0x7f800000}: @llrref{LLRQ_LIBM_E_ATAN2F___IEEE754_ATAN2F_01}
 *    1. Return @p{x + y}.
 * 6. If @p hx is equal to @p{0x3f800000}:
 *    @llrref{LLRQ_LIBM_E_ATAN2F___IEEE754_ATAN2F_02}
 *    1. Call @p atanf() with the argument @p y, and return its result.
 * 7. Set @p m to @p{((hy >> 31) & 1) | ((hx >> 30) & 2)}.
 *    @llrref{LLRQ_LIBM_E_ATAN2F___IEEE754_ATAN2F_03},
 *    @llrref{LLRQ_LIBM_E_ATAN2F___IEEE754_ATAN2F_04},
 *    @llrref{LLRQ_LIBM_E_ATAN2F___IEEE754_ATAN2F_06},
 *    @llrref{LLRQ_LIBM_E_ATAN2F___IEEE754_ATAN2F_07},
 *    @llrref{LLRQ_LIBM_E_ATAN2F___IEEE754_ATAN2F_10}
 * 8. If @p iy is equal to @p 0:
 *    @llrref{LLRQ_LIBM_E_ATAN2F___IEEE754_ATAN2F_03},
 *    @llrref{LLRQ_LIBM_E_ATAN2F___IEEE754_ATAN2F_04}
 *    1. Depending on @p{m}:
 *       1. Case @p 0 or @p 1: @llrref{LLRQ_LIBM_E_ATAN2F___IEEE754_ATAN2F_03}
 *          1. Return @p y.
 *       2. Case @p 2: @llrref{LLRQ_LIBM_E_ATAN2F___IEEE754_ATAN2F_04}
 *          1. Return @p{pi + tiny}.
 *       3. Case @p 3: @llrref{LLRQ_LIBM_E_ATAN2F___IEEE754_ATAN2F_04}
 *          1. Return @p{-pi - tiny}.
 * 9. If @p ix is equal to @p 0:
 *    @llrref{LLRQ_LIBM_E_ATAN2F___IEEE754_ATAN2F_05},
 *    @llrref{LLRQ_LIBM_E_ATAN2F___IEEE754_ATAN2F_11}
 *    1. If @p hy is less than @p 0:
 *       @llrref{LLRQ_LIBM_E_ATAN2F___IEEE754_ATAN2F_05}
 *       1. Return @p{-pi_o_2 - tiny}.
 *    2. Otherwise: @llrref{LLRQ_LIBM_E_ATAN2F___IEEE754_ATAN2F_11}
 *       1. Return @p{pi_o_2 + tiny}.
 * 10. If @p ix is equal to @p{0x7f800000}:
 *     @llrref{LLRQ_LIBM_E_ATAN2F___IEEE754_ATAN2F_06},
 *     @llrref{LLRQ_LIBM_E_ATAN2F___IEEE754_ATAN2F_07}
 *     1. If @p iy is equal to @p{0x7f800000}:
 *        @llrref{LLRQ_LIBM_E_ATAN2F___IEEE754_ATAN2F_06}
 *        1. Depending on @p{m}:
 *           1. Case @p 0:
 *              1. Return @p{pi_o_4 + tiny}.
 *           2. Case @p 1:
 *              1. Return @p{-pi_o_4 - tiny}.
 *           3. Case @p 2:
 *              1. Return @p{(float)3.0 * pi_o_4 + tiny}.
 *           4. Case @p 3:
 *              1. Return @p{(float)-3.0 * pi_o_4 - tiny}.
 *     2. Otherwise: @llrref{LLRQ_LIBM_E_ATAN2F___IEEE754_ATAN2F_07}
 *        1. Depending on @p{m}:
 *           1. Case @p 0:
 *              1. Return @p zero.
 *           2. Case @p 1:
 *              1. Return @p{-zero}.
 *           3. Case @p 2:
 *              1. Return @p{pi + tiny}.
 *           4. Case @p 3:
 *              1. Return @p{-pi - tiny}.
 * 11. If @p iy is equal to @p{0x7f800000}:
 *     @llrref{LLRQ_LIBM_E_ATAN2F___IEEE754_ATAN2F_08},
 *     @llrref{LLRQ_LIBM_E_ATAN2F___IEEE754_ATAN2F_12}
 *     1. If @p hy is less than @p 0:
 *        @llrref{LLRQ_LIBM_E_ATAN2F___IEEE754_ATAN2F_08}
 *        1. Return @p{-pi_o_2 - tiny}.
 *     2. Otherwise: @llrref{LLRQ_LIBM_E_ATAN2F___IEEE754_ATAN2F_12}
 *        1. Return @p{pi_o_2 + tiny}.
 * 12. Set @p k to @p{(iy - ix) >> 23}.
 *     @llrref{LLRQ_LIBM_E_ATAN2F___IEEE754_ATAN2F_09}
 * 13. If @p k is greater than @p 26:
 *     @llrref{LLRQ_LIBM_E_ATAN2F___IEEE754_ATAN2F_09}
 *     1. Set @p z to @p{pi_o_2 + (float)0.5 * pi_lo}.
 *     2. Keep only the bits @p 1 of @p m.
 * 14. Otherwise, if @p k is less than @p -26 and @p hx is less than @p 0:
 *     @llrref{LLRQ_LIBM_E_ATAN2F___IEEE754_ATAN2F_09}
 *     1. Set @p z to @p{0.0}.
 * 15. Otherwise: @llrref{LLRQ_LIBM_E_ATAN2F___IEEE754_ATAN2F_09}
 *     1. Call @p atanf() with the argument @p{fabsf(y / x)}, and store the
 *        result in @p z.
 * 16. Depending on @p{m}: @llrref{LLRQ_LIBM_E_ATAN2F___IEEE754_ATAN2F_10}
 *     1. Case @p 0:
 *        1. Return @p z.
 *     2. Case @p 1:
 *        1. Return @p{-z}.
 *     3. Case @p 2:
 *        1. Return @p{pi - (z - pi_lo)}.
 *     4. Otherwise (default):
 *        1. Return @p{(z - pi_lo) - pi}.
 *
 * @calls
 * - atanf()
 * - fabsf()
 */
float
__ieee754_atan2f(float y, float x)
{
	float z;
	int32_t k,m,hx,hy,ix,iy;

	GET_FLOAT_WORD(hx,x);
	ix = hx & 0x7fffffff;
	GET_FLOAT_WORD(hy,y);
	iy = hy & 0x7fffffff;
	if((ix > 0x7f800000) ||
	   (iy > 0x7f800000)) {	/* x or y is NaN */
	   return x + y;
	}
	if(hx == 0x3f800000) {
	    return atanf(y);   /* x=1.0 */
	}
	m = ((hy >> 31) & 1) | ((hx >> 30) & 2);	/* 2*sign(x)+sign(y) */

    /* when y = 0 */
	if(iy == 0) {
	    switch(m) {
		case 0:
		case 1: return y; 	/* atan(+-0,+anything)=+-0 */
		case 2: return  pi + tiny;/* atan(+0,-anything) = pi */
		case 3: return -pi - tiny;/* atan(-0,-anything) =-pi */
	    }
	}
    /* when x = 0 */
	if(ix == 0) {
	    if (hy < 0) {
		return -pi_o_2 - tiny;
	    } else {
		return pi_o_2 + tiny;
	    }
	}

    /* when x is INF */
	if(ix == 0x7f800000) {
	    if(iy == 0x7f800000) {
		switch(m) {
		    case 0: return  pi_o_4 + tiny;/* atan(+INF,+INF) */
		    case 1: return -pi_o_4 - tiny;/* atan(-INF,+INF) */
		    /*atan(+INF,-INF)*/
		    case 2: return  (float)3.0 * pi_o_4 + tiny;
		    /*atan(-INF,-INF)*/
		    case 3: return (float)-3.0 * pi_o_4 - tiny;
		}
	    } else {
		switch(m) {
		    case 0: return  zero  ;	/* atan(+...,+INF) */
		    case 1: return -zero  ;	/* atan(-...,+INF) */
		    case 2: return  pi + tiny  ;	/* atan(+...,-INF) */
		    case 3: return -pi - tiny  ;	/* atan(-...,-INF) */
		}
	    }
	}
    /* when y is INF */
	if(iy == 0x7f800000) {
	    if (hy < 0) {
		return -pi_o_2 - tiny;
	    } else {
		return pi_o_2 + tiny;
	    }
	}

    /* compute y/x */
	k = (iy - ix) >> 23;
	if(k > 26) {			/* |y/x| >  2**26 */
	    z = pi_o_2 + (float)0.5 * pi_lo;
	    m &= 1;
	}
	else if(k < -26 && hx < 0) {
	    z = 0.0; 	/* 0 > |y|/x > -2**-26 */
	} else {
	    z = atanf(fabsf(y / x));	/* safe to do y/x */
	}
	switch (m) {
	    case 0: return       z  ;	/* atan(+,+) */
	    case 1: return      -z  ;	/* atan(-,+) */
	    case 2: return  pi - (z - pi_lo);/* atan(+,-) */
	    default: /* case 3 */
	    	    return  (z - pi_lo) - pi;/* atan(-,-) */
	}
}
