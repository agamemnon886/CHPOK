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
 * Modified by Kirill Brazhnikov, 2026-12-18: the carry into the low word is 1U
 * shifted, unsigned (1 shifted left by 31 overflows an int); high and low level
 * requirements of floor().
 * Modified by Kirill Brazhnikov, 2026-12-24: one space on each side of the
 * binary operators, also in the code that the comments quote; the bodies of if,
 * else and loops are in braces.
 * Modified by Kirill Brazhnikov, 2026-12-27: the comments use the present names
 * of the libraries.
 * The modifications are distributed under the POK licence
 * (BSD-2-Clause, see POK-LICENSE).
 */

/* @(#)s_floor.c 5.1 93/09/24 */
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
 * floor() of libm (fdlibm, from Sun Microsystems).
 */
/*
 * floor(x)
 * Return x rounded toward -inf to integral value
 * Method:
 *	Bit twiddling.
 * Exception:
 *	Inexact flag raised if x not equal to floor(x).
 */

#include "math_private.h"

static const double huge = 1.0e300;

/**
 * @funcname floor
 *
 * @description
 * Computes x rounded down to an integer (C standard).
 *
 * @params
 * @table
 * @row{x, double, [in] The argument.}
 * @endtable
 *
 * @return The largest integral value not greater than x.
 *
 * @globals
 * @table
 * @row{huge, const double, A constant of the algorithm}
 * @endtable
 *
 * @locals
 * @table
 * @row{i, uint32_t, A temporary of the computation}
 * @row{i0, int32_t, The high word of x}
 * @row{i1, int32_t, The low word of x}
 * @row{j, uint32_t, A temporary of the computation}
 * @row{jj0, int32_t, A temporary of the computation}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBM_FLOOR_FLOOR_01}: If @p x is finite and not an integral
 *   value, @p floor() shall return the largest integral value that is not
 *   greater than @p x, with the sign of @p x.
 *   @traced_from{SRQ_LIBM_NEAR_002}
 *   @traces_to{LLRQ_LIBM_FLOOR_FLOOR_01, LLRQ_LIBM_FLOOR_FLOOR_02,
 *     LLRQ_LIBM_FLOOR_FLOOR_05, LLRQ_LIBM_FLOOR_FLOOR_06,
 *     LLRQ_LIBM_FLOOR_FLOOR_10, LLRQ_LIBM_FLOOR_FLOOR_11,
 *     LLRQ_LIBM_FLOOR_FLOOR_12, LLRQ_LIBM_FLOOR_FLOOR_13,
 *     LLRQ_LIBM_FLOOR_FLOOR_14}
 * - @hlrid{HLRQ_LIBM_FLOOR_FLOOR_02}: If @p x is an integral value, +0, -0 or
 *   an infinity, @p floor() shall return @p x.
 *   @traced_from{SRQ_LIBM_NEAR_002}
 *   @traces_to{LLRQ_LIBM_FLOOR_FLOOR_01, LLRQ_LIBM_FLOOR_FLOOR_03,
 *     LLRQ_LIBM_FLOOR_FLOOR_04, LLRQ_LIBM_FLOOR_FLOOR_07,
 *     LLRQ_LIBM_FLOOR_FLOOR_08, LLRQ_LIBM_FLOOR_FLOOR_09,
 *     LLRQ_LIBM_FLOOR_FLOOR_14}
 * - @hlrid{HLRQ_LIBM_FLOOR_FLOOR_03}: If @p x is a quiet NaN, @p floor() shall
 *   return a NaN.
 *   @traced_from{SRQ_LIBM_NEAR_002}
 *   @traces_to{LLRQ_LIBM_FLOOR_FLOOR_07}
 * - @hlrid{HLRQ_LIBM_FLOOR_FLOOR_04}: If @p x is a signaling NaN, @p floor()
 *   shall return a NaN and raise @p{FE_INVALID}.
 *   @traced_from{SRQ_LIBM_NEAR_002}
 *   @traces_to{LLRQ_LIBM_FLOOR_FLOOR_07}
 *
 * @llr
 * - @llrid{LLRQ_LIBM_FLOOR_FLOOR_01}: If @p jj0, the unbiased exponent of @p x,
 *   is less than 0 (@p{huge + x} is then greater than 0) and @p i0, the high
 *   word of @p x, is not less than 0, @p floor() shall set @p i0 to 0, and
 *   @p i1 to 0.
 *   @traced_from{HLRQ_LIBM_FLOOR_FLOOR_01, HLRQ_LIBM_FLOOR_FLOOR_02}
 * - @llrid{LLRQ_LIBM_FLOOR_FLOOR_02}: If @p jj0 is less than 0, @p i0 is less
 *   than 0 and @p x is not -0, @p floor() shall set @p i0 to @p{0xbff00000},
 *   and @p i1 to 0.
 *   @traced_from{HLRQ_LIBM_FLOOR_FLOOR_01}
 * - @llrid{LLRQ_LIBM_FLOOR_FLOOR_03}: If @p jj0 is less than 0 and @p x is -0,
 *   @p floor() shall leave @p i0 and @p i1 as they are.
 *   @traced_from{HLRQ_LIBM_FLOOR_FLOOR_02}
 * - @llrid{LLRQ_LIBM_FLOOR_FLOOR_04}: If @p jj0 is at least 0 and less than 20
 *   and @p{((i0 & i) | i1)}, with @p i @p{(0x000fffff) >> jj0}, is 0 (@p x is
 *   an integral value), @p floor() shall return @p x.
 *   @traced_from{HLRQ_LIBM_FLOOR_FLOOR_02}
 * - @llrid{LLRQ_LIBM_FLOOR_FLOOR_05}: If and only if @p jj0 is at least 0 and
 *   less than 20 and @p{((i0 & i) | i1)}, with @p i @p{(0x000fffff) >> jj0}, is
 *   not 0 (@p x is not an integral value, and @p{huge + x} is then greater
 *   than 0) and @p i0 is less than 0, @p floor() shall add @p{(0x00100000) >>
 *   jj0} to @p i0.
 *   @traced_from{HLRQ_LIBM_FLOOR_FLOOR_01}
 * - @llrid{LLRQ_LIBM_FLOOR_FLOOR_06}: If @p jj0 is at least 0 and less than 20
 *   and @p{((i0 & i) | i1)}, with @p i @p{(0x000fffff) >> jj0}, is not 0 (@p x
 *   is not an integral value, and @p{huge + x} is then greater than 0),
 *   @p floor() shall clear the bits @p i of @p i0 and set @p i1 to 0.
 *   @traced_from{HLRQ_LIBM_FLOOR_FLOOR_01}
 * - @llrid{LLRQ_LIBM_FLOOR_FLOOR_07}: If @p jj0 is greater than 51 and is
 *   @p{0x400} (@p x is an infinity or a NaN), @p floor() shall return @p{x +
 *   x}.
 *   @traced_from{HLRQ_LIBM_FLOOR_FLOOR_02, HLRQ_LIBM_FLOOR_FLOOR_03,
 *     HLRQ_LIBM_FLOOR_FLOOR_04}
 * - @llrid{LLRQ_LIBM_FLOOR_FLOOR_08}: If @p jj0 is greater than 51 and is not
 *   @p{0x400}, @p floor() shall return @p x.
 *   @traced_from{HLRQ_LIBM_FLOOR_FLOOR_02}
 * - @llrid{LLRQ_LIBM_FLOOR_FLOOR_09}: If @p jj0 is at least 20 and not greater
 *   than 51 and @p{(i1 & i)}, with @p i @p{((uint32_t)(0xffffffff)) >> (jj0 -
 *   20)}, is 0, @p floor() shall return @p x.
 *   @traced_from{HLRQ_LIBM_FLOOR_FLOOR_02}
 * - @llrid{LLRQ_LIBM_FLOOR_FLOOR_10}: If and only if @p jj0 is at least 20 and
 *   not greater than 51 and @p{(i1 & i)}, with @p i
 *   @p{((uint32_t)(0xffffffff)) >> (jj0 - 20)}, is not 0, @p i0 is less than 0
 *   and @p jj0 is 20, @p floor() shall add 1 to @p i0.
 *   @traced_from{HLRQ_LIBM_FLOOR_FLOOR_01}
 * - @llrid{LLRQ_LIBM_FLOOR_FLOOR_11}: If @p jj0 is at least 20 and not greater
 *   than 51 and @p{(i1 & i)}, with @p i @p{((uint32_t)(0xffffffff)) >> (jj0 -
 *   20)}, is not 0, @p i0 is less than 0 and @p jj0 is greater than 20,
 *   @p floor() shall set @p j to @p{i1 + (1U << (52 - jj0))} and then @p i1 to
 *   @p j.
 *   @traced_from{HLRQ_LIBM_FLOOR_FLOOR_01}
 * - @llrid{LLRQ_LIBM_FLOOR_FLOOR_12}: If and only if @p jj0 is at least 20 and
 *   not greater than 51 and @p{(i1 & i)}, with @p i
 *   @p{((uint32_t)(0xffffffff)) >> (jj0 - 20)}, is not 0, @p i0 is less than 0,
 *   @p jj0 is greater than 20 and @p j is less than @p i1 taken as an unsigned
 *   number, before @p i1 is set, @p floor() shall add 1 to @p i0.
 *   @traced_from{HLRQ_LIBM_FLOOR_FLOOR_01}
 * - @llrid{LLRQ_LIBM_FLOOR_FLOOR_13}: If @p jj0 is at least 20 and not greater
 *   than 51 and @p{(i1 & i)}, with @p i @p{((uint32_t)(0xffffffff)) >> (jj0 -
 *   20)}, is not 0, @p floor() shall clear the bits @p i of @p i1.
 *   @traced_from{HLRQ_LIBM_FLOOR_FLOOR_01}
 * - @llrid{LLRQ_LIBM_FLOOR_FLOOR_14}: If @p jj0 is less than 0, or @p jj0 is
 *   not greater than 51 and @p x is not an integral value, @p floor() shall set
 *   the high word of @p x to @p i0 and its low word to @p i1, and return @p x.
 *   @traced_from{HLRQ_LIBM_FLOOR_FLOOR_01, HLRQ_LIBM_FLOOR_FLOOR_02}
 *
 * @design
 * 1. Use the macro @p EXTRACT_WORDS() with the arguments @p i0, @p i1 and @p x.
 *    @llrref{LLRQ_LIBM_FLOOR_FLOOR_01}, @llrref{LLRQ_LIBM_FLOOR_FLOOR_02},
 *    @llrref{LLRQ_LIBM_FLOOR_FLOOR_03}, @llrref{LLRQ_LIBM_FLOOR_FLOOR_04},
 *    @llrref{LLRQ_LIBM_FLOOR_FLOOR_05}, @llrref{LLRQ_LIBM_FLOOR_FLOOR_06},
 *    @llrref{LLRQ_LIBM_FLOOR_FLOOR_07}, @llrref{LLRQ_LIBM_FLOOR_FLOOR_08},
 *    @llrref{LLRQ_LIBM_FLOOR_FLOOR_09}, @llrref{LLRQ_LIBM_FLOOR_FLOOR_10},
 *    @llrref{LLRQ_LIBM_FLOOR_FLOOR_11}, @llrref{LLRQ_LIBM_FLOOR_FLOOR_12},
 *    @llrref{LLRQ_LIBM_FLOOR_FLOOR_13}, @llrref{LLRQ_LIBM_FLOOR_FLOOR_14}
 * 2. Set @p jj0 to @p{((i0 >> 20) & 0x7ff) - 0x3ff}.
 *    @llrref{LLRQ_LIBM_FLOOR_FLOOR_01}, @llrref{LLRQ_LIBM_FLOOR_FLOOR_02},
 *    @llrref{LLRQ_LIBM_FLOOR_FLOOR_03}, @llrref{LLRQ_LIBM_FLOOR_FLOOR_04},
 *    @llrref{LLRQ_LIBM_FLOOR_FLOOR_05}, @llrref{LLRQ_LIBM_FLOOR_FLOOR_06},
 *    @llrref{LLRQ_LIBM_FLOOR_FLOOR_07}, @llrref{LLRQ_LIBM_FLOOR_FLOOR_08},
 *    @llrref{LLRQ_LIBM_FLOOR_FLOOR_09}, @llrref{LLRQ_LIBM_FLOOR_FLOOR_10},
 *    @llrref{LLRQ_LIBM_FLOOR_FLOOR_11}, @llrref{LLRQ_LIBM_FLOOR_FLOOR_12},
 *    @llrref{LLRQ_LIBM_FLOOR_FLOOR_13}, @llrref{LLRQ_LIBM_FLOOR_FLOOR_14}
 * 3. If @p jj0 is less than @p 20: @llrref{LLRQ_LIBM_FLOOR_FLOOR_01},
 *    @llrref{LLRQ_LIBM_FLOOR_FLOOR_02}, @llrref{LLRQ_LIBM_FLOOR_FLOOR_03},
 *    @llrref{LLRQ_LIBM_FLOOR_FLOOR_04}, @llrref{LLRQ_LIBM_FLOOR_FLOOR_05},
 *    @llrref{LLRQ_LIBM_FLOOR_FLOOR_06}
 *    1. If @p jj0 is less than @p 0: @llrref{LLRQ_LIBM_FLOOR_FLOOR_01},
 *       @llrref{LLRQ_LIBM_FLOOR_FLOOR_02}, @llrref{LLRQ_LIBM_FLOOR_FLOOR_03}
 *       1. If @p{huge + x} is greater than @p{0.0}:
 *          @llrref{LLRQ_LIBM_FLOOR_FLOOR_01}, @llrref{LLRQ_LIBM_FLOOR_FLOOR_02}
 *          1. If @p i0 is greater than or equal to @p 0:
 *             @llrref{LLRQ_LIBM_FLOOR_FLOOR_01}
 *             1. Set @p i0 and @p i1 to @p 0.
 *          2. Otherwise, if @p{((i0 & 0x7fffffff) | i1)} is not equal to @p 0:
 *             @llrref{LLRQ_LIBM_FLOOR_FLOOR_02}
 *             1. Set @p i0 to @p{0xbff00000}.
 *             2. Set @p i1 to @p 0.
 *    2. Otherwise: @llrref{LLRQ_LIBM_FLOOR_FLOOR_04},
 *       @llrref{LLRQ_LIBM_FLOOR_FLOOR_05}, @llrref{LLRQ_LIBM_FLOOR_FLOOR_06}
 *       1. Set @p i to @p{(0x000fffff) >> jj0}.
 *          @llrref{LLRQ_LIBM_FLOOR_FLOOR_04},
 *          @llrref{LLRQ_LIBM_FLOOR_FLOOR_05}, @llrref{LLRQ_LIBM_FLOOR_FLOOR_06}
 *       2. If @p{((i0 & i) | i1)} is equal to @p 0:
 *          @llrref{LLRQ_LIBM_FLOOR_FLOOR_04}
 *          1. Return @p x.
 *       3. If @p{huge + x} is greater than @p{0.0}:
 *          @llrref{LLRQ_LIBM_FLOOR_FLOOR_05}, @llrref{LLRQ_LIBM_FLOOR_FLOOR_06}
 *          1. If @p i0 is less than @p 0: @llrref{LLRQ_LIBM_FLOOR_FLOOR_05}
 *             1. Add @p{(0x00100000) >> jj0} to @p i0.
 *          2. Keep only the bits @p{~i} of @p i0.
 *             @llrref{LLRQ_LIBM_FLOOR_FLOOR_06}
 *          3. Set @p i1 to @p 0. @llrref{LLRQ_LIBM_FLOOR_FLOOR_06}
 * 4. Otherwise, if @p jj0 is greater than @p 51:
 *    @llrref{LLRQ_LIBM_FLOOR_FLOOR_07}, @llrref{LLRQ_LIBM_FLOOR_FLOOR_08}
 *    1. If @p jj0 is equal to @p{0x400}: @llrref{LLRQ_LIBM_FLOOR_FLOOR_07}
 *       1. Return @p{x + x}.
 *    2. Otherwise: @llrref{LLRQ_LIBM_FLOOR_FLOOR_08}
 *       1. Return @p x.
 * 5. Otherwise: @llrref{LLRQ_LIBM_FLOOR_FLOOR_09},
 *    @llrref{LLRQ_LIBM_FLOOR_FLOOR_10}, @llrref{LLRQ_LIBM_FLOOR_FLOOR_11},
 *    @llrref{LLRQ_LIBM_FLOOR_FLOOR_12}, @llrref{LLRQ_LIBM_FLOOR_FLOOR_13}
 *    1. Set @p i to @p{((uint32_t)(0xffffffff)) >> (jj0 - 20)}.
 *       @llrref{LLRQ_LIBM_FLOOR_FLOOR_09}, @llrref{LLRQ_LIBM_FLOOR_FLOOR_10},
 *       @llrref{LLRQ_LIBM_FLOOR_FLOOR_11}, @llrref{LLRQ_LIBM_FLOOR_FLOOR_12},
 *       @llrref{LLRQ_LIBM_FLOOR_FLOOR_13}
 *    2. If @p{(i1 & i)} is equal to @p 0: @llrref{LLRQ_LIBM_FLOOR_FLOOR_09}
 *       1. Return @p x.
 *    3. If @p{huge + x} is greater than @p{0.0}:
 *       @llrref{LLRQ_LIBM_FLOOR_FLOOR_10}, @llrref{LLRQ_LIBM_FLOOR_FLOOR_11},
 *       @llrref{LLRQ_LIBM_FLOOR_FLOOR_12}, @llrref{LLRQ_LIBM_FLOOR_FLOOR_13}
 *       1. If @p i0 is less than @p 0: @llrref{LLRQ_LIBM_FLOOR_FLOOR_10},
 *          @llrref{LLRQ_LIBM_FLOOR_FLOOR_11}, @llrref{LLRQ_LIBM_FLOOR_FLOOR_12}
 *          1. If @p jj0 is equal to @p 20: @llrref{LLRQ_LIBM_FLOOR_FLOOR_10}
 *             1. Add @p 1 to @p i0.
 *          2. Otherwise: @llrref{LLRQ_LIBM_FLOOR_FLOOR_11},
 *             @llrref{LLRQ_LIBM_FLOOR_FLOOR_12}
 *             1. Set @p j to @p{i1 + (1U << (52 - jj0))}.
 *                @llrref{LLRQ_LIBM_FLOOR_FLOOR_11}
 *             2. If @p j is less than @p{(uint32_t)i1}:
 *                @llrref{LLRQ_LIBM_FLOOR_FLOOR_12}
 *                1. Add @p 1 to @p i0.
 *             3. Set @p i1 to @p j. @llrref{LLRQ_LIBM_FLOOR_FLOOR_11}
 *       2. Keep only the bits @p{~i} of @p i1.
 *          @llrref{LLRQ_LIBM_FLOOR_FLOOR_13}
 * 6. Use the macro @p INSERT_WORDS() with the arguments @p x, @p i0 and @p i1.
 *    @llrref{LLRQ_LIBM_FLOOR_FLOOR_14}
 * 7. Return @p x. @llrref{LLRQ_LIBM_FLOOR_FLOOR_14}
 *
 * @calls
 * None.
 */
