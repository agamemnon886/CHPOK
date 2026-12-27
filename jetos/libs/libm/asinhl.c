/* from: FreeBSD: head/lib/msun/src/e_acosh.c 176451 2008-02-22 02:30:36Z das */

/*
 * ====================================================
 * Copyright (C) 1993 by Sun Microsystems, Inc. All rights reserved.
 * Copyright (C) 2026 Kirill Brazhnikov <agamemnon886@gmail.com>
 *
 * Developed at SunPro, a Sun Microsystems, Inc. business.
 * Permission to use, copy, modify, and distribute this
 * software is freely granted, provided that this notice
 * is preserved.
 * ====================================================
 *
 * Modified by Kirill Brazhnikov, 2026-12-20: ported from FreeBSD
 * lib/msun/src/s_asinhl.c (main, 2813ca7d2514) to libpok's mathematical
 * library, as asinhl.c, shared by the two long double formats: ENTERI() and
 * RETURNI(), which do nothing on x86_64 and arm64, are left out (a plain
 * return) and so is <ieeefp.h>, for i386; BIAS is LDBL_EXP_BIAS of
 * math_private.h, and the thresholds of the format (EXP_LARGE, EXP_TINY), added
 * to it, are LDBL_INVHYP_LARGE and LDBL_INVHYP_TINY of
 * libpok/libm/<arch>/_fpmath.h; the checks of the long double format (#error),
 * which <arch>/_fpmath.h makes, are left out; ln2 is the long double constant
 * of binary128 for both formats (it rounds to the constant of the 80-bit
 * format, LD80C(), on x86_64), with its hex value on a line of its own above it
 * (80 columns); the alias of the binary128 name (__weak_reference), which
 * libpok doesn't have, is left out; the file and the function have Doxygen
 * headers, with their requirements.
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
 * See s_asinh.c for complete comments.
 *
 * Converted to long double by David Schultz <das@FreeBSD.ORG> and
 * Bruce D. Evans.
 */

/**
 * @file
 * asinhl() of libm, for both long double formats (FreeBSD msun, from fdlibm of
 * Sun Microsystems).
 */

#include <float.h>
#include <math.h>
#include <stdint.h>

#include "fpmath.h"
#include "math_private.h"

static const double
one = 1.00000000000000000000e+00, /* 0x3FF00000, 0x00000000 */
huge = 1.00000000000000000000e+300;

/* 0x162e42fefa39ef35793c7673007e6.0p-113 */
static const long double
ln2 = 6.93147180559945309417232121458176568e-1L;

