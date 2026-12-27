/*
 * ====================================================
 * Copyright (C) 1993 by Sun Microsystems, Inc. All rights reserved.
 * Copyright (c) 2008 Steven G. Kargl, David Schultz, Bruce D. Evans.
 *
 * Developed at SunSoft, a Sun Microsystems, Inc. business.
 * Permission to use, copy, modify, and distribute this
 * software is freely granted, provided that this notice 
 * is preserved.
 * ====================================================
 *
 * Optimized by Bruce D. Evans.
 *
 * Copyright (C) 2026 Kirill Brazhnikov <agamemnon886@gmail.com>
 * Modified by Kirill Brazhnikov, 2026-12-19: ported from FreeBSD
 * lib/msun/ld128/e_rem_pio2l.h (main, 2813ca7d2514) to libpok's mathematical
 * library, as ld128/e_rem_pio2l.c: the code for the long double of arm64
 * (binary128, whose leading bit is implicit), built for that architecture only,
 * the code for the other format being in libpok/libm/ld80/e_rem_pio2l.c;
 * __ieee754_rem_pio2l(), a static inline function of that header, is a function
 * of its own C file, declared in math_private.h, for sinl(), cosl() and tanl();
 * the union is the typedef ieee_l2bits_t of libpok/libm/fpmath.h; BIAS is
 * LDBL_EXP_BIAS of math_private.h; rnintl() of FreeBSD's math_private.h is
 * written out as the sum and the difference with LDBL_RNINT_SHIFT of
 * libpok/libm/<arch>/_fpmath.h; the comment that described the function is in
 * its Doxygen header; i64rint() is a conversion to int64_t, as FreeBSD defines
 * it; the test of the medium range has parentheses around its && (GCC warns of
 * it); in the large range, the tail of the remainder r = t + ty[0] is t - (r -
 * ty[0]), the exact error of the sum of ty[0] and the smaller t, as the 80-bit
 * code computes it, instead of ty[0] - (r - t), which lost up to half an ulp of
 * r (tanl() was then up to 2 ulp off); the comments of the long double
 * constants are on lines of their own; the file and the function have Doxygen
 * headers, with their requirements.
 *
 * Modified by Kirill Brazhnikov, 2026-12-24: one space on each side of the
 * binary operators, also in the code that the comments quote; the bodies of if,
 * else and loops are in braces.
 *
 * Modified by Kirill Brazhnikov, 2026-12-27: the comments use the present names
 * of the libraries.
 */

/**
 * @file
 * @p{__ieee754_rem_pio2l()} of libm for the long double of arm64 (FreeBSD msun,
 * from fdlibm of Sun Microsystems).
 */

#include <float.h>
#include <math.h>
#include <stdint.h>

#include "fpmath.h"
#include "math_private.h"

/*
 * XXX need to verify that nonzero integer multiples of pi/2 within the
 * range get no closer to a long double than 2**-140, or that
 * ilogb(x) + ilogb(min_delta) < 45 - -140.
 */
/*
 * invpio2:  113 bits of 2/pi
 * pio2_1:   first  68 bits of pi/2
 * pio2_1t:  pi/2 - pio2_1
 * pio2_2:   second 68 bits of pi/2
 * pio2_2t:  pi/2 - (pio2_1+pio2_2)
 * pio2_3:   third  68 bits of pi/2
 * pio2_3t:  pi/2 - (pio2_1+pio2_2+pio2_3)
 */

static const double
zero = 0.00000000000000000000e+00, /* 0x00000000, 0x00000000 */
two24 = 1.67772160000000000000e+07; /* 0x41700000, 0x00000000 */

static const long double
/*  0x145f306dc9c882a53f84eafa3ea6a.0p-113 */
invpio2 = 6.3661977236758134307553505349005747e-01L,
/*  0x1921fb54442d18469800000000000.0p-112 */
pio2_1 = 1.5707963267948966192292994253909555e+00L,
/*  0x13198a2e03707344a4093822299f3.0p-181 */
pio2_1t = 2.0222662487959507323996846200947577e-21L,
/*  0x13198a2e03707344a400000000000.0p-181 */
pio2_2 = 2.0222662487959507323994779168837751e-21L,
/*  0x127044533e63a0105df531d89cd91.0p-254 */
pio2_2t = 2.0670321098263988236496903051604844e-43L,
/*  0x127044533e63a0105e00000000000.0p-254 */
pio2_3 = 2.0670321098263988236499468110329591e-43L,
/* -0x159c4ec64ddaeb5f78671cbfb2210.0p-327 */
pio2_3t = -2.5650587247459238361625433492959285e-65L;

