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
 * lib/msun/src/s_logbl.c (main, 2813ca7d2514) to libpok's mathematical library,
 * as ld128/logbl.c: the code for the long double of arm64 (binary128, whose
 * leading bit is implicit), built for that architecture only, the code for the
 * other format being in libpok/libm/ld80/logbl.c; the union is the typedef
 * ieee_l2bits_t of libpok/libm/fpmath.h; the alias of the binary128 name
 * (__weak_reference), which libpok doesn't have, is left out; the file and the
 * function have Doxygen headers, with their requirements.
 *
 * Modified by Kirill Brazhnikov, 2026-12-24: the bodies of if, else and loops
 * are in braces.
 *
 * Modified by Kirill Brazhnikov, 2026-12-27: the comments use the present names
 * of the libraries.
 */

/**
 * @file
 * logbl() of libm for the long double of arm64 (FreeBSD msun,
 * from fdlibm of Sun Microsystems).
 */

#include <float.h>
#include <limits.h>
#include <math.h>

#include "fpmath.h"

/**
 * @funcname logbl
 *
 * @description
 * Computes the exponent of x as a long double (C standard), for the long double
 * of arm64 (binary128, whose leading bit is implicit): the unbiased exponent
 * field of a normal x, or the position of the leading 1 bit of a subnormal one;
 * -infinity for 0.
 *
 * @params
 * @table
 * @row{x, long double, [in] The argument.}
 * @endtable
 *
 * @return The exponent of x, -infinity, +infinity or a NaN.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{u, ieee_l2bits_t, @p x and its fields}
 * @row{m, unsigned long, The bit of the significand tested}
 * @row{b, int, The number of 0 bits above the leading 1 bit of a subnormal x}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBM_LOGBL_ARM64_LOGBL_01}: If @p x is finite and not zero,
 *   @p logbl() shall return the exponent of @p x, the largest integer not
 *   greater than the base-2 logarithm of the magnitude of @p x, a subnormal
 *   @p x taken as if it were normalised.
 *   @traced_from{SRQ_LIBM_EXP_011}
 *   @traces_to{LLRQ_LIBM_LOGBL_ARM64_LOGBL_02, LLRQ_LIBM_LOGBL_ARM64_LOGBL_03,
 *     LLRQ_LIBM_LOGBL_ARM64_LOGBL_04, LLRQ_LIBM_LOGBL_ARM64_LOGBL_05,
 *     LLRQ_LIBM_LOGBL_ARM64_LOGBL_06}
 * - @hlrid{HLRQ_LIBM_LOGBL_ARM64_LOGBL_02}: If @p x is +0 or -0, @p logbl()
 *   shall return @p{-HUGE_VALL} and raise @p{FE_DIVBYZERO}.
 *   @traced_from{SRQ_LIBM_EXP_011}
 *   @traces_to{LLRQ_LIBM_LOGBL_ARM64_LOGBL_01}
 * - @hlrid{HLRQ_LIBM_LOGBL_ARM64_LOGBL_03}: If @p x is an infinity, @p logbl()
 *   shall return +infinity.
 *   @traced_from{SRQ_LIBM_EXP_011}
 *   @traces_to{LLRQ_LIBM_LOGBL_ARM64_LOGBL_07}
 * - @hlrid{HLRQ_LIBM_LOGBL_ARM64_LOGBL_04}: If @p x is a NaN, @p logbl() shall
 *   return a NaN.
 *   @traced_from{SRQ_LIBM_EXP_011}
 *   @traces_to{LLRQ_LIBM_LOGBL_ARM64_LOGBL_07}
 *
 * @llr
 * - @llrid{LLRQ_LIBM_LOGBL_ARM64_LOGBL_01}: If the exponent field of @p x,
 *   @p{u.bits.exp}, is 0 and @p{(u.bits.manl | u.bits.manh)} is 0 (@p x is +0
 *   or -0), @p logbl() shall set the sign bit of @p{u.e} and return @p{1.0L}
 *   divided by @p{u.e}, -infinity, which raises the divide-by-zero exception.
 *   @traced_from{HLRQ_LIBM_LOGBL_ARM64_LOGBL_02}
 * - @llrid{LLRQ_LIBM_LOGBL_ARM64_LOGBL_02}: If @p{u.bits.exp} is 0 and
 *   @p{(u.bits.manl | u.bits.manh)} is not 0 (@p x is subnormal) and
 *   @p{u.bits.manh} is 0, @p logbl() shall set @p b to @p{LDBL_MANH_SIZE} plus
 *   the number of 0 bits of @p{u.bits.manl} above its most significant 1 bit,
 *   from bit @p{LDBL_MANL_SIZE - 1} down.
 *   @traced_from{HLRQ_LIBM_LOGBL_ARM64_LOGBL_01}
 * - @llrid{LLRQ_LIBM_LOGBL_ARM64_LOGBL_03}: If @p{u.bits.exp} is 0 and
 *   @p{(u.bits.manl | u.bits.manh)} is not 0 (@p x is subnormal) and
 *   @p{u.bits.manh} is not 0, @p logbl() shall set @p b to the number of 0 bits
 *   of @p{u.bits.manh} above its most significant 1 bit, from bit
 *   @p{LDBL_MANH_SIZE - 1} down.
 *   @traced_from{HLRQ_LIBM_LOGBL_ARM64_LOGBL_01}
 * - @llrid{LLRQ_LIBM_LOGBL_ARM64_LOGBL_04}: If @p{u.bits.exp} is 0 and
 *   @p{(u.bits.manl | u.bits.manh)} is not 0 (@p x is subnormal), @p logbl()
 *   shall increment @p b (the implicit leading bit of the format, which the
 *   fields don't hold).
 *   @traced_from{HLRQ_LIBM_LOGBL_ARM64_LOGBL_01}
 * - @llrid{LLRQ_LIBM_LOGBL_ARM64_LOGBL_05}: If @p{u.bits.exp} is 0 and
 *   @p{(u.bits.manl | u.bits.manh)} is not 0 (@p x is subnormal), @p logbl()
 *   shall return @p{LDBL_MIN_EXP - b - 1} converted to a long double.
 *   @traced_from{HLRQ_LIBM_LOGBL_ARM64_LOGBL_01}
 * - @llrid{LLRQ_LIBM_LOGBL_ARM64_LOGBL_06}: If @p{u.bits.exp} is not 0 and is
 *   less than @p{(LDBL_MAX_EXP << 1) - 1} (@p x is normal), @p logbl() shall
 *   return @p{u.bits.exp - LDBL_MAX_EXP + 1} converted to a long double.
 *   @traced_from{HLRQ_LIBM_LOGBL_ARM64_LOGBL_01}
 * - @llrid{LLRQ_LIBM_LOGBL_ARM64_LOGBL_07}: If @p{u.bits.exp} is
 *   @p{(LDBL_MAX_EXP << 1) - 1} (@p x is an infinity or a NaN), @p logbl()
 *   shall return @p{x * x}.
 *   @traced_from{HLRQ_LIBM_LOGBL_ARM64_LOGBL_03,
 *     HLRQ_LIBM_LOGBL_ARM64_LOGBL_04}
 *
 * @design
 * 1. Set @p{u.e} to @p x. @llrref{LLRQ_LIBM_LOGBL_ARM64_LOGBL_01},
 *    @llrref{LLRQ_LIBM_LOGBL_ARM64_LOGBL_02},
 *    @llrref{LLRQ_LIBM_LOGBL_ARM64_LOGBL_03},
 *    @llrref{LLRQ_LIBM_LOGBL_ARM64_LOGBL_04},
 *    @llrref{LLRQ_LIBM_LOGBL_ARM64_LOGBL_05},
 *    @llrref{LLRQ_LIBM_LOGBL_ARM64_LOGBL_06},
 *    @llrref{LLRQ_LIBM_LOGBL_ARM64_LOGBL_07}
 * 2. If @p{u.bits.exp} is equal to @p 0:
 *    @llrref{LLRQ_LIBM_LOGBL_ARM64_LOGBL_01},
 *    @llrref{LLRQ_LIBM_LOGBL_ARM64_LOGBL_02},
 *    @llrref{LLRQ_LIBM_LOGBL_ARM64_LOGBL_03},
 *    @llrref{LLRQ_LIBM_LOGBL_ARM64_LOGBL_04},
 *    @llrref{LLRQ_LIBM_LOGBL_ARM64_LOGBL_05}
 *    1. If @p{(u.bits.manl | u.bits.manh)} is equal to @p 0:
 *       @llrref{LLRQ_LIBM_LOGBL_ARM64_LOGBL_01}
 *       1. Set @p{u.bits.sign} to @p 1.
 *       2. Return @p{1.0L / u.e}.
 *    2. If @p{u.bits.manh} is equal to @p 0:
 *       @llrref{LLRQ_LIBM_LOGBL_ARM64_LOGBL_02}
 *       1. Set @p m to @p{1lu << (LDBL_MANL_SIZE - 1)}.
 *       2. Set @p b to @p{LDBL_MANH_SIZE}; then while @p{!(u.bits.manl & m)} is
 *          true, repeat (after each pass: shift @p m right by @p 1 bit):
 *          1. Increment @p b.
 *    3. Otherwise: @llrref{LLRQ_LIBM_LOGBL_ARM64_LOGBL_03}
 *       1. Set @p m to @p{1lu << (LDBL_MANH_SIZE - 1)}.
 *       2. Set @p b to @p 0; then while @p{!(u.bits.manh & m)} is true, repeat
 *          (after each pass: shift @p m right by @p 1 bit):
 *          1. Increment @p b.
 *    4. Increment @p b. @llrref{LLRQ_LIBM_LOGBL_ARM64_LOGBL_04}
 *    5. Return @p{(long double)(LDBL_MIN_EXP - b - 1)}.
 *       @llrref{LLRQ_LIBM_LOGBL_ARM64_LOGBL_05}
 * 3. If @p{u.bits.exp} is less than @p{(LDBL_MAX_EXP << 1) - 1}:
 *    @llrref{LLRQ_LIBM_LOGBL_ARM64_LOGBL_06}
 *    1. Return @p{(long double)(u.bits.exp - LDBL_MAX_EXP + 1)}.
 * 4. Otherwise: @llrref{LLRQ_LIBM_LOGBL_ARM64_LOGBL_07}
 *    1. Return @p{x * x}.
 *
 * @calls
 * None.
 */
long double
logbl(long double x)
{
	ieee_l2bits_t u;
	unsigned long m;
	int b;

	u.e = x;
	if (u.bits.exp == 0) {
		if ((u.bits.manl | u.bits.manh) == 0) {	/* x == 0 */
			u.bits.sign = 1;
			return (1.0L / u.e);
		}
		/* denormalized */
		if (u.bits.manh == 0) {
			m = 1lu << (LDBL_MANL_SIZE - 1);
			for (b = LDBL_MANH_SIZE; !(u.bits.manl & m); m >>= 1) {
				b++;
			}
		} else {
			m = 1lu << (LDBL_MANH_SIZE - 1);
			for (b = 0; !(u.bits.manh & m); m >>= 1) {
				b++;
			}
		}
		b++;
		return ((long double)(LDBL_MIN_EXP - b - 1));
	}
	if (u.bits.exp < (LDBL_MAX_EXP << 1) - 1) {	/* normal */
		return ((long double)(u.bits.exp - LDBL_MAX_EXP + 1));
	} else { /* +/- inf or nan */
		return (x * x);
	}
}
