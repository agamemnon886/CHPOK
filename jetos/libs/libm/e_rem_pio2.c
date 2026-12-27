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
 * Modified by Kirill Brazhnikov, 2026-12-16: __kernel_rem_pio2() has its own
 * table of the bits of 2/pi, so two_over_pi[] is removed and the call has one
 * argument less; high and low level requirements of __ieee754_rem_pio2().
 * Modified by Kirill Brazhnikov, 2026-12-18: e0 is shifted as an unsigned
 * number when the high word of z is set (e0 is negative for an x below 2 raised
 * to the power 23, and shifting a negative int is undefined).
 * Modified by Kirill Brazhnikov, 2026-12-24: one space on each side of the
 * binary operators, also in the code that the comments quote; the bodies of if,
 * else and loops are in braces.
 * Modified by Kirill Brazhnikov, 2026-12-27: the comments use the present names
 * of the libraries.
 * The modifications are distributed under the POK licence
 * (BSD-2-Clause, see POK-LICENSE).
 */

/* @(#)e_rem_pio2.c 5.1 93/09/24 */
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
 * @p{__ieee754_rem_pio2()} of libm (fdlibm, from Sun Microsystems).
 */
/* __ieee754_rem_pio2(x,y)
 *
 * return the remainder of x rem pi/2 in y[0]+y[1]
 * use __kernel_rem_pio2()
 */

#include <math.h>
#include "math_private.h"

static const int32_t npio2_hw[] = {
0x3FF921FB, 0x400921FB, 0x4012D97C, 0x401921FB, 0x401F6A7A, 0x4022D97C,
0x4025FDBB, 0x402921FB, 0x402C463A, 0x402F6A7A, 0x4031475C, 0x4032D97C,
0x40346B9C, 0x4035FDBB, 0x40378FDB, 0x403921FB, 0x403AB41B, 0x403C463A,
0x403DD85A, 0x403F6A7A, 0x40407E4C, 0x4041475C, 0x4042106C, 0x4042D97C,
0x4043A28C, 0x40446B9C, 0x404534AC, 0x4045FDBB, 0x4046C6CB, 0x40478FDB,
0x404858EB, 0x404921FB,
};

/*
 * invpio2:  53 bits of 2/pi
 * pio2_1:   first  33 bit of pi/2
 * pio2_1t:  pi/2 - pio2_1
 * pio2_2:   second 33 bit of pi/2
 * pio2_2t:  pi/2 - (pio2_1+pio2_2)
 * pio2_3:   third  33 bit of pi/2
 * pio2_3t:  pi/2 - (pio2_1+pio2_2+pio2_3)
 */

static const double
zero = 0.00000000000000000000e+00, /* 0x00000000, 0x00000000 */
half = 5.00000000000000000000e-01, /* 0x3FE00000, 0x00000000 */
two24 = 1.67772160000000000000e+07, /* 0x41700000, 0x00000000 */
invpio2 = 6.36619772367581382433e-01, /* 0x3FE45F30, 0x6DC9C883 */
pio2_1 = 1.57079632673412561417e+00, /* 0x3FF921FB, 0x54400000 */
pio2_1t = 6.07710050650619224932e-11, /* 0x3DD0B461, 0x1A626331 */
pio2_2 = 6.07710050630396597660e-11, /* 0x3DD0B461, 0x1A600000 */
pio2_2t = 2.02226624879595063154e-21, /* 0x3BA3198A, 0x2E037073 */
pio2_3 = 2.02226624871116645580e-21, /* 0x3BA3198A, 0x2E000000 */
pio2_3t = 8.47842766036889956997e-32; /* 0x397B839A, 0x252049C1 */

