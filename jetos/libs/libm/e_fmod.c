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
 * argument is counted with an unsigned i, and the high word is shifted as an
 * unsigned number for a subnormal result (shifting a 1 into the sign bit of an
 * int is undefined); high and low level requirements of __ieee754_fmod().
 * Modified by Kirill Brazhnikov, 2026-12-24: one space on each side of the
 * binary operators, also in the code that the comments quote; the bodies of if,
 * else and loops are in braces.
 * Modified by Kirill Brazhnikov, 2026-12-27: the comments use the present names
 * of the libraries.
 * The modifications are distributed under the POK licence
 * (BSD-2-Clause, see POK-LICENSE).
 */

/* @(#)e_fmod.c 5.1 93/09/24 */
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
 * @p{__ieee754_fmod()} of libm (fdlibm, from Sun Microsystems).
 */
/*
 * __ieee754_fmod(x,y)
 * Return x mod y in exact arithmetic
 * Method: shift and subtract
 */

#include "math_private.h"

static const double one = 1.0, Zero[] = {0.0, -0.0,};

/**
 * @funcname __ieee754_fmod
 *
 * @description
 * Computes the remainder of x/y with the sign of x: the IEEE 754 core of
 * fmod().
 *
 * @params
 * @table
 * @row{x, double, [in] The argument.}
 * @row{y, double, [in] The second argument.}
 * @endtable
 *
 * @return The remainder of x divided by y, the quotient truncated toward zero,
 * with the sign of x.
 *
 * @globals
 * @table
 * @row{Zero, const double[2], A constant of the algorithm}
 * @row{one, const double, A constant of the algorithm}
 * @endtable
 *
 * @locals
 * @table
 * @row{hx, int32_t, The high word of x without its sign bit, then the fraction
 *   of x}
 * @row{hy, int32_t, The high word of y without its sign bit, then the fraction
 *   of y}
 * @row{hz, int32_t, The difference of the fractions}
 * @row{i, uint32_t, The bits shifted to find the exponent of a subnormal
 *   argument}
 * @row{ix, int32_t, The exponent of x}
 * @row{iy, int32_t, The exponent of y, then of the result}
 * @row{lx, uint32_t, The low word of x, then of its fraction}
 * @row{ly, uint32_t, The low word of y, then of its fraction}
 * @row{lz, uint32_t, The low word of the difference of the fractions}
 * @row{n, int32_t, A count of bits}
 * @row{sx, int32_t, The sign bit of x}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBM_E_FMOD___IEEE754_FMOD_01}: If @p x is finite and not zero
 *   and @p y is finite and not zero, @p{__ieee754_fmod()} shall return @p x
 *   minus @p n times @p y, exactly, with @p n the quotient of @p x by @p y
 *   truncated toward zero.
 *   @traced_from{SRQ_LIBM_REM_001}
 *   @traces_to{LLRQ_LIBM_E_FMOD___IEEE754_FMOD_02,
 *     LLRQ_LIBM_E_FMOD___IEEE754_FMOD_03, LLRQ_LIBM_E_FMOD___IEEE754_FMOD_04,
 *     LLRQ_LIBM_E_FMOD___IEEE754_FMOD_05, LLRQ_LIBM_E_FMOD___IEEE754_FMOD_06,
 *     LLRQ_LIBM_E_FMOD___IEEE754_FMOD_07, LLRQ_LIBM_E_FMOD___IEEE754_FMOD_08,
 *     LLRQ_LIBM_E_FMOD___IEEE754_FMOD_09, LLRQ_LIBM_E_FMOD___IEEE754_FMOD_10,
 *     LLRQ_LIBM_E_FMOD___IEEE754_FMOD_11, LLRQ_LIBM_E_FMOD___IEEE754_FMOD_12,
 *     LLRQ_LIBM_E_FMOD___IEEE754_FMOD_13, LLRQ_LIBM_E_FMOD___IEEE754_FMOD_14,
 *     LLRQ_LIBM_E_FMOD___IEEE754_FMOD_15, LLRQ_LIBM_E_FMOD___IEEE754_FMOD_16,
 *     LLRQ_LIBM_E_FMOD___IEEE754_FMOD_17, LLRQ_LIBM_E_FMOD___IEEE754_FMOD_18,
 *     LLRQ_LIBM_E_FMOD___IEEE754_FMOD_19, LLRQ_LIBM_E_FMOD___IEEE754_FMOD_20,
 *     LLRQ_LIBM_E_FMOD___IEEE754_FMOD_21, LLRQ_LIBM_E_FMOD___IEEE754_FMOD_22,
 *     LLRQ_LIBM_E_FMOD___IEEE754_FMOD_23, LLRQ_LIBM_E_FMOD___IEEE754_FMOD_24,
 *     LLRQ_LIBM_E_FMOD___IEEE754_FMOD_25, LLRQ_LIBM_E_FMOD___IEEE754_FMOD_26,
 *     LLRQ_LIBM_E_FMOD___IEEE754_FMOD_27, LLRQ_LIBM_E_FMOD___IEEE754_FMOD_28,
 *     LLRQ_LIBM_E_FMOD___IEEE754_FMOD_29, LLRQ_LIBM_E_FMOD___IEEE754_FMOD_30,
 *     LLRQ_LIBM_E_FMOD___IEEE754_FMOD_31}
 * - @hlrid{HLRQ_LIBM_E_FMOD___IEEE754_FMOD_02}: If @p x is +0 or -0 and @p y is
 *   neither zero nor a NaN, @p{__ieee754_fmod()} shall return @p x.
 *   @traced_from{SRQ_LIBM_REM_001}
 *   @traces_to{LLRQ_LIBM_E_FMOD___IEEE754_FMOD_02}
 * - @hlrid{HLRQ_LIBM_E_FMOD___IEEE754_FMOD_03}: If @p x is finite and @p y is
 *   an infinity, @p{__ieee754_fmod()} shall return @p x.
 *   @traced_from{SRQ_LIBM_REM_001}
 *   @traces_to{LLRQ_LIBM_E_FMOD___IEEE754_FMOD_02}
 * - @hlrid{HLRQ_LIBM_E_FMOD___IEEE754_FMOD_04}: If @p x is an infinity or @p y
 *   is +0 or -0, and neither is a NaN, @p{__ieee754_fmod()} shall return a NaN
 *   and raise @p{FE_INVALID}.
 *   @traced_from{SRQ_LIBM_REM_001}
 *   @traces_to{LLRQ_LIBM_E_FMOD___IEEE754_FMOD_01}
 * - @hlrid{HLRQ_LIBM_E_FMOD___IEEE754_FMOD_05}: If @p x or @p y is a NaN,
 *   @p{__ieee754_fmod()} shall return a NaN.
 *   @traced_from{SRQ_LIBM_REM_001}
 *   @traces_to{LLRQ_LIBM_E_FMOD___IEEE754_FMOD_01}
 *
 * @llr
 * - @llrid{LLRQ_LIBM_E_FMOD___IEEE754_FMOD_01}: If @p hy and @p ly, the high
 *   word of @p y without its sign bit and its low word, are 0, or @p hx, the
 *   high word of @p x without its sign bit, is at least @p{0x7ff00000}, or
 *   @p{(hy | ((ly | -ly) >> 31))} is greater than @p{0x7ff00000} (@p y is zero,
 *   @p x is not finite or @p y is a NaN), @p{__ieee754_fmod()} shall return
 *   @p{(x * y) / (x * y)}.
 *   @traced_from{HLRQ_LIBM_E_FMOD___IEEE754_FMOD_04,
 *     HLRQ_LIBM_E_FMOD___IEEE754_FMOD_05}
 * - @llrid{LLRQ_LIBM_E_FMOD___IEEE754_FMOD_02}: If @p y is neither zero nor a
 *   NaN and @p x is finite and @p hx is less than @p hy, or equal to it with
 *   @p lx, the low word of @p x, less than @p ly (the magnitude of @p x is less
 *   than that of @p y), @p{__ieee754_fmod()} shall return @p x.
 *   @traced_from{HLRQ_LIBM_E_FMOD___IEEE754_FMOD_01,
 *     HLRQ_LIBM_E_FMOD___IEEE754_FMOD_02, HLRQ_LIBM_E_FMOD___IEEE754_FMOD_03}
 * - @llrid{LLRQ_LIBM_E_FMOD___IEEE754_FMOD_03}: If @p y is neither zero nor a
 *   NaN and @p x is finite and @p hx is equal to @p hy and @p lx to @p ly (the
 *   magnitudes are equal), @p{__ieee754_fmod()} shall return
 *   @p{Zero[(uint32_t)sx >> 31]}, 0 with the sign of @p x.
 *   @traced_from{HLRQ_LIBM_E_FMOD___IEEE754_FMOD_01}
 * - @llrid{LLRQ_LIBM_E_FMOD___IEEE754_FMOD_04}: If the magnitude of @p x is
 *   greater than that of @p y, @p x being finite and @p y neither zero nor a
 *   NaN and @p hx is 0, @p{__ieee754_fmod()} shall set @p ix to -1043 minus the
 *   number of shifts left by 1 bit that @p lx needs to set its bit 31.
 *   @traced_from{HLRQ_LIBM_E_FMOD___IEEE754_FMOD_01}
 * - @llrid{LLRQ_LIBM_E_FMOD___IEEE754_FMOD_05}: If the magnitude of @p x is
 *   greater than that of @p y, @p x being finite and @p y neither zero nor a
 *   NaN and @p hx is not 0 and less than @p{0x00100000}, @p{__ieee754_fmod()}
 *   shall set @p ix to -1022 minus the number of shifts left by 1 bit that
 *   @p{(uint32_t)hx << 11} needs to set its bit 31.
 *   @traced_from{HLRQ_LIBM_E_FMOD___IEEE754_FMOD_01}
 * - @llrid{LLRQ_LIBM_E_FMOD___IEEE754_FMOD_06}: If the magnitude of @p x is
 *   greater than that of @p y, @p x being finite and @p y neither zero nor a
 *   NaN and @p hx is at least @p{0x00100000}, @p{__ieee754_fmod()} shall set
 *   @p ix to @p{(hx >> 20) - 1023}.
 *   @traced_from{HLRQ_LIBM_E_FMOD___IEEE754_FMOD_01}
 * - @llrid{LLRQ_LIBM_E_FMOD___IEEE754_FMOD_07}: If the magnitude of @p x is
 *   greater than that of @p y, @p x being finite and @p y neither zero nor a
 *   NaN and @p hy is 0, @p{__ieee754_fmod()} shall set @p iy to -1043 minus the
 *   number of shifts left by 1 bit that @p ly needs to set its bit 31.
 *   @traced_from{HLRQ_LIBM_E_FMOD___IEEE754_FMOD_01}
 * - @llrid{LLRQ_LIBM_E_FMOD___IEEE754_FMOD_08}: If the magnitude of @p x is
 *   greater than that of @p y, @p x being finite and @p y neither zero nor a
 *   NaN and @p hy is not 0 and less than @p{0x00100000}, @p{__ieee754_fmod()}
 *   shall set @p iy to -1022 minus the number of shifts left by 1 bit that
 *   @p{(uint32_t)hy << 11} needs to set its bit 31.
 *   @traced_from{HLRQ_LIBM_E_FMOD___IEEE754_FMOD_01}
 * - @llrid{LLRQ_LIBM_E_FMOD___IEEE754_FMOD_09}: If the magnitude of @p x is
 *   greater than that of @p y, @p x being finite and @p y neither zero nor a
 *   NaN and @p hy is at least @p{0x00100000}, @p{__ieee754_fmod()} shall set
 *   @p iy to @p{(hy >> 20) - 1023}.
 *   @traced_from{HLRQ_LIBM_E_FMOD___IEEE754_FMOD_01}
 * - @llrid{LLRQ_LIBM_E_FMOD___IEEE754_FMOD_10}: If the magnitude of @p x is
 *   greater than that of @p y, @p x being finite and @p y neither zero nor a
 *   NaN and @p ix is at least -1022, @p{__ieee754_fmod()} shall set @p hx to
 *   @p{0x00100000 | (0x000fffff & hx)}.
 *   @traced_from{HLRQ_LIBM_E_FMOD___IEEE754_FMOD_01}
 * - @llrid{LLRQ_LIBM_E_FMOD___IEEE754_FMOD_11}: If the magnitude of @p x is
 *   greater than that of @p y, @p x being finite and @p y neither zero nor a
 *   NaN and @p n, @p{-1022 - ix}, is at least 1 and not greater than 31,
 *   @p{__ieee754_fmod()} shall set @p hx to @p{(hx << n) | (lx >> (32 - n))}
 *   and shift @p lx left by @p n bits.
 *   @traced_from{HLRQ_LIBM_E_FMOD___IEEE754_FMOD_01}
 * - @llrid{LLRQ_LIBM_E_FMOD___IEEE754_FMOD_12}: If the magnitude of @p x is
 *   greater than that of @p y, @p x being finite and @p y neither zero nor a
 *   NaN and @p n, @p{-1022 - ix}, is greater than 31, @p{__ieee754_fmod()}
 *   shall set @p hx to @p{lx << (n - 32)} and @p lx to 0.
 *   @traced_from{HLRQ_LIBM_E_FMOD___IEEE754_FMOD_01}
 * - @llrid{LLRQ_LIBM_E_FMOD___IEEE754_FMOD_13}: If the magnitude of @p x is
 *   greater than that of @p y, @p x being finite and @p y neither zero nor a
 *   NaN and @p iy is at least -1022, @p{__ieee754_fmod()} shall set @p hy to
 *   @p{0x00100000 | (0x000fffff & hy)}.
 *   @traced_from{HLRQ_LIBM_E_FMOD___IEEE754_FMOD_01}
 * - @llrid{LLRQ_LIBM_E_FMOD___IEEE754_FMOD_14}: If the magnitude of @p x is
 *   greater than that of @p y, @p x being finite and @p y neither zero nor a
 *   NaN and @p n, @p{-1022 - iy}, is at least 1 and not greater than 31,
 *   @p{__ieee754_fmod()} shall set @p hy to @p{(hy << n) | (ly >> (32 - n))}
 *   and shift @p ly left by @p n bits.
 *   @traced_from{HLRQ_LIBM_E_FMOD___IEEE754_FMOD_01}
 * - @llrid{LLRQ_LIBM_E_FMOD___IEEE754_FMOD_15}: If the magnitude of @p x is
 *   greater than that of @p y, @p x being finite and @p y neither zero nor a
 *   NaN and @p n, @p{-1022 - iy}, is greater than 31, @p{__ieee754_fmod()}
 *   shall set @p hy to @p{ly << (n - 32)} and @p ly to 0.
 *   @traced_from{HLRQ_LIBM_E_FMOD___IEEE754_FMOD_01}
 * - @llrid{LLRQ_LIBM_E_FMOD___IEEE754_FMOD_16}: If the magnitude of @p x is
 *   greater than that of @p y, @p x being finite and @p y neither zero nor a
 *   NaN, @p{__ieee754_fmod()} shall run a loop @p{ix - iy} times, each pass
 *   setting @p hz to @p{hx - hy} and @p lz to @p{lx - ly}.
 *   @traced_from{HLRQ_LIBM_E_FMOD___IEEE754_FMOD_01}
 * - @llrid{LLRQ_LIBM_E_FMOD___IEEE754_FMOD_17}: If and only if, in a pass of
 *   the loop of LLR 16, @p lx is less than @p ly, @p{__ieee754_fmod()} shall
 *   subtract 1 from @p hz.
 *   @traced_from{HLRQ_LIBM_E_FMOD___IEEE754_FMOD_01}
 * - @llrid{LLRQ_LIBM_E_FMOD___IEEE754_FMOD_18}: If, in a pass of the loop of
 *   LLR 16, @p hz is less than 0, @p{__ieee754_fmod()} shall set @p hx to
 *   @p{hx + hx + (lx >> 31)} and @p lx to @p{lx + lx}.
 *   @traced_from{HLRQ_LIBM_E_FMOD___IEEE754_FMOD_01}
 * - @llrid{LLRQ_LIBM_E_FMOD___IEEE754_FMOD_19}: If, in a pass of the loop of
 *   LLR 16, @p hz is not less than 0 and @p hz and @p lz are 0,
 *   @p{__ieee754_fmod()} shall return @p{Zero[(uint32_t)sx >> 31]}, 0 with the
 *   sign of @p x.
 *   @traced_from{HLRQ_LIBM_E_FMOD___IEEE754_FMOD_01}
 * - @llrid{LLRQ_LIBM_E_FMOD___IEEE754_FMOD_20}: If, in a pass of the loop of
 *   LLR 16, @p hz is not less than 0 and @p hz or @p lz is not 0,
 *   @p{__ieee754_fmod()} shall set @p hx to @p{hz + hz + (lz >> 31)} and @p lx
 *   to @p{lz + lz}.
 *   @traced_from{HLRQ_LIBM_E_FMOD___IEEE754_FMOD_01}
 * - @llrid{LLRQ_LIBM_E_FMOD___IEEE754_FMOD_21}: If the magnitude of @p x is
 *   greater than that of @p y, @p x being finite and @p y neither zero nor a
 *   NaN and the loop of LLR 16 ends, @p{__ieee754_fmod()} shall set @p hz to
 *   @p{hx - hy} and @p lz to @p{lx - ly}.
 *   @traced_from{HLRQ_LIBM_E_FMOD___IEEE754_FMOD_01}
 * - @llrid{LLRQ_LIBM_E_FMOD___IEEE754_FMOD_22}: If and only if the loop of LLR
 *   16 ends and @p lx is then less than @p ly, @p{__ieee754_fmod()} shall
 *   subtract 1 from @p hz.
 *   @traced_from{HLRQ_LIBM_E_FMOD___IEEE754_FMOD_01}
 * - @llrid{LLRQ_LIBM_E_FMOD___IEEE754_FMOD_23}: If and only if the loop of LLR
 *   16 ends and @p hz is then not less than 0, @p{__ieee754_fmod()} shall set
 *   @p hx to @p hz and @p lx to @p lz.
 *   @traced_from{HLRQ_LIBM_E_FMOD___IEEE754_FMOD_01}
 * - @llrid{LLRQ_LIBM_E_FMOD___IEEE754_FMOD_24}: If the loop of LLR 16 ends and
 *   @p hx and @p lx are then 0, @p{__ieee754_fmod()} shall return
 *   @p{Zero[(uint32_t)sx >> 31]}, 0 with the sign of @p x.
 *   @traced_from{HLRQ_LIBM_E_FMOD___IEEE754_FMOD_01}
 * - @llrid{LLRQ_LIBM_E_FMOD___IEEE754_FMOD_25}: If the loop of LLR 16 ends and
 *   @p hx or @p lx is then not 0, @p{__ieee754_fmod()} shall, while @p hx is
 *   less than @p{0x00100000}, set @p hx to @p{hx + hx + (lx >> 31)}, @p lx to
 *   @p{lx + lx} and subtract 1 from @p iy.
 *   @traced_from{HLRQ_LIBM_E_FMOD___IEEE754_FMOD_01}
 * - @llrid{LLRQ_LIBM_E_FMOD___IEEE754_FMOD_26}: If the loop of LLR 16 ends,
 *   @p hx or @p lx is not 0 and @p iy is then at least -1022,
 *   @p{__ieee754_fmod()} shall set @p hx to
 *   @p{((hx - 0x00100000) | ((iy + 1023) << 20))} and @p x to the number whose
 *   high word is @p{hx | sx} and whose low word is @p lx.
 *   @traced_from{HLRQ_LIBM_E_FMOD___IEEE754_FMOD_01}
 * - @llrid{LLRQ_LIBM_E_FMOD___IEEE754_FMOD_27}: If the loop of LLR 16 ends,
 *   @p hx or @p lx is not 0 and @p n, @p{-1022 - iy}, is at least 1 and not
 *   greater than 20, @p{__ieee754_fmod()} shall set @p lx to
 *   @p{(lx >> n) | ((uint32_t)hx << (32 - n))} and shift @p hx right by @p n
 *   bits.
 *   @traced_from{HLRQ_LIBM_E_FMOD___IEEE754_FMOD_01}
 * - @llrid{LLRQ_LIBM_E_FMOD___IEEE754_FMOD_28}: If the loop of LLR 16 ends,
 *   @p hx or @p lx is not 0 and @p n, @p{-1022 - iy}, is greater than 20 and
 *   not greater than 31, @p{__ieee754_fmod()} shall set @p lx to
 *   @p{((uint32_t)hx << (32 - n)) | (lx >> n)} and @p hx to @p sx.
 *   @traced_from{HLRQ_LIBM_E_FMOD___IEEE754_FMOD_01}
 * - @llrid{LLRQ_LIBM_E_FMOD___IEEE754_FMOD_29}: If the loop of LLR 16 ends,
 *   @p hx or @p lx is not 0 and @p n, @p{-1022 - iy}, is greater than 31,
 *   @p{__ieee754_fmod()} shall set @p lx to @p{hx >> (n - 32)} and @p hx to
 *   @p sx.
 *   @traced_from{HLRQ_LIBM_E_FMOD___IEEE754_FMOD_01}
 * - @llrid{LLRQ_LIBM_E_FMOD___IEEE754_FMOD_30}: If the loop of LLR 16 ends,
 *   @p hx or @p lx is not 0 and @p iy is then less than -1022,
 *   @p{__ieee754_fmod()} shall set @p x to the number whose high word is
 *   @p{hx | sx} and whose low word is @p lx, and multiply @p x by @p one.
 *   @traced_from{HLRQ_LIBM_E_FMOD___IEEE754_FMOD_01}
 * - @llrid{LLRQ_LIBM_E_FMOD___IEEE754_FMOD_31}: If the loop of LLR 16 ends and
 *   @p hx or @p lx is not 0, @p{__ieee754_fmod()} shall return @p x.
 *   @traced_from{HLRQ_LIBM_E_FMOD___IEEE754_FMOD_01}
 *
 * @design
 * 1. Use the macro @p EXTRACT_WORDS() with the arguments @p hx, @p lx and @p x.
 *    @llrref{LLRQ_LIBM_E_FMOD___IEEE754_FMOD_01},
 *    @llrref{LLRQ_LIBM_E_FMOD___IEEE754_FMOD_02},
 *    @llrref{LLRQ_LIBM_E_FMOD___IEEE754_FMOD_03},
 *    @llrref{LLRQ_LIBM_E_FMOD___IEEE754_FMOD_04},
 *    @llrref{LLRQ_LIBM_E_FMOD___IEEE754_FMOD_05},
 *    @llrref{LLRQ_LIBM_E_FMOD___IEEE754_FMOD_06},
 *    @llrref{LLRQ_LIBM_E_FMOD___IEEE754_FMOD_07},
 *    @llrref{LLRQ_LIBM_E_FMOD___IEEE754_FMOD_08},
 *    @llrref{LLRQ_LIBM_E_FMOD___IEEE754_FMOD_09},
 *    @llrref{LLRQ_LIBM_E_FMOD___IEEE754_FMOD_10},
 *    @llrref{LLRQ_LIBM_E_FMOD___IEEE754_FMOD_11},
 *    @llrref{LLRQ_LIBM_E_FMOD___IEEE754_FMOD_12},
 *    @llrref{LLRQ_LIBM_E_FMOD___IEEE754_FMOD_13},
 *    @llrref{LLRQ_LIBM_E_FMOD___IEEE754_FMOD_14},
 *    @llrref{LLRQ_LIBM_E_FMOD___IEEE754_FMOD_15},
 *    @llrref{LLRQ_LIBM_E_FMOD___IEEE754_FMOD_16},
 *    @llrref{LLRQ_LIBM_E_FMOD___IEEE754_FMOD_17},
 *    @llrref{LLRQ_LIBM_E_FMOD___IEEE754_FMOD_18},
 *    @llrref{LLRQ_LIBM_E_FMOD___IEEE754_FMOD_19},
 *    @llrref{LLRQ_LIBM_E_FMOD___IEEE754_FMOD_20},
 *    @llrref{LLRQ_LIBM_E_FMOD___IEEE754_FMOD_21},
 *    @llrref{LLRQ_LIBM_E_FMOD___IEEE754_FMOD_22},
 *    @llrref{LLRQ_LIBM_E_FMOD___IEEE754_FMOD_23},
 *    @llrref{LLRQ_LIBM_E_FMOD___IEEE754_FMOD_24},
 *    @llrref{LLRQ_LIBM_E_FMOD___IEEE754_FMOD_25},
 *    @llrref{LLRQ_LIBM_E_FMOD___IEEE754_FMOD_26},
 *    @llrref{LLRQ_LIBM_E_FMOD___IEEE754_FMOD_27},
 *    @llrref{LLRQ_LIBM_E_FMOD___IEEE754_FMOD_28},
 *    @llrref{LLRQ_LIBM_E_FMOD___IEEE754_FMOD_29},
 *    @llrref{LLRQ_LIBM_E_FMOD___IEEE754_FMOD_30},
 *    @llrref{LLRQ_LIBM_E_FMOD___IEEE754_FMOD_31}
 * 2. Use the macro @p EXTRACT_WORDS() with the arguments @p hy, @p ly and @p y.
 *    @llrref{LLRQ_LIBM_E_FMOD___IEEE754_FMOD_01},
 *    @llrref{LLRQ_LIBM_E_FMOD___IEEE754_FMOD_02},
 *    @llrref{LLRQ_LIBM_E_FMOD___IEEE754_FMOD_03},
 *    @llrref{LLRQ_LIBM_E_FMOD___IEEE754_FMOD_04},
 *    @llrref{LLRQ_LIBM_E_FMOD___IEEE754_FMOD_05},
 *    @llrref{LLRQ_LIBM_E_FMOD___IEEE754_FMOD_06},
 *    @llrref{LLRQ_LIBM_E_FMOD___IEEE754_FMOD_07},
 *    @llrref{LLRQ_LIBM_E_FMOD___IEEE754_FMOD_08},
 *    @llrref{LLRQ_LIBM_E_FMOD___IEEE754_FMOD_09},
 *    @llrref{LLRQ_LIBM_E_FMOD___IEEE754_FMOD_10},
 *    @llrref{LLRQ_LIBM_E_FMOD___IEEE754_FMOD_11},
 *    @llrref{LLRQ_LIBM_E_FMOD___IEEE754_FMOD_12},
 *    @llrref{LLRQ_LIBM_E_FMOD___IEEE754_FMOD_13},
 *    @llrref{LLRQ_LIBM_E_FMOD___IEEE754_FMOD_14},
 *    @llrref{LLRQ_LIBM_E_FMOD___IEEE754_FMOD_15},
 *    @llrref{LLRQ_LIBM_E_FMOD___IEEE754_FMOD_16},
 *    @llrref{LLRQ_LIBM_E_FMOD___IEEE754_FMOD_17},
 *    @llrref{LLRQ_LIBM_E_FMOD___IEEE754_FMOD_18},
 *    @llrref{LLRQ_LIBM_E_FMOD___IEEE754_FMOD_19},
 *    @llrref{LLRQ_LIBM_E_FMOD___IEEE754_FMOD_20},
 *    @llrref{LLRQ_LIBM_E_FMOD___IEEE754_FMOD_21},
 *    @llrref{LLRQ_LIBM_E_FMOD___IEEE754_FMOD_22},
 *    @llrref{LLRQ_LIBM_E_FMOD___IEEE754_FMOD_23},
 *    @llrref{LLRQ_LIBM_E_FMOD___IEEE754_FMOD_24},
 *    @llrref{LLRQ_LIBM_E_FMOD___IEEE754_FMOD_25},
 *    @llrref{LLRQ_LIBM_E_FMOD___IEEE754_FMOD_26},
 *    @llrref{LLRQ_LIBM_E_FMOD___IEEE754_FMOD_27},
 *    @llrref{LLRQ_LIBM_E_FMOD___IEEE754_FMOD_28},
 *    @llrref{LLRQ_LIBM_E_FMOD___IEEE754_FMOD_29},
 *    @llrref{LLRQ_LIBM_E_FMOD___IEEE754_FMOD_30},
 *    @llrref{LLRQ_LIBM_E_FMOD___IEEE754_FMOD_31}
 * 3. Set @p sx to @p{hx & 0x80000000}.
 *    @llrref{LLRQ_LIBM_E_FMOD___IEEE754_FMOD_01},
 *    @llrref{LLRQ_LIBM_E_FMOD___IEEE754_FMOD_02},
 *    @llrref{LLRQ_LIBM_E_FMOD___IEEE754_FMOD_03},
 *    @llrref{LLRQ_LIBM_E_FMOD___IEEE754_FMOD_04},
 *    @llrref{LLRQ_LIBM_E_FMOD___IEEE754_FMOD_05},
 *    @llrref{LLRQ_LIBM_E_FMOD___IEEE754_FMOD_06},
 *    @llrref{LLRQ_LIBM_E_FMOD___IEEE754_FMOD_07},
 *    @llrref{LLRQ_LIBM_E_FMOD___IEEE754_FMOD_08},
 *    @llrref{LLRQ_LIBM_E_FMOD___IEEE754_FMOD_09},
 *    @llrref{LLRQ_LIBM_E_FMOD___IEEE754_FMOD_10},
 *    @llrref{LLRQ_LIBM_E_FMOD___IEEE754_FMOD_11},
 *    @llrref{LLRQ_LIBM_E_FMOD___IEEE754_FMOD_12},
 *    @llrref{LLRQ_LIBM_E_FMOD___IEEE754_FMOD_13},
 *    @llrref{LLRQ_LIBM_E_FMOD___IEEE754_FMOD_14},
 *    @llrref{LLRQ_LIBM_E_FMOD___IEEE754_FMOD_15},
 *    @llrref{LLRQ_LIBM_E_FMOD___IEEE754_FMOD_16},
 *    @llrref{LLRQ_LIBM_E_FMOD___IEEE754_FMOD_17},
 *    @llrref{LLRQ_LIBM_E_FMOD___IEEE754_FMOD_18},
 *    @llrref{LLRQ_LIBM_E_FMOD___IEEE754_FMOD_19},
 *    @llrref{LLRQ_LIBM_E_FMOD___IEEE754_FMOD_20},
 *    @llrref{LLRQ_LIBM_E_FMOD___IEEE754_FMOD_21},
 *    @llrref{LLRQ_LIBM_E_FMOD___IEEE754_FMOD_22},
 *    @llrref{LLRQ_LIBM_E_FMOD___IEEE754_FMOD_23},
 *    @llrref{LLRQ_LIBM_E_FMOD___IEEE754_FMOD_24},
 *    @llrref{LLRQ_LIBM_E_FMOD___IEEE754_FMOD_25},
 *    @llrref{LLRQ_LIBM_E_FMOD___IEEE754_FMOD_26},
 *    @llrref{LLRQ_LIBM_E_FMOD___IEEE754_FMOD_27},
 *    @llrref{LLRQ_LIBM_E_FMOD___IEEE754_FMOD_28},
 *    @llrref{LLRQ_LIBM_E_FMOD___IEEE754_FMOD_29},
 *    @llrref{LLRQ_LIBM_E_FMOD___IEEE754_FMOD_30},
 *    @llrref{LLRQ_LIBM_E_FMOD___IEEE754_FMOD_31}
 * 4. Toggle the bits @p sx in @p hx.
 *    @llrref{LLRQ_LIBM_E_FMOD___IEEE754_FMOD_01},
 *    @llrref{LLRQ_LIBM_E_FMOD___IEEE754_FMOD_02},
 *    @llrref{LLRQ_LIBM_E_FMOD___IEEE754_FMOD_03},
 *    @llrref{LLRQ_LIBM_E_FMOD___IEEE754_FMOD_04},
 *    @llrref{LLRQ_LIBM_E_FMOD___IEEE754_FMOD_05},
 *    @llrref{LLRQ_LIBM_E_FMOD___IEEE754_FMOD_06},
 *    @llrref{LLRQ_LIBM_E_FMOD___IEEE754_FMOD_07},
 *    @llrref{LLRQ_LIBM_E_FMOD___IEEE754_FMOD_08},
 *    @llrref{LLRQ_LIBM_E_FMOD___IEEE754_FMOD_09},
 *    @llrref{LLRQ_LIBM_E_FMOD___IEEE754_FMOD_10},
 *    @llrref{LLRQ_LIBM_E_FMOD___IEEE754_FMOD_11},
 *    @llrref{LLRQ_LIBM_E_FMOD___IEEE754_FMOD_12},
 *    @llrref{LLRQ_LIBM_E_FMOD___IEEE754_FMOD_13},
 *    @llrref{LLRQ_LIBM_E_FMOD___IEEE754_FMOD_14},
 *    @llrref{LLRQ_LIBM_E_FMOD___IEEE754_FMOD_15},
 *    @llrref{LLRQ_LIBM_E_FMOD___IEEE754_FMOD_16},
 *    @llrref{LLRQ_LIBM_E_FMOD___IEEE754_FMOD_17},
 *    @llrref{LLRQ_LIBM_E_FMOD___IEEE754_FMOD_18},
 *    @llrref{LLRQ_LIBM_E_FMOD___IEEE754_FMOD_19},
 *    @llrref{LLRQ_LIBM_E_FMOD___IEEE754_FMOD_20},
 *    @llrref{LLRQ_LIBM_E_FMOD___IEEE754_FMOD_21},
 *    @llrref{LLRQ_LIBM_E_FMOD___IEEE754_FMOD_22},
 *    @llrref{LLRQ_LIBM_E_FMOD___IEEE754_FMOD_23},
 *    @llrref{LLRQ_LIBM_E_FMOD___IEEE754_FMOD_24},
 *    @llrref{LLRQ_LIBM_E_FMOD___IEEE754_FMOD_25},
 *    @llrref{LLRQ_LIBM_E_FMOD___IEEE754_FMOD_26},
 *    @llrref{LLRQ_LIBM_E_FMOD___IEEE754_FMOD_27},
 *    @llrref{LLRQ_LIBM_E_FMOD___IEEE754_FMOD_28},
 *    @llrref{LLRQ_LIBM_E_FMOD___IEEE754_FMOD_29},
 *    @llrref{LLRQ_LIBM_E_FMOD___IEEE754_FMOD_30},
 *    @llrref{LLRQ_LIBM_E_FMOD___IEEE754_FMOD_31}
 * 5. Keep only the bits @p{0x7fffffff} of @p hy.
 *    @llrref{LLRQ_LIBM_E_FMOD___IEEE754_FMOD_01},
 *    @llrref{LLRQ_LIBM_E_FMOD___IEEE754_FMOD_02},
 *    @llrref{LLRQ_LIBM_E_FMOD___IEEE754_FMOD_03},
 *    @llrref{LLRQ_LIBM_E_FMOD___IEEE754_FMOD_04},
 *    @llrref{LLRQ_LIBM_E_FMOD___IEEE754_FMOD_05},
 *    @llrref{LLRQ_LIBM_E_FMOD___IEEE754_FMOD_06},
 *    @llrref{LLRQ_LIBM_E_FMOD___IEEE754_FMOD_07},
 *    @llrref{LLRQ_LIBM_E_FMOD___IEEE754_FMOD_08},
 *    @llrref{LLRQ_LIBM_E_FMOD___IEEE754_FMOD_09},
 *    @llrref{LLRQ_LIBM_E_FMOD___IEEE754_FMOD_10},
 *    @llrref{LLRQ_LIBM_E_FMOD___IEEE754_FMOD_11},
 *    @llrref{LLRQ_LIBM_E_FMOD___IEEE754_FMOD_12},
 *    @llrref{LLRQ_LIBM_E_FMOD___IEEE754_FMOD_13},
 *    @llrref{LLRQ_LIBM_E_FMOD___IEEE754_FMOD_14},
 *    @llrref{LLRQ_LIBM_E_FMOD___IEEE754_FMOD_15},
 *    @llrref{LLRQ_LIBM_E_FMOD___IEEE754_FMOD_16},
 *    @llrref{LLRQ_LIBM_E_FMOD___IEEE754_FMOD_17},
 *    @llrref{LLRQ_LIBM_E_FMOD___IEEE754_FMOD_18},
 *    @llrref{LLRQ_LIBM_E_FMOD___IEEE754_FMOD_19},
 *    @llrref{LLRQ_LIBM_E_FMOD___IEEE754_FMOD_20},
 *    @llrref{LLRQ_LIBM_E_FMOD___IEEE754_FMOD_21},
 *    @llrref{LLRQ_LIBM_E_FMOD___IEEE754_FMOD_22},
 *    @llrref{LLRQ_LIBM_E_FMOD___IEEE754_FMOD_23},
 *    @llrref{LLRQ_LIBM_E_FMOD___IEEE754_FMOD_24},
 *    @llrref{LLRQ_LIBM_E_FMOD___IEEE754_FMOD_25},
 *    @llrref{LLRQ_LIBM_E_FMOD___IEEE754_FMOD_26},
 *    @llrref{LLRQ_LIBM_E_FMOD___IEEE754_FMOD_27},
 *    @llrref{LLRQ_LIBM_E_FMOD___IEEE754_FMOD_28},
 *    @llrref{LLRQ_LIBM_E_FMOD___IEEE754_FMOD_29},
 *    @llrref{LLRQ_LIBM_E_FMOD___IEEE754_FMOD_30},
 *    @llrref{LLRQ_LIBM_E_FMOD___IEEE754_FMOD_31}
 * 6. If @p{(hy | ly)} is equal to @p 0 or @p hx is greater than or equal to
 *    @p{0x7ff00000} or @p{(hy | ((ly | -ly) >> 31))} is greater than
 *    @p{0x7ff00000}: @llrref{LLRQ_LIBM_E_FMOD___IEEE754_FMOD_01}
 *    1. Return @p{(x * y) / (x * y)}.
 * 7. If @p hx is less than or equal to @p{hy}:
 *    @llrref{LLRQ_LIBM_E_FMOD___IEEE754_FMOD_02},
 *    @llrref{LLRQ_LIBM_E_FMOD___IEEE754_FMOD_03}
 *    1. If @p hx is less than @p hy or @p lx is less than @p{ly}:
 *       @llrref{LLRQ_LIBM_E_FMOD___IEEE754_FMOD_02}
 *       1. Return @p x.
 *    2. If @p lx is equal to @p{ly}:
 *       @llrref{LLRQ_LIBM_E_FMOD___IEEE754_FMOD_03}
 *       1. Return @p{Zero[(uint32_t)sx >> 31]}.
 * 8. If @p hx is less than @p{0x00100000}:
 *    @llrref{LLRQ_LIBM_E_FMOD___IEEE754_FMOD_04},
 *    @llrref{LLRQ_LIBM_E_FMOD___IEEE754_FMOD_05}
 *    1. If @p hx is equal to @p 0: @llrref{LLRQ_LIBM_E_FMOD___IEEE754_FMOD_04}
 *       1. Set @p ix to @p -1043. Set @p i to @p lx; then while @p i is less
 *          than @p{0x80000000U}, repeat (after each pass: shift @p i left by
 *          @p 1 bits):
 *          1. Subtract @p 1 from @p ix.
 *    2. Otherwise: @llrref{LLRQ_LIBM_E_FMOD___IEEE754_FMOD_05}
 *       1. Set @p ix to @p -1022. Set @p i to @p{((uint32_t)hx << 11)}; then
 *          while @p i is less than @p{0x80000000U}, repeat (after each pass:
 *          shift @p i left by @p 1 bits):
 *          1. Subtract @p 1 from @p ix.
 * 9. Otherwise: @llrref{LLRQ_LIBM_E_FMOD___IEEE754_FMOD_06}
 *    1. Set @p ix to @p{(hx >> 20) - 1023}.
 * 10. If @p hy is less than @p{0x00100000}:
 *     @llrref{LLRQ_LIBM_E_FMOD___IEEE754_FMOD_07},
 *     @llrref{LLRQ_LIBM_E_FMOD___IEEE754_FMOD_08}
 *     1. If @p hy is equal to @p 0: @llrref{LLRQ_LIBM_E_FMOD___IEEE754_FMOD_07}
 *        1. Set @p iy to @p -1043. Set @p i to @p ly; then while @p i is less
 *           than @p{0x80000000U}, repeat (after each pass: shift @p i left by
 *           @p 1 bits):
 *           1. Subtract @p 1 from @p iy.
 *     2. Otherwise: @llrref{LLRQ_LIBM_E_FMOD___IEEE754_FMOD_08}
 *        1. Set @p iy to @p -1022. Set @p i to @p{((uint32_t)hy << 11)}; then
 *           while @p i is less than @p{0x80000000U}, repeat (after each pass:
 *           shift @p i left by @p 1 bits):
 *           1. Subtract @p 1 from @p iy.
 * 11. Otherwise: @llrref{LLRQ_LIBM_E_FMOD___IEEE754_FMOD_09}
 *     1. Set @p iy to @p{(hy >> 20) - 1023}.
 * 12. If @p ix is greater than or equal to @p -1022:
 *     @llrref{LLRQ_LIBM_E_FMOD___IEEE754_FMOD_10}
 *     1. Set @p hx to @p{0x00100000 | (0x000fffff & hx)}.
 * 13. Otherwise: @llrref{LLRQ_LIBM_E_FMOD___IEEE754_FMOD_11},
 *     @llrref{LLRQ_LIBM_E_FMOD___IEEE754_FMOD_12}
 *     1. Set @p n to @p{-1022 - ix}.
 *     2. If @p n is less than or equal to @p 31:
 *        @llrref{LLRQ_LIBM_E_FMOD___IEEE754_FMOD_11}
 *        1. Set @p hx to @p{(hx << n) | (lx >> (32 - n))}.
 *        2. Shift @p lx left by @p n bits.
 *     3. Otherwise: @llrref{LLRQ_LIBM_E_FMOD___IEEE754_FMOD_12}
 *        1. Set @p hx to @p{lx << (n - 32)}.
 *        2. Set @p lx to @p 0.
 * 14. If @p iy is greater than or equal to @p -1022:
 *     @llrref{LLRQ_LIBM_E_FMOD___IEEE754_FMOD_13}
 *     1. Set @p hy to @p{0x00100000 | (0x000fffff & hy)}.
 * 15. Otherwise: @llrref{LLRQ_LIBM_E_FMOD___IEEE754_FMOD_14},
 *     @llrref{LLRQ_LIBM_E_FMOD___IEEE754_FMOD_15}
 *     1. Set @p n to @p{-1022 - iy}.
 *     2. If @p n is less than or equal to @p 31:
 *        @llrref{LLRQ_LIBM_E_FMOD___IEEE754_FMOD_14}
 *        1. Set @p hy to @p{(hy << n) | (ly >> (32 - n))}.
 *        2. Shift @p ly left by @p n bits.
 *     3. Otherwise: @llrref{LLRQ_LIBM_E_FMOD___IEEE754_FMOD_15}
 *        1. Set @p hy to @p{ly << (n - 32)}.
 *        2. Set @p ly to @p 0.
 * 16. Set @p n to @p{ix - iy}. @llrref{LLRQ_LIBM_E_FMOD___IEEE754_FMOD_16}
 * 17. While @p{n--} is true: @llrref{LLRQ_LIBM_E_FMOD___IEEE754_FMOD_16}
 *     1. Set @p hz to @p{hx - hy}.
 *     2. Set @p lz to @p{lx - ly}.
 *     3. If @p lx is less than @p{ly}:
 *        @llrref{LLRQ_LIBM_E_FMOD___IEEE754_FMOD_17}
 *        1. Subtract @p 1 from @p hz.
 *     4. If @p hz is less than @p 0:
 *        @llrref{LLRQ_LIBM_E_FMOD___IEEE754_FMOD_18}
 *        1. Set @p hx to @p{hx + hx + (lx >> 31)}.
 *        2. Set @p lx to @p{lx + lx}.
 *     5. Otherwise: @llrref{LLRQ_LIBM_E_FMOD___IEEE754_FMOD_19},
 *        @llrref{LLRQ_LIBM_E_FMOD___IEEE754_FMOD_20}
 *        1. If @p{(hz | lz)} is equal to @p 0:
 *           @llrref{LLRQ_LIBM_E_FMOD___IEEE754_FMOD_19}
 *           1. Return @p{Zero[(uint32_t)sx >> 31]}.
 *        2. Set @p hx to @p{hz + hz + (lz >> 31)}.
 *           @llrref{LLRQ_LIBM_E_FMOD___IEEE754_FMOD_20}
 *        3. Set @p lx to @p{lz + lz}.
 *           @llrref{LLRQ_LIBM_E_FMOD___IEEE754_FMOD_20}
 * 18. Set @p hz to @p{hx - hy}. @llrref{LLRQ_LIBM_E_FMOD___IEEE754_FMOD_21}
 * 19. Set @p lz to @p{lx - ly}. @llrref{LLRQ_LIBM_E_FMOD___IEEE754_FMOD_21}
 * 20. If @p lx is less than @p{ly}: @llrref{LLRQ_LIBM_E_FMOD___IEEE754_FMOD_22}
 *     1. Subtract @p 1 from @p hz.
 * 21. If @p hz is greater than or equal to @p 0:
 *     @llrref{LLRQ_LIBM_E_FMOD___IEEE754_FMOD_23}
 *     1. Set @p hx to @p hz.
 *     2. Set @p lx to @p lz.
 * 22. If @p{(hx | lx)} is equal to @p 0:
 *     @llrref{LLRQ_LIBM_E_FMOD___IEEE754_FMOD_24}
 *     1. Return @p{Zero[(uint32_t)sx >> 31]}.
 * 23. While @p hx is less than @p{0x00100000}:
 *     @llrref{LLRQ_LIBM_E_FMOD___IEEE754_FMOD_25}
 *     1. Set @p hx to @p{hx + hx + (lx >> 31)}.
 *     2. Set @p lx to @p{lx + lx}.
 *     3. Subtract @p 1 from @p iy.
 * 24. If @p iy is greater than or equal to @p -1022:
 *     @llrref{LLRQ_LIBM_E_FMOD___IEEE754_FMOD_26}
 *     1. Set @p hx to @p{((hx - 0x00100000) | ((iy + 1023) << 20))}.
 *     2. Use the macro @p INSERT_WORDS() with the arguments @p x, @p{hx | sx}
 *        and @p lx.
 * 25. Otherwise: @llrref{LLRQ_LIBM_E_FMOD___IEEE754_FMOD_27},
 *     @llrref{LLRQ_LIBM_E_FMOD___IEEE754_FMOD_28},
 *     @llrref{LLRQ_LIBM_E_FMOD___IEEE754_FMOD_29},
 *     @llrref{LLRQ_LIBM_E_FMOD___IEEE754_FMOD_30}
 *     1. Set @p n to @p{-1022 - iy}.
 *     2. If @p n is less than or equal to @p 20:
 *        @llrref{LLRQ_LIBM_E_FMOD___IEEE754_FMOD_27}
 *        1. Set @p lx to @p{(lx >> n) | ((uint32_t)hx << (32 - n))}.
 *        2. Shift @p hx right by @p n bits.
 *     3. Otherwise, if @p n is less than or equal to @p 31:
 *        @llrref{LLRQ_LIBM_E_FMOD___IEEE754_FMOD_28}
 *        1. Set @p lx to @p{((uint32_t)hx << (32 - n)) | (lx >> n)}.
 *        2. Set @p hx to @p sx.
 *     4. Otherwise: @llrref{LLRQ_LIBM_E_FMOD___IEEE754_FMOD_29}
 *        1. Set @p lx to @p{hx >> (n - 32)}.
 *        2. Set @p hx to @p sx.
 *     5. Use the macro @p INSERT_WORDS() with the arguments @p x, @p{hx | sx}
 *        and @p lx. @llrref{LLRQ_LIBM_E_FMOD___IEEE754_FMOD_30}
 *     6. Multiply @p x by @p{one}. @llrref{LLRQ_LIBM_E_FMOD___IEEE754_FMOD_30}
 * 26. Return @p x. @llrref{LLRQ_LIBM_E_FMOD___IEEE754_FMOD_31}
 *
 * @calls
 * None.
 */
