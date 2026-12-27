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
 * option; high and low level requirements of jn() and yn().
 * Modified by Kirill Brazhnikov, 2026-12-24: one space on each side of the
 * binary operators, also in the code that the comments quote; the bodies of if,
 * else and loops are in braces.
 * Modified by Kirill Brazhnikov, 2026-12-27: the comments use the present names
 * of the libraries.
 * The modifications are distributed under the POK licence
 * (BSD-2-Clause, see POK-LICENSE).
 */

/* @(#)w_jn.c 5.1 93/09/24 */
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
 * jn() and yn() of libm (fdlibm, from Sun Microsystems).
 */

/*
 * wrapper jn(int n, double x), yn(int n, double x)
 * floating point Bessel's function of the 1st and 2nd kind
 * of order n
 *
 * Special cases:
 *	y0(0)=y1(0)=yn(n,0) = -inf with division by zero signal;
 *	y0(-ve)=y1(-ve)=yn(n,-ve) are NaN with invalid signal.
 * Note 2. About jn(n,x), yn(n,x)
 *	For n=0, j0(x) is called,
 *	for n=1, j1(x) is called,
 *	for n<x, forward recursion us used starting
 *	from values of j0(x) and j1(x).
 *	for n>x, a continued fraction approximation to
 *	j(n,x)/j(n-1,x) is evaluated and then backward
 *	recursion is used starting from a supposed value
 *	for j(n,x). The resulting value of j(0,x) is
 *	compared with the actual value to correct the
 *	supposed value of j(n,x).
 *
 *	yn(n,x) is similar in all respects, except
 *	that forward recursion is used for all
 *	values of n>1.
 *
 */

#include <math.h>
#include "math_private.h"

