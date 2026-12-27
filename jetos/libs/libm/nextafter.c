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
 * Modified by Kirill Brazhnikov, 2026-12-18: y is returned when x is equal to
 * y, as POSIX requires and as in FreeBSD's lib/msun/src/s_nextafter.c (main,
 * 2813ca7d2514) (nextafter(+0, -0) is -0); high and low level requirements of
 * nextafter(). An overflow returns the infinity in every rounding direction
 * (x+x gave the largest finite number in the directed ones) and raises the
 * overflow exception through the volatile t, as FreeBSD does.
 * Modified by Kirill Brazhnikov, 2026-12-24: one space on each side of the
 * binary operators, also in the code that the comments quote; the bodies of if,
 * else and loops are in braces.
 * Modified by Kirill Brazhnikov, 2026-12-27: the comments use the present names
 * of the libraries.
 * The modifications are distributed under the POK licence
 * (BSD-2-Clause, see POK-LICENSE).
 */

/* @(#)s_nextafter.c 5.1 93/09/24 */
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
 * nextafter() of libm (fdlibm, from Sun Microsystems).
 */

/* IEEE functions
 *	nextafter(x,y)
 *	return the next machine floating-point number of x in the
 *	direction toward y.
 *   Special cases:
 */

#include <math.h>
#include "math_private.h"