/**
 * @funcname __ieee754_rem_pio2l
 *
 * @description
 * Reduces x modulo pi/2 for sinl(), cosl() and tanl(), for the long double of
 * arm64 (binary128, whose leading bit is implicit): it returns n, an integer
 * nearest to x divided by pi/2, whose last bits give the quadrant, and stores
 * the remainder x - n*pi/2 as the sum of y[0] and its tail y[1]. Below about 2
 * raised to the power 45 times pi/2, @p n is x times 2/pi rounded to an integer
 * and pi/2 is subtracted in parts of 68 bits, one to three of them, until the
 * remainder keeps enough bits (180, 248 or 316 bits of pi/2 in all); above, the
 * 113 bits of x are split into five pieces of 24 bits and reduced by
 * __kernel_rem_pio2() to a sum of three doubles; infinities and NaNs give NaNs.
 *
 * @params
 * @table
 * @row{x, long double, [in] The argument.}
 * @row{y, long double *, [out] The remainder: @p{y[0]}, and @p{y[1]}, its
 *   tail.}
 * @endtable
 *
 * @return n, an integer nearest to x divided by pi/2 (above the medium range,
 * its last three bits only, with the sign of x), or 0 for an infinity or a NaN.
 *
 * @globals
 * @table
 * @row{zero, const double, 0.0}
 * @row{two24, const double, 2 raised to the power 24}
 * @row{invpio2, const long double, 113 bits of 2/pi}
 * @row{pio2_1, const long double, The first 68 bits of pi/2}
 * @row{pio2_1t, const long double, pi/2 - @p pio2_1}
 * @row{pio2_2, const long double, The second 68 bits of pi/2}
 * @row{pio2_2t, const long double, pi/2 - (@p pio2_1 + @p pio2_2)}
 * @row{pio2_3, const long double, The third 68 bits of pi/2}
 * @row{pio2_3t, const long double, pi/2 - (@p pio2_1 + @p pio2_2 + @p pio2_3)}
 * @endtable
 *
 * @locals
 * @table
 * @row{u, ieee_l2bits_t, @p x and its fields}
 * @row{u1, ieee_l2bits_t, @p x scaled to an exponent of 23}
 * @row{z, long double, @p x scaled, then the rest of it}
 * @row{w, long double, A product of @p fn and a part of pi/2, then the tail of
 *   the remainder}
 * @row{t, long double, The remainder before a subtraction, then the sum of the
 *   last two parts of the result of @p{__kernel_rem_pio2()}}
 * @row{r, long double, The remainder}
 * @row{fn, long double, @p x times 2/pi rounded to an integer}
 * @row{tx, double[5], The pieces of 24 bits of @p x}
 * @row{ty, double[3], The remainder of @p{__kernel_rem_pio2()}}
 * @row{n, int64_t, The quadrant: the result}
 * @row{e0, int, The exponent of @p x minus 23}
 * @row{ex, int, The bits of the exponent of @p x}
 * @row{i, int, The number of bits cancelled in the remainder, then the index of
 *   a piece}
 * @row{j, int, @p ex}
 * @row{nx, int, The number of pieces of @p x}
 * @row{expsign, int16_t, The bits of the sign and the exponent of @p x}
 * @row{u2, ieee_l2bits_t, @p{y[0]} and its fields}
 * @row{ex1, int, The bits of the exponent of @p{y[0]}}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBM_E_REM_PIO2L_ARM64___IEEE754_REM_PIO2L_01}: If @p x is
 *   finite and its magnitude is less than 0x1.921fb54442d1p+45,
 *   @p{__ieee754_rem_pio2l()} shall return an integer @p n nearest to @p x
 *   divided by pi/2, and store in @p{y[0]} the remainder @p x - @p n*pi/2
 *   rounded to a long double and in @p{y[1]} the remainder minus @p{y[0]},
 *   rounded to a long double.
 *   @traced_from{SRQ_LIBM_TRIG_005, SRQ_LIBM_TRIG_006, SRQ_LIBM_TRIG_007}
 *   @traces_to{LLRQ_LIBM_E_REM_PIO2L_ARM64___IEEE754_REM_PIO2L_01,
 *     LLRQ_LIBM_E_REM_PIO2L_ARM64___IEEE754_REM_PIO2L_02,
 *     LLRQ_LIBM_E_REM_PIO2L_ARM64___IEEE754_REM_PIO2L_03,
 *     LLRQ_LIBM_E_REM_PIO2L_ARM64___IEEE754_REM_PIO2L_04,
 *     LLRQ_LIBM_E_REM_PIO2L_ARM64___IEEE754_REM_PIO2L_05}
 * - @hlrid{HLRQ_LIBM_E_REM_PIO2L_ARM64___IEEE754_REM_PIO2L_02}: If @p x is
 *   finite and its magnitude is at least 0x1.921fb54442d1p+45,
 *   @p{__ieee754_rem_pio2l()} shall return an integer @p n whose last three
 *   bits are those of an integer nearest to @p x divided by pi/2, and store in
 *   @p{y[0]} the remainder @p x - @p n*pi/2 rounded to a long double and in
 *   @p{y[1]} the remainder minus @p{y[0]}, rounded to a long double.
 *   @traced_from{SRQ_LIBM_TRIG_005, SRQ_LIBM_TRIG_006, SRQ_LIBM_TRIG_007}
 *   @traces_to{LLRQ_LIBM_E_REM_PIO2L_ARM64___IEEE754_REM_PIO2L_01,
 *     LLRQ_LIBM_E_REM_PIO2L_ARM64___IEEE754_REM_PIO2L_07,
 *     LLRQ_LIBM_E_REM_PIO2L_ARM64___IEEE754_REM_PIO2L_08,
 *     LLRQ_LIBM_E_REM_PIO2L_ARM64___IEEE754_REM_PIO2L_09,
 *     LLRQ_LIBM_E_REM_PIO2L_ARM64___IEEE754_REM_PIO2L_10,
 *     LLRQ_LIBM_E_REM_PIO2L_ARM64___IEEE754_REM_PIO2L_11}
 * - @hlrid{HLRQ_LIBM_E_REM_PIO2L_ARM64___IEEE754_REM_PIO2L_03}: If @p x is an
 *   infinity or a NaN, @p{__ieee754_rem_pio2l()} shall store a NaN in @p{y[0]}
 *   and @p{y[1]} and return 0, raising @p{FE_INVALID} if @p x is an infinity.
 *   @traced_from{SRQ_LIBM_TRIG_005, SRQ_LIBM_TRIG_006, SRQ_LIBM_TRIG_007}
 *   @traces_to{LLRQ_LIBM_E_REM_PIO2L_ARM64___IEEE754_REM_PIO2L_01,
 *     LLRQ_LIBM_E_REM_PIO2L_ARM64___IEEE754_REM_PIO2L_06}
 *
 * @llr
 * - @llrid{LLRQ_LIBM_E_REM_PIO2L_ARM64___IEEE754_REM_PIO2L_01}:
 *   @p{__ieee754_rem_pio2l()} shall set @p{u.e} to @p x, @p expsign to
 *   @p{u.xbits.expsign} and @p ex to @p{expsign & 0x7fff}.
 *   @traced_from{HLRQ_LIBM_E_REM_PIO2L_ARM64___IEEE754_REM_PIO2L_01,
 *     HLRQ_LIBM_E_REM_PIO2L_ARM64___IEEE754_REM_PIO2L_02,
 *     HLRQ_LIBM_E_REM_PIO2L_ARM64___IEEE754_REM_PIO2L_03}
 * - @llrid{LLRQ_LIBM_E_REM_PIO2L_ARM64___IEEE754_REM_PIO2L_02}: If @p ex is
 *   less than @p{LDBL_EXP_BIAS + 45}, or equal to it with @p{u.bits.manh} less
 *   than @p{0x921fb54442d1LL} (the magnitude of @p x is less than
 *   0x1.921fb54442d1p+45), @p{__ieee754_rem_pio2l()} shall set @p fn to @p{x *
 *   invpio2 + LDBL_RNINT_SHIFT - LDBL_RNINT_SHIFT}, @p n to @p{(int64_t)fn},
 *   @p r to @p{x - fn * pio2_1}, @p w to @p{fn * pio2_1t}, @p j to @p ex,
 *   @p{y[0]} to @p{r - w}, @p{u2.e} to @p{y[0]}, @p ex1 to
 *   @p{u2.xbits.expsign & 0x7fff} and @p i to @p{j - ex1}.
 *   @traced_from{HLRQ_LIBM_E_REM_PIO2L_ARM64___IEEE754_REM_PIO2L_01}
 * - @llrid{LLRQ_LIBM_E_REM_PIO2L_ARM64___IEEE754_REM_PIO2L_03}: If and only if
 *   @p ex is less than @p{LDBL_EXP_BIAS + 45}, or equal to it with
 *   @p{u.bits.manh} less than @p{0x921fb54442d1LL} (the magnitude of @p x is
 *   less than 0x1.921fb54442d1p+45) and @p i is greater than 51,
 *   @p{__ieee754_rem_pio2l()} shall then set @p t to @p r, @p w to
 *   @p{fn * pio2_2}, @p r to @p{t - w}, @p w to @p{fn * pio2_2t - ((t - r) -
 *   w)}, @p{y[0]} to @p{r - w}, @p{u2.e} to @p{y[0]}, @p ex1 to
 *   @p{u2.xbits.expsign & 0x7fff} and @p i to @p{j - ex1}.
 *   @traced_from{HLRQ_LIBM_E_REM_PIO2L_ARM64___IEEE754_REM_PIO2L_01}
 * - @llrid{LLRQ_LIBM_E_REM_PIO2L_ARM64___IEEE754_REM_PIO2L_04}: If and only if
 *   @p ex is less than @p{LDBL_EXP_BIAS + 45}, or equal to it with
 *   @p{u.bits.manh} less than @p{0x921fb54442d1LL} (the magnitude of @p x is
 *   less than 0x1.921fb54442d1p+45), @p i is greater than 51 and the @p i of
 *   LLR 03 is greater than 119, @p{__ieee754_rem_pio2l()} shall then set @p t
 *   to @p r, @p w to @p{fn * pio2_3}, @p r to @p{t - w}, @p w to
 *   @p{fn * pio2_3t - ((t - r) - w)} and @p{y[0]} to @p{r - w}.
 *   @traced_from{HLRQ_LIBM_E_REM_PIO2L_ARM64___IEEE754_REM_PIO2L_01}
 * - @llrid{LLRQ_LIBM_E_REM_PIO2L_ARM64___IEEE754_REM_PIO2L_05}: If @p ex is
 *   less than @p{LDBL_EXP_BIAS + 45}, or equal to it with @p{u.bits.manh} less
 *   than @p{0x921fb54442d1LL} (the magnitude of @p x is less than
 *   0x1.921fb54442d1p+45), @p{__ieee754_rem_pio2l()} shall then set @p{y[1]} to
 *   @p{(r - y[0]) - w} and return @p n.
 *   @traced_from{HLRQ_LIBM_E_REM_PIO2L_ARM64___IEEE754_REM_PIO2L_01}
 * - @llrid{LLRQ_LIBM_E_REM_PIO2L_ARM64___IEEE754_REM_PIO2L_06}: If @p ex is
 *   greater than @p{LDBL_EXP_BIAS + 45}, or equal to it with @p{u.bits.manh}
 *   not less than @p{0x921fb54442d1LL} and @p ex is @p{0x7fff} (@p x is an
 *   infinity or a NaN), @p{__ieee754_rem_pio2l()} shall set @p{y[0]} and
 *   @p{y[1]} to @p{x - x} and return 0.
 *   @traced_from{HLRQ_LIBM_E_REM_PIO2L_ARM64___IEEE754_REM_PIO2L_03}
 * - @llrid{LLRQ_LIBM_E_REM_PIO2L_ARM64___IEEE754_REM_PIO2L_07}: If @p ex is
 *   greater than @p{LDBL_EXP_BIAS + 45}, or equal to it with @p{u.bits.manh}
 *   not less than @p{0x921fb54442d1LL} and @p ex is not @p{0x7fff},
 *   @p{__ieee754_rem_pio2l()} shall set @p{u1.e} to @p x, @p e0 to @p{ex -
 *   LDBL_EXP_BIAS - 23}, @p{u1.xbits.expsign} to @p{ex - e0} and @p z to
 *   @p{u1.e}, then, for @p i from 0 to 3, set @p{tx[i]} to
 *   @p{(double)((int32_t)(z))} and @p z to @p{(z - tx[i]) * two24}, and set
 *   @p{tx[4]} to @p z and @p nx to 5.
 *   @traced_from{HLRQ_LIBM_E_REM_PIO2L_ARM64___IEEE754_REM_PIO2L_02}
 * - @llrid{LLRQ_LIBM_E_REM_PIO2L_ARM64___IEEE754_REM_PIO2L_08}: If @p ex is
 *   greater than @p{LDBL_EXP_BIAS + 45}, or equal to it with @p{u.bits.manh}
 *   not less than @p{0x921fb54442d1LL} and @p ex is not @p{0x7fff},
 *   @p{__ieee754_rem_pio2l()} shall then decrement @p nx while @p{tx[nx - 1]}
 *   is equal to @p zero.
 *   @traced_from{HLRQ_LIBM_E_REM_PIO2L_ARM64___IEEE754_REM_PIO2L_02}
 * - @llrid{LLRQ_LIBM_E_REM_PIO2L_ARM64___IEEE754_REM_PIO2L_09}: If @p ex is
 *   greater than @p{LDBL_EXP_BIAS + 45}, or equal to it with @p{u.bits.manh}
 *   not less than @p{0x921fb54442d1LL} and @p ex is not @p{0x7fff},
 *   @p{__ieee754_rem_pio2l()} shall then call @p{__kernel_rem_pio2()} once with
 *   @p tx, @p ty, @p e0, @p nx and 3, set @p n to its result and set @p t to
 *   @p{(long double)ty[2] + ty[1]}, @p r to @p{t + ty[0]} and @p w to @p{t -
 *   (r - ty[0])}.
 *   @traced_from{HLRQ_LIBM_E_REM_PIO2L_ARM64___IEEE754_REM_PIO2L_02}
 * - @llrid{LLRQ_LIBM_E_REM_PIO2L_ARM64___IEEE754_REM_PIO2L_10}: If @p ex is
 *   greater than @p{LDBL_EXP_BIAS + 45}, or equal to it with @p{u.bits.manh}
 *   not less than @p{0x921fb54442d1LL}, @p ex is not @p{0x7fff} and @p expsign
 *   is less than 0, @p{__ieee754_rem_pio2l()} shall then set @p{y[0]} to @p{-r}
 *   and @p{y[1]} to @p{-w}, and return @p{-n}.
 *   @traced_from{HLRQ_LIBM_E_REM_PIO2L_ARM64___IEEE754_REM_PIO2L_02}
 * - @llrid{LLRQ_LIBM_E_REM_PIO2L_ARM64___IEEE754_REM_PIO2L_11}: If @p ex is
 *   greater than @p{LDBL_EXP_BIAS + 45}, or equal to it with @p{u.bits.manh}
 *   not less than @p{0x921fb54442d1LL}, @p ex is not @p{0x7fff} and @p expsign
 *   is not less than 0, @p{__ieee754_rem_pio2l()} shall then set @p{y[0]} to
 *   @p r and @p{y[1]} to @p w, and return @p n.
 *   @traced_from{HLRQ_LIBM_E_REM_PIO2L_ARM64___IEEE754_REM_PIO2L_02}
 *
 * @design
 * 1. Set @p{u.e} to @p x.
 *    @llrref{LLRQ_LIBM_E_REM_PIO2L_ARM64___IEEE754_REM_PIO2L_01},
 *    @llrref{LLRQ_LIBM_E_REM_PIO2L_ARM64___IEEE754_REM_PIO2L_02},
 *    @llrref{LLRQ_LIBM_E_REM_PIO2L_ARM64___IEEE754_REM_PIO2L_03},
 *    @llrref{LLRQ_LIBM_E_REM_PIO2L_ARM64___IEEE754_REM_PIO2L_04},
 *    @llrref{LLRQ_LIBM_E_REM_PIO2L_ARM64___IEEE754_REM_PIO2L_05},
 *    @llrref{LLRQ_LIBM_E_REM_PIO2L_ARM64___IEEE754_REM_PIO2L_06},
 *    @llrref{LLRQ_LIBM_E_REM_PIO2L_ARM64___IEEE754_REM_PIO2L_07},
 *    @llrref{LLRQ_LIBM_E_REM_PIO2L_ARM64___IEEE754_REM_PIO2L_08},
 *    @llrref{LLRQ_LIBM_E_REM_PIO2L_ARM64___IEEE754_REM_PIO2L_09},
 *    @llrref{LLRQ_LIBM_E_REM_PIO2L_ARM64___IEEE754_REM_PIO2L_10},
 *    @llrref{LLRQ_LIBM_E_REM_PIO2L_ARM64___IEEE754_REM_PIO2L_11}
 * 2. Set @p expsign to @p{u.xbits.expsign}.
 *    @llrref{LLRQ_LIBM_E_REM_PIO2L_ARM64___IEEE754_REM_PIO2L_01},
 *    @llrref{LLRQ_LIBM_E_REM_PIO2L_ARM64___IEEE754_REM_PIO2L_02},
 *    @llrref{LLRQ_LIBM_E_REM_PIO2L_ARM64___IEEE754_REM_PIO2L_03},
 *    @llrref{LLRQ_LIBM_E_REM_PIO2L_ARM64___IEEE754_REM_PIO2L_04},
 *    @llrref{LLRQ_LIBM_E_REM_PIO2L_ARM64___IEEE754_REM_PIO2L_05},
 *    @llrref{LLRQ_LIBM_E_REM_PIO2L_ARM64___IEEE754_REM_PIO2L_06},
 *    @llrref{LLRQ_LIBM_E_REM_PIO2L_ARM64___IEEE754_REM_PIO2L_07},
 *    @llrref{LLRQ_LIBM_E_REM_PIO2L_ARM64___IEEE754_REM_PIO2L_08},
 *    @llrref{LLRQ_LIBM_E_REM_PIO2L_ARM64___IEEE754_REM_PIO2L_09},
 *    @llrref{LLRQ_LIBM_E_REM_PIO2L_ARM64___IEEE754_REM_PIO2L_10},
 *    @llrref{LLRQ_LIBM_E_REM_PIO2L_ARM64___IEEE754_REM_PIO2L_11}
 * 3. Set @p ex to @p{expsign & 0x7fff}.
 *    @llrref{LLRQ_LIBM_E_REM_PIO2L_ARM64___IEEE754_REM_PIO2L_01},
 *    @llrref{LLRQ_LIBM_E_REM_PIO2L_ARM64___IEEE754_REM_PIO2L_02},
 *    @llrref{LLRQ_LIBM_E_REM_PIO2L_ARM64___IEEE754_REM_PIO2L_03},
 *    @llrref{LLRQ_LIBM_E_REM_PIO2L_ARM64___IEEE754_REM_PIO2L_04},
 *    @llrref{LLRQ_LIBM_E_REM_PIO2L_ARM64___IEEE754_REM_PIO2L_05},
 *    @llrref{LLRQ_LIBM_E_REM_PIO2L_ARM64___IEEE754_REM_PIO2L_06},
 *    @llrref{LLRQ_LIBM_E_REM_PIO2L_ARM64___IEEE754_REM_PIO2L_07},
 *    @llrref{LLRQ_LIBM_E_REM_PIO2L_ARM64___IEEE754_REM_PIO2L_08},
 *    @llrref{LLRQ_LIBM_E_REM_PIO2L_ARM64___IEEE754_REM_PIO2L_09},
 *    @llrref{LLRQ_LIBM_E_REM_PIO2L_ARM64___IEEE754_REM_PIO2L_10},
 *    @llrref{LLRQ_LIBM_E_REM_PIO2L_ARM64___IEEE754_REM_PIO2L_11}
 * 4. If @p ex is less than @p{LDBL_EXP_BIAS + 45}, or @p ex is equal to
 *    @p{LDBL_EXP_BIAS + 45} and @p{u.bits.manh} is less than
 *    @p{0x921fb54442d1LL}:
 *    @llrref{LLRQ_LIBM_E_REM_PIO2L_ARM64___IEEE754_REM_PIO2L_02},
 *    @llrref{LLRQ_LIBM_E_REM_PIO2L_ARM64___IEEE754_REM_PIO2L_03},
 *    @llrref{LLRQ_LIBM_E_REM_PIO2L_ARM64___IEEE754_REM_PIO2L_04},
 *    @llrref{LLRQ_LIBM_E_REM_PIO2L_ARM64___IEEE754_REM_PIO2L_05}
 *    1. Set @p fn to @p{x * invpio2 + LDBL_RNINT_SHIFT - LDBL_RNINT_SHIFT}.
 *       @llrref{LLRQ_LIBM_E_REM_PIO2L_ARM64___IEEE754_REM_PIO2L_02}
 *    2. Set @p n to @p{(int64_t)fn}.
 *       @llrref{LLRQ_LIBM_E_REM_PIO2L_ARM64___IEEE754_REM_PIO2L_02}
 *    3. Set @p r to @p{x - fn * pio2_1}.
 *       @llrref{LLRQ_LIBM_E_REM_PIO2L_ARM64___IEEE754_REM_PIO2L_02}
 *    4. Set @p w to @p{fn * pio2_1t}.
 *       @llrref{LLRQ_LIBM_E_REM_PIO2L_ARM64___IEEE754_REM_PIO2L_02}
 *    5. Set @p j to @p ex.
 *       @llrref{LLRQ_LIBM_E_REM_PIO2L_ARM64___IEEE754_REM_PIO2L_02}
 *    6. Set @p{y[0]} to @p{r - w}.
 *       @llrref{LLRQ_LIBM_E_REM_PIO2L_ARM64___IEEE754_REM_PIO2L_02}
 *    7. Set @p{u2.e} to @p{y[0]}.
 *       @llrref{LLRQ_LIBM_E_REM_PIO2L_ARM64___IEEE754_REM_PIO2L_02}
 *    8. Set @p ex1 to @p{u2.xbits.expsign & 0x7fff}.
 *       @llrref{LLRQ_LIBM_E_REM_PIO2L_ARM64___IEEE754_REM_PIO2L_02}
 *    9. Set @p i to @p{j - ex1}.
 *       @llrref{LLRQ_LIBM_E_REM_PIO2L_ARM64___IEEE754_REM_PIO2L_02}
 *    10. If @p i is greater than @p 51:
 *        @llrref{LLRQ_LIBM_E_REM_PIO2L_ARM64___IEEE754_REM_PIO2L_03},
 *        @llrref{LLRQ_LIBM_E_REM_PIO2L_ARM64___IEEE754_REM_PIO2L_04}
 *        1. Set @p t to @p r.
 *           @llrref{LLRQ_LIBM_E_REM_PIO2L_ARM64___IEEE754_REM_PIO2L_03}
 *        2. Set @p w to @p{fn * pio2_2}.
 *           @llrref{LLRQ_LIBM_E_REM_PIO2L_ARM64___IEEE754_REM_PIO2L_03}
 *        3. Set @p r to @p{t - w}.
 *           @llrref{LLRQ_LIBM_E_REM_PIO2L_ARM64___IEEE754_REM_PIO2L_03}
 *        4. Set @p w to @p{fn * pio2_2t - ((t - r) - w)}.
 *           @llrref{LLRQ_LIBM_E_REM_PIO2L_ARM64___IEEE754_REM_PIO2L_03}
 *        5. Set @p{y[0]} to @p{r - w}.
 *           @llrref{LLRQ_LIBM_E_REM_PIO2L_ARM64___IEEE754_REM_PIO2L_03}
 *        6. Set @p{u2.e} to @p{y[0]}.
 *           @llrref{LLRQ_LIBM_E_REM_PIO2L_ARM64___IEEE754_REM_PIO2L_03}
 *        7. Set @p ex1 to @p{u2.xbits.expsign & 0x7fff}.
 *           @llrref{LLRQ_LIBM_E_REM_PIO2L_ARM64___IEEE754_REM_PIO2L_03}
 *        8. Set @p i to @p{j - ex1}.
 *           @llrref{LLRQ_LIBM_E_REM_PIO2L_ARM64___IEEE754_REM_PIO2L_03}
 *        9. If @p i is greater than @p 119:
 *           @llrref{LLRQ_LIBM_E_REM_PIO2L_ARM64___IEEE754_REM_PIO2L_04}
 *           1. Set @p t to @p r.
 *           2. Set @p w to @p{fn * pio2_3}.
 *           3. Set @p r to @p{t - w}.
 *           4. Set @p w to @p{fn * pio2_3t - ((t - r) - w)}.
 *           5. Set @p{y[0]} to @p{r - w}.
 *    11. Set @p{y[1]} to @p{(r - y[0]) - w}.
 *        @llrref{LLRQ_LIBM_E_REM_PIO2L_ARM64___IEEE754_REM_PIO2L_05}
 *    12. Return @p n.
 *        @llrref{LLRQ_LIBM_E_REM_PIO2L_ARM64___IEEE754_REM_PIO2L_05}
 * 5. If @p ex is equal to @p{0x7fff}:
 *    @llrref{LLRQ_LIBM_E_REM_PIO2L_ARM64___IEEE754_REM_PIO2L_06}
 *    1. Set @p{y[0]} and @p{y[1]} to @p{x - x}.
 *    2. Return @p 0.
 * 6. Set @p{u1.e} to @p x.
 *    @llrref{LLRQ_LIBM_E_REM_PIO2L_ARM64___IEEE754_REM_PIO2L_07}
 * 7. Set @p e0 to @p{ex - LDBL_EXP_BIAS - 23}.
 *    @llrref{LLRQ_LIBM_E_REM_PIO2L_ARM64___IEEE754_REM_PIO2L_07}
 * 8. Set @p{u1.xbits.expsign} to @p{ex - e0}.
 *    @llrref{LLRQ_LIBM_E_REM_PIO2L_ARM64___IEEE754_REM_PIO2L_07}
 * 9. Set @p z to @p{u1.e}.
 *    @llrref{LLRQ_LIBM_E_REM_PIO2L_ARM64___IEEE754_REM_PIO2L_07}
 * 10. Set @p i to @p 0; then while @p i is less than @p 4, repeat (after each
 *     pass: increment @p i):
 *     @llrref{LLRQ_LIBM_E_REM_PIO2L_ARM64___IEEE754_REM_PIO2L_07}
 *     1. Set @p{tx[i]} to @p{(double)((int32_t)(z))}.
 *     2. Set @p z to @p{(z - tx[i]) * two24}.
 * 11. Set @p{tx[4]} to @p z.
 *     @llrref{LLRQ_LIBM_E_REM_PIO2L_ARM64___IEEE754_REM_PIO2L_07}
 * 12. Set @p nx to @p 5.
 *     @llrref{LLRQ_LIBM_E_REM_PIO2L_ARM64___IEEE754_REM_PIO2L_07}
 * 13. While @p{tx[nx - 1]} is equal to @p zero:
 *     @llrref{LLRQ_LIBM_E_REM_PIO2L_ARM64___IEEE754_REM_PIO2L_08}
 *     1. Decrement @p nx.
 * 14. Call @p{__kernel_rem_pio2()} with the arguments @p tx, @p ty, @p e0,
 *     @p nx and @p 3, and store the result in @p n.
 *     @llrref{LLRQ_LIBM_E_REM_PIO2L_ARM64___IEEE754_REM_PIO2L_09}
 * 15. Set @p t to @p{(long double)ty[2] + ty[1]}.
 *     @llrref{LLRQ_LIBM_E_REM_PIO2L_ARM64___IEEE754_REM_PIO2L_09}
 * 16. Set @p r to @p{t + ty[0]}.
 *     @llrref{LLRQ_LIBM_E_REM_PIO2L_ARM64___IEEE754_REM_PIO2L_09}
 * 17. Set @p w to @p{t - (r - ty[0])}.
 *     @llrref{LLRQ_LIBM_E_REM_PIO2L_ARM64___IEEE754_REM_PIO2L_09}
 * 18. If @p expsign is less than @p 0:
 *     @llrref{LLRQ_LIBM_E_REM_PIO2L_ARM64___IEEE754_REM_PIO2L_10}
 *     1. Set @p{y[0]} to @p{-r}.
 *     2. Set @p{y[1]} to @p{-w}.
 *     3. Return @p{-n}.
 * 19. Set @p{y[0]} to @p r.
 *     @llrref{LLRQ_LIBM_E_REM_PIO2L_ARM64___IEEE754_REM_PIO2L_11}
 * 20. Set @p{y[1]} to @p w.
 *     @llrref{LLRQ_LIBM_E_REM_PIO2L_ARM64___IEEE754_REM_PIO2L_11}
 * 21. Return @p n. @llrref{LLRQ_LIBM_E_REM_PIO2L_ARM64___IEEE754_REM_PIO2L_11}
 *
 * @calls
 * - `__kernel_rem_pio2()`
 */
