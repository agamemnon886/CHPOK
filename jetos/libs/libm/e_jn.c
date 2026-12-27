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
 * Modified by Kirill Brazhnikov, 2026-12-06: <math.h> replaces <libm.h>;
 * namespace.h, which turned its calls of log() into calls of _log(), is no
 * longer included; the code is no longer under POK_NEEDS_LIBMATH, which is
 * always defined (the library is always built).
 * Modified by Kirill Brazhnikov, 2026-12-18: the magnitude of n is kept in an
 * unsigned un and the factors 2i and 2n are computed in double, as -n overflows
 * for INT_MIN and i+i, n+n and 2*(n+k) overflow for an order above 2 raised to
 * the power 30; the low word lx is unsigned, as -lx overflows for 0x80000000;
 * __ieee754_jn() ends its backward recurrence with the larger in magnitude of
 * j0(x) and j1(x), as glibc and musl do (near a zero of j0 the result lost its
 * accuracy), and returns +0 for +infinity whatever the sign of n;
 * __ieee754_yn() returns +HUGE_VAL for a zero x and a negative odd n and +0 for
 * +infinity, as POSIX requires; high and low level requirements of
 * __ieee754_jn() and __ieee754_yn().
 * Modified by Kirill Brazhnikov, 2026-12-24: The conditional expressions with
 * constants on both sides, which clang computes both, are if statements, and
 * the bodies of these are in braces. One space on each side of the binary
 * operators, also in the code that the comments quote; the bodies of if, else
 * and loops are in braces.
 * Modified by Kirill Brazhnikov, 2026-12-27: the comments use the present names
 * of the libraries.
 * The modifications are distributed under the POK licence
 * (BSD-2-Clause, see POK-LICENSE).
 */

/* @(#)e_jn.c 5.1 93/09/24 */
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
 * @p{__ieee754_jn()} and @p{__ieee754_yn()} of libm (fdlibm,
 * from
 * Sun Microsystems).
 */
/*
 * __ieee754_jn(n, x), __ieee754_yn(n, x)
 * floating point Bessel's function of the 1st and 2nd kind
 * of order n
 *
 * Special cases:
 *	y0(0)=y1(0)=yn(n,0) = -inf with division by zero signal;
 *	y0(-ve)=y1(-ve)=yn(n,-ve) are NaN with invalid signal.
 * Note 2. About jn(n,x), yn(n,x)
 *	For n=0, j0(x) is called,
 *	for n=1, j1(x) is called,
 *	for n<x, forward recursion us used starting
 *	from values of j0(x) and j1(x).
 *	for n>x, a continued fraction approximation to
 *	j(n,x)/j(n-1,x) is evaluated and then backward
 *	recursion is used starting from a supposed value
 *	for j(n,x). The resulting value of j(0,x) is
 *	compared with the actual value to correct the
 *	supposed value of j(n,x).
 *
 *	yn(n,x) is similar in all respects, except
 *	that forward recursion is used for all
 *	values of n>1.
 *
 */

#include "math_private.h"
#include <math.h>

static const double
invsqrtpi = 5.64189583547756279280e-01, /* 0x3FE20DD7, 0x50429B6D */
two = 2.00000000000000000000e+00, /* 0x40000000, 0x00000000 */
one = 1.00000000000000000000e+00; /* 0x3FF00000, 0x00000000 */

static const double zero = 0.00000000000000000000e+00;

