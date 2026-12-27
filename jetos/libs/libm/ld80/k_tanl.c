/*
 * ====================================================
 * Copyright 2004 Sun Microsystems, Inc.  All Rights Reserved.
 * Copyright (c) 2008 Steven G. Kargl, David Schultz, Bruce D. Evans.
 *
 * Permission to use, copy, modify, and distribute this
 * software is freely granted, provided that this notice
 * is preserved.
 * ====================================================
 *
 * Copyright (C) 2026 Kirill Brazhnikov <agamemnon886@gmail.com>
 * Modified by Kirill Brazhnikov, 2026-12-19: ported from FreeBSD
 * lib/msun/ld80/k_tanl.c (main, 2813ca7d2514) to libpok's mathematical library,
 * as ld80/k_tanl.c: the code for the long double of x86_64 (the 80-bit extended
 * format, whose leading bit is explicit), built for that architecture only, the
 * code for the other format being in libpok/libm/ld128/k_tanl.c; the switch for
 * amd64 and i386 is resolved to its branch for x86_64, whose constants are sums
 * of two volatile doubles: the macros that stood for the sums (T3, T5, T7, pio4
 * and pio4lo) are written out where they are used; the first comment, which
 * pointed to k_tan.c, is left out; the file and the function have Doxygen
 * headers, with their requirements.
 *
 * Modified by Kirill Brazhnikov, 2026-12-24: one space on each side of the
 * binary operators; the bodies of if, else and loops are in braces; if and else
 * instead of the conditional operator.
 *
 * Modified by Kirill Brazhnikov, 2026-12-27: the comments use the present names
 * of the libraries.
 */

/**
 * @file
 * @p{__kernel_tanl()} of libm for the long double of x86_64
 * (FreeBSD msun, from fdlibm of Sun Microsystems).
 */

#include <math.h>

#include "math_private.h"

/*
 * Domain [-0.67434, 0.67434], range ~[-2.25e-22, 1.921e-22]
 * |tan(x)/x - t(x)| < 2**-71.9
 *
 * See k_cosl.c for more details about the polynomial.
 */
/* Long double constants are slow on these arches, and broken on i386. */
static const volatile double
T3hi = 0.33333333333333331,		/*  0x15555555555555.0p-54 */
T3lo = 1.8350121769317163e-17,		/*  0x15280000000000.0p-108 */
T5hi = 0.13333333333333336,		/*  0x11111111111112.0p-55 */
T5lo = 1.3051083651294260e-17,		/*  0x1e180000000000.0p-109 */
T7hi = 0.053968253968250494,		/*  0x1ba1ba1ba1b827.0p-57 */
T7lo = 3.1509625637859973e-18,		/*  0x1d100000000000.0p-111 */
pio4_hi = 0.78539816339744828,		/*  0x1921fb54442d18.0p-53 */
pio4_lo = 3.0628711372715500e-17,	/*  0x11a80000000000.0p-107 */
pio4lo_hi = -1.2541394031670831e-20,	/* -0x1d9cceba3f91f2.0p-119 */
pio4lo_lo = 6.1493048227390915e-37;	/*  0x1a280000000000.0p-173 */

static const double
T9 = 0.021869488536312216,		/*  0x1664f4882cc1c2.0p-58 */
T11 = 0.0088632355256619590,		/*  0x1226e355c17612.0p-59 */
T13 = 0.0035921281113786528,		/*  0x1d6d3d185d7ff8.0p-61 */
T15 = 0.0014558334756312418,		/*  0x17da354aa3f96b.0p-62 */
T17 = 0.00059003538700862256,		/*  0x13559358685b83.0p-63 */
T19 = 0.00023907843576635544,		/*  0x1f56242026b5be.0p-65 */
T21 = 0.000097154625656538905,		/*  0x1977efc26806f4.0p-66 */
T23 = 0.000038440165747303162,		/*  0x14275a09b3ceac.0p-67 */
T25 = 0.000018082171885432524,		/*  0x12f5e563e5487e.0p-68 */
T27 = 0.0000024196006108814377,	/*  0x144c0d80cc6896.0p-71 */
T29 = 0.0000078293456938132840,	/*  0x106b59141a6cb3.0p-69 */
T31 = -0.0000032609076735050182,	/* -0x1b5abef3ba4b59.0p-71 */
T33 = 0.0000023261313142559411;	/*  0x13835436c0c87f.0p-71 */

