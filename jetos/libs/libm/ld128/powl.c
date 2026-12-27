/*-
 * ====================================================
 * Copyright (C) 1993 by Sun Microsystems, Inc. All rights reserved.
 *
 * Developed at SunPro, a Sun Microsystems, Inc. business.
 * Permission to use, copy, modify, and distribute this
 * software is freely granted, provided that this notice
 * is preserved.
 * ====================================================
 *
 * Copyright (C) 2026 Kirill Brazhnikov <agamemnon886@gmail.com>
 * Modified by Kirill Brazhnikov, 2026-12-19: ported from FreeBSD
 * lib/msun/ld128/e_powl.c (main, 2813ca7d2514) to libpok's mathematical
 * library, as ld128/powl.c: the code for the long double of arm64 (binary128,
 * whose leading bit is implicit), built for that architecture only, the code
 * for the other format being in libpok/libm/ld80/powl.c (from CORE-MATH);
 * fixed: the remainder R of the logarithm, a rational approximation (LN and LD)
 * whose error, up to 2.3e-37 of 3/2 log x, put the result up to 22 ulp off when
 * |y log2 x| was near 16384, is its Taylor series RT, 18 terms, within 2^-130
 * (0.87 ulp at most, measured with mpmath); ieee_quad_shape_type is that of
 * libpok/libm/arm64/_fpmath.h (the view parts32 only, which the code uses);
 * fixed: the power of 2 n of the result, negative for a result less than 1, was
 * shifted left as an int (n << 16), which C leaves undefined, and is shifted as
 * a uint32_t; removed: the branch for x = 1 or -1 with an infinite y, which the
 * tests before it leave unreachable, the test of x >= 1 after that of x < 1
 * when |y| is above 1.1873e38, which is always true (an else), and the store to
 * k before the exponential, which is not read; u_int32_t is uint32_t, and
 * nan_mix() of math_private.h is written out as its sum; the comment that
 * described the method and the special cases is in the Doxygen header; the
 * alias of the binary128 name (__weak_reference), which libpok doesn't have, is
 * left out; the file and the function have Doxygen headers, with their
 * requirements.
 *
 * Modified by Kirill Brazhnikov, 2026-12-24: clang computes both sides of a
 * conditional expression whose sides are constant expressions, even with
 * -ffp-model=strict, and so raises the exceptions of both: the sides that
 * overflow and underflow are in if statements. The bodies of these statements
 * are in braces. The bodies of if, else and loops are in braces; if and else
 * instead of the conditional operator.
 *
 * Modified by Kirill Brazhnikov, 2026-12-27: the comments use the present names
 * of the libraries.
 */

/*
 * Copyright (c) 2008 Stephen L. Moshier <steve@moshier.net>
 *
 * Permission to use, copy, modify, and distribute this software for any
 * purpose with or without fee is hereby granted, provided that the above
 * copyright notice and this permission notice appear in all copies.
 *
 * THE SOFTWARE IS PROVIDED "AS IS" AND THE AUTHOR DISCLAIMS ALL WARRANTIES
 * WITH REGARD TO THIS SOFTWARE INCLUDING ALL IMPLIED WARRANTIES OF
 * MERCHANTABILITY AND FITNESS. IN NO EVENT SHALL THE AUTHOR BE LIABLE FOR
 * ANY SPECIAL, DIRECT, INDIRECT, OR CONSEQUENTIAL DAMAGES OR ANY DAMAGES
 * WHATSOEVER RESULTING FROM LOSS OF USE, DATA OR PROFITS, WHETHER IN AN
 * ACTION OF CONTRACT, NEGLIGENCE OR OTHER TORTIOUS ACTION, ARISING OUT OF
 * OR IN CONNECTION WITH THE USE OR PERFORMANCE OF THIS SOFTWARE.
 */

/**
 * @file
 * powl() of libm for the long double of arm64 (FreeBSD msun,
 * from Stephen L. Moshier and fdlibm of Sun Microsystems).
 */

#include <float.h>
#include <math.h>
#include <stdint.h>

#include "fpmath.h"
#include "math_private.h"

static const long double bp[] = {
  1.0L,
  1.5L,
};

/* log_2(1.5) */
static const long double dp_h[] = {
  0.0,
  5.8496250072115607565592654282227158546448E-1L
};

/* Low part of log_2(1.5) */
static const long double dp_l[] = {
  0.0,
  1.0579781240112554492329533686862998106046E-16L
};

static const long double zero = 0.0L,
  one = 1.0L,
  two = 2.0L,
  two113 = 1.0384593717069655257060992658440192E34L,
  huge = 1.0e3000L,
  tiny = 1.0e-3000L;

/* 3/2 log x = 3 z + z^3 + z^3 (z^2 R(z^2))
   z = (x-1)/(x+1)
   1 <= x <= 1.25
   R(z^2) = 3/5 + 3/7 z^2 + 3/9 z^4 + ..., the Taylor series of the
   remainder, 3/(2k+1) for k from 2 to 19: truncated after z^34, with
   |z| <= 0.101, its error is below 2^-130 of 3/2 log x. */
static const long double RT[] =
{
  0.6L,
  0.4285714285714285714285714285714285714286L,
  0.3333333333333333333333333333333333333333L,
  0.2727272727272727272727272727272727272727L,
  0.2307692307692307692307692307692307692308L,
  0.2L,
  0.1764705882352941176470588235294117647059L,
  0.1578947368421052631578947368421052631579L,
  0.1428571428571428571428571428571428571429L,
  0.1304347826086956521739130434782608695652L,
  0.12L,
  0.1111111111111111111111111111111111111111L,
  0.1034482758620689655172413793103448275862L,
  0.09677419354838709677419354838709677419355L,
  0.09090909090909090909090909090909090909091L,
  0.08571428571428571428571428571428571428571L,
  0.08108108108108108108108108108108108108108L,
  0.07692307692307692307692307692307692307692L
};

/* exp(x) = 1 + x - x / (1 - 2 / (x - x^2 R(x^2)))
   0 <= x <= 0.5
   Peak relative error 5.7e-38  */
static const long double PN[] =
{
  5.081801691915377692446852383385968225675E8L,
  9.360895299872484512023336636427675327355E6L,
  4.213701282274196030811629773097579432957E4L,
  5.201006511142748908655720086041570288182E1L,
  9.088368420359444263703202925095675982530E-3L,
};
static const long double PD[] =
{
  3.049081015149226615468111430031590411682E9L,
  1.069833887183886839966085436512368982758E8L,
  8.259257717868875207333991924545445705394E5L,
  1.872583833284143212651746812884298360922E3L,
  /* 1.0E0 */
};

static const long double
  /* ln 2 */
  lg2 = 6.9314718055994530941723212145817656807550E-1L,
  lg2_h = 6.9314718055994528622676398299518041312695E-1L,
  lg2_l = 2.3190468138462996154948554638754786504121E-17L,
  ovt = 8.0085662595372944372e-0017L,
  /* 2/(3*log(2)) */
  cp = 9.6179669392597560490661645400126142495110E-1L,
  cp_h = 9.6179669392597555432899980587535537779331E-1L,
  cp_l = 5.0577616648125906047157785230014751039424E-17L;

