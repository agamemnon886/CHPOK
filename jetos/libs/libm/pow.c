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
 * Modified by Kirill Brazhnikov, 2026-12-05: the Doxygen comments are written
 * with the commands of misc/docs/Doxyfile.common (README.md, "Commands"):
 * code as @p, the tables as @table and @row (@params_macro and @d for
 * macros), the trace lists as @traced_from and @traces_to, the names in
 * @funcname, @typename, @macroname and @calls without backticks.
 * Modified by Kirill Brazhnikov, 2026-12-06: <math.h> replaces <libm.h>; the
 * code is no longer under POK_NEEDS_LIBMATH, which is always defined (the
 * library is always built).
 * Modified by Kirill Brazhnikov, 2026-12-17: high and low level requirements of
 * pow().
 * Modified by Kirill Brazhnikov, 2026-12-24: one space on each side of the
 * binary operators; the bodies of if, else and loops are in braces.
 * Modified by Kirill Brazhnikov, 2026-12-27: the comments use the present names
 * of the libraries.
 * The modifications are distributed under the POK licence
 * (BSD-2-Clause, see POK-LICENSE).
 */



/* @(#)w_pow.c 5.2 93/10/01 */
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
 * pow() of libm (fdlibm, from Sun Microsystems).
 */


/*
 * wrapper pow(x,y) return x**y
 */

#include <math.h>
#include "math_private.h"


