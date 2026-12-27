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
 * Modified by Kirill Brazhnikov, 2026-12-17: logb() of a subnormal x is its
 * exponent as if it were normalised, as in FreeBSD's lib/msun/src/s_logb.c
 * (main, 2813ca7d2514) (it was -1022); high and low level requirements of
 * logb().
 * Modified by Kirill Brazhnikov, 2026-12-24: one space on each side of the
 * binary operators, also in the code that the comments quote; the bodies of if,
 * else and loops are in braces.
 * Modified by Kirill Brazhnikov, 2026-12-27: the comments use the present names
 * of the libraries.
 * The modifications are distributed under the POK licence
 * (BSD-2-Clause, see POK-LICENSE).
 */

/* @(#)s_logb.c 5.1 93/09/24 */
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
 * logb() of libm (fdlibm, from Sun Microsystems).
 */

/*
 * double logb(x)
 * IEEE 754 logb. Included to pass IEEE test suite. Not recommend.
 * Use ilogb instead.
 */

#include <math.h>
#include "math_private.h"

static const double
two54 = 1.80143985094819840000e+16;	/* 43500000 00000000 */

/**
 * @funcname logb
 *
 * @description
 * Computes the binary exponent of x, as a floating value (C standard).
 *
 * @params
 * @table
 * @row{x, double, [in] The argument.}
 * @endtable
 *
 * @return The exponent of @p x, as a double.
 *
 * @globals
 * @table
 * @row{two54, const double, 2 raised to the power 54, which makes a subnormal x
 *   normal}
 * @endtable
 *
 * @locals
 * @table
 * @row{ix, int32_t, The high word of x}
 * @row{lx, int32_t, The low word of x}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBM_LOGB_LOGB_01}: If @p x is finite and not zero, @p logb()
 *   shall return the exponent of @p x, the largest integer not greater than the
 *   base-2 logarithm of the magnitude of @p x, a subnormal @p x taken as if it
 *   were normalised.
 *   @traced_from{SRQ_LIBM_EXP_011}
 *   @traces_to{LLRQ_LIBM_LOGB_LOGB_03, LLRQ_LIBM_LOGB_LOGB_04}
 * - @hlrid{HLRQ_LIBM_LOGB_LOGB_02}: If @p x is +0 or -0, @p logb() shall return
 *   @p{-HUGE_VAL} and raise @p{FE_DIVBYZERO}.
 *   @traced_from{SRQ_LIBM_EXP_011}
 *   @traces_to{LLRQ_LIBM_LOGB_LOGB_01}
 * - @hlrid{HLRQ_LIBM_LOGB_LOGB_03}: If @p x is an infinity, @p logb() shall
 *   return +infinity.
 *   @traced_from{SRQ_LIBM_EXP_011}
 *   @traces_to{LLRQ_LIBM_LOGB_LOGB_02}
 * - @hlrid{HLRQ_LIBM_LOGB_LOGB_04}: If @p x is a NaN, @p logb() shall return a
 *   NaN.
 *   @traced_from{SRQ_LIBM_EXP_011}
 *   @traces_to{LLRQ_LIBM_LOGB_LOGB_02}
 *
 * @llr
 * - @llrid{LLRQ_LIBM_LOGB_LOGB_01}: If @p{(ix | lx)}, with @p ix, the high word
 *   of @p x without its sign bit, and @p lx its low word, is 0 (@p x is +0 or
 *   -0), @p logb() shall call @p fabs() once with @p x and return @p{-1.0}
 *   divided by the result.
 *   @traced_from{HLRQ_LIBM_LOGB_LOGB_02}
 * - @llrid{LLRQ_LIBM_LOGB_LOGB_02}: If @p ix, the high word of @p x without its
 *   sign bit, is at least @p{0x7ff00000} (@p x is an infinity or a NaN),
 *   @p logb() shall return @p{x * x}.
 *   @traced_from{HLRQ_LIBM_LOGB_LOGB_03, HLRQ_LIBM_LOGB_LOGB_04}
 * - @llrid{LLRQ_LIBM_LOGB_LOGB_03}: If @p ix, the high word of @p x without its
 *   sign bit, is less than @p{0x00100000} and @p{(ix | lx)} is not 0 (@p x is
 *   subnormal), @p logb() shall return @p{(ix >> 20) - 1023 - 54} converted to
 *   a double, with @p ix the high word of @p{x * two54} without its sign bit.
 *   @traced_from{HLRQ_LIBM_LOGB_LOGB_01}
 * - @llrid{LLRQ_LIBM_LOGB_LOGB_04}: If @p ix, the high word of @p x without its
 *   sign bit, is at least @p{0x00100000} and less than @p{0x7ff00000},
 *   @p logb() shall return @p{(ix >> 20) - 1023} converted to a double.
 *   @traced_from{HLRQ_LIBM_LOGB_LOGB_01}
 *
 * @design
 * 1. Use the macro @p EXTRACT_WORDS() with the arguments @p ix, @p lx and @p x.
 *    @llrref{LLRQ_LIBM_LOGB_LOGB_01}, @llrref{LLRQ_LIBM_LOGB_LOGB_02},
 *    @llrref{LLRQ_LIBM_LOGB_LOGB_03}, @llrref{LLRQ_LIBM_LOGB_LOGB_04}
 * 2. Keep only the bits @p{0x7fffffff} of @p ix.
 *    @llrref{LLRQ_LIBM_LOGB_LOGB_01}, @llrref{LLRQ_LIBM_LOGB_LOGB_02},
 *    @llrref{LLRQ_LIBM_LOGB_LOGB_03}, @llrref{LLRQ_LIBM_LOGB_LOGB_04}
 * 3. If @p{(ix | lx)} is equal to @p 0: @llrref{LLRQ_LIBM_LOGB_LOGB_01}
 *    1. Return @p{-1.0 / fabs(x)}.
 * 4. If @p ix is greater than or equal to @p{0x7ff00000}:
 *    @llrref{LLRQ_LIBM_LOGB_LOGB_02}
 *    1. Return @p{x * x}.
 * 5. If @p ix is less than @p{0x00100000}: @llrref{LLRQ_LIBM_LOGB_LOGB_03}
 *    1. Multiply @p x by @p two54.
 *    2. Use the macro @p GET_HIGH_WORD() with the arguments @p ix and @p x.
 *    3. Keep only the bits @p{0x7fffffff} of @p ix.
 *    4. Return @p{(double) ((ix >> 20) - 1023 - 54)}.
 * 6. Otherwise: @llrref{LLRQ_LIBM_LOGB_LOGB_04}
 *    1. Return @p{(double) ((ix >> 20) - 1023)}.
 *
 * @calls
 * - fabs()
 */
double
logb(double x)
{
	int32_t lx,ix;
	EXTRACT_WORDS(ix,lx,x);
	ix &= 0x7fffffff;			/* high |x| */
	if((ix | lx) == 0) {
		return -1.0 / fabs(x);
	}
	if(ix >= 0x7ff00000) {
		return x * x;
	}
	if(ix < 0x00100000) {
		x *= two54;		 /* convert subnormal x to normal */
		GET_HIGH_WORD(ix,x);
		ix &= 0x7fffffff;
		return (double) ((ix >> 20) - 1023 - 54);
	} else {
		return (double) ((ix >> 20) - 1023);
	}
}
