/*
 * Copyright (c) 2005-2020 Rich Felker, et al.
 * Copyright (C) 2026 Kirill Brazhnikov <agamemnon886@gmail.com>
 *
 * SPDX-License-Identifier: MIT
 *
 * Please see https://git.musl-libc.org/cgit/musl/tree/COPYRIGHT
 * for all contributors to musl.
 *
 * Modified by Kirill Brazhnikov, 2026-12-19: ported from FreeBSD
 * lib/msun/src/s_scalbnl.c (main, 2813ca7d2514) to libpok's mathematical
 * library, as scalbnl.c: the union is the typedef ieee_l2bits_t of
 * libpok/libm/fpmath.h; the check of the format (#if), which both formats of
 * libpok pass, is left out; ldexpl() is a function of its own (ldexpl.c)
 * instead of an alias (__strong_reference); the alias of the binary128 name
 * (__weak_reference), which libpok doesn't have, is left out; the file and the
 * function have Doxygen headers, with their requirements.
 *
 * Modified by Kirill Brazhnikov, 2026-12-24: the bodies of if, else and loops
 * are in braces.
 *
 * Modified by Kirill Brazhnikov, 2026-12-27: the comments use the present names
 * of the libraries.
 */

/*
 * scalbnl (long double x, int n)
 * scalbnl(x,n) returns x* 2**n  computed by  exponent
 * manipulation rather than by actually performing an
 * exponentiation or a multiplication.
 */

/**
 * @file
 * scalbnl() of libm (FreeBSD msun, from musl).
 */

#include <math.h>
#include <float.h>
#include "math_private.h"
#include "fpmath.h"

