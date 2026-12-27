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
 * Modified by Kirill Brazhnikov, 2026-12-18: the body of rintf() is ported from
 * FreeBSD's lib/msun/src/s_rintf.c (main, 2813ca7d2514): it adds and subtracts
 * 2 raised to the power 23 without changing the bits below the half first, as
 * that change rounded some arguments wrongly (2097152.75 gave 2097152); its
 * Doxygen header and its high and low level requirements are written anew.
 * Modified by Kirill Brazhnikov, 2026-12-24: one space on each side of the
 * binary operators, also in the code that the comments quote; the bodies of if,
 * else and loops are in braces.
 * Modified by Kirill Brazhnikov, 2026-12-27: the comments use the present names
 * of the libraries.
 * The modifications are distributed under the POK licence
 * (BSD-2-Clause, see POK-LICENSE).
 */

/* s_rintf.c -- float version of s_rint.c.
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
 * rintf() of libm (fdlibm, from Sun Microsystems).
 */

#include <math.h>
#include "math_private.h"

static const float
TWO23[2] = {
  8.3886080000e+06, /* 0x4b000000 */
 -8.3886080000e+06, /* 0xcb000000 */
};

/**
 * @funcname rintf
 *
 * @description
 * Computes x rounded to an integer in the current rounding direction, in float
 * (C standard).
 *
 * @params
 * @table
 * @row{x, float, [in] The argument.}
 * @endtable
 *
 * @return x rounded to an integral value in the current rounding direction.
 *
 * @globals
 * @table
 * @row{TWO23, const float[2], 2 raised to the power 23, positive and negative:
 *   adding it to a float of smaller magnitude rounds that float to an integral
 *   value}
 * @endtable
 *
 * @locals
 * @table
 * @row{i0, int32_t, The bits of x, then of the result}
 * @row{jj0, int32_t, The unbiased exponent of x}
 * @row{sx, int32_t, The sign bit of x}
 * @row{t, float, The result for a magnitude less than 1}
 * @row{w, float, x plus TWO23[sx]}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBM_RINTF_RINTF_01}: If @p x is finite and not an integral
 *   value, @p rintf() shall return the integral value nearest to @p x in the
 *   current rounding direction, with the sign of @p x, and raise
 *   @p{FE_INEXACT}.
 *   @traced_from{SRQ_LIBM_NEAR_004}
 *   @traces_to{LLRQ_LIBM_RINTF_RINTF_02, LLRQ_LIBM_RINTF_RINTF_03}
 * - @hlrid{HLRQ_LIBM_RINTF_RINTF_02}: If @p x is an integral value, +0, -0 or
 *   an infinity, @p rintf() shall return @p x.
 *   @traced_from{SRQ_LIBM_NEAR_004}
 *   @traces_to{LLRQ_LIBM_RINTF_RINTF_01, LLRQ_LIBM_RINTF_RINTF_03,
 *     LLRQ_LIBM_RINTF_RINTF_04, LLRQ_LIBM_RINTF_RINTF_05}
 * - @hlrid{HLRQ_LIBM_RINTF_RINTF_03}: If @p x is a quiet NaN, @p rintf() shall
 *   return a NaN.
 *   @traced_from{SRQ_LIBM_NEAR_004}
 *   @traces_to{LLRQ_LIBM_RINTF_RINTF_04}
 * - @hlrid{HLRQ_LIBM_RINTF_RINTF_04}: If @p x is a signaling NaN, @p rintf()
 *   shall return a NaN and raise @p{FE_INVALID}.
 *   @traced_from{SRQ_LIBM_NEAR_004}
 *   @traces_to{LLRQ_LIBM_RINTF_RINTF_04}
 *
 * @llr
 * - @llrid{LLRQ_LIBM_RINTF_RINTF_01}: If @p jj0, the unbiased exponent of @p x,
 *   is less than 0 and @p x is zero, @p rintf() shall return @p x.
 *   @traced_from{HLRQ_LIBM_RINTF_RINTF_02}
 * - @llrid{LLRQ_LIBM_RINTF_RINTF_02}: If @p jj0 is less than 0 and @p x is not
 *   zero, @p rintf() shall set @p w to @p{TWO23[sx]}, 2 raised to the power 23
 *   with the sign of @p x, plus @p x, @p t to @p{w - TWO23[sx]}, and return
 *   @p t with its sign bit set to that of @p x.
 *   @traced_from{HLRQ_LIBM_RINTF_RINTF_01}
 * - @llrid{LLRQ_LIBM_RINTF_RINTF_03}: If @p jj0 is at least 0 and less than 23,
 *   @p rintf() shall set @p w to @p{TWO23[sx] + x} and return @p{w -
 *   TWO23[sx]}.
 *   @traced_from{HLRQ_LIBM_RINTF_RINTF_01, HLRQ_LIBM_RINTF_RINTF_02}
 * - @llrid{LLRQ_LIBM_RINTF_RINTF_04}: If @p jj0 is @p{0x80} (@p x is an
 *   infinity or a NaN), @p rintf() shall return @p{x + x}.
 *   @traced_from{HLRQ_LIBM_RINTF_RINTF_02, HLRQ_LIBM_RINTF_RINTF_03,
 *     HLRQ_LIBM_RINTF_RINTF_04}
 * - @llrid{LLRQ_LIBM_RINTF_RINTF_05}: If @p jj0 is at least 23 and is not
 *   @p{0x80}, @p rintf() shall return @p x.
 *   @traced_from{HLRQ_LIBM_RINTF_RINTF_02}
 *
 * @design
 * 1. Use the macro @p GET_FLOAT_WORD() with the arguments @p i0 and @p x.
 *    @llrref{LLRQ_LIBM_RINTF_RINTF_01}, @llrref{LLRQ_LIBM_RINTF_RINTF_02},
 *    @llrref{LLRQ_LIBM_RINTF_RINTF_03}, @llrref{LLRQ_LIBM_RINTF_RINTF_04},
 *    @llrref{LLRQ_LIBM_RINTF_RINTF_05}
 * 2. Set @p sx to @p{(i0 >> 31) & 1}. @llrref{LLRQ_LIBM_RINTF_RINTF_01},
 *    @llrref{LLRQ_LIBM_RINTF_RINTF_02}, @llrref{LLRQ_LIBM_RINTF_RINTF_03},
 *    @llrref{LLRQ_LIBM_RINTF_RINTF_04}, @llrref{LLRQ_LIBM_RINTF_RINTF_05}
 * 3. Set @p jj0 to @p{((i0 >> 23) & 0xff) - 0x7f}.
 *    @llrref{LLRQ_LIBM_RINTF_RINTF_01}, @llrref{LLRQ_LIBM_RINTF_RINTF_02},
 *    @llrref{LLRQ_LIBM_RINTF_RINTF_03}, @llrref{LLRQ_LIBM_RINTF_RINTF_04},
 *    @llrref{LLRQ_LIBM_RINTF_RINTF_05}
 * 4. If @p jj0 is less than @p 23: @llrref{LLRQ_LIBM_RINTF_RINTF_01},
 *    @llrref{LLRQ_LIBM_RINTF_RINTF_02}, @llrref{LLRQ_LIBM_RINTF_RINTF_03}
 *    1. If @p jj0 is less than @p 0: @llrref{LLRQ_LIBM_RINTF_RINTF_01},
 *       @llrref{LLRQ_LIBM_RINTF_RINTF_02}
 *       1. If @p{(i0 & 0x7fffffff)} is equal to @p 0:
 *          @llrref{LLRQ_LIBM_RINTF_RINTF_01}
 *          1. Return @p x.
 *       2. Set @p w to @p{TWO23[sx] + x}. @llrref{LLRQ_LIBM_RINTF_RINTF_02}
 *       3. Set @p t to @p{w - TWO23[sx]}. @llrref{LLRQ_LIBM_RINTF_RINTF_02}
 *       4. Use the macro @p GET_FLOAT_WORD() with the arguments @p i0 and @p t.
 *          @llrref{LLRQ_LIBM_RINTF_RINTF_02}
 *       5. Use the macro @p SET_FLOAT_WORD() with the arguments @p t and
 *          @p{(i0 & 0x7fffffff) | ((uint32_t)sx << 31)}.
 *          @llrref{LLRQ_LIBM_RINTF_RINTF_02}
 *       6. Return @p t. @llrref{LLRQ_LIBM_RINTF_RINTF_02}
 *    2. Set @p w to @p{TWO23[sx] + x}. @llrref{LLRQ_LIBM_RINTF_RINTF_03}
 *    3. Return @p{w - TWO23[sx]}. @llrref{LLRQ_LIBM_RINTF_RINTF_03}
 * 5. If @p jj0 is equal to @p{0x80}: @llrref{LLRQ_LIBM_RINTF_RINTF_04}
 *    1. Return @p{x + x}.
 * 6. Otherwise: @llrref{LLRQ_LIBM_RINTF_RINTF_05}
 *    1. Return @p x.
 *
 * @calls
 * None.
 */
float
rintf(float x)
{
	int32_t i0,jj0,sx;
	float w,t;
	GET_FLOAT_WORD(i0,x);
	sx = (i0 >> 31) & 1;
	jj0 = ((i0 >> 23) & 0xff) - 0x7f;
	if(jj0 < 23) {
	    if(jj0 < 0) {
		if((i0 & 0x7fffffff) == 0) {
		    return x;
		}
	        w = TWO23[sx] + x;
	        t = w - TWO23[sx];
		GET_FLOAT_WORD(i0,t);
		SET_FLOAT_WORD(t,(i0 & 0x7fffffff) | ((uint32_t)sx << 31));
	        return t;
	    }
	    w = TWO23[sx] + x;
	    return w - TWO23[sx];
	}
	if(jj0 == 0x80) {
	    return x + x;	/* inf or NaN */
	} else {
	    return x;			/* x is integral */
	}
}
