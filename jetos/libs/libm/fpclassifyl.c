/*-
 * SPDX-License-Identifier: BSD-2-Clause
 *
 * Copyright (c) 2003 Mike Barcroft <mike@FreeBSD.org>
 * Copyright (c) 2002, 2003 David Schultz <das@FreeBSD.ORG>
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
 * Modified by Kirill Brazhnikov, 2026-12-13: __fpclassifyl() is ported from
 * FreeBSD lib/libc/gen/fpclassify.c (main, 2813ca7d2514) to libpok's
 * mathematical library, as fpclassifyl.c, for the macro fpclassify() of
 * <math.h> (__fpclassifyf() and __fpclassifyd() are those of fpclassify.c); the
 * union is the typedef ieee_l2bits_t of libpok/libm/fpmath.h; the branch for a
 * long double of 53 bits, which neither x86_64 nor arm64 has, is left out; the
 * file and the function have Doxygen headers, with their requirements.
 *
 * Modified by Kirill Brazhnikov, 2026-12-24: the bodies of if, else and loops
 * are in braces.
 *
 * Modified by Kirill Brazhnikov, 2026-12-27: the comments use the present names
 * of the libraries.
 */

/**
 * @file
 * @p{__fpclassifyl()} of libm (from FreeBSD), which the macro fpclassify() of
 * <math.h> calls for a long double.
 */

#include <math.h>

#include "fpmath.h"