/**
 * @funcname __ieee754_rem_pio2
 *
 * @description
 * Reduces x modulo pi/2: x - n*pi/2 as the sum y[0] + y[1].
 *
 * @params
 * @table
 * @row{x, double, [in] The argument.}
 * @row{y, double *, [in,out] Where the reduced argument is stored.}
 * @endtable
 *
 * @return n (modulo 8).
 *
 * @globals
 * @table
 * @row{half, const double, A constant of the algorithm}
 * @row{invpio2, const double, A constant of the algorithm}
 * @row{npio2_hw, const int32_t[32], A constant of the algorithm}
 * @row{pio2_1, const double, A constant of the algorithm}
 * @row{pio2_1t, const double, A constant of the algorithm}
 * @row{pio2_2, const double, A constant of the algorithm}
 * @row{pio2_2t, const double, A constant of the algorithm}
 * @row{pio2_3, const double, A constant of the algorithm}
 * @row{pio2_3t, const double, A constant of the algorithm}
 * @row{two24, const double, A constant of the algorithm}
 * @row{zero, const double, A constant of the algorithm}
 * @endtable
 *
 * @locals
 * @table
 * @row{e0, int32_t, A temporary of the computation}
 * @row{fn, double, A temporary of the computation}
 * @row{high, uint32_t, The high word of y[0]}
 * @row{hx, int32_t, The high word of x}
 * @row{i, int32_t, A temporary of the computation}
 * @row{ix, int32_t, The high word of x without the sign bit}
 * @row{j, int32_t, A temporary of the computation}
 * @row{low, uint32_t, The low word of x}
 * @row{n, int32_t, A temporary of the computation}
 * @row{nx, int32_t, A temporary of the computation}
 * @row{r, double, A temporary of the computation}
 * @row{t, double, A temporary of the computation}
 * @row{tx, double[3], A temporary of the computation}
 * @row{w, double, A temporary of the computation}
 * @row{z, double, A temporary of the computation}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBM_E_REM_PIO2___IEEE754_REM_PIO2_01}: If the magnitude of
 *   @p x is less than 0x1.921fcp-1 (just above pi/4), @p{__ieee754_rem_pio2()}
 *   shall store @p x in @p{y[0]} and 0 in @p{y[1]}, and return 0.
 *   @traced_from{SRQ_LIBM_TRIG_005, SRQ_LIBM_TRIG_006, SRQ_LIBM_TRIG_007}
 *   @traces_to{LLRQ_LIBM_E_REM_PIO2___IEEE754_REM_PIO2_01}
 * - @hlrid{HLRQ_LIBM_E_REM_PIO2___IEEE754_REM_PIO2_02}: If @p x is finite and
 *   its magnitude is at least 0x1.921fcp-1, @p{__ieee754_rem_pio2()} shall
 *   return an integer @p n whose last three bits are those of an integer
 *   nearest to @p x divided by pi/2, and store in @p{y[0]} the remainder @p x -
 *   @p n*pi/2 rounded to a double and in @p{y[1]} the remainder minus @p{y[0]},
 *   rounded to a double.
 *   @traced_from{SRQ_LIBM_TRIG_005, SRQ_LIBM_TRIG_006, SRQ_LIBM_TRIG_007}
 *   @traces_to{LLRQ_LIBM_E_REM_PIO2___IEEE754_REM_PIO2_02,
 *     LLRQ_LIBM_E_REM_PIO2___IEEE754_REM_PIO2_03,
 *     LLRQ_LIBM_E_REM_PIO2___IEEE754_REM_PIO2_04,
 *     LLRQ_LIBM_E_REM_PIO2___IEEE754_REM_PIO2_05,
 *     LLRQ_LIBM_E_REM_PIO2___IEEE754_REM_PIO2_06,
 *     LLRQ_LIBM_E_REM_PIO2___IEEE754_REM_PIO2_07,
 *     LLRQ_LIBM_E_REM_PIO2___IEEE754_REM_PIO2_09}
 * - @hlrid{HLRQ_LIBM_E_REM_PIO2___IEEE754_REM_PIO2_03}: If @p x is an infinity
 *   or a NaN, @p{__ieee754_rem_pio2()} shall store a NaN in @p{y[0]} and
 *   @p{y[1]} and return 0, raising @p{FE_INVALID} if @p x is an infinity.
 *   @traced_from{SRQ_LIBM_TRIG_005, SRQ_LIBM_TRIG_006, SRQ_LIBM_TRIG_007}
 *   @traces_to{LLRQ_LIBM_E_REM_PIO2___IEEE754_REM_PIO2_08}
 *
 * @llr
 * - @llrid{LLRQ_LIBM_E_REM_PIO2___IEEE754_REM_PIO2_01}: If @p ix, the high word
 *   of @p x without its sign bit, is not greater than @p{0x3fe921fb},
 *   @p{__ieee754_rem_pio2()} shall set @p{y[0]} to @p x and @p{y[1]} to 0, and
 *   return 0.
 *   @traced_from{HLRQ_LIBM_E_REM_PIO2___IEEE754_REM_PIO2_01}
 * - @llrid{LLRQ_LIBM_E_REM_PIO2___IEEE754_REM_PIO2_02}: If @p ix is greater
 *   than @p{0x3fe921fb} and less than @p{0x4002d97c} and @p hx is greater than
 *   0, @p{__ieee754_rem_pio2()} shall set @p z to @p{x - pio2_1}, @p{y[0]} to
 *   @p{z - pio2_1t} and @p{y[1]} to @p{(z - y[0]) - pio2_1t} if @p ix is not
 *   @p{0x3ff921fb}, and @p z to @p{x - pio2_1 - pio2_2}, @p{y[0]} to @p{z -
 *   pio2_2t} and @p{y[1]} to @p{(z - y[0]) - pio2_2t} if it is, and return 1.
 *   @traced_from{HLRQ_LIBM_E_REM_PIO2___IEEE754_REM_PIO2_02}
 * - @llrid{LLRQ_LIBM_E_REM_PIO2___IEEE754_REM_PIO2_03}: If @p ix is greater
 *   than @p{0x3fe921fb} and less than @p{0x4002d97c} and @p hx is not greater
 *   than 0, @p{__ieee754_rem_pio2()} shall set @p z to @p{x + pio2_1}, @p{y[0]}
 *   to @p{z + pio2_1t} and @p{y[1]} to @p{(z - y[0]) + pio2_1t} if @p ix is not
 *   @p{0x3ff921fb}, and @p z to @p{x + pio2_1 + pio2_2}, @p{y[0]} to @p{z +
 *   pio2_2t} and @p{y[1]} to @p{(z - y[0]) + pio2_2t} if it is, and return -1.
 *   @traced_from{HLRQ_LIBM_E_REM_PIO2___IEEE754_REM_PIO2_02}
 * - @llrid{LLRQ_LIBM_E_REM_PIO2___IEEE754_REM_PIO2_04}: If @p ix is at least
 *   @p{0x4002d97c} and not greater than @p{0x413921fb},
 *   @p{__ieee754_rem_pio2()} shall call @p fabs() once with @p x and set @p n
 *   to the result of @p{(int32_t) (t * invpio2 + half)}, @p t the magnitude of
 *   @p x, @p r to @p{t - n * pio2_1}, @p w to @p{n * pio2_1t} and @p{y[0]} to
 *   @p{r - w}.
 *   @traced_from{HLRQ_LIBM_E_REM_PIO2___IEEE754_REM_PIO2_02}
 * - @llrid{LLRQ_LIBM_E_REM_PIO2___IEEE754_REM_PIO2_05}: If @p ix is at least
 *   @p{0x4002d97c} and not greater than @p{0x413921fb}, @p n is at least 32 or
 *   @p ix is @p{npio2_hw[n - 1]}, and the exponent of @p{y[0]} is more than 16
 *   below that of @p x, @p{__ieee754_rem_pio2()} shall set @p t to @p r, @p r
 *   to @p{t - n * pio2_2}, @p w to @p{n * pio2_2t - ((t - r) - n * pio2_2)} and
 *   @p{y[0]} to @p{r - w}.
 *   @traced_from{HLRQ_LIBM_E_REM_PIO2___IEEE754_REM_PIO2_02}
 * - @llrid{LLRQ_LIBM_E_REM_PIO2___IEEE754_REM_PIO2_06}: If, after the second
 *   step, the exponent of @p{y[0]} is more than 49 below that of @p x,
 *   @p{__ieee754_rem_pio2()} shall set @p t to @p r, @p r to @p{t - n *
 *   pio2_3}, @p w to @p{n * pio2_3t - ((t - r) - n * pio2_3)} and @p{y[0]} to
 *   @p{r - w}.
 *   @traced_from{HLRQ_LIBM_E_REM_PIO2___IEEE754_REM_PIO2_02}
 * - @llrid{LLRQ_LIBM_E_REM_PIO2___IEEE754_REM_PIO2_07}: If @p ix is at least
 *   @p{0x4002d97c} and not greater than @p{0x413921fb},
 *   @p{__ieee754_rem_pio2()} shall set @p{y[1]} to @p{(r - y[0]) - w} and, if
 *   @p hx is less than 0, negate @p{y[0]} and @p{y[1]} and return @p{-n}, and
 *   if it is not, return @p n.
 *   @traced_from{HLRQ_LIBM_E_REM_PIO2___IEEE754_REM_PIO2_02}
 * - @llrid{LLRQ_LIBM_E_REM_PIO2___IEEE754_REM_PIO2_08}: If @p ix is at least
 *   @p{0x7ff00000} (@p x is an infinity or a NaN), @p{__ieee754_rem_pio2()}
 *   shall set @p{y[0]} and @p{y[1]} to @p{x - x} and return 0.
 *   @traced_from{HLRQ_LIBM_E_REM_PIO2___IEEE754_REM_PIO2_03}
 * - @llrid{LLRQ_LIBM_E_REM_PIO2___IEEE754_REM_PIO2_09}: If @p ix is greater
 *   than @p{0x413921fb} and less than @p{0x7ff00000}, @p{__ieee754_rem_pio2()}
 *   shall split the magnitude of @p x, scaled by 2^-@p e0 with @p e0
 *   @p{(ix >> 20) - 1046}, into @p{tx[0]}, @p{tx[1]} and @p{tx[2]}, three
 *   integers of 24 bits, @p nx 3 less the zero terms at its end, call
 *   @p{__kernel_rem_pio2()} once with @p tx, @p y, @p e0, @p nx and 2, and,
 *   with @p n the result, negate @p{y[0]} and @p{y[1]} and return @p{-n} if
 *   @p hx is less than 0, and return @p n if it is not.
 *   @traced_from{HLRQ_LIBM_E_REM_PIO2___IEEE754_REM_PIO2_02}
 *
 * @design
 * 1. Set @p z to @p 0. @llrref{LLRQ_LIBM_E_REM_PIO2___IEEE754_REM_PIO2_01},
 *    @llrref{LLRQ_LIBM_E_REM_PIO2___IEEE754_REM_PIO2_02},
 *    @llrref{LLRQ_LIBM_E_REM_PIO2___IEEE754_REM_PIO2_03},
 *    @llrref{LLRQ_LIBM_E_REM_PIO2___IEEE754_REM_PIO2_04},
 *    @llrref{LLRQ_LIBM_E_REM_PIO2___IEEE754_REM_PIO2_05},
 *    @llrref{LLRQ_LIBM_E_REM_PIO2___IEEE754_REM_PIO2_06},
 *    @llrref{LLRQ_LIBM_E_REM_PIO2___IEEE754_REM_PIO2_07},
 *    @llrref{LLRQ_LIBM_E_REM_PIO2___IEEE754_REM_PIO2_08},
 *    @llrref{LLRQ_LIBM_E_REM_PIO2___IEEE754_REM_PIO2_09}
 * 2. Use the macro @p GET_HIGH_WORD() with the arguments @p hx and @p x.
 *    @llrref{LLRQ_LIBM_E_REM_PIO2___IEEE754_REM_PIO2_01},
 *    @llrref{LLRQ_LIBM_E_REM_PIO2___IEEE754_REM_PIO2_02},
 *    @llrref{LLRQ_LIBM_E_REM_PIO2___IEEE754_REM_PIO2_03},
 *    @llrref{LLRQ_LIBM_E_REM_PIO2___IEEE754_REM_PIO2_04},
 *    @llrref{LLRQ_LIBM_E_REM_PIO2___IEEE754_REM_PIO2_05},
 *    @llrref{LLRQ_LIBM_E_REM_PIO2___IEEE754_REM_PIO2_06},
 *    @llrref{LLRQ_LIBM_E_REM_PIO2___IEEE754_REM_PIO2_07},
 *    @llrref{LLRQ_LIBM_E_REM_PIO2___IEEE754_REM_PIO2_08},
 *    @llrref{LLRQ_LIBM_E_REM_PIO2___IEEE754_REM_PIO2_09}
 * 3. Set @p ix to @p{hx & 0x7fffffff}.
 *    @llrref{LLRQ_LIBM_E_REM_PIO2___IEEE754_REM_PIO2_01},
 *    @llrref{LLRQ_LIBM_E_REM_PIO2___IEEE754_REM_PIO2_02},
 *    @llrref{LLRQ_LIBM_E_REM_PIO2___IEEE754_REM_PIO2_03},
 *    @llrref{LLRQ_LIBM_E_REM_PIO2___IEEE754_REM_PIO2_04},
 *    @llrref{LLRQ_LIBM_E_REM_PIO2___IEEE754_REM_PIO2_05},
 *    @llrref{LLRQ_LIBM_E_REM_PIO2___IEEE754_REM_PIO2_06},
 *    @llrref{LLRQ_LIBM_E_REM_PIO2___IEEE754_REM_PIO2_07},
 *    @llrref{LLRQ_LIBM_E_REM_PIO2___IEEE754_REM_PIO2_08},
 *    @llrref{LLRQ_LIBM_E_REM_PIO2___IEEE754_REM_PIO2_09}
 * 4. If @p ix is less than or equal to @p{0x3fe921fb}:
 *    @llrref{LLRQ_LIBM_E_REM_PIO2___IEEE754_REM_PIO2_01}
 *    1. Set @p{y[0]} to @p x.
 *    2. Set @p{y[1]} to @p 0.
 *    3. Return @p 0.
 * 5. If @p ix is less than @p{0x4002d97c}:
 *    @llrref{LLRQ_LIBM_E_REM_PIO2___IEEE754_REM_PIO2_02},
 *    @llrref{LLRQ_LIBM_E_REM_PIO2___IEEE754_REM_PIO2_03}
 *    1. If @p hx is greater than @p 0:
 *       @llrref{LLRQ_LIBM_E_REM_PIO2___IEEE754_REM_PIO2_02}
 *       1. Set @p z to @p{x - pio2_1}.
 *       2. If @p ix is not equal to @p{0x3ff921fb}:
 *          1. Set @p{y[0]} to @p{z - pio2_1t}.
 *          2. Set @p{y[1]} to @p{(z - y[0]) - pio2_1t}.
 *       3. Otherwise:
 *          1. Subtract @p pio2_2 from @p z.
 *          2. Set @p{y[0]} to @p{z - pio2_2t}.
 *          3. Set @p{y[1]} to @p{(z - y[0]) - pio2_2t}.
 *       4. Return @p 1.
 *    2. Otherwise: @llrref{LLRQ_LIBM_E_REM_PIO2___IEEE754_REM_PIO2_03}
 *       1. Set @p z to @p{x + pio2_1}.
 *       2. If @p ix is not equal to @p{0x3ff921fb}:
 *          1. Set @p{y[0]} to @p{z + pio2_1t}.
 *          2. Set @p{y[1]} to @p{(z - y[0]) + pio2_1t}.
 *       3. Otherwise:
 *          1. Add @p pio2_2 to @p z.
 *          2. Set @p{y[0]} to @p{z + pio2_2t}.
 *          3. Set @p{y[1]} to @p{(z - y[0]) + pio2_2t}.
 *       4. Return @p -1.
 * 6. If @p ix is less than or equal to @p{0x413921fb}:
 *    @llrref{LLRQ_LIBM_E_REM_PIO2___IEEE754_REM_PIO2_04},
 *    @llrref{LLRQ_LIBM_E_REM_PIO2___IEEE754_REM_PIO2_05},
 *    @llrref{LLRQ_LIBM_E_REM_PIO2___IEEE754_REM_PIO2_06},
 *    @llrref{LLRQ_LIBM_E_REM_PIO2___IEEE754_REM_PIO2_07}
 *    1. Call @p fabs() with the argument @p x, and store the result in @p t.
 *       @llrref{LLRQ_LIBM_E_REM_PIO2___IEEE754_REM_PIO2_04}
 *    2. Set @p n to @p{(int32_t) (t * invpio2 + half)}.
 *       @llrref{LLRQ_LIBM_E_REM_PIO2___IEEE754_REM_PIO2_04}
 *    3. Set @p fn to @p{(double)n}.
 *       @llrref{LLRQ_LIBM_E_REM_PIO2___IEEE754_REM_PIO2_04}
 *    4. Set @p r to @p{t - fn * pio2_1}.
 *       @llrref{LLRQ_LIBM_E_REM_PIO2___IEEE754_REM_PIO2_04}
 *    5. Set @p w to @p{fn * pio2_1t}.
 *       @llrref{LLRQ_LIBM_E_REM_PIO2___IEEE754_REM_PIO2_04}
 *    6. If @p n is less than @p 32 and @p ix is not equal to @p{npio2_hw[n -
 *       1]}: @llrref{LLRQ_LIBM_E_REM_PIO2___IEEE754_REM_PIO2_04}
 *       1. Set @p{y[0]} to @p{r - w}.
 *    7. Otherwise: @llrref{LLRQ_LIBM_E_REM_PIO2___IEEE754_REM_PIO2_04},
 *       @llrref{LLRQ_LIBM_E_REM_PIO2___IEEE754_REM_PIO2_05}
 *       1. Set @p j to @p{ix >> 20}.
 *       2. Set @p{y[0]} to @p{r - w}.
 *       3. Use the macro @p GET_HIGH_WORD() with the arguments @p high and
 *          @p{y[0]}.
 *       4. Set @p i to @p{j - ((high >> 20) & 0x7ff)}.
 *       5. If @p i is greater than @p 16:
 *          @llrref{LLRQ_LIBM_E_REM_PIO2___IEEE754_REM_PIO2_05}
 *          1. Set @p t to @p r.
 *          2. Set @p w to @p{fn * pio2_2}.
 *          3. Set @p r to @p{t - w}.
 *          4. Set @p w to @p{fn * pio2_2t - ((t - r) - w)}.
 *          5. Set @p{y[0]} to @p{r - w}.
 *          6. Use the macro @p GET_HIGH_WORD() with the arguments @p high and
 *             @p{y[0]}.
 *          7. Set @p i to @p{j - ((high >> 20) & 0x7ff)}.
 *          8. If @p i is greater than @p 49:
 *             @llrref{LLRQ_LIBM_E_REM_PIO2___IEEE754_REM_PIO2_06}
 *             1. Set @p t to @p r.
 *             2. Set @p w to @p{fn * pio2_3}.
 *             3. Set @p r to @p{t - w}.
 *             4. Set @p w to @p{fn * pio2_3t - ((t - r) - w)}.
 *             5. Set @p{y[0]} to @p{r - w}.
 *    8. Set @p{y[1]} to @p{(r - y[0]) - w}.
 *       @llrref{LLRQ_LIBM_E_REM_PIO2___IEEE754_REM_PIO2_07}
 *    9. If @p hx is less than @p 0:
 *       @llrref{LLRQ_LIBM_E_REM_PIO2___IEEE754_REM_PIO2_07}
 *       1. Set @p{y[0]} to @p{-y[0]}.
 *       2. Set @p{y[1]} to @p{-y[1]}.
 *       3. Return @p{-n}.
 *    10. Otherwise: @llrref{LLRQ_LIBM_E_REM_PIO2___IEEE754_REM_PIO2_07}
 *        1. Return @p n.
 * 7. If @p ix is greater than or equal to @p{0x7ff00000}:
 *    @llrref{LLRQ_LIBM_E_REM_PIO2___IEEE754_REM_PIO2_08}
 *    1. Set @p{y[1]} to @p{x - x}, and @p{y[0]} to @p{y[1]}.
 *    2. Return @p 0.
 * 8. Use the macro @p GET_LOW_WORD() with the arguments @p low and @p x.
 *    @llrref{LLRQ_LIBM_E_REM_PIO2___IEEE754_REM_PIO2_09}
 * 9. Use the macro @p SET_LOW_WORD() with the arguments @p z and @p low.
 *    @llrref{LLRQ_LIBM_E_REM_PIO2___IEEE754_REM_PIO2_09}
 * 10. Set @p e0 to @p{(ix >> 20) - 1046}.
 *     @llrref{LLRQ_LIBM_E_REM_PIO2___IEEE754_REM_PIO2_09}
 * 11. Use the macro @p SET_HIGH_WORD() with the arguments @p z and @p{ix -
 *     ((int32_t)((uint32_t)e0 << 20))}.
 *     @llrref{LLRQ_LIBM_E_REM_PIO2___IEEE754_REM_PIO2_09}
 * 12. Set @p i to @p 0; then while @p i is less than @p 2, repeat (after each
 *     pass: increment @p i):
 *     @llrref{LLRQ_LIBM_E_REM_PIO2___IEEE754_REM_PIO2_09}
 *     1. Set @p{tx[i]} to @p{(double)((int32_t)(z))}.
 *     2. Set @p z to @p{(z - tx[i]) * two24}.
 * 13. Set @p{tx[2]} to @p z.
 *     @llrref{LLRQ_LIBM_E_REM_PIO2___IEEE754_REM_PIO2_09}
 * 14. Set @p nx to @p 3. @llrref{LLRQ_LIBM_E_REM_PIO2___IEEE754_REM_PIO2_09}
 * 15. While @p{tx[nx - 1]} is equal to @p{zero}:
 *     @llrref{LLRQ_LIBM_E_REM_PIO2___IEEE754_REM_PIO2_09}
 *     1. Decrement @p nx.
 * 16. Call @p{__kernel_rem_pio2()} with the arguments @p tx, @p y, @p e0, @p nx
 *     and @p 2, and store the result in @p n.
 *     @llrref{LLRQ_LIBM_E_REM_PIO2___IEEE754_REM_PIO2_09}
 * 17. If @p hx is less than @p 0:
 *     @llrref{LLRQ_LIBM_E_REM_PIO2___IEEE754_REM_PIO2_09}
 *     1. Set @p{y[0]} to @p{-y[0]}.
 *     2. Set @p{y[1]} to @p{-y[1]}.
 *     3. Return @p{-n}.
 * 18. Return @p n. @llrref{LLRQ_LIBM_E_REM_PIO2___IEEE754_REM_PIO2_09}
 *
 * @calls
 * - fabs()
 * - `__kernel_rem_pio2()`
 */
