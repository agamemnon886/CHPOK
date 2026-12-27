/*
 * ====================================================
 * Copyright (C) 1993 by Sun Microsystems, Inc. All rights reserved.
 *
 * Developed at SunSoft, a Sun Microsystems, Inc. business.
 * Permission to use, copy, modify, and distribute this
 * software is freely granted, provided that this notice
 * is preserved.
 * ====================================================
 *
 * Copyright (C) 2026 Kirill Brazhnikov <agamemnon886@gmail.com>
 * Modified by Kirill Brazhnikov, 2026-12-19: ported from FreeBSD
 * lib/msun/src/s_remquof.c (main, 2813ca7d2514): the NaN of an invalid argument
 * is (x*y)/(x*y), as __ieee754_fmodf() makes it, instead of nan_mix_op(); the
 * exponent of a subnormal argument is counted as __ieee754_fmodf() counts it,
 * instead of with subnormal_ilogbf() of FreeBSD's math_private.h; uint32_t
 * replaces u_int32_t; the file and the function have Doxygen headers, with
 * their requirements.
 *
 * Modified by Kirill Brazhnikov, 2026-12-24: one space on each side of the
 * binary operators, also in the code that the comments quote; the bodies of if,
 * else and loops are in braces; if and else instead of the conditional
 * operator.
 *
 * Modified by Kirill Brazhnikov, 2026-12-27: the comments use the present names
 * of the libraries.
 */

/*
 * Return the IEEE remainder and set *quo to the last n bits of the
 * quotient, rounded to the nearest integer.  We choose n=31 because
 * we wind up computing all the integer bits of the quotient anyway as
 * a side-effect of computing the remainder by the shift and subtract
 * method.  In practice, this is far more bits than are needed to use
 * remquo in reduction algorithms.
 */

/**
 * @file
 * remquof() of libm (FreeBSD msun, from fdlibm of Sun Microsystems).
 */

#include <math.h>
#include "math_private.h"

static const float Zero[] = {0.0, -0.0,};

