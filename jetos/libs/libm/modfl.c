/*-
 * SPDX-License-Identifier: BSD-2-Clause
 *
 * Copyright (c) 2007 David Schultz <das@FreeBSD.ORG>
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
 * Derived from s_modf.c, which has the following Copyright:
 * ====================================================
 * Copyright (C) 1993 by Sun Microsystems, Inc. All rights reserved.
 *
 * Developed at SunPro, a Sun Microsystems, Inc. business.
 * Permission to use, copy, modify, and distribute this
 * software is freely granted, provided that this notice
 * is preserved.
 * ====================================================
 *
 * Modified by Kirill Brazhnikov, 2026-12-19: ported from FreeBSD
 * lib/msun/src/s_modfl.c (main, 2813ca7d2514) to libpok's mathematical library,
 * as modfl.c: the union is the typedef ieee_l2bits_t of libpok/libm/fpmath.h;
 * <stdint.h> replaces <sys/types.h>; the macros of the file are MODFL_GETFRAC()
 * and MODFL_HIBITS of libpok/libm/math_private.h and MODFL_MASK, whose value
 * depends on the format, of the libpok/libm/<arch>/_fpmath.h of each
 * architecture; the fractional bits of manh are cleared with a mask instead of
 * two shifts, which shifted the 48-bit field of arm64 by its width for an x in
 * [1, 2) (undefined behaviour); the alias of the binary128 name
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
 * modfl() of libm (FreeBSD msun, derived from fdlibm of Sun
 * Microsystems).
 */

#include <float.h>
#include <math.h>
#include <stdint.h>

#include "fpmath.h"
#include "math_private.h"

static const long double zero[] = { 0.0L, -0.0L };

