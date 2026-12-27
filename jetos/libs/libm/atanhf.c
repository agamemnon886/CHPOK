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
 * Modified by Kirill Brazhnikov, 2026-12-16: high and low level requirements of
 * atanhf().
 * Modified by Kirill Brazhnikov, 2026-12-24: one space on each side of the
 * binary operators; the bodies of if, else and loops are in braces.
 * Modified by Kirill Brazhnikov, 2026-12-27: the comments use the present names
 * of the libraries.
 * The modifications are distributed under the POK licence
 * (BSD-2-Clause, see POK-LICENSE).
 */

/* w_atanhf.c -- float version of w_atanh.c.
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
 * atanhf() of libm (fdlibm, from Sun Microsystems).
 */

/*
 * wrapper atanhf(x)
 */

#include <math.h>
#include "math_private.h"


/**
 * @funcname atanhf
 *
 * @description
 * Computes the inverse hyperbolic tangent of x, in float (C standard): the
 * wrapper of @p{__ieee754_atanhf()}.
 *
 * @params
 * @table
 * @row{x, float, [in] The argument.}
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
 * - @hlrid{HLRQ_LIBM_ATANHF_ATANHF_01}: If the magnitude of @p x is less than
 *   1, @p atanhf() shall return the inverse hyperbolic tangent of @p x, within
 *   2 ulp of the exact value when the rounding direction is to nearest.
 *   @traced_from{SRQ_LIBM_HYP_003, SRQ_LIBM_GEN_007}
 *   @traces_to{LLRQ_LIBM_ATANHF_ATANHF_01}
 * - @hlrid{HLRQ_LIBM_ATANHF_ATANHF_02}: If @p x is +0 or -0, @p atanhf() shall
 *   return @p x.
 *   @traced_from{SRQ_LIBM_HYP_003}
 *   @traces_to{LLRQ_LIBM_ATANHF_ATANHF_01}
 * - @hlrid{HLRQ_LIBM_ATANHF_ATANHF_03}: If @p x is 1 or -1, @p atanhf() shall
 *   return @p{HUGE_VALF} with the sign of @p x and raise @p{FE_DIVBYZERO}.
 *   @traced_from{SRQ_LIBM_HYP_003}
 *   @traces_to{LLRQ_LIBM_ATANHF_ATANHF_01}
 * - @hlrid{HLRQ_LIBM_ATANHF_ATANHF_04}: If @p x is a number of magnitude
 *   greater than 1 or an infinity, @p atanhf() shall return a NaN and raise
 *   @p{FE_INVALID}.
 *   @traced_from{SRQ_LIBM_HYP_003}
 *   @traces_to{LLRQ_LIBM_ATANHF_ATANHF_01}
 * - @hlrid{HLRQ_LIBM_ATANHF_ATANHF_05}: If @p x is a NaN, @p atanhf() shall
 *   return a NaN.
 *   @traced_from{SRQ_LIBM_HYP_003}
 *   @traces_to{LLRQ_LIBM_ATANHF_ATANHF_01}
 *
 * @llr
 * - @llrid{LLRQ_LIBM_ATANHF_ATANHF_01}: @p atanhf() shall call
 *   @p{__ieee754_atanhf()} once with @p x, and return its result.
 *   @traced_from{HLRQ_LIBM_ATANHF_ATANHF_01, HLRQ_LIBM_ATANHF_ATANHF_02,
 *     HLRQ_LIBM_ATANHF_ATANHF_03, HLRQ_LIBM_ATANHF_ATANHF_04,
 *     HLRQ_LIBM_ATANHF_ATANHF_05}
 *
 * @design
 * 1. Call @p{__ieee754_atanhf()} with the argument @p x, and return its result.
 *    @llrref{LLRQ_LIBM_ATANHF_ATANHF_01}
 *
 * @calls
 * - `__ieee754_atanhf()`
 */
float
atanhf(float x)		/* wrapper atanhf */
{
#ifdef _IEEE_LIBM
	return __ieee754_atanhf(x);
#else
	float z,y;
	z = __ieee754_atanhf(x);
	if(_LIB_VERSION == _IEEE_ || isnanf(x)) {
	    return z;
	}
	y = fabsf(x);
	if(y >= (float)1.0) {
	    if(y > (float)1.0) {
	        /* atanhf(|x|>1) */
	        return (float)__kernel_standard((double)x,(double)x,130);
	    } else {
	        /* atanhf(|x|==1) */
	        return (float)__kernel_standard((double)x,(double)x,131);
	    }
	} else {
	    return z;
	}
#endif
}
