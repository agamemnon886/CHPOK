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
 * sqrtf().
 * Modified by Kirill Brazhnikov, 2026-12-24: one space on each side of the
 * binary operators; the bodies of if, else and loops are in braces.
 * Modified by Kirill Brazhnikov, 2026-12-27: the comments use the present names
 * of the libraries.
 * The modifications are distributed under the POK licence
 * (BSD-2-Clause, see POK-LICENSE).
 */

/* w_sqrtf.c -- float version of w_sqrt.c.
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
 * sqrtf() of libm (fdlibm, from Sun Microsystems).
 */

/*
 * wrapper sqrtf(x)
 */

#include "math_private.h"
#include <math.h>

/**
 * @funcname sqrtf
 *
 * @description
 * Computes the square root of x, in float (C standard): the wrapper of
 * @p{__ieee754_sqrtf()}.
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
 * - @hlrid{HLRQ_LIBM_SQRTF_SQRTF_01}: If @p x is positive and finite,
 *   @p sqrtf() shall return the square root of @p x, rounded to a float in the
 *   current rounding direction.
 *   @traced_from{SRQ_LIBM_POW_005}
 *   @traces_to{LLRQ_LIBM_SQRTF_SQRTF_01}
 * - @hlrid{HLRQ_LIBM_SQRTF_SQRTF_02}: If @p x is +0 or -0, @p sqrtf() shall
 *   return @p x.
 *   @traced_from{SRQ_LIBM_POW_005}
 *   @traces_to{LLRQ_LIBM_SQRTF_SQRTF_01}
 * - @hlrid{HLRQ_LIBM_SQRTF_SQRTF_03}: If @p x is +infinity, @p sqrtf() shall
 *   return +infinity.
 *   @traced_from{SRQ_LIBM_POW_005}
 *   @traces_to{LLRQ_LIBM_SQRTF_SQRTF_01}
 * - @hlrid{HLRQ_LIBM_SQRTF_SQRTF_04}: If @p x is negative, -infinity included,
 *   @p sqrtf() shall return a NaN and raise @p{FE_INVALID}.
 *   @traced_from{SRQ_LIBM_POW_005}
 *   @traces_to{LLRQ_LIBM_SQRTF_SQRTF_01}
 * - @hlrid{HLRQ_LIBM_SQRTF_SQRTF_05}: If @p x is a NaN, @p sqrtf() shall return
 *   a NaN.
 *   @traced_from{SRQ_LIBM_POW_005}
 *   @traces_to{LLRQ_LIBM_SQRTF_SQRTF_01}
 *
 * @llr
 * - @llrid{LLRQ_LIBM_SQRTF_SQRTF_01}: @p sqrtf() shall call
 *   @p{__ieee754_sqrtf()} once with @p x, and return its result.
 *   @traced_from{HLRQ_LIBM_SQRTF_SQRTF_01, HLRQ_LIBM_SQRTF_SQRTF_02,
 *     HLRQ_LIBM_SQRTF_SQRTF_03, HLRQ_LIBM_SQRTF_SQRTF_04,
 *     HLRQ_LIBM_SQRTF_SQRTF_05}
 *
 * @design
 * 1. Call @p{__ieee754_sqrtf()} with the argument @p x, and return its result.
 *    @llrref{LLRQ_LIBM_SQRTF_SQRTF_01}
 *
 * @calls
 * - `__ieee754_sqrtf()`
 */
float
sqrtf(float x)		/* wrapper sqrtf */
{
#ifdef _IEEE_LIBM
	return __ieee754_sqrtf(x);
#else
	float z;
	z = __ieee754_sqrtf(x);
	if (isnanf(x)) {
	    return z;
	}
	if(x < (float)0.0) {
	    /* sqrtf(negative) */
	    return (float)-1.0;
	} else {
	    return z;
	}
#endif
}
