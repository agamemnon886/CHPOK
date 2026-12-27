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
 * as ld80/sinhl.c: the code for the long double of x86_64 (the 80-bit extended
 * format, whose leading bit is explicit), built for that architecture only, the
 * code for the other format being in libpok/libm/ld128/sinhl.c; ENTERI() and
 * RETURNI(), which do nothing on x86_64 and arm64, are left out (a plain
 * return) and so is <ieeefp.h>, for i386; BIAS is LDBL_EXP_BIAS of
 * math_private.h; k_hexpl() and hexpl() of k_expl.h are __k_hexpl() and
 * __hexpl() of libpok/libm/k_hexpl.c, declared in math_private.h (the header is
 * not included); the check of the long double format (#error), which the build
 * of each format makes, is left out; the constant of LD80C() and its macro (S3)
 * are a long double initialised with the decimal value, which is what LD80C()
 * gives on x86_64; the first comment, which pointed to the double version, is
 * in the Doxygen header; the alias of the binary128 name (__weak_reference),
 * which libpok doesn't have, is left out; the file and the function have
 * Doxygen headers, with their requirements.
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
 * sinhl() of libm for the long double of x86_64 (FreeBSD msun,
 * from fdlibm of Sun Microsystems).
 */

#include <float.h>
#include <math.h>
#include <stdint.h>

#include "fpmath.h"
#include "math_private.h"

static const long double shuge = 0x1p16383L;
/*
 * Domain [-1, 1], range ~[-6.6749e-22, 6.6749e-22]:
 * |sinh(x)/x - s(x)| < 2**-70.3
 */
static const long double
S3 = 1.66666666666666666658e-1L;
static const double
S5 = 8.3333333333333332e-3,		/*  0x11111111111111.0p-59 */
S7 = 1.9841269841270074e-4,		/*  0x1a01a01a01a070.0p-65 */
S9 = 2.7557319223873889e-6,		/*  0x171de3a5565fe6.0p-71 */
S11 = 2.5052108406704084e-8,		/*  0x1ae6456857530f.0p-78 */
S13 = 1.6059042748655297e-10,		/*  0x161245fa910697.0p-85 */
S15 = 7.6470006914396920e-13,		/*  0x1ae7ce4eff2792.0p-93 */
S17 = 2.8346142308424267e-15;		/*  0x19882ce789ffc6.0p-101 */

/* log(2**16385 - 0.5) rounded up: */
static const float
o_threshold = 1.13572168e4;		/*  0xb174de.0p-10 */

/**
 * @funcname sinhl
 *
 * @description
 * Computes the hyperbolic sine of x (C standard), for the long double of x86_64
 * (the 80-bit extended format, whose significand holds its leading bit), as the
 * double sinh() does: x itself when it is tiny; below 1 in magnitude, x +
 * S3*x^3 + ..., a polynomial of degree 17 (an error below 2 raised to the power
 * -70.3 of sinh(x)/x on [-1, 1], FreeBSD notes); from 1 to 64, the sign of x
 * times (e^|x| - 1/e^|x|)/2, with half of e^|x| as the sum hi + lo of
 * __k_hexpl(); up to o_threshold, the sign of x times half of e^|x| from
 * __hexpl(), which overflows when the result does; beyond, x*shuge, which
 * overflows. The infinities and NaNs give x + x.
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
 * @row{S5, const double, The coefficient of x raised to the power 5}
 * @row{S7, const double, The coefficient of x raised to the power 7}
 * @row{S9, const double, The coefficient of x raised to the power 9}
 * @row{S11, const double, The coefficient of x raised to the power 11}
 * @row{S13, const double, The coefficient of x raised to the power 13}
 * @row{S15, const double, The coefficient of x raised to the power 15}
 * @row{S17, const double, The coefficient of x raised to the power 17}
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
 * @row{x4, long double, The fourth power of @p x}
 * @row{s, double, The sign of @p x: 1 or -1}
 * @row{ix, int16_t, The bits of the exponent of @p x}
 * @row{jx, int16_t, The bits of the sign and the exponent of @p x}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBM_SINHL_X86_64_SINHL_01}: If @p x is finite and the
 *   magnitude of the hyperbolic sine of @p x is not greater than the largest
 *   finite long double, @p sinhl() shall return the hyperbolic sine of @p x,
 *   within 2 ulp of the exact value when the rounding direction is to nearest.
 *   @traced_from{SRQ_LIBM_HYP_005, SRQ_LIBM_GEN_007}
 *   @traces_to{LLRQ_LIBM_SINHL_X86_64_SINHL_01,
 *     LLRQ_LIBM_SINHL_X86_64_SINHL_03, LLRQ_LIBM_SINHL_X86_64_SINHL_04,
 *     LLRQ_LIBM_SINHL_X86_64_SINHL_05, LLRQ_LIBM_SINHL_X86_64_SINHL_06,
 *     LLRQ_LIBM_SINHL_X86_64_SINHL_07}
 * - @hlrid{HLRQ_LIBM_SINHL_X86_64_SINHL_02}: If @p x is +0 or -0, @p sinhl()
 *   shall return @p x.
 *   @traced_from{SRQ_LIBM_HYP_005}
 *   @traces_to{LLRQ_LIBM_SINHL_X86_64_SINHL_01,
 *     LLRQ_LIBM_SINHL_X86_64_SINHL_04}
 * - @hlrid{HLRQ_LIBM_SINHL_X86_64_SINHL_03}: If @p x is an infinity, @p sinhl()
 *   shall return @p x.
 *   @traced_from{SRQ_LIBM_HYP_005}
 *   @traces_to{LLRQ_LIBM_SINHL_X86_64_SINHL_01,
 *     LLRQ_LIBM_SINHL_X86_64_SINHL_02}
 * - @hlrid{HLRQ_LIBM_SINHL_X86_64_SINHL_04}: If @p x is a NaN, @p sinhl() shall
 *   return a NaN.
 *   @traced_from{SRQ_LIBM_HYP_005}
 *   @traces_to{LLRQ_LIBM_SINHL_X86_64_SINHL_01,
 *     LLRQ_LIBM_SINHL_X86_64_SINHL_02}
 * - @hlrid{HLRQ_LIBM_SINHL_X86_64_SINHL_05}: If @p x is finite and the
 *   magnitude of the hyperbolic sine of @p x is greater than the largest finite
 *   long double, @p sinhl() shall return @p{HUGE_VALL}, with the sign of @p x,
 *   and raise @p{FE_OVERFLOW}, when the rounding direction is to nearest.
 *   @traced_from{SRQ_LIBM_HYP_005}
 *   @traces_to{LLRQ_LIBM_SINHL_X86_64_SINHL_01,
 *     LLRQ_LIBM_SINHL_X86_64_SINHL_03, LLRQ_LIBM_SINHL_X86_64_SINHL_07,
 *     LLRQ_LIBM_SINHL_X86_64_SINHL_08}
 *
 * @llr
 * - @llrid{LLRQ_LIBM_SINHL_X86_64_SINHL_01}: @p sinhl() shall set @p jx with
 *   @p{GET_LDBL_EXPSIGN()} called with @p jx and @p x (the bits of the sign and
 *   the exponent of @p x) and @p ix to @p{jx & 0x7fff}.
 *   @traced_from{HLRQ_LIBM_SINHL_X86_64_SINHL_01,
 *     HLRQ_LIBM_SINHL_X86_64_SINHL_02, HLRQ_LIBM_SINHL_X86_64_SINHL_03,
 *     HLRQ_LIBM_SINHL_X86_64_SINHL_04, HLRQ_LIBM_SINHL_X86_64_SINHL_05}
 * - @llrid{LLRQ_LIBM_SINHL_X86_64_SINHL_02}: If @p ix is at least @p{0x7fff}
 *   (@p x is an infinity or a NaN), @p sinhl() shall return @p{x + x}.
 *   @traced_from{HLRQ_LIBM_SINHL_X86_64_SINHL_03,
 *     HLRQ_LIBM_SINHL_X86_64_SINHL_04}
 * - @llrid{LLRQ_LIBM_SINHL_X86_64_SINHL_03}: If @p ix is less than @p{0x7fff},
 *   @p sinhl() shall set @p s to -1 if @p jx is less than 0 and to 1 if it is
 *   not.
 *   @traced_from{HLRQ_LIBM_SINHL_X86_64_SINHL_01,
 *     HLRQ_LIBM_SINHL_X86_64_SINHL_05}
 * - @llrid{LLRQ_LIBM_SINHL_X86_64_SINHL_04}: If @p ix is less than
 *   @p{LDBL_EXP_BIAS - (LDBL_MANT_DIG + 1) / 2} and @p{shuge + x} is greater
 *   than 1, @p sinhl() shall return @p x.
 *   @traced_from{HLRQ_LIBM_SINHL_X86_64_SINHL_01,
 *     HLRQ_LIBM_SINHL_X86_64_SINHL_02}
 * - @llrid{LLRQ_LIBM_SINHL_X86_64_SINHL_05}: If @p ix is less than @p{0x3fff}
 *   (@p x is less than 1 in magnitude), and either @p ix is not less than
 *   @p{LDBL_EXP_BIAS - (LDBL_MANT_DIG + 1) / 2} or @p{shuge + x} is not greater
 *   than 1, @p sinhl() shall set @p x2 to @p{x * x} and @p x4 to @p{x2 * x2},
 *   and return @p{((S17 * x2 + S15) * x4 + (S13 * x2 + S11)) * (x2 * x * x4 *
 *   x4) + ((S9 * x2 + S7) * x2 + S5) * (x2 * x * x2) + S3 * (x2 * x) + x}.
 *   @traced_from{HLRQ_LIBM_SINHL_X86_64_SINHL_01}
 * - @llrid{LLRQ_LIBM_SINHL_X86_64_SINHL_06}: If @p ix is at least @p{0x3fff}
 *   and less than @p{0x4005} (@p x is in [1, 64) in magnitude), @p sinhl()
 *   shall call @p{__k_hexpl()} once with the result of @p fabsl() called with
 *   @p x, @p{&hi} and @p{&lo}, and return @p{s * (lo - 0.25 / (hi + lo) + hi)}.
 *   @traced_from{HLRQ_LIBM_SINHL_X86_64_SINHL_01}
 * - @llrid{LLRQ_LIBM_SINHL_X86_64_SINHL_07}: If @p ix is at least @p{0x4005}
 *   and less than @p{0x7fff} and the result of @p fabsl() called with @p x is
 *   not greater than @p{o_threshold}, @p sinhl() shall return @p s times the
 *   result of @p{__hexpl()} called once with the result of @p fabsl() called
 *   with @p x.
 *   @traced_from{HLRQ_LIBM_SINHL_X86_64_SINHL_01,
 *     HLRQ_LIBM_SINHL_X86_64_SINHL_05}
 * - @llrid{LLRQ_LIBM_SINHL_X86_64_SINHL_08}: If @p ix is at least @p{0x4005}
 *   and less than @p{0x7fff} and the result of @p fabsl() called with @p x is
 *   greater than @p{o_threshold}, @p sinhl() shall return @p{x * shuge}.
 *   @traced_from{HLRQ_LIBM_SINHL_X86_64_SINHL_05}
 *
 * @design
 * 1. Use the macro @p GET_LDBL_EXPSIGN() with the arguments @p jx and @p x.
 *    @llrref{LLRQ_LIBM_SINHL_X86_64_SINHL_01}
 * 2. Set @p ix to @p{jx & 0x7fff}. @llrref{LLRQ_LIBM_SINHL_X86_64_SINHL_01}
 * 3. If @p ix is greater than or equal to @p{0x7fff}:
 *    @llrref{LLRQ_LIBM_SINHL_X86_64_SINHL_02}
 *    1. Return @p{x + x}.
 * 4. Set @p s to @p 1. @llrref{LLRQ_LIBM_SINHL_X86_64_SINHL_03}
 * 5. If @p jx is less than @p 0: @llrref{LLRQ_LIBM_SINHL_X86_64_SINHL_03}
 *    1. Set @p s to @p -1.
 * 6. If @p ix is less than @p{0x4005}:
 *    @llrref{LLRQ_LIBM_SINHL_X86_64_SINHL_04},
 *    @llrref{LLRQ_LIBM_SINHL_X86_64_SINHL_05},
 *    @llrref{LLRQ_LIBM_SINHL_X86_64_SINHL_06}
 *    1. If @p ix is less than @p{LDBL_EXP_BIAS - (LDBL_MANT_DIG + 1) / 2}:
 *       @llrref{LLRQ_LIBM_SINHL_X86_64_SINHL_04},
 *       @llrref{LLRQ_LIBM_SINHL_X86_64_SINHL_05}
 *       1. If @p{shuge + x} is greater than @p 1:
 *          @llrref{LLRQ_LIBM_SINHL_X86_64_SINHL_04}
 *          1. Return @p x.
 *    2. If @p ix is less than @p{0x3fff}:
 *       @llrref{LLRQ_LIBM_SINHL_X86_64_SINHL_05}
 *       1. Set @p x2 to @p{x * x}.
 *       2. Set @p x4 to @p{x2 * x2}.
 *       3. Return @p{((S17 * x2 + S15) * x4 + (S13 * x2 + S11)) * (x2 * x *
 *          x4 * x4) + ((S9 * x2 + S7) * x2 + S5) * (x2 * x * x2) + S3 * (x2 *
 *          x) + x}.
 *    3. Call @p fabsl() with the argument @p x, then @p{__k_hexpl()} with the
 *       arguments that result, @p{&hi} and @p{&lo}.
 *       @llrref{LLRQ_LIBM_SINHL_X86_64_SINHL_06}
 *    4. Return @p{s * (lo - 0.25 / (hi + lo) + hi)}.
 *       @llrref{LLRQ_LIBM_SINHL_X86_64_SINHL_06}
 * 7. If the result of @p fabsl() called with the argument @p x is less than or
 *    equal to @p{o_threshold}: @llrref{LLRQ_LIBM_SINHL_X86_64_SINHL_07}
 *    1. Call @p fabsl() with the argument @p x, then @p{__hexpl()} with that
 *       result, and return @p s times its result.
 * 8. Return @p{x * shuge}. @llrref{LLRQ_LIBM_SINHL_X86_64_SINHL_08}
 *
 * @calls
 * - fabsl()
 * - `__k_hexpl()`
 * - `__hexpl()`
 */
long double
sinhl(long double x)
{
	long double hi,lo,x2,x4;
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
		x4 = x2 * x2;
		return(((S17 * x2 + S15) * x4 + (S13 * x2 + S11)) *
		    (x2 * x * x4 * x4) + ((S9 * x2 + S7) * x2 + S5) *
		    (x2 * x * x2) + S3 * (x2 * x) + x);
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

