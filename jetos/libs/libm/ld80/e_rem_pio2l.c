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
 * lib/msun/ld80/e_rem_pio2l.h (main, 2813ca7d2514) to libpok's mathematical
 * library, as ld80/e_rem_pio2l.c: the code for the long double of x86_64 (the
 * 80-bit extended format, whose leading bit is explicit), built for that
 * architecture only, the code for the other format being in
 * libpok/libm/ld128/e_rem_pio2l.c; __ieee754_rem_pio2l(), a static inline
 * function of that header, is a function of its own C file, declared in
 * math_private.h, for sinl(), cosl() and tanl(); the union is the typedef
 * ieee_l2bits_t of libpok/libm/fpmath.h; BIAS is LDBL_EXP_BIAS of
 * math_private.h; rnintl() of FreeBSD's math_private.h is written out as the
 * sum and the difference with LDBL_RNINT_SHIFT of libpok/libm/<arch>/_fpmath.h;
 * the comment that described the function is in its Doxygen header; the switch
 * for amd64 and i386 is resolved to its branch for x86_64, whose constants are
 * sums of two volatile doubles: the macros that stood for the sums (invpio2,
 * pio2_1t, pio2_2t and pio2_3t) are written out where they are used; irint() is
 * a conversion to int, as FreeBSD defines it on the architectures without x87
 * (the value is an integer); a comment that went past 80 columns is on a line
 * of its own; the file and the function have Doxygen headers, with their
 * requirements.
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
 * @p{__ieee754_rem_pio2l()} of libm for the long double of x86_64 (FreeBSD
 * msun, from fdlibm of Sun Microsystems).
 */

#include <float.h>
#include <math.h>
#include <stdint.h>

#include "fpmath.h"
#include "math_private.h"

/*
 * invpio2:  64 bits of 2/pi
 * pio2_1:   first  39 bits of pi/2
 * pio2_1t:  pi/2 - pio2_1
 * pio2_2:   second 39 bits of pi/2
 * pio2_2t:  pi/2 - (pio2_1+pio2_2)
 * pio2_3:   third  39 bits of pi/2
 * pio2_3t:  pi/2 - (pio2_1+pio2_2+pio2_3)
 */

static const double
zero = 0.00000000000000000000e+00, /* 0x00000000, 0x00000000 */
two24 = 1.67772160000000000000e+07, /* 0x41700000, 0x00000000 */
pio2_1 = 1.57079632679597125389e+00,	/* 0x3FF921FB, 0x54444000 */
pio2_2 = -1.07463465549783099519e-12,	/* -0x12e7b967674000.0p-92 */
pio2_3 = 6.36831716351370313614e-25;	/*  0x18a2e037074000.0p-133 */

/* Long double constants are slow on these arches, and broken on i386. */
static const volatile double
invpio2hi = 6.3661977236758138e-01,	/*  0x145f306dc9c883.0p-53 */
invpio2lo = -3.9356538861223811e-17,	/* -0x16b00000000000.0p-107 */
pio2_1thi = -1.0746346554971943e-12,	/* -0x12e7b9676733af.0p-92 */
pio2_1tlo = 8.8451028997905949e-29,	/*  0x1c080000000000.0p-146 */
pio2_2thi = 6.3683171635109499e-25,	/*  0x18a2e03707344a.0p-133 */
pio2_2tlo = 2.3183081793789774e-41,	/*  0x10280000000000.0p-187 */
pio2_3thi = -2.7529965190440717e-37,	/* -0x176b7ed8fbbacc.0p-174 */
pio2_3tlo = -4.2006647512740502e-54;	/* -0x19c00000000000.0p-230 */

