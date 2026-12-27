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
 * powf().
 * Modified by Kirill Brazhnikov, 2026-12-24: one space on each side of the
 * binary operators; the bodies of if, else and loops are in braces.
 * Modified by Kirill Brazhnikov, 2026-12-27: the comments use the present names
 * of the libraries.
 * The modifications are distributed under the POK licence
 * (BSD-2-Clause, see POK-LICENSE).
 */

/* w_powf.c -- float version of w_pow.c.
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
 * powf() of libm (fdlibm, from Sun Microsystems).
 */

/*
 * wrapper powf(x,y) return x**y
 */

#include <math.h>
#include "math_private.h"


/**
 * @funcname powf
 *
 * @description
 * Computes x raised to the power y, in float (C standard): the wrapper of
 * @p{__ieee754_powf()}.
 *
 * @params
 * @table
 * @row{x, float, [in] The argument.}
 * @row{y, float, [in] The second argument.}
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
 * - @hlrid{HLRQ_LIBM_POWF_POWF_01}: If @p x and @p y are finite, @p x is
 *   positive, or negative with @p y an integer, and the magnitude of @p x
 *   raised to the power @p y is not greater than the largest finite float,
 *   @p powf() shall return @p x raised to the power @p y within 2 ulp of the
 *   exact value when the rounding direction is to nearest.
 *   @traced_from{SRQ_LIBM_POW_004, SRQ_LIBM_GEN_007}
 *   @traces_to{LLRQ_LIBM_POWF_POWF_01}
 * - @hlrid{HLRQ_LIBM_POWF_POWF_02}: If @p y is +0 or -0, @p powf() shall return
 *   1, also if @p x is a NaN.
 *   @traced_from{SRQ_LIBM_POW_004}
 *   @traces_to{LLRQ_LIBM_POWF_POWF_01}
 * - @hlrid{HLRQ_LIBM_POWF_POWF_03}: If @p x is +1, @p powf() shall return 1,
 *   also if @p y is a NaN.
 *   @traced_from{SRQ_LIBM_POW_004}
 *   @traces_to{LLRQ_LIBM_POWF_POWF_01}
 * - @hlrid{HLRQ_LIBM_POWF_POWF_04}: If @p x or @p y is a NaN, @p x is not +1
 *   and @p y is not zero, @p powf() shall return a NaN.
 *   @traced_from{SRQ_LIBM_POW_004}
 *   @traces_to{LLRQ_LIBM_POWF_POWF_01}
 * - @hlrid{HLRQ_LIBM_POWF_POWF_05}: If @p x is finite and negative and @p y is
 *   finite and not an integer, @p powf() shall return a NaN and raise
 *   @p{FE_INVALID}.
 *   @traced_from{SRQ_LIBM_POW_004}
 *   @traces_to{LLRQ_LIBM_POWF_POWF_01}
 * - @hlrid{HLRQ_LIBM_POWF_POWF_06}: If @p x is +0 or -0 and @p y is a negative
 *   odd integer, @p powf() shall return @p{HUGE_VALF} with the sign of @p x and
 *   raise @p{FE_DIVBYZERO}.
 *   @traced_from{SRQ_LIBM_POW_004}
 *   @traces_to{LLRQ_LIBM_POWF_POWF_01}
 * - @hlrid{HLRQ_LIBM_POWF_POWF_07}: If @p x is +0 or -0 and @p y is finite,
 *   negative and not an odd integer, @p powf() shall return @p{HUGE_VALF} and
 *   raise @p{FE_DIVBYZERO}.
 *   @traced_from{SRQ_LIBM_POW_004}
 *   @traces_to{LLRQ_LIBM_POWF_POWF_01}
 * - @hlrid{HLRQ_LIBM_POWF_POWF_08}: If @p x is +0 or -0 and @p y is -infinity,
 *   @p powf() shall return +infinity.
 *   @traced_from{SRQ_LIBM_POW_004}
 *   @traces_to{LLRQ_LIBM_POWF_POWF_01}
 * - @hlrid{HLRQ_LIBM_POWF_POWF_09}: If @p x is +0 or -0 and @p y is a positive
 *   odd integer, @p powf() shall return @p x.
 *   @traced_from{SRQ_LIBM_POW_004}
 *   @traces_to{LLRQ_LIBM_POWF_POWF_01}
 * - @hlrid{HLRQ_LIBM_POWF_POWF_10}: If @p x is +0 or -0 and @p y is positive
 *   and not an odd integer, +infinity included, @p powf() shall return +0.
 *   @traced_from{SRQ_LIBM_POW_004}
 *   @traces_to{LLRQ_LIBM_POWF_POWF_01}
 * - @hlrid{HLRQ_LIBM_POWF_POWF_11}: If @p x is -1 and @p y is an infinity,
 *   @p powf() shall return 1.
 *   @traced_from{SRQ_LIBM_POW_004}
 *   @traces_to{LLRQ_LIBM_POWF_POWF_01}
 * - @hlrid{HLRQ_LIBM_POWF_POWF_12}: If the magnitude of @p x is less than 1 and
 *   @p y is -infinity, @p powf() shall return +infinity.
 *   @traced_from{SRQ_LIBM_POW_004}
 *   @traces_to{LLRQ_LIBM_POWF_POWF_01}
 * - @hlrid{HLRQ_LIBM_POWF_POWF_13}: If the magnitude of @p x is greater than 1
 *   and @p y is -infinity, @p powf() shall return +0.
 *   @traced_from{SRQ_LIBM_POW_004}
 *   @traces_to{LLRQ_LIBM_POWF_POWF_01}
 * - @hlrid{HLRQ_LIBM_POWF_POWF_14}: If the magnitude of @p x is less than 1 and
 *   @p y is +infinity, @p powf() shall return +0.
 *   @traced_from{SRQ_LIBM_POW_004}
 *   @traces_to{LLRQ_LIBM_POWF_POWF_01}
 * - @hlrid{HLRQ_LIBM_POWF_POWF_15}: If the magnitude of @p x is greater than 1
 *   and @p y is +infinity, @p powf() shall return +infinity.
 *   @traced_from{SRQ_LIBM_POW_004}
 *   @traces_to{LLRQ_LIBM_POWF_POWF_01}
 * - @hlrid{HLRQ_LIBM_POWF_POWF_16}: If @p x is an infinity and @p y is a
 *   negative odd integer, @p powf() shall return 0 with the sign of @p x.
 *   @traced_from{SRQ_LIBM_POW_004}
 *   @traces_to{LLRQ_LIBM_POWF_POWF_01}
 * - @hlrid{HLRQ_LIBM_POWF_POWF_17}: If @p x is an infinity and @p y is negative
 *   and not an odd integer, -infinity included, @p powf() shall return +0.
 *   @traced_from{SRQ_LIBM_POW_004}
 *   @traces_to{LLRQ_LIBM_POWF_POWF_01}
 * - @hlrid{HLRQ_LIBM_POWF_POWF_18}: If @p x is an infinity and @p y is a
 *   positive odd integer, @p powf() shall return @p x.
 *   @traced_from{SRQ_LIBM_POW_004}
 *   @traces_to{LLRQ_LIBM_POWF_POWF_01}
 * - @hlrid{HLRQ_LIBM_POWF_POWF_19}: If @p x is an infinity and @p y is positive
 *   and not an odd integer, +infinity included, @p powf() shall return
 *   +infinity.
 *   @traced_from{SRQ_LIBM_POW_004}
 *   @traces_to{LLRQ_LIBM_POWF_POWF_01}
 * - @hlrid{HLRQ_LIBM_POWF_POWF_20}: If @p x and @p y are finite and the
 *   magnitude of @p x raised to the power @p y is greater than the largest
 *   finite float, @p powf() shall return @p{HUGE_VALF} with the sign of @p x
 *   raised to the power @p y and raise @p{FE_OVERFLOW}, when the rounding
 *   direction is to nearest.
 *   @traced_from{SRQ_LIBM_POW_004}
 *   @traces_to{LLRQ_LIBM_POWF_POWF_01}
 *
 * @llr
 * - @llrid{LLRQ_LIBM_POWF_POWF_01}: @p powf() shall call @p{__ieee754_powf()}
 *   once with @p x and @p y, and return its result.
 *   @traced_from{HLRQ_LIBM_POWF_POWF_01, HLRQ_LIBM_POWF_POWF_02,
 *     HLRQ_LIBM_POWF_POWF_03, HLRQ_LIBM_POWF_POWF_04, HLRQ_LIBM_POWF_POWF_05,
 *     HLRQ_LIBM_POWF_POWF_06, HLRQ_LIBM_POWF_POWF_07, HLRQ_LIBM_POWF_POWF_08,
 *     HLRQ_LIBM_POWF_POWF_09, HLRQ_LIBM_POWF_POWF_10, HLRQ_LIBM_POWF_POWF_11,
 *     HLRQ_LIBM_POWF_POWF_12, HLRQ_LIBM_POWF_POWF_13, HLRQ_LIBM_POWF_POWF_14,
 *     HLRQ_LIBM_POWF_POWF_15, HLRQ_LIBM_POWF_POWF_16, HLRQ_LIBM_POWF_POWF_17,
 *     HLRQ_LIBM_POWF_POWF_18, HLRQ_LIBM_POWF_POWF_19, HLRQ_LIBM_POWF_POWF_20}
 *
 * @design
 * 1. Call @p{__ieee754_powf()} with the arguments @p x and @p y, and return its
 *    result. @llrref{LLRQ_LIBM_POWF_POWF_01}
 *
 * @calls
 * - `__ieee754_powf()`
 */
