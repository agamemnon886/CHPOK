/* from: FreeBSD: head/lib/msun/src/e_sinhl.c XXX */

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
 * lib/msun/src/e_sinhl.c (main, 2813ca7d2514) to libpok's mathematical library,
 * as ld128/sinhl.c: the code for the long double of arm64 (binary128, whose
 * leading bit is implicit), built for that architecture only, the code for the
 * other format being in libpok/libm/ld80/sinhl.c; ENTERI() and RETURNI(), which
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
 * sinhl() of libm for the long double of arm64 (FreeBSD msun,
 * from fdlibm of Sun Microsystems).
 */

#include <float.h>
#include <math.h>
#include <stdint.h>

#include "fpmath.h"
#include "math_private.h"

static const long double shuge = 0x1p16383L;
/*
 * Domain [-1, 1], range ~[-2.9673e-36, 2.9673e-36]:
 * |sinh(x)/x - s(x)| < 2**-118.0
 */
static const long double
/*  0x1555555555555555555555555553b.0p-115L */
S3 = 1.66666666666666666666666666666666033e-1L,
/*  0x111111111111111111111111180f5.0p-119L */
S5 = 8.33333333333333333333333333337643193e-3L,
/*  0x1a01a01a01a01a01a01a0176aad11.0p-125L */
S7 = 1.98412698412698412698412697391263199e-4L,
/*  0x171de3a556c7338faac243aaa9592.0p-131L */
S9 = 2.75573192239858906525574406205464218e-6L,
/*  0x1ae64567f544e38fe59b3380d7413.0p-138L */
S11 = 2.50521083854417187749675637460977997e-8L,
/*  0x16124613a86d098059c7620850fc2.0p-145L */
S13 = 1.60590438368216146368737762431552702e-10L,
/*  0x1ae7f3e733b814193af09ce723043.0p-153L */
S15 = 7.64716373181980539786802470969096440e-13L,
/*  0x1952c77030c36898c3fd0b6dfc562.0p-161L */
S17 = 2.81145725434775409870584280722701574e-15L;
static const double
S19 = 8.2206352435411005e-18,		/*  0x12f49b4662b86d.0p-109 */
S21 = 1.9572943931418891e-20,		/*  0x171b8f2fab9628.0p-118 */
S23 = 3.8679983530666939e-23,		/*  0x17617002b73afc.0p-127 */
S25 = 6.5067867911512749e-26;		/*  0x1423352626048a.0p-136 */

/* log(2**16385 - 0.5) rounded up: */
static const float
o_threshold = 1.13572168e4;		/*  0xb174de.0p-10 */