/**
 * @funcname asinhl
 *
 * @description
 * Computes the inverse hyperbolic sine of x (C standard), for a long double, as
 * the double asinh() does: below 2^-34 (x86_64) or 2^-58 (arm64) in magnitude,
 * x itself; from 2^34 or 2^58 in magnitude, log|x| + ln 2; from 2 on,
 * log(2|x| + 1/(sqrt(x*x + 1) + |x|)); in between, log1p(|x| + x*x/(1 +
 * sqrt(1 + x*x))); the sign of x is given back. The infinities give x and the
 * NaNs a NaN.
 *
 * @params
 * @table
 * @row{x, long double, [in] The argument.}
 * @endtable
 *
 * @return The inverse hyperbolic sine of x, an infinity or a NaN.
 *
 * @globals
 * @table
 * @row{one, const double, 1.0}
 * @row{huge, const double, 1.0e300, whose sum with a tiny @p x raises the
 *   inexact exception}
 * @row{ln2, const long double, ln 2, rounded to the long double}
 * @endtable
 *
 * @locals
 * @table
 * @row{t, long double, The magnitude or the square of @p x}
 * @row{w, long double, The inverse hyperbolic sine of the magnitude of @p x}
 * @row{hx, uint16_t, The bits of the sign and the exponent of @p x}
 * @row{ix, uint16_t, The bits of the exponent of @p x}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBM_ASINHL_ASINHL_01}: If @p x is finite, @p asinhl() shall
 *   return the inverse hyperbolic sine of @p x, within 2 ulp of the exact value
 *   when the rounding direction is to nearest.
 *   @traced_from{SRQ_LIBM_HYP_002, SRQ_LIBM_GEN_007}
 *   @traces_to{LLRQ_LIBM_ASINHL_ASINHL_01, LLRQ_LIBM_ASINHL_ASINHL_03,
 *     LLRQ_LIBM_ASINHL_ASINHL_04, LLRQ_LIBM_ASINHL_ASINHL_05,
 *     LLRQ_LIBM_ASINHL_ASINHL_06, LLRQ_LIBM_ASINHL_ASINHL_07,
 *     LLRQ_LIBM_ASINHL_ASINHL_08}
 * - @hlrid{HLRQ_LIBM_ASINHL_ASINHL_02}: If @p x is +0 or -0, @p asinhl() shall
 *   return @p x.
 *   @traced_from{SRQ_LIBM_HYP_002}
 *   @traces_to{LLRQ_LIBM_ASINHL_ASINHL_01, LLRQ_LIBM_ASINHL_ASINHL_03}
 * - @hlrid{HLRQ_LIBM_ASINHL_ASINHL_03}: If @p x is an infinity, @p asinhl()
 *   shall return @p x.
 *   @traced_from{SRQ_LIBM_HYP_002}
 *   @traces_to{LLRQ_LIBM_ASINHL_ASINHL_01, LLRQ_LIBM_ASINHL_ASINHL_02}
 * - @hlrid{HLRQ_LIBM_ASINHL_ASINHL_04}: If @p x is a NaN, @p asinhl() shall
 *   return a NaN.
 *   @traced_from{SRQ_LIBM_HYP_002}
 *   @traces_to{LLRQ_LIBM_ASINHL_ASINHL_01, LLRQ_LIBM_ASINHL_ASINHL_02}
 *
 * @llr
 * - @llrid{LLRQ_LIBM_ASINHL_ASINHL_01}: @p asinhl() shall set @p hx to the bits
 *   of the sign and the exponent of @p x, with @p{GET_LDBL_EXPSIGN()}, and
 *   @p ix to @p{hx & 0x7fff}.
 *   @traced_from{HLRQ_LIBM_ASINHL_ASINHL_01, HLRQ_LIBM_ASINHL_ASINHL_02,
 *     HLRQ_LIBM_ASINHL_ASINHL_03, HLRQ_LIBM_ASINHL_ASINHL_04}
 * - @llrid{LLRQ_LIBM_ASINHL_ASINHL_02}: If @p ix is at least @p{0x7fff} (@p x
 *   is an infinity or a NaN), @p asinhl() shall return @p{x + x}.
 *   @traced_from{HLRQ_LIBM_ASINHL_ASINHL_03, HLRQ_LIBM_ASINHL_ASINHL_04}
 * - @llrid{LLRQ_LIBM_ASINHL_ASINHL_03}: If @p ix is less than
 *   @p{LDBL_INVHYP_TINY} (@p{huge + x} is then greater than @p one),
 *   @p asinhl() shall return @p x.
 *   @traced_from{HLRQ_LIBM_ASINHL_ASINHL_01, HLRQ_LIBM_ASINHL_ASINHL_02}
 * - @llrid{LLRQ_LIBM_ASINHL_ASINHL_04}: If @p ix is at least
 *   @p{LDBL_INVHYP_LARGE} and less than @p{0x7fff}, @p asinhl() shall call
 *   @p fabsl() once with @p x and @p logl() once with the result, and set @p w
 *   to the result of @p logl() plus @p ln2.
 *   @traced_from{HLRQ_LIBM_ASINHL_ASINHL_01}
 * - @llrid{LLRQ_LIBM_ASINHL_ASINHL_05}: If @p ix is at least @p{0x4000} and
 *   less than @p{LDBL_INVHYP_LARGE}, @p asinhl() shall call @p fabsl() once
 *   with @p x, @p sqrtl() once with @p{x * x + one} and @p logl() once with
 *   @p{2.0 * t + one / (s + t)}, and set @p w to the result of @p logl(), with
 *   @p t the result of @p fabsl() and @p s that of @p sqrtl().
 *   @traced_from{HLRQ_LIBM_ASINHL_ASINHL_01}
 * - @llrid{LLRQ_LIBM_ASINHL_ASINHL_06}: If @p ix is at least
 *   @p{LDBL_INVHYP_TINY} and less than @p{0x4000}, @p asinhl() shall call
 *   @p sqrtl() once with @p{one + t}, @p fabsl() once with @p x and @p log1pl()
 *   once with @p{fabsl(x) + t / (one + s)}, and set @p w to the result of
 *   @p log1pl(), with @p t the square of @p x and @p s the result of
 *   @p sqrtl().
 *   @traced_from{HLRQ_LIBM_ASINHL_ASINHL_01}
 * - @llrid{LLRQ_LIBM_ASINHL_ASINHL_07}: If @p ix is at least
 *   @p{LDBL_INVHYP_TINY} and less than @p{0x7fff} and @p{(hx & 0x8000)} is 0,
 *   @p asinhl() shall return @p w.
 *   @traced_from{HLRQ_LIBM_ASINHL_ASINHL_01}
 * - @llrid{LLRQ_LIBM_ASINHL_ASINHL_08}: If @p ix is at least
 *   @p{LDBL_INVHYP_TINY} and less than @p{0x7fff} and @p{(hx & 0x8000)} is not
 *   0, @p asinhl() shall return @p{-w}.
 *   @traced_from{HLRQ_LIBM_ASINHL_ASINHL_01}
 *
 * @design
 * 1. Use the macro @p{GET_LDBL_EXPSIGN()} with the arguments @p hx and @p x.
 *    @llrref{LLRQ_LIBM_ASINHL_ASINHL_01}
 * 2. Set @p ix to @p{hx & 0x7fff}. @llrref{LLRQ_LIBM_ASINHL_ASINHL_01}
 * 3. If @p ix is greater than or equal to @p{0x7fff}:
 *    @llrref{LLRQ_LIBM_ASINHL_ASINHL_02}
 *    1. Return @p{x + x}.
 * 4. If @p ix is less than @p{LDBL_INVHYP_TINY}:
 *    @llrref{LLRQ_LIBM_ASINHL_ASINHL_03}
 *    1. If @p{huge + x} is greater than @p one:
 *       1. Return @p x.
 * 5. If @p ix is greater than or equal to @p{LDBL_INVHYP_LARGE}:
 *    @llrref{LLRQ_LIBM_ASINHL_ASINHL_04}
 *    1. Call @p fabsl() with the argument @p x, call @p logl() with the result,
 *       and set @p w to the result of @p logl() plus @p ln2.
 * 6. Otherwise, if @p ix is greater than or equal to @p{0x4000}:
 *    @llrref{LLRQ_LIBM_ASINHL_ASINHL_05}
 *    1. Call @p fabsl() with the argument @p x, and store the result in @p t.
 *    2. Call @p logl() with the argument @p{2.0 * t + one / (sqrtl(x * x +
 *       one) + t)}, and store the result in @p w.
 * 7. Otherwise: @llrref{LLRQ_LIBM_ASINHL_ASINHL_06}
 *    1. Set @p t to @p{x * x}.
 *    2. Call @p log1pl() with the argument @p{fabsl(x) + t / (one + sqrtl(one +
 *       t))}, and store the result in @p w.
 * 8. If @p{(hx & 0x8000)} is equal to @p 0: @llrref{LLRQ_LIBM_ASINHL_ASINHL_07}
 *    1. Return @p w.
 * 9. Otherwise: @llrref{LLRQ_LIBM_ASINHL_ASINHL_08}
 *    1. Return @p{-w}.
 *
 * @calls
 * - logl()
 * - fabsl()
 * - sqrtl()
 * - log1pl()
 */
long double
asinhl(long double x)
{
	long double t, w;
	uint16_t hx, ix;

	GET_LDBL_EXPSIGN(hx, x);
	ix = hx & 0x7fff;
	if (ix >= 0x7fff) {
	    return x + x;	/* x is inf, NaN or misnormal */
	}
	if (ix < LDBL_INVHYP_TINY) {	/* |x| < TINY, or misnormal */
	    if (huge + x > one) {
		return x;	/* return x inexact except 0 */
	    }
	}
	if (ix >= LDBL_INVHYP_LARGE) {	/* |x| >= LARGE, or misnormal */
	    w = logl(fabsl(x)) + ln2;
	} else if (ix >= 0x4000) {	/* LARGE > |x| >= 2.0, or misnormal */
	    t = fabsl(x);
	    w = logl(2.0 * t + one / (sqrtl(x * x + one) + t));
	} else {		/* 2.0 > |x| >= TINY, or misnormal */
	    t = x * x;
	    w = log1pl(fabsl(x) + t / (one + sqrtl(one + t)));
	}
	if ((hx & 0x8000) == 0) {
	    return w;
	} else {
	    return -w;
	}
}
