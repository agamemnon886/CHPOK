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
 * y, as POSIX requires and as in FreeBSD's lib/msun/src/s_nextafterf.c (main,
 * 2813ca7d2514) (nextafter(+0, -0) is -0); high and low level requirements of
 * nextafterf(). An overflow returns the infinity in every rounding direction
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

/* s_nextafterf.c -- float version of s_nextafter.c.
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
 * nextafterf() of libm (fdlibm, from Sun Microsystems).
 */

#include <math.h>
#include "math_private.h"

/**
 * @funcname nextafterf
 *
 * @description
 * Computes the next representable value after x in the direction of y, in float
 * (C standard).
 *
 * @params
 * @table
 * @row{x, float, [in] The argument.}
 * @row{y, float, [in] The second argument.}
 * @endtable
 *
 * @return The next float after x in the direction of y.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{hx, int32_t, The bits of x}
 * @row{hy, int32_t, The bits of y, then the exponent bits of the result}
 * @row{ix, int32_t, hx without its sign bit}
 * @row{iy, int32_t, hy without its sign bit}
 * @row{t, volatile float, The infinity whose computation raises the overflow
 *   exception}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBM_NEXTAFTERF_NEXTAFTERF_01}: If @p x and @p y are not NaNs
 *   and not equal, and the next float after @p x in the direction of @p y is
 *   finite and normal, @p nextafterf() shall return that float.
 *   @traced_from{SRQ_LIBM_MANIP_003}
 *   @traces_to{LLRQ_LIBM_NEXTAFTERF_NEXTAFTERF_06,
 *     LLRQ_LIBM_NEXTAFTERF_NEXTAFTERF_07, LLRQ_LIBM_NEXTAFTERF_NEXTAFTERF_08,
 *     LLRQ_LIBM_NEXTAFTERF_NEXTAFTERF_12}
 * - @hlrid{HLRQ_LIBM_NEXTAFTERF_NEXTAFTERF_02}: If @p x is equal to @p y,
 *   @p nextafterf() shall return @p y.
 *   @traced_from{SRQ_LIBM_MANIP_003}
 *   @traces_to{LLRQ_LIBM_NEXTAFTERF_NEXTAFTERF_02}
 * - @hlrid{HLRQ_LIBM_NEXTAFTERF_NEXTAFTERF_03}: If @p x or @p y is a NaN,
 *   @p nextafterf() shall return a NaN.
 *   @traced_from{SRQ_LIBM_MANIP_003}
 *   @traces_to{LLRQ_LIBM_NEXTAFTERF_NEXTAFTERF_01}
 * - @hlrid{HLRQ_LIBM_NEXTAFTERF_NEXTAFTERF_04}: If @p x is finite and the next
 *   float after @p x in the direction of @p y is an infinity, @p nextafterf()
 *   shall return @p{HUGE_VALF} with the sign of @p x and raise @p{FE_OVERFLOW}.
 *   @traced_from{SRQ_LIBM_MANIP_003}
 *   @traces_to{LLRQ_LIBM_NEXTAFTERF_NEXTAFTERF_06,
 *     LLRQ_LIBM_NEXTAFTERF_NEXTAFTERF_07, LLRQ_LIBM_NEXTAFTERF_NEXTAFTERF_08,
 *     LLRQ_LIBM_NEXTAFTERF_NEXTAFTERF_09, LLRQ_LIBM_NEXTAFTERF_NEXTAFTERF_12}
 * - @hlrid{HLRQ_LIBM_NEXTAFTERF_NEXTAFTERF_05}: If @p x and @p y are not equal
 *   and the next float after @p x in the direction of @p y is subnormal or
 *   zero, @p nextafterf() shall return that float and raise @p{FE_UNDERFLOW}.
 *   @traced_from{SRQ_LIBM_MANIP_003}
 *   @traces_to{LLRQ_LIBM_NEXTAFTERF_NEXTAFTERF_03,
 *     LLRQ_LIBM_NEXTAFTERF_NEXTAFTERF_04, LLRQ_LIBM_NEXTAFTERF_NEXTAFTERF_05,
 *     LLRQ_LIBM_NEXTAFTERF_NEXTAFTERF_06, LLRQ_LIBM_NEXTAFTERF_NEXTAFTERF_07,
 *     LLRQ_LIBM_NEXTAFTERF_NEXTAFTERF_08, LLRQ_LIBM_NEXTAFTERF_NEXTAFTERF_10,
 *     LLRQ_LIBM_NEXTAFTERF_NEXTAFTERF_11}
 *
 * @llr
 * - @llrid{LLRQ_LIBM_NEXTAFTERF_NEXTAFTERF_01}: If @p x or @p y is a NaN
 *   (@p ix, the bits of @p x without its sign bit, or @p iy, those of @p y, is
 *   greater than @p{0x7f800000}), @p nextafterf() shall return @p{x + y}.
 *   @traced_from{HLRQ_LIBM_NEXTAFTERF_NEXTAFTERF_03}
 * - @llrid{LLRQ_LIBM_NEXTAFTERF_NEXTAFTERF_02}: If neither @p x nor @p y is a
 *   NaN and @p x is equal to @p y, @p nextafterf() shall return @p y.
 *   @traced_from{HLRQ_LIBM_NEXTAFTERF_NEXTAFTERF_02}
 * - @llrid{LLRQ_LIBM_NEXTAFTERF_NEXTAFTERF_03}: If neither @p x nor @p y is a
 *   NaN, @p x is not equal to @p y and @p ix is 0 (@p x is zero),
 *   @p nextafterf() shall set the bits of @p x to @p{(hy & 0x80000000) | 1},
 *   the smallest subnormal float with the sign of @p y, and set @p y to @p{x *
 *   x}.
 *   @traced_from{HLRQ_LIBM_NEXTAFTERF_NEXTAFTERF_05}
 * - @llrid{LLRQ_LIBM_NEXTAFTERF_NEXTAFTERF_04}: If neither @p x nor @p y is a
 *   NaN, @p x is not equal to @p y, @p x is zero and @p{x * x} is equal to the
 *   new @p x, @p nextafterf() shall return @p y.
 *   @traced_from{HLRQ_LIBM_NEXTAFTERF_NEXTAFTERF_05}
 * - @llrid{LLRQ_LIBM_NEXTAFTERF_NEXTAFTERF_05}: If neither @p x nor @p y is a
 *   NaN, @p x is not equal to @p y, @p x is zero and @p{x * x} is not equal to
 *   the new @p x, @p nextafterf() shall return @p x.
 *   @traced_from{HLRQ_LIBM_NEXTAFTERF_NEXTAFTERF_05}
 * - @llrid{LLRQ_LIBM_NEXTAFTERF_NEXTAFTERF_06}: If neither @p x nor @p y is a
 *   NaN, @p x is not equal to @p y and @p x is not zero and either @p hx is not
 *   less than 0 and greater than @p hy, or @p hx is less than 0 and @p hy is
 *   not less than 0 or @p hx is greater than @p hy, @p nextafterf() shall
 *   subtract 1 from @p hx.
 *   @traced_from{HLRQ_LIBM_NEXTAFTERF_NEXTAFTERF_01,
 *     HLRQ_LIBM_NEXTAFTERF_NEXTAFTERF_04, HLRQ_LIBM_NEXTAFTERF_NEXTAFTERF_05}
 * - @llrid{LLRQ_LIBM_NEXTAFTERF_NEXTAFTERF_07}: If neither @p x nor @p y is a
 *   NaN, @p x is not equal to @p y and @p x is not zero and either @p hx is not
 *   less than 0 and not greater than @p hy, or @p hx and @p hy are less than 0
 *   and @p hx is not greater than @p hy, @p nextafterf() shall add 1 to @p hx.
 *   @traced_from{HLRQ_LIBM_NEXTAFTERF_NEXTAFTERF_01,
 *     HLRQ_LIBM_NEXTAFTERF_NEXTAFTERF_04, HLRQ_LIBM_NEXTAFTERF_NEXTAFTERF_05}
 * - @llrid{LLRQ_LIBM_NEXTAFTERF_NEXTAFTERF_08}: If neither @p x nor @p y is a
 *   NaN, @p x is not equal to @p y and @p x is not zero, @p nextafterf() shall
 *   set @p hy to the exponent bits of @p hx, @p{hx & 0x7f800000}.
 *   @traced_from{HLRQ_LIBM_NEXTAFTERF_NEXTAFTERF_01,
 *     HLRQ_LIBM_NEXTAFTERF_NEXTAFTERF_04, HLRQ_LIBM_NEXTAFTERF_NEXTAFTERF_05}
 * - @llrid{LLRQ_LIBM_NEXTAFTERF_NEXTAFTERF_09}: If neither @p x nor @p y is a
 *   NaN, @p x is not equal to @p y and @p x is not zero and @p hy is then at
 *   least @p{0x7f800000} (the next float is an infinity), @p nextafterf() shall
 *   set @p t, a volatile float, to @p{x + x}, which raises the overflow
 *   exception.
 *   @traced_from{HLRQ_LIBM_NEXTAFTERF_NEXTAFTERF_04}
 * - @llrid{LLRQ_LIBM_NEXTAFTERF_NEXTAFTERF_10}: If neither @p x nor @p y is a
 *   NaN, @p x is not equal to @p y and @p x is not zero and @p hy is then less
 *   than @p{0x00800000}, @p nextafterf() shall set @p y to @p{x * x}.
 *   @traced_from{HLRQ_LIBM_NEXTAFTERF_NEXTAFTERF_05}
 * - @llrid{LLRQ_LIBM_NEXTAFTERF_NEXTAFTERF_11}: If neither @p x nor @p y is a
 *   NaN, @p x is not equal to @p y and @p x is not zero, @p hy is then less
 *   than @p{0x00800000} and @p y is not equal to @p x, @p nextafterf() shall
 *   set the bits of @p y to @p hx and return @p y.
 *   @traced_from{HLRQ_LIBM_NEXTAFTERF_NEXTAFTERF_05}
 * - @llrid{LLRQ_LIBM_NEXTAFTERF_NEXTAFTERF_12}: If neither @p x nor @p y is a
 *   NaN, @p x is not equal to @p y and @p x is not zero and @p hy is then at
 *   least @p{0x00800000}, or less than @p{0x00800000} with @p y equal to @p x,
 *   @p nextafterf() shall set the bits of @p x to @p hx and return @p x.
 *   @traced_from{HLRQ_LIBM_NEXTAFTERF_NEXTAFTERF_01,
 *     HLRQ_LIBM_NEXTAFTERF_NEXTAFTERF_04}
 *
 * @design
 * 1. Use the macro @p GET_FLOAT_WORD() with the arguments @p hx and @p x.
 *    @llrref{LLRQ_LIBM_NEXTAFTERF_NEXTAFTERF_01},
 *    @llrref{LLRQ_LIBM_NEXTAFTERF_NEXTAFTERF_02},
 *    @llrref{LLRQ_LIBM_NEXTAFTERF_NEXTAFTERF_03},
 *    @llrref{LLRQ_LIBM_NEXTAFTERF_NEXTAFTERF_04},
 *    @llrref{LLRQ_LIBM_NEXTAFTERF_NEXTAFTERF_05},
 *    @llrref{LLRQ_LIBM_NEXTAFTERF_NEXTAFTERF_06},
 *    @llrref{LLRQ_LIBM_NEXTAFTERF_NEXTAFTERF_07},
 *    @llrref{LLRQ_LIBM_NEXTAFTERF_NEXTAFTERF_08},
 *    @llrref{LLRQ_LIBM_NEXTAFTERF_NEXTAFTERF_09},
 *    @llrref{LLRQ_LIBM_NEXTAFTERF_NEXTAFTERF_10},
 *    @llrref{LLRQ_LIBM_NEXTAFTERF_NEXTAFTERF_11},
 *    @llrref{LLRQ_LIBM_NEXTAFTERF_NEXTAFTERF_12}
 * 2. Use the macro @p GET_FLOAT_WORD() with the arguments @p hy and @p y.
 *    @llrref{LLRQ_LIBM_NEXTAFTERF_NEXTAFTERF_01},
 *    @llrref{LLRQ_LIBM_NEXTAFTERF_NEXTAFTERF_02},
 *    @llrref{LLRQ_LIBM_NEXTAFTERF_NEXTAFTERF_03},
 *    @llrref{LLRQ_LIBM_NEXTAFTERF_NEXTAFTERF_04},
 *    @llrref{LLRQ_LIBM_NEXTAFTERF_NEXTAFTERF_05},
 *    @llrref{LLRQ_LIBM_NEXTAFTERF_NEXTAFTERF_06},
 *    @llrref{LLRQ_LIBM_NEXTAFTERF_NEXTAFTERF_07},
 *    @llrref{LLRQ_LIBM_NEXTAFTERF_NEXTAFTERF_08},
 *    @llrref{LLRQ_LIBM_NEXTAFTERF_NEXTAFTERF_09},
 *    @llrref{LLRQ_LIBM_NEXTAFTERF_NEXTAFTERF_10},
 *    @llrref{LLRQ_LIBM_NEXTAFTERF_NEXTAFTERF_11},
 *    @llrref{LLRQ_LIBM_NEXTAFTERF_NEXTAFTERF_12}
 * 3. Set @p ix to @p{hx & 0x7fffffff}.
 *    @llrref{LLRQ_LIBM_NEXTAFTERF_NEXTAFTERF_01},
 *    @llrref{LLRQ_LIBM_NEXTAFTERF_NEXTAFTERF_02},
 *    @llrref{LLRQ_LIBM_NEXTAFTERF_NEXTAFTERF_03},
 *    @llrref{LLRQ_LIBM_NEXTAFTERF_NEXTAFTERF_04},
 *    @llrref{LLRQ_LIBM_NEXTAFTERF_NEXTAFTERF_05},
 *    @llrref{LLRQ_LIBM_NEXTAFTERF_NEXTAFTERF_06},
 *    @llrref{LLRQ_LIBM_NEXTAFTERF_NEXTAFTERF_07},
 *    @llrref{LLRQ_LIBM_NEXTAFTERF_NEXTAFTERF_08},
 *    @llrref{LLRQ_LIBM_NEXTAFTERF_NEXTAFTERF_09},
 *    @llrref{LLRQ_LIBM_NEXTAFTERF_NEXTAFTERF_10},
 *    @llrref{LLRQ_LIBM_NEXTAFTERF_NEXTAFTERF_11},
 *    @llrref{LLRQ_LIBM_NEXTAFTERF_NEXTAFTERF_12}
 * 4. Set @p iy to @p{hy & 0x7fffffff}.
 *    @llrref{LLRQ_LIBM_NEXTAFTERF_NEXTAFTERF_01},
 *    @llrref{LLRQ_LIBM_NEXTAFTERF_NEXTAFTERF_02},
 *    @llrref{LLRQ_LIBM_NEXTAFTERF_NEXTAFTERF_03},
 *    @llrref{LLRQ_LIBM_NEXTAFTERF_NEXTAFTERF_04},
 *    @llrref{LLRQ_LIBM_NEXTAFTERF_NEXTAFTERF_05},
 *    @llrref{LLRQ_LIBM_NEXTAFTERF_NEXTAFTERF_06},
 *    @llrref{LLRQ_LIBM_NEXTAFTERF_NEXTAFTERF_07},
 *    @llrref{LLRQ_LIBM_NEXTAFTERF_NEXTAFTERF_08},
 *    @llrref{LLRQ_LIBM_NEXTAFTERF_NEXTAFTERF_09},
 *    @llrref{LLRQ_LIBM_NEXTAFTERF_NEXTAFTERF_10},
 *    @llrref{LLRQ_LIBM_NEXTAFTERF_NEXTAFTERF_11},
 *    @llrref{LLRQ_LIBM_NEXTAFTERF_NEXTAFTERF_12}
 * 5. If @p ix is greater than @p{0x7f800000} or @p iy is greater than
 *    @p{0x7f800000}: @llrref{LLRQ_LIBM_NEXTAFTERF_NEXTAFTERF_01}
 *    1. Return @p{x + y}.
 * 6. If @p x is equal to @p{y}: @llrref{LLRQ_LIBM_NEXTAFTERF_NEXTAFTERF_02}
 *    1. Return @p y. @llrref{LLRQ_LIBM_NEXTAFTERF_NEXTAFTERF_02}
 * 7. If @p ix is equal to @p 0: @llrref{LLRQ_LIBM_NEXTAFTERF_NEXTAFTERF_03},
 *    @llrref{LLRQ_LIBM_NEXTAFTERF_NEXTAFTERF_04},
 *    @llrref{LLRQ_LIBM_NEXTAFTERF_NEXTAFTERF_05}
 *    1. Use the macro @p SET_FLOAT_WORD() with the arguments @p x and
 *       @p{(hy & 0x80000000) | 1}. @llrref{LLRQ_LIBM_NEXTAFTERF_NEXTAFTERF_03}
 *    2. Set @p y to @p{x * x}. @llrref{LLRQ_LIBM_NEXTAFTERF_NEXTAFTERF_03}
 *    3. If @p y is equal to @p{x}: @llrref{LLRQ_LIBM_NEXTAFTERF_NEXTAFTERF_04}
 *       1. Return @p y.
 *    4. Otherwise: @llrref{LLRQ_LIBM_NEXTAFTERF_NEXTAFTERF_05}
 *       1. Return @p x.
 * 8. If @p hx is greater than or equal to @p 0:
 *    @llrref{LLRQ_LIBM_NEXTAFTERF_NEXTAFTERF_06},
 *    @llrref{LLRQ_LIBM_NEXTAFTERF_NEXTAFTERF_07}
 *    1. If @p hx is greater than @p{hy}:
 *       @llrref{LLRQ_LIBM_NEXTAFTERF_NEXTAFTERF_06}
 *       1. Subtract @p 1 from @p hx.
 *    2. Otherwise: @llrref{LLRQ_LIBM_NEXTAFTERF_NEXTAFTERF_07}
 *       1. Add @p 1 to @p hx.
 * 9. Otherwise: @llrref{LLRQ_LIBM_NEXTAFTERF_NEXTAFTERF_06},
 *    @llrref{LLRQ_LIBM_NEXTAFTERF_NEXTAFTERF_07}
 *    1. If @p hy is greater than or equal to @p 0 or @p hx is greater than
 *       @p{hy}: @llrref{LLRQ_LIBM_NEXTAFTERF_NEXTAFTERF_06}
 *       1. Subtract @p 1 from @p hx.
 *    2. Otherwise: @llrref{LLRQ_LIBM_NEXTAFTERF_NEXTAFTERF_07}
 *       1. Add @p 1 to @p hx.
 * 10. Set @p hy to @p{hx & 0x7f800000}.
 *     @llrref{LLRQ_LIBM_NEXTAFTERF_NEXTAFTERF_08}
 * 11. If @p hy is greater than or equal to @p{0x7f800000}:
 *     @llrref{LLRQ_LIBM_NEXTAFTERF_NEXTAFTERF_09}
 *     1. Set @p t to @p{x + x}.
 * 12. If @p hy is less than @p{0x00800000}:
 *     @llrref{LLRQ_LIBM_NEXTAFTERF_NEXTAFTERF_10},
 *     @llrref{LLRQ_LIBM_NEXTAFTERF_NEXTAFTERF_11},
 *     @llrref{LLRQ_LIBM_NEXTAFTERF_NEXTAFTERF_12}
 *     1. Set @p y to @p{x * x}. @llrref{LLRQ_LIBM_NEXTAFTERF_NEXTAFTERF_10}
 *     2. If @p y is not equal to @p{x}:
 *        @llrref{LLRQ_LIBM_NEXTAFTERF_NEXTAFTERF_11}
 *        1. Use the macro @p SET_FLOAT_WORD() with the arguments @p y and
 *           @p hx.
 *        2. Return @p y.
 * 13. Use the macro @p SET_FLOAT_WORD() with the arguments @p x and @p hx.
 *     @llrref{LLRQ_LIBM_NEXTAFTERF_NEXTAFTERF_12}
 * 14. Return @p x. @llrref{LLRQ_LIBM_NEXTAFTERF_NEXTAFTERF_12}
 *
 * @calls
 * None.
 */