/**
 * @funcname sinhl
 *
 * @description
 * Computes the hyperbolic sine of x (C standard), for the long double of arm64
 * (binary128, whose leading bit is implicit), as the double sinh() does: x
 * itself when it is tiny; below 1 in magnitude, x + S3*x^3 + ..., a polynomial
 * of degree 25 (an error below 2 raised to the power -118.0 of sinh(x)/x on
 * [-1, 1], FreeBSD notes); from 1 to 64, the sign of x times (e^|x| -
 * 1/e^|x|)/2, with half of e^|x| as the sum hi + lo of __k_hexpl(); up to
 * o_threshold, the sign of x times half of e^|x| from __hexpl(), which
 * overflows when the result does; beyond, x*shuge, which overflows. The
 * infinities and NaNs give x + x.
 *
 * @params
 * @table
 * @row{x, long double, [in] The argument.}
 * @endtable
 *
 * @return The hyperbolic sine of x, an infinity on overflow, or a NaN.
 *
 * @globals
 * @table
 * @row{shuge, const long double, 2 raised to the power 16383, whose sum with a
 *   tiny @p x raises the inexact exception, and the factor of the overflow}
 * @row{S3, const long double, The coefficient of x raised to the power 3}
 * @row{S5, const long double, The coefficient of x raised to the power 5}
 * @row{S7, const long double, The coefficient of x raised to the power 7}
 * @row{S9, const long double, The coefficient of x raised to the power 9}
 * @row{S11, const long double, The coefficient of x raised to the power 11}
 * @row{S13, const long double, The coefficient of x raised to the power 13}
 * @row{S15, const long double, The coefficient of x raised to the power 15}
 * @row{S17, const long double, The coefficient of x raised to the power 17}
 * @row{S19, const double, The coefficient of x raised to the power 19}
 * @row{S21, const double, The coefficient of x raised to the power 21}
 * @row{S23, const double, The coefficient of x raised to the power 23}
 * @row{S25, const double, The coefficient of x raised to the power 25}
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
 * @row{s, double, The sign of @p x: 1 or -1}
 * @row{ix, int16_t, The bits of the exponent of @p x}
 * @row{jx, int16_t, The bits of the sign and the exponent of @p x}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBM_SINHL_ARM64_SINHL_01}: If @p x is finite and the magnitude
 *   of the hyperbolic sine of @p x is not greater than the largest finite long
 *   double, @p sinhl() shall return the hyperbolic sine of @p x, within 2 ulp
 *   of the exact value when the rounding direction is to nearest.
 *   @traced_from{SRQ_LIBM_HYP_005, SRQ_LIBM_GEN_007}
 *   @traces_to{LLRQ_LIBM_SINHL_ARM64_SINHL_01, LLRQ_LIBM_SINHL_ARM64_SINHL_03,
 *     LLRQ_LIBM_SINHL_ARM64_SINHL_04, LLRQ_LIBM_SINHL_ARM64_SINHL_05,
 *     LLRQ_LIBM_SINHL_ARM64_SINHL_06, LLRQ_LIBM_SINHL_ARM64_SINHL_07}
 * - @hlrid{HLRQ_LIBM_SINHL_ARM64_SINHL_02}: If @p x is +0 or -0, @p sinhl()
 *   shall return @p x.
 *   @traced_from{SRQ_LIBM_HYP_005}
 *   @traces_to{LLRQ_LIBM_SINHL_ARM64_SINHL_01, LLRQ_LIBM_SINHL_ARM64_SINHL_04}
 * - @hlrid{HLRQ_LIBM_SINHL_ARM64_SINHL_03}: If @p x is an infinity, @p sinhl()
 *   shall return @p x.
 *   @traced_from{SRQ_LIBM_HYP_005}
 *   @traces_to{LLRQ_LIBM_SINHL_ARM64_SINHL_01, LLRQ_LIBM_SINHL_ARM64_SINHL_02}
 * - @hlrid{HLRQ_LIBM_SINHL_ARM64_SINHL_04}: If @p x is a NaN, @p sinhl() shall
 *   return a NaN.
 *   @traced_from{SRQ_LIBM_HYP_005}
 *   @traces_to{LLRQ_LIBM_SINHL_ARM64_SINHL_01, LLRQ_LIBM_SINHL_ARM64_SINHL_02}
 * - @hlrid{HLRQ_LIBM_SINHL_ARM64_SINHL_05}: If @p x is finite and the magnitude
 *   of the hyperbolic sine of @p x is greater than the largest finite long
 *   double, @p sinhl() shall return @p{HUGE_VALL}, with the sign of @p x, and
 *   raise @p{FE_OVERFLOW}, when the rounding direction is to nearest.
 *   @traced_from{SRQ_LIBM_HYP_005}
 *   @traces_to{LLRQ_LIBM_SINHL_ARM64_SINHL_01, LLRQ_LIBM_SINHL_ARM64_SINHL_03,
 *     LLRQ_LIBM_SINHL_ARM64_SINHL_07, LLRQ_LIBM_SINHL_ARM64_SINHL_08}
 *
 * @llr
 * - @llrid{LLRQ_LIBM_SINHL_ARM64_SINHL_01}: @p sinhl() shall set @p jx with
 *   @p{GET_LDBL_EXPSIGN()} called with @p jx and @p x (the bits of the sign and
 *   the exponent of @p x) and @p ix to @p{jx & 0x7fff}.
 *   @traced_from{HLRQ_LIBM_SINHL_ARM64_SINHL_01,
 *     HLRQ_LIBM_SINHL_ARM64_SINHL_02, HLRQ_LIBM_SINHL_ARM64_SINHL_03,
 *     HLRQ_LIBM_SINHL_ARM64_SINHL_04, HLRQ_LIBM_SINHL_ARM64_SINHL_05}
 * - @llrid{LLRQ_LIBM_SINHL_ARM64_SINHL_02}: If @p ix is at least @p{0x7fff}
 *   (@p x is an infinity or a NaN), @p sinhl() shall return @p{x + x}.
 *   @traced_from{HLRQ_LIBM_SINHL_ARM64_SINHL_03,
 *     HLRQ_LIBM_SINHL_ARM64_SINHL_04}
 * - @llrid{LLRQ_LIBM_SINHL_ARM64_SINHL_03}: If @p ix is less than @p{0x7fff},
 *   @p sinhl() shall set @p s to -1 if @p jx is less than 0 and to 1 if it is
 *   not.
 *   @traced_from{HLRQ_LIBM_SINHL_ARM64_SINHL_01,
 *     HLRQ_LIBM_SINHL_ARM64_SINHL_05}
 * - @llrid{LLRQ_LIBM_SINHL_ARM64_SINHL_04}: If @p ix is less than
 *   @p{LDBL_EXP_BIAS - (LDBL_MANT_DIG + 1) / 2} and @p{shuge + x} is greater
 *   than 1, @p sinhl() shall return @p x.
 *   @traced_from{HLRQ_LIBM_SINHL_ARM64_SINHL_01,
 *     HLRQ_LIBM_SINHL_ARM64_SINHL_02}
 * - @llrid{LLRQ_LIBM_SINHL_ARM64_SINHL_05}: If @p ix is less than @p{0x3fff}
 *   (@p x is less than 1 in magnitude), and either @p ix is not less than
 *   @p{LDBL_EXP_BIAS - (LDBL_MANT_DIG + 1) / 2} or @p{shuge + x} is not greater
 *   than 1, @p sinhl() shall set @p x2 to @p{x * x} and @p dx2 to @p x2
 *   (rounded to a double), and return @p{((((((((((S25 * dx2 + S23) * dx2 +
 *   S21) * x2 + S19) * x2 + S17) * x2 + S15) * x2 + S13) * x2 + S11) * x2 +
 *   S9) * x2 + S7) * x2 + S5) * (x2 * x * x2) + S3 * (x2 * x) + x}.
 *   @traced_from{HLRQ_LIBM_SINHL_ARM64_SINHL_01}
 * - @llrid{LLRQ_LIBM_SINHL_ARM64_SINHL_06}: If @p ix is at least @p{0x3fff} and
 *   less than @p{0x4005} (@p x is in [1, 64) in magnitude), @p sinhl() shall
 *   call @p{__k_hexpl()} once with the result of @p fabsl() called with @p x,
 *   @p{&hi} and @p{&lo}, and return @p{s * (lo - 0.25 / (hi + lo) + hi)}.
 *   @traced_from{HLRQ_LIBM_SINHL_ARM64_SINHL_01}
 * - @llrid{LLRQ_LIBM_SINHL_ARM64_SINHL_07}: If @p ix is at least @p{0x4005} and
 *   less than @p{0x7fff} and the result of @p fabsl() called with @p x is not
 *   greater than @p{o_threshold}, @p sinhl() shall return @p s times the result
 *   of @p{__hexpl()} called once with the result of @p fabsl() called with
 *   @p x.
 *   @traced_from{HLRQ_LIBM_SINHL_ARM64_SINHL_01,
 *     HLRQ_LIBM_SINHL_ARM64_SINHL_05}
 * - @llrid{LLRQ_LIBM_SINHL_ARM64_SINHL_08}: If @p ix is at least @p{0x4005} and
 *   less than @p{0x7fff} and the result of @p fabsl() called with @p x is
 *   greater than @p{o_threshold}, @p sinhl() shall return @p{x * shuge}.
 *   @traced_from{HLRQ_LIBM_SINHL_ARM64_SINHL_05}
 *
 * @design
 * 1. Use the macro @p GET_LDBL_EXPSIGN() with the arguments @p jx and @p x.
 *    @llrref{LLRQ_LIBM_SINHL_ARM64_SINHL_01}
 * 2. Set @p ix to @p{jx & 0x7fff}. @llrref{LLRQ_LIBM_SINHL_ARM64_SINHL_01}
 * 3. If @p ix is greater than or equal to @p{0x7fff}:
 *    @llrref{LLRQ_LIBM_SINHL_ARM64_SINHL_02}
 *    1. Return @p{x + x}.
 * 4. Set @p s to @p 1. @llrref{LLRQ_LIBM_SINHL_ARM64_SINHL_03}
 * 5. If @p jx is less than @p 0: @llrref{LLRQ_LIBM_SINHL_ARM64_SINHL_03}
 *    1. Set @p s to @p -1.
 * 6. If @p ix is less than @p{0x4005}: @llrref{LLRQ_LIBM_SINHL_ARM64_SINHL_04},
 *    @llrref{LLRQ_LIBM_SINHL_ARM64_SINHL_05},
 *    @llrref{LLRQ_LIBM_SINHL_ARM64_SINHL_06}
 *    1. If @p ix is less than @p{LDBL_EXP_BIAS - (LDBL_MANT_DIG + 1) / 2}:
 *       @llrref{LLRQ_LIBM_SINHL_ARM64_SINHL_04},
 *       @llrref{LLRQ_LIBM_SINHL_ARM64_SINHL_05}
 *       1. If @p{shuge + x} is greater than @p 1:
 *          @llrref{LLRQ_LIBM_SINHL_ARM64_SINHL_04}
 *          1. Return @p x.
 *    2. If @p ix is less than @p{0x3fff}:
 *       @llrref{LLRQ_LIBM_SINHL_ARM64_SINHL_05}
 *       1. Set @p x2 to @p{x * x}.
 *       2. Set @p dx2 to @p x2.
 *       3. Return @p{((((((((((S25 * dx2 + S23) * dx2 + S21) * x2 + S19) * x2 +
 *          S17) * x2 + S15) * x2 + S13) * x2 + S11) * x2 + S9) * x2 + S7) *
 *          x2 + S5) * (x2 * x * x2) + S3 * (x2 * x) + x}.
 *    3. Call @p fabsl() with the argument @p x, then @p{__k_hexpl()} with the
 *       arguments that result, @p{&hi} and @p{&lo}.
 *       @llrref{LLRQ_LIBM_SINHL_ARM64_SINHL_06}
 *    4. Return @p{s * (lo - 0.25 / (hi + lo) + hi)}.
 *       @llrref{LLRQ_LIBM_SINHL_ARM64_SINHL_06}
 * 7. If the result of @p fabsl() called with the argument @p x is less than or
 *    equal to @p{o_threshold}: @llrref{LLRQ_LIBM_SINHL_ARM64_SINHL_07}
 *    1. Call @p fabsl() with the argument @p x, then @p{__hexpl()} with that
 *       result, and return @p s times its result.
 * 8. Return @p{x * shuge}. @llrref{LLRQ_LIBM_SINHL_ARM64_SINHL_08}
 *
 * @calls
 * - fabsl()
 * - `__k_hexpl()`
 * - `__hexpl()`
 */