/**
 * @funcname modfl
 *
 * @description
 * Splits x into its integral and fractional parts, each with the sign of x (C
 * standard): it clears the fractional bits of the significand of x to get the
 * integral part, stores that part and returns the difference.
 *
 * @params
 * @table
 * @row{x, long double, [in] The argument.}
 * @row{iptr, long double *, [out] Where the integral part is stored.}
 * @endtable
 *
 * @return The fractional part of x.
 *
 * @globals
 * @table
 * @row{zero, const long double[2], 0 and -0, chosen by the sign of x}
 * @endtable
 *
 * @locals
 * @table
 * @row{ux, ieee_l2bits_t, @p x and its fields, then the integral part}
 * @row{e, int, The unbiased exponent of x}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBM_MODFL_MODFL_01}: If @p x is finite, @p modfl() shall
 *   return the fractional part of @p x and store its integral part at @p iptr,
 *   both with the sign of @p x.
 *   @traced_from{SRQ_LIBM_EXP_012}
 *   @traces_to{LLRQ_LIBM_MODFL_MODFL_01, LLRQ_LIBM_MODFL_MODFL_02,
 *     LLRQ_LIBM_MODFL_MODFL_03, LLRQ_LIBM_MODFL_MODFL_04,
 *     LLRQ_LIBM_MODFL_MODFL_06, LLRQ_LIBM_MODFL_MODFL_07,
 *     LLRQ_LIBM_MODFL_MODFL_08}
 * - @hlrid{HLRQ_LIBM_MODFL_MODFL_02}: If @p x is an infinity, @p modfl() shall
 *   return 0 with the sign of @p x and store @p x at @p iptr.
 *   @traced_from{SRQ_LIBM_EXP_012}
 *   @traces_to{LLRQ_LIBM_MODFL_MODFL_04, LLRQ_LIBM_MODFL_MODFL_06}
 * - @hlrid{HLRQ_LIBM_MODFL_MODFL_03}: If @p x is a NaN, @p modfl() shall return
 *   a NaN and store a NaN at @p iptr.
 *   @traced_from{SRQ_LIBM_EXP_012}
 *   @traces_to{LLRQ_LIBM_MODFL_MODFL_04, LLRQ_LIBM_MODFL_MODFL_05}
 *
 * @llr
 * - @llrid{LLRQ_LIBM_MODFL_MODFL_01}: If @p e, the unbiased exponent of @p x
 *   (@p{ux.bits.exp - LDBL_MAX_EXP + 1}), is less than 0, @p modfl() shall
 *   store @p{zero[ux.bits.sign]}, the zero with the sign of @p x, at @p iptr
 *   and return @p x.
 *   @traced_from{HLRQ_LIBM_MODFL_MODFL_01}
 * - @llrid{LLRQ_LIBM_MODFL_MODFL_02}: If @p e is at least 0 and less than
 *   @p{MODFL_HIBITS} and @p{MODFL_GETFRAC(ux.bits.manh, MODFL_HIBITS - 1 - e) |
 *   ux.bits.manl}, the fractional bits of @p x, is 0, @p modfl() shall store
 *   @p x at @p iptr and return @p{zero[ux.bits.sign]}.
 *   @traced_from{HLRQ_LIBM_MODFL_MODFL_01}
 * - @llrid{LLRQ_LIBM_MODFL_MODFL_03}: If @p e is at least 0 and less than
 *   @p{MODFL_HIBITS} and @p{MODFL_GETFRAC(ux.bits.manh, MODFL_HIBITS - 1 - e) |
 *   ux.bits.manl}, the fractional bits of @p x, is not 0, @p modfl() shall
 *   clear the last @p{MODFL_HIBITS - 1 - e} bits of @p{ux.bits.manh} and set
 *   @p{ux.bits.manl} to 0, store @p{ux.e} at @p iptr and return @p{x - ux.e}.
 *   @traced_from{HLRQ_LIBM_MODFL_MODFL_01}
 * - @llrid{LLRQ_LIBM_MODFL_MODFL_04}: If @p e is at least @p{LDBL_MANT_DIG -
 *   1}, @p modfl() shall store @p x at @p iptr.
 *   @traced_from{HLRQ_LIBM_MODFL_MODFL_01, HLRQ_LIBM_MODFL_MODFL_02,
 *     HLRQ_LIBM_MODFL_MODFL_03}
 * - @llrid{LLRQ_LIBM_MODFL_MODFL_05}: If @p e is at least @p{LDBL_MANT_DIG - 1}
 *   and @p x is not equal to itself (a NaN), @p modfl() shall return @p x.
 *   @traced_from{HLRQ_LIBM_MODFL_MODFL_03}
 * - @llrid{LLRQ_LIBM_MODFL_MODFL_06}: If @p e is at least @p{LDBL_MANT_DIG - 1}
 *   and @p x is equal to itself, @p modfl() shall return
 *   @p{zero[ux.bits.sign]}.
 *   @traced_from{HLRQ_LIBM_MODFL_MODFL_01, HLRQ_LIBM_MODFL_MODFL_02}
 * - @llrid{LLRQ_LIBM_MODFL_MODFL_07}: If @p e is at least @p{MODFL_HIBITS} and
 *   less than @p{LDBL_MANT_DIG - 1} and @p{MODFL_GETFRAC(ux.bits.manl,
 *   LDBL_MANT_DIG - 1 - e)}, the fractional bits of @p x, is 0, @p modfl()
 *   shall store @p x at @p iptr and return @p{zero[ux.bits.sign]}.
 *   @traced_from{HLRQ_LIBM_MODFL_MODFL_01}
 * - @llrid{LLRQ_LIBM_MODFL_MODFL_08}: If @p e is at least @p{MODFL_HIBITS} and
 *   less than @p{LDBL_MANT_DIG - 1} and @p{MODFL_GETFRAC(ux.bits.manl,
 *   LDBL_MANT_DIG - 1 - e)}, the fractional bits of @p x, is not 0, @p modfl()
 *   shall clear the last @p{LDBL_MANT_DIG - 1 - e} bits of @p{ux.bits.manl},
 *   store @p{ux.e} at @p iptr and return @p{x - ux.e}.
 *   @traced_from{HLRQ_LIBM_MODFL_MODFL_01}
 *
 * @design
 * 1. Set @p{ux.e} to @p x. @llrref{LLRQ_LIBM_MODFL_MODFL_01},
 *    @llrref{LLRQ_LIBM_MODFL_MODFL_02}, @llrref{LLRQ_LIBM_MODFL_MODFL_03},
 *    @llrref{LLRQ_LIBM_MODFL_MODFL_04}, @llrref{LLRQ_LIBM_MODFL_MODFL_05},
 *    @llrref{LLRQ_LIBM_MODFL_MODFL_06}, @llrref{LLRQ_LIBM_MODFL_MODFL_07},
 *    @llrref{LLRQ_LIBM_MODFL_MODFL_08}
 * 2. Set @p e to @p{ux.bits.exp - LDBL_MAX_EXP + 1}.
 *    @llrref{LLRQ_LIBM_MODFL_MODFL_01}, @llrref{LLRQ_LIBM_MODFL_MODFL_02},
 *    @llrref{LLRQ_LIBM_MODFL_MODFL_03}, @llrref{LLRQ_LIBM_MODFL_MODFL_04},
 *    @llrref{LLRQ_LIBM_MODFL_MODFL_05}, @llrref{LLRQ_LIBM_MODFL_MODFL_06},
 *    @llrref{LLRQ_LIBM_MODFL_MODFL_07}, @llrref{LLRQ_LIBM_MODFL_MODFL_08}
 * 3. If @p e is less than @p{MODFL_HIBITS}: @llrref{LLRQ_LIBM_MODFL_MODFL_01},
 *    @llrref{LLRQ_LIBM_MODFL_MODFL_02}, @llrref{LLRQ_LIBM_MODFL_MODFL_03}
 *    1. If @p e is less than @p 0: @llrref{LLRQ_LIBM_MODFL_MODFL_01}
 *       1. Set @p{*iptr} to @p{zero[ux.bits.sign]}.
 *       2. Return @p x.
 *    2. Otherwise: @llrref{LLRQ_LIBM_MODFL_MODFL_02},
 *       @llrref{LLRQ_LIBM_MODFL_MODFL_03}
 *       1. If @p{(MODFL_GETFRAC(ux.bits.manh, MODFL_HIBITS - 1 - e) |
 *          ux.bits.manl)} is equal to @p 0: @llrref{LLRQ_LIBM_MODFL_MODFL_02}
 *          1. Set @p{*iptr} to @p x.
 *          2. Return @p{zero[ux.bits.sign]}.
 *       2. Otherwise: @llrref{LLRQ_LIBM_MODFL_MODFL_03}
 *          1. Keep only the bits @p{MODFL_MASK << (MODFL_HIBITS - 1 - e)} of
 *             @p{ux.bits.manh}.
 *          2. Set @p{ux.bits.manl} to @p 0.
 *          3. Set @p{*iptr} to @p{ux.e}.
 *          4. Return @p{x - ux.e}.
 * 4. Otherwise, if @p e is greater than or equal to @p{LDBL_MANT_DIG - 1}:
 *    @llrref{LLRQ_LIBM_MODFL_MODFL_04}, @llrref{LLRQ_LIBM_MODFL_MODFL_05},
 *    @llrref{LLRQ_LIBM_MODFL_MODFL_06}
 *    1. Set @p{*iptr} to @p x. @llrref{LLRQ_LIBM_MODFL_MODFL_04}
 *    2. If @p x is not equal to @p x: @llrref{LLRQ_LIBM_MODFL_MODFL_05}
 *       1. Return @p x.
 *    3. Return @p{zero[ux.bits.sign]}. @llrref{LLRQ_LIBM_MODFL_MODFL_06}
 * 5. Otherwise: @llrref{LLRQ_LIBM_MODFL_MODFL_07},
 *    @llrref{LLRQ_LIBM_MODFL_MODFL_08}
 *    1. If @p{MODFL_GETFRAC(ux.bits.manl, LDBL_MANT_DIG - 1 - e)} is equal to
 *       @p 0: @llrref{LLRQ_LIBM_MODFL_MODFL_07}
 *       1. Set @p{*iptr} to @p x.
 *       2. Return @p{zero[ux.bits.sign]}.
 *    2. Otherwise: @llrref{LLRQ_LIBM_MODFL_MODFL_08}
 *       1. Shift @p{ux.bits.manl} right by @p{LDBL_MANT_DIG - 1 - e} bits.
 *       2. Shift @p{ux.bits.manl} left by @p{LDBL_MANT_DIG - 1 - e} bits.
 *       3. Set @p{*iptr} to @p{ux.e}.
 *       4. Return @p{x - ux.e}.
 *
 * @calls
 * None.
 */
