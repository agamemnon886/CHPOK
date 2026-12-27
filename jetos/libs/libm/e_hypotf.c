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
 * Modified by Kirill Brazhnikov, 2026-12-17: __ieee754_hypotf() shifts the
 * exponent k as an unsigned number, (int32_t)((uint32_t)k<<23): it may be
 * negative, and a left shift of a negative number is undefined behaviour (the
 * sanitizer stopped there). Ported from FreeBSD's lib/msun/src/e_hypotf.c
 * (main, 2813ca7d2514): __ieee754_hypotf() scales by 2 raised to the power 68
 * and 126 with the right bits (0x22000000 and 0x7e800000; the old ones gave a
 * NaN for arguments above 2 raised to the power 50) and takes the magnitudes
 * with fabsf(), so the file includes <math.h>; fdlibm's a+b for a NaN is kept,
 * as FreeBSD's difference of the magnitudes raises the invalid exception for
 * two infinities; its Doxygen header and its high and low level requirements
 * are written anew.
 * Modified by Kirill Brazhnikov, 2026-12-24: one space on each side of the
 * binary operators, also in the code that the comments quote; the bodies of if,
 * else and loops are in braces.
 * Modified by Kirill Brazhnikov, 2026-12-27: the comments use the present names
 * of the libraries.
 * The modifications are distributed under the POK licence
 * (BSD-2-Clause, see POK-LICENSE).
 */

/* e_hypotf.c -- float version of e_hypot.c.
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
 * @p{__ieee754_hypotf()} of libm (fdlibm, from Sun Microsystems).
 */

#include <math.h>
#include "math_private.h"

