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
 * Modified by Kirill Brazhnikov, 2026-12-18: the descriptions name the XSI
 * option; high and low level requirements of j0() and y0().
 * Modified by Kirill Brazhnikov, 2026-12-24: one space on each side of the
 * binary operators, also in the code that the comments quote; the bodies of if,
 * else and loops are in braces.
 * Modified by Kirill Brazhnikov, 2026-12-27: the comments use the present names
 * of the libraries.
 * The modifications are distributed under the POK licence
 * (BSD-2-Clause, see POK-LICENSE).
 */

/* @(#)w_j0.c 5.1 93/09/24 */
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
 * j0() and y0() of libm (fdlibm, from Sun Microsystems).
 */

/*
 * wrapper j0(double x), y0(double x)
 */

#include <math.h>
#include "math_private.h"

/**
 * @funcname j0
 *
 * @description
 * Computes the Bessel function of the first kind of order 0 of x (POSIX, XSI
 * option): the wrapper of @p{__ieee754_j0()}.
 *
 * @params
 * @table
 * @row{x, double, [in] The argument.}
 * @endtable
 *
 * @return The Bessel function of the first kind of order 0 of x.
 *
 * @globals
 * None.
 *
 * @locals
 * None.
 *
 * @hlr
 * - @hlrid{HLRQ_LIBM_J0_J0_01}: If the magnitude of @p x is less than 0.5,
 *   @p j0() shall return the Bessel function of the first kind of order 0 of
 *   @p x within 1 ulp of the exact value when the rounding direction is to
 *   nearest.
 *   @traced_from{SRQ_LIBM_BESSEL_001, SRQ_LIBM_GEN_007}
 *   @traces_to{LLRQ_LIBM_J0_J0_01}
 * - @hlrid{HLRQ_LIBM_J0_J0_02}: If @p x is finite and its magnitude is at least
 *   0.5, @p j0() shall return the Bessel function of the first kind of order 0
 *   of @p x with an error not greater than 5 ulp of the larger of the magnitude
 *   of the exact value and @p{sqrt(2 / (pi * |x|))}, the amplitude of its
 *   oscillation, when the rounding direction is to nearest.
 *   @traced_from{SRQ_LIBM_BESSEL_001, SRQ_LIBM_GEN_007}
 *   @traces_to{LLRQ_LIBM_J0_J0_01}
 * - @hlrid{HLRQ_LIBM_J0_J0_03}: If @p x is +0 or -0, @p j0() shall return 1.
 *   @traced_from{SRQ_LIBM_BESSEL_001}
 *   @traces_to{LLRQ_LIBM_J0_J0_01}
 * - @hlrid{HLRQ_LIBM_J0_J0_04}: If @p x is an infinity, @p j0() shall return
 *   +0.
 *   @traced_from{SRQ_LIBM_BESSEL_001}
 *   @traces_to{LLRQ_LIBM_J0_J0_01}
 * - @hlrid{HLRQ_LIBM_J0_J0_05}: If @p x is a NaN, @p j0() shall return a NaN.
 *   @traced_from{SRQ_LIBM_BESSEL_001}
 *   @traces_to{LLRQ_LIBM_J0_J0_01}
 *
 * @llr
 * - @llrid{LLRQ_LIBM_J0_J0_01}: @p j0() shall call @p{__ieee754_j0()} once with
 *   @p x, and return its result.
 *   @traced_from{HLRQ_LIBM_J0_J0_01, HLRQ_LIBM_J0_J0_02, HLRQ_LIBM_J0_J0_03,
 *     HLRQ_LIBM_J0_J0_04, HLRQ_LIBM_J0_J0_05}
 *
 * @design
 * 1. Call @p{__ieee754_j0()} with the argument @p x, and return its result.
 *    @llrref{LLRQ_LIBM_J0_J0_01}
 *
 * @calls
 * - `__ieee754_j0()`
 */
double
j0(double x)		/* wrapper j0 */
{
#ifdef _IEEE_LIBM
	return __ieee754_j0(x);
#else
	double z = __ieee754_j0(x);
	if(_LIB_VERSION == _IEEE_ || isnan(x)) {
		return z;
	}
	if(fabs(x) > X_TLOSS) {
	        return __kernel_standard(x,x,34); /* j0(|x|>X_TLOSS) */
	} else {
	    return z;
	}
#endif
}

