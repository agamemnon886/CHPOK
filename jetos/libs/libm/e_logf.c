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
 * Modified by Kirill Brazhnikov, 2026-12-17: high and low level requirements of
 * __ieee754_logf().
 * Modified by Kirill Brazhnikov, 2026-12-24: one space on each side of the
 * binary operators, also in the code that the comments quote; the bodies of if,
 * else and loops are in braces.
 * Modified by Kirill Brazhnikov, 2026-12-27: the comments use the present names
 * of the libraries.
 * The modifications are distributed under the POK licence
 * (BSD-2-Clause, see POK-LICENSE).
 */

/* e_logf.c -- float version of e_log.c.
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
 * @p{__ieee754_logf()} of libm (fdlibm, from Sun Microsystems).
 */

#include "math_private.h"

static const float
ln2_hi = 6.9313812256e-01,	/* 0x3f317180 */
ln2_lo = 9.0580006145e-06,	/* 0x3717f7d1 */
two25 = 3.355443200e+07,	/* 0x4c000000 */
Lg1 = 6.6666668653e-01,	/* 3F2AAAAB */
Lg2 = 4.0000000596e-01,	/* 3ECCCCCD */
Lg3 = 2.8571429849e-01, /* 3E924925 */
Lg4 = 2.2222198546e-01, /* 3E638E29 */
Lg5 = 1.8183572590e-01, /* 3E3A3325 */
Lg6 = 1.5313838422e-01, /* 3E1CD04F */
Lg7 = 1.4798198640e-01; /* 3E178897 */

static const float zero = 0.0;

