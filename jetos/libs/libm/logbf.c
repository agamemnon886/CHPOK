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
 * Modified by Kirill Brazhnikov, 2026-12-17: logbf() of a subnormal x is its
 * exponent as if it were normalised, as in FreeBSD's lib/msun/src/s_logbf.c
 * (main, 2813ca7d2514) (it was -126); high and low level requirements of
 * logbf().
 * Modified by Kirill Brazhnikov, 2026-12-24: one space on each side of the
 * binary operators, also in the code that the comments quote; the bodies of if,
 * else and loops are in braces.
 * Modified by Kirill Brazhnikov, 2026-12-27: the comments use the present names
 * of the libraries.
 * The modifications are distributed under the POK licence
 * (BSD-2-Clause, see POK-LICENSE).
 */

/* s_logbf.c -- float version of s_logb.c.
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
 * logbf() of libm (fdlibm, from Sun Microsystems).
 */

#include <math.h>
#include "math_private.h"

static const float
two25 = 3.355443200e+07;		/* 0x4c000000 */

/**
 * @funcname logbf
 *
 * @description
 * Computes the binary exponent of x, as a floating value, in float (C
 * standard).
 *
 * @params
 * @table
 * @row{x, float, [in] The argument.}
 * @endtable
 *
 * @return The exponent of @p x, as a float.
 *
 * @globals
 * @table
 * @row{two25, const float, 2 raised to the power 25, which makes a subnormal x
 *   normal}
 * @endtable
 *
 * @locals
 * @table
 * @row{ix, int32_t, The bits of x}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBM_LOGBF_LOGBF_01}: If @p x is finite and not zero,
 *   @p logbf() shall return the exponent of @p x, the largest integer not
 *   greater than the base-2 logarithm of the magnitude of @p x, a subnormal
 *   @p x taken as if it were normalised.
 *   @traced_from{SRQ_LIBM_EXP_011}
 *   @traces_to{LLRQ_LIBM_LOGBF_LOGBF_03, LLRQ_LIBM_LOGBF_LOGBF_04}
 * - @hlrid{HLRQ_LIBM_LOGBF_LOGBF_02}: If @p x is +0 or -0, @p logbf() shall
 *   return @p{-HUGE_VALF} and raise @p{FE_DIVBYZERO}.
 *   @traced_from{SRQ_LIBM_EXP_011}
 *   @traces_to{LLRQ_LIBM_LOGBF_LOGBF_01}
 * - @hlrid{HLRQ_LIBM_LOGBF_LOGBF_03}: If @p x is an infinity, @p logbf() shall
 *   return +infinity.
 *   @traced_from{SRQ_LIBM_EXP_011}
 *   @traces_to{LLRQ_LIBM_LOGBF_LOGBF_02}
 * - @hlrid{HLRQ_LIBM_LOGBF_LOGBF_04}: If @p x is a NaN, @p logbf() shall return
 *   a NaN.
 *   @traced_from{SRQ_LIBM_EXP_011}
 *   @traces_to{LLRQ_LIBM_LOGBF_LOGBF_02}
 *
 * @llr
 * - @llrid{LLRQ_LIBM_LOGBF_LOGBF_01}: If @p ix, the bits of @p x without its
 *   sign bit, is 0 (@p x is +0 or -0), @p logbf() shall call @p fabsf() once
 *   with @p x and return @p{(float)-1.0} divided by the result.
 *   @traced_from{HLRQ_LIBM_LOGBF_LOGBF_02}
 * - @llrid{LLRQ_LIBM_LOGBF_LOGBF_02}: If @p ix, the bits of @p x without its
 *   sign bit, is at least @p{0x7f800000} (@p x is an infinity or a NaN),
 *   @p logbf() shall return @p{x * x}.
 *   @traced_from{HLRQ_LIBM_LOGBF_LOGBF_03, HLRQ_LIBM_LOGBF_LOGBF_04}
 * - @llrid{LLRQ_LIBM_LOGBF_LOGBF_03}: If @p ix, the bits of @p x without its
 *   sign bit, is not 0 and less than @p{0x00800000} (@p x is subnormal),
 *   @p logbf() shall return @p{(ix >> 23) - 127 - 25} converted to a float,
 *   with @p ix the bits of @p{x * two25} without its sign bit.
 *   @traced_from{HLRQ_LIBM_LOGBF_LOGBF_01}
 * - @llrid{LLRQ_LIBM_LOGBF_LOGBF_04}: If @p ix, the bits of @p x without its
 *   sign bit, is at least @p{0x00800000} and less than @p{0x7f800000},
 *   @p logbf() shall return @p{(ix >> 23) - 127} converted to a float.
 *   @traced_from{HLRQ_LIBM_LOGBF_LOGBF_01}
 *
 * @design
 * 1. Use the macro @p GET_FLOAT_WORD() with the arguments @p ix and @p x.
 *    @llrref{LLRQ_LIBM_LOGBF_LOGBF_01}, @llrref{LLRQ_LIBM_LOGBF_LOGBF_02},
 *    @llrref{LLRQ_LIBM_LOGBF_LOGBF_03}, @llrref{LLRQ_LIBM_LOGBF_LOGBF_04}
 * 2. Keep only the bits @p{0x7fffffff} of @p ix.
 *    @llrref{LLRQ_LIBM_LOGBF_LOGBF_01}, @llrref{LLRQ_LIBM_LOGBF_LOGBF_02},
 *    @llrref{LLRQ_LIBM_LOGBF_LOGBF_03}, @llrref{LLRQ_LIBM_LOGBF_LOGBF_04}
 * 3. If @p ix is equal to @p 0: @llrref{LLRQ_LIBM_LOGBF_LOGBF_01}
 *    1. Return @p{(float)-1.0 / fabsf(x)}.
 * 4. If @p ix is greater than or equal to @p{0x7f800000}:
 *    @llrref{LLRQ_LIBM_LOGBF_LOGBF_02}
 *    1. Return @p{x * x}.
 * 5. If @p ix is less than @p{0x00800000}: @llrref{LLRQ_LIBM_LOGBF_LOGBF_03}
 *    1. Multiply @p x by @p two25.
 *    2. Use the macro @p GET_FLOAT_WORD() with the arguments @p ix and @p x.
 *    3. Keep only the bits @p{0x7fffffff} of @p ix.
 *    4. Return @p{(float) ((ix >> 23) - 127 - 25)}.
 * 6. Otherwise: @llrref{LLRQ_LIBM_LOGBF_LOGBF_04}
 *    1. Return @p{(float) ((ix >> 23) - 127)}.
 *
 * @calls
 * - fabsf()
 */
float
logbf(float x)
{
	int32_t ix;
	GET_FLOAT_WORD(ix,x);
	ix &= 0x7fffffff;			/* high |x| */
	if(ix == 0) {
		return (float)-1.0 / fabsf(x);
	}
	if(ix >= 0x7f800000) {
		return x * x;
	}
	if(ix < 0x00800000) {
		x *= two25;		 /* convert subnormal x to normal */
		GET_FLOAT_WORD(ix,x);
		ix &= 0x7fffffff;
		return (float) ((ix >> 23) - 127 - 25);
	} else {
		return (float) ((ix >> 23) - 127);
	}
}