/**
 * @funcname powl
 *
 * @description
 * Computes x raised to the power y (C standard), for the long double of arm64
 * (binary128), as the double pow() does (FreeBSD, from S. L. Moshier and
 * fdlibm): the special cases of the C standard first (y zero, x one, NaNs, y an
 * infinity, 1, -1, 2 or 0.5, x zero, an infinity, 1 or -1, a negative x with a
 * y that is not an integer, a magnitude of y so large that the result overflows
 * or underflows); then the base 2 logarithm of the magnitude of x, n plus that
 * of its significand m, reduced around b = 1 or 1.5: with s = (m - b)/(m + b),
 * 3/2 ln(m/b) = 3s + s^3 + s^5 R(s^2), R being the Taylor series 3/5 + 3/7
 * s^2 + ... to 18 terms, times 2/(3 ln 2), in two parts t1 + t2; y times it,
 * n + y' with y' at most 0.5 in magnitude, in two parts, tested for overflow
 * and underflow; and 2^y' = e^(y' ln 2) by a rational approximation, scaled by
 * 2^n (scalbnl() for a subnormal result). A negative x with an odd integer y
 * gives the result its sign.
 *
 * @params
 * @table
 * @row{x, long double, [in] The base.}
 * @row{y, long double, [in] The exponent.}
 * @endtable
 *
 * @return x raised to the power y, an infinity on overflow, 0 on underflow, or
 * a NaN.
 *
 * @globals
 * @table
 * @row{bp, const long double[], 1 and 1.5, the centres of the reduction}
 * @row{dp_h, const long double[], 0 and log2(1.5): upper parts}
 * @row{dp_l, const long double[], 0 and log2(1.5): lower parts}
 * @row{zero, const long double, 0}
 * @row{one, const long double, 1}
 * @row{two, const long double, 2}
 * @row{two113, const long double, 2 raised to the power 113}
 * @row{huge, const long double, 1.0e3000, whose square overflows}
 * @row{tiny, const long double, 1.0e-3000, whose square underflows}
 * @row{RT, const long double[], The 18 Taylor coefficients of the remainder of
 *   3/2 ln: 3/(2k+1) for k from 2 to 19}
 * @row{PN, const long double[], The numerator of the rational approximation of
 *   the exponential}
 * @row{PD, const long double[], Its denominator}
 * @row{lg2, const long double, ln 2}
 * @row{lg2_h, const long double, The upper part of ln 2}
 * @row{lg2_l, const long double, The rest of ln 2}
 * @row{ovt, const long double, The margin of the overflow test:
 *   -(log2(LDBL_MAX) rounded - log2(LDBL_MAX))}
 * @row{cp, const long double, 2/(3 ln 2)}
 * @row{cp_h, const long double, The upper part of 2/(3 ln 2)}
 * @row{cp_l, const long double, The rest of 2/(3 ln 2)}
 * @endtable
 *
 * @locals
 * @table
 * @row{z, long double, A result of a special case, then y*log2|x|, then the
 *   result}
 * @row{ax, long double, |x|, then its significand}
 * @row{z_h, long double, The upper part of the logarithm without the exponent}
 * @row{z_l, long double, Its lower part}
 * @row{p_h, long double, The upper part of a product, then of y*log2|x|}
 * @row{p_l, long double, Its lower part}
 * @row{yy1, long double, @p y with its lower 59 bits 0}
 * @row{t1, long double, The upper part of log2|x|, then a term of the
 *   exponential}
 * @row{t2, long double, The lower part of log2|x|}
 * @row{r, long double, The remainder of the logarithm, then of the exponential}
 * @row{s, long double, (x - b)/(x + b), then the sign of the result}
 * @row{t, long double, @p n as a long double, then sums}
 * @row{u, long double, x - b, then products and the numerator}
 * @row{v, long double, 1/(x + b), then products and the denominator}
 * @row{w, long double, The rest of the argument of the exponential}
 * @row{s2, long double, The square of @p s, then of @p s_h}
 * @row{s_h, long double, @p s with its lower 59 bits 0}
 * @row{s_l, long double, The rest of @p s}
 * @row{t_h, long double, x + b, then 3 + s^2 + r, with their lower 59 bits 0}
 * @row{t_l, long double, Their rest}
 * @row{i, int32_t, The upper word of @p z without its sign}
 * @row{j, int32_t, The lower bits of the exponent word, then the upper word of
 *   @p z}
 * @row{k, int32_t, The index of the reduction: 0 or 1}
 * @row{yisint, int32_t, 0 if @p y is not an integer, 1 if it is odd, 2 if it is
 *   even}
 * @row{n, int32_t, The exponent of @p x, then the integer part of y*log2|x|}
 * @row{ix, uint32_t, The upper word of @p x without its sign}
 * @row{iy, uint32_t, The upper word of @p y without its sign}
 * @row{hx, int32_t, The upper word of @p x}
 * @row{hy, int32_t, The upper word of @p y}
 * @row{o, ieee_quad_shape_type, A long double and its words, to clear its lower
 *   bits}
 * @row{p, ieee_quad_shape_type, @p x and its words}
 * @row{q, ieee_quad_shape_type, @p y and its words}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBM_POWL_ARM64_POWL_01}: If @p x and @p y are finite, @p x is
 *   positive, or negative with @p y an integer, and the magnitude of @p x
 *   raised to the power @p y is not greater than the largest finite long
 *   double, @p powl() shall return @p x raised to the power @p y within 2 ulp
 *   of the exact value when the rounding direction is to nearest.
 *   @traced_from{SRQ_LIBM_POW_004, SRQ_LIBM_GEN_007}
 *   @traces_to{LLRQ_LIBM_POWL_ARM64_POWL_01, LLRQ_LIBM_POWL_ARM64_POWL_06,
 *     LLRQ_LIBM_POWL_ARM64_POWL_07, LLRQ_LIBM_POWL_ARM64_POWL_08,
 *     LLRQ_LIBM_POWL_ARM64_POWL_09, LLRQ_LIBM_POWL_ARM64_POWL_10,
 *     LLRQ_LIBM_POWL_ARM64_POWL_13, LLRQ_LIBM_POWL_ARM64_POWL_14,
 *     LLRQ_LIBM_POWL_ARM64_POWL_15, LLRQ_LIBM_POWL_ARM64_POWL_16,
 *     LLRQ_LIBM_POWL_ARM64_POWL_17, LLRQ_LIBM_POWL_ARM64_POWL_18,
 *     LLRQ_LIBM_POWL_ARM64_POWL_20, LLRQ_LIBM_POWL_ARM64_POWL_21,
 *     LLRQ_LIBM_POWL_ARM64_POWL_23, LLRQ_LIBM_POWL_ARM64_POWL_24,
 *     LLRQ_LIBM_POWL_ARM64_POWL_25, LLRQ_LIBM_POWL_ARM64_POWL_26,
 *     LLRQ_LIBM_POWL_ARM64_POWL_27, LLRQ_LIBM_POWL_ARM64_POWL_28,
 *     LLRQ_LIBM_POWL_ARM64_POWL_29, LLRQ_LIBM_POWL_ARM64_POWL_30,
 *     LLRQ_LIBM_POWL_ARM64_POWL_31, LLRQ_LIBM_POWL_ARM64_POWL_32,
 *     LLRQ_LIBM_POWL_ARM64_POWL_33, LLRQ_LIBM_POWL_ARM64_POWL_34,
 *     LLRQ_LIBM_POWL_ARM64_POWL_36, LLRQ_LIBM_POWL_ARM64_POWL_37,
 *     LLRQ_LIBM_POWL_ARM64_POWL_38, LLRQ_LIBM_POWL_ARM64_POWL_39,
 *     LLRQ_LIBM_POWL_ARM64_POWL_40, LLRQ_LIBM_POWL_ARM64_POWL_41,
 *     LLRQ_LIBM_POWL_ARM64_POWL_42}
 * - @hlrid{HLRQ_LIBM_POWL_ARM64_POWL_02}: If @p y is +0 or -0, @p powl() shall
 *   return 1, also if @p x is a NaN.
 *   @traced_from{SRQ_LIBM_POW_004}
 *   @traces_to{LLRQ_LIBM_POWL_ARM64_POWL_01, LLRQ_LIBM_POWL_ARM64_POWL_02}
 * - @hlrid{HLRQ_LIBM_POWL_ARM64_POWL_03}: If @p x is +1, @p powl() shall return
 *   1, also if @p y is a NaN.
 *   @traced_from{SRQ_LIBM_POW_004}
 *   @traces_to{LLRQ_LIBM_POWL_ARM64_POWL_01, LLRQ_LIBM_POWL_ARM64_POWL_03}
 * - @hlrid{HLRQ_LIBM_POWL_ARM64_POWL_04}: If @p x or @p y is a NaN, @p x is not
 *   +1 and @p y is not zero, @p powl() shall return a NaN.
 *   @traced_from{SRQ_LIBM_POW_004}
 *   @traces_to{LLRQ_LIBM_POWL_ARM64_POWL_01, LLRQ_LIBM_POWL_ARM64_POWL_05}
 * - @hlrid{HLRQ_LIBM_POWL_ARM64_POWL_05}: If @p x is finite and negative and
 *   @p y is finite and not an integer, @p powl() shall return a NaN and raise
 *   @p{FE_INVALID}.
 *   @traced_from{SRQ_LIBM_POW_004}
 *   @traces_to{LLRQ_LIBM_POWL_ARM64_POWL_01, LLRQ_LIBM_POWL_ARM64_POWL_06,
 *     LLRQ_LIBM_POWL_ARM64_POWL_07, LLRQ_LIBM_POWL_ARM64_POWL_17,
 *     LLRQ_LIBM_POWL_ARM64_POWL_18, LLRQ_LIBM_POWL_ARM64_POWL_19,
 *     LLRQ_LIBM_POWL_ARM64_POWL_21, LLRQ_LIBM_POWL_ARM64_POWL_22}
 * - @hlrid{HLRQ_LIBM_POWL_ARM64_POWL_06}: If @p x is +0 or -0 and @p y is a
 *   negative odd integer, @p powl() shall return @p{HUGE_VALL} with the sign of
 *   @p x and raise @p{FE_DIVBYZERO}.
 *   @traced_from{SRQ_LIBM_POW_004}
 *   @traces_to{LLRQ_LIBM_POWL_ARM64_POWL_01, LLRQ_LIBM_POWL_ARM64_POWL_07,
 *     LLRQ_LIBM_POWL_ARM64_POWL_08, LLRQ_LIBM_POWL_ARM64_POWL_10,
 *     LLRQ_LIBM_POWL_ARM64_POWL_13, LLRQ_LIBM_POWL_ARM64_POWL_17,
 *     LLRQ_LIBM_POWL_ARM64_POWL_18, LLRQ_LIBM_POWL_ARM64_POWL_20,
 *     LLRQ_LIBM_POWL_ARM64_POWL_21}
 * - @hlrid{HLRQ_LIBM_POWL_ARM64_POWL_07}: If @p x is +0 or -0 and @p y is
 *   finite, negative and not an odd integer, @p powl() shall return
 *   @p{HUGE_VALL} and raise @p{FE_DIVBYZERO}.
 *   @traced_from{SRQ_LIBM_POW_004}
 *   @traces_to{LLRQ_LIBM_POWL_ARM64_POWL_01, LLRQ_LIBM_POWL_ARM64_POWL_06,
 *     LLRQ_LIBM_POWL_ARM64_POWL_07, LLRQ_LIBM_POWL_ARM64_POWL_08,
 *     LLRQ_LIBM_POWL_ARM64_POWL_09, LLRQ_LIBM_POWL_ARM64_POWL_17,
 *     LLRQ_LIBM_POWL_ARM64_POWL_18, LLRQ_LIBM_POWL_ARM64_POWL_21}
 * - @hlrid{HLRQ_LIBM_POWL_ARM64_POWL_08}: If @p x is +0 or -0 and @p y is
 *   -infinity, @p powl() shall return +infinity.
 *   @traced_from{SRQ_LIBM_POW_004}
 *   @traces_to{LLRQ_LIBM_POWL_ARM64_POWL_01, LLRQ_LIBM_POWL_ARM64_POWL_12,
 *     LLRQ_LIBM_POWL_ARM64_POWL_44}
 * - @hlrid{HLRQ_LIBM_POWL_ARM64_POWL_09}: If @p x is +0 or -0 and @p y is a
 *   positive odd integer, @p powl() shall return @p x.
 *   @traced_from{SRQ_LIBM_POW_004}
 *   @traces_to{LLRQ_LIBM_POWL_ARM64_POWL_01, LLRQ_LIBM_POWL_ARM64_POWL_07,
 *     LLRQ_LIBM_POWL_ARM64_POWL_08, LLRQ_LIBM_POWL_ARM64_POWL_10,
 *     LLRQ_LIBM_POWL_ARM64_POWL_14, LLRQ_LIBM_POWL_ARM64_POWL_17,
 *     LLRQ_LIBM_POWL_ARM64_POWL_18, LLRQ_LIBM_POWL_ARM64_POWL_20,
 *     LLRQ_LIBM_POWL_ARM64_POWL_21}
 * - @hlrid{HLRQ_LIBM_POWL_ARM64_POWL_10}: If @p x is +0 or -0 and @p y is
 *   positive and not an odd integer, +infinity included, @p powl() shall return
 *   +0.
 *   @traced_from{SRQ_LIBM_POW_004}
 *   @traces_to{LLRQ_LIBM_POWL_ARM64_POWL_01, LLRQ_LIBM_POWL_ARM64_POWL_06,
 *     LLRQ_LIBM_POWL_ARM64_POWL_07, LLRQ_LIBM_POWL_ARM64_POWL_08,
 *     LLRQ_LIBM_POWL_ARM64_POWL_09, LLRQ_LIBM_POWL_ARM64_POWL_12,
 *     LLRQ_LIBM_POWL_ARM64_POWL_15, LLRQ_LIBM_POWL_ARM64_POWL_16,
 *     LLRQ_LIBM_POWL_ARM64_POWL_17, LLRQ_LIBM_POWL_ARM64_POWL_18,
 *     LLRQ_LIBM_POWL_ARM64_POWL_21, LLRQ_LIBM_POWL_ARM64_POWL_44}
 * - @hlrid{HLRQ_LIBM_POWL_ARM64_POWL_11}: If @p x is -1 and @p y is an
 *   infinity, @p powl() shall return 1.
 *   @traced_from{SRQ_LIBM_POW_004}
 *   @traces_to{LLRQ_LIBM_POWL_ARM64_POWL_01, LLRQ_LIBM_POWL_ARM64_POWL_04}
 * - @hlrid{HLRQ_LIBM_POWL_ARM64_POWL_12}: If the magnitude of @p x is less than
 *   1 and @p y is -infinity, @p powl() shall return +infinity.
 *   @traced_from{SRQ_LIBM_POW_004}
 *   @traces_to{LLRQ_LIBM_POWL_ARM64_POWL_01, LLRQ_LIBM_POWL_ARM64_POWL_12,
 *     LLRQ_LIBM_POWL_ARM64_POWL_44}
 * - @hlrid{HLRQ_LIBM_POWL_ARM64_POWL_13}: If the magnitude of @p x is greater
 *   than 1 and @p y is -infinity, @p powl() shall return +0.
 *   @traced_from{SRQ_LIBM_POW_004}
 *   @traces_to{LLRQ_LIBM_POWL_ARM64_POWL_01, LLRQ_LIBM_POWL_ARM64_POWL_11,
 *     LLRQ_LIBM_POWL_ARM64_POWL_43}
 * - @hlrid{HLRQ_LIBM_POWL_ARM64_POWL_14}: If the magnitude of @p x is less than
 *   1 and @p y is +infinity, @p powl() shall return +0.
 *   @traced_from{SRQ_LIBM_POW_004}
 *   @traces_to{LLRQ_LIBM_POWL_ARM64_POWL_01, LLRQ_LIBM_POWL_ARM64_POWL_12,
 *     LLRQ_LIBM_POWL_ARM64_POWL_44}
 * - @hlrid{HLRQ_LIBM_POWL_ARM64_POWL_15}: If the magnitude of @p x is greater
 *   than 1 and @p y is +infinity, @p powl() shall return +infinity.
 *   @traced_from{SRQ_LIBM_POW_004}
 *   @traces_to{LLRQ_LIBM_POWL_ARM64_POWL_01, LLRQ_LIBM_POWL_ARM64_POWL_11,
 *     LLRQ_LIBM_POWL_ARM64_POWL_43}
 * - @hlrid{HLRQ_LIBM_POWL_ARM64_POWL_16}: If @p x is an infinity and @p y is a
 *   negative odd integer, @p powl() shall return 0 with the sign of @p x.
 *   @traced_from{SRQ_LIBM_POW_004}
 *   @traces_to{LLRQ_LIBM_POWL_ARM64_POWL_01, LLRQ_LIBM_POWL_ARM64_POWL_07,
 *     LLRQ_LIBM_POWL_ARM64_POWL_08, LLRQ_LIBM_POWL_ARM64_POWL_10,
 *     LLRQ_LIBM_POWL_ARM64_POWL_13, LLRQ_LIBM_POWL_ARM64_POWL_17,
 *     LLRQ_LIBM_POWL_ARM64_POWL_18, LLRQ_LIBM_POWL_ARM64_POWL_20,
 *     LLRQ_LIBM_POWL_ARM64_POWL_21}
 * - @hlrid{HLRQ_LIBM_POWL_ARM64_POWL_17}: If @p x is an infinity and @p y is
 *   negative and not an odd integer, -infinity included, @p powl() shall return
 *   +0.
 *   @traced_from{SRQ_LIBM_POW_004}
 *   @traces_to{LLRQ_LIBM_POWL_ARM64_POWL_01, LLRQ_LIBM_POWL_ARM64_POWL_06,
 *     LLRQ_LIBM_POWL_ARM64_POWL_07, LLRQ_LIBM_POWL_ARM64_POWL_08,
 *     LLRQ_LIBM_POWL_ARM64_POWL_09, LLRQ_LIBM_POWL_ARM64_POWL_11,
 *     LLRQ_LIBM_POWL_ARM64_POWL_17, LLRQ_LIBM_POWL_ARM64_POWL_18,
 *     LLRQ_LIBM_POWL_ARM64_POWL_21, LLRQ_LIBM_POWL_ARM64_POWL_43}
 * - @hlrid{HLRQ_LIBM_POWL_ARM64_POWL_18}: If @p x is an infinity and @p y is a
 *   positive odd integer, @p powl() shall return @p x.
 *   @traced_from{SRQ_LIBM_POW_004}
 *   @traces_to{LLRQ_LIBM_POWL_ARM64_POWL_01, LLRQ_LIBM_POWL_ARM64_POWL_07,
 *     LLRQ_LIBM_POWL_ARM64_POWL_08, LLRQ_LIBM_POWL_ARM64_POWL_10,
 *     LLRQ_LIBM_POWL_ARM64_POWL_14, LLRQ_LIBM_POWL_ARM64_POWL_17,
 *     LLRQ_LIBM_POWL_ARM64_POWL_18, LLRQ_LIBM_POWL_ARM64_POWL_20,
 *     LLRQ_LIBM_POWL_ARM64_POWL_21}
 * - @hlrid{HLRQ_LIBM_POWL_ARM64_POWL_19}: If @p x is an infinity and @p y is
 *   positive and not an odd integer, +infinity included, @p powl() shall return
 *   +infinity.
 *   @traced_from{SRQ_LIBM_POW_004}
 *   @traces_to{LLRQ_LIBM_POWL_ARM64_POWL_01, LLRQ_LIBM_POWL_ARM64_POWL_06,
 *     LLRQ_LIBM_POWL_ARM64_POWL_07, LLRQ_LIBM_POWL_ARM64_POWL_08,
 *     LLRQ_LIBM_POWL_ARM64_POWL_09, LLRQ_LIBM_POWL_ARM64_POWL_11,
 *     LLRQ_LIBM_POWL_ARM64_POWL_15, LLRQ_LIBM_POWL_ARM64_POWL_16,
 *     LLRQ_LIBM_POWL_ARM64_POWL_17, LLRQ_LIBM_POWL_ARM64_POWL_18,
 *     LLRQ_LIBM_POWL_ARM64_POWL_21, LLRQ_LIBM_POWL_ARM64_POWL_43}
 * - @hlrid{HLRQ_LIBM_POWL_ARM64_POWL_20}: If @p x and @p y are finite and the
 *   magnitude of @p x raised to the power @p y is greater than the largest
 *   finite long double, @p powl() shall return @p{HUGE_VALL} with the sign of
 *   @p x raised to the power @p y and raise @p{FE_OVERFLOW}, when the rounding
 *   direction is to nearest.
 *   @traced_from{SRQ_LIBM_POW_004}
 *   @traces_to{LLRQ_LIBM_POWL_ARM64_POWL_01, LLRQ_LIBM_POWL_ARM64_POWL_15,
 *     LLRQ_LIBM_POWL_ARM64_POWL_17, LLRQ_LIBM_POWL_ARM64_POWL_23,
 *     LLRQ_LIBM_POWL_ARM64_POWL_24, LLRQ_LIBM_POWL_ARM64_POWL_25,
 *     LLRQ_LIBM_POWL_ARM64_POWL_26, LLRQ_LIBM_POWL_ARM64_POWL_27,
 *     LLRQ_LIBM_POWL_ARM64_POWL_28, LLRQ_LIBM_POWL_ARM64_POWL_29,
 *     LLRQ_LIBM_POWL_ARM64_POWL_30, LLRQ_LIBM_POWL_ARM64_POWL_31,
 *     LLRQ_LIBM_POWL_ARM64_POWL_32, LLRQ_LIBM_POWL_ARM64_POWL_33,
 *     LLRQ_LIBM_POWL_ARM64_POWL_34, LLRQ_LIBM_POWL_ARM64_POWL_35,
 *     LLRQ_LIBM_POWL_ARM64_POWL_37, LLRQ_LIBM_POWL_ARM64_POWL_38,
 *     LLRQ_LIBM_POWL_ARM64_POWL_39, LLRQ_LIBM_POWL_ARM64_POWL_41,
 *     LLRQ_LIBM_POWL_ARM64_POWL_42}
 *
 * @llr
 * - @llrid{LLRQ_LIBM_POWL_ARM64_POWL_01}: @p powl() shall set @p{p.value} to
 *   @p x, @p hx to @p{p.parts32.mswhi}, @p ix to @p{hx & 0x7fffffff},
 *   @p{q.value} to @p y, @p hy to @p{q.parts32.mswhi} and @p iy to @p{hy &
 *   0x7fffffff}.
 *   @traced_from{HLRQ_LIBM_POWL_ARM64_POWL_01, HLRQ_LIBM_POWL_ARM64_POWL_02,
 *     HLRQ_LIBM_POWL_ARM64_POWL_03, HLRQ_LIBM_POWL_ARM64_POWL_04,
 *     HLRQ_LIBM_POWL_ARM64_POWL_05, HLRQ_LIBM_POWL_ARM64_POWL_06,
 *     HLRQ_LIBM_POWL_ARM64_POWL_07, HLRQ_LIBM_POWL_ARM64_POWL_08,
 *     HLRQ_LIBM_POWL_ARM64_POWL_09, HLRQ_LIBM_POWL_ARM64_POWL_10,
 *     HLRQ_LIBM_POWL_ARM64_POWL_11, HLRQ_LIBM_POWL_ARM64_POWL_12,
 *     HLRQ_LIBM_POWL_ARM64_POWL_13, HLRQ_LIBM_POWL_ARM64_POWL_14,
 *     HLRQ_LIBM_POWL_ARM64_POWL_15, HLRQ_LIBM_POWL_ARM64_POWL_16,
 *     HLRQ_LIBM_POWL_ARM64_POWL_17, HLRQ_LIBM_POWL_ARM64_POWL_18,
 *     HLRQ_LIBM_POWL_ARM64_POWL_19, HLRQ_LIBM_POWL_ARM64_POWL_20}
 * - @llrid{LLRQ_LIBM_POWL_ARM64_POWL_02}: If @p{(iy | q.parts32.mswlo |
 *   q.parts32.lswhi | q.parts32.lswlo)} is 0 (@p y is 0), @p powl() shall
 *   return @p one.
 *   @traced_from{HLRQ_LIBM_POWL_ARM64_POWL_02}
 * - @llrid{LLRQ_LIBM_POWL_ARM64_POWL_03}: If @p y is not 0 and @p x is @p one,
 *   @p powl() shall return @p one.
 *   @traced_from{HLRQ_LIBM_POWL_ARM64_POWL_03}
 * - @llrid{LLRQ_LIBM_POWL_ARM64_POWL_04}: If @p y is not 0, @p x is not 1, @p x
 *   is -1, @p iy is @p{0x7fff0000} and @p{(q.parts32.mswlo | q.parts32.lswhi |
 *   q.parts32.lswlo)} is 0 (@p y is an infinity), @p powl() shall return
 *   @p one.
 *   @traced_from{HLRQ_LIBM_POWL_ARM64_POWL_11}
 * - @llrid{LLRQ_LIBM_POWL_ARM64_POWL_05}: If @p y is not 0, @p x is not 1, @p x
 *   is not -1 with @p y an infinity, and @p ix is greater than @p{0x7fff0000},
 *   or is @p{0x7fff0000} with @p{(p.parts32.mswlo | p.parts32.lswhi |
 *   p.parts32.lswlo)} not 0, or @p iy is greater than @p{0x7fff0000}, or is
 *   @p{0x7fff0000} with @p{(q.parts32.mswlo | q.parts32.lswhi |
 *   q.parts32.lswlo)} not 0 (@p x or @p y is a NaN), @p powl() shall return
 *   @p{(x + 0.0L) + (y + 0)}.
 *   @traced_from{HLRQ_LIBM_POWL_ARM64_POWL_04}
 * - @llrid{LLRQ_LIBM_POWL_ARM64_POWL_06}: If @p y is not 0, @p x is not 1, @p x
 *   is not -1 with @p y an infinity, and neither @p x nor @p y is a NaN,
 *   @p powl() shall set @p yisint to 0, and then to 2 if and only if @p hx is
 *   less than 0 and @p iy is at least @p{0x40700000} (the magnitude of @p y at
 *   least 2 raised to the power 113, an even integer).
 *   @traced_from{HLRQ_LIBM_POWL_ARM64_POWL_01, HLRQ_LIBM_POWL_ARM64_POWL_05,
 *     HLRQ_LIBM_POWL_ARM64_POWL_07, HLRQ_LIBM_POWL_ARM64_POWL_10,
 *     HLRQ_LIBM_POWL_ARM64_POWL_17, HLRQ_LIBM_POWL_ARM64_POWL_19}
 * - @llrid{LLRQ_LIBM_POWL_ARM64_POWL_07}: If @p y is not 0, @p x is not 1, @p x
 *   is not -1 with @p y an infinity, and neither @p x nor @p y is a NaN, @p hx
 *   is less than 0, and @p iy is at least @p{0x3fff0000} and less than
 *   @p{0x40700000}, @p powl() shall call @p floorl() once with @p y.
 *   @traced_from{HLRQ_LIBM_POWL_ARM64_POWL_01, HLRQ_LIBM_POWL_ARM64_POWL_05,
 *     HLRQ_LIBM_POWL_ARM64_POWL_06, HLRQ_LIBM_POWL_ARM64_POWL_07,
 *     HLRQ_LIBM_POWL_ARM64_POWL_09, HLRQ_LIBM_POWL_ARM64_POWL_10,
 *     HLRQ_LIBM_POWL_ARM64_POWL_16, HLRQ_LIBM_POWL_ARM64_POWL_17,
 *     HLRQ_LIBM_POWL_ARM64_POWL_18, HLRQ_LIBM_POWL_ARM64_POWL_19}
 * - @llrid{LLRQ_LIBM_POWL_ARM64_POWL_08}: If and only if, in the case of LLR
 *   07, @p floorl() returns @p y, @p powl() shall then set @p z to @p{0.5 * y}
 *   and call @p floorl() once with @p z.
 *   @traced_from{HLRQ_LIBM_POWL_ARM64_POWL_01, HLRQ_LIBM_POWL_ARM64_POWL_06,
 *     HLRQ_LIBM_POWL_ARM64_POWL_07, HLRQ_LIBM_POWL_ARM64_POWL_09,
 *     HLRQ_LIBM_POWL_ARM64_POWL_10, HLRQ_LIBM_POWL_ARM64_POWL_16,
 *     HLRQ_LIBM_POWL_ARM64_POWL_17, HLRQ_LIBM_POWL_ARM64_POWL_18,
 *     HLRQ_LIBM_POWL_ARM64_POWL_19}
 * - @llrid{LLRQ_LIBM_POWL_ARM64_POWL_09}: If, in the case of LLR 08,
 *   @p floorl() returns @p z, @p powl() shall then set @p yisint to 2.
 *   @traced_from{HLRQ_LIBM_POWL_ARM64_POWL_01, HLRQ_LIBM_POWL_ARM64_POWL_07,
 *     HLRQ_LIBM_POWL_ARM64_POWL_10, HLRQ_LIBM_POWL_ARM64_POWL_17,
 *     HLRQ_LIBM_POWL_ARM64_POWL_19}
 * - @llrid{LLRQ_LIBM_POWL_ARM64_POWL_10}: If, in the case of LLR 08,
 *   @p floorl() does not return @p z, @p powl() shall then set @p yisint to 1.
 *   @traced_from{HLRQ_LIBM_POWL_ARM64_POWL_01, HLRQ_LIBM_POWL_ARM64_POWL_06,
 *     HLRQ_LIBM_POWL_ARM64_POWL_09, HLRQ_LIBM_POWL_ARM64_POWL_16,
 *     HLRQ_LIBM_POWL_ARM64_POWL_18}
 * - @llrid{LLRQ_LIBM_POWL_ARM64_POWL_11}: If @p y is not 0, @p x is not 1, @p x
 *   is not -1 with @p y an infinity, and neither @p x nor @p y is a NaN, and
 *   @p{(q.parts32.mswlo | q.parts32.lswhi | q.parts32.lswlo)} is 0 (the lower
 *   96 bits of @p y are 0), @p iy is @p{0x7fff0000} (@p y is an infinity) and
 *   @p ix is at least @p{0x3fff0000} (the magnitude of @p x greater than 1),
 *   and @p hy is at least 0, @p powl() shall return @p y.
 *   @traced_from{HLRQ_LIBM_POWL_ARM64_POWL_13, HLRQ_LIBM_POWL_ARM64_POWL_15,
 *     HLRQ_LIBM_POWL_ARM64_POWL_17, HLRQ_LIBM_POWL_ARM64_POWL_19}
 * - @llrid{LLRQ_LIBM_POWL_ARM64_POWL_12}: If @p y is not 0, @p x is not 1, @p x
 *   is not -1 with @p y an infinity, and neither @p x nor @p y is a NaN, and
 *   @p{(q.parts32.mswlo | q.parts32.lswhi | q.parts32.lswlo)} is 0 (the lower
 *   96 bits of @p y are 0), @p iy is @p{0x7fff0000} and @p ix is less than
 *   @p{0x3fff0000} (the magnitude of @p x less than 1), and @p hy is less than
 *   0, @p powl() shall return @p{-y}.
 *   @traced_from{HLRQ_LIBM_POWL_ARM64_POWL_08, HLRQ_LIBM_POWL_ARM64_POWL_10,
 *     HLRQ_LIBM_POWL_ARM64_POWL_12, HLRQ_LIBM_POWL_ARM64_POWL_14}
 * - @llrid{LLRQ_LIBM_POWL_ARM64_POWL_13}: If @p y is not 0, @p x is not 1, @p x
 *   is not -1 with @p y an infinity, and neither @p x nor @p y is a NaN, and
 *   @p{(q.parts32.mswlo | q.parts32.lswhi | q.parts32.lswlo)} is 0 (the lower
 *   96 bits of @p y are 0), @p iy is @p{0x3fff0000} and @p hy is less than 0
 *   (@p y is -1), @p powl() shall return @p{one / x}.
 *   @traced_from{HLRQ_LIBM_POWL_ARM64_POWL_01, HLRQ_LIBM_POWL_ARM64_POWL_06,
 *     HLRQ_LIBM_POWL_ARM64_POWL_16}
 * - @llrid{LLRQ_LIBM_POWL_ARM64_POWL_14}: If @p y is not 0, @p x is not 1, @p x
 *   is not -1 with @p y an infinity, and neither @p x nor @p y is a NaN, and
 *   @p{(q.parts32.mswlo | q.parts32.lswhi | q.parts32.lswlo)} is 0 (the lower
 *   96 bits of @p y are 0), @p iy is @p{0x3fff0000} and @p hy is at least 0
 *   (@p y is 1), @p powl() shall return @p x.
 *   @traced_from{HLRQ_LIBM_POWL_ARM64_POWL_01, HLRQ_LIBM_POWL_ARM64_POWL_09,
 *     HLRQ_LIBM_POWL_ARM64_POWL_18}
 * - @llrid{LLRQ_LIBM_POWL_ARM64_POWL_15}: If @p y is not 0, @p x is not 1, @p x
 *   is not -1 with @p y an infinity, and neither @p x nor @p y is a NaN, and
 *   @p{(q.parts32.mswlo | q.parts32.lswhi | q.parts32.lswlo)} is 0 (the lower
 *   96 bits of @p y are 0) and @p hy is @p{0x40000000} (@p y is 2), @p powl()
 *   shall return @p{x * x}.
 *   @traced_from{HLRQ_LIBM_POWL_ARM64_POWL_01, HLRQ_LIBM_POWL_ARM64_POWL_10,
 *     HLRQ_LIBM_POWL_ARM64_POWL_19, HLRQ_LIBM_POWL_ARM64_POWL_20}
 * - @llrid{LLRQ_LIBM_POWL_ARM64_POWL_16}: If @p y is not 0, @p x is not 1, @p x
 *   is not -1 with @p y an infinity, and neither @p x nor @p y is a NaN, and
 *   @p{(q.parts32.mswlo | q.parts32.lswhi | q.parts32.lswlo)} is 0 (the lower
 *   96 bits of @p y are 0), @p hy is @p{0x3ffe0000} (@p y is 0.5) and @p hx is
 *   at least 0, @p powl() shall return the result of @p sqrtl() called once
 *   with @p x.
 *   @traced_from{HLRQ_LIBM_POWL_ARM64_POWL_01, HLRQ_LIBM_POWL_ARM64_POWL_10,
 *     HLRQ_LIBM_POWL_ARM64_POWL_19}
 * - @llrid{LLRQ_LIBM_POWL_ARM64_POWL_17}: If @p y is not 0, @p x is not 1, @p x
 *   is not -1 with @p y an infinity, and neither @p x nor @p y is a NaN and
 *   @p y is not an infinity, 1, -1 or 2, and not 0.5 with @p hx at least 0,
 *   @p powl() shall set @p ax to the result of @p fabsl() called once with
 *   @p x.
 *   @traced_from{HLRQ_LIBM_POWL_ARM64_POWL_01, HLRQ_LIBM_POWL_ARM64_POWL_05,
 *     HLRQ_LIBM_POWL_ARM64_POWL_06, HLRQ_LIBM_POWL_ARM64_POWL_07,
 *     HLRQ_LIBM_POWL_ARM64_POWL_09, HLRQ_LIBM_POWL_ARM64_POWL_10,
 *     HLRQ_LIBM_POWL_ARM64_POWL_16, HLRQ_LIBM_POWL_ARM64_POWL_17,
 *     HLRQ_LIBM_POWL_ARM64_POWL_18, HLRQ_LIBM_POWL_ARM64_POWL_19,
 *     HLRQ_LIBM_POWL_ARM64_POWL_20}
 * - @llrid{LLRQ_LIBM_POWL_ARM64_POWL_18}: If, in the case of LLR 17,
 *   @p{(p.parts32.mswlo | p.parts32.lswhi | p.parts32.lswlo)} is 0 and @p ix is
 *   @p{0x7fff0000}, 0 or @p{0x3fff0000} (@p x is an infinity, 0 or -1),
 *   @p powl() shall set @p z to @p ax, and then to @p{one / z} if and only if
 *   @p hy is less than 0.
 *   @traced_from{HLRQ_LIBM_POWL_ARM64_POWL_01, HLRQ_LIBM_POWL_ARM64_POWL_05,
 *     HLRQ_LIBM_POWL_ARM64_POWL_06, HLRQ_LIBM_POWL_ARM64_POWL_07,
 *     HLRQ_LIBM_POWL_ARM64_POWL_09, HLRQ_LIBM_POWL_ARM64_POWL_10,
 *     HLRQ_LIBM_POWL_ARM64_POWL_16, HLRQ_LIBM_POWL_ARM64_POWL_17,
 *     HLRQ_LIBM_POWL_ARM64_POWL_18, HLRQ_LIBM_POWL_ARM64_POWL_19}
 * - @llrid{LLRQ_LIBM_POWL_ARM64_POWL_19}: If and only if, in the case of LLR
 *   18, @p hx is less than 0 and @p{((ix - 0x3fff0000) | yisint)} is 0 (@p x is
 *   -1 and @p y not an integer), @p powl() shall then set @p z to @p{(z - z) /
 *   (z - z)}.
 *   @traced_from{HLRQ_LIBM_POWL_ARM64_POWL_05}
 * - @llrid{LLRQ_LIBM_POWL_ARM64_POWL_20}: If and only if, in the case of LLR
 *   18, @p hx is less than 0, @p{((ix - 0x3fff0000) | yisint)} is not 0 and
 *   @p yisint is 1, @p powl() shall then set @p z to @p{-z}.
 *   @traced_from{HLRQ_LIBM_POWL_ARM64_POWL_01, HLRQ_LIBM_POWL_ARM64_POWL_06,
 *     HLRQ_LIBM_POWL_ARM64_POWL_09, HLRQ_LIBM_POWL_ARM64_POWL_16,
 *     HLRQ_LIBM_POWL_ARM64_POWL_18}
 * - @llrid{LLRQ_LIBM_POWL_ARM64_POWL_21}: In the case of LLR 18, @p powl()
 *   shall then return @p z.
 *   @traced_from{HLRQ_LIBM_POWL_ARM64_POWL_01, HLRQ_LIBM_POWL_ARM64_POWL_05,
 *     HLRQ_LIBM_POWL_ARM64_POWL_06, HLRQ_LIBM_POWL_ARM64_POWL_07,
 *     HLRQ_LIBM_POWL_ARM64_POWL_09, HLRQ_LIBM_POWL_ARM64_POWL_10,
 *     HLRQ_LIBM_POWL_ARM64_POWL_16, HLRQ_LIBM_POWL_ARM64_POWL_17,
 *     HLRQ_LIBM_POWL_ARM64_POWL_18, HLRQ_LIBM_POWL_ARM64_POWL_19}
 * - @llrid{LLRQ_LIBM_POWL_ARM64_POWL_22}: If @p y is not 0, @p x is not 1, @p x
 *   is not -1 with @p y an infinity, and neither @p x nor @p y is a NaN, @p y
 *   is not an infinity, 1, -1 or 2, and not 0.5 with @p hx at least 0, and @p x
 *   is not 0, an infinity, 1 or -1, and @p{((((uint32_t) hx >> 31) - 1) |
 *   yisint)} is 0 (@p x negative and @p y not an integer), @p powl() shall
 *   return @p{(x - x) / (x - x)}.
 *   @traced_from{HLRQ_LIBM_POWL_ARM64_POWL_05}
 * - @llrid{LLRQ_LIBM_POWL_ARM64_POWL_23}: If @p y is not 0, @p x is not 1, @p x
 *   is not -1 with @p y an infinity, and neither @p x nor @p y is a NaN, @p y
 *   is not an infinity, 1, -1 or 2, and not 0.5 with @p hx at least 0, and @p x
 *   is not 0, an infinity, 1 or -1, and @p x is positive or @p y is an integer,
 *   @p iy is greater than @p{0x407d654b} and @p ix is not greater than
 *   @p{0x3ffeffff}, @p powl() shall return @p{huge * huge} if @p hy is less
 *   than 0 and @p{tiny * tiny} if it is not.
 *   @traced_from{HLRQ_LIBM_POWL_ARM64_POWL_01, HLRQ_LIBM_POWL_ARM64_POWL_20}
 * - @llrid{LLRQ_LIBM_POWL_ARM64_POWL_24}: If @p y is not 0, @p x is not 1, @p x
 *   is not -1 with @p y an infinity, and neither @p x nor @p y is a NaN, @p y
 *   is not an infinity, 1, -1 or 2, and not 0.5 with @p hx at least 0, and @p x
 *   is not 0, an infinity, 1 or -1, and @p x is positive or @p y is an integer,
 *   @p iy is greater than @p{0x407d654b} and @p ix is greater than
 *   @p{0x3ffeffff}, @p powl() shall return @p{huge * huge} if @p hy is greater
 *   than 0 and @p{tiny * tiny} if it is not.
 *   @traced_from{HLRQ_LIBM_POWL_ARM64_POWL_01, HLRQ_LIBM_POWL_ARM64_POWL_20}
 * - @llrid{LLRQ_LIBM_POWL_ARM64_POWL_25}: If @p y is not 0, @p x is not 1, @p x
 *   is not -1 with @p y an infinity, and neither @p x nor @p y is a NaN, @p y
 *   is not an infinity, 1, -1 or 2, and not 0.5 with @p hx at least 0, and @p x
 *   is not 0, an infinity, 1 or -1, and @p x is positive or @p y is an integer,
 *   @p iy is greater than @p{0x401d654b} and not greater than @p{0x407d654b},
 *   and @p ix is less than @p{0x3ffeffff}, @p powl() shall return @p{huge *
 *   huge} if @p hy is less than 0 and @p{tiny * tiny} if it is not.
 *   @traced_from{HLRQ_LIBM_POWL_ARM64_POWL_01, HLRQ_LIBM_POWL_ARM64_POWL_20}
 * - @llrid{LLRQ_LIBM_POWL_ARM64_POWL_26}: If @p y is not 0, @p x is not 1, @p x
 *   is not -1 with @p y an infinity, and neither @p x nor @p y is a NaN, @p y
 *   is not an infinity, 1, -1 or 2, and not 0.5 with @p hx at least 0, and @p x
 *   is not 0, an infinity, 1 or -1, and @p x is positive or @p y is an integer,
 *   @p iy is greater than @p{0x401d654b} and not greater than @p{0x407d654b},
 *   and @p ix is greater than @p{0x3fff0000}, @p powl() shall return @p{huge *
 *   huge} if @p hy is greater than 0 and @p{tiny * tiny} if it is not.
 *   @traced_from{HLRQ_LIBM_POWL_ARM64_POWL_01, HLRQ_LIBM_POWL_ARM64_POWL_20}
 * - @llrid{LLRQ_LIBM_POWL_ARM64_POWL_27}: If @p y is not 0, @p x is not 1, @p x
 *   is not -1 with @p y an infinity, and neither @p x nor @p y is a NaN, @p y
 *   is not an infinity, 1, -1 or 2, and not 0.5 with @p hx at least 0, and @p x
 *   is not 0, an infinity, 1 or -1, and @p x is positive or @p y is an integer,
 *   and either @p iy is not greater than @p{0x401d654b}, or @p iy is greater
 *   than @p{0x401d654b} and not greater than @p{0x407d654b} and @p ix is from
 *   @p{0x3ffeffff} to @p{0x3fff0000}, @p powl() shall set @p n to 0, and, if
 *   and only if @p ix is less than @p{0x00010000} (@p x is subnormal), @p ax to
 *   @p{ax * two113}, @p n to @p{n - 113}, @p{o.value} to @p ax and @p ix to
 *   @p{o.parts32.mswhi}.
 *   @traced_from{HLRQ_LIBM_POWL_ARM64_POWL_01, HLRQ_LIBM_POWL_ARM64_POWL_20}
 * - @llrid{LLRQ_LIBM_POWL_ARM64_POWL_28}: In the case of LLR 27, @p powl()
 *   shall then set @p n to @p{n + ((ix) >> 16) - 0x3fff}, @p j to @p{ix &
 *   0x0000ffff} and @p ix to @p{j | 0x3fff0000}.
 *   @traced_from{HLRQ_LIBM_POWL_ARM64_POWL_01, HLRQ_LIBM_POWL_ARM64_POWL_20}
 * - @llrid{LLRQ_LIBM_POWL_ARM64_POWL_29}: In the case of LLR 27, if @p j is not
 *   greater than @p{0x3988}, @p powl() shall then set @p k to 0.
 *   @traced_from{HLRQ_LIBM_POWL_ARM64_POWL_01, HLRQ_LIBM_POWL_ARM64_POWL_20}
 * - @llrid{LLRQ_LIBM_POWL_ARM64_POWL_30}: In the case of LLR 27, if @p j is
 *   greater than @p{0x3988} and less than @p{0xbb67}, @p powl() shall then set
 *   @p k to 1.
 *   @traced_from{HLRQ_LIBM_POWL_ARM64_POWL_01, HLRQ_LIBM_POWL_ARM64_POWL_20}
 * - @llrid{LLRQ_LIBM_POWL_ARM64_POWL_31}: In the case of LLR 27, if @p j is at
 *   least @p{0xbb67}, @p powl() shall then set @p k to 0, @p n to @p{n + 1} and
 *   @p ix to @p{ix - 0x00010000}.
 *   @traced_from{HLRQ_LIBM_POWL_ARM64_POWL_01, HLRQ_LIBM_POWL_ARM64_POWL_20}
 * - @llrid{LLRQ_LIBM_POWL_ARM64_POWL_32}: In the case of LLR 27, @p powl()
 *   shall then, in this order, set @p{o.value} to @p ax; set
 *   @p{o.parts32.mswhi} to @p ix; set @p ax to @p{o.value}; set @p u to @p{ax -
 *   bp[k]}; set @p v to @p{one / (ax + bp[k])}; set @p s to @p{u * v}; set
 *   @p s_h to @p s; set @p{o.value} to @p s_h; set @p{o.parts32.lswlo} to @p 0;
 *   set @p{o.parts32.lswhi} to @p{o.parts32.lswhi & 0xf8000000}; set @p s_h to
 *   @p{o.value}; set @p t_h to @p{ax + bp[k]}; set @p{o.value} to @p t_h; set
 *   @p{o.parts32.lswlo} to @p 0; set @p{o.parts32.lswhi} to @p{o.parts32.lswhi
 *   & 0xf8000000}; set @p t_h to @p{o.value}; set @p t_l to @p{ax - (t_h -
 *   bp[k])}; set @p s_l to @p{v * ((u - s_h * t_h) - s_h * t_l)}; set @p s2 to
 *   @p{s * s}; set @p r to @p{s2 * s2 * (RT[0] + s2 * (RT[1] + s2 * (RT[2] +
 *   s2 * (RT[3] + s2 * (RT[4] + s2 * (RT[5] + s2 * (RT[6] + s2 * (RT[7] + s2 *
 *   (RT[8] + s2 * (RT[9] + s2 * (RT[10] + s2 * (RT[11] + s2 * (RT[12] + s2 *
 *   (RT[13] + s2 * (RT[14] + s2 * (RT[15] + s2 * (RT[16] + s2 *
 *   RT[17])))))))))))))))))}; set @p r to @p{r + s_l * (s_h + s)}; set @p s2 to
 *   @p{s_h * s_h}; set @p t_h to @p{3.0 + s2 + r}; set @p{o.value} to @p t_h;
 *   set @p{o.parts32.lswlo} to @p 0; set @p{o.parts32.lswhi} to
 *   @p{o.parts32.lswhi & 0xf8000000}; set @p t_h to @p{o.value}; set @p t_l to
 *   @p{r - ((t_h - 3.0) - s2)}; set @p u to @p{s_h * t_h}; set @p v to @p{s_l *
 *   t_h + t_l * s}; set @p p_h to @p{u + v}; set @p{o.value} to @p p_h; set
 *   @p{o.parts32.lswlo} to @p 0; set @p{o.parts32.lswhi} to @p{o.parts32.lswhi
 *   & 0xf8000000}; set @p p_h to @p{o.value}; set @p p_l to @p{v - (p_h - u)};
 *   set @p z_h to @p{cp_h * p_h}; set @p z_l to @p{cp_l * p_h + p_l * cp +
 *   dp_l[k]}; set @p t to @p{(long double) n}; set @p t1 to @p{(((z_h + z_l) +
 *   dp_h[k]) + t)}; set @p{o.value} to @p t1; set @p{o.parts32.lswlo} to @p 0;
 *   set @p{o.parts32.lswhi} to @p{o.parts32.lswhi & 0xf8000000}; set @p t1 to
 *   @p{o.value}; set @p t2 to @p{z_l - (((t1 - t) - dp_h[k]) - z_h)}.
 *   @traced_from{HLRQ_LIBM_POWL_ARM64_POWL_01, HLRQ_LIBM_POWL_ARM64_POWL_20}
 * - @llrid{LLRQ_LIBM_POWL_ARM64_POWL_33}: In the case of LLR 27, @p powl()
 *   shall then set @p s to @p{-one} if @p{((((uint32_t) hx >> 31) - 1) |
 *   (yisint - 1))} is 0 (@p x negative and @p y an odd integer) and to @p one
 *   if it is not.
 *   @traced_from{HLRQ_LIBM_POWL_ARM64_POWL_01, HLRQ_LIBM_POWL_ARM64_POWL_20}
 * - @llrid{LLRQ_LIBM_POWL_ARM64_POWL_34}: In the case of LLR 27, @p powl()
 *   shall then, in this order, set @p yy1 to @p y; set @p{o.value} to @p yy1;
 *   set @p{o.parts32.lswlo} to @p 0; set @p{o.parts32.lswhi} to
 *   @p{o.parts32.lswhi & 0xf8000000}; set @p yy1 to @p{o.value}; set @p p_l to
 *   @p{(y - yy1) * t1 + y * t2}; set @p p_h to @p{yy1 * t1}; set @p z to
 *   @p{p_l + p_h}; set @p{o.value} to @p z; set @p j to @p{o.parts32.mswhi}.
 *   @traced_from{HLRQ_LIBM_POWL_ARM64_POWL_01, HLRQ_LIBM_POWL_ARM64_POWL_20}
 * - @llrid{LLRQ_LIBM_POWL_ARM64_POWL_35}: In the case of LLR 27, if @p j is at
 *   least @p{0x400d0000} (@p z is at least 16384), and either @p{((j -
 *   0x400d0000) | o.parts32.mswlo | o.parts32.lswhi | o.parts32.lswlo)} is not
 *   0 or @p{p_l + ovt} is greater than @p{z - p_h}, @p powl() shall return
 *   @p{s * huge * huge}.
 *   @traced_from{HLRQ_LIBM_POWL_ARM64_POWL_20}
 * - @llrid{LLRQ_LIBM_POWL_ARM64_POWL_36}: In the case of LLR 27, if @p j is
 *   less than @p{0x400d0000}, @p{j & 0x7fffffff} is at least @p{0x400d01b9}
 *   (@p z is at most -16494.25), and either @p{((j - 0xc00d01bc) |
 *   o.parts32.mswlo | o.parts32.lswhi | o.parts32.lswlo)} is not 0 or @p p_l is
 *   not greater than @p{z - p_h}, @p powl() shall return @p{s * tiny * tiny}.
 *   @traced_from{HLRQ_LIBM_POWL_ARM64_POWL_01}
 * - @llrid{LLRQ_LIBM_POWL_ARM64_POWL_37}: In the case of LLR 27, if the result
 *   was not returned by LLR 35 or 36, @p powl() shall then set @p i to @p{j &
 *   0x7fffffff} and @p n to 0.
 *   @traced_from{HLRQ_LIBM_POWL_ARM64_POWL_01, HLRQ_LIBM_POWL_ARM64_POWL_20}
 * - @llrid{LLRQ_LIBM_POWL_ARM64_POWL_38}: If and only if, in the case of LLR
 *   37, @p i is greater than @p{0x3ffe0000} (the magnitude of @p z greater than
 *   0.5), @p powl() shall then set @p n to the result of @p floorl() called
 *   once with @p{z + 0.5L}, @p t to @p n and @p p_h to @p{p_h - t}.
 *   @traced_from{HLRQ_LIBM_POWL_ARM64_POWL_01, HLRQ_LIBM_POWL_ARM64_POWL_20}
 * - @llrid{LLRQ_LIBM_POWL_ARM64_POWL_39}: In the case of LLR 37, @p powl()
 *   shall then, in this order, set @p t to @p{p_l + p_h}; set @p{o.value} to
 *   @p t; set @p{o.parts32.lswlo} to @p 0; set @p{o.parts32.lswhi} to
 *   @p{o.parts32.lswhi & 0xf8000000}; set @p t to @p{o.value}; set @p u to
 *   @p{t * lg2_h}; set @p v to @p{(p_l - (t - p_h)) * lg2 + t * lg2_l}; set
 *   @p z to @p{u + v}; set @p w to @p{v - (z - u)}; set @p t to @p{z * z}; set
 *   @p u to @p{PN[0] + t * (PN[1] + t * (PN[2] + t * (PN[3] + t * PN[4])))};
 *   set @p v to @p{PD[0] + t * (PD[1] + t * (PD[2] + t * (PD[3] + t)))}; set
 *   @p t1 to @p{z - t * u / v}; set @p r to @p{(z * t1) / (t1 - two) - (w + z *
 *   w)}; set @p z to @p{one - (r - z)}; set @p{o.value} to @p z; set @p j to
 *   @p{o.parts32.mswhi}; set @p j to @p{j + (int32_t)((uint32_t)n << 16)}.
 *   @traced_from{HLRQ_LIBM_POWL_ARM64_POWL_01, HLRQ_LIBM_POWL_ARM64_POWL_20}
 * - @llrid{LLRQ_LIBM_POWL_ARM64_POWL_40}: In the case of LLR 37, if @p{j >> 16}
 *   is not greater than 0 (a subnormal result), @p powl() shall then set @p z
 *   to the result of @p scalbnl() called once with @p z and @p n.
 *   @traced_from{HLRQ_LIBM_POWL_ARM64_POWL_01}
 * - @llrid{LLRQ_LIBM_POWL_ARM64_POWL_41}: In the case of LLR 37, if @p{j >> 16}
 *   is greater than 0, @p powl() shall then set @p{o.parts32.mswhi} to @p j and
 *   @p z to @p{o.value}.
 *   @traced_from{HLRQ_LIBM_POWL_ARM64_POWL_01, HLRQ_LIBM_POWL_ARM64_POWL_20}
 * - @llrid{LLRQ_LIBM_POWL_ARM64_POWL_42}: In the case of LLR 37, @p powl()
 *   shall then return @p{s * z}.
 *   @traced_from{HLRQ_LIBM_POWL_ARM64_POWL_01, HLRQ_LIBM_POWL_ARM64_POWL_20}
 * - @llrid{LLRQ_LIBM_POWL_ARM64_POWL_43}: If @p y is not 0, @p x is not 1, @p x
 *   is not -1 with @p y an infinity, and neither @p x nor @p y is a NaN, and
 *   @p{(q.parts32.mswlo | q.parts32.lswhi | q.parts32.lswlo)} is 0 (the lower
 *   96 bits of @p y are 0), @p iy is @p{0x7fff0000} (@p y is an infinity) and
 *   @p ix is at least @p{0x3fff0000} (the magnitude of @p x greater than 1),
 *   and @p hy is less than 0, @p powl() shall return @p zero.
 *   @traced_from{HLRQ_LIBM_POWL_ARM64_POWL_13, HLRQ_LIBM_POWL_ARM64_POWL_15,
 *     HLRQ_LIBM_POWL_ARM64_POWL_17, HLRQ_LIBM_POWL_ARM64_POWL_19}
 * - @llrid{LLRQ_LIBM_POWL_ARM64_POWL_44}: If @p y is not 0, @p x is not 1, @p x
 *   is not -1 with @p y an infinity, and neither @p x nor @p y is a NaN, and
 *   @p{(q.parts32.mswlo | q.parts32.lswhi | q.parts32.lswlo)} is 0 (the lower
 *   96 bits of @p y are 0), @p iy is @p{0x7fff0000} and @p ix is less than
 *   @p{0x3fff0000} (the magnitude of @p x less than 1), and @p hy is at least
 *   0, @p powl() shall return @p zero.
 *   @traced_from{HLRQ_LIBM_POWL_ARM64_POWL_08, HLRQ_LIBM_POWL_ARM64_POWL_10,
 *     HLRQ_LIBM_POWL_ARM64_POWL_12, HLRQ_LIBM_POWL_ARM64_POWL_14}
 *
 * @design
 * 1. Set @p{p.value} to @p x. @llrref{LLRQ_LIBM_POWL_ARM64_POWL_01}
 * 2. Set @p hx to @p{p.parts32.mswhi}. @llrref{LLRQ_LIBM_POWL_ARM64_POWL_01}
 * 3. Set @p ix to @p{hx & 0x7fffffff}. @llrref{LLRQ_LIBM_POWL_ARM64_POWL_01}
 * 4. Set @p{q.value} to @p y. @llrref{LLRQ_LIBM_POWL_ARM64_POWL_01}
 * 5. Set @p hy to @p{q.parts32.mswhi}. @llrref{LLRQ_LIBM_POWL_ARM64_POWL_01}
 * 6. Set @p iy to @p{hy & 0x7fffffff}. @llrref{LLRQ_LIBM_POWL_ARM64_POWL_01}
 * 7. If @p{(iy | q.parts32.mswlo | q.parts32.lswhi | q.parts32.lswlo)} is equal
 *    to @p 0: @llrref{LLRQ_LIBM_POWL_ARM64_POWL_02}
 *    1. Return @p one.
 * 8. If @p x is equal to @p one: @llrref{LLRQ_LIBM_POWL_ARM64_POWL_03}
 *    1. Return @p one.
 * 9. If @p x is equal to @p{-1.0L}, @p iy is equal to @p{0x7fff0000} and
 *    @p{(q.parts32.mswlo | q.parts32.lswhi | q.parts32.lswlo)} is equal to
 *    @p 0: @llrref{LLRQ_LIBM_POWL_ARM64_POWL_04}
 *    1. Return @p one.
 * 10. If @p ix is greater than @p{0x7fff0000}, or @p ix is equal to
 *     @p{0x7fff0000} and @p{(p.parts32.mswlo | p.parts32.lswhi |
 *     p.parts32.lswlo)} is not equal to @p 0, or @p iy is greater than
 *     @p{0x7fff0000}, or @p iy is equal to @p{0x7fff0000} and
 *     @p{(q.parts32.mswlo | q.parts32.lswhi | q.parts32.lswlo)} is not equal to
 *     @p 0: @llrref{LLRQ_LIBM_POWL_ARM64_POWL_05}
 *     1. Return @p{(x + 0.0L) + (y + 0)}.
 * 11. Set @p yisint to @p 0. @llrref{LLRQ_LIBM_POWL_ARM64_POWL_06}
 * 12. If @p hx is less than @p 0: @llrref{LLRQ_LIBM_POWL_ARM64_POWL_06},
 *     @llrref{LLRQ_LIBM_POWL_ARM64_POWL_07},
 *     @llrref{LLRQ_LIBM_POWL_ARM64_POWL_08},
 *     @llrref{LLRQ_LIBM_POWL_ARM64_POWL_09},
 *     @llrref{LLRQ_LIBM_POWL_ARM64_POWL_10}
 *     1. If @p iy is greater than or equal to @p{0x40700000}:
 *        @llrref{LLRQ_LIBM_POWL_ARM64_POWL_06}
 *        1. Set @p yisint to @p 2.
 *     2. Otherwise, if @p iy is greater than or equal to @p{0x3fff0000}:
 *        @llrref{LLRQ_LIBM_POWL_ARM64_POWL_07},
 *        @llrref{LLRQ_LIBM_POWL_ARM64_POWL_08},
 *        @llrref{LLRQ_LIBM_POWL_ARM64_POWL_09},
 *        @llrref{LLRQ_LIBM_POWL_ARM64_POWL_10}
 *        1. If @p floorl() called with the argument @p y returns @p y:
 *           @llrref{LLRQ_LIBM_POWL_ARM64_POWL_07},
 *           @llrref{LLRQ_LIBM_POWL_ARM64_POWL_08}
 *           1. Set @p z to @p{0.5 * y}. @llrref{LLRQ_LIBM_POWL_ARM64_POWL_08}
 *           2. If @p floorl() called with the argument @p z returns @p z:
 *              @llrref{LLRQ_LIBM_POWL_ARM64_POWL_08},
 *              @llrref{LLRQ_LIBM_POWL_ARM64_POWL_09}
 *              1. Set @p yisint to @p 2. @llrref{LLRQ_LIBM_POWL_ARM64_POWL_09}
 *           3. Otherwise: @llrref{LLRQ_LIBM_POWL_ARM64_POWL_10}
 *              1. Set @p yisint to @p 1.
 * 13. If @p{(q.parts32.mswlo | q.parts32.lswhi | q.parts32.lswlo)} is equal to
 *     @p 0: @llrref{LLRQ_LIBM_POWL_ARM64_POWL_11},
 *     @llrref{LLRQ_LIBM_POWL_ARM64_POWL_12},
 *     @llrref{LLRQ_LIBM_POWL_ARM64_POWL_13},
 *     @llrref{LLRQ_LIBM_POWL_ARM64_POWL_14},
 *     @llrref{LLRQ_LIBM_POWL_ARM64_POWL_15},
 *     @llrref{LLRQ_LIBM_POWL_ARM64_POWL_16},
 *     @llrref{LLRQ_LIBM_POWL_ARM64_POWL_43},
 *     @llrref{LLRQ_LIBM_POWL_ARM64_POWL_44}
 *     1. If @p iy is equal to @p{0x7fff0000}:
 *        @llrref{LLRQ_LIBM_POWL_ARM64_POWL_11},
 *        @llrref{LLRQ_LIBM_POWL_ARM64_POWL_12},
 *        @llrref{LLRQ_LIBM_POWL_ARM64_POWL_43},
 *        @llrref{LLRQ_LIBM_POWL_ARM64_POWL_44}
 *        1. If @p ix is greater than or equal to @p{0x3fff0000}:
 *           @llrref{LLRQ_LIBM_POWL_ARM64_POWL_11},
 *           @llrref{LLRQ_LIBM_POWL_ARM64_POWL_43}
 *           1. If @p hy is greater than or equal to @p 0:
 *              @llrref{LLRQ_LIBM_POWL_ARM64_POWL_11}
 *              1. Return @p y.
 *           2. Otherwise: @llrref{LLRQ_LIBM_POWL_ARM64_POWL_43}
 *              1. Return @p zero.
 *        2. Otherwise: @llrref{LLRQ_LIBM_POWL_ARM64_POWL_12},
 *           @llrref{LLRQ_LIBM_POWL_ARM64_POWL_44}
 *           1. If @p hy is less than @p 0:
 *              @llrref{LLRQ_LIBM_POWL_ARM64_POWL_12}
 *              1. Return @p{-y}.
 *           2. Otherwise: @llrref{LLRQ_LIBM_POWL_ARM64_POWL_44}
 *              1. Return @p zero.
 *     2. If @p iy is equal to @p{0x3fff0000}:
 *        @llrref{LLRQ_LIBM_POWL_ARM64_POWL_13},
 *        @llrref{LLRQ_LIBM_POWL_ARM64_POWL_14}
 *        1. If @p hy is less than @p 0: @llrref{LLRQ_LIBM_POWL_ARM64_POWL_13}
 *           1. Return @p{one / x}.
 *        2. Otherwise: @llrref{LLRQ_LIBM_POWL_ARM64_POWL_14}
 *           1. Return @p x.
 *     3. If @p hy is equal to @p{0x40000000}:
 *        @llrref{LLRQ_LIBM_POWL_ARM64_POWL_15}
 *        1. Return @p{x * x}.
 *     4. If @p hy is equal to @p{0x3ffe0000}:
 *        @llrref{LLRQ_LIBM_POWL_ARM64_POWL_16}
 *        1. If @p hx is greater than or equal to @p 0:
 *           1. Call @p sqrtl() with the argument @p x, and return its result.
 * 14. Call @p fabsl() with the argument @p x, and store the result in @p ax.
 *     @llrref{LLRQ_LIBM_POWL_ARM64_POWL_17}
 * 15. If @p{(p.parts32.mswlo | p.parts32.lswhi | p.parts32.lswlo)} is equal to
 *     @p 0: @llrref{LLRQ_LIBM_POWL_ARM64_POWL_18},
 *     @llrref{LLRQ_LIBM_POWL_ARM64_POWL_19},
 *     @llrref{LLRQ_LIBM_POWL_ARM64_POWL_20},
 *     @llrref{LLRQ_LIBM_POWL_ARM64_POWL_21}
 *     1. If @p ix is equal to @p{0x7fff0000}, @p 0 or @p{0x3fff0000}:
 *        1. Set @p z to @p ax. @llrref{LLRQ_LIBM_POWL_ARM64_POWL_18}
 *        2. If @p hy is less than @p 0: @llrref{LLRQ_LIBM_POWL_ARM64_POWL_18}
 *           1. Set @p z to @p{one / z}.
 *        3. If @p hx is less than @p 0: @llrref{LLRQ_LIBM_POWL_ARM64_POWL_19},
 *           @llrref{LLRQ_LIBM_POWL_ARM64_POWL_20}
 *           1. If @p{((ix - 0x3fff0000) | yisint)} is equal to @p 0:
 *              @llrref{LLRQ_LIBM_POWL_ARM64_POWL_19}
 *              1. Set @p z to @p{(z - z) / (z - z)}.
 *           2. Otherwise, if @p yisint is equal to @p 1:
 *              @llrref{LLRQ_LIBM_POWL_ARM64_POWL_20}
 *              1. Set @p z to @p{-z}.
 *        4. Return @p z. @llrref{LLRQ_LIBM_POWL_ARM64_POWL_21}
 * 16. If @p{((((uint32_t) hx >> 31) - 1) | yisint)} is equal to @p 0:
 *     @llrref{LLRQ_LIBM_POWL_ARM64_POWL_22}
 *     1. Return @p{(x - x) / (x - x)}.
 * 17. If @p iy is greater than @p{0x401d654b}:
 *     @llrref{LLRQ_LIBM_POWL_ARM64_POWL_23},
 *     @llrref{LLRQ_LIBM_POWL_ARM64_POWL_24},
 *     @llrref{LLRQ_LIBM_POWL_ARM64_POWL_25},
 *     @llrref{LLRQ_LIBM_POWL_ARM64_POWL_26}
 *     1. If @p iy is greater than @p{0x407d654b}:
 *        @llrref{LLRQ_LIBM_POWL_ARM64_POWL_23},
 *        @llrref{LLRQ_LIBM_POWL_ARM64_POWL_24}
 *        1. If @p ix is less than or equal to @p{0x3ffeffff}:
 *           @llrref{LLRQ_LIBM_POWL_ARM64_POWL_23}
 *           1. If @p hy is less than @p 0:
 *              1. Return @p{huge * huge}.
 *           2. Otherwise:
 *              1. Return @p{tiny * tiny}.
 *        2. Otherwise: @llrref{LLRQ_LIBM_POWL_ARM64_POWL_24}
 *           1. If @p hy is greater than @p 0:
 *              1. Return @p{huge * huge}.
 *           2. Otherwise:
 *              1. Return @p{tiny * tiny}.
 *     2. If @p ix is less than @p{0x3ffeffff}:
 *        @llrref{LLRQ_LIBM_POWL_ARM64_POWL_25}
 *        1. If @p hy is less than @p 0:
 *           1. Return @p{huge * huge}.
 *        2. Otherwise:
 *           1. Return @p{tiny * tiny}.
 *     3. If @p ix is greater than @p{0x3fff0000}:
 *        @llrref{LLRQ_LIBM_POWL_ARM64_POWL_26}
 *        1. If @p hy is greater than @p 0:
 *           1. Return @p{huge * huge}.
 *        2. Otherwise:
 *           1. Return @p{tiny * tiny}.
 * 18. Set @p n to @p 0. @llrref{LLRQ_LIBM_POWL_ARM64_POWL_27}
 * 19. If @p ix is less than @p{0x00010000}:
 *     @llrref{LLRQ_LIBM_POWL_ARM64_POWL_27}
 *     1. Set @p ax to @p{ax * two113}.
 *     2. Set @p n to @p{n - 113}.
 *     3. Set @p{o.value} to @p ax.
 *     4. Set @p ix to @p{o.parts32.mswhi}.
 * 20. Set @p n to @p{n + ((ix) >> 16) - 0x3fff}.
 *     @llrref{LLRQ_LIBM_POWL_ARM64_POWL_28}
 * 21. Set @p j to @p{ix & 0x0000ffff}. @llrref{LLRQ_LIBM_POWL_ARM64_POWL_28}
 * 22. Set @p ix to @p{j | 0x3fff0000}. @llrref{LLRQ_LIBM_POWL_ARM64_POWL_28}
 * 23. If @p j is less than or equal to @p{0x3988}:
 *     @llrref{LLRQ_LIBM_POWL_ARM64_POWL_29}
 *     1. Set @p k to @p 0.
 * 24. Otherwise, if @p j is less than @p{0xbb67}:
 *     @llrref{LLRQ_LIBM_POWL_ARM64_POWL_30}
 *     1. Set @p k to @p 1.
 * 25. Otherwise: @llrref{LLRQ_LIBM_POWL_ARM64_POWL_31}
 *     1. Set @p k to @p 0.
 *     2. Set @p n to @p{n + 1}.
 *     3. Set @p ix to @p{ix - 0x00010000}.
 * 26. Set @p{o.value} to @p ax. @llrref{LLRQ_LIBM_POWL_ARM64_POWL_32}
 * 27. Set @p{o.parts32.mswhi} to @p ix. @llrref{LLRQ_LIBM_POWL_ARM64_POWL_32}
 * 28. Set @p ax to @p{o.value}. @llrref{LLRQ_LIBM_POWL_ARM64_POWL_32}
 * 29. Set @p u to @p{ax - bp[k]}. @llrref{LLRQ_LIBM_POWL_ARM64_POWL_32}
 * 30. Set @p v to @p{one / (ax + bp[k])}. @llrref{LLRQ_LIBM_POWL_ARM64_POWL_32}
 * 31. Set @p s to @p{u * v}. @llrref{LLRQ_LIBM_POWL_ARM64_POWL_32}
 * 32. Set @p s_h to @p s. @llrref{LLRQ_LIBM_POWL_ARM64_POWL_32}
 * 33. Set @p{o.value} to @p s_h. @llrref{LLRQ_LIBM_POWL_ARM64_POWL_32}
 * 34. Set @p{o.parts32.lswlo} to @p 0. @llrref{LLRQ_LIBM_POWL_ARM64_POWL_32}
 * 35. Set @p{o.parts32.lswhi} to @p{o.parts32.lswhi & 0xf8000000}.
 *     @llrref{LLRQ_LIBM_POWL_ARM64_POWL_32}
 * 36. Set @p s_h to @p{o.value}. @llrref{LLRQ_LIBM_POWL_ARM64_POWL_32}
 * 37. Set @p t_h to @p{ax + bp[k]}. @llrref{LLRQ_LIBM_POWL_ARM64_POWL_32}
 * 38. Set @p{o.value} to @p t_h. @llrref{LLRQ_LIBM_POWL_ARM64_POWL_32}
 * 39. Set @p{o.parts32.lswlo} to @p 0. @llrref{LLRQ_LIBM_POWL_ARM64_POWL_32}
 * 40. Set @p{o.parts32.lswhi} to @p{o.parts32.lswhi & 0xf8000000}.
 *     @llrref{LLRQ_LIBM_POWL_ARM64_POWL_32}
 * 41. Set @p t_h to @p{o.value}. @llrref{LLRQ_LIBM_POWL_ARM64_POWL_32}
 * 42. Set @p t_l to @p{ax - (t_h - bp[k])}.
 *     @llrref{LLRQ_LIBM_POWL_ARM64_POWL_32}
 * 43. Set @p s_l to @p{v * ((u - s_h * t_h) - s_h * t_l)}.
 *     @llrref{LLRQ_LIBM_POWL_ARM64_POWL_32}
 * 44. Set @p s2 to @p{s * s}. @llrref{LLRQ_LIBM_POWL_ARM64_POWL_32}
 * 45. Set @p r to @p{s2 * s2 * (RT[0] + s2 * (RT[1] + s2 * (RT[2] + s2 *
 *     (RT[3] + s2 * (RT[4] + s2 * (RT[5] + s2 * (RT[6] + s2 * (RT[7] + s2 *
 *     (RT[8] + s2 * (RT[9] + s2 * (RT[10] + s2 * (RT[11] + s2 * (RT[12] + s2 *
 *     (RT[13] + s2 * (RT[14] + s2 * (RT[15] + s2 * (RT[16] + s2 *
 *     RT[17])))))))))))))))))}. @llrref{LLRQ_LIBM_POWL_ARM64_POWL_32}
 * 46. Set @p r to @p{r + s_l * (s_h + s)}.
 *     @llrref{LLRQ_LIBM_POWL_ARM64_POWL_32}
 * 47. Set @p s2 to @p{s_h * s_h}. @llrref{LLRQ_LIBM_POWL_ARM64_POWL_32}
 * 48. Set @p t_h to @p{3.0 + s2 + r}. @llrref{LLRQ_LIBM_POWL_ARM64_POWL_32}
 * 49. Set @p{o.value} to @p t_h. @llrref{LLRQ_LIBM_POWL_ARM64_POWL_32}
 * 50. Set @p{o.parts32.lswlo} to @p 0. @llrref{LLRQ_LIBM_POWL_ARM64_POWL_32}
 * 51. Set @p{o.parts32.lswhi} to @p{o.parts32.lswhi & 0xf8000000}.
 *     @llrref{LLRQ_LIBM_POWL_ARM64_POWL_32}
 * 52. Set @p t_h to @p{o.value}. @llrref{LLRQ_LIBM_POWL_ARM64_POWL_32}
 * 53. Set @p t_l to @p{r - ((t_h - 3.0) - s2)}.
 *     @llrref{LLRQ_LIBM_POWL_ARM64_POWL_32}
 * 54. Set @p u to @p{s_h * t_h}. @llrref{LLRQ_LIBM_POWL_ARM64_POWL_32}
 * 55. Set @p v to @p{s_l * t_h + t_l * s}.
 *     @llrref{LLRQ_LIBM_POWL_ARM64_POWL_32}
 * 56. Set @p p_h to @p{u + v}. @llrref{LLRQ_LIBM_POWL_ARM64_POWL_32}
 * 57. Set @p{o.value} to @p p_h. @llrref{LLRQ_LIBM_POWL_ARM64_POWL_32}
 * 58. Set @p{o.parts32.lswlo} to @p 0. @llrref{LLRQ_LIBM_POWL_ARM64_POWL_32}
 * 59. Set @p{o.parts32.lswhi} to @p{o.parts32.lswhi & 0xf8000000}.
 *     @llrref{LLRQ_LIBM_POWL_ARM64_POWL_32}
 * 60. Set @p p_h to @p{o.value}. @llrref{LLRQ_LIBM_POWL_ARM64_POWL_32}
 * 61. Set @p p_l to @p{v - (p_h - u)}. @llrref{LLRQ_LIBM_POWL_ARM64_POWL_32}
 * 62. Set @p z_h to @p{cp_h * p_h}. @llrref{LLRQ_LIBM_POWL_ARM64_POWL_32}
 * 63. Set @p z_l to @p{cp_l * p_h + p_l * cp + dp_l[k]}.
 *     @llrref{LLRQ_LIBM_POWL_ARM64_POWL_32}
 * 64. Set @p t to @p{(long double) n}. @llrref{LLRQ_LIBM_POWL_ARM64_POWL_32}
 * 65. Set @p t1 to @p{(((z_h + z_l) + dp_h[k]) + t)}.
 *     @llrref{LLRQ_LIBM_POWL_ARM64_POWL_32}
 * 66. Set @p{o.value} to @p t1. @llrref{LLRQ_LIBM_POWL_ARM64_POWL_32}
 * 67. Set @p{o.parts32.lswlo} to @p 0. @llrref{LLRQ_LIBM_POWL_ARM64_POWL_32}
 * 68. Set @p{o.parts32.lswhi} to @p{o.parts32.lswhi & 0xf8000000}.
 *     @llrref{LLRQ_LIBM_POWL_ARM64_POWL_32}
 * 69. Set @p t1 to @p{o.value}. @llrref{LLRQ_LIBM_POWL_ARM64_POWL_32}
 * 70. Set @p t2 to @p{z_l - (((t1 - t) - dp_h[k]) - z_h)}.
 *     @llrref{LLRQ_LIBM_POWL_ARM64_POWL_32}
 * 71. Set @p s to @p one. @llrref{LLRQ_LIBM_POWL_ARM64_POWL_33}
 * 72. If @p{((((uint32_t) hx >> 31) - 1) | (yisint - 1))} is equal to @p 0:
 *     @llrref{LLRQ_LIBM_POWL_ARM64_POWL_33}
 *     1. Set @p s to @p{-one}.
 * 73. Set @p yy1 to @p y. @llrref{LLRQ_LIBM_POWL_ARM64_POWL_34}
 * 74. Set @p{o.value} to @p yy1. @llrref{LLRQ_LIBM_POWL_ARM64_POWL_34}
 * 75. Set @p{o.parts32.lswlo} to @p 0. @llrref{LLRQ_LIBM_POWL_ARM64_POWL_34}
 * 76. Set @p{o.parts32.lswhi} to @p{o.parts32.lswhi & 0xf8000000}.
 *     @llrref{LLRQ_LIBM_POWL_ARM64_POWL_34}
 * 77. Set @p yy1 to @p{o.value}. @llrref{LLRQ_LIBM_POWL_ARM64_POWL_34}
 * 78. Set @p p_l to @p{(y - yy1) * t1 + y * t2}.
 *     @llrref{LLRQ_LIBM_POWL_ARM64_POWL_34}
 * 79. Set @p p_h to @p{yy1 * t1}. @llrref{LLRQ_LIBM_POWL_ARM64_POWL_34}
 * 80. Set @p z to @p{p_l + p_h}. @llrref{LLRQ_LIBM_POWL_ARM64_POWL_34}
 * 81. Set @p{o.value} to @p z. @llrref{LLRQ_LIBM_POWL_ARM64_POWL_34}
 * 82. Set @p j to @p{o.parts32.mswhi}. @llrref{LLRQ_LIBM_POWL_ARM64_POWL_34}
 * 83. If @p j is greater than or equal to @p{0x400d0000}:
 *     @llrref{LLRQ_LIBM_POWL_ARM64_POWL_35}
 *     1. If @p{((j - 0x400d0000) | o.parts32.mswlo | o.parts32.lswhi |
 *        o.parts32.lswlo)} is not equal to @p 0:
 *        1. Return @p{s * huge * huge}.
 *     2. Otherwise:
 *        1. If @p{p_l + ovt} is greater than @p{z - p_h}:
 *           1. Return @p{s * huge * huge}.
 * 84. Otherwise, if @p{j & 0x7fffffff} is greater than or equal to
 *     @p{0x400d01b9}: @llrref{LLRQ_LIBM_POWL_ARM64_POWL_36}
 *     1. If @p{((j - 0xc00d01bc) | o.parts32.mswlo | o.parts32.lswhi |
 *        o.parts32.lswlo)} is not equal to @p 0:
 *        1. Return @p{s * tiny * tiny}.
 *     2. Otherwise:
 *        1. If @p p_l is less than or equal to @p{z - p_h}:
 *           1. Return @p{s * tiny * tiny}.
 * 85. Set @p i to @p{j & 0x7fffffff}. @llrref{LLRQ_LIBM_POWL_ARM64_POWL_37}
 * 86. Set @p n to @p 0. @llrref{LLRQ_LIBM_POWL_ARM64_POWL_37}
 * 87. If @p i is greater than @p{0x3ffe0000}:
 *     @llrref{LLRQ_LIBM_POWL_ARM64_POWL_38}
 *     1. Call @p floorl() with the argument @p{z + 0.5L}, and store the result
 *        in @p n.
 *     2. Set @p t to @p n.
 *     3. Set @p p_h to @p{p_h - t}.
 * 88. Set @p t to @p{p_l + p_h}. @llrref{LLRQ_LIBM_POWL_ARM64_POWL_39}
 * 89. Set @p{o.value} to @p t. @llrref{LLRQ_LIBM_POWL_ARM64_POWL_39}
 * 90. Set @p{o.parts32.lswlo} to @p 0. @llrref{LLRQ_LIBM_POWL_ARM64_POWL_39}
 * 91. Set @p{o.parts32.lswhi} to @p{o.parts32.lswhi & 0xf8000000}.
 *     @llrref{LLRQ_LIBM_POWL_ARM64_POWL_39}
 * 92. Set @p t to @p{o.value}. @llrref{LLRQ_LIBM_POWL_ARM64_POWL_39}
 * 93. Set @p u to @p{t * lg2_h}. @llrref{LLRQ_LIBM_POWL_ARM64_POWL_39}
 * 94. Set @p v to @p{(p_l - (t - p_h)) * lg2 + t * lg2_l}.
 *     @llrref{LLRQ_LIBM_POWL_ARM64_POWL_39}
 * 95. Set @p z to @p{u + v}. @llrref{LLRQ_LIBM_POWL_ARM64_POWL_39}
 * 96. Set @p w to @p{v - (z - u)}. @llrref{LLRQ_LIBM_POWL_ARM64_POWL_39}
 * 97. Set @p t to @p{z * z}. @llrref{LLRQ_LIBM_POWL_ARM64_POWL_39}
 * 98. Set @p u to @p{PN[0] + t * (PN[1] + t * (PN[2] + t * (PN[3] + t *
 *     PN[4])))}. @llrref{LLRQ_LIBM_POWL_ARM64_POWL_39}
 * 99. Set @p v to @p{PD[0] + t * (PD[1] + t * (PD[2] + t * (PD[3] + t)))}.
 *     @llrref{LLRQ_LIBM_POWL_ARM64_POWL_39}
 * 100. Set @p t1 to @p{z - t * u / v}. @llrref{LLRQ_LIBM_POWL_ARM64_POWL_39}
 * 101. Set @p r to @p{(z * t1) / (t1 - two) - (w + z * w)}.
 *      @llrref{LLRQ_LIBM_POWL_ARM64_POWL_39}
 * 102. Set @p z to @p{one - (r - z)}. @llrref{LLRQ_LIBM_POWL_ARM64_POWL_39}
 * 103. Set @p{o.value} to @p z. @llrref{LLRQ_LIBM_POWL_ARM64_POWL_39}
 * 104. Set @p j to @p{o.parts32.mswhi}. @llrref{LLRQ_LIBM_POWL_ARM64_POWL_39}
 * 105. Set @p j to @p{j + (int32_t)((uint32_t)n << 16)}.
 *      @llrref{LLRQ_LIBM_POWL_ARM64_POWL_39}
 * 106. If @p{j >> 16} is less than or equal to @p 0:
 *      @llrref{LLRQ_LIBM_POWL_ARM64_POWL_40}
 *      1. Call @p scalbnl() with the arguments @p z and @p n, and store the
 *         result in @p z.
 * 107. Otherwise: @llrref{LLRQ_LIBM_POWL_ARM64_POWL_41}
 *      1. Set @p{o.parts32.mswhi} to @p j.
 *      2. Set @p z to @p{o.value}.
 * 108. Return @p{s * z}. @llrref{LLRQ_LIBM_POWL_ARM64_POWL_42}
 *
 * @calls
 * - floorl()
 * - sqrtl()
 * - fabsl()
 * - scalbnl()
 */
