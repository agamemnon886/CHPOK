/*
 *                               POK header
 * 
 * The following file is a part of the POK project. Any modification should
 * made according to the POK licence. You CANNOT use this file or a part of
 * this file is this part of a file for your own project
 *
 * For more information on the POK licence, please see our LICENCE FILE
 *
 * Please follow the coding guidelines described in doc/CODING_GUIDELINES
 *
 *                                      Copyright (c) 2007-2009 POK team 
 *
 * Created by julien on Fri Jan 30 14:41:34 2009 
 *
 * Copyright (C) 2026 Kirill Brazhnikov <agamemnon886@gmail.com>
 * Modified by Kirill Brazhnikov, 2026-11-09: Doxygen headers for the file
 * and its functions.
 * Modified by Kirill Brazhnikov, 2026-11-14: The function headers no longer
 * have a step for the declaration of a local variable; the @locals table
 * describes it, and an initialized one is set in a step.
 * Modified by Kirill Brazhnikov, 2026-12-05: the Doxygen comments are written
 * with the commands of misc/docs/Doxyfile.common (README.md, "Commands"):
 * code as @p, the tables as @table and @row (@params_macro and @d for
 * macros), the trace lists as @traced_from and @traces_to, the names in
 * @funcname, @typename, @macroname and @calls without backticks.
 * Modified by Kirill Brazhnikov, 2026-12-06: <math.h> replaces <libm.h>; the
 * code is no longer under POK_NEEDS_LIBMATH, which is always defined (the
 * library is always built).
 * Modified by Kirill Brazhnikov, 2026-12-17: __ieee754_powf() shifts the
 * exponent n as an unsigned number, (int32_t)((uint32_t)n<<23): it may be
 * negative, and a left shift of a negative number is undefined behaviour (the
 * sanitizer stopped there). Ported from FreeBSD's lib/msun/src/e_powf.c (main,
 * 2813ca7d2514): 1 raised to any power is 1, -1 raised to an infinity is 1
 * (both gave a NaN), the sign of the result of a negative x and an odd integer
 * y is applied also to an overflow or underflow of a huge y, and the constants
 * cp_h and cp_l and the masks of t_h and t are FreeBSD's; its nan_mix() is x+y,
 * and j is compared with 0xc3160000 as an unsigned number, as before; its
 * Doxygen header and its high and low level requirements are written anew.
 * Modified by Kirill Brazhnikov, 2026-12-24: one space on each side of the
 * binary operators, also in the code that the comments quote; the bodies of if,
 * else and loops are in braces; if and else instead of the conditional
 * operator.
 * Modified by Kirill Brazhnikov, 2026-12-27: the comments use the present names
 * of the libraries.
 * The modifications are distributed under the POK licence
 * (BSD-2-Clause, see POK-LICENSE).
 */

/* e_powf.c -- float version of e_pow.c.
 * Conversion to float by Ian Lance Taylor, Cygnus Support, ian@cygnus.com.
 */

/*
 * ====================================================
 * Copyright (C) 1993 by Sun Microsystems, Inc. All rights reserved.
 *
 * Developed at SunPro, a Sun Microsystems, Inc. business.
 * Permission to use, copy, modify, and distribute this
 * software is freely granted, provided that this notice
 * is preserved.
 * ====================================================
 */

/**
 * @file
 * @p{__ieee754_powf()} of libm (fdlibm, from Sun Microsystems).
 */

#include <math.h>
#include "math_private.h"

static const float
bp[] = {1.0, 1.5,},
dp_h[] = { 0.0, 5.84960938e-01,}, /* 0x3f15c000 */
dp_l[] = { 0.0, 1.56322085e-06,}, /* 0x35d1cfdc */
zero = 0.0,
half = 0.5,
qrtr = 0.25,
thrd = 3.33333343e-01, /* 0x3eaaaaab */
one = 1.0,
two = 2.0,
two24 = 16777216.0,	/* 0x4b800000 */
huge = 1.0e30,
tiny = 1.0e-30,
	/* poly coefs for (3/2)*(log(x)-2s-2/3*s**3 */
L1 = 6.0000002384e-01, /* 0x3f19999a */
L2 = 4.2857143283e-01, /* 0x3edb6db7 */
L3 = 3.3333334327e-01, /* 0x3eaaaaab */
L4 = 2.7272811532e-01, /* 0x3e8ba305 */
L5 = 2.3066075146e-01, /* 0x3e6c3255 */
L6 = 2.0697501302e-01, /* 0x3e53f142 */
P1 = 1.6666667163e-01, /* 0x3e2aaaab */
P2 = -2.7777778450e-03, /* 0xbb360b61 */
P3 = 6.6137559770e-05, /* 0x388ab355 */
P4 = -1.6533901999e-06, /* 0xb5ddea0e */
P5 = 4.1381369442e-08, /* 0x3331bb4c */
lg2 = 6.9314718246e-01, /* 0x3f317218 */
lg2_h = 6.93145752e-01, /* 0x3f317200 */
lg2_l = 1.42860654e-06, /* 0x35bfbe8c */
ovt = 4.2995665694e-08, /* -(128-log2(ovfl+.5ulp)) */
cp = 9.6179670095e-01, /* 0x3f76384f =2/(3ln2) */
cp_h = 9.6191406250e-01, /* 0x3f764000 =12b cp */
cp_l = -1.1736857402e-04, /* 0xb8f623c6 =tail of cp_h */
ivln2 = 1.4426950216e+00, /* 0x3fb8aa3b =1/ln2 */
ivln2_h = 1.4426879883e+00, /* 0x3fb8aa00 =16b 1/ln2*/
ivln2_l = 7.0526075433e-06; /* 0x36eca570 =1/ln2 tail*/

