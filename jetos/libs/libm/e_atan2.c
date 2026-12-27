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
 * __ieee754_atan2().
 * Modified by Kirill Brazhnikov, 2026-12-17: __ieee754_atan2() tests x = 1 as
 * FreeBSD's lib/msun/src/e_atan2.c does, hx==0x3ff00000&&lx==0: hx-0x3ff00000
 * overflowed for a negative x, which is undefined behaviour (the sanitizer
 * stopped there).
 * Modified by Kirill Brazhnikov, 2026-12-24: The conditional expressions with
 * constants on both sides, which clang computes both, are if statements, and
 * the bodies of these are in braces. One space on each side of the binary
 * operators, also in the code that the comments quote; the bodies of if, else
 * and loops are in braces.
 * Modified by Kirill Brazhnikov, 2026-12-27: the comments use the present names
 * of the libraries.
 * The modifications are distributed under the POK licence
 * (BSD-2-Clause, see POK-LICENSE).
 */

/* @(#)e_atan2.c 5.1 93/09/24 */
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
 * @p{__ieee754_atan2()} of libm (fdlibm, from Sun Microsystems).
 */
/* __ieee754_atan2(y,x)
 * Method :
 *	1. Reduce y to positive by atan2(y,x)=-atan2(-y,x).
 *	2. Reduce x to positive by (if x and y are unexceptional):
 *		ARG (x+iy) = arctan(y/x)   	   ... if x > 0,
 *		ARG (x+iy) = pi - arctan[y/(-x)]   ... if x < 0,
 *
 * Special cases:
 *
 *	ATAN2((anything), NaN ) is NaN;
 *	ATAN2(NAN , (anything) ) is NaN;
 *	ATAN2(+-0, +(anything but NaN)) is +-0  ;
 *	ATAN2(+-0, -(anything but NaN)) is +-pi ;
 *	ATAN2(+-(anything but 0 and NaN), 0) is +-pi/2;
 *	ATAN2(+-(anything but INF and NaN), +INF) is +-0 ;
 *	ATAN2(+-(anything but INF and NaN), -INF) is +-pi;
 *	ATAN2(+-INF,+INF ) is +-pi/4 ;
 *	ATAN2(+-INF,-INF ) is +-3pi/4;
 *	ATAN2(+-INF, (anything but,0,NaN, and INF)) is +-pi/2;
 *
 * Constants:
 * The hexadecimal values are the intended ones for the following
 * constants. The decimal values may be used, provided that the
 * compiler will convert from decimal to binary accurately enough
 * to produce the hexadecimal values shown.
 */

#include <math.h>
#include "math_private.h"

static const double
tiny = 1.0e-300,
zero = 0.0,
pi_o_4 = 7.8539816339744827900E-01, /* 0x3FE921FB, 0x54442D18 */
pi_o_2 = 1.5707963267948965580E+00, /* 0x3FF921FB, 0x54442D18 */
pi = 3.1415926535897931160E+00, /* 0x400921FB, 0x54442D18 */
pi_lo = 1.2246467991473531772E-16; /* 0x3CA1A626, 0x33145C07 */

