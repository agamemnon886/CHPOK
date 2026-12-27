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
 * lib/msun/src/s_remquo.c (main, 2813ca7d2514): the NaN of an invalid argument
 * is (x*y)/(x*y), as __ieee754_fmod() makes it, instead of nan_mix_op(); the
 * exponent of a subnormal argument is counted as __ieee754_fmod() counts it,
 * instead of with subnormal_ilogb() of FreeBSD's math_private.h; the high word
 * is shifted as an unsigned number for a subnormal result (shifting a 1 into
 * the sign bit of an int is undefined); uint32_t replaces u_int32_t; the file
 * and the function have Doxygen headers, with their requirements.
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
 * remquo() of libm (FreeBSD msun, from fdlibm of Sun Microsystems).
 */

#include <math.h>
#include "math_private.h"

static const double Zero[] = {0.0, -0.0,};

/**
 * @funcname remquo
 *
 * @description
 * Computes the remainder of x/y as remainder() does, x minus y times the
 * integer nearest to x/y, and stores the low 31 bits of the magnitude of that
 * integer, with the sign of x/y, at quo (C standard): it divides the fractions
 * of x and y by shifts and subtractions, as @p{__ieee754_fmod()} does, counting
 * the bits of the quotient, then rounds the quotient to the nearest integer.
 *
 * @params
 * @table
 * @row{x, double, [in] The dividend.}
 * @row{y, double, [in] The divisor.}
 * @row{quo, int *, [out] Where the low 31 bits of the quotient are stored, with
 *   the sign of x/y.}
 * @endtable
 *
 * @return The remainder of x divided by y, or a NaN.
 *
 * @globals
 * @table
 * @row{Zero, const double[2], 0 and -0, chosen by the sign of x}
 * @endtable
 *
 * @locals
 * @table
 * @row{hx, int32_t, The high word of x without its sign bit, then the fraction
 *   of x, then of the remainder}
 * @row{hy, int32_t, The high word of y without its sign bit, then the fraction
 *   of y}
 * @row{hz, int32_t, The difference of the fractions}
 * @row{ix, int32_t, The exponent of x}
 * @row{iy, int32_t, The exponent of y, then of the remainder}
 * @row{n, int32_t, A count of bits}
 * @row{sx, int32_t, The sign bit of x}
 * @row{i, uint32_t, The bits shifted to find the exponent of a subnormal
 *   argument}
 * @row{lx, uint32_t, The low word of x, then of its fraction and of the
 *   remainder}
 * @row{ly, uint32_t, The low word of y, then of its fraction}
 * @row{lz, uint32_t, The low word of the difference of the fractions}
 * @row{q, uint32_t, The bits of the quotient}
 * @row{sxy, uint32_t, The sign bit of the quotient}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBM_REMQUO_REMQUO_01}: If @p x is finite and not zero and @p y
 *   is finite and not zero, @p remquo() shall return @p x minus n times @p y,
 *   exactly, with n the integer nearest to the quotient of @p x by @p y
 *   (halfway cases to the even integer), as 0 with the sign of @p x if it is
 *   zero, and store at @p quo the magnitude of n modulo 2 raised to the power
 *   31, negated if @p x and @p y have different signs.
 *   @traced_from{SRQ_LIBM_REM_003}
 *   @traces_to{LLRQ_LIBM_REMQUO_REMQUO_02, LLRQ_LIBM_REMQUO_REMQUO_03,
 *     LLRQ_LIBM_REMQUO_REMQUO_04, LLRQ_LIBM_REMQUO_REMQUO_05,
 *     LLRQ_LIBM_REMQUO_REMQUO_06, LLRQ_LIBM_REMQUO_REMQUO_07,
 *     LLRQ_LIBM_REMQUO_REMQUO_08, LLRQ_LIBM_REMQUO_REMQUO_09,
 *     LLRQ_LIBM_REMQUO_REMQUO_10, LLRQ_LIBM_REMQUO_REMQUO_11,
 *     LLRQ_LIBM_REMQUO_REMQUO_12, LLRQ_LIBM_REMQUO_REMQUO_13,
 *     LLRQ_LIBM_REMQUO_REMQUO_14, LLRQ_LIBM_REMQUO_REMQUO_15,
 *     LLRQ_LIBM_REMQUO_REMQUO_16, LLRQ_LIBM_REMQUO_REMQUO_17,
 *     LLRQ_LIBM_REMQUO_REMQUO_18, LLRQ_LIBM_REMQUO_REMQUO_19,
 *     LLRQ_LIBM_REMQUO_REMQUO_20, LLRQ_LIBM_REMQUO_REMQUO_21,
 *     LLRQ_LIBM_REMQUO_REMQUO_22, LLRQ_LIBM_REMQUO_REMQUO_23,
 *     LLRQ_LIBM_REMQUO_REMQUO_24, LLRQ_LIBM_REMQUO_REMQUO_25,
 *     LLRQ_LIBM_REMQUO_REMQUO_26, LLRQ_LIBM_REMQUO_REMQUO_27,
 *     LLRQ_LIBM_REMQUO_REMQUO_28, LLRQ_LIBM_REMQUO_REMQUO_29,
 *     LLRQ_LIBM_REMQUO_REMQUO_30, LLRQ_LIBM_REMQUO_REMQUO_31,
 *     LLRQ_LIBM_REMQUO_REMQUO_32, LLRQ_LIBM_REMQUO_REMQUO_33,
 *     LLRQ_LIBM_REMQUO_REMQUO_34, LLRQ_LIBM_REMQUO_REMQUO_35}
 * - @hlrid{HLRQ_LIBM_REMQUO_REMQUO_02}: If @p x is +0 or -0 and @p y is neither
 *   zero nor a NaN, @p remquo() shall return @p x and store 0 at @p quo.
 *   @traced_from{SRQ_LIBM_REM_003}
 *   @traces_to{LLRQ_LIBM_REMQUO_REMQUO_02, LLRQ_LIBM_REMQUO_REMQUO_29,
 *     LLRQ_LIBM_REMQUO_REMQUO_30, LLRQ_LIBM_REMQUO_REMQUO_31,
 *     LLRQ_LIBM_REMQUO_REMQUO_32, LLRQ_LIBM_REMQUO_REMQUO_35}
 * - @hlrid{HLRQ_LIBM_REMQUO_REMQUO_03}: If @p x is finite and @p y is an
 *   infinity, @p remquo() shall return @p x and store 0 at @p quo.
 *   @traced_from{SRQ_LIBM_REM_003}
 *   @traces_to{LLRQ_LIBM_REMQUO_REMQUO_02, LLRQ_LIBM_REMQUO_REMQUO_29,
 *     LLRQ_LIBM_REMQUO_REMQUO_31, LLRQ_LIBM_REMQUO_REMQUO_32,
 *     LLRQ_LIBM_REMQUO_REMQUO_35}
 * - @hlrid{HLRQ_LIBM_REMQUO_REMQUO_04}: If @p x is an infinity or @p y is +0 or
 *   -0, and neither is a NaN, @p remquo() shall return a NaN, raise
 *   @p{FE_INVALID} and leave the integer at @p quo as it was.
 *   @traced_from{SRQ_LIBM_REM_003}
 *   @traces_to{LLRQ_LIBM_REMQUO_REMQUO_01}
 * - @hlrid{HLRQ_LIBM_REMQUO_REMQUO_05}: If @p x or @p y is a NaN, @p remquo()
 *   shall return a NaN and leave the integer at @p quo as it was.
 *   @traced_from{SRQ_LIBM_REM_003}
 *   @traces_to{LLRQ_LIBM_REMQUO_REMQUO_01}
 *
 * @llr
 * - @llrid{LLRQ_LIBM_REMQUO_REMQUO_01}: If @p hy and @p ly, the high word of
 *   @p y without its sign bit and its low word, are 0, or @p hx, the high word
 *   of @p x without its sign bit, is at least @p{0x7ff00000}, or
 *   @p{(hy | ((ly | -ly) >> 31))} is greater than @p{0x7ff00000} (@p y is zero,
 *   @p x is not finite or @p y is a NaN), @p remquo() shall return @p{(x * y) /
 *   (x * y)} without writing at @p quo.
 *   @traced_from{HLRQ_LIBM_REMQUO_REMQUO_04, HLRQ_LIBM_REMQUO_REMQUO_05}
 * - @llrid{LLRQ_LIBM_REMQUO_REMQUO_02}: If @p y is neither zero nor a NaN and
 *   @p x is finite and @p hx is less than @p hy, or equal to it with @p lx, the
 *   low word of @p x, less than @p ly (the magnitude of @p x is less than that
 *   of @p y), @p remquo() shall set @p q to 0 and go to the label @p fixup.
 *   @traced_from{HLRQ_LIBM_REMQUO_REMQUO_01, HLRQ_LIBM_REMQUO_REMQUO_02,
 *     HLRQ_LIBM_REMQUO_REMQUO_03}
 * - @llrid{LLRQ_LIBM_REMQUO_REMQUO_03}: If @p y is neither zero nor a NaN and
 *   @p x is finite and @p hx is equal to @p hy and @p lx to @p ly (the
 *   magnitudes are equal), and @p sxy, the sign bit of the bits of @p x
 *   exclusive-or those of @p y, is not 0, @p remquo() shall store at @p quo -1,
 *   and return @p{Zero[(uint32_t)sx >> 31]}, 0 with the sign of @p x.
 *   @traced_from{HLRQ_LIBM_REMQUO_REMQUO_01}
 * - @llrid{LLRQ_LIBM_REMQUO_REMQUO_04}: If the magnitude of @p x is greater
 *   than that of @p y, @p x being finite and @p y neither zero nor a NaN and
 *   @p hx is 0, @p remquo() shall set @p ix to -1043 minus the number of shifts
 *   left by 1 bit that @p lx needs to set its bit 31.
 *   @traced_from{HLRQ_LIBM_REMQUO_REMQUO_01}
 * - @llrid{LLRQ_LIBM_REMQUO_REMQUO_05}: If the magnitude of @p x is greater
 *   than that of @p y, @p x being finite and @p y neither zero nor a NaN and
 *   @p hx is not 0 and less than @p{0x00100000}, @p remquo() shall set @p ix to
 *   -1022 minus the number of shifts left by 1 bit that @p{(uint32_t)hx << 11}
 *   needs to set its bit 31.
 *   @traced_from{HLRQ_LIBM_REMQUO_REMQUO_01}
 * - @llrid{LLRQ_LIBM_REMQUO_REMQUO_06}: If the magnitude of @p x is greater
 *   than that of @p y, @p x being finite and @p y neither zero nor a NaN and
 *   @p hx is at least @p{0x00100000}, @p remquo() shall set @p ix to
 *   @p{(hx >> 20) - 1023}.
 *   @traced_from{HLRQ_LIBM_REMQUO_REMQUO_01}
 * - @llrid{LLRQ_LIBM_REMQUO_REMQUO_07}: If the magnitude of @p x is greater
 *   than that of @p y, @p x being finite and @p y neither zero nor a NaN and
 *   @p hy is 0, @p remquo() shall set @p iy to -1043 minus the number of shifts
 *   left by 1 bit that @p ly needs to set its bit 31.
 *   @traced_from{HLRQ_LIBM_REMQUO_REMQUO_01}
 * - @llrid{LLRQ_LIBM_REMQUO_REMQUO_08}: If the magnitude of @p x is greater
 *   than that of @p y, @p x being finite and @p y neither zero nor a NaN and
 *   @p hy is not 0 and less than @p{0x00100000}, @p remquo() shall set @p iy to
 *   -1022 minus the number of shifts left by 1 bit that @p{(uint32_t)hy << 11}
 *   needs to set its bit 31.
 *   @traced_from{HLRQ_LIBM_REMQUO_REMQUO_01}
 * - @llrid{LLRQ_LIBM_REMQUO_REMQUO_09}: If the magnitude of @p x is greater
 *   than that of @p y, @p x being finite and @p y neither zero nor a NaN and
 *   @p hy is at least @p{0x00100000}, @p remquo() shall set @p iy to
 *   @p{(hy >> 20) - 1023}.
 *   @traced_from{HLRQ_LIBM_REMQUO_REMQUO_01}
 * - @llrid{LLRQ_LIBM_REMQUO_REMQUO_10}: If the magnitude of @p x is greater
 *   than that of @p y, @p x being finite and @p y neither zero nor a NaN and
 *   @p ix is at least -1022, @p remquo() shall set @p hx to
 *   @p{0x00100000 | (0x000fffff & hx)}.
 *   @traced_from{HLRQ_LIBM_REMQUO_REMQUO_01}
 * - @llrid{LLRQ_LIBM_REMQUO_REMQUO_11}: If the magnitude of @p x is greater
 *   than that of @p y, @p x being finite and @p y neither zero nor a NaN and
 *   @p n, @p{-1022 - ix}, is at least 1 and not greater than 31, @p remquo()
 *   shall set @p hx to @p{(hx << n) | (lx >> (32 - n))} and shift @p lx left by
 *   @p n bits.
 *   @traced_from{HLRQ_LIBM_REMQUO_REMQUO_01}
 * - @llrid{LLRQ_LIBM_REMQUO_REMQUO_12}: If the magnitude of @p x is greater
 *   than that of @p y, @p x being finite and @p y neither zero nor a NaN and
 *   @p n, @p{-1022 - ix}, is greater than 31, @p remquo() shall set @p hx to
 *   @p{lx << (n - 32)} and @p lx to 0.
 *   @traced_from{HLRQ_LIBM_REMQUO_REMQUO_01}
 * - @llrid{LLRQ_LIBM_REMQUO_REMQUO_13}: If the magnitude of @p x is greater
 *   than that of @p y, @p x being finite and @p y neither zero nor a NaN and
 *   @p iy is at least -1022, @p remquo() shall set @p hy to
 *   @p{0x00100000 | (0x000fffff & hy)}.
 *   @traced_from{HLRQ_LIBM_REMQUO_REMQUO_01}
 * - @llrid{LLRQ_LIBM_REMQUO_REMQUO_14}: If the magnitude of @p x is greater
 *   than that of @p y, @p x being finite and @p y neither zero nor a NaN and
 *   @p n, @p{-1022 - iy}, is at least 1 and not greater than 31, @p remquo()
 *   shall set @p hy to @p{(hy << n) | (ly >> (32 - n))} and shift @p ly left by
 *   @p n bits.
 *   @traced_from{HLRQ_LIBM_REMQUO_REMQUO_01}
 * - @llrid{LLRQ_LIBM_REMQUO_REMQUO_15}: If the magnitude of @p x is greater
 *   than that of @p y, @p x being finite and @p y neither zero nor a NaN and
 *   @p n, @p{-1022 - iy}, is greater than 31, @p remquo() shall set @p hy to
 *   @p{ly << (n - 32)} and @p ly to 0.
 *   @traced_from{HLRQ_LIBM_REMQUO_REMQUO_01}
 * - @llrid{LLRQ_LIBM_REMQUO_REMQUO_16}: If the magnitude of @p x is greater
 *   than that of @p y, @p x being finite and @p y neither zero nor a NaN,
 *   @p remquo() shall set @p q to 0 and run a loop @p{ix - iy} times, each pass
 *   setting @p hz to @p{hx - hy} and @p lz to @p{lx - ly} first and shifting
 *   @p q left by 1 bit last.
 *   @traced_from{HLRQ_LIBM_REMQUO_REMQUO_01}
 * - @llrid{LLRQ_LIBM_REMQUO_REMQUO_17}: If and only if, in a pass of the loop
 *   of LLR 16, @p lx is less than @p ly, @p remquo() shall subtract 1 from
 *   @p hz.
 *   @traced_from{HLRQ_LIBM_REMQUO_REMQUO_01}
 * - @llrid{LLRQ_LIBM_REMQUO_REMQUO_18}: If, in a pass of the loop of LLR 16,
 *   @p hz is less than 0, @p remquo() shall set @p hx to @p{hx + hx + (lx >>
 *   31)} and @p lx to @p{lx + lx}.
 *   @traced_from{HLRQ_LIBM_REMQUO_REMQUO_01}
 * - @llrid{LLRQ_LIBM_REMQUO_REMQUO_19}: If, in a pass of the loop of LLR 16,
 *   @p hz is not less than 0, @p remquo() shall set @p hx to @p{hz + hz +
 *   (lz >> 31)} and @p lx to @p{lz + lz} and add 1 to @p q.
 *   @traced_from{HLRQ_LIBM_REMQUO_REMQUO_01}
 * - @llrid{LLRQ_LIBM_REMQUO_REMQUO_20}: If the loop of LLR 16 ends, @p remquo()
 *   shall set @p hz to @p{hx - hy} and @p lz to @p{lx - ly}.
 *   @traced_from{HLRQ_LIBM_REMQUO_REMQUO_01}
 * - @llrid{LLRQ_LIBM_REMQUO_REMQUO_21}: If and only if the loop of LLR 16 ends
 *   and @p lx is then less than @p ly, @p remquo() shall subtract 1 from @p hz.
 *   @traced_from{HLRQ_LIBM_REMQUO_REMQUO_01}
 * - @llrid{LLRQ_LIBM_REMQUO_REMQUO_22}: If and only if the loop of LLR 16 ends
 *   and @p hz is then not less than 0, @p remquo() shall set @p hx to @p hz and
 *   @p lx to @p lz and add 1 to @p q.
 *   @traced_from{HLRQ_LIBM_REMQUO_REMQUO_01}
 * - @llrid{LLRQ_LIBM_REMQUO_REMQUO_23}: If the loop of LLR 16 ends and @p hx
 *   and @p lx are then 0, and @p sxy, the sign bit of the bits of @p x
 *   exclusive-or those of @p y, is not 0, @p remquo() shall keep only the bits
 *   @p{0x7fffffff} of @p q, store at @p quo @p{-q} converted to @p{int}, and
 *   return @p{Zero[(uint32_t)sx >> 31]}, 0 with the sign of @p x.
 *   @traced_from{HLRQ_LIBM_REMQUO_REMQUO_01}
 * - @llrid{LLRQ_LIBM_REMQUO_REMQUO_24}: If the loop of LLR 16 ends and @p hx or
 *   @p lx is then not 0, @p remquo() shall, while @p hx is less than
 *   @p{0x00100000}, set @p hx to @p{hx + hx + (lx >> 31)}, @p lx to @p{lx + lx}
 *   and subtract 1 from @p iy.
 *   @traced_from{HLRQ_LIBM_REMQUO_REMQUO_01}
 * - @llrid{LLRQ_LIBM_REMQUO_REMQUO_25}: If the loop of LLR 16 ends, @p hx or
 *   @p lx is not 0 and @p iy is then at least -1022, @p remquo() shall set
 *   @p hx to @p{((hx - 0x00100000) | ((iy + 1023) << 20))}.
 *   @traced_from{HLRQ_LIBM_REMQUO_REMQUO_01}
 * - @llrid{LLRQ_LIBM_REMQUO_REMQUO_26}: If the loop of LLR 16 ends, @p hx or
 *   @p lx is not 0 and @p n, @p{-1022 - iy}, is at least 1 and not greater than
 *   20, @p remquo() shall set @p lx to @p{(lx >> n) | ((uint32_t)hx << (32 -
 *   n))} and shift @p hx right by @p n bits.
 *   @traced_from{HLRQ_LIBM_REMQUO_REMQUO_01}
 * - @llrid{LLRQ_LIBM_REMQUO_REMQUO_27}: If the loop of LLR 16 ends, @p hx or
 *   @p lx is not 0 and @p n, @p{-1022 - iy}, is greater than 20 and not greater
 *   than 31, @p remquo() shall set @p lx to @p{((uint32_t)hx << (32 - n)) |
 *   (lx >> n)} and @p hx to 0.
 *   @traced_from{HLRQ_LIBM_REMQUO_REMQUO_01}
 * - @llrid{LLRQ_LIBM_REMQUO_REMQUO_28}: If the loop of LLR 16 ends, @p hx or
 *   @p lx is not 0 and @p n, @p{-1022 - iy}, is greater than 31, @p remquo()
 *   shall set @p lx to @p{hx >> (n - 32)} and @p hx to 0.
 *   @traced_from{HLRQ_LIBM_REMQUO_REMQUO_01}
 * - @llrid{LLRQ_LIBM_REMQUO_REMQUO_29}: At the label @p fixup, reached as LLR 2
 *   says or after LLR 24, @p remquo() shall set @p x to the number whose high
 *   word is @p hx and whose low word is @p lx, and @p y to the result of
 *   @p fabs() called once with @p y.
 *   @traced_from{HLRQ_LIBM_REMQUO_REMQUO_01, HLRQ_LIBM_REMQUO_REMQUO_02,
 *     HLRQ_LIBM_REMQUO_REMQUO_03}
 * - @llrid{LLRQ_LIBM_REMQUO_REMQUO_30}: If and only if, at the label @p fixup,
 *   @p y is less than @p{0x1p-1021} and @p{x + x} is greater than @p y, or
 *   equal to @p y with @p{q & 1} not 0, @p remquo() shall add 1 to @p q and
 *   subtract @p y from @p x.
 *   @traced_from{HLRQ_LIBM_REMQUO_REMQUO_01, HLRQ_LIBM_REMQUO_REMQUO_02}
 * - @llrid{LLRQ_LIBM_REMQUO_REMQUO_31}: If and only if, at the label @p fixup,
 *   @p y is at least @p{0x1p-1021} and @p x is greater than @p{0.5 * y}, or
 *   equal to @p{0.5 * y} with @p{q & 1} not 0, @p remquo() shall add 1 to @p q
 *   and subtract @p y from @p x.
 *   @traced_from{HLRQ_LIBM_REMQUO_REMQUO_01, HLRQ_LIBM_REMQUO_REMQUO_02,
 *     HLRQ_LIBM_REMQUO_REMQUO_03}
 * - @llrid{LLRQ_LIBM_REMQUO_REMQUO_32}: After the label @p fixup, if @p sxy,
 *   the sign bit of the bits of @p x exclusive-or those of @p y, is not 0,
 *   @p remquo() shall toggle the bits @p sx, the sign bit of @p x as it was
 *   passed, in the high word of @p x, keep only the bits @p{0x7fffffff} of
 *   @p q, store at @p quo @p{-q} converted to @p{int}, and return @p x.
 *   @traced_from{HLRQ_LIBM_REMQUO_REMQUO_01, HLRQ_LIBM_REMQUO_REMQUO_02,
 *     HLRQ_LIBM_REMQUO_REMQUO_03}
 * - @llrid{LLRQ_LIBM_REMQUO_REMQUO_33}: If @p y is neither zero nor a NaN and
 *   @p x is finite and @p hx is equal to @p hy and @p lx to @p ly (the
 *   magnitudes are equal), and @p sxy, the sign bit of the bits of @p x
 *   exclusive-or those of @p y, is 0, @p remquo() shall store at @p quo 1, and
 *   return @p{Zero[(uint32_t)sx >> 31]}, 0 with the sign of @p x.
 *   @traced_from{HLRQ_LIBM_REMQUO_REMQUO_01}
 * - @llrid{LLRQ_LIBM_REMQUO_REMQUO_34}: If the loop of LLR 16 ends and @p hx
 *   and @p lx are then 0, and @p sxy, the sign bit of the bits of @p x
 *   exclusive-or those of @p y, is 0, @p remquo() shall keep only the bits
 *   @p{0x7fffffff} of @p q, store at @p quo @p q, and return
 *   @p{Zero[(uint32_t)sx >> 31]}, 0 with the sign of @p x.
 *   @traced_from{HLRQ_LIBM_REMQUO_REMQUO_01}
 * - @llrid{LLRQ_LIBM_REMQUO_REMQUO_35}: After the label @p fixup, if @p sxy,
 *   the sign bit of the bits of @p x exclusive-or those of @p y, is 0,
 *   @p remquo() shall toggle the bits @p sx, the sign bit of @p x as it was
 *   passed, in the high word of @p x, keep only the bits @p{0x7fffffff} of
 *   @p q, store at @p quo @p q, and return @p x.
 *   @traced_from{HLRQ_LIBM_REMQUO_REMQUO_01, HLRQ_LIBM_REMQUO_REMQUO_02,
 *     HLRQ_LIBM_REMQUO_REMQUO_03}
 *
 * @design
 * 1. Use the macro @p EXTRACT_WORDS() with the arguments @p hx, @p lx and @p x.
 *    @llrref{LLRQ_LIBM_REMQUO_REMQUO_01}, @llrref{LLRQ_LIBM_REMQUO_REMQUO_02},
 *    @llrref{LLRQ_LIBM_REMQUO_REMQUO_03}, @llrref{LLRQ_LIBM_REMQUO_REMQUO_04},
 *    @llrref{LLRQ_LIBM_REMQUO_REMQUO_05}, @llrref{LLRQ_LIBM_REMQUO_REMQUO_06},
 *    @llrref{LLRQ_LIBM_REMQUO_REMQUO_07}, @llrref{LLRQ_LIBM_REMQUO_REMQUO_08},
 *    @llrref{LLRQ_LIBM_REMQUO_REMQUO_09}, @llrref{LLRQ_LIBM_REMQUO_REMQUO_10},
 *    @llrref{LLRQ_LIBM_REMQUO_REMQUO_11}, @llrref{LLRQ_LIBM_REMQUO_REMQUO_12},
 *    @llrref{LLRQ_LIBM_REMQUO_REMQUO_13}, @llrref{LLRQ_LIBM_REMQUO_REMQUO_14},
 *    @llrref{LLRQ_LIBM_REMQUO_REMQUO_15}, @llrref{LLRQ_LIBM_REMQUO_REMQUO_16},
 *    @llrref{LLRQ_LIBM_REMQUO_REMQUO_17}, @llrref{LLRQ_LIBM_REMQUO_REMQUO_18},
 *    @llrref{LLRQ_LIBM_REMQUO_REMQUO_19}, @llrref{LLRQ_LIBM_REMQUO_REMQUO_20},
 *    @llrref{LLRQ_LIBM_REMQUO_REMQUO_21}, @llrref{LLRQ_LIBM_REMQUO_REMQUO_22},
 *    @llrref{LLRQ_LIBM_REMQUO_REMQUO_23}, @llrref{LLRQ_LIBM_REMQUO_REMQUO_24},
 *    @llrref{LLRQ_LIBM_REMQUO_REMQUO_25}, @llrref{LLRQ_LIBM_REMQUO_REMQUO_26},
 *    @llrref{LLRQ_LIBM_REMQUO_REMQUO_27}, @llrref{LLRQ_LIBM_REMQUO_REMQUO_28},
 *    @llrref{LLRQ_LIBM_REMQUO_REMQUO_29}, @llrref{LLRQ_LIBM_REMQUO_REMQUO_30},
 *    @llrref{LLRQ_LIBM_REMQUO_REMQUO_31}, @llrref{LLRQ_LIBM_REMQUO_REMQUO_32},
 *    @llrref{LLRQ_LIBM_REMQUO_REMQUO_33}, @llrref{LLRQ_LIBM_REMQUO_REMQUO_34},
 *    @llrref{LLRQ_LIBM_REMQUO_REMQUO_35}
 * 2. Use the macro @p EXTRACT_WORDS() with the arguments @p hy, @p ly and @p y.
 *    @llrref{LLRQ_LIBM_REMQUO_REMQUO_01}, @llrref{LLRQ_LIBM_REMQUO_REMQUO_02},
 *    @llrref{LLRQ_LIBM_REMQUO_REMQUO_03}, @llrref{LLRQ_LIBM_REMQUO_REMQUO_04},
 *    @llrref{LLRQ_LIBM_REMQUO_REMQUO_05}, @llrref{LLRQ_LIBM_REMQUO_REMQUO_06},
 *    @llrref{LLRQ_LIBM_REMQUO_REMQUO_07}, @llrref{LLRQ_LIBM_REMQUO_REMQUO_08},
 *    @llrref{LLRQ_LIBM_REMQUO_REMQUO_09}, @llrref{LLRQ_LIBM_REMQUO_REMQUO_10},
 *    @llrref{LLRQ_LIBM_REMQUO_REMQUO_11}, @llrref{LLRQ_LIBM_REMQUO_REMQUO_12},
 *    @llrref{LLRQ_LIBM_REMQUO_REMQUO_13}, @llrref{LLRQ_LIBM_REMQUO_REMQUO_14},
 *    @llrref{LLRQ_LIBM_REMQUO_REMQUO_15}, @llrref{LLRQ_LIBM_REMQUO_REMQUO_16},
 *    @llrref{LLRQ_LIBM_REMQUO_REMQUO_17}, @llrref{LLRQ_LIBM_REMQUO_REMQUO_18},
 *    @llrref{LLRQ_LIBM_REMQUO_REMQUO_19}, @llrref{LLRQ_LIBM_REMQUO_REMQUO_20},
 *    @llrref{LLRQ_LIBM_REMQUO_REMQUO_21}, @llrref{LLRQ_LIBM_REMQUO_REMQUO_22},
 *    @llrref{LLRQ_LIBM_REMQUO_REMQUO_23}, @llrref{LLRQ_LIBM_REMQUO_REMQUO_24},
 *    @llrref{LLRQ_LIBM_REMQUO_REMQUO_25}, @llrref{LLRQ_LIBM_REMQUO_REMQUO_26},
 *    @llrref{LLRQ_LIBM_REMQUO_REMQUO_27}, @llrref{LLRQ_LIBM_REMQUO_REMQUO_28},
 *    @llrref{LLRQ_LIBM_REMQUO_REMQUO_29}, @llrref{LLRQ_LIBM_REMQUO_REMQUO_30},
 *    @llrref{LLRQ_LIBM_REMQUO_REMQUO_31}, @llrref{LLRQ_LIBM_REMQUO_REMQUO_32},
 *    @llrref{LLRQ_LIBM_REMQUO_REMQUO_33}, @llrref{LLRQ_LIBM_REMQUO_REMQUO_34},
 *    @llrref{LLRQ_LIBM_REMQUO_REMQUO_35}
 * 3. Set @p sxy to @p{(hx ^ hy) & 0x80000000}.
 *    @llrref{LLRQ_LIBM_REMQUO_REMQUO_01}, @llrref{LLRQ_LIBM_REMQUO_REMQUO_02},
 *    @llrref{LLRQ_LIBM_REMQUO_REMQUO_03}, @llrref{LLRQ_LIBM_REMQUO_REMQUO_04},
 *    @llrref{LLRQ_LIBM_REMQUO_REMQUO_05}, @llrref{LLRQ_LIBM_REMQUO_REMQUO_06},
 *    @llrref{LLRQ_LIBM_REMQUO_REMQUO_07}, @llrref{LLRQ_LIBM_REMQUO_REMQUO_08},
 *    @llrref{LLRQ_LIBM_REMQUO_REMQUO_09}, @llrref{LLRQ_LIBM_REMQUO_REMQUO_10},
 *    @llrref{LLRQ_LIBM_REMQUO_REMQUO_11}, @llrref{LLRQ_LIBM_REMQUO_REMQUO_12},
 *    @llrref{LLRQ_LIBM_REMQUO_REMQUO_13}, @llrref{LLRQ_LIBM_REMQUO_REMQUO_14},
 *    @llrref{LLRQ_LIBM_REMQUO_REMQUO_15}, @llrref{LLRQ_LIBM_REMQUO_REMQUO_16},
 *    @llrref{LLRQ_LIBM_REMQUO_REMQUO_17}, @llrref{LLRQ_LIBM_REMQUO_REMQUO_18},
 *    @llrref{LLRQ_LIBM_REMQUO_REMQUO_19}, @llrref{LLRQ_LIBM_REMQUO_REMQUO_20},
 *    @llrref{LLRQ_LIBM_REMQUO_REMQUO_21}, @llrref{LLRQ_LIBM_REMQUO_REMQUO_22},
 *    @llrref{LLRQ_LIBM_REMQUO_REMQUO_23}, @llrref{LLRQ_LIBM_REMQUO_REMQUO_24},
 *    @llrref{LLRQ_LIBM_REMQUO_REMQUO_25}, @llrref{LLRQ_LIBM_REMQUO_REMQUO_26},
 *    @llrref{LLRQ_LIBM_REMQUO_REMQUO_27}, @llrref{LLRQ_LIBM_REMQUO_REMQUO_28},
 *    @llrref{LLRQ_LIBM_REMQUO_REMQUO_29}, @llrref{LLRQ_LIBM_REMQUO_REMQUO_30},
 *    @llrref{LLRQ_LIBM_REMQUO_REMQUO_31}, @llrref{LLRQ_LIBM_REMQUO_REMQUO_32},
 *    @llrref{LLRQ_LIBM_REMQUO_REMQUO_33}, @llrref{LLRQ_LIBM_REMQUO_REMQUO_34},
 *    @llrref{LLRQ_LIBM_REMQUO_REMQUO_35}
 * 4. Set @p sx to @p{hx & 0x80000000}. @llrref{LLRQ_LIBM_REMQUO_REMQUO_01},
 *    @llrref{LLRQ_LIBM_REMQUO_REMQUO_02}, @llrref{LLRQ_LIBM_REMQUO_REMQUO_03},
 *    @llrref{LLRQ_LIBM_REMQUO_REMQUO_04}, @llrref{LLRQ_LIBM_REMQUO_REMQUO_05},
 *    @llrref{LLRQ_LIBM_REMQUO_REMQUO_06}, @llrref{LLRQ_LIBM_REMQUO_REMQUO_07},
 *    @llrref{LLRQ_LIBM_REMQUO_REMQUO_08}, @llrref{LLRQ_LIBM_REMQUO_REMQUO_09},
 *    @llrref{LLRQ_LIBM_REMQUO_REMQUO_10}, @llrref{LLRQ_LIBM_REMQUO_REMQUO_11},
 *    @llrref{LLRQ_LIBM_REMQUO_REMQUO_12}, @llrref{LLRQ_LIBM_REMQUO_REMQUO_13},
 *    @llrref{LLRQ_LIBM_REMQUO_REMQUO_14}, @llrref{LLRQ_LIBM_REMQUO_REMQUO_15},
 *    @llrref{LLRQ_LIBM_REMQUO_REMQUO_16}, @llrref{LLRQ_LIBM_REMQUO_REMQUO_17},
 *    @llrref{LLRQ_LIBM_REMQUO_REMQUO_18}, @llrref{LLRQ_LIBM_REMQUO_REMQUO_19},
 *    @llrref{LLRQ_LIBM_REMQUO_REMQUO_20}, @llrref{LLRQ_LIBM_REMQUO_REMQUO_21},
 *    @llrref{LLRQ_LIBM_REMQUO_REMQUO_22}, @llrref{LLRQ_LIBM_REMQUO_REMQUO_23},
 *    @llrref{LLRQ_LIBM_REMQUO_REMQUO_24}, @llrref{LLRQ_LIBM_REMQUO_REMQUO_25},
 *    @llrref{LLRQ_LIBM_REMQUO_REMQUO_26}, @llrref{LLRQ_LIBM_REMQUO_REMQUO_27},
 *    @llrref{LLRQ_LIBM_REMQUO_REMQUO_28}, @llrref{LLRQ_LIBM_REMQUO_REMQUO_29},
 *    @llrref{LLRQ_LIBM_REMQUO_REMQUO_30}, @llrref{LLRQ_LIBM_REMQUO_REMQUO_31},
 *    @llrref{LLRQ_LIBM_REMQUO_REMQUO_32}, @llrref{LLRQ_LIBM_REMQUO_REMQUO_33},
 *    @llrref{LLRQ_LIBM_REMQUO_REMQUO_34}, @llrref{LLRQ_LIBM_REMQUO_REMQUO_35}
 * 5. Toggle the bits @p sx in @p hx. @llrref{LLRQ_LIBM_REMQUO_REMQUO_01},
 *    @llrref{LLRQ_LIBM_REMQUO_REMQUO_02}, @llrref{LLRQ_LIBM_REMQUO_REMQUO_03},
 *    @llrref{LLRQ_LIBM_REMQUO_REMQUO_04}, @llrref{LLRQ_LIBM_REMQUO_REMQUO_05},
 *    @llrref{LLRQ_LIBM_REMQUO_REMQUO_06}, @llrref{LLRQ_LIBM_REMQUO_REMQUO_07},
 *    @llrref{LLRQ_LIBM_REMQUO_REMQUO_08}, @llrref{LLRQ_LIBM_REMQUO_REMQUO_09},
 *    @llrref{LLRQ_LIBM_REMQUO_REMQUO_10}, @llrref{LLRQ_LIBM_REMQUO_REMQUO_11},
 *    @llrref{LLRQ_LIBM_REMQUO_REMQUO_12}, @llrref{LLRQ_LIBM_REMQUO_REMQUO_13},
 *    @llrref{LLRQ_LIBM_REMQUO_REMQUO_14}, @llrref{LLRQ_LIBM_REMQUO_REMQUO_15},
 *    @llrref{LLRQ_LIBM_REMQUO_REMQUO_16}, @llrref{LLRQ_LIBM_REMQUO_REMQUO_17},
 *    @llrref{LLRQ_LIBM_REMQUO_REMQUO_18}, @llrref{LLRQ_LIBM_REMQUO_REMQUO_19},
 *    @llrref{LLRQ_LIBM_REMQUO_REMQUO_20}, @llrref{LLRQ_LIBM_REMQUO_REMQUO_21},
 *    @llrref{LLRQ_LIBM_REMQUO_REMQUO_22}, @llrref{LLRQ_LIBM_REMQUO_REMQUO_23},
 *    @llrref{LLRQ_LIBM_REMQUO_REMQUO_24}, @llrref{LLRQ_LIBM_REMQUO_REMQUO_25},
 *    @llrref{LLRQ_LIBM_REMQUO_REMQUO_26}, @llrref{LLRQ_LIBM_REMQUO_REMQUO_27},
 *    @llrref{LLRQ_LIBM_REMQUO_REMQUO_28}, @llrref{LLRQ_LIBM_REMQUO_REMQUO_29},
 *    @llrref{LLRQ_LIBM_REMQUO_REMQUO_30}, @llrref{LLRQ_LIBM_REMQUO_REMQUO_31},
 *    @llrref{LLRQ_LIBM_REMQUO_REMQUO_32}, @llrref{LLRQ_LIBM_REMQUO_REMQUO_33},
 *    @llrref{LLRQ_LIBM_REMQUO_REMQUO_34}, @llrref{LLRQ_LIBM_REMQUO_REMQUO_35}
 * 6. Keep only the bits @p{0x7fffffff} of @p hy.
 *    @llrref{LLRQ_LIBM_REMQUO_REMQUO_01}, @llrref{LLRQ_LIBM_REMQUO_REMQUO_02},
 *    @llrref{LLRQ_LIBM_REMQUO_REMQUO_03}, @llrref{LLRQ_LIBM_REMQUO_REMQUO_04},
 *    @llrref{LLRQ_LIBM_REMQUO_REMQUO_05}, @llrref{LLRQ_LIBM_REMQUO_REMQUO_06},
 *    @llrref{LLRQ_LIBM_REMQUO_REMQUO_07}, @llrref{LLRQ_LIBM_REMQUO_REMQUO_08},
 *    @llrref{LLRQ_LIBM_REMQUO_REMQUO_09}, @llrref{LLRQ_LIBM_REMQUO_REMQUO_10},
 *    @llrref{LLRQ_LIBM_REMQUO_REMQUO_11}, @llrref{LLRQ_LIBM_REMQUO_REMQUO_12},
 *    @llrref{LLRQ_LIBM_REMQUO_REMQUO_13}, @llrref{LLRQ_LIBM_REMQUO_REMQUO_14},
 *    @llrref{LLRQ_LIBM_REMQUO_REMQUO_15}, @llrref{LLRQ_LIBM_REMQUO_REMQUO_16},
 *    @llrref{LLRQ_LIBM_REMQUO_REMQUO_17}, @llrref{LLRQ_LIBM_REMQUO_REMQUO_18},
 *    @llrref{LLRQ_LIBM_REMQUO_REMQUO_19}, @llrref{LLRQ_LIBM_REMQUO_REMQUO_20},
 *    @llrref{LLRQ_LIBM_REMQUO_REMQUO_21}, @llrref{LLRQ_LIBM_REMQUO_REMQUO_22},
 *    @llrref{LLRQ_LIBM_REMQUO_REMQUO_23}, @llrref{LLRQ_LIBM_REMQUO_REMQUO_24},
 *    @llrref{LLRQ_LIBM_REMQUO_REMQUO_25}, @llrref{LLRQ_LIBM_REMQUO_REMQUO_26},
 *    @llrref{LLRQ_LIBM_REMQUO_REMQUO_27}, @llrref{LLRQ_LIBM_REMQUO_REMQUO_28},
 *    @llrref{LLRQ_LIBM_REMQUO_REMQUO_29}, @llrref{LLRQ_LIBM_REMQUO_REMQUO_30},
 *    @llrref{LLRQ_LIBM_REMQUO_REMQUO_31}, @llrref{LLRQ_LIBM_REMQUO_REMQUO_32},
 *    @llrref{LLRQ_LIBM_REMQUO_REMQUO_33}, @llrref{LLRQ_LIBM_REMQUO_REMQUO_34},
 *    @llrref{LLRQ_LIBM_REMQUO_REMQUO_35}
 * 7. If @p{(hy | ly)} is equal to @p 0 or @p hx is greater than or equal to
 *    @p{0x7ff00000} or @p{(hy | ((ly | -ly) >> 31))} is greater than
 *    @p{0x7ff00000}: @llrref{LLRQ_LIBM_REMQUO_REMQUO_01}
 *    1. Return @p{(x * y) / (x * y)}.
 * 8. If @p hx is less than or equal to @p{hy}:
 *    @llrref{LLRQ_LIBM_REMQUO_REMQUO_02}, @llrref{LLRQ_LIBM_REMQUO_REMQUO_03},
 *    @llrref{LLRQ_LIBM_REMQUO_REMQUO_33}
 *    1. If @p hx is less than @p hy or @p lx is less than @p{ly}:
 *       @llrref{LLRQ_LIBM_REMQUO_REMQUO_02}
 *       1. Set @p q to @p 0.
 *       2. Go to the label @p{fixup}.
 *    2. If @p lx is equal to @p{ly}: @llrref{LLRQ_LIBM_REMQUO_REMQUO_03},
 *       @llrref{LLRQ_LIBM_REMQUO_REMQUO_33}
 *       1. If @p sxy is not equal to @p 0: @llrref{LLRQ_LIBM_REMQUO_REMQUO_03}
 *          1. Set @p{*quo} to @p -1.
 *       2. Otherwise: @llrref{LLRQ_LIBM_REMQUO_REMQUO_33}
 *          1. Set @p{*quo} to @p 1.
 *       3. Return @p{Zero[(uint32_t)sx >> 31]}.
 * 9. If @p hx is less than @p{0x00100000}: @llrref{LLRQ_LIBM_REMQUO_REMQUO_04},
 *    @llrref{LLRQ_LIBM_REMQUO_REMQUO_05}
 *    1. If @p hx is equal to @p 0: @llrref{LLRQ_LIBM_REMQUO_REMQUO_04}
 *       1. Set @p ix to @p -1043. Set @p i to @p lx; then while @p i is less
 *          than @p{0x80000000U}, repeat (after each pass: shift @p i left by
 *          @p 1 bits):
 *          1. Subtract @p 1 from @p ix.
 *    2. Otherwise: @llrref{LLRQ_LIBM_REMQUO_REMQUO_05}
 *       1. Set @p ix to @p -1022. Set @p i to @p{((uint32_t)hx << 11)}; then
 *          while @p i is less than @p{0x80000000U}, repeat (after each pass:
 *          shift @p i left by @p 1 bits):
 *          1. Subtract @p 1 from @p ix.
 * 10. Otherwise: @llrref{LLRQ_LIBM_REMQUO_REMQUO_06}
 *     1. Set @p ix to @p{(hx >> 20) - 1023}.
 * 11. If @p hy is less than @p{0x00100000}:
 *     @llrref{LLRQ_LIBM_REMQUO_REMQUO_07}, @llrref{LLRQ_LIBM_REMQUO_REMQUO_08}
 *     1. If @p hy is equal to @p 0: @llrref{LLRQ_LIBM_REMQUO_REMQUO_07}
 *        1. Set @p iy to @p -1043. Set @p i to @p ly; then while @p i is less
 *           than @p{0x80000000U}, repeat (after each pass: shift @p i left by
 *           @p 1 bits):
 *           1. Subtract @p 1 from @p iy.
 *     2. Otherwise: @llrref{LLRQ_LIBM_REMQUO_REMQUO_08}
 *        1. Set @p iy to @p -1022. Set @p i to @p{((uint32_t)hy << 11)}; then
 *           while @p i is less than @p{0x80000000U}, repeat (after each pass:
 *           shift @p i left by @p 1 bits):
 *           1. Subtract @p 1 from @p iy.
 * 12. Otherwise: @llrref{LLRQ_LIBM_REMQUO_REMQUO_09}
 *     1. Set @p iy to @p{(hy >> 20) - 1023}.
 * 13. If @p ix is greater than or equal to @p -1022:
 *     @llrref{LLRQ_LIBM_REMQUO_REMQUO_10}
 *     1. Set @p hx to @p{0x00100000 | (0x000fffff & hx)}.
 * 14. Otherwise: @llrref{LLRQ_LIBM_REMQUO_REMQUO_11},
 *     @llrref{LLRQ_LIBM_REMQUO_REMQUO_12}
 *     1. Set @p n to @p{-1022 - ix}.
 *     2. If @p n is less than or equal to @p 31:
 *        @llrref{LLRQ_LIBM_REMQUO_REMQUO_11}
 *        1. Set @p hx to @p{(hx << n) | (lx >> (32 - n))}.
 *        2. Shift @p lx left by @p n bits.
 *     3. Otherwise: @llrref{LLRQ_LIBM_REMQUO_REMQUO_12}
 *        1. Set @p hx to @p{lx << (n - 32)}.
 *        2. Set @p lx to @p 0.
 * 15. If @p iy is greater than or equal to @p -1022:
 *     @llrref{LLRQ_LIBM_REMQUO_REMQUO_13}
 *     1. Set @p hy to @p{0x00100000 | (0x000fffff & hy)}.
 * 16. Otherwise: @llrref{LLRQ_LIBM_REMQUO_REMQUO_14},
 *     @llrref{LLRQ_LIBM_REMQUO_REMQUO_15}
 *     1. Set @p n to @p{-1022 - iy}.
 *     2. If @p n is less than or equal to @p 31:
 *        @llrref{LLRQ_LIBM_REMQUO_REMQUO_14}
 *        1. Set @p hy to @p{(hy << n) | (ly >> (32 - n))}.
 *        2. Shift @p ly left by @p n bits.
 *     3. Otherwise: @llrref{LLRQ_LIBM_REMQUO_REMQUO_15}
 *        1. Set @p hy to @p{ly << (n - 32)}.
 *        2. Set @p ly to @p 0.
 * 17. Set @p n to @p{ix - iy}. @llrref{LLRQ_LIBM_REMQUO_REMQUO_16}
 * 18. Set @p q to @p 0. @llrref{LLRQ_LIBM_REMQUO_REMQUO_16}
 * 19. While @p{n--} is true: @llrref{LLRQ_LIBM_REMQUO_REMQUO_16}
 *     1. Set @p hz to @p{hx - hy}.
 *     2. Set @p lz to @p{lx - ly}.
 *     3. If @p lx is less than @p{ly}: @llrref{LLRQ_LIBM_REMQUO_REMQUO_17}
 *        1. Subtract @p 1 from @p hz.
 *     4. If @p hz is less than @p 0: @llrref{LLRQ_LIBM_REMQUO_REMQUO_18}
 *        1. Set @p hx to @p{hx + hx + (lx >> 31)}.
 *        2. Set @p lx to @p{lx + lx}.
 *     5. Otherwise: @llrref{LLRQ_LIBM_REMQUO_REMQUO_19}
 *        1. Set @p hx to @p{hz + hz + (lz >> 31)}.
 *        2. Set @p lx to @p{lz + lz}.
 *        3. Increment @p q.
 *     6. Shift @p q left by @p 1 bits.
 * 20. Set @p hz to @p{hx - hy}. @llrref{LLRQ_LIBM_REMQUO_REMQUO_20}
 * 21. Set @p lz to @p{lx - ly}. @llrref{LLRQ_LIBM_REMQUO_REMQUO_20}
 * 22. If @p lx is less than @p{ly}: @llrref{LLRQ_LIBM_REMQUO_REMQUO_21}
 *     1. Subtract @p 1 from @p hz.
 * 23. If @p hz is greater than or equal to @p 0:
 *     @llrref{LLRQ_LIBM_REMQUO_REMQUO_22}
 *     1. Set @p hx to @p hz.
 *     2. Set @p lx to @p lz.
 *     3. Increment @p q.
 * 24. If @p{(hx | lx)} is equal to @p 0: @llrref{LLRQ_LIBM_REMQUO_REMQUO_23},
 *     @llrref{LLRQ_LIBM_REMQUO_REMQUO_34}
 *     1. Keep only the bits @p{0x7fffffff} of @p q.
 *     2. If @p sxy is not equal to @p 0: @llrref{LLRQ_LIBM_REMQUO_REMQUO_23}
 *        1. Set @p{*quo} to @p{-q}.
 *     3. Otherwise: @llrref{LLRQ_LIBM_REMQUO_REMQUO_34}
 *        1. Set @p{*quo} to @p q.
 *     4. Return @p{Zero[(uint32_t)sx >> 31]}.
 * 25. While @p hx is less than @p{0x00100000}:
 *     @llrref{LLRQ_LIBM_REMQUO_REMQUO_24}
 *     1. Set @p hx to @p{hx + hx + (lx >> 31)}.
 *     2. Set @p lx to @p{lx + lx}.
 *     3. Subtract @p 1 from @p iy.
 * 26. If @p iy is greater than or equal to @p -1022:
 *     @llrref{LLRQ_LIBM_REMQUO_REMQUO_25}
 *     1. Set @p hx to @p{((hx - 0x00100000) | ((iy + 1023) << 20))}.
 * 27. Otherwise: @llrref{LLRQ_LIBM_REMQUO_REMQUO_26},
 *     @llrref{LLRQ_LIBM_REMQUO_REMQUO_27}, @llrref{LLRQ_LIBM_REMQUO_REMQUO_28}
 *     1. Set @p n to @p{-1022 - iy}.
 *     2. If @p n is less than or equal to @p 20:
 *        @llrref{LLRQ_LIBM_REMQUO_REMQUO_26}
 *        1. Set @p lx to @p{(lx >> n) | ((uint32_t)hx << (32 - n))}.
 *        2. Shift @p hx right by @p n bits.
 *     3. Otherwise, if @p n is less than or equal to @p 31:
 *        @llrref{LLRQ_LIBM_REMQUO_REMQUO_27}
 *        1. Set @p lx to @p{((uint32_t)hx << (32 - n)) | (lx >> n)}.
 *        2. Set @p hx to @p 0.
 *     4. Otherwise: @llrref{LLRQ_LIBM_REMQUO_REMQUO_28}
 *        1. Set @p lx to @p{hx >> (n - 32)}.
 *        2. Set @p hx to @p 0.
 * 28. Label @p{fixup}: @llrref{LLRQ_LIBM_REMQUO_REMQUO_29}
 * 29. Use the macro @p INSERT_WORDS() with the arguments @p x, @p hx and @p lx.
 *     @llrref{LLRQ_LIBM_REMQUO_REMQUO_29}
 * 30. Call @p fabs() with the argument @p y, and store the result in @p y.
 *     @llrref{LLRQ_LIBM_REMQUO_REMQUO_29}
 * 31. If @p y is less than @p{0x1p-1021}: @llrref{LLRQ_LIBM_REMQUO_REMQUO_30}
 *     1. If @p{x + x} is greater than @p y or (@p{x + x} is equal to @p y and
 *        @p{q & 1} is not equal to @p 0):
 *        1. Increment @p q.
 *        2. Subtract @p y from @p x.
 * 32. Otherwise, if @p x is greater than @p{0.5 * y} or (@p x is equal to
 *     @p{0.5 * y} and @p{q & 1} is not equal to @p 0):
 *     @llrref{LLRQ_LIBM_REMQUO_REMQUO_31}
 *     1. Increment @p q.
 *     2. Subtract @p y from @p x.
 * 33. Use the macro @p GET_HIGH_WORD() with the arguments @p hx and @p x.
 *     @llrref{LLRQ_LIBM_REMQUO_REMQUO_32}, @llrref{LLRQ_LIBM_REMQUO_REMQUO_35}
 * 34. Use the macro @p SET_HIGH_WORD() with the arguments @p x and @p{hx ^ sx}.
 *     @llrref{LLRQ_LIBM_REMQUO_REMQUO_32}, @llrref{LLRQ_LIBM_REMQUO_REMQUO_35}
 * 35. Keep only the bits @p{0x7fffffff} of @p q.
 *     @llrref{LLRQ_LIBM_REMQUO_REMQUO_32}, @llrref{LLRQ_LIBM_REMQUO_REMQUO_35}
 * 36. If @p sxy is not equal to @p 0: @llrref{LLRQ_LIBM_REMQUO_REMQUO_32}
 *     1. Set @p{*quo} to @p{-q}.
 * 37. Otherwise: @llrref{LLRQ_LIBM_REMQUO_REMQUO_35}
 *     1. Set @p{*quo} to @p q.
 * 38. Return @p x. @llrref{LLRQ_LIBM_REMQUO_REMQUO_32},
 *     @llrref{LLRQ_LIBM_REMQUO_REMQUO_35}
 *
 * @calls
 * - fabs()
 */
