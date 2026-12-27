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
 * Modified by Kirill Brazhnikov, 2026-12-18: high and low level requirements of
 * floorf().
 * Modified by Kirill Brazhnikov, 2026-12-24: one space on each side of the
 * binary operators, also in the code that the comments quote; the bodies of if,
 * else and loops are in braces.
 * Modified by Kirill Brazhnikov, 2026-12-27: the comments use the present names
 * of the libraries.
 * The modifications are distributed under the POK licence
 * (BSD-2-Clause, see POK-LICENSE).
 */

/* s_floorf.c -- float version of s_floor.c.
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
 * floorf() of libm (fdlibm, from Sun Microsystems).
 */

/*
 * floorf(x)
 * Return x rounded toward -inf to integral value
 * Method:
 *	Bit twiddling.
 * Exception:
 *	Inexact flag raised if x not equal to floorf(x).
 */

#include <math.h>
#include "math_private.h"

static const float huge = 1.0e30;

/**
 * @funcname floorf
 *
 * @description
 * Computes x rounded down to an integer, in float (C standard).
 *
 * @params
 * @table
 * @row{x, float, [in] The argument.}
 * @endtable
 *
 * @return The largest integral value not greater than x.
 *
 * @globals
 * @table
 * @row{huge, const float, A constant of the algorithm}
 * @endtable
 *
 * @locals
 * @table
 * @row{i, uint32_t, A temporary of the computation}
 * @row{i0, int32_t, The bits of x}
 * @row{jj0, int32_t, A temporary of the computation}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBM_FLOORF_FLOORF_01}: If @p x is finite and not an integral
 *   value, @p floorf() shall return the largest integral value that is not
 *   greater than @p x, with the sign of @p x.
 *   @traced_from{SRQ_LIBM_NEAR_002}
 *   @traces_to{LLRQ_LIBM_FLOORF_FLOORF_01, LLRQ_LIBM_FLOORF_FLOORF_02,
 *     LLRQ_LIBM_FLOORF_FLOORF_05, LLRQ_LIBM_FLOORF_FLOORF_06,
 *     LLRQ_LIBM_FLOORF_FLOORF_09}
 * - @hlrid{HLRQ_LIBM_FLOORF_FLOORF_02}: If @p x is an integral value, +0, -0 or
 *   an infinity, @p floorf() shall return @p x.
 *   @traced_from{SRQ_LIBM_NEAR_002}
 *   @traces_to{LLRQ_LIBM_FLOORF_FLOORF_01, LLRQ_LIBM_FLOORF_FLOORF_03,
 *     LLRQ_LIBM_FLOORF_FLOORF_04, LLRQ_LIBM_FLOORF_FLOORF_07,
 *     LLRQ_LIBM_FLOORF_FLOORF_08, LLRQ_LIBM_FLOORF_FLOORF_09}
 * - @hlrid{HLRQ_LIBM_FLOORF_FLOORF_03}: If @p x is a quiet NaN, @p floorf()
 *   shall return a NaN.
 *   @traced_from{SRQ_LIBM_NEAR_002}
 *   @traces_to{LLRQ_LIBM_FLOORF_FLOORF_07}
 * - @hlrid{HLRQ_LIBM_FLOORF_FLOORF_04}: If @p x is a signaling NaN, @p floorf()
 *   shall return a NaN and raise @p{FE_INVALID}.
 *   @traced_from{SRQ_LIBM_NEAR_002}
 *   @traces_to{LLRQ_LIBM_FLOORF_FLOORF_07}
 *
 * @llr
 * - @llrid{LLRQ_LIBM_FLOORF_FLOORF_01}: If @p jj0, the unbiased exponent of
 *   @p x, is less than 0 (@p{huge + x} is then greater than 0) and @p i0, the
 *   bits of @p x, is not less than 0, @p floorf() shall set @p i0 to 0.
 *   @traced_from{HLRQ_LIBM_FLOORF_FLOORF_01, HLRQ_LIBM_FLOORF_FLOORF_02}
 * - @llrid{LLRQ_LIBM_FLOORF_FLOORF_02}: If @p jj0 is less than 0, @p i0 is less
 *   than 0 and @p x is not -0, @p floorf() shall set @p i0 to @p{0xbf800000}.
 *   @traced_from{HLRQ_LIBM_FLOORF_FLOORF_01}
 * - @llrid{LLRQ_LIBM_FLOORF_FLOORF_03}: If @p jj0 is less than 0 and @p x is
 *   -0, @p floorf() shall leave @p i0 as it is.
 *   @traced_from{HLRQ_LIBM_FLOORF_FLOORF_02}
 * - @llrid{LLRQ_LIBM_FLOORF_FLOORF_04}: If @p jj0 is at least 0 and less than
 *   23 and @p{(i0 & i)}, with @p i @p{(0x007fffff) >> jj0}, is 0 (@p x is an
 *   integral value), @p floorf() shall return @p x.
 *   @traced_from{HLRQ_LIBM_FLOORF_FLOORF_02}
 * - @llrid{LLRQ_LIBM_FLOORF_FLOORF_05}: If and only if @p jj0 is at least 0 and
 *   less than 23 and @p{(i0 & i)}, with @p i @p{(0x007fffff) >> jj0}, is not 0
 *   (@p x is not an integral value, and @p{huge + x} is then greater than 0)
 *   and @p i0 is less than 0, @p floorf() shall add @p{(0x00800000) >> jj0} to
 *   @p i0.
 *   @traced_from{HLRQ_LIBM_FLOORF_FLOORF_01}
 * - @llrid{LLRQ_LIBM_FLOORF_FLOORF_06}: If @p jj0 is at least 0 and less than
 *   23 and @p{(i0 & i)}, with @p i @p{(0x007fffff) >> jj0}, is not 0 (@p x is
 *   not an integral value, and @p{huge + x} is then greater than 0),
 *   @p floorf() shall clear the bits @p i of @p i0.
 *   @traced_from{HLRQ_LIBM_FLOORF_FLOORF_01}
 * - @llrid{LLRQ_LIBM_FLOORF_FLOORF_07}: If @p jj0 is at least 23 and is
 *   @p{0x80} (@p x is an infinity or a NaN), @p floorf() shall return @p{x +
 *   x}.
 *   @traced_from{HLRQ_LIBM_FLOORF_FLOORF_02, HLRQ_LIBM_FLOORF_FLOORF_03,
 *     HLRQ_LIBM_FLOORF_FLOORF_04}
 * - @llrid{LLRQ_LIBM_FLOORF_FLOORF_08}: If @p jj0 is at least 23 and is not
 *   @p{0x80}, @p floorf() shall return @p x.
 *   @traced_from{HLRQ_LIBM_FLOORF_FLOORF_02}
 * - @llrid{LLRQ_LIBM_FLOORF_FLOORF_09}: If @p jj0 is less than 0, or less than
 *   23 and @p x is not an integral value, @p floorf() shall set the bits of
 *   @p x to @p i0 and return @p x.
 *   @traced_from{HLRQ_LIBM_FLOORF_FLOORF_01, HLRQ_LIBM_FLOORF_FLOORF_02}
 *
 * @design
 * 1. Use the macro @p GET_FLOAT_WORD() with the arguments @p i0 and @p x.
 *    @llrref{LLRQ_LIBM_FLOORF_FLOORF_01}, @llrref{LLRQ_LIBM_FLOORF_FLOORF_02},
 *    @llrref{LLRQ_LIBM_FLOORF_FLOORF_03}, @llrref{LLRQ_LIBM_FLOORF_FLOORF_04},
 *    @llrref{LLRQ_LIBM_FLOORF_FLOORF_05}, @llrref{LLRQ_LIBM_FLOORF_FLOORF_06},
 *    @llrref{LLRQ_LIBM_FLOORF_FLOORF_07}, @llrref{LLRQ_LIBM_FLOORF_FLOORF_08},
 *    @llrref{LLRQ_LIBM_FLOORF_FLOORF_09}
 * 2. Set @p jj0 to @p{((i0 >> 23) & 0xff) - 0x7f}.
 *    @llrref{LLRQ_LIBM_FLOORF_FLOORF_01}, @llrref{LLRQ_LIBM_FLOORF_FLOORF_02},
 *    @llrref{LLRQ_LIBM_FLOORF_FLOORF_03}, @llrref{LLRQ_LIBM_FLOORF_FLOORF_04},
 *    @llrref{LLRQ_LIBM_FLOORF_FLOORF_05}, @llrref{LLRQ_LIBM_FLOORF_FLOORF_06},
 *    @llrref{LLRQ_LIBM_FLOORF_FLOORF_07}, @llrref{LLRQ_LIBM_FLOORF_FLOORF_08},
 *    @llrref{LLRQ_LIBM_FLOORF_FLOORF_09}
 * 3. If @p jj0 is less than @p 23: @llrref{LLRQ_LIBM_FLOORF_FLOORF_01},
 *    @llrref{LLRQ_LIBM_FLOORF_FLOORF_02}, @llrref{LLRQ_LIBM_FLOORF_FLOORF_03},
 *    @llrref{LLRQ_LIBM_FLOORF_FLOORF_04}, @llrref{LLRQ_LIBM_FLOORF_FLOORF_05},
 *    @llrref{LLRQ_LIBM_FLOORF_FLOORF_06}
 *    1. If @p jj0 is less than @p 0: @llrref{LLRQ_LIBM_FLOORF_FLOORF_01},
 *       @llrref{LLRQ_LIBM_FLOORF_FLOORF_02},
 *       @llrref{LLRQ_LIBM_FLOORF_FLOORF_03}
 *       1. If @p{huge + x} is greater than @p{(float)0.0}:
 *          @llrref{LLRQ_LIBM_FLOORF_FLOORF_01},
 *          @llrref{LLRQ_LIBM_FLOORF_FLOORF_02}
 *          1. If @p i0 is greater than or equal to @p 0:
 *             @llrref{LLRQ_LIBM_FLOORF_FLOORF_01}
 *             1. Set @p i0 to @p 0.
 *          2. Otherwise, if @p{(i0 & 0x7fffffff)} is not equal to @p 0:
 *             @llrref{LLRQ_LIBM_FLOORF_FLOORF_02}
 *             1. Set @p i0 to @p{0xbf800000}.
 *    2. Otherwise: @llrref{LLRQ_LIBM_FLOORF_FLOORF_04},
 *       @llrref{LLRQ_LIBM_FLOORF_FLOORF_05},
 *       @llrref{LLRQ_LIBM_FLOORF_FLOORF_06}
 *       1. Set @p i to @p{(0x007fffff) >> jj0}.
 *          @llrref{LLRQ_LIBM_FLOORF_FLOORF_04},
 *          @llrref{LLRQ_LIBM_FLOORF_FLOORF_05},
 *          @llrref{LLRQ_LIBM_FLOORF_FLOORF_06}
 *       2. If @p{(i0 & i)} is equal to @p 0:
 *          @llrref{LLRQ_LIBM_FLOORF_FLOORF_04}
 *          1. Return @p x.
 *       3. If @p{huge + x} is greater than @p{(float)0.0}:
 *          @llrref{LLRQ_LIBM_FLOORF_FLOORF_05},
 *          @llrref{LLRQ_LIBM_FLOORF_FLOORF_06}
 *          1. If @p i0 is less than @p 0: @llrref{LLRQ_LIBM_FLOORF_FLOORF_05}
 *             1. Add @p{(0x00800000) >> jj0} to @p i0.
 *          2. Keep only the bits @p{~i} of @p i0.
 *             @llrref{LLRQ_LIBM_FLOORF_FLOORF_06}
 * 4. Otherwise: @llrref{LLRQ_LIBM_FLOORF_FLOORF_07},
 *    @llrref{LLRQ_LIBM_FLOORF_FLOORF_08}
 *    1. If @p jj0 is equal to @p{0x80}: @llrref{LLRQ_LIBM_FLOORF_FLOORF_07}
 *       1. Return @p{x + x}.
 *    2. Otherwise: @llrref{LLRQ_LIBM_FLOORF_FLOORF_08}
 *       1. Return @p x.
 * 5. Use the macro @p SET_FLOAT_WORD() with the arguments @p x and @p i0.
 *    @llrref{LLRQ_LIBM_FLOORF_FLOORF_09}
 * 6. Return @p x. @llrref{LLRQ_LIBM_FLOORF_FLOORF_09}
 *
 * @calls
 * None.
 */
float
floorf(float x)
{
	int32_t i0,jj0;
	uint32_t i;
	GET_FLOAT_WORD(i0,x);
	jj0 = ((i0 >> 23) & 0xff) - 0x7f;
	if(jj0 < 23) {
	    if(jj0 < 0) { 	/* raise inexact if x != 0 */
		if(huge + x > (float)0.0) {/* return 0*sign(x) if |x|<1 */
		    if(i0 >= 0) {i0 = 0;}
		    else if((i0 & 0x7fffffff) != 0)
			{ i0 = 0xbf800000;}
		}
	    } else {
		i = (0x007fffff) >> jj0;
		if((i0 & i) == 0) {
		    return x; /* x is integral */
		}
		if(huge + x > (float)0.0) {	/* raise inexact flag */
		    if(i0 < 0) {
			i0 += (0x00800000) >> jj0;
		    }
		    i0 &= (~i);
		}
	    }
	} else {
	    if(jj0 == 0x80) {
		return x + x;	/* inf or NaN */
	    } else {
		return x;		/* x is integral */
	    }
	}
	SET_FLOAT_WORD(x,i0);
	return x;
}