/**
 * @funcname scalbnl
 *
 * @description
 * Computes x multiplied by 2 raised to the power n (C standard): it multiplies
 * x by the largest or the smallest power of 2 at most twice while n is beyond
 * the range of exponents, limits n to that range, and multiplies x by 2 raised
 * to the power n, built from its exponent bits, which rounds the result once.
 *
 * @params
 * @table
 * @row{x, long double, [in] The argument.}
 * @row{n, int, [in] The power of 2.}
 * @endtable
 *
 * @return x multiplied by 2 raised to the power n.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{u, ieee_l2bits_t, 2 raised to the power n, built from its fields}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBM_SCALBNL_SCALBNL_01}: If @p x is finite and not zero and
 *   the magnitude of @p x multiplied by 2 raised to the power @p n is not
 *   greater than the largest finite long double, @p scalbnl() shall return @p x
 *   multiplied by 2 raised to the power @p n, rounded to a long double in the
 *   current rounding direction.
 *   @traced_from{SRQ_LIBM_EXP_013}
 *   @traces_to{LLRQ_LIBM_SCALBNL_SCALBNL_01, LLRQ_LIBM_SCALBNL_SCALBNL_02,
 *     LLRQ_LIBM_SCALBNL_SCALBNL_04, LLRQ_LIBM_SCALBNL_SCALBNL_05,
 *     LLRQ_LIBM_SCALBNL_SCALBNL_06, LLRQ_LIBM_SCALBNL_SCALBNL_07}
 * - @hlrid{HLRQ_LIBM_SCALBNL_SCALBNL_02}: If @p x is +0 or -0, @p scalbnl()
 *   shall return @p x.
 *   @traced_from{SRQ_LIBM_EXP_013}
 *   @traces_to{LLRQ_LIBM_SCALBNL_SCALBNL_01, LLRQ_LIBM_SCALBNL_SCALBNL_02,
 *     LLRQ_LIBM_SCALBNL_SCALBNL_03, LLRQ_LIBM_SCALBNL_SCALBNL_04,
 *     LLRQ_LIBM_SCALBNL_SCALBNL_05, LLRQ_LIBM_SCALBNL_SCALBNL_06,
 *     LLRQ_LIBM_SCALBNL_SCALBNL_07}
 * - @hlrid{HLRQ_LIBM_SCALBNL_SCALBNL_03}: If @p x is an infinity, @p scalbnl()
 *   shall return @p x.
 *   @traced_from{SRQ_LIBM_EXP_013}
 *   @traces_to{LLRQ_LIBM_SCALBNL_SCALBNL_01, LLRQ_LIBM_SCALBNL_SCALBNL_02,
 *     LLRQ_LIBM_SCALBNL_SCALBNL_03, LLRQ_LIBM_SCALBNL_SCALBNL_04,
 *     LLRQ_LIBM_SCALBNL_SCALBNL_05, LLRQ_LIBM_SCALBNL_SCALBNL_06,
 *     LLRQ_LIBM_SCALBNL_SCALBNL_07}
 * - @hlrid{HLRQ_LIBM_SCALBNL_SCALBNL_04}: If @p x is a NaN, @p scalbnl() shall
 *   return a NaN.
 *   @traced_from{SRQ_LIBM_EXP_013}
 *   @traces_to{LLRQ_LIBM_SCALBNL_SCALBNL_01, LLRQ_LIBM_SCALBNL_SCALBNL_02,
 *     LLRQ_LIBM_SCALBNL_SCALBNL_03, LLRQ_LIBM_SCALBNL_SCALBNL_04,
 *     LLRQ_LIBM_SCALBNL_SCALBNL_05, LLRQ_LIBM_SCALBNL_SCALBNL_06,
 *     LLRQ_LIBM_SCALBNL_SCALBNL_07}
 * - @hlrid{HLRQ_LIBM_SCALBNL_SCALBNL_05}: If @p x is finite and not zero and
 *   the magnitude of @p x multiplied by 2 raised to the power @p n is greater
 *   than the largest finite long double, @p scalbnl() shall return
 *   @p{HUGE_VALL} with the sign of @p x and raise @p{FE_OVERFLOW}, when the
 *   rounding direction is to nearest.
 *   @traced_from{SRQ_LIBM_EXP_013}
 *   @traces_to{LLRQ_LIBM_SCALBNL_SCALBNL_01, LLRQ_LIBM_SCALBNL_SCALBNL_02,
 *     LLRQ_LIBM_SCALBNL_SCALBNL_03, LLRQ_LIBM_SCALBNL_SCALBNL_07}
 *
 * @llr
 * - @llrid{LLRQ_LIBM_SCALBNL_SCALBNL_01}: If @p n is greater than 16383,
 *   @p scalbnl() shall multiply @p x by 2 raised to the power 16383 and
 *   subtract 16383 from @p n.
 *   @traced_from{HLRQ_LIBM_SCALBNL_SCALBNL_01, HLRQ_LIBM_SCALBNL_SCALBNL_02,
 *     HLRQ_LIBM_SCALBNL_SCALBNL_03, HLRQ_LIBM_SCALBNL_SCALBNL_04,
 *     HLRQ_LIBM_SCALBNL_SCALBNL_05}
 * - @llrid{LLRQ_LIBM_SCALBNL_SCALBNL_02}: If and only if @p n is greater than
 *   16383 and is still greater than 16383 after that, @p scalbnl() shall
 *   multiply @p x by 2 raised to the power 16383 and subtract 16383 from @p n a
 *   second time.
 *   @traced_from{HLRQ_LIBM_SCALBNL_SCALBNL_01, HLRQ_LIBM_SCALBNL_SCALBNL_02,
 *     HLRQ_LIBM_SCALBNL_SCALBNL_03, HLRQ_LIBM_SCALBNL_SCALBNL_04,
 *     HLRQ_LIBM_SCALBNL_SCALBNL_05}
 * - @llrid{LLRQ_LIBM_SCALBNL_SCALBNL_03}: If and only if @p n is greater than
 *   16383 and is still greater than 16383 after the second subtraction,
 *   @p scalbnl() shall set @p n to 16383.
 *   @traced_from{HLRQ_LIBM_SCALBNL_SCALBNL_02, HLRQ_LIBM_SCALBNL_SCALBNL_03,
 *     HLRQ_LIBM_SCALBNL_SCALBNL_04, HLRQ_LIBM_SCALBNL_SCALBNL_05}
 * - @llrid{LLRQ_LIBM_SCALBNL_SCALBNL_04}: If @p n is less than -16382,
 *   @p scalbnl() shall multiply @p x by 2 raised to the power -16382 times 2
 *   raised to the power 113 and add 16382 - 113 to @p n.
 *   @traced_from{HLRQ_LIBM_SCALBNL_SCALBNL_01, HLRQ_LIBM_SCALBNL_SCALBNL_02,
 *     HLRQ_LIBM_SCALBNL_SCALBNL_03, HLRQ_LIBM_SCALBNL_SCALBNL_04}
 * - @llrid{LLRQ_LIBM_SCALBNL_SCALBNL_05}: If and only if @p n is less than
 *   -16382 and is still less than -16382 after that, @p scalbnl() shall
 *   multiply @p x by the same power of 2 and add 16382 - 113 to @p n a second
 *   time.
 *   @traced_from{HLRQ_LIBM_SCALBNL_SCALBNL_01, HLRQ_LIBM_SCALBNL_SCALBNL_02,
 *     HLRQ_LIBM_SCALBNL_SCALBNL_03, HLRQ_LIBM_SCALBNL_SCALBNL_04}
 * - @llrid{LLRQ_LIBM_SCALBNL_SCALBNL_06}: If and only if @p n is less than
 *   -16382 and is still less than -16382 after the second addition,
 *   @p scalbnl() shall set @p n to -16382.
 *   @traced_from{HLRQ_LIBM_SCALBNL_SCALBNL_01, HLRQ_LIBM_SCALBNL_SCALBNL_02,
 *     HLRQ_LIBM_SCALBNL_SCALBNL_03, HLRQ_LIBM_SCALBNL_SCALBNL_04}
 * - @llrid{LLRQ_LIBM_SCALBNL_SCALBNL_07}: @p scalbnl() shall set @p{u.e} to 1.0
 *   and its sign and exponent bits, @p{u.xbits.expsign}, to @p{0x3fff + n} (2
 *   raised to the power @p n), and return @p x multiplied by @p{u.e}.
 *   @traced_from{HLRQ_LIBM_SCALBNL_SCALBNL_01, HLRQ_LIBM_SCALBNL_SCALBNL_02,
 *     HLRQ_LIBM_SCALBNL_SCALBNL_03, HLRQ_LIBM_SCALBNL_SCALBNL_04,
 *     HLRQ_LIBM_SCALBNL_SCALBNL_05}
 *
 * @design
 * 1. If @p n is greater than @p 16383: @llrref{LLRQ_LIBM_SCALBNL_SCALBNL_01},
 *    @llrref{LLRQ_LIBM_SCALBNL_SCALBNL_02},
 *    @llrref{LLRQ_LIBM_SCALBNL_SCALBNL_03}
 *    1. Multiply @p x by @p{0x1p16383L}. @llrref{LLRQ_LIBM_SCALBNL_SCALBNL_01}
 *    2. Subtract @p 16383 from @p n. @llrref{LLRQ_LIBM_SCALBNL_SCALBNL_01}
 *    3. If @p n is greater than @p 16383:
 *       @llrref{LLRQ_LIBM_SCALBNL_SCALBNL_02},
 *       @llrref{LLRQ_LIBM_SCALBNL_SCALBNL_03}
 *       1. Multiply @p x by @p{0x1p16383L}.
 *          @llrref{LLRQ_LIBM_SCALBNL_SCALBNL_02}
 *       2. Subtract @p 16383 from @p n. @llrref{LLRQ_LIBM_SCALBNL_SCALBNL_02}
 *       3. If @p n is greater than @p 16383:
 *          @llrref{LLRQ_LIBM_SCALBNL_SCALBNL_03}
 *          1. Set @p n to @p 16383.
 * 2. Otherwise, if @p n is less than @p{-16382}:
 *    @llrref{LLRQ_LIBM_SCALBNL_SCALBNL_04},
 *    @llrref{LLRQ_LIBM_SCALBNL_SCALBNL_05},
 *    @llrref{LLRQ_LIBM_SCALBNL_SCALBNL_06}
 *    1. Multiply @p x by @p{0x1p-16382L * 0x1p113L}.
 *       @llrref{LLRQ_LIBM_SCALBNL_SCALBNL_04}
 *    2. Add @p{16382 - 113} to @p n. @llrref{LLRQ_LIBM_SCALBNL_SCALBNL_04}
 *    3. If @p n is less than @p{-16382}: @llrref{LLRQ_LIBM_SCALBNL_SCALBNL_05},
 *       @llrref{LLRQ_LIBM_SCALBNL_SCALBNL_06}
 *       1. Multiply @p x by @p{0x1p-16382L * 0x1p113L}.
 *          @llrref{LLRQ_LIBM_SCALBNL_SCALBNL_05}
 *       2. Add @p{16382 - 113} to @p n. @llrref{LLRQ_LIBM_SCALBNL_SCALBNL_05}
 *       3. If @p n is less than @p{-16382}:
 *          @llrref{LLRQ_LIBM_SCALBNL_SCALBNL_06}
 *          1. Set @p n to @p{-16382}.
 * 3. Set @p{u.e} to @p{1.0}. @llrref{LLRQ_LIBM_SCALBNL_SCALBNL_07}
 * 4. Set @p{u.xbits.expsign} to @p{0x3fff + n}.
 *    @llrref{LLRQ_LIBM_SCALBNL_SCALBNL_07}
 * 5. Return @p{x * u.e}. @llrref{LLRQ_LIBM_SCALBNL_SCALBNL_07}
 *
 * @calls
 * None.
 */
long double scalbnl(long double x, int n)
{
	ieee_l2bits_t u;

	if (n > 16383) {
		x *= 0x1p16383L;
		n -= 16383;
		if (n > 16383) {
			x *= 0x1p16383L;
			n -= 16383;
			if (n > 16383) {
				n = 16383;
			}
		}
	} else if (n < -16382) {
		x *= 0x1p-16382L * 0x1p113L;
		n += 16382 - 113;
		if (n < -16382) {
			x *= 0x1p-16382L * 0x1p113L;
			n += 16382 - 113;
			if (n < -16382) {
				n = -16382;
			}
		}
	}
	u.e = 1.0;
	u.xbits.expsign = 0x3fff + n;
	return x * u.e;
}