long double
modfl(long double x, long double *iptr)
{
	ieee_l2bits_t ux;
	int e;

	ux.e = x;
	e = ux.bits.exp - LDBL_MAX_EXP + 1;
	if (e < MODFL_HIBITS) {			/* Integer part is in manh. */
		if (e < 0) {			/* |x|<1 */
			*iptr = zero[ux.bits.sign];
			return (x);
		} else {
			if ((MODFL_GETFRAC(ux.bits.manh, MODFL_HIBITS - 1 - e) |
			     ux.bits.manl) == 0) {	/* X is an integer. */
				*iptr = x;
				return (zero[ux.bits.sign]);
			} else {
				/* Clear all but the top e+1 bits. */
				ux.bits.manh &=
				    MODFL_MASK << (MODFL_HIBITS - 1 - e);
				ux.bits.manl = 0;
				*iptr = ux.e;
				return (x - ux.e);
			}
		}
	} else if (e >= LDBL_MANT_DIG - 1) {	/* x has no fraction part. */
		*iptr = x;
		if (x != x) {			/* Handle NaNs. */
			return (x);
		}
		return (zero[ux.bits.sign]);
	} else {				/* Fraction part is in manl. */
		if (MODFL_GETFRAC(ux.bits.manl, LDBL_MANT_DIG - 1 - e) == 0) {
			/* x is integral. */
			*iptr = x;
			return (zero[ux.bits.sign]);
		} else {
			/* Clear all but the top e+1 bits. */
			ux.bits.manl >>= LDBL_MANT_DIG - 1 - e;
			ux.bits.manl <<= LDBL_MANT_DIG - 1 - e;
			*iptr = ux.e;
			return (x - ux.e);
		}
	}
}
