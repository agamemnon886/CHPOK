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
 * lib/msun/ld128/k_tanl.c (main, 2813ca7d2514) to libpok's mathematical
 * library, as ld128/k_tanl.c: the code for the long double of arm64 (binary128,
 * whose leading bit is implicit), built for that architecture only, the code
 * for the other format being in libpok/libm/ld80/k_tanl.c; the first comment,
 * which pointed to k_tan.c, is left out; the file and the function have Doxygen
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
 * @p{__kernel_tanl()} of libm for the long double of arm64 (FreeBSD msun, from
 * fdlibm of Sun Microsystems).
 */

#include <math.h>

#include "math_private.h"

/*
 * Domain [-0.67434, 0.67434], range ~[-3.37e-36, 1.982e-37]
 * |tan(x)/x - t(x)| < 2**-117.8 (XXX should be ~1e-37)
 *
 * See ../ld80/k_cosl.c for more details about the polynomial.
 */
static const long double
T3 = 0x1.5555555555555555555555555553p-2L,
T5 = 0x1.1111111111111111111111111eb5p-3L,
T7 = 0x1.ba1ba1ba1ba1ba1ba1ba1b694cd6p-5L,
T9 = 0x1.664f4882c10f9f32d6bbe09d8bcdp-6L,
T11 = 0x1.226e355e6c23c8f5b4f5762322eep-7L,
T13 = 0x1.d6d3d0e157ddfb5fed8e84e27b37p-9L,
T15 = 0x1.7da36452b75e2b5fce9ee7c2c92ep-10L,
T17 = 0x1.355824803674477dfcf726649efep-11L,
T19 = 0x1.f57d7734d1656e0aceb716f614c2p-13L,
T21 = 0x1.967e18afcb180ed942dfdc518d6cp-14L,
T23 = 0x1.497d8eea21e95bc7e2aa79b9f2cdp-15L,
T25 = 0x1.0b132d39f055c81be49eff7afd50p-16L,
T27 = 0x1.b0f72d33eff7bfa2fbc1059d90b6p-18L,
T29 = 0x1.5ef2daf21d1113df38d0fbc00267p-19L,
T31 = 0x1.1c77d6eac0234988cdaa04c96626p-20L,
T33 = 0x1.cd2a5a292b180e0bdd701057dfe3p-22L,
T35 = 0x1.75c7357d0298c01a31d0a6f7d518p-23L,
T37 = 0x1.2f3190f4718a9a520f98f50081fcp-24L,
pio4 = 0x1.921fb54442d18469898cc51701b8p-1L,
pio4lo = 0x1.cd129024e088a67cc74020bbea60p-116L;

static const double
T39 = 0.000000028443389121318352,	/*  0x1e8a7592977938.0p-78 */
T41 = 0.000000011981013102001973,	/*  0x19baa1b1223219.0p-79 */
T43 = 0.0000000038303578044958070,	/*  0x107385dfb24529.0p-80 */
T45 = 0.0000000034664378216909893,	/*  0x1dc6c702a05262.0p-81 */
T47 = -0.0000000015090641701997785,	/* -0x19ecef3569ebb6.0p-82 */
T49 = 0.0000000029449552300483952,	/*  0x194c0668da786a.0p-81 */
T51 = -0.0000000022006995706097711,	/* -0x12e763b8845268.0p-81 */
T53 = 0.0000000015468200913196612,	/*  0x1a92fc98c29554.0p-82 */
T55 = -0.00000000061311613386849674,	/* -0x151106cbc779a9.0p-83 */
T57 = 1.4912469681508012e-10;		/*  0x147edbdba6f43a.0p-85 */

