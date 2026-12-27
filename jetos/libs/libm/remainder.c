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
 * Modified by Kirill Brazhnikov, 2026-12-18: high and low level requirements of
 * remainder().
 * Modified by Kirill Brazhnikov, 2026-12-24: one space on each side of the
 * binary operators; the bodies of if, else and loops are in braces.
 * Modified by Kirill Brazhnikov, 2026-12-27: the comments use the present names
 * of the libraries.
 * The modifications are distributed under the POK licence
 * (BSD-2-Clause, see POK-LICENSE).
 */

/* @(#)w_remainder.c 5.1 93/09/24 */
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
 * remainder() of libm (fdlibm, from Sun Microsystems).
 */

/*
 * wrapper remainder(x,p)
 */

#include <math.h>
#include "math_private.h"

/**
 * @funcname remainder
 *
 * @description
 * Computes the IEEE remainder of x/y (C standard): the wrapper of
 * @p{__ieee754_remainder()}.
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
 * - @hlrid{HLRQ_LIBM_REMAINDER_REMAINDER_01}: If @p x is finite and not zero
 *   and @p y is finite and not zero, @p remainder() shall return @p x minus
 *   @p n times @p y, exactly, with @p n the integral value nearest to the
 *   quotient of @p x by @p y, the even one if two are as near.
 *   @traced_from{SRQ_LIBM_REM_002}
 *   @traces_to{LLRQ_LIBM_REMAINDER_REMAINDER_01}
 * - @hlrid{HLRQ_LIBM_REMAINDER_REMAINDER_02}: If @p x is +0 or -0 and @p y is
 *   neither zero nor a NaN, @p remainder() shall return @p x.
 *   @traced_from{SRQ_LIBM_REM_002}
 *   @traces_to{LLRQ_LIBM_REMAINDER_REMAINDER_01}
 * - @hlrid{HLRQ_LIBM_REMAINDER_REMAINDER_03}: If @p x is finite and @p y is an
 *   infinity, @p remainder() shall return @p x.
 *   @traced_from{SRQ_LIBM_REM_002}
 *   @traces_to{LLRQ_LIBM_REMAINDER_REMAINDER_01}
 * - @hlrid{HLRQ_LIBM_REMAINDER_REMAINDER_04}: If @p x is an infinity or @p y is
 *   +0 or -0, and neither is a NaN, @p remainder() shall return a NaN and raise
 *   @p{FE_INVALID}.
 *   @traced_from{SRQ_LIBM_REM_002}
 *   @traces_to{LLRQ_LIBM_REMAINDER_REMAINDER_01}
 * - @hlrid{HLRQ_LIBM_REMAINDER_REMAINDER_05}: If @p x or @p y is a NaN,
 *   @p remainder() shall return a NaN.
 *   @traced_from{SRQ_LIBM_REM_002}
 *   @traces_to{LLRQ_LIBM_REMAINDER_REMAINDER_01}
 *
 * @llr
 * - @llrid{LLRQ_LIBM_REMAINDER_REMAINDER_01}: @p remainder() shall call
 *   @p{__ieee754_remainder()} once with @p x and @p y, and return its result.
 *   @traced_from{HLRQ_LIBM_REMAINDER_REMAINDER_01,
 *     HLRQ_LIBM_REMAINDER_REMAINDER_02, HLRQ_LIBM_REMAINDER_REMAINDER_03,
 *     HLRQ_LIBM_REMAINDER_REMAINDER_04, HLRQ_LIBM_REMAINDER_REMAINDER_05}
 *
 * @design
 * 1. Call @p{__ieee754_remainder()} with the arguments @p x and @p y, and
 *    return its result. @llrref{LLRQ_LIBM_REMAINDER_REMAINDER_01}
 *
 * @calls
 * - `__ieee754_remainder()`
 */
double
remainder(double x, double y)	/* wrapper remainder */
{
#ifdef _IEEE_LIBM
	return __ieee754_remainder(x,y);
#else
	double z;
	z = __ieee754_remainder(x,y);
	if(_LIB_VERSION == _IEEE_ || isnan(y)) {
	    return z;
	}
	if(y == 0.0) {
	    return __kernel_standard(x,y,28); /* remainder(x,0) */
	} else {
	    return z;
	}
#endif
}