/**
 * @funcname __kernel_tanl
 *
 * @description
 * Computes the tangent of x + y (iy 0) or -1 divided by it (iy 1), with y a
 * tail below half an ulp of x, for a magnitude up to about pi/4 (the kernel of
 * tanl()), for the long double of x86_64 (the 80-bit extended format, whose
 * significand holds its leading bit): below 0.67434 in magnitude, tan(x)/x is
 * approximated by a polynomial in x*x of degree 16 (an error below 2 raised to
 * the power -71.9 on [-0.67434, 0.67434], FreeBSD notes), whose odd and even
 * terms in x*x*x*x are summed apart; from 0.67434 on, x + y is replaced by
 * pi/4 - |x + y|, whose tangent t gives that of x through tan(pi/4 - t) = (1 -
 * tan t) / (1 + tan t), with the sign of x; -1 divided by the tangent is
 * computed with parts of the tangent and of its inverse rounded to 32 bits
 * after the point, for accuracy.
 *
 * @params
 * @table
 * @row{x, long double, [in] The argument, reduced: its magnitude is at most
 *   about pi/4.}
 * @row{y, long double, [in] The tail of the argument, below half an ulp of
 *   @p x.}
 * @row{iy, int, [in] 0 for the tangent, 1 for -1 divided by the tangent.}
 * @endtable
 *
 * @return The tangent of x + y, or -1 divided by it.
 *
 * @globals
 * @table
 * @row{T3hi, const volatile double, The coefficient of x raised to the power 3,
 *   as the sum of @p T3hi and @p T3lo: its leading part}
 * @row{T3lo, const volatile double, The tail of the coefficient of x raised to
 *   the power 3}
 * @row{T5hi, const volatile double, The coefficient of x raised to the power 5,
 *   as the sum of @p T5hi and @p T5lo: its leading part}
 * @row{T5lo, const volatile double, The tail of the coefficient of x raised to
 *   the power 5}
 * @row{T7hi, const volatile double, The coefficient of x raised to the power 7,
 *   as the sum of @p T7hi and @p T7lo: its leading part}
 * @row{T7lo, const volatile double, The tail of the coefficient of x raised to
 *   the power 7}
 * @row{pio4_hi, const volatile double, pi/4, as the sum of @p pio4_hi and
 *   @p pio4_lo: its leading part}
 * @row{pio4_lo, const volatile double, The tail of pi/4}
 * @row{pio4lo_hi, const volatile double, The difference of pi/4 and the sum of
 *   @p pio4_hi and @p pio4_lo, as the sum of @p pio4lo_hi and @p pio4lo_lo: its
 *   leading part}
 * @row{pio4lo_lo, const volatile double, The tail of that difference}
 * @row{T9, const double, The coefficient of x raised to the power 9}
 * @row{T11, const double, The coefficient of x raised to the power 11}
 * @row{T13, const double, The coefficient of x raised to the power 13}
 * @row{T15, const double, The coefficient of x raised to the power 15}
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
 * @row{z, long double, The square of @p x, and other intermediate values}
 * @row{r, long double, The even terms of the polynomial, then the tangent minus
 *   @p x}
 * @row{v, long double, The odd terms of the polynomial, then @p iy and a tail}
 * @row{w, long double, The square of @p z, then the tangent}
 * @row{s, long double, The cube of @p x, then a correction}
 * @row{osign, long double, 1 or -1, the sign of @p x}
 * @row{i, int, 1 if @p x was replaced by pi/4 - |x|, 0 if not}
 * @row{a, long double, -1 divided by the tangent}
 * @row{t, long double, @p a rounded to 32 bits after the point}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBM_K_TANL_X86_64___KERNEL_TANL_01}: If @p y is 0 or less in
 *   magnitude than half an ulp of @p x, and the magnitude of @p x is not
 *   greater than 0.7854 (just above pi/4), and @p iy is 0, @p{__kernel_tanl()}
 *   shall return the tangent of @p x + @p y within 1 ulp of the exact value
 *   when the rounding direction is to nearest.
 *   @traced_from{SRQ_LIBM_TRIG_007, SRQ_LIBM_GEN_007}
 *   @traces_to{LLRQ_LIBM_K_TANL_X86_64___KERNEL_TANL_01,
 *     LLRQ_LIBM_K_TANL_X86_64___KERNEL_TANL_02,
 *     LLRQ_LIBM_K_TANL_X86_64___KERNEL_TANL_03,
 *     LLRQ_LIBM_K_TANL_X86_64___KERNEL_TANL_04,
 *     LLRQ_LIBM_K_TANL_X86_64___KERNEL_TANL_05,
 *     LLRQ_LIBM_K_TANL_X86_64___KERNEL_TANL_06,
 *     LLRQ_LIBM_K_TANL_X86_64___KERNEL_TANL_07,
 *     LLRQ_LIBM_K_TANL_X86_64___KERNEL_TANL_09,
 *     LLRQ_LIBM_K_TANL_X86_64___KERNEL_TANL_10,
 *     LLRQ_LIBM_K_TANL_X86_64___KERNEL_TANL_11}
 * - @hlrid{HLRQ_LIBM_K_TANL_X86_64___KERNEL_TANL_02}: If @p y is 0 or less in
 *   magnitude than half an ulp of @p x, and the magnitude of @p x is not
 *   greater than 0.7854 (just above pi/4), @p x is not 0 and @p iy is 1,
 *   @p{__kernel_tanl()} shall return -1 divided by the tangent of @p x + @p y
 *   within 2 ulp of the exact value when the rounding direction is to nearest.
 *   @traced_from{SRQ_LIBM_TRIG_007, SRQ_LIBM_GEN_007}
 *   @traces_to{LLRQ_LIBM_K_TANL_X86_64___KERNEL_TANL_01,
 *     LLRQ_LIBM_K_TANL_X86_64___KERNEL_TANL_02,
 *     LLRQ_LIBM_K_TANL_X86_64___KERNEL_TANL_03,
 *     LLRQ_LIBM_K_TANL_X86_64___KERNEL_TANL_04,
 *     LLRQ_LIBM_K_TANL_X86_64___KERNEL_TANL_05,
 *     LLRQ_LIBM_K_TANL_X86_64___KERNEL_TANL_06,
 *     LLRQ_LIBM_K_TANL_X86_64___KERNEL_TANL_08,
 *     LLRQ_LIBM_K_TANL_X86_64___KERNEL_TANL_09,
 *     LLRQ_LIBM_K_TANL_X86_64___KERNEL_TANL_10,
 *     LLRQ_LIBM_K_TANL_X86_64___KERNEL_TANL_11}
 *
 * @llr
 * - @llrid{LLRQ_LIBM_K_TANL_X86_64___KERNEL_TANL_01}: If @p iy is 1,
 *   @p{__kernel_tanl()} shall set @p iy to -1.
 *   @traced_from{HLRQ_LIBM_K_TANL_X86_64___KERNEL_TANL_01,
 *     HLRQ_LIBM_K_TANL_X86_64___KERNEL_TANL_02}
 * - @llrid{LLRQ_LIBM_K_TANL_X86_64___KERNEL_TANL_02}: If the result of
 *   @p fabsl() called once with @p x is at least 0.67434 and @p x is less than
 *   0, @p{__kernel_tanl()} shall negate @p x and @p y.
 *   @traced_from{HLRQ_LIBM_K_TANL_X86_64___KERNEL_TANL_01,
 *     HLRQ_LIBM_K_TANL_X86_64___KERNEL_TANL_02}
 * - @llrid{LLRQ_LIBM_K_TANL_X86_64___KERNEL_TANL_03}: If the result of
 *   @p fabsl() called once with @p x is at least 0.67434, @p{__kernel_tanl()}
 *   shall then set @p z to @p{((long double)pio4_hi + pio4_lo) - x}, @p w to
 *   @p{((long double)pio4lo_hi + pio4lo_lo) - y}, @p x to @p{z + w}, @p y to
 *   0.0 and @p i to 1.
 *   @traced_from{HLRQ_LIBM_K_TANL_X86_64___KERNEL_TANL_01,
 *     HLRQ_LIBM_K_TANL_X86_64___KERNEL_TANL_02}
 * - @llrid{LLRQ_LIBM_K_TANL_X86_64___KERNEL_TANL_04}: If the result of
 *   @p fabsl() called once with @p x is less than 0.67434, @p{__kernel_tanl()}
 *   shall set @p i to 0.
 *   @traced_from{HLRQ_LIBM_K_TANL_X86_64___KERNEL_TANL_01,
 *     HLRQ_LIBM_K_TANL_X86_64___KERNEL_TANL_02}
 * - @llrid{LLRQ_LIBM_K_TANL_X86_64___KERNEL_TANL_05}: @p{__kernel_tanl()} shall
 *   then set @p z to @p{x * x}, @p w to @p{z * z}, @p r to @p{((long
 *   double)T5hi + T5lo) + w * (T9 + w * (T13 + w * (T17 + w * (T21 + w * (T25 +
 *   w * (T29 + w * T33))))))}, @p v to @p{z * (((long double)T7hi + T7lo) + w *
 *   (T11 + w * (T15 + w * (T19 + w * (T23 + w * (T27 + w * T31))))))}, @p s to
 *   @p{z * x}, @p r to @p{y + z * (s * (r + v) + y)}, add @p{((long
 *   double)T3hi + T3lo) * s} to @p r and set @p w to @p{x + r}.
 *   @traced_from{HLRQ_LIBM_K_TANL_X86_64___KERNEL_TANL_01,
 *     HLRQ_LIBM_K_TANL_X86_64___KERNEL_TANL_02}
 * - @llrid{LLRQ_LIBM_K_TANL_X86_64___KERNEL_TANL_06}: If @p i is 1,
 *   @p{__kernel_tanl()} shall set @p v to @p iy and return @p{osign * (v -
 *   2.0 * (x - (w * w / (w + v) - r)))}.
 *   @traced_from{HLRQ_LIBM_K_TANL_X86_64___KERNEL_TANL_01,
 *     HLRQ_LIBM_K_TANL_X86_64___KERNEL_TANL_02}
 * - @llrid{LLRQ_LIBM_K_TANL_X86_64___KERNEL_TANL_07}: If @p i is not 1 and
 *   @p iy is 1 (the argument @p iy was not 1), @p{__kernel_tanl()} shall return
 *   @p w.
 *   @traced_from{HLRQ_LIBM_K_TANL_X86_64___KERNEL_TANL_01}
 * - @llrid{LLRQ_LIBM_K_TANL_X86_64___KERNEL_TANL_08}: If @p i is not 1 and
 *   @p iy is not 1 (the argument @p iy was 1), @p{__kernel_tanl()} shall set
 *   @p z to @p w, then to @p{z + 0x1p32 - 0x1p32}, @p v to @p{r - (z - x)},
 *   @p a and @p t to @p{-1.0 / w}, @p t to @p{t + 0x1p32 - 0x1p32} and @p s to
 *   @p{1.0 + t * z}, and return @p{t + a * (s + t * v)}.
 *   @traced_from{HLRQ_LIBM_K_TANL_X86_64___KERNEL_TANL_02}
 * - @llrid{LLRQ_LIBM_K_TANL_X86_64___KERNEL_TANL_09}: If @p iy is not 1,
 *   @p{__kernel_tanl()} shall set @p iy to 1.
 *   @traced_from{HLRQ_LIBM_K_TANL_X86_64___KERNEL_TANL_01,
 *     HLRQ_LIBM_K_TANL_X86_64___KERNEL_TANL_02}
 * - @llrid{LLRQ_LIBM_K_TANL_X86_64___KERNEL_TANL_10}: If @p x is at least 0,
 *   @p{__kernel_tanl()} shall set @p osign to 1.0.
 *   @traced_from{HLRQ_LIBM_K_TANL_X86_64___KERNEL_TANL_01,
 *     HLRQ_LIBM_K_TANL_X86_64___KERNEL_TANL_02}
 * - @llrid{LLRQ_LIBM_K_TANL_X86_64___KERNEL_TANL_11}: If @p x is not at least
 *   0, @p{__kernel_tanl()} shall set @p osign to -1.0.
 *   @traced_from{HLRQ_LIBM_K_TANL_X86_64___KERNEL_TANL_01,
 *     HLRQ_LIBM_K_TANL_X86_64___KERNEL_TANL_02}
 *
 * @design
 * 1. If @p iy is equal to @p 1:
 *    @llrref{LLRQ_LIBM_K_TANL_X86_64___KERNEL_TANL_01}
 *    1. Set @p iy to @p -1.
 * 2. Otherwise: @llrref{LLRQ_LIBM_K_TANL_X86_64___KERNEL_TANL_09}
 *    1. Set @p iy to @p 1.
 * 3. If @p x is greater than or equal to @p 0:
 *    @llrref{LLRQ_LIBM_K_TANL_X86_64___KERNEL_TANL_10}
 *    1. Set @p osign to @p{1.0}.
 * 4. Otherwise: @llrref{LLRQ_LIBM_K_TANL_X86_64___KERNEL_TANL_11}
 *    1. Set @p osign to @p{-1.0}.
 * 5. If @p{fabsl(x)} is greater than or equal to @p{0.67434}:
 *    @llrref{LLRQ_LIBM_K_TANL_X86_64___KERNEL_TANL_02},
 *    @llrref{LLRQ_LIBM_K_TANL_X86_64___KERNEL_TANL_03}
 *    1. If @p x is less than @p 0:
 *       @llrref{LLRQ_LIBM_K_TANL_X86_64___KERNEL_TANL_02}
 *       1. Set @p x to @p{-x}.
 *       2. Set @p y to @p{-y}.
 *    2. Set @p z to @p{((long double)pio4_hi + pio4_lo) - x}.
 *       @llrref{LLRQ_LIBM_K_TANL_X86_64___KERNEL_TANL_03}
 *    3. Set @p w to @p{((long double)pio4lo_hi + pio4lo_lo) - y}.
 *       @llrref{LLRQ_LIBM_K_TANL_X86_64___KERNEL_TANL_03}
 *    4. Set @p x to @p{z + w}.
 *       @llrref{LLRQ_LIBM_K_TANL_X86_64___KERNEL_TANL_03}
 *    5. Set @p y to @p{0.0}. @llrref{LLRQ_LIBM_K_TANL_X86_64___KERNEL_TANL_03}
 *    6. Set @p i to @p 1. @llrref{LLRQ_LIBM_K_TANL_X86_64___KERNEL_TANL_03}
 * 6. Otherwise: @llrref{LLRQ_LIBM_K_TANL_X86_64___KERNEL_TANL_04}
 *    1. Set @p i to @p 0.
 * 7. Set @p z to @p{x * x}. @llrref{LLRQ_LIBM_K_TANL_X86_64___KERNEL_TANL_05}
 * 8. Set @p w to @p{z * z}. @llrref{LLRQ_LIBM_K_TANL_X86_64___KERNEL_TANL_05}
 * 9. Set @p r to @p{((long double)T5hi + T5lo) + w * (T9 + w * (T13 + w *
 *    (T17 + w * (T21 + w * (T25 + w * (T29 + w * T33))))))}.
 *    @llrref{LLRQ_LIBM_K_TANL_X86_64___KERNEL_TANL_05}
 * 10. Set @p v to @p{z * (((long double)T7hi + T7lo) + w * (T11 + w * (T15 +
 *     w * (T19 + w * (T23 + w * (T27 + w * T31))))))}.
 *     @llrref{LLRQ_LIBM_K_TANL_X86_64___KERNEL_TANL_05}
 * 11. Set @p s to @p{z * x}. @llrref{LLRQ_LIBM_K_TANL_X86_64___KERNEL_TANL_05}
 * 12. Set @p r to @p{y + z * (s * (r + v) + y)}.
 *     @llrref{LLRQ_LIBM_K_TANL_X86_64___KERNEL_TANL_05}
 * 13. Add @p{((long double)T3hi + T3lo) * s} to @p r.
 *     @llrref{LLRQ_LIBM_K_TANL_X86_64___KERNEL_TANL_05}
 * 14. Set @p w to @p{x + r}. @llrref{LLRQ_LIBM_K_TANL_X86_64___KERNEL_TANL_05}
 * 15. If @p i is equal to @p 1:
 *     @llrref{LLRQ_LIBM_K_TANL_X86_64___KERNEL_TANL_06}
 *     1. Set @p v to @p{(long double) iy}.
 *     2. Return @p{osign * (v - 2.0 * (x - (w * w / (w + v) - r)))}.
 * 16. If @p iy is equal to @p 1:
 *     @llrref{LLRQ_LIBM_K_TANL_X86_64___KERNEL_TANL_07}
 *     1. Return @p w.
 * 17. Otherwise: @llrref{LLRQ_LIBM_K_TANL_X86_64___KERNEL_TANL_08}
 *     1. Set @p z to @p w.
 *     2. Set @p z to @p{z + 0x1p32 - 0x1p32}.
 *     3. Set @p v to @p{r - (z - x)}.
 *     4. Set @p a to @p{-1.0 / w} and @p t to @p a.
 *     5. Set @p t to @p{t + 0x1p32 - 0x1p32}.
 *     6. Set @p s to @p{1.0 + t * z}.
 *     7. Return @p{t + a * (s + t * v)}.
 *
 * @calls
 * - fabsl()
 */