/**
 * @funcname __ieee754_logf
 *
 * @description
 * Computes the natural logarithm of x, in float: the IEEE 754 core of logf().
 *
 * @params
 * @table
 * @row{x, float, [in] The argument.}
 * @endtable
 *
 * @return The result.
 *
 * @globals
 * @table
 * @row{Lg1, const float, A constant of the algorithm}
 * @row{Lg2, const float, A constant of the algorithm}
 * @row{Lg3, const float, A constant of the algorithm}
 * @row{Lg4, const float, A constant of the algorithm}
 * @row{Lg5, const float, A constant of the algorithm}
 * @row{Lg6, const float, A constant of the algorithm}
 * @row{Lg7, const float, A constant of the algorithm}
 * @row{ln2_hi, const float, A constant of the algorithm}
 * @row{ln2_lo, const float, A constant of the algorithm}
 * @row{two25, const float, A constant of the algorithm}
 * @row{zero, const float, A constant of the algorithm}
 * @endtable
 *
 * @locals
 * @table
 * @row{R, float, A temporary of the computation}
 * @row{dk, float, A temporary of the computation}
 * @row{f, float, A temporary of the computation}
 * @row{hfsq, float, A temporary of the computation}
 * @row{i, int32_t, A temporary of the computation}
 * @row{ix, int32_t, The bits of x}
 * @row{j, int32_t, A temporary of the computation}
 * @row{k, int32_t, A temporary of the computation}
 * @row{s, float, A temporary of the computation}
 * @row{t1, float, A temporary of the computation}
 * @row{t2, float, A temporary of the computation}
 * @row{w, float, A temporary of the computation}
 * @row{z, float, A temporary of the computation}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBM_E_LOGF___IEEE754_LOGF_01}: If @p x is positive and finite,
 *   @p{__ieee754_logf()} shall return the natural logarithm of @p x within 2
 *   ulp of the exact value when the rounding direction is to nearest.
 *   @traced_from{SRQ_LIBM_EXP_007, SRQ_LIBM_GEN_007}
 *   @traces_to{LLRQ_LIBM_E_LOGF___IEEE754_LOGF_03,
 *     LLRQ_LIBM_E_LOGF___IEEE754_LOGF_05, LLRQ_LIBM_E_LOGF___IEEE754_LOGF_07,
 *     LLRQ_LIBM_E_LOGF___IEEE754_LOGF_08, LLRQ_LIBM_E_LOGF___IEEE754_LOGF_09,
 *     LLRQ_LIBM_E_LOGF___IEEE754_LOGF_10, LLRQ_LIBM_E_LOGF___IEEE754_LOGF_11,
 *     LLRQ_LIBM_E_LOGF___IEEE754_LOGF_12, LLRQ_LIBM_E_LOGF___IEEE754_LOGF_13,
 *     LLRQ_LIBM_E_LOGF___IEEE754_LOGF_14}
 * - @hlrid{HLRQ_LIBM_E_LOGF___IEEE754_LOGF_02}: If @p x is 1,
 *   @p{__ieee754_logf()} shall return +0.
 *   @traced_from{SRQ_LIBM_EXP_007}
 *   @traces_to{LLRQ_LIBM_E_LOGF___IEEE754_LOGF_05,
 *     LLRQ_LIBM_E_LOGF___IEEE754_LOGF_06}
 * - @hlrid{HLRQ_LIBM_E_LOGF___IEEE754_LOGF_03}: If @p x is +0 or -0,
 *   @p{__ieee754_logf()} shall return @p{-HUGE_VALF} and raise
 *   @p{FE_DIVBYZERO}.
 *   @traced_from{SRQ_LIBM_EXP_007}
 *   @traces_to{LLRQ_LIBM_E_LOGF___IEEE754_LOGF_01}
 * - @hlrid{HLRQ_LIBM_E_LOGF___IEEE754_LOGF_04}: If @p x is negative, -infinity
 *   included, @p{__ieee754_logf()} shall return a NaN and raise @p{FE_INVALID}.
 *   @traced_from{SRQ_LIBM_EXP_007}
 *   @traces_to{LLRQ_LIBM_E_LOGF___IEEE754_LOGF_02}
 * - @hlrid{HLRQ_LIBM_E_LOGF___IEEE754_LOGF_05}: If @p x is +infinity,
 *   @p{__ieee754_logf()} shall return +infinity.
 *   @traced_from{SRQ_LIBM_EXP_007}
 *   @traces_to{LLRQ_LIBM_E_LOGF___IEEE754_LOGF_04}
 * - @hlrid{HLRQ_LIBM_E_LOGF___IEEE754_LOGF_06}: If @p x is a NaN,
 *   @p{__ieee754_logf()} shall return a NaN.
 *   @traced_from{SRQ_LIBM_EXP_007}
 *   @traces_to{LLRQ_LIBM_E_LOGF___IEEE754_LOGF_02,
 *     LLRQ_LIBM_E_LOGF___IEEE754_LOGF_04}
 *
 * @llr
 * - @llrid{LLRQ_LIBM_E_LOGF___IEEE754_LOGF_01}: If @p ix, the bits of @p x, is
 *   less than @p{0x00800000} and @p{(ix & 0x7fffffff)} is 0 (@p x is +0 or -0),
 *   @p{__ieee754_logf()} shall return @p{-two25 / zero}.
 *   @traced_from{HLRQ_LIBM_E_LOGF___IEEE754_LOGF_03}
 * - @llrid{LLRQ_LIBM_E_LOGF___IEEE754_LOGF_02}: If @p ix, the bits of @p x, is
 *   less than 0 and @p{(ix & 0x7fffffff)} is not 0 (@p x is negative, -infinity
 *   or a NaN with its sign bit set), @p{__ieee754_logf()} shall return
 *   @p{(x - x) / zero}.
 *   @traced_from{HLRQ_LIBM_E_LOGF___IEEE754_LOGF_04,
 *     HLRQ_LIBM_E_LOGF___IEEE754_LOGF_06}
 * - @llrid{LLRQ_LIBM_E_LOGF___IEEE754_LOGF_03}: If @p ix, the bits of @p x, is
 *   at least 0 and less than @p{0x00800000} and @p{(ix & 0x7fffffff)} is not 0
 *   (@p x is subnormal), @p{__ieee754_logf()} shall subtract 25 from @p k,
 *   multiply @p x by @p{two25} and set @p ix to the bits of the product.
 *   @traced_from{HLRQ_LIBM_E_LOGF___IEEE754_LOGF_01}
 * - @llrid{LLRQ_LIBM_E_LOGF___IEEE754_LOGF_04}: If @p ix, the bits of @p x,,
 *   after the scaling of a subnormal @p x, is at least @p{0x7f800000} (@p x is
 *   +infinity or a NaN without its sign bit), @p{__ieee754_logf()} shall return
 *   @p{x + x}.
 *   @traced_from{HLRQ_LIBM_E_LOGF___IEEE754_LOGF_05,
 *     HLRQ_LIBM_E_LOGF___IEEE754_LOGF_06}
 * - @llrid{LLRQ_LIBM_E_LOGF___IEEE754_LOGF_05}: If @p x is positive and finite,
 *   @p{__ieee754_logf()} shall add @p{(ix >> 23) - 127} to @p k, keep only the
 *   bits @p{0x007fffff} of @p ix, set @p i to @p{(ix + (0x95f64 << 3)) &
 *   0x800000}, set the bits of @p x to @p{ix | (i ^ 0x3f800000)}, add @p{(i >>
 *   23)} to @p k and set @p f to @p{x - (float)1.0}, with @p k 0 before.
 *   @traced_from{HLRQ_LIBM_E_LOGF___IEEE754_LOGF_01,
 *     HLRQ_LIBM_E_LOGF___IEEE754_LOGF_02}
 * - @llrid{LLRQ_LIBM_E_LOGF___IEEE754_LOGF_06}: If @p x is positive and finite,
 *   @p{(0x007fffff & (15 + ix))} is less than 16, @p f is 0 and @p k is 0,
 *   @p{__ieee754_logf()} shall return @p zero.
 *   @traced_from{HLRQ_LIBM_E_LOGF___IEEE754_LOGF_02}
 * - @llrid{LLRQ_LIBM_E_LOGF___IEEE754_LOGF_07}: If @p x is positive and finite,
 *   @p{(0x007fffff & (15 + ix))} is less than 16, @p f is 0 and @p k is not 0,
 *   @p{__ieee754_logf()} shall return @p{dk * ln2_hi + dk * ln2_lo}, with @p dk
 *   @p k converted to a float.
 *   @traced_from{HLRQ_LIBM_E_LOGF___IEEE754_LOGF_01}
 * - @llrid{LLRQ_LIBM_E_LOGF___IEEE754_LOGF_08}: If @p x is positive and finite,
 *   @p{(0x007fffff & (15 + ix))} is less than 16, @p f is not 0 and @p k is 0,
 *   @p{__ieee754_logf()} shall return @p{f - R}, with @p R
 *   @p{f * f * ((float)0.5 - (float)0.33333333333333333 * f)}.
 *   @traced_from{HLRQ_LIBM_E_LOGF___IEEE754_LOGF_01}
 * - @llrid{LLRQ_LIBM_E_LOGF___IEEE754_LOGF_09}: If @p x is positive and finite,
 *   @p{(0x007fffff & (15 + ix))} is less than 16, @p f is not 0 and @p k is not
 *   0, @p{__ieee754_logf()} shall return @p{dk * ln2_hi - ((R - dk * ln2_lo) -
 *   f)}, with @p R @p{f * f * ((float)0.5 - (float)0.33333333333333333 * f)}
 *   and @p dk @p k converted to a float.
 *   @traced_from{HLRQ_LIBM_E_LOGF___IEEE754_LOGF_01}
 * - @llrid{LLRQ_LIBM_E_LOGF___IEEE754_LOGF_10}: If @p x is positive and finite
 *   and @p{(0x007fffff & (15 + ix))} is at least 16, @p{__ieee754_logf()} shall
 *   set @p s to @p{f / ((float)2.0 + f)}, @p dk to @p k converted to a float,
 *   @p z to @p{s * s}, @p w to @p{z * z}, @p t1 to @p{w * (Lg2 + w * (Lg4 + w *
 *   Lg6))}, @p t2 to @p{z * (Lg1 + w * (Lg3 + w * (Lg5 + w * Lg7)))}, @p R to
 *   @p{t2 + t1} and @p i to @p{(ix - (0x6147a << 3)) | ((0x6b851 << 3) - ix)}.
 *   @traced_from{HLRQ_LIBM_E_LOGF___IEEE754_LOGF_01}
 * - @llrid{LLRQ_LIBM_E_LOGF___IEEE754_LOGF_11}: If @p x is positive and finite,
 *   @p{(0x007fffff & (15 + ix))} is at least 16, @p i is greater than 0 and
 *   @p k is 0, @p{__ieee754_logf()} shall return @p{f - (hfsq - s * (hfsq +
 *   R))}, with @p hfsq @p{(float)0.5 * f * f}.
 *   @traced_from{HLRQ_LIBM_E_LOGF___IEEE754_LOGF_01}
 * - @llrid{LLRQ_LIBM_E_LOGF___IEEE754_LOGF_12}: If @p x is positive and finite,
 *   @p{(0x007fffff & (15 + ix))} is at least 16, @p i is greater than 0 and
 *   @p k is not 0, @p{__ieee754_logf()} shall return @p{dk * ln2_hi - ((hfsq -
 *   (s * (hfsq + R) + dk * ln2_lo)) - f)}, with @p hfsq @p{(float)0.5 * f * f}.
 *   @traced_from{HLRQ_LIBM_E_LOGF___IEEE754_LOGF_01}
 * - @llrid{LLRQ_LIBM_E_LOGF___IEEE754_LOGF_13}: If @p x is positive and finite,
 *   @p{(0x007fffff & (15 + ix))} is at least 16, @p i is not greater than 0 and
 *   @p k is 0, @p{__ieee754_logf()} shall return @p{f - s * (f - R)}.
 *   @traced_from{HLRQ_LIBM_E_LOGF___IEEE754_LOGF_01}
 * - @llrid{LLRQ_LIBM_E_LOGF___IEEE754_LOGF_14}: If @p x is positive and finite,
 *   @p{(0x007fffff & (15 + ix))} is at least 16, @p i is not greater than 0 and
 *   @p k is not 0, @p{__ieee754_logf()} shall return
 *   @p{dk * ln2_hi - ((s * (f - R) - dk * ln2_lo) - f)}.
 *   @traced_from{HLRQ_LIBM_E_LOGF___IEEE754_LOGF_01}
 *
 * @design
 * 1. Use the macro @p GET_FLOAT_WORD() with the arguments @p ix and @p x.
 *    @llrref{LLRQ_LIBM_E_LOGF___IEEE754_LOGF_01},
 *    @llrref{LLRQ_LIBM_E_LOGF___IEEE754_LOGF_02},
 *    @llrref{LLRQ_LIBM_E_LOGF___IEEE754_LOGF_03},
 *    @llrref{LLRQ_LIBM_E_LOGF___IEEE754_LOGF_04},
 *    @llrref{LLRQ_LIBM_E_LOGF___IEEE754_LOGF_05},
 *    @llrref{LLRQ_LIBM_E_LOGF___IEEE754_LOGF_06},
 *    @llrref{LLRQ_LIBM_E_LOGF___IEEE754_LOGF_07},
 *    @llrref{LLRQ_LIBM_E_LOGF___IEEE754_LOGF_08},
 *    @llrref{LLRQ_LIBM_E_LOGF___IEEE754_LOGF_09},
 *    @llrref{LLRQ_LIBM_E_LOGF___IEEE754_LOGF_10},
 *    @llrref{LLRQ_LIBM_E_LOGF___IEEE754_LOGF_11},
 *    @llrref{LLRQ_LIBM_E_LOGF___IEEE754_LOGF_12},
 *    @llrref{LLRQ_LIBM_E_LOGF___IEEE754_LOGF_13},
 *    @llrref{LLRQ_LIBM_E_LOGF___IEEE754_LOGF_14}
 * 2. Set @p k to @p 0. @llrref{LLRQ_LIBM_E_LOGF___IEEE754_LOGF_01},
 *    @llrref{LLRQ_LIBM_E_LOGF___IEEE754_LOGF_02},
 *    @llrref{LLRQ_LIBM_E_LOGF___IEEE754_LOGF_03},
 *    @llrref{LLRQ_LIBM_E_LOGF___IEEE754_LOGF_04},
 *    @llrref{LLRQ_LIBM_E_LOGF___IEEE754_LOGF_05},
 *    @llrref{LLRQ_LIBM_E_LOGF___IEEE754_LOGF_06},
 *    @llrref{LLRQ_LIBM_E_LOGF___IEEE754_LOGF_07},
 *    @llrref{LLRQ_LIBM_E_LOGF___IEEE754_LOGF_08},
 *    @llrref{LLRQ_LIBM_E_LOGF___IEEE754_LOGF_09},
 *    @llrref{LLRQ_LIBM_E_LOGF___IEEE754_LOGF_10},
 *    @llrref{LLRQ_LIBM_E_LOGF___IEEE754_LOGF_11},
 *    @llrref{LLRQ_LIBM_E_LOGF___IEEE754_LOGF_12},
 *    @llrref{LLRQ_LIBM_E_LOGF___IEEE754_LOGF_13},
 *    @llrref{LLRQ_LIBM_E_LOGF___IEEE754_LOGF_14}
 * 3. If @p ix is less than @p{0x00800000}:
 *    @llrref{LLRQ_LIBM_E_LOGF___IEEE754_LOGF_01},
 *    @llrref{LLRQ_LIBM_E_LOGF___IEEE754_LOGF_02},
 *    @llrref{LLRQ_LIBM_E_LOGF___IEEE754_LOGF_03}
 *    1. If @p{(ix & 0x7fffffff)} is equal to @p 0:
 *       @llrref{LLRQ_LIBM_E_LOGF___IEEE754_LOGF_01}
 *       1. Return @p{-two25 / zero}.
 *    2. If @p ix is less than @p 0: @llrref{LLRQ_LIBM_E_LOGF___IEEE754_LOGF_02}
 *       1. Return @p{(x - x) / zero}.
 *    3. Subtract @p 25 from @p k. @llrref{LLRQ_LIBM_E_LOGF___IEEE754_LOGF_03}
 *    4. Multiply @p x by @p two25. @llrref{LLRQ_LIBM_E_LOGF___IEEE754_LOGF_03}
 *    5. Use the macro @p GET_FLOAT_WORD() with the arguments @p ix and @p x.
 *       @llrref{LLRQ_LIBM_E_LOGF___IEEE754_LOGF_03}
 * 4. If @p ix is greater than or equal to @p{0x7f800000}:
 *    @llrref{LLRQ_LIBM_E_LOGF___IEEE754_LOGF_04}
 *    1. Return @p{x + x}.
 * 5. Add @p{(ix >> 23) - 127} to @p k.
 *    @llrref{LLRQ_LIBM_E_LOGF___IEEE754_LOGF_05}
 * 6. Keep only the bits @p{0x007fffff} of @p ix.
 *    @llrref{LLRQ_LIBM_E_LOGF___IEEE754_LOGF_05}
 * 7. Set @p i to @p{(ix + (0x95f64 << 3)) & 0x800000}.
 *    @llrref{LLRQ_LIBM_E_LOGF___IEEE754_LOGF_05}
 * 8. Use the macro @p SET_FLOAT_WORD() with the arguments @p x and
 *    @p{ix | (i ^ 0x3f800000)}. @llrref{LLRQ_LIBM_E_LOGF___IEEE754_LOGF_05}
 * 9. Add @p{(i >> 23)} to @p k. @llrref{LLRQ_LIBM_E_LOGF___IEEE754_LOGF_05}
 * 10. Set @p f to @p{x - (float)1.0}.
 *     @llrref{LLRQ_LIBM_E_LOGF___IEEE754_LOGF_05}
 * 11. If @p{(0x007fffff & (15 + ix))} is less than @p 16:
 *     @llrref{LLRQ_LIBM_E_LOGF___IEEE754_LOGF_06},
 *     @llrref{LLRQ_LIBM_E_LOGF___IEEE754_LOGF_07},
 *     @llrref{LLRQ_LIBM_E_LOGF___IEEE754_LOGF_08},
 *     @llrref{LLRQ_LIBM_E_LOGF___IEEE754_LOGF_09}
 *     1. If @p f is equal to @p{zero}:
 *        @llrref{LLRQ_LIBM_E_LOGF___IEEE754_LOGF_06},
 *        @llrref{LLRQ_LIBM_E_LOGF___IEEE754_LOGF_07}
 *        1. If @p k is equal to @p 0:
 *           @llrref{LLRQ_LIBM_E_LOGF___IEEE754_LOGF_06}
 *           1. Return @p zero.
 *        2. Otherwise: @llrref{LLRQ_LIBM_E_LOGF___IEEE754_LOGF_07}
 *           1. Set @p dk to @p{(float)k}.
 *           2. Return @p{dk * ln2_hi + dk * ln2_lo}.
 *     2. Set @p R to @p{f * f * ((float)0.5 - (float)0.33333333333333333 * f)}.
 *        @llrref{LLRQ_LIBM_E_LOGF___IEEE754_LOGF_08},
 *        @llrref{LLRQ_LIBM_E_LOGF___IEEE754_LOGF_09}
 *     3. If @p k is equal to @p 0: @llrref{LLRQ_LIBM_E_LOGF___IEEE754_LOGF_08}
 *        1. Return @p{f - R}.
 *     4. Otherwise: @llrref{LLRQ_LIBM_E_LOGF___IEEE754_LOGF_09}
 *        1. Set @p dk to @p{(float)k}.
 *        2. Return @p{dk * ln2_hi - ((R - dk * ln2_lo) - f)}.
 * 12. Set @p s to @p{f / ((float)2.0 + f)}.
 *     @llrref{LLRQ_LIBM_E_LOGF___IEEE754_LOGF_10}
 * 13. Set @p dk to @p{(float)k}. @llrref{LLRQ_LIBM_E_LOGF___IEEE754_LOGF_10}
 * 14. Set @p z to @p{s * s}. @llrref{LLRQ_LIBM_E_LOGF___IEEE754_LOGF_10}
 * 15. Set @p i to @p{ix - (0x6147a << 3)}.
 *     @llrref{LLRQ_LIBM_E_LOGF___IEEE754_LOGF_10}
 * 16. Set @p w to @p{z * z}. @llrref{LLRQ_LIBM_E_LOGF___IEEE754_LOGF_10}
 * 17. Set @p j to @p{(0x6b851 << 3) - ix}.
 *     @llrref{LLRQ_LIBM_E_LOGF___IEEE754_LOGF_10}
 * 18. Set @p t1 to @p{w * (Lg2 + w * (Lg4 + w * Lg6))}.
 *     @llrref{LLRQ_LIBM_E_LOGF___IEEE754_LOGF_10}
 * 19. Set @p t2 to @p{z * (Lg1 + w * (Lg3 + w * (Lg5 + w * Lg7)))}.
 *     @llrref{LLRQ_LIBM_E_LOGF___IEEE754_LOGF_10}
 * 20. Set the bits @p j in @p i. @llrref{LLRQ_LIBM_E_LOGF___IEEE754_LOGF_10}
 * 21. Set @p R to @p{t2 + t1}. @llrref{LLRQ_LIBM_E_LOGF___IEEE754_LOGF_10}
 * 22. If @p i is greater than @p 0:
 *     @llrref{LLRQ_LIBM_E_LOGF___IEEE754_LOGF_11},
 *     @llrref{LLRQ_LIBM_E_LOGF___IEEE754_LOGF_12}
 *     1. Set @p hfsq to @p{(float)0.5 * f * f}.
 *     2. If @p k is equal to @p 0: @llrref{LLRQ_LIBM_E_LOGF___IEEE754_LOGF_11}
 *        1. Return @p{f - (hfsq - s * (hfsq + R))}.
 *     3. Otherwise: @llrref{LLRQ_LIBM_E_LOGF___IEEE754_LOGF_12}
 *        1. Return @p{dk * ln2_hi - ((hfsq - (s * (hfsq + R) + dk * ln2_lo)) -
 *           f)}.
 * 23. Otherwise: @llrref{LLRQ_LIBM_E_LOGF___IEEE754_LOGF_13},
 *     @llrref{LLRQ_LIBM_E_LOGF___IEEE754_LOGF_14}
 *     1. If @p k is equal to @p 0: @llrref{LLRQ_LIBM_E_LOGF___IEEE754_LOGF_13}
 *        1. Return @p{f - s * (f - R)}.
 *     2. Otherwise: @llrref{LLRQ_LIBM_E_LOGF___IEEE754_LOGF_14}
 *        1. Return @p{dk * ln2_hi - ((s * (f - R) - dk * ln2_lo) - f)}.
 *
 * @calls
 * None.
 */