float
powf(float x, float y)	/* wrapper powf */
{
#ifdef _IEEE_LIBM
	return  __ieee754_powf(x,y);
#else
	float z;
	z = __ieee754_powf(x,y);
	if(_LIB_VERSION == _IEEE_ || isnanf(y)) {
	    return z;
	}
	if(isnanf(x)) {
	    if(y == (float)0.0) {
	        /* powf(NaN,0.0) */
	        return (float)__kernel_standard((double)x,(double)y,142);
	    } else {
		return z;
	    }
	}
	if(x == (float)0.0){
	    if(y == (float)0.0) {
	        /* powf(0.0,0.0) */
	        return (float)__kernel_standard((double)x,(double)y,120);
	    }
	    if(finitef(y) && y < (float)0.0) {
	        /* powf(0.0,negative) */
	        return (float)__kernel_standard((double)x,(double)y,123);
	    }
	    return z;
	}
	if(!finitef(z)) {
	    if(finitef(x) && finitef(y)) {
	        if(isnanf(z)) {
		    /* powf neg**non-int */
	            return (float)__kernel_standard((double)x,(double)y,124);
		} else {
		    /* powf overflow */
	            return (float)__kernel_standard((double)x,(double)y,121);
		}
	    }
	}
	if(z == (float)0.0 && finitef(x) && finitef(y)) {
	    /* powf underflow */
	    return (float)__kernel_standard((double)x,(double)y,122);
	}
	return z;
#endif
}
