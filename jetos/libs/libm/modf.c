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
 * Modified by Kirill Brazhnikov, 2026-12-17: modf() of an infinity or a NaN
 * stores x and returns 0.0 / x, as in FreeBSD's lib/msun/src/s_modf.c (main,
 * 2813ca7d2514) (a NaN gave 0); high and low level requirements of modf().
 * Modified by Kirill Brazhnikov, 2026-12-24: one space on each side of the
 * binary operators, also in the code that the comments quote.
 * Modified by Kirill Brazhnikov, 2026-12-27: the comments use the present names
 * of the libraries.
 * The modifications are distributed under the POK licence
 * (BSD-2-Clause, see POK-LICENSE).
 */

/* @(#)s_modf.c 5.1 93/09/24 */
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
 * modf() of libm (fdlibm, from Sun Microsystems).
 */
/*
 * modf(double x, double *iptr)
 * return fraction part of x, and return x's integral part in *iptr.
 * Method:
 *	Bit twiddling.
 *
 * Exception:
 *	No exception.
 */

#include <math.h>
#include "math_private.h"

static const double one = 1.0;

/**
 * @funcname modf
 *
 * @description
 * Splits x into its integer and fractional parts, both with the sign of x.
 *
 * @params
 * @table
 * @row{x, double, [in] The argument.}
 * @row{iptr, double *, [out] Where the integer part is stored.}
 * @endtable
 *
 * @return The fractional part.
 *
 * @globals
 * @table
 * @row{one, const double, A constant of the algorithm}
 * @endtable
 *
 * @locals
 * @table
 * @row{high, uint32_t, The high word of x}
 * @row{i, uint32_t, A temporary of the computation}
 * @row{i0, int32_t, The high word of x}
 * @row{i1, int32_t, The low word of x}
 * @row{jj0, int32_t, A temporary of the computation}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBM_MODF_MODF_01}: If @p x is finite, @p modf() shall return
 *   the fractional part of @p x and store its integral part at @p iptr, both
 *   with the sign of @p x.
 *   @traced_from{SRQ_LIBM_EXP_012}
 *   @traces_to{LLRQ_LIBM_MODF_MODF_01, LLRQ_LIBM_MODF_MODF_02,
 *     LLRQ_LIBM_MODF_MODF_03, LLRQ_LIBM_MODF_MODF_05, LLRQ_LIBM_MODF_MODF_06,
 *     LLRQ_LIBM_MODF_MODF_07}
 * - @hlrid{HLRQ_LIBM_MODF_MODF_02}: If @p x is an infinity, @p modf() shall
 *   return 0 with the sign of @p x and store @p x at @p iptr.
 *   @traced_from{SRQ_LIBM_EXP_012}
 *   @traces_to{LLRQ_LIBM_MODF_MODF_04}
 * - @hlrid{HLRQ_LIBM_MODF_MODF_03}: If @p x is a NaN, @p modf() shall return a
 *   NaN and store a NaN at @p iptr.
 *   @traced_from{SRQ_LIBM_EXP_012}
 *   @traces_to{LLRQ_LIBM_MODF_MODF_04}
 *
 * @llr
 * - @llrid{LLRQ_LIBM_MODF_MODF_01}: If @p jj0, the exponent of @p x without its
 *   bias, is less than 0 (the magnitude of @p x is less than 1), @p modf()
 *   shall store 0 with the sign of @p x at @p iptr and return @p x.
 *   @traced_from{HLRQ_LIBM_MODF_MODF_01}
 * - @llrid{LLRQ_LIBM_MODF_MODF_02}: If @p jj0, the exponent of @p x without its
 *   bias, is at least 0 and less than 20 and @p{((i0 & i) | i1)} is 0, with
 *   @p i0 and @p i1 the high and low words of @p x and @p i @p{(0x000fffff) >>
 *   jj0} (@p x is an integer), @p modf() shall store @p x at @p iptr and return
 *   0 with the sign of @p x.
 *   @traced_from{HLRQ_LIBM_MODF_MODF_01}
 * - @llrid{LLRQ_LIBM_MODF_MODF_03}: If @p jj0, the exponent of @p x without its
 *   bias, is at least 0 and less than 20 and @p{((i0 & i) | i1)} is not 0,
 *   @p modf() shall store at @p iptr the double of high word @p{i0 & (~i)} and
 *   low word 0, and return @p x minus it.
 *   @traced_from{HLRQ_LIBM_MODF_MODF_01}
 * - @llrid{LLRQ_LIBM_MODF_MODF_04}: If @p jj0, the exponent of @p x without its
 *   bias, is @p{0x400} (@p x is an infinity or a NaN), @p modf() shall store
 *   @p x at @p iptr and return @p{0.0 / x}.
 *   @traced_from{HLRQ_LIBM_MODF_MODF_02, HLRQ_LIBM_MODF_MODF_03}
 * - @llrid{LLRQ_LIBM_MODF_MODF_05}: If @p jj0, the exponent of @p x without its
 *   bias, is greater than 51 and is not @p{0x400}, @p modf() shall store
 *   @p{x * one} at @p iptr and return 0 with the sign of @p x.
 *   @traced_from{HLRQ_LIBM_MODF_MODF_01}
 * - @llrid{LLRQ_LIBM_MODF_MODF_06}: If @p jj0, the exponent of @p x without its
 *   bias, is at least 20 and not greater than 51 and @p{(i1 & i)} is 0, with
 *   @p i1 the low word of @p x and @p i @p{((uint32_t)(0xffffffff)) >> (jj0 -
 *   20)} (@p x is an integer), @p modf() shall store @p x at @p iptr and return
 *   0 with the sign of @p x.
 *   @traced_from{HLRQ_LIBM_MODF_MODF_01}
 * - @llrid{LLRQ_LIBM_MODF_MODF_07}: If @p jj0, the exponent of @p x without its
 *   bias, is at least 20 and not greater than 51 and @p{(i1 & i)} is not 0,
 *   @p modf() shall store at @p iptr the double of high word @p i0, the high
 *   word of @p x, and low word @p{i1 & (~i)}, and return @p x minus it.
 *   @traced_from{HLRQ_LIBM_MODF_MODF_01}
 *
 * @design
 * 1. Use the macro @p EXTRACT_WORDS() with the arguments @p i0, @p i1 and @p x.
 *    @llrref{LLRQ_LIBM_MODF_MODF_01}, @llrref{LLRQ_LIBM_MODF_MODF_02},
 *    @llrref{LLRQ_LIBM_MODF_MODF_03}, @llrref{LLRQ_LIBM_MODF_MODF_04},
 *    @llrref{LLRQ_LIBM_MODF_MODF_05}, @llrref{LLRQ_LIBM_MODF_MODF_06},
 *    @llrref{LLRQ_LIBM_MODF_MODF_07}
 * 2. Set @p jj0 to @p{(((uint32_t)i0 >> 20) & 0x7ff) - 0x3ff}.
 *    @llrref{LLRQ_LIBM_MODF_MODF_01}, @llrref{LLRQ_LIBM_MODF_MODF_02},
 *    @llrref{LLRQ_LIBM_MODF_MODF_03}, @llrref{LLRQ_LIBM_MODF_MODF_04},
 *    @llrref{LLRQ_LIBM_MODF_MODF_05}, @llrref{LLRQ_LIBM_MODF_MODF_06},
 *    @llrref{LLRQ_LIBM_MODF_MODF_07}
 * 3. If @p jj0 is less than @p 20: @llrref{LLRQ_LIBM_MODF_MODF_01},
 *    @llrref{LLRQ_LIBM_MODF_MODF_02}, @llrref{LLRQ_LIBM_MODF_MODF_03}
 *    1. If @p jj0 is less than @p 0: @llrref{LLRQ_LIBM_MODF_MODF_01}
 *       1. Use the macro @p INSERT_WORDS() with the arguments @p{*iptr},
 *          @p{i0 & 0x80000000} and @p 0.
 *       2. Return @p x.
 *    2. Otherwise: @llrref{LLRQ_LIBM_MODF_MODF_02},
 *       @llrref{LLRQ_LIBM_MODF_MODF_03}
 *       1. Set @p i to @p{(0x000fffff) >> jj0}.
 *       2. If @p{((i0 & i) | i1)} is equal to @p 0:
 *          @llrref{LLRQ_LIBM_MODF_MODF_02}
 *          1. Set @p{*iptr} to @p x.
 *          2. Use the macro @p GET_HIGH_WORD() with the arguments @p high and
 *             @p x.
 *          3. Use the macro @p INSERT_WORDS() with the arguments @p x,
 *             @p{high & 0x80000000} and @p 0.
 *          4. Return @p x.
 *       3. Otherwise: @llrref{LLRQ_LIBM_MODF_MODF_03}
 *          1. Use the macro @p INSERT_WORDS() with the arguments @p{*iptr},
 *             @p{i0 & (~i)} and @p 0.
 *          2. Return @p{x - *iptr}.
 * 4. Otherwise, if @p jj0 is greater than @p 51:
 *    @llrref{LLRQ_LIBM_MODF_MODF_04}, @llrref{LLRQ_LIBM_MODF_MODF_05}
 *    1. If @p jj0 is equal to @p{0x400}: @llrref{LLRQ_LIBM_MODF_MODF_04}
 *       1. Set @p{*iptr} to @p x.
 *       2. Return @p{0.0 / x}.
 *    2. Set @p{*iptr} to @p{x * one}. @llrref{LLRQ_LIBM_MODF_MODF_05}
 *    3. Use the macro @p GET_HIGH_WORD() with the arguments @p high and @p x.
 *       @llrref{LLRQ_LIBM_MODF_MODF_05}
 *    4. Use the macro @p INSERT_WORDS() with the arguments @p x,
 *       @p{high & 0x80000000} and @p 0. @llrref{LLRQ_LIBM_MODF_MODF_05}
 *    5. Return @p x. @llrref{LLRQ_LIBM_MODF_MODF_05}
 * 5. Otherwise: @llrref{LLRQ_LIBM_MODF_MODF_06},
 *    @llrref{LLRQ_LIBM_MODF_MODF_07}
 *    1. Set @p i to @p{((uint32_t)(0xffffffff)) >> (jj0 - 20)}.
 *    2. If @p{(i1 & i)} is equal to @p 0: @llrref{LLRQ_LIBM_MODF_MODF_06}
 *       1. Set @p{*iptr} to @p x.
 *       2. Use the macro @p GET_HIGH_WORD() with the arguments @p high and
 *          @p x.
 *       3. Use the macro @p INSERT_WORDS() with the arguments @p x,
 *          @p{high & 0x80000000} and @p 0.
 *       4. Return @p x.
 *    3. Otherwise: @llrref{LLRQ_LIBM_MODF_MODF_07}
 *       1. Use the macro @p INSERT_WORDS() with the arguments @p{*iptr}, @p i0
 *          and @p{i1 & (~i)}.
 *       2. Return @p{x - *iptr}.
 *
 * @calls
 * None.
 */