/**
 * @funcname __ieee754_hypotf
 *
 * @description
 * Computes sqrt(x*x + y*y), without undue overflow or underflow, in float: the
 * IEEE 754 core of hypotf().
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
 * None.
 *
 * @locals
 * @table
 * @row{a, float, The magnitude of the larger argument, scaled}
 * @row{b, float, The magnitude of the smaller argument, scaled}
 * @row{ha, int32_t, The bits of a}
 * @row{hb, int32_t, The bits of b}
 * @row{j, int32_t, A temporary of the swap}
 * @row{k, int32_t, The power of 2 of the scaling}
 * @row{t1, float, The high part of a or 2a, then the scale factor}
 * @row{t2, float, The low part of a or 2a}
 * @row{w, float, a - b, then the result before the scaling}
 * @row{y2, float, The low part of b}
 * @row{yy1, float, The high part of b}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBM_E_HYPOTF___IEEE754_HYPOTF_01}: If @p x and @p y are finite
 *   and the square root of the sum of their squares is not greater than the
 *   largest finite float, @p{__ieee754_hypotf()} shall return that square root
 *   within 2 ulp of the exact value when the rounding direction is to nearest.
 *   @traced_from{SRQ_LIBM_POW_003, SRQ_LIBM_GEN_007}
 *   @traces_to{LLRQ_LIBM_E_HYPOTF___IEEE754_HYPOTF_01,
 *     LLRQ_LIBM_E_HYPOTF___IEEE754_HYPOTF_05,
 *     LLRQ_LIBM_E_HYPOTF___IEEE754_HYPOTF_06,
 *     LLRQ_LIBM_E_HYPOTF___IEEE754_HYPOTF_07,
 *     LLRQ_LIBM_E_HYPOTF___IEEE754_HYPOTF_08,
 *     LLRQ_LIBM_E_HYPOTF___IEEE754_HYPOTF_09,
 *     LLRQ_LIBM_E_HYPOTF___IEEE754_HYPOTF_10,
 *     LLRQ_LIBM_E_HYPOTF___IEEE754_HYPOTF_11,
 *     LLRQ_LIBM_E_HYPOTF___IEEE754_HYPOTF_12}
 * - @hlrid{HLRQ_LIBM_E_HYPOTF___IEEE754_HYPOTF_02}: If @p x or @p y is an
 *   infinity, @p{__ieee754_hypotf()} shall return +infinity, also if the other
 *   is a NaN.
 *   @traced_from{SRQ_LIBM_POW_003}
 *   @traces_to{LLRQ_LIBM_E_HYPOTF___IEEE754_HYPOTF_01,
 *     LLRQ_LIBM_E_HYPOTF___IEEE754_HYPOTF_02,
 *     LLRQ_LIBM_E_HYPOTF___IEEE754_HYPOTF_03,
 *     LLRQ_LIBM_E_HYPOTF___IEEE754_HYPOTF_04}
 * - @hlrid{HLRQ_LIBM_E_HYPOTF___IEEE754_HYPOTF_03}: If @p x or @p y is a NaN
 *   and neither is an infinity, @p{__ieee754_hypotf()} shall return a NaN.
 *   @traced_from{SRQ_LIBM_POW_003}
 *   @traces_to{LLRQ_LIBM_E_HYPOTF___IEEE754_HYPOTF_01,
 *     LLRQ_LIBM_E_HYPOTF___IEEE754_HYPOTF_02}
 * - @hlrid{HLRQ_LIBM_E_HYPOTF___IEEE754_HYPOTF_04}: If @p x and @p y are finite
 *   and the square root of the sum of their squares is greater than the largest
 *   finite float, @p{__ieee754_hypotf()} shall return @p{HUGE_VALF} and raise
 *   @p{FE_OVERFLOW}, when the rounding direction is to nearest.
 *   @traced_from{SRQ_LIBM_POW_003}
 *   @traces_to{LLRQ_LIBM_E_HYPOTF___IEEE754_HYPOTF_05,
 *     LLRQ_LIBM_E_HYPOTF___IEEE754_HYPOTF_09,
 *     LLRQ_LIBM_E_HYPOTF___IEEE754_HYPOTF_10,
 *     LLRQ_LIBM_E_HYPOTF___IEEE754_HYPOTF_11}
 * - @hlrid{HLRQ_LIBM_E_HYPOTF___IEEE754_HYPOTF_05}: If one of @p x and @p y is
 *   +0 or -0 and the other is finite, @p{__ieee754_hypotf()} shall return the
 *   magnitude of the other.
 *   @traced_from{SRQ_LIBM_POW_003}
 *   @traces_to{LLRQ_LIBM_E_HYPOTF___IEEE754_HYPOTF_01,
 *     LLRQ_LIBM_E_HYPOTF___IEEE754_HYPOTF_06,
 *     LLRQ_LIBM_E_HYPOTF___IEEE754_HYPOTF_12}
 *
 * @llr
 * - @llrid{LLRQ_LIBM_E_HYPOTF___IEEE754_HYPOTF_01}: If @p{ha - hb}, with @p ha
 *   and @p hb, the bitss of @p x and @p y without their sign bits and swapped
 *   if @p hb is greater than @p ha, so that @p a and @p b are the magnitudes of
 *   the larger and the smaller argument, is greater than @p{0xf000000},
 *   @p{__ieee754_hypotf()} shall return @p{a + b}.
 *   @traced_from{HLRQ_LIBM_E_HYPOTF___IEEE754_HYPOTF_01,
 *     HLRQ_LIBM_E_HYPOTF___IEEE754_HYPOTF_02,
 *     HLRQ_LIBM_E_HYPOTF___IEEE754_HYPOTF_03,
 *     HLRQ_LIBM_E_HYPOTF___IEEE754_HYPOTF_05}
 * - @llrid{LLRQ_LIBM_E_HYPOTF___IEEE754_HYPOTF_02}: If @p{ha - hb} is not
 *   greater than @p{0xf000000}, and @p ha is at least @p{0x7f800000} (@p a is
 *   an infinity or a NaN), @p{__ieee754_hypotf()} shall set @p w to @p{a + b}
 *   and return @p w.
 *   @traced_from{HLRQ_LIBM_E_HYPOTF___IEEE754_HYPOTF_02,
 *     HLRQ_LIBM_E_HYPOTF___IEEE754_HYPOTF_03}
 * - @llrid{LLRQ_LIBM_E_HYPOTF___IEEE754_HYPOTF_03}: If @p{ha - hb} is not
 *   greater than @p{0xf000000}, @p ha is at least @p{0x7f800000} and @p ha is
 *   @p{0x7f800000} (@p a is an infinity), @p{__ieee754_hypotf()} shall set @p w
 *   to @p a before it returns @p w.
 *   @traced_from{HLRQ_LIBM_E_HYPOTF___IEEE754_HYPOTF_02}
 * - @llrid{LLRQ_LIBM_E_HYPOTF___IEEE754_HYPOTF_04}: If @p{ha - hb} is not
 *   greater than @p{0xf000000}, @p ha is at least @p{0x7f800000} and @p hb is
 *   @p{0x7f800000} (@p b is an infinity), @p{__ieee754_hypotf()} shall set @p w
 *   to @p b before it returns @p w.
 *   @traced_from{HLRQ_LIBM_E_HYPOTF___IEEE754_HYPOTF_02}
 * - @llrid{LLRQ_LIBM_E_HYPOTF___IEEE754_HYPOTF_05}: If @p x and @p y are
 *   finite, @p{ha - hb} is not greater than @p{0xf000000} and @p ha is greater
 *   than @p{0x58800000} and less than @p{0x7f800000}, @p{__ieee754_hypotf()}
 *   shall subtract @p{0x22000000} from @p ha and @p hb, add 68 to @p k and set
 *   the bitss of @p a and @p b to @p ha and @p hb.
 *   @traced_from{HLRQ_LIBM_E_HYPOTF___IEEE754_HYPOTF_01,
 *     HLRQ_LIBM_E_HYPOTF___IEEE754_HYPOTF_04}
 * - @llrid{LLRQ_LIBM_E_HYPOTF___IEEE754_HYPOTF_06}: If @p x and @p y are
 *   finite, @p{ha - hb} is not greater than @p{0xf000000} and @p hb is less
 *   than @p{0x26800000} and not greater than @p{0x007fffff} and @p hb is 0 (@p
 *   b is 0), @p{__ieee754_hypotf()} shall return @p a.
 *   @traced_from{HLRQ_LIBM_E_HYPOTF___IEEE754_HYPOTF_01,
 *     HLRQ_LIBM_E_HYPOTF___IEEE754_HYPOTF_05}
 * - @llrid{LLRQ_LIBM_E_HYPOTF___IEEE754_HYPOTF_07}: If @p x and @p y are
 *   finite, @p{ha - hb} is not greater than @p{0xf000000} and @p hb is not
 *   greater than @p{0x007fffff} and @p hb is not 0 (@p b is subnormal),
 *   @p{__ieee754_hypotf()} shall multiply @p a and @p b by 2 raised to the
 *   power 126 and subtract 126 from @p k.
 *   @traced_from{HLRQ_LIBM_E_HYPOTF___IEEE754_HYPOTF_01}
 * - @llrid{LLRQ_LIBM_E_HYPOTF___IEEE754_HYPOTF_08}: If @p x and @p y are
 *   finite, @p{ha - hb} is not greater than @p{0xf000000} and @p hb is greater
 *   than @p{0x007fffff} and less than @p{0x26800000}, @p{__ieee754_hypotf()}
 *   shall add @p{0x22000000} to @p ha and @p hb, subtract 68 from @p k and set
 *   the bitss of @p a and @p b to @p ha and @p hb.
 *   @traced_from{HLRQ_LIBM_E_HYPOTF___IEEE754_HYPOTF_01}
 * - @llrid{LLRQ_LIBM_E_HYPOTF___IEEE754_HYPOTF_09}: If @p x and @p y are
 *   finite, @p{ha - hb} is not greater than @p{0xf000000} and @p b is not 0,
 *   and @p{a - b} is greater than @p b, @p{__ieee754_hypotf()} shall set @p w
 *   to @p{a - b}, @p t1 to the float of bits @p{ha & 0xfffff000} and @p t2 to
 *   @p{a - t1}, call @p{__ieee754_sqrtf()} once with @p{t1 * t1 - (b * (-b) -
 *   t2 * (a + t1))} and set @p w to the result.
 *   @traced_from{HLRQ_LIBM_E_HYPOTF___IEEE754_HYPOTF_01,
 *     HLRQ_LIBM_E_HYPOTF___IEEE754_HYPOTF_04}
 * - @llrid{LLRQ_LIBM_E_HYPOTF___IEEE754_HYPOTF_10}: If @p x and @p y are
 *   finite, @p{ha - hb} is not greater than @p{0xf000000} and @p b is not 0,
 *   and @p{a - b} is not greater than @p b, @p{__ieee754_hypotf()} shall set
 *   @p w to @p{a - b}, double @p a, set @p yy1 to the float of bits @p{hb &
 *   0xfffff000}, @p y2 to @p{b - yy1}, @p t1 to the float of bits @p{(ha +
 *   0x00800000) & 0xfffff000} and @p t2 to @p{a - t1}, call
 *   @p{__ieee754_sqrtf()} once with @p{t1 * yy1 - (w * (-w) - (t1 * y2 + t2 *
 *   b))} and set @p w to the result.
 *   @traced_from{HLRQ_LIBM_E_HYPOTF___IEEE754_HYPOTF_01,
 *     HLRQ_LIBM_E_HYPOTF___IEEE754_HYPOTF_04}
 * - @llrid{LLRQ_LIBM_E_HYPOTF___IEEE754_HYPOTF_11}: If @p x and @p y are
 *   finite, @p{ha - hb} is not greater than @p{0xf000000}, @p b is not 0 and
 *   @p k is not 0, @p{__ieee754_hypotf()} shall return @p{t1 * w}, with @p t1
 *   the float of bits @p{(127 + k) << 23}.
 *   @traced_from{HLRQ_LIBM_E_HYPOTF___IEEE754_HYPOTF_01,
 *     HLRQ_LIBM_E_HYPOTF___IEEE754_HYPOTF_04}
 * - @llrid{LLRQ_LIBM_E_HYPOTF___IEEE754_HYPOTF_12}: If @p x and @p y are
 *   finite, @p{ha - hb} is not greater than @p{0xf000000}, @p b is not 0 and
 *   @p k is 0, @p{__ieee754_hypotf()} shall return @p w.
 *   @traced_from{HLRQ_LIBM_E_HYPOTF___IEEE754_HYPOTF_01,
 *     HLRQ_LIBM_E_HYPOTF___IEEE754_HYPOTF_05}
 *
 * @design
 * 1. Use the macro @p GET_FLOAT_WORD() with the arguments @p ha and @p x.
 *    @llrref{LLRQ_LIBM_E_HYPOTF___IEEE754_HYPOTF_01},
 *    @llrref{LLRQ_LIBM_E_HYPOTF___IEEE754_HYPOTF_02},
 *    @llrref{LLRQ_LIBM_E_HYPOTF___IEEE754_HYPOTF_03},
 *    @llrref{LLRQ_LIBM_E_HYPOTF___IEEE754_HYPOTF_04},
 *    @llrref{LLRQ_LIBM_E_HYPOTF___IEEE754_HYPOTF_05},
 *    @llrref{LLRQ_LIBM_E_HYPOTF___IEEE754_HYPOTF_06},
 *    @llrref{LLRQ_LIBM_E_HYPOTF___IEEE754_HYPOTF_07},
 *    @llrref{LLRQ_LIBM_E_HYPOTF___IEEE754_HYPOTF_08},
 *    @llrref{LLRQ_LIBM_E_HYPOTF___IEEE754_HYPOTF_09},
 *    @llrref{LLRQ_LIBM_E_HYPOTF___IEEE754_HYPOTF_10},
 *    @llrref{LLRQ_LIBM_E_HYPOTF___IEEE754_HYPOTF_11},
 *    @llrref{LLRQ_LIBM_E_HYPOTF___IEEE754_HYPOTF_12}
 * 2. Keep only the bits @p{0x7fffffff} of @p ha.
 *    @llrref{LLRQ_LIBM_E_HYPOTF___IEEE754_HYPOTF_01},
 *    @llrref{LLRQ_LIBM_E_HYPOTF___IEEE754_HYPOTF_02},
 *    @llrref{LLRQ_LIBM_E_HYPOTF___IEEE754_HYPOTF_03},
 *    @llrref{LLRQ_LIBM_E_HYPOTF___IEEE754_HYPOTF_04},
 *    @llrref{LLRQ_LIBM_E_HYPOTF___IEEE754_HYPOTF_05},
 *    @llrref{LLRQ_LIBM_E_HYPOTF___IEEE754_HYPOTF_06},
 *    @llrref{LLRQ_LIBM_E_HYPOTF___IEEE754_HYPOTF_07},
 *    @llrref{LLRQ_LIBM_E_HYPOTF___IEEE754_HYPOTF_08},
 *    @llrref{LLRQ_LIBM_E_HYPOTF___IEEE754_HYPOTF_09},
 *    @llrref{LLRQ_LIBM_E_HYPOTF___IEEE754_HYPOTF_10},
 *    @llrref{LLRQ_LIBM_E_HYPOTF___IEEE754_HYPOTF_11},
 *    @llrref{LLRQ_LIBM_E_HYPOTF___IEEE754_HYPOTF_12}
 * 3. Use the macro @p GET_FLOAT_WORD() with the arguments @p hb and @p y.
 *    @llrref{LLRQ_LIBM_E_HYPOTF___IEEE754_HYPOTF_01},
 *    @llrref{LLRQ_LIBM_E_HYPOTF___IEEE754_HYPOTF_02},
 *    @llrref{LLRQ_LIBM_E_HYPOTF___IEEE754_HYPOTF_03},
 *    @llrref{LLRQ_LIBM_E_HYPOTF___IEEE754_HYPOTF_04},
 *    @llrref{LLRQ_LIBM_E_HYPOTF___IEEE754_HYPOTF_05},
 *    @llrref{LLRQ_LIBM_E_HYPOTF___IEEE754_HYPOTF_06},
 *    @llrref{LLRQ_LIBM_E_HYPOTF___IEEE754_HYPOTF_07},
 *    @llrref{LLRQ_LIBM_E_HYPOTF___IEEE754_HYPOTF_08},
 *    @llrref{LLRQ_LIBM_E_HYPOTF___IEEE754_HYPOTF_09},
 *    @llrref{LLRQ_LIBM_E_HYPOTF___IEEE754_HYPOTF_10},
 *    @llrref{LLRQ_LIBM_E_HYPOTF___IEEE754_HYPOTF_11},
 *    @llrref{LLRQ_LIBM_E_HYPOTF___IEEE754_HYPOTF_12}
 * 4. Keep only the bits @p{0x7fffffff} of @p hb.
 *    @llrref{LLRQ_LIBM_E_HYPOTF___IEEE754_HYPOTF_01},
 *    @llrref{LLRQ_LIBM_E_HYPOTF___IEEE754_HYPOTF_02},
 *    @llrref{LLRQ_LIBM_E_HYPOTF___IEEE754_HYPOTF_03},
 *    @llrref{LLRQ_LIBM_E_HYPOTF___IEEE754_HYPOTF_04},
 *    @llrref{LLRQ_LIBM_E_HYPOTF___IEEE754_HYPOTF_05},
 *    @llrref{LLRQ_LIBM_E_HYPOTF___IEEE754_HYPOTF_06},
 *    @llrref{LLRQ_LIBM_E_HYPOTF___IEEE754_HYPOTF_07},
 *    @llrref{LLRQ_LIBM_E_HYPOTF___IEEE754_HYPOTF_08},
 *    @llrref{LLRQ_LIBM_E_HYPOTF___IEEE754_HYPOTF_09},
 *    @llrref{LLRQ_LIBM_E_HYPOTF___IEEE754_HYPOTF_10},
 *    @llrref{LLRQ_LIBM_E_HYPOTF___IEEE754_HYPOTF_11},
 *    @llrref{LLRQ_LIBM_E_HYPOTF___IEEE754_HYPOTF_12}
 * 5. If @p hb is greater than @p ha:
 *    @llrref{LLRQ_LIBM_E_HYPOTF___IEEE754_HYPOTF_01},
 *    @llrref{LLRQ_LIBM_E_HYPOTF___IEEE754_HYPOTF_02},
 *    @llrref{LLRQ_LIBM_E_HYPOTF___IEEE754_HYPOTF_03},
 *    @llrref{LLRQ_LIBM_E_HYPOTF___IEEE754_HYPOTF_04},
 *    @llrref{LLRQ_LIBM_E_HYPOTF___IEEE754_HYPOTF_05},
 *    @llrref{LLRQ_LIBM_E_HYPOTF___IEEE754_HYPOTF_06},
 *    @llrref{LLRQ_LIBM_E_HYPOTF___IEEE754_HYPOTF_07},
 *    @llrref{LLRQ_LIBM_E_HYPOTF___IEEE754_HYPOTF_08},
 *    @llrref{LLRQ_LIBM_E_HYPOTF___IEEE754_HYPOTF_09},
 *    @llrref{LLRQ_LIBM_E_HYPOTF___IEEE754_HYPOTF_10},
 *    @llrref{LLRQ_LIBM_E_HYPOTF___IEEE754_HYPOTF_11},
 *    @llrref{LLRQ_LIBM_E_HYPOTF___IEEE754_HYPOTF_12}
 *    1. Set @p a to @p y.
 *    2. Set @p b to @p x.
 *    3. Set @p j to @p ha.
 *    4. Set @p ha to @p hb.
 *    5. Set @p hb to @p j.
 * 6. Otherwise: @llrref{LLRQ_LIBM_E_HYPOTF___IEEE754_HYPOTF_01},
 *    @llrref{LLRQ_LIBM_E_HYPOTF___IEEE754_HYPOTF_02},
 *    @llrref{LLRQ_LIBM_E_HYPOTF___IEEE754_HYPOTF_03},
 *    @llrref{LLRQ_LIBM_E_HYPOTF___IEEE754_HYPOTF_04},
 *    @llrref{LLRQ_LIBM_E_HYPOTF___IEEE754_HYPOTF_05},
 *    @llrref{LLRQ_LIBM_E_HYPOTF___IEEE754_HYPOTF_06},
 *    @llrref{LLRQ_LIBM_E_HYPOTF___IEEE754_HYPOTF_07},
 *    @llrref{LLRQ_LIBM_E_HYPOTF___IEEE754_HYPOTF_08},
 *    @llrref{LLRQ_LIBM_E_HYPOTF___IEEE754_HYPOTF_09},
 *    @llrref{LLRQ_LIBM_E_HYPOTF___IEEE754_HYPOTF_10},
 *    @llrref{LLRQ_LIBM_E_HYPOTF___IEEE754_HYPOTF_11},
 *    @llrref{LLRQ_LIBM_E_HYPOTF___IEEE754_HYPOTF_12}
 *    1. Set @p a to @p x.
 *    2. Set @p b to @p y.
 * 7. Call @p fabsf() with the argument @p a, and store the result in @p a.
 *    @llrref{LLRQ_LIBM_E_HYPOTF___IEEE754_HYPOTF_01},
 *    @llrref{LLRQ_LIBM_E_HYPOTF___IEEE754_HYPOTF_02},
 *    @llrref{LLRQ_LIBM_E_HYPOTF___IEEE754_HYPOTF_03},
 *    @llrref{LLRQ_LIBM_E_HYPOTF___IEEE754_HYPOTF_04},
 *    @llrref{LLRQ_LIBM_E_HYPOTF___IEEE754_HYPOTF_05},
 *    @llrref{LLRQ_LIBM_E_HYPOTF___IEEE754_HYPOTF_06},
 *    @llrref{LLRQ_LIBM_E_HYPOTF___IEEE754_HYPOTF_07},
 *    @llrref{LLRQ_LIBM_E_HYPOTF___IEEE754_HYPOTF_08},
 *    @llrref{LLRQ_LIBM_E_HYPOTF___IEEE754_HYPOTF_09},
 *    @llrref{LLRQ_LIBM_E_HYPOTF___IEEE754_HYPOTF_10},
 *    @llrref{LLRQ_LIBM_E_HYPOTF___IEEE754_HYPOTF_11},
 *    @llrref{LLRQ_LIBM_E_HYPOTF___IEEE754_HYPOTF_12}
 * 8. Call @p fabsf() with the argument @p b, and store the result in @p b.
 *    @llrref{LLRQ_LIBM_E_HYPOTF___IEEE754_HYPOTF_01},
 *    @llrref{LLRQ_LIBM_E_HYPOTF___IEEE754_HYPOTF_02},
 *    @llrref{LLRQ_LIBM_E_HYPOTF___IEEE754_HYPOTF_03},
 *    @llrref{LLRQ_LIBM_E_HYPOTF___IEEE754_HYPOTF_04},
 *    @llrref{LLRQ_LIBM_E_HYPOTF___IEEE754_HYPOTF_05},
 *    @llrref{LLRQ_LIBM_E_HYPOTF___IEEE754_HYPOTF_06},
 *    @llrref{LLRQ_LIBM_E_HYPOTF___IEEE754_HYPOTF_07},
 *    @llrref{LLRQ_LIBM_E_HYPOTF___IEEE754_HYPOTF_08},
 *    @llrref{LLRQ_LIBM_E_HYPOTF___IEEE754_HYPOTF_09},
 *    @llrref{LLRQ_LIBM_E_HYPOTF___IEEE754_HYPOTF_10},
 *    @llrref{LLRQ_LIBM_E_HYPOTF___IEEE754_HYPOTF_11},
 *    @llrref{LLRQ_LIBM_E_HYPOTF___IEEE754_HYPOTF_12}
 * 9. If @p{(ha - hb)} is greater than @p{0xf000000}:
 *    @llrref{LLRQ_LIBM_E_HYPOTF___IEEE754_HYPOTF_01}
 *    1. Return @p{a + b}.
 * 10. Set @p k to @p 0. @llrref{LLRQ_LIBM_E_HYPOTF___IEEE754_HYPOTF_02},
 *     @llrref{LLRQ_LIBM_E_HYPOTF___IEEE754_HYPOTF_03},
 *     @llrref{LLRQ_LIBM_E_HYPOTF___IEEE754_HYPOTF_04},
 *     @llrref{LLRQ_LIBM_E_HYPOTF___IEEE754_HYPOTF_05},
 *     @llrref{LLRQ_LIBM_E_HYPOTF___IEEE754_HYPOTF_06},
 *     @llrref{LLRQ_LIBM_E_HYPOTF___IEEE754_HYPOTF_07},
 *     @llrref{LLRQ_LIBM_E_HYPOTF___IEEE754_HYPOTF_08},
 *     @llrref{LLRQ_LIBM_E_HYPOTF___IEEE754_HYPOTF_09},
 *     @llrref{LLRQ_LIBM_E_HYPOTF___IEEE754_HYPOTF_10},
 *     @llrref{LLRQ_LIBM_E_HYPOTF___IEEE754_HYPOTF_11},
 *     @llrref{LLRQ_LIBM_E_HYPOTF___IEEE754_HYPOTF_12}
 * 11. If @p ha is greater than @p{0x58800000}:
 *     @llrref{LLRQ_LIBM_E_HYPOTF___IEEE754_HYPOTF_02},
 *     @llrref{LLRQ_LIBM_E_HYPOTF___IEEE754_HYPOTF_03},
 *     @llrref{LLRQ_LIBM_E_HYPOTF___IEEE754_HYPOTF_04},
 *     @llrref{LLRQ_LIBM_E_HYPOTF___IEEE754_HYPOTF_05}
 *     1. If @p ha is greater than or equal to @p{0x7f800000}:
 *        @llrref{LLRQ_LIBM_E_HYPOTF___IEEE754_HYPOTF_02},
 *        @llrref{LLRQ_LIBM_E_HYPOTF___IEEE754_HYPOTF_03},
 *        @llrref{LLRQ_LIBM_E_HYPOTF___IEEE754_HYPOTF_04}
 *        1. Set @p w to @p{a + b}.
 *           @llrref{LLRQ_LIBM_E_HYPOTF___IEEE754_HYPOTF_02}
 *        2. If @p ha is equal to @p{0x7f800000}:
 *           @llrref{LLRQ_LIBM_E_HYPOTF___IEEE754_HYPOTF_03}
 *           1. Set @p w to @p a.
 *        3. If @p hb is equal to @p{0x7f800000}:
 *           @llrref{LLRQ_LIBM_E_HYPOTF___IEEE754_HYPOTF_04}
 *           1. Set @p w to @p b.
 *        4. Return @p w. @llrref{LLRQ_LIBM_E_HYPOTF___IEEE754_HYPOTF_02}
 *     2. Subtract @p{0x22000000} from @p ha.
 *        @llrref{LLRQ_LIBM_E_HYPOTF___IEEE754_HYPOTF_05}
 *     3. Subtract @p{0x22000000} from @p hb.
 *        @llrref{LLRQ_LIBM_E_HYPOTF___IEEE754_HYPOTF_05}
 *     4. Add @p 68 to @p k. @llrref{LLRQ_LIBM_E_HYPOTF___IEEE754_HYPOTF_05}
 *     5. Use the macro @p SET_FLOAT_WORD() with the arguments @p a and @p ha.
 *        @llrref{LLRQ_LIBM_E_HYPOTF___IEEE754_HYPOTF_05}
 *     6. Use the macro @p SET_FLOAT_WORD() with the arguments @p b and @p hb.
 *        @llrref{LLRQ_LIBM_E_HYPOTF___IEEE754_HYPOTF_05}
 * 12. If @p hb is less than @p{0x26800000}:
 *     @llrref{LLRQ_LIBM_E_HYPOTF___IEEE754_HYPOTF_06},
 *     @llrref{LLRQ_LIBM_E_HYPOTF___IEEE754_HYPOTF_07},
 *     @llrref{LLRQ_LIBM_E_HYPOTF___IEEE754_HYPOTF_08}
 *     1. If @p hb is less than or equal to @p{0x007fffff}:
 *        @llrref{LLRQ_LIBM_E_HYPOTF___IEEE754_HYPOTF_06},
 *        @llrref{LLRQ_LIBM_E_HYPOTF___IEEE754_HYPOTF_07}
 *        1. If @p hb is equal to @p 0:
 *           @llrref{LLRQ_LIBM_E_HYPOTF___IEEE754_HYPOTF_06}
 *           1. Return @p a.
 *        2. Use the macro @p SET_FLOAT_WORD() with the arguments @p t1 and
 *           @p{0x7e800000}. @llrref{LLRQ_LIBM_E_HYPOTF___IEEE754_HYPOTF_07}
 *        3. Multiply @p b by @p t1.
 *           @llrref{LLRQ_LIBM_E_HYPOTF___IEEE754_HYPOTF_07}
 *        4. Multiply @p a by @p t1.
 *           @llrref{LLRQ_LIBM_E_HYPOTF___IEEE754_HYPOTF_07}
 *        5. Subtract @p 126 from @p k.
 *           @llrref{LLRQ_LIBM_E_HYPOTF___IEEE754_HYPOTF_07}
 *     2. Otherwise: @llrref{LLRQ_LIBM_E_HYPOTF___IEEE754_HYPOTF_08}
 *        1. Add @p{0x22000000} to @p ha.
 *        2. Add @p{0x22000000} to @p hb.
 *        3. Subtract @p 68 from @p k.
 *        4. Use the macro @p SET_FLOAT_WORD() with the arguments @p a and
 *           @p ha.
 *        5. Use the macro @p SET_FLOAT_WORD() with the arguments @p b and
 *           @p hb.
 * 13. Set @p w to @p{a - b}. @llrref{LLRQ_LIBM_E_HYPOTF___IEEE754_HYPOTF_09},
 *     @llrref{LLRQ_LIBM_E_HYPOTF___IEEE754_HYPOTF_10}
 * 14. If @p w is greater than @p b:
 *     @llrref{LLRQ_LIBM_E_HYPOTF___IEEE754_HYPOTF_09}
 *     1. Use the macro @p SET_FLOAT_WORD() with the arguments @p t1 and
 *        @p{ha & 0xfffff000}.
 *     2. Set @p t2 to @p{a - t1}.
 *     3. Call @p{__ieee754_sqrtf()} with the argument
 *        @p{t1 * t1 - (b * (-b) - t2 * (a + t1))}, and store the result in
 *        @p w.
 * 15. Otherwise: @llrref{LLRQ_LIBM_E_HYPOTF___IEEE754_HYPOTF_10}
 *     1. Set @p a to @p{a + a}.
 *     2. Use the macro @p SET_FLOAT_WORD() with the arguments @p yy1 and
 *        @p{hb & 0xfffff000}.
 *     3. Set @p y2 to @p{b - yy1}.
 *     4. Use the macro @p SET_FLOAT_WORD() with the arguments @p t1 and
 *        @p{(ha + 0x00800000) & 0xfffff000}.
 *     5. Set @p t2 to @p{a - t1}.
 *     6. Call @p{__ieee754_sqrtf()} with the argument
 *        @p{t1 * yy1 - (w * (-w) - (t1 * y2 + t2 * b))}, and store the result
 *        in @p w.
 * 16. If @p k is not equal to @p 0:
 *     @llrref{LLRQ_LIBM_E_HYPOTF___IEEE754_HYPOTF_11}
 *     1. Use the macro @p SET_FLOAT_WORD() with the arguments @p t1 and
 *        @p{(127 + k) << 23}.
 *     2. Return @p{t1 * w}.
 * 17. Otherwise: @llrref{LLRQ_LIBM_E_HYPOTF___IEEE754_HYPOTF_12}
 *     1. Return @p w.
 *
 * @calls
 * - fabsf()
 * - `__ieee754_sqrtf()`
 */