long double
powl(long double x, long double y)
{
  long double z, ax, z_h, z_l, p_h, p_l;
  long double yy1, t1, t2, r, s, t, u, v, w;
  long double s2, s_h, s_l, t_h, t_l;
  int32_t i, j, k, yisint, n;
  uint32_t ix, iy;
  int32_t hx, hy;
  ieee_quad_shape_type o, p, q;

  p.value = x;
  hx = p.parts32.mswhi;
  ix = hx & 0x7fffffff;

  q.value = y;
  hy = q.parts32.mswhi;
  iy = hy & 0x7fffffff;

  /* y==zero: x**0 = 1 */
  if ((iy | q.parts32.mswlo | q.parts32.lswhi | q.parts32.lswlo) == 0)
    {
      return one;
    }

  /* 1.0**y = 1; -1.0**+-Inf = 1 */
  if (x == one)
    {
      return one;
    }
  if (x == -1.0L && iy == 0x7fff0000
      && (q.parts32.mswlo | q.parts32.lswhi | q.parts32.lswlo) == 0)
    {
      return one;
    }

  /* +-NaN return x+y */
  if ((ix > 0x7fff0000)
      || ((ix == 0x7fff0000)
	  && ((p.parts32.mswlo | p.parts32.lswhi | p.parts32.lswlo) != 0))
      || (iy > 0x7fff0000)
      || ((iy == 0x7fff0000)
	  && ((q.parts32.mswlo | q.parts32.lswhi | q.parts32.lswlo) != 0)))
    {
      return (x + 0.0L) + (y + 0);
    }

  /* determine if y is an odd int when x < 0
   * yisint = 0       ... y is not an integer
   * yisint = 1       ... y is an odd int
   * yisint = 2       ... y is an even int
   */
  yisint = 0;
  if (hx < 0)
    {
      if (iy >= 0x40700000)	/* 2^113 */
	{
	  yisint = 2;		/* even integer y */
	}
      else if (iy >= 0x3fff0000)	/* 1.0 */
	{
	  if (floorl (y) == y)
	    {
	      z = 0.5 * y;
	      if (floorl (z) == z)
		{
		  yisint = 2;
		}
	      else
		{
		  yisint = 1;
		}
	    }
	}
    }

  /* special value of y */
  if ((q.parts32.mswlo | q.parts32.lswhi | q.parts32.lswlo) == 0)
    {
      if (iy == 0x7fff0000)	/* y is +-inf */
	{
	  if (ix >= 0x3fff0000)	/* (|x|>1)**+-inf = inf,0 */
	    {
	      if (hy >= 0) {
		  return y;
	      } else {
		  return zero;
	      }
	    }
	  else			/* (|x|<1)**-,+inf = inf,0 */
	    {
	      if (hy < 0) {
		  return -y;
	      } else {
		  return zero;
	      }
	    }
	}
      if (iy == 0x3fff0000)
	{			/* y is  +-1 */
	  if (hy < 0)
	    {
	      return one / x;
	    }
	  else
	    {
	      return x;
	    }
	}
      if (hy == 0x40000000)
	{
	  return x * x;		/* y is  2 */
	}
      if (hy == 0x3ffe0000)
	{			/* y is  0.5 */
	  if (hx >= 0)		/* x >= +0 */
	    {
	      return sqrtl (x);
	    }
	}
    }

  ax = fabsl (x);
  /* special value of x */
  if ((p.parts32.mswlo | p.parts32.lswhi | p.parts32.lswlo) == 0)
    {
      if (ix == 0x7fff0000 || ix == 0 || ix == 0x3fff0000)
	{
	  z = ax;		/*x is +-0,+-inf,+-1 */
	  if (hy < 0)
	    {
	      z = one / z;	/* z = (1/|x|) */
	    }
	  if (hx < 0)
	    {
	      if (((ix - 0x3fff0000) | yisint) == 0)
		{
		  z = (z - z) / (z - z);	/* (-1)**non-int is NaN */
		}
	      else if (yisint == 1)
		{
		  z = -z;		/* (x<0)**odd = -(|x|**odd) */
		}
	    }
	  return z;
	}
    }

  /* (x<0)**(non-int) is NaN */
  if (((((uint32_t) hx >> 31) - 1) | yisint) == 0)
    {
      return (x - x) / (x - x);
    }

  /* |y| is huge.
     2^-16495 = 1/2 of smallest representable value.
     If (1 - 1/131072)^y underflows, y > 1.4986e9 */
  if (iy > 0x401d654b)
    {
      /* if (1 - 2^-113)^y underflows, y > 1.1873e38 */
      if (iy > 0x407d654b)
	{
	  if (ix <= 0x3ffeffff)
	    {
	      if (hy < 0)
		{
		  return huge * huge;
		}
	      else
		{
		  return tiny * tiny;
		}
	    }
	  else
	    {
	      if (hy > 0)
		{
		  return huge * huge;
		}
	      else
		{
		  return tiny * tiny;
		}
	    }
	}
      /* over/underflow if x is not close to one */
      if (ix < 0x3ffeffff)
	{
	  if (hy < 0)
	    {
	      return huge * huge;
	    }
	  else
	    {
	      return tiny * tiny;
	    }
	}
      if (ix > 0x3fff0000)
	{
	  if (hy > 0)
	    {
	      return huge * huge;
	    }
	  else
	    {
	      return tiny * tiny;
	    }
	}
    }

  n = 0;
  /* take care subnormal number */
  if (ix < 0x00010000)
    {
      ax *= two113;
      n -= 113;
      o.value = ax;
      ix = o.parts32.mswhi;
    }
  n += ((ix) >> 16) - 0x3fff;
  j = ix & 0x0000ffff;
  /* determine interval */
  ix = j | 0x3fff0000;		/* normalize ix */
  if (j <= 0x3988)
    {
      k = 0;			/* |x|<sqrt(3/2) */
    }
  else if (j < 0xbb67)
    {
      k = 1;			/* |x|<sqrt(3)   */
    }
  else
    {
      k = 0;
      n += 1;
      ix -= 0x00010000;
    }

  o.value = ax;
  o.parts32.mswhi = ix;
  ax = o.value;

  /* compute s = s_h+s_l = (x-1)/(x+1) or (x-1.5)/(x+1.5) */
  u = ax - bp[k];		/* bp[0]=1.0, bp[1]=1.5 */
  v = one / (ax + bp[k]);
  s = u * v;
  s_h = s;

  o.value = s_h;
  o.parts32.lswlo = 0;
  o.parts32.lswhi &= 0xf8000000;
  s_h = o.value;
  /* t_h=ax+bp[k] High */
  t_h = ax + bp[k];
  o.value = t_h;
  o.parts32.lswlo = 0;
  o.parts32.lswhi &= 0xf8000000;
  t_h = o.value;
  t_l = ax - (t_h - bp[k]);
  s_l = v * ((u - s_h * t_h) - s_h * t_l);
  /* compute log(ax) */
  s2 = s * s;
  r = s2 * s2 * (RT[0] + s2 * (RT[1] + s2 * (RT[2] + s2 * (RT[3] + s2 *
      (RT[4] + s2 * (RT[5] + s2 * (RT[6] + s2 * (RT[7] + s2 * (RT[8] + s2 *
      (RT[9] + s2 * (RT[10] + s2 * (RT[11] + s2 * (RT[12] + s2 * (RT[13] + s2 *
      (RT[14] + s2 * (RT[15] + s2 * (RT[16] + s2 * RT[17])))))))))))))))));
  r += s_l * (s_h + s);
  s2 = s_h * s_h;
  t_h = 3.0 + s2 + r;
  o.value = t_h;
  o.parts32.lswlo = 0;
  o.parts32.lswhi &= 0xf8000000;
  t_h = o.value;
  t_l = r - ((t_h - 3.0) - s2);
  /* u+v = s*(1+...) */
  u = s_h * t_h;
  v = s_l * t_h + t_l * s;
  /* 2/(3log2)*(s+...) */
  p_h = u + v;
  o.value = p_h;
  o.parts32.lswlo = 0;
  o.parts32.lswhi &= 0xf8000000;
  p_h = o.value;
  p_l = v - (p_h - u);
  z_h = cp_h * p_h;		/* cp_h+cp_l = 2/(3*log2) */
  z_l = cp_l * p_h + p_l * cp + dp_l[k];
  /* log2(ax) = (s+..)*2/(3*log2) = n + dp_h + z_h + z_l */
  t = (long double) n;
  t1 = (((z_h + z_l) + dp_h[k]) + t);
  o.value = t1;
  o.parts32.lswlo = 0;
  o.parts32.lswhi &= 0xf8000000;
  t1 = o.value;
  t2 = z_l - (((t1 - t) - dp_h[k]) - z_h);

  /* s (sign of result -ve**odd) = -1 else = 1 */
  s = one;
  if (((((uint32_t) hx >> 31) - 1) | (yisint - 1)) == 0)
    {
      s = -one;			/* (-ve)**(odd int) */
    }

  /* split up y into yy1+y2 and compute (yy1+y2)*(t1+t2) */
  yy1 = y;
  o.value = yy1;
  o.parts32.lswlo = 0;
  o.parts32.lswhi &= 0xf8000000;
  yy1 = o.value;
  p_l = (y - yy1) * t1 + y * t2;
  p_h = yy1 * t1;
  z = p_l + p_h;
  o.value = z;
  j = o.parts32.mswhi;
  if (j >= 0x400d0000) /* z >= 16384 */
    {
      /* if z > 16384 */
      if (((j - 0x400d0000) | o.parts32.mswlo | o.parts32.lswhi |
	o.parts32.lswlo) != 0)
	{
	  return s * huge * huge;	/* overflow */
	}
      else
	{
	  if (p_l + ovt > z - p_h)
	    {
	      return s * huge * huge;	/* overflow */
	    }
	}
    }
  else if ((j & 0x7fffffff) >= 0x400d01b9)	/* z <= -16495 */
    {
      /* z < -16495 */
      if (((j - 0xc00d01bc) | o.parts32.mswlo | o.parts32.lswhi |
	o.parts32.lswlo)
	  != 0)
	{
	  return s * tiny * tiny;	/* underflow */
	}
      else
	{
	  if (p_l <= z - p_h)
	    {
	      return s * tiny * tiny;	/* underflow */
	    }
	}
    }
  /* compute 2**(p_h+p_l) */
  i = j & 0x7fffffff;
  n = 0;
  if (i > 0x3ffe0000)
    {				/* if |z| > 0.5, set n = [z+0.5] */
      n = floorl (z + 0.5L);
      t = n;
      p_h -= t;
    }
  t = p_l + p_h;
  o.value = t;
  o.parts32.lswlo = 0;
  o.parts32.lswhi &= 0xf8000000;
  t = o.value;
  u = t * lg2_h;
  v = (p_l - (t - p_h)) * lg2 + t * lg2_l;
  z = u + v;
  w = v - (z - u);
  /*  exp(z) */
  t = z * z;
  u = PN[0] + t * (PN[1] + t * (PN[2] + t * (PN[3] + t * PN[4])));
  v = PD[0] + t * (PD[1] + t * (PD[2] + t * (PD[3] + t)));
  t1 = z - t * u / v;
  r = (z * t1) / (t1 - two) - (w + z * w);
  z = one - (r - z);
  o.value = z;
  j = o.parts32.mswhi;
  j += (int32_t)((uint32_t)n << 16);
  if ((j >> 16) <= 0)
    {
      z = scalbnl (z, n);	/* subnormal output */
    }
  else
    {
      o.parts32.mswhi = j;
      z = o.value;
    }
  return s * z;
}