float
__ieee754_logf(float x)
{
	float hfsq,f,s,z,R,w,t1,t2,dk;
	int32_t k,ix,i,j;

	GET_FLOAT_WORD(ix,x);

	k = 0;
	if (ix < 0x00800000) {			/* x < 2**-126  */
	    if ((ix & 0x7fffffff) == 0) {
		return -two25 / zero;		/* log(+-0)=-inf */
	    }
	    if (ix < 0) {
		return (x - x) / zero;	/* log(-#) = NaN */
	    }
	    k -= 25; x *= two25; /* subnormal number, scale up x */
	    GET_FLOAT_WORD(ix,x);
	}
	if (ix >= 0x7f800000) {
	    return x + x;
	}
	k += (ix >> 23) - 127;
	ix &= 0x007fffff;
	i = (ix + (0x95f64 << 3)) & 0x800000;
	SET_FLOAT_WORD(x,ix | (i ^ 0x3f800000));	/* normalize x or x/2 */
	k += (i >> 23);
	f = x - (float)1.0;
	if((0x007fffff & (15 + ix)) < 16) {	/* |f| < 2**-20 */
	    if(f == zero) {
		if(k == 0) {
		    return zero;
		} else {
		    dk = (float)k;
		    return dk * ln2_hi + dk * ln2_lo;
		}
	    }
	    R = f * f * ((float)0.5 - (float)0.33333333333333333 * f);
	    if(k == 0) {
		return f - R;
	    } else {
		dk = (float)k;
		return dk * ln2_hi - ((R - dk * ln2_lo) - f);
	    }
	}
 	s = f / ((float)2.0 + f);
	dk = (float)k;
	z = s * s;
	i = ix - (0x6147a << 3);
	w = z * z;
	j = (0x6b851 << 3) - ix;
	t1 = w * (Lg2 + w * (Lg4 + w * Lg6));
	t2 = z * (Lg1 + w * (Lg3 + w * (Lg5 + w * Lg7)));
	i |= j;
	R = t2 + t1;
	if(i > 0) {
	    hfsq = (float)0.5 * f * f;
	    if(k == 0) {
		return f - (hfsq - s * (hfsq + R));
	    } else {
		return dk * ln2_hi - ((hfsq - (s * (hfsq + R) + dk * ln2_lo)) -
		    f);
	    }
	} else {
	    if(k == 0) {
		return f - s * (f - R);
	    } else {
		return dk * ln2_hi - ((s * (f - R) - dk * ln2_lo) - f);
	    }
	}
}
