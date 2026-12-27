/*
 * ====================================================
 * Copyright (C) 1993 by Sun Microsystems, Inc. All rights reserved.
 *
 * Developed at SunPro, a Sun Microsystems, Inc. business.
 * Permission to use, copy, modify, and distribute this
 * software is freely granted, provided that this notice
 * is preserved.
 * ====================================================
 *
 * Copyright (C) 2026 Kirill Brazhnikov <agamemnon886@gmail.com>
 * Modified by Kirill Brazhnikov, 2026-12-19: ported from FreeBSD
 * lib/msun/src/s_truncl.c (main, 2813ca7d2514) to libpok's mathematical
 * library, as truncl.c: the union is the typedef ieee_l2bits_t of
 * libpok/libm/fpmath.h, initialized by an assignment; the macro MANH_SIZE,
 * whose value depends on the format, is LDBL_MANH_BITS of the
 * libpok/libm/<arch>/_fpmath.h of each architecture; an infinity or a NaN gives
 * x + x (a quiet NaN and the invalid exception for a signaling NaN), as ceil(),
 * floor() and trunc() give it, instead of x unchanged; the alias of the
 * binary128 name (__weak_reference), which libpok doesn't have, is left out;
 * the file and the function have Doxygen headers, with their requirements.
 *
 * Modified by Kirill Brazhnikov, 2026-12-24: the bodies of if, else and loops
 * are in braces.
 *
 * Modified by Kirill Brazhnikov, 2026-12-27: the comments use the present names
 * of the libraries.
 */

/*
 * truncl(x)
 * Return x rounded toward 0 to integral value
 * Method:
 *	Bit twiddling.
 * Exception:
 *	Inexact flag raised if x not equal to truncl(x).
 */

/**
 * @file
 * truncl() of libm (FreeBSD msun, from fdlibm of Sun Microsystems).
 */

#include <float.h>
#include <math.h>
#include <stdint.h>

#include "fpmath.h"

static const long double huge = 1.0e300;
static const float zero[] = { 0.0, -0.0 };