/**
 * @funcname __ieee754_powf
 *
 * @description
 * Computes x raised to the power y, in float: the IEEE 754 core of powf().
 *
 * @params
 * @table
 * @row{x, float, [in] The argument.}
 * @row{y, float, [in] The second argument.}
 * @endtable
 *
 * @return The result.
 *
 * @globals
 * @table
 * @row{bp, const float[2], A constant of the algorithm}
 * @row{cp, const float, A constant of the algorithm}
 * @row{cp_h, const float, A constant of the algorithm}
 * @row{cp_l, const float, A constant of the algorithm}
 * @row{dp_h, const float[2], A constant of the algorithm}
 * @row{dp_l, const float[2], A constant of the algorithm}
 * @row{half, const float, 0.5}
 * @row{huge, const float, A constant of the algorithm}
 * @row{ivln2, const float, A constant of the algorithm}
 * @row{ivln2_h, const float, A constant of the algorithm}
 * @row{ivln2_l, const float, A constant of the algorithm}
 * @row{L1, const float, A constant of the algorithm}
 * @row{L2, const float, A constant of the algorithm}
 * @row{L3, const float, A constant of the algorithm}
 * @row{L4, const float, A constant of the algorithm}
 * @row{L5, const float, A constant of the algorithm}
 * @row{L6, const float, A constant of the algorithm}
 * @row{lg2, const float, A constant of the algorithm}
 * @row{lg2_h, const float, A constant of the algorithm}
 * @row{lg2_l, const float, A constant of the algorithm}
 * @row{one, const float, A constant of the algorithm}
 * @row{ovt, const float, A constant of the algorithm}
 * @row{P1, const float, A constant of the algorithm}
 * @row{P2, const float, A constant of the algorithm}
 * @row{P3, const float, A constant of the algorithm}
 * @row{P4, const float, A constant of the algorithm}
 * @row{P5, const float, A constant of the algorithm}
 * @row{qrtr, const float, 0.25}
 * @row{thrd, const float, 1/3, rounded to a float}
 * @row{tiny, const float, A constant of the algorithm}
 * @row{two, const float, A constant of the algorithm}
 * @row{two24, const float, A constant of the algorithm}
 * @row{zero, const float, A constant of the algorithm}
 * @endtable
 *
 * @locals
 * @table
 * @row{ax, float, The magnitude of x, then its fraction}
 * @row{hx, int32_t, The bits of x}
 * @row{hy, int32_t, The bits of y}
 * @row{i, int32_t, The bits of z without the sign bit}
 * @row{is, int32_t, The bits of a number whose low bits are cleared}
 * @row{ix, int32_t, The bits of x without the sign bit, then of ax}
 * @row{iy, int32_t, The bits of y without the sign bit}
 * @row{j, int32_t, The bits of z}
 * @row{k, int32_t, A temporary of the computation}
 * @row{n, int32_t, A temporary of the computation}
 * @row{p_h, float, A temporary of the computation}
 * @row{p_l, float, A temporary of the computation}
 * @row{r, float, A temporary of the computation}
 * @row{s, float, A temporary of the computation}
 * @row{s2, float, A temporary of the computation}
 * @row{s_h, float, A temporary of the computation}
 * @row{s_l, float, A temporary of the computation}
 * @row{sn, float, The sign of the result, 1 or -1}
 * @row{t, float, A temporary of the computation}
 * @row{t1, float, A temporary of the computation}
 * @row{t2, float, A temporary of the computation}
 * @row{t_h, float, A temporary of the computation}
 * @row{t_l, float, A temporary of the computation}
 * @row{u, float, A temporary of the computation}
 * @row{v, float, A temporary of the computation}
 * @row{w, float, A temporary of the computation}
 * @row{yisint, int32_t, 0 if y is not an integer, 1 if it is odd, 2 if it is
 *   even}
 * @row{yy1, float, The high part of y}
 * @row{z, float, A temporary of the computation}
 * @row{z_h, float, A temporary of the computation}
 * @row{z_l, float, A temporary of the computation}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBM_E_POWF___IEEE754_POWF_01}: If @p x and @p y are finite,
 *   @p x is positive, or negative with @p y an integer, and the magnitude of
 *   @p x raised to the power @p y is not greater than the largest finite float,
 *   @p{__ieee754_powf()} shall return @p x raised to the power @p y within 2
 *   ulp of the exact value when the rounding direction is to nearest.
 *   @traced_from{SRQ_LIBM_POW_004, SRQ_LIBM_GEN_007}
 *   @traces_to{LLRQ_LIBM_E_POWF___IEEE754_POWF_04,
 *     LLRQ_LIBM_E_POWF___IEEE754_POWF_05, LLRQ_LIBM_E_POWF___IEEE754_POWF_06,
 *     LLRQ_LIBM_E_POWF___IEEE754_POWF_10, LLRQ_LIBM_E_POWF___IEEE754_POWF_11,
 *     LLRQ_LIBM_E_POWF___IEEE754_POWF_12, LLRQ_LIBM_E_POWF___IEEE754_POWF_13,
 *     LLRQ_LIBM_E_POWF___IEEE754_POWF_14, LLRQ_LIBM_E_POWF___IEEE754_POWF_16,
 *     LLRQ_LIBM_E_POWF___IEEE754_POWF_17, LLRQ_LIBM_E_POWF___IEEE754_POWF_20,
 *     LLRQ_LIBM_E_POWF___IEEE754_POWF_21, LLRQ_LIBM_E_POWF___IEEE754_POWF_22,
 *     LLRQ_LIBM_E_POWF___IEEE754_POWF_23, LLRQ_LIBM_E_POWF___IEEE754_POWF_24,
 *     LLRQ_LIBM_E_POWF___IEEE754_POWF_25, LLRQ_LIBM_E_POWF___IEEE754_POWF_26,
 *     LLRQ_LIBM_E_POWF___IEEE754_POWF_27, LLRQ_LIBM_E_POWF___IEEE754_POWF_28,
 *     LLRQ_LIBM_E_POWF___IEEE754_POWF_29, LLRQ_LIBM_E_POWF___IEEE754_POWF_30,
 *     LLRQ_LIBM_E_POWF___IEEE754_POWF_33, LLRQ_LIBM_E_POWF___IEEE754_POWF_34,
 *     LLRQ_LIBM_E_POWF___IEEE754_POWF_35, LLRQ_LIBM_E_POWF___IEEE754_POWF_36,
 *     LLRQ_LIBM_E_POWF___IEEE754_POWF_37, LLRQ_LIBM_E_POWF___IEEE754_POWF_38,
 *     LLRQ_LIBM_E_POWF___IEEE754_POWF_39, LLRQ_LIBM_E_POWF___IEEE754_POWF_42,
 *     LLRQ_LIBM_E_POWF___IEEE754_POWF_43}
 * - @hlrid{HLRQ_LIBM_E_POWF___IEEE754_POWF_02}: If @p y is +0 or -0,
 *   @p{__ieee754_powf()} shall return 1, also if @p x is a NaN.
 *   @traced_from{SRQ_LIBM_POW_004}
 *   @traces_to{LLRQ_LIBM_E_POWF___IEEE754_POWF_01}
 * - @hlrid{HLRQ_LIBM_E_POWF___IEEE754_POWF_03}: If @p x is +1,
 *   @p{__ieee754_powf()} shall return 1, also if @p y is a NaN.
 *   @traced_from{SRQ_LIBM_POW_004}
 *   @traces_to{LLRQ_LIBM_E_POWF___IEEE754_POWF_02}
 * - @hlrid{HLRQ_LIBM_E_POWF___IEEE754_POWF_04}: If @p x or @p y is a NaN, @p x
 *   is not +1 and @p y is not zero, @p{__ieee754_powf()} shall return a NaN.
 *   @traced_from{SRQ_LIBM_POW_004}
 *   @traces_to{LLRQ_LIBM_E_POWF___IEEE754_POWF_03}
 * - @hlrid{HLRQ_LIBM_E_POWF___IEEE754_POWF_05}: If @p x is finite and negative
 *   and @p y is finite and not an integer, @p{__ieee754_powf()} shall return a
 *   NaN and raise @p{FE_INVALID}.
 *   @traced_from{SRQ_LIBM_POW_004}
 *   @traces_to{LLRQ_LIBM_E_POWF___IEEE754_POWF_04,
 *     LLRQ_LIBM_E_POWF___IEEE754_POWF_05, LLRQ_LIBM_E_POWF___IEEE754_POWF_06,
 *     LLRQ_LIBM_E_POWF___IEEE754_POWF_15, LLRQ_LIBM_E_POWF___IEEE754_POWF_19}
 * - @hlrid{HLRQ_LIBM_E_POWF___IEEE754_POWF_06}: If @p x is +0 or -0 and @p y is
 *   a negative odd integer, @p{__ieee754_powf()} shall return @p{HUGE_VALF}
 *   with the sign of @p x and raise @p{FE_DIVBYZERO}.
 *   @traced_from{SRQ_LIBM_POW_004}
 *   @traces_to{LLRQ_LIBM_E_POWF___IEEE754_POWF_04,
 *     LLRQ_LIBM_E_POWF___IEEE754_POWF_05, LLRQ_LIBM_E_POWF___IEEE754_POWF_10,
 *     LLRQ_LIBM_E_POWF___IEEE754_POWF_14, LLRQ_LIBM_E_POWF___IEEE754_POWF_16,
 *     LLRQ_LIBM_E_POWF___IEEE754_POWF_18}
 * - @hlrid{HLRQ_LIBM_E_POWF___IEEE754_POWF_07}: If @p x is +0 or -0 and @p y is
 *   finite, negative and not an odd integer, @p{__ieee754_powf()} shall return
 *   @p{HUGE_VALF} and raise @p{FE_DIVBYZERO}.
 *   @traced_from{SRQ_LIBM_POW_004}
 *   @traces_to{LLRQ_LIBM_E_POWF___IEEE754_POWF_04,
 *     LLRQ_LIBM_E_POWF___IEEE754_POWF_05, LLRQ_LIBM_E_POWF___IEEE754_POWF_06,
 *     LLRQ_LIBM_E_POWF___IEEE754_POWF_14, LLRQ_LIBM_E_POWF___IEEE754_POWF_17,
 *     LLRQ_LIBM_E_POWF___IEEE754_POWF_18}
 * - @hlrid{HLRQ_LIBM_E_POWF___IEEE754_POWF_08}: If @p x is +0 or -0 and @p y is
 *   -infinity, @p{__ieee754_powf()} shall return +infinity.
 *   @traced_from{SRQ_LIBM_POW_004}
 *   @traces_to{LLRQ_LIBM_E_POWF___IEEE754_POWF_09,
 *     LLRQ_LIBM_E_POWF___IEEE754_POWF_41}
 * - @hlrid{HLRQ_LIBM_E_POWF___IEEE754_POWF_09}: If @p x is +0 or -0 and @p y is
 *   a positive odd integer, @p{__ieee754_powf()} shall return @p x.
 *   @traced_from{SRQ_LIBM_POW_004}
 *   @traces_to{LLRQ_LIBM_E_POWF___IEEE754_POWF_05,
 *     LLRQ_LIBM_E_POWF___IEEE754_POWF_11, LLRQ_LIBM_E_POWF___IEEE754_POWF_14,
 *     LLRQ_LIBM_E_POWF___IEEE754_POWF_16, LLRQ_LIBM_E_POWF___IEEE754_POWF_18}
 * - @hlrid{HLRQ_LIBM_E_POWF___IEEE754_POWF_10}: If @p x is +0 or -0 and @p y is
 *   positive and not an odd integer, +infinity included, @p{__ieee754_powf()}
 *   shall return +0.
 *   @traced_from{SRQ_LIBM_POW_004}
 *   @traces_to{LLRQ_LIBM_E_POWF___IEEE754_POWF_05,
 *     LLRQ_LIBM_E_POWF___IEEE754_POWF_06, LLRQ_LIBM_E_POWF___IEEE754_POWF_09,
 *     LLRQ_LIBM_E_POWF___IEEE754_POWF_12, LLRQ_LIBM_E_POWF___IEEE754_POWF_13,
 *     LLRQ_LIBM_E_POWF___IEEE754_POWF_14, LLRQ_LIBM_E_POWF___IEEE754_POWF_17,
 *     LLRQ_LIBM_E_POWF___IEEE754_POWF_18, LLRQ_LIBM_E_POWF___IEEE754_POWF_41}
 * - @hlrid{HLRQ_LIBM_E_POWF___IEEE754_POWF_11}: If @p x is -1 and @p y is an
 *   infinity, @p{__ieee754_powf()} shall return 1.
 *   @traced_from{SRQ_LIBM_POW_004}
 *   @traces_to{LLRQ_LIBM_E_POWF___IEEE754_POWF_07}
 * - @hlrid{HLRQ_LIBM_E_POWF___IEEE754_POWF_12}: If the magnitude of @p x is
 *   less than 1 and @p y is -infinity, @p{__ieee754_powf()} shall return
 *   +infinity.
 *   @traced_from{SRQ_LIBM_POW_004}
 *   @traces_to{LLRQ_LIBM_E_POWF___IEEE754_POWF_09,
 *     LLRQ_LIBM_E_POWF___IEEE754_POWF_41}
 * - @hlrid{HLRQ_LIBM_E_POWF___IEEE754_POWF_13}: If the magnitude of @p x is
 *   greater than 1 and @p y is -infinity, @p{__ieee754_powf()} shall return +0.
 *   @traced_from{SRQ_LIBM_POW_004}
 *   @traces_to{LLRQ_LIBM_E_POWF___IEEE754_POWF_08,
 *     LLRQ_LIBM_E_POWF___IEEE754_POWF_40}
 * - @hlrid{HLRQ_LIBM_E_POWF___IEEE754_POWF_14}: If the magnitude of @p x is
 *   less than 1 and @p y is +infinity, @p{__ieee754_powf()} shall return +0.
 *   @traced_from{SRQ_LIBM_POW_004}
 *   @traces_to{LLRQ_LIBM_E_POWF___IEEE754_POWF_09,
 *     LLRQ_LIBM_E_POWF___IEEE754_POWF_41}
 * - @hlrid{HLRQ_LIBM_E_POWF___IEEE754_POWF_15}: If the magnitude of @p x is
 *   greater than 1 and @p y is +infinity, @p{__ieee754_powf()} shall return
 *   +infinity.
 *   @traced_from{SRQ_LIBM_POW_004}
 *   @traces_to{LLRQ_LIBM_E_POWF___IEEE754_POWF_08,
 *     LLRQ_LIBM_E_POWF___IEEE754_POWF_40}
 * - @hlrid{HLRQ_LIBM_E_POWF___IEEE754_POWF_16}: If @p x is an infinity and @p y
 *   is a negative odd integer, @p{__ieee754_powf()} shall return 0 with the
 *   sign of @p x.
 *   @traced_from{SRQ_LIBM_POW_004}
 *   @traces_to{LLRQ_LIBM_E_POWF___IEEE754_POWF_04,
 *     LLRQ_LIBM_E_POWF___IEEE754_POWF_05, LLRQ_LIBM_E_POWF___IEEE754_POWF_10,
 *     LLRQ_LIBM_E_POWF___IEEE754_POWF_14, LLRQ_LIBM_E_POWF___IEEE754_POWF_16,
 *     LLRQ_LIBM_E_POWF___IEEE754_POWF_18}
 * - @hlrid{HLRQ_LIBM_E_POWF___IEEE754_POWF_17}: If @p x is an infinity and @p y
 *   is negative and not an odd integer, -infinity included,
 *   @p{__ieee754_powf()} shall return +0.
 *   @traced_from{SRQ_LIBM_POW_004}
 *   @traces_to{LLRQ_LIBM_E_POWF___IEEE754_POWF_04,
 *     LLRQ_LIBM_E_POWF___IEEE754_POWF_05, LLRQ_LIBM_E_POWF___IEEE754_POWF_06,
 *     LLRQ_LIBM_E_POWF___IEEE754_POWF_08, LLRQ_LIBM_E_POWF___IEEE754_POWF_14,
 *     LLRQ_LIBM_E_POWF___IEEE754_POWF_17, LLRQ_LIBM_E_POWF___IEEE754_POWF_18,
 *     LLRQ_LIBM_E_POWF___IEEE754_POWF_40}
 * - @hlrid{HLRQ_LIBM_E_POWF___IEEE754_POWF_18}: If @p x is an infinity and @p y
 *   is a positive odd integer, @p{__ieee754_powf()} shall return @p x.
 *   @traced_from{SRQ_LIBM_POW_004}
 *   @traces_to{LLRQ_LIBM_E_POWF___IEEE754_POWF_04,
 *     LLRQ_LIBM_E_POWF___IEEE754_POWF_05, LLRQ_LIBM_E_POWF___IEEE754_POWF_11,
 *     LLRQ_LIBM_E_POWF___IEEE754_POWF_14, LLRQ_LIBM_E_POWF___IEEE754_POWF_16,
 *     LLRQ_LIBM_E_POWF___IEEE754_POWF_18}
 * - @hlrid{HLRQ_LIBM_E_POWF___IEEE754_POWF_19}: If @p x is an infinity and @p y
 *   is positive and not an odd integer, +infinity included,
 *   @p{__ieee754_powf()} shall return +infinity.
 *   @traced_from{SRQ_LIBM_POW_004}
 *   @traces_to{LLRQ_LIBM_E_POWF___IEEE754_POWF_04,
 *     LLRQ_LIBM_E_POWF___IEEE754_POWF_05, LLRQ_LIBM_E_POWF___IEEE754_POWF_06,
 *     LLRQ_LIBM_E_POWF___IEEE754_POWF_08, LLRQ_LIBM_E_POWF___IEEE754_POWF_12,
 *     LLRQ_LIBM_E_POWF___IEEE754_POWF_13, LLRQ_LIBM_E_POWF___IEEE754_POWF_14,
 *     LLRQ_LIBM_E_POWF___IEEE754_POWF_17, LLRQ_LIBM_E_POWF___IEEE754_POWF_18,
 *     LLRQ_LIBM_E_POWF___IEEE754_POWF_40}
 * - @hlrid{HLRQ_LIBM_E_POWF___IEEE754_POWF_20}: If @p x and @p y are finite and
 *   the magnitude of @p x raised to the power @p y is greater than the largest
 *   finite float, @p{__ieee754_powf()} shall return @p{HUGE_VALF} with the sign
 *   of @p x raised to the power @p y and raise @p{FE_OVERFLOW}, when the
 *   rounding direction is to nearest.
 *   @traced_from{SRQ_LIBM_POW_004}
 *   @traces_to{LLRQ_LIBM_E_POWF___IEEE754_POWF_12,
 *     LLRQ_LIBM_E_POWF___IEEE754_POWF_20, LLRQ_LIBM_E_POWF___IEEE754_POWF_21,
 *     LLRQ_LIBM_E_POWF___IEEE754_POWF_22, LLRQ_LIBM_E_POWF___IEEE754_POWF_23,
 *     LLRQ_LIBM_E_POWF___IEEE754_POWF_25, LLRQ_LIBM_E_POWF___IEEE754_POWF_26,
 *     LLRQ_LIBM_E_POWF___IEEE754_POWF_27, LLRQ_LIBM_E_POWF___IEEE754_POWF_28,
 *     LLRQ_LIBM_E_POWF___IEEE754_POWF_29, LLRQ_LIBM_E_POWF___IEEE754_POWF_30,
 *     LLRQ_LIBM_E_POWF___IEEE754_POWF_31, LLRQ_LIBM_E_POWF___IEEE754_POWF_32,
 *     LLRQ_LIBM_E_POWF___IEEE754_POWF_35, LLRQ_LIBM_E_POWF___IEEE754_POWF_37,
 *     LLRQ_LIBM_E_POWF___IEEE754_POWF_39, LLRQ_LIBM_E_POWF___IEEE754_POWF_42,
 *     LLRQ_LIBM_E_POWF___IEEE754_POWF_43}
 *
 * @llr
 * - @llrid{LLRQ_LIBM_E_POWF___IEEE754_POWF_01}: If @p y is +0 or -0 (@p iy, the
 *   bits of @p y without its sign bit, is 0), @p{__ieee754_powf()} shall return
 *   @p one.
 *   @traced_from{HLRQ_LIBM_E_POWF___IEEE754_POWF_02}
 * - @llrid{LLRQ_LIBM_E_POWF___IEEE754_POWF_02}: If @p y is not 0 and @p x is 1
 *   (@p hx, the bits of @p x, is @p{0x3f800000}), @p{__ieee754_powf()} shall
 *   return @p one.
 *   @traced_from{HLRQ_LIBM_E_POWF___IEEE754_POWF_03}
 * - @llrid{LLRQ_LIBM_E_POWF___IEEE754_POWF_03}: If @p y is not 0, @p x is not 1
 *   and @p x or @p y is a NaN (@p ix or @p iy, the bits without the sign bit,
 *   is greater than @p{0x7f800000}), @p{__ieee754_powf()} shall return @p{x +
 *   y}.
 *   @traced_from{HLRQ_LIBM_E_POWF___IEEE754_POWF_04}
 * - @llrid{LLRQ_LIBM_E_POWF___IEEE754_POWF_04}: If @p hx, the bits of @p x, is
 *   less than 0, and @p iy is at least @p{0x4b800000}, @p{__ieee754_powf()}
 *   shall set @p yisint to 2.
 *   @traced_from{HLRQ_LIBM_E_POWF___IEEE754_POWF_01,
 *     HLRQ_LIBM_E_POWF___IEEE754_POWF_05, HLRQ_LIBM_E_POWF___IEEE754_POWF_06,
 *     HLRQ_LIBM_E_POWF___IEEE754_POWF_07, HLRQ_LIBM_E_POWF___IEEE754_POWF_16,
 *     HLRQ_LIBM_E_POWF___IEEE754_POWF_17, HLRQ_LIBM_E_POWF___IEEE754_POWF_18,
 *     HLRQ_LIBM_E_POWF___IEEE754_POWF_19}
 * - @llrid{LLRQ_LIBM_E_POWF___IEEE754_POWF_05}: If @p hx, the bits of @p x, is
 *   less than 0, @p iy is at least @p{0x3f800000} and less than @p{0x4b800000}
 *   and @p{(j << (23 - k))} is @p iy, with @p k @p{(iy >> 23) - 0x7f} and @p j
 *   @p{iy >> (23 - k)}, @p{__ieee754_powf()} shall set @p yisint to @p{2 - (j &
 *   1)}.
 *   @traced_from{HLRQ_LIBM_E_POWF___IEEE754_POWF_01,
 *     HLRQ_LIBM_E_POWF___IEEE754_POWF_05, HLRQ_LIBM_E_POWF___IEEE754_POWF_06,
 *     HLRQ_LIBM_E_POWF___IEEE754_POWF_07, HLRQ_LIBM_E_POWF___IEEE754_POWF_09,
 *     HLRQ_LIBM_E_POWF___IEEE754_POWF_10, HLRQ_LIBM_E_POWF___IEEE754_POWF_16,
 *     HLRQ_LIBM_E_POWF___IEEE754_POWF_17, HLRQ_LIBM_E_POWF___IEEE754_POWF_18,
 *     HLRQ_LIBM_E_POWF___IEEE754_POWF_19}
 * - @llrid{LLRQ_LIBM_E_POWF___IEEE754_POWF_06}: If @p hx is not less than 0, or
 *   @p iy is less than @p{0x3f800000}, or @p iy is less than @p{0x4b800000} and
 *   @p{(j << (23 - k))} is not @p iy, @p{__ieee754_powf()} shall leave
 *   @p yisint 0.
 *   @traced_from{HLRQ_LIBM_E_POWF___IEEE754_POWF_01,
 *     HLRQ_LIBM_E_POWF___IEEE754_POWF_05, HLRQ_LIBM_E_POWF___IEEE754_POWF_07,
 *     HLRQ_LIBM_E_POWF___IEEE754_POWF_10, HLRQ_LIBM_E_POWF___IEEE754_POWF_17,
 *     HLRQ_LIBM_E_POWF___IEEE754_POWF_19}
 * - @llrid{LLRQ_LIBM_E_POWF___IEEE754_POWF_07}: If @p x is not 1, neither @p x
 *   nor @p y is a NaN and @p y is not 0, @p y is an infinity and @p ix is
 *   @p{0x3f800000} (@p x is -1), @p{__ieee754_powf()} shall return @p one.
 *   @traced_from{HLRQ_LIBM_E_POWF___IEEE754_POWF_11}
 * - @llrid{LLRQ_LIBM_E_POWF___IEEE754_POWF_08}: If @p x is not 1, neither @p x
 *   nor @p y is a NaN and @p y is not 0, @p y is an infinity and @p ix is
 *   greater than @p{0x3f800000}, and @p hy, the bits of @p y, is not less than
 *   0, @p{__ieee754_powf()} shall return @p y.
 *   @traced_from{HLRQ_LIBM_E_POWF___IEEE754_POWF_13,
 *     HLRQ_LIBM_E_POWF___IEEE754_POWF_15, HLRQ_LIBM_E_POWF___IEEE754_POWF_17,
 *     HLRQ_LIBM_E_POWF___IEEE754_POWF_19}
 * - @llrid{LLRQ_LIBM_E_POWF___IEEE754_POWF_09}: If @p x is not 1, neither @p x
 *   nor @p y is a NaN and @p y is not 0, @p y is an infinity and @p ix is less
 *   than @p{0x3f800000}, and @p hy is less than 0, @p{__ieee754_powf()} shall
 *   return @p{-y}.
 *   @traced_from{HLRQ_LIBM_E_POWF___IEEE754_POWF_08,
 *     HLRQ_LIBM_E_POWF___IEEE754_POWF_10, HLRQ_LIBM_E_POWF___IEEE754_POWF_12,
 *     HLRQ_LIBM_E_POWF___IEEE754_POWF_14}
 * - @llrid{LLRQ_LIBM_E_POWF___IEEE754_POWF_10}: If @p x is not 1, neither @p x
 *   nor @p y is a NaN and @p y is not 0, and @p y is -1, @p{__ieee754_powf()}
 *   shall return @p{one / x}.
 *   @traced_from{HLRQ_LIBM_E_POWF___IEEE754_POWF_01,
 *     HLRQ_LIBM_E_POWF___IEEE754_POWF_06, HLRQ_LIBM_E_POWF___IEEE754_POWF_16}
 * - @llrid{LLRQ_LIBM_E_POWF___IEEE754_POWF_11}: If @p x is not 1, neither @p x
 *   nor @p y is a NaN and @p y is not 0, and @p y is 1, @p{__ieee754_powf()}
 *   shall return @p x.
 *   @traced_from{HLRQ_LIBM_E_POWF___IEEE754_POWF_01,
 *     HLRQ_LIBM_E_POWF___IEEE754_POWF_09, HLRQ_LIBM_E_POWF___IEEE754_POWF_18}
 * - @llrid{LLRQ_LIBM_E_POWF___IEEE754_POWF_12}: If @p x is not 1, neither @p x
 *   nor @p y is a NaN and @p y is not 0, and @p y is 2, @p{__ieee754_powf()}
 *   shall return @p{x * x}.
 *   @traced_from{HLRQ_LIBM_E_POWF___IEEE754_POWF_01,
 *     HLRQ_LIBM_E_POWF___IEEE754_POWF_10, HLRQ_LIBM_E_POWF___IEEE754_POWF_19,
 *     HLRQ_LIBM_E_POWF___IEEE754_POWF_20}
 * - @llrid{LLRQ_LIBM_E_POWF___IEEE754_POWF_13}: If @p x is not 1, neither @p x
 *   nor @p y is a NaN and @p y is not 0, @p y is 0.5 and @p hx is not less than
 *   0, @p{__ieee754_powf()} shall call @p{__ieee754_sqrtf()} once with @p x,
 *   and return its result.
 *   @traced_from{HLRQ_LIBM_E_POWF___IEEE754_POWF_01,
 *     HLRQ_LIBM_E_POWF___IEEE754_POWF_10, HLRQ_LIBM_E_POWF___IEEE754_POWF_19}
 * - @llrid{LLRQ_LIBM_E_POWF___IEEE754_POWF_14}: If @p y is not 0, 1, -1, 2 or
 *   an infinity, @p y is not 0.5 or @p x is negative, neither is a NaN, @p x is
 *   not 1 and @p x is 0, -1, -0, or an infinity (@p ix is @p{0x7f800000}, 0 or
 *   @p{0x3f800000}), @p{__ieee754_powf()} shall set @p z to the magnitude of
 *   @p x, which it gets from @p fabsf(), then to @p{one / z} if and only if
 *   @p hy is less than 0, and return @p z.
 *   @traced_from{HLRQ_LIBM_E_POWF___IEEE754_POWF_01,
 *     HLRQ_LIBM_E_POWF___IEEE754_POWF_06, HLRQ_LIBM_E_POWF___IEEE754_POWF_07,
 *     HLRQ_LIBM_E_POWF___IEEE754_POWF_09, HLRQ_LIBM_E_POWF___IEEE754_POWF_10,
 *     HLRQ_LIBM_E_POWF___IEEE754_POWF_16, HLRQ_LIBM_E_POWF___IEEE754_POWF_17,
 *     HLRQ_LIBM_E_POWF___IEEE754_POWF_18, HLRQ_LIBM_E_POWF___IEEE754_POWF_19}
 * - @llrid{LLRQ_LIBM_E_POWF___IEEE754_POWF_15}: If @p y is not 0, 1, -1, 2 or
 *   an infinity, @p y is not 0.5 or @p x is negative, neither is a NaN, @p x is
 *   not 1 and @p x is 0, -1, -0, or an infinity (@p ix is @p{0x7f800000}, 0 or
 *   @p{0x3f800000}), @p hx is less than 0 and @p{((ix - 0x3f800000) | yisint)}
 *   is 0 (@p x is -1 and @p y not an integer), @p{__ieee754_powf()} shall set
 *   @p z to @p{(z - z) / (z - z)} before it returns @p z.
 *   @traced_from{HLRQ_LIBM_E_POWF___IEEE754_POWF_05}
 * - @llrid{LLRQ_LIBM_E_POWF___IEEE754_POWF_16}: If @p y is not 0, 1, -1, 2 or
 *   an infinity, @p y is not 0.5 or @p x is negative, neither is a NaN, @p x is
 *   not 1 and @p x is 0, -1, -0, or an infinity (@p ix is @p{0x7f800000}, 0 or
 *   @p{0x3f800000}), @p hx is less than 0, @p{((ix - 0x3f800000) | yisint)} is
 *   not 0 and @p yisint is 1, @p{__ieee754_powf()} shall set @p z to @p{-z}
 *   before it returns @p z.
 *   @traced_from{HLRQ_LIBM_E_POWF___IEEE754_POWF_01,
 *     HLRQ_LIBM_E_POWF___IEEE754_POWF_06, HLRQ_LIBM_E_POWF___IEEE754_POWF_09,
 *     HLRQ_LIBM_E_POWF___IEEE754_POWF_16, HLRQ_LIBM_E_POWF___IEEE754_POWF_18}
 * - @llrid{LLRQ_LIBM_E_POWF___IEEE754_POWF_17}: If @p y is not 0, 1, -1, 2 or
 *   an infinity, @p y is not 0.5 or @p x is negative, neither is a NaN, @p x is
 *   not 1 and @p x is 0, -1, -0, or an infinity (@p ix is @p{0x7f800000}, 0 or
 *   @p{0x3f800000}), @p hx is less than 0, @p{((ix - 0x3f800000) | yisint)} is
 *   not 0 and @p yisint is not 1, @p{__ieee754_powf()} shall leave @p z as it
 *   is.
 *   @traced_from{HLRQ_LIBM_E_POWF___IEEE754_POWF_01,
 *     HLRQ_LIBM_E_POWF___IEEE754_POWF_07, HLRQ_LIBM_E_POWF___IEEE754_POWF_10,
 *     HLRQ_LIBM_E_POWF___IEEE754_POWF_17, HLRQ_LIBM_E_POWF___IEEE754_POWF_19}
 * - @llrid{LLRQ_LIBM_E_POWF___IEEE754_POWF_18}: If @p y is not 0, 1, -1, 2 or
 *   an infinity, @p y is not 0.5 or @p x is negative, neither is a NaN, @p x is
 *   not 1 and @p x is 0, -1, -0, or an infinity (@p ix is @p{0x7f800000}, 0 or
 *   @p{0x3f800000}), and @p hx is not less than 0, @p{__ieee754_powf()} shall
 *   leave @p z as it is.
 *   @traced_from{HLRQ_LIBM_E_POWF___IEEE754_POWF_06,
 *     HLRQ_LIBM_E_POWF___IEEE754_POWF_07, HLRQ_LIBM_E_POWF___IEEE754_POWF_09,
 *     HLRQ_LIBM_E_POWF___IEEE754_POWF_10, HLRQ_LIBM_E_POWF___IEEE754_POWF_16,
 *     HLRQ_LIBM_E_POWF___IEEE754_POWF_17, HLRQ_LIBM_E_POWF___IEEE754_POWF_18,
 *     HLRQ_LIBM_E_POWF___IEEE754_POWF_19}
 * - @llrid{LLRQ_LIBM_E_POWF___IEEE754_POWF_19}: If @p x and @p y are finite,
 *   @p x is not 0, 1 or -1, @p y is not 0, 1, -1 or 2, and @p y is not 0.5 or
 *   @p x is negative, @p n, @p{((uint32_t)hx >> 31) - 1}, is 0 (@p x is
 *   negative) and @p yisint is 0, @p{__ieee754_powf()} shall return @p{(x -
 *   x) / (x - x)}.
 *   @traced_from{HLRQ_LIBM_E_POWF___IEEE754_POWF_05}
 * - @llrid{LLRQ_LIBM_E_POWF___IEEE754_POWF_20}: If @p x and @p y are finite,
 *   @p x is not 0, 1 or -1, @p y is not 0, 1, -1 or 2, and @p y is not 0.5 or
 *   @p x is negative, and @p x is positive or @p y is an integer,
 *   @p{__ieee754_powf()} shall set @p sn to @p{-one} if @p n is 0 and @p yisint
 *   is 1 (@p x is negative and @p y an odd integer), and to @p one if not.
 *   @traced_from{HLRQ_LIBM_E_POWF___IEEE754_POWF_01,
 *     HLRQ_LIBM_E_POWF___IEEE754_POWF_20}
 * - @llrid{LLRQ_LIBM_E_POWF___IEEE754_POWF_21}: If @p x and @p y are finite,
 *   @p x is not 0, 1 or -1, @p y is not 0, 1, -1 or 2, and @p y is not 0.5 or
 *   @p x is negative, and @p x is positive or @p y is an integer @p iy is
 *   greater than @p{0x4d000000} (2 raised to the power 27) and @p ix is less
 *   than @p{0x3f7ffff6}, and @p hy is less than 0, @p{__ieee754_powf()} shall
 *   return @p{sn * huge * huge}.
 *   @traced_from{HLRQ_LIBM_E_POWF___IEEE754_POWF_01,
 *     HLRQ_LIBM_E_POWF___IEEE754_POWF_20}
 * - @llrid{LLRQ_LIBM_E_POWF___IEEE754_POWF_22}: If @p x and @p y are finite,
 *   @p x is not 0, 1 or -1, @p y is not 0, 1, -1 or 2, and @p y is not 0.5 or
 *   @p x is negative, and @p x is positive or @p y is an integer @p iy is
 *   greater than @p{0x4d000000} (2 raised to the power 27) and @p ix is greater
 *   than @p{0x3f800007}, and @p hy is greater than 0, @p{__ieee754_powf()}
 *   shall return @p{sn * huge * huge}.
 *   @traced_from{HLRQ_LIBM_E_POWF___IEEE754_POWF_01,
 *     HLRQ_LIBM_E_POWF___IEEE754_POWF_20}
 * - @llrid{LLRQ_LIBM_E_POWF___IEEE754_POWF_23}: If @p x and @p y are finite,
 *   @p x is not 0, 1 or -1, @p y is not 0, 1, -1 or 2, and @p y is not 0.5 or
 *   @p x is negative, and @p x is positive or @p y is an integer @p iy is
 *   greater than @p{0x4d000000} (2 raised to the power 27) and @p ix is at
 *   least @p{0x3f7ffff6} and not greater than @p{0x3f800007},
 *   @p{__ieee754_powf()} shall set @p t to @p{ax - 1}, @p w to
 *   @p{(t * t) * (half - t * (thrd - t * qrtr))}, @p u to @p{ivln2_h * t}, @p v
 *   to @p{t * ivln2_l - w * ivln2}, @p t1 to @p{u + v} with its bits masked
 *   with @p{0xfffff000} and @p t2 to @p{v - (t1 - u)}.
 *   @traced_from{HLRQ_LIBM_E_POWF___IEEE754_POWF_01,
 *     HLRQ_LIBM_E_POWF___IEEE754_POWF_20}
 * - @llrid{LLRQ_LIBM_E_POWF___IEEE754_POWF_24}: If @p x and @p y are finite,
 *   @p x is not 0, 1 or -1, @p y is not 0, 1, -1 or 2, and @p y is not 0.5 or
 *   @p x is negative, and @p x is positive or @p y is an integer @p iy is not
 *   greater than @p{0x4d000000} and @p ix is less than @p{0x00800000} (@p x is
 *   subnormal), @p{__ieee754_powf()} shall multiply @p ax by @p two24, set @p n
 *   to -24 and @p ix to the bits of @p ax.
 *   @traced_from{HLRQ_LIBM_E_POWF___IEEE754_POWF_01}
 * - @llrid{LLRQ_LIBM_E_POWF___IEEE754_POWF_25}: If @p x and @p y are finite,
 *   @p x is not 0, 1 or -1, @p y is not 0, 1, -1 or 2, and @p y is not 0.5 or
 *   @p x is negative, and @p x is positive or @p y is an integer @p iy is not
 *   greater than @p{0x4d000000}, @p{__ieee754_powf()} shall add
 *   @p{((ix) >> 23) - 0x7f} to @p n, 0 before for a normal @p x, set @p j to
 *   @p{ix & 0x007fffff} and @p ix to @p{j | 0x3f800000}.
 *   @traced_from{HLRQ_LIBM_E_POWF___IEEE754_POWF_01,
 *     HLRQ_LIBM_E_POWF___IEEE754_POWF_20}
 * - @llrid{LLRQ_LIBM_E_POWF___IEEE754_POWF_26}: If @p x and @p y are finite,
 *   @p x is not 0, 1 or -1, @p y is not 0, 1, -1 or 2, and @p y is not 0.5 or
 *   @p x is negative, and @p x is positive or @p y is an integer @p iy is not
 *   greater than @p{0x4d000000} and @p j is not greater than @p{0x1cc471},
 *   @p{__ieee754_powf()} shall set @p k to 0.
 *   @traced_from{HLRQ_LIBM_E_POWF___IEEE754_POWF_01,
 *     HLRQ_LIBM_E_POWF___IEEE754_POWF_20}
 * - @llrid{LLRQ_LIBM_E_POWF___IEEE754_POWF_27}: If @p x and @p y are finite,
 *   @p x is not 0, 1 or -1, @p y is not 0, 1, -1 or 2, and @p y is not 0.5 or
 *   @p x is negative, and @p x is positive or @p y is an integer @p iy is not
 *   greater than @p{0x4d000000} and @p j is greater than @p{0x1cc471} and less
 *   than @p{0x5db3d7}, @p{__ieee754_powf()} shall set @p k to 1.
 *   @traced_from{HLRQ_LIBM_E_POWF___IEEE754_POWF_01,
 *     HLRQ_LIBM_E_POWF___IEEE754_POWF_20}
 * - @llrid{LLRQ_LIBM_E_POWF___IEEE754_POWF_28}: If @p x and @p y are finite,
 *   @p x is not 0, 1 or -1, @p y is not 0, 1, -1 or 2, and @p y is not 0.5 or
 *   @p x is negative, and @p x is positive or @p y is an integer @p iy is not
 *   greater than @p{0x4d000000} and @p j is at least @p{0x5db3d7},
 *   @p{__ieee754_powf()} shall set @p k to 0, add 1 to @p n and subtract
 *   @p{0x00800000} from @p ix.
 *   @traced_from{HLRQ_LIBM_E_POWF___IEEE754_POWF_01,
 *     HLRQ_LIBM_E_POWF___IEEE754_POWF_20}
 * - @llrid{LLRQ_LIBM_E_POWF___IEEE754_POWF_29}: If @p x and @p y are finite,
 *   @p x is not 0, 1 or -1, @p y is not 0, 1, -1 or 2, and @p y is not 0.5 or
 *   @p x is negative, and @p x is positive or @p y is an integer @p iy is not
 *   greater than @p{0x4d000000}, @p{__ieee754_powf()} shall set the bits of
 *   @p ax to @p ix, @p u to @p{ax - bp[k]}, @p v to @p{one / (ax + bp[k])},
 *   @p s to @p{u * v}, @p s_h to @p s with its bits masked with @p{0xfffff000},
 *   @p t_h to the float of bits @p{is + 0x00400000 + (k << 21)}, with @p is
 *   @p{((ix >> 1) & 0xfffff000) | 0x20000000}, @p t_l to @p{ax - (t_h -
 *   bp[k])}, @p s_l to @p{v * ((u - s_h * t_h) - s_h * t_l)}, @p r to @p{s2 *
 *   s2 * (L1 + s2 * (L2 + s2 * (L3 + s2 * (L4 + s2 * (L5 + s2 * L6)))))} plus
 *   @p{s_l * (s_h + s)} with @p s2 @p{s * s}, @p t_h to @p{3 + s_h * s_h + r}
 *   with its bits masked with @p{0xfffff000}, @p t_l to @p{r - ((t_h - 3) -
 *   s_h * s_h)}, @p p_h to @p{u + v} with its bits masked with @p{0xfffff000},
 *   with @p u @p{s_h * t_h} and @p v @p{s_l * t_h + t_l * s}, @p p_l to @p{v -
 *   (p_h - u)}, @p t1 to @p{((z_h + z_l) + dp_h[k]) + t} with its bits masked
 *   with @p{0xfffff000}, with @p z_h @p{cp_h * p_h}, @p z_l @p{cp_l * p_h +
 *   p_l * cp + dp_l[k]} and @p t @p n converted to a float, and @p t2 to
 *   @p{z_l - (((t1 - t) - dp_h[k]) - z_h)}.
 *   @traced_from{HLRQ_LIBM_E_POWF___IEEE754_POWF_01,
 *     HLRQ_LIBM_E_POWF___IEEE754_POWF_20}
 * - @llrid{LLRQ_LIBM_E_POWF___IEEE754_POWF_30}: If @p x and @p y are finite,
 *   @p x is not 0, 1 or -1, @p y is not 0, 1, -1 or 2, and @p y is not 0.5 or
 *   @p x is negative, and @p x is positive or @p y is an integer,
 *   @p{__ieee754_powf()} shall set @p yy1 to @p y with its bits masked with
 *   @p{0xfffff000}, @p p_l to @p{(y - yy1) * t1 + y * t2}, @p p_h to @p{yy1 *
 *   t1} and @p z to @p{p_l + p_h}.
 *   @traced_from{HLRQ_LIBM_E_POWF___IEEE754_POWF_01,
 *     HLRQ_LIBM_E_POWF___IEEE754_POWF_20}
 * - @llrid{LLRQ_LIBM_E_POWF___IEEE754_POWF_31}: If @p x and @p y are finite,
 *   @p x is not 0, 1 or -1, @p y is not 0, 1, -1 or 2, and @p y is not 0.5 or
 *   @p x is negative, and @p x is positive or @p y is an integer, @p j, the
 *   bits of @p z, @p{p_l + p_h}, is greater than @p{0x43000000} (@p z is
 *   greater than 128), @p{__ieee754_powf()} shall return @p{sn * huge * huge}.
 *   @traced_from{HLRQ_LIBM_E_POWF___IEEE754_POWF_20}
 * - @llrid{LLRQ_LIBM_E_POWF___IEEE754_POWF_32}: If @p x and @p y are finite,
 *   @p x is not 0, 1 or -1, @p y is not 0, 1, -1 or 2, and @p y is not 0.5 or
 *   @p x is negative, and @p x is positive or @p y is an integer, @p j, the
 *   bits of @p z, @p{p_l + p_h}, is @p{0x43000000} and @p{p_l + ovt} is greater
 *   than @p{z - p_h}, @p{__ieee754_powf()} shall return @p{sn * huge * huge}.
 *   @traced_from{HLRQ_LIBM_E_POWF___IEEE754_POWF_20}
 * - @llrid{LLRQ_LIBM_E_POWF___IEEE754_POWF_33}: If @p x and @p y are finite,
 *   @p x is not 0, 1 or -1, @p y is not 0, 1, -1 or 2, and @p y is not 0.5 or
 *   @p x is negative, and @p x is positive or @p y is an integer, @p j, the
 *   bits of @p z, @p{p_l + p_h}, is less than @p{0x43000000} and
 *   @p{(j & 0x7fffffff)} is greater than @p{0x43160000} (@p z is less than
 *   -150), @p{__ieee754_powf()} shall return @p{sn * tiny * tiny}.
 *   @traced_from{HLRQ_LIBM_E_POWF___IEEE754_POWF_01}
 * - @llrid{LLRQ_LIBM_E_POWF___IEEE754_POWF_34}: If @p x and @p y are finite,
 *   @p x is not 0, 1 or -1, @p y is not 0, 1, -1 or 2, and @p y is not 0.5 or
 *   @p x is negative, and @p x is positive or @p y is an integer, @p j, the
 *   bits of @p z, @p{p_l + p_h}, converted to @p{uint32_t} is @p{0xc3160000}
 *   (@p z is -150) and @p p_l is not greater than @p{z - p_h},
 *   @p{__ieee754_powf()} shall return @p{sn * tiny * tiny}.
 *   @traced_from{HLRQ_LIBM_E_POWF___IEEE754_POWF_01}
 * - @llrid{LLRQ_LIBM_E_POWF___IEEE754_POWF_35}: If @p x and @p y are finite,
 *   @p x is not 0, 1 or -1, @p y is not 0, 1, -1 or 2, and @p y is not 0.5 or
 *   @p x is negative, and @p x is positive or @p y is an integer, @p z,
 *   @p{p_l + p_h}, is less than 128 and greater than -150, or is 128 with
 *   @p{p_l + ovt} not greater than @p{z - p_h}, or -150 with @p p_l greater
 *   than @p{z - p_h}, and @p i, @p{j & 0x7fffffff}, is greater than
 *   @p{0x3f000000} (the magnitude of @p z is greater than 0.5),
 *   @p{__ieee754_powf()} shall set @p n to @p{j + (0x00800000 >> (k + 1))},
 *   with @p k @p{(i >> 23) - 0x7f}, then @p k to @p{((n & 0x7fffffff) >> 23) -
 *   0x7f}, @p t to the float of bits @p{n & ~(0x007fffff >> k)}, @p n to
 *   @p{((n & 0x007fffff) | 0x00800000) >> (23 - k)}, negated if and only if
 *   @p j is less than 0, and subtract @p t from @p p_h.
 *   @traced_from{HLRQ_LIBM_E_POWF___IEEE754_POWF_01,
 *     HLRQ_LIBM_E_POWF___IEEE754_POWF_20}
 * - @llrid{LLRQ_LIBM_E_POWF___IEEE754_POWF_36}: If @p x and @p y are finite,
 *   @p x is not 0, 1 or -1, @p y is not 0, 1, -1 or 2, and @p y is not 0.5 or
 *   @p x is negative, and @p x is positive or @p y is an integer, @p z,
 *   @p{p_l + p_h}, is less than 128 and greater than -150, or is 128 with
 *   @p{p_l + ovt} not greater than @p{z - p_h}, or -150 with @p p_l greater
 *   than @p{z - p_h}, and @p i, @p{j & 0x7fffffff}, is not greater than
 *   @p{0x3f000000}, @p{__ieee754_powf()} shall leave @p n 0 and @p p_h as it
 *   is.
 *   @traced_from{HLRQ_LIBM_E_POWF___IEEE754_POWF_01}
 * - @llrid{LLRQ_LIBM_E_POWF___IEEE754_POWF_37}: If @p x and @p y are finite,
 *   @p x is not 0, 1 or -1, @p y is not 0, 1, -1 or 2, and @p y is not 0.5 or
 *   @p x is negative, and @p x is positive or @p y is an integer, @p z,
 *   @p{p_l + p_h}, is less than 128 and greater than -150, or is 128 with
 *   @p{p_l + ovt} not greater than @p{z - p_h}, or -150 with @p p_l greater
 *   than @p{z - p_h}, @p{__ieee754_powf()} shall set @p t to @p{p_l + p_h} with
 *   its bits masked with @p{0xffff8000}, @p u to @p{t * lg2_h}, @p v to
 *   @p{(p_l - (t - p_h)) * lg2 + t * lg2_l}, @p z to @p{u + v}, @p w to @p{v -
 *   (z - u)}, @p t to @p{z * z}, @p t1 to @p{z - t * (P1 + t * (P2 + t * (P3 +
 *   t * (P4 + t * P5))))}, @p r to @p{(z * t1) / (t1 - two) - (w + z * w)},
 *   @p z to @p{one - (r - z)} and @p j to its bits plus
 *   @p{(int32_t)((uint32_t)n << 23)}.
 *   @traced_from{HLRQ_LIBM_E_POWF___IEEE754_POWF_01,
 *     HLRQ_LIBM_E_POWF___IEEE754_POWF_20}
 * - @llrid{LLRQ_LIBM_E_POWF___IEEE754_POWF_38}: If @p x and @p y are finite,
 *   @p x is not 0, 1 or -1, @p y is not 0, 1, -1 or 2, and @p y is not 0.5 or
 *   @p x is negative, and @p x is positive or @p y is an integer, @p z,
 *   @p{p_l + p_h}, is less than 128 and greater than -150, or is 128 with
 *   @p{p_l + ovt} not greater than @p{z - p_h}, or -150 with @p p_l greater
 *   than @p{z - p_h}, and @p{(j >> 23)} is not greater than 0 (the result is
 *   subnormal), @p{__ieee754_powf()} shall call @p scalbnf() once with @p z and
 *   @p n, and return @p sn times the result.
 *   @traced_from{HLRQ_LIBM_E_POWF___IEEE754_POWF_01}
 * - @llrid{LLRQ_LIBM_E_POWF___IEEE754_POWF_39}: If @p x and @p y are finite,
 *   @p x is not 0, 1 or -1, @p y is not 0, 1, -1 or 2, and @p y is not 0.5 or
 *   @p x is negative, and @p x is positive or @p y is an integer, @p z,
 *   @p{p_l + p_h}, is less than 128 and greater than -150, or is 128 with
 *   @p{p_l + ovt} not greater than @p{z - p_h}, or -150 with @p p_l greater
 *   than @p{z - p_h}, and @p{(j >> 23)} is greater than 0, @p{__ieee754_powf()}
 *   shall set the bits of @p z to @p j and return @p{sn * z}.
 *   @traced_from{HLRQ_LIBM_E_POWF___IEEE754_POWF_01,
 *     HLRQ_LIBM_E_POWF___IEEE754_POWF_20}
 * - @llrid{LLRQ_LIBM_E_POWF___IEEE754_POWF_40}: If @p x is not 1, neither @p x
 *   nor @p y is a NaN and @p y is not 0, @p y is an infinity and @p ix is
 *   greater than @p{0x3f800000}, and @p hy, the bits of @p y, is less than 0,
 *   @p{__ieee754_powf()} shall return @p zero.
 *   @traced_from{HLRQ_LIBM_E_POWF___IEEE754_POWF_13,
 *     HLRQ_LIBM_E_POWF___IEEE754_POWF_15, HLRQ_LIBM_E_POWF___IEEE754_POWF_17,
 *     HLRQ_LIBM_E_POWF___IEEE754_POWF_19}
 * - @llrid{LLRQ_LIBM_E_POWF___IEEE754_POWF_41}: If @p x is not 1, neither @p x
 *   nor @p y is a NaN and @p y is not 0, @p y is an infinity and @p ix is less
 *   than @p{0x3f800000}, and @p hy is not less than 0, @p{__ieee754_powf()}
 *   shall return @p zero.
 *   @traced_from{HLRQ_LIBM_E_POWF___IEEE754_POWF_08,
 *     HLRQ_LIBM_E_POWF___IEEE754_POWF_10, HLRQ_LIBM_E_POWF___IEEE754_POWF_12,
 *     HLRQ_LIBM_E_POWF___IEEE754_POWF_14}
 * - @llrid{LLRQ_LIBM_E_POWF___IEEE754_POWF_42}: If @p x and @p y are finite,
 *   @p x is not 0, 1 or -1, @p y is not 0, 1, -1 or 2, and @p y is not 0.5 or
 *   @p x is negative, and @p x is positive or @p y is an integer @p iy is
 *   greater than @p{0x4d000000} (2 raised to the power 27) and @p ix is less
 *   than @p{0x3f7ffff6}, and @p hy is not less than 0, @p{__ieee754_powf()}
 *   shall return @p{sn * tiny * tiny}.
 *   @traced_from{HLRQ_LIBM_E_POWF___IEEE754_POWF_01,
 *     HLRQ_LIBM_E_POWF___IEEE754_POWF_20}
 * - @llrid{LLRQ_LIBM_E_POWF___IEEE754_POWF_43}: If @p x and @p y are finite,
 *   @p x is not 0, 1 or -1, @p y is not 0, 1, -1 or 2, and @p y is not 0.5 or
 *   @p x is negative, and @p x is positive or @p y is an integer @p iy is
 *   greater than @p{0x4d000000} (2 raised to the power 27) and @p ix is greater
 *   than @p{0x3f800007}, and @p hy is not greater than 0, @p{__ieee754_powf()}
 *   shall return @p{sn * tiny * tiny}.
 *   @traced_from{HLRQ_LIBM_E_POWF___IEEE754_POWF_01,
 *     HLRQ_LIBM_E_POWF___IEEE754_POWF_20}
 *
 * @design
 * 1. Use the macro @p GET_FLOAT_WORD() with the arguments @p hx and @p x.
 *    @llrref{LLRQ_LIBM_E_POWF___IEEE754_POWF_01},
 *    @llrref{LLRQ_LIBM_E_POWF___IEEE754_POWF_02},
 *    @llrref{LLRQ_LIBM_E_POWF___IEEE754_POWF_03},
 *    @llrref{LLRQ_LIBM_E_POWF___IEEE754_POWF_04},
 *    @llrref{LLRQ_LIBM_E_POWF___IEEE754_POWF_05},
 *    @llrref{LLRQ_LIBM_E_POWF___IEEE754_POWF_06},
 *    @llrref{LLRQ_LIBM_E_POWF___IEEE754_POWF_07},
 *    @llrref{LLRQ_LIBM_E_POWF___IEEE754_POWF_08},
 *    @llrref{LLRQ_LIBM_E_POWF___IEEE754_POWF_09},
 *    @llrref{LLRQ_LIBM_E_POWF___IEEE754_POWF_10},
 *    @llrref{LLRQ_LIBM_E_POWF___IEEE754_POWF_11},
 *    @llrref{LLRQ_LIBM_E_POWF___IEEE754_POWF_12},
 *    @llrref{LLRQ_LIBM_E_POWF___IEEE754_POWF_13},
 *    @llrref{LLRQ_LIBM_E_POWF___IEEE754_POWF_14},
 *    @llrref{LLRQ_LIBM_E_POWF___IEEE754_POWF_15},
 *    @llrref{LLRQ_LIBM_E_POWF___IEEE754_POWF_16},
 *    @llrref{LLRQ_LIBM_E_POWF___IEEE754_POWF_17},
 *    @llrref{LLRQ_LIBM_E_POWF___IEEE754_POWF_18},
 *    @llrref{LLRQ_LIBM_E_POWF___IEEE754_POWF_19},
 *    @llrref{LLRQ_LIBM_E_POWF___IEEE754_POWF_20},
 *    @llrref{LLRQ_LIBM_E_POWF___IEEE754_POWF_21},
 *    @llrref{LLRQ_LIBM_E_POWF___IEEE754_POWF_22},
 *    @llrref{LLRQ_LIBM_E_POWF___IEEE754_POWF_23},
 *    @llrref{LLRQ_LIBM_E_POWF___IEEE754_POWF_24},
 *    @llrref{LLRQ_LIBM_E_POWF___IEEE754_POWF_25},
 *    @llrref{LLRQ_LIBM_E_POWF___IEEE754_POWF_26},
 *    @llrref{LLRQ_LIBM_E_POWF___IEEE754_POWF_27},
 *    @llrref{LLRQ_LIBM_E_POWF___IEEE754_POWF_28},
 *    @llrref{LLRQ_LIBM_E_POWF___IEEE754_POWF_29},
 *    @llrref{LLRQ_LIBM_E_POWF___IEEE754_POWF_30},
 *    @llrref{LLRQ_LIBM_E_POWF___IEEE754_POWF_31},
 *    @llrref{LLRQ_LIBM_E_POWF___IEEE754_POWF_32},
 *    @llrref{LLRQ_LIBM_E_POWF___IEEE754_POWF_33},
 *    @llrref{LLRQ_LIBM_E_POWF___IEEE754_POWF_34},
 *    @llrref{LLRQ_LIBM_E_POWF___IEEE754_POWF_35},
 *    @llrref{LLRQ_LIBM_E_POWF___IEEE754_POWF_36},
 *    @llrref{LLRQ_LIBM_E_POWF___IEEE754_POWF_37},
 *    @llrref{LLRQ_LIBM_E_POWF___IEEE754_POWF_38},
 *    @llrref{LLRQ_LIBM_E_POWF___IEEE754_POWF_39},
 *    @llrref{LLRQ_LIBM_E_POWF___IEEE754_POWF_40},
 *    @llrref{LLRQ_LIBM_E_POWF___IEEE754_POWF_41},
 *    @llrref{LLRQ_LIBM_E_POWF___IEEE754_POWF_42},
 *    @llrref{LLRQ_LIBM_E_POWF___IEEE754_POWF_43}
 * 2. Use the macro @p GET_FLOAT_WORD() with the arguments @p hy and @p y.
 *    @llrref{LLRQ_LIBM_E_POWF___IEEE754_POWF_01},
 *    @llrref{LLRQ_LIBM_E_POWF___IEEE754_POWF_02},
 *    @llrref{LLRQ_LIBM_E_POWF___IEEE754_POWF_03},
 *    @llrref{LLRQ_LIBM_E_POWF___IEEE754_POWF_04},
 *    @llrref{LLRQ_LIBM_E_POWF___IEEE754_POWF_05},
 *    @llrref{LLRQ_LIBM_E_POWF___IEEE754_POWF_06},
 *    @llrref{LLRQ_LIBM_E_POWF___IEEE754_POWF_07},
 *    @llrref{LLRQ_LIBM_E_POWF___IEEE754_POWF_08},
 *    @llrref{LLRQ_LIBM_E_POWF___IEEE754_POWF_09},
 *    @llrref{LLRQ_LIBM_E_POWF___IEEE754_POWF_10},
 *    @llrref{LLRQ_LIBM_E_POWF___IEEE754_POWF_11},
 *    @llrref{LLRQ_LIBM_E_POWF___IEEE754_POWF_12},
 *    @llrref{LLRQ_LIBM_E_POWF___IEEE754_POWF_13},
 *    @llrref{LLRQ_LIBM_E_POWF___IEEE754_POWF_14},
 *    @llrref{LLRQ_LIBM_E_POWF___IEEE754_POWF_15},
 *    @llrref{LLRQ_LIBM_E_POWF___IEEE754_POWF_16},
 *    @llrref{LLRQ_LIBM_E_POWF___IEEE754_POWF_17},
 *    @llrref{LLRQ_LIBM_E_POWF___IEEE754_POWF_18},
 *    @llrref{LLRQ_LIBM_E_POWF___IEEE754_POWF_19},
 *    @llrref{LLRQ_LIBM_E_POWF___IEEE754_POWF_20},
 *    @llrref{LLRQ_LIBM_E_POWF___IEEE754_POWF_21},
 *    @llrref{LLRQ_LIBM_E_POWF___IEEE754_POWF_22},
 *    @llrref{LLRQ_LIBM_E_POWF___IEEE754_POWF_23},
 *    @llrref{LLRQ_LIBM_E_POWF___IEEE754_POWF_24},
 *    @llrref{LLRQ_LIBM_E_POWF___IEEE754_POWF_25},
 *    @llrref{LLRQ_LIBM_E_POWF___IEEE754_POWF_26},
 *    @llrref{LLRQ_LIBM_E_POWF___IEEE754_POWF_27},
 *    @llrref{LLRQ_LIBM_E_POWF___IEEE754_POWF_28},
 *    @llrref{LLRQ_LIBM_E_POWF___IEEE754_POWF_29},
 *    @llrref{LLRQ_LIBM_E_POWF___IEEE754_POWF_30},
 *    @llrref{LLRQ_LIBM_E_POWF___IEEE754_POWF_31},
 *    @llrref{LLRQ_LIBM_E_POWF___IEEE754_POWF_32},
 *    @llrref{LLRQ_LIBM_E_POWF___IEEE754_POWF_33},
 *    @llrref{LLRQ_LIBM_E_POWF___IEEE754_POWF_34},
 *    @llrref{LLRQ_LIBM_E_POWF___IEEE754_POWF_35},
 *    @llrref{LLRQ_LIBM_E_POWF___IEEE754_POWF_36},
 *    @llrref{LLRQ_LIBM_E_POWF___IEEE754_POWF_37},
 *    @llrref{LLRQ_LIBM_E_POWF___IEEE754_POWF_38},
 *    @llrref{LLRQ_LIBM_E_POWF___IEEE754_POWF_39},
 *    @llrref{LLRQ_LIBM_E_POWF___IEEE754_POWF_40},
 *    @llrref{LLRQ_LIBM_E_POWF___IEEE754_POWF_41},
 *    @llrref{LLRQ_LIBM_E_POWF___IEEE754_POWF_42},
 *    @llrref{LLRQ_LIBM_E_POWF___IEEE754_POWF_43}
 * 3. Set @p ix to @p{hx & 0x7fffffff}.
 *    @llrref{LLRQ_LIBM_E_POWF___IEEE754_POWF_01},
 *    @llrref{LLRQ_LIBM_E_POWF___IEEE754_POWF_02},
 *    @llrref{LLRQ_LIBM_E_POWF___IEEE754_POWF_03},
 *    @llrref{LLRQ_LIBM_E_POWF___IEEE754_POWF_04},
 *    @llrref{LLRQ_LIBM_E_POWF___IEEE754_POWF_05},
 *    @llrref{LLRQ_LIBM_E_POWF___IEEE754_POWF_06},
 *    @llrref{LLRQ_LIBM_E_POWF___IEEE754_POWF_07},
 *    @llrref{LLRQ_LIBM_E_POWF___IEEE754_POWF_08},
 *    @llrref{LLRQ_LIBM_E_POWF___IEEE754_POWF_09},
 *    @llrref{LLRQ_LIBM_E_POWF___IEEE754_POWF_10},
 *    @llrref{LLRQ_LIBM_E_POWF___IEEE754_POWF_11},
 *    @llrref{LLRQ_LIBM_E_POWF___IEEE754_POWF_12},
 *    @llrref{LLRQ_LIBM_E_POWF___IEEE754_POWF_13},
 *    @llrref{LLRQ_LIBM_E_POWF___IEEE754_POWF_14},
 *    @llrref{LLRQ_LIBM_E_POWF___IEEE754_POWF_15},
 *    @llrref{LLRQ_LIBM_E_POWF___IEEE754_POWF_16},
 *    @llrref{LLRQ_LIBM_E_POWF___IEEE754_POWF_17},
 *    @llrref{LLRQ_LIBM_E_POWF___IEEE754_POWF_18},
 *    @llrref{LLRQ_LIBM_E_POWF___IEEE754_POWF_19},
 *    @llrref{LLRQ_LIBM_E_POWF___IEEE754_POWF_20},
 *    @llrref{LLRQ_LIBM_E_POWF___IEEE754_POWF_21},
 *    @llrref{LLRQ_LIBM_E_POWF___IEEE754_POWF_22},
 *    @llrref{LLRQ_LIBM_E_POWF___IEEE754_POWF_23},
 *    @llrref{LLRQ_LIBM_E_POWF___IEEE754_POWF_24},
 *    @llrref{LLRQ_LIBM_E_POWF___IEEE754_POWF_25},
 *    @llrref{LLRQ_LIBM_E_POWF___IEEE754_POWF_26},
 *    @llrref{LLRQ_LIBM_E_POWF___IEEE754_POWF_27},
 *    @llrref{LLRQ_LIBM_E_POWF___IEEE754_POWF_28},
 *    @llrref{LLRQ_LIBM_E_POWF___IEEE754_POWF_29},
 *    @llrref{LLRQ_LIBM_E_POWF___IEEE754_POWF_30},
 *    @llrref{LLRQ_LIBM_E_POWF___IEEE754_POWF_31},
 *    @llrref{LLRQ_LIBM_E_POWF___IEEE754_POWF_32},
 *    @llrref{LLRQ_LIBM_E_POWF___IEEE754_POWF_33},
 *    @llrref{LLRQ_LIBM_E_POWF___IEEE754_POWF_34},
 *    @llrref{LLRQ_LIBM_E_POWF___IEEE754_POWF_35},
 *    @llrref{LLRQ_LIBM_E_POWF___IEEE754_POWF_36},
 *    @llrref{LLRQ_LIBM_E_POWF___IEEE754_POWF_37},
 *    @llrref{LLRQ_LIBM_E_POWF___IEEE754_POWF_38},
 *    @llrref{LLRQ_LIBM_E_POWF___IEEE754_POWF_39},
 *    @llrref{LLRQ_LIBM_E_POWF___IEEE754_POWF_40},
 *    @llrref{LLRQ_LIBM_E_POWF___IEEE754_POWF_41},
 *    @llrref{LLRQ_LIBM_E_POWF___IEEE754_POWF_42},
 *    @llrref{LLRQ_LIBM_E_POWF___IEEE754_POWF_43}
 * 4. Set @p iy to @p{hy & 0x7fffffff}.
 *    @llrref{LLRQ_LIBM_E_POWF___IEEE754_POWF_01},
 *    @llrref{LLRQ_LIBM_E_POWF___IEEE754_POWF_02},
 *    @llrref{LLRQ_LIBM_E_POWF___IEEE754_POWF_03},
 *    @llrref{LLRQ_LIBM_E_POWF___IEEE754_POWF_04},
 *    @llrref{LLRQ_LIBM_E_POWF___IEEE754_POWF_05},
 *    @llrref{LLRQ_LIBM_E_POWF___IEEE754_POWF_06},
 *    @llrref{LLRQ_LIBM_E_POWF___IEEE754_POWF_07},
 *    @llrref{LLRQ_LIBM_E_POWF___IEEE754_POWF_08},
 *    @llrref{LLRQ_LIBM_E_POWF___IEEE754_POWF_09},
 *    @llrref{LLRQ_LIBM_E_POWF___IEEE754_POWF_10},
 *    @llrref{LLRQ_LIBM_E_POWF___IEEE754_POWF_11},
 *    @llrref{LLRQ_LIBM_E_POWF___IEEE754_POWF_12},
 *    @llrref{LLRQ_LIBM_E_POWF___IEEE754_POWF_13},
 *    @llrref{LLRQ_LIBM_E_POWF___IEEE754_POWF_14},
 *    @llrref{LLRQ_LIBM_E_POWF___IEEE754_POWF_15},
 *    @llrref{LLRQ_LIBM_E_POWF___IEEE754_POWF_16},
 *    @llrref{LLRQ_LIBM_E_POWF___IEEE754_POWF_17},
 *    @llrref{LLRQ_LIBM_E_POWF___IEEE754_POWF_18},
 *    @llrref{LLRQ_LIBM_E_POWF___IEEE754_POWF_19},
 *    @llrref{LLRQ_LIBM_E_POWF___IEEE754_POWF_20},
 *    @llrref{LLRQ_LIBM_E_POWF___IEEE754_POWF_21},
 *    @llrref{LLRQ_LIBM_E_POWF___IEEE754_POWF_22},
 *    @llrref{LLRQ_LIBM_E_POWF___IEEE754_POWF_23},
 *    @llrref{LLRQ_LIBM_E_POWF___IEEE754_POWF_24},
 *    @llrref{LLRQ_LIBM_E_POWF___IEEE754_POWF_25},
 *    @llrref{LLRQ_LIBM_E_POWF___IEEE754_POWF_26},
 *    @llrref{LLRQ_LIBM_E_POWF___IEEE754_POWF_27},
 *    @llrref{LLRQ_LIBM_E_POWF___IEEE754_POWF_28},
 *    @llrref{LLRQ_LIBM_E_POWF___IEEE754_POWF_29},
 *    @llrref{LLRQ_LIBM_E_POWF___IEEE754_POWF_30},
 *    @llrref{LLRQ_LIBM_E_POWF___IEEE754_POWF_31},
 *    @llrref{LLRQ_LIBM_E_POWF___IEEE754_POWF_32},
 *    @llrref{LLRQ_LIBM_E_POWF___IEEE754_POWF_33},
 *    @llrref{LLRQ_LIBM_E_POWF___IEEE754_POWF_34},
 *    @llrref{LLRQ_LIBM_E_POWF___IEEE754_POWF_35},
 *    @llrref{LLRQ_LIBM_E_POWF___IEEE754_POWF_36},
 *    @llrref{LLRQ_LIBM_E_POWF___IEEE754_POWF_37},
 *    @llrref{LLRQ_LIBM_E_POWF___IEEE754_POWF_38},
 *    @llrref{LLRQ_LIBM_E_POWF___IEEE754_POWF_39},
 *    @llrref{LLRQ_LIBM_E_POWF___IEEE754_POWF_40},
 *    @llrref{LLRQ_LIBM_E_POWF___IEEE754_POWF_41},
 *    @llrref{LLRQ_LIBM_E_POWF___IEEE754_POWF_42},
 *    @llrref{LLRQ_LIBM_E_POWF___IEEE754_POWF_43}
 * 5. If @p iy is equal to @p 0: @llrref{LLRQ_LIBM_E_POWF___IEEE754_POWF_01}
 *    1. Return @p one.
 * 6. If @p hx is equal to @p{0x3f800000}:
 *    @llrref{LLRQ_LIBM_E_POWF___IEEE754_POWF_02}
 *    1. Return @p one.
 * 7. If @p ix is greater than @p{0x7f800000} or @p iy is greater than
 *    @p{0x7f800000}: @llrref{LLRQ_LIBM_E_POWF___IEEE754_POWF_03}
 *    1. Return @p{x + y}.
 * 8. Set @p yisint to @p 0. @llrref{LLRQ_LIBM_E_POWF___IEEE754_POWF_04},
 *    @llrref{LLRQ_LIBM_E_POWF___IEEE754_POWF_05},
 *    @llrref{LLRQ_LIBM_E_POWF___IEEE754_POWF_06}
 * 9. If @p hx is less than @p 0: @llrref{LLRQ_LIBM_E_POWF___IEEE754_POWF_04},
 *    @llrref{LLRQ_LIBM_E_POWF___IEEE754_POWF_05},
 *    @llrref{LLRQ_LIBM_E_POWF___IEEE754_POWF_06}
 *    1. If @p iy is greater than or equal to @p{0x4b800000}:
 *       @llrref{LLRQ_LIBM_E_POWF___IEEE754_POWF_04}
 *       1. Set @p yisint to @p 2.
 *    2. Otherwise, if @p iy is greater than or equal to @p{0x3f800000}:
 *       @llrref{LLRQ_LIBM_E_POWF___IEEE754_POWF_05},
 *       @llrref{LLRQ_LIBM_E_POWF___IEEE754_POWF_06}
 *       1. Set @p k to @p{(iy >> 23) - 0x7f}.
 *       2. Set @p j to @p{iy >> (23 - k)}.
 *       3. If @p{(j << (23 - k))} is equal to @p iy:
 *          @llrref{LLRQ_LIBM_E_POWF___IEEE754_POWF_05}
 *          1. Set @p yisint to @p{2 - (j & 1)}.
 * 10. If @p iy is equal to @p{0x7f800000}:
 *     @llrref{LLRQ_LIBM_E_POWF___IEEE754_POWF_07},
 *     @llrref{LLRQ_LIBM_E_POWF___IEEE754_POWF_08},
 *     @llrref{LLRQ_LIBM_E_POWF___IEEE754_POWF_09},
 *     @llrref{LLRQ_LIBM_E_POWF___IEEE754_POWF_40},
 *     @llrref{LLRQ_LIBM_E_POWF___IEEE754_POWF_41}
 *     1. If @p ix is equal to @p{0x3f800000}:
 *        @llrref{LLRQ_LIBM_E_POWF___IEEE754_POWF_07}
 *        1. Return @p one.
 *     2. Otherwise, if @p ix is greater than @p{0x3f800000}:
 *        @llrref{LLRQ_LIBM_E_POWF___IEEE754_POWF_08},
 *        @llrref{LLRQ_LIBM_E_POWF___IEEE754_POWF_40}
 *        1. If @p hy is greater than or equal to @p 0:
 *           @llrref{LLRQ_LIBM_E_POWF___IEEE754_POWF_08}
 *           1. Return @p y.
 *        2. Otherwise: @llrref{LLRQ_LIBM_E_POWF___IEEE754_POWF_40}
 *           1. Return @p zero.
 *     3. Otherwise: @llrref{LLRQ_LIBM_E_POWF___IEEE754_POWF_09},
 *        @llrref{LLRQ_LIBM_E_POWF___IEEE754_POWF_41}
 *        1. If @p hy is less than @p 0:
 *           @llrref{LLRQ_LIBM_E_POWF___IEEE754_POWF_09}
 *           1. Return @p{-y}.
 *        2. Otherwise: @llrref{LLRQ_LIBM_E_POWF___IEEE754_POWF_41}
 *           1. Return @p zero.
 * 11. If @p iy is equal to @p{0x3f800000}:
 *     @llrref{LLRQ_LIBM_E_POWF___IEEE754_POWF_10},
 *     @llrref{LLRQ_LIBM_E_POWF___IEEE754_POWF_11}
 *     1. If @p hy is less than @p 0:
 *        @llrref{LLRQ_LIBM_E_POWF___IEEE754_POWF_10}
 *        1. Return @p{one / x}.
 *     2. Otherwise: @llrref{LLRQ_LIBM_E_POWF___IEEE754_POWF_11}
 *        1. Return @p x.
 * 12. If @p hy is equal to @p{0x40000000}:
 *     @llrref{LLRQ_LIBM_E_POWF___IEEE754_POWF_12}
 *     1. Return @p{x * x}.
 * 13. If @p hy is equal to @p{0x3f000000}:
 *     @llrref{LLRQ_LIBM_E_POWF___IEEE754_POWF_13}
 *     1. If @p hx is greater than or equal to @p 0:
 *        1. Call @p{__ieee754_sqrtf()} with the argument @p x, and return its
 *           result.
 * 14. Call @p fabsf() with the argument @p x, and store the result in @p ax.
 *     @llrref{LLRQ_LIBM_E_POWF___IEEE754_POWF_14},
 *     @llrref{LLRQ_LIBM_E_POWF___IEEE754_POWF_19},
 *     @llrref{LLRQ_LIBM_E_POWF___IEEE754_POWF_20},
 *     @llrref{LLRQ_LIBM_E_POWF___IEEE754_POWF_21},
 *     @llrref{LLRQ_LIBM_E_POWF___IEEE754_POWF_22},
 *     @llrref{LLRQ_LIBM_E_POWF___IEEE754_POWF_23},
 *     @llrref{LLRQ_LIBM_E_POWF___IEEE754_POWF_24},
 *     @llrref{LLRQ_LIBM_E_POWF___IEEE754_POWF_25},
 *     @llrref{LLRQ_LIBM_E_POWF___IEEE754_POWF_26},
 *     @llrref{LLRQ_LIBM_E_POWF___IEEE754_POWF_27},
 *     @llrref{LLRQ_LIBM_E_POWF___IEEE754_POWF_28},
 *     @llrref{LLRQ_LIBM_E_POWF___IEEE754_POWF_29},
 *     @llrref{LLRQ_LIBM_E_POWF___IEEE754_POWF_30},
 *     @llrref{LLRQ_LIBM_E_POWF___IEEE754_POWF_31},
 *     @llrref{LLRQ_LIBM_E_POWF___IEEE754_POWF_32},
 *     @llrref{LLRQ_LIBM_E_POWF___IEEE754_POWF_33},
 *     @llrref{LLRQ_LIBM_E_POWF___IEEE754_POWF_34},
 *     @llrref{LLRQ_LIBM_E_POWF___IEEE754_POWF_35},
 *     @llrref{LLRQ_LIBM_E_POWF___IEEE754_POWF_36},
 *     @llrref{LLRQ_LIBM_E_POWF___IEEE754_POWF_37},
 *     @llrref{LLRQ_LIBM_E_POWF___IEEE754_POWF_38},
 *     @llrref{LLRQ_LIBM_E_POWF___IEEE754_POWF_39},
 *     @llrref{LLRQ_LIBM_E_POWF___IEEE754_POWF_42},
 *     @llrref{LLRQ_LIBM_E_POWF___IEEE754_POWF_43}
 * 15. If @p ix is equal to @p{0x7f800000} or @p ix is equal to @p 0 or @p ix is
 *     equal to @p{0x3f800000}: @llrref{LLRQ_LIBM_E_POWF___IEEE754_POWF_14},
 *     @llrref{LLRQ_LIBM_E_POWF___IEEE754_POWF_15},
 *     @llrref{LLRQ_LIBM_E_POWF___IEEE754_POWF_16},
 *     @llrref{LLRQ_LIBM_E_POWF___IEEE754_POWF_17},
 *     @llrref{LLRQ_LIBM_E_POWF___IEEE754_POWF_18}
 *     1. Set @p z to @p ax. @llrref{LLRQ_LIBM_E_POWF___IEEE754_POWF_14}
 *     2. If @p hy is less than @p 0:
 *        @llrref{LLRQ_LIBM_E_POWF___IEEE754_POWF_14}
 *        1. Set @p z to @p{one / z}.
 *     3. If @p hx is less than @p 0:
 *        @llrref{LLRQ_LIBM_E_POWF___IEEE754_POWF_15},
 *        @llrref{LLRQ_LIBM_E_POWF___IEEE754_POWF_16},
 *        @llrref{LLRQ_LIBM_E_POWF___IEEE754_POWF_17},
 *        @llrref{LLRQ_LIBM_E_POWF___IEEE754_POWF_18}
 *        1. If @p{((ix - 0x3f800000) | yisint)} is equal to @p 0:
 *           @llrref{LLRQ_LIBM_E_POWF___IEEE754_POWF_15}
 *           1. Set @p z to @p{(z - z) / (z - z)}.
 *        2. Otherwise, if @p yisint is equal to @p 1:
 *           @llrref{LLRQ_LIBM_E_POWF___IEEE754_POWF_16},
 *           @llrref{LLRQ_LIBM_E_POWF___IEEE754_POWF_17}
 *           1. Set @p z to @p{-z}.
 *     4. Return @p z. @llrref{LLRQ_LIBM_E_POWF___IEEE754_POWF_14}
 * 16. Set @p n to @p{((uint32_t)hx >> 31) - 1}.
 *     @llrref{LLRQ_LIBM_E_POWF___IEEE754_POWF_19},
 *     @llrref{LLRQ_LIBM_E_POWF___IEEE754_POWF_20},
 *     @llrref{LLRQ_LIBM_E_POWF___IEEE754_POWF_21},
 *     @llrref{LLRQ_LIBM_E_POWF___IEEE754_POWF_22},
 *     @llrref{LLRQ_LIBM_E_POWF___IEEE754_POWF_23},
 *     @llrref{LLRQ_LIBM_E_POWF___IEEE754_POWF_24},
 *     @llrref{LLRQ_LIBM_E_POWF___IEEE754_POWF_25},
 *     @llrref{LLRQ_LIBM_E_POWF___IEEE754_POWF_26},
 *     @llrref{LLRQ_LIBM_E_POWF___IEEE754_POWF_27},
 *     @llrref{LLRQ_LIBM_E_POWF___IEEE754_POWF_28},
 *     @llrref{LLRQ_LIBM_E_POWF___IEEE754_POWF_29},
 *     @llrref{LLRQ_LIBM_E_POWF___IEEE754_POWF_30},
 *     @llrref{LLRQ_LIBM_E_POWF___IEEE754_POWF_31},
 *     @llrref{LLRQ_LIBM_E_POWF___IEEE754_POWF_32},
 *     @llrref{LLRQ_LIBM_E_POWF___IEEE754_POWF_33},
 *     @llrref{LLRQ_LIBM_E_POWF___IEEE754_POWF_34},
 *     @llrref{LLRQ_LIBM_E_POWF___IEEE754_POWF_35},
 *     @llrref{LLRQ_LIBM_E_POWF___IEEE754_POWF_36},
 *     @llrref{LLRQ_LIBM_E_POWF___IEEE754_POWF_37},
 *     @llrref{LLRQ_LIBM_E_POWF___IEEE754_POWF_38},
 *     @llrref{LLRQ_LIBM_E_POWF___IEEE754_POWF_39},
 *     @llrref{LLRQ_LIBM_E_POWF___IEEE754_POWF_42},
 *     @llrref{LLRQ_LIBM_E_POWF___IEEE754_POWF_43}
 * 17. If @p{(n | yisint)} is equal to @p 0:
 *     @llrref{LLRQ_LIBM_E_POWF___IEEE754_POWF_19}
 *     1. Return @p{(x - x) / (x - x)}.
 * 18. Set @p sn to @p one. @llrref{LLRQ_LIBM_E_POWF___IEEE754_POWF_20}
 * 19. If @p{(n | (yisint - 1))} is equal to @p 0:
 *     @llrref{LLRQ_LIBM_E_POWF___IEEE754_POWF_20}
 *     1. Set @p sn to @p{-one}.
 * 20. If @p iy is greater than @p{0x4d000000}:
 *     @llrref{LLRQ_LIBM_E_POWF___IEEE754_POWF_21},
 *     @llrref{LLRQ_LIBM_E_POWF___IEEE754_POWF_22},
 *     @llrref{LLRQ_LIBM_E_POWF___IEEE754_POWF_23},
 *     @llrref{LLRQ_LIBM_E_POWF___IEEE754_POWF_42},
 *     @llrref{LLRQ_LIBM_E_POWF___IEEE754_POWF_43}
 *     1. If @p ix is less than @p{0x3f7ffff6}:
 *        @llrref{LLRQ_LIBM_E_POWF___IEEE754_POWF_21},
 *        @llrref{LLRQ_LIBM_E_POWF___IEEE754_POWF_42}
 *        1. If @p hy is less than @p 0:
 *           @llrref{LLRQ_LIBM_E_POWF___IEEE754_POWF_21}
 *           1. Return @p{sn * huge * huge}.
 *        2. Otherwise: @llrref{LLRQ_LIBM_E_POWF___IEEE754_POWF_42}
 *           1. Return @p{sn * tiny * tiny}.
 *     2. If @p ix is greater than @p{0x3f800007}:
 *        @llrref{LLRQ_LIBM_E_POWF___IEEE754_POWF_22},
 *        @llrref{LLRQ_LIBM_E_POWF___IEEE754_POWF_43}
 *        1. If @p hy is greater than @p 0:
 *           @llrref{LLRQ_LIBM_E_POWF___IEEE754_POWF_22}
 *           1. Return @p{sn * huge * huge}.
 *        2. Otherwise: @llrref{LLRQ_LIBM_E_POWF___IEEE754_POWF_43}
 *           1. Return @p{sn * tiny * tiny}.
 *     3. Set @p t to @p{ax - 1}. @llrref{LLRQ_LIBM_E_POWF___IEEE754_POWF_23}
 *     4. Set @p w to @p{(t * t) * (half - t * (thrd - t * qrtr))}.
 *        @llrref{LLRQ_LIBM_E_POWF___IEEE754_POWF_23}
 *     5. Set @p u to @p{ivln2_h * t}.
 *        @llrref{LLRQ_LIBM_E_POWF___IEEE754_POWF_23}
 *     6. Set @p v to @p{t * ivln2_l - w * ivln2}.
 *        @llrref{LLRQ_LIBM_E_POWF___IEEE754_POWF_23}
 *     7. Set @p t1 to @p{u + v}. @llrref{LLRQ_LIBM_E_POWF___IEEE754_POWF_23}
 *     8. Use the macro @p GET_FLOAT_WORD() with the arguments @p is and @p t1.
 *        @llrref{LLRQ_LIBM_E_POWF___IEEE754_POWF_23}
 *     9. Use the macro @p SET_FLOAT_WORD() with the arguments @p t1 and
 *        @p{is & 0xfffff000}. @llrref{LLRQ_LIBM_E_POWF___IEEE754_POWF_23}
 *     10. Set @p t2 to @p{v - (t1 - u)}.
 *         @llrref{LLRQ_LIBM_E_POWF___IEEE754_POWF_23}
 * 21. Otherwise: @llrref{LLRQ_LIBM_E_POWF___IEEE754_POWF_24},
 *     @llrref{LLRQ_LIBM_E_POWF___IEEE754_POWF_25},
 *     @llrref{LLRQ_LIBM_E_POWF___IEEE754_POWF_26},
 *     @llrref{LLRQ_LIBM_E_POWF___IEEE754_POWF_27},
 *     @llrref{LLRQ_LIBM_E_POWF___IEEE754_POWF_28},
 *     @llrref{LLRQ_LIBM_E_POWF___IEEE754_POWF_29}
 *     1. Set @p n to @p 0. @llrref{LLRQ_LIBM_E_POWF___IEEE754_POWF_24},
 *        @llrref{LLRQ_LIBM_E_POWF___IEEE754_POWF_25}
 *     2. If @p ix is less than @p{0x00800000}:
 *        @llrref{LLRQ_LIBM_E_POWF___IEEE754_POWF_24}
 *        1. Multiply @p ax by @p two24.
 *        2. Subtract @p 24 from @p n.
 *        3. Use the macro @p GET_FLOAT_WORD() with the arguments @p ix and
 *           @p ax.
 *     3. Add @p{((ix) >> 23) - 0x7f} to @p n.
 *        @llrref{LLRQ_LIBM_E_POWF___IEEE754_POWF_25}
 *     4. Set @p j to @p{ix & 0x007fffff}.
 *        @llrref{LLRQ_LIBM_E_POWF___IEEE754_POWF_25}
 *     5. Set @p ix to @p{j | 0x3f800000}.
 *        @llrref{LLRQ_LIBM_E_POWF___IEEE754_POWF_25}
 *     6. If @p j is less than or equal to @p{0x1cc471}:
 *        @llrref{LLRQ_LIBM_E_POWF___IEEE754_POWF_26}
 *        1. Set @p k to @p 0.
 *     7. Otherwise, if @p j is less than @p{0x5db3d7}:
 *        @llrref{LLRQ_LIBM_E_POWF___IEEE754_POWF_27}
 *        1. Set @p k to @p 1.
 *     8. Otherwise: @llrref{LLRQ_LIBM_E_POWF___IEEE754_POWF_28}
 *        1. Set @p k to @p 0.
 *        2. Add @p 1 to @p n.
 *        3. Subtract @p{0x00800000} from @p ix.
 *     9. Use the macro @p SET_FLOAT_WORD() with the arguments @p ax and @p ix.
 *        @llrref{LLRQ_LIBM_E_POWF___IEEE754_POWF_29}
 *     10. Set @p u to @p{ax - bp[k]}.
 *         @llrref{LLRQ_LIBM_E_POWF___IEEE754_POWF_29}
 *     11. Set @p v to @p{one / (ax + bp[k])}.
 *         @llrref{LLRQ_LIBM_E_POWF___IEEE754_POWF_29}
 *     12. Set @p s to @p{u * v}. @llrref{LLRQ_LIBM_E_POWF___IEEE754_POWF_29}
 *     13. Set @p s_h to @p s. @llrref{LLRQ_LIBM_E_POWF___IEEE754_POWF_29}
 *     14. Use the macro @p GET_FLOAT_WORD() with the arguments @p is and
 *         @p s_h. @llrref{LLRQ_LIBM_E_POWF___IEEE754_POWF_29}
 *     15. Use the macro @p SET_FLOAT_WORD() with the arguments @p s_h and
 *         @p{is & 0xfffff000}. @llrref{LLRQ_LIBM_E_POWF___IEEE754_POWF_29}
 *     16. Set @p is to @p{((ix >> 1) & 0xfffff000) | 0x20000000}.
 *         @llrref{LLRQ_LIBM_E_POWF___IEEE754_POWF_29}
 *     17. Use the macro @p SET_FLOAT_WORD() with the arguments @p t_h and
 *         @p{is + 0x00400000 + (k << 21)}.
 *         @llrref{LLRQ_LIBM_E_POWF___IEEE754_POWF_29}
 *     18. Set @p t_l to @p{ax - (t_h - bp[k])}.
 *         @llrref{LLRQ_LIBM_E_POWF___IEEE754_POWF_29}
 *     19. Set @p s_l to @p{v * ((u - s_h * t_h) - s_h * t_l)}.
 *         @llrref{LLRQ_LIBM_E_POWF___IEEE754_POWF_29}
 *     20. Set @p s2 to @p{s * s}. @llrref{LLRQ_LIBM_E_POWF___IEEE754_POWF_29}
 *     21. Set @p r to @p{s2 * s2 * (L1 + s2 * (L2 + s2 * (L3 + s2 * (L4 + s2 *
 *         (L5 + s2 * L6)))))}. @llrref{LLRQ_LIBM_E_POWF___IEEE754_POWF_29}
 *     22. Add @p{s_l * (s_h + s)} to @p r.
 *         @llrref{LLRQ_LIBM_E_POWF___IEEE754_POWF_29}
 *     23. Set @p s2 to @p{s_h * s_h}.
 *         @llrref{LLRQ_LIBM_E_POWF___IEEE754_POWF_29}
 *     24. Set @p t_h to @p{3 + s2 + r}.
 *         @llrref{LLRQ_LIBM_E_POWF___IEEE754_POWF_29}
 *     25. Use the macro @p GET_FLOAT_WORD() with the arguments @p is and
 *         @p t_h. @llrref{LLRQ_LIBM_E_POWF___IEEE754_POWF_29}
 *     26. Use the macro @p SET_FLOAT_WORD() with the arguments @p t_h and
 *         @p{is & 0xfffff000}. @llrref{LLRQ_LIBM_E_POWF___IEEE754_POWF_29}
 *     27. Set @p t_l to @p{r - ((t_h - 3) - s2)}.
 *         @llrref{LLRQ_LIBM_E_POWF___IEEE754_POWF_29}
 *     28. Set @p u to @p{s_h * t_h}.
 *         @llrref{LLRQ_LIBM_E_POWF___IEEE754_POWF_29}
 *     29. Set @p v to @p{s_l * t_h + t_l * s}.
 *         @llrref{LLRQ_LIBM_E_POWF___IEEE754_POWF_29}
 *     30. Set @p p_h to @p{u + v}. @llrref{LLRQ_LIBM_E_POWF___IEEE754_POWF_29}
 *     31. Use the macro @p GET_FLOAT_WORD() with the arguments @p is and
 *         @p p_h. @llrref{LLRQ_LIBM_E_POWF___IEEE754_POWF_29}
 *     32. Use the macro @p SET_FLOAT_WORD() with the arguments @p p_h and
 *         @p{is & 0xfffff000}. @llrref{LLRQ_LIBM_E_POWF___IEEE754_POWF_29}
 *     33. Set @p p_l to @p{v - (p_h - u)}.
 *         @llrref{LLRQ_LIBM_E_POWF___IEEE754_POWF_29}
 *     34. Set @p z_h to @p{cp_h * p_h}.
 *         @llrref{LLRQ_LIBM_E_POWF___IEEE754_POWF_29}
 *     35. Set @p z_l to @p{cp_l * p_h + p_l * cp + dp_l[k]}.
 *         @llrref{LLRQ_LIBM_E_POWF___IEEE754_POWF_29}
 *     36. Set @p t to @p n. @llrref{LLRQ_LIBM_E_POWF___IEEE754_POWF_29}
 *     37. Set @p t1 to @p{(((z_h + z_l) + dp_h[k]) + t)}.
 *         @llrref{LLRQ_LIBM_E_POWF___IEEE754_POWF_29}
 *     38. Use the macro @p GET_FLOAT_WORD() with the arguments @p is and @p t1.
 *         @llrref{LLRQ_LIBM_E_POWF___IEEE754_POWF_29}
 *     39. Use the macro @p SET_FLOAT_WORD() with the arguments @p t1 and
 *         @p{is & 0xfffff000}. @llrref{LLRQ_LIBM_E_POWF___IEEE754_POWF_29}
 *     40. Set @p t2 to @p{z_l - (((t1 - t) - dp_h[k]) - z_h)}.
 *         @llrref{LLRQ_LIBM_E_POWF___IEEE754_POWF_29}
 * 22. Use the macro @p GET_FLOAT_WORD() with the arguments @p is and @p y.
 *     @llrref{LLRQ_LIBM_E_POWF___IEEE754_POWF_30}
 * 23. Use the macro @p SET_FLOAT_WORD() with the arguments @p yy1 and
 *     @p{is & 0xfffff000}. @llrref{LLRQ_LIBM_E_POWF___IEEE754_POWF_30}
 * 24. Set @p p_l to @p{(y - yy1) * t1 + y * t2}.
 *     @llrref{LLRQ_LIBM_E_POWF___IEEE754_POWF_30}
 * 25. Set @p p_h to @p{yy1 * t1}. @llrref{LLRQ_LIBM_E_POWF___IEEE754_POWF_30}
 * 26. Set @p z to @p{p_l + p_h}. @llrref{LLRQ_LIBM_E_POWF___IEEE754_POWF_30}
 * 27. Use the macro @p GET_FLOAT_WORD() with the arguments @p j and @p z.
 *     @llrref{LLRQ_LIBM_E_POWF___IEEE754_POWF_30}
 * 28. If @p j is greater than @p{0x43000000}:
 *     @llrref{LLRQ_LIBM_E_POWF___IEEE754_POWF_31}
 *     1. Return @p{sn * huge * huge}.
 * 29. Otherwise, if @p j is equal to @p{0x43000000}:
 *     @llrref{LLRQ_LIBM_E_POWF___IEEE754_POWF_32}
 *     1. If @p{p_l + ovt} is greater than @p{z - p_h}:
 *        1. Return @p{sn * huge * huge}.
 * 30. Otherwise, if @p{(j & 0x7fffffff)} is greater than @p{0x43160000}:
 *     @llrref{LLRQ_LIBM_E_POWF___IEEE754_POWF_33}
 *     1. Return @p{sn * tiny * tiny}.
 * 31. Otherwise, if @p{(uint32_t)j} is equal to @p{0xc3160000}:
 *     @llrref{LLRQ_LIBM_E_POWF___IEEE754_POWF_34}
 *     1. If @p p_l is less than or equal to @p{z - p_h}:
 *        1. Return @p{sn * tiny * tiny}.
 * 32. Set @p i to @p{j & 0x7fffffff}.
 *     @llrref{LLRQ_LIBM_E_POWF___IEEE754_POWF_35},
 *     @llrref{LLRQ_LIBM_E_POWF___IEEE754_POWF_36}
 * 33. Set @p k to @p{(i >> 23) - 0x7f}.
 *     @llrref{LLRQ_LIBM_E_POWF___IEEE754_POWF_35}
 * 34. Set @p n to @p 0. @llrref{LLRQ_LIBM_E_POWF___IEEE754_POWF_35},
 *     @llrref{LLRQ_LIBM_E_POWF___IEEE754_POWF_36}
 * 35. If @p i is greater than @p{0x3f000000}:
 *     @llrref{LLRQ_LIBM_E_POWF___IEEE754_POWF_35},
 *     @llrref{LLRQ_LIBM_E_POWF___IEEE754_POWF_36}
 *     1. Set @p n to @p{j + (0x00800000 >> (k + 1))}.
 *        @llrref{LLRQ_LIBM_E_POWF___IEEE754_POWF_35}
 *     2. Set @p k to @p{((n & 0x7fffffff) >> 23) - 0x7f}.
 *        @llrref{LLRQ_LIBM_E_POWF___IEEE754_POWF_35}
 *     3. Use the macro @p SET_FLOAT_WORD() with the arguments @p t and
 *        @p{n & ~(0x007fffff >> k)}.
 *        @llrref{LLRQ_LIBM_E_POWF___IEEE754_POWF_35}
 *     4. Set @p n to @p{((n & 0x007fffff) | 0x00800000) >> (23 - k)}.
 *        @llrref{LLRQ_LIBM_E_POWF___IEEE754_POWF_35}
 *     5. If @p j is less than @p 0: @llrref{LLRQ_LIBM_E_POWF___IEEE754_POWF_35}
 *        1. Set @p n to @p{-n}.
 *     6. Subtract @p t from @p p_h. @llrref{LLRQ_LIBM_E_POWF___IEEE754_POWF_35}
 * 36. Set @p t to @p{p_l + p_h}. @llrref{LLRQ_LIBM_E_POWF___IEEE754_POWF_37}
 * 37. Use the macro @p GET_FLOAT_WORD() with the arguments @p is and @p t.
 *     @llrref{LLRQ_LIBM_E_POWF___IEEE754_POWF_37}
 * 38. Use the macro @p SET_FLOAT_WORD() with the arguments @p t and
 *     @p{is & 0xffff8000}. @llrref{LLRQ_LIBM_E_POWF___IEEE754_POWF_37}
 * 39. Set @p u to @p{t * lg2_h}. @llrref{LLRQ_LIBM_E_POWF___IEEE754_POWF_37}
 * 40. Set @p v to @p{(p_l - (t - p_h)) * lg2 + t * lg2_l}.
 *     @llrref{LLRQ_LIBM_E_POWF___IEEE754_POWF_37}
 * 41. Set @p z to @p{u + v}. @llrref{LLRQ_LIBM_E_POWF___IEEE754_POWF_37}
 * 42. Set @p w to @p{v - (z - u)}. @llrref{LLRQ_LIBM_E_POWF___IEEE754_POWF_37}
 * 43. Set @p t to @p{z * z}. @llrref{LLRQ_LIBM_E_POWF___IEEE754_POWF_37}
 * 44. Set @p t1 to @p{z - t * (P1 + t * (P2 + t * (P3 + t * (P4 + t * P5))))}.
 *     @llrref{LLRQ_LIBM_E_POWF___IEEE754_POWF_37}
 * 45. Set @p r to @p{(z * t1) / (t1 - two) - (w + z * w)}.
 *     @llrref{LLRQ_LIBM_E_POWF___IEEE754_POWF_37}
 * 46. Set @p z to @p{one - (r - z)}.
 *     @llrref{LLRQ_LIBM_E_POWF___IEEE754_POWF_37}
 * 47. Use the macro @p GET_FLOAT_WORD() with the arguments @p j and @p z.
 *     @llrref{LLRQ_LIBM_E_POWF___IEEE754_POWF_37}
 * 48. Add @p{(int32_t)((uint32_t)n << 23)} to @p j.
 *     @llrref{LLRQ_LIBM_E_POWF___IEEE754_POWF_37}
 * 49. If @p{(j >> 23)} is less than or equal to @p 0:
 *     @llrref{LLRQ_LIBM_E_POWF___IEEE754_POWF_38}
 *     1. Call @p scalbnf() with the arguments @p z and @p n, and store the
 *        result in @p z.
 * 50. Otherwise: @llrref{LLRQ_LIBM_E_POWF___IEEE754_POWF_39}
 *     1. Use the macro @p SET_FLOAT_WORD() with the arguments @p z and @p j.
 * 51. Return @p{sn * z}. @llrref{LLRQ_LIBM_E_POWF___IEEE754_POWF_38},
 *     @llrref{LLRQ_LIBM_E_POWF___IEEE754_POWF_39}
 *
 * @calls
 * - `__ieee754_sqrtf()`
 * - fabsf()
 * - scalbnf()
 */
