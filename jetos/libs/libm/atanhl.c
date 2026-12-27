/* from: FreeBSD: head/lib/msun/src/e_atanh.c 176451 2008-02-22 02:30:36Z das */

/*
 * ====================================================
 * Copyright (C) 1993 by Sun Microsystems, Inc. All rights reserved.
 * Copyright (C) 2026 Kirill Brazhnikov <agamemnon886@gmail.com>
 *
 * Developed at SunSoft, a Sun Microsystems, Inc. business.
 * Permission to use, copy, modify, and distribute this
 * software is freely granted, provided that this notice 
 * is preserved.
 * ====================================================
 *
 * Modified by Kirill Brazhnikov, 2026-12-20: ported from FreeBSD
 * lib/msun/src/e_atanhl.c (main, 2813ca7d2514) to libpok's mathematical
 * library, as atanhl.c, shared by the two long double formats: ENTERI() and
 * RETURNI(), which do nothing on x86_64 and arm64, are left out (a plain
 * return) and so is <ieeefp.h>, for i386; BIAS is LDBL_EXP_BIAS of
 * math_private.h, and the threshold of the format (EXP_TINY), added to it, is
 * LDBL_INVHYP_TINY of libpok/libm/<arch>/_fpmath.h; the checks of the long
 * double format (#error), which <arch>/_fpmath.h makes, are left out; the empty
 * comment line at the end of Sun's notice is removed, and so is the space at
 * the end of a line of code; the alias of the binary128 name
 * (__weak_reference), which libpok doesn't have, is left out; the file and the
 * function have Doxygen headers, with their requirements.
 *
 * Modified by Kirill Brazhnikov, 2026-12-24: one space on each side of the
 * binary operators, also in the code that the comments quote; the bodies of if,
 * else and loops are in braces; if and else instead of the conditional
 * operator.
 *
 * Modified by Kirill Brazhnikov, 2026-12-27: the comments use the present names
 * of the libraries.
 */

/*
 * See e_atanh.c for complete comments.
 *
 * Converted to long double by David Schultz <das@FreeBSD.ORG> and
 * Bruce D. Evans.
 */

/**
 * @file
 * atanhl() of libm, for both long double formats (FreeBSD msun, from fdlibm of
 * Sun Microsystems).
 */

#include <float.h>
#include <math.h>
#include <stdint.h>

#include "fpmath.h"
#include "math_private.h"

static const double one = 1.0, huge = 1e300;
static const double zero = 0.0;

