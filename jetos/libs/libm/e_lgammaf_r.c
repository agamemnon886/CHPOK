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
 * Modified by Kirill Brazhnikov, 2026-11-14: The function headers no longer
 * have a step for the declaration of a local variable; the @locals table
 * describes it, and an initialized one is set in a step.
 * Modified by Kirill Brazhnikov, 2026-12-05: the Doxygen comments are written
 * with the commands of misc/docs/Doxyfile.common (README.md, "Commands"):
 * code as @p, the tables as @table and @row (@params_macro and @d for
 * macros), the trace lists as @traced_from and @traces_to, the names in
 * @funcname, @typename, @macroname and @calls without backticks.
 * Modified by Kirill Brazhnikov, 2026-12-06: <math.h> replaces <libm.h>; the
 * code is no longer under POK_NEEDS_LIBMATH, which is always defined (the
 * library is always built).
 * Modified by Kirill Brazhnikov, 2026-12-16: sin_pif() calls __kernel_sindf()
 * and __kernel_cosdf(), which replace __kernel_sinf() and __kernel_cosf().
 * Modified by Kirill Brazhnikov, 2026-12-18: __ieee754_lgammaf_r() returns the
 * result of __ieee754_lgamma_r() for x converted to a double, rounded to a
 * float (fdlibm's float version overflowed for results near the largest float
 * and for tiny negative x), so sin_pif() and the constants of the float
 * algorithm are removed; its Doxygen header and its high and low level
 * requirements are written anew.
 * Modified by Kirill Brazhnikov, 2026-12-27: the comments use the present names
 * of the libraries.
 * The modifications are distributed under the POK licence
 * (BSD-2-Clause, see POK-LICENSE).
 */

/* e_lgammaf_r.c -- float version of e_lgamma_r.c.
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
 * @p{__ieee754_lgammaf_r()} of libm (from fdlibm, Sun Microsystems), computed
 * through @p{__ieee754_lgamma_r()}.
 */

#include <math.h>
#include "math_private.h"

