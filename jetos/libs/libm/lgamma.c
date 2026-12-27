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
 * lgamma().
 * Modified by Kirill Brazhnikov, 2026-12-24: one space on each side of the
 * binary operators; the bodies of if, else and loops are in braces.
 * Modified by Kirill Brazhnikov, 2026-12-27: the comments use the present names
 * of the libraries.
 * The modifications are distributed under the POK licence
 * (BSD-2-Clause, see POK-LICENSE).
 */

/* @(#)w_lgamma.c 5.1 93/09/24 */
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
 * lgamma() of libm (fdlibm, from Sun Microsystems).
 */

/* double lgamma(double x)
 * Return the logarithm of the Gamma function of x.
 *
 * Method: call __ieee754_lgamma_r
 */

#include <math.h>
#include "math_private.h"

/**
 * @funcname lgamma
 *
 * @description
 * Computes the natural logarithm of the magnitude of the gamma function of x
 * and stores the sign of the gamma function in @p{signgam} (C standard): the
 * wrapper of @p{__ieee754_lgamma_r()}.
 *
 * @params
 * @table
 * @row{x, double, [in] The argument.}
 * @endtable
 *
 * @return The natural logarithm of the magnitude of the gamma function of x.
 *
 * @globals
 * @table
 * @row{signgam, int, The sign of the gamma function of the argument of the last
 *   call: 1 or -1.}
 * @endtable
 *
 * @locals
 * None.
 *
 * @hlr
 * - @hlrid{HLRQ_LIBM_LGAMMA_LGAMMA_01}: If @p x is positive and finite, and the
 *   natural logarithm of the magnitude of the gamma function of @p x is not
 *   greater than the largest finite double, @p lgamma() shall return that
 *   logarithm within 3 ulp of the exact value when the rounding direction is to
 *   nearest.
 *   @traced_from{SRQ_LIBM_ERF_003, SRQ_LIBM_GEN_007}
 *   @traces_to{LLRQ_LIBM_LGAMMA_LGAMMA_01}
 * - @hlrid{HLRQ_LIBM_LGAMMA_LGAMMA_02}: If @p x is 1 or 2, @p lgamma() shall
 *   return +0.
 *   @traced_from{SRQ_LIBM_ERF_003}
 *   @traces_to{LLRQ_LIBM_LGAMMA_LGAMMA_01}
 * - @hlrid{HLRQ_LIBM_LGAMMA_LGAMMA_03}: If @p x is +0, -0 or a negative
 *   integer, @p lgamma() shall return @p{HUGE_VAL} and raise @p{FE_DIVBYZERO}.
 *   @traced_from{SRQ_LIBM_ERF_003}
 *   @traces_to{LLRQ_LIBM_LGAMMA_LGAMMA_01}
 * - @hlrid{HLRQ_LIBM_LGAMMA_LGAMMA_04}: If @p x is an infinity, @p lgamma()
 *   shall return +infinity.
 *   @traced_from{SRQ_LIBM_ERF_003}
 *   @traces_to{LLRQ_LIBM_LGAMMA_LGAMMA_01}
 * - @hlrid{HLRQ_LIBM_LGAMMA_LGAMMA_05}: If @p x is a NaN, @p lgamma() shall
 *   return a NaN.
 *   @traced_from{SRQ_LIBM_ERF_003}
 *   @traces_to{LLRQ_LIBM_LGAMMA_LGAMMA_01}
 * - @hlrid{HLRQ_LIBM_LGAMMA_LGAMMA_06}: If @p x is finite and the natural
 *   logarithm of the magnitude of the gamma function of @p x is greater than
 *   the largest finite double, @p lgamma() shall return @p{HUGE_VAL} and raise
 *   @p{FE_OVERFLOW}, when the rounding direction is to nearest.
 *   @traced_from{SRQ_LIBM_ERF_003}
 *   @traces_to{LLRQ_LIBM_LGAMMA_LGAMMA_01}
 * - @hlrid{HLRQ_LIBM_LGAMMA_LGAMMA_07}: If @p x is +0, positive, an infinity, a
 *   NaN, a negative integer, or negative with a positive gamma function,
 *   @p lgamma() shall store 1 in @p{signgam}.
 *   @traced_from{SRQ_LIBM_ERF_003}
 *   @traces_to{LLRQ_LIBM_LGAMMA_LGAMMA_01}
 * - @hlrid{HLRQ_LIBM_LGAMMA_LGAMMA_08}: If @p x is -0, or negative, not an
 *   integer and with a negative gamma function, @p lgamma() shall store -1 in
 *   @p{signgam}.
 *   @traced_from{SRQ_LIBM_ERF_003}
 *   @traces_to{LLRQ_LIBM_LGAMMA_LGAMMA_01}
 * - @hlrid{HLRQ_LIBM_LGAMMA_LGAMMA_09}: If @p x is negative, finite and not an
 *   integer, @p lgamma() shall return the natural logarithm of the magnitude of
 *   the gamma function of @p x with an error not greater than 4 ulp of the
 *   largest of 1, the magnitude of that logarithm and the magnitude of the
 *   natural logarithm of the magnitude of the gamma function of @p{-x}, when
 *   the rounding direction is to nearest.
 *   @traced_from{SRQ_LIBM_ERF_003, SRQ_LIBM_GEN_007}
 *   @traces_to{LLRQ_LIBM_LGAMMA_LGAMMA_01}
 *
 * @llr
 * - @llrid{LLRQ_LIBM_LGAMMA_LGAMMA_01}: @p lgamma() shall call
 *   @p{__ieee754_lgamma_r()} once with @p x and the address of @p{signgam}, and
 *   return its result.
 *   @traced_from{HLRQ_LIBM_LGAMMA_LGAMMA_01, HLRQ_LIBM_LGAMMA_LGAMMA_02,
 *     HLRQ_LIBM_LGAMMA_LGAMMA_03, HLRQ_LIBM_LGAMMA_LGAMMA_04,
 *     HLRQ_LIBM_LGAMMA_LGAMMA_05, HLRQ_LIBM_LGAMMA_LGAMMA_06,
 *     HLRQ_LIBM_LGAMMA_LGAMMA_07, HLRQ_LIBM_LGAMMA_LGAMMA_08,
 *     HLRQ_LIBM_LGAMMA_LGAMMA_09}
 *
 * @design
 * 1. Call @p{__ieee754_lgamma_r()} with the arguments @p x and the address of
 *    @p{signgam}, and return its result. @llrref{LLRQ_LIBM_LGAMMA_LGAMMA_01}
 *
 * @calls
 * - `__ieee754_lgamma_r()`
 */
double
lgamma(double x)
{
#ifdef _IEEE_LIBM
	return __ieee754_lgamma_r(x,&signgam);
#else
        double y;
        y = __ieee754_lgamma_r(x,&signgam);
        if(_LIB_VERSION == _IEEE_) {
            return y;
        }
        if(!finite(y) && finite(x)) {
            if(floor(x) == x && x <= 0.0) {
                return __kernel_standard(x,x,15); /* lgamma pole */
            } else {
                return __kernel_standard(x,x,14); /* lgamma overflow */
            }
        } else {
            return y;
        }
#endif
}