double
floor(double x)
{
	int32_t i0,i1,jj0;
	uint32_t i,j;
	EXTRACT_WORDS(i0,i1,x);
	jj0 = ((i0 >> 20) & 0x7ff) - 0x3ff;
	if(jj0 < 20) {
	    if(jj0 < 0) { 	/* raise inexact if x != 0 */
		if(huge + x > 0.0) {/* return 0*sign(x) if |x|<1 */
		    if(i0 >= 0) {i0 = i1 = 0;}
		    else if(((i0 & 0x7fffffff) | i1) != 0)
			{ i0 = 0xbff00000;i1 = 0;}
		}
	    } else {
		i = (0x000fffff) >> jj0;
		if(((i0 & i) | i1) == 0) {
		    return x; /* x is integral */
		}
		if(huge + x > 0.0) {	/* raise inexact flag */
		    if(i0 < 0) {
			i0 += (0x00100000) >> jj0;
		    }
		    i0 &= (~i); i1 = 0;
		}
	    }
	} else if (jj0 > 51) {
	    if(jj0 == 0x400) {
		return x + x;	/* inf or NaN */
	    } else {
		return x;		/* x is integral */
	    }
	} else {
	    i = ((uint32_t)(0xffffffff)) >> (jj0 - 20);
	    if((i1 & i) == 0) {
		return x;	/* x is integral */
	    }
	    if(huge + x > 0.0) { 		/* raise inexact flag */
		if(i0 < 0) {
		    if(jj0 == 20) {
			i0 += 1;
		    } else {
			j = i1 + (1U << (52 - jj0));
			if(j < (uint32_t)i1) {
			    i0 += 1 ; 	/* got a carry */
			}
			i1 = j;
		    }
		}
		i1 &= (~i);
	    }
	}
	INSERT_WORDS(x,i0,i1);
	return x;
}
