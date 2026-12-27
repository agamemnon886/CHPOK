/* from: FreeBSD: head/lib/msun/src/s_tanhl.c XXX */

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
 * lib/msun/src/s_tanhl.c (main, 2813ca7d2514) to libpok's mathematical library,
 * as ld128/tanhl.c: the code for the long double of arm64 (binary128, whose
 * leading bit is implicit), built for that architecture only, the code for the
 * other format being in libpok/libm/ld80/tanhl.c; ENTERI() and RETURNI(), which
 * do nothing on x86_64 and arm64, are left out (a plain return) and so is
 * <ieeefp.h>, for i386; BIAS is LDBL_EXP_BIAS of math_private.h; k_hexpl() and
 * hexpl() of k_expl.h are __k_hexpl() and __hexpl() of libpok/libm/k_hexpl.c,
 * declared in math_private.h (the header is not included); the check of the
 * long double format (#error), which the build of each format makes, is left
 * out; the comments in hex of the constants that went past 80 columns are on a
 * line of their own above them; __predict_false(), a hint to the compiler, is
 * left out; the _2sumF() of math_private.h in divl() is written out, with a
 * local w; the first comment, which pointed to the double version, is in the
 * Doxygen header; x4, which only the code for ld80 uses, is not declared, and
 * the line of q that went past 80 columns is broken before its fourth term; the
 * alias of the binary128 name (__weak_reference), which libpok doesn't have, is
 * left out; the file and the functions have Doxygen headers, with their
 * requirements.
 *
 * Modified by Kirill Brazhnikov, 2026-12-24: one space on each side of the
 * binary operators, also in the code that the comments quote; the bodies of if,
 * else and loops are in braces; if and else instead of the conditional
 * operator.
 *
 * Modified by Kirill Brazhnikov, 2026-12-27: the comments use the present names
 * of the libraries.
 */

/**
 * @file
 * tanhl() of libm for the long double of arm64 (FreeBSD msun,
 * from fdlibm of Sun Microsystems).
 */

#include <float.h>
#include <math.h>
#include <stdint.h>

#include "fpmath.h"
#include "math_private.h"

static const volatile double tiny = 1.0e-300;
static const double one = 1.0;
/*
 * Domain [-0.25, 0.25], range ~[-2.4211e-37, 2.4211e-37]:
 * |tanh(x)/x - t(x)| < 2**121.6
 */
static const long double
/* -0x1555555555555555555555555554e.0p-114L */
T3 = -3.33333333333333333333333333333332980e-1L,
/*  0x1111111111111111111111110ab7b.0p-115L */
T5 = 1.33333333333333333333333333332707260e-1L,
/* -0x1ba1ba1ba1ba1ba1ba1ba17b5fc98.0p-117L */
T7 = -5.39682539682539682539682535723482314e-2L,
/*  0x1664f4882c10f9f32d6b1a12a25e5.0p-118L */
T9 = 2.18694885361552028218693591149061717e-2L,
/* -0x1226e355e6c23c8f5a5a0f386cb4d.0p-119L */
T11 = -8.86323552990219656883762347736381851e-3L,
/*  0x1d6d3d0e157ddfb403ad3637442c6.0p-121L */
T13 = 3.59212803657248101358314398220822722e-3L,
/* -0x17da36452b75e150c44cc34253b34.0p-122L */
T15 = -1.45583438705131796512568010348874662e-3L;
static const double
T17 = 5.9002744094556621e-4,		/*  0x1355824803668e.0p-63 */
T19 = -2.3912911424260516e-4,		/* -0x1f57d7734c8dde.0p-65 */
T21 = 9.6915379535512898e-5,		/*  0x1967e18ad6a6ca.0p-66 */
T23 = -3.9278322983156353e-5,		/* -0x1497d8e6b75729.0p-67 */
T25 = 1.5918887220143869e-5,		/*  0x10b1319998cafa.0p-68 */
T27 = -6.4514295231630956e-6,		/* -0x1b0f2b71b218eb.0p-70 */
T29 = 2.6120754043964365e-6,		/*  0x15e963a3cf3a39.0p-71 */
T31 = -1.0407567231003314e-6,		/* -0x1176041e656869.0p-72 */
T33 = 3.4744117554063574e-7;		/*  0x1750fe732cab9c.0p-74 */

/**
 * @funcname divl
 *
 * @description
 * Computes (a + b + c)/(d + e + f) in extra precision, for tanhl(), where the
 * numerator and the denominator are e^(2|x|)/2 as the sum a + b minus and plus
 * 1/2: the first two terms of each are added exactly (the sum of two long
 * doubles, the _2sumF() of FreeBSD's math_private.h written out), the quotient
 * r of their sums rounded to a float, and r corrected by the rest of the
 * numerator minus the denominator times r, divided by the denominator.
 *
 * @params
 * @table
 * @row{a, long double, [in] The upper part of the numerator, at least @p c in
 *   magnitude.}
 * @row{b, long double, [in] The rest of the numerator.}
 * @row{c, long double, [in] The term added to the numerator.}
 * @row{d, long double, [in] The upper part of the denominator, at least @p f in
 *   magnitude.}
 * @row{e, long double, [in] The rest of the denominator.}
 * @row{f, long double, [in] The term added to the denominator.}
 * @endtable
 *
 * @return The quotient (a + b + c)/(d + e + f).
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{inv, long double, The inverse of the denominator}
 * @row{r, long double, The quotient}
 * @row{w, long double, A sum of two terms (the exact sum's upper part)}
 * @row{fr, float, The quotient rounded to a float}
 * @row{fw, float, The denominator rounded to a float}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBM_TANHL_ARM64_DIVL_01}: If @p a and @p d are equal and in
 *   [0.75, 11], @p b and @p e are equal and less than an ulp of @p a in
 *   magnitude, @p c is -0.5 and @p f is 0.5 (as @p tanhl() calls it), @p divl()
 *   shall return @p{(a + b + c) / (d + e + f)}, within 1 ulp of the exact value
 *   when the rounding direction is to nearest.
 *   @traced_from{SRQ_LIBM_HYP_006, SRQ_LIBM_GEN_007}
 *   @traces_to{LLRQ_LIBM_TANHL_ARM64_DIVL_01}
 *
 * @llr
 * - @llrid{LLRQ_LIBM_TANHL_ARM64_DIVL_01}: @p divl() shall set, in this order,
 *   @p w to @p{a + c}, @p c to @p{(a - w) + c}, @p a to @p w, @p b to @p{b +
 *   c}, @p w to @p{d + f}, @p f to @p{(d - w) + f}, @p d to @p w, @p e to
 *   @p{e + f}, @p inv to @p{1 / (d + e)}, @p r to @p{(a + b) * inv}, @p fr to
 *   @p r, @p r to @p fr, @p fw to @p{d + e}, @p e to @p{d - fw + e}, @p d to
 *   @p fw, @p r to @p{r + (a - d * r + b - e * r) * inv} (@p fr and @p fw are
 *   floats: the values are rounded to a float), and return @p r.
 *   @traced_from{HLRQ_LIBM_TANHL_ARM64_DIVL_01}
 *
 * @design
 * 1. Set @p w to @p{a + c}. @llrref{LLRQ_LIBM_TANHL_ARM64_DIVL_01}
 * 2. Set @p c to @p{(a - w) + c}. @llrref{LLRQ_LIBM_TANHL_ARM64_DIVL_01}
 * 3. Set @p a to @p w. @llrref{LLRQ_LIBM_TANHL_ARM64_DIVL_01}
 * 4. Set @p b to @p{b + c}. @llrref{LLRQ_LIBM_TANHL_ARM64_DIVL_01}
 * 5. Set @p w to @p{d + f}. @llrref{LLRQ_LIBM_TANHL_ARM64_DIVL_01}
 * 6. Set @p f to @p{(d - w) + f}. @llrref{LLRQ_LIBM_TANHL_ARM64_DIVL_01}
 * 7. Set @p d to @p w. @llrref{LLRQ_LIBM_TANHL_ARM64_DIVL_01}
 * 8. Set @p e to @p{e + f}. @llrref{LLRQ_LIBM_TANHL_ARM64_DIVL_01}
 * 9. Set @p inv to @p{1 / (d + e)}. @llrref{LLRQ_LIBM_TANHL_ARM64_DIVL_01}
 * 10. Set @p r to @p{(a + b) * inv}. @llrref{LLRQ_LIBM_TANHL_ARM64_DIVL_01}
 * 11. Set @p fr to @p r. @llrref{LLRQ_LIBM_TANHL_ARM64_DIVL_01}
 * 12. Set @p r to @p fr. @llrref{LLRQ_LIBM_TANHL_ARM64_DIVL_01}
 * 13. Set @p fw to @p{d + e}. @llrref{LLRQ_LIBM_TANHL_ARM64_DIVL_01}
 * 14. Set @p e to @p{d - fw + e}. @llrref{LLRQ_LIBM_TANHL_ARM64_DIVL_01}
 * 15. Set @p d to @p fw. @llrref{LLRQ_LIBM_TANHL_ARM64_DIVL_01}
 * 16. Set @p r to @p{r + (a - d * r + b - e * r) * inv}.
 *     @llrref{LLRQ_LIBM_TANHL_ARM64_DIVL_01}
 * 17. Return @p r. @llrref{LLRQ_LIBM_TANHL_ARM64_DIVL_01}
 *
 * @calls
 * None.
 */
static inline long double
divl(long double a, long double b, long double c, long double d,
    long double e, long double f)
{
	long double inv, r, w;
	float fr, fw;

	w = a + c;
	c = (a - w) + c;
	a = w;
	b = b + c;
	w = d + f;
	f = (d - w) + f;
	d = w;
	e = e + f;

	inv = 1 / (d + e);

	r = (a + b) * inv;
	fr = r;
	r = fr;

	fw = d + e;
	e = d - fw + e;
	d = fw;

	r = r + (a - d * r + b - e * r) * inv;

	return r;
}

/**
 * @funcname tanhl
 *
 * @description
 * Computes the hyperbolic tangent of x (C standard), for the long double of
 * arm64 (binary128, whose leading bit is implicit), as the double tanh() does:
 * x itself when it is tiny (a nonzero x through a product that raises the
 * inexact exception); below 0.25 in magnitude, x + T3*x^3 + ..., a polynomial
 * of degree 33 (an error below 2 raised to the power -121.6 of tanh(x)/x on
 * [-0.25, 0.25], FreeBSD notes); below 40, from half of e^(2|x|), the sum hi +
 * lo of __k_hexpl(), as (hi + lo - 1/2)/(hi + lo + 1/2) with divl() below 1.5
 * and as 1 - 1/(hi + lo + 1/2) above; from 40 on, 1 - tiny, 1 rounded; the sign
 * of x is given back. The infinities give 1 with their sign, the NaNs a NaN.
 *
 * @params
 * @table
 * @row{x, long double, [in] The argument.}
 * @endtable
 *
 * @return The hyperbolic tangent of x, or a NaN.
 *
 * @globals
 * @table
 * @row{tiny, const volatile double, 1.0e-300, whose difference with 1 raises
 *   the inexact exception}
 * @row{one, const double, 1.0}
 * @row{T3, const long double, The coefficient of x raised to the power 3}
 * @row{T5, const long double, The coefficient of x raised to the power 5}
 * @row{T7, const long double, The coefficient of x raised to the power 7}
 * @row{T9, const long double, The coefficient of x raised to the power 9}
 * @row{T11, const long double, The coefficient of x raised to the power 11}
 * @row{T13, const long double, The coefficient of x raised to the power 13}
 * @row{T15, const long double, The coefficient of x raised to the power 15}
 * @row{T17, const double, The coefficient of x raised to the power 17}
 * @row{T19, const double, The coefficient of x raised to the power 19}
 * @row{T21, const double, The coefficient of x raised to the power 21}
 * @row{T23, const double, The coefficient of x raised to the power 23}
 * @row{T25, const double, The coefficient of x raised to the power 25}
 * @row{T27, const double, The coefficient of x raised to the power 27}
 * @row{T29, const double, The coefficient of x raised to the power 29}
 * @row{T31, const double, The coefficient of x raised to the power 31}
 * @row{T33, const double, The coefficient of x raised to the power 33}
 * @endtable
 *
 * @locals
 * @table
 * @row{hi, long double, The upper part of e^(2|x|)/2}
 * @row{lo, long double, The rest of e^(2|x|)/2}
 * @row{s, long double, The sign of @p x: 1 or -1}
 * @row{x2, long double, The square of @p x}
 * @row{z, long double, The hyperbolic tangent of |x|}
 * @row{q, long double, The terms of the polynomial from x raised to the power
 *   5}
 * @row{dx2, double, The square of @p x, rounded to a double, for the terms of
 *   double coefficients}
 * @row{jx, int16_t, The bits of the sign and the exponent of @p x}
 * @row{ix, int16_t, The bits of the exponent of @p x}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBM_TANHL_ARM64_TANHL_01}: If @p x is finite, @p tanhl() shall
 *   return the hyperbolic tangent of @p x, within 2 ulp of the exact value when
 *   the rounding direction is to nearest.
 *   @traced_from{SRQ_LIBM_HYP_006, SRQ_LIBM_GEN_007}
 *   @traces_to{LLRQ_LIBM_TANHL_ARM64_TANHL_01, LLRQ_LIBM_TANHL_ARM64_TANHL_05,
 *     LLRQ_LIBM_TANHL_ARM64_TANHL_06, LLRQ_LIBM_TANHL_ARM64_TANHL_07,
 *     LLRQ_LIBM_TANHL_ARM64_TANHL_08, LLRQ_LIBM_TANHL_ARM64_TANHL_09,
 *     LLRQ_LIBM_TANHL_ARM64_TANHL_10, LLRQ_LIBM_TANHL_ARM64_TANHL_11}
 * - @hlrid{HLRQ_LIBM_TANHL_ARM64_TANHL_02}: If @p x is +0 or -0, @p tanhl()
 *   shall return @p x.
 *   @traced_from{SRQ_LIBM_HYP_006}
 *   @traces_to{LLRQ_LIBM_TANHL_ARM64_TANHL_01, LLRQ_LIBM_TANHL_ARM64_TANHL_04}
 * - @hlrid{HLRQ_LIBM_TANHL_ARM64_TANHL_03}: If @p x is an infinity, @p tanhl()
 *   shall return 1 with the sign of @p x.
 *   @traced_from{SRQ_LIBM_HYP_006}
 *   @traces_to{LLRQ_LIBM_TANHL_ARM64_TANHL_01, LLRQ_LIBM_TANHL_ARM64_TANHL_02,
 *     LLRQ_LIBM_TANHL_ARM64_TANHL_03}
 * - @hlrid{HLRQ_LIBM_TANHL_ARM64_TANHL_04}: If @p x is a NaN, @p tanhl() shall
 *   return a NaN.
 *   @traced_from{SRQ_LIBM_HYP_006}
 *   @traces_to{LLRQ_LIBM_TANHL_ARM64_TANHL_01, LLRQ_LIBM_TANHL_ARM64_TANHL_02,
 *     LLRQ_LIBM_TANHL_ARM64_TANHL_03}
 *
 * @llr
 * - @llrid{LLRQ_LIBM_TANHL_ARM64_TANHL_01}: @p tanhl() shall set @p jx with
 *   @p{GET_LDBL_EXPSIGN()} called with @p jx and @p x (the bits of the sign and
 *   the exponent of @p x) and @p ix to @p{jx & 0x7fff}.
 *   @traced_from{HLRQ_LIBM_TANHL_ARM64_TANHL_01,
 *     HLRQ_LIBM_TANHL_ARM64_TANHL_02, HLRQ_LIBM_TANHL_ARM64_TANHL_03,
 *     HLRQ_LIBM_TANHL_ARM64_TANHL_04}
 * - @llrid{LLRQ_LIBM_TANHL_ARM64_TANHL_02}: If @p ix is at least @p{0x7fff}
 *   (@p x is an infinity or a NaN) and @p jx is at least 0, @p tanhl() shall
 *   return @p{one / x + one}.
 *   @traced_from{HLRQ_LIBM_TANHL_ARM64_TANHL_03,
 *     HLRQ_LIBM_TANHL_ARM64_TANHL_04}
 * - @llrid{LLRQ_LIBM_TANHL_ARM64_TANHL_03}: If @p ix is at least @p{0x7fff} and
 *   @p jx is less than 0, @p tanhl() shall return @p{one / x - one}.
 *   @traced_from{HLRQ_LIBM_TANHL_ARM64_TANHL_03,
 *     HLRQ_LIBM_TANHL_ARM64_TANHL_04}
 * - @llrid{LLRQ_LIBM_TANHL_ARM64_TANHL_04}: If @p ix is less than
 *   @p{LDBL_EXP_BIAS - (LDBL_MANT_DIG + 1) / 2} and @p x is equal to 0,
 *   @p tanhl() shall return @p x.
 *   @traced_from{HLRQ_LIBM_TANHL_ARM64_TANHL_02}
 * - @llrid{LLRQ_LIBM_TANHL_ARM64_TANHL_05}: If @p ix is less than
 *   @p{LDBL_EXP_BIAS - (LDBL_MANT_DIG + 1) / 2} and @p x is not equal to 0,
 *   @p tanhl() shall return @p{(0x1p200 * x - x) * 0x1p-200}.
 *   @traced_from{HLRQ_LIBM_TANHL_ARM64_TANHL_01}
 * - @llrid{LLRQ_LIBM_TANHL_ARM64_TANHL_06}: If @p ix is less than @p{0x3ffd}
 *   (@p x is less than 0.25 in magnitude) and not less than
 *   @p{LDBL_EXP_BIAS - (LDBL_MANT_DIG + 1) / 2}, @p tanhl() shall set @p x2 to
 *   @p{x * x}, @p dx2 to @p x2 (rounded to a double) and @p q to
 *   @p{((((((((((((((T33 * dx2 + T31) * dx2 + T29) * dx2 + T27) * dx2 + T25) *
 *   x2 + T23) * x2 + T21) * x2 + T19) * x2 + T17) * x2 + T15) * x2 + T13) *
 *   x2 + T11) * x2 + T9) * x2 + T7) * x2 + T5) * (x2 * x * x2)}, and return
 *   @p{q + T3 * (x2 * x) + x}.
 *   @traced_from{HLRQ_LIBM_TANHL_ARM64_TANHL_01}
 * - @llrid{LLRQ_LIBM_TANHL_ARM64_TANHL_07}: If @p ix is at least @p{0x3ffd} and
 *   @p ix is less than @p{0x7fff}, and either @p ix is less than @p{0x4004} or
 *   the result of @p fabsl() called with @p x is less than 40, @p tanhl() shall
 *   call @p{__k_hexpl()} once with 2 times the result of @p fabsl() called with
 *   @p x, @p{&hi} and @p{&lo}.
 *   @traced_from{HLRQ_LIBM_TANHL_ARM64_TANHL_01}
 * - @llrid{LLRQ_LIBM_TANHL_ARM64_TANHL_08}: If @p ix is at least @p{0x3ffd} and
 *   @p ix is less than @p{0x7fff}, and either @p ix is less than @p{0x4004} or
 *   the result of @p fabsl() called with @p x is less than 40, @p ix is less
 *   than @p{0x4001} and the result of @p fabsl() called with @p x is less than
 *   1.5, @p tanhl() shall then set @p z to the result of @p divl() called once
 *   with @p hi, @p lo, -0.5, @p hi, @p lo and 0.5.
 *   @traced_from{HLRQ_LIBM_TANHL_ARM64_TANHL_01}
 * - @llrid{LLRQ_LIBM_TANHL_ARM64_TANHL_09}: If @p ix is at least @p{0x3ffd} and
 *   @p ix is less than @p{0x7fff}, and either @p ix is less than @p{0x4004} or
 *   the result of @p fabsl() called with @p x is less than 40, and either @p ix
 *   is not less than @p{0x4001} or the result of @p fabsl() called with @p x is
 *   not less than 1.5, @p tanhl() shall then set @p z to @p{one -
 *   one / (lo + 0.5 + hi)}.
 *   @traced_from{HLRQ_LIBM_TANHL_ARM64_TANHL_01}
 * - @llrid{LLRQ_LIBM_TANHL_ARM64_TANHL_10}: If @p ix is at least @p{0x4004} and
 *   less than @p{0x7fff} and the result of @p fabsl() called with @p x is not
 *   less than 40, @p tanhl() shall set @p z to @p{one - tiny}.
 *   @traced_from{HLRQ_LIBM_TANHL_ARM64_TANHL_01}
 * - @llrid{LLRQ_LIBM_TANHL_ARM64_TANHL_11}: If @p ix is at least @p{0x3ffd} and
 *   less than @p{0x7fff}, @p tanhl() shall then set @p s to -1 if @p jx is less
 *   than 0 and to 1 if it is not, and return @p{s * z}.
 *   @traced_from{HLRQ_LIBM_TANHL_ARM64_TANHL_01}
 *
 * @design
 * 1. Use the macro @p GET_LDBL_EXPSIGN() with the arguments @p jx and @p x.
 *    @llrref{LLRQ_LIBM_TANHL_ARM64_TANHL_01}
 * 2. Set @p ix to @p{jx & 0x7fff}. @llrref{LLRQ_LIBM_TANHL_ARM64_TANHL_01}
 * 3. If @p ix is greater than or equal to @p{0x7fff}:
 *    @llrref{LLRQ_LIBM_TANHL_ARM64_TANHL_02},
 *    @llrref{LLRQ_LIBM_TANHL_ARM64_TANHL_03}
 *    1. If @p jx is greater than or equal to @p 0:
 *       @llrref{LLRQ_LIBM_TANHL_ARM64_TANHL_02}
 *       1. Return @p{one / x + one}.
 *    2. Otherwise: @llrref{LLRQ_LIBM_TANHL_ARM64_TANHL_03}
 *       1. Return @p{one / x - one}.
 * 4. If @p ix is less than @p{0x4004} or the result of @p fabsl() called with
 *    the argument @p x is less than @p 40:
 *    @llrref{LLRQ_LIBM_TANHL_ARM64_TANHL_04},
 *    @llrref{LLRQ_LIBM_TANHL_ARM64_TANHL_05},
 *    @llrref{LLRQ_LIBM_TANHL_ARM64_TANHL_06},
 *    @llrref{LLRQ_LIBM_TANHL_ARM64_TANHL_07},
 *    @llrref{LLRQ_LIBM_TANHL_ARM64_TANHL_08},
 *    @llrref{LLRQ_LIBM_TANHL_ARM64_TANHL_09}
 *    1. If @p ix is less than @p{LDBL_EXP_BIAS - (LDBL_MANT_DIG + 1) / 2}:
 *       @llrref{LLRQ_LIBM_TANHL_ARM64_TANHL_04},
 *       @llrref{LLRQ_LIBM_TANHL_ARM64_TANHL_05}
 *       1. If @p x is equal to @p 0: @llrref{LLRQ_LIBM_TANHL_ARM64_TANHL_04}
 *          1. Return @p x.
 *       2. Otherwise: @llrref{LLRQ_LIBM_TANHL_ARM64_TANHL_05}
 *          1. Return @p{(0x1p200 * x - x) * 0x1p-200}.
 *    2. If @p ix is less than @p{0x3ffd}:
 *       @llrref{LLRQ_LIBM_TANHL_ARM64_TANHL_06}
 *       1. Set @p x2 to @p{x * x}.
 *       2. Set @p dx2 to @p x2.
 *       3. Set @p q to @p{((((((((((((((T33 * dx2 + T31) * dx2 + T29) * dx2 +
 *          T27) * dx2 + T25) * x2 + T23) * x2 + T21) * x2 + T19) * x2 + T17) *
 *          x2 + T15) * x2 + T13) * x2 + T11) * x2 + T9) * x2 + T7) * x2 + T5) *
 *          (x2 * x * x2)}.
 *       4. Return @p{q + T3 * (x2 * x) + x}.
 *    3. Call @p fabsl() with the argument @p x, then @p{__k_hexpl()} with the
 *       arguments 2 times that result, @p{&hi} and @p{&lo}.
 *       @llrref{LLRQ_LIBM_TANHL_ARM64_TANHL_07}
 *    4. If @p ix is less than @p{0x4001} and the result of @p fabsl() called
 *       with the argument @p x is less than @p{1.5}:
 *       @llrref{LLRQ_LIBM_TANHL_ARM64_TANHL_08}
 *       1. Call @p divl() with the arguments @p hi, @p lo, @p{-0.5}, @p hi,
 *          @p lo and @p{0.5}, and store the result in @p z.
 *    5. Otherwise: @llrref{LLRQ_LIBM_TANHL_ARM64_TANHL_09}
 *       1. Set @p z to @p{one - one / (lo + 0.5 + hi)}.
 * 5. Otherwise: @llrref{LLRQ_LIBM_TANHL_ARM64_TANHL_10}
 *    1. Set @p z to @p{one - tiny}.
 * 6. Set @p s to @p 1. @llrref{LLRQ_LIBM_TANHL_ARM64_TANHL_11}
 * 7. If @p jx is less than @p 0: @llrref{LLRQ_LIBM_TANHL_ARM64_TANHL_11}
 *    1. Set @p s to @p -1.
 * 8. Return @p{s * z}. @llrref{LLRQ_LIBM_TANHL_ARM64_TANHL_11}
 *
 * @calls
 * - fabsl()
 * - `__k_hexpl()`
 * - divl()
 */
long double
tanhl(long double x)
{
	long double hi,lo,s,x2,z;
	double dx2;
	int16_t jx,ix;

	GET_LDBL_EXPSIGN(jx,x);
	ix = jx & 0x7fff;

    /* x is INF or NaN */
	if(ix >= 0x7fff) {
	    if (jx >= 0) {
		return one / x + one;    /* tanh(+-inf)=+-1 */
	    } else {
		return one / x - one;    /* tanh(NaN) = NaN */
	    }
	}

    /* |x| < 40 */
	if (ix < 0x4004 || fabsl(x) < 40) {	/* |x|<40 */
	    if (ix < LDBL_EXP_BIAS - (LDBL_MANT_DIG + 1) / 2) {	/* |x|<TINY */
		/* tanh(+-0) = +0; tanh(tiny) = tiny(-+) with inexact: */
		if (x == 0) {
		    return x;
		} else {
		    return (0x1p200 * x - x) * 0x1p-200;
		}
	    }
	    if (ix < 0x3ffd) {		/* |x|<0.25 */
		x2 = x * x;
		dx2 = x2;
#if 0
		return(((((((((((((((T33 * dx2 + T31) * dx2 + T29) * dx2 +
		    T27) * dx2 + T25) * x2 + T23) * x2 + T21) * x2 + T19) * x2 +
		    T17) * x2 + T15) * x2 + T13) * x2 + T11) * x2 + T9) * x2 +
		    T7) * x2 + T5) * (x2 * x * x2) + T3 * (x2 * x) + x);
#else
		long double q = ((((((((((((((T33 * dx2 + T31) * dx2 +
		    T29) * dx2 + T27) * dx2 + T25) * x2 + T23) * x2 +
		    T21) * x2 + T19) * x2 + T17) * x2 + T15) * x2 + T13) * x2 +
		    T11) * x2 + T9) * x2 + T7) * x2 + T5) * (x2 * x * x2);
		return(q + T3 * (x2 * x) + x);
#endif
	    }
	    __k_hexpl(2 * fabsl(x), &hi, &lo);
	    if (ix < 0x4001 && fabsl(x) < 1.5) {	/* |x|<1.5 */
		z = divl(hi, lo, -0.5, hi, lo, 0.5);
	    } else {
		z = one - one / (lo + 0.5 + hi);
	    }
    /* |x| >= 40, return +-1 */
	} else {
	    z = one - tiny;		/* raise inexact flag */
	}
	s = 1;
	if (jx < 0) {
	    s = -1;
	}
	return(s * z);
}