/**
 * @funcname __ieee754_atan2
 *
 * @description
 * Computes the arc tangent of y/x, in the quadrant of (x, y): the IEEE 754 core
 * of atan2().
 *
 * @params
 * @table
 * @row{y, double, [in] The ordinate of the point, the numerator.}
 * @row{x, double, [in] The abscissa of the point, the denominator.}
 * @endtable
 *
 * @return The result.
 *
 * @globals
 * @table
 * @row{pi, const double, A constant of the algorithm}
 * @row{pi_lo, const double, A constant of the algorithm}
 * @row{pi_o_2, const double, A constant of the algorithm}
 * @row{pi_o_4, const double, A constant of the algorithm}
 * @row{tiny, const double, A constant of the algorithm}
 * @row{zero, const double, A constant of the algorithm}
 * @endtable
 *
 * @locals
 * @table
 * @row{hx, int32_t, The high word of x}
 * @row{hy, int32_t, The high word of y}
 * @row{ix, int32_t, The high word of x without the sign bit}
 * @row{iy, int32_t, The high word of y without the sign bit}
 * @row{k, int32_t, A temporary of the computation}
 * @row{lx, uint32_t, The low word of x}
 * @row{ly, uint32_t, The low word of y}
 * @row{m, int32_t, A temporary of the computation}
 * @row{z, double, A temporary of the computation}
 * @row{zh, uint32_t, The high word of z}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBM_E_ATAN2___IEEE754_ATAN2_01}: If @p y and @p x are finite
 *   and not both zero, @p{__ieee754_atan2()} shall return the arc tangent of
 *   @p y divided by @p x, in radians, in the quadrant of the point (@p x,
 *   @p y), within 2 ulp of the exact value when the rounding direction is to
 *   nearest.
 *   @traced_from{SRQ_LIBM_TRIG_004, SRQ_LIBM_GEN_007}
 *   @traces_to{LLRQ_LIBM_E_ATAN2___IEEE754_ATAN2_02,
 *     LLRQ_LIBM_E_ATAN2___IEEE754_ATAN2_05,
 *     LLRQ_LIBM_E_ATAN2___IEEE754_ATAN2_09,
 *     LLRQ_LIBM_E_ATAN2___IEEE754_ATAN2_10}
 * - @hlrid{HLRQ_LIBM_E_ATAN2___IEEE754_ATAN2_02}: If @p y is +0 or -0 and @p x
 *   is +0 or positive, @p{__ieee754_atan2()} shall return @p y.
 *   @traced_from{SRQ_LIBM_TRIG_004}
 *   @traces_to{LLRQ_LIBM_E_ATAN2___IEEE754_ATAN2_02,
 *     LLRQ_LIBM_E_ATAN2___IEEE754_ATAN2_03}
 * - @hlrid{HLRQ_LIBM_E_ATAN2___IEEE754_ATAN2_03}: If @p y is +0 or -0 and @p x
 *   is -0 or negative, @p{__ieee754_atan2()} shall return pi rounded to a
 *   double, with the sign of @p y, when the rounding direction is to nearest.
 *   @traced_from{SRQ_LIBM_TRIG_004}
 *   @traces_to{LLRQ_LIBM_E_ATAN2___IEEE754_ATAN2_04}
 * - @hlrid{HLRQ_LIBM_E_ATAN2___IEEE754_ATAN2_04}: If @p y is an infinity and
 *   @p x is finite, @p{__ieee754_atan2()} shall return pi/2 rounded to a
 *   double, with the sign of @p y, when the rounding direction is to nearest.
 *   @traced_from{SRQ_LIBM_TRIG_004}
 *   @traces_to{LLRQ_LIBM_E_ATAN2___IEEE754_ATAN2_02,
 *     LLRQ_LIBM_E_ATAN2___IEEE754_ATAN2_05,
 *     LLRQ_LIBM_E_ATAN2___IEEE754_ATAN2_08}
 * - @hlrid{HLRQ_LIBM_E_ATAN2___IEEE754_ATAN2_05}: If @p y is finite and @p x is
 *   +infinity, @p{__ieee754_atan2()} shall return 0 with the sign of @p y.
 *   @traced_from{SRQ_LIBM_TRIG_004}
 *   @traces_to{LLRQ_LIBM_E_ATAN2___IEEE754_ATAN2_03,
 *     LLRQ_LIBM_E_ATAN2___IEEE754_ATAN2_07}
 * - @hlrid{HLRQ_LIBM_E_ATAN2___IEEE754_ATAN2_06}: If @p y is finite and @p x is
 *   -infinity, @p{__ieee754_atan2()} shall return pi rounded to a double, with
 *   the sign of @p y, when the rounding direction is to nearest.
 *   @traced_from{SRQ_LIBM_TRIG_004}
 *   @traces_to{LLRQ_LIBM_E_ATAN2___IEEE754_ATAN2_04,
 *     LLRQ_LIBM_E_ATAN2___IEEE754_ATAN2_07}
 * - @hlrid{HLRQ_LIBM_E_ATAN2___IEEE754_ATAN2_07}: If @p y is an infinity and
 *   @p x is +infinity, @p{__ieee754_atan2()} shall return pi/4 rounded to a
 *   double, with the sign of @p y, when the rounding direction is to nearest.
 *   @traced_from{SRQ_LIBM_TRIG_004}
 *   @traces_to{LLRQ_LIBM_E_ATAN2___IEEE754_ATAN2_06}
 * - @hlrid{HLRQ_LIBM_E_ATAN2___IEEE754_ATAN2_08}: If @p y is an infinity and
 *   @p x is -infinity, @p{__ieee754_atan2()} shall return 3*pi/4 rounded to a
 *   double, with the sign of @p y, when the rounding direction is to nearest.
 *   @traced_from{SRQ_LIBM_TRIG_004}
 *   @traces_to{LLRQ_LIBM_E_ATAN2___IEEE754_ATAN2_06}
 * - @hlrid{HLRQ_LIBM_E_ATAN2___IEEE754_ATAN2_09}: If @p y or @p x is a NaN,
 *   @p{__ieee754_atan2()} shall return a NaN.
 *   @traced_from{SRQ_LIBM_TRIG_004}
 *   @traces_to{LLRQ_LIBM_E_ATAN2___IEEE754_ATAN2_01}
 *
 * @llr
 * - @llrid{LLRQ_LIBM_E_ATAN2___IEEE754_ATAN2_01}: If @p{(ix | ((lx | -lx) >>
 *   31))} or @p{(iy | ((ly | -ly) >> 31))} is greater than @p{0x7ff00000} (@p x
 *   or @p y is a NaN), @p{__ieee754_atan2()} shall return @p{x + y}.
 *   @traced_from{HLRQ_LIBM_E_ATAN2___IEEE754_ATAN2_09}
 * - @llrid{LLRQ_LIBM_E_ATAN2___IEEE754_ATAN2_02}: If @p x and @p y are not NaNs
 *   and @p hx is @p{0x3ff00000} and @p lx is 0 (@p x is 1),
 *   @p{__ieee754_atan2()} shall call @p atan() once with @p y and return its
 *   result.
 *   @traced_from{HLRQ_LIBM_E_ATAN2___IEEE754_ATAN2_01,
 *     HLRQ_LIBM_E_ATAN2___IEEE754_ATAN2_02,
 *     HLRQ_LIBM_E_ATAN2___IEEE754_ATAN2_04}
 * - @llrid{LLRQ_LIBM_E_ATAN2___IEEE754_ATAN2_03}: If @p x and @p y are not
 *   NaNs, @p x is not 1 and @p{(iy | ly)} is 0 (@p y is 0) and @p m
 *   (@p{((hy >> 31) & 1) | ((hx >> 30) & 2)}) is 0 or 1, @p{__ieee754_atan2()}
 *   shall return @p y.
 *   @traced_from{HLRQ_LIBM_E_ATAN2___IEEE754_ATAN2_02,
 *     HLRQ_LIBM_E_ATAN2___IEEE754_ATAN2_05}
 * - @llrid{LLRQ_LIBM_E_ATAN2___IEEE754_ATAN2_04}: If @p x and @p y are not
 *   NaNs, @p x is not 1, @p{(iy | ly)} is 0 and @p m
 *   (@p{((hy >> 31) & 1) | ((hx >> 30) & 2)}) is 2, @p{__ieee754_atan2()} shall
 *   return @p{pi + tiny}, and if it is 3, @p{-pi - tiny}.
 *   @traced_from{HLRQ_LIBM_E_ATAN2___IEEE754_ATAN2_03,
 *     HLRQ_LIBM_E_ATAN2___IEEE754_ATAN2_06}
 * - @llrid{LLRQ_LIBM_E_ATAN2___IEEE754_ATAN2_05}: If @p x and @p y are not
 *   NaNs, @p x is not 1, @p y is not 0 and @p{(ix | lx)} is 0 (@p x is 0),
 *   @p{__ieee754_atan2()} shall return @p{-pi_o_2 - tiny} if @p hy is less than
 *   0, and @p{pi_o_2 + tiny} if it is not.
 *   @traced_from{HLRQ_LIBM_E_ATAN2___IEEE754_ATAN2_01,
 *     HLRQ_LIBM_E_ATAN2___IEEE754_ATAN2_04}
 * - @llrid{LLRQ_LIBM_E_ATAN2___IEEE754_ATAN2_06}: If @p x and @p y are not
 *   NaNs, @p x is not 1, @p y and @p x are not 0, and @p ix and @p iy are
 *   @p{0x7ff00000} (both are infinities), @p{__ieee754_atan2()} shall return
 *   @p{pi_o_4 + tiny}, @p{-pi_o_4 - tiny}, @p{3.0 * pi_o_4 + tiny} or
 *   @p{-3.0 * pi_o_4 - tiny} for @p m (@p{((hy >> 31) & 1) | ((hx >> 30) & 2)})
 *   0, 1, 2 or 3.
 *   @traced_from{HLRQ_LIBM_E_ATAN2___IEEE754_ATAN2_07,
 *     HLRQ_LIBM_E_ATAN2___IEEE754_ATAN2_08}
 * - @llrid{LLRQ_LIBM_E_ATAN2___IEEE754_ATAN2_07}: If @p x and @p y are not
 *   NaNs, @p x is not 1, @p y and @p x are not 0, @p ix is @p{0x7ff00000} and
 *   @p iy is not (@p x is an infinity and @p y finite), @p{__ieee754_atan2()}
 *   shall return @p zero, @p{-zero}, @p{pi + tiny} or @p{-pi - tiny} for @p m
 *   (@p{((hy >> 31) & 1) | ((hx >> 30) & 2)}) 0, 1, 2 or 3.
 *   @traced_from{HLRQ_LIBM_E_ATAN2___IEEE754_ATAN2_05,
 *     HLRQ_LIBM_E_ATAN2___IEEE754_ATAN2_06}
 * - @llrid{LLRQ_LIBM_E_ATAN2___IEEE754_ATAN2_08}: If @p x and @p y are not
 *   NaNs, @p x is not 1, @p y and @p x are not 0, @p ix is not @p{0x7ff00000}
 *   and @p iy is (@p y is an infinity and @p x finite), @p{__ieee754_atan2()}
 *   shall return @p{-pi_o_2 - tiny} if @p hy is less than 0, and @p{pi_o_2 +
 *   tiny} if it is not.
 *   @traced_from{HLRQ_LIBM_E_ATAN2___IEEE754_ATAN2_04}
 * - @llrid{LLRQ_LIBM_E_ATAN2___IEEE754_ATAN2_09}: If @p x and @p y are finite
 *   and not 0 and @p x is not 1, @p{__ieee754_atan2()} shall set @p z to
 *   @p{pi_o_2 + 0.5 * pi_lo} if @p k, @p{(iy - ix) >> 20}, is greater than 60,
 *   to 0 if @p hx is less than 0 and @p k is less than -60, and to the result
 *   of @p atan(), called once with the result of @p fabs() for @p{y / x}, if
 *   neither holds.
 *   @traced_from{HLRQ_LIBM_E_ATAN2___IEEE754_ATAN2_01}
 * - @llrid{LLRQ_LIBM_E_ATAN2___IEEE754_ATAN2_10}: If @p x and @p y are finite
 *   and not 0 and @p x is not 1, @p{__ieee754_atan2()} shall return @p z if
 *   @p m (@p{((hy >> 31) & 1) | ((hx >> 30) & 2)}) is 0, @p z with its sign bit
 *   inverted if it is 1, @p{pi - (z - pi_lo)} if it is 2, and @p{(z - pi_lo) -
 *   pi} if it is 3.
 *   @traced_from{HLRQ_LIBM_E_ATAN2___IEEE754_ATAN2_01}
 *
 * @design
 * 1. Use the macro @p EXTRACT_WORDS() with the arguments @p hx, @p lx and @p x.
 *    @llrref{LLRQ_LIBM_E_ATAN2___IEEE754_ATAN2_01},
 *    @llrref{LLRQ_LIBM_E_ATAN2___IEEE754_ATAN2_02},
 *    @llrref{LLRQ_LIBM_E_ATAN2___IEEE754_ATAN2_03},
 *    @llrref{LLRQ_LIBM_E_ATAN2___IEEE754_ATAN2_04},
 *    @llrref{LLRQ_LIBM_E_ATAN2___IEEE754_ATAN2_05},
 *    @llrref{LLRQ_LIBM_E_ATAN2___IEEE754_ATAN2_06},
 *    @llrref{LLRQ_LIBM_E_ATAN2___IEEE754_ATAN2_07},
 *    @llrref{LLRQ_LIBM_E_ATAN2___IEEE754_ATAN2_08},
 *    @llrref{LLRQ_LIBM_E_ATAN2___IEEE754_ATAN2_09},
 *    @llrref{LLRQ_LIBM_E_ATAN2___IEEE754_ATAN2_10}
 * 2. Set @p ix to @p{hx & 0x7fffffff}.
 *    @llrref{LLRQ_LIBM_E_ATAN2___IEEE754_ATAN2_01},
 *    @llrref{LLRQ_LIBM_E_ATAN2___IEEE754_ATAN2_02},
 *    @llrref{LLRQ_LIBM_E_ATAN2___IEEE754_ATAN2_03},
 *    @llrref{LLRQ_LIBM_E_ATAN2___IEEE754_ATAN2_04},
 *    @llrref{LLRQ_LIBM_E_ATAN2___IEEE754_ATAN2_05},
 *    @llrref{LLRQ_LIBM_E_ATAN2___IEEE754_ATAN2_06},
 *    @llrref{LLRQ_LIBM_E_ATAN2___IEEE754_ATAN2_07},
 *    @llrref{LLRQ_LIBM_E_ATAN2___IEEE754_ATAN2_08},
 *    @llrref{LLRQ_LIBM_E_ATAN2___IEEE754_ATAN2_09},
 *    @llrref{LLRQ_LIBM_E_ATAN2___IEEE754_ATAN2_10}
 * 3. Use the macro @p EXTRACT_WORDS() with the arguments @p hy, @p ly and @p y.
 *    @llrref{LLRQ_LIBM_E_ATAN2___IEEE754_ATAN2_01},
 *    @llrref{LLRQ_LIBM_E_ATAN2___IEEE754_ATAN2_02},
 *    @llrref{LLRQ_LIBM_E_ATAN2___IEEE754_ATAN2_03},
 *    @llrref{LLRQ_LIBM_E_ATAN2___IEEE754_ATAN2_04},
 *    @llrref{LLRQ_LIBM_E_ATAN2___IEEE754_ATAN2_05},
 *    @llrref{LLRQ_LIBM_E_ATAN2___IEEE754_ATAN2_06},
 *    @llrref{LLRQ_LIBM_E_ATAN2___IEEE754_ATAN2_07},
 *    @llrref{LLRQ_LIBM_E_ATAN2___IEEE754_ATAN2_08},
 *    @llrref{LLRQ_LIBM_E_ATAN2___IEEE754_ATAN2_09},
 *    @llrref{LLRQ_LIBM_E_ATAN2___IEEE754_ATAN2_10}
 * 4. Set @p iy to @p{hy & 0x7fffffff}.
 *    @llrref{LLRQ_LIBM_E_ATAN2___IEEE754_ATAN2_01},
 *    @llrref{LLRQ_LIBM_E_ATAN2___IEEE754_ATAN2_02},
 *    @llrref{LLRQ_LIBM_E_ATAN2___IEEE754_ATAN2_03},
 *    @llrref{LLRQ_LIBM_E_ATAN2___IEEE754_ATAN2_04},
 *    @llrref{LLRQ_LIBM_E_ATAN2___IEEE754_ATAN2_05},
 *    @llrref{LLRQ_LIBM_E_ATAN2___IEEE754_ATAN2_06},
 *    @llrref{LLRQ_LIBM_E_ATAN2___IEEE754_ATAN2_07},
 *    @llrref{LLRQ_LIBM_E_ATAN2___IEEE754_ATAN2_08},
 *    @llrref{LLRQ_LIBM_E_ATAN2___IEEE754_ATAN2_09},
 *    @llrref{LLRQ_LIBM_E_ATAN2___IEEE754_ATAN2_10}
 * 5. If @p{(ix | ((lx | -lx) >> 31))} is greater than @p{0x7ff00000} or
 *    @p{(iy | ((ly | -ly) >> 31))} is greater than @p{0x7ff00000}:
 *    @llrref{LLRQ_LIBM_E_ATAN2___IEEE754_ATAN2_01}
 *    1. Return @p{x + y}.
 * 6. If @p hx is equal to @p{0x3ff00000} and @p lx is equal to @p 0:
 *    @llrref{LLRQ_LIBM_E_ATAN2___IEEE754_ATAN2_02}
 *    1. Call @p atan() with the argument @p y, and return its result.
 * 7. Set @p m to @p{((hy >> 31) & 1) | ((hx >> 30) & 2)}.
 *    @llrref{LLRQ_LIBM_E_ATAN2___IEEE754_ATAN2_03},
 *    @llrref{LLRQ_LIBM_E_ATAN2___IEEE754_ATAN2_04},
 *    @llrref{LLRQ_LIBM_E_ATAN2___IEEE754_ATAN2_06},
 *    @llrref{LLRQ_LIBM_E_ATAN2___IEEE754_ATAN2_07},
 *    @llrref{LLRQ_LIBM_E_ATAN2___IEEE754_ATAN2_10}
 * 8. If @p{(iy | ly)} is equal to @p 0:
 *    @llrref{LLRQ_LIBM_E_ATAN2___IEEE754_ATAN2_03},
 *    @llrref{LLRQ_LIBM_E_ATAN2___IEEE754_ATAN2_04}
 *    1. Depending on @p{m}:
 *       1. Case @p 0 or @p 1: @llrref{LLRQ_LIBM_E_ATAN2___IEEE754_ATAN2_03}
 *          1. Return @p y.
 *       2. Case @p 2: @llrref{LLRQ_LIBM_E_ATAN2___IEEE754_ATAN2_04}
 *          1. Return @p{pi + tiny}.
 *       3. Case @p 3: @llrref{LLRQ_LIBM_E_ATAN2___IEEE754_ATAN2_04}
 *          1. Return @p{-pi - tiny}.
 * 9. If @p{(ix | lx)} is equal to @p 0:
 *    @llrref{LLRQ_LIBM_E_ATAN2___IEEE754_ATAN2_05}
 *    1. If @p hy is less than @p 0:
 *       1. Return @p{-pi_o_2 - tiny}.
 *    2. Otherwise:
 *       1. Return @p{pi_o_2 + tiny}.
 * 10. If @p ix is equal to @p{0x7ff00000}:
 *     @llrref{LLRQ_LIBM_E_ATAN2___IEEE754_ATAN2_06},
 *     @llrref{LLRQ_LIBM_E_ATAN2___IEEE754_ATAN2_07}
 *     1. If @p iy is equal to @p{0x7ff00000}:
 *        @llrref{LLRQ_LIBM_E_ATAN2___IEEE754_ATAN2_06}
 *        1. Depending on @p{m}:
 *           1. Case @p 0:
 *              1. Return @p{pi_o_4 + tiny}.
 *           2. Case @p 1:
 *              1. Return @p{-pi_o_4 - tiny}.
 *           3. Case @p 2:
 *              1. Return @p{3.0 * pi_o_4 + tiny}.
 *           4. Case @p 3:
 *              1. Return @p{-3.0 * pi_o_4 - tiny}.
 *     2. Otherwise: @llrref{LLRQ_LIBM_E_ATAN2___IEEE754_ATAN2_07}
 *        1. Depending on @p{m}:
 *           1. Case @p 0:
 *              1. Return @p zero.
 *           2. Case @p 1:
 *              1. Return @p{-zero}.
 *           3. Case @p 2:
 *              1. Return @p{pi + tiny}.
 *           4. Case @p 3:
 *              1. Return @p{-pi - tiny}.
 * 11. If @p iy is equal to @p{0x7ff00000}:
 *     @llrref{LLRQ_LIBM_E_ATAN2___IEEE754_ATAN2_08}
 *     1. If @p hy is less than @p 0:
 *        1. Return @p{-pi_o_2 - tiny}.
 *     2. Otherwise:
 *        1. Return @p{pi_o_2 + tiny}.
 * 12. Set @p k to @p{(iy - ix) >> 20}.
 *     @llrref{LLRQ_LIBM_E_ATAN2___IEEE754_ATAN2_09}
 * 13. If @p k is greater than @p 60:
 *     @llrref{LLRQ_LIBM_E_ATAN2___IEEE754_ATAN2_09}
 *     1. Set @p z to @p{pi_o_2 + 0.5 * pi_lo}.
 * 14. Otherwise, if @p hx is less than @p 0 and @p k is less than @p -60:
 *     @llrref{LLRQ_LIBM_E_ATAN2___IEEE754_ATAN2_09}
 *     1. Set @p z to @p{0.0}.
 * 15. Otherwise: @llrref{LLRQ_LIBM_E_ATAN2___IEEE754_ATAN2_09}
 *     1. Call @p atan() with the argument @p{fabs(y / x)}, and store the result
 *        in @p z.
 * 16. Depending on @p{m}: @llrref{LLRQ_LIBM_E_ATAN2___IEEE754_ATAN2_10}
 *     1. Case @p 0:
 *        1. Return @p z.
 *     2. Case @p 1:
 *        1. Use the macro @p GET_HIGH_WORD() with the arguments @p zh and @p z.
 *        2. Use the macro @p SET_HIGH_WORD() with the arguments @p z and @p{zh
 *           ^ 0x80000000}.
 *        3. Return @p z.
 *     3. Case @p 2:
 *        1. Return @p{pi - (z - pi_lo)}.
 *     4. Otherwise (default):
 *        1. Return @p{(z - pi_lo) - pi}.
 *
 * @calls
 * - atan()
 * - fabs()
 */