long double
sinhl(long double x)
{
	long double hi,lo,x2;
	double dx2;
	double s;
	int16_t ix,jx;

	GET_LDBL_EXPSIGN(jx,x);
	ix = jx & 0x7fff;

    /* x is INF or NaN */
	if(ix >= 0x7fff) {
	    return x + x;
	}

	s = 1;
	if (jx < 0) {
	    s = -1;
	}

    /* |x| < 64, return x, s(x), or accurate s*(exp(|x|)/2-1/exp(|x|)/2) */
	if (ix < 0x4005) {		/* |x|<64 */
	    if (ix < LDBL_EXP_BIAS - (LDBL_MANT_DIG + 1) / 2) { /* |x|<TINY */
		if(shuge + x > 1) {
		    return(x);  /* sinh(tiny) = tiny with inexact */
		}
	    }
	    if (ix < 0x3fff) {		/* |x|<1 */
		x2 = x * x;
		dx2 = x2;
		return(((((((((((S25 * dx2 + S23) * dx2 +
		    S21) * x2 + S19) * x2 +
		    S17) * x2 + S15) * x2 + S13) * x2 + S11) * x2 + S9) * x2 +
		    S7) * x2 + S5) * (x2 * x * x2) + S3 * (x2 * x) + x);
	    }
	    __k_hexpl(fabsl(x), &hi, &lo);
	    return(s * (lo - 0.25 / (hi + lo) + hi));
	}

    /* |x| in [64, o_threshold], return correctly-overflowing s*exp(|x|)/2 */
	if (fabsl(x) <= o_threshold) {
	    return(s * __hexpl(fabsl(x)));
	}

    /* |x| > o_threshold, sinh(x) overflow */
	return x * shuge;
}