/**
 * @funcname nextafter
 *
 * @description
 * Computes the next representable value after x in the direction of y (C
 * standard).
 *
 * @params
 * @table
 * @row{x, double, [in] The argument.}
 * @row{y, double, [in] The second argument.}
 * @endtable
 *
 * @return The next double after x in the direction of y.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{hx, int32_t, The high word of x}
 * @row{hy, int32_t, The high word of y, then the exponent bits of the result}
 * @row{ix, int32_t, hx without its sign bit}
 * @row{iy, int32_t, hy without its sign bit}
 * @row{lx, uint32_t, The low word of x}
 * @row{ly, uint32_t, The low word of y}
 * @row{t, volatile double, The infinity whose computation raises the overflow
 *   exception}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBM_NEXTAFTER_NEXTAFTER_01}: If @p x and @p y are not NaNs and
 *   not equal, and the next double after @p x in the direction of @p y is
 *   finite and normal, @p nextafter() shall return that double.
 *   @traced_from{SRQ_LIBM_MANIP_003}
 *   @traces_to{LLRQ_LIBM_NEXTAFTER_NEXTAFTER_06,
 *     LLRQ_LIBM_NEXTAFTER_NEXTAFTER_07, LLRQ_LIBM_NEXTAFTER_NEXTAFTER_08,
 *     LLRQ_LIBM_NEXTAFTER_NEXTAFTER_09, LLRQ_LIBM_NEXTAFTER_NEXTAFTER_10,
 *     LLRQ_LIBM_NEXTAFTER_NEXTAFTER_14}
 * - @hlrid{HLRQ_LIBM_NEXTAFTER_NEXTAFTER_02}: If @p x is equal to @p y,
 *   @p nextafter() shall return @p y.
 *   @traced_from{SRQ_LIBM_MANIP_003}
 *   @traces_to{LLRQ_LIBM_NEXTAFTER_NEXTAFTER_02}
 * - @hlrid{HLRQ_LIBM_NEXTAFTER_NEXTAFTER_03}: If @p x or @p y is a NaN,
 *   @p nextafter() shall return a NaN.
 *   @traced_from{SRQ_LIBM_MANIP_003}
 *   @traces_to{LLRQ_LIBM_NEXTAFTER_NEXTAFTER_01}
 * - @hlrid{HLRQ_LIBM_NEXTAFTER_NEXTAFTER_04}: If @p x is finite and the next
 *   double after @p x in the direction of @p y is an infinity, @p nextafter()
 *   shall return @p{HUGE_VAL} with the sign of @p x and raise @p{FE_OVERFLOW}.
 *   @traced_from{SRQ_LIBM_MANIP_003}
 *   @traces_to{LLRQ_LIBM_NEXTAFTER_NEXTAFTER_06,
 *     LLRQ_LIBM_NEXTAFTER_NEXTAFTER_07, LLRQ_LIBM_NEXTAFTER_NEXTAFTER_08,
 *     LLRQ_LIBM_NEXTAFTER_NEXTAFTER_09, LLRQ_LIBM_NEXTAFTER_NEXTAFTER_10,
 *     LLRQ_LIBM_NEXTAFTER_NEXTAFTER_11, LLRQ_LIBM_NEXTAFTER_NEXTAFTER_14}
 * - @hlrid{HLRQ_LIBM_NEXTAFTER_NEXTAFTER_05}: If @p x and @p y are not equal
 *   and the next double after @p x in the direction of @p y is subnormal or
 *   zero, @p nextafter() shall return that double and raise @p{FE_UNDERFLOW}.
 *   @traced_from{SRQ_LIBM_MANIP_003}
 *   @traces_to{LLRQ_LIBM_NEXTAFTER_NEXTAFTER_03,
 *     LLRQ_LIBM_NEXTAFTER_NEXTAFTER_04, LLRQ_LIBM_NEXTAFTER_NEXTAFTER_05,
 *     LLRQ_LIBM_NEXTAFTER_NEXTAFTER_06, LLRQ_LIBM_NEXTAFTER_NEXTAFTER_07,
 *     LLRQ_LIBM_NEXTAFTER_NEXTAFTER_08, LLRQ_LIBM_NEXTAFTER_NEXTAFTER_09,
 *     LLRQ_LIBM_NEXTAFTER_NEXTAFTER_10, LLRQ_LIBM_NEXTAFTER_NEXTAFTER_12,
 *     LLRQ_LIBM_NEXTAFTER_NEXTAFTER_13}
 *
 * @llr
 * - @llrid{LLRQ_LIBM_NEXTAFTER_NEXTAFTER_01}: If @p x or @p y is a NaN (@p ix,
 *   the high word of @p x without its sign bit, is at least @p{0x7ff00000} and
 *   @p{((ix - 0x7ff00000) | lx)} is not 0, or the same holds for @p iy and
 *   @p ly), @p nextafter() shall return @p{x + y}.
 *   @traced_from{HLRQ_LIBM_NEXTAFTER_NEXTAFTER_03}
 * - @llrid{LLRQ_LIBM_NEXTAFTER_NEXTAFTER_02}: If neither @p x nor @p y is a NaN
 *   and @p x is equal to @p y, @p nextafter() shall return @p y.
 *   @traced_from{HLRQ_LIBM_NEXTAFTER_NEXTAFTER_02}
 * - @llrid{LLRQ_LIBM_NEXTAFTER_NEXTAFTER_03}: If neither @p x nor @p y is a
 *   NaN, @p x is not equal to @p y and @p ix and @p lx are 0 (@p x is zero),
 *   @p nextafter() shall set @p x to the number whose high word is
 *   @p{hy & 0x80000000} and whose low word is 1, the smallest subnormal double
 *   with the sign of @p y, and set @p y to @p{x * x}.
 *   @traced_from{HLRQ_LIBM_NEXTAFTER_NEXTAFTER_05}
 * - @llrid{LLRQ_LIBM_NEXTAFTER_NEXTAFTER_04}: If neither @p x nor @p y is a
 *   NaN, @p x is not equal to @p y, @p x is zero and @p{x * x} is equal to the
 *   new @p x, @p nextafter() shall return @p y.
 *   @traced_from{HLRQ_LIBM_NEXTAFTER_NEXTAFTER_05}
 * - @llrid{LLRQ_LIBM_NEXTAFTER_NEXTAFTER_05}: If neither @p x nor @p y is a
 *   NaN, @p x is not equal to @p y, @p x is zero and @p{x * x} is not equal to
 *   the new @p x, @p nextafter() shall return @p x.
 *   @traced_from{HLRQ_LIBM_NEXTAFTER_NEXTAFTER_05}
 * - @llrid{LLRQ_LIBM_NEXTAFTER_NEXTAFTER_06}: If and only if neither @p x nor
 *   @p y is a NaN, @p x is not equal to @p y and @p x is not zero, either @p hx
 *   is not less than 0 and (@p hx is greater than @p hy, or @p hx is equal to
 *   @p hy and @p lx is greater than @p ly), or @p hx is less than 0 and (@p hy
 *   is not less than 0, or @p hx is greater than @p hy, or @p hx is equal to
 *   @p hy and @p lx is greater than @p ly), and @p lx is 0, @p nextafter()
 *   shall subtract 1 from @p hx.
 *   @traced_from{HLRQ_LIBM_NEXTAFTER_NEXTAFTER_01,
 *     HLRQ_LIBM_NEXTAFTER_NEXTAFTER_04, HLRQ_LIBM_NEXTAFTER_NEXTAFTER_05}
 * - @llrid{LLRQ_LIBM_NEXTAFTER_NEXTAFTER_07}: If neither @p x nor @p y is a
 *   NaN, @p x is not equal to @p y and @p x is not zero and either @p hx is not
 *   less than 0 and (@p hx is greater than @p hy, or @p hx is equal to @p hy
 *   and @p lx is greater than @p ly), or @p hx is less than 0 and (@p hy is not
 *   less than 0, or @p hx is greater than @p hy, or @p hx is equal to @p hy and
 *   @p lx is greater than @p ly), @p nextafter() shall subtract 1 from @p lx.
 *   @traced_from{HLRQ_LIBM_NEXTAFTER_NEXTAFTER_01,
 *     HLRQ_LIBM_NEXTAFTER_NEXTAFTER_04, HLRQ_LIBM_NEXTAFTER_NEXTAFTER_05}
 * - @llrid{LLRQ_LIBM_NEXTAFTER_NEXTAFTER_08}: If neither @p x nor @p y is a
 *   NaN, @p x is not equal to @p y and @p x is not zero and either @p hx is not
 *   less than 0 and not (@p hx is greater than @p hy, or @p hx is equal to
 *   @p hy and @p lx is greater than @p ly), or @p hx is less than 0, @p hy is
 *   less than 0 and not (@p hx is greater than @p hy, or @p hx is equal to
 *   @p hy and @p lx is greater than @p ly), @p nextafter() shall add 1 to
 *   @p lx.
 *   @traced_from{HLRQ_LIBM_NEXTAFTER_NEXTAFTER_01,
 *     HLRQ_LIBM_NEXTAFTER_NEXTAFTER_04, HLRQ_LIBM_NEXTAFTER_NEXTAFTER_05}
 * - @llrid{LLRQ_LIBM_NEXTAFTER_NEXTAFTER_09}: If and only if neither @p x nor
 *   @p y is a NaN, @p x is not equal to @p y and @p x is not zero, either @p hx
 *   is not less than 0 and not (@p hx is greater than @p hy, or @p hx is equal
 *   to @p hy and @p lx is greater than @p ly), or @p hx is less than 0, @p hy
 *   is less than 0 and not (@p hx is greater than @p hy, or @p hx is equal to
 *   @p hy and @p lx is greater than @p ly), and @p lx is then 0, @p nextafter()
 *   shall add 1 to @p hx.
 *   @traced_from{HLRQ_LIBM_NEXTAFTER_NEXTAFTER_01,
 *     HLRQ_LIBM_NEXTAFTER_NEXTAFTER_04, HLRQ_LIBM_NEXTAFTER_NEXTAFTER_05}
 * - @llrid{LLRQ_LIBM_NEXTAFTER_NEXTAFTER_10}: If neither @p x nor @p y is a
 *   NaN, @p x is not equal to @p y and @p x is not zero, @p nextafter() shall
 *   set @p hy to the exponent bits of @p hx, @p{hx & 0x7ff00000}.
 *   @traced_from{HLRQ_LIBM_NEXTAFTER_NEXTAFTER_01,
 *     HLRQ_LIBM_NEXTAFTER_NEXTAFTER_04, HLRQ_LIBM_NEXTAFTER_NEXTAFTER_05}
 * - @llrid{LLRQ_LIBM_NEXTAFTER_NEXTAFTER_11}: If neither @p x nor @p y is a
 *   NaN, @p x is not equal to @p y and @p x is not zero and @p hy is then at
 *   least @p{0x7ff00000} (the next double is an infinity), @p nextafter() shall
 *   set @p t, a volatile double, to @p{x + x}, which raises the overflow
 *   exception.
 *   @traced_from{HLRQ_LIBM_NEXTAFTER_NEXTAFTER_04}
 * - @llrid{LLRQ_LIBM_NEXTAFTER_NEXTAFTER_12}: If neither @p x nor @p y is a
 *   NaN, @p x is not equal to @p y and @p x is not zero and @p hy is then less
 *   than @p{0x00100000}, @p nextafter() shall set @p y to @p{x * x}.
 *   @traced_from{HLRQ_LIBM_NEXTAFTER_NEXTAFTER_05}
 * - @llrid{LLRQ_LIBM_NEXTAFTER_NEXTAFTER_13}: If neither @p x nor @p y is a
 *   NaN, @p x is not equal to @p y and @p x is not zero, @p hy is then less
 *   than @p{0x00100000} and @p y is not equal to @p x, @p nextafter() shall set
 *   the high word of @p y to @p hx and its low word to @p lx and return @p y.
 *   @traced_from{HLRQ_LIBM_NEXTAFTER_NEXTAFTER_05}
 * - @llrid{LLRQ_LIBM_NEXTAFTER_NEXTAFTER_14}: If neither @p x nor @p y is a
 *   NaN, @p x is not equal to @p y and @p x is not zero and @p hy is then at
 *   least @p{0x00100000}, or less than @p{0x00100000} with @p y equal to @p x,
 *   @p nextafter() shall set the high word of @p x to @p hx and its low word to
 *   @p lx and return @p x.
 *   @traced_from{HLRQ_LIBM_NEXTAFTER_NEXTAFTER_01,
 *     HLRQ_LIBM_NEXTAFTER_NEXTAFTER_04}
 *
 * @design
 * 1. Use the macro @p EXTRACT_WORDS() with the arguments @p hx, @p lx and @p x.
 *    @llrref{LLRQ_LIBM_NEXTAFTER_NEXTAFTER_01},
 *    @llrref{LLRQ_LIBM_NEXTAFTER_NEXTAFTER_02},
 *    @llrref{LLRQ_LIBM_NEXTAFTER_NEXTAFTER_03},
 *    @llrref{LLRQ_LIBM_NEXTAFTER_NEXTAFTER_04},
 *    @llrref{LLRQ_LIBM_NEXTAFTER_NEXTAFTER_05},
 *    @llrref{LLRQ_LIBM_NEXTAFTER_NEXTAFTER_06},
 *    @llrref{LLRQ_LIBM_NEXTAFTER_NEXTAFTER_07},
 *    @llrref{LLRQ_LIBM_NEXTAFTER_NEXTAFTER_08},
 *    @llrref{LLRQ_LIBM_NEXTAFTER_NEXTAFTER_09},
 *    @llrref{LLRQ_LIBM_NEXTAFTER_NEXTAFTER_10},
 *    @llrref{LLRQ_LIBM_NEXTAFTER_NEXTAFTER_11},
 *    @llrref{LLRQ_LIBM_NEXTAFTER_NEXTAFTER_12},
 *    @llrref{LLRQ_LIBM_NEXTAFTER_NEXTAFTER_13},
 *    @llrref{LLRQ_LIBM_NEXTAFTER_NEXTAFTER_14}
 * 2. Use the macro @p EXTRACT_WORDS() with the arguments @p hy, @p ly and @p y.
 *    @llrref{LLRQ_LIBM_NEXTAFTER_NEXTAFTER_01},
 *    @llrref{LLRQ_LIBM_NEXTAFTER_NEXTAFTER_02},
 *    @llrref{LLRQ_LIBM_NEXTAFTER_NEXTAFTER_03},
 *    @llrref{LLRQ_LIBM_NEXTAFTER_NEXTAFTER_04},
 *    @llrref{LLRQ_LIBM_NEXTAFTER_NEXTAFTER_05},
 *    @llrref{LLRQ_LIBM_NEXTAFTER_NEXTAFTER_06},
 *    @llrref{LLRQ_LIBM_NEXTAFTER_NEXTAFTER_07},
 *    @llrref{LLRQ_LIBM_NEXTAFTER_NEXTAFTER_08},
 *    @llrref{LLRQ_LIBM_NEXTAFTER_NEXTAFTER_09},
 *    @llrref{LLRQ_LIBM_NEXTAFTER_NEXTAFTER_10},
 *    @llrref{LLRQ_LIBM_NEXTAFTER_NEXTAFTER_11},
 *    @llrref{LLRQ_LIBM_NEXTAFTER_NEXTAFTER_12},
 *    @llrref{LLRQ_LIBM_NEXTAFTER_NEXTAFTER_13},
 *    @llrref{LLRQ_LIBM_NEXTAFTER_NEXTAFTER_14}
 * 3. Set @p ix to @p{hx & 0x7fffffff}.
 *    @llrref{LLRQ_LIBM_NEXTAFTER_NEXTAFTER_01},
 *    @llrref{LLRQ_LIBM_NEXTAFTER_NEXTAFTER_02},
 *    @llrref{LLRQ_LIBM_NEXTAFTER_NEXTAFTER_03},
 *    @llrref{LLRQ_LIBM_NEXTAFTER_NEXTAFTER_04},
 *    @llrref{LLRQ_LIBM_NEXTAFTER_NEXTAFTER_05},
 *    @llrref{LLRQ_LIBM_NEXTAFTER_NEXTAFTER_06},
 *    @llrref{LLRQ_LIBM_NEXTAFTER_NEXTAFTER_07},
 *    @llrref{LLRQ_LIBM_NEXTAFTER_NEXTAFTER_08},
 *    @llrref{LLRQ_LIBM_NEXTAFTER_NEXTAFTER_09},
 *    @llrref{LLRQ_LIBM_NEXTAFTER_NEXTAFTER_10},
 *    @llrref{LLRQ_LIBM_NEXTAFTER_NEXTAFTER_11},
 *    @llrref{LLRQ_LIBM_NEXTAFTER_NEXTAFTER_12},
 *    @llrref{LLRQ_LIBM_NEXTAFTER_NEXTAFTER_13},
 *    @llrref{LLRQ_LIBM_NEXTAFTER_NEXTAFTER_14}
 * 4. Set @p iy to @p{hy & 0x7fffffff}.
 *    @llrref{LLRQ_LIBM_NEXTAFTER_NEXTAFTER_01},
 *    @llrref{LLRQ_LIBM_NEXTAFTER_NEXTAFTER_02},
 *    @llrref{LLRQ_LIBM_NEXTAFTER_NEXTAFTER_03},
 *    @llrref{LLRQ_LIBM_NEXTAFTER_NEXTAFTER_04},
 *    @llrref{LLRQ_LIBM_NEXTAFTER_NEXTAFTER_05},
 *    @llrref{LLRQ_LIBM_NEXTAFTER_NEXTAFTER_06},
 *    @llrref{LLRQ_LIBM_NEXTAFTER_NEXTAFTER_07},
 *    @llrref{LLRQ_LIBM_NEXTAFTER_NEXTAFTER_08},
 *    @llrref{LLRQ_LIBM_NEXTAFTER_NEXTAFTER_09},
 *    @llrref{LLRQ_LIBM_NEXTAFTER_NEXTAFTER_10},
 *    @llrref{LLRQ_LIBM_NEXTAFTER_NEXTAFTER_11},
 *    @llrref{LLRQ_LIBM_NEXTAFTER_NEXTAFTER_12},
 *    @llrref{LLRQ_LIBM_NEXTAFTER_NEXTAFTER_13},
 *    @llrref{LLRQ_LIBM_NEXTAFTER_NEXTAFTER_14}
 * 5. If (@p ix is greater than or equal to @p{0x7ff00000} and
 *    @p{((ix - 0x7ff00000) | lx)} is not equal to @p 0) or (@p iy is greater
 *    than or equal to @p{0x7ff00000} and @p{((iy - 0x7ff00000) | ly)} is not
 *    equal to @p 0): @llrref{LLRQ_LIBM_NEXTAFTER_NEXTAFTER_01}
 *    1. Return @p{x + y}.
 * 6. If @p x is equal to @p{y}: @llrref{LLRQ_LIBM_NEXTAFTER_NEXTAFTER_02}
 *    1. Return @p y. @llrref{LLRQ_LIBM_NEXTAFTER_NEXTAFTER_02}
 * 7. If @p{(ix | lx)} is equal to @p 0:
 *    @llrref{LLRQ_LIBM_NEXTAFTER_NEXTAFTER_03},
 *    @llrref{LLRQ_LIBM_NEXTAFTER_NEXTAFTER_04},
 *    @llrref{LLRQ_LIBM_NEXTAFTER_NEXTAFTER_05}
 *    1. Use the macro @p INSERT_WORDS() with the arguments @p x,
 *       @p{hy & 0x80000000} and @p 1. @llrref{LLRQ_LIBM_NEXTAFTER_NEXTAFTER_03}
 *    2. Set @p y to @p{x * x}. @llrref{LLRQ_LIBM_NEXTAFTER_NEXTAFTER_03}
 *    3. If @p y is equal to @p{x}: @llrref{LLRQ_LIBM_NEXTAFTER_NEXTAFTER_04}
 *       1. Return @p y.
 *    4. Otherwise: @llrref{LLRQ_LIBM_NEXTAFTER_NEXTAFTER_05}
 *       1. Return @p x.
 * 8. If @p hx is greater than or equal to @p 0:
 *    @llrref{LLRQ_LIBM_NEXTAFTER_NEXTAFTER_06},
 *    @llrref{LLRQ_LIBM_NEXTAFTER_NEXTAFTER_07},
 *    @llrref{LLRQ_LIBM_NEXTAFTER_NEXTAFTER_08},
 *    @llrref{LLRQ_LIBM_NEXTAFTER_NEXTAFTER_09}
 *    1. If @p hx is greater than @p hy or (@p hx is equal to @p hy and @p lx is
 *       greater than @p ly): @llrref{LLRQ_LIBM_NEXTAFTER_NEXTAFTER_06},
 *       @llrref{LLRQ_LIBM_NEXTAFTER_NEXTAFTER_07}
 *       1. If @p lx is equal to @p 0: @llrref{LLRQ_LIBM_NEXTAFTER_NEXTAFTER_06}
 *          1. Subtract @p 1 from @p hx.
 *       2. Subtract @p 1 from @p lx. @llrref{LLRQ_LIBM_NEXTAFTER_NEXTAFTER_07}
 *    2. Otherwise: @llrref{LLRQ_LIBM_NEXTAFTER_NEXTAFTER_08},
 *       @llrref{LLRQ_LIBM_NEXTAFTER_NEXTAFTER_09}
 *       1. Add @p 1 to @p lx. @llrref{LLRQ_LIBM_NEXTAFTER_NEXTAFTER_08}
 *       2. If @p lx is equal to @p 0: @llrref{LLRQ_LIBM_NEXTAFTER_NEXTAFTER_09}
 *          1. Add @p 1 to @p hx.
 * 9. Otherwise: @llrref{LLRQ_LIBM_NEXTAFTER_NEXTAFTER_06},
 *    @llrref{LLRQ_LIBM_NEXTAFTER_NEXTAFTER_07},
 *    @llrref{LLRQ_LIBM_NEXTAFTER_NEXTAFTER_08},
 *    @llrref{LLRQ_LIBM_NEXTAFTER_NEXTAFTER_09}
 *    1. If @p hy is greater than or equal to @p 0 or @p hx is greater than
 *       @p hy or (@p hx is equal to @p hy and @p lx is greater than @p ly):
 *       @llrref{LLRQ_LIBM_NEXTAFTER_NEXTAFTER_06},
 *       @llrref{LLRQ_LIBM_NEXTAFTER_NEXTAFTER_07}
 *       1. If @p lx is equal to @p 0: @llrref{LLRQ_LIBM_NEXTAFTER_NEXTAFTER_06}
 *          1. Subtract @p 1 from @p hx.
 *       2. Subtract @p 1 from @p lx. @llrref{LLRQ_LIBM_NEXTAFTER_NEXTAFTER_07}
 *    2. Otherwise: @llrref{LLRQ_LIBM_NEXTAFTER_NEXTAFTER_08},
 *       @llrref{LLRQ_LIBM_NEXTAFTER_NEXTAFTER_09}
 *       1. Add @p 1 to @p lx. @llrref{LLRQ_LIBM_NEXTAFTER_NEXTAFTER_08}
 *       2. If @p lx is equal to @p 0: @llrref{LLRQ_LIBM_NEXTAFTER_NEXTAFTER_09}
 *          1. Add @p 1 to @p hx.
 * 10. Set @p hy to @p{hx & 0x7ff00000}.
 *     @llrref{LLRQ_LIBM_NEXTAFTER_NEXTAFTER_10}
 * 11. If @p hy is greater than or equal to @p{0x7ff00000}:
 *     @llrref{LLRQ_LIBM_NEXTAFTER_NEXTAFTER_11}
 *     1. Set @p t to @p{x + x}.
 * 12. If @p hy is less than @p{0x00100000}:
 *     @llrref{LLRQ_LIBM_NEXTAFTER_NEXTAFTER_12},
 *     @llrref{LLRQ_LIBM_NEXTAFTER_NEXTAFTER_13},
 *     @llrref{LLRQ_LIBM_NEXTAFTER_NEXTAFTER_14}
 *     1. Set @p y to @p{x * x}. @llrref{LLRQ_LIBM_NEXTAFTER_NEXTAFTER_12}
 *     2. If @p y is not equal to @p{x}:
 *        @llrref{LLRQ_LIBM_NEXTAFTER_NEXTAFTER_13}
 *        1. Use the macro @p INSERT_WORDS() with the arguments @p y, @p hx and
 *           @p lx.
 *        2. Return @p y.
 * 13. Use the macro @p INSERT_WORDS() with the arguments @p x, @p hx and @p lx.
 *     @llrref{LLRQ_LIBM_NEXTAFTER_NEXTAFTER_14}
 * 14. Return @p x. @llrref{LLRQ_LIBM_NEXTAFTER_NEXTAFTER_14}
 *
 * @calls
 * None.
 */