/**
 * @funcname remquof
 *
 * @description
 * Computes the remainder of x/y as remainderf() does, x minus y times the
 * integer nearest to x/y, and stores the low 31 bits of the magnitude of that
 * integer, with the sign of x/y, at quo (C standard): it divides the fractions
 * of x and y by shifts and subtractions, as @p{__ieee754_fmodf()} does,
 * counting the bits of the quotient, then rounds the quotient to the nearest
 * integer.
 *
 * @params
 * @table
 * @row{x, float, [in] The dividend.}
 * @row{y, float, [in] The divisor.}
 * @row{quo, int *, [out] Where the low 31 bits of the quotient are stored, with
 *   the sign of x/y.}
 * @endtable
 *
 * @return The remainder of x divided by y, or a NaN.
 *
 * @globals
 * @table
 * @row{Zero, const float[2], 0 and -0, chosen by the sign of x}
 * @endtable
 *
 * @locals
 * @table
 * @row{hx, int32_t, The bits of x without its sign bit, then the fraction of x,
 *   then of the remainder}
 * @row{hy, int32_t, The bits of y without its sign bit, then the fraction of y}
 * @row{hz, int32_t, The difference of the fractions}
 * @row{ix, int32_t, The exponent of x}
 * @row{iy, int32_t, The exponent of y, then of the remainder}
 * @row{n, int32_t, A count of bits}
 * @row{sx, int32_t, The sign bit of x}
 * @row{i, uint32_t, The bits shifted to find the exponent of a subnormal
 *   argument}
 * @row{q, uint32_t, The bits of the quotient}
 * @row{sxy, uint32_t, The sign bit of the quotient}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBM_REMQUOF_REMQUOF_01}: If @p x is finite and not zero and
 *   @p y is finite and not zero, @p remquof() shall return @p x minus n times
 *   @p y, exactly, with n the integer nearest to the quotient of @p x by @p y
 *   (halfway cases to the even integer), as 0 with the sign of @p x if it is
 *   zero, and store at @p quo the magnitude of n modulo 2 raised to the power
 *   31, negated if @p x and @p y have different signs.
 *   @traced_from{SRQ_LIBM_REM_003}
 *   @traces_to{LLRQ_LIBM_REMQUOF_REMQUOF_02, LLRQ_LIBM_REMQUOF_REMQUOF_03,
 *     LLRQ_LIBM_REMQUOF_REMQUOF_04, LLRQ_LIBM_REMQUOF_REMQUOF_05,
 *     LLRQ_LIBM_REMQUOF_REMQUOF_06, LLRQ_LIBM_REMQUOF_REMQUOF_07,
 *     LLRQ_LIBM_REMQUOF_REMQUOF_08, LLRQ_LIBM_REMQUOF_REMQUOF_09,
 *     LLRQ_LIBM_REMQUOF_REMQUOF_10, LLRQ_LIBM_REMQUOF_REMQUOF_11,
 *     LLRQ_LIBM_REMQUOF_REMQUOF_12, LLRQ_LIBM_REMQUOF_REMQUOF_13,
 *     LLRQ_LIBM_REMQUOF_REMQUOF_14, LLRQ_LIBM_REMQUOF_REMQUOF_15,
 *     LLRQ_LIBM_REMQUOF_REMQUOF_16, LLRQ_LIBM_REMQUOF_REMQUOF_17,
 *     LLRQ_LIBM_REMQUOF_REMQUOF_18, LLRQ_LIBM_REMQUOF_REMQUOF_19,
 *     LLRQ_LIBM_REMQUOF_REMQUOF_20, LLRQ_LIBM_REMQUOF_REMQUOF_21,
 *     LLRQ_LIBM_REMQUOF_REMQUOF_22, LLRQ_LIBM_REMQUOF_REMQUOF_23,
 *     LLRQ_LIBM_REMQUOF_REMQUOF_24, LLRQ_LIBM_REMQUOF_REMQUOF_25,
 *     LLRQ_LIBM_REMQUOF_REMQUOF_26, LLRQ_LIBM_REMQUOF_REMQUOF_27}
 * - @hlrid{HLRQ_LIBM_REMQUOF_REMQUOF_02}: If @p x is +0 or -0 and @p y is
 *   neither zero nor a NaN, @p remquof() shall return @p x and store 0 at
 *   @p quo.
 *   @traced_from{SRQ_LIBM_REM_003}
 *   @traces_to{LLRQ_LIBM_REMQUOF_REMQUOF_02, LLRQ_LIBM_REMQUOF_REMQUOF_21,
 *     LLRQ_LIBM_REMQUOF_REMQUOF_22, LLRQ_LIBM_REMQUOF_REMQUOF_23,
 *     LLRQ_LIBM_REMQUOF_REMQUOF_24, LLRQ_LIBM_REMQUOF_REMQUOF_27}
 * - @hlrid{HLRQ_LIBM_REMQUOF_REMQUOF_03}: If @p x is finite and @p y is an
 *   infinity, @p remquof() shall return @p x and store 0 at @p quo.
 *   @traced_from{SRQ_LIBM_REM_003}
 *   @traces_to{LLRQ_LIBM_REMQUOF_REMQUOF_02, LLRQ_LIBM_REMQUOF_REMQUOF_21,
 *     LLRQ_LIBM_REMQUOF_REMQUOF_23, LLRQ_LIBM_REMQUOF_REMQUOF_24,
 *     LLRQ_LIBM_REMQUOF_REMQUOF_27}
 * - @hlrid{HLRQ_LIBM_REMQUOF_REMQUOF_04}: If @p x is an infinity or @p y is +0
 *   or -0, and neither is a NaN, @p remquof() shall return a NaN, raise
 *   @p{FE_INVALID} and leave the integer at @p quo as it was.
 *   @traced_from{SRQ_LIBM_REM_003}
 *   @traces_to{LLRQ_LIBM_REMQUOF_REMQUOF_01}
 * - @hlrid{HLRQ_LIBM_REMQUOF_REMQUOF_05}: If @p x or @p y is a NaN,
 *   @p remquof() shall return a NaN and leave the integer at @p quo as it was.
 *   @traced_from{SRQ_LIBM_REM_003}
 *   @traces_to{LLRQ_LIBM_REMQUOF_REMQUOF_01}
 *
 * @llr
 * - @llrid{LLRQ_LIBM_REMQUOF_REMQUOF_01}: If @p hy, the bits of @p y without
 *   its sign bit, is 0, or @p hx, the bits of @p x without its sign bit, is at
 *   least @p{0x7f800000}, or @p hy is greater than @p{0x7f800000} (@p y is
 *   zero, @p x is not finite or @p y is a NaN), @p remquof() shall return
 *   @p{(x * y) / (x * y)} without writing at @p quo.
 *   @traced_from{HLRQ_LIBM_REMQUOF_REMQUOF_04, HLRQ_LIBM_REMQUOF_REMQUOF_05}
 * - @llrid{LLRQ_LIBM_REMQUOF_REMQUOF_02}: If @p y is neither zero nor a NaN and
 *   @p x is finite and @p hx is less than @p hy (the magnitude of @p x is less
 *   than that of @p y), @p remquof() shall set @p q to 0 and go to the label
 *   @p fixup.
 *   @traced_from{HLRQ_LIBM_REMQUOF_REMQUOF_01, HLRQ_LIBM_REMQUOF_REMQUOF_02,
 *     HLRQ_LIBM_REMQUOF_REMQUOF_03}
 * - @llrid{LLRQ_LIBM_REMQUOF_REMQUOF_03}: If @p y is neither zero nor a NaN and
 *   @p x is finite and @p hx is equal to @p hy (the magnitudes are equal), and
 *   @p sxy, the sign bit of the bits of @p x exclusive-or those of @p y, is not
 *   0, @p remquof() shall store at @p quo -1, and return
 *   @p{Zero[(uint32_t)sx >> 31]}, 0 with the sign of @p x.
 *   @traced_from{HLRQ_LIBM_REMQUOF_REMQUOF_01}
 * - @llrid{LLRQ_LIBM_REMQUOF_REMQUOF_04}: If the magnitude of @p x is greater
 *   than that of @p y, @p x being finite and @p y neither zero nor a NaN and
 *   @p hx is less than @p{0x00800000}, @p remquof() shall set @p ix to -126
 *   minus the number of shifts left by 1 bit that @p{(uint32_t)hx << 8} needs
 *   to set its bit 31.
 *   @traced_from{HLRQ_LIBM_REMQUOF_REMQUOF_01}
 * - @llrid{LLRQ_LIBM_REMQUOF_REMQUOF_05}: If the magnitude of @p x is greater
 *   than that of @p y, @p x being finite and @p y neither zero nor a NaN and
 *   @p hx is at least @p{0x00800000}, @p remquof() shall set @p ix to
 *   @p{(hx >> 23) - 127}.
 *   @traced_from{HLRQ_LIBM_REMQUOF_REMQUOF_01}
 * - @llrid{LLRQ_LIBM_REMQUOF_REMQUOF_06}: If the magnitude of @p x is greater
 *   than that of @p y, @p x being finite and @p y neither zero nor a NaN and
 *   @p hy is less than @p{0x00800000}, @p remquof() shall set @p iy to -126
 *   minus the number of shifts left by 1 bit that @p{(uint32_t)hy << 8} needs
 *   to set its bit 31.
 *   @traced_from{HLRQ_LIBM_REMQUOF_REMQUOF_01}
 * - @llrid{LLRQ_LIBM_REMQUOF_REMQUOF_07}: If the magnitude of @p x is greater
 *   than that of @p y, @p x being finite and @p y neither zero nor a NaN and
 *   @p hy is at least @p{0x00800000}, @p remquof() shall set @p iy to
 *   @p{(hy >> 23) - 127}.
 *   @traced_from{HLRQ_LIBM_REMQUOF_REMQUOF_01}
 * - @llrid{LLRQ_LIBM_REMQUOF_REMQUOF_08}: If the magnitude of @p x is greater
 *   than that of @p y, @p x being finite and @p y neither zero nor a NaN and
 *   @p ix is at least -126, @p remquof() shall set @p hx to
 *   @p{0x00800000 | (0x007fffff & hx)}.
 *   @traced_from{HLRQ_LIBM_REMQUOF_REMQUOF_01}
 * - @llrid{LLRQ_LIBM_REMQUOF_REMQUOF_09}: If the magnitude of @p x is greater
 *   than that of @p y, @p x being finite and @p y neither zero nor a NaN and
 *   @p ix is less than -126, @p remquof() shall shift @p hx left by @p{-126 -
 *   ix} bits.
 *   @traced_from{HLRQ_LIBM_REMQUOF_REMQUOF_01}
 * - @llrid{LLRQ_LIBM_REMQUOF_REMQUOF_10}: If the magnitude of @p x is greater
 *   than that of @p y, @p x being finite and @p y neither zero nor a NaN and
 *   @p iy is at least -126, @p remquof() shall set @p hy to
 *   @p{0x00800000 | (0x007fffff & hy)}.
 *   @traced_from{HLRQ_LIBM_REMQUOF_REMQUOF_01}
 * - @llrid{LLRQ_LIBM_REMQUOF_REMQUOF_11}: If the magnitude of @p x is greater
 *   than that of @p y, @p x being finite and @p y neither zero nor a NaN and
 *   @p iy is less than -126, @p remquof() shall shift @p hy left by @p{-126 -
 *   iy} bits.
 *   @traced_from{HLRQ_LIBM_REMQUOF_REMQUOF_01}
 * - @llrid{LLRQ_LIBM_REMQUOF_REMQUOF_12}: If the magnitude of @p x is greater
 *   than that of @p y, @p x being finite and @p y neither zero nor a NaN,
 *   @p remquof() shall set @p q to 0 and run a loop @p{ix - iy} times, each
 *   pass setting @p hz to @p{hx - hy} first and shifting @p q left by 1 bit
 *   last.
 *   @traced_from{HLRQ_LIBM_REMQUOF_REMQUOF_01}
 * - @llrid{LLRQ_LIBM_REMQUOF_REMQUOF_13}: If, in a pass of the loop of LLR 12,
 *   @p hz is less than 0, @p remquof() shall shift @p hx left by 1 bit.
 *   @traced_from{HLRQ_LIBM_REMQUOF_REMQUOF_01}
 * - @llrid{LLRQ_LIBM_REMQUOF_REMQUOF_14}: If, in a pass of the loop of LLR 12,
 *   @p hz is not less than 0, @p remquof() shall set @p hx to @p{hz << 1} and
 *   add 1 to @p q.
 *   @traced_from{HLRQ_LIBM_REMQUOF_REMQUOF_01}
 * - @llrid{LLRQ_LIBM_REMQUOF_REMQUOF_15}: If the loop of LLR 12 ends,
 *   @p remquof() shall set @p hz to @p{hx - hy}.
 *   @traced_from{HLRQ_LIBM_REMQUOF_REMQUOF_01}
 * - @llrid{LLRQ_LIBM_REMQUOF_REMQUOF_16}: If and only if the loop of LLR 12
 *   ends and @p hz is then not less than 0, @p remquof() shall set @p hx to
 *   @p hz and add 1 to @p q.
 *   @traced_from{HLRQ_LIBM_REMQUOF_REMQUOF_01}
 * - @llrid{LLRQ_LIBM_REMQUOF_REMQUOF_17}: If the loop of LLR 12 ends and @p hx
 *   is then 0, and @p sxy, the sign bit of the bits of @p x exclusive-or those
 *   of @p y, is not 0, @p remquof() shall keep only the bits @p{0x7fffffff} of
 *   @p q, store at @p quo @p{-q} converted to @p{int}, and return
 *   @p{Zero[(uint32_t)sx >> 31]}, 0 with the sign of @p x.
 *   @traced_from{HLRQ_LIBM_REMQUOF_REMQUOF_01}
 * - @llrid{LLRQ_LIBM_REMQUOF_REMQUOF_18}: If the loop of LLR 12 ends and @p hx
 *   is then not 0, @p remquof() shall, while @p hx is less than @p{0x00800000},
 *   shift @p hx left by 1 bit and subtract 1 from @p iy.
 *   @traced_from{HLRQ_LIBM_REMQUOF_REMQUOF_01}
 * - @llrid{LLRQ_LIBM_REMQUOF_REMQUOF_19}: If the loop of LLR 12 ends, @p hx is
 *   not 0 and @p iy is then at least -126, @p remquof() shall set @p hx to
 *   @p{((hx - 0x00800000) | ((iy + 127) << 23))}.
 *   @traced_from{HLRQ_LIBM_REMQUOF_REMQUOF_01}
 * - @llrid{LLRQ_LIBM_REMQUOF_REMQUOF_20}: If the loop of LLR 12 ends, @p hx is
 *   not 0 and @p iy is then less than -126, @p remquof() shall shift @p hx
 *   right by @p{-126 - iy} bits.
 *   @traced_from{HLRQ_LIBM_REMQUOF_REMQUOF_01}
 * - @llrid{LLRQ_LIBM_REMQUOF_REMQUOF_21}: At the label @p fixup, reached as LLR
 *   2 says or after LLR 18, @p remquof() shall set @p x to the float whose bits
 *   are @p hx, and @p y to the result of @p fabsf() called once with @p y.
 *   @traced_from{HLRQ_LIBM_REMQUOF_REMQUOF_01, HLRQ_LIBM_REMQUOF_REMQUOF_02,
 *     HLRQ_LIBM_REMQUOF_REMQUOF_03}
 * - @llrid{LLRQ_LIBM_REMQUOF_REMQUOF_22}: If and only if, at the label
 *   @p fixup, @p y is less than @p{0x1p-125f} and @p{x + x} is greater than
 *   @p y, or equal to @p y with @p{q & 1} not 0, @p remquof() shall add 1 to
 *   @p q and subtract @p y from @p x.
 *   @traced_from{HLRQ_LIBM_REMQUOF_REMQUOF_01, HLRQ_LIBM_REMQUOF_REMQUOF_02}
 * - @llrid{LLRQ_LIBM_REMQUOF_REMQUOF_23}: If and only if, at the label
 *   @p fixup, @p y is at least @p{0x1p-125f} and @p x is greater than
 *   @p{0.5f * y}, or equal to @p{0.5f * y} with @p{q & 1} not 0, @p remquof()
 *   shall add 1 to @p q and subtract @p y from @p x.
 *   @traced_from{HLRQ_LIBM_REMQUOF_REMQUOF_01, HLRQ_LIBM_REMQUOF_REMQUOF_02,
 *     HLRQ_LIBM_REMQUOF_REMQUOF_03}
 * - @llrid{LLRQ_LIBM_REMQUOF_REMQUOF_24}: After the label @p fixup, if @p sxy,
 *   the sign bit of the bits of @p x exclusive-or those of @p y, is not 0,
 *   @p remquof() shall toggle the bits @p sx, the sign bit of @p x as it was
 *   passed, in the bits of @p x, keep only the bits @p{0x7fffffff} of @p q,
 *   store at @p quo @p{-q} converted to @p{int}, and return @p x.
 *   @traced_from{HLRQ_LIBM_REMQUOF_REMQUOF_01, HLRQ_LIBM_REMQUOF_REMQUOF_02,
 *     HLRQ_LIBM_REMQUOF_REMQUOF_03}
 * - @llrid{LLRQ_LIBM_REMQUOF_REMQUOF_25}: If @p y is neither zero nor a NaN and
 *   @p x is finite and @p hx is equal to @p hy (the magnitudes are equal), and
 *   @p sxy, the sign bit of the bits of @p x exclusive-or those of @p y, is 0,
 *   @p remquof() shall store at @p quo 1, and return @p{Zero[(uint32_t)sx >>
 *   31]}, 0 with the sign of @p x.
 *   @traced_from{HLRQ_LIBM_REMQUOF_REMQUOF_01}
 * - @llrid{LLRQ_LIBM_REMQUOF_REMQUOF_26}: If the loop of LLR 12 ends and @p hx
 *   is then 0, and @p sxy, the sign bit of the bits of @p x exclusive-or those
 *   of @p y, is 0, @p remquof() shall keep only the bits @p{0x7fffffff} of
 *   @p q, store at @p quo @p q, and return @p{Zero[(uint32_t)sx >> 31]}, 0 with
 *   the sign of @p x.
 *   @traced_from{HLRQ_LIBM_REMQUOF_REMQUOF_01}
 * - @llrid{LLRQ_LIBM_REMQUOF_REMQUOF_27}: After the label @p fixup, if @p sxy,
 *   the sign bit of the bits of @p x exclusive-or those of @p y, is 0,
 *   @p remquof() shall toggle the bits @p sx, the sign bit of @p x as it was
 *   passed, in the bits of @p x, keep only the bits @p{0x7fffffff} of @p q,
 *   store at @p quo @p q, and return @p x.
 *   @traced_from{HLRQ_LIBM_REMQUOF_REMQUOF_01, HLRQ_LIBM_REMQUOF_REMQUOF_02,
 *     HLRQ_LIBM_REMQUOF_REMQUOF_03}
 *
 * @design
 * 1. Use the macro @p GET_FLOAT_WORD() with the arguments @p hx and @p x.
 *    @llrref{LLRQ_LIBM_REMQUOF_REMQUOF_01},
 *    @llrref{LLRQ_LIBM_REMQUOF_REMQUOF_02},
 *    @llrref{LLRQ_LIBM_REMQUOF_REMQUOF_03},
 *    @llrref{LLRQ_LIBM_REMQUOF_REMQUOF_04},
 *    @llrref{LLRQ_LIBM_REMQUOF_REMQUOF_05},
 *    @llrref{LLRQ_LIBM_REMQUOF_REMQUOF_06},
 *    @llrref{LLRQ_LIBM_REMQUOF_REMQUOF_07},
 *    @llrref{LLRQ_LIBM_REMQUOF_REMQUOF_08},
 *    @llrref{LLRQ_LIBM_REMQUOF_REMQUOF_09},
 *    @llrref{LLRQ_LIBM_REMQUOF_REMQUOF_10},
 *    @llrref{LLRQ_LIBM_REMQUOF_REMQUOF_11},
 *    @llrref{LLRQ_LIBM_REMQUOF_REMQUOF_12},
 *    @llrref{LLRQ_LIBM_REMQUOF_REMQUOF_13},
 *    @llrref{LLRQ_LIBM_REMQUOF_REMQUOF_14},
 *    @llrref{LLRQ_LIBM_REMQUOF_REMQUOF_15},
 *    @llrref{LLRQ_LIBM_REMQUOF_REMQUOF_16},
 *    @llrref{LLRQ_LIBM_REMQUOF_REMQUOF_17},
 *    @llrref{LLRQ_LIBM_REMQUOF_REMQUOF_18},
 *    @llrref{LLRQ_LIBM_REMQUOF_REMQUOF_19},
 *    @llrref{LLRQ_LIBM_REMQUOF_REMQUOF_20},
 *    @llrref{LLRQ_LIBM_REMQUOF_REMQUOF_21},
 *    @llrref{LLRQ_LIBM_REMQUOF_REMQUOF_22},
 *    @llrref{LLRQ_LIBM_REMQUOF_REMQUOF_23},
 *    @llrref{LLRQ_LIBM_REMQUOF_REMQUOF_24},
 *    @llrref{LLRQ_LIBM_REMQUOF_REMQUOF_25},
 *    @llrref{LLRQ_LIBM_REMQUOF_REMQUOF_26},
 *    @llrref{LLRQ_LIBM_REMQUOF_REMQUOF_27}
 * 2. Use the macro @p GET_FLOAT_WORD() with the arguments @p hy and @p y.
 *    @llrref{LLRQ_LIBM_REMQUOF_REMQUOF_01},
 *    @llrref{LLRQ_LIBM_REMQUOF_REMQUOF_02},
 *    @llrref{LLRQ_LIBM_REMQUOF_REMQUOF_03},
 *    @llrref{LLRQ_LIBM_REMQUOF_REMQUOF_04},
 *    @llrref{LLRQ_LIBM_REMQUOF_REMQUOF_05},
 *    @llrref{LLRQ_LIBM_REMQUOF_REMQUOF_06},
 *    @llrref{LLRQ_LIBM_REMQUOF_REMQUOF_07},
 *    @llrref{LLRQ_LIBM_REMQUOF_REMQUOF_08},
 *    @llrref{LLRQ_LIBM_REMQUOF_REMQUOF_09},
 *    @llrref{LLRQ_LIBM_REMQUOF_REMQUOF_10},
 *    @llrref{LLRQ_LIBM_REMQUOF_REMQUOF_11},
 *    @llrref{LLRQ_LIBM_REMQUOF_REMQUOF_12},
 *    @llrref{LLRQ_LIBM_REMQUOF_REMQUOF_13},
 *    @llrref{LLRQ_LIBM_REMQUOF_REMQUOF_14},
 *    @llrref{LLRQ_LIBM_REMQUOF_REMQUOF_15},
 *    @llrref{LLRQ_LIBM_REMQUOF_REMQUOF_16},
 *    @llrref{LLRQ_LIBM_REMQUOF_REMQUOF_17},
 *    @llrref{LLRQ_LIBM_REMQUOF_REMQUOF_18},
 *    @llrref{LLRQ_LIBM_REMQUOF_REMQUOF_19},
 *    @llrref{LLRQ_LIBM_REMQUOF_REMQUOF_20},
 *    @llrref{LLRQ_LIBM_REMQUOF_REMQUOF_21},
 *    @llrref{LLRQ_LIBM_REMQUOF_REMQUOF_22},
 *    @llrref{LLRQ_LIBM_REMQUOF_REMQUOF_23},
 *    @llrref{LLRQ_LIBM_REMQUOF_REMQUOF_24},
 *    @llrref{LLRQ_LIBM_REMQUOF_REMQUOF_25},
 *    @llrref{LLRQ_LIBM_REMQUOF_REMQUOF_26},
 *    @llrref{LLRQ_LIBM_REMQUOF_REMQUOF_27}
 * 3. Set @p sxy to @p{(hx ^ hy) & 0x80000000}.
 *    @llrref{LLRQ_LIBM_REMQUOF_REMQUOF_01},
 *    @llrref{LLRQ_LIBM_REMQUOF_REMQUOF_02},
 *    @llrref{LLRQ_LIBM_REMQUOF_REMQUOF_03},
 *    @llrref{LLRQ_LIBM_REMQUOF_REMQUOF_04},
 *    @llrref{LLRQ_LIBM_REMQUOF_REMQUOF_05},
 *    @llrref{LLRQ_LIBM_REMQUOF_REMQUOF_06},
 *    @llrref{LLRQ_LIBM_REMQUOF_REMQUOF_07},
 *    @llrref{LLRQ_LIBM_REMQUOF_REMQUOF_08},
 *    @llrref{LLRQ_LIBM_REMQUOF_REMQUOF_09},
 *    @llrref{LLRQ_LIBM_REMQUOF_REMQUOF_10},
 *    @llrref{LLRQ_LIBM_REMQUOF_REMQUOF_11},
 *    @llrref{LLRQ_LIBM_REMQUOF_REMQUOF_12},
 *    @llrref{LLRQ_LIBM_REMQUOF_REMQUOF_13},
 *    @llrref{LLRQ_LIBM_REMQUOF_REMQUOF_14},
 *    @llrref{LLRQ_LIBM_REMQUOF_REMQUOF_15},
 *    @llrref{LLRQ_LIBM_REMQUOF_REMQUOF_16},
 *    @llrref{LLRQ_LIBM_REMQUOF_REMQUOF_17},
 *    @llrref{LLRQ_LIBM_REMQUOF_REMQUOF_18},
 *    @llrref{LLRQ_LIBM_REMQUOF_REMQUOF_19},
 *    @llrref{LLRQ_LIBM_REMQUOF_REMQUOF_20},
 *    @llrref{LLRQ_LIBM_REMQUOF_REMQUOF_21},
 *    @llrref{LLRQ_LIBM_REMQUOF_REMQUOF_22},
 *    @llrref{LLRQ_LIBM_REMQUOF_REMQUOF_23},
 *    @llrref{LLRQ_LIBM_REMQUOF_REMQUOF_24},
 *    @llrref{LLRQ_LIBM_REMQUOF_REMQUOF_25},
 *    @llrref{LLRQ_LIBM_REMQUOF_REMQUOF_26},
 *    @llrref{LLRQ_LIBM_REMQUOF_REMQUOF_27}
 * 4. Set @p sx to @p{hx & 0x80000000}. @llrref{LLRQ_LIBM_REMQUOF_REMQUOF_01},
 *    @llrref{LLRQ_LIBM_REMQUOF_REMQUOF_02},
 *    @llrref{LLRQ_LIBM_REMQUOF_REMQUOF_03},
 *    @llrref{LLRQ_LIBM_REMQUOF_REMQUOF_04},
 *    @llrref{LLRQ_LIBM_REMQUOF_REMQUOF_05},
 *    @llrref{LLRQ_LIBM_REMQUOF_REMQUOF_06},
 *    @llrref{LLRQ_LIBM_REMQUOF_REMQUOF_07},
 *    @llrref{LLRQ_LIBM_REMQUOF_REMQUOF_08},
 *    @llrref{LLRQ_LIBM_REMQUOF_REMQUOF_09},
 *    @llrref{LLRQ_LIBM_REMQUOF_REMQUOF_10},
 *    @llrref{LLRQ_LIBM_REMQUOF_REMQUOF_11},
 *    @llrref{LLRQ_LIBM_REMQUOF_REMQUOF_12},
 *    @llrref{LLRQ_LIBM_REMQUOF_REMQUOF_13},
 *    @llrref{LLRQ_LIBM_REMQUOF_REMQUOF_14},
 *    @llrref{LLRQ_LIBM_REMQUOF_REMQUOF_15},
 *    @llrref{LLRQ_LIBM_REMQUOF_REMQUOF_16},
 *    @llrref{LLRQ_LIBM_REMQUOF_REMQUOF_17},
 *    @llrref{LLRQ_LIBM_REMQUOF_REMQUOF_18},
 *    @llrref{LLRQ_LIBM_REMQUOF_REMQUOF_19},
 *    @llrref{LLRQ_LIBM_REMQUOF_REMQUOF_20},
 *    @llrref{LLRQ_LIBM_REMQUOF_REMQUOF_21},
 *    @llrref{LLRQ_LIBM_REMQUOF_REMQUOF_22},
 *    @llrref{LLRQ_LIBM_REMQUOF_REMQUOF_23},
 *    @llrref{LLRQ_LIBM_REMQUOF_REMQUOF_24},
 *    @llrref{LLRQ_LIBM_REMQUOF_REMQUOF_25},
 *    @llrref{LLRQ_LIBM_REMQUOF_REMQUOF_26},
 *    @llrref{LLRQ_LIBM_REMQUOF_REMQUOF_27}
 * 5. Toggle the bits @p sx in @p hx. @llrref{LLRQ_LIBM_REMQUOF_REMQUOF_01},
 *    @llrref{LLRQ_LIBM_REMQUOF_REMQUOF_02},
 *    @llrref{LLRQ_LIBM_REMQUOF_REMQUOF_03},
 *    @llrref{LLRQ_LIBM_REMQUOF_REMQUOF_04},
 *    @llrref{LLRQ_LIBM_REMQUOF_REMQUOF_05},
 *    @llrref{LLRQ_LIBM_REMQUOF_REMQUOF_06},
 *    @llrref{LLRQ_LIBM_REMQUOF_REMQUOF_07},
 *    @llrref{LLRQ_LIBM_REMQUOF_REMQUOF_08},
 *    @llrref{LLRQ_LIBM_REMQUOF_REMQUOF_09},
 *    @llrref{LLRQ_LIBM_REMQUOF_REMQUOF_10},
 *    @llrref{LLRQ_LIBM_REMQUOF_REMQUOF_11},
 *    @llrref{LLRQ_LIBM_REMQUOF_REMQUOF_12},
 *    @llrref{LLRQ_LIBM_REMQUOF_REMQUOF_13},
 *    @llrref{LLRQ_LIBM_REMQUOF_REMQUOF_14},
 *    @llrref{LLRQ_LIBM_REMQUOF_REMQUOF_15},
 *    @llrref{LLRQ_LIBM_REMQUOF_REMQUOF_16},
 *    @llrref{LLRQ_LIBM_REMQUOF_REMQUOF_17},
 *    @llrref{LLRQ_LIBM_REMQUOF_REMQUOF_18},
 *    @llrref{LLRQ_LIBM_REMQUOF_REMQUOF_19},
 *    @llrref{LLRQ_LIBM_REMQUOF_REMQUOF_20},
 *    @llrref{LLRQ_LIBM_REMQUOF_REMQUOF_21},
 *    @llrref{LLRQ_LIBM_REMQUOF_REMQUOF_22},
 *    @llrref{LLRQ_LIBM_REMQUOF_REMQUOF_23},
 *    @llrref{LLRQ_LIBM_REMQUOF_REMQUOF_24},
 *    @llrref{LLRQ_LIBM_REMQUOF_REMQUOF_25},
 *    @llrref{LLRQ_LIBM_REMQUOF_REMQUOF_26},
 *    @llrref{LLRQ_LIBM_REMQUOF_REMQUOF_27}
 * 6. Keep only the bits @p{0x7fffffff} of @p hy.
 *    @llrref{LLRQ_LIBM_REMQUOF_REMQUOF_01},
 *    @llrref{LLRQ_LIBM_REMQUOF_REMQUOF_02},
 *    @llrref{LLRQ_LIBM_REMQUOF_REMQUOF_03},
 *    @llrref{LLRQ_LIBM_REMQUOF_REMQUOF_04},
 *    @llrref{LLRQ_LIBM_REMQUOF_REMQUOF_05},
 *    @llrref{LLRQ_LIBM_REMQUOF_REMQUOF_06},
 *    @llrref{LLRQ_LIBM_REMQUOF_REMQUOF_07},
 *    @llrref{LLRQ_LIBM_REMQUOF_REMQUOF_08},
 *    @llrref{LLRQ_LIBM_REMQUOF_REMQUOF_09},
 *    @llrref{LLRQ_LIBM_REMQUOF_REMQUOF_10},
 *    @llrref{LLRQ_LIBM_REMQUOF_REMQUOF_11},
 *    @llrref{LLRQ_LIBM_REMQUOF_REMQUOF_12},
 *    @llrref{LLRQ_LIBM_REMQUOF_REMQUOF_13},
 *    @llrref{LLRQ_LIBM_REMQUOF_REMQUOF_14},
 *    @llrref{LLRQ_LIBM_REMQUOF_REMQUOF_15},
 *    @llrref{LLRQ_LIBM_REMQUOF_REMQUOF_16},
 *    @llrref{LLRQ_LIBM_REMQUOF_REMQUOF_17},
 *    @llrref{LLRQ_LIBM_REMQUOF_REMQUOF_18},
 *    @llrref{LLRQ_LIBM_REMQUOF_REMQUOF_19},
 *    @llrref{LLRQ_LIBM_REMQUOF_REMQUOF_20},
 *    @llrref{LLRQ_LIBM_REMQUOF_REMQUOF_21},
 *    @llrref{LLRQ_LIBM_REMQUOF_REMQUOF_22},
 *    @llrref{LLRQ_LIBM_REMQUOF_REMQUOF_23},
 *    @llrref{LLRQ_LIBM_REMQUOF_REMQUOF_24},
 *    @llrref{LLRQ_LIBM_REMQUOF_REMQUOF_25},
 *    @llrref{LLRQ_LIBM_REMQUOF_REMQUOF_26},
 *    @llrref{LLRQ_LIBM_REMQUOF_REMQUOF_27}
 * 7. If @p hy is equal to @p 0 or @p hx is greater than or equal to
 *    @p{0x7f800000} or @p hy is greater than @p{0x7f800000}:
 *    @llrref{LLRQ_LIBM_REMQUOF_REMQUOF_01}
 *    1. Return @p{(x * y) / (x * y)}.
 * 8. If @p hx is less than @p{hy}: @llrref{LLRQ_LIBM_REMQUOF_REMQUOF_02}
 *    1. Set @p q to @p 0.
 *    2. Go to the label @p{fixup}.
 * 9. Otherwise, if @p hx is equal to @p{hy}:
 *    @llrref{LLRQ_LIBM_REMQUOF_REMQUOF_03},
 *    @llrref{LLRQ_LIBM_REMQUOF_REMQUOF_25}
 *    1. If @p sxy is not equal to @p 0: @llrref{LLRQ_LIBM_REMQUOF_REMQUOF_03}
 *       1. Set @p{*quo} to @p -1.
 *    2. Otherwise: @llrref{LLRQ_LIBM_REMQUOF_REMQUOF_25}
 *       1. Set @p{*quo} to @p 1.
 *    3. Return @p{Zero[(uint32_t)sx >> 31]}.
 * 10. If @p hx is less than @p{0x00800000}:
 *     @llrref{LLRQ_LIBM_REMQUOF_REMQUOF_04}
 *     1. Set @p ix to @p -126. Set @p i to @p{((uint32_t)hx << 8)}; then while
 *        @p i is less than @p{0x80000000U}, repeat (after each pass: shift @p i
 *        left by @p 1 bits):
 *        1. Subtract @p 1 from @p ix.
 * 11. Otherwise: @llrref{LLRQ_LIBM_REMQUOF_REMQUOF_05}
 *     1. Set @p ix to @p{(hx >> 23) - 127}.
 * 12. If @p hy is less than @p{0x00800000}:
 *     @llrref{LLRQ_LIBM_REMQUOF_REMQUOF_06}
 *     1. Set @p iy to @p -126. Set @p i to @p{((uint32_t)hy << 8)}; then while
 *        @p i is less than @p{0x80000000U}, repeat (after each pass: shift @p i
 *        left by @p 1 bits):
 *        1. Subtract @p 1 from @p iy.
 * 13. Otherwise: @llrref{LLRQ_LIBM_REMQUOF_REMQUOF_07}
 *     1. Set @p iy to @p{(hy >> 23) - 127}.
 * 14. If @p ix is greater than or equal to @p -126:
 *     @llrref{LLRQ_LIBM_REMQUOF_REMQUOF_08}
 *     1. Set @p hx to @p{0x00800000 | (0x007fffff & hx)}.
 * 15. Otherwise: @llrref{LLRQ_LIBM_REMQUOF_REMQUOF_09}
 *     1. Set @p n to @p{-126 - ix}.
 *     2. Shift @p hx left by @p n bits.
 * 16. If @p iy is greater than or equal to @p -126:
 *     @llrref{LLRQ_LIBM_REMQUOF_REMQUOF_10}
 *     1. Set @p hy to @p{0x00800000 | (0x007fffff & hy)}.
 * 17. Otherwise: @llrref{LLRQ_LIBM_REMQUOF_REMQUOF_11}
 *     1. Set @p n to @p{-126 - iy}.
 *     2. Shift @p hy left by @p n bits.
 * 18. Set @p n to @p{ix - iy}. @llrref{LLRQ_LIBM_REMQUOF_REMQUOF_12}
 * 19. Set @p q to @p 0. @llrref{LLRQ_LIBM_REMQUOF_REMQUOF_12}
 * 20. While @p{n--} is true: @llrref{LLRQ_LIBM_REMQUOF_REMQUOF_12}
 *     1. Set @p hz to @p{hx - hy}.
 *     2. If @p hz is less than @p 0: @llrref{LLRQ_LIBM_REMQUOF_REMQUOF_13}
 *        1. Set @p hx to @p{hx << 1}.
 *     3. Otherwise: @llrref{LLRQ_LIBM_REMQUOF_REMQUOF_14}
 *        1. Set @p hx to @p{hz << 1}.
 *        2. Increment @p q.
 *     4. Shift @p q left by @p 1 bits.
 * 21. Set @p hz to @p{hx - hy}. @llrref{LLRQ_LIBM_REMQUOF_REMQUOF_15}
 * 22. If @p hz is greater than or equal to @p 0:
 *     @llrref{LLRQ_LIBM_REMQUOF_REMQUOF_16}
 *     1. Set @p hx to @p hz.
 *     2. Increment @p q.
 * 23. If @p hx is equal to @p 0: @llrref{LLRQ_LIBM_REMQUOF_REMQUOF_17},
 *     @llrref{LLRQ_LIBM_REMQUOF_REMQUOF_26}
 *     1. Keep only the bits @p{0x7fffffff} of @p q.
 *     2. If @p sxy is not equal to @p 0: @llrref{LLRQ_LIBM_REMQUOF_REMQUOF_17}
 *        1. Set @p{*quo} to @p{-q}.
 *     3. Otherwise: @llrref{LLRQ_LIBM_REMQUOF_REMQUOF_26}
 *        1. Set @p{*quo} to @p q.
 *     4. Return @p{Zero[(uint32_t)sx >> 31]}.
 * 24. While @p hx is less than @p{0x00800000}:
 *     @llrref{LLRQ_LIBM_REMQUOF_REMQUOF_18}
 *     1. Shift @p hx left by @p 1 bits.
 *     2. Subtract @p 1 from @p iy.
 * 25. If @p iy is greater than or equal to @p -126:
 *     @llrref{LLRQ_LIBM_REMQUOF_REMQUOF_19}
 *     1. Set @p hx to @p{((hx - 0x00800000) | ((iy + 127) << 23))}.
 * 26. Otherwise: @llrref{LLRQ_LIBM_REMQUOF_REMQUOF_20}
 *     1. Set @p n to @p{-126 - iy}.
 *     2. Shift @p hx right by @p n bits.
 * 27. Label @p{fixup}: @llrref{LLRQ_LIBM_REMQUOF_REMQUOF_21}
 * 28. Use the macro @p SET_FLOAT_WORD() with the arguments @p x and @p hx.
 *     @llrref{LLRQ_LIBM_REMQUOF_REMQUOF_21}
 * 29. Call @p fabsf() with the argument @p y, and store the result in @p y.
 *     @llrref{LLRQ_LIBM_REMQUOF_REMQUOF_21}
 * 30. If @p y is less than @p{0x1p-125f}: @llrref{LLRQ_LIBM_REMQUOF_REMQUOF_22}
 *     1. If @p{x + x} is greater than @p y or (@p{x + x} is equal to @p y and
 *        @p{q & 1} is not equal to @p 0):
 *        1. Increment @p q.
 *        2. Subtract @p y from @p x.
 * 31. Otherwise, if @p x is greater than @p{0.5f * y} or (@p x is equal to
 *     @p{0.5f * y} and @p{q & 1} is not equal to @p 0):
 *     @llrref{LLRQ_LIBM_REMQUOF_REMQUOF_23}
 *     1. Increment @p q.
 *     2. Subtract @p y from @p x.
 * 32. Use the macro @p GET_FLOAT_WORD() with the arguments @p hx and @p x.
 *     @llrref{LLRQ_LIBM_REMQUOF_REMQUOF_24},
 *     @llrref{LLRQ_LIBM_REMQUOF_REMQUOF_27}
 * 33. Use the macro @p SET_FLOAT_WORD() with the arguments @p x and @p{hx ^
 *     sx}. @llrref{LLRQ_LIBM_REMQUOF_REMQUOF_24},
 *     @llrref{LLRQ_LIBM_REMQUOF_REMQUOF_27}
 * 34. Keep only the bits @p{0x7fffffff} of @p q.
 *     @llrref{LLRQ_LIBM_REMQUOF_REMQUOF_24},
 *     @llrref{LLRQ_LIBM_REMQUOF_REMQUOF_27}
 * 35. If @p sxy is not equal to @p 0: @llrref{LLRQ_LIBM_REMQUOF_REMQUOF_24}
 *     1. Set @p{*quo} to @p{-q}.
 * 36. Otherwise: @llrref{LLRQ_LIBM_REMQUOF_REMQUOF_27}
 *     1. Set @p{*quo} to @p q.
 * 37. Return @p x. @llrref{LLRQ_LIBM_REMQUOF_REMQUOF_24},
 *     @llrref{LLRQ_LIBM_REMQUOF_REMQUOF_27}
 *
 * @calls
 * - fabsf()
 */
