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
 * Modified by Kirill Brazhnikov, 2026-12-17: modff() of a NaN returns it, as in
 * FreeBSD's lib/msun/src/s_modff.c (main, 2813ca7d2514) (it gave 0); high and
 * low level requirements of modff().
 * Modified by Kirill Brazhnikov, 2026-12-24: one space on each side of the
 * binary operators, also in the code that the comments quote; the bodies of if,
 * else and loops are in braces.
 * Modified by Kirill Brazhnikov, 2026-12-27: the comments use the present names
 * of the libraries.
 * The modifications are distributed under the POK licence
 * (BSD-2-Clause, see POK-LICENSE).
 */

/* s_modff.c -- float version of s_modf.c.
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
 * modff() of libm (fdlibm, from Sun Microsystems).
 */

#include <math.h>
#include "math_private.h"

static const float one = 1.0;

/**
 * @funcname modff
 *
 * @description
 * Splits x into its integer and fractional parts, both with the sign of x.
 *
 * @params
 * @table
 * @row{x, float, [in] The argument.}
 * @row{iptr, float *, [out] Where the integer part is stored.}
 * @endtable
 *
 * @return The fractional part.
 *
 * @globals
 * @table
 * @row{one, const float, A constant of the algorithm}
 * @endtable
 *
 * @locals
 * @table
 * @row{i, uint32_t, A temporary of the computation}
 * @row{i0, int32_t, The bits of x}
 * @row{ix, uint32_t, The bits of x}
 * @row{jj0, int32_t, A temporary of the computation}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBM_MODFF_MODFF_01}: If @p x is finite, @p modff() shall
 *   return the fractional part of @p x and store its integral part at @p iptr,
 *   both with the sign of @p x.
 *   @traced_from{SRQ_LIBM_EXP_012}
 *   @traces_to{LLRQ_LIBM_MODFF_MODFF_01, LLRQ_LIBM_MODFF_MODFF_02,
 *     LLRQ_LIBM_MODFF_MODFF_03, LLRQ_LIBM_MODFF_MODFF_05}
 * - @hlrid{HLRQ_LIBM_MODFF_MODFF_02}: If @p x is an infinity, @p modff() shall
 *   return 0 with the sign of @p x and store @p x at @p iptr.
 *   @traced_from{SRQ_LIBM_EXP_012}
 *   @traces_to{LLRQ_LIBM_MODFF_MODFF_05}
 * - @hlrid{HLRQ_LIBM_MODFF_MODFF_03}: If @p x is a NaN, @p modff() shall return
 *   a NaN and store a NaN at @p iptr.
 *   @traced_from{SRQ_LIBM_EXP_012}
 *   @traces_to{LLRQ_LIBM_MODFF_MODFF_04}
 *
 * @llr
 * - @llrid{LLRQ_LIBM_MODFF_MODFF_01}: If @p jj0, the exponent of @p x without
 *   its bias, is less than 0 (the magnitude of @p x is less than 1), @p modff()
 *   shall store 0 with the sign of @p x at @p iptr and return @p x.
 *   @traced_from{HLRQ_LIBM_MODFF_MODFF_01}
 * - @llrid{LLRQ_LIBM_MODFF_MODFF_02}: If @p jj0, the exponent of @p x without
 *   its bias, is at least 0 and less than 23 and @p{(i0 & i)} is 0, with @p i0
 *   the bits of @p x and @p i @p{(0x007fffff) >> jj0} (@p x is an integer),
 *   @p modff() shall store @p x at @p iptr and return 0 with the sign of @p x.
 *   @traced_from{HLRQ_LIBM_MODFF_MODFF_01}
 * - @llrid{LLRQ_LIBM_MODFF_MODFF_03}: If @p jj0, the exponent of @p x without
 *   its bias, is at least 0 and less than 23 and @p{(i0 & i)} is not 0,
 *   @p modff() shall store at @p iptr the float of bits @p{i0 & (~i)} and
 *   return @p x minus it.
 *   @traced_from{HLRQ_LIBM_MODFF_MODFF_01}
 * - @llrid{LLRQ_LIBM_MODFF_MODFF_04}: If @p jj0, the exponent of @p x without
 *   its bias, is at least 23 and @p x is a NaN (not equal to itself),
 *   @p modff() shall store @p{x * one} at @p iptr and return @p x.
 *   @traced_from{HLRQ_LIBM_MODFF_MODFF_03}
 * - @llrid{LLRQ_LIBM_MODFF_MODFF_05}: If @p jj0, the exponent of @p x without
 *   its bias, is at least 23 and @p x is not a NaN, @p modff() shall store
 *   @p{x * one} at @p iptr and return 0 with the sign of @p x.
 *   @traced_from{HLRQ_LIBM_MODFF_MODFF_01, HLRQ_LIBM_MODFF_MODFF_02}
 *
 * @design
 * 1. Use the macro @p GET_FLOAT_WORD() with the arguments @p i0 and @p x.
 *    @llrref{LLRQ_LIBM_MODFF_MODFF_01}, @llrref{LLRQ_LIBM_MODFF_MODFF_02},
 *    @llrref{LLRQ_LIBM_MODFF_MODFF_03}, @llrref{LLRQ_LIBM_MODFF_MODFF_04},
 *    @llrref{LLRQ_LIBM_MODFF_MODFF_05}
 * 2. Set @p jj0 to @p{((i0 >> 23) & 0xff) - 0x7f}.
 *    @llrref{LLRQ_LIBM_MODFF_MODFF_01}, @llrref{LLRQ_LIBM_MODFF_MODFF_02},
 *    @llrref{LLRQ_LIBM_MODFF_MODFF_03}, @llrref{LLRQ_LIBM_MODFF_MODFF_04},
 *    @llrref{LLRQ_LIBM_MODFF_MODFF_05}
 * 3. If @p jj0 is less than @p 23: @llrref{LLRQ_LIBM_MODFF_MODFF_01},
 *    @llrref{LLRQ_LIBM_MODFF_MODFF_02}, @llrref{LLRQ_LIBM_MODFF_MODFF_03}
 *    1. If @p jj0 is less than @p 0: @llrref{LLRQ_LIBM_MODFF_MODFF_01}
 *       1. Use the macro @p SET_FLOAT_WORD() with the arguments @p{*iptr} and
 *          @p{i0 & 0x80000000}.
 *       2. Return @p x.
 *    2. Otherwise: @llrref{LLRQ_LIBM_MODFF_MODFF_02},
 *       @llrref{LLRQ_LIBM_MODFF_MODFF_03}
 *       1. Set @p i to @p{(0x007fffff) >> jj0}.
 *       2. If @p{(i0 & i)} is equal to @p 0: @llrref{LLRQ_LIBM_MODFF_MODFF_02}
 *          1. Set @p{*iptr} to @p x.
 *          2. Use the macro @p GET_FLOAT_WORD() with the arguments @p ix and
 *             @p x.
 *          3. Use the macro @p SET_FLOAT_WORD() with the arguments @p x and
 *             @p{ix & 0x80000000}.
 *          4. Return @p x.
 *       3. Otherwise: @llrref{LLRQ_LIBM_MODFF_MODFF_03}
 *          1. Use the macro @p SET_FLOAT_WORD() with the arguments @p{*iptr}
 *             and @p{i0 & (~i)}.
 *          2. Return @p{x - *iptr}.
 * 4. Otherwise: @llrref{LLRQ_LIBM_MODFF_MODFF_04},
 *    @llrref{LLRQ_LIBM_MODFF_MODFF_05}
 *    1. Set @p{*iptr} to @p{x * one}.
 *    2. If @p x is not equal to @p x: @llrref{LLRQ_LIBM_MODFF_MODFF_04}
 *       1. Return @p x.
 *    3. Use the macro @p GET_FLOAT_WORD() with the arguments @p ix and @p x.
 *       @llrref{LLRQ_LIBM_MODFF_MODFF_05}
 *    4. Use the macro @p SET_FLOAT_WORD() with the arguments @p x and
 *       @p{ix & 0x80000000}. @llrref{LLRQ_LIBM_MODFF_MODFF_05}
 *    5. Return @p x. @llrref{LLRQ_LIBM_MODFF_MODFF_05}
 *
 * @calls
 * None.
 */
float
modff(float x, float *iptr)
{
	int32_t i0,jj0;
	uint32_t i;
	GET_FLOAT_WORD(i0,x);
	jj0 = ((i0 >> 23) & 0xff) - 0x7f;	/* exponent of x */
	if(jj0 < 23) {			/* integer part in x */
	    if(jj0 < 0) {			/* |x|<1 */
	        SET_FLOAT_WORD(*iptr,i0 & 0x80000000);	/* *iptr = +-0 */
		return x;
	    } else {
		i = (0x007fffff) >> jj0;
		if((i0 & i) == 0) {			/* x is integral */
		    uint32_t ix;
		    *iptr = x;
		    GET_FLOAT_WORD(ix,x);
		    SET_FLOAT_WORD(x,ix & 0x80000000);	/* return +-0 */
		    return x;
		} else {
		    SET_FLOAT_WORD(*iptr,i0 & (~i));
		    return x - *iptr;
		}
	    }
	} else {			/* no fraction part */
	    uint32_t ix;
	    *iptr = x * one;
	    if (x != x) {			/* NaN */
		return x;
	    }
	    GET_FLOAT_WORD(ix,x);
	    SET_FLOAT_WORD(x,ix & 0x80000000);	/* return +-0 */
	    return x;
	}
}
