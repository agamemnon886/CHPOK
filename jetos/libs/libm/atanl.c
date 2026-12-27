/* FreeBSD: head/lib/msun/src/s_atan.c 176451 2008-02-22 02:30:36Z das */
/*
 * ====================================================
 * Copyright (C) 1993 by Sun Microsystems, Inc. All rights reserved.
 * Copyright (C) 2026 Kirill Brazhnikov <agamemnon886@gmail.com>
 *
 * Developed at SunPro, a Sun Microsystems, Inc. business.
 * Permission to use, copy, modify, and distribute this
 * software is freely granted, provided that this notice
 * is preserved.
 * ====================================================
 *
 * Modified by Kirill Brazhnikov, 2026-12-19: ported from FreeBSD
 * lib/msun/src/s_atanl.c (main, 2813ca7d2514) to libpok's mathematical library,
 * as atanl.c: the union is the typedef ieee_l2bits_t of libpok/libm/fpmath.h;
 * BIAS is LDBL_EXP_BIAS of math_private.h, the thresholds of the header of the
 * format (ATAN_CONST, ATAN_LINEAR) are LDBL_ATAN_CONST, LDBL_ATAN_LINEAR of
 * libpok/libm/<arch>/_fpmath.h, MANH_SIZE is LDBL_MANH_BITS there, the tables
 * atanhi and atanlo are _ItL_atanhi and _ItL_atanlo of
 * libpok/libm/ld80/invtrig.c and ld128/invtrig.c, declared in math_private.h;
 * the header of the format is not included; the polynomials T_even() and
 * T_odd() are _ItL_T_even() and _ItL_T_odd() of those files; the comment that
 * pointed to the double version is in the Doxygen header; two comments are on
 * lines of their own (80 columns); the alias of the binary128 name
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
 * atanl() of libm (FreeBSD msun, from fdlibm of Sun Microsystems).
 */

#include <float.h>
#include <math.h>
#include <stdint.h>

#include "fpmath.h"
#include "math_private.h"

static const long double
one = 1.0,
huge = 1.0e300;

