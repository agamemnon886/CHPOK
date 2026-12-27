/*-
 * SPDX-License-Identifier: BSD-2-Clause
 *
 * Copyright (c) 2008 David Schultz <das@FreeBSD.ORG>
 * Copyright (C) 2026 Kirill Brazhnikov <agamemnon886@gmail.com>
 * All rights reserved.
 *
 * Redistribution and use in source and binary forms, with or without
 * modification, are permitted provided that the following conditions
 * are met:
 * 1. Redistributions of source code must retain the above copyright
 *    notice, this list of conditions and the following disclaimer.
 * 2. Redistributions in binary form must reproduce the above copyright
 *    notice, this list of conditions and the following disclaimer in the
 *    documentation and/or other materials provided with the distribution.
 *
 * THIS SOFTWARE IS PROVIDED BY THE AUTHOR AND CONTRIBUTORS ``AS IS'' AND
 * ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE
 * IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE
 * ARE DISCLAIMED.  IN NO EVENT SHALL THE AUTHOR OR CONTRIBUTORS BE LIABLE
 * FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR CONSEQUENTIAL
 * DAMAGES (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS
 * OR SERVICES; LOSS OF USE, DATA, OR PROFITS; OR BUSINESS INTERRUPTION)
 * HOWEVER CAUSED AND ON ANY THEORY OF LIABILITY, WHETHER IN CONTRACT, STRICT
 * LIABILITY, OR TORT (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY
 * OUT OF THE USE OF THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF
 * SUCH DAMAGE.
 *
 * Modified by Kirill Brazhnikov, 2026-12-19: ported from FreeBSD
 * lib/msun/src/s_rintl.c (main, 2813ca7d2514) to libpok's mathematical library,
 * as rintl.c: the union is the typedef ieee_l2bits_t of libpok/libm/fpmath.h;
 * the check of the format (#error) is left out, as are the macro BIAS, which is
 * LDBL_EXP_BIAS of libpok/libm/math_private.h, and the values of the table
 * shift for each format, which are LDBL_RINT_SHIFT of the
 * libpok/libm/<arch>/_fpmath.h of each architecture; the alias of the binary128
 * name (__weak_reference), which libpok doesn't have, is left out; the file and
 * the function have Doxygen headers, with their requirements.
 *
 * Modified by Kirill Brazhnikov, 2026-12-24: the bodies of if, else and loops
 * are in braces.
 *
 * Modified by Kirill Brazhnikov, 2026-12-27: the comments use the present names
 * of the libraries.
 */

/**
 * @file
 * rintl() of libm (FreeBSD msun).
 */

#include <float.h>
#include <math.h>

#include "fpmath.h"
#include "math_private.h"

static const float
shift[2] = {
	LDBL_RINT_SHIFT, -LDBL_RINT_SHIFT
};
static const float zero[2] = { 0.0, -0.0 };