long double
__kernel_tanl(long double x, long double y, int iy) {
	long double z, r, v, w, s;
	long double osign;
	int i;

	if (iy == 1) {	/* XXX recover original interface */
		iy = -1;
	} else {
		iy = 1;
	}
	if (x >= 0) {	/* XXX slow, probably wrong for -0 */
		osign = 1.0;
	} else {
		osign = -1.0;
	}
	if (fabsl(x) >= 0.67434) {
		if (x < 0) {
			x = -x;
			y = -y;
		}
		z = ((long double)pio4_hi + pio4_lo) - x;
		w = ((long double)pio4lo_hi + pio4lo_lo) - y;
		x = z + w;
		y = 0.0;
		i = 1;
	} else {
		i = 0;
	}
	z = x * x;
	w = z * z;
	r = ((long double)T5hi + T5lo) + w * (T9 + w * (T13 + w * (T17 +
	    w * (T21 + w * (T25 + w * (T29 + w * T33))))));
	v = z * (((long double)T7hi + T7lo) + w * (T11 + w * (T15 +
	    w * (T19 + w * (T23 + w * (T27 + w * T31))))));
	s = z * x;
	r = y + z * (s * (r + v) + y);
	r += ((long double)T3hi + T3lo) * s;
	w = x + r;
	if (i == 1) {
		v = (long double) iy;
		return osign *
			(v - 2.0 * (x - (w * w / (w + v) - r)));
	}
	if (iy == 1) {
		return w;
	} else {
		/*
		 * if allow error up to 2 ulp, simply return
		 * -1.0 / (x+r) here
		 */
		/* compute -1.0 / (x+r) accurately */
		long double a, t;
		z = w;
		z = z + 0x1p32 - 0x1p32;
		v = r - (z - x);	/* z+v = r+x */
		t = a = -1.0 / w;	/* a = -1.0/w */
		t = t + 0x1p32 - 0x1p32;
		s = 1.0 + t * z;
		return t + a * (s + t * v);
	}
}
