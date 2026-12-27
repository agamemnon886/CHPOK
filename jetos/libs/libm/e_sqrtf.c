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
 * Modified by Kirill Brazhnikov, 2026-12-17: __ieee754_sqrtf() adds the
 * exponent m to the result as (int32_t)((uint32_t)m << 23): m is negative for a
 * result below 1, and a left shift of a negative number is undefined behaviour
 * (the sanitizer stopped there). High and low level requirements of
 * __ieee754_sqrtf().
 * Modified by Kirill Brazhnikov, 2026-12-24: one space on each side of the
 * binary operators, also in the code that the comments quote; the bodies of if,
 * else and loops are in braces.
 * Modified by Kirill Brazhnikov, 2026-12-27: the comments use the present names
 * of the libraries.
 * The modifications are distributed under the POK licence
 * (BSD-2-Clause, see POK-LICENSE).
 */

/* e_sqrtf.c -- float version of e_sqrt.c.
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
 * @p{__ieee754_sqrtf()} of libm (fdlibm, from Sun Microsystems).
 */
#include <types.h>
#include "math_private.h"

static	const float	one = 1.0, tiny = 1.0e-30;

/**
 * @funcname __ieee754_sqrtf
 *
 * @description
 * Computes the square root of x, in float: the IEEE 754 core of sqrtf().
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
 * @row{one, const float, A constant of the algorithm}
 * @row{tiny, const float, A constant of the algorithm}
 * @endtable
 *
 * @locals
 * @table
 * @row{i, int32_t, A temporary of the computation}
 * @row{ix, int32_t, The bits of x}
 * @row{m, int32_t, A temporary of the computation}
 * @row{q, int32_t, A temporary of the computation}
 * @row{r, uint32_t, A temporary of the computation}
 * @row{s, int32_t, A temporary of the computation}
 * @row{sign, int32_t, A temporary of the computation}
 * @row{t, int32_t, A temporary of the computation}
 * @row{z, float, A temporary of the computation}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBM_E_SQRTF___IEEE754_SQRTF_01}: If @p x is positive and
 *   finite, @p{__ieee754_sqrtf()} shall return the square root of @p x, rounded
 *   to a float in the current rounding direction.
 *   @traced_from{SRQ_LIBM_POW_005}
 *   @traces_to{LLRQ_LIBM_E_SQRTF___IEEE754_SQRTF_04,
 *     LLRQ_LIBM_E_SQRTF___IEEE754_SQRTF_05,
 *     LLRQ_LIBM_E_SQRTF___IEEE754_SQRTF_06,
 *     LLRQ_LIBM_E_SQRTF___IEEE754_SQRTF_07,
 *     LLRQ_LIBM_E_SQRTF___IEEE754_SQRTF_08,
 *     LLRQ_LIBM_E_SQRTF___IEEE754_SQRTF_09,
 *     LLRQ_LIBM_E_SQRTF___IEEE754_SQRTF_10,
 *     LLRQ_LIBM_E_SQRTF___IEEE754_SQRTF_11,
 *     LLRQ_LIBM_E_SQRTF___IEEE754_SQRTF_12,
 *     LLRQ_LIBM_E_SQRTF___IEEE754_SQRTF_13,
 *     LLRQ_LIBM_E_SQRTF___IEEE754_SQRTF_14,
 *     LLRQ_LIBM_E_SQRTF___IEEE754_SQRTF_15}
 * - @hlrid{HLRQ_LIBM_E_SQRTF___IEEE754_SQRTF_02}: If @p x is +0 or -0,
 *   @p{__ieee754_sqrtf()} shall return @p x.
 *   @traced_from{SRQ_LIBM_POW_005}
 *   @traces_to{LLRQ_LIBM_E_SQRTF___IEEE754_SQRTF_02}
 * - @hlrid{HLRQ_LIBM_E_SQRTF___IEEE754_SQRTF_03}: If @p x is +infinity,
 *   @p{__ieee754_sqrtf()} shall return +infinity.
 *   @traced_from{SRQ_LIBM_POW_005}
 *   @traces_to{LLRQ_LIBM_E_SQRTF___IEEE754_SQRTF_01}
 * - @hlrid{HLRQ_LIBM_E_SQRTF___IEEE754_SQRTF_04}: If @p x is negative,
 *   -infinity included, @p{__ieee754_sqrtf()} shall return a NaN and raise
 *   @p{FE_INVALID}.
 *   @traced_from{SRQ_LIBM_POW_005}
 *   @traces_to{LLRQ_LIBM_E_SQRTF___IEEE754_SQRTF_01,
 *     LLRQ_LIBM_E_SQRTF___IEEE754_SQRTF_03}
 * - @hlrid{HLRQ_LIBM_E_SQRTF___IEEE754_SQRTF_05}: If @p x is a NaN,
 *   @p{__ieee754_sqrtf()} shall return a NaN.
 *   @traced_from{SRQ_LIBM_POW_005}
 *   @traces_to{LLRQ_LIBM_E_SQRTF___IEEE754_SQRTF_01}
 *
 * @llr
 * - @llrid{LLRQ_LIBM_E_SQRTF___IEEE754_SQRTF_01}: If the exponent bits of
 *   @p ix, the bits of @p x, @p{(ix & 0x7f800000)}, are @p{0x7f800000} (@p x is
 *   an infinity or a NaN), @p{__ieee754_sqrtf()} shall return @p{x * x + x}.
 *   @traced_from{HLRQ_LIBM_E_SQRTF___IEEE754_SQRTF_03,
 *     HLRQ_LIBM_E_SQRTF___IEEE754_SQRTF_04,
 *     HLRQ_LIBM_E_SQRTF___IEEE754_SQRTF_05}
 * - @llrid{LLRQ_LIBM_E_SQRTF___IEEE754_SQRTF_02}: If @p ix, the bits of @p x,
 *   is not greater than 0 and @p{(ix & (~sign))} is 0 (@p x is +0 or -0),
 *   @p{__ieee754_sqrtf()} shall return @p x.
 *   @traced_from{HLRQ_LIBM_E_SQRTF___IEEE754_SQRTF_02}
 * - @llrid{LLRQ_LIBM_E_SQRTF___IEEE754_SQRTF_03}: If @p ix, the bits of @p x,
 *   is less than 0 and @p{(ix & (~sign))} is not 0 (@p x is negative and
 *   finite), @p{__ieee754_sqrtf()} shall return @p{(x - x) / (x - x)}.
 *   @traced_from{HLRQ_LIBM_E_SQRTF___IEEE754_SQRTF_04}
 * - @llrid{LLRQ_LIBM_E_SQRTF___IEEE754_SQRTF_04}: If @p x is positive and
 *   finite, and @p m, its exponent field @p{(ix >> 23)}, is 0 (@p x is
 *   subnormal), @p{__ieee754_sqrtf()} shall shift @p ix left by 1 bit, counting
 *   the shifts in @p i, until its bit @p{0x00800000} is set, and subtract
 *   @p{i - 1} from @p m.
 *   @traced_from{HLRQ_LIBM_E_SQRTF___IEEE754_SQRTF_01}
 * - @llrid{LLRQ_LIBM_E_SQRTF___IEEE754_SQRTF_05}: If @p x is positive and
 *   finite, @p{__ieee754_sqrtf()} shall subtract 127 from @p m and set @p ix to
 *   @p{(ix & 0x007fffff) | 0x00800000}.
 *   @traced_from{HLRQ_LIBM_E_SQRTF___IEEE754_SQRTF_01}
 * - @llrid{LLRQ_LIBM_E_SQRTF___IEEE754_SQRTF_06}: If @p x is positive and
 *   finite, and @p m is odd, @p{__ieee754_sqrtf()} shall add @p ix to @p ix.
 *   @traced_from{HLRQ_LIBM_E_SQRTF___IEEE754_SQRTF_01}
 * - @llrid{LLRQ_LIBM_E_SQRTF___IEEE754_SQRTF_07}: If @p x is positive and
 *   finite, and @p m is even, @p{__ieee754_sqrtf()} shall leave @p ix as it is.
 *   @traced_from{HLRQ_LIBM_E_SQRTF___IEEE754_SQRTF_01}
 * - @llrid{LLRQ_LIBM_E_SQRTF___IEEE754_SQRTF_08}: If @p x is positive and
 *   finite, @p{__ieee754_sqrtf()} shall shift @p m right by 1 bit, add @p ix to
 *   @p ix, set @p q and @p s to 0 and @p r to @p{0x01000000}, and, while @p r
 *   is not 0, set @p t to @p{s + r}, then add @p ix to @p ix and shift @p r
 *   right by 1 bit.
 *   @traced_from{HLRQ_LIBM_E_SQRTF___IEEE754_SQRTF_01}
 * - @llrid{LLRQ_LIBM_E_SQRTF___IEEE754_SQRTF_09}: If @p x is positive and
 *   finite, and @p t is not greater than @p ix in the loop,
 *   @p{__ieee754_sqrtf()} shall set @p s to @p{t + r}, subtract @p t from @p ix
 *   and add @p r to @p q.
 *   @traced_from{HLRQ_LIBM_E_SQRTF___IEEE754_SQRTF_01}
 * - @llrid{LLRQ_LIBM_E_SQRTF___IEEE754_SQRTF_10}: If @p x is positive and
 *   finite, and @p t is greater than @p ix in the loop, @p{__ieee754_sqrtf()}
 *   shall leave @p s, @p ix and @p q as they are.
 *   @traced_from{HLRQ_LIBM_E_SQRTF___IEEE754_SQRTF_01}
 * - @llrid{LLRQ_LIBM_E_SQRTF___IEEE754_SQRTF_11}: If @p x is positive and
 *   finite, and @p ix is 0 after the loop (the root is exact),
 *   @p{__ieee754_sqrtf()} shall leave @p q as it is.
 *   @traced_from{HLRQ_LIBM_E_SQRTF___IEEE754_SQRTF_01}
 * - @llrid{LLRQ_LIBM_E_SQRTF___IEEE754_SQRTF_12}: If @p x is positive and
 *   finite, @p ix is not 0 after the loop and @p{one - tiny} is less than
 *   @p one (the rounding direction is downward or toward zero),
 *   @p{__ieee754_sqrtf()} shall leave @p q as it is.
 *   @traced_from{HLRQ_LIBM_E_SQRTF___IEEE754_SQRTF_01}
 * - @llrid{LLRQ_LIBM_E_SQRTF___IEEE754_SQRTF_13}: If @p x is positive and
 *   finite, @p ix is not 0 after the loop, @p{one - tiny} is not less than
 *   @p one and @p{one + tiny} is greater than @p one (the rounding direction is
 *   upward), @p{__ieee754_sqrtf()} shall add 2 to @p q.
 *   @traced_from{HLRQ_LIBM_E_SQRTF___IEEE754_SQRTF_01}
 * - @llrid{LLRQ_LIBM_E_SQRTF___IEEE754_SQRTF_14}: If @p x is positive and
 *   finite, @p ix is not 0 after the loop, @p{one - tiny} is not less than
 *   @p one and @p{one + tiny} is not greater than @p one (the rounding
 *   direction is to nearest), @p{__ieee754_sqrtf()} shall add @p{(q & 1)} to
 *   @p q.
 *   @traced_from{HLRQ_LIBM_E_SQRTF___IEEE754_SQRTF_01}
 * - @llrid{LLRQ_LIBM_E_SQRTF___IEEE754_SQRTF_15}: If @p x is positive and
 *   finite, @p{__ieee754_sqrtf()} shall return the float whose bits are
 *   @p{(q >> 1) + 0x3f000000} plus @p{(int32_t)((uint32_t)m << 23)}.
 *   @traced_from{HLRQ_LIBM_E_SQRTF___IEEE754_SQRTF_01}
 *
 * @design
 * 1. Set @p sign to @p{(int)0x80000000}.
 *    @llrref{LLRQ_LIBM_E_SQRTF___IEEE754_SQRTF_01},
 *    @llrref{LLRQ_LIBM_E_SQRTF___IEEE754_SQRTF_02},
 *    @llrref{LLRQ_LIBM_E_SQRTF___IEEE754_SQRTF_03},
 *    @llrref{LLRQ_LIBM_E_SQRTF___IEEE754_SQRTF_04},
 *    @llrref{LLRQ_LIBM_E_SQRTF___IEEE754_SQRTF_05},
 *    @llrref{LLRQ_LIBM_E_SQRTF___IEEE754_SQRTF_06},
 *    @llrref{LLRQ_LIBM_E_SQRTF___IEEE754_SQRTF_07},
 *    @llrref{LLRQ_LIBM_E_SQRTF___IEEE754_SQRTF_08},
 *    @llrref{LLRQ_LIBM_E_SQRTF___IEEE754_SQRTF_09},
 *    @llrref{LLRQ_LIBM_E_SQRTF___IEEE754_SQRTF_10},
 *    @llrref{LLRQ_LIBM_E_SQRTF___IEEE754_SQRTF_11},
 *    @llrref{LLRQ_LIBM_E_SQRTF___IEEE754_SQRTF_12},
 *    @llrref{LLRQ_LIBM_E_SQRTF___IEEE754_SQRTF_13},
 *    @llrref{LLRQ_LIBM_E_SQRTF___IEEE754_SQRTF_14},
 *    @llrref{LLRQ_LIBM_E_SQRTF___IEEE754_SQRTF_15}
 * 2. Use the macro @p GET_FLOAT_WORD() with the arguments @p ix and @p x.
 *    @llrref{LLRQ_LIBM_E_SQRTF___IEEE754_SQRTF_01},
 *    @llrref{LLRQ_LIBM_E_SQRTF___IEEE754_SQRTF_02},
 *    @llrref{LLRQ_LIBM_E_SQRTF___IEEE754_SQRTF_03},
 *    @llrref{LLRQ_LIBM_E_SQRTF___IEEE754_SQRTF_04},
 *    @llrref{LLRQ_LIBM_E_SQRTF___IEEE754_SQRTF_05},
 *    @llrref{LLRQ_LIBM_E_SQRTF___IEEE754_SQRTF_06},
 *    @llrref{LLRQ_LIBM_E_SQRTF___IEEE754_SQRTF_07},
 *    @llrref{LLRQ_LIBM_E_SQRTF___IEEE754_SQRTF_08},
 *    @llrref{LLRQ_LIBM_E_SQRTF___IEEE754_SQRTF_09},
 *    @llrref{LLRQ_LIBM_E_SQRTF___IEEE754_SQRTF_10},
 *    @llrref{LLRQ_LIBM_E_SQRTF___IEEE754_SQRTF_11},
 *    @llrref{LLRQ_LIBM_E_SQRTF___IEEE754_SQRTF_12},
 *    @llrref{LLRQ_LIBM_E_SQRTF___IEEE754_SQRTF_13},
 *    @llrref{LLRQ_LIBM_E_SQRTF___IEEE754_SQRTF_14},
 *    @llrref{LLRQ_LIBM_E_SQRTF___IEEE754_SQRTF_15}
 * 3. If @p{(ix & 0x7f800000)} is equal to @p{0x7f800000}:
 *    @llrref{LLRQ_LIBM_E_SQRTF___IEEE754_SQRTF_01}
 *    1. Return @p{x * x + x}.
 * 4. If @p ix is less than or equal to @p 0:
 *    @llrref{LLRQ_LIBM_E_SQRTF___IEEE754_SQRTF_02},
 *    @llrref{LLRQ_LIBM_E_SQRTF___IEEE754_SQRTF_03}
 *    1. If @p{(ix & (~sign))} is equal to @p 0:
 *       @llrref{LLRQ_LIBM_E_SQRTF___IEEE754_SQRTF_02}
 *       1. Return @p x.
 *    2. Otherwise, if @p ix is less than @p 0:
 *       @llrref{LLRQ_LIBM_E_SQRTF___IEEE754_SQRTF_03}
 *       1. Return @p{(x - x) / (x - x)}.
 * 5. Set @p m to @p{(ix >> 23)}. @llrref{LLRQ_LIBM_E_SQRTF___IEEE754_SQRTF_04},
 *    @llrref{LLRQ_LIBM_E_SQRTF___IEEE754_SQRTF_05},
 *    @llrref{LLRQ_LIBM_E_SQRTF___IEEE754_SQRTF_06},
 *    @llrref{LLRQ_LIBM_E_SQRTF___IEEE754_SQRTF_07},
 *    @llrref{LLRQ_LIBM_E_SQRTF___IEEE754_SQRTF_08},
 *    @llrref{LLRQ_LIBM_E_SQRTF___IEEE754_SQRTF_09},
 *    @llrref{LLRQ_LIBM_E_SQRTF___IEEE754_SQRTF_10},
 *    @llrref{LLRQ_LIBM_E_SQRTF___IEEE754_SQRTF_11},
 *    @llrref{LLRQ_LIBM_E_SQRTF___IEEE754_SQRTF_12},
 *    @llrref{LLRQ_LIBM_E_SQRTF___IEEE754_SQRTF_13},
 *    @llrref{LLRQ_LIBM_E_SQRTF___IEEE754_SQRTF_14},
 *    @llrref{LLRQ_LIBM_E_SQRTF___IEEE754_SQRTF_15}
 * 6. If @p m is equal to @p 0: @llrref{LLRQ_LIBM_E_SQRTF___IEEE754_SQRTF_04}
 *    1. Set @p i to @p 0; then while @p{(ix & 0x00800000)} is equal to @p 0,
 *       repeat (after each pass: increment @p i):
 *       1. Shift @p ix left by @p 1 bits.
 *    2. Subtract @p{i - 1} from @p m.
 * 7. Subtract @p 127 from @p m. @llrref{LLRQ_LIBM_E_SQRTF___IEEE754_SQRTF_05}
 * 8. Set @p ix to @p{(ix & 0x007fffff) | 0x00800000}.
 *    @llrref{LLRQ_LIBM_E_SQRTF___IEEE754_SQRTF_05}
 * 9. If @p{m & 1} is true: @llrref{LLRQ_LIBM_E_SQRTF___IEEE754_SQRTF_06},
 *    @llrref{LLRQ_LIBM_E_SQRTF___IEEE754_SQRTF_07}
 *    1. Add @p ix to @p ix.
 * 10. Shift @p m right by @p 1 bits.
 *     @llrref{LLRQ_LIBM_E_SQRTF___IEEE754_SQRTF_08}
 * 11. Add @p ix to @p ix. @llrref{LLRQ_LIBM_E_SQRTF___IEEE754_SQRTF_08}
 * 12. Set @p q to @p{s = 0}. @llrref{LLRQ_LIBM_E_SQRTF___IEEE754_SQRTF_08}
 * 13. Set @p r to @p{0x01000000}. @llrref{LLRQ_LIBM_E_SQRTF___IEEE754_SQRTF_08}
 * 14. While @p r is not equal to @p 0:
 *     @llrref{LLRQ_LIBM_E_SQRTF___IEEE754_SQRTF_08},
 *     @llrref{LLRQ_LIBM_E_SQRTF___IEEE754_SQRTF_09},
 *     @llrref{LLRQ_LIBM_E_SQRTF___IEEE754_SQRTF_10}
 *     1. Set @p t to @p{s + r}. @llrref{LLRQ_LIBM_E_SQRTF___IEEE754_SQRTF_08}
 *     2. If @p t is less than or equal to @p{ix}:
 *        @llrref{LLRQ_LIBM_E_SQRTF___IEEE754_SQRTF_09},
 *        @llrref{LLRQ_LIBM_E_SQRTF___IEEE754_SQRTF_10}
 *        1. Set @p s to @p{t + r}.
 *        2. Subtract @p t from @p ix.
 *        3. Add @p r to @p q.
 *     3. Add @p ix to @p ix. @llrref{LLRQ_LIBM_E_SQRTF___IEEE754_SQRTF_08}
 *     4. Shift @p r right by @p 1 bits.
 *        @llrref{LLRQ_LIBM_E_SQRTF___IEEE754_SQRTF_08}
 * 15. If @p ix is not equal to @p 0:
 *     @llrref{LLRQ_LIBM_E_SQRTF___IEEE754_SQRTF_11},
 *     @llrref{LLRQ_LIBM_E_SQRTF___IEEE754_SQRTF_12},
 *     @llrref{LLRQ_LIBM_E_SQRTF___IEEE754_SQRTF_13},
 *     @llrref{LLRQ_LIBM_E_SQRTF___IEEE754_SQRTF_14}
 *     1. Set @p z to @p{one - tiny}.
 *        @llrref{LLRQ_LIBM_E_SQRTF___IEEE754_SQRTF_12},
 *        @llrref{LLRQ_LIBM_E_SQRTF___IEEE754_SQRTF_13},
 *        @llrref{LLRQ_LIBM_E_SQRTF___IEEE754_SQRTF_14}
 *     2. If @p z is greater than or equal to @p{one}:
 *        @llrref{LLRQ_LIBM_E_SQRTF___IEEE754_SQRTF_12},
 *        @llrref{LLRQ_LIBM_E_SQRTF___IEEE754_SQRTF_13},
 *        @llrref{LLRQ_LIBM_E_SQRTF___IEEE754_SQRTF_14}
 *        1. Set @p z to @p{one + tiny}.
 *           @llrref{LLRQ_LIBM_E_SQRTF___IEEE754_SQRTF_13},
 *           @llrref{LLRQ_LIBM_E_SQRTF___IEEE754_SQRTF_14}
 *        2. If @p z is greater than @p{one}:
 *           @llrref{LLRQ_LIBM_E_SQRTF___IEEE754_SQRTF_13}
 *           1. Add @p 2 to @p q.
 *        3. Otherwise: @llrref{LLRQ_LIBM_E_SQRTF___IEEE754_SQRTF_14}
 *           1. Add @p{(q & 1)} to @p q.
 * 16. Set @p ix to @p{(q >> 1) + 0x3f000000}.
 *     @llrref{LLRQ_LIBM_E_SQRTF___IEEE754_SQRTF_15}
 * 17. Add @p{(int32_t)((uint32_t)m << 23)} to @p ix.
 *     @llrref{LLRQ_LIBM_E_SQRTF___IEEE754_SQRTF_15}
 * 18. Use the macro @p SET_FLOAT_WORD() with the arguments @p z and @p ix.
 *     @llrref{LLRQ_LIBM_E_SQRTF___IEEE754_SQRTF_15}
 * 19. Return @p z. @llrref{LLRQ_LIBM_E_SQRTF___IEEE754_SQRTF_15}
 *
 * @calls
 * None.
 */