/**
 * @funcname pow
 *
 * @description
 * Computes x raised to the power y (C standard): the wrapper of
 * @p{__ieee754_pow()}.
 *
 * @params
 * @table
 * @row{x, double, [in] The argument.}
 * @row{y, double, [in] The second argument.}
 * @endtable
 *
 * @return The result.
 *
 * @globals
 * None.
 *
 * @locals
 * None.
 *
 * @hlr
 * - @hlrid{HLRQ_LIBM_POW_POW_01}: If @p x and @p y are finite, @p x is
 *   positive, or negative with @p y an integer, and the magnitude of @p x
 *   raised to the power @p y is not greater than the largest finite double,
 *   @p pow() shall return @p x raised to the power @p y within 2 ulp of the
 *   exact value when the rounding direction is to nearest.
 *   @traced_from{SRQ_LIBM_POW_004, SRQ_LIBM_GEN_007}
 *   @traces_to{LLRQ_LIBM_POW_POW_01}
 * - @hlrid{HLRQ_LIBM_POW_POW_02}: If @p y is +0 or -0, @p pow() shall return 1,
 *   also if @p x is a NaN.
 *   @traced_from{SRQ_LIBM_POW_004}
 *   @traces_to{LLRQ_LIBM_POW_POW_01}
 * - @hlrid{HLRQ_LIBM_POW_POW_03}: If @p x is +1, @p pow() shall return 1, also
 *   if @p y is a NaN.
 *   @traced_from{SRQ_LIBM_POW_004}
 *   @traces_to{LLRQ_LIBM_POW_POW_01}
 * - @hlrid{HLRQ_LIBM_POW_POW_04}: If @p x or @p y is a NaN, @p x is not +1 and
 *   @p y is not zero, @p pow() shall return a NaN.
 *   @traced_from{SRQ_LIBM_POW_004}
 *   @traces_to{LLRQ_LIBM_POW_POW_01}
 * - @hlrid{HLRQ_LIBM_POW_POW_05}: If @p x is finite and negative and @p y is
 *   finite and not an integer, @p pow() shall return a NaN and raise
 *   @p{FE_INVALID}.
 *   @traced_from{SRQ_LIBM_POW_004}
 *   @traces_to{LLRQ_LIBM_POW_POW_01}
 * - @hlrid{HLRQ_LIBM_POW_POW_06}: If @p x is +0 or -0 and @p y is a negative
 *   odd integer, @p pow() shall return @p{HUGE_VAL} with the sign of @p x and
 *   raise @p{FE_DIVBYZERO}.
 *   @traced_from{SRQ_LIBM_POW_004}
 *   @traces_to{LLRQ_LIBM_POW_POW_01}
 * - @hlrid{HLRQ_LIBM_POW_POW_07}: If @p x is +0 or -0 and @p y is finite,
 *   negative and not an odd integer, @p pow() shall return @p{HUGE_VAL} and
 *   raise @p{FE_DIVBYZERO}.
 *   @traced_from{SRQ_LIBM_POW_004}
 *   @traces_to{LLRQ_LIBM_POW_POW_01}
 * - @hlrid{HLRQ_LIBM_POW_POW_08}: If @p x is +0 or -0 and @p y is -infinity,
 *   @p pow() shall return +infinity.
 *   @traced_from{SRQ_LIBM_POW_004}
 *   @traces_to{LLRQ_LIBM_POW_POW_01}
 * - @hlrid{HLRQ_LIBM_POW_POW_09}: If @p x is +0 or -0 and @p y is a positive
 *   odd integer, @p pow() shall return @p x.
 *   @traced_from{SRQ_LIBM_POW_004}
 *   @traces_to{LLRQ_LIBM_POW_POW_01}
 * - @hlrid{HLRQ_LIBM_POW_POW_10}: If @p x is +0 or -0 and @p y is positive and
 *   not an odd integer, +infinity included, @p pow() shall return +0.
 *   @traced_from{SRQ_LIBM_POW_004}
 *   @traces_to{LLRQ_LIBM_POW_POW_01}
 * - @hlrid{HLRQ_LIBM_POW_POW_11}: If @p x is -1 and @p y is an infinity,
 *   @p pow() shall return 1.
 *   @traced_from{SRQ_LIBM_POW_004}
 *   @traces_to{LLRQ_LIBM_POW_POW_01}
 * - @hlrid{HLRQ_LIBM_POW_POW_12}: If the magnitude of @p x is less than 1 and
 *   @p y is -infinity, @p pow() shall return +infinity.
 *   @traced_from{SRQ_LIBM_POW_004}
 *   @traces_to{LLRQ_LIBM_POW_POW_01}
 * - @hlrid{HLRQ_LIBM_POW_POW_13}: If the magnitude of @p x is greater than 1
 *   and @p y is -infinity, @p pow() shall return +0.
 *   @traced_from{SRQ_LIBM_POW_004}
 *   @traces_to{LLRQ_LIBM_POW_POW_01}
 * - @hlrid{HLRQ_LIBM_POW_POW_14}: If the magnitude of @p x is less than 1 and
 *   @p y is +infinity, @p pow() shall return +0.
 *   @traced_from{SRQ_LIBM_POW_004}
 *   @traces_to{LLRQ_LIBM_POW_POW_01}
 * - @hlrid{HLRQ_LIBM_POW_POW_15}: If the magnitude of @p x is greater than 1
 *   and @p y is +infinity, @p pow() shall return +infinity.
 *   @traced_from{SRQ_LIBM_POW_004}
 *   @traces_to{LLRQ_LIBM_POW_POW_01}
 * - @hlrid{HLRQ_LIBM_POW_POW_16}: If @p x is an infinity and @p y is a negative
 *   odd integer, @p pow() shall return 0 with the sign of @p x.
 *   @traced_from{SRQ_LIBM_POW_004}
 *   @traces_to{LLRQ_LIBM_POW_POW_01}
 * - @hlrid{HLRQ_LIBM_POW_POW_17}: If @p x is an infinity and @p y is negative
 *   and not an odd integer, -infinity included, @p pow() shall return +0.
 *   @traced_from{SRQ_LIBM_POW_004}
 *   @traces_to{LLRQ_LIBM_POW_POW_01}
 * - @hlrid{HLRQ_LIBM_POW_POW_18}: If @p x is an infinity and @p y is a positive
 *   odd integer, @p pow() shall return @p x.
 *   @traced_from{SRQ_LIBM_POW_004}
 *   @traces_to{LLRQ_LIBM_POW_POW_01}
 * - @hlrid{HLRQ_LIBM_POW_POW_19}: If @p x is an infinity and @p y is positive
 *   and not an odd integer, +infinity included, @p pow() shall return
 *   +infinity.
 *   @traced_from{SRQ_LIBM_POW_004}
 *   @traces_to{LLRQ_LIBM_POW_POW_01}
 * - @hlrid{HLRQ_LIBM_POW_POW_20}: If @p x and @p y are finite and the magnitude
 *   of @p x raised to the power @p y is greater than the largest finite double,
 *   @p pow() shall return @p{HUGE_VAL} with the sign of @p x raised to the
 *   power @p y and raise @p{FE_OVERFLOW}, when the rounding direction is to
 *   nearest.
 *   @traced_from{SRQ_LIBM_POW_004}
 *   @traces_to{LLRQ_LIBM_POW_POW_01}
 *
 * @llr
 * - @llrid{LLRQ_LIBM_POW_POW_01}: @p pow() shall call @p{__ieee754_pow()} once
 *   with @p x and @p y, and return its result.
 *   @traced_from{HLRQ_LIBM_POW_POW_01, HLRQ_LIBM_POW_POW_02,
 *     HLRQ_LIBM_POW_POW_03, HLRQ_LIBM_POW_POW_04, HLRQ_LIBM_POW_POW_05,
 *     HLRQ_LIBM_POW_POW_06, HLRQ_LIBM_POW_POW_07, HLRQ_LIBM_POW_POW_08,
 *     HLRQ_LIBM_POW_POW_09, HLRQ_LIBM_POW_POW_10, HLRQ_LIBM_POW_POW_11,
 *     HLRQ_LIBM_POW_POW_12, HLRQ_LIBM_POW_POW_13, HLRQ_LIBM_POW_POW_14,
 *     HLRQ_LIBM_POW_POW_15, HLRQ_LIBM_POW_POW_16, HLRQ_LIBM_POW_POW_17,
 *     HLRQ_LIBM_POW_POW_18, HLRQ_LIBM_POW_POW_19, HLRQ_LIBM_POW_POW_20}
 *
 * @design
 * 1. Call @p{__ieee754_pow()} with the arguments @p x and @p y, and return its
 *    result. @llrref{LLRQ_LIBM_POW_POW_01}
 *
 * @calls
 * - `__ieee754_pow()`
 */
double
pow(double x, double y)	/* wrapper pow */
{
#ifdef _IEEE_LIBM
	return  __ieee754_pow(x,y);
#else
	double z;
	z = __ieee754_pow(x,y);
	if(_LIB_VERSION == _IEEE_ || isnan(y)) {
	    return z;
	}
	if(isnan(x)) {
	    if(y == 0.0) {
	        return __kernel_standard(x,y,42); /* pow(NaN,0.0) */
	    } else {
		return z;
	    }
	}
	if(x == 0.0){
	    if(y == 0.0) {
	        return __kernel_standard(x,y,20); /* pow(0.0,0.0) */
	    }
	    if(finite(y) && y < 0.0) {
	        return __kernel_standard(x,y,23); /* pow(0.0,negative) */
	    }
	    return z;
	}
	if(!finite(z)) {
	    if(finite(x) && finite(y)) {
	        if(isnan(z)) {
	            return __kernel_standard(x,y,24); /* pow neg**non-int */
		} else {
	            return __kernel_standard(x,y,21); /* pow overflow */
		}
	    }
	}
	if(z == 0.0 && finite(x) && finite(y)) {
	    return __kernel_standard(x,y,22); /* pow underflow */
	}
	return z;
#endif
}
