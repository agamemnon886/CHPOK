/* from: FreeBSD: head/lib/msun/src/e_acosh.c 176451 2008-02-22 02:30:36Z das */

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
 * lib/msun/src/e_acoshl.c (main, 2813ca7d2514) to libpok's mathematical
 * library, as acoshl.c, shared by the two long double formats: ENTERI() and
 * RETURNI(), which do nothing on x86_64 and arm64, are left out (a plain
 * return) and so is <ieeefp.h>, for i386; BIAS is LDBL_EXP_BIAS of
 * math_private.h, and the threshold of the format (EXP_LARGE), added to it, is
 * LDBL_INVHYP_LARGE of libpok/libm/<arch>/_fpmath.h; the checks of the long
 * double format (#error), which <arch>/_fpmath.h makes, are left out; ln2 is
 * the long double constant of binary128 for both formats (it rounds to the
 * constant of the 80-bit format, LD80C(), on x86_64), with its hex value on a
 * line of its own above it (80 columns); the empty comment line at the end of
 * Sun's notice is removed, and so is the space at the end of a line of code;
 * for x in (1, 2), the sum of x-1 and the square root s of 2(x-1)+(x-1)^2,
 * which log1pl() took, is u = s+(x-1), rounded, plus its rounding error
 * (x-1)-(u-s), whose logarithm is added as the quotient of the error and 1+u
 * (the error was up to 2.06 ulp near 1; s is not less than x-1); the alias of
 * the binary128 name (__weak_reference), which libpok doesn't have, is left
 * out; the file and the function have Doxygen headers, with their requirements.
 *
 * Modified by Kirill Brazhnikov, 2026-12-24: one space on each side of the
 * binary operators, also in the code that the comments quote; the bodies of if,
 * else and loops are in braces.
 *
 * Modified by Kirill Brazhnikov, 2026-12-27: the comments use the present names
 * of the libraries.
 */

/*
 * See e_acosh.c for complete comments.
 *
 * Converted to long double by David Schultz <das@FreeBSD.ORG> and
 * Bruce D. Evans.
 */

/**
 * @file
 * acoshl() of libm, for both long double formats (FreeBSD msun, from fdlibm of
 * Sun Microsystems).
 */

#include <float.h>
#include <math.h>
#include <stdint.h>

#include "fpmath.h"
#include "math_private.h"

static const double
one = 1.0;

/* 0x162e42fefa39ef35793c7673007e6.0p-113 */
static const long double
ln2 = 6.93147180559945309417232121458176568e-1L;

/**
 * @funcname acoshl
 *
 * @description
 * Computes the inverse hyperbolic cosine of x (C standard), for a long double,
 * as the double acosh() does: the numbers less than 1 give a NaN and 1 gives
 * +0; from 2^34 (x86_64) or 2^58 (arm64), log x + ln 2; from 2 on, log(2x -
 * 1/(x + sqrt(x*x - 1))); in (1, 2), with t = x - 1 and s the square root of
 * 2t + t*t, log1p(t + s), computed as log1p(u) + e/(1 + u), u being s + t
 * rounded and e its rounding error, for accuracy. +infinity gives +infinity and
 * the NaNs a NaN.
 *
 * @params
 * @table
 * @row{x, long double, [in] The argument.}
 * @endtable
 *
 * @return The inverse hyperbolic cosine of x, +infinity or a NaN.
 *
 * @globals
 * @table
 * @row{one, const double, 1.0}
 * @row{ln2, const long double, ln 2, rounded to the long double}
 * @endtable
 *
 * @locals
 * @table
 * @row{t, long double, The square of @p x, or @p{x - 1}}
 * @row{s, long double, The square root of @p{2t + t * t}}
 * @row{u, long double, The sum of @p s and @p t, rounded}
 * @row{hx, int16_t, The bits of the sign and the exponent of @p x}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBM_ACOSHL_ACOSHL_01}: If @p x is finite and not less than 1,
 *   @p acoshl() shall return the inverse hyperbolic cosine of @p x, within 2
 *   ulp of the exact value when the rounding direction is to nearest.
 *   @traced_from{SRQ_LIBM_HYP_001, SRQ_LIBM_GEN_007}
 *   @traces_to{LLRQ_LIBM_ACOSHL_ACOSHL_03, LLRQ_LIBM_ACOSHL_ACOSHL_04,
 *     LLRQ_LIBM_ACOSHL_ACOSHL_05, LLRQ_LIBM_ACOSHL_ACOSHL_06}
 * - @hlrid{HLRQ_LIBM_ACOSHL_ACOSHL_02}: If @p x is 1, @p acoshl() shall return
 *   +0.
 *   @traced_from{SRQ_LIBM_HYP_001}
 *   @traces_to{LLRQ_LIBM_ACOSHL_ACOSHL_04}
 * - @hlrid{HLRQ_LIBM_ACOSHL_ACOSHL_03}: If @p x is +infinity, @p acoshl() shall
 *   return +infinity.
 *   @traced_from{SRQ_LIBM_HYP_001}
 *   @traces_to{LLRQ_LIBM_ACOSHL_ACOSHL_02}
 * - @hlrid{HLRQ_LIBM_ACOSHL_ACOSHL_04}: If @p x is less than 1, -infinity
 *   included, @p acoshl() shall return a NaN and raise @p{FE_INVALID}.
 *   @traced_from{SRQ_LIBM_HYP_001}
 *   @traces_to{LLRQ_LIBM_ACOSHL_ACOSHL_01}
 * - @hlrid{HLRQ_LIBM_ACOSHL_ACOSHL_05}: If @p x is a NaN, @p acoshl() shall
 *   return a NaN.
 *   @traced_from{SRQ_LIBM_HYP_001}
 *   @traces_to{LLRQ_LIBM_ACOSHL_ACOSHL_01, LLRQ_LIBM_ACOSHL_ACOSHL_02}
 *
 * @llr
 * - @llrid{LLRQ_LIBM_ACOSHL_ACOSHL_01}: If @p hx, the bits of the sign and the
 *   exponent of @p x (@p{GET_LDBL_EXPSIGN()}), is less than @p{0x3fff} (@p x is
 *   less than 1, -infinity or a NaN with the sign bit set), @p acoshl() shall
 *   return @p{(x - x) / (x - x)}.
 *   @traced_from{HLRQ_LIBM_ACOSHL_ACOSHL_04, HLRQ_LIBM_ACOSHL_ACOSHL_05}
 * - @llrid{LLRQ_LIBM_ACOSHL_ACOSHL_02}: If @p hx is at least @p{0x7fff} (@p x
 *   is +infinity or a NaN), @p acoshl() shall return @p{x + x}.
 *   @traced_from{HLRQ_LIBM_ACOSHL_ACOSHL_03, HLRQ_LIBM_ACOSHL_ACOSHL_05}
 * - @llrid{LLRQ_LIBM_ACOSHL_ACOSHL_03}: If @p hx is at least
 *   @p{LDBL_INVHYP_LARGE} and less than @p{0x7fff}, @p acoshl() shall call
 *   @p logl() once with @p x and return its result plus @p ln2.
 *   @traced_from{HLRQ_LIBM_ACOSHL_ACOSHL_01}
 * - @llrid{LLRQ_LIBM_ACOSHL_ACOSHL_04}: If @p hx is @p{0x3fff} and @p x is 1,
 *   @p acoshl() shall return @p{0.0}.
 *   @traced_from{HLRQ_LIBM_ACOSHL_ACOSHL_01, HLRQ_LIBM_ACOSHL_ACOSHL_02}
 * - @llrid{LLRQ_LIBM_ACOSHL_ACOSHL_05}: If @p hx is at least @p{0x4000} and
 *   less than @p{LDBL_INVHYP_LARGE}, @p acoshl() shall call @p sqrtl() once
 *   with @p{t - one} and @p logl() once with @p{2.0 * x - one / (x + sqrtl(t -
 *   one))}, with @p t the square of @p x, and return the result of @p logl().
 *   @traced_from{HLRQ_LIBM_ACOSHL_ACOSHL_01}
 * - @llrid{LLRQ_LIBM_ACOSHL_ACOSHL_06}: If @p hx is @p{0x3fff} and @p x is not
 *   1 (@p x is in (1, 2)), @p acoshl() shall set @p t to @p{x - one}, call
 *   @p sqrtl() once with @p{2.0 * t + t * t}, set @p s to its result and @p u
 *   to @p{s + t}, call @p log1pl() once with @p u and return its result plus
 *   @p{(t - (u - s)) / (one + u)}.
 *   @traced_from{HLRQ_LIBM_ACOSHL_ACOSHL_01}
 *
 * @design
 * 1. Use the macro @p{GET_LDBL_EXPSIGN()} with the arguments @p hx and @p x.
 *    @llrref{LLRQ_LIBM_ACOSHL_ACOSHL_01}, @llrref{LLRQ_LIBM_ACOSHL_ACOSHL_02},
 *    @llrref{LLRQ_LIBM_ACOSHL_ACOSHL_03}, @llrref{LLRQ_LIBM_ACOSHL_ACOSHL_04},
 *    @llrref{LLRQ_LIBM_ACOSHL_ACOSHL_05}, @llrref{LLRQ_LIBM_ACOSHL_ACOSHL_06}
 * 2. If @p hx is less than @p{0x3fff}: @llrref{LLRQ_LIBM_ACOSHL_ACOSHL_01}
 *    1. Return @p{(x - x) / (x - x)}.
 * 3. Otherwise, if @p hx is greater than or equal to @p{LDBL_INVHYP_LARGE}:
 *    @llrref{LLRQ_LIBM_ACOSHL_ACOSHL_02}, @llrref{LLRQ_LIBM_ACOSHL_ACOSHL_03}
 *    1. If @p hx is greater than or equal to @p{0x7fff}:
 *       @llrref{LLRQ_LIBM_ACOSHL_ACOSHL_02}
 *       1. Return @p{x + x}.
 *    2. Otherwise: @llrref{LLRQ_LIBM_ACOSHL_ACOSHL_03}
 *       1. Call @p logl() with the argument @p x, and return its result plus
 *          @p ln2.
 * 4. Otherwise, if @p hx is equal to @p{0x3fff} and @p x is equal to @p 1:
 *    @llrref{LLRQ_LIBM_ACOSHL_ACOSHL_04}
 *    1. Return @p{0.0}.
 * 5. Otherwise, if @p hx is greater than or equal to @p{0x4000}:
 *    @llrref{LLRQ_LIBM_ACOSHL_ACOSHL_05}
 *    1. Set @p t to @p{x * x}.
 *    2. Call @p logl() with the argument @p{2.0 * x - one / (x + sqrtl(t -
 *       one))}, and return its result.
 * 6. Otherwise: @llrref{LLRQ_LIBM_ACOSHL_ACOSHL_06}
 *    1. Set @p t to @p{x - one}.
 *    2. Call @p sqrtl() with the argument @p{2.0 * t + t * t}, and store the
 *       result in @p s.
 *    3. Set @p u to @p{s + t}.
 *    4. Call @p log1pl() with the argument @p u, and return its result plus
 *       @p{(t - (u - s)) / (one + u)}.
 *
 * @calls
 * - logl()
 * - sqrtl()
 * - log1pl()
 */
long double
acoshl(long double x)
{
	long double t, s, u;
	int16_t hx;

	GET_LDBL_EXPSIGN(hx, x);
	if (hx < 0x3fff) {		/* x < 1, or misnormal */
	    return (x - x) / (x - x);
	} else if (hx >= LDBL_INVHYP_LARGE) { /* x >= LARGE */
	    if (hx >= 0x7fff) {		/* x is inf, NaN or misnormal */
	        return x + x;
	    } else {
		return logl(x) + ln2;	/* acosh(huge)=log(2x), or misnormal */
	    }
	} else if (hx == 0x3fff && x == 1) {
	    return 0.0;		/* acosh(1) = 0 */
	} else if (hx >= 0x4000) {	/* LARGE > x >= 2, or misnormal */
	    t = x * x;
	    return logl(2.0 * x - one / (x + sqrtl(t - one)));
	} else {			/* 1<x<2 */
	    t = x - one;
	    s = sqrtl(2.0 * t + t * t);
	    u = s + t;		/* its rounding error is added */
	    return log1pl(u) + (t - (u - s)) / (one + u);
	}
}