double
remquo(double x, double y, int *quo)
{
	int32_t hx,hy,hz,ix,iy,n,sx;
	uint32_t i,lx,ly,lz,q,sxy;

	EXTRACT_WORDS(hx,lx,x);
	EXTRACT_WORDS(hy,ly,y);
	sxy = (hx ^ hy) & 0x80000000;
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
		q = 0;
		goto fixup;	/* |x|<|y| return x or x-y */
	    }
	    if(lx == ly) {
		if (sxy != 0) {
		    *quo = -1;
		} else {
		    *quo = 1;
		}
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
		for (ix = -1022, i = ((uint32_t)hx << 11); i < 0x80000000U;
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
		for (iy = -1022, i = ((uint32_t)hy << 11); i < 0x80000000U;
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
	q = 0;
	while(n--) {
	    hz = hx - hy;lz = lx - ly;
	    if(lx < ly) {
		hz -= 1;
	    }
	    if(hz < 0){hx = hx + hx + (lx >> 31); lx = lx + lx;}
	    else {hx = hz + hz + (lz >> 31); lx = lz + lz; q++;}
	    q <<= 1;
	}
	hz = hx - hy;lz = lx - ly;
	if(lx < ly) {
	    hz -= 1;
	}
	if(hz >= 0) {hx = hz;lx = lz;q++;}

    /* convert back to floating value and restore the sign */
	if((hx | lx) == 0) {			/* return sign(x)*0 */
	    q &= 0x7fffffff;
	    if (sxy != 0) {
		*quo = -q;
	    } else {
		*quo = q;
	    }
	    return Zero[(uint32_t)sx >> 31];
	}
	while(hx < 0x00100000) {		/* normalize x */
	    hx = hx + hx + (lx >> 31); lx = lx + lx;
	    iy -= 1;
	}
	if(iy >= -1022) {	/* normalize output */
	    hx = ((hx - 0x00100000) | ((iy + 1023) << 20));
	} else {		/* subnormal output */
	    n = -1022 - iy;
	    if(n <= 20) {
		lx = (lx >> n) | ((uint32_t)hx << (32 - n));
		hx >>= n;
	    } else if (n <= 31) {
		lx = ((uint32_t)hx << (32 - n)) | (lx >> n); hx = 0;
	    } else {
		lx = hx >> (n - 32); hx = 0;
	    }
	}
fixup:
	INSERT_WORDS(x,hx,lx);
	y = fabs(y);
	if (y < 0x1p-1021) {
	    if (x + x > y || (x + x == y && (q & 1))) {
		q++;
		x -= y;
	    }
	} else if (x > 0.5 * y || (x == 0.5 * y && (q & 1))) {
	    q++;
	    x -= y;
	}
	GET_HIGH_WORD(hx,x);
	SET_HIGH_WORD(x,hx ^ sx);
	q &= 0x7fffffff;
	if (sxy != 0) {
	    *quo = -q;
	} else {
	    *quo = q;
	}
	return x;
}