/**
 * @funcname __ieee754_jn
 *
 * @description
 * Computes the Bessel function of the first kind of order n of x: the IEEE 754
 * core of jn().
 *
 * @params
 * @table
 * @row{n, int, [in] The order.}
 * @row{x, double, [in] The argument.}
 * @endtable
 *
 * @return The Bessel function of the first kind of order n of x.
 *
 * @globals
 * @table
 * @row{invsqrtpi, const double, A constant of the algorithm}
 * @row{one, const double, A constant of the algorithm}
 * @row{two, const double, A constant of the algorithm}
 * @row{zero, const double, A constant of the algorithm}
 * @endtable
 *
 * @locals
 * @table
 * @row{a, double, A temporary of the computation}
 * @row{b, double, A temporary of the computation}
 * @row{di, double, A temporary of the computation}
 * @row{dm, double, Twice the magnitude of n, the last index of the continued
 *   fraction}
 * @row{h, double, A temporary of the computation}
 * @row{hx, int32_t, The high word of x}
 * @row{i, uint32_t, The index of the recurrence}
 * @row{ix, int32_t, The high word of x without its sign bit}
 * @row{k, int32_t, The number of terms of the continued fraction}
 * @row{lx, uint32_t, The low word of x}
 * @row{q0, double, A temporary of the computation}
 * @row{q1, double, A temporary of the computation}
 * @row{sgn, int32_t, 1 if the result is to be negated, 0 if not}
 * @row{t, double, A temporary of the computation}
 * @row{temp, double, A temporary of the computation}
 * @row{tmp, double, A temporary of the computation}
 * @row{un, uint32_t, The magnitude of n}
 * @row{v, double, A temporary of the computation}
 * @row{w, double, A temporary of the computation}
 * @row{z, double, A temporary of the computation}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBM_E_JN___IEEE754_JN_01}: If @p n is -1, 0 or 1 and the
 *   magnitude of @p x is less than 0.5, @p{__ieee754_jn()} shall return the
 *   Bessel function of the first kind of order @p n of @p x within 1 ulp of the
 *   exact value when the rounding direction is to nearest.
 *   @traced_from{SRQ_LIBM_BESSEL_001, SRQ_LIBM_GEN_007}
 *   @traces_to{LLRQ_LIBM_E_JN___IEEE754_JN_03, LLRQ_LIBM_E_JN___IEEE754_JN_04,
 *     LLRQ_LIBM_E_JN___IEEE754_JN_05, LLRQ_LIBM_E_JN___IEEE754_JN_06}
 * - @hlrid{HLRQ_LIBM_E_JN___IEEE754_JN_02}: If @p n is -1, 0 or 1 and @p x is
 *   finite with a magnitude of at least 0.5, @p{__ieee754_jn()} shall return
 *   the Bessel function of the first kind of order @p n of @p x with an error
 *   not greater than 5 ulp of the larger of the magnitude of the exact value
 *   and @p{sqrt(2 / (pi * |x|))}, the amplitude of its oscillation, when the
 *   rounding direction is to nearest.
 *   @traced_from{SRQ_LIBM_BESSEL_001, SRQ_LIBM_GEN_007}
 *   @traces_to{LLRQ_LIBM_E_JN___IEEE754_JN_03, LLRQ_LIBM_E_JN___IEEE754_JN_04,
 *     LLRQ_LIBM_E_JN___IEEE754_JN_05, LLRQ_LIBM_E_JN___IEEE754_JN_06}
 * - @hlrid{HLRQ_LIBM_E_JN___IEEE754_JN_03}: If the magnitude of @p n is at
 *   least 2 and the magnitude of @p x is less than that of @p n,
 *   @p{__ieee754_jn()} shall return the Bessel function of the first kind of
 *   order @p n of @p x within @p{|n| + 5} ulp of the exact value when the
 *   rounding direction is to nearest.
 *   @traced_from{SRQ_LIBM_BESSEL_001, SRQ_LIBM_GEN_007}
 *   @traces_to{LLRQ_LIBM_E_JN___IEEE754_JN_03, LLRQ_LIBM_E_JN___IEEE754_JN_04,
 *     LLRQ_LIBM_E_JN___IEEE754_JN_07, LLRQ_LIBM_E_JN___IEEE754_JN_11,
 *     LLRQ_LIBM_E_JN___IEEE754_JN_12, LLRQ_LIBM_E_JN___IEEE754_JN_13,
 *     LLRQ_LIBM_E_JN___IEEE754_JN_14, LLRQ_LIBM_E_JN___IEEE754_JN_15,
 *     LLRQ_LIBM_E_JN___IEEE754_JN_16, LLRQ_LIBM_E_JN___IEEE754_JN_17,
 *     LLRQ_LIBM_E_JN___IEEE754_JN_18, LLRQ_LIBM_E_JN___IEEE754_JN_19,
 *     LLRQ_LIBM_E_JN___IEEE754_JN_20, LLRQ_LIBM_E_JN___IEEE754_JN_21,
 *     LLRQ_LIBM_E_JN___IEEE754_JN_22, LLRQ_LIBM_E_JN___IEEE754_JN_23}
 * - @hlrid{HLRQ_LIBM_E_JN___IEEE754_JN_04}: If the magnitude of @p n is at
 *   least 2 and @p x is finite with a magnitude of at least that of @p n,
 *   @p{__ieee754_jn()} shall return the Bessel function of the first kind of
 *   order @p n of @p x with an error not greater than @p{|n| + 5} ulp of the
 *   larger of the magnitude of the exact value and @p{sqrt(2 / (pi * |x|))},
 *   the amplitude of its oscillation, when the rounding direction is to
 *   nearest.
 *   @traced_from{SRQ_LIBM_BESSEL_001, SRQ_LIBM_GEN_007}
 *   @traces_to{LLRQ_LIBM_E_JN___IEEE754_JN_03, LLRQ_LIBM_E_JN___IEEE754_JN_04,
 *     LLRQ_LIBM_E_JN___IEEE754_JN_07, LLRQ_LIBM_E_JN___IEEE754_JN_09,
 *     LLRQ_LIBM_E_JN___IEEE754_JN_10, LLRQ_LIBM_E_JN___IEEE754_JN_22,
 *     LLRQ_LIBM_E_JN___IEEE754_JN_23}
 * - @hlrid{HLRQ_LIBM_E_JN___IEEE754_JN_05}: If @p x is +0 or -0 and @p n is 0,
 *   @p{__ieee754_jn()} shall return 1.
 *   @traced_from{SRQ_LIBM_BESSEL_001}
 *   @traces_to{LLRQ_LIBM_E_JN___IEEE754_JN_04, LLRQ_LIBM_E_JN___IEEE754_JN_05}
 * - @hlrid{HLRQ_LIBM_E_JN___IEEE754_JN_06}: If @p x is +0 or -0 and @p n is
 *   even and not 0, @p{__ieee754_jn()} shall return +0.
 *   @traced_from{SRQ_LIBM_BESSEL_001}
 *   @traces_to{LLRQ_LIBM_E_JN___IEEE754_JN_03, LLRQ_LIBM_E_JN___IEEE754_JN_04,
 *     LLRQ_LIBM_E_JN___IEEE754_JN_07, LLRQ_LIBM_E_JN___IEEE754_JN_08,
 *     LLRQ_LIBM_E_JN___IEEE754_JN_23}
 * - @hlrid{HLRQ_LIBM_E_JN___IEEE754_JN_07}: If @p x is +0 or -0 and @p n is odd
 *   and positive, @p{__ieee754_jn()} shall return @p x.
 *   @traced_from{SRQ_LIBM_BESSEL_001}
 *   @traces_to{LLRQ_LIBM_E_JN___IEEE754_JN_04, LLRQ_LIBM_E_JN___IEEE754_JN_06,
 *     LLRQ_LIBM_E_JN___IEEE754_JN_07, LLRQ_LIBM_E_JN___IEEE754_JN_08,
 *     LLRQ_LIBM_E_JN___IEEE754_JN_22, LLRQ_LIBM_E_JN___IEEE754_JN_23}
 * - @hlrid{HLRQ_LIBM_E_JN___IEEE754_JN_08}: If @p x is +0 or -0 and @p n is odd
 *   and negative, @p{__ieee754_jn()} shall return @p{-x}.
 *   @traced_from{SRQ_LIBM_BESSEL_001}
 *   @traces_to{LLRQ_LIBM_E_JN___IEEE754_JN_03, LLRQ_LIBM_E_JN___IEEE754_JN_06,
 *     LLRQ_LIBM_E_JN___IEEE754_JN_07, LLRQ_LIBM_E_JN___IEEE754_JN_08,
 *     LLRQ_LIBM_E_JN___IEEE754_JN_22, LLRQ_LIBM_E_JN___IEEE754_JN_23}
 * - @hlrid{HLRQ_LIBM_E_JN___IEEE754_JN_09}: If @p x is +infinity,
 *   @p{__ieee754_jn()} shall return +0.
 *   @traced_from{SRQ_LIBM_BESSEL_001}
 *   @traces_to{LLRQ_LIBM_E_JN___IEEE754_JN_02}
 * - @hlrid{HLRQ_LIBM_E_JN___IEEE754_JN_10}: If @p x is -infinity and @p n is
 *   odd and positive, @p{__ieee754_jn()} shall return -0.
 *   @traced_from{SRQ_LIBM_BESSEL_001}
 *   @traces_to{LLRQ_LIBM_E_JN___IEEE754_JN_04, LLRQ_LIBM_E_JN___IEEE754_JN_06,
 *     LLRQ_LIBM_E_JN___IEEE754_JN_07, LLRQ_LIBM_E_JN___IEEE754_JN_08,
 *     LLRQ_LIBM_E_JN___IEEE754_JN_22}
 * - @hlrid{HLRQ_LIBM_E_JN___IEEE754_JN_11}: If @p x is -infinity and @p n is
 *   even or negative, @p{__ieee754_jn()} shall return +0.
 *   @traced_from{SRQ_LIBM_BESSEL_001}
 *   @traces_to{LLRQ_LIBM_E_JN___IEEE754_JN_03, LLRQ_LIBM_E_JN___IEEE754_JN_04,
 *     LLRQ_LIBM_E_JN___IEEE754_JN_05, LLRQ_LIBM_E_JN___IEEE754_JN_06,
 *     LLRQ_LIBM_E_JN___IEEE754_JN_07, LLRQ_LIBM_E_JN___IEEE754_JN_08,
 *     LLRQ_LIBM_E_JN___IEEE754_JN_23}
 * - @hlrid{HLRQ_LIBM_E_JN___IEEE754_JN_12}: If @p x is a NaN,
 *   @p{__ieee754_jn()} shall return a NaN.
 *   @traced_from{SRQ_LIBM_BESSEL_001}
 *   @traces_to{LLRQ_LIBM_E_JN___IEEE754_JN_01}
 *
 * @llr
 * - @llrid{LLRQ_LIBM_E_JN___IEEE754_JN_01}: If
 *   @p{(ix | ((uint32_t)(lx | -lx)) >> 31)}, with @p ix the high word of @p x
 *   without its sign bit and @p lx its low word, is greater than @p{0x7ff00000}
 *   (@p x is a NaN), @p{__ieee754_jn()} shall return @p{x + x}.
 *   @traced_from{HLRQ_LIBM_E_JN___IEEE754_JN_12}
 * - @llrid{LLRQ_LIBM_E_JN___IEEE754_JN_02}: If @p hx, the high word of @p x, is
 *   @p{0x7ff00000} (@p x is +infinity), @p{__ieee754_jn()} shall return
 *   @p{zero}.
 *   @traced_from{HLRQ_LIBM_E_JN___IEEE754_JN_09}
 * - @llrid{LLRQ_LIBM_E_JN___IEEE754_JN_03}: If @p x is not a NaN or +infinity
 *   and @p n is less than 0, @p{__ieee754_jn()} shall set @p un to
 *   @p{0U - (uint32_t)n}, the magnitude of @p n, @p x to @p{-x}, and toggle the
 *   bit @p{0x80000000} of @p hx.
 *   @traced_from{HLRQ_LIBM_E_JN___IEEE754_JN_01,
 *     HLRQ_LIBM_E_JN___IEEE754_JN_02, HLRQ_LIBM_E_JN___IEEE754_JN_03,
 *     HLRQ_LIBM_E_JN___IEEE754_JN_04, HLRQ_LIBM_E_JN___IEEE754_JN_06,
 *     HLRQ_LIBM_E_JN___IEEE754_JN_08, HLRQ_LIBM_E_JN___IEEE754_JN_11}
 * - @llrid{LLRQ_LIBM_E_JN___IEEE754_JN_04}: If @p x is not a NaN or +infinity
 *   and @p n is not less than 0, @p{__ieee754_jn()} shall set @p un to
 *   @p{(uint32_t)n}.
 *   @traced_from{HLRQ_LIBM_E_JN___IEEE754_JN_01,
 *     HLRQ_LIBM_E_JN___IEEE754_JN_02, HLRQ_LIBM_E_JN___IEEE754_JN_03,
 *     HLRQ_LIBM_E_JN___IEEE754_JN_04, HLRQ_LIBM_E_JN___IEEE754_JN_05,
 *     HLRQ_LIBM_E_JN___IEEE754_JN_06, HLRQ_LIBM_E_JN___IEEE754_JN_07,
 *     HLRQ_LIBM_E_JN___IEEE754_JN_10, HLRQ_LIBM_E_JN___IEEE754_JN_11}
 * - @llrid{LLRQ_LIBM_E_JN___IEEE754_JN_05}: If @p x is not a NaN or +infinity
 *   and @p un is 0, @p{__ieee754_jn()} shall call @p{__ieee754_j0()} once with
 *   @p x and return its result.
 *   @traced_from{HLRQ_LIBM_E_JN___IEEE754_JN_01,
 *     HLRQ_LIBM_E_JN___IEEE754_JN_02, HLRQ_LIBM_E_JN___IEEE754_JN_05,
 *     HLRQ_LIBM_E_JN___IEEE754_JN_11}
 * - @llrid{LLRQ_LIBM_E_JN___IEEE754_JN_06}: If @p x is not a NaN or +infinity
 *   and @p un is 1, @p{__ieee754_jn()} shall call @p{__ieee754_j1()} once with
 *   @p x, negated if @p n is -1, and return its result.
 *   @traced_from{HLRQ_LIBM_E_JN___IEEE754_JN_01,
 *     HLRQ_LIBM_E_JN___IEEE754_JN_02, HLRQ_LIBM_E_JN___IEEE754_JN_07,
 *     HLRQ_LIBM_E_JN___IEEE754_JN_08, HLRQ_LIBM_E_JN___IEEE754_JN_10,
 *     HLRQ_LIBM_E_JN___IEEE754_JN_11}
 * - @llrid{LLRQ_LIBM_E_JN___IEEE754_JN_07}: If @p un, the magnitude of @p n, is
 *   at least 2, @p{__ieee754_jn()} shall set @p sgn to @p{(un & 1) & (hx >>
 *   31)}, 1 if @p un is odd and the sign bit of @p hx is set and 0 if not, and
 *   call @p fabs() once with @p x and set @p x to its result.
 *   @traced_from{HLRQ_LIBM_E_JN___IEEE754_JN_03,
 *     HLRQ_LIBM_E_JN___IEEE754_JN_04, HLRQ_LIBM_E_JN___IEEE754_JN_06,
 *     HLRQ_LIBM_E_JN___IEEE754_JN_07, HLRQ_LIBM_E_JN___IEEE754_JN_08,
 *     HLRQ_LIBM_E_JN___IEEE754_JN_10, HLRQ_LIBM_E_JN___IEEE754_JN_11}
 * - @llrid{LLRQ_LIBM_E_JN___IEEE754_JN_08}: If @p un is at least 2 and
 *   @p{(ix | lx)} is 0 or @p ix is at least @p{0x7ff00000} (@p x is +0, -0 or
 *   -infinity), @p{__ieee754_jn()} shall set @p b to @p{zero}.
 *   @traced_from{HLRQ_LIBM_E_JN___IEEE754_JN_06,
 *     HLRQ_LIBM_E_JN___IEEE754_JN_07, HLRQ_LIBM_E_JN___IEEE754_JN_08,
 *     HLRQ_LIBM_E_JN___IEEE754_JN_10, HLRQ_LIBM_E_JN___IEEE754_JN_11}
 * - @llrid{LLRQ_LIBM_E_JN___IEEE754_JN_09}: If @p un is at least 2, @p x is
 *   finite and not zero, @p{(double)un} is not greater than the magnitude of
 *   @p x and @p ix is at least @p{0x52D00000}, @p{__ieee754_jn()} shall call
 *   @p cos() and @p sin() once each with @p x, set @p temp, for @p{un & 3}
 *   equal to 0, 1, 2 and 3, to @p{cos(x) + sin(x)}, @p{-cos(x) + sin(x)},
 *   @p{-cos(x) - sin(x)} and @p{cos(x) - sin(x)}, call @p sqrt() once with @p x
 *   and set @p b to @p{invsqrtpi * temp / sqrt(x)}.
 *   @traced_from{HLRQ_LIBM_E_JN___IEEE754_JN_04}
 * - @llrid{LLRQ_LIBM_E_JN___IEEE754_JN_10}: If @p un is at least 2, @p x is
 *   finite and not zero, @p{(double)un} is not greater than the magnitude of
 *   @p x and @p ix is less than @p{0x52D00000}, @p{__ieee754_jn()} shall call
 *   @p{__ieee754_j0()} and @p{__ieee754_j1()} once each with @p x and set @p a
 *   and @p b to their results, then, for @p i from 1 to @p{un - 1}, set @p b to
 *   @p{b * ((two * (double)i) / x) - a} and @p a to the previous @p b.
 *   @traced_from{HLRQ_LIBM_E_JN___IEEE754_JN_04}
 * - @llrid{LLRQ_LIBM_E_JN___IEEE754_JN_11}: If @p un is at least 2, @p x is not
 *   zero, @p ix is less than @p{0x3e100000} and @p un is greater than 33,
 *   @p{__ieee754_jn()} shall set @p b to @p{zero}.
 *   @traced_from{HLRQ_LIBM_E_JN___IEEE754_JN_03}
 * - @llrid{LLRQ_LIBM_E_JN___IEEE754_JN_12}: If @p un is at least 2 and not
 *   greater than 33, @p x is not zero and @p ix is less than @p{0x3e100000},
 *   @p{__ieee754_jn()} shall set @p temp and @p b to @p{x * 0.5} and @p a to
 *   @p{one}, then, for @p i from 2 to @p un, multiply @p a by @p{(double)i} and
 *   @p b by @p temp, and then set @p b to @p{b / a}.
 *   @traced_from{HLRQ_LIBM_E_JN___IEEE754_JN_03}
 * - @llrid{LLRQ_LIBM_E_JN___IEEE754_JN_13}: If @p un is at least 2, @p x is not
 *   zero and @p{(double)un} is greater than the magnitude of @p x, and @p ix,
 *   the high word of @p x without its sign bit, is at least @p{0x3e100000},
 *   @p{__ieee754_jn()} shall set @p w to @p{(two * (double)un) / x}, @p h to
 *   @p{2.0 / (double)x}, @p q0 to @p w, @p z to @p{w + h}, @p q1 to @p{w * z -
 *   1.0} and @p k to 1, then, while @p q1 is less than @p{1.0e9}, add 1 to @p k
 *   and @p h to @p z, and set @p q1 to @p{z * q1 - q0} and @p q0 to the
 *   previous @p q1.
 *   @traced_from{HLRQ_LIBM_E_JN___IEEE754_JN_03}
 * - @llrid{LLRQ_LIBM_E_JN___IEEE754_JN_14}: If @p un is at least 2, @p x is not
 *   zero and @p{(double)un} is greater than the magnitude of @p x, and @p ix,
 *   the high word of @p x without its sign bit, is at least @p{0x3e100000},
 *   @p{__ieee754_jn()} shall set @p dm to @p{two * (double)un} and @p t to
 *   @p{zero}, then, for @p di from @p{two * ((double)un + (double)k)} down to
 *   @p dm in steps of @p{two}, set @p t to @p{one / (di / x - t)}, and then set
 *   @p a to @p t and @p b to @p{one}.
 *   @traced_from{HLRQ_LIBM_E_JN___IEEE754_JN_03}
 * - @llrid{LLRQ_LIBM_E_JN___IEEE754_JN_15}: If @p un is at least 2, @p x is not
 *   zero and @p{(double)un} is greater than the magnitude of @p x, and @p ix,
 *   the high word of @p x without its sign bit, is at least @p{0x3e100000},
 *   @p{__ieee754_jn()} shall set @p v to @p{two / x}, call @p fabs() once with
 *   @p{v * (double)un}, call @p{__ieee754_log()} once with its result and set
 *   @p tmp to @p{(double)un} times the logarithm.
 *   @traced_from{HLRQ_LIBM_E_JN___IEEE754_JN_03}
 * - @llrid{LLRQ_LIBM_E_JN___IEEE754_JN_16}: If @p un is at least 2, @p x is not
 *   zero and @p{(double)un} is greater than the magnitude of @p x, and @p ix,
 *   the high word of @p x without its sign bit, is at least @p{0x3e100000} and
 *   @p tmp is less than @p{7.09782712893383973096e+02}, @p{__ieee754_jn()}
 *   shall, for @p i from @p{un - 1} down to 1 with @p di from
 *   @p{two * (double)(un - 1)} down in steps of @p{two}, set @p b to @p{(b *
 *   di) / x - a} and @p a to the previous @p b.
 *   @traced_from{HLRQ_LIBM_E_JN___IEEE754_JN_03}
 * - @llrid{LLRQ_LIBM_E_JN___IEEE754_JN_17}: If @p un is at least 2, @p x is not
 *   zero and @p{(double)un} is greater than the magnitude of @p x, and @p ix,
 *   the high word of @p x without its sign bit, is at least @p{0x3e100000} and
 *   @p tmp is not less than @p{7.09782712893383973096e+02}, @p{__ieee754_jn()}
 *   shall, for @p i from @p{un - 1} down to 1 with @p di from
 *   @p{two * (double)(un - 1)} down in steps of @p{two}, set @p b to @p{(b *
 *   di) / x - a} and @p a to the previous @p b.
 *   @traced_from{HLRQ_LIBM_E_JN___IEEE754_JN_03}
 * - @llrid{LLRQ_LIBM_E_JN___IEEE754_JN_18}: If and only if @p un is at least 2,
 *   @p x is not zero and @p{(double)un} is greater than the magnitude of @p x,
 *   and @p ix, the high word of @p x without its sign bit, is at least
 *   @p{0x3e100000}, @p tmp is not less than @p{7.09782712893383973096e+02} and
 *   @p b is greater than @p{1e100} after a pass of the loop on @p i,
 *   @p{__ieee754_jn()} shall divide @p a and @p t by @p b and set @p b to
 *   @p{one}.
 *   @traced_from{HLRQ_LIBM_E_JN___IEEE754_JN_03}
 * - @llrid{LLRQ_LIBM_E_JN___IEEE754_JN_19}: If @p un is at least 2, @p x is not
 *   zero and @p{(double)un} is greater than the magnitude of @p x, and @p ix,
 *   the high word of @p x without its sign bit, is at least @p{0x3e100000},
 *   @p{__ieee754_jn()} shall call @p{__ieee754_j0()} and @p{__ieee754_j1()}
 *   once each with @p x and set @p z and @p w to their results.
 *   @traced_from{HLRQ_LIBM_E_JN___IEEE754_JN_03}
 * - @llrid{LLRQ_LIBM_E_JN___IEEE754_JN_20}: If @p un is at least 2, @p x is not
 *   zero and @p{(double)un} is greater than the magnitude of @p x, and @p ix,
 *   the high word of @p x without its sign bit, is at least @p{0x3e100000} and
 *   the magnitude of @p z is not less than that of @p w, as @p fabs() gives
 *   them, @p{__ieee754_jn()} shall set @p b to @p{(t * z / b)}.
 *   @traced_from{HLRQ_LIBM_E_JN___IEEE754_JN_03}
 * - @llrid{LLRQ_LIBM_E_JN___IEEE754_JN_21}: If @p un is at least 2, @p x is not
 *   zero and @p{(double)un} is greater than the magnitude of @p x, and @p ix,
 *   the high word of @p x without its sign bit, is at least @p{0x3e100000} and
 *   the magnitude of @p z is less than that of @p w, as @p fabs() gives them,
 *   @p{__ieee754_jn()} shall set @p b to @p{(t * w / a)}.
 *   @traced_from{HLRQ_LIBM_E_JN___IEEE754_JN_03}
 * - @llrid{LLRQ_LIBM_E_JN___IEEE754_JN_22}: If @p un is at least 2 and @p sgn
 *   is 1, @p{__ieee754_jn()} shall return @p{-b}.
 *   @traced_from{HLRQ_LIBM_E_JN___IEEE754_JN_03,
 *     HLRQ_LIBM_E_JN___IEEE754_JN_04, HLRQ_LIBM_E_JN___IEEE754_JN_07,
 *     HLRQ_LIBM_E_JN___IEEE754_JN_08, HLRQ_LIBM_E_JN___IEEE754_JN_10}
 * - @llrid{LLRQ_LIBM_E_JN___IEEE754_JN_23}: If @p un is at least 2 and @p sgn
 *   is 0, @p{__ieee754_jn()} shall return @p b.
 *   @traced_from{HLRQ_LIBM_E_JN___IEEE754_JN_03,
 *     HLRQ_LIBM_E_JN___IEEE754_JN_04, HLRQ_LIBM_E_JN___IEEE754_JN_06,
 *     HLRQ_LIBM_E_JN___IEEE754_JN_07, HLRQ_LIBM_E_JN___IEEE754_JN_08,
 *     HLRQ_LIBM_E_JN___IEEE754_JN_11}
 *
 * @design
 * 1. Set @p temp to @p 0. @llrref{LLRQ_LIBM_E_JN___IEEE754_JN_01},
 *    @llrref{LLRQ_LIBM_E_JN___IEEE754_JN_02},
 *    @llrref{LLRQ_LIBM_E_JN___IEEE754_JN_03},
 *    @llrref{LLRQ_LIBM_E_JN___IEEE754_JN_04},
 *    @llrref{LLRQ_LIBM_E_JN___IEEE754_JN_05},
 *    @llrref{LLRQ_LIBM_E_JN___IEEE754_JN_06},
 *    @llrref{LLRQ_LIBM_E_JN___IEEE754_JN_07},
 *    @llrref{LLRQ_LIBM_E_JN___IEEE754_JN_08},
 *    @llrref{LLRQ_LIBM_E_JN___IEEE754_JN_09},
 *    @llrref{LLRQ_LIBM_E_JN___IEEE754_JN_10},
 *    @llrref{LLRQ_LIBM_E_JN___IEEE754_JN_11},
 *    @llrref{LLRQ_LIBM_E_JN___IEEE754_JN_12},
 *    @llrref{LLRQ_LIBM_E_JN___IEEE754_JN_13},
 *    @llrref{LLRQ_LIBM_E_JN___IEEE754_JN_14},
 *    @llrref{LLRQ_LIBM_E_JN___IEEE754_JN_15},
 *    @llrref{LLRQ_LIBM_E_JN___IEEE754_JN_16},
 *    @llrref{LLRQ_LIBM_E_JN___IEEE754_JN_17},
 *    @llrref{LLRQ_LIBM_E_JN___IEEE754_JN_18},
 *    @llrref{LLRQ_LIBM_E_JN___IEEE754_JN_19},
 *    @llrref{LLRQ_LIBM_E_JN___IEEE754_JN_20},
 *    @llrref{LLRQ_LIBM_E_JN___IEEE754_JN_21},
 *    @llrref{LLRQ_LIBM_E_JN___IEEE754_JN_22},
 *    @llrref{LLRQ_LIBM_E_JN___IEEE754_JN_23}
 * 2. Use the macro @p EXTRACT_WORDS() with the arguments @p hx, @p lx and @p x.
 *    @llrref{LLRQ_LIBM_E_JN___IEEE754_JN_01},
 *    @llrref{LLRQ_LIBM_E_JN___IEEE754_JN_02},
 *    @llrref{LLRQ_LIBM_E_JN___IEEE754_JN_03},
 *    @llrref{LLRQ_LIBM_E_JN___IEEE754_JN_04},
 *    @llrref{LLRQ_LIBM_E_JN___IEEE754_JN_05},
 *    @llrref{LLRQ_LIBM_E_JN___IEEE754_JN_06},
 *    @llrref{LLRQ_LIBM_E_JN___IEEE754_JN_07},
 *    @llrref{LLRQ_LIBM_E_JN___IEEE754_JN_08},
 *    @llrref{LLRQ_LIBM_E_JN___IEEE754_JN_09},
 *    @llrref{LLRQ_LIBM_E_JN___IEEE754_JN_10},
 *    @llrref{LLRQ_LIBM_E_JN___IEEE754_JN_11},
 *    @llrref{LLRQ_LIBM_E_JN___IEEE754_JN_12},
 *    @llrref{LLRQ_LIBM_E_JN___IEEE754_JN_13},
 *    @llrref{LLRQ_LIBM_E_JN___IEEE754_JN_14},
 *    @llrref{LLRQ_LIBM_E_JN___IEEE754_JN_15},
 *    @llrref{LLRQ_LIBM_E_JN___IEEE754_JN_16},
 *    @llrref{LLRQ_LIBM_E_JN___IEEE754_JN_17},
 *    @llrref{LLRQ_LIBM_E_JN___IEEE754_JN_18},
 *    @llrref{LLRQ_LIBM_E_JN___IEEE754_JN_19},
 *    @llrref{LLRQ_LIBM_E_JN___IEEE754_JN_20},
 *    @llrref{LLRQ_LIBM_E_JN___IEEE754_JN_21},
 *    @llrref{LLRQ_LIBM_E_JN___IEEE754_JN_22},
 *    @llrref{LLRQ_LIBM_E_JN___IEEE754_JN_23}
 * 3. Set @p ix to @p{0x7fffffff & hx}. @llrref{LLRQ_LIBM_E_JN___IEEE754_JN_01},
 *    @llrref{LLRQ_LIBM_E_JN___IEEE754_JN_02},
 *    @llrref{LLRQ_LIBM_E_JN___IEEE754_JN_03},
 *    @llrref{LLRQ_LIBM_E_JN___IEEE754_JN_04},
 *    @llrref{LLRQ_LIBM_E_JN___IEEE754_JN_05},
 *    @llrref{LLRQ_LIBM_E_JN___IEEE754_JN_06},
 *    @llrref{LLRQ_LIBM_E_JN___IEEE754_JN_07},
 *    @llrref{LLRQ_LIBM_E_JN___IEEE754_JN_08},
 *    @llrref{LLRQ_LIBM_E_JN___IEEE754_JN_09},
 *    @llrref{LLRQ_LIBM_E_JN___IEEE754_JN_10},
 *    @llrref{LLRQ_LIBM_E_JN___IEEE754_JN_11},
 *    @llrref{LLRQ_LIBM_E_JN___IEEE754_JN_12},
 *    @llrref{LLRQ_LIBM_E_JN___IEEE754_JN_13},
 *    @llrref{LLRQ_LIBM_E_JN___IEEE754_JN_14},
 *    @llrref{LLRQ_LIBM_E_JN___IEEE754_JN_15},
 *    @llrref{LLRQ_LIBM_E_JN___IEEE754_JN_16},
 *    @llrref{LLRQ_LIBM_E_JN___IEEE754_JN_17},
 *    @llrref{LLRQ_LIBM_E_JN___IEEE754_JN_18},
 *    @llrref{LLRQ_LIBM_E_JN___IEEE754_JN_19},
 *    @llrref{LLRQ_LIBM_E_JN___IEEE754_JN_20},
 *    @llrref{LLRQ_LIBM_E_JN___IEEE754_JN_21},
 *    @llrref{LLRQ_LIBM_E_JN___IEEE754_JN_22},
 *    @llrref{LLRQ_LIBM_E_JN___IEEE754_JN_23}
 * 4. If @p{(ix | ((uint32_t)(lx | -lx)) >> 31)} is greater than @p{0x7ff00000}:
 *    @llrref{LLRQ_LIBM_E_JN___IEEE754_JN_01}
 *    1. Return @p{x + x}.
 * 5. If @p hx is equal to @p{0x7ff00000}:
 *    @llrref{LLRQ_LIBM_E_JN___IEEE754_JN_02}
 *    1. Return @p{zero}.
 * 6. If @p n is less than @p 0: @llrref{LLRQ_LIBM_E_JN___IEEE754_JN_03}
 *    1. Set @p un to @p{0U - (uint32_t)n}.
 *    2. Set @p x to @p{-x}.
 *    3. Toggle the bits @p{0x80000000} in @p hx.
 * 7. Otherwise: @llrref{LLRQ_LIBM_E_JN___IEEE754_JN_04}
 *    1. Set @p un to @p{(uint32_t)n}.
 * 8. If @p un is equal to @p 0: @llrref{LLRQ_LIBM_E_JN___IEEE754_JN_05}
 *    1. Call @p{__ieee754_j0()} with the argument @p x, and return its result.
 * 9. If @p un is equal to @p 1: @llrref{LLRQ_LIBM_E_JN___IEEE754_JN_06}
 *    1. Call @p{__ieee754_j1()} with the argument @p x, and return its result.
 * 10. Set @p sgn to @p{(un & 1) & (hx >> 31)}.
 *     @llrref{LLRQ_LIBM_E_JN___IEEE754_JN_07}
 * 11. Call @p fabs() with the argument @p x, and store the result in @p x.
 *     @llrref{LLRQ_LIBM_E_JN___IEEE754_JN_07}
 * 12. If @p{(ix | lx)} is equal to @p 0 or @p ix is greater than or equal to
 *     @p{0x7ff00000}: @llrref{LLRQ_LIBM_E_JN___IEEE754_JN_08}
 *     1. Set @p b to @p{zero}.
 * 13. Otherwise, if @p{(double)un} is less than or equal to @p x:
 *     @llrref{LLRQ_LIBM_E_JN___IEEE754_JN_09},
 *     @llrref{LLRQ_LIBM_E_JN___IEEE754_JN_10}
 *     1. If @p ix is greater than or equal to @p{0x52D00000}:
 *        @llrref{LLRQ_LIBM_E_JN___IEEE754_JN_09}
 *        1. Depending on @p{un & 3}:
 *           1. Case @p 0:
 *              1. Set @p temp to @p{cos(x) + sin(x)}.
 *              2. Leave the switch.
 *           2. Case @p 1:
 *              1. Set @p temp to @p{-cos(x) + sin(x)}.
 *              2. Leave the switch.
 *           3. Case @p 2:
 *              1. Set @p temp to @p{-cos(x) - sin(x)}.
 *              2. Leave the switch.
 *           4. Case @p 3:
 *              1. Set @p temp to @p{cos(x) - sin(x)}.
 *              2. Leave the switch.
 *        2. Set @p b to @p{invsqrtpi * temp / sqrt(x)}.
 *     2. Otherwise: @llrref{LLRQ_LIBM_E_JN___IEEE754_JN_10}
 *        1. Call @p{__ieee754_j0()} with the argument @p x, and store the
 *           result in @p a.
 *        2. Call @p{__ieee754_j1()} with the argument @p x, and store the
 *           result in @p b.
 *        3. Set @p i to @p 1; then while @p i is less than @p un, repeat (after
 *           each pass: increment @p i):
 *           1. Set @p temp to @p b.
 *           2. Set @p b to @p{b * ((two * (double)i) / x) - a}.
 *           3. Set @p a to @p temp.
 * 14. Otherwise: @llrref{LLRQ_LIBM_E_JN___IEEE754_JN_11},
 *     @llrref{LLRQ_LIBM_E_JN___IEEE754_JN_12},
 *     @llrref{LLRQ_LIBM_E_JN___IEEE754_JN_13},
 *     @llrref{LLRQ_LIBM_E_JN___IEEE754_JN_14},
 *     @llrref{LLRQ_LIBM_E_JN___IEEE754_JN_15},
 *     @llrref{LLRQ_LIBM_E_JN___IEEE754_JN_16},
 *     @llrref{LLRQ_LIBM_E_JN___IEEE754_JN_17},
 *     @llrref{LLRQ_LIBM_E_JN___IEEE754_JN_18},
 *     @llrref{LLRQ_LIBM_E_JN___IEEE754_JN_19},
 *     @llrref{LLRQ_LIBM_E_JN___IEEE754_JN_20},
 *     @llrref{LLRQ_LIBM_E_JN___IEEE754_JN_21}
 *     1. If @p ix is less than @p{0x3e100000}:
 *        @llrref{LLRQ_LIBM_E_JN___IEEE754_JN_11},
 *        @llrref{LLRQ_LIBM_E_JN___IEEE754_JN_12}
 *        1. If @p un is greater than @p 33:
 *           @llrref{LLRQ_LIBM_E_JN___IEEE754_JN_11}
 *           1. Set @p b to @p{zero}.
 *        2. Otherwise: @llrref{LLRQ_LIBM_E_JN___IEEE754_JN_12}
 *           1. Set @p temp to @p{x * 0.5}.
 *           2. Set @p b to @p temp.
 *           3. Set @p a to @p{one}. Set @p i to @p 2; then while @p i is less
 *              than or equal to @p un, repeat (after each pass: increment
 *              @p i):
 *              1. Multiply @p a by @p{(double)i}.
 *              2. Multiply @p b by @p temp.
 *           4. Set @p b to @p{b / a}.
 *     2. Otherwise:
 *        1. Set @p w to @p{(two * (double)un) / x}.
 *           @llrref{LLRQ_LIBM_E_JN___IEEE754_JN_13}
 *        2. Set @p h to @p{2.0 / (double)x}.
 *           @llrref{LLRQ_LIBM_E_JN___IEEE754_JN_13}
 *        3. Set @p q0 to @p w. @llrref{LLRQ_LIBM_E_JN___IEEE754_JN_13}
 *        4. Set @p z to @p{w + h}. @llrref{LLRQ_LIBM_E_JN___IEEE754_JN_13}
 *        5. Set @p q1 to @p{w * z - 1.0}.
 *           @llrref{LLRQ_LIBM_E_JN___IEEE754_JN_13}
 *        6. Set @p k to @p 1. @llrref{LLRQ_LIBM_E_JN___IEEE754_JN_13}
 *        7. While @p q1 is less than @p{1.0e9}:
 *           @llrref{LLRQ_LIBM_E_JN___IEEE754_JN_13}
 *           1. Add @p 1 to @p k.
 *           2. Add @p h to @p z.
 *           3. Set @p tmp to @p{z * q1 - q0}.
 *           4. Set @p q0 to @p q1.
 *           5. Set @p q1 to @p tmp.
 *        8. Set @p dm to @p{two * (double)un}.
 *           @llrref{LLRQ_LIBM_E_JN___IEEE754_JN_14}
 *        9. Set @p t to @p{zero}. Set @p di to @p{two * ((double)un +
 *           (double)k)}; then while @p di is greater than or equal to @p dm,
 *           repeat (after each pass: subtract @p{two} from @p di):
 *           @llrref{LLRQ_LIBM_E_JN___IEEE754_JN_14}
 *           1. Set @p t to @p{one / (di / x - t)}.
 *        10. Set @p a to @p t. @llrref{LLRQ_LIBM_E_JN___IEEE754_JN_14}
 *        11. Set @p b to @p{one}. @llrref{LLRQ_LIBM_E_JN___IEEE754_JN_14}
 *        12. Set @p tmp to @p{(double)un}.
 *            @llrref{LLRQ_LIBM_E_JN___IEEE754_JN_15}
 *        13. Set @p v to @p{two / x}. @llrref{LLRQ_LIBM_E_JN___IEEE754_JN_15}
 *        14. Set @p tmp to @p{tmp * __ieee754_log(fabs(v * tmp))}.
 *            @llrref{LLRQ_LIBM_E_JN___IEEE754_JN_15}
 *        15. If @p tmp is less than @p{7.09782712893383973096e+02}:
 *            @llrref{LLRQ_LIBM_E_JN___IEEE754_JN_16}
 *            1. Set @p i to @p{un - 1}. Set @p di to @p{two * (double)i}; then
 *               while @p i is greater than @p 0, repeat (after each pass:
 *               decrement @p i):
 *               1. Set @p temp to @p b.
 *               2. Multiply @p b by @p di.
 *               3. Set @p b to @p{b / x - a}.
 *               4. Set @p a to @p temp.
 *               5. Subtract @p{two} from @p di.
 *        16. Otherwise: @llrref{LLRQ_LIBM_E_JN___IEEE754_JN_17}
 *            1. Set @p i to @p{un - 1}. Set @p di to @p{two * (double)i}; then
 *               while @p i is greater than @p 0, repeat (after each pass:
 *               decrement @p i):
 *               1. Set @p temp to @p b.
 *               2. Multiply @p b by @p di.
 *               3. Set @p b to @p{b / x - a}.
 *               4. Set @p a to @p temp.
 *               5. Subtract @p{two} from @p di.
 *               6. If @p b is greater than @p{1e100}:
 *                  @llrref{LLRQ_LIBM_E_JN___IEEE754_JN_18}
 *                  1. Divide @p a by @p b.
 *                  2. Divide @p t by @p b.
 *                  3. Set @p b to @p{one}.
 *        17. Call @p{__ieee754_j0()} with the argument @p x, and store the
 *            result in @p z. @llrref{LLRQ_LIBM_E_JN___IEEE754_JN_19}
 *        18. Call @p{__ieee754_j1()} with the argument @p x, and store the
 *            result in @p w. @llrref{LLRQ_LIBM_E_JN___IEEE754_JN_19}
 *        19. If @p{fabs(z)} is greater than or equal to @p{fabs(w)}:
 *            @llrref{LLRQ_LIBM_E_JN___IEEE754_JN_20}
 *            1. Set @p b to @p{(t * z / b)}.
 *        20. Otherwise: @llrref{LLRQ_LIBM_E_JN___IEEE754_JN_21}
 *            1. Set @p b to @p{(t * w / a)}.
 * 15. If @p sgn is equal to @p 1: @llrref{LLRQ_LIBM_E_JN___IEEE754_JN_22}
 *     1. Return @p{-b}.
 * 16. Otherwise: @llrref{LLRQ_LIBM_E_JN___IEEE754_JN_23}
 *     1. Return @p b.
 *
 * @calls
 * - `__ieee754_j0()`
 * - `__ieee754_j1()`
 * - fabs()
 * - cos()
 * - sin()
 * - sqrt()
 * - `__ieee754_log()`
 */