/**
 * @funcname atanl
 *
 * @description
 * Computes the arc tangent of x, in radians, in [-pi/2, pi/2] (C standard), for
 * a long double, as the double atan() does: |x| is reduced, from 7/16 on, to an
 * argument t below 7/16 in magnitude with atan(x) = atan(c) + atan(t) for c =
 * 1/2, 1, 3/2 or infinity (_ItL_atanhi[] and _ItL_atanlo[], each the sum of two
 * long doubles), and atan(t) is t - t*(z*T_even(z*z) + z*z*T_odd(z*z)) with z =
 * t*t, the even and odd terms of the polynomial of the format (_ItL_T_even()
 * and _ItL_T_odd()); x itself is returned when it is tiny, pi/2 with its sign
 * when it is huge, and the sign of x is given back.
 *
 * @params
 * @table
 * @row{x, long double, [in] The argument.}
 * @endtable
 *
 * @return The arc tangent of x, in radians, or a NaN.
 *
 * @globals
 * @table
 * @row{one, const long double, 1.0}
 * @row{huge, const long double, 1.0e300, whose sum with a tiny @p x raises the
 *   inexact exception}
 * @row{_ItL_atanhi, const long double[], The arc tangents of 1/2, 1, 3/2 and
 *   infinity: their upper parts}
 * @row{_ItL_atanlo, const long double[], The rest of the arc tangents of 1/2,
 *   1, 3/2 and infinity}
 * @endtable
 *
 * @locals
 * @table
 * @row{u, ieee_l2bits_t, @p x and its fields}
 * @row{w, long double, The fourth power of the reduced @p x}
 * @row{s1, long double, The even terms of the polynomial}
 * @row{s2, long double, The odd terms of the polynomial}
 * @row{z, long double, The square of the reduced @p x, then the result}
 * @row{id, int, The interval of @p x: -1 below 7/16, then 0 to 3}
 * @row{expsign, int16_t, The bits of the sign and the exponent of @p x}
 * @row{expt, int16_t, The bits of the exponent of @p x}
 * @row{expman, int32_t, The bits of the exponent of @p x and the first 8 bits
 *   of its fraction}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBM_ATANL_ATANL_01}: If @p x is finite, @p atanl() shall
 *   return the arc tangent of @p x, in radians, within 2 ulp of the exact value
 *   when the rounding direction is to nearest.
 *   @traced_from{SRQ_LIBM_TRIG_003, SRQ_LIBM_GEN_007}
 *   @traces_to{LLRQ_LIBM_ATANL_ATANL_01, LLRQ_LIBM_ATANL_ATANL_03,
 *     LLRQ_LIBM_ATANL_ATANL_04, LLRQ_LIBM_ATANL_ATANL_05,
 *     LLRQ_LIBM_ATANL_ATANL_06, LLRQ_LIBM_ATANL_ATANL_07,
 *     LLRQ_LIBM_ATANL_ATANL_08, LLRQ_LIBM_ATANL_ATANL_09,
 *     LLRQ_LIBM_ATANL_ATANL_10, LLRQ_LIBM_ATANL_ATANL_11,
 *     LLRQ_LIBM_ATANL_ATANL_12, LLRQ_LIBM_ATANL_ATANL_13,
 *     LLRQ_LIBM_ATANL_ATANL_14, LLRQ_LIBM_ATANL_ATANL_15}
 * - @hlrid{HLRQ_LIBM_ATANL_ATANL_02}: If @p x is +0 or -0, @p atanl() shall
 *   return @p x.
 *   @traced_from{SRQ_LIBM_TRIG_003}
 *   @traces_to{LLRQ_LIBM_ATANL_ATANL_01, LLRQ_LIBM_ATANL_ATANL_05,
 *     LLRQ_LIBM_ATANL_ATANL_06}
 * - @hlrid{HLRQ_LIBM_ATANL_ATANL_03}: If @p x is an infinity, @p atanl() shall
 *   return pi/2 rounded to a long double, with the sign of @p x, when the
 *   rounding direction is to nearest.
 *   @traced_from{SRQ_LIBM_TRIG_003}
 *   @traces_to{LLRQ_LIBM_ATANL_ATANL_01, LLRQ_LIBM_ATANL_ATANL_03,
 *     LLRQ_LIBM_ATANL_ATANL_04}
 * - @hlrid{HLRQ_LIBM_ATANL_ATANL_04}: If @p x is a NaN, @p atanl() shall return
 *   a NaN.
 *   @traced_from{SRQ_LIBM_TRIG_003}
 *   @traces_to{LLRQ_LIBM_ATANL_ATANL_01, LLRQ_LIBM_ATANL_ATANL_02}
 *
 * @llr
 * - @llrid{LLRQ_LIBM_ATANL_ATANL_01}: @p atanl() shall set @p{u.e} to @p x,
 *   @p expsign to @p{u.xbits.expsign} and @p expt to @p{expsign & 0x7fff}.
 *   @traced_from{HLRQ_LIBM_ATANL_ATANL_01, HLRQ_LIBM_ATANL_ATANL_02,
 *     HLRQ_LIBM_ATANL_ATANL_03, HLRQ_LIBM_ATANL_ATANL_04}
 * - @llrid{LLRQ_LIBM_ATANL_ATANL_02}: If @p expt is at least
 *   @p{LDBL_ATAN_CONST} and @p expt is @p{LDBL_EXP_BIAS + LDBL_MAX_EXP} and
 *   @p{((u.bits.manh & ~LDBL_NBIT) | u.bits.manl)} is not 0 (@p x is a NaN),
 *   @p atanl() shall return @p{x + x}.
 *   @traced_from{HLRQ_LIBM_ATANL_ATANL_04}
 * - @llrid{LLRQ_LIBM_ATANL_ATANL_03}: If @p expt is at least
 *   @p{LDBL_ATAN_CONST}, @p x is not a NaN (@p expt is not @p{LDBL_EXP_BIAS +
 *   LDBL_MAX_EXP} or @p{((u.bits.manh & ~LDBL_NBIT) | u.bits.manl)} is 0) and
 *   @p expsign is greater than 0, @p atanl() shall return
 *   @p{_ItL_atanhi[3] + _ItL_atanlo[3]}.
 *   @traced_from{HLRQ_LIBM_ATANL_ATANL_01, HLRQ_LIBM_ATANL_ATANL_03}
 * - @llrid{LLRQ_LIBM_ATANL_ATANL_04}: If @p expt is at least
 *   @p{LDBL_ATAN_CONST}, @p x is not a NaN (@p expt is not @p{LDBL_EXP_BIAS +
 *   LDBL_MAX_EXP} or @p{((u.bits.manh & ~LDBL_NBIT) | u.bits.manl)} is 0) and
 *   @p expsign is not greater than 0, @p atanl() shall return
 *   @p{-_ItL_atanhi[3] - _ItL_atanlo[3]}.
 *   @traced_from{HLRQ_LIBM_ATANL_ATANL_01, HLRQ_LIBM_ATANL_ATANL_03}
 * - @llrid{LLRQ_LIBM_ATANL_ATANL_05}: If @p expt is less than
 *   @p{LDBL_ATAN_CONST}, @p atanl() shall set @p expman to @p{(expt << 8) |
 *   ((u.bits.manh >> (LDBL_MANH_BITS - 9)) & 0xff)}.
 *   @traced_from{HLRQ_LIBM_ATANL_ATANL_01, HLRQ_LIBM_ATANL_ATANL_02}
 * - @llrid{LLRQ_LIBM_ATANL_ATANL_06}: If @p expt is less than
 *   @p{LDBL_ATAN_CONST}, @p expman is less than @p{((LDBL_EXP_BIAS - 2) << 8) +
 *   0xc0}, @p expt is less than @p{LDBL_ATAN_LINEAR} and @p{huge + x} is
 *   greater than @p one, @p atanl() shall return @p x.
 *   @traced_from{HLRQ_LIBM_ATANL_ATANL_01, HLRQ_LIBM_ATANL_ATANL_02}
 * - @llrid{LLRQ_LIBM_ATANL_ATANL_07}: If @p expt is less than
 *   @p{LDBL_ATAN_CONST}, @p expman is less than @p{((LDBL_EXP_BIAS - 2) << 8) +
 *   0xc0} and either @p expt is not less than @p{LDBL_ATAN_LINEAR} or
 *   @p{huge + x} is not greater than @p one, @p atanl() shall set @p id to -1.
 *   @traced_from{HLRQ_LIBM_ATANL_ATANL_01}
 * - @llrid{LLRQ_LIBM_ATANL_ATANL_08}: If @p expt is less than
 *   @p{LDBL_ATAN_CONST} and @p expman is at least @p{((LDBL_EXP_BIAS - 2) <<
 *   8) + 0xc0} and less than @p{((LDBL_EXP_BIAS - 1) << 8) + 0x60}, @p atanl()
 *   shall set @p x to the result of @p fabsl() called once with @p x, @p id to
 *   0 and @p x to @p{(2.0 * x - one) / (2.0 + x)}.
 *   @traced_from{HLRQ_LIBM_ATANL_ATANL_01}
 * - @llrid{LLRQ_LIBM_ATANL_ATANL_09}: If @p expt is less than
 *   @p{LDBL_ATAN_CONST} and @p expman is at least @p{((LDBL_EXP_BIAS - 1) <<
 *   8) + 0x60} and less than @p{(LDBL_EXP_BIAS << 8) + 0x30}, @p atanl() shall
 *   set @p x to the result of @p fabsl() called once with @p x, @p id to 1 and
 *   @p x to @p{(x - one) / (x + one)}.
 *   @traced_from{HLRQ_LIBM_ATANL_ATANL_01}
 * - @llrid{LLRQ_LIBM_ATANL_ATANL_10}: If @p expt is less than
 *   @p{LDBL_ATAN_CONST} and @p expman is at least @p{(LDBL_EXP_BIAS << 8) +
 *   0x30} and less than @p{((LDBL_EXP_BIAS + 1) << 8) + 0x38}, @p atanl() shall
 *   set @p x to the result of @p fabsl() called once with @p x, @p id to 2 and
 *   @p x to @p{(x - 1.5) / (one + 1.5 * x)}.
 *   @traced_from{HLRQ_LIBM_ATANL_ATANL_01}
 * - @llrid{LLRQ_LIBM_ATANL_ATANL_11}: If @p expt is less than
 *   @p{LDBL_ATAN_CONST} and @p expman is at least @p{((LDBL_EXP_BIAS + 1) <<
 *   8) + 0x38}, @p atanl() shall set @p x to the result of @p fabsl() called
 *   once with @p x, @p id to 3 and @p x to @p{-1.0 / x}.
 *   @traced_from{HLRQ_LIBM_ATANL_ATANL_01}
 * - @llrid{LLRQ_LIBM_ATANL_ATANL_12}: If @p expt is less than
 *   @p{LDBL_ATAN_CONST} and either @p expman is at least @p{((LDBL_EXP_BIAS -
 *   2) << 8) + 0xc0}, @p expt is not less than @p{LDBL_ATAN_LINEAR} or
 *   @p{huge + x} is not greater than @p one, @p atanl() shall then set @p z to
 *   @p{x * x}, @p w to @p{z * z}, @p s1 to @p z times the result of
 *   @p{_ItL_T_even()} called once with @p w and @p s2 to @p w times the result
 *   of @p{_ItL_T_odd()} called once with @p w.
 *   @traced_from{HLRQ_LIBM_ATANL_ATANL_01}
 * - @llrid{LLRQ_LIBM_ATANL_ATANL_13}: If @p expt is less than
 *   @p{LDBL_ATAN_CONST}, @p expman is less than @p{((LDBL_EXP_BIAS - 2) << 8) +
 *   0xc0} and either @p expt is not less than @p{LDBL_ATAN_LINEAR} or
 *   @p{huge + x} is not greater than @p one, @p atanl() shall then return
 *   @p{x - x * (s1 + s2)}.
 *   @traced_from{HLRQ_LIBM_ATANL_ATANL_01}
 * - @llrid{LLRQ_LIBM_ATANL_ATANL_14}: If @p expt is less than
 *   @p{LDBL_ATAN_CONST} and @p expman is at least @p{((LDBL_EXP_BIAS - 2) <<
 *   8) + 0xc0} and @p expsign is less than 0, @p atanl() shall then set @p z to
 *   @p{_ItL_atanhi[id] - ((x * (s1 + s2) - _ItL_atanlo[id]) - x)} and return
 *   @p{-z}.
 *   @traced_from{HLRQ_LIBM_ATANL_ATANL_01}
 * - @llrid{LLRQ_LIBM_ATANL_ATANL_15}: If @p expt is less than
 *   @p{LDBL_ATAN_CONST} and @p expman is at least @p{((LDBL_EXP_BIAS - 2) <<
 *   8) + 0xc0} and @p expsign is not less than 0, @p atanl() shall then set
 *   @p z to @p{_ItL_atanhi[id] - ((x * (s1 + s2) - _ItL_atanlo[id]) - x)} and
 *   return @p z.
 *   @traced_from{HLRQ_LIBM_ATANL_ATANL_01}
 *
 * @design
 * 1. Set @p{u.e} to @p x. @llrref{LLRQ_LIBM_ATANL_ATANL_01}
 * 2. Set @p expsign to @p{u.xbits.expsign}. @llrref{LLRQ_LIBM_ATANL_ATANL_01}
 * 3. Set @p expt to @p{expsign & 0x7fff}. @llrref{LLRQ_LIBM_ATANL_ATANL_01}
 * 4. If @p expt is greater than or equal to @p{LDBL_ATAN_CONST}:
 *    @llrref{LLRQ_LIBM_ATANL_ATANL_02}, @llrref{LLRQ_LIBM_ATANL_ATANL_03},
 *    @llrref{LLRQ_LIBM_ATANL_ATANL_04}
 *    1. If @p expt is equal to @p{LDBL_EXP_BIAS + LDBL_MAX_EXP} and
 *       @p{((u.bits.manh & ~LDBL_NBIT) | u.bits.manl)} is not equal to @p 0:
 *       @llrref{LLRQ_LIBM_ATANL_ATANL_02}
 *       1. Return @p{x + x}.
 *    2. If @p expsign is greater than @p 0: @llrref{LLRQ_LIBM_ATANL_ATANL_03}
 *       1. Return @p{_ItL_atanhi[3] + _ItL_atanlo[3]}.
 *    3. Otherwise: @llrref{LLRQ_LIBM_ATANL_ATANL_04}
 *       1. Return @p{-_ItL_atanhi[3] - _ItL_atanlo[3]}.
 * 5. Set @p expman to @p{(expt << 8) | ((u.bits.manh >> (LDBL_MANH_BITS - 9)) &
 *    0xff)}. @llrref{LLRQ_LIBM_ATANL_ATANL_05}
 * 6. If @p expman is less than @p{((LDBL_EXP_BIAS - 2) << 8) + 0xc0}:
 *    @llrref{LLRQ_LIBM_ATANL_ATANL_06}, @llrref{LLRQ_LIBM_ATANL_ATANL_07}
 *    1. If @p expt is less than @p{LDBL_ATAN_LINEAR}:
 *       @llrref{LLRQ_LIBM_ATANL_ATANL_06}, @llrref{LLRQ_LIBM_ATANL_ATANL_07}
 *       1. If @p{huge + x} is greater than @p one:
 *          @llrref{LLRQ_LIBM_ATANL_ATANL_06}
 *          1. Return @p x.
 *    2. Set @p id to @p -1. @llrref{LLRQ_LIBM_ATANL_ATANL_07}
 * 7. Otherwise: @llrref{LLRQ_LIBM_ATANL_ATANL_08},
 *    @llrref{LLRQ_LIBM_ATANL_ATANL_09}, @llrref{LLRQ_LIBM_ATANL_ATANL_10},
 *    @llrref{LLRQ_LIBM_ATANL_ATANL_11}
 *    1. Call @p fabsl() with the argument @p x, and store the result in @p x.
 *    2. If @p expman is less than @p{(LDBL_EXP_BIAS << 8) + 0x30}:
 *       @llrref{LLRQ_LIBM_ATANL_ATANL_08}, @llrref{LLRQ_LIBM_ATANL_ATANL_09}
 *       1. If @p expman is less than @p{((LDBL_EXP_BIAS - 1) << 8) + 0x60}:
 *          @llrref{LLRQ_LIBM_ATANL_ATANL_08}
 *          1. Set @p id to @p 0.
 *          2. Set @p x to @p{(2.0 * x - one) / (2.0 + x)}.
 *       2. Otherwise: @llrref{LLRQ_LIBM_ATANL_ATANL_09}
 *          1. Set @p id to @p 1.
 *          2. Set @p x to @p{(x - one) / (x + one)}.
 *    3. Otherwise: @llrref{LLRQ_LIBM_ATANL_ATANL_10},
 *       @llrref{LLRQ_LIBM_ATANL_ATANL_11}
 *       1. If @p expman is less than @p{((LDBL_EXP_BIAS + 1) << 8) + 0x38}:
 *          @llrref{LLRQ_LIBM_ATANL_ATANL_10}
 *          1. Set @p id to @p 2.
 *          2. Set @p x to @p{(x - 1.5) / (one + 1.5 * x)}.
 *       2. Otherwise: @llrref{LLRQ_LIBM_ATANL_ATANL_11}
 *          1. Set @p id to @p 3.
 *          2. Set @p x to @p{-1.0 / x}.
 * 8. Set @p z to @p{x * x}. @llrref{LLRQ_LIBM_ATANL_ATANL_12}
 * 9. Set @p w to @p{z * z}. @llrref{LLRQ_LIBM_ATANL_ATANL_12}
 * 10. Call @p{_ItL_T_even()} with the argument @p w, and set @p s1 to @p z
 *     times the result. @llrref{LLRQ_LIBM_ATANL_ATANL_12}
 * 11. Call @p{_ItL_T_odd()} with the argument @p w, and set @p s2 to @p w times
 *     the result. @llrref{LLRQ_LIBM_ATANL_ATANL_12}
 * 12. If @p id is less than @p 0: @llrref{LLRQ_LIBM_ATANL_ATANL_13}
 *     1. Return @p{x - x * (s1 + s2)}.
 * 13. Otherwise: @llrref{LLRQ_LIBM_ATANL_ATANL_14},
 *     @llrref{LLRQ_LIBM_ATANL_ATANL_15}
 *     1. Set @p z to @p{_ItL_atanhi[id] - ((x * (s1 + s2) - _ItL_atanlo[id]) -
 *        x)}.
 *     2. If @p expsign is less than @p 0: @llrref{LLRQ_LIBM_ATANL_ATANL_14}
 *        1. Return @p{-z}.
 *     3. Otherwise: @llrref{LLRQ_LIBM_ATANL_ATANL_15}
 *        1. Return @p z.
 *
 * @calls
 * - fabsl()
 * - `_ItL_T_even()`
 * - `_ItL_T_odd()`
 */