float
__ieee754_sqrtf(float x)
{
	float z;
	int32_t sign = (int)0x80000000;
	int32_t ix,s,q,m,t,i;
	uint32_t r;

	GET_FLOAT_WORD(ix,x);

    /* take care of Inf and NaN */
	if((ix & 0x7f800000) == 0x7f800000) {
	    return x * x + x;		/* sqrt(NaN)=NaN, sqrt(+inf)=+inf
					   sqrt(-inf)=sNaN */
	}
    /* take care of zero */
	if(ix <= 0) {
	    if((ix & (~sign)) == 0) {
		return x;/* sqrt(+-0) = +-0 */
	    } else if(ix < 0) {
		return (x - x) / (x - x);		/* sqrt(-ve) = sNaN */
	    }
	}
    /* normalize x */
	m = (ix >> 23);
	if(m == 0) {				/* subnormal x */
	    for(i = 0;(ix & 0x00800000) == 0;i++) {
		ix <<= 1;
	    }
	    m -= i - 1;
	}
	m -= 127;	/* unbias exponent */
	ix = (ix & 0x007fffff) | 0x00800000;
	if(m & 1) {	/* odd m, double x to make it even */
	    ix += ix;
	}
	m >>= 1;	/* m = [m/2] */

    /* generate sqrt(x) bit by bit */
	ix += ix;
	q = s = 0;		/* q = sqrt(x) */
	r = 0x01000000;		/* r = moving bit from right to left */

	while(r != 0) {
	    t = s + r;
	    if(t <= ix) {
		s = t + r;
		ix -= t;
		q += r;
	    }
	    ix += ix;
	    r >>= 1;
	}

    /* use floating add to find out rounding direction */
	if(ix != 0) {
	    z = one - tiny; /* trigger inexact flag */
	    if (z >= one) {
	        z = one + tiny;
		if (z > one) {
		    q += 2;
		} else {
		    q += (q & 1);
		}
	    }
	}
	ix = (q >> 1) + 0x3f000000;
	ix += (int32_t)((uint32_t)m << 23);
	SET_FLOAT_WORD(z,ix);
	return z;
}