int32_t
__ieee754_rem_pio2(double x, double *y)
{
	double z,w,t,r,fn;
	double tx[3];
	int32_t e0,i,j,nx,n,ix,hx;
	uint32_t low;

	z = 0;
	GET_HIGH_WORD(hx,x);		/* high word of x */
	ix = hx & 0x7fffffff;
	if(ix <= 0x3fe921fb)   /* |x| ~<= pi/4 , no need for reduction */
	    {y[0] = x; y[1] = 0; return 0;}
	if(ix < 0x4002d97c) {  /* |x| < 3pi/4, special case with n=+-1 */
	    if(hx > 0) {
		z = x - pio2_1;
		if(ix != 0x3ff921fb) { 	/* 33+53 bit pi is good enough */
		    y[0] = z - pio2_1t;
		    y[1] = (z - y[0]) - pio2_1t;
		} else {		/* near pi/2, use 33+33+53 bit pi */
		    z -= pio2_2;
		    y[0] = z - pio2_2t;
		    y[1] = (z - y[0]) - pio2_2t;
		}
		return 1;
	    } else {	/* negative x */
		z = x + pio2_1;
		if(ix != 0x3ff921fb) { 	/* 33+53 bit pi is good enough */
		    y[0] = z + pio2_1t;
		    y[1] = (z - y[0]) + pio2_1t;
		} else {		/* near pi/2, use 33+33+53 bit pi */
		    z += pio2_2;
		    y[0] = z + pio2_2t;
		    y[1] = (z - y[0]) + pio2_2t;
		}
		return -1;
	    }
	}
	if(ix <= 0x413921fb) { /* |x| ~<= 2^19*(pi/2), medium size */
	    t = fabs(x);
	    n = (int32_t) (t * invpio2 + half);
	    fn = (double)n;
	    r = t - fn * pio2_1;
	    w = fn * pio2_1t;	/* 1st round good to 85 bit */
	    if(n < 32 && ix != npio2_hw[n - 1]) {
		y[0] = r - w;	/* quick check no cancellation */
	    } else {
	        uint32_t high;
	        j = ix >> 20;
	        y[0] = r - w;
		GET_HIGH_WORD(high,y[0]);
	        i = j - ((high >> 20) & 0x7ff);
	        if(i > 16) {  /* 2nd iteration needed, good to 118 */
		    t = r;
		    w = fn * pio2_2;
		    r = t - w;
		    w = fn * pio2_2t - ((t - r) - w);
		    y[0] = r - w;
		    GET_HIGH_WORD(high,y[0]);
		    i = j - ((high >> 20) & 0x7ff);
		    if(i > 49)  {	/* 3rd iteration need, 151 bits acc */
		    	t = r;	/* will cover all possible cases */
		    	w = fn * pio2_3;
		    	r = t - w;
		    	w = fn * pio2_3t - ((t - r) - w);
		    	y[0] = r - w;
		    }
		}
	    }
	    y[1] = (r - y[0]) - w;
	    if(hx < 0) 	{y[0] = -y[0]; y[1] = -y[1]; return -n;}
	    else {
		return n;
	    }
	}
    /*
     * all other (large) arguments
     */
	if(ix >= 0x7ff00000) {		/* x is inf or NaN */
	    y[0] = y[1] = x - x; return 0;
	}
    /* set z = scalbn(|x|,ilogb(x)-23) */
	GET_LOW_WORD(low,x);
	SET_LOW_WORD(z,low);
	e0 = (ix >> 20) - 1046;	/* e0 = ilogb(z)-23; */
	SET_HIGH_WORD(z, ix - ((int32_t)((uint32_t)e0 << 20)));
	for(i = 0;i < 2;i++) {
		tx[i] = (double)((int32_t)(z));
		z = (z - tx[i]) * two24;
	}
	tx[2] = z;
	nx = 3;
	while(tx[nx - 1] == zero) {
	    nx--;	/* skip zero term */
	}
	n = __kernel_rem_pio2(tx,y,e0,nx,2);
	if(hx < 0) {y[0] = -y[0]; y[1] = -y[1]; return -n;}
	return n;
}
