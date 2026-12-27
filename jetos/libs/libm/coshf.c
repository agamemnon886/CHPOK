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
 * namespace.h, which renamed coshf() to _coshf() for weak aliases that were
 * never defined, so that nothing could call coshf(), is no longer included,
 * and the dead __weak_alias blocks are removed; the code is no longer under
 * POK_NEEDS_LIBMATH, which is always defined (the library is always built).
 * Modified by Kirill Brazhnikov, 2026-12-16: high and low level requirements of
 * coshf().
 * Modified by Kirill Brazhnikov, 2026-12-24: one space on each side of the
 * binary operators; the bodies of if, else and loops are in braces.
 * Modified by Kirill Brazhnikov, 2026-12-27: the comments use the present names
 * of the libraries.
 * The modifications are distributed under the POK licence
 * (BSD-2-Clause, see POK-LICENSE).
 */

/* w_coshf.c -- float version of w_cosh.c.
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
 * coshf() of libm (fdlibm, from Sun Microsystems).
 */

/*
 * wrapper coshf(x)
 */

#include <math.h>
#include "math_private.h"

/**
 * @funcname coshf
 *
 * @description
 * Computes the hyperbolic cosine of x, in float (C standard): the wrapper of
 * @p{__ieee754_coshf()}.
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
 * - @hlrid{HLRQ_LIBM_COSHF_COSHF_01}: If @p x is finite and the magnitude of
 *   the hyperbolic cosine of @p x is not greater than the largest finite float,
 *   @p coshf() shall return the hyperbolic cosine of @p x, within 2 ulp of the
 *   exact value when the rounding direction is to nearest.
 *   @traced_from{SRQ_LIBM_HYP_004, SRQ_LIBM_GEN_007}
 *   @traces_to{LLRQ_LIBM_COSHF_COSHF_01}
 * - @hlrid{HLRQ_LIBM_COSHF_COSHF_02}: If @p x is +0 or -0, @p coshf() shall
 *   return 1.
 *   @traced_from{SRQ_LIBM_HYP_004}
 *   @traces_to{LLRQ_LIBM_COSHF_COSHF_01}
 * - @hlrid{HLRQ_LIBM_COSHF_COSHF_03}: If @p x is an infinity, @p coshf() shall
 *   return +infinity.
 *   @traced_from{SRQ_LIBM_HYP_004}
 *   @traces_to{LLRQ_LIBM_COSHF_COSHF_01}
 * - @hlrid{HLRQ_LIBM_COSHF_COSHF_04}: If @p x is a NaN, @p coshf() shall return
 *   a NaN.
 *   @traced_from{SRQ_LIBM_HYP_004}
 *   @traces_to{LLRQ_LIBM_COSHF_COSHF_01}
 * - @hlrid{HLRQ_LIBM_COSHF_COSHF_05}: If @p x is finite and the magnitude of
 *   the hyperbolic cosine of @p x is greater than the largest finite float,
 *   @p coshf() shall return @p{HUGE_VALF}, positive, and raise @p{FE_OVERFLOW},
 *   when the rounding direction is to nearest.
 *   @traced_from{SRQ_LIBM_HYP_004}
 *   @traces_to{LLRQ_LIBM_COSHF_COSHF_01}
 *
 * @llr
 * - @llrid{LLRQ_LIBM_COSHF_COSHF_01}: @p coshf() shall call
 *   @p{__ieee754_coshf()} once with @p x, and return its result.
 *   @traced_from{HLRQ_LIBM_COSHF_COSHF_01, HLRQ_LIBM_COSHF_COSHF_02,
 *     HLRQ_LIBM_COSHF_COSHF_03, HLRQ_LIBM_COSHF_COSHF_04,
 *     HLRQ_LIBM_COSHF_COSHF_05}
 *
 * @design
 * 1. Call @p{__ieee754_coshf()} with the argument @p x, and return its result.
 *    @llrref{LLRQ_LIBM_COSHF_COSHF_01}
 *
 * @calls
 * - `__ieee754_coshf()`
 */
float
coshf(float x)		/* wrapper coshf */
{
#ifdef _IEEE_LIBM
	return __ieee754_coshf(x);
#else
	float z;
	z = __ieee754_coshf(x);
	if(_LIB_VERSION == _IEEE_ || isnanf(x)) {
	    return z;
	}
	if(fabsf(x) > (float)8.9415985107e+01) {
		/* cosh overflow */
	        return (float)__kernel_standard((double)x,(double)x,105);
	} else {
	    return z;
	}
#endif
}
