
/* FreeBSD: head/lib/msun/src/e_atan2.c 176451 2008-02-22 02:30:36Z das */
/*
 * ====================================================
 * Copyright (C) 1993 by Sun Microsystems, Inc. All rights reserved.
 * Copyright (C) 2026 Kirill Brazhnikov <agamemnon886@gmail.com>
 *
 * Developed at SunSoft, a Sun Microsystems, Inc. business.
 * Permission to use, copy, modify, and distribute this
 * software is freely granted, provided that this notice 
 * is preserved.
 * ====================================================
 *
 *
 * Modified by Kirill Brazhnikov, 2026-12-19: ported from FreeBSD
 * lib/msun/src/e_atan2l.c (main, 2813ca7d2514) to libpok's mathematical
 * library, as atan2l.c: the union is the typedef ieee_l2bits_t of
 * libpok/libm/fpmath.h; BIAS is LDBL_EXP_BIAS of math_private.h, pio2_hi and
 * pio2_lo are INVTRIGL_PIO2_HI and INVTRIGL_PIO2_LO of math_private.h and pi_lo
 * is _ItL_pi_lo of libpok/libm/ld80/invtrig.c and ld128/invtrig.c, declared
 * there; the header of the format is not included; the NaN of a NaN argument is
 * x+y, as the double atan2() makes it, instead of nan_mix(); the switch for
 * i386, whose compiler truncated long double constants, is left out (pi is the
 * long double constant); the comment that pointed to the double version is in
 * the Doxygen header; the comments of the cases of two infinities are on lines
 * of their own (80 columns); the alias of the binary128 name
 * (__weak_reference), which libpok doesn't have, is left out; the file and the
 * function have Doxygen headers, with their requirements.
 *
 * Modified by Kirill Brazhnikov, 2026-12-24: one space on each side of the
 * binary operators, also in the code that the comments quote; the bodies of if,
 * else and loops are in braces; if and else instead of the conditional
 * operator.
 *
 * Modified by Kirill Brazhnikov, 2026-12-27: the comments use the present names
 * of the libraries.
 */

/**
 * @file
 * atan2l() of libm (FreeBSD msun, from fdlibm of Sun Microsystems).
 */

#include <float.h>
#include <math.h>
#include <stdint.h>

#include "fpmath.h"
#include "math_private.h"

static volatile long double
tiny = 1.0e-300;
static const long double
zero = 0.0;

static const long double
pi = 3.14159265358979323846264338327950280e+00L;