/**
 * @funcname y0
 *
 * @description
 * Computes the Bessel function of the second kind of order 0 of x (POSIX, XSI
 * option): the wrapper of @p{__ieee754_y0()}.
 *
 * @params
 * @table
 * @row{x, double, [in] The argument.}
 * @endtable
 *
 * @return The Bessel function of the second kind of order 0 of x.
 *
 * @globals
 * None.
 *
 * @locals
 * None.
 *
 * @hlr
 * - @hlrid{HLRQ_LIBM_J0_Y0_01}: If @p x is positive and less than 0.5, @p y0()
 *   shall return the Bessel function of the second kind of order 0 of @p x
 *   within 4 ulp of the exact value when the rounding direction is to nearest.
 *   @traced_from{SRQ_LIBM_BESSEL_002, SRQ_LIBM_GEN_007}
 *   @traces_to{LLRQ_LIBM_J0_Y0_01}
 * - @hlrid{HLRQ_LIBM_J0_Y0_02}: If @p x is finite and at least 0.5, @p y0()
 *   shall return the Bessel function of the second kind of order 0 of @p x with
 *   an error not greater than 5 ulp of the larger of the magnitude of the exact
 *   value and @p{sqrt(2 / (pi * |x|))}, the amplitude of its oscillation, when
 *   the rounding direction is to nearest.
 *   @traced_from{SRQ_LIBM_BESSEL_002, SRQ_LIBM_GEN_007}
 *   @traces_to{LLRQ_LIBM_J0_Y0_01}
 * - @hlrid{HLRQ_LIBM_J0_Y0_03}: If @p x is +0 or -0, @p y0() shall return
 *   @p{-HUGE_VAL} and raise @p{FE_DIVBYZERO}.
 *   @traced_from{SRQ_LIBM_BESSEL_002}
 *   @traces_to{LLRQ_LIBM_J0_Y0_01}
 * - @hlrid{HLRQ_LIBM_J0_Y0_04}: If @p x is less than 0, @p y0() shall return a
 *   NaN and raise @p{FE_INVALID}.
 *   @traced_from{SRQ_LIBM_BESSEL_002}
 *   @traces_to{LLRQ_LIBM_J0_Y0_01}
 * - @hlrid{HLRQ_LIBM_J0_Y0_05}: If @p x is +infinity, @p y0() shall return +0.
 *   @traced_from{SRQ_LIBM_BESSEL_002}
 *   @traces_to{LLRQ_LIBM_J0_Y0_01}
 * - @hlrid{HLRQ_LIBM_J0_Y0_06}: If @p x is a NaN, @p y0() shall return a NaN.
 *   @traced_from{SRQ_LIBM_BESSEL_002}
 *   @traces_to{LLRQ_LIBM_J0_Y0_01}
 *
 * @llr
 * - @llrid{LLRQ_LIBM_J0_Y0_01}: @p y0() shall call @p{__ieee754_y0()} once with
 *   @p x, and return its result.
 *   @traced_from{HLRQ_LIBM_J0_Y0_01, HLRQ_LIBM_J0_Y0_02, HLRQ_LIBM_J0_Y0_03,
 *     HLRQ_LIBM_J0_Y0_04, HLRQ_LIBM_J0_Y0_05, HLRQ_LIBM_J0_Y0_06}
 *
 * @design
 * 1. Call @p{__ieee754_y0()} with the argument @p x, and return its result.
 *    @llrref{LLRQ_LIBM_J0_Y0_01}
 *
 * @calls
 * - `__ieee754_y0()`
 */
double
y0(double x)		/* wrapper y0 */
{
#ifdef _IEEE_LIBM
	return __ieee754_y0(x);
#else
	double z;
	z = __ieee754_y0(x);
	if(_LIB_VERSION == _IEEE_ || isnan(x) ) {
		return z;
	}
        if(x <= 0.0){
                if(x == 0.0) {
                    /* d= -one/(x-x); */
                    return __kernel_standard(x,x,8);
                } else {
                    /* d = zero/(x-x); */
                    return __kernel_standard(x,x,9);
                }
        }
	if(x > X_TLOSS) {
	        return __kernel_standard(x,x,35); /* y0(x>X_TLOSS) */
	} else {
	    return z;
	}
#endif
}