/**
 * @funcname __fpclassifyl
 *
 * @description
 * Returns the class of a long double: @p{FP_ZERO}, @p{FP_SUBNORMAL},
 * @p{FP_NORMAL}, @p{FP_INFINITE} or @p{FP_NAN}. The macro fpclassify() of
 * <math.h> calls it for an argument of any other size, a long double.
 *
 * @params
 * @table
 * @row{e, long double, [in] The number.}
 * @endtable
 *
 * @return The class of @p e.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{u, ieee_l2bits_t, @p e and its fields}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBM_FPCLASSIFYL___FPCLASSIFYL_01}: If its argument is a zero,
 *   of either sign, @p{__fpclassifyl()} shall return @p{FP_ZERO}.
 *   @traced_from{SRQ_LIBM_CLASS_001}
 *   @traces_to{LLRQ_LIBM_FPCLASSIFYL___FPCLASSIFYL_01}
 * - @hlrid{HLRQ_LIBM_FPCLASSIFYL___FPCLASSIFYL_02}: If its argument is a normal
 *   number, of either sign, @p{__fpclassifyl()} shall return @p{FP_NORMAL}.
 *   @traced_from{SRQ_LIBM_CLASS_001}
 *   @traces_to{LLRQ_LIBM_FPCLASSIFYL___FPCLASSIFYL_05}
 * - @hlrid{HLRQ_LIBM_FPCLASSIFYL___FPCLASSIFYL_03}: If its argument is a
 *   subnormal number, of either sign, @p{__fpclassifyl()} shall return
 *   @p{FP_SUBNORMAL}.
 *   @traced_from{SRQ_LIBM_CLASS_001}
 *   @traces_to{LLRQ_LIBM_FPCLASSIFYL___FPCLASSIFYL_02}
 * - @hlrid{HLRQ_LIBM_FPCLASSIFYL___FPCLASSIFYL_04}: If its argument is an
 *   infinity, of either sign, @p{__fpclassifyl()} shall return @p{FP_INFINITE}.
 *   @traced_from{SRQ_LIBM_CLASS_001}
 *   @traces_to{LLRQ_LIBM_FPCLASSIFYL___FPCLASSIFYL_03}
 * - @hlrid{HLRQ_LIBM_FPCLASSIFYL___FPCLASSIFYL_05}: If its argument is a NaN,
 *   @p{__fpclassifyl()} shall return @p{FP_NAN}.
 *   @traced_from{SRQ_LIBM_CLASS_001}
 *   @traces_to{LLRQ_LIBM_FPCLASSIFYL___FPCLASSIFYL_04}
 *
 * @llr
 * - @llrid{LLRQ_LIBM_FPCLASSIFYL___FPCLASSIFYL_01}: If the exponent field of
 *   @p e, @p{u.bits.exp}, is 0 and @p{u.bits.manl} and @p{u.bits.manh} are both
 *   0, @p{__fpclassifyl()} shall return @p{FP_ZERO}.
 *   @traced_from{HLRQ_LIBM_FPCLASSIFYL___FPCLASSIFYL_01}
 * - @llrid{LLRQ_LIBM_FPCLASSIFYL___FPCLASSIFYL_02}: If the exponent field of
 *   @p e, @p{u.bits.exp}, is 0 and @p{u.bits.manl} or @p{u.bits.manh} is not 0,
 *   @p{__fpclassifyl()} shall return @p{FP_SUBNORMAL}.
 *   @traced_from{HLRQ_LIBM_FPCLASSIFYL___FPCLASSIFYL_03}
 * - @llrid{LLRQ_LIBM_FPCLASSIFYL___FPCLASSIFYL_03}: If the exponent field of
 *   @p e, @p{u.bits.exp}, is 32767 and @p{u.bits.manl} and @p{u.bits.manh} are
 *   both 0, without the leading bit of the significand (@p{LDBL_NBIT}, which
 *   @p{mask_nbit_l()} clears on x86_64), @p{__fpclassifyl()} shall return
 *   @p{FP_INFINITE}.
 *   @traced_from{HLRQ_LIBM_FPCLASSIFYL___FPCLASSIFYL_04}
 * - @llrid{LLRQ_LIBM_FPCLASSIFYL___FPCLASSIFYL_04}: If the exponent field of
 *   @p e, @p{u.bits.exp}, is 32767 and @p{u.bits.manl} or @p{u.bits.manh} is
 *   not 0, without the leading bit of the significand (@p{LDBL_NBIT}, which
 *   @p{mask_nbit_l()} clears on x86_64), @p{__fpclassifyl()} shall return
 *   @p{FP_NAN}.
 *   @traced_from{HLRQ_LIBM_FPCLASSIFYL___FPCLASSIFYL_05}
 * - @llrid{LLRQ_LIBM_FPCLASSIFYL___FPCLASSIFYL_05}: If the exponent field of
 *   @p e, @p{u.bits.exp}, is neither 0 nor 32767, @p{__fpclassifyl()} shall
 *   return @p{FP_NORMAL}.
 *   @traced_from{HLRQ_LIBM_FPCLASSIFYL___FPCLASSIFYL_02}
 *
 * @design
 * 1. Set @p{u.e} to @p e. @llrref{LLRQ_LIBM_FPCLASSIFYL___FPCLASSIFYL_01},
 *    @llrref{LLRQ_LIBM_FPCLASSIFYL___FPCLASSIFYL_02},
 *    @llrref{LLRQ_LIBM_FPCLASSIFYL___FPCLASSIFYL_03},
 *    @llrref{LLRQ_LIBM_FPCLASSIFYL___FPCLASSIFYL_04},
 *    @llrref{LLRQ_LIBM_FPCLASSIFYL___FPCLASSIFYL_05}
 * 2. If @p{u.bits.exp} is equal to 0:
 *    @llrref{LLRQ_LIBM_FPCLASSIFYL___FPCLASSIFYL_01},
 *    @llrref{LLRQ_LIBM_FPCLASSIFYL___FPCLASSIFYL_02}
 *    1. If @p{u.bits.manl | u.bits.manh} is equal to 0:
 *       @llrref{LLRQ_LIBM_FPCLASSIFYL___FPCLASSIFYL_01}
 *       1. Return @p{FP_ZERO}.
 *    2. Return @p{FP_SUBNORMAL}.
 *       @llrref{LLRQ_LIBM_FPCLASSIFYL___FPCLASSIFYL_02}
 * 3. Use the macro @p{mask_nbit_l()} with the argument @p u.
 *    @llrref{LLRQ_LIBM_FPCLASSIFYL___FPCLASSIFYL_03},
 *    @llrref{LLRQ_LIBM_FPCLASSIFYL___FPCLASSIFYL_04},
 *    @llrref{LLRQ_LIBM_FPCLASSIFYL___FPCLASSIFYL_05}
 * 4. If @p{u.bits.exp} is equal to 32767:
 *    @llrref{LLRQ_LIBM_FPCLASSIFYL___FPCLASSIFYL_03},
 *    @llrref{LLRQ_LIBM_FPCLASSIFYL___FPCLASSIFYL_04}
 *    1. If @p{u.bits.manl | u.bits.manh} is equal to 0:
 *       @llrref{LLRQ_LIBM_FPCLASSIFYL___FPCLASSIFYL_03}
 *       1. Return @p{FP_INFINITE}.
 *    2. Return @p{FP_NAN}. @llrref{LLRQ_LIBM_FPCLASSIFYL___FPCLASSIFYL_04}
 * 5. Return @p{FP_NORMAL}. @llrref{LLRQ_LIBM_FPCLASSIFYL___FPCLASSIFYL_05}
 *
 * @calls
 * None.
 */
int
__fpclassifyl(long double e)
{
	ieee_l2bits_t u;

	u.e = e;
	if (u.bits.exp == 0) {
		if ((u.bits.manl | u.bits.manh) == 0) {
			return (FP_ZERO);
		}
		return (FP_SUBNORMAL);
	}
	mask_nbit_l(u);		/* Mask normalization bit if applicable. */
	if (u.bits.exp == 32767) {
		if ((u.bits.manl | u.bits.manh) == 0) {
			return (FP_INFINITE);
		}
		return (FP_NAN);
	}
	return (FP_NORMAL);
}