double
__ieee754_atan2(double y, double x)
{
	double z;
	int32_t k,m,hx,hy,ix,iy;
	uint32_t lx,ly;

	EXTRACT_WORDS(hx,lx,x);
	ix = hx & 0x7fffffff;
	EXTRACT_WORDS(hy,ly,y);
	iy = hy & 0x7fffffff;
	if(((ix | ((lx | -lx) >> 31)) > 0x7ff00000) ||
	   ((iy | ((ly | -ly) >> 31)) > 0x7ff00000)) {	/* x or y is NaN */
	   return x + y;
	}
	if(hx == 0x3ff00000 && lx == 0) {
	    return atan(y);   /* x=1.0 */
	}
	m = ((hy >> 31) & 1) | ((hx >> 30) & 2);	/* 2*sign(x)+sign(y) */

    /* when y = 0 */
	if((iy | ly) == 0) {
	    switch(m) {
		case 0:
		case 1: return y; 	/* atan(+-0,+anything)=+-0 */
		case 2: return  pi + tiny;/* atan(+0,-anything) = pi */
		case 3: return -pi - tiny;/* atan(-0,-anything) =-pi */
	    }
	}
    /* when x = 0 */
	if((ix | lx) == 0) {
	    if(hy < 0) {
		return -pi_o_2 - tiny;
	    } else {
		return pi_o_2 + tiny;
	    }
	}

    /* when x is INF */
	if(ix == 0x7ff00000) {
	    if(iy == 0x7ff00000) {
		switch(m) {
		    case 0: return  pi_o_4 + tiny;/* atan(+INF,+INF) */
		    case 1: return -pi_o_4 - tiny;/* atan(-INF,+INF) */
		    case 2: return  3.0 * pi_o_4 + tiny;/*atan(+INF,-INF)*/
		    case 3: return -3.0 * pi_o_4 - tiny;/*atan(-INF,-INF)*/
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
	if(iy == 0x7ff00000) {
	    if(hy < 0) {
		return -pi_o_2 - tiny;
	    } else {
		return pi_o_2 + tiny;
	    }
	}

    /* compute y/x */
	k = (iy - ix) >> 20;
	if(k > 60) {
	    z = pi_o_2 + 0.5 * pi_lo; 	/* |y/x| >  2**60 */
	} else if(hx < 0 && k < -60) {
	    z = 0.0; 	/* |y|/x < -2**60 */
	} else {
	    z = atan(fabs(y / x));		/* safe to do y/x */
	}
	switch (m) {
	    case 0: return       z  ;	/* atan(+,+) */
	    case 1: {
	    	      uint32_t zh;
		      GET_HIGH_WORD(zh,z);
		      SET_HIGH_WORD(z,zh ^ 0x80000000);
		    }
		    return       z  ;	/* atan(-,+) */
	    case 2: return  pi - (z - pi_lo);/* atan(+,-) */
	    default: /* case 3 */
	    	    return  (z - pi_lo) - pi;/* atan(-,-) */
	}
}