double
nextafter(double x, double y)
{
	volatile double t;
	int32_t hx,hy,ix,iy;
	uint32_t lx,ly;

	EXTRACT_WORDS(hx,lx,x);
	EXTRACT_WORDS(hy,ly,y);
	ix = hx & 0x7fffffff;		/* |x| */
	iy = hy & 0x7fffffff;		/* |y| */

	/* x is nan */
	if(((ix >= 0x7ff00000) && ((ix - 0x7ff00000) | lx) != 0) ||
	   /* y is nan */
	   ((iy >= 0x7ff00000) && ((iy - 0x7ff00000) | ly) != 0)) {
	   return x + y;
	}
	if(x == y) {
	    return y;		/* x=y, return y */
	}
	if((ix | lx) == 0) {			/* x == 0 */
	    INSERT_WORDS(x,hy & 0x80000000,1);	/* return +-minsubnormal */
	    y = x * x;
	    if(y == x) {
		return y;
	    } else {
		return x;	/* raise underflow flag */
	    }
	}
	if(hx >= 0) {				/* x > 0 */
	    if(hx > hy || ((hx == hy) && (lx > ly))) {	/* x > y, x -= ulp */
		if(lx == 0) {
		    hx -= 1;
		}
		lx -= 1;
	    } else {				/* x < y, x += ulp */
		lx += 1;
		if(lx == 0) {
		    hx += 1;
		}
	    }
	} else {				/* x < 0 */
	    /* x < y, x -= ulp */
	    if(hy >= 0 || hx > hy || ((hx == hy) && (lx > ly))){
		if(lx == 0) {
		    hx -= 1;
		}
		lx -= 1;
	    } else {				/* x > y, x += ulp */
		lx += 1;
		if(lx == 0) {
		    hx += 1;
		}
	    }
	}
	hy = hx & 0x7ff00000;
	if(hy >= 0x7ff00000) {		/* overflow  */
	    t = x + x;
	    (void)t;
	}
	if(hy < 0x00100000) {		/* underflow */
	    y = x * x;
	    if(y != x) {		/* raise underflow flag */
	        INSERT_WORDS(y,hx,lx);
		return y;
	    }
	}
	INSERT_WORDS(x,hx,lx);
	return x;
}