/**
 * @funcname atanhl
 *
 * @description
 * Computes the inverse hyperbolic tangent of x (C standard), for a long double,
 * as the double atanh() does: 1 and -1 give an infinity with the sign of x, the
 * numbers greater than 1 in magnitude, the infinities and the NaNs a NaN; below
 * 2^-34 (x86_64) or 2^-58 (arm64) in magnitude, x itself; otherwise, with x
 * replaced by its magnitude, log1p(2x + 2x*x/(1 - x))/2 below 0.5 and
 * log1p(2x/(1 - x))/2 from 0.5; the sign of x is given back.
 *
 * @params
 * @table
 * @row{x, long double, [in] The argument.}
 * @endtable
 *
 * @return The inverse hyperbolic tangent of x, an infinity or a NaN.
 *
 * @globals
 * @table
 * @row{one, const double, 1.0}
 * @row{huge, const double, 1.0e300, whose sum with a tiny @p x raises the
 *   inexact exception}
 * @row{zero, const double, 0.0, the divisor of the infinite results}
 * @endtable
 *
 * @locals
 * @table
 * @row{t, long double, Twice the magnitude of @p x, then the inverse hyperbolic
 *   tangent of the magnitude of @p x}
 * @row{hx, uint16_t, The bits of the sign and the exponent of @p x}
 * @row{ix, uint16_t, The bits of the exponent of @p x}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBM_ATANHL_ATANHL_01}: If the magnitude of @p x is less than
 *   1, @p atanhl() shall return the inverse hyperbolic tangent of @p x, within
 *   2 ulp of the exact value when the rounding direction is to nearest.
 *   @traced_from{SRQ_LIBM_HYP_003, SRQ_LIBM_GEN_007}
 *   @traces_to{LLRQ_LIBM_ATANHL_ATANHL_03, LLRQ_LIBM_ATANHL_ATANHL_04,
 *     LLRQ_LIBM_ATANHL_ATANHL_05, LLRQ_LIBM_ATANHL_ATANHL_06,
 *     LLRQ_LIBM_ATANHL_ATANHL_07}
 * - @hlrid{HLRQ_LIBM_ATANHL_ATANHL_02}: If @p x is +0 or -0, @p atanhl() shall
 *   return @p x.
 *   @traced_from{SRQ_LIBM_HYP_003}
 *   @traces_to{LLRQ_LIBM_ATANHL_ATANHL_03}
 * - @hlrid{HLRQ_LIBM_ATANHL_ATANHL_03}: If @p x is 1 or -1, @p atanhl() shall
 *   return @p{HUGE_VALL} with the sign of @p x and raise @p{FE_DIVBYZERO}.
 *   @traced_from{SRQ_LIBM_HYP_003}
 *   @traces_to{LLRQ_LIBM_ATANHL_ATANHL_01}
 * - @hlrid{HLRQ_LIBM_ATANHL_ATANHL_04}: If @p x is a number of magnitude
 *   greater than 1 or an infinity, @p atanhl() shall return a NaN and raise
 *   @p{FE_INVALID}.
 *   @traced_from{SRQ_LIBM_HYP_003}
 *   @traces_to{LLRQ_LIBM_ATANHL_ATANHL_02}
 * - @hlrid{HLRQ_LIBM_ATANHL_ATANHL_05}: If @p x is a NaN, @p atanhl() shall
 *   return a NaN.
 *   @traced_from{SRQ_LIBM_HYP_003}
 *   @traces_to{LLRQ_LIBM_ATANHL_ATANHL_02}
 *
 * @llr
 * - @llrid{LLRQ_LIBM_ATANHL_ATANHL_01}: If @p ix, the bits of the exponent of
 *   @p x (@p{hx & 0x7fff}, with @p hx the bits of the sign and the exponent
 *   from @p{GET_LDBL_EXPSIGN()}), is at least @p{0x3fff} and the result of
 *   @p fabsl() called once with @p x is 1 (@p x is 1 or -1), @p atanhl() shall
 *   return @p{x / zero}.
 *   @traced_from{HLRQ_LIBM_ATANHL_ATANHL_03}
 * - @llrid{LLRQ_LIBM_ATANHL_ATANHL_02}: If @p ix is at least @p{0x3fff} and the
 *   result of @p fabsl() called once with @p x is not 1 (@p x is a number of
 *   magnitude greater than 1, an infinity or a NaN), @p atanhl() shall return
 *   @p{(x - x) / (x - x)}.
 *   @traced_from{HLRQ_LIBM_ATANHL_ATANHL_04, HLRQ_LIBM_ATANHL_ATANHL_05}
 * - @llrid{LLRQ_LIBM_ATANHL_ATANHL_03}: If @p ix is less than
 *   @p{LDBL_INVHYP_TINY} and @p{(huge + x)} is greater than @p zero,
 *   @p atanhl() shall return @p x.
 *   @traced_from{HLRQ_LIBM_ATANHL_ATANHL_01, HLRQ_LIBM_ATANHL_ATANHL_02}
 * - @llrid{LLRQ_LIBM_ATANHL_ATANHL_04}: If @p ix is at least
 *   @p{LDBL_INVHYP_TINY} and less than @p{0x3ffe}, @p atanhl() shall set @p x
 *   to its magnitude with @p{SET_LDBL_EXPSIGN()}, call @p log1pl() once with
 *   @p{t + t * x / (one - x)}, with @p t @p{x + x}, and set @p t to half the
 *   result.
 *   @traced_from{HLRQ_LIBM_ATANHL_ATANHL_01}
 * - @llrid{LLRQ_LIBM_ATANHL_ATANHL_05}: If @p ix is at least @p{0x3ffe} and
 *   less than @p{0x3fff}, @p atanhl() shall set @p x to its magnitude with
 *   @p{SET_LDBL_EXPSIGN()}, call @p log1pl() once with @p{(x + x) / (one - x)}
 *   and set @p t to half the result.
 *   @traced_from{HLRQ_LIBM_ATANHL_ATANHL_01}
 * - @llrid{LLRQ_LIBM_ATANHL_ATANHL_06}: If @p ix is at least
 *   @p{LDBL_INVHYP_TINY} and less than @p{0x3fff} and @p{(hx & 0x8000)} is 0,
 *   @p atanhl() shall return @p t.
 *   @traced_from{HLRQ_LIBM_ATANHL_ATANHL_01}
 * - @llrid{LLRQ_LIBM_ATANHL_ATANHL_07}: If @p ix is at least
 *   @p{LDBL_INVHYP_TINY} and less than @p{0x3fff} and @p{(hx & 0x8000)} is not
 *   0, @p atanhl() shall return @p{-t}.
 *   @traced_from{HLRQ_LIBM_ATANHL_ATANHL_01}
 *
 * @design
 * 1. Use the macro @p{GET_LDBL_EXPSIGN()} with the arguments @p hx and @p x.
 *    @llrref{LLRQ_LIBM_ATANHL_ATANHL_01}, @llrref{LLRQ_LIBM_ATANHL_ATANHL_02},
 *    @llrref{LLRQ_LIBM_ATANHL_ATANHL_03}, @llrref{LLRQ_LIBM_ATANHL_ATANHL_04},
 *    @llrref{LLRQ_LIBM_ATANHL_ATANHL_05}, @llrref{LLRQ_LIBM_ATANHL_ATANHL_06},
 *    @llrref{LLRQ_LIBM_ATANHL_ATANHL_07}
 * 2. Set @p ix to @p{hx & 0x7fff}. @llrref{LLRQ_LIBM_ATANHL_ATANHL_01},
 *    @llrref{LLRQ_LIBM_ATANHL_ATANHL_02}, @llrref{LLRQ_LIBM_ATANHL_ATANHL_03},
 *    @llrref{LLRQ_LIBM_ATANHL_ATANHL_04}, @llrref{LLRQ_LIBM_ATANHL_ATANHL_05},
 *    @llrref{LLRQ_LIBM_ATANHL_ATANHL_06}, @llrref{LLRQ_LIBM_ATANHL_ATANHL_07}
 * 3. If @p ix is greater than or equal to @p{0x3fff}:
 *    @llrref{LLRQ_LIBM_ATANHL_ATANHL_01}, @llrref{LLRQ_LIBM_ATANHL_ATANHL_02}
 *    1. If @p{fabsl(x)} is equal to @p 1: @llrref{LLRQ_LIBM_ATANHL_ATANHL_01}
 *       1. Return @p{x / zero}.
 *    2. Otherwise: @llrref{LLRQ_LIBM_ATANHL_ATANHL_02}
 *       1. Return @p{(x - x) / (x - x)}.
 * 4. If @p ix is less than @p{LDBL_INVHYP_TINY} and @p{(huge + x)} is greater
 *    than @p zero: @llrref{LLRQ_LIBM_ATANHL_ATANHL_03}
 *    1. Return @p x.
 * 5. Use the macro @p{SET_LDBL_EXPSIGN()} with the arguments @p x and @p ix.
 *    @llrref{LLRQ_LIBM_ATANHL_ATANHL_04}, @llrref{LLRQ_LIBM_ATANHL_ATANHL_05}
 * 6. If @p ix is less than @p{0x3ffe}: @llrref{LLRQ_LIBM_ATANHL_ATANHL_04}
 *    1. Set @p t to @p{x + x}.
 *    2. Call @p log1pl() with the argument @p{t + t * x / (one - x)}, and set
 *       @p t to @p{0.5} times the result.
 * 7. Otherwise: @llrref{LLRQ_LIBM_ATANHL_ATANHL_05}
 *    1. Call @p log1pl() with the argument @p{(x + x) / (one - x)}, and set
 *       @p t to @p{0.5} times the result.
 * 8. If @p{(hx & 0x8000)} is equal to @p 0: @llrref{LLRQ_LIBM_ATANHL_ATANHL_06}
 *    1. Return @p t.
 * 9. Otherwise: @llrref{LLRQ_LIBM_ATANHL_ATANHL_07}
 *    1. Return @p{-t}.
 *
 * @calls
 * - fabsl()
 * - log1pl()
 */
long double
atanhl(long double x)
{
	long double t;
	uint16_t hx, ix;

	GET_LDBL_EXPSIGN(hx, x);
	ix = hx & 0x7fff;
	if (ix >= 0x3fff) {		/* |x| >= 1, or NaN or misnormal */
	    if (fabsl(x) == 1) {
		return x / zero;
	    } else {
		return (x - x) / (x - x);
	    }
	}
	if (ix < LDBL_INVHYP_TINY && (huge + x) > zero) {
	    return x;			/* x is tiny */
	}
	SET_LDBL_EXPSIGN(x, ix);
	if (ix < 0x3ffe) {		/* |x| < 0.5, or misnormal */
	    t = x + x;
	    t = 0.5 * log1pl(t + t * x / (one - x));
	} else {
	    t = 0.5 * log1pl((x + x) / (one - x));
	}
	if ((hx & 0x8000) == 0) {
	    return t;
	} else {
	    return -t;
	}
}
