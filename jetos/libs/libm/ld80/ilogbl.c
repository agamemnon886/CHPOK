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
 * lib/msun/src/s_ilogbl.c (main, 2813ca7d2514) to libpok's mathematical
 * library, as ld80/ilogbl.c: the code for the long double of x86_64 (the 80-bit
 * extended format, whose leading bit is explicit), built for that architecture
 * only, the code for the other format being in libpok/libm/ld128/ilogbl.c; the
 * union is the typedef ieee_l2bits_t of libpok/libm/fpmath.h; ilogbl() raises
 * the invalid exception for 0, an infinity and a NaN, as ilogb() does; the
 * leading bit of the significand, which the format holds, is cleared
 * (mask_nbit_l()) before an infinity is told from a NaN, so that an infinity
 * gives INT_MAX rather than FP_ILOGBNAN; the alias of the binary128 name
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
 * ilogbl() of libm for the long double of x86_64 (FreeBSD msun, from fdlibm of
 * Sun Microsystems).
 */

#include <float.h>
#include <limits.h>
#include <math.h>
#include <fenv.h>

#include "fpmath.h"

/**
 * @funcname ilogbl
 *
 * @description
 * Computes the exponent of x as an int (C standard), for the long double of
 * x86_64 (the 80-bit extended format, whose significand holds its leading bit):
 * the unbiased exponent field of a normal x, or the position of the leading 1
 * bit of a subnormal one, and raises the invalid exception for 0, an infinity
 * and a NaN.
 *
 * @params
 * @table
 * @row{x, long double, [in] The argument.}
 * @endtable
 *
 * @return The exponent of x, @p{FP_ILOGB0}, @p{FP_ILOGBNAN} or @p{INT_MAX}.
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
 * - @hlrid{HLRQ_LIBM_ILOGBL_X86_64_ILOGBL_01}: If @p x is finite and not zero,
 *   @p ilogbl() shall return the exponent of @p x, the largest integer not
 *   greater than the base-2 logarithm of the magnitude of @p x, a subnormal
 *   @p x taken as if it were normalised.
 *   @traced_from{SRQ_LIBM_EXP_005}
 *   @traces_to{LLRQ_LIBM_ILOGBL_X86_64_ILOGBL_02,
 *     LLRQ_LIBM_ILOGBL_X86_64_ILOGBL_03, LLRQ_LIBM_ILOGBL_X86_64_ILOGBL_04,
 *     LLRQ_LIBM_ILOGBL_X86_64_ILOGBL_05}
 * - @hlrid{HLRQ_LIBM_ILOGBL_X86_64_ILOGBL_02}: If @p x is +0 or -0, @p ilogbl()
 *   shall return @p{FP_ILOGB0} and raise @p{FE_INVALID}.
 *   @traced_from{SRQ_LIBM_EXP_005}
 *   @traces_to{LLRQ_LIBM_ILOGBL_X86_64_ILOGBL_01}
 * - @hlrid{HLRQ_LIBM_ILOGBL_X86_64_ILOGBL_03}: If @p x is an infinity,
 *   @p ilogbl() shall return @p{INT_MAX} and raise @p{FE_INVALID}.
 *   @traced_from{SRQ_LIBM_EXP_005}
 *   @traces_to{LLRQ_LIBM_ILOGBL_X86_64_ILOGBL_06,
 *     LLRQ_LIBM_ILOGBL_X86_64_ILOGBL_08}
 * - @hlrid{HLRQ_LIBM_ILOGBL_X86_64_ILOGBL_04}: If @p x is a NaN, @p ilogbl()
 *   shall return @p{FP_ILOGBNAN} and raise @p{FE_INVALID}.
 *   @traced_from{SRQ_LIBM_EXP_005}
 *   @traces_to{LLRQ_LIBM_ILOGBL_X86_64_ILOGBL_06,
 *     LLRQ_LIBM_ILOGBL_X86_64_ILOGBL_07}
 *
 * @llr
 * - @llrid{LLRQ_LIBM_ILOGBL_X86_64_ILOGBL_01}: If the exponent field of @p x,
 *   @p{u.bits.exp}, is 0 and @p{(u.bits.manl | u.bits.manh)} is 0 (@p x is +0
 *   or -0), @p ilogbl() shall call @p feraiseexcept() once with @p{FE_INVALID}
 *   and return @p{FP_ILOGB0}.
 *   @traced_from{HLRQ_LIBM_ILOGBL_X86_64_ILOGBL_02}
 * - @llrid{LLRQ_LIBM_ILOGBL_X86_64_ILOGBL_02}: If @p{u.bits.exp} is 0 and
 *   @p{(u.bits.manl | u.bits.manh)} is not 0 (@p x is subnormal) and
 *   @p{u.bits.manh} is 0, @p ilogbl() shall set @p b to @p{LDBL_MANH_SIZE} plus
 *   the number of 0 bits of @p{u.bits.manl} above its most significant 1 bit,
 *   from bit @p{LDBL_MANL_SIZE - 1} down.
 *   @traced_from{HLRQ_LIBM_ILOGBL_X86_64_ILOGBL_01}
 * - @llrid{LLRQ_LIBM_ILOGBL_X86_64_ILOGBL_03}: If @p{u.bits.exp} is 0 and
 *   @p{(u.bits.manl | u.bits.manh)} is not 0 (@p x is subnormal) and
 *   @p{u.bits.manh} is not 0, @p ilogbl() shall set @p b to the number of 0
 *   bits of @p{u.bits.manh} above its most significant 1 bit, from bit
 *   @p{LDBL_MANH_SIZE - 1} down.
 *   @traced_from{HLRQ_LIBM_ILOGBL_X86_64_ILOGBL_01}
 * - @llrid{LLRQ_LIBM_ILOGBL_X86_64_ILOGBL_04}: If @p{u.bits.exp} is 0 and
 *   @p{(u.bits.manl | u.bits.manh)} is not 0 (@p x is subnormal), @p ilogbl()
 *   shall return @p{LDBL_MIN_EXP - b - 1}.
 *   @traced_from{HLRQ_LIBM_ILOGBL_X86_64_ILOGBL_01}
 * - @llrid{LLRQ_LIBM_ILOGBL_X86_64_ILOGBL_05}: If @p{u.bits.exp} is not 0 and
 *   is less than @p{(LDBL_MAX_EXP << 1) - 1} (@p x is normal), @p ilogbl()
 *   shall return @p{u.bits.exp - LDBL_MAX_EXP + 1}.
 *   @traced_from{HLRQ_LIBM_ILOGBL_X86_64_ILOGBL_01}
 * - @llrid{LLRQ_LIBM_ILOGBL_X86_64_ILOGBL_06}: If @p{u.bits.exp} is
 *   @p{(LDBL_MAX_EXP << 1) - 1} (@p x is an infinity or a NaN), @p ilogbl()
 *   shall call @p feraiseexcept() once with @p{FE_INVALID}.
 *   @traced_from{HLRQ_LIBM_ILOGBL_X86_64_ILOGBL_03,
 *     HLRQ_LIBM_ILOGBL_X86_64_ILOGBL_04}
 * - @llrid{LLRQ_LIBM_ILOGBL_X86_64_ILOGBL_07}: If @p{u.bits.exp} is
 *   @p{(LDBL_MAX_EXP << 1) - 1} (@p x is an infinity or a NaN) and
 *   @p{u.bits.manl} or @p{u.bits.manh}, after clearing the leading bit with
 *   @p{mask_nbit_l()}, is not 0 (@p x is a NaN), @p ilogbl() shall return
 *   @p{FP_ILOGBNAN}.
 *   @traced_from{HLRQ_LIBM_ILOGBL_X86_64_ILOGBL_04}
 * - @llrid{LLRQ_LIBM_ILOGBL_X86_64_ILOGBL_08}: If @p{u.bits.exp} is
 *   @p{(LDBL_MAX_EXP << 1) - 1} (@p x is an infinity or a NaN) and
 *   @p{u.bits.manl} and @p{u.bits.manh}, after clearing the leading bit with
 *   @p{mask_nbit_l()}, are 0 (@p x is an infinity), @p ilogbl() shall return
 *   @p{INT_MAX}.
 *   @traced_from{HLRQ_LIBM_ILOGBL_X86_64_ILOGBL_03}
 *
 * @design
 * 1. Set @p{u.e} to @p x. @llrref{LLRQ_LIBM_ILOGBL_X86_64_ILOGBL_01},
 *    @llrref{LLRQ_LIBM_ILOGBL_X86_64_ILOGBL_02},
 *    @llrref{LLRQ_LIBM_ILOGBL_X86_64_ILOGBL_03},
 *    @llrref{LLRQ_LIBM_ILOGBL_X86_64_ILOGBL_04},
 *    @llrref{LLRQ_LIBM_ILOGBL_X86_64_ILOGBL_05},
 *    @llrref{LLRQ_LIBM_ILOGBL_X86_64_ILOGBL_06},
 *    @llrref{LLRQ_LIBM_ILOGBL_X86_64_ILOGBL_07},
 *    @llrref{LLRQ_LIBM_ILOGBL_X86_64_ILOGBL_08}
 * 2. If @p{u.bits.exp} is equal to @p 0:
 *    @llrref{LLRQ_LIBM_ILOGBL_X86_64_ILOGBL_01},
 *    @llrref{LLRQ_LIBM_ILOGBL_X86_64_ILOGBL_02},
 *    @llrref{LLRQ_LIBM_ILOGBL_X86_64_ILOGBL_03},
 *    @llrref{LLRQ_LIBM_ILOGBL_X86_64_ILOGBL_04}
 *    1. If @p{(u.bits.manl | u.bits.manh)} is equal to @p 0:
 *       @llrref{LLRQ_LIBM_ILOGBL_X86_64_ILOGBL_01}
 *       1. Call @p feraiseexcept() with the argument @p{FE_INVALID}, and
 *          discard the result.
 *       2. Return @p{FP_ILOGB0}.
 *    2. If @p{u.bits.manh} is equal to @p 0:
 *       @llrref{LLRQ_LIBM_ILOGBL_X86_64_ILOGBL_02}
 *       1. Set @p m to @p{1lu << (LDBL_MANL_SIZE - 1)}.
 *       2. Set @p b to @p{LDBL_MANH_SIZE}; then while @p{!(u.bits.manl & m)} is
 *          true, repeat (after each pass: shift @p m right by @p 1 bit):
 *          1. Increment @p b.
 *    3. Otherwise: @llrref{LLRQ_LIBM_ILOGBL_X86_64_ILOGBL_03}
 *       1. Set @p m to @p{1lu << (LDBL_MANH_SIZE - 1)}.
 *       2. Set @p b to @p 0; then while @p{!(u.bits.manh & m)} is true, repeat
 *          (after each pass: shift @p m right by @p 1 bit):
 *          1. Increment @p b.
 *    4. Return @p{LDBL_MIN_EXP - b - 1}.
 *       @llrref{LLRQ_LIBM_ILOGBL_X86_64_ILOGBL_04}
 * 3. Otherwise, if @p{u.bits.exp} is less than @p{(LDBL_MAX_EXP << 1) - 1}:
 *    @llrref{LLRQ_LIBM_ILOGBL_X86_64_ILOGBL_05}
 *    1. Return @p{u.bits.exp - LDBL_MAX_EXP + 1}.
 * 4. Call @p feraiseexcept() with the argument @p{FE_INVALID}, and discard the
 *    result. @llrref{LLRQ_LIBM_ILOGBL_X86_64_ILOGBL_06}
 * 5. Use the macro @p{mask_nbit_l()} with the argument @p u.
 *    @llrref{LLRQ_LIBM_ILOGBL_X86_64_ILOGBL_07},
 *    @llrref{LLRQ_LIBM_ILOGBL_X86_64_ILOGBL_08}
 * 6. If @p{u.bits.manl} is not equal to @p 0 or @p{u.bits.manh} is not equal to
 *    @p 0: @llrref{LLRQ_LIBM_ILOGBL_X86_64_ILOGBL_07}
 *    1. Return @p{FP_ILOGBNAN}.
 * 7. Otherwise: @llrref{LLRQ_LIBM_ILOGBL_X86_64_ILOGBL_08}
 *    1. Return @p{INT_MAX}.
 *
 * @calls
 * - feraiseexcept()
 */
int
ilogbl(long double x)
{
	ieee_l2bits_t u;
	unsigned long m;
	int b;

	u.e = x;
	if (u.bits.exp == 0) {
		if ((u.bits.manl | u.bits.manh) == 0) {
			feraiseexcept(FE_INVALID);
			return (FP_ILOGB0);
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
		return (LDBL_MIN_EXP - b - 1);
	} else if (u.bits.exp < (LDBL_MAX_EXP << 1) - 1) {
		return (u.bits.exp - LDBL_MAX_EXP + 1);
	}
	feraiseexcept(FE_INVALID);
	mask_nbit_l(u);
	if (u.bits.manl != 0 || u.bits.manh != 0) {
		return (FP_ILOGBNAN);
	} else {
		return (INT_MAX);
	}
}
