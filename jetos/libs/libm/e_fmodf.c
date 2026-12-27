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
 * Modified by Kirill Brazhnikov, 2026-12-18: the exponent of a subnormal
 * argument is counted with an unsigned i (shifting a 1 into the sign bit of an
 * int is undefined); high and low level requirements of __ieee754_fmodf().
 * Modified by Kirill Brazhnikov, 2026-12-24: one space on each side of the
 * binary operators, also in the code that the comments quote; the bodies of if,
 * else and loops are in braces.
 * Modified by Kirill Brazhnikov, 2026-12-27: the comments use the present names
 * of the libraries.
 * The modifications are distributed under the POK licence
 * (BSD-2-Clause, see POK-LICENSE).
 */

/* e_fmodf.c -- float version of e_fmod.c.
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
 * @p{__ieee754_fmodf()} of libm (fdlibm, from Sun Microsystems).
 */
/*
 * __ieee754_fmodf(x,y)
 * Return x mod y in exact arithmetic
 * Method: shift and subtract
 */

#include "math_private.h"

static const float one = 1.0, Zero[] = {0.0, -0.0,};

/**
 * @funcname __ieee754_fmodf
 *
 * @description
 * Computes the remainder of x/y with the sign of x, in float: the IEEE 754 core
 * of fmodf().
 *
 * @params
 * @table
 * @row{x, float, [in] The argument.}
 * @row{y, float, [in] The second argument.}
 * @endtable
 *
 * @return The remainder of x divided by y, the quotient truncated toward zero,
 * with the sign of x.
 *
 * @globals
 * @table
 * @row{Zero, const float[2], A constant of the algorithm}
 * @row{one, const float, A constant of the algorithm}
 * @endtable
 *
 * @locals
 * @table
 * @row{hx, int32_t, The bits of x without their sign bit, then the fraction of
 *   x}
 * @row{hy, int32_t, The bits of y without their sign bit, then the fraction of
 *   y}
 * @row{hz, int32_t, The difference of the fractions}
 * @row{i, uint32_t, The bits shifted to find the exponent of a subnormal
 *   argument}
 * @row{ix, int32_t, The exponent of x}
 * @row{iy, int32_t, The exponent of y, then of the result}
 * @row{n, int32_t, A count of bits}
 * @row{sx, int32_t, The sign bit of x}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBM_E_FMODF___IEEE754_FMODF_01}: If @p x is finite and not
 *   zero and @p y is finite and not zero, @p{__ieee754_fmodf()} shall return
 *   @p x minus @p n times @p y, exactly, with @p n the quotient of @p x by @p y
 *   truncated toward zero.
 *   @traced_from{SRQ_LIBM_REM_001}
 *   @traces_to{LLRQ_LIBM_E_FMODF___IEEE754_FMODF_02,
 *     LLRQ_LIBM_E_FMODF___IEEE754_FMODF_03,
 *     LLRQ_LIBM_E_FMODF___IEEE754_FMODF_04,
 *     LLRQ_LIBM_E_FMODF___IEEE754_FMODF_05,
 *     LLRQ_LIBM_E_FMODF___IEEE754_FMODF_06,
 *     LLRQ_LIBM_E_FMODF___IEEE754_FMODF_07,
 *     LLRQ_LIBM_E_FMODF___IEEE754_FMODF_08,
 *     LLRQ_LIBM_E_FMODF___IEEE754_FMODF_09,
 *     LLRQ_LIBM_E_FMODF___IEEE754_FMODF_10,
 *     LLRQ_LIBM_E_FMODF___IEEE754_FMODF_11,
 *     LLRQ_LIBM_E_FMODF___IEEE754_FMODF_12,
 *     LLRQ_LIBM_E_FMODF___IEEE754_FMODF_13,
 *     LLRQ_LIBM_E_FMODF___IEEE754_FMODF_14,
 *     LLRQ_LIBM_E_FMODF___IEEE754_FMODF_15,
 *     LLRQ_LIBM_E_FMODF___IEEE754_FMODF_16,
 *     LLRQ_LIBM_E_FMODF___IEEE754_FMODF_17,
 *     LLRQ_LIBM_E_FMODF___IEEE754_FMODF_18,
 *     LLRQ_LIBM_E_FMODF___IEEE754_FMODF_19,
 *     LLRQ_LIBM_E_FMODF___IEEE754_FMODF_20,
 *     LLRQ_LIBM_E_FMODF___IEEE754_FMODF_21,
 *     LLRQ_LIBM_E_FMODF___IEEE754_FMODF_22}
 * - @hlrid{HLRQ_LIBM_E_FMODF___IEEE754_FMODF_02}: If @p x is +0 or -0 and @p y
 *   is neither zero nor a NaN, @p{__ieee754_fmodf()} shall return @p x.
 *   @traced_from{SRQ_LIBM_REM_001}
 *   @traces_to{LLRQ_LIBM_E_FMODF___IEEE754_FMODF_02}
 * - @hlrid{HLRQ_LIBM_E_FMODF___IEEE754_FMODF_03}: If @p x is finite and @p y is
 *   an infinity, @p{__ieee754_fmodf()} shall return @p x.
 *   @traced_from{SRQ_LIBM_REM_001}
 *   @traces_to{LLRQ_LIBM_E_FMODF___IEEE754_FMODF_02}
 * - @hlrid{HLRQ_LIBM_E_FMODF___IEEE754_FMODF_04}: If @p x is an infinity or
 *   @p y is +0 or -0, and neither is a NaN, @p{__ieee754_fmodf()} shall return
 *   a NaN and raise @p{FE_INVALID}.
 *   @traced_from{SRQ_LIBM_REM_001}
 *   @traces_to{LLRQ_LIBM_E_FMODF___IEEE754_FMODF_01}
 * - @hlrid{HLRQ_LIBM_E_FMODF___IEEE754_FMODF_05}: If @p x or @p y is a NaN,
 *   @p{__ieee754_fmodf()} shall return a NaN.
 *   @traced_from{SRQ_LIBM_REM_001}
 *   @traces_to{LLRQ_LIBM_E_FMODF___IEEE754_FMODF_01}
 *
 * @llr
 * - @llrid{LLRQ_LIBM_E_FMODF___IEEE754_FMODF_01}: If @p hy, the bits of @p y
 *   without its sign bit, is 0, or @p hx, those of @p x, is at least
 *   @p{0x7f800000}, or @p hy is greater than @p{0x7f800000} (@p y is zero, @p x
 *   is not finite or @p y is a NaN), @p{__ieee754_fmodf()} shall return
 *   @p{(x * y) / (x * y)}.
 *   @traced_from{HLRQ_LIBM_E_FMODF___IEEE754_FMODF_04,
 *     HLRQ_LIBM_E_FMODF___IEEE754_FMODF_05}
 * - @llrid{LLRQ_LIBM_E_FMODF___IEEE754_FMODF_02}: If @p y is neither zero nor a
 *   NaN and @p x is finite and @p hx is less than @p hy (the magnitude of @p x
 *   is less than that of @p y), @p{__ieee754_fmodf()} shall return @p x.
 *   @traced_from{HLRQ_LIBM_E_FMODF___IEEE754_FMODF_01,
 *     HLRQ_LIBM_E_FMODF___IEEE754_FMODF_02,
 *     HLRQ_LIBM_E_FMODF___IEEE754_FMODF_03}
 * - @llrid{LLRQ_LIBM_E_FMODF___IEEE754_FMODF_03}: If @p y is neither zero nor a
 *   NaN and @p x is finite and @p hx is equal to @p hy (the magnitudes are
 *   equal), @p{__ieee754_fmodf()} shall return @p{Zero[(uint32_t)sx >> 31]}, 0
 *   with the sign of @p x.
 *   @traced_from{HLRQ_LIBM_E_FMODF___IEEE754_FMODF_01}
 * - @llrid{LLRQ_LIBM_E_FMODF___IEEE754_FMODF_04}: If the magnitude of @p x is
 *   greater than that of @p y, @p x being finite and @p y neither zero nor a
 *   NaN and @p hx is less than @p{0x00800000}, @p{__ieee754_fmodf()} shall set
 *   @p ix to -126 minus the number of shifts left by 1 bit that
 *   @p{(uint32_t)hx << 8} needs to set its bit 31.
 *   @traced_from{HLRQ_LIBM_E_FMODF___IEEE754_FMODF_01}
 * - @llrid{LLRQ_LIBM_E_FMODF___IEEE754_FMODF_05}: If the magnitude of @p x is
 *   greater than that of @p y, @p x being finite and @p y neither zero nor a
 *   NaN and @p hx is at least @p{0x00800000}, @p{__ieee754_fmodf()} shall set
 *   @p ix to @p{(hx >> 23) - 127}.
 *   @traced_from{HLRQ_LIBM_E_FMODF___IEEE754_FMODF_01}
 * - @llrid{LLRQ_LIBM_E_FMODF___IEEE754_FMODF_06}: If the magnitude of @p x is
 *   greater than that of @p y, @p x being finite and @p y neither zero nor a
 *   NaN and @p hy is less than @p{0x00800000}, @p{__ieee754_fmodf()} shall set
 *   @p iy to -126 minus the number of shifts left by 1 bit that
 *   @p{(uint32_t)hy << 8} needs to set its bit 31.
 *   @traced_from{HLRQ_LIBM_E_FMODF___IEEE754_FMODF_01}
 * - @llrid{LLRQ_LIBM_E_FMODF___IEEE754_FMODF_07}: If the magnitude of @p x is
 *   greater than that of @p y, @p x being finite and @p y neither zero nor a
 *   NaN and @p hy is at least @p{0x00800000}, @p{__ieee754_fmodf()} shall set
 *   @p iy to @p{(hy >> 23) - 127}.
 *   @traced_from{HLRQ_LIBM_E_FMODF___IEEE754_FMODF_01}
 * - @llrid{LLRQ_LIBM_E_FMODF___IEEE754_FMODF_08}: If the magnitude of @p x is
 *   greater than that of @p y, @p x being finite and @p y neither zero nor a
 *   NaN and @p ix is at least -126, @p{__ieee754_fmodf()} shall set @p hx to
 *   @p{0x00800000 | (0x007fffff & hx)}.
 *   @traced_from{HLRQ_LIBM_E_FMODF___IEEE754_FMODF_01}
 * - @llrid{LLRQ_LIBM_E_FMODF___IEEE754_FMODF_09}: If the magnitude of @p x is
 *   greater than that of @p y, @p x being finite and @p y neither zero nor a
 *   NaN and @p ix is less than -126, @p{__ieee754_fmodf()} shall set @p n to
 *   @p{-126 - ix} and @p hx to @p{hx << n}.
 *   @traced_from{HLRQ_LIBM_E_FMODF___IEEE754_FMODF_01}
 * - @llrid{LLRQ_LIBM_E_FMODF___IEEE754_FMODF_10}: If the magnitude of @p x is
 *   greater than that of @p y, @p x being finite and @p y neither zero nor a
 *   NaN and @p iy is at least -126, @p{__ieee754_fmodf()} shall set @p hy to
 *   @p{0x00800000 | (0x007fffff & hy)}.
 *   @traced_from{HLRQ_LIBM_E_FMODF___IEEE754_FMODF_01}
 * - @llrid{LLRQ_LIBM_E_FMODF___IEEE754_FMODF_11}: If the magnitude of @p x is
 *   greater than that of @p y, @p x being finite and @p y neither zero nor a
 *   NaN and @p iy is less than -126, @p{__ieee754_fmodf()} shall set @p n to
 *   @p{-126 - iy} and @p hy to @p{hy << n}.
 *   @traced_from{HLRQ_LIBM_E_FMODF___IEEE754_FMODF_01}
 * - @llrid{LLRQ_LIBM_E_FMODF___IEEE754_FMODF_12}: If the magnitude of @p x is
 *   greater than that of @p y, @p x being finite and @p y neither zero nor a
 *   NaN, @p{__ieee754_fmodf()} shall run a loop @p{ix - iy} times, each pass
 *   setting @p hz to @p{hx - hy}.
 *   @traced_from{HLRQ_LIBM_E_FMODF___IEEE754_FMODF_01}
 * - @llrid{LLRQ_LIBM_E_FMODF___IEEE754_FMODF_13}: If, in a pass of the loop of
 *   LLR 12, @p hz is less than 0, @p{__ieee754_fmodf()} shall set @p hx to
 *   @p{hx + hx}.
 *   @traced_from{HLRQ_LIBM_E_FMODF___IEEE754_FMODF_01}
 * - @llrid{LLRQ_LIBM_E_FMODF___IEEE754_FMODF_14}: If, in a pass of the loop of
 *   LLR 12, @p hz is 0, @p{__ieee754_fmodf()} shall return
 *   @p{Zero[(uint32_t)sx >> 31]}, 0 with the sign of @p x.
 *   @traced_from{HLRQ_LIBM_E_FMODF___IEEE754_FMODF_01}
 * - @llrid{LLRQ_LIBM_E_FMODF___IEEE754_FMODF_15}: If, in a pass of the loop of
 *   LLR 12, @p hz is greater than 0, @p{__ieee754_fmodf()} shall set @p hx to
 *   @p{hz + hz}.
 *   @traced_from{HLRQ_LIBM_E_FMODF___IEEE754_FMODF_01}
 * - @llrid{LLRQ_LIBM_E_FMODF___IEEE754_FMODF_16}: If the magnitude of @p x is
 *   greater than that of @p y, @p x being finite and @p y neither zero nor a
 *   NaN and the loop of LLR 12 ends, @p{__ieee754_fmodf()} shall set @p hz to
 *   @p{hx - hy}.
 *   @traced_from{HLRQ_LIBM_E_FMODF___IEEE754_FMODF_01}
 * - @llrid{LLRQ_LIBM_E_FMODF___IEEE754_FMODF_17}: If and only if the loop of
 *   LLR 12 ends and @p hz is then not less than 0, @p{__ieee754_fmodf()} shall
 *   set @p hx to @p hz.
 *   @traced_from{HLRQ_LIBM_E_FMODF___IEEE754_FMODF_01}
 * - @llrid{LLRQ_LIBM_E_FMODF___IEEE754_FMODF_18}: If the loop of LLR 12 ends
 *   and @p hx is then 0, @p{__ieee754_fmodf()} shall return
 *   @p{Zero[(uint32_t)sx >> 31]}, 0 with the sign of @p x.
 *   @traced_from{HLRQ_LIBM_E_FMODF___IEEE754_FMODF_01}
 * - @llrid{LLRQ_LIBM_E_FMODF___IEEE754_FMODF_19}: If the loop of LLR 12 ends
 *   and @p hx is then not 0, @p{__ieee754_fmodf()} shall, while @p hx is less
 *   than @p{0x00800000}, set @p hx to @p{hx + hx} and subtract 1 from @p iy.
 *   @traced_from{HLRQ_LIBM_E_FMODF___IEEE754_FMODF_01}
 * - @llrid{LLRQ_LIBM_E_FMODF___IEEE754_FMODF_20}: If the loop of LLR 12 ends,
 *   @p hx is not 0 and @p iy is then at least -126, @p{__ieee754_fmodf()} shall
 *   set @p hx to @p{((hx - 0x00800000) | ((iy + 127) << 23))} and the bits of
 *   @p x to @p{hx | sx}.
 *   @traced_from{HLRQ_LIBM_E_FMODF___IEEE754_FMODF_01}
 * - @llrid{LLRQ_LIBM_E_FMODF___IEEE754_FMODF_21}: If the loop of LLR 12 ends,
 *   @p hx is not 0 and @p iy is then less than -126, @p{__ieee754_fmodf()}
 *   shall shift @p hx right by @p{-126 - iy} bits, set the bits of @p x to
 *   @p{hx | sx} and multiply @p x by @p one.
 *   @traced_from{HLRQ_LIBM_E_FMODF___IEEE754_FMODF_01}
 * - @llrid{LLRQ_LIBM_E_FMODF___IEEE754_FMODF_22}: If the loop of LLR 12 ends
 *   and @p hx is not 0, @p{__ieee754_fmodf()} shall return @p x.
 *   @traced_from{HLRQ_LIBM_E_FMODF___IEEE754_FMODF_01}
 *
 * @design
 * 1. Use the macro @p GET_FLOAT_WORD() with the arguments @p hx and @p x.
 *    @llrref{LLRQ_LIBM_E_FMODF___IEEE754_FMODF_01},
 *    @llrref{LLRQ_LIBM_E_FMODF___IEEE754_FMODF_02},
 *    @llrref{LLRQ_LIBM_E_FMODF___IEEE754_FMODF_03},
 *    @llrref{LLRQ_LIBM_E_FMODF___IEEE754_FMODF_04},
 *    @llrref{LLRQ_LIBM_E_FMODF___IEEE754_FMODF_05},
 *    @llrref{LLRQ_LIBM_E_FMODF___IEEE754_FMODF_06},
 *    @llrref{LLRQ_LIBM_E_FMODF___IEEE754_FMODF_07},
 *    @llrref{LLRQ_LIBM_E_FMODF___IEEE754_FMODF_08},
 *    @llrref{LLRQ_LIBM_E_FMODF___IEEE754_FMODF_09},
 *    @llrref{LLRQ_LIBM_E_FMODF___IEEE754_FMODF_10},
 *    @llrref{LLRQ_LIBM_E_FMODF___IEEE754_FMODF_11},
 *    @llrref{LLRQ_LIBM_E_FMODF___IEEE754_FMODF_12},
 *    @llrref{LLRQ_LIBM_E_FMODF___IEEE754_FMODF_13},
 *    @llrref{LLRQ_LIBM_E_FMODF___IEEE754_FMODF_14},
 *    @llrref{LLRQ_LIBM_E_FMODF___IEEE754_FMODF_15},
 *    @llrref{LLRQ_LIBM_E_FMODF___IEEE754_FMODF_16},
 *    @llrref{LLRQ_LIBM_E_FMODF___IEEE754_FMODF_17},
 *    @llrref{LLRQ_LIBM_E_FMODF___IEEE754_FMODF_18},
 *    @llrref{LLRQ_LIBM_E_FMODF___IEEE754_FMODF_19},
 *    @llrref{LLRQ_LIBM_E_FMODF___IEEE754_FMODF_20},
 *    @llrref{LLRQ_LIBM_E_FMODF___IEEE754_FMODF_21},
 *    @llrref{LLRQ_LIBM_E_FMODF___IEEE754_FMODF_22}
 * 2. Use the macro @p GET_FLOAT_WORD() with the arguments @p hy and @p y.
 *    @llrref{LLRQ_LIBM_E_FMODF___IEEE754_FMODF_01},
 *    @llrref{LLRQ_LIBM_E_FMODF___IEEE754_FMODF_02},
 *    @llrref{LLRQ_LIBM_E_FMODF___IEEE754_FMODF_03},
 *    @llrref{LLRQ_LIBM_E_FMODF___IEEE754_FMODF_04},
 *    @llrref{LLRQ_LIBM_E_FMODF___IEEE754_FMODF_05},
 *    @llrref{LLRQ_LIBM_E_FMODF___IEEE754_FMODF_06},
 *    @llrref{LLRQ_LIBM_E_FMODF___IEEE754_FMODF_07},
 *    @llrref{LLRQ_LIBM_E_FMODF___IEEE754_FMODF_08},
 *    @llrref{LLRQ_LIBM_E_FMODF___IEEE754_FMODF_09},
 *    @llrref{LLRQ_LIBM_E_FMODF___IEEE754_FMODF_10},
 *    @llrref{LLRQ_LIBM_E_FMODF___IEEE754_FMODF_11},
 *    @llrref{LLRQ_LIBM_E_FMODF___IEEE754_FMODF_12},
 *    @llrref{LLRQ_LIBM_E_FMODF___IEEE754_FMODF_13},
 *    @llrref{LLRQ_LIBM_E_FMODF___IEEE754_FMODF_14},
 *    @llrref{LLRQ_LIBM_E_FMODF___IEEE754_FMODF_15},
 *    @llrref{LLRQ_LIBM_E_FMODF___IEEE754_FMODF_16},
 *    @llrref{LLRQ_LIBM_E_FMODF___IEEE754_FMODF_17},
 *    @llrref{LLRQ_LIBM_E_FMODF___IEEE754_FMODF_18},
 *    @llrref{LLRQ_LIBM_E_FMODF___IEEE754_FMODF_19},
 *    @llrref{LLRQ_LIBM_E_FMODF___IEEE754_FMODF_20},
 *    @llrref{LLRQ_LIBM_E_FMODF___IEEE754_FMODF_21},
 *    @llrref{LLRQ_LIBM_E_FMODF___IEEE754_FMODF_22}
 * 3. Set @p sx to @p{hx & 0x80000000}.
 *    @llrref{LLRQ_LIBM_E_FMODF___IEEE754_FMODF_01},
 *    @llrref{LLRQ_LIBM_E_FMODF___IEEE754_FMODF_02},
 *    @llrref{LLRQ_LIBM_E_FMODF___IEEE754_FMODF_03},
 *    @llrref{LLRQ_LIBM_E_FMODF___IEEE754_FMODF_04},
 *    @llrref{LLRQ_LIBM_E_FMODF___IEEE754_FMODF_05},
 *    @llrref{LLRQ_LIBM_E_FMODF___IEEE754_FMODF_06},
 *    @llrref{LLRQ_LIBM_E_FMODF___IEEE754_FMODF_07},
 *    @llrref{LLRQ_LIBM_E_FMODF___IEEE754_FMODF_08},
 *    @llrref{LLRQ_LIBM_E_FMODF___IEEE754_FMODF_09},
 *    @llrref{LLRQ_LIBM_E_FMODF___IEEE754_FMODF_10},
 *    @llrref{LLRQ_LIBM_E_FMODF___IEEE754_FMODF_11},
 *    @llrref{LLRQ_LIBM_E_FMODF___IEEE754_FMODF_12},
 *    @llrref{LLRQ_LIBM_E_FMODF___IEEE754_FMODF_13},
 *    @llrref{LLRQ_LIBM_E_FMODF___IEEE754_FMODF_14},
 *    @llrref{LLRQ_LIBM_E_FMODF___IEEE754_FMODF_15},
 *    @llrref{LLRQ_LIBM_E_FMODF___IEEE754_FMODF_16},
 *    @llrref{LLRQ_LIBM_E_FMODF___IEEE754_FMODF_17},
 *    @llrref{LLRQ_LIBM_E_FMODF___IEEE754_FMODF_18},
 *    @llrref{LLRQ_LIBM_E_FMODF___IEEE754_FMODF_19},
 *    @llrref{LLRQ_LIBM_E_FMODF___IEEE754_FMODF_20},
 *    @llrref{LLRQ_LIBM_E_FMODF___IEEE754_FMODF_21},
 *    @llrref{LLRQ_LIBM_E_FMODF___IEEE754_FMODF_22}
 * 4. Toggle the bits @p sx in @p hx.
 *    @llrref{LLRQ_LIBM_E_FMODF___IEEE754_FMODF_01},
 *    @llrref{LLRQ_LIBM_E_FMODF___IEEE754_FMODF_02},
 *    @llrref{LLRQ_LIBM_E_FMODF___IEEE754_FMODF_03},
 *    @llrref{LLRQ_LIBM_E_FMODF___IEEE754_FMODF_04},
 *    @llrref{LLRQ_LIBM_E_FMODF___IEEE754_FMODF_05},
 *    @llrref{LLRQ_LIBM_E_FMODF___IEEE754_FMODF_06},
 *    @llrref{LLRQ_LIBM_E_FMODF___IEEE754_FMODF_07},
 *    @llrref{LLRQ_LIBM_E_FMODF___IEEE754_FMODF_08},
 *    @llrref{LLRQ_LIBM_E_FMODF___IEEE754_FMODF_09},
 *    @llrref{LLRQ_LIBM_E_FMODF___IEEE754_FMODF_10},
 *    @llrref{LLRQ_LIBM_E_FMODF___IEEE754_FMODF_11},
 *    @llrref{LLRQ_LIBM_E_FMODF___IEEE754_FMODF_12},
 *    @llrref{LLRQ_LIBM_E_FMODF___IEEE754_FMODF_13},
 *    @llrref{LLRQ_LIBM_E_FMODF___IEEE754_FMODF_14},
 *    @llrref{LLRQ_LIBM_E_FMODF___IEEE754_FMODF_15},
 *    @llrref{LLRQ_LIBM_E_FMODF___IEEE754_FMODF_16},
 *    @llrref{LLRQ_LIBM_E_FMODF___IEEE754_FMODF_17},
 *    @llrref{LLRQ_LIBM_E_FMODF___IEEE754_FMODF_18},
 *    @llrref{LLRQ_LIBM_E_FMODF___IEEE754_FMODF_19},
 *    @llrref{LLRQ_LIBM_E_FMODF___IEEE754_FMODF_20},
 *    @llrref{LLRQ_LIBM_E_FMODF___IEEE754_FMODF_21},
 *    @llrref{LLRQ_LIBM_E_FMODF___IEEE754_FMODF_22}
 * 5. Keep only the bits @p{0x7fffffff} of @p hy.
 *    @llrref{LLRQ_LIBM_E_FMODF___IEEE754_FMODF_01},
 *    @llrref{LLRQ_LIBM_E_FMODF___IEEE754_FMODF_02},
 *    @llrref{LLRQ_LIBM_E_FMODF___IEEE754_FMODF_03},
 *    @llrref{LLRQ_LIBM_E_FMODF___IEEE754_FMODF_04},
 *    @llrref{LLRQ_LIBM_E_FMODF___IEEE754_FMODF_05},
 *    @llrref{LLRQ_LIBM_E_FMODF___IEEE754_FMODF_06},
 *    @llrref{LLRQ_LIBM_E_FMODF___IEEE754_FMODF_07},
 *    @llrref{LLRQ_LIBM_E_FMODF___IEEE754_FMODF_08},
 *    @llrref{LLRQ_LIBM_E_FMODF___IEEE754_FMODF_09},
 *    @llrref{LLRQ_LIBM_E_FMODF___IEEE754_FMODF_10},
 *    @llrref{LLRQ_LIBM_E_FMODF___IEEE754_FMODF_11},
 *    @llrref{LLRQ_LIBM_E_FMODF___IEEE754_FMODF_12},
 *    @llrref{LLRQ_LIBM_E_FMODF___IEEE754_FMODF_13},
 *    @llrref{LLRQ_LIBM_E_FMODF___IEEE754_FMODF_14},
 *    @llrref{LLRQ_LIBM_E_FMODF___IEEE754_FMODF_15},
 *    @llrref{LLRQ_LIBM_E_FMODF___IEEE754_FMODF_16},
 *    @llrref{LLRQ_LIBM_E_FMODF___IEEE754_FMODF_17},
 *    @llrref{LLRQ_LIBM_E_FMODF___IEEE754_FMODF_18},
 *    @llrref{LLRQ_LIBM_E_FMODF___IEEE754_FMODF_19},
 *    @llrref{LLRQ_LIBM_E_FMODF___IEEE754_FMODF_20},
 *    @llrref{LLRQ_LIBM_E_FMODF___IEEE754_FMODF_21},
 *    @llrref{LLRQ_LIBM_E_FMODF___IEEE754_FMODF_22}
 * 6. If @p hy is equal to @p 0 or @p hx is greater than or equal to
 *    @p{0x7f800000} or @p hy is greater than @p{0x7f800000}:
 *    @llrref{LLRQ_LIBM_E_FMODF___IEEE754_FMODF_01}
 *    1. Return @p{(x * y) / (x * y)}.
 * 7. If @p hx is less than @p{hy}:
 *    @llrref{LLRQ_LIBM_E_FMODF___IEEE754_FMODF_02}
 *    1. Return @p x.
 * 8. If @p hx is equal to @p{hy}: @llrref{LLRQ_LIBM_E_FMODF___IEEE754_FMODF_03}
 *    1. Return @p{Zero[(uint32_t)sx >> 31]}.
 * 9. If @p hx is less than @p{0x00800000}:
 *    @llrref{LLRQ_LIBM_E_FMODF___IEEE754_FMODF_04}
 *    1. Set @p ix to @p -126. Set @p i to @p{((uint32_t)hx << 8)}; then while
 *       @p i is less than @p{0x80000000U}, repeat (after each pass: shift @p i
 *       left by @p 1 bits):
 *       1. Subtract @p 1 from @p ix.
 * 10. Otherwise: @llrref{LLRQ_LIBM_E_FMODF___IEEE754_FMODF_05}
 *     1. Set @p ix to @p{(hx >> 23) - 127}.
 * 11. If @p hy is less than @p{0x00800000}:
 *     @llrref{LLRQ_LIBM_E_FMODF___IEEE754_FMODF_06}
 *     1. Set @p iy to @p -126. Set @p i to @p{((uint32_t)hy << 8)}; then while
 *        @p i is less than @p{0x80000000U}, repeat (after each pass: shift @p i
 *        left by @p 1 bits):
 *        1. Subtract @p 1 from @p iy.
 * 12. Otherwise: @llrref{LLRQ_LIBM_E_FMODF___IEEE754_FMODF_07}
 *     1. Set @p iy to @p{(hy >> 23) - 127}.
 * 13. If @p ix is greater than or equal to @p -126:
 *     @llrref{LLRQ_LIBM_E_FMODF___IEEE754_FMODF_08}
 *     1. Set @p hx to @p{0x00800000 | (0x007fffff & hx)}.
 * 14. Otherwise: @llrref{LLRQ_LIBM_E_FMODF___IEEE754_FMODF_09}
 *     1. Set @p n to @p{-126 - ix}.
 *     2. Set @p hx to @p{hx << n}.
 * 15. If @p iy is greater than or equal to @p -126:
 *     @llrref{LLRQ_LIBM_E_FMODF___IEEE754_FMODF_10}
 *     1. Set @p hy to @p{0x00800000 | (0x007fffff & hy)}.
 * 16. Otherwise: @llrref{LLRQ_LIBM_E_FMODF___IEEE754_FMODF_11}
 *     1. Set @p n to @p{-126 - iy}.
 *     2. Set @p hy to @p{hy << n}.
 * 17. Set @p n to @p{ix - iy}. @llrref{LLRQ_LIBM_E_FMODF___IEEE754_FMODF_12}
 * 18. While @p{n--} is true: @llrref{LLRQ_LIBM_E_FMODF___IEEE754_FMODF_12}
 *     1. Set @p hz to @p{hx - hy}.
 *     2. If @p hz is less than @p 0:
 *        @llrref{LLRQ_LIBM_E_FMODF___IEEE754_FMODF_13}
 *        1. Set @p hx to @p{hx + hx}.
 *     3. Otherwise: @llrref{LLRQ_LIBM_E_FMODF___IEEE754_FMODF_14},
 *        @llrref{LLRQ_LIBM_E_FMODF___IEEE754_FMODF_15}
 *        1. If @p hz is equal to @p 0:
 *           @llrref{LLRQ_LIBM_E_FMODF___IEEE754_FMODF_14}
 *           1. Return @p{Zero[(uint32_t)sx >> 31]}.
 *        2. Set @p hx to @p{hz + hz}.
 *           @llrref{LLRQ_LIBM_E_FMODF___IEEE754_FMODF_15}
 * 19. Set @p hz to @p{hx - hy}. @llrref{LLRQ_LIBM_E_FMODF___IEEE754_FMODF_16}
 * 20. If @p hz is greater than or equal to @p 0:
 *     @llrref{LLRQ_LIBM_E_FMODF___IEEE754_FMODF_17}
 *     1. Set @p hx to @p hz.
 * 21. If @p hx is equal to @p 0: @llrref{LLRQ_LIBM_E_FMODF___IEEE754_FMODF_18}
 *     1. Return @p{Zero[(uint32_t)sx >> 31]}.
 * 22. While @p hx is less than @p{0x00800000}:
 *     @llrref{LLRQ_LIBM_E_FMODF___IEEE754_FMODF_19}
 *     1. Set @p hx to @p{hx + hx}.
 *     2. Subtract @p 1 from @p iy.
 * 23. If @p iy is greater than or equal to @p -126:
 *     @llrref{LLRQ_LIBM_E_FMODF___IEEE754_FMODF_20}
 *     1. Set @p hx to @p{((hx - 0x00800000) | ((iy + 127) << 23))}.
 *     2. Use the macro @p SET_FLOAT_WORD() with the arguments @p x and
 *        @p{hx | sx}.
 * 24. Otherwise: @llrref{LLRQ_LIBM_E_FMODF___IEEE754_FMODF_21}
 *     1. Set @p n to @p{-126 - iy}.
 *     2. Shift @p hx right by @p n bits.
 *     3. Use the macro @p SET_FLOAT_WORD() with the arguments @p x and
 *        @p{hx | sx}.
 *     4. Multiply @p x by @p{one}.
 * 25. Return @p x. @llrref{LLRQ_LIBM_E_FMODF___IEEE754_FMODF_22}
 *
 * @calls
 * None.
 */
