/*-
 * SPDX-License-Identifier: BSD-2-Clause
 *
 * Copyright (c) 2004-2005 David Schultz <das@FreeBSD.ORG>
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
 * lib/msun/src/s_frexpl.c (main, 2813ca7d2514) to libpok's mathematical
 * library, as frexpl.c: the union is the typedef ieee_l2bits_t of
 * libpok/libm/fpmath.h; the check of the format (#error) is left out; 0 is
 * stored at ex for an infinity or a NaN, as frexp() stores it, instead of
 * nothing; the alias of the binary128 name (__weak_reference), which libpok
 * doesn't have, is left out; the file and the function have Doxygen headers,
 * with their requirements.
 *
 * Modified by Kirill Brazhnikov, 2026-12-27: the comments use the present names
 * of the libraries.
 */

/**
 * @file
 * frexpl() of libm (FreeBSD msun).
 */

#include <float.h>
#include <math.h>

#include "fpmath.h"

/**
 * @funcname frexpl
 *
 * @description
 * Splits x into a fraction of magnitude in [0.5, 1) and a power of 2 (C
 * standard): it stores the exponent of x plus 1 and gives x the exponent of
 * 0.5, after scaling a subnormal x into the normal range.
 *
 * @params
 * @table
 * @row{x, long double, [in] The argument.}
 * @row{ex, int *, [out] Where the power of 2 is stored.}
 * @endtable
 *
 * @return The fraction, or x for 0, an infinity or a NaN.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{u, ieee_l2bits_t, @p x and its fields, then the fraction}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBM_FREXPL_FREXPL_01}: If @p x is finite and not zero,
 *   @p frexpl() shall return the long double of magnitude in [0.5, 1) and with
 *   the sign of @p x that, multiplied by 2 raised to the power of an integer,
 *   is @p x, and store that integer at @p ex.
 *   @traced_from{SRQ_LIBM_EXP_004}
 *   @traces_to{LLRQ_LIBM_FREXPL_FREXPL_02, LLRQ_LIBM_FREXPL_FREXPL_04}
 * - @hlrid{HLRQ_LIBM_FREXPL_FREXPL_02}: If @p x is +0 or -0, @p frexpl() shall
 *   return @p x and store 0 at @p ex.
 *   @traced_from{SRQ_LIBM_EXP_004}
 *   @traces_to{LLRQ_LIBM_FREXPL_FREXPL_01}
 * - @hlrid{HLRQ_LIBM_FREXPL_FREXPL_03}: If @p x is an infinity, @p frexpl()
 *   shall return @p x and store 0 at @p ex.
 *   @traced_from{SRQ_LIBM_EXP_004}
 *   @traces_to{LLRQ_LIBM_FREXPL_FREXPL_03}
 * - @hlrid{HLRQ_LIBM_FREXPL_FREXPL_04}: If @p x is a NaN, @p frexpl() shall
 *   return a NaN and store 0 at @p ex.
 *   @traced_from{SRQ_LIBM_EXP_004}
 *   @traces_to{LLRQ_LIBM_FREXPL_FREXPL_03}
 *
 * @llr
 * - @llrid{LLRQ_LIBM_FREXPL_FREXPL_01}: If the exponent field of @p x,
 *   @p{u.bits.exp}, is 0 and @p{(u.bits.manl | u.bits.manh)} is 0 (@p x is +0
 *   or -0), @p frexpl() shall store 0 at @p ex and return @p x.
 *   @traced_from{HLRQ_LIBM_FREXPL_FREXPL_02}
 * - @llrid{LLRQ_LIBM_FREXPL_FREXPL_02}: If @p{u.bits.exp} is 0 and
 *   @p{(u.bits.manl | u.bits.manh)} is not 0 (@p x is subnormal), @p frexpl()
 *   shall multiply @p{u.e} by 2 raised to the power 514, store the new
 *   @p{u.bits.exp} minus @p{0x4200} at @p ex, set @p{u.bits.exp} to @p{0x3ffe}
 *   and return @p{u.e}.
 *   @traced_from{HLRQ_LIBM_FREXPL_FREXPL_01}
 * - @llrid{LLRQ_LIBM_FREXPL_FREXPL_03}: If @p{u.bits.exp} is @p{0x7fff} (@p x
 *   is an infinity or a NaN), @p frexpl() shall store 0 at @p ex and return
 *   @p x.
 *   @traced_from{HLRQ_LIBM_FREXPL_FREXPL_03, HLRQ_LIBM_FREXPL_FREXPL_04}
 * - @llrid{LLRQ_LIBM_FREXPL_FREXPL_04}: If @p{u.bits.exp} is neither 0 nor
 *   @p{0x7fff} (@p x is normal), @p frexpl() shall store @p{u.bits.exp} minus
 *   @p{0x3ffe} at @p ex, set @p{u.bits.exp} to @p{0x3ffe} and return @p{u.e}.
 *   @traced_from{HLRQ_LIBM_FREXPL_FREXPL_01}
 *
 * @design
 * 1. Set @p{u.e} to @p x. @llrref{LLRQ_LIBM_FREXPL_FREXPL_01},
 *    @llrref{LLRQ_LIBM_FREXPL_FREXPL_02}, @llrref{LLRQ_LIBM_FREXPL_FREXPL_03},
 *    @llrref{LLRQ_LIBM_FREXPL_FREXPL_04}
 * 2. Depending on @p{u.bits.exp}: @llrref{LLRQ_LIBM_FREXPL_FREXPL_01},
 *    @llrref{LLRQ_LIBM_FREXPL_FREXPL_02}, @llrref{LLRQ_LIBM_FREXPL_FREXPL_03},
 *    @llrref{LLRQ_LIBM_FREXPL_FREXPL_04}
 *    1. Case @p 0: @llrref{LLRQ_LIBM_FREXPL_FREXPL_01},
 *       @llrref{LLRQ_LIBM_FREXPL_FREXPL_02}
 *       1. If @p{(u.bits.manl | u.bits.manh)} is equal to @p 0:
 *          @llrref{LLRQ_LIBM_FREXPL_FREXPL_01}
 *          1. Set @p{*ex} to @p 0.
 *       2. Otherwise: @llrref{LLRQ_LIBM_FREXPL_FREXPL_02}
 *          1. Multiply @p{u.e} by @p{0x1.0p514}.
 *          2. Set @p{*ex} to @p{u.bits.exp - 0x4200}.
 *          3. Set @p{u.bits.exp} to @p{0x3ffe}.
 *       3. Leave the switch.
 *    2. Case @p{0x7fff}: @llrref{LLRQ_LIBM_FREXPL_FREXPL_03}
 *       1. Set @p{*ex} to @p 0.
 *       2. Leave the switch.
 *    3. Otherwise (default): @llrref{LLRQ_LIBM_FREXPL_FREXPL_04}
 *       1. Set @p{*ex} to @p{u.bits.exp - 0x3ffe}.
 *       2. Set @p{u.bits.exp} to @p{0x3ffe}.
 *       3. Leave the switch.
 * 3. Return @p{u.e}. @llrref{LLRQ_LIBM_FREXPL_FREXPL_01},
 *    @llrref{LLRQ_LIBM_FREXPL_FREXPL_02}, @llrref{LLRQ_LIBM_FREXPL_FREXPL_03},
 *    @llrref{LLRQ_LIBM_FREXPL_FREXPL_04}
 *
 * @calls
 * None.
 */
long double
frexpl(long double x, int *ex)
{
	ieee_l2bits_t u;

	u.e = x;
	switch (u.bits.exp) {
	case 0:		/* 0 or subnormal */
		if ((u.bits.manl | u.bits.manh) == 0) {
			*ex = 0;
		} else {
			u.e *= 0x1.0p514;
			*ex = u.bits.exp - 0x4200;
			u.bits.exp = 0x3ffe;
		}
		break;
	case 0x7fff:	/* infinity or NaN; value of *ex is unspecified */
		*ex = 0;
		break;
	default:	/* normal */
		*ex = u.bits.exp - 0x3ffe;
		u.bits.exp = 0x3ffe;
		break;
	}
	return (u.e);
}