/**
 * @funcname rintl
 *
 * @description
 * Computes x rounded to an integral value in the current rounding direction,
 * raising the inexact exception if the result differs from x (C standard): it
 * adds 2 raised to the power @p{LDBL_MANT_DIG - 1}, with the sign of x, to x
 * and subtracts it again, which rounds x in the current direction, and gives
 * the zero the sign of x.
 *
 * @params
 * @table
 * @row{x, long double, [in] The argument.}
 * @endtable
 *
 * @return x rounded to an integral value in the current rounding direction.
 *
 * @globals
 * @table
 * @row{shift, const float[2], @p{LDBL_RINT_SHIFT} and its opposite, chosen by
 *   the sign of x}
 * @row{zero, const float[2], 0 and -0, chosen by the sign of x}
 * @endtable
 *
 * @locals
 * @table
 * @row{u, ieee_l2bits_t, @p x and its fields}
 * @row{expsign, uint32_t, The sign and exponent bits of x}
 * @row{ex, int, The exponent bits of x}
 * @row{sign, int, The sign bit of x}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBM_RINTL_RINTL_01}: If @p x is finite and not an integral
 *   value, @p rintl() shall return the integral value nearest to @p x in the
 *   current rounding direction, with the sign of @p x, and raise
 *   @p{FE_INEXACT}.
 *   @traced_from{SRQ_LIBM_NEAR_004}
 *   @traces_to{LLRQ_LIBM_RINTL_RINTL_03, LLRQ_LIBM_RINTL_RINTL_04,
 *     LLRQ_LIBM_RINTL_RINTL_05}
 * - @hlrid{HLRQ_LIBM_RINTL_RINTL_02}: If @p x is an integral value, +0, -0 or
 *   an infinity, @p rintl() shall return @p x.
 *   @traced_from{SRQ_LIBM_NEAR_004}
 *   @traces_to{LLRQ_LIBM_RINTL_RINTL_01, LLRQ_LIBM_RINTL_RINTL_02,
 *     LLRQ_LIBM_RINTL_RINTL_03, LLRQ_LIBM_RINTL_RINTL_04,
 *     LLRQ_LIBM_RINTL_RINTL_05}
 * - @hlrid{HLRQ_LIBM_RINTL_RINTL_03}: If @p x is a quiet NaN, @p rintl() shall
 *   return a NaN.
 *   @traced_from{SRQ_LIBM_NEAR_004}
 *   @traces_to{LLRQ_LIBM_RINTL_RINTL_01}
 * - @hlrid{HLRQ_LIBM_RINTL_RINTL_04}: If @p x is a signaling NaN, @p rintl()
 *   shall return a NaN and raise @p{FE_INVALID}.
 *   @traced_from{SRQ_LIBM_NEAR_004}
 *   @traces_to{LLRQ_LIBM_RINTL_RINTL_01}
 *
 * @llr
 * - @llrid{LLRQ_LIBM_RINTL_RINTL_01}: If @p ex, the exponent bits of @p x
 *   (@p{u.xbits.expsign & 0x7fff}), is equal to @p{LDBL_EXP_BIAS +
 *   LDBL_MAX_EXP} (@p x is an infinity or a NaN), @p rintl() shall return
 *   @p{x + x}.
 *   @traced_from{HLRQ_LIBM_RINTL_RINTL_02, HLRQ_LIBM_RINTL_RINTL_03,
 *     HLRQ_LIBM_RINTL_RINTL_04}
 * - @llrid{LLRQ_LIBM_RINTL_RINTL_02}: If @p ex is at least @p{LDBL_EXP_BIAS +
 *   LDBL_MANT_DIG - 1} and not @p{LDBL_EXP_BIAS + LDBL_MAX_EXP} (@p x is an
 *   integral value), @p rintl() shall return @p x.
 *   @traced_from{HLRQ_LIBM_RINTL_RINTL_02}
 * - @llrid{LLRQ_LIBM_RINTL_RINTL_03}: If @p ex is less than @p{LDBL_EXP_BIAS +
 *   LDBL_MANT_DIG - 1}, @p rintl() shall add @p{shift[sign]}
 *   (@p{LDBL_RINT_SHIFT} with the sign of @p x, @p sign being the sign bit
 *   @p{u.xbits.expsign >> 15}) to @p x and then subtract it from @p x.
 *   @traced_from{HLRQ_LIBM_RINTL_RINTL_01, HLRQ_LIBM_RINTL_RINTL_02}
 * - @llrid{LLRQ_LIBM_RINTL_RINTL_04}: If @p ex is less than @p{LDBL_EXP_BIAS}
 *   (the magnitude of @p x is less than 1) and @p x so computed is 0,
 *   @p rintl() shall return @p{zero[sign]}, the zero with the sign of the
 *   argument.
 *   @traced_from{HLRQ_LIBM_RINTL_RINTL_01, HLRQ_LIBM_RINTL_RINTL_02}
 * - @llrid{LLRQ_LIBM_RINTL_RINTL_05}: If @p ex is less than @p{LDBL_EXP_BIAS +
 *   LDBL_MANT_DIG - 1}, and @p ex is at least @p{LDBL_EXP_BIAS} or @p x so
 *   computed is not 0, @p rintl() shall return @p x so computed.
 *   @traced_from{HLRQ_LIBM_RINTL_RINTL_01, HLRQ_LIBM_RINTL_RINTL_02}
 *
 * @design
 * 1. Set @p{u.e} to @p x. @llrref{LLRQ_LIBM_RINTL_RINTL_01},
 *    @llrref{LLRQ_LIBM_RINTL_RINTL_02}, @llrref{LLRQ_LIBM_RINTL_RINTL_03},
 *    @llrref{LLRQ_LIBM_RINTL_RINTL_04}, @llrref{LLRQ_LIBM_RINTL_RINTL_05}
 * 2. Set @p expsign to @p{u.xbits.expsign}. @llrref{LLRQ_LIBM_RINTL_RINTL_01},
 *    @llrref{LLRQ_LIBM_RINTL_RINTL_02}, @llrref{LLRQ_LIBM_RINTL_RINTL_03},
 *    @llrref{LLRQ_LIBM_RINTL_RINTL_04}, @llrref{LLRQ_LIBM_RINTL_RINTL_05}
 * 3. Set @p ex to @p{expsign & 0x7fff}. @llrref{LLRQ_LIBM_RINTL_RINTL_01},
 *    @llrref{LLRQ_LIBM_RINTL_RINTL_02}, @llrref{LLRQ_LIBM_RINTL_RINTL_03},
 *    @llrref{LLRQ_LIBM_RINTL_RINTL_04}, @llrref{LLRQ_LIBM_RINTL_RINTL_05}
 * 4. If @p ex is greater than or equal to @p{LDBL_EXP_BIAS + LDBL_MANT_DIG -
 *    1}: @llrref{LLRQ_LIBM_RINTL_RINTL_01}, @llrref{LLRQ_LIBM_RINTL_RINTL_02}
 *    1. If @p ex is equal to @p{LDBL_EXP_BIAS + LDBL_MAX_EXP}:
 *       @llrref{LLRQ_LIBM_RINTL_RINTL_01}
 *       1. Return @p{x + x}.
 *    2. Return @p x. @llrref{LLRQ_LIBM_RINTL_RINTL_02}
 * 5. Set @p sign to @p{expsign >> 15}. @llrref{LLRQ_LIBM_RINTL_RINTL_03},
 *    @llrref{LLRQ_LIBM_RINTL_RINTL_04}, @llrref{LLRQ_LIBM_RINTL_RINTL_05}
 * 6. Add @p{shift[sign]} to @p x. @llrref{LLRQ_LIBM_RINTL_RINTL_03}
 * 7. Subtract @p{shift[sign]} from @p x. @llrref{LLRQ_LIBM_RINTL_RINTL_03}
 * 8. If @p ex is less than @p{LDBL_EXP_BIAS} and @p x is equal to @p{0.0L}:
 *    @llrref{LLRQ_LIBM_RINTL_RINTL_04}
 *    1. Return @p{zero[sign]}.
 * 9. Return @p x. @llrref{LLRQ_LIBM_RINTL_RINTL_05}
 *
 * @calls
 * None.
 */
long double
rintl(long double x)
{
	ieee_l2bits_t u;
	uint32_t expsign;
	int ex, sign;

	u.e = x;
	expsign = u.xbits.expsign;
	ex = expsign & 0x7fff;

	if (ex >= LDBL_EXP_BIAS + LDBL_MANT_DIG - 1) {
		if (ex == LDBL_EXP_BIAS + LDBL_MAX_EXP) {
			return (x + x);	/* Inf, NaN, or unsupported format */
		}
		return (x);		/* finite and already an integer */
	}
	sign = expsign >> 15;

	/*
	 * The following code assumes that intermediate results are
	 * evaluated in long double precision. If they are evaluated in
	 * greater precision, double rounding may occur, and if they are
	 * evaluated in less precision (as on i386), results will be
	 * wildly incorrect.
	 */
	x += shift[sign];
	x -= shift[sign];

	/*
	 * If the result is +-0, then it must have the same sign as x, but
	 * the above calculation doesn't always give this.  Fix up the sign.
	 */
	if (ex < LDBL_EXP_BIAS && x == 0.0L) {
		return (zero[sign]);
	}

	return (x);
}