/**
 * @funcname truncl
 *
 * @description
 * Computes x rounded to an integral value toward zero (C standard): it clears
 * the fractional bits of the significand of x (bit twiddling), and gives a zero
 * with the sign of x when the magnitude of x is less than 1.
 *
 * @params
 * @table
 * @row{x, long double, [in] The argument.}
 * @endtable
 *
 * @return x rounded toward zero.
 *
 * @globals
 * @table
 * @row{huge, const long double, A large number, 1.0e300: @p{huge + x} raises
 *   the inexact exception for a small x}
 * @row{zero, const float[2], 0 and -0, chosen by the sign of x}
 * @endtable
 *
 * @locals
 * @table
 * @row{u, ieee_l2bits_t, @p x and its fields}
 * @row{e, int, The unbiased exponent of x}
 * @row{m, uint64_t, The fractional bits of a field of the significand (one in
 *   each of two blocks)}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBM_TRUNCL_TRUNCL_01}: If @p x is finite and not an integral
 *   value, @p truncl() shall return the integral value nearest to @p x that is
 *   not greater than @p x in magnitude, with the sign of @p x.
 *   @traced_from{SRQ_LIBM_NEAR_010}
 *   @traces_to{LLRQ_LIBM_TRUNCL_TRUNCL_01, LLRQ_LIBM_TRUNCL_TRUNCL_03,
 *     LLRQ_LIBM_TRUNCL_TRUNCL_05, LLRQ_LIBM_TRUNCL_TRUNCL_07}
 * - @hlrid{HLRQ_LIBM_TRUNCL_TRUNCL_02}: If @p x is an integral value, +0, -0 or
 *   an infinity, @p truncl() shall return @p x.
 *   @traced_from{SRQ_LIBM_NEAR_010}
 *   @traces_to{LLRQ_LIBM_TRUNCL_TRUNCL_01, LLRQ_LIBM_TRUNCL_TRUNCL_02,
 *     LLRQ_LIBM_TRUNCL_TRUNCL_04, LLRQ_LIBM_TRUNCL_TRUNCL_06,
 *     LLRQ_LIBM_TRUNCL_TRUNCL_07}
 * - @hlrid{HLRQ_LIBM_TRUNCL_TRUNCL_03}: If @p x is a quiet NaN, @p truncl()
 *   shall return a NaN.
 *   @traced_from{SRQ_LIBM_NEAR_010}
 *   @traces_to{LLRQ_LIBM_TRUNCL_TRUNCL_06}
 * - @hlrid{HLRQ_LIBM_TRUNCL_TRUNCL_04}: If @p x is a signaling NaN, @p truncl()
 *   shall return a NaN and raise @p{FE_INVALID}.
 *   @traced_from{SRQ_LIBM_NEAR_010}
 *   @traces_to{LLRQ_LIBM_TRUNCL_TRUNCL_06}
 *
 * @llr
 * - @llrid{LLRQ_LIBM_TRUNCL_TRUNCL_01}: If @p e, the unbiased exponent of @p x
 *   (@p{u.bits.exp - LDBL_MAX_EXP + 1}), is less than 0 (@p{huge + x} is then
 *   greater than 0), @p truncl() shall set @p{u.e} to @p{zero[u.bits.sign]},
 *   the zero with the sign of @p x.
 *   @traced_from{HLRQ_LIBM_TRUNCL_TRUNCL_01, HLRQ_LIBM_TRUNCL_TRUNCL_02}
 * - @llrid{LLRQ_LIBM_TRUNCL_TRUNCL_02}: If @p e is at least 0 and less than
 *   @p{LDBL_MANH_BITS - 1} and @p{((u.bits.manh & m) | u.bits.manl)}, with @p m
 *   @p{((1llu << LDBL_MANH_BITS) - 1) >> (e + 1)} (the fractional bits of
 *   @p{u.bits.manh}), is 0 (@p x is an integral value), @p truncl() shall
 *   return @p x.
 *   @traced_from{HLRQ_LIBM_TRUNCL_TRUNCL_02}
 * - @llrid{LLRQ_LIBM_TRUNCL_TRUNCL_03}: If @p e is at least 0 and less than
 *   @p{LDBL_MANH_BITS - 1} and @p{((u.bits.manh & m) | u.bits.manl)}, with @p m
 *   @p{((1llu << LDBL_MANH_BITS) - 1) >> (e + 1)} (the fractional bits of
 *   @p{u.bits.manh}), is not 0 (@p{huge + x} is then greater than 0),
 *   @p truncl() shall clear the bits @p m of @p{u.bits.manh} and set
 *   @p{u.bits.manl} to 0.
 *   @traced_from{HLRQ_LIBM_TRUNCL_TRUNCL_01}
 * - @llrid{LLRQ_LIBM_TRUNCL_TRUNCL_04}: If @p e is at least @p{LDBL_MANH_BITS -
 *   1} and less than @p{LDBL_MANT_DIG - 1} and @p{(u.bits.manl & m)}, with @p m
 *   @p{(uint64_t)-1 >> (64 - LDBL_MANT_DIG + e + 1)} (the fractional bits of
 *   @p{u.bits.manl}), is 0 (@p x is an integral value), @p truncl() shall
 *   return @p x.
 *   @traced_from{HLRQ_LIBM_TRUNCL_TRUNCL_02}
 * - @llrid{LLRQ_LIBM_TRUNCL_TRUNCL_05}: If @p e is at least @p{LDBL_MANH_BITS -
 *   1} and less than @p{LDBL_MANT_DIG - 1} and @p{(u.bits.manl & m)}, with @p m
 *   @p{(uint64_t)-1 >> (64 - LDBL_MANT_DIG + e + 1)} (the fractional bits of
 *   @p{u.bits.manl}), is not 0 (@p{huge + x} is then greater than 0),
 *   @p truncl() shall clear the bits @p m of @p{u.bits.manl}.
 *   @traced_from{HLRQ_LIBM_TRUNCL_TRUNCL_01}
 * - @llrid{LLRQ_LIBM_TRUNCL_TRUNCL_06}: If @p e, the unbiased exponent of @p x
 *   (@p{u.bits.exp - LDBL_MAX_EXP + 1}), is equal to @p{LDBL_MAX_EXP} (@p x is
 *   an infinity or a NaN), @p truncl() shall return @p{x + x}.
 *   @traced_from{HLRQ_LIBM_TRUNCL_TRUNCL_02, HLRQ_LIBM_TRUNCL_TRUNCL_03,
 *     HLRQ_LIBM_TRUNCL_TRUNCL_04}
 * - @llrid{LLRQ_LIBM_TRUNCL_TRUNCL_07}: If @p e is less than 0, or @p e is less
 *   than @p{LDBL_MANT_DIG - 1} and @p x is not an integral value, or @p e is at
 *   least @p{LDBL_MANT_DIG - 1} and not @p{LDBL_MAX_EXP}, @p truncl() shall
 *   return @p{u.e}.
 *   @traced_from{HLRQ_LIBM_TRUNCL_TRUNCL_01, HLRQ_LIBM_TRUNCL_TRUNCL_02}
 *
 * @design
 * 1. Set @p{u.e} to @p x. @llrref{LLRQ_LIBM_TRUNCL_TRUNCL_01},
 *    @llrref{LLRQ_LIBM_TRUNCL_TRUNCL_02}, @llrref{LLRQ_LIBM_TRUNCL_TRUNCL_03},
 *    @llrref{LLRQ_LIBM_TRUNCL_TRUNCL_04}, @llrref{LLRQ_LIBM_TRUNCL_TRUNCL_05},
 *    @llrref{LLRQ_LIBM_TRUNCL_TRUNCL_06}, @llrref{LLRQ_LIBM_TRUNCL_TRUNCL_07}
 * 2. Set @p e to @p{u.bits.exp - LDBL_MAX_EXP + 1}.
 *    @llrref{LLRQ_LIBM_TRUNCL_TRUNCL_01}, @llrref{LLRQ_LIBM_TRUNCL_TRUNCL_02},
 *    @llrref{LLRQ_LIBM_TRUNCL_TRUNCL_03}, @llrref{LLRQ_LIBM_TRUNCL_TRUNCL_04},
 *    @llrref{LLRQ_LIBM_TRUNCL_TRUNCL_05}, @llrref{LLRQ_LIBM_TRUNCL_TRUNCL_06},
 *    @llrref{LLRQ_LIBM_TRUNCL_TRUNCL_07}
 * 3. If @p e is less than @p{LDBL_MANH_BITS - 1}:
 *    @llrref{LLRQ_LIBM_TRUNCL_TRUNCL_01}, @llrref{LLRQ_LIBM_TRUNCL_TRUNCL_02},
 *    @llrref{LLRQ_LIBM_TRUNCL_TRUNCL_03}
 *    1. If @p e is less than @p 0: @llrref{LLRQ_LIBM_TRUNCL_TRUNCL_01}
 *       1. If @p{huge + x} is greater than @p{0.0}:
 *          1. Set @p{u.e} to @p{zero[u.bits.sign]}.
 *    2. Otherwise: @llrref{LLRQ_LIBM_TRUNCL_TRUNCL_02},
 *       @llrref{LLRQ_LIBM_TRUNCL_TRUNCL_03}
 *       1. Set @p m to @p{((1llu << LDBL_MANH_BITS) - 1) >> (e + 1)}.
 *       2. If @p{((u.bits.manh & m) | u.bits.manl)} is equal to @p 0:
 *          @llrref{LLRQ_LIBM_TRUNCL_TRUNCL_02}
 *          1. Return @p x.
 *       3. If @p{huge + x} is greater than @p{0.0}:
 *          @llrref{LLRQ_LIBM_TRUNCL_TRUNCL_03}
 *          1. Keep only the bits @p{~m} of @p{u.bits.manh}.
 *          2. Set @p{u.bits.manl} to @p 0.
 * 4. Otherwise, if @p e is less than @p{LDBL_MANT_DIG - 1}:
 *    @llrref{LLRQ_LIBM_TRUNCL_TRUNCL_04}, @llrref{LLRQ_LIBM_TRUNCL_TRUNCL_05}
 *    1. Set @p m to @p{(uint64_t)-1 >> (64 - LDBL_MANT_DIG + e + 1)}.
 *    2. If @p{(u.bits.manl & m)} is equal to @p 0:
 *       @llrref{LLRQ_LIBM_TRUNCL_TRUNCL_04}
 *       1. Return @p x.
 *    3. If @p{huge + x} is greater than @p{0.0}:
 *       @llrref{LLRQ_LIBM_TRUNCL_TRUNCL_05}
 *       1. Keep only the bits @p{~m} of @p{u.bits.manl}.
 * 5. Otherwise, if @p e is equal to @p{LDBL_MAX_EXP}:
 *    @llrref{LLRQ_LIBM_TRUNCL_TRUNCL_06}
 *    1. Return @p{x + x}.
 * 6. Return @p{u.e}. @llrref{LLRQ_LIBM_TRUNCL_TRUNCL_07}
 *
 * @calls
 * None.
 */
long double
truncl(long double x)
{
	ieee_l2bits_t u;
	int e;

	u.e = x;
	e = u.bits.exp - LDBL_MAX_EXP + 1;
	if (e < LDBL_MANH_BITS - 1) {
		if (e < 0) {			/* raise inexact if x != 0 */
			if (huge + x > 0.0) {
				u.e = zero[u.bits.sign];
			}
		} else {
			uint64_t m = ((1llu << LDBL_MANH_BITS) - 1) >> (e + 1);
			if (((u.bits.manh & m) | u.bits.manl) == 0) {
				return (x);	/* x is integral */
			}
			if (huge + x > 0.0) {	/* raise inexact flag */
				u.bits.manh &= ~m;
				u.bits.manl = 0;
			}
		}
	} else if (e < LDBL_MANT_DIG - 1) {
		uint64_t m = (uint64_t)-1 >> (64 - LDBL_MANT_DIG + e + 1);
		if ((u.bits.manl & m) == 0) {
			return (x);	/* x is integral */
		}
		if (huge + x > 0.0) {		/* raise inexact flag */
			u.bits.manl &= ~m;
		}
	} else if (e == LDBL_MAX_EXP) {
		return (x + x);		/* inf or NaN */
	}
	return (u.e);
}