int
__ieee754_rem_pio2l(long double x, long double *y)
{
	ieee_l2bits_t u,u1;
	long double z,w,t,r,fn;
	double tx[5],ty[3];
	int64_t n;
	int e0,ex,i,j,nx;
	int16_t expsign;

	u.e = x;
	expsign = u.xbits.expsign;
	ex = expsign & 0x7fff;
	if (ex < LDBL_EXP_BIAS + 45 || (ex == LDBL_EXP_BIAS + 45 &&
	    u.bits.manh < 0x921fb54442d1LL)) {
	    /* |x| ~< 2^45*(pi/2), medium size */
	    /* TODO: use only double precision for fn, as in expl(). */
	    fn = x * invpio2 + LDBL_RNINT_SHIFT - LDBL_RNINT_SHIFT;
	    n = (int64_t)fn;
	    r = x - fn * pio2_1;
	    w = fn * pio2_1t;	/* 1st round good to 180 bit */
	    {
		ieee_l2bits_t u2;
	        int ex1;
	        j = ex;
	        y[0] = r - w;
		u2.e = y[0];
		ex1 = u2.xbits.expsign & 0x7fff;
	        i = j - ex1;
	        if(i > 51) {  /* 2nd iteration needed, good to 248 */
		    t = r;
		    w = fn * pio2_2;
		    r = t - w;
		    w = fn * pio2_2t - ((t - r) - w);
		    y[0] = r - w;
		    u2.e = y[0];
		    ex1 = u2.xbits.expsign & 0x7fff;
		    i = j - ex1;
		    if(i > 119) {	/* 3rd iteration need, 316 bits acc */
		    	t = r;	/* will cover all possible cases */
		    	w = fn * pio2_3;
		    	r = t - w;
		    	w = fn * pio2_3t - ((t - r) - w);
		    	y[0] = r - w;
		    }
		}
	    }
	    y[1] = (r - y[0]) - w;
	    return n;
	}
    /*
     * all other (large) arguments
     */
	if(ex == 0x7fff) {		/* x is inf or NaN */
	    y[0] = y[1] = x - x; return 0;
	}
    /* set z = scalbn(|x|,ilogb(x)-23) */
	u1.e = x;
	e0 = ex - LDBL_EXP_BIAS - 23;		/* e0 = ilogb(|x|)-23; */
	u1.xbits.expsign = ex - e0;
	z = u1.e;
	for(i = 0;i < 4;i++) {
		tx[i] = (double)((int32_t)(z));
		z = (z - tx[i]) * two24;
	}
	tx[4] = z;
	nx = 5;
	while(tx[nx - 1] == zero) {
	    nx--;	/* skip zero term */
	}
	n = __kernel_rem_pio2(tx,ty,e0,nx,3);
	t = (long double)ty[2] + ty[1];
	r = t + ty[0];
	w = t - (r - ty[0]);
	if(expsign < 0) {y[0] = -r; y[1] = -w; return -n;}
	y[0] = r; y[1] = w; return n;
}
