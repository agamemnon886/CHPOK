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
 * namespace.h, which renamed hypotf() to _hypotf() for weak aliases that were
 * never defined, so that nothing could call hypotf(), is no longer included,
 * and the dead __weak_alias blocks are removed; the code is no longer under
 * POK_NEEDS_LIBMATH, which is always defined (the library is always built).
 * Modified by Kirill Brazhnikov, 2026-12-17: high and low level requirements of
 * hypotf().
 * Modified by Kirill Brazhnikov, 2026-12-24: one space on each side of the
 * binary operators; the bodies of if, else and loops are in braces.
 * Modified by Kirill Brazhnikov, 2026-12-27: the comments use the present names
 * of the libraries.
 * The modifications are distributed under the POK licence
 * (BSD-2-Clause, see POK-LICENSE).
 */

/* w_hypotf.c -- float version of w_hypot.c.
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
 * hypotf() of libm (fdlibm, from Sun Microsystems).
 */

/*
 * wrapper hypotf(x,y)
 */

#include <math.h>
#include "math_private.h"

/**
 * @funcname hypotf
 *
 * @description
 * Computes sqrt(x*x + y*y), without undue overflow or underflow, in float (C
 * standard): the wrapper of @p{__ieee754_hypotf()}.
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
 * - @hlrid{HLRQ_LIBM_HYPOTF_HYPOTF_01}: If @p x and @p y are finite and the
 *   square root of the sum of their squares is not greater than the largest
 *   finite float, @p hypotf() shall return that square root within 2 ulp of the
 *   exact value when the rounding direction is to nearest.
 *   @traced_from{SRQ_LIBM_POW_003, SRQ_LIBM_GEN_007}
 *   @traces_to{LLRQ_LIBM_HYPOTF_HYPOTF_01}
 * - @hlrid{HLRQ_LIBM_HYPOTF_HYPOTF_02}: If @p x or @p y is an infinity,
 *   @p hypotf() shall return +infinity, also if the other is a NaN.
 *   @traced_from{SRQ_LIBM_POW_003}
 *   @traces_to{LLRQ_LIBM_HYPOTF_HYPOTF_01}
 * - @hlrid{HLRQ_LIBM_HYPOTF_HYPOTF_03}: If @p x or @p y is a NaN and neither is
 *   an infinity, @p hypotf() shall return a NaN.
 *   @traced_from{SRQ_LIBM_POW_003}
 *   @traces_to{LLRQ_LIBM_HYPOTF_HYPOTF_01}
 * - @hlrid{HLRQ_LIBM_HYPOTF_HYPOTF_04}: If @p x and @p y are finite and the
 *   square root of the sum of their squares is greater than the largest finite
 *   float, @p hypotf() shall return @p{HUGE_VALF} and raise @p{FE_OVERFLOW},
 *   when the rounding direction is to nearest.
 *   @traced_from{SRQ_LIBM_POW_003}
 *   @traces_to{LLRQ_LIBM_HYPOTF_HYPOTF_01}
 * - @hlrid{HLRQ_LIBM_HYPOTF_HYPOTF_05}: If one of @p x and @p y is +0 or -0 and
 *   the other is finite, @p hypotf() shall return the magnitude of the other.
 *   @traced_from{SRQ_LIBM_POW_003}
 *   @traces_to{LLRQ_LIBM_HYPOTF_HYPOTF_01}
 *
 * @llr
 * - @llrid{LLRQ_LIBM_HYPOTF_HYPOTF_01}: @p hypotf() shall call
 *   @p{__ieee754_hypotf()} once with @p x and @p y, and return its result.
 *   @traced_from{HLRQ_LIBM_HYPOTF_HYPOTF_01, HLRQ_LIBM_HYPOTF_HYPOTF_02,
 *     HLRQ_LIBM_HYPOTF_HYPOTF_03, HLRQ_LIBM_HYPOTF_HYPOTF_04,
 *     HLRQ_LIBM_HYPOTF_HYPOTF_05}
 *
 * @design
 * 1. Call @p{__ieee754_hypotf()} with the arguments @p x and @p y, and return
 *    its result. @llrref{LLRQ_LIBM_HYPOTF_HYPOTF_01}
 *
 * @calls
 * - `__ieee754_hypotf()`
 */
float
hypotf(float x, float y)	/* wrapper hypotf */
{
#ifdef _IEEE_LIBM
	return __ieee754_hypotf(x,y);
#else
	float z;
	z = __ieee754_hypotf(x,y);
	if(_LIB_VERSION == _IEEE_) {
	    return z;
	}
	if((!finitef(z)) && finitef(x) && finitef(y)) {
	    /* hypot overflow */
	    return (float)__kernel_standard((double)x,(double)y,104);
	} else {
	    return z;
	}
#endif
}