/**
 * @funcname atan2l
 *
 * @description
 * Computes the arc tangent of y/x, in radians, in [-pi, pi], in the quadrant of
 * the point (x, y) (C standard), for a long double, as the double atan2() does:
 * NaNs give a NaN, x = 1 gives atanl(y), the zeros and infinities give the
 * values of the C standard (Annex F); otherwise the arc tangent of |y/x| (pi/2
 * when the quotient is huge, 0 when it is tiny and x negative) is given the
 * sign of y and, for a negative x, taken from pi, whose tail _ItL_pi_lo is
 * added for accuracy.
 *
 * @params
 * @table
 * @row{y, long double, [in] The ordinate of the point.}
 * @row{x, long double, [in] The abscissa of the point.}
 * @endtable
 *
 * @return The arc tangent of y/x, in radians, in the quadrant of (x, y), or a
 * NaN.
 *
 * @globals
 * @table
 * @row{tiny, volatile long double, 1.0e-300, added to the rounded constants to
 *   raise the inexact exception}
 * @row{zero, const long double, 0.0}
 * @row{pi, const long double, pi, rounded}
 * @row{_ItL_atanhi, const long double[], The arc tangents of 1/2, 1, 3/2 and
 *   infinity: their upper parts (pi/2 through @p{INVTRIGL_PIO2_HI})}
 * @row{_ItL_atanlo, const long double[], The rest of the arc tangents (pi/2
 *   through @p{INVTRIGL_PIO2_LO})}
 * @row{_ItL_pi_lo, const long double, The rest of pi: pi minus @p pi}
 * @endtable
 *
 * @locals
 * @table
 * @row{ux, ieee_l2bits_t, @p x and its fields}
 * @row{uy, ieee_l2bits_t, @p y and its fields}
 * @row{z, long double, The arc tangent of |y/x|}
 * @row{k, int32_t, The difference of the exponents of @p y and @p x}
 * @row{m, int32_t, Twice the sign bit of @p x plus that of @p y}
 * @row{exptx, int16_t, The bits of the exponent of @p x}
 * @row{expsignx, int16_t, The bits of the sign and the exponent of @p x}
 * @row{expty, int16_t, The bits of the exponent of @p y}
 * @row{expsigny, int16_t, The bits of the sign and the exponent of @p y}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBM_ATAN2L_ATAN2L_01}: If @p y and @p x are finite and not
 *   both zero, @p atan2l() shall return the arc tangent of @p y divided by
 *   @p x, in radians, in the quadrant of the point (@p x, @p y), within 2 ulp
 *   of the exact value when the rounding direction is to nearest.
 *   @traced_from{SRQ_LIBM_TRIG_004, SRQ_LIBM_GEN_007}
 *   @traces_to{LLRQ_LIBM_ATAN2L_ATAN2L_01, LLRQ_LIBM_ATAN2L_ATAN2L_03,
 *     LLRQ_LIBM_ATAN2L_ATAN2L_04, LLRQ_LIBM_ATAN2L_ATAN2L_06,
 *     LLRQ_LIBM_ATAN2L_ATAN2L_10, LLRQ_LIBM_ATAN2L_ATAN2L_11,
 *     LLRQ_LIBM_ATAN2L_ATAN2L_12, LLRQ_LIBM_ATAN2L_ATAN2L_13,
 *     LLRQ_LIBM_ATAN2L_ATAN2L_14, LLRQ_LIBM_ATAN2L_ATAN2L_15}
 * - @hlrid{HLRQ_LIBM_ATAN2L_ATAN2L_02}: If @p y is +0 or -0 and @p x is +0 or
 *   positive, @p atan2l() shall return @p y.
 *   @traced_from{SRQ_LIBM_TRIG_004}
 *   @traces_to{LLRQ_LIBM_ATAN2L_ATAN2L_01, LLRQ_LIBM_ATAN2L_ATAN2L_03,
 *     LLRQ_LIBM_ATAN2L_ATAN2L_04, LLRQ_LIBM_ATAN2L_ATAN2L_05}
 * - @hlrid{HLRQ_LIBM_ATAN2L_ATAN2L_03}: If @p y is +0 or -0 and @p x is -0 or
 *   negative, @p atan2l() shall return pi rounded to a long double, with the
 *   sign of @p y, when the rounding direction is to nearest.
 *   @traced_from{SRQ_LIBM_TRIG_004}
 *   @traces_to{LLRQ_LIBM_ATAN2L_ATAN2L_01, LLRQ_LIBM_ATAN2L_ATAN2L_04,
 *     LLRQ_LIBM_ATAN2L_ATAN2L_05}
 * - @hlrid{HLRQ_LIBM_ATAN2L_ATAN2L_04}: If @p y is an infinity and @p x is
 *   finite, @p atan2l() shall return pi/2 rounded to a long double, with the
 *   sign of @p y, when the rounding direction is to nearest.
 *   @traced_from{SRQ_LIBM_TRIG_004}
 *   @traces_to{LLRQ_LIBM_ATAN2L_ATAN2L_01, LLRQ_LIBM_ATAN2L_ATAN2L_03,
 *     LLRQ_LIBM_ATAN2L_ATAN2L_06, LLRQ_LIBM_ATAN2L_ATAN2L_09,
 *     LLRQ_LIBM_ATAN2L_ATAN2L_15, LLRQ_LIBM_ATAN2L_ATAN2L_16}
 * - @hlrid{HLRQ_LIBM_ATAN2L_ATAN2L_05}: If @p y is finite and @p x is
 *   +infinity, @p atan2l() shall return 0 with the sign of @p y.
 *   @traced_from{SRQ_LIBM_TRIG_004}
 *   @traces_to{LLRQ_LIBM_ATAN2L_ATAN2L_01, LLRQ_LIBM_ATAN2L_ATAN2L_04,
 *     LLRQ_LIBM_ATAN2L_ATAN2L_08}
 * - @hlrid{HLRQ_LIBM_ATAN2L_ATAN2L_06}: If @p y is finite and @p x is
 *   -infinity, @p atan2l() shall return pi rounded to a long double, with the
 *   sign of @p y, when the rounding direction is to nearest.
 *   @traced_from{SRQ_LIBM_TRIG_004}
 *   @traces_to{LLRQ_LIBM_ATAN2L_ATAN2L_01, LLRQ_LIBM_ATAN2L_ATAN2L_04,
 *     LLRQ_LIBM_ATAN2L_ATAN2L_08}
 * - @hlrid{HLRQ_LIBM_ATAN2L_ATAN2L_07}: If @p y is an infinity and @p x is
 *   +infinity, @p atan2l() shall return pi/4 rounded to a long double, with the
 *   sign of @p y, when the rounding direction is to nearest.
 *   @traced_from{SRQ_LIBM_TRIG_004}
 *   @traces_to{LLRQ_LIBM_ATAN2L_ATAN2L_01, LLRQ_LIBM_ATAN2L_ATAN2L_04,
 *     LLRQ_LIBM_ATAN2L_ATAN2L_07}
 * - @hlrid{HLRQ_LIBM_ATAN2L_ATAN2L_08}: If @p y is an infinity and @p x is
 *   -infinity, @p atan2l() shall return 3*pi/4 rounded to a long double, with
 *   the sign of @p y, when the rounding direction is to nearest.
 *   @traced_from{SRQ_LIBM_TRIG_004}
 *   @traces_to{LLRQ_LIBM_ATAN2L_ATAN2L_01, LLRQ_LIBM_ATAN2L_ATAN2L_04,
 *     LLRQ_LIBM_ATAN2L_ATAN2L_07}
 * - @hlrid{HLRQ_LIBM_ATAN2L_ATAN2L_09}: If @p y or @p x is a NaN, @p atan2l()
 *   shall return a NaN.
 *   @traced_from{SRQ_LIBM_TRIG_004}
 *   @traces_to{LLRQ_LIBM_ATAN2L_ATAN2L_01, LLRQ_LIBM_ATAN2L_ATAN2L_02}
 *
 * @llr
 * - @llrid{LLRQ_LIBM_ATAN2L_ATAN2L_01}: @p atan2l() shall set @p{uy.e} to @p y,
 *   @p expsigny to @p{uy.xbits.expsign}, @p expty to @p{expsigny & 0x7fff},
 *   @p{ux.e} to @p x, @p expsignx to @p{ux.xbits.expsign} and @p exptx to
 *   @p{expsignx & 0x7fff}.
 *   @traced_from{HLRQ_LIBM_ATAN2L_ATAN2L_01, HLRQ_LIBM_ATAN2L_ATAN2L_02,
 *     HLRQ_LIBM_ATAN2L_ATAN2L_03, HLRQ_LIBM_ATAN2L_ATAN2L_04,
 *     HLRQ_LIBM_ATAN2L_ATAN2L_05, HLRQ_LIBM_ATAN2L_ATAN2L_06,
 *     HLRQ_LIBM_ATAN2L_ATAN2L_07, HLRQ_LIBM_ATAN2L_ATAN2L_08,
 *     HLRQ_LIBM_ATAN2L_ATAN2L_09}
 * - @llrid{LLRQ_LIBM_ATAN2L_ATAN2L_02}: If @p exptx is
 *   @p{LDBL_EXP_BIAS + LDBL_MAX_EXP} and
 *   @p{((ux.bits.manh & ~LDBL_NBIT) | ux.bits.manl)} is not 0 (@p x is a NaN),
 *   or @p expty is @p{LDBL_EXP_BIAS + LDBL_MAX_EXP} and @p{((uy.bits.manh &
 *   ~LDBL_NBIT) | uy.bits.manl)} is not 0 (@p y is a NaN), @p atan2l() shall
 *   return @p{x + y}.
 *   @traced_from{HLRQ_LIBM_ATAN2L_ATAN2L_09}
 * - @llrid{LLRQ_LIBM_ATAN2L_ATAN2L_03}: If @p x and @p y are not NaNs,
 *   @p expsignx is @p{LDBL_EXP_BIAS} and
 *   @p{((ux.bits.manh & ~LDBL_NBIT) | ux.bits.manl)} is 0 (@p x is 1),
 *   @p atan2l() shall call @p atanl() once with @p y and return its result.
 *   @traced_from{HLRQ_LIBM_ATAN2L_ATAN2L_01, HLRQ_LIBM_ATAN2L_ATAN2L_02,
 *     HLRQ_LIBM_ATAN2L_ATAN2L_04}
 * - @llrid{LLRQ_LIBM_ATAN2L_ATAN2L_04}: If @p x and @p y are not NaNs and @p x
 *   is not 1, @p atan2l() shall set @p m to
 *   @p{((expsigny >> 15) & 1) | ((expsignx >> 14) & 2)}, twice the sign bit of
 *   @p x plus that of @p y.
 *   @traced_from{HLRQ_LIBM_ATAN2L_ATAN2L_01, HLRQ_LIBM_ATAN2L_ATAN2L_02,
 *     HLRQ_LIBM_ATAN2L_ATAN2L_03, HLRQ_LIBM_ATAN2L_ATAN2L_05,
 *     HLRQ_LIBM_ATAN2L_ATAN2L_06, HLRQ_LIBM_ATAN2L_ATAN2L_07,
 *     HLRQ_LIBM_ATAN2L_ATAN2L_08}
 * - @llrid{LLRQ_LIBM_ATAN2L_ATAN2L_05}: If @p x and @p y are not NaNs, @p x is
 *   not 1 and @p expty is 0 and @p{((uy.bits.manh & ~LDBL_NBIT) |
 *   uy.bits.manl)} is 0 (@p y is zero), @p atan2l() shall return @p y if @p m
 *   is 0 or 1, @p{pi + tiny} if it is 2 and @p{-pi - tiny} if it is 3.
 *   @traced_from{HLRQ_LIBM_ATAN2L_ATAN2L_02, HLRQ_LIBM_ATAN2L_ATAN2L_03}
 * - @llrid{LLRQ_LIBM_ATAN2L_ATAN2L_06}: If @p x and @p y are not NaNs, @p x is
 *   not 1, @p y is not zero and @p exptx is 0 and @p{((ux.bits.manh &
 *   ~LDBL_NBIT) | ux.bits.manl)} is 0 (@p x is zero), and @p expsigny is less
 *   than 0, @p atan2l() shall return @p{-INVTRIGL_PIO2_HI - tiny}.
 *   @traced_from{HLRQ_LIBM_ATAN2L_ATAN2L_01, HLRQ_LIBM_ATAN2L_ATAN2L_04}
 * - @llrid{LLRQ_LIBM_ATAN2L_ATAN2L_07}: If @p x and @p y are not NaNs, @p x is
 *   not 1, @p y is not zero, @p x is not zero, @p exptx is
 *   @p{LDBL_EXP_BIAS + LDBL_MAX_EXP} (@p x is an infinity) and @p expty is
 *   @p{LDBL_EXP_BIAS + LDBL_MAX_EXP} (@p y is an infinity), @p atan2l() shall
 *   return @p{INVTRIGL_PIO2_HI * 0.5 + tiny} if @p m is 0,
 *   @p{-INVTRIGL_PIO2_HI * 0.5 - tiny} if it is 1, @p{1.5 * INVTRIGL_PIO2_HI +
 *   tiny} if it is 2 and @p{-1.5 * INVTRIGL_PIO2_HI - tiny} if it is 3.
 *   @traced_from{HLRQ_LIBM_ATAN2L_ATAN2L_07, HLRQ_LIBM_ATAN2L_ATAN2L_08}
 * - @llrid{LLRQ_LIBM_ATAN2L_ATAN2L_08}: If @p x and @p y are not NaNs, @p x is
 *   not 1, @p y is not zero, @p x is not zero, @p exptx is
 *   @p{LDBL_EXP_BIAS + LDBL_MAX_EXP} (@p x is an infinity) and @p y is not an
 *   infinity, @p atan2l() shall return @p zero if @p m is 0, @p{-zero} if it is
 *   1, @p{pi + tiny} if it is 2 and @p{-pi - tiny} if it is 3.
 *   @traced_from{HLRQ_LIBM_ATAN2L_ATAN2L_05, HLRQ_LIBM_ATAN2L_ATAN2L_06}
 * - @llrid{LLRQ_LIBM_ATAN2L_ATAN2L_09}: If @p x and @p y are not NaNs, @p x is
 *   not 1, @p y is not zero, @p x is not zero, @p x is not an infinity and
 *   @p expty is @p{LDBL_EXP_BIAS + LDBL_MAX_EXP} (@p y is an infinity), and
 *   @p expsigny is less than 0, @p atan2l() shall return @p{-INVTRIGL_PIO2_HI -
 *   tiny}.
 *   @traced_from{HLRQ_LIBM_ATAN2L_ATAN2L_04}
 * - @llrid{LLRQ_LIBM_ATAN2L_ATAN2L_10}: If @p x and @p y are finite and not
 *   zero and @p x is not 1, @p atan2l() shall set @p k to @p{expty - exptx}.
 *   @traced_from{HLRQ_LIBM_ATAN2L_ATAN2L_01}
 * - @llrid{LLRQ_LIBM_ATAN2L_ATAN2L_11}: If @p x and @p y are finite and not
 *   zero, @p x is not 1 and @p k is greater than @p{LDBL_MANT_DIG + 2},
 *   @p atan2l() shall then set @p z to @p{INVTRIGL_PIO2_HI + INVTRIGL_PIO2_LO}
 *   and @p m to @p{m & 1}.
 *   @traced_from{HLRQ_LIBM_ATAN2L_ATAN2L_01}
 * - @llrid{LLRQ_LIBM_ATAN2L_ATAN2L_12}: If @p x and @p y are finite and not
 *   zero, @p x is not 1, @p k is not greater than @p{LDBL_MANT_DIG + 2},
 *   @p expsignx is less than 0 and @p k is less than @p{-LDBL_MANT_DIG - 2},
 *   @p atan2l() shall then set @p z to 0.0.
 *   @traced_from{HLRQ_LIBM_ATAN2L_ATAN2L_01}
 * - @llrid{LLRQ_LIBM_ATAN2L_ATAN2L_13}: If @p x and @p y are finite and not
 *   zero, @p x is not 1, @p k is not greater than @p{LDBL_MANT_DIG + 2} and
 *   either @p expsignx is not less than 0 or @p k is not less than
 *   @p{-LDBL_MANT_DIG - 2}, @p atan2l() shall then set @p z to the result of
 *   @p atanl() called once with the result of @p fabsl() called once with
 *   @p{y / x}.
 *   @traced_from{HLRQ_LIBM_ATAN2L_ATAN2L_01}
 * - @llrid{LLRQ_LIBM_ATAN2L_ATAN2L_14}: If @p x and @p y are finite and not
 *   zero and @p x is not 1, @p atan2l() shall then return @p z if @p m is 0,
 *   @p{-z} if it is 1, @p{pi - (z - _ItL_pi_lo)} if it is 2 and
 *   @p{(z - _ItL_pi_lo) - pi} if it is 3.
 *   @traced_from{HLRQ_LIBM_ATAN2L_ATAN2L_01}
 * - @llrid{LLRQ_LIBM_ATAN2L_ATAN2L_15}: If @p x and @p y are not NaNs, @p x is
 *   not 1, @p y is not zero and @p exptx is 0 and @p{((ux.bits.manh &
 *   ~LDBL_NBIT) | ux.bits.manl)} is 0 (@p x is zero), and @p expsigny is not
 *   less than 0, @p atan2l() shall return @p{INVTRIGL_PIO2_HI + tiny}.
 *   @traced_from{HLRQ_LIBM_ATAN2L_ATAN2L_01, HLRQ_LIBM_ATAN2L_ATAN2L_04}
 * - @llrid{LLRQ_LIBM_ATAN2L_ATAN2L_16}: If @p x and @p y are not NaNs, @p x is
 *   not 1, @p y is not zero, @p x is not zero, @p x is not an infinity and
 *   @p expty is @p{LDBL_EXP_BIAS + LDBL_MAX_EXP} (@p y is an infinity), and
 *   @p expsigny is not less than 0, @p atan2l() shall return
 *   @p{INVTRIGL_PIO2_HI + tiny}.
 *   @traced_from{HLRQ_LIBM_ATAN2L_ATAN2L_04}
 *
 * @design
 * 1. Set @p{uy.e} to @p y. @llrref{LLRQ_LIBM_ATAN2L_ATAN2L_01}
 * 2. Set @p expsigny to @p{uy.xbits.expsign}.
 *    @llrref{LLRQ_LIBM_ATAN2L_ATAN2L_01}
 * 3. Set @p expty to @p{expsigny & 0x7fff}. @llrref{LLRQ_LIBM_ATAN2L_ATAN2L_01}
 * 4. Set @p{ux.e} to @p x. @llrref{LLRQ_LIBM_ATAN2L_ATAN2L_01}
 * 5. Set @p expsignx to @p{ux.xbits.expsign}.
 *    @llrref{LLRQ_LIBM_ATAN2L_ATAN2L_01}
 * 6. Set @p exptx to @p{expsignx & 0x7fff}. @llrref{LLRQ_LIBM_ATAN2L_ATAN2L_01}
 * 7. If @p exptx is equal to @p{LDBL_EXP_BIAS + LDBL_MAX_EXP} and
 *    @p{((ux.bits.manh & ~LDBL_NBIT) | ux.bits.manl)} is not equal to @p 0, or
 *    @p expty is equal to @p{LDBL_EXP_BIAS + LDBL_MAX_EXP} and
 *    @p{((uy.bits.manh & ~LDBL_NBIT) | uy.bits.manl)} is not equal to @p 0:
 *    @llrref{LLRQ_LIBM_ATAN2L_ATAN2L_02}
 *    1. Return @p{x + y}.
 * 8. If @p expsignx is equal to @p{LDBL_EXP_BIAS} and
 *    @p{((ux.bits.manh & ~LDBL_NBIT) | ux.bits.manl)} is equal to @p 0:
 *    @llrref{LLRQ_LIBM_ATAN2L_ATAN2L_03}
 *    1. Call @p atanl() with the argument @p y, and return its result.
 * 9. Set @p m to @p{((expsigny >> 15) & 1) | ((expsignx >> 14) & 2)}.
 *    @llrref{LLRQ_LIBM_ATAN2L_ATAN2L_04}
 * 10. If @p expty is equal to @p 0 and
 *     @p{((uy.bits.manh & ~LDBL_NBIT) | uy.bits.manl)} is equal to @p 0:
 *     @llrref{LLRQ_LIBM_ATAN2L_ATAN2L_05}
 *     1. Depending on @p m:
 *        1. Case @p 0 and case @p 1:
 *           1. Return @p y.
 *        2. Case @p 2:
 *           1. Return @p{pi + tiny}.
 *        3. Case @p 3:
 *           1. Return @p{-pi - tiny}.
 * 11. If @p exptx is equal to @p 0 and @p{((ux.bits.manh & ~LDBL_NBIT) |
 *     ux.bits.manl)} is equal to @p 0: @llrref{LLRQ_LIBM_ATAN2L_ATAN2L_06},
 *     @llrref{LLRQ_LIBM_ATAN2L_ATAN2L_15}
 *     1. If @p expsigny is less than @p 0: @llrref{LLRQ_LIBM_ATAN2L_ATAN2L_06}
 *        1. Return @p{-INVTRIGL_PIO2_HI - tiny}.
 *     2. Otherwise: @llrref{LLRQ_LIBM_ATAN2L_ATAN2L_15}
 *        1. Return @p{INVTRIGL_PIO2_HI + tiny}.
 * 12. If @p exptx is equal to @p{LDBL_EXP_BIAS + LDBL_MAX_EXP}:
 *     @llrref{LLRQ_LIBM_ATAN2L_ATAN2L_07}, @llrref{LLRQ_LIBM_ATAN2L_ATAN2L_08}
 *     1. If @p expty is equal to @p{LDBL_EXP_BIAS + LDBL_MAX_EXP}:
 *        @llrref{LLRQ_LIBM_ATAN2L_ATAN2L_07}
 *        1. Depending on @p m:
 *           1. Case @p 0:
 *              1. Return @p{INVTRIGL_PIO2_HI * 0.5 + tiny}.
 *           2. Case @p 1:
 *              1. Return @p{-INVTRIGL_PIO2_HI * 0.5 - tiny}.
 *           3. Case @p 2:
 *              1. Return @p{1.5 * INVTRIGL_PIO2_HI + tiny}.
 *           4. Case @p 3:
 *              1. Return @p{-1.5 * INVTRIGL_PIO2_HI - tiny}.
 *     2. Otherwise: @llrref{LLRQ_LIBM_ATAN2L_ATAN2L_08}
 *        1. Depending on @p m:
 *           1. Case @p 0:
 *              1. Return @p zero.
 *           2. Case @p 1:
 *              1. Return @p{-zero}.
 *           3. Case @p 2:
 *              1. Return @p{pi + tiny}.
 *           4. Case @p 3:
 *              1. Return @p{-pi - tiny}.
 * 13. If @p expty is equal to @p{LDBL_EXP_BIAS + LDBL_MAX_EXP}:
 *     @llrref{LLRQ_LIBM_ATAN2L_ATAN2L_09}, @llrref{LLRQ_LIBM_ATAN2L_ATAN2L_16}
 *     1. If @p expsigny is less than @p 0: @llrref{LLRQ_LIBM_ATAN2L_ATAN2L_09}
 *        1. Return @p{-INVTRIGL_PIO2_HI - tiny}.
 *     2. Otherwise: @llrref{LLRQ_LIBM_ATAN2L_ATAN2L_16}
 *        1. Return @p{INVTRIGL_PIO2_HI + tiny}.
 * 14. Set @p k to @p{expty - exptx}. @llrref{LLRQ_LIBM_ATAN2L_ATAN2L_10}
 * 15. If @p k is greater than @p{LDBL_MANT_DIG + 2}:
 *     @llrref{LLRQ_LIBM_ATAN2L_ATAN2L_11}
 *     1. Set @p z to @p{INVTRIGL_PIO2_HI + INVTRIGL_PIO2_LO}.
 *     2. Set @p m to @p{m & 1}.
 * 16. Otherwise, if @p expsignx is less than @p 0 and @p k is less than
 *     @p{-LDBL_MANT_DIG - 2}: @llrref{LLRQ_LIBM_ATAN2L_ATAN2L_12}
 *     1. Set @p z to @p{0.0}.
 * 17. Otherwise: @llrref{LLRQ_LIBM_ATAN2L_ATAN2L_13}
 *     1. Call @p atanl() with the argument @p{fabsl(y / x)}, and store the
 *        result in @p z.
 * 18. Depending on @p m: @llrref{LLRQ_LIBM_ATAN2L_ATAN2L_14}
 *     1. Case @p 0:
 *        1. Return @p z.
 *     2. Case @p 1:
 *        1. Return @p{-z}.
 *     3. Case @p 2:
 *        1. Return @p{pi - (z - _ItL_pi_lo)}.
 *     4. Otherwise (default):
 *        1. Return @p{(z - _ItL_pi_lo) - pi}.
 *
 * @calls
 * - atanl()
 * - fabsl()
 */
