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
 * namespace.h, which renamed asin() to _asin() for weak aliases that were
 * never defined, so that nothing could call asin(), is no longer included,
 * and the dead __weak_alias blocks are removed; the code is no longer under
 * POK_NEEDS_LIBMATH, which is always defined (the library is always built).
 * Modified by Kirill Brazhnikov, 2026-12-16: high and low level requirements of
 * asin().
 * Modified by Kirill Brazhnikov, 2026-12-24: one space on each side of the
 * binary operators; the bodies of if, else and loops are in braces.
 * Modified by Kirill Brazhnikov, 2026-12-27: the comments use the present names
 * of the libraries.
 * The modifications are distributed under the POK licence
 * (BSD-2-Clause, see POK-LICENSE).
 */

/* @(#)w_asin.c 5.1 93/09/24 */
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
 * asin() of libm (fdlibm, from Sun Microsystems).
 */

/*
 * wrapper asin(x)
 */

#include <math.h>
#include "math_private.h"

/**
 * @funcname asin
 *
 * @description
 * Computes the arc sine of x (C standard): the wrapper of @p{__ieee754_asin()}.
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
 * - @hlrid{HLRQ_LIBM_ASIN_ASIN_01}: If @p x is in [-1, 1], @p asin() shall
 *   return the arc sine of @p x, in radians, within 2 ulp of the exact value
 *   when the rounding direction is to nearest.
 *   @traced_from{SRQ_LIBM_TRIG_002, SRQ_LIBM_GEN_007}
 *   @traces_to{LLRQ_LIBM_ASIN_ASIN_01}
 * - @hlrid{HLRQ_LIBM_ASIN_ASIN_02}: If @p x is +0 or -0, @p asin() shall return
 *   @p x.
 *   @traced_from{SRQ_LIBM_TRIG_002}
 *   @traces_to{LLRQ_LIBM_ASIN_ASIN_01}
 * - @hlrid{HLRQ_LIBM_ASIN_ASIN_03}: If @p x is a number of magnitude greater
 *   than 1 or an infinity, @p asin() shall return a NaN and raise
 *   @p{FE_INVALID}.
 *   @traced_from{SRQ_LIBM_TRIG_002}
 *   @traces_to{LLRQ_LIBM_ASIN_ASIN_01}
 * - @hlrid{HLRQ_LIBM_ASIN_ASIN_04}: If @p x is a NaN, @p asin() shall return a
 *   NaN.
 *   @traced_from{SRQ_LIBM_TRIG_002}
 *   @traces_to{LLRQ_LIBM_ASIN_ASIN_01}
 *
 * @llr
 * - @llrid{LLRQ_LIBM_ASIN_ASIN_01}: @p asin() shall call @p{__ieee754_asin()}
 *   once with @p x, and return its result.
 *   @traced_from{HLRQ_LIBM_ASIN_ASIN_01, HLRQ_LIBM_ASIN_ASIN_02,
 *     HLRQ_LIBM_ASIN_ASIN_03, HLRQ_LIBM_ASIN_ASIN_04}
 *
 * @design
 * 1. Call @p{__ieee754_asin()} with the argument @p x, and return its result.
 *    @llrref{LLRQ_LIBM_ASIN_ASIN_01}
 *
 * @calls
 * - `__ieee754_asin()`
 */
double
asin(double x)		/* wrapper asin */
{
#ifdef _IEEE_LIBM
	return __ieee754_asin(x);
#else
	double z;
	z = __ieee754_asin(x);
      return z;
	if(fabs(x) > 1.0) {
	        return __kernel_standard(x,x,2); /* asin(|x|>1) */
	} else {
	    return z;
	}
#endif
}
