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
 * namespace.h, which renamed cosh() to _cosh() for weak aliases that were
 * never defined, so that nothing could call cosh(), is no longer included,
 * and the dead __weak_alias blocks are removed; the code is no longer under
 * POK_NEEDS_LIBMATH, which is always defined (the library is always built).
 * Modified by Kirill Brazhnikov, 2026-12-16: high and low level requirements of
 * cosh().
 * Modified by Kirill Brazhnikov, 2026-12-24: one space on each side of the
 * binary operators; the bodies of if, else and loops are in braces.
 * Modified by Kirill Brazhnikov, 2026-12-27: the comments use the present names
 * of the libraries.
 * The modifications are distributed under the POK licence
 * (BSD-2-Clause, see POK-LICENSE).
 */

/* @(#)w_cosh.c 5.1 93/09/24 */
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
 * cosh() of libm (fdlibm, from Sun Microsystems).
 */

/*
 * wrapper cosh(x)
 */

#include <math.h>
#include "math_private.h"

/**
 * @funcname cosh
 *
 * @description
 * Computes the hyperbolic cosine of x (C standard): the wrapper of
 * @p{__ieee754_cosh()}.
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
 * - @hlrid{HLRQ_LIBM_COSH_COSH_01}: If @p x is finite and the magnitude of the
 *   hyperbolic cosine of @p x is not greater than the largest finite double,
 *   @p cosh() shall return the hyperbolic cosine of @p x, within 2 ulp of the
 *   exact value when the rounding direction is to nearest.
 *   @traced_from{SRQ_LIBM_HYP_004, SRQ_LIBM_GEN_007}
 *   @traces_to{LLRQ_LIBM_COSH_COSH_01}
 * - @hlrid{HLRQ_LIBM_COSH_COSH_02}: If @p x is +0 or -0, @p cosh() shall
 *   return 1.
 *   @traced_from{SRQ_LIBM_HYP_004}
 *   @traces_to{LLRQ_LIBM_COSH_COSH_01}
 * - @hlrid{HLRQ_LIBM_COSH_COSH_03}: If @p x is an infinity, @p cosh() shall
 *   return +infinity.
 *   @traced_from{SRQ_LIBM_HYP_004}
 *   @traces_to{LLRQ_LIBM_COSH_COSH_01}
 * - @hlrid{HLRQ_LIBM_COSH_COSH_04}: If @p x is a NaN, @p cosh() shall return a
 *   NaN.
 *   @traced_from{SRQ_LIBM_HYP_004}
 *   @traces_to{LLRQ_LIBM_COSH_COSH_01}
 * - @hlrid{HLRQ_LIBM_COSH_COSH_05}: If @p x is finite and the magnitude of the
 *   hyperbolic cosine of @p x is greater than the largest finite double,
 *   @p cosh() shall return @p{HUGE_VAL}, positive, and raise @p{FE_OVERFLOW},
 *   when the rounding direction is to nearest.
 *   @traced_from{SRQ_LIBM_HYP_004}
 *   @traces_to{LLRQ_LIBM_COSH_COSH_01}
 *
 * @llr
 * - @llrid{LLRQ_LIBM_COSH_COSH_01}: @p cosh() shall call @p{__ieee754_cosh()}
 *   once with @p x, and return its result.
 *   @traced_from{HLRQ_LIBM_COSH_COSH_01, HLRQ_LIBM_COSH_COSH_02,
 *     HLRQ_LIBM_COSH_COSH_03, HLRQ_LIBM_COSH_COSH_04, HLRQ_LIBM_COSH_COSH_05}
 *
 * @design
 * 1. Call @p{__ieee754_cosh()} with the argument @p x, and return its result.
 *    @llrref{LLRQ_LIBM_COSH_COSH_01}
 *
 * @calls
 * - `__ieee754_cosh()`
 */
double
cosh(double x)		/* wrapper cosh */
{
#ifdef _IEEE_LIBM
	return __ieee754_cosh(x);
#else
	double z;
	z = __ieee754_cosh(x);
	if(_LIB_VERSION == _IEEE_ || isnan(x)) {
		return z;
	}
	if(fabs(x) > 7.10475860073943863426e+02) {
	        return __kernel_standard(x,x,5); /* cosh overflow */
	} else {
	    return z;
	}
#endif
}