/**
 * @funcname __ieee754_rem_pio2l
 *
 * @description
 * Reduces x modulo pi/2 for sinl(), cosl() and tanl(), for the long double of
 * x86_64 (the 80-bit extended format, whose significand holds its leading bit):
 * it returns n, an integer nearest to x divided by pi/2, whose last bits give
 * the quadrant, and stores the remainder x - n*pi/2 as the sum of y[0] and its
 * tail y[1]. Below about 2 raised to the power 25 times pi/2, @p n is x times
 * 2/pi rounded to an integer and pi/2 is subtracted in parts of 39 bits, one to
 * three of them, until the remainder keeps enough bits (102, 141 or 180 bits of
 * pi/2 in all); above, the 64 bits of x are split into three pieces of 24 bits
 * and reduced by __kernel_rem_pio2() to a double-double; infinities and NaNs
 * give NaNs.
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
 * @row{pio2_1, const double, The first 39 bits of pi/2}
 * @row{pio2_2, const double, The second 39 bits of pi/2}
 * @row{pio2_3, const double, The third 39 bits of pi/2}
 * @row{invpio2hi, const volatile double, 2/pi, as the sum of @p invpio2hi and
 *   @p invpio2lo (64 bits): its leading part}
 * @row{invpio2lo, const volatile double, The tail of 2/pi}
 * @row{pio2_1thi, const volatile double, pi/2 - (pio2_1), as the sum of
 *   @p pio2_1thi and @p pio2_1tlo: its leading part}
 * @row{pio2_1tlo, const volatile double, The tail of pi/2 - (pio2_1)}
 * @row{pio2_2thi, const volatile double, pi/2 - (pio2_1 + pio2_2), as the sum
 *   of @p pio2_2thi and @p pio2_2tlo: its leading part}
 * @row{pio2_2tlo, const volatile double, The tail of pi/2 - (pio2_1 + pio2_2)}
 * @row{pio2_3thi, const volatile double, pi/2 - (pio2_1 + pio2_2 + pio2_3), as
 *   the sum of @p pio2_3thi and @p pio2_3tlo: its leading part}
 * @row{pio2_3tlo, const volatile double, The tail of pi/2 - (pio2_1 + pio2_2 +
 *   pio2_3)}
 * @endtable
 *
 * @locals
 * @table
 * @row{u, ieee_l2bits_t, @p x and its fields}
 * @row{u1, ieee_l2bits_t, @p x scaled to an exponent of 23}
 * @row{z, long double, @p x scaled, then the rest of it}
 * @row{w, long double, A product of @p fn and a part of pi/2, then the tail of
 *   the remainder}
 * @row{t, long double, The remainder before a subtraction}
 * @row{r, long double, The remainder}
 * @row{fn, long double, @p x times 2/pi rounded to an integer}
 * @row{tx, double[3], The pieces of 24 bits of @p x}
 * @row{ty, double[2], The remainder of @p{__kernel_rem_pio2()}}
 * @row{n, int, The quadrant: the result}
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
 * - @hlrid{HLRQ_LIBM_E_REM_PIO2L_X86_64___IEEE754_REM_PIO2L_01}: If @p x is
 *   finite and its magnitude is less than 0x1.921fb544p+25,
 *   @p{__ieee754_rem_pio2l()} shall return an integer @p n nearest to @p x
 *   divided by pi/2, and store in @p{y[0]} the remainder @p x - @p n*pi/2
 *   rounded to a long double and in @p{y[1]} the remainder minus @p{y[0]},
 *   rounded to a long double.
 *   @traced_from{SRQ_LIBM_TRIG_005, SRQ_LIBM_TRIG_006, SRQ_LIBM_TRIG_007}
 *   @traces_to{LLRQ_LIBM_E_REM_PIO2L_X86_64___IEEE754_REM_PIO2L_01,
 *     LLRQ_LIBM_E_REM_PIO2L_X86_64___IEEE754_REM_PIO2L_02,
 *     LLRQ_LIBM_E_REM_PIO2L_X86_64___IEEE754_REM_PIO2L_03,
 *     LLRQ_LIBM_E_REM_PIO2L_X86_64___IEEE754_REM_PIO2L_04,
 *     LLRQ_LIBM_E_REM_PIO2L_X86_64___IEEE754_REM_PIO2L_05}
 * - @hlrid{HLRQ_LIBM_E_REM_PIO2L_X86_64___IEEE754_REM_PIO2L_02}: If @p x is
 *   finite and its magnitude is at least 0x1.921fb544p+25,
 *   @p{__ieee754_rem_pio2l()} shall return an integer @p n whose last three
 *   bits are those of an integer nearest to @p x divided by pi/2, and store in
 *   @p{y[0]} the remainder @p x - @p n*pi/2 rounded to a long double and in
 *   @p{y[1]} the remainder minus @p{y[0]}, rounded to a long double.
 *   @traced_from{SRQ_LIBM_TRIG_005, SRQ_LIBM_TRIG_006, SRQ_LIBM_TRIG_007}
 *   @traces_to{LLRQ_LIBM_E_REM_PIO2L_X86_64___IEEE754_REM_PIO2L_01,
 *     LLRQ_LIBM_E_REM_PIO2L_X86_64___IEEE754_REM_PIO2L_07,
 *     LLRQ_LIBM_E_REM_PIO2L_X86_64___IEEE754_REM_PIO2L_08,
 *     LLRQ_LIBM_E_REM_PIO2L_X86_64___IEEE754_REM_PIO2L_09,
 *     LLRQ_LIBM_E_REM_PIO2L_X86_64___IEEE754_REM_PIO2L_10,
 *     LLRQ_LIBM_E_REM_PIO2L_X86_64___IEEE754_REM_PIO2L_11}
 * - @hlrid{HLRQ_LIBM_E_REM_PIO2L_X86_64___IEEE754_REM_PIO2L_03}: If @p x is an
 *   infinity or a NaN, @p{__ieee754_rem_pio2l()} shall store a NaN in @p{y[0]}
 *   and @p{y[1]} and return 0, raising @p{FE_INVALID} if @p x is an infinity.
 *   @traced_from{SRQ_LIBM_TRIG_005, SRQ_LIBM_TRIG_006, SRQ_LIBM_TRIG_007}
 *   @traces_to{LLRQ_LIBM_E_REM_PIO2L_X86_64___IEEE754_REM_PIO2L_01,
 *     LLRQ_LIBM_E_REM_PIO2L_X86_64___IEEE754_REM_PIO2L_06}
 *
 * @llr
 * - @llrid{LLRQ_LIBM_E_REM_PIO2L_X86_64___IEEE754_REM_PIO2L_01}:
 *   @p{__ieee754_rem_pio2l()} shall set @p{u.e} to @p x, @p expsign to
 *   @p{u.xbits.expsign} and @p ex to @p{expsign & 0x7fff}.
 *   @traced_from{HLRQ_LIBM_E_REM_PIO2L_X86_64___IEEE754_REM_PIO2L_01,
 *     HLRQ_LIBM_E_REM_PIO2L_X86_64___IEEE754_REM_PIO2L_02,
 *     HLRQ_LIBM_E_REM_PIO2L_X86_64___IEEE754_REM_PIO2L_03}
 * - @llrid{LLRQ_LIBM_E_REM_PIO2L_X86_64___IEEE754_REM_PIO2L_02}: If @p ex is
 *   less than @p{LDBL_EXP_BIAS + 25}, or equal to it with @p{u.bits.manh} less
 *   than @p{0xc90fdaa2} (the magnitude of @p x is less than 0x1.921fb544p+25),
 *   @p{__ieee754_rem_pio2l()} shall set @p fn to @p{x * ((long
 *   double)invpio2hi + invpio2lo) + LDBL_RNINT_SHIFT - LDBL_RNINT_SHIFT}, @p n
 *   to @p{(int)fn}, @p r to @p{x - fn * pio2_1}, @p w to @p{fn * ((long
 *   double)pio2_1thi + pio2_1tlo)}, @p j to @p ex, @p{y[0]} to @p{r - w},
 *   @p{u2.e} to @p{y[0]}, @p ex1 to @p{u2.xbits.expsign & 0x7fff} and @p i to
 *   @p{j - ex1}.
 *   @traced_from{HLRQ_LIBM_E_REM_PIO2L_X86_64___IEEE754_REM_PIO2L_01}
 * - @llrid{LLRQ_LIBM_E_REM_PIO2L_X86_64___IEEE754_REM_PIO2L_03}: If and only if
 *   @p ex is less than @p{LDBL_EXP_BIAS + 25}, or equal to it with
 *   @p{u.bits.manh} less than @p{0xc90fdaa2} (the magnitude of @p x is less
 *   than 0x1.921fb544p+25) and @p i is greater than 22,
 *   @p{__ieee754_rem_pio2l()} shall then set @p t to @p r, @p w to
 *   @p{fn * pio2_2}, @p r to @p{t - w}, @p w to @p{fn * ((long
 *   double)pio2_2thi + pio2_2tlo) - ((t - r) - w)}, @p{y[0]} to @p{r - w},
 *   @p{u2.e} to @p{y[0]}, @p ex1 to @p{u2.xbits.expsign & 0x7fff} and @p i to
 *   @p{j - ex1}.
 *   @traced_from{HLRQ_LIBM_E_REM_PIO2L_X86_64___IEEE754_REM_PIO2L_01}
 * - @llrid{LLRQ_LIBM_E_REM_PIO2L_X86_64___IEEE754_REM_PIO2L_04}: If and only if
 *   @p ex is less than @p{LDBL_EXP_BIAS + 25}, or equal to it with
 *   @p{u.bits.manh} less than @p{0xc90fdaa2} (the magnitude of @p x is less
 *   than 0x1.921fb544p+25), @p i is greater than 22 and the @p i of LLR 03 is
 *   greater than 61, @p{__ieee754_rem_pio2l()} shall then set @p t to @p r,
 *   @p w to @p{fn * pio2_3}, @p r to @p{t - w}, @p w to @p{fn * ((long
 *   double)pio2_3thi + pio2_3tlo) - ((t - r) - w)} and @p{y[0]} to @p{r - w}.
 *   @traced_from{HLRQ_LIBM_E_REM_PIO2L_X86_64___IEEE754_REM_PIO2L_01}
 * - @llrid{LLRQ_LIBM_E_REM_PIO2L_X86_64___IEEE754_REM_PIO2L_05}: If @p ex is
 *   less than @p{LDBL_EXP_BIAS + 25}, or equal to it with @p{u.bits.manh} less
 *   than @p{0xc90fdaa2} (the magnitude of @p x is less than 0x1.921fb544p+25),
 *   @p{__ieee754_rem_pio2l()} shall then set @p{y[1]} to @p{(r - y[0]) - w} and
 *   return @p n.
 *   @traced_from{HLRQ_LIBM_E_REM_PIO2L_X86_64___IEEE754_REM_PIO2L_01}
 * - @llrid{LLRQ_LIBM_E_REM_PIO2L_X86_64___IEEE754_REM_PIO2L_06}: If @p ex is
 *   greater than @p{LDBL_EXP_BIAS + 25}, or equal to it with @p{u.bits.manh}
 *   not less than @p{0xc90fdaa2} and @p ex is @p{0x7fff} (@p x is an infinity
 *   or a NaN), @p{__ieee754_rem_pio2l()} shall set @p{y[0]} and @p{y[1]} to
 *   @p{x - x} and return 0.
 *   @traced_from{HLRQ_LIBM_E_REM_PIO2L_X86_64___IEEE754_REM_PIO2L_03}
 * - @llrid{LLRQ_LIBM_E_REM_PIO2L_X86_64___IEEE754_REM_PIO2L_07}: If @p ex is
 *   greater than @p{LDBL_EXP_BIAS + 25}, or equal to it with @p{u.bits.manh}
 *   not less than @p{0xc90fdaa2} and @p ex is not @p{0x7fff},
 *   @p{__ieee754_rem_pio2l()} shall set @p{u1.e} to @p x, @p e0 to @p{ex -
 *   LDBL_EXP_BIAS - 23}, @p{u1.xbits.expsign} to @p{ex - e0} and @p z to
 *   @p{u1.e}, then, for @p i from 0 to 1, set @p{tx[i]} to
 *   @p{(double)((int32_t)(z))} and @p z to @p{(z - tx[i]) * two24}, and set
 *   @p{tx[2]} to @p z and @p nx to 3.
 *   @traced_from{HLRQ_LIBM_E_REM_PIO2L_X86_64___IEEE754_REM_PIO2L_02}
 * - @llrid{LLRQ_LIBM_E_REM_PIO2L_X86_64___IEEE754_REM_PIO2L_08}: If @p ex is
 *   greater than @p{LDBL_EXP_BIAS + 25}, or equal to it with @p{u.bits.manh}
 *   not less than @p{0xc90fdaa2} and @p ex is not @p{0x7fff},
 *   @p{__ieee754_rem_pio2l()} shall then decrement @p nx while @p{tx[nx - 1]}
 *   is equal to @p zero.
 *   @traced_from{HLRQ_LIBM_E_REM_PIO2L_X86_64___IEEE754_REM_PIO2L_02}
 * - @llrid{LLRQ_LIBM_E_REM_PIO2L_X86_64___IEEE754_REM_PIO2L_09}: If @p ex is
 *   greater than @p{LDBL_EXP_BIAS + 25}, or equal to it with @p{u.bits.manh}
 *   not less than @p{0xc90fdaa2} and @p ex is not @p{0x7fff},
 *   @p{__ieee754_rem_pio2l()} shall then call @p{__kernel_rem_pio2()} once with
 *   @p tx, @p ty, @p e0, @p nx and 2, set @p n to its result and set @p r to
 *   @p{(long double)ty[0] + ty[1]} and @p w to @p{ty[1] - (r - ty[0])}.
 *   @traced_from{HLRQ_LIBM_E_REM_PIO2L_X86_64___IEEE754_REM_PIO2L_02}
 * - @llrid{LLRQ_LIBM_E_REM_PIO2L_X86_64___IEEE754_REM_PIO2L_10}: If @p ex is
 *   greater than @p{LDBL_EXP_BIAS + 25}, or equal to it with @p{u.bits.manh}
 *   not less than @p{0xc90fdaa2}, @p ex is not @p{0x7fff} and @p expsign is
 *   less than 0, @p{__ieee754_rem_pio2l()} shall then set @p{y[0]} to @p{-r}
 *   and @p{y[1]} to @p{-w}, and return @p{-n}.
 *   @traced_from{HLRQ_LIBM_E_REM_PIO2L_X86_64___IEEE754_REM_PIO2L_02}
 * - @llrid{LLRQ_LIBM_E_REM_PIO2L_X86_64___IEEE754_REM_PIO2L_11}: If @p ex is
 *   greater than @p{LDBL_EXP_BIAS + 25}, or equal to it with @p{u.bits.manh}
 *   not less than @p{0xc90fdaa2}, @p ex is not @p{0x7fff} and @p expsign is not
 *   less than 0, @p{__ieee754_rem_pio2l()} shall then set @p{y[0]} to @p r and
 *   @p{y[1]} to @p w, and return @p n.
 *   @traced_from{HLRQ_LIBM_E_REM_PIO2L_X86_64___IEEE754_REM_PIO2L_02}
 *
 * @design
 * 1. Set @p{u.e} to @p x.
 *    @llrref{LLRQ_LIBM_E_REM_PIO2L_X86_64___IEEE754_REM_PIO2L_01},
 *    @llrref{LLRQ_LIBM_E_REM_PIO2L_X86_64___IEEE754_REM_PIO2L_02},
 *    @llrref{LLRQ_LIBM_E_REM_PIO2L_X86_64___IEEE754_REM_PIO2L_03},
 *    @llrref{LLRQ_LIBM_E_REM_PIO2L_X86_64___IEEE754_REM_PIO2L_04},
 *    @llrref{LLRQ_LIBM_E_REM_PIO2L_X86_64___IEEE754_REM_PIO2L_05},
 *    @llrref{LLRQ_LIBM_E_REM_PIO2L_X86_64___IEEE754_REM_PIO2L_06},
 *    @llrref{LLRQ_LIBM_E_REM_PIO2L_X86_64___IEEE754_REM_PIO2L_07},
 *    @llrref{LLRQ_LIBM_E_REM_PIO2L_X86_64___IEEE754_REM_PIO2L_08},
 *    @llrref{LLRQ_LIBM_E_REM_PIO2L_X86_64___IEEE754_REM_PIO2L_09},
 *    @llrref{LLRQ_LIBM_E_REM_PIO2L_X86_64___IEEE754_REM_PIO2L_10},
 *    @llrref{LLRQ_LIBM_E_REM_PIO2L_X86_64___IEEE754_REM_PIO2L_11}
 * 2. Set @p expsign to @p{u.xbits.expsign}.
 *    @llrref{LLRQ_LIBM_E_REM_PIO2L_X86_64___IEEE754_REM_PIO2L_01},
 *    @llrref{LLRQ_LIBM_E_REM_PIO2L_X86_64___IEEE754_REM_PIO2L_02},
 *    @llrref{LLRQ_LIBM_E_REM_PIO2L_X86_64___IEEE754_REM_PIO2L_03},
 *    @llrref{LLRQ_LIBM_E_REM_PIO2L_X86_64___IEEE754_REM_PIO2L_04},
 *    @llrref{LLRQ_LIBM_E_REM_PIO2L_X86_64___IEEE754_REM_PIO2L_05},
 *    @llrref{LLRQ_LIBM_E_REM_PIO2L_X86_64___IEEE754_REM_PIO2L_06},
 *    @llrref{LLRQ_LIBM_E_REM_PIO2L_X86_64___IEEE754_REM_PIO2L_07},
 *    @llrref{LLRQ_LIBM_E_REM_PIO2L_X86_64___IEEE754_REM_PIO2L_08},
 *    @llrref{LLRQ_LIBM_E_REM_PIO2L_X86_64___IEEE754_REM_PIO2L_09},
 *    @llrref{LLRQ_LIBM_E_REM_PIO2L_X86_64___IEEE754_REM_PIO2L_10},
 *    @llrref{LLRQ_LIBM_E_REM_PIO2L_X86_64___IEEE754_REM_PIO2L_11}
 * 3. Set @p ex to @p{expsign & 0x7fff}.
 *    @llrref{LLRQ_LIBM_E_REM_PIO2L_X86_64___IEEE754_REM_PIO2L_01},
 *    @llrref{LLRQ_LIBM_E_REM_PIO2L_X86_64___IEEE754_REM_PIO2L_02},
 *    @llrref{LLRQ_LIBM_E_REM_PIO2L_X86_64___IEEE754_REM_PIO2L_03},
 *    @llrref{LLRQ_LIBM_E_REM_PIO2L_X86_64___IEEE754_REM_PIO2L_04},
 *    @llrref{LLRQ_LIBM_E_REM_PIO2L_X86_64___IEEE754_REM_PIO2L_05},
 *    @llrref{LLRQ_LIBM_E_REM_PIO2L_X86_64___IEEE754_REM_PIO2L_06},
 *    @llrref{LLRQ_LIBM_E_REM_PIO2L_X86_64___IEEE754_REM_PIO2L_07},
 *    @llrref{LLRQ_LIBM_E_REM_PIO2L_X86_64___IEEE754_REM_PIO2L_08},
 *    @llrref{LLRQ_LIBM_E_REM_PIO2L_X86_64___IEEE754_REM_PIO2L_09},
 *    @llrref{LLRQ_LIBM_E_REM_PIO2L_X86_64___IEEE754_REM_PIO2L_10},
 *    @llrref{LLRQ_LIBM_E_REM_PIO2L_X86_64___IEEE754_REM_PIO2L_11}
 * 4. If @p ex is less than @p{LDBL_EXP_BIAS + 25}, or @p ex is equal to
 *    @p{LDBL_EXP_BIAS + 25} and @p{u.bits.manh} is less than @p{0xc90fdaa2}:
 *    @llrref{LLRQ_LIBM_E_REM_PIO2L_X86_64___IEEE754_REM_PIO2L_02},
 *    @llrref{LLRQ_LIBM_E_REM_PIO2L_X86_64___IEEE754_REM_PIO2L_03},
 *    @llrref{LLRQ_LIBM_E_REM_PIO2L_X86_64___IEEE754_REM_PIO2L_04},
 *    @llrref{LLRQ_LIBM_E_REM_PIO2L_X86_64___IEEE754_REM_PIO2L_05}
 *    1. Set @p fn to @p{x * ((long double)invpio2hi + invpio2lo) +
 *       LDBL_RNINT_SHIFT - LDBL_RNINT_SHIFT}.
 *       @llrref{LLRQ_LIBM_E_REM_PIO2L_X86_64___IEEE754_REM_PIO2L_02}
 *    2. Set @p n to @p{(int)fn}.
 *       @llrref{LLRQ_LIBM_E_REM_PIO2L_X86_64___IEEE754_REM_PIO2L_02}
 *    3. Set @p r to @p{x - fn * pio2_1}.
 *       @llrref{LLRQ_LIBM_E_REM_PIO2L_X86_64___IEEE754_REM_PIO2L_02}
 *    4. Set @p w to @p{fn * ((long double)pio2_1thi + pio2_1tlo)}.
 *       @llrref{LLRQ_LIBM_E_REM_PIO2L_X86_64___IEEE754_REM_PIO2L_02}
 *    5. Set @p j to @p ex.
 *       @llrref{LLRQ_LIBM_E_REM_PIO2L_X86_64___IEEE754_REM_PIO2L_02}
 *    6. Set @p{y[0]} to @p{r - w}.
 *       @llrref{LLRQ_LIBM_E_REM_PIO2L_X86_64___IEEE754_REM_PIO2L_02}
 *    7. Set @p{u2.e} to @p{y[0]}.
 *       @llrref{LLRQ_LIBM_E_REM_PIO2L_X86_64___IEEE754_REM_PIO2L_02}
 *    8. Set @p ex1 to @p{u2.xbits.expsign & 0x7fff}.
 *       @llrref{LLRQ_LIBM_E_REM_PIO2L_X86_64___IEEE754_REM_PIO2L_02}
 *    9. Set @p i to @p{j - ex1}.
 *       @llrref{LLRQ_LIBM_E_REM_PIO2L_X86_64___IEEE754_REM_PIO2L_02}
 *    10. If @p i is greater than @p 22:
 *        @llrref{LLRQ_LIBM_E_REM_PIO2L_X86_64___IEEE754_REM_PIO2L_03},
 *        @llrref{LLRQ_LIBM_E_REM_PIO2L_X86_64___IEEE754_REM_PIO2L_04}
 *        1. Set @p t to @p r.
 *           @llrref{LLRQ_LIBM_E_REM_PIO2L_X86_64___IEEE754_REM_PIO2L_03}
 *        2. Set @p w to @p{fn * pio2_2}.
 *           @llrref{LLRQ_LIBM_E_REM_PIO2L_X86_64___IEEE754_REM_PIO2L_03}
 *        3. Set @p r to @p{t - w}.
 *           @llrref{LLRQ_LIBM_E_REM_PIO2L_X86_64___IEEE754_REM_PIO2L_03}
 *        4. Set @p w to @p{fn * ((long double)pio2_2thi + pio2_2tlo) - ((t -
 *           r) - w)}.
 *           @llrref{LLRQ_LIBM_E_REM_PIO2L_X86_64___IEEE754_REM_PIO2L_03}
 *        5. Set @p{y[0]} to @p{r - w}.
 *           @llrref{LLRQ_LIBM_E_REM_PIO2L_X86_64___IEEE754_REM_PIO2L_03}
 *        6. Set @p{u2.e} to @p{y[0]}.
 *           @llrref{LLRQ_LIBM_E_REM_PIO2L_X86_64___IEEE754_REM_PIO2L_03}
 *        7. Set @p ex1 to @p{u2.xbits.expsign & 0x7fff}.
 *           @llrref{LLRQ_LIBM_E_REM_PIO2L_X86_64___IEEE754_REM_PIO2L_03}
 *        8. Set @p i to @p{j - ex1}.
 *           @llrref{LLRQ_LIBM_E_REM_PIO2L_X86_64___IEEE754_REM_PIO2L_03}
 *        9. If @p i is greater than @p 61:
 *           @llrref{LLRQ_LIBM_E_REM_PIO2L_X86_64___IEEE754_REM_PIO2L_04}
 *           1. Set @p t to @p r.
 *           2. Set @p w to @p{fn * pio2_3}.
 *           3. Set @p r to @p{t - w}.
 *           4. Set @p w to @p{fn * ((long double)pio2_3thi +
 *              pio2_3tlo) - ((t - r) - w)}.
 *           5. Set @p{y[0]} to @p{r - w}.
 *    11. Set @p{y[1]} to @p{(r - y[0]) - w}.
 *        @llrref{LLRQ_LIBM_E_REM_PIO2L_X86_64___IEEE754_REM_PIO2L_05}
 *    12. Return @p n.
 *        @llrref{LLRQ_LIBM_E_REM_PIO2L_X86_64___IEEE754_REM_PIO2L_05}
 * 5. If @p ex is equal to @p{0x7fff}:
 *    @llrref{LLRQ_LIBM_E_REM_PIO2L_X86_64___IEEE754_REM_PIO2L_06}
 *    1. Set @p{y[0]} and @p{y[1]} to @p{x - x}.
 *    2. Return @p 0.
 * 6. Set @p{u1.e} to @p x.
 *    @llrref{LLRQ_LIBM_E_REM_PIO2L_X86_64___IEEE754_REM_PIO2L_07}
 * 7. Set @p e0 to @p{ex - LDBL_EXP_BIAS - 23}.
 *    @llrref{LLRQ_LIBM_E_REM_PIO2L_X86_64___IEEE754_REM_PIO2L_07}
 * 8. Set @p{u1.xbits.expsign} to @p{ex - e0}.
 *    @llrref{LLRQ_LIBM_E_REM_PIO2L_X86_64___IEEE754_REM_PIO2L_07}
 * 9. Set @p z to @p{u1.e}.
 *    @llrref{LLRQ_LIBM_E_REM_PIO2L_X86_64___IEEE754_REM_PIO2L_07}
 * 10. Set @p i to @p 0; then while @p i is less than @p 2, repeat (after each
 *     pass: increment @p i):
 *     @llrref{LLRQ_LIBM_E_REM_PIO2L_X86_64___IEEE754_REM_PIO2L_07}
 *     1. Set @p{tx[i]} to @p{(double)((int32_t)(z))}.
 *     2. Set @p z to @p{(z - tx[i]) * two24}.
 * 11. Set @p{tx[2]} to @p z.
 *     @llrref{LLRQ_LIBM_E_REM_PIO2L_X86_64___IEEE754_REM_PIO2L_07}
 * 12. Set @p nx to @p 3.
 *     @llrref{LLRQ_LIBM_E_REM_PIO2L_X86_64___IEEE754_REM_PIO2L_07}
 * 13. While @p{tx[nx - 1]} is equal to @p zero:
 *     @llrref{LLRQ_LIBM_E_REM_PIO2L_X86_64___IEEE754_REM_PIO2L_08}
 *     1. Decrement @p nx.
 * 14. Call @p{__kernel_rem_pio2()} with the arguments @p tx, @p ty, @p e0,
 *     @p nx and @p 2, and store the result in @p n.
 *     @llrref{LLRQ_LIBM_E_REM_PIO2L_X86_64___IEEE754_REM_PIO2L_09}
 * 15. Set @p r to @p{(long double)ty[0] + ty[1]}.
 *     @llrref{LLRQ_LIBM_E_REM_PIO2L_X86_64___IEEE754_REM_PIO2L_09}
 * 16. Set @p w to @p{ty[1] - (r - ty[0])}.
 *     @llrref{LLRQ_LIBM_E_REM_PIO2L_X86_64___IEEE754_REM_PIO2L_09}
 * 17. If @p expsign is less than @p 0:
 *     @llrref{LLRQ_LIBM_E_REM_PIO2L_X86_64___IEEE754_REM_PIO2L_10}
 *     1. Set @p{y[0]} to @p{-r}.
 *     2. Set @p{y[1]} to @p{-w}.
 *     3. Return @p{-n}.
 * 18. Set @p{y[0]} to @p r.
 *     @llrref{LLRQ_LIBM_E_REM_PIO2L_X86_64___IEEE754_REM_PIO2L_11}
 * 19. Set @p{y[1]} to @p w.
 *     @llrref{LLRQ_LIBM_E_REM_PIO2L_X86_64___IEEE754_REM_PIO2L_11}
 * 20. Return @p n. @llrref{LLRQ_LIBM_E_REM_PIO2L_X86_64___IEEE754_REM_PIO2L_11}
 *
 * @calls
 * - `__kernel_rem_pio2()`
 */