double
__ieee754_jn(int n, double x)
{
	int32_t hx,ix, sgn;
	uint32_t i,lx,un;
	double a, b, temp, di;
	double z, w;

	temp = 0;
    /* J(-n,x) = (-1)^n * J(n, x), J(n, -x) = (-1)^n * J(n, x)
     * Thus, J(-n,x) = J(n,-x)
     */
	EXTRACT_WORDS(hx,lx,x);
	ix = 0x7fffffff & hx;
    /* if J(n,NaN) is NaN */
	if((ix | ((uint32_t)(lx | -lx)) >> 31) > 0x7ff00000) {
	    return x + x;
	}
	if(hx == 0x7ff00000) {
	    return zero;	/* J(n,+inf) is +0 */
	}
	if(n < 0){
		un = 0U - (uint32_t)n;	/* |n|, also for INT_MIN */
		x = -x;
		hx ^= 0x80000000;
	} else {
		un = (uint32_t)n;
	}
	if(un == 0) {
	    return(__ieee754_j0(x));
	}
	if(un == 1) {
	    return(__ieee754_j1(x));
	}
	sgn = (un & 1) & (hx >> 31);	/* even n -- 0, odd n -- sign(x) */
	x = fabs(x);
	if((ix | lx) == 0 || ix >= 0x7ff00000) { 	/* if x is 0 or inf */
	    b = zero;
	} else if((double)un <= x) {
		/* Safe to use J(n+1,x)=2n/x *J(n,x)-J(n-1,x) */
	    if(ix >= 0x52D00000) { /* x > 2**302 */
    /* (x >> n**2)
     *	    Jn(x) = cos(x-(2n+1)*pi/4)*sqrt(2/x*pi)
     *	    Yn(x) = sin(x-(2n+1)*pi/4)*sqrt(2/x*pi)
     *	    Let s=sin(x), c=cos(x),
     *		xn=x-(2n+1)*pi/4, sqt2 = sqrt(2),then
     *
     *		   n	sin(xn)*sqt2	cos(xn)*sqt2
     *		----------------------------------
     *		   0	 s-c		 c+s
     *		   1	-s-c 		-c+s
     *		   2	-s+c		-c-s
     *		   3	 s+c		 c-s
     */
		switch(un & 3) {
		    case 0: temp = cos(x) + sin(x); break;
		    case 1: temp = -cos(x) + sin(x); break;
		    case 2: temp = -cos(x) - sin(x); break;
		    case 3: temp = cos(x) - sin(x); break;
		}
		b = invsqrtpi * temp / sqrt(x);
	    } else {
	        a = __ieee754_j0(x);
	        b = __ieee754_j1(x);
	        for(i = 1;i < un;i++){
		    temp = b;
		    b = b * ((two * (double)i) / x) - a; /* avoid underflow */
		    a = temp;
	        }
	    }
	} else {
	    if(ix < 0x3e100000) {	/* x < 2**-29 */
    /* x is tiny, return the first Taylor expansion of J(n,x)
     * J(n,x) = 1/n!*(x/2)^n  - ...
     */
		if(un > 33) {	/* underflow */
		    b = zero;
		} else {
		    temp = x * 0.5; b = temp;
		    for (a = one,i = 2;i <= un;i++) {
			a *= (double)i;		/* a = n! */
			b *= temp;		/* b = (x/2)^n */
		    }
		    b = b / a;
		}
	    } else {
		/* use backward recurrence */
		/* 			x      x^2      x^2
		 *  J(n,x)/J(n-1,x) =  ----   ------   ------   .....
		 *			2n  - 2(n+1) - 2(n+2)
		 *
		 * 			1      1        1
		 *  (for large x)   =  ----  ------   ------   .....
		 *			2n   2(n+1)   2(n+2)
		 *			-- - ------ - ------ -
		 *			 x     x         x
		 *
		 * Let w = 2n/x and h=2/x, then the above quotient
		 * is equal to the continued fraction:
		 *		    1
		 *	= -----------------------
		 *		       1
		 *	   w - -----------------
		 *			  1
		 * 	        w+h - ---------
		 *		       w+2h - ...
		 *
		 * To determine how many terms needed, let
		 * Q(0) = w, Q(1) = w(w+h) - 1,
		 * Q(k) = (w+k*h)*Q(k-1) - Q(k-2),
		 * When Q(k) > 1e4	good for single
		 * When Q(k) > 1e9	good for double
		 * When Q(k) > 1e17	good for quadruple
		 */
	    /* determine k */
		double t,v;
		double q0,q1,h,tmp,dm; int32_t k;
		w = (two * (double)un) / x; h = 2.0 / (double)x;
		q0 = w;  z = w + h; q1 = w * z - 1.0; k = 1;
		while(q1 < 1.0e9) {
			k += 1; z += h;
			tmp = z * q1 - q0;
			q0 = q1;
			q1 = tmp;
		}
		dm = two * (double)un;
		for(t = zero, di = two * ((double)un + (double)k); di >= dm;
		    di -= two) {
		    t = one / (di / x - t);
		}
		a = t;
		b = one;
		/*  estimate log((2/x)^n*n!) = n*log(2/x)+n*ln(n)
		 *  Hence, if n*(log(2n/x)) > ...
		 *  single 8.8722839355e+01
		 *  double 7.09782712893383973096e+02
		 *  long double 1.1356523406294143949491931077970765006170e+04
		 *  then recurrent value may overflow and the result is
		 *  likely underflow to zero
		 */
		tmp = (double)un;
		v = two / x;
		tmp = tmp * __ieee754_log(fabs(v * tmp));
		if(tmp < 7.09782712893383973096e+02) {
	    	    for(i = un - 1,di = two * (double)i;i > 0;i--){
		        temp = b;
			b *= di;
			b = b / x - a;
		        a = temp;
			di -= two;
	     	    }
		} else {
	    	    for(i = un - 1,di = two * (double)i;i > 0;i--){
		        temp = b;
			b *= di;
			b = b / x - a;
		        a = temp;
			di -= two;
		    /* scale b to avoid spurious overflow */
			if(b > 1e100) {
			    a /= b;
			    t /= b;
			    b = one;
			}
	     	    }
		}
	    /* j0() and j1() lose their relative accuracy near their zeros,
	     * which never coincide: scale by the one of larger magnitude. */
		z = __ieee754_j0(x);
		w = __ieee754_j1(x);
		if(fabs(z) >= fabs(w)) {
		    b = (t * z / b);
		} else {
		    b = (t * w / a);
		}
	    }
	}
	if(sgn == 1) {
	    return -b;
	} else {
	    return b;
	}
}