/**
 * @funcname jn
 *
 * @description
 * Computes the Bessel function of the first kind of order n of x (POSIX, XSI
 * option): the wrapper of @p{__ieee754_jn()}.
 *
 * @params
 * @table
 * @row{n, int, [in] The order.}
 * @row{x, double, [in] The argument.}
 * @endtable
 *
 * @return The Bessel function of the first kind of order n of x.
 *
 * @globals
 * None.
 *
 * @locals
 * None.
 *
 * @hlr
 * - @hlrid{HLRQ_LIBM_JN_JN_01}: If @p n is -1, 0 or 1 and the magnitude of @p x
 *   is less than 0.5, @p jn() shall return the Bessel function of the first
 *   kind of order @p n of @p x within 1 ulp of the exact value when the
 *   rounding direction is to nearest.
 *   @traced_from{SRQ_LIBM_BESSEL_001, SRQ_LIBM_GEN_007}
 *   @traces_to{LLRQ_LIBM_JN_JN_01}
 * - @hlrid{HLRQ_LIBM_JN_JN_02}: If @p n is -1, 0 or 1 and @p x is finite with a
 *   magnitude of at least 0.5, @p jn() shall return the Bessel function of the
 *   first kind of order @p n of @p x with an error not greater than 5 ulp of
 *   the larger of the magnitude of the exact value and @p{sqrt(2 / (pi *
 *   |x|))}, the amplitude of its oscillation, when the rounding direction is to
 *   nearest.
 *   @traced_from{SRQ_LIBM_BESSEL_001, SRQ_LIBM_GEN_007}
 *   @traces_to{LLRQ_LIBM_JN_JN_01}
 * - @hlrid{HLRQ_LIBM_JN_JN_03}: If the magnitude of @p n is at least 2 and the
 *   magnitude of @p x is less than that of @p n, @p jn() shall return the
 *   Bessel function of the first kind of order @p n of @p x within @p{|n| + 5}
 *   ulp of the exact value when the rounding direction is to nearest.
 *   @traced_from{SRQ_LIBM_BESSEL_001, SRQ_LIBM_GEN_007}
 *   @traces_to{LLRQ_LIBM_JN_JN_01}
 * - @hlrid{HLRQ_LIBM_JN_JN_04}: If the magnitude of @p n is at least 2 and @p x
 *   is finite with a magnitude of at least that of @p n, @p jn() shall return
 *   the Bessel function of the first kind of order @p n of @p x with an error
 *   not greater than @p{|n| + 5} ulp of the larger of the magnitude of the
 *   exact value and @p{sqrt(2 / (pi * |x|))}, the amplitude of its oscillation,
 *   when the rounding direction is to nearest.
 *   @traced_from{SRQ_LIBM_BESSEL_001, SRQ_LIBM_GEN_007}
 *   @traces_to{LLRQ_LIBM_JN_JN_01}
 * - @hlrid{HLRQ_LIBM_JN_JN_05}: If @p x is +0 or -0 and @p n is 0, @p jn()
 *   shall return 1.
 *   @traced_from{SRQ_LIBM_BESSEL_001}
 *   @traces_to{LLRQ_LIBM_JN_JN_01}
 * - @hlrid{HLRQ_LIBM_JN_JN_06}: If @p x is +0 or -0 and @p n is even and not 0,
 *   @p jn() shall return +0.
 *   @traced_from{SRQ_LIBM_BESSEL_001}
 *   @traces_to{LLRQ_LIBM_JN_JN_01}
 * - @hlrid{HLRQ_LIBM_JN_JN_07}: If @p x is +0 or -0 and @p n is odd and
 *   positive, @p jn() shall return @p x.
 *   @traced_from{SRQ_LIBM_BESSEL_001}
 *   @traces_to{LLRQ_LIBM_JN_JN_01}
 * - @hlrid{HLRQ_LIBM_JN_JN_08}: If @p x is +0 or -0 and @p n is odd and
 *   negative, @p jn() shall return @p{-x}.
 *   @traced_from{SRQ_LIBM_BESSEL_001}
 *   @traces_to{LLRQ_LIBM_JN_JN_01}
 * - @hlrid{HLRQ_LIBM_JN_JN_09}: If @p x is +infinity, @p jn() shall return +0.
 *   @traced_from{SRQ_LIBM_BESSEL_001}
 *   @traces_to{LLRQ_LIBM_JN_JN_01}
 * - @hlrid{HLRQ_LIBM_JN_JN_10}: If @p x is -infinity and @p n is odd and
 *   positive, @p jn() shall return -0.
 *   @traced_from{SRQ_LIBM_BESSEL_001}
 *   @traces_to{LLRQ_LIBM_JN_JN_01}
 * - @hlrid{HLRQ_LIBM_JN_JN_11}: If @p x is -infinity and @p n is even or
 *   negative, @p jn() shall return +0.
 *   @traced_from{SRQ_LIBM_BESSEL_001}
 *   @traces_to{LLRQ_LIBM_JN_JN_01}
 * - @hlrid{HLRQ_LIBM_JN_JN_12}: If @p x is a NaN, @p jn() shall return a NaN.
 *   @traced_from{SRQ_LIBM_BESSEL_001}
 *   @traces_to{LLRQ_LIBM_JN_JN_01}
 *
 * @llr
 * - @llrid{LLRQ_LIBM_JN_JN_01}: @p jn() shall call @p{__ieee754_jn()} once with
 *   @p n and @p x, and return its result.
 *   @traced_from{HLRQ_LIBM_JN_JN_01, HLRQ_LIBM_JN_JN_02, HLRQ_LIBM_JN_JN_03,
 *     HLRQ_LIBM_JN_JN_04, HLRQ_LIBM_JN_JN_05, HLRQ_LIBM_JN_JN_06,
 *     HLRQ_LIBM_JN_JN_07, HLRQ_LIBM_JN_JN_08, HLRQ_LIBM_JN_JN_09,
 *     HLRQ_LIBM_JN_JN_10, HLRQ_LIBM_JN_JN_11, HLRQ_LIBM_JN_JN_12}
 *
 * @design
 * 1. Call @p{__ieee754_jn()} with the arguments @p n and @p x, and return its
 *    result. @llrref{LLRQ_LIBM_JN_JN_01}
 *
 * @calls
 * - `__ieee754_jn()`
 */