float
__ieee754_fmodf(float x, float y)
{
	int32_t n,hx,hy,hz,ix,iy,sx;
	uint32_t i;

	GET_FLOAT_WORD(hx,x);
	GET_FLOAT_WORD(hy,y);
	sx = hx & 0x80000000;		/* sign of x */
	hx ^= sx;		/* |x| */
	hy &= 0x7fffffff;	/* |y| */

    /* purge off exception values */
	if(hy == 0 || (hx >= 0x7f800000) || /* y=0,or x not finite */
	   (hy > 0x7f800000)) {			/* or y is NaN */
	    return (x * y) / (x * y);
	}
	if(hx < hy) {
	    return x;			/* |x|<|y| return x */
	}
	if(hx == hy) {
	    return Zero[(uint32_t)sx >> 31];	/* |x|=|y| return x*0*/
	}

    /* determine ix = ilogb(x) */
	if(hx < 0x00800000) {	/* subnormal x */
	    for (ix = -126,i = ((uint32_t)hx << 8); i < 0x80000000U; i <<= 1) {
		ix -= 1;
	    }
	} else {
	    ix = (hx >> 23) - 127;
	}

    /* determine iy = ilogb(y) */
	if(hy < 0x00800000) {	/* subnormal y */
	    for (iy = -126,i = ((uint32_t)hy << 8); i < 0x80000000U; i <<= 1) {
		iy -= 1;
	    }
	} else {
	    iy = (hy >> 23) - 127;
	}

    /* set up {hx,lx}, {hy,ly} and align y to x */
	if(ix >= -126) {
	    hx = 0x00800000 | (0x007fffff & hx);
	} else {		/* subnormal x, shift x to normal */
	    n = -126 - ix;
	    hx = hx << n;
	}
	if(iy >= -126) {
	    hy = 0x00800000 | (0x007fffff & hy);
	} else {		/* subnormal y, shift y to normal */
	    n = -126 - iy;
	    hy = hy << n;
	}

    /* fix point fmod */
	n = ix - iy;
	while(n--) {
	    hz = hx - hy;
	    if(hz < 0){hx = hx + hx;}
	    else {
	    	if(hz == 0) { 		/* return sign(x)*0 */
		    return Zero[(uint32_t)sx >> 31];
		}
	    	hx = hz + hz;
	    }
	}
	hz = hx - hy;
	if(hz >= 0) {hx = hz;}

    /* convert back to floating value and restore the sign */
	if(hx == 0) { 			/* return sign(x)*0 */
	    return Zero[(uint32_t)sx >> 31];
	}
	while(hx < 0x00800000) {		/* normalize x */
	    hx = hx + hx;
	    iy -= 1;
	}
	if(iy >= -126) {		/* normalize output */
	    hx = ((hx - 0x00800000) | ((iy + 127) << 23));
	    SET_FLOAT_WORD(x,hx | sx);
	} else {		/* subnormal output */
	    n = -126 - iy;
	    hx >>= n;
	    SET_FLOAT_WORD(x,hx | sx);
	    x *= one;		/* create necessary signal */
	}
	return x;		/* exact output */
}
