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
 * Created by julien on Fri Jan 30 13:44:27 2009 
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
 * sqrt().
 * Modified by Kirill Brazhnikov, 2026-12-24: one space on each side of the
 * binary operators; the bodies of if, else and loops are in braces.
 * Modified by Kirill Brazhnikov, 2026-12-27: the comments use the present names
 * of the libraries.
 * The modifications are distributed under the POK licence
 * (BSD-2-Clause, see POK-LICENSE).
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
 * sqrt() of libm (fdlibm, from Sun Microsystems).
 */
/*
 * wrapper sqrt(x)
 */

#include "math_private.h"
#include <math.h>

/**
 * @funcname sqrt
 *
 * @description
 * Computes the square root of x (C standard): the wrapper of
 * @p{__ieee754_sqrt()}.
 *
 * @params
 * @table
 * @row{x, double, [in] The argument.}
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
 * - @hlrid{HLRQ_LIBM_SQRT_SQRT_01}: If @p x is positive and finite, @p sqrt()
 *   shall return the square root of @p x, rounded to a double in the current
 *   rounding direction.
 *   @traced_from{SRQ_LIBM_POW_005}
 *   @traces_to{LLRQ_LIBM_SQRT_SQRT_01}
 * - @hlrid{HLRQ_LIBM_SQRT_SQRT_02}: If @p x is +0 or -0, @p sqrt() shall return
 *   @p x.
 *   @traced_from{SRQ_LIBM_POW_005}
 *   @traces_to{LLRQ_LIBM_SQRT_SQRT_01}
 * - @hlrid{HLRQ_LIBM_SQRT_SQRT_03}: If @p x is +infinity, @p sqrt() shall
 *   return +infinity.
 *   @traced_from{SRQ_LIBM_POW_005}
 *   @traces_to{LLRQ_LIBM_SQRT_SQRT_01}
 * - @hlrid{HLRQ_LIBM_SQRT_SQRT_04}: If @p x is negative, -infinity included,
 *   @p sqrt() shall return a NaN and raise @p{FE_INVALID}.
 *   @traced_from{SRQ_LIBM_POW_005}
 *   @traces_to{LLRQ_LIBM_SQRT_SQRT_01}
 * - @hlrid{HLRQ_LIBM_SQRT_SQRT_05}: If @p x is a NaN, @p sqrt() shall return a
 *   NaN.
 *   @traced_from{SRQ_LIBM_POW_005}
 *   @traces_to{LLRQ_LIBM_SQRT_SQRT_01}
 *
 * @llr
 * - @llrid{LLRQ_LIBM_SQRT_SQRT_01}: @p sqrt() shall call @p{__ieee754_sqrt()}
 *   once with @p x, and return its result.
 *   @traced_from{HLRQ_LIBM_SQRT_SQRT_01, HLRQ_LIBM_SQRT_SQRT_02,
 *     HLRQ_LIBM_SQRT_SQRT_03, HLRQ_LIBM_SQRT_SQRT_04, HLRQ_LIBM_SQRT_SQRT_05}
 *
 * @design
 * 1. Call @p{__ieee754_sqrt()} with the argument @p x, and return its result.
 *    @llrref{LLRQ_LIBM_SQRT_SQRT_01}
 *
 * @calls
 * - `__ieee754_sqrt()`
 */
double sqrt (double x)		/* wrapper sqrt */
{
#ifdef _IEEE_LIBM
	return __ieee754_sqrt(x);
#else
	double z;
	z = __ieee754_sqrt(x);
	if(isnan(x)) {
	    return z;
	}
	if(x < 0.0) {
	    return -1.0;
	} else {
	    return z;
	}
#endif
}