double
__ieee754_fmod(double x, double y)
{
	int32_t n,hx,hy,hz,ix,iy,sx;
	uint32_t lx,ly,lz,i;

	EXTRACT_WORDS(hx,lx,x);
	EXTRACT_WORDS(hy,ly,y);
	sx = hx & 0x80000000;		/* sign of x */
	hx ^= sx;		/* |x| */
	hy &= 0x7fffffff;	/* |y| */

    /* purge off exception values */
	if((hy | ly) == 0 || (hx >= 0x7ff00000) || /* y=0,or x not finite */
	  ((hy | ((ly | -ly) >> 31)) > 0x7ff00000)) {	/* or y is NaN */
	    return (x * y) / (x * y);
	}
	if(hx <= hy) {
	    if((hx < hy) || (lx < ly)) {
		return x;	/* |x|<|y| return x */
	    }
	    if(lx == ly) {
		return Zero[(uint32_t)sx >> 31];	/* |x|=|y| return x*0*/
	    }
	}

    /* determine ix = ilogb(x) */
	if(hx < 0x00100000) {	/* subnormal x */
	    if(hx == 0) {
		for (ix = -1043, i = lx; i < 0x80000000U; i <<= 1) {
		    ix -= 1;
		}
	    } else {
		for (ix = -1022,i = ((uint32_t)hx << 11); i < 0x80000000U;
		    i <<= 1) {
		    ix -= 1;
		}
	    }
	} else {
	    ix = (hx >> 20) - 1023;
	}

    /* determine iy = ilogb(y) */
	if(hy < 0x00100000) {	/* subnormal y */
	    if(hy == 0) {
		for (iy = -1043, i = ly; i < 0x80000000U; i <<= 1) {
		    iy -= 1;
		}
	    } else {
		for (iy = -1022,i = ((uint32_t)hy << 11); i < 0x80000000U;
		    i <<= 1) {
		    iy -= 1;
		}
	    }
	} else {
	    iy = (hy >> 20) - 1023;
	}

    /* set up {hx,lx}, {hy,ly} and align y to x */
	if(ix >= -1022) {
	    hx = 0x00100000 | (0x000fffff & hx);
	} else {		/* subnormal x, shift x to normal */
	    n = -1022 - ix;
	    if(n <= 31) {
	        hx = (hx << n) | (lx >> (32 - n));
	        lx <<= n;
	    } else {
		hx = lx << (n - 32);
		lx = 0;
	    }
	}
	if(iy >= -1022) {
	    hy = 0x00100000 | (0x000fffff & hy);
	} else {		/* subnormal y, shift y to normal */
	    n = -1022 - iy;
	    if(n <= 31) {
	        hy = (hy << n) | (ly >> (32 - n));
	        ly <<= n;
	    } else {
		hy = ly << (n - 32);
		ly = 0;
	    }
	}

    /* fix point fmod */
	n = ix - iy;
	while(n--) {
	    hz = hx - hy;lz = lx - ly;
	    if(lx < ly) {
		hz -= 1;
	    }
	    if(hz < 0){hx = hx + hx + (lx >> 31); lx = lx + lx;}
	    else {
	    	if((hz | lz) == 0) { 		/* return sign(x)*0 */
		    return Zero[(uint32_t)sx >> 31];
		}
	    	hx = hz + hz + (lz >> 31); lx = lz + lz;
	    }
	}
	hz = hx - hy;lz = lx - ly;
	if(lx < ly) {
	    hz -= 1;
	}
	if(hz >= 0) {hx = hz;lx = lz;}

    /* convert back to floating value and restore the sign */
	if((hx | lx) == 0) { 			/* return sign(x)*0 */
	    return Zero[(uint32_t)sx >> 31];
	}
	while(hx < 0x00100000) {		/* normalize x */
	    hx = hx + hx + (lx >> 31); lx = lx + lx;
	    iy -= 1;
	}
	if(iy >= -1022) {	/* normalize output */
	    hx = ((hx - 0x00100000) | ((iy + 1023) << 20));
	    INSERT_WORDS(x,hx | sx,lx);
	} else {		/* subnormal output */
	    n = -1022 - iy;
	    if(n <= 20) {
		lx = (lx >> n) | ((uint32_t)hx << (32 - n));
		hx >>= n;
	    } else if (n <= 31) {
		lx = ((uint32_t)hx << (32 - n)) | (lx >> n); hx = sx;
	    } else {
		lx = hx >> (n - 32); hx = sx;
	    }
	    INSERT_WORDS(x,hx | sx,lx);
	    x *= one;		/* create necessary signal */
	}
	return x;		/* exact output */
}