double
jn(int n, double x)	/* wrapper jn */
{
#ifdef _IEEE_LIBM
	return __ieee754_jn(n,x);
#else
	double z;
	z = __ieee754_jn(n,x);
	if(_LIB_VERSION == _IEEE_ || isnan(x) ) {
	    return z;
	}
	if(fabs(x) > X_TLOSS) {
	    return __kernel_standard((double)n,x,38); /* jn(|x|>X_TLOSS,n) */
	} else {
	    return z;
	}
#endif
}

/**
 * @funcname yn
 *
 * @description
 * Computes the Bessel function of the second kind of order n of x (POSIX, XSI
 * option): the wrapper of @p{__ieee754_yn()}.
 *
 * @params
 * @table
 * @row{n, int, [in] The order.}
 * @row{x, double, [in] The argument.}
 * @endtable
 *
 * @return The Bessel function of the second kind of order n of x.
 *
 * @globals
 * None.
 *
 * @locals
 * None.
 *
 * @hlr
 * - @hlrid{HLRQ_LIBM_JN_YN_01}: If @p n is -1, 0 or 1, @p x is positive and
 *   less than 0.5, and the magnitude of the Bessel function of the second kind
 *   of order @p n of @p x is not greater than the largest finite double,
 *   @p yn() shall return that function within 4 ulp of the exact value when the
 *   rounding direction is to nearest.
 *   @traced_from{SRQ_LIBM_BESSEL_002, SRQ_LIBM_GEN_007}
 *   @traces_to{LLRQ_LIBM_JN_YN_01}
 * - @hlrid{HLRQ_LIBM_JN_YN_02}: If @p n is -1, 0 or 1 and @p x is finite and at
 *   least 0.5, @p yn() shall return the Bessel function of the second kind of
 *   order @p n of @p x with an error not greater than 5 ulp of the larger of
 *   the magnitude of the exact value and @p{sqrt(2 / (pi * |x|))}, the
 *   amplitude of its oscillation, when the rounding direction is to nearest.
 *   @traced_from{SRQ_LIBM_BESSEL_002, SRQ_LIBM_GEN_007}
 *   @traces_to{LLRQ_LIBM_JN_YN_01}
 * - @hlrid{HLRQ_LIBM_JN_YN_03}: If the magnitude of @p n is at least 2, @p x is
 *   positive and less than the magnitude of @p n, and the magnitude of the
 *   Bessel function of the second kind of order @p n of @p x is not greater
 *   than half the largest finite double, @p yn() shall return that function
 *   within @p{|n| + 5} ulp of the exact value when the rounding direction is to
 *   nearest.
 *   @traced_from{SRQ_LIBM_BESSEL_002, SRQ_LIBM_GEN_007}
 *   @traces_to{LLRQ_LIBM_JN_YN_01}
 * - @hlrid{HLRQ_LIBM_JN_YN_04}: If the magnitude of @p n is at least 2 and @p x
 *   is finite and at least the magnitude of @p n, @p yn() shall return the
 *   Bessel function of the second kind of order @p n of @p x with an error not
 *   greater than @p{|n| + 5} ulp of the larger of the magnitude of the exact
 *   value and @p{sqrt(2 / (pi * |x|))}, the amplitude of its oscillation, when
 *   the rounding direction is to nearest.
 *   @traced_from{SRQ_LIBM_BESSEL_002, SRQ_LIBM_GEN_007}
 *   @traces_to{LLRQ_LIBM_JN_YN_01}
 * - @hlrid{HLRQ_LIBM_JN_YN_05}: If @p x is +0 or -0 and @p n is not both
 *   negative and odd, @p yn() shall return @p{-HUGE_VAL} and raise
 *   @p{FE_DIVBYZERO}.
 *   @traced_from{SRQ_LIBM_BESSEL_002}
 *   @traces_to{LLRQ_LIBM_JN_YN_01}
 * - @hlrid{HLRQ_LIBM_JN_YN_06}: If @p x is +0 or -0 and @p n is negative and
 *   odd, @p yn() shall return @p{HUGE_VAL} and raise @p{FE_DIVBYZERO}.
 *   @traced_from{SRQ_LIBM_BESSEL_002}
 *   @traces_to{LLRQ_LIBM_JN_YN_01}
 * - @hlrid{HLRQ_LIBM_JN_YN_07}: If @p x is less than 0, @p yn() shall return a
 *   NaN and raise @p{FE_INVALID}.
 *   @traced_from{SRQ_LIBM_BESSEL_002}
 *   @traces_to{LLRQ_LIBM_JN_YN_01}
 * - @hlrid{HLRQ_LIBM_JN_YN_08}: If @p x is +infinity, @p yn() shall return +0.
 *   @traced_from{SRQ_LIBM_BESSEL_002}
 *   @traces_to{LLRQ_LIBM_JN_YN_01}
 * - @hlrid{HLRQ_LIBM_JN_YN_09}: If @p x is a NaN, @p yn() shall return a NaN.
 *   @traced_from{SRQ_LIBM_BESSEL_002}
 *   @traces_to{LLRQ_LIBM_JN_YN_01}
 * - @hlrid{HLRQ_LIBM_JN_YN_10}: If @p x is positive and the Bessel function of
 *   the second kind of order @p n of @p x is less than minus the largest finite
 *   double, @p yn() shall return @p{-HUGE_VAL} and raise @p{FE_OVERFLOW}, when
 *   the rounding direction is to nearest.
 *   @traced_from{SRQ_LIBM_BESSEL_002}
 *   @traces_to{LLRQ_LIBM_JN_YN_01}
 * - @hlrid{HLRQ_LIBM_JN_YN_11}: If @p x is positive and the Bessel function of
 *   the second kind of order @p n of @p x is greater than the largest finite
 *   double, @p yn() shall return @p{HUGE_VAL} and raise @p{FE_OVERFLOW}, when
 *   the rounding direction is to nearest.
 *   @traced_from{SRQ_LIBM_BESSEL_002}
 *   @traces_to{LLRQ_LIBM_JN_YN_01}
 * - @hlrid{HLRQ_LIBM_JN_YN_12}: If the magnitude of @p n is at least 2, @p x is
 *   positive and the magnitude of the Bessel function of the second kind of
 *   order @p n of @p x is greater than half the largest finite double and not
 *   greater than the largest finite double, @p yn() shall return a value with
 *   the sign of that function and a magnitude of at least half the largest
 *   finite double, when the rounding direction is to nearest.
 *   @traced_from{SRQ_LIBM_BESSEL_002}
 *   @traces_to{LLRQ_LIBM_JN_YN_01}
 *
 * @llr
 * - @llrid{LLRQ_LIBM_JN_YN_01}: @p yn() shall call @p{__ieee754_yn()} once with
 *   @p n and @p x, and return its result.
 *   @traced_from{HLRQ_LIBM_JN_YN_01, HLRQ_LIBM_JN_YN_02, HLRQ_LIBM_JN_YN_03,
 *     HLRQ_LIBM_JN_YN_04, HLRQ_LIBM_JN_YN_05, HLRQ_LIBM_JN_YN_06,
 *     HLRQ_LIBM_JN_YN_07, HLRQ_LIBM_JN_YN_08, HLRQ_LIBM_JN_YN_09,
 *     HLRQ_LIBM_JN_YN_10, HLRQ_LIBM_JN_YN_11, HLRQ_LIBM_JN_YN_12}
 *
 * @design
 * 1. Call @p{__ieee754_yn()} with the arguments @p n and @p x, and return its
 *    result. @llrref{LLRQ_LIBM_JN_YN_01}
 *
 * @calls
 * - `__ieee754_yn()`
 */
double
yn(int n, double x)	/* wrapper yn */
{
#ifdef _IEEE_LIBM
	return __ieee754_yn(n,x);
#else
	double z;
	z = __ieee754_yn(n,x);
	if(_LIB_VERSION == _IEEE_ || isnan(x) ) {
	    return z;
	}
        if(x <= 0.0){
                if(x == 0.0) {
                    /* d= -one/(x-x); */
                    return __kernel_standard((double)n,x,12);
                } else {
                    /* d = zero/(x-x); */
                    return __kernel_standard((double)n,x,13);
                }
        }
	if(x > X_TLOSS) {
	    return __kernel_standard((double)n,x,39); /* yn(x>X_TLOSS,n) */
	} else {
	    return z;
	}
#endif
}