long double
atan2l(long double y, long double x)
{
	ieee_l2bits_t ux, uy;
	long double z;
	int32_t k,m;
	int16_t exptx, expsignx, expty, expsigny;

	uy.e = y;
	expsigny = uy.xbits.expsign;
	expty = expsigny & 0x7fff;
	ux.e = x;
	expsignx = ux.xbits.expsign;
	exptx = expsignx & 0x7fff;

	if ((exptx == LDBL_EXP_BIAS + LDBL_MAX_EXP &&
	     ((ux.bits.manh & ~LDBL_NBIT) |
	      ux.bits.manl) != 0) || /* x is NaN */
	    (expty == LDBL_EXP_BIAS + LDBL_MAX_EXP &&
	     ((uy.bits.manh & ~LDBL_NBIT) |
	      uy.bits.manl) != 0)) { /* y is NaN */
	    return x + y;
	}
	if (expsignx == LDBL_EXP_BIAS &&
	    ((ux.bits.manh & ~LDBL_NBIT) | ux.bits.manl) == 0) {
	    return atanl(y);					/* x=1.0 */
	}
	/* 2*sign(x)+sign(y) */
	m = ((expsigny >> 15) & 1) | ((expsignx >> 14) & 2);

    /* when y = 0 */
	if(expty == 0 && ((uy.bits.manh & ~LDBL_NBIT) | uy.bits.manl) == 0) {
	    switch(m) {
		case 0:
		case 1: return y; 	/* atan(+-0,+anything)=+-0 */
		case 2: return  pi + tiny;/* atan(+0,-anything) = pi */
		case 3: return -pi - tiny;/* atan(-0,-anything) =-pi */
	    }
	}
    /* when x = 0 */
	if(exptx == 0 && ((ux.bits.manh & ~LDBL_NBIT) | ux.bits.manl) == 0) {
	    if (expsigny < 0) {
		return -INVTRIGL_PIO2_HI - tiny;
	    } else {
		return INVTRIGL_PIO2_HI + tiny;
	    }
	}

    /* when x is INF */
	if(exptx == LDBL_EXP_BIAS + LDBL_MAX_EXP) {
	    if(expty == LDBL_EXP_BIAS + LDBL_MAX_EXP) {
		switch(m) {
		    /* atan(+INF,+INF) */
		    case 0: return  INVTRIGL_PIO2_HI * 0.5 + tiny;
		    /* atan(-INF,+INF) */
		    case 1: return -INVTRIGL_PIO2_HI * 0.5 - tiny;
		    /* atan(+INF,-INF) */
		    case 2: return  1.5 * INVTRIGL_PIO2_HI + tiny;
		    /* atan(-INF,-INF) */
		    case 3: return -1.5 * INVTRIGL_PIO2_HI - tiny;
		}
	    } else {
		switch(m) {
		    case 0: return  zero  ;	/* atan(+...,+INF) */
		    case 1: return -zero  ;	/* atan(-...,+INF) */
		    case 2: return  pi + tiny  ;	/* atan(+...,-INF) */
		    case 3: return -pi - tiny  ;	/* atan(-...,-INF) */
		}
	    }
	}
    /* when y is INF */
	if(expty == LDBL_EXP_BIAS + LDBL_MAX_EXP) {
	    if (expsigny < 0) {
		return -INVTRIGL_PIO2_HI - tiny;
	    } else {
		return INVTRIGL_PIO2_HI + tiny;
	    }
	}

    /* compute y/x */
	k = expty - exptx;
	if(k > LDBL_MANT_DIG + 2) {			/* |y/x| huge */
	    z = INVTRIGL_PIO2_HI + INVTRIGL_PIO2_LO;
	    m &= 1;
	}
	else if(expsignx < 0 && k < -LDBL_MANT_DIG - 2) {
	    z = 0.0; 	/* |y/x| tiny, x<0 */
	} else {
	    z = atanl(fabsl(y / x));		/* safe to do y/x */
	}
	switch (m) {
	    case 0: return       z  ;	/* atan(+,+) */
	    case 1: return      -z  ;	/* atan(-,+) */
	    case 2: return  pi - (z - _ItL_pi_lo);/* atan(+,-) */
	    default: /* case 3 */
	    	    return  (z - _ItL_pi_lo) - pi;/* atan(-,-) */
	}
}