long double
atanl(long double x)
{
	ieee_l2bits_t u;
	long double w,s1,s2,z;
	int id;
	int16_t expsign, expt;
	int32_t expman;

	u.e = x;
	expsign = u.xbits.expsign;
	expt = expsign & 0x7fff;
	if(expt >= LDBL_ATAN_CONST) {	/* if |x| is large, atan(x)~=pi/2 */
	    if(expt == LDBL_EXP_BIAS + LDBL_MAX_EXP &&
	       ((u.bits.manh & ~LDBL_NBIT) | u.bits.manl) != 0) {
		return x + x;		/* NaN */
	    }
	    if(expsign > 0) {
		return  _ItL_atanhi[3] + _ItL_atanlo[3];
	    } else {
		return -_ItL_atanhi[3] - _ItL_atanlo[3];
	    }
	}
	/* Extract the exponent and the first few bits of the mantissa. */
	/* XXX There should be a more convenient way to do this. */
	expman = (expt << 8) | ((u.bits.manh >> (LDBL_MANH_BITS - 9)) & 0xff);
	/* |x| < 0.4375 */
	if (expman < ((LDBL_EXP_BIAS - 2) << 8) + 0xc0) {
	    /* if |x| is small, atanl(x)~=x */
	    if (expt < LDBL_ATAN_LINEAR) {
		if(huge + x > one) {
		    return x;	/* raise inexact */
		}
	    }
	    id = -1;
	} else {
	x = fabsl(x);
	if (expman < (LDBL_EXP_BIAS << 8) + 0x30) {	/* |x| < 1.1875 */
	    /* 7/16 <=|x|<11/16 */
	    if (expman < ((LDBL_EXP_BIAS - 1) << 8) + 0x60) {
		id = 0; x = (2.0 * x - one) / (2.0 + x);
	    } else {			/* 11/16<=|x|< 19/16 */
		id = 1; x = (x - one) / (x + one);
	    }
	} else {
	    /* |x| < 2.4375 */
	    if (expman < ((LDBL_EXP_BIAS + 1) << 8) + 0x38) {
		id = 2; x = (x - 1.5) / (one + 1.5 * x);
	    } else {			/* 2.4375 <= |x| < 2^ATAN_CONST */
		id = 3; x = -1.0 / x;
	    }
	}}
    /* end of argument reduction */
	z = x * x;
	w = z * z;
    /* break sum aT[i]z**(i+1) into odd and even poly */
	s1 = z * _ItL_T_even(w);
	s2 = w * _ItL_T_odd(w);
	if (id < 0) {
	    return x - x * (s1 + s2);
	} else {
	    z = _ItL_atanhi[id] - ((x * (s1 + s2) - _ItL_atanlo[id]) - x);
	    if (expsign < 0) {
		return -z;
	    } else {
		return z;
	    }
	}
}