int
__ieee754_rem_pio2l(long double x, long double *y)
{
	ieee_l2bits_t u,u1;
	long double z,w,t,r,fn;
	double tx[3],ty[2];
	int e0,ex,i,j,nx,n;
	int16_t expsign;

	u.e = x;
	expsign = u.xbits.expsign;
	ex = expsign & 0x7fff;
	if (ex < LDBL_EXP_BIAS + 25 ||
	    (ex == LDBL_EXP_BIAS + 25 && u.bits.manh < 0xc90fdaa2)) {
	    /* |x| ~< 2^25*(pi/2), medium size */
	    fn = x * ((long double)invpio2hi + invpio2lo) + LDBL_RNINT_SHIFT -
		LDBL_RNINT_SHIFT;
	    n = (int)fn;
	    r = x - fn * pio2_1;
	    /* 1st round good to 102 bit */
	    w = fn * ((long double)pio2_1thi + pio2_1tlo);
	    {
		ieee_l2bits_t u2;
	        int ex1;
	        j = ex;
	        y[0] = r - w;
		u2.e = y[0];
		ex1 = u2.xbits.expsign & 0x7fff;
	        i = j - ex1;
	        if(i > 22) {  /* 2nd iteration needed, good to 141 */
		    t = r;
		    w = fn * pio2_2;
		    r = t - w;
		    w = fn * ((long double)pio2_2thi + pio2_2tlo) -
			((t - r) - w);
		    y[0] = r - w;
		    u2.e = y[0];
		    ex1 = u2.xbits.expsign & 0x7fff;
		    i = j - ex1;
		    if(i > 61) {	/* 3rd iteration need, 180 bits acc */
		    	t = r;	/* will cover all possible cases */
		    	w = fn * pio2_3;
		    	r = t - w;
		    	w = fn * ((long double)pio2_3thi + pio2_3tlo) -
			    ((t - r) - w);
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
	for(i = 0;i < 2;i++) {
		tx[i] = (double)((int32_t)(z));
		z = (z - tx[i]) * two24;
	}
	tx[2] = z;
	nx = 3;
	while(tx[nx - 1] == zero) {
	    nx--;	/* skip zero term */
	}
	n = __kernel_rem_pio2(tx,ty,e0,nx,2);
	r = (long double)ty[0] + ty[1];
	w = ty[1] - (r - ty[0]);
	if(expsign < 0) {y[0] = -r; y[1] = -w; return -n;}
	y[0] = r; y[1] = w; return n;
}