float
__ieee754_powf(float x, float y)
{
	float z,ax,z_h,z_l,p_h,p_l;
	float yy1,t1,t2,r,s,sn,t,u,v,w;
	int32_t i,j,k,yisint,n;
	int32_t hx,hy,ix,iy,is;

	GET_FLOAT_WORD(hx,x);
	GET_FLOAT_WORD(hy,y);
	ix = hx & 0x7fffffff;  iy = hy & 0x7fffffff;

    /* y==zero: x**0 = 1 */
	if(iy == 0) {
	    return one;
	}

    /* x==1: 1**y = 1, even if y is NaN */
	if (hx == 0x3f800000) {
	    return one;
	}

    /* y!=zero: result is NaN if either arg is NaN */
	if(ix > 0x7f800000 ||
	   iy > 0x7f800000) {
	    return x + y;
	}

    /* determine if y is an odd int when x < 0
     * yisint = 0	... y is not an integer
     * yisint = 1	... y is an odd int
     * yisint = 2	... y is an even int
     */
	yisint = 0;
	if(hx < 0) {
	    if(iy >= 0x4b800000) {
		yisint = 2; /* even integer y */
	    } else if(iy >= 0x3f800000) {
		k = (iy >> 23) - 0x7f;	   /* exponent */
		j = iy >> (23 - k);
		if((j << (23 - k)) == iy) {
		    yisint = 2 - (j & 1);
		}
	    }
	}

    /* special value of y */
	if (iy == 0x7f800000) {	/* y is +-inf */
	    if (ix == 0x3f800000) {
	        return  one;	/* (-1)**+-inf is NaN */
	    } else if (ix > 0x3f800000) {/* (|x|>1)**+-inf = inf,0 */
		if (hy >= 0) {
		    return y;
		} else {
		    return zero;
		}
	    } else {			/* (|x|<1)**-,+inf = inf,0 */
		if (hy < 0) {
		    return -y;
		} else {
		    return zero;
		}
	    }
	}
	if(iy == 0x3f800000) {	/* y is  +-1 */
	    if(hy < 0) {
		return one / x;
	    } else {
		return x;
	    }
	}
	if(hy == 0x40000000) {
	    return x * x; /* y is  2 */
	}
	if(hy == 0x3f000000) {	/* y is  0.5 */
	    if(hx >= 0) {	/* x >= +0 */
		return __ieee754_sqrtf(x);
	    }
	}

	ax = fabsf(x);
    /* special value of x */
	if(ix == 0x7f800000 || ix == 0 || ix == 0x3f800000){
	    z = ax;			/*x is +-0,+-inf,+-1*/
	    if(hy < 0) {
		z = one / z;	/* z = (1/|x|) */
	    }
	    if(hx < 0) {
		if(((ix - 0x3f800000) | yisint) == 0) {
		    z = (z - z) / (z - z); /* (-1)**non-int is NaN */
		} else if(yisint == 1) {
		    z = -z;		/* (x<0)**odd = -(|x|**odd) */
		}
	    }
	    return z;
	}

	n = ((uint32_t)hx >> 31) - 1;

    /* (x<0)**(non-int) is NaN */
	if((n | yisint) == 0) {
	    return (x - x) / (x - x);
	}

	sn = one; /* s (sign of result -ve**odd) = -1 else = 1 */
	if((n | (yisint - 1)) == 0) {
	    sn = -one;/* (-ve)**(odd int) */
	}

    /* |y| is huge */
	if(iy > 0x4d000000) { /* if |y| > 2**27 */
	/* over/underflow if x is not close to one */
	    if(ix < 0x3f7ffff6) {
		if (hy < 0) {
		    return sn * huge * huge;
		} else {
		    return sn * tiny * tiny;
		}
	    }
	    if(ix > 0x3f800007) {
		if (hy > 0) {
		    return sn * huge * huge;
		} else {
		    return sn * tiny * tiny;
		}
	    }
	/* now |1-x| is tiny <= 2**-20, suffice to compute
	   log(x) by x-x^2/2+x^3/3-x^4/4 */
	    t = ax - 1;		/* t has 20 trailing zeros */
	    w = (t * t) * (half - t * (thrd - t * qrtr));
	    u = ivln2_h * t;	/* ivln2_h has 16 sig. bits */
	    v = t * ivln2_l - w * ivln2;
	    t1 = u + v;
	    GET_FLOAT_WORD(is,t1);
	    SET_FLOAT_WORD(t1,is & 0xfffff000);
	    t2 = v - (t1 - u);
	} else {
	    float s2,s_h,s_l,t_h,t_l;
	    n = 0;
	/* take care subnormal number */
	    if(ix < 0x00800000)
		{ax *= two24; n -= 24; GET_FLOAT_WORD(ix,ax); }
	    n += ((ix) >> 23) - 0x7f;
	    j = ix & 0x007fffff;
	/* determine interval */
	    ix = j | 0x3f800000;		/* normalize ix */
	    if(j <= 0x1cc471) {
		k = 0;	/* |x|<sqrt(3/2) */
	    } else if(j < 0x5db3d7) {
		k = 1;	/* |x|<sqrt(3)   */
	    } else {k = 0;n += 1;ix -= 0x00800000;}
	    SET_FLOAT_WORD(ax,ix);

	/* compute s = s_h+s_l = (x-1)/(x+1) or (x-1.5)/(x+1.5) */
	    u = ax - bp[k];		/* bp[0]=1.0, bp[1]=1.5 */
	    v = one / (ax + bp[k]);
	    s = u * v;
	    s_h = s;
	    GET_FLOAT_WORD(is,s_h);
	    SET_FLOAT_WORD(s_h,is & 0xfffff000);
	/* t_h=ax+bp[k] High */
	    is = ((ix >> 1) & 0xfffff000) | 0x20000000;
	    SET_FLOAT_WORD(t_h,is + 0x00400000 + (k << 21));
	    t_l = ax - (t_h - bp[k]);
	    s_l = v * ((u - s_h * t_h) - s_h * t_l);
	/* compute log(ax) */
	    s2 = s * s;
	    r = s2 * s2 * (L1 + s2 * (L2 + s2 * (L3 + s2 * (L4 + s2 * (L5 +
		s2 * L6)))));
	    r += s_l * (s_h + s);
	    s2 = s_h * s_h;
	    t_h = 3 + s2 + r;
	    GET_FLOAT_WORD(is,t_h);
	    SET_FLOAT_WORD(t_h,is & 0xfffff000);
	    t_l = r - ((t_h - 3) - s2);
	/* u+v = s*(1+...) */
	    u = s_h * t_h;
	    v = s_l * t_h + t_l * s;
	/* 2/(3log2)*(s+...) */
	    p_h = u + v;
	    GET_FLOAT_WORD(is,p_h);
	    SET_FLOAT_WORD(p_h,is & 0xfffff000);
	    p_l = v - (p_h - u);
	    z_h = cp_h * p_h;		/* cp_h+cp_l = 2/(3*log2) */
	    z_l = cp_l * p_h + p_l * cp + dp_l[k];
	/* log2(ax) = (s+..)*2/(3*log2) = n + dp_h + z_h + z_l */
	    t = n;
	    t1 = (((z_h + z_l) + dp_h[k]) + t);
	    GET_FLOAT_WORD(is,t1);
	    SET_FLOAT_WORD(t1,is & 0xfffff000);
	    t2 = z_l - (((t1 - t) - dp_h[k]) - z_h);
	}

    /* split up y into yy1+y2 and compute (yy1+y2)*(t1+t2) */
	GET_FLOAT_WORD(is,y);
	SET_FLOAT_WORD(yy1,is & 0xfffff000);
	p_l = (y - yy1) * t1 + y * t2;
	p_h = yy1 * t1;
	z = p_l + p_h;
	GET_FLOAT_WORD(j,z);
	if (j > 0x43000000) {				/* if z > 128 */
	    return sn * huge * huge;			/* overflow */
	} else if (j == 0x43000000) {			/* if z == 128 */
	    if(p_l + ovt > z - p_h) {
		return sn * huge * huge;	/* overflow */
	    }
	}
	else if ((j & 0x7fffffff) > 0x43160000) {		/* z <= -150 */
	    return sn * tiny * tiny;			/* underflow */
	} else if ((uint32_t)j == 0xc3160000){		/* z == -150 */
	    if(p_l <= z - p_h) {
		return sn * tiny * tiny;		/* underflow */
	    }
	}
    /*
     * compute 2**(p_h+p_l)
     */
	i = j & 0x7fffffff;
	k = (i >> 23) - 0x7f;
	n = 0;
	if(i > 0x3f000000) {		/* if |z| > 0.5, set n = [z+0.5] */
	    n = j + (0x00800000 >> (k + 1));
	    k = ((n & 0x7fffffff) >> 23) - 0x7f;	/* new k for n */
	    SET_FLOAT_WORD(t,n & ~(0x007fffff >> k));
	    n = ((n & 0x007fffff) | 0x00800000) >> (23 - k);
	    if(j < 0) {
		n = -n;
	    }
	    p_h -= t;
	}
	t = p_l + p_h;
	GET_FLOAT_WORD(is,t);
	SET_FLOAT_WORD(t,is & 0xffff8000);
	u = t * lg2_h;
	v = (p_l - (t - p_h)) * lg2 + t * lg2_l;
	z = u + v;
	w = v - (z - u);
	t = z * z;
	t1 = z - t * (P1 + t * (P2 + t * (P3 + t * (P4 + t * P5))));
	r = (z * t1) / (t1 - two) - (w + z * w);
	z = one - (r - z);
	GET_FLOAT_WORD(j,z);
    /*
     * sign bit of z is 0.
     * sign bit of j will indicate sign of 0x7f-biased exponent.
     */
	j += (int32_t)((uint32_t)n << 23);
	if((j >> 23) <= 0) {
	    z = scalbnf(z,n);	/* subnormal output */
	} else {
	    SET_FLOAT_WORD(z,j);
	}
	return sn * z;
}