/**
 * @funcname __ieee754_yn
 *
 * @description
 * Computes the Bessel function of the second kind of order n of x: the IEEE 754
 * core of yn().
 *
 * @params
 * @table
 * @row{n, int, [in] The order.}
 * @row{x, double, [in] The argument.}
 * @endtable
 *
 * @return The Bessel function of the second kind of order n of x.
 *
 * @globals
 * @table
 * @row{invsqrtpi, const double, A constant of the algorithm}
 * @row{one, const double, A constant of the algorithm}
 * @row{zero, const double, A constant of the algorithm}
 * @endtable
 *
 * @locals
 * @table
 * @row{a, double, A temporary of the computation}
 * @row{b, double, A temporary of the computation}
 * @row{high, uint32_t, The high word of b}
 * @row{hx, int32_t, The high word of x}
 * @row{i, uint32_t, The index of the recurrence}
 * @row{ix, int32_t, The high word of x without its sign bit}
 * @row{lx, uint32_t, The low word of x}
 * @row{sign, int32_t, The sign of the result for a positive Y(|n|, x): 1 or -1}
 * @row{temp, double, A temporary of the computation}
 * @row{un, uint32_t, The magnitude of n}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBM_E_JN___IEEE754_YN_01}: If @p n is -1, 0 or 1, @p x is
 *   positive and less than 0.5, and the magnitude of the Bessel function of the
 *   second kind of order @p n of @p x is not greater than the largest finite
 *   double, @p{__ieee754_yn()} shall return that function within 4 ulp of the
 *   exact value when the rounding direction is to nearest.
 *   @traced_from{SRQ_LIBM_BESSEL_002, SRQ_LIBM_GEN_007}
 *   @traces_to{LLRQ_LIBM_E_JN___IEEE754_YN_02, LLRQ_LIBM_E_JN___IEEE754_YN_03,
 *     LLRQ_LIBM_E_JN___IEEE754_YN_08, LLRQ_LIBM_E_JN___IEEE754_YN_09}
 * - @hlrid{HLRQ_LIBM_E_JN___IEEE754_YN_02}: If @p n is -1, 0 or 1 and @p x is
 *   finite and at least 0.5, @p{__ieee754_yn()} shall return the Bessel
 *   function of the second kind of order @p n of @p x with an error not greater
 *   than 5 ulp of the larger of the magnitude of the exact value and
 *   @p{sqrt(2 / (pi * |x|))}, the amplitude of its oscillation, when the
 *   rounding direction is to nearest.
 *   @traced_from{SRQ_LIBM_BESSEL_002, SRQ_LIBM_GEN_007}
 *   @traces_to{LLRQ_LIBM_E_JN___IEEE754_YN_02, LLRQ_LIBM_E_JN___IEEE754_YN_03,
 *     LLRQ_LIBM_E_JN___IEEE754_YN_08, LLRQ_LIBM_E_JN___IEEE754_YN_09}
 * - @hlrid{HLRQ_LIBM_E_JN___IEEE754_YN_03}: If the magnitude of @p n is at
 *   least 2, @p x is positive and less than the magnitude of @p n, and the
 *   magnitude of the Bessel function of the second kind of order @p n of @p x
 *   is not greater than half the largest finite double, @p{__ieee754_yn()}
 *   shall return that function within @p{|n| + 5} ulp of the exact value when
 *   the rounding direction is to nearest.
 *   @traced_from{SRQ_LIBM_BESSEL_002, SRQ_LIBM_GEN_007}
 *   @traces_to{LLRQ_LIBM_E_JN___IEEE754_YN_02, LLRQ_LIBM_E_JN___IEEE754_YN_03,
 *     LLRQ_LIBM_E_JN___IEEE754_YN_11, LLRQ_LIBM_E_JN___IEEE754_YN_12,
 *     LLRQ_LIBM_E_JN___IEEE754_YN_13}
 * - @hlrid{HLRQ_LIBM_E_JN___IEEE754_YN_04}: If the magnitude of @p n is at
 *   least 2 and @p x is finite and at least the magnitude of @p n,
 *   @p{__ieee754_yn()} shall return the Bessel function of the second kind of
 *   order @p n of @p x with an error not greater than @p{|n| + 5} ulp of the
 *   larger of the magnitude of the exact value and @p{sqrt(2 / (pi * |x|))},
 *   the amplitude of its oscillation, when the rounding direction is to
 *   nearest.
 *   @traced_from{SRQ_LIBM_BESSEL_002, SRQ_LIBM_GEN_007}
 *   @traces_to{LLRQ_LIBM_E_JN___IEEE754_YN_02, LLRQ_LIBM_E_JN___IEEE754_YN_03,
 *     LLRQ_LIBM_E_JN___IEEE754_YN_10, LLRQ_LIBM_E_JN___IEEE754_YN_11,
 *     LLRQ_LIBM_E_JN___IEEE754_YN_12, LLRQ_LIBM_E_JN___IEEE754_YN_13}
 * - @hlrid{HLRQ_LIBM_E_JN___IEEE754_YN_05}: If @p x is +0 or -0 and @p n is not
 *   both negative and odd, @p{__ieee754_yn()} shall return @p{-HUGE_VAL} and
 *   raise @p{FE_DIVBYZERO}.
 *   @traced_from{SRQ_LIBM_BESSEL_002}
 *   @traces_to{LLRQ_LIBM_E_JN___IEEE754_YN_02, LLRQ_LIBM_E_JN___IEEE754_YN_03,
 *     LLRQ_LIBM_E_JN___IEEE754_YN_04}
 * - @hlrid{HLRQ_LIBM_E_JN___IEEE754_YN_06}: If @p x is +0 or -0 and @p n is
 *   negative and odd, @p{__ieee754_yn()} shall return @p{HUGE_VAL} and raise
 *   @p{FE_DIVBYZERO}.
 *   @traced_from{SRQ_LIBM_BESSEL_002}
 *   @traces_to{LLRQ_LIBM_E_JN___IEEE754_YN_02, LLRQ_LIBM_E_JN___IEEE754_YN_05}
 * - @hlrid{HLRQ_LIBM_E_JN___IEEE754_YN_07}: If @p x is less than 0,
 *   @p{__ieee754_yn()} shall return a NaN and raise @p{FE_INVALID}.
 *   @traced_from{SRQ_LIBM_BESSEL_002}
 *   @traces_to{LLRQ_LIBM_E_JN___IEEE754_YN_06}
 * - @hlrid{HLRQ_LIBM_E_JN___IEEE754_YN_08}: If @p x is +infinity,
 *   @p{__ieee754_yn()} shall return +0.
 *   @traced_from{SRQ_LIBM_BESSEL_002}
 *   @traces_to{LLRQ_LIBM_E_JN___IEEE754_YN_07}
 * - @hlrid{HLRQ_LIBM_E_JN___IEEE754_YN_09}: If @p x is a NaN,
 *   @p{__ieee754_yn()} shall return a NaN.
 *   @traced_from{SRQ_LIBM_BESSEL_002}
 *   @traces_to{LLRQ_LIBM_E_JN___IEEE754_YN_01}
 * - @hlrid{HLRQ_LIBM_E_JN___IEEE754_YN_10}: If @p x is positive and the Bessel
 *   function of the second kind of order @p n of @p x is less than minus the
 *   largest finite double, @p{__ieee754_yn()} shall return @p{-HUGE_VAL} and
 *   raise @p{FE_OVERFLOW}, when the rounding direction is to nearest.
 *   @traced_from{SRQ_LIBM_BESSEL_002}
 *   @traces_to{LLRQ_LIBM_E_JN___IEEE754_YN_02, LLRQ_LIBM_E_JN___IEEE754_YN_03,
 *     LLRQ_LIBM_E_JN___IEEE754_YN_09, LLRQ_LIBM_E_JN___IEEE754_YN_11,
 *     LLRQ_LIBM_E_JN___IEEE754_YN_12}
 * - @hlrid{HLRQ_LIBM_E_JN___IEEE754_YN_11}: If @p x is positive and the Bessel
 *   function of the second kind of order @p n of @p x is greater than the
 *   largest finite double, @p{__ieee754_yn()} shall return @p{HUGE_VAL} and
 *   raise @p{FE_OVERFLOW}, when the rounding direction is to nearest.
 *   @traced_from{SRQ_LIBM_BESSEL_002}
 *   @traces_to{LLRQ_LIBM_E_JN___IEEE754_YN_02, LLRQ_LIBM_E_JN___IEEE754_YN_09,
 *     LLRQ_LIBM_E_JN___IEEE754_YN_11, LLRQ_LIBM_E_JN___IEEE754_YN_13}
 * - @hlrid{HLRQ_LIBM_E_JN___IEEE754_YN_12}: If the magnitude of @p n is at
 *   least 2, @p x is positive and the magnitude of the Bessel function of the
 *   second kind of order @p n of @p x is greater than half the largest finite
 *   double and not greater than the largest finite double, @p{__ieee754_yn()}
 *   shall return a value with the sign of that function and a magnitude of at
 *   least half the largest finite double, when the rounding direction is to
 *   nearest.
 *   @traced_from{SRQ_LIBM_BESSEL_002}
 *   @traces_to{LLRQ_LIBM_E_JN___IEEE754_YN_02, LLRQ_LIBM_E_JN___IEEE754_YN_03,
 *     LLRQ_LIBM_E_JN___IEEE754_YN_11, LLRQ_LIBM_E_JN___IEEE754_YN_12,
 *     LLRQ_LIBM_E_JN___IEEE754_YN_13}
 *
 * @llr
 * - @llrid{LLRQ_LIBM_E_JN___IEEE754_YN_01}: If
 *   @p{(ix | ((uint32_t)(lx | -lx)) >> 31)}, with @p ix the high word of @p x
 *   without its sign bit and @p lx its low word, is greater than @p{0x7ff00000}
 *   (@p x is a NaN), @p{__ieee754_yn()} shall return @p{x + x}.
 *   @traced_from{HLRQ_LIBM_E_JN___IEEE754_YN_09}
 * - @llrid{LLRQ_LIBM_E_JN___IEEE754_YN_02}: If @p x is not a NaN and @p n is
 *   less than 0, @p{__ieee754_yn()} shall set @p un to @p{0U - (uint32_t)n},
 *   the magnitude of @p n, and @p sign to @p{1 - (int32_t)((un & 1) << 1)}, -1
 *   if @p un is odd and 1 if it is even.
 *   @traced_from{HLRQ_LIBM_E_JN___IEEE754_YN_01,
 *     HLRQ_LIBM_E_JN___IEEE754_YN_02, HLRQ_LIBM_E_JN___IEEE754_YN_03,
 *     HLRQ_LIBM_E_JN___IEEE754_YN_04, HLRQ_LIBM_E_JN___IEEE754_YN_05,
 *     HLRQ_LIBM_E_JN___IEEE754_YN_06, HLRQ_LIBM_E_JN___IEEE754_YN_10,
 *     HLRQ_LIBM_E_JN___IEEE754_YN_11, HLRQ_LIBM_E_JN___IEEE754_YN_12}
 * - @llrid{LLRQ_LIBM_E_JN___IEEE754_YN_03}: If @p x is not a NaN and @p n is
 *   not less than 0, @p{__ieee754_yn()} shall set @p un to @p{(uint32_t)n} and
 *   @p sign to 1.
 *   @traced_from{HLRQ_LIBM_E_JN___IEEE754_YN_01,
 *     HLRQ_LIBM_E_JN___IEEE754_YN_02, HLRQ_LIBM_E_JN___IEEE754_YN_03,
 *     HLRQ_LIBM_E_JN___IEEE754_YN_04, HLRQ_LIBM_E_JN___IEEE754_YN_05,
 *     HLRQ_LIBM_E_JN___IEEE754_YN_10, HLRQ_LIBM_E_JN___IEEE754_YN_12}
 * - @llrid{LLRQ_LIBM_E_JN___IEEE754_YN_04}: If @p{(ix | lx)} is 0 (@p x is +0
 *   or -0) and @p sign is greater than 0, @p{__ieee754_yn()} shall return
 *   @p{-one / zero}.
 *   @traced_from{HLRQ_LIBM_E_JN___IEEE754_YN_05}
 * - @llrid{LLRQ_LIBM_E_JN___IEEE754_YN_05}: If @p{(ix | lx)} is 0 (@p x is +0
 *   or -0) and @p sign is not greater than 0, @p{__ieee754_yn()} shall return
 *   @p{one / zero}.
 *   @traced_from{HLRQ_LIBM_E_JN___IEEE754_YN_06}
 * - @llrid{LLRQ_LIBM_E_JN___IEEE754_YN_06}: If @p hx, the high word of @p x, is
 *   less than 0, @p x is not -0 and @p x is not a NaN (@p x is negative),
 *   @p{__ieee754_yn()} shall return @p{zero / zero}.
 *   @traced_from{HLRQ_LIBM_E_JN___IEEE754_YN_07}
 * - @llrid{LLRQ_LIBM_E_JN___IEEE754_YN_07}: If @p ix is @p{0x7ff00000} and
 *   @p hx is not less than 0 (@p x is +infinity), @p{__ieee754_yn()} shall
 *   return @p{zero}.
 *   @traced_from{HLRQ_LIBM_E_JN___IEEE754_YN_08}
 * - @llrid{LLRQ_LIBM_E_JN___IEEE754_YN_08}: If @p x is positive and finite and
 *   @p un is 0, @p{__ieee754_yn()} shall call @p{__ieee754_y0()} once with @p x
 *   and return its result.
 *   @traced_from{HLRQ_LIBM_E_JN___IEEE754_YN_01,
 *     HLRQ_LIBM_E_JN___IEEE754_YN_02}
 * - @llrid{LLRQ_LIBM_E_JN___IEEE754_YN_09}: If @p x is positive and finite and
 *   @p un is 1, @p{__ieee754_yn()} shall call @p{__ieee754_y1()} once with @p x
 *   and return @p sign times its result.
 *   @traced_from{HLRQ_LIBM_E_JN___IEEE754_YN_01,
 *     HLRQ_LIBM_E_JN___IEEE754_YN_02, HLRQ_LIBM_E_JN___IEEE754_YN_10,
 *     HLRQ_LIBM_E_JN___IEEE754_YN_11}
 * - @llrid{LLRQ_LIBM_E_JN___IEEE754_YN_10}: If @p x is positive and finite,
 *   @p un is at least 2 and @p ix is at least @p{0x52D00000},
 *   @p{__ieee754_yn()} shall call @p sin() and @p cos() once each with @p x,
 *   set @p temp, for @p{un & 3} equal to 0, 1, 2 and 3, to @p{sin(x) - cos(x)},
 *   @p{-sin(x) - cos(x)}, @p{-sin(x) + cos(x)} and @p{sin(x) + cos(x)}, call
 *   @p sqrt() once with @p x and set @p b to @p{invsqrtpi * temp / sqrt(x)}.
 *   @traced_from{HLRQ_LIBM_E_JN___IEEE754_YN_04}
 * - @llrid{LLRQ_LIBM_E_JN___IEEE754_YN_11}: If @p x is positive and finite,
 *   @p un is at least 2 and @p ix is less than @p{0x52D00000},
 *   @p{__ieee754_yn()} shall call @p{__ieee754_y0()} and @p{__ieee754_y1()}
 *   once each with @p x and set @p a and @p b to their results, then, for @p i
 *   from 1 while @p i is less than @p un and the high word of @p b is not
 *   @p{0xfff00000} (@p b is not -infinity), set @p b to
 *   @p{((two * (double)i) / x) * b - a} and @p a to the previous @p b.
 *   @traced_from{HLRQ_LIBM_E_JN___IEEE754_YN_03,
 *     HLRQ_LIBM_E_JN___IEEE754_YN_04, HLRQ_LIBM_E_JN___IEEE754_YN_10,
 *     HLRQ_LIBM_E_JN___IEEE754_YN_11, HLRQ_LIBM_E_JN___IEEE754_YN_12}
 * - @llrid{LLRQ_LIBM_E_JN___IEEE754_YN_12}: If @p x is positive and finite,
 *   @p un is at least 2 and @p sign is greater than 0, @p{__ieee754_yn()} shall
 *   return @p b.
 *   @traced_from{HLRQ_LIBM_E_JN___IEEE754_YN_03,
 *     HLRQ_LIBM_E_JN___IEEE754_YN_04, HLRQ_LIBM_E_JN___IEEE754_YN_10,
 *     HLRQ_LIBM_E_JN___IEEE754_YN_12}
 * - @llrid{LLRQ_LIBM_E_JN___IEEE754_YN_13}: If @p x is positive and finite,
 *   @p un is at least 2 and @p sign is not greater than 0, @p{__ieee754_yn()}
 *   shall return @p{-b}.
 *   @traced_from{HLRQ_LIBM_E_JN___IEEE754_YN_03,
 *     HLRQ_LIBM_E_JN___IEEE754_YN_04, HLRQ_LIBM_E_JN___IEEE754_YN_11,
 *     HLRQ_LIBM_E_JN___IEEE754_YN_12}
 *
 * @design
 * 1. Set @p temp to @p 0. @llrref{LLRQ_LIBM_E_JN___IEEE754_YN_01},
 *    @llrref{LLRQ_LIBM_E_JN___IEEE754_YN_02},
 *    @llrref{LLRQ_LIBM_E_JN___IEEE754_YN_03},
 *    @llrref{LLRQ_LIBM_E_JN___IEEE754_YN_04},
 *    @llrref{LLRQ_LIBM_E_JN___IEEE754_YN_05},
 *    @llrref{LLRQ_LIBM_E_JN___IEEE754_YN_06},
 *    @llrref{LLRQ_LIBM_E_JN___IEEE754_YN_07},
 *    @llrref{LLRQ_LIBM_E_JN___IEEE754_YN_08},
 *    @llrref{LLRQ_LIBM_E_JN___IEEE754_YN_09},
 *    @llrref{LLRQ_LIBM_E_JN___IEEE754_YN_10},
 *    @llrref{LLRQ_LIBM_E_JN___IEEE754_YN_11},
 *    @llrref{LLRQ_LIBM_E_JN___IEEE754_YN_12},
 *    @llrref{LLRQ_LIBM_E_JN___IEEE754_YN_13}
 * 2. Use the macro @p EXTRACT_WORDS() with the arguments @p hx, @p lx and @p x.
 *    @llrref{LLRQ_LIBM_E_JN___IEEE754_YN_01},
 *    @llrref{LLRQ_LIBM_E_JN___IEEE754_YN_02},
 *    @llrref{LLRQ_LIBM_E_JN___IEEE754_YN_03},
 *    @llrref{LLRQ_LIBM_E_JN___IEEE754_YN_04},
 *    @llrref{LLRQ_LIBM_E_JN___IEEE754_YN_05},
 *    @llrref{LLRQ_LIBM_E_JN___IEEE754_YN_06},
 *    @llrref{LLRQ_LIBM_E_JN___IEEE754_YN_07},
 *    @llrref{LLRQ_LIBM_E_JN___IEEE754_YN_08},
 *    @llrref{LLRQ_LIBM_E_JN___IEEE754_YN_09},
 *    @llrref{LLRQ_LIBM_E_JN___IEEE754_YN_10},
 *    @llrref{LLRQ_LIBM_E_JN___IEEE754_YN_11},
 *    @llrref{LLRQ_LIBM_E_JN___IEEE754_YN_12},
 *    @llrref{LLRQ_LIBM_E_JN___IEEE754_YN_13}
 * 3. Set @p ix to @p{0x7fffffff & hx}. @llrref{LLRQ_LIBM_E_JN___IEEE754_YN_01},
 *    @llrref{LLRQ_LIBM_E_JN___IEEE754_YN_02},
 *    @llrref{LLRQ_LIBM_E_JN___IEEE754_YN_03},
 *    @llrref{LLRQ_LIBM_E_JN___IEEE754_YN_04},
 *    @llrref{LLRQ_LIBM_E_JN___IEEE754_YN_05},
 *    @llrref{LLRQ_LIBM_E_JN___IEEE754_YN_06},
 *    @llrref{LLRQ_LIBM_E_JN___IEEE754_YN_07},
 *    @llrref{LLRQ_LIBM_E_JN___IEEE754_YN_08},
 *    @llrref{LLRQ_LIBM_E_JN___IEEE754_YN_09},
 *    @llrref{LLRQ_LIBM_E_JN___IEEE754_YN_10},
 *    @llrref{LLRQ_LIBM_E_JN___IEEE754_YN_11},
 *    @llrref{LLRQ_LIBM_E_JN___IEEE754_YN_12},
 *    @llrref{LLRQ_LIBM_E_JN___IEEE754_YN_13}
 * 4. If @p{(ix | ((uint32_t)(lx | -lx)) >> 31)} is greater than @p{0x7ff00000}:
 *    @llrref{LLRQ_LIBM_E_JN___IEEE754_YN_01}
 *    1. Return @p{x + x}.
 * 5. Set @p sign to @p 1. @llrref{LLRQ_LIBM_E_JN___IEEE754_YN_02},
 *    @llrref{LLRQ_LIBM_E_JN___IEEE754_YN_03}
 * 6. If @p n is less than @p 0: @llrref{LLRQ_LIBM_E_JN___IEEE754_YN_02}
 *    1. Set @p un to @p{0U - (uint32_t)n}.
 *    2. Set @p sign to @p{1 - (int32_t)((un & 1) << 1)}.
 * 7. Otherwise: @llrref{LLRQ_LIBM_E_JN___IEEE754_YN_03}
 *    1. Set @p un to @p{(uint32_t)n}.
 * 8. If @p{(ix | lx)} is equal to @p 0:
 *    @llrref{LLRQ_LIBM_E_JN___IEEE754_YN_04},
 *    @llrref{LLRQ_LIBM_E_JN___IEEE754_YN_05}
 *    1. If @p sign is greater than @p 0:
 *       @llrref{LLRQ_LIBM_E_JN___IEEE754_YN_04}
 *       1. Return @p{-one / zero}.
 *    2. Otherwise: @llrref{LLRQ_LIBM_E_JN___IEEE754_YN_05}
 *       1. Return @p{one / zero}.
 * 9. If @p hx is less than @p 0: @llrref{LLRQ_LIBM_E_JN___IEEE754_YN_06}
 *    1. Return @p{zero / zero}.
 * 10. If @p ix is equal to @p{0x7ff00000}:
 *     @llrref{LLRQ_LIBM_E_JN___IEEE754_YN_07}
 *     1. Return @p{zero}.
 * 11. If @p un is equal to @p 0: @llrref{LLRQ_LIBM_E_JN___IEEE754_YN_08}
 *     1. Call @p{__ieee754_y0()} with the argument @p x, and return its result.
 * 12. If @p un is equal to @p 1: @llrref{LLRQ_LIBM_E_JN___IEEE754_YN_09}
 *     1. Call @p{__ieee754_y1()} with the argument @p x, and return @p sign
 *        times its result.
 * 13. If @p ix is greater than or equal to @p{0x52D00000}:
 *     @llrref{LLRQ_LIBM_E_JN___IEEE754_YN_10}
 *     1. Depending on @p{un & 3}:
 *        1. Case @p 0:
 *           1. Set @p temp to @p{sin(x) - cos(x)}.
 *           2. Leave the switch.
 *        2. Case @p 1:
 *           1. Set @p temp to @p{-sin(x) - cos(x)}.
 *           2. Leave the switch.
 *        3. Case @p 2:
 *           1. Set @p temp to @p{-sin(x) + cos(x)}.
 *           2. Leave the switch.
 *        4. Case @p 3:
 *           1. Set @p temp to @p{sin(x) + cos(x)}.
 *           2. Leave the switch.
 *     2. Set @p b to @p{invsqrtpi * temp / sqrt(x)}.
 * 14. Otherwise: @llrref{LLRQ_LIBM_E_JN___IEEE754_YN_11}
 *     1. Call @p{__ieee754_y0()} with the argument @p x, and store the result
 *        in @p a.
 *     2. Call @p{__ieee754_y1()} with the argument @p x, and store the result
 *        in @p b.
 *     3. Use the macro @p GET_HIGH_WORD() with the arguments @p high and @p b.
 *     4. Set @p i to @p 1; then while @p i is less than @p un and @p high is
 *        not equal to @p{0xfff00000}, repeat (after each pass: increment @p i):
 *        1. Set @p temp to @p b.
 *        2. Set @p b to @p{((two * (double)i) / x) * b - a}.
 *        3. Use the macro @p GET_HIGH_WORD() with the arguments @p high and
 *           @p b.
 *        4. Set @p a to @p temp.
 * 15. If @p sign is greater than @p 0: @llrref{LLRQ_LIBM_E_JN___IEEE754_YN_12}
 *     1. Return @p b.
 * 16. Otherwise: @llrref{LLRQ_LIBM_E_JN___IEEE754_YN_13}
 *     1. Return @p{-b}.
 *
 * @calls
 * - `__ieee754_y0()`
 * - `__ieee754_y1()`
 * - sin()
 * - cos()
 * - sqrt()
 */
