/* from: FreeBSD: head/lib/msun/src/e_coshl.c XXX */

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
 * Modified by Kirill Brazhnikov, 2026-12-19: ported from FreeBSD
 * lib/msun/src/e_coshl.c (main, 2813ca7d2514) to libpok's mathematical library,
 * as ld128/coshl.c: the code for the long double of arm64 (binary128, whose
 * leading bit is implicit), built for that architecture only, the code for the
 * other format being in libpok/libm/ld80/coshl.c; ENTERI() and RETURNI(), which
 * do nothing on x86_64 and arm64, are left out (a plain return) and so is
 * <ieeefp.h>, for i386; BIAS is LDBL_EXP_BIAS of math_private.h; k_hexpl() and
 * hexpl() of k_expl.h are __k_hexpl() and __hexpl() of libpok/libm/k_hexpl.c,
 * declared in math_private.h (the header is not included); the check of the
 * long double format (#error), which the build of each format makes, is left
 * out; the comments in hex of the constants that went past 80 columns are on a
 * line of their own above them; the first comment, which pointed to the double
 * version, is in the Doxygen header; x4, which only the code for ld80 uses, is
 * not declared; the alias of the binary128 name (__weak_reference), which
 * libpok doesn't have, is left out; the file and the function have Doxygen
 * headers, with their requirements.
 *
 * Modified by Kirill Brazhnikov, 2026-12-24: one space on each side of the
 * binary operators, also in the code that the comments quote; the bodies of if,
 * else and loops are in braces.
 *
 * Modified by Kirill Brazhnikov, 2026-12-27: the comments use the present names
 * of the libraries.
 */

/**
 * @file
 * coshl() of libm for the long double of arm64 (FreeBSD msun,
 * from fdlibm of Sun Microsystems).
 */

#include <float.h>
#include <math.h>
#include <stdint.h>

#include "fpmath.h"
#include "math_private.h"

static const volatile long double huge = 0x1p10000L, tiny = 0x1p-10000L;
/*
 * Domain [-1, 1], range ~[-2.3194e-37, 2.3194e-37]:
 * |cosh(x) - c(x)| < 2**-121.69
 */
static const long double
/*  0x1555555555555555555555555554e.0p-117L */
C4 = 4.16666666666666666666666666666666225e-2L,
/*  0x16c16c16c16c16c16c16c16c1dd7a.0p-122L */
C6 = 1.38888888888888888888888888889434831e-3L,
/*  0x1a01a01a01a01a01a01a017af2756.0p-128L */
C8 = 2.48015873015873015873015871870962089e-5L,
/*  0x127e4fb7789f5c72ef01c8a040640.0p-134L */
C10 = 2.75573192239858906525574318600800201e-7L,
/*  0x11eed8eff8d897b543d0679607399.0p-141L */
C12 = 2.08767569878680989791444691755468269e-9L,
/*  0x193974a8c07c9d24ae169a7fa9b54.0p-149L */
C14 = 1.14707455977297247387801189650495351e-11L,
/*  0x1ae7f3e733b814d4e1b90f5727fe4.0p-157L */
C16 = 4.77947733238737883626416876486279985e-14L;
static const double
C2 = 0.5,
C18 = 1.5619206968597871e-16,		/*  0x16827863b9900b.0p-105 */
C20 = 4.1103176218528049e-19,		/*  0x1e542ba3d3c269.0p-114 */
C22 = 8.8967926401641701e-22,		/*  0x10ce399542a014.0p-122 */
C24 = 1.6116681626523904e-24,		/*  0x1f2c981d1f0cb7.0p-132 */
C26 = 2.5022374732804632e-27;		/*  0x18c7ecf8b2c4a0.0p-141 */

/* log(2**16385 - 0.5) rounded up: */
static const float
o_threshold = 1.13572168e4;		/*  0xb174de.0p-10 */

/**
 * @funcname coshl
 *
 * @description
 * Computes the hyperbolic cosine of x (C standard), for the long double of
 * arm64 (binary128, whose leading bit is implicit), as the double cosh() does:
 * 1 when x is tiny; below 1 in magnitude, 1 + C2*x^2 + ..., a polynomial of
 * degree 26 (an error below 2 raised to the power -121.69 on [-1, 1], FreeBSD
 * notes); from 1 to 64, (e^|x| + 1/e^|x|)/2, with half of e^|x| as the sum hi +
 * lo of __k_hexpl(); up to o_threshold, half of e^|x| from __hexpl(), which
 * overflows when the result does; beyond, huge*huge, which overflows. The
 * infinities and NaNs give x*x.
 *
 * @params
 * @table
 * @row{x, long double, [in] The argument.}
 * @endtable
 *
 * @return The hyperbolic cosine of x, +infinity on overflow, or a NaN.
 *
 * @globals
 * @table
 * @row{huge, const volatile long double, 2 raised to the power 10000, whose
 *   square overflows}
 * @row{tiny, const volatile long double, 2 raised to the power -10000, whose
 *   sum with 1 raises the inexact exception}
 * @row{C4, const long double, The coefficient of x raised to the power 4}
 * @row{C6, const long double, The coefficient of x raised to the power 6}
 * @row{C8, const long double, The coefficient of x raised to the power 8}
 * @row{C10, const long double, The coefficient of x raised to the power 10}
 * @row{C12, const long double, The coefficient of x raised to the power 12}
 * @row{C14, const long double, The coefficient of x raised to the power 14}
 * @row{C16, const long double, The coefficient of x raised to the power 16}
 * @row{C2, const double, The coefficient of x raised to the power 2}
 * @row{C18, const double, The coefficient of x raised to the power 18}
 * @row{C20, const double, The coefficient of x raised to the power 20}
 * @row{C22, const double, The coefficient of x raised to the power 22}
 * @row{C24, const double, The coefficient of x raised to the power 24}
 * @row{C26, const double, The coefficient of x raised to the power 26}
 * @row{o_threshold, const float, 11357.216796875 (11357.2168 rounded to a
 *   float), the natural logarithm of 2 raised to the power 16385 minus 0.5,
 *   rounded up: beyond it the result overflows}
 * @endtable
 *
 * @locals
 * @table
 * @row{hi, long double, The upper part of half of e^|x|}
 * @row{lo, long double, The rest of half of e^|x|}
 * @row{x2, long double, The square of @p x}
 * @row{dx2, double, The square of @p x, rounded to a double, for the terms of
 *   double coefficients}
 * @row{ix, uint16_t, The bits of the sign and the exponent of @p x, then of the
 *   exponent}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBM_COSHL_ARM64_COSHL_01}: If @p x is finite and the
 *   hyperbolic cosine of @p x is not greater than the largest finite long
 *   double, @p coshl() shall return the hyperbolic cosine of @p x, within 2 ulp
 *   of the exact value when the rounding direction is to nearest.
 *   @traced_from{SRQ_LIBM_HYP_004, SRQ_LIBM_GEN_007}
 *   @traces_to{LLRQ_LIBM_COSHL_ARM64_COSHL_01, LLRQ_LIBM_COSHL_ARM64_COSHL_03,
 *     LLRQ_LIBM_COSHL_ARM64_COSHL_04, LLRQ_LIBM_COSHL_ARM64_COSHL_05,
 *     LLRQ_LIBM_COSHL_ARM64_COSHL_06}
 * - @hlrid{HLRQ_LIBM_COSHL_ARM64_COSHL_02}: If @p x is +0 or -0, @p coshl()
 *   shall return 1, when the rounding direction is to nearest.
 *   @traced_from{SRQ_LIBM_HYP_004}
 *   @traces_to{LLRQ_LIBM_COSHL_ARM64_COSHL_01, LLRQ_LIBM_COSHL_ARM64_COSHL_03}
 * - @hlrid{HLRQ_LIBM_COSHL_ARM64_COSHL_03}: If @p x is an infinity, @p coshl()
 *   shall return +infinity.
 *   @traced_from{SRQ_LIBM_HYP_004}
 *   @traces_to{LLRQ_LIBM_COSHL_ARM64_COSHL_01, LLRQ_LIBM_COSHL_ARM64_COSHL_02}
 * - @hlrid{HLRQ_LIBM_COSHL_ARM64_COSHL_04}: If @p x is a NaN, @p coshl() shall
 *   return a NaN.
 *   @traced_from{SRQ_LIBM_HYP_004}
 *   @traces_to{LLRQ_LIBM_COSHL_ARM64_COSHL_01, LLRQ_LIBM_COSHL_ARM64_COSHL_02}
 * - @hlrid{HLRQ_LIBM_COSHL_ARM64_COSHL_05}: If @p x is finite and the
 *   hyperbolic cosine of @p x is greater than the largest finite long double,
 *   @p coshl() shall return @p{HUGE_VALL} and raise @p{FE_OVERFLOW}, when the
 *   rounding direction is to nearest.
 *   @traced_from{SRQ_LIBM_HYP_004}
 *   @traces_to{LLRQ_LIBM_COSHL_ARM64_COSHL_01, LLRQ_LIBM_COSHL_ARM64_COSHL_06,
 *     LLRQ_LIBM_COSHL_ARM64_COSHL_07}
 *
 * @llr
 * - @llrid{LLRQ_LIBM_COSHL_ARM64_COSHL_01}: @p coshl() shall set @p ix with
 *   @p{GET_LDBL_EXPSIGN()} called with @p ix and @p x (the bits of the sign and
 *   the exponent of @p x), then to @p{ix & 0x7fff}.
 *   @traced_from{HLRQ_LIBM_COSHL_ARM64_COSHL_01,
 *     HLRQ_LIBM_COSHL_ARM64_COSHL_02, HLRQ_LIBM_COSHL_ARM64_COSHL_03,
 *     HLRQ_LIBM_COSHL_ARM64_COSHL_04, HLRQ_LIBM_COSHL_ARM64_COSHL_05}
 * - @llrid{LLRQ_LIBM_COSHL_ARM64_COSHL_02}: If @p ix is at least @p{0x7fff}
 *   (@p x is an infinity or a NaN), @p coshl() shall return @p{x * x}.
 *   @traced_from{HLRQ_LIBM_COSHL_ARM64_COSHL_03,
 *     HLRQ_LIBM_COSHL_ARM64_COSHL_04}
 * - @llrid{LLRQ_LIBM_COSHL_ARM64_COSHL_03}: If @p ix is less than
 *   @p{LDBL_EXP_BIAS - (LDBL_MANT_DIG + 1) / 2}, @p coshl() shall return @p{1 +
 *   tiny}.
 *   @traced_from{HLRQ_LIBM_COSHL_ARM64_COSHL_01,
 *     HLRQ_LIBM_COSHL_ARM64_COSHL_02}
 * - @llrid{LLRQ_LIBM_COSHL_ARM64_COSHL_04}: If @p ix is less than @p{0x3fff}
 *   (@p x is less than 1 in magnitude) and not less than
 *   @p{LDBL_EXP_BIAS - (LDBL_MANT_DIG + 1) / 2}, @p coshl() shall set @p x2 to
 *   @p{x * x} and @p dx2 to @p x2 (rounded to a double), and return
 *   @p{(((((((((((C26 * dx2 + C24) * dx2 + C22) * dx2 + C20) * x2 + C18) * x2 +
 *   C16) * x2 + C14) * x2 + C12) * x2 + C10) * x2 + C8) * x2 + C6) * x2 + C4) *
 *   (x2 * x2) + C2 * x2 + 1}.
 *   @traced_from{HLRQ_LIBM_COSHL_ARM64_COSHL_01}
 * - @llrid{LLRQ_LIBM_COSHL_ARM64_COSHL_05}: If @p ix is at least @p{0x3fff} and
 *   less than @p{0x4005} (@p x is in [1, 64) in magnitude), @p coshl() shall
 *   call @p{__k_hexpl()} once with the result of @p fabsl() called with @p x,
 *   @p{&hi} and @p{&lo}, and return @p{lo + 0.25 / (hi + lo) + hi}.
 *   @traced_from{HLRQ_LIBM_COSHL_ARM64_COSHL_01}
 * - @llrid{LLRQ_LIBM_COSHL_ARM64_COSHL_06}: If @p ix is at least @p{0x4005} and
 *   less than @p{0x7fff} and the result of @p fabsl() called with @p x is not
 *   greater than @p{o_threshold}, @p coshl() shall return the result of
 *   @p{__hexpl()} called once with the result of @p fabsl() called with @p x.
 *   @traced_from{HLRQ_LIBM_COSHL_ARM64_COSHL_01,
 *     HLRQ_LIBM_COSHL_ARM64_COSHL_05}
 * - @llrid{LLRQ_LIBM_COSHL_ARM64_COSHL_07}: If @p ix is at least @p{0x4005} and
 *   less than @p{0x7fff} and the result of @p fabsl() called with @p x is
 *   greater than @p{o_threshold}, @p coshl() shall return @p{huge * huge}.
 *   @traced_from{HLRQ_LIBM_COSHL_ARM64_COSHL_05}
 *
 * @design
 * 1. Use the macro @p GET_LDBL_EXPSIGN() with the arguments @p ix and @p x.
 *    @llrref{LLRQ_LIBM_COSHL_ARM64_COSHL_01}
 * 2. Set @p ix to @p{ix & 0x7fff}. @llrref{LLRQ_LIBM_COSHL_ARM64_COSHL_01}
 * 3. If @p ix is greater than or equal to @p{0x7fff}:
 *    @llrref{LLRQ_LIBM_COSHL_ARM64_COSHL_02}
 *    1. Return @p{x * x}.
 * 4. If @p ix is less than @p{0x3fff}: @llrref{LLRQ_LIBM_COSHL_ARM64_COSHL_03},
 *    @llrref{LLRQ_LIBM_COSHL_ARM64_COSHL_04}
 *    1. If @p ix is less than @p{LDBL_EXP_BIAS - (LDBL_MANT_DIG + 1) / 2}:
 *       @llrref{LLRQ_LIBM_COSHL_ARM64_COSHL_03}
 *       1. Return @p{1 + tiny}.
 *    2. Set @p x2 to @p{x * x}. @llrref{LLRQ_LIBM_COSHL_ARM64_COSHL_04}
 *    3. Set @p dx2 to @p x2. @llrref{LLRQ_LIBM_COSHL_ARM64_COSHL_04}
 *    4. Return @p{(((((((((((C26 * dx2 + C24) * dx2 + C22) * dx2 + C20) * x2 +
 *       C18) * x2 + C16) * x2 + C14) * x2 + C12) * x2 + C10) * x2 + C8) * x2 +
 *       C6) * x2 + C4) * (x2 * x2) + C2 * x2 + 1}.
 *       @llrref{LLRQ_LIBM_COSHL_ARM64_COSHL_04}
 * 5. If @p ix is less than @p{0x4005}: @llrref{LLRQ_LIBM_COSHL_ARM64_COSHL_05}
 *    1. Call @p fabsl() with the argument @p x, then @p{__k_hexpl()} with the
 *       arguments that result, @p{&hi} and @p{&lo}.
 *    2. Return @p{lo + 0.25 / (hi + lo) + hi}.
 * 6. If the result of @p fabsl() called with the argument @p x is less than or
 *    equal to @p{o_threshold}: @llrref{LLRQ_LIBM_COSHL_ARM64_COSHL_06}
 *    1. Call @p fabsl() with the argument @p x, then @p{__hexpl()} with that
 *       result, and return its result.
 * 7. Return @p{huge * huge}. @llrref{LLRQ_LIBM_COSHL_ARM64_COSHL_07}
 *
 * @calls
 * - fabsl()
 * - `__k_hexpl()`
 * - `__hexpl()`
 */
long double
coshl(long double x)
{
	long double hi,lo,x2;
	double dx2;
	uint16_t ix;

	GET_LDBL_EXPSIGN(ix,x);
	ix &= 0x7fff;

    /* x is INF or NaN */
	if(ix >= 0x7fff) {
	    return x * x;
	}

    /* |x| < 1, return 1 or c(x) */
	if(ix < 0x3fff) {
	    if (ix < LDBL_EXP_BIAS - (LDBL_MANT_DIG + 1) / 2) { /* |x| < TINY */
		return(1 + tiny);	/* cosh(tiny) = 1(+) with inexact */
	    }
	    x2 = x * x;
	    dx2 = x2;
	    return((((((((((((C26 * dx2 + C24) * dx2 + C22) * dx2 +
		C20) * x2 + C18) * x2 +
		C16) * x2 + C14) * x2 + C12) * x2 + C10) * x2 + C8) * x2 +
		C6) * x2 + C4) * (x2 * x2) + C2 * x2 + 1);
	}

    /* |x| in [1, 64), return accurate exp(|x|)/2+1/exp(|x|)/2 */
	if (ix < 0x4005) {
	    __k_hexpl(fabsl(x), &hi, &lo);
	    return(lo + 0.25 / (hi + lo) + hi);
	}

    /* |x| in [64, o_threshold], return correctly-overflowing exp(|x|)/2 */
	if (fabsl(x) <= o_threshold) {
	    return(__hexpl(fabsl(x)));
	}

    /* |x| > o_threshold, cosh(x) overflow */
	return(huge * huge);
}