/**
 * @funcname __ieee754_lgammaf_r
 *
 * @description
 * Computes the natural logarithm of the magnitude of the gamma function of x,
 * in float, and stores the sign of the gamma function at @p signgamp: the core
 * of lgammaf(). It computes them in double (@p{__ieee754_lgamma_r()}) and
 * rounds the logarithm to a float, which keeps it within 0.5 ulp; the
 * conversion raises @p{FE_OVERFLOW} for a logarithm above the largest float.
 *
 * @params
 * @table
 * @row{x, float, [in] The argument.}
 * @row{signgamp, int *, [out] Where the sign of the gamma function of x is
 *   stored: 1 or -1.}
 * @endtable
 *
 * @return The natural logarithm of the magnitude of the gamma function of x.
 *
 * @globals
 * None.
 *
 * @locals
 * None.
 *
 * @hlr
 * - @hlrid{HLRQ_LIBM_E_LGAMMAF_R___IEEE754_LGAMMAF_R_01}: If @p x is finite and
 *   not zero or a negative integer, and the natural logarithm of the magnitude
 *   of the gamma function of @p x is not greater than the largest finite float,
 *   @p{__ieee754_lgammaf_r()} shall return that logarithm within 2 ulp of the
 *   exact value when the rounding direction is to nearest.
 *   @traced_from{SRQ_LIBM_ERF_003, SRQ_LIBM_GEN_007}
 *   @traces_to{LLRQ_LIBM_E_LGAMMAF_R___IEEE754_LGAMMAF_R_01}
 * - @hlrid{HLRQ_LIBM_E_LGAMMAF_R___IEEE754_LGAMMAF_R_02}: If @p x is 1 or 2,
 *   @p{__ieee754_lgammaf_r()} shall return +0.
 *   @traced_from{SRQ_LIBM_ERF_003}
 *   @traces_to{LLRQ_LIBM_E_LGAMMAF_R___IEEE754_LGAMMAF_R_01}
 * - @hlrid{HLRQ_LIBM_E_LGAMMAF_R___IEEE754_LGAMMAF_R_03}: If @p x is +0, -0 or
 *   a negative integer, @p{__ieee754_lgammaf_r()} shall return @p{HUGE_VALF}
 *   and raise @p{FE_DIVBYZERO}.
 *   @traced_from{SRQ_LIBM_ERF_003}
 *   @traces_to{LLRQ_LIBM_E_LGAMMAF_R___IEEE754_LGAMMAF_R_01}
 * - @hlrid{HLRQ_LIBM_E_LGAMMAF_R___IEEE754_LGAMMAF_R_04}: If @p x is an
 *   infinity, @p{__ieee754_lgammaf_r()} shall return +infinity.
 *   @traced_from{SRQ_LIBM_ERF_003}
 *   @traces_to{LLRQ_LIBM_E_LGAMMAF_R___IEEE754_LGAMMAF_R_01}
 * - @hlrid{HLRQ_LIBM_E_LGAMMAF_R___IEEE754_LGAMMAF_R_05}: If @p x is a NaN,
 *   @p{__ieee754_lgammaf_r()} shall return a NaN.
 *   @traced_from{SRQ_LIBM_ERF_003}
 *   @traces_to{LLRQ_LIBM_E_LGAMMAF_R___IEEE754_LGAMMAF_R_01}
 * - @hlrid{HLRQ_LIBM_E_LGAMMAF_R___IEEE754_LGAMMAF_R_06}: If @p x is finite and
 *   the natural logarithm of the magnitude of the gamma function of @p x is
 *   greater than the largest finite float, @p{__ieee754_lgammaf_r()} shall
 *   return @p{HUGE_VALF} and raise @p{FE_OVERFLOW}, when the rounding direction
 *   is to nearest.
 *   @traced_from{SRQ_LIBM_ERF_003}
 *   @traces_to{LLRQ_LIBM_E_LGAMMAF_R___IEEE754_LGAMMAF_R_01}
 * - @hlrid{HLRQ_LIBM_E_LGAMMAF_R___IEEE754_LGAMMAF_R_07}: If @p x is +0,
 *   positive, an infinity, a NaN, a negative integer, or negative with a
 *   positive gamma function, @p{__ieee754_lgammaf_r()} shall store 1 in the
 *   object that @p signgamp points to.
 *   @traced_from{SRQ_LIBM_ERF_003}
 *   @traces_to{LLRQ_LIBM_E_LGAMMAF_R___IEEE754_LGAMMAF_R_01}
 * - @hlrid{HLRQ_LIBM_E_LGAMMAF_R___IEEE754_LGAMMAF_R_08}: If @p x is -0, or
 *   negative, not an integer and with a negative gamma function,
 *   @p{__ieee754_lgammaf_r()} shall store -1 in the object that @p signgamp
 *   points to.
 *   @traced_from{SRQ_LIBM_ERF_003}
 *   @traces_to{LLRQ_LIBM_E_LGAMMAF_R___IEEE754_LGAMMAF_R_01}
 *
 * @llr
 * - @llrid{LLRQ_LIBM_E_LGAMMAF_R___IEEE754_LGAMMAF_R_01}:
 *   @p{__ieee754_lgammaf_r()} shall call @p{__ieee754_lgamma_r()} once with
 *   @p x converted to a double and @p signgamp, and return its result converted
 *   to a float, rounded in the current rounding direction.
 *   @traced_from{HLRQ_LIBM_E_LGAMMAF_R___IEEE754_LGAMMAF_R_01,
 *     HLRQ_LIBM_E_LGAMMAF_R___IEEE754_LGAMMAF_R_02,
 *     HLRQ_LIBM_E_LGAMMAF_R___IEEE754_LGAMMAF_R_03,
 *     HLRQ_LIBM_E_LGAMMAF_R___IEEE754_LGAMMAF_R_04,
 *     HLRQ_LIBM_E_LGAMMAF_R___IEEE754_LGAMMAF_R_05,
 *     HLRQ_LIBM_E_LGAMMAF_R___IEEE754_LGAMMAF_R_06,
 *     HLRQ_LIBM_E_LGAMMAF_R___IEEE754_LGAMMAF_R_07,
 *     HLRQ_LIBM_E_LGAMMAF_R___IEEE754_LGAMMAF_R_08}
 *
 * @design
 * 1. Call @p{__ieee754_lgamma_r()} with the arguments @p{(double)x} and
 *    @p signgamp, and return its result converted to @p{float}.
 *    @llrref{LLRQ_LIBM_E_LGAMMAF_R___IEEE754_LGAMMAF_R_01}
 *
 * @calls
 * - `__ieee754_lgamma_r()`
 */
float
__ieee754_lgammaf_r(float x, int *signgamp)
{
	return (float)__ieee754_lgamma_r((double)x, signgamp);
}