float
__ieee754_hypotf(float x, float y)
{
	float a,b,t1,t2,yy1,y2,w;
	int32_t j,k,ha,hb;

	GET_FLOAT_WORD(ha,x);
	ha &= 0x7fffffff;
	GET_FLOAT_WORD(hb,y);
	hb &= 0x7fffffff;
	if(hb > ha) {a = y;b = x;j = ha; ha = hb;hb = j;} else {a = x;b = y;}
	a = fabsf(a);
	b = fabsf(b);
	if((ha - hb) > 0xf000000) {return a + b;} /* x/y > 2**30 */
	k = 0;
	if(ha > 0x58800000) {	/* a>2**50 */
	   if(ha >= 0x7f800000) {	/* Inf or NaN */
	       w = a + b;			/* for sNaN */
	       if(ha == 0x7f800000) {
		   w = a;
	       }
	       if(hb == 0x7f800000) {
		   w = b;
	       }
	       return w;
	   }
	   /* scale a and b by 2**-68 */
	   ha -= 0x22000000; hb -= 0x22000000;	k += 68;
	   SET_FLOAT_WORD(a,ha);
	   SET_FLOAT_WORD(b,hb);
	}
	if(hb < 0x26800000) {	/* b < 2**-50 */
	    if(hb <= 0x007fffff) {	/* subnormal b or 0 */
	        if(hb == 0) {
		    return a;
		}
		SET_FLOAT_WORD(t1,0x7e800000);	/* t1=2^126 */
		b *= t1;
		a *= t1;
		k -= 126;
	    } else {		/* scale a and b by 2^68 */
	        ha += 0x22000000; 	/* a *= 2^68 */
		hb += 0x22000000;	/* b *= 2^68 */
		k -= 68;
		SET_FLOAT_WORD(a,ha);
		SET_FLOAT_WORD(b,hb);
	    }
	}
    /* medium size a and b */
	w = a - b;
	if (w > b) {
	    SET_FLOAT_WORD(t1,ha & 0xfffff000);
	    t2 = a - t1;
	    w = __ieee754_sqrtf(t1 * t1 - (b * (-b) - t2 * (a + t1)));
	} else {
	    a = a + a;
	    SET_FLOAT_WORD(yy1,hb & 0xfffff000);
	    y2 = b - yy1;
	    SET_FLOAT_WORD(t1,(ha + 0x00800000) & 0xfffff000);
	    t2 = a - t1;
	    w = __ieee754_sqrtf(t1 * yy1 - (w * (-w) - (t1 * y2 + t2 * b)));
	}
	if(k != 0) {
	    SET_FLOAT_WORD(t1,(127 + k) << 23);
	    return t1 * w;
	} else {
	    return w;
	}
}
