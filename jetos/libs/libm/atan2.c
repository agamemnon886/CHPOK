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
 * Modified by Kirill Brazhnikov, 2026-12-06: <math.h> replaces <libm.h>;
 * namespace.h, which renamed atan2() to _atan2() for weak aliases that were
 * never defined, so that nothing could call atan2(), is no longer included,
 * and the dead __weak_alias blocks are removed; the code is no longer under
 * POK_NEEDS_LIBMATH, which is always defined (the library is always built).
 * Modified by Kirill Brazhnikov, 2026-12-16: high and low level requirements of
 * atan2().
 * Modified by Kirill Brazhnikov, 2026-12-24: one space on each side of the
 * binary operators; the bodies of if, else and loops are in braces.
 * Modified by Kirill Brazhnikov, 2026-12-27: the comments use the present names
 * of the libraries.
 * The modifications are distributed under the POK licence
 * (BSD-2-Clause, see POK-LICENSE).
 */

/* @(#)w_atan2.c 5.1 93/09/24 */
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
 * atan2() of libm (fdlibm, from Sun Microsystems).
 */

/*
 * wrapper atan2(y,x)
 */

#include <math.h>
#include "math_private.h"

/**
 * @funcname atan2
 *
 * @description
 * Computes the arc tangent of y/x, in the quadrant of (x, y) (C standard): the
 * wrapper of @p{__ieee754_atan2()}.
 *
 * @params
 * @table
 * @row{y, double, [in] The ordinate of the point, the numerator.}
 * @row{x, double, [in] The abscissa of the point, the denominator.}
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
 * - @hlrid{HLRQ_LIBM_ATAN2_ATAN2_01}: If @p y and @p x are finite and not both
 *   zero, @p atan2() shall return the arc tangent of @p y divided by @p x, in
 *   radians, in the quadrant of the point (@p x, @p y), within 2 ulp of the
 *   exact value when the rounding direction is to nearest.
 *   @traced_from{SRQ_LIBM_TRIG_004, SRQ_LIBM_GEN_007}
 *   @traces_to{LLRQ_LIBM_ATAN2_ATAN2_01}
 * - @hlrid{HLRQ_LIBM_ATAN2_ATAN2_02}: If @p y is +0 or -0 and @p x is +0 or
 *   positive, @p atan2() shall return @p y.
 *   @traced_from{SRQ_LIBM_TRIG_004}
 *   @traces_to{LLRQ_LIBM_ATAN2_ATAN2_01}
 * - @hlrid{HLRQ_LIBM_ATAN2_ATAN2_03}: If @p y is +0 or -0 and @p x is -0 or
 *   negative, @p atan2() shall return pi rounded to a double, with the sign of
 *   @p y, when the rounding direction is to nearest.
 *   @traced_from{SRQ_LIBM_TRIG_004}
 *   @traces_to{LLRQ_LIBM_ATAN2_ATAN2_01}
 * - @hlrid{HLRQ_LIBM_ATAN2_ATAN2_04}: If @p y is an infinity and @p x is
 *   finite, @p atan2() shall return pi/2 rounded to a double, with the sign of
 *   @p y, when the rounding direction is to nearest.
 *   @traced_from{SRQ_LIBM_TRIG_004}
 *   @traces_to{LLRQ_LIBM_ATAN2_ATAN2_01}
 * - @hlrid{HLRQ_LIBM_ATAN2_ATAN2_05}: If @p y is finite and @p x is +infinity,
 *   @p atan2() shall return 0 with the sign of @p y.
 *   @traced_from{SRQ_LIBM_TRIG_004}
 *   @traces_to{LLRQ_LIBM_ATAN2_ATAN2_01}
 * - @hlrid{HLRQ_LIBM_ATAN2_ATAN2_06}: If @p y is finite and @p x is -infinity,
 *   @p atan2() shall return pi rounded to a double, with the sign of @p y, when
 *   the rounding direction is to nearest.
 *   @traced_from{SRQ_LIBM_TRIG_004}
 *   @traces_to{LLRQ_LIBM_ATAN2_ATAN2_01}
 * - @hlrid{HLRQ_LIBM_ATAN2_ATAN2_07}: If @p y is an infinity and @p x is
 *   +infinity, @p atan2() shall return pi/4 rounded to a double, with the sign
 *   of @p y, when the rounding direction is to nearest.
 *   @traced_from{SRQ_LIBM_TRIG_004}
 *   @traces_to{LLRQ_LIBM_ATAN2_ATAN2_01}
 * - @hlrid{HLRQ_LIBM_ATAN2_ATAN2_08}: If @p y is an infinity and @p x is
 *   -infinity, @p atan2() shall return 3*pi/4 rounded to a double, with the
 *   sign of @p y, when the rounding direction is to nearest.
 *   @traced_from{SRQ_LIBM_TRIG_004}
 *   @traces_to{LLRQ_LIBM_ATAN2_ATAN2_01}
 * - @hlrid{HLRQ_LIBM_ATAN2_ATAN2_09}: If @p y or @p x is a NaN, @p atan2()
 *   shall return a NaN.
 *   @traced_from{SRQ_LIBM_TRIG_004}
 *   @traces_to{LLRQ_LIBM_ATAN2_ATAN2_01}
 *
 * @llr
 * - @llrid{LLRQ_LIBM_ATAN2_ATAN2_01}: @p atan2() shall call
 *   @p{__ieee754_atan2()} once with @p y and @p x, and return its result.
 *   @traced_from{HLRQ_LIBM_ATAN2_ATAN2_01, HLRQ_LIBM_ATAN2_ATAN2_02,
 *     HLRQ_LIBM_ATAN2_ATAN2_03, HLRQ_LIBM_ATAN2_ATAN2_04,
 *     HLRQ_LIBM_ATAN2_ATAN2_05, HLRQ_LIBM_ATAN2_ATAN2_06,
 *     HLRQ_LIBM_ATAN2_ATAN2_07, HLRQ_LIBM_ATAN2_ATAN2_08,
 *     HLRQ_LIBM_ATAN2_ATAN2_09}
 *
 * @design
 * 1. Call @p{__ieee754_atan2()} with the arguments @p y and @p x, and return
 *    its result. @llrref{LLRQ_LIBM_ATAN2_ATAN2_01}
 *
 * @calls
 * - `__ieee754_atan2()`
 */
double
atan2(double y, double x)	/* wrapper atan2 */
{
#ifdef _IEEE_LIBM
	return __ieee754_atan2(y,x);
#else
	double z;
	z = __ieee754_atan2(y,x);
      return z;
	if(x == 0.0 && y == 0.0) {
	        return __kernel_standard(y,x,3); /* atan2(+-0,+-0) */
	} else {
	    return z;
	}
#endif
}