double
__ieee754_yn(int n, double x)
{
	int32_t hx,ix;
	int32_t sign;
	uint32_t i,lx,un;
	double a, b, temp;

	temp = 0;
	EXTRACT_WORDS(hx,lx,x);
	ix = 0x7fffffff & hx;
    /* if Y(n,NaN) is NaN */
	if((ix | ((uint32_t)(lx | -lx)) >> 31) > 0x7ff00000) {
	    return x + x;
	}
	sign = 1;
	if(n < 0){
		un = 0U - (uint32_t)n;	/* |n|, also for INT_MIN */
		sign = 1 - (int32_t)((un & 1) << 1);
	} else {
		un = (uint32_t)n;
	}
	/* -inf, +inf for negative odd n */
	if((ix | lx) == 0) {
		if(sign > 0) {
			return -one / zero;
		} else {
			return one / zero;
		}
	}
	if(hx < 0) {
	    return zero / zero;
	}
	if(ix == 0x7ff00000) {
	    return zero;	/* Y(n,+inf) is +0 */
	}
	if(un == 0) {
	    return(__ieee754_y0(x));
	}
	if(un == 1) {
	    return(sign * __ieee754_y1(x));
	}
	if(ix >= 0x52D00000) { /* x > 2**302 */
    /* (x >> n**2)
     *	    Jn(x) = cos(x-(2n+1)*pi/4)*sqrt(2/x*pi)
     *	    Yn(x) = sin(x-(2n+1)*pi/4)*sqrt(2/x*pi)
     *	    Let s=sin(x), c=cos(x),
     *		xn=x-(2n+1)*pi/4, sqt2 = sqrt(2),then
     *
     *		   n	sin(xn)*sqt2	cos(xn)*sqt2
     *		----------------------------------
     *		   0	 s-c		 c+s
     *		   1	-s-c 		-c+s
     *		   2	-s+c		-c-s
     *		   3	 s+c		 c-s
     */
		switch(un & 3) {
		    case 0: temp = sin(x) - cos(x); break;
		    case 1: temp = -sin(x) - cos(x); break;
		    case 2: temp = -sin(x) + cos(x); break;
		    case 3: temp = sin(x) + cos(x); break;
		}
		b = invsqrtpi * temp / sqrt(x);
	} else {
	    uint32_t high;
	    a = __ieee754_y0(x);
	    b = __ieee754_y1(x);
	/* quit if b is -inf */
	    GET_HIGH_WORD(high,b);
	    for(i = 1;i < un && high != 0xfff00000;i++){
		temp = b;
		b = ((two * (double)i) / x) * b - a;
		GET_HIGH_WORD(high,b);
		a = temp;
	    }
	}
	if(sign > 0) {
	    return b;
	} else {
	    return -b;
	}
}