double
modf(double x, double *iptr)
{
	int32_t i0,i1,jj0;
	uint32_t i;
	EXTRACT_WORDS(i0,i1,x);
	jj0 = (((uint32_t)i0 >> 20) & 0x7ff) - 0x3ff;	/* exponent of x */
	if(jj0 < 20) {			/* integer part in high x */
	    if(jj0 < 0) {			/* |x|<1 */
	        INSERT_WORDS(*iptr,i0 & 0x80000000,0);	/* *iptr = +-0 */
		return x;
	    } else {
		i = (0x000fffff) >> jj0;
		if(((i0 & i) | i1) == 0) {		/* x is integral */
		    uint32_t high;
		    *iptr = x;
		    GET_HIGH_WORD(high,x);
		    INSERT_WORDS(x,high & 0x80000000,0);	/* return +-0 */
		    return x;
		} else {
		    INSERT_WORDS(*iptr,i0 & (~i),0);
		    return x - *iptr;
		}
	    }
	} else if (jj0 > 51) {		/* no fraction part */
	    uint32_t high;
	    if (jj0 == 0x400) {		/* inf/NaN */
		*iptr = x;
		return 0.0 / x;
	    }
	    *iptr = x * one;
	    GET_HIGH_WORD(high,x);
	    INSERT_WORDS(x,high & 0x80000000,0);	/* return +-0 */
	    return x;
	} else {			/* fraction part in low x */
	    i = ((uint32_t)(0xffffffff)) >> (jj0 - 20);
	    if((i1 & i) == 0) { 		/* x is integral */
	        uint32_t high;
		*iptr = x;
		GET_HIGH_WORD(high,x);
		INSERT_WORDS(x,high & 0x80000000,0);	/* return +-0 */
		return x;
	    } else {
	        INSERT_WORDS(*iptr,i0,i1 & (~i));
		return x - *iptr;
	    }
	}
}