float
nextafterf(float x, float y)
{
	volatile float t;
	int32_t hx,hy,ix,iy;

	GET_FLOAT_WORD(hx,x);
	GET_FLOAT_WORD(hy,y);
	ix = hx & 0x7fffffff;		/* |x| */
	iy = hy & 0x7fffffff;		/* |y| */

	if((ix > 0x7f800000) || /* x is nan */
	   (iy > 0x7f800000)) {     /* y is nan */
	   return x + y;
	}
	if(x == y) {
	    return y;		/* x=y, return y */
	}
	if(ix == 0) {				/* x == 0 */
	    SET_FLOAT_WORD(x,(hy & 0x80000000) | 1);/* return +-minsubnormal */
	    y = x * x;
	    if(y == x) {
		return y;
	    } else {
		return x;	/* raise underflow flag */
	    }
	}
	if(hx >= 0) {				/* x > 0 */
	    if(hx > hy) {				/* x > y, x -= ulp */
		hx -= 1;
	    } else {				/* x < y, x += ulp */
		hx += 1;
	    }
	} else {				/* x < 0 */
	    if(hy >= 0 || hx > hy){			/* x < y, x -= ulp */
		hx -= 1;
	    } else {				/* x > y, x += ulp */
		hx += 1;
	    }
	}
	hy = hx & 0x7f800000;
	if(hy >= 0x7f800000) {		/* overflow  */
	    t = x + x;
	    (void)t;
	}
	if(hy < 0x00800000) {		/* underflow */
	    y = x * x;
	    if(y != x) {		/* raise underflow flag */
	        SET_FLOAT_WORD(y,hx);
		return y;
	    }
	}
	SET_FLOAT_WORD(x,hx);
	return x;
}