float
remquof(float x, float y, int *quo)
{
	int32_t hx, hy, hz, ix, iy, n, sx;
	uint32_t i,q,sxy;

	GET_FLOAT_WORD(hx,x);
	GET_FLOAT_WORD(hy,y);
	sxy = (hx ^ hy) & 0x80000000;
	sx = hx & 0x80000000;		/* sign of x */
	hx ^= sx;		/* |x| */
	hy &= 0x7fffffff;	/* |y| */

    /* purge off exception values */
	/* y=0,NaN;or x not finite */
	if(hy == 0 || hx >= 0x7f800000 || hy > 0x7f800000) {
	    return (x * y) / (x * y);
	}
	if(hx < hy) {
	    q = 0;
	    goto fixup;	/* |x|<|y| return x or x-y */
	} else if(hx == hy) {
	    if (sxy != 0) {
		*quo = -1;
	    } else {
		*quo = 1;
	    }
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
	    hx <<= n;
	}
	if(iy >= -126) {
	    hy = 0x00800000 | (0x007fffff & hy);
	} else {		/* subnormal y, shift y to normal */
	    n = -126 - iy;
	    hy <<= n;
	}

    /* fix point fmod */
	n = ix - iy;
	q = 0;
	while(n--) {
	    hz = hx - hy;
	    if(hz < 0) {
		hx = hx << 1;
	    } else {hx = hz << 1; q++;}
	    q <<= 1;
	}
	hz = hx - hy;
	if(hz >= 0) {hx = hz;q++;}

    /* convert back to floating value and restore the sign */
	if(hx == 0) {				/* return sign(x)*0 */
	    q &= 0x7fffffff;
	    if (sxy != 0) {
		*quo = -q;
	    } else {
		*quo = q;
	    }
	    return Zero[(uint32_t)sx >> 31];
	}
	while(hx < 0x00800000) {		/* normalize x */
	    hx <<= 1;
	    iy -= 1;
	}
	if(iy >= -126) {		/* normalize output */
	    hx = ((hx - 0x00800000) | ((iy + 127) << 23));
	} else {		/* subnormal output */
	    n = -126 - iy;
	    hx >>= n;
	}
fixup:
	SET_FLOAT_WORD(x,hx);
	y = fabsf(y);
	if (y < 0x1p-125f) {
	    if (x + x > y || (x + x == y && (q & 1))) {
		q++;
		x -= y;
	    }
	} else if (x > 0.5f * y || (x == 0.5f * y && (q & 1))) {
	    q++;
	    x -= y;
	}
	GET_FLOAT_WORD(hx,x);
	SET_FLOAT_WORD(x,hx ^ sx);
	q &= 0x7fffffff;
	if (sxy != 0) {
	    *quo = -q;
	} else {
	    *quo = q;
	}
	return x;
}
