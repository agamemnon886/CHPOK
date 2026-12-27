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
 * truncf().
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
 * truncf() of libm (fdlibm, from Sun Microsystems).
 */

/*
 * truncf(x)
 * Return x rounded toward 0 to integral value
 * Method:
 *	Bit twiddling.
 * Exception:
 *	Inexact flag raised if x not equal to truncf(x).
 */

#include <math.h>
#include "math_private.h"

static const float huge = 1.0e30F;

/**
 * @funcname truncf
 *
 * @description
 * Computes x rounded toward 0 to an integer, in float (C standard).
 *
 * @params
 * @table
 * @row{x, float, [in] The argument.}
 * @endtable
 *
 * @return x rounded toward zero to an integral value.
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
 * - @hlrid{HLRQ_LIBM_TRUNCF_TRUNCF_01}: If @p x is finite and not an integral
 *   value, @p truncf() shall return the integral value nearest to @p x that is
 *   not greater than @p x in magnitude, with the sign of @p x.
 *   @traced_from{SRQ_LIBM_NEAR_010}
 *   @traces_to{LLRQ_LIBM_TRUNCF_TRUNCF_01, LLRQ_LIBM_TRUNCF_TRUNCF_03,
 *     LLRQ_LIBM_TRUNCF_TRUNCF_06}
 * - @hlrid{HLRQ_LIBM_TRUNCF_TRUNCF_02}: If @p x is an integral value, +0, -0 or
 *   an infinity, @p truncf() shall return @p x.
 *   @traced_from{SRQ_LIBM_NEAR_010}
 *   @traces_to{LLRQ_LIBM_TRUNCF_TRUNCF_01, LLRQ_LIBM_TRUNCF_TRUNCF_02,
 *     LLRQ_LIBM_TRUNCF_TRUNCF_04, LLRQ_LIBM_TRUNCF_TRUNCF_05,
 *     LLRQ_LIBM_TRUNCF_TRUNCF_06}
 * - @hlrid{HLRQ_LIBM_TRUNCF_TRUNCF_03}: If @p x is a quiet NaN, @p truncf()
 *   shall return a NaN.
 *   @traced_from{SRQ_LIBM_NEAR_010}
 *   @traces_to{LLRQ_LIBM_TRUNCF_TRUNCF_04}
 * - @hlrid{HLRQ_LIBM_TRUNCF_TRUNCF_04}: If @p x is a signaling NaN, @p truncf()
 *   shall return a NaN and raise @p{FE_INVALID}.
 *   @traced_from{SRQ_LIBM_NEAR_010}
 *   @traces_to{LLRQ_LIBM_TRUNCF_TRUNCF_04}
 *
 * @llr
 * - @llrid{LLRQ_LIBM_TRUNCF_TRUNCF_01}: If @p jj0, the unbiased exponent of
 *   @p x, is less than 0 (@p{huge + x} is then greater than 0), @p truncf()
 *   shall keep only the sign bit of @p i0, the bits of @p x.
 *   @traced_from{HLRQ_LIBM_TRUNCF_TRUNCF_01, HLRQ_LIBM_TRUNCF_TRUNCF_02}
 * - @llrid{LLRQ_LIBM_TRUNCF_TRUNCF_02}: If @p jj0 is at least 0 and less than
 *   23 and @p{(i0 & i)}, with @p i @p{(0x007fffff) >> jj0}, is 0 (@p x is an
 *   integral value), @p truncf() shall return @p x.
 *   @traced_from{HLRQ_LIBM_TRUNCF_TRUNCF_02}
 * - @llrid{LLRQ_LIBM_TRUNCF_TRUNCF_03}: If @p jj0 is at least 0 and less than
 *   23 and @p{(i0 & i)}, with @p i @p{(0x007fffff) >> jj0}, is not 0 (@p x is
 *   not an integral value, and @p{huge + x} is then greater than 0),
 *   @p truncf() shall clear the bits @p i of @p i0.
 *   @traced_from{HLRQ_LIBM_TRUNCF_TRUNCF_01}
 * - @llrid{LLRQ_LIBM_TRUNCF_TRUNCF_04}: If @p jj0 is at least 23 and is
 *   @p{0x80} (@p x is an infinity or a NaN), @p truncf() shall return @p{x +
 *   x}.
 *   @traced_from{HLRQ_LIBM_TRUNCF_TRUNCF_02, HLRQ_LIBM_TRUNCF_TRUNCF_03,
 *     HLRQ_LIBM_TRUNCF_TRUNCF_04}
 * - @llrid{LLRQ_LIBM_TRUNCF_TRUNCF_05}: If @p jj0 is at least 23 and is not
 *   @p{0x80}, @p truncf() shall return @p x.
 *   @traced_from{HLRQ_LIBM_TRUNCF_TRUNCF_02}
 * - @llrid{LLRQ_LIBM_TRUNCF_TRUNCF_06}: If @p jj0 is less than 0, or less than
 *   23 and @p x is not an integral value, @p truncf() shall set the bits of
 *   @p x to @p i0 and return @p x.
 *   @traced_from{HLRQ_LIBM_TRUNCF_TRUNCF_01, HLRQ_LIBM_TRUNCF_TRUNCF_02}
 *
 * @design
 * 1. Use the macro @p GET_FLOAT_WORD() with the arguments @p i0 and @p x.
 *    @llrref{LLRQ_LIBM_TRUNCF_TRUNCF_01}, @llrref{LLRQ_LIBM_TRUNCF_TRUNCF_02},
 *    @llrref{LLRQ_LIBM_TRUNCF_TRUNCF_03}, @llrref{LLRQ_LIBM_TRUNCF_TRUNCF_04},
 *    @llrref{LLRQ_LIBM_TRUNCF_TRUNCF_05}, @llrref{LLRQ_LIBM_TRUNCF_TRUNCF_06}
 * 2. Set @p jj0 to @p{((i0 >> 23) & 0xff) - 0x7f}.
 *    @llrref{LLRQ_LIBM_TRUNCF_TRUNCF_01}, @llrref{LLRQ_LIBM_TRUNCF_TRUNCF_02},
 *    @llrref{LLRQ_LIBM_TRUNCF_TRUNCF_03}, @llrref{LLRQ_LIBM_TRUNCF_TRUNCF_04},
 *    @llrref{LLRQ_LIBM_TRUNCF_TRUNCF_05}, @llrref{LLRQ_LIBM_TRUNCF_TRUNCF_06}
 * 3. If @p jj0 is less than @p 23: @llrref{LLRQ_LIBM_TRUNCF_TRUNCF_01},
 *    @llrref{LLRQ_LIBM_TRUNCF_TRUNCF_02}, @llrref{LLRQ_LIBM_TRUNCF_TRUNCF_03}
 *    1. If @p jj0 is less than @p 0: @llrref{LLRQ_LIBM_TRUNCF_TRUNCF_01}
 *       1. If @p{huge + x} is greater than @p{0.0F}:
 *          @llrref{LLRQ_LIBM_TRUNCF_TRUNCF_01}
 *          1. Keep only the bits @p{0x80000000} of @p i0.
 *    2. Otherwise: @llrref{LLRQ_LIBM_TRUNCF_TRUNCF_02},
 *       @llrref{LLRQ_LIBM_TRUNCF_TRUNCF_03}
 *       1. Set @p i to @p{(0x007fffff) >> jj0}.
 *          @llrref{LLRQ_LIBM_TRUNCF_TRUNCF_02},
 *          @llrref{LLRQ_LIBM_TRUNCF_TRUNCF_03}
 *       2. If @p{(i0 & i)} is equal to @p 0:
 *          @llrref{LLRQ_LIBM_TRUNCF_TRUNCF_02}
 *          1. Return @p x.
 *       3. If @p{huge + x} is greater than @p{0.0F}:
 *          @llrref{LLRQ_LIBM_TRUNCF_TRUNCF_03}
 *          1. Keep only the bits @p{~i} of @p i0.
 * 4. Otherwise: @llrref{LLRQ_LIBM_TRUNCF_TRUNCF_04},
 *    @llrref{LLRQ_LIBM_TRUNCF_TRUNCF_05}
 *    1. If @p jj0 is equal to @p{0x80}: @llrref{LLRQ_LIBM_TRUNCF_TRUNCF_04}
 *       1. Return @p{x + x}.
 *    2. Otherwise: @llrref{LLRQ_LIBM_TRUNCF_TRUNCF_05}
 *       1. Return @p x.
 * 5. Use the macro @p SET_FLOAT_WORD() with the arguments @p x and @p i0.
 *    @llrref{LLRQ_LIBM_TRUNCF_TRUNCF_06}
 * 6. Return @p x. @llrref{LLRQ_LIBM_TRUNCF_TRUNCF_06}
 *
 * @calls
 * None.
 */
float
truncf(float x)
{
	int32_t i0,jj0;
	uint32_t i;
	GET_FLOAT_WORD(i0,x);
	jj0 = ((i0 >> 23) & 0xff) - 0x7f;
	if(jj0 < 23) {
	    if(jj0 < 0) { 	/* raise inexact if x != 0 */
		if(huge + x > 0.0F) {		/* |x|<1, so return 0*sign(x) */
		    i0 &= 0x80000000;
		}
	    } else {
		i = (0x007fffff) >> jj0;
		if((i0 & i) == 0) {
		    return x; /* x is integral */
		}
		if(huge + x > 0.0F) {		/* raise inexact flag */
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