/**
 * @funcname __kernel_tanl
 *
 * @description
 * Computes the tangent of x + y (iy 0) or -1 divided by it (iy 1), with y a
 * tail below half an ulp of x, for a magnitude up to about pi/4 (the kernel of
 * tanl()), for the long double of arm64 (binary128, whose leading bit is
 * implicit): below 0.67434 in magnitude, tan(x)/x is approximated by a
 * polynomial in x*x of degree 28 (an error below 2 raised to the power -117.8
 * on [-0.67434, 0.67434], FreeBSD notes), whose odd and even terms in x*x*x*x
 * are summed apart; from 0.67434 on, x + y is replaced by pi/4 - |x + y|, whose
 * tangent t gives that of x through tan(pi/4 - t) = (1 - tan t) / (1 + tan t),
 * with the sign of x; -1 divided by the tangent is computed with parts of the
 * tangent and of its inverse rounded to 32 bits after the point, for accuracy.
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
 * @row{T3, const long double, The coefficient of x raised to the power 3}
 * @row{T5, const long double, The coefficient of x raised to the power 5}
 * @row{T7, const long double, The coefficient of x raised to the power 7}
 * @row{T9, const long double, The coefficient of x raised to the power 9}
 * @row{T11, const long double, The coefficient of x raised to the power 11}
 * @row{T13, const long double, The coefficient of x raised to the power 13}
 * @row{T15, const long double, The coefficient of x raised to the power 15}
 * @row{T17, const long double, The coefficient of x raised to the power 17}
 * @row{T19, const long double, The coefficient of x raised to the power 19}
 * @row{T21, const long double, The coefficient of x raised to the power 21}
 * @row{T23, const long double, The coefficient of x raised to the power 23}
 * @row{T25, const long double, The coefficient of x raised to the power 25}
 * @row{T27, const long double, The coefficient of x raised to the power 27}
 * @row{T29, const long double, The coefficient of x raised to the power 29}
 * @row{T31, const long double, The coefficient of x raised to the power 31}
 * @row{T33, const long double, The coefficient of x raised to the power 33}
 * @row{T35, const long double, The coefficient of x raised to the power 35}
 * @row{T37, const long double, The coefficient of x raised to the power 37}
 * @row{pio4, const long double, pi/4, rounded}
 * @row{pio4lo, const long double, The difference of pi/4 and @p pio4}
 * @row{T39, const double, The coefficient of x raised to the power 39}
 * @row{T41, const double, The coefficient of x raised to the power 41}
 * @row{T43, const double, The coefficient of x raised to the power 43}
 * @row{T45, const double, The coefficient of x raised to the power 45}
 * @row{T47, const double, The coefficient of x raised to the power 47}
 * @row{T49, const double, The coefficient of x raised to the power 49}
 * @row{T51, const double, The coefficient of x raised to the power 51}
 * @row{T53, const double, The coefficient of x raised to the power 53}
 * @row{T55, const double, The coefficient of x raised to the power 55}
 * @row{T57, const double, The coefficient of x raised to the power 57}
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
 * - @hlrid{HLRQ_LIBM_K_TANL_ARM64___KERNEL_TANL_01}: If @p y is 0 or less in
 *   magnitude than half an ulp of @p x, and the magnitude of @p x is not
 *   greater than 0.7854 (just above pi/4), and @p iy is 0, @p{__kernel_tanl()}
 *   shall return the tangent of @p x + @p y within 1 ulp of the exact value
 *   when the rounding direction is to nearest.
 *   @traced_from{SRQ_LIBM_TRIG_007, SRQ_LIBM_GEN_007}
 *   @traces_to{LLRQ_LIBM_K_TANL_ARM64___KERNEL_TANL_01,
 *     LLRQ_LIBM_K_TANL_ARM64___KERNEL_TANL_02,
 *     LLRQ_LIBM_K_TANL_ARM64___KERNEL_TANL_03,
 *     LLRQ_LIBM_K_TANL_ARM64___KERNEL_TANL_04,
 *     LLRQ_LIBM_K_TANL_ARM64___KERNEL_TANL_05,
 *     LLRQ_LIBM_K_TANL_ARM64___KERNEL_TANL_06,
 *     LLRQ_LIBM_K_TANL_ARM64___KERNEL_TANL_07,
 *     LLRQ_LIBM_K_TANL_ARM64___KERNEL_TANL_09,
 *     LLRQ_LIBM_K_TANL_ARM64___KERNEL_TANL_10,
 *     LLRQ_LIBM_K_TANL_ARM64___KERNEL_TANL_11}
 * - @hlrid{HLRQ_LIBM_K_TANL_ARM64___KERNEL_TANL_02}: If @p y is 0 or less in
 *   magnitude than half an ulp of @p x, and the magnitude of @p x is not
 *   greater than 0.7854 (just above pi/4), @p x is not 0 and @p iy is 1,
 *   @p{__kernel_tanl()} shall return -1 divided by the tangent of @p x + @p y
 *   within 2 ulp of the exact value when the rounding direction is to nearest.
 *   @traced_from{SRQ_LIBM_TRIG_007, SRQ_LIBM_GEN_007}
 *   @traces_to{LLRQ_LIBM_K_TANL_ARM64___KERNEL_TANL_01,
 *     LLRQ_LIBM_K_TANL_ARM64___KERNEL_TANL_02,
 *     LLRQ_LIBM_K_TANL_ARM64___KERNEL_TANL_03,
 *     LLRQ_LIBM_K_TANL_ARM64___KERNEL_TANL_04,
 *     LLRQ_LIBM_K_TANL_ARM64___KERNEL_TANL_05,
 *     LLRQ_LIBM_K_TANL_ARM64___KERNEL_TANL_06,
 *     LLRQ_LIBM_K_TANL_ARM64___KERNEL_TANL_08,
 *     LLRQ_LIBM_K_TANL_ARM64___KERNEL_TANL_09,
 *     LLRQ_LIBM_K_TANL_ARM64___KERNEL_TANL_10,
 *     LLRQ_LIBM_K_TANL_ARM64___KERNEL_TANL_11}
 *
 * @llr
 * - @llrid{LLRQ_LIBM_K_TANL_ARM64___KERNEL_TANL_01}: If @p iy is 1,
 *   @p{__kernel_tanl()} shall set @p iy to -1.
 *   @traced_from{HLRQ_LIBM_K_TANL_ARM64___KERNEL_TANL_01,
 *     HLRQ_LIBM_K_TANL_ARM64___KERNEL_TANL_02}
 * - @llrid{LLRQ_LIBM_K_TANL_ARM64___KERNEL_TANL_02}: If the result of
 *   @p fabsl() called once with @p x is at least 0.67434 and @p x is less than
 *   0, @p{__kernel_tanl()} shall negate @p x and @p y.
 *   @traced_from{HLRQ_LIBM_K_TANL_ARM64___KERNEL_TANL_01,
 *     HLRQ_LIBM_K_TANL_ARM64___KERNEL_TANL_02}
 * - @llrid{LLRQ_LIBM_K_TANL_ARM64___KERNEL_TANL_03}: If the result of
 *   @p fabsl() called once with @p x is at least 0.67434, @p{__kernel_tanl()}
 *   shall then set @p z to @p{pio4 - x}, @p w to @p{pio4lo - y}, @p x to @p{z +
 *   w}, @p y to 0.0 and @p i to 1.
 *   @traced_from{HLRQ_LIBM_K_TANL_ARM64___KERNEL_TANL_01,
 *     HLRQ_LIBM_K_TANL_ARM64___KERNEL_TANL_02}
 * - @llrid{LLRQ_LIBM_K_TANL_ARM64___KERNEL_TANL_04}: If the result of
 *   @p fabsl() called once with @p x is less than 0.67434, @p{__kernel_tanl()}
 *   shall set @p i to 0.
 *   @traced_from{HLRQ_LIBM_K_TANL_ARM64___KERNEL_TANL_01,
 *     HLRQ_LIBM_K_TANL_ARM64___KERNEL_TANL_02}
 * - @llrid{LLRQ_LIBM_K_TANL_ARM64___KERNEL_TANL_05}: @p{__kernel_tanl()} shall
 *   then set @p z to @p{x * x}, @p w to @p{z * z}, @p r to @p{T5 + w * (T9 +
 *   w * (T13 + w * (T17 + w * (T21 + w * (T25 + w * (T29 + w * (T33 + w *
 *   (T37 + w * (T41 + w * (T45 + w * (T49 + w * (T53 + w * T57))))))))))))},
 *   @p v to @p{z * (T7 + w * (T11 + w * (T15 + w * (T19 + w * (T23 + w * (T27 +
 *   w * (T31 + w * (T35 + w * (T39 + w * (T43 + w * (T47 + w * (T51 + w *
 *   T55))))))))))))}, @p s to @p{z * x}, @p r to @p{y + z * (s * (r + v) + y)},
 *   add @p{T3 * s} to @p r and set @p w to @p{x + r}.
 *   @traced_from{HLRQ_LIBM_K_TANL_ARM64___KERNEL_TANL_01,
 *     HLRQ_LIBM_K_TANL_ARM64___KERNEL_TANL_02}
 * - @llrid{LLRQ_LIBM_K_TANL_ARM64___KERNEL_TANL_06}: If @p i is 1,
 *   @p{__kernel_tanl()} shall set @p v to @p iy and return @p{osign * (v -
 *   2.0 * (x - (w * w / (w + v) - r)))}.
 *   @traced_from{HLRQ_LIBM_K_TANL_ARM64___KERNEL_TANL_01,
 *     HLRQ_LIBM_K_TANL_ARM64___KERNEL_TANL_02}
 * - @llrid{LLRQ_LIBM_K_TANL_ARM64___KERNEL_TANL_07}: If @p i is not 1 and @p iy
 *   is 1 (the argument @p iy was not 1), @p{__kernel_tanl()} shall return @p w.
 *   @traced_from{HLRQ_LIBM_K_TANL_ARM64___KERNEL_TANL_01}
 * - @llrid{LLRQ_LIBM_K_TANL_ARM64___KERNEL_TANL_08}: If @p i is not 1 and @p iy
 *   is not 1 (the argument @p iy was 1), @p{__kernel_tanl()} shall set @p z to
 *   @p w, then to @p{z + 0x1p32 - 0x1p32}, @p v to @p{r - (z - x)}, @p a and
 *   @p t to @p{-1.0 / w}, @p t to @p{t + 0x1p32 - 0x1p32} and @p s to @p{1.0 +
 *   t * z}, and return @p{t + a * (s + t * v)}.
 *   @traced_from{HLRQ_LIBM_K_TANL_ARM64___KERNEL_TANL_02}
 * - @llrid{LLRQ_LIBM_K_TANL_ARM64___KERNEL_TANL_09}: If @p iy is not 1,
 *   @p{__kernel_tanl()} shall set @p iy to 1.
 *   @traced_from{HLRQ_LIBM_K_TANL_ARM64___KERNEL_TANL_01,
 *     HLRQ_LIBM_K_TANL_ARM64___KERNEL_TANL_02}
 * - @llrid{LLRQ_LIBM_K_TANL_ARM64___KERNEL_TANL_10}: If @p x is at least 0,
 *   @p{__kernel_tanl()} shall set @p osign to 1.0.
 *   @traced_from{HLRQ_LIBM_K_TANL_ARM64___KERNEL_TANL_01,
 *     HLRQ_LIBM_K_TANL_ARM64___KERNEL_TANL_02}
 * - @llrid{LLRQ_LIBM_K_TANL_ARM64___KERNEL_TANL_11}: If @p x is not at least 0,
 *   @p{__kernel_tanl()} shall set @p osign to -1.0.
 *   @traced_from{HLRQ_LIBM_K_TANL_ARM64___KERNEL_TANL_01,
 *     HLRQ_LIBM_K_TANL_ARM64___KERNEL_TANL_02}
 *
 * @design
 * 1. If @p iy is equal to @p 1:
 *    @llrref{LLRQ_LIBM_K_TANL_ARM64___KERNEL_TANL_01}
 *    1. Set @p iy to @p -1.
 * 2. Otherwise: @llrref{LLRQ_LIBM_K_TANL_ARM64___KERNEL_TANL_09}
 *    1. Set @p iy to @p 1.
 * 3. If @p x is greater than or equal to @p 0:
 *    @llrref{LLRQ_LIBM_K_TANL_ARM64___KERNEL_TANL_10}
 *    1. Set @p osign to @p{1.0}.
 * 4. Otherwise: @llrref{LLRQ_LIBM_K_TANL_ARM64___KERNEL_TANL_11}
 *    1. Set @p osign to @p{-1.0}.
 * 5. If @p{fabsl(x)} is greater than or equal to @p{0.67434}:
 *    @llrref{LLRQ_LIBM_K_TANL_ARM64___KERNEL_TANL_02},
 *    @llrref{LLRQ_LIBM_K_TANL_ARM64___KERNEL_TANL_03}
 *    1. If @p x is less than @p 0:
 *       @llrref{LLRQ_LIBM_K_TANL_ARM64___KERNEL_TANL_02}
 *       1. Set @p x to @p{-x}.
 *       2. Set @p y to @p{-y}.
 *    2. Set @p z to @p{pio4 - x}.
 *       @llrref{LLRQ_LIBM_K_TANL_ARM64___KERNEL_TANL_03}
 *    3. Set @p w to @p{pio4lo - y}.
 *       @llrref{LLRQ_LIBM_K_TANL_ARM64___KERNEL_TANL_03}
 *    4. Set @p x to @p{z + w}. @llrref{LLRQ_LIBM_K_TANL_ARM64___KERNEL_TANL_03}
 *    5. Set @p y to @p{0.0}. @llrref{LLRQ_LIBM_K_TANL_ARM64___KERNEL_TANL_03}
 *    6. Set @p i to @p 1. @llrref{LLRQ_LIBM_K_TANL_ARM64___KERNEL_TANL_03}
 * 6. Otherwise: @llrref{LLRQ_LIBM_K_TANL_ARM64___KERNEL_TANL_04}
 *    1. Set @p i to @p 0.
 * 7. Set @p z to @p{x * x}. @llrref{LLRQ_LIBM_K_TANL_ARM64___KERNEL_TANL_05}
 * 8. Set @p w to @p{z * z}. @llrref{LLRQ_LIBM_K_TANL_ARM64___KERNEL_TANL_05}
 * 9. Set @p r to @p{T5 + w * (T9 + w * (T13 + w * (T17 + w * (T21 + w * (T25 +
 *    w * (T29 + w * (T33 + w * (T37 + w * (T41 + w * (T45 + w * (T49 + w *
 *    (T53 + w * T57))))))))))))}.
 *    @llrref{LLRQ_LIBM_K_TANL_ARM64___KERNEL_TANL_05}
 * 10. Set @p v to @p{z * (T7 + w * (T11 + w * (T15 + w * (T19 + w * (T23 + w *
 *     (T27 + w * (T31 + w * (T35 + w * (T39 + w * (T43 + w * (T47 + w * (T51 +
 *     w * T55))))))))))))}. @llrref{LLRQ_LIBM_K_TANL_ARM64___KERNEL_TANL_05}
 * 11. Set @p s to @p{z * x}. @llrref{LLRQ_LIBM_K_TANL_ARM64___KERNEL_TANL_05}
 * 12. Set @p r to @p{y + z * (s * (r + v) + y)}.
 *     @llrref{LLRQ_LIBM_K_TANL_ARM64___KERNEL_TANL_05}
 * 13. Add @p{T3 * s} to @p r. @llrref{LLRQ_LIBM_K_TANL_ARM64___KERNEL_TANL_05}
 * 14. Set @p w to @p{x + r}. @llrref{LLRQ_LIBM_K_TANL_ARM64___KERNEL_TANL_05}
 * 15. If @p i is equal to @p 1:
 *     @llrref{LLRQ_LIBM_K_TANL_ARM64___KERNEL_TANL_06}
 *     1. Set @p v to @p{(long double) iy}.
 *     2. Return @p{osign * (v - 2.0 * (x - (w * w / (w + v) - r)))}.
 * 16. If @p iy is equal to @p 1:
 *     @llrref{LLRQ_LIBM_K_TANL_ARM64___KERNEL_TANL_07}
 *     1. Return @p w.
 * 17. Otherwise: @llrref{LLRQ_LIBM_K_TANL_ARM64___KERNEL_TANL_08}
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
		z = pio4 - x;
		w = pio4lo - y;
		x = z + w;
		y = 0.0;
		i = 1;
	} else {
		i = 0;
	}
	z = x * x;
	w = z * z;
	r = T5 + w * (T9 + w * (T13 + w * (T17 + w * (T21 +
	    w * (T25 + w * (T29 + w * (T33 +
	    w * (T37 + w * (T41 + w * (T45 + w * (T49 + w * (T53 +
	    w * T57))))))))))));
	v = z * (T7 + w * (T11 + w * (T15 + w * (T19 + w * (T23 +
	    w * (T27 + w * (T31 + w * (T35 +
	    w * (T39 + w * (T43 + w * (T47 + w * (T51 + w * T55))))))))))));
	s = z * x;
	r = y + z * (s * (r + v) + y);
	r += T3 * s;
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
