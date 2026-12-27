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
 * Modified by Kirill Brazhnikov, 2026-11-07: o_threshold and u_threshold
 * are defined only where they are used (not with _IEEE_LIBM).
 * Modified by Kirill Brazhnikov, 2026-11-09: Doxygen headers for the file
 * and its functions.
 * Modified by Kirill Brazhnikov, 2026-12-05: the Doxygen comments are written
 * with the commands of misc/docs/Doxyfile.common (README.md, "Commands"):
 * code as @p, the tables as @table and @row (@params_macro and @d for
 * macros), the trace lists as @traced_from and @traces_to, the names in
 * @funcname, @typename, @macroname and @calls without backticks.
 * Modified by Kirill Brazhnikov, 2026-12-06: <math.h> replaces <libm.h>;
 * namespace.h, which renamed expf() to _expf() for weak aliases that were
 * never defined, so that nothing could call expf(), is no longer included,
 * and the dead __weak_alias blocks are removed; the code is no longer under
 * POK_NEEDS_LIBMATH, which is always defined (the library is always built).
 * Modified by Kirill Brazhnikov, 2026-12-17: high and low level requirements of
 * expf().
 * Modified by Kirill Brazhnikov, 2026-12-24: one space on each side of the
 * binary operators; the bodies of if, else and loops are in braces.
 * Modified by Kirill Brazhnikov, 2026-12-27: the comments use the present names
 * of the libraries.
 * The modifications are distributed under the POK licence
 * (BSD-2-Clause, see POK-LICENSE).
 */

/* w_expf.c -- float version of w_exp.c.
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
 * expf() of libm (fdlibm, from Sun Microsystems).
 */

/*
 * wrapper expf(x)
 */

#include <math.h>
#include "math_private.h"

#ifndef _IEEE_LIBM
static const float
o_threshold = 8.8721679688e+01,  /* 0x42b17180 */
u_threshold = -1.0397208405e+02;  /* 0xc2cff1b5 */
#endif

/**
 * @funcname expf
 *
 * @description
 * Computes e raised to the power x, in float (C standard): the wrapper of
 * @p{__ieee754_expf()}.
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
 * - @hlrid{HLRQ_LIBM_EXPF_EXPF_01}: If @p x is finite and e raised to the power
 *   @p x is not greater than the largest finite float, @p expf() shall return e
 *   raised to the power @p x within 2 ulp of the exact value when the rounding
 *   direction is to nearest.
 *   @traced_from{SRQ_LIBM_EXP_001, SRQ_LIBM_GEN_007}
 *   @traces_to{LLRQ_LIBM_EXPF_EXPF_01}
 * - @hlrid{HLRQ_LIBM_EXPF_EXPF_02}: If @p x is +0 or -0, @p expf() shall
 *   return 1.
 *   @traced_from{SRQ_LIBM_EXP_001}
 *   @traces_to{LLRQ_LIBM_EXPF_EXPF_01}
 * - @hlrid{HLRQ_LIBM_EXPF_EXPF_03}: If @p x is +infinity, @p expf() shall
 *   return +infinity.
 *   @traced_from{SRQ_LIBM_EXP_001}
 *   @traces_to{LLRQ_LIBM_EXPF_EXPF_01}
 * - @hlrid{HLRQ_LIBM_EXPF_EXPF_04}: If @p x is -infinity, @p expf() shall
 *   return +0.
 *   @traced_from{SRQ_LIBM_EXP_001}
 *   @traces_to{LLRQ_LIBM_EXPF_EXPF_01}
 * - @hlrid{HLRQ_LIBM_EXPF_EXPF_05}: If @p x is a NaN, @p expf() shall return a
 *   NaN.
 *   @traced_from{SRQ_LIBM_EXP_001}
 *   @traces_to{LLRQ_LIBM_EXPF_EXPF_01}
 * - @hlrid{HLRQ_LIBM_EXPF_EXPF_06}: If @p x is finite and e raised to the power
 *   @p x is greater than the largest finite float, @p expf() shall return
 *   @p{HUGE_VALF} and raise @p{FE_OVERFLOW}, when the rounding direction is to
 *   nearest.
 *   @traced_from{SRQ_LIBM_EXP_001}
 *   @traces_to{LLRQ_LIBM_EXPF_EXPF_01}
 *
 * @llr
 * - @llrid{LLRQ_LIBM_EXPF_EXPF_01}: @p expf() shall call @p{__ieee754_expf()}
 *   once with @p x, and return its result.
 *   @traced_from{HLRQ_LIBM_EXPF_EXPF_01, HLRQ_LIBM_EXPF_EXPF_02,
 *     HLRQ_LIBM_EXPF_EXPF_03, HLRQ_LIBM_EXPF_EXPF_04, HLRQ_LIBM_EXPF_EXPF_05,
 *     HLRQ_LIBM_EXPF_EXPF_06}
 *
 * @design
 * 1. Call @p{__ieee754_expf()} with the argument @p x, and return its result.
 *    @llrref{LLRQ_LIBM_EXPF_EXPF_01}
 *
 * @calls
 * - `__ieee754_expf()`
 */
float
expf(float x)		/* wrapper expf */
{
#ifdef _IEEE_LIBM
	return __ieee754_expf(x);
#else
	float z;
	z = __ieee754_expf(x);
	if(_LIB_VERSION == _IEEE_) {
	    return z;
	}
	if(finitef(x)) {
	    if(x > o_threshold) {
	        /* exp overflow */
	        return (float)__kernel_standard((double)x,(double)x,106);
	    } else if(x < u_threshold) {
	        /* exp underflow */
	        return (float)__kernel_standard((double)x,(double)x,107);
	    }
	}
	return z;
#endif
}
