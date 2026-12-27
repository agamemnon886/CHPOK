/*-
 * SPDX-License-Identifier: BSD-2-Clause
 *
 * Copyright (c) 2004 David Schultz <das@FreeBSD.ORG>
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
 * Modified by Kirill Brazhnikov, 2026-12-13: ported from FreeBSD
 * lib/libc/gen/isinf.c (main, 2813ca7d2514) to libpok's mathematical library,
 * as s_isinf.c, for the macro isinf() of <math.h>: the unions are the typedefs
 * of libpok/libm/fpmath.h (ieee_d2bits_t, ieee_f2bits_t, ieee_l2bits_t); the
 * weak alias isinf of __isinf() is left out, as is the branch for a long double
 * of 53 bits, which neither x86_64 nor arm64 has; the file and the functions
 * have Doxygen headers, with their requirements.
 *
 * Modified by Kirill Brazhnikov, 2026-12-27: the comments use the present names
 * of the libraries.
 */

/**
 * @file
 * @p{__isinf()}, @p{__isinff()} and @p{__isinfl()} of libm (from FreeBSD),
 * which the macro isinf() of <math.h> calls for a double, a float and a long
 * double.
 */

#include <math.h>

#include "fpmath.h"

/**
 * @funcname __isinf
 *
 * @description
 * Tells whether a double is an infinity. The macro isinf() of <math.h> calls it
 * for an argument of the size of a double.
 *
 * @params
 * @table
 * @row{d, double, [in] The number.}
 * @endtable
 *
 * @return 1 if @p d is an infinity, of either sign, 0 if it is not an infinity.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{u, ieee_d2bits_t, @p d and its fields}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBM_S_ISINF___ISINF_01}: If its argument is an infinity, of
 *   either sign, @p{__isinf()} shall return 1.
 *   @traced_from{SRQ_LIBM_CLASS_003}
 *   @traces_to{LLRQ_LIBM_S_ISINF___ISINF_01}
 * - @hlrid{HLRQ_LIBM_S_ISINF___ISINF_02}: If its argument is not an infinity,
 *   @p{__isinf()} shall return 0.
 *   @traced_from{SRQ_LIBM_CLASS_003}
 *   @traces_to{LLRQ_LIBM_S_ISINF___ISINF_02}
 *
 * @llr
 * - @llrid{LLRQ_LIBM_S_ISINF___ISINF_01}: If the exponent field of @p d,
 *   @p{u.bits.exp}, is 2047 and @p{u.bits.manl} and @p{u.bits.manh} are both 0,
 *   @p{__isinf()} shall return 1.
 *   @traced_from{HLRQ_LIBM_S_ISINF___ISINF_01}
 * - @llrid{LLRQ_LIBM_S_ISINF___ISINF_02}: If the exponent field of @p d,
 *   @p{u.bits.exp}, is not 2047, or @p{u.bits.manl} or @p{u.bits.manh} is not
 *   0, @p{__isinf()} shall return 0.
 *   @traced_from{HLRQ_LIBM_S_ISINF___ISINF_02}
 *
 * @design
 * 1. Set @p{u.d} to @p d. @llrref{LLRQ_LIBM_S_ISINF___ISINF_01},
 *    @llrref{LLRQ_LIBM_S_ISINF___ISINF_02}
 * 2. Return 1 if @p{u.bits.exp} is equal to 2047 and @p{u.bits.manl} is equal
 *    to 0 and @p{u.bits.manh} is equal to 0, otherwise 0.
 *    @llrref{LLRQ_LIBM_S_ISINF___ISINF_01},
 *    @llrref{LLRQ_LIBM_S_ISINF___ISINF_02}
 *
 * @calls
 * None.
 */
int
__isinf(double d)
{
	ieee_d2bits_t u;

	u.d = d;
	return (u.bits.exp == 2047 && u.bits.manl == 0 && u.bits.manh == 0);
}

/**
 * @funcname __isinff
 *
 * @description
 * Tells whether a float is an infinity. The macro isinf() of <math.h> calls it
 * for an argument of the size of a float.
 *
 * @params
 * @table
 * @row{f, float, [in] The number.}
 * @endtable
 *
 * @return 1 if @p f is an infinity, of either sign, 0 if it is not an infinity.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{u, ieee_f2bits_t, @p f and its fields}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBM_S_ISINF___ISINFF_01}: If its argument is an infinity, of
 *   either sign, @p{__isinff()} shall return 1.
 *   @traced_from{SRQ_LIBM_CLASS_003}
 *   @traces_to{LLRQ_LIBM_S_ISINF___ISINFF_01}
 * - @hlrid{HLRQ_LIBM_S_ISINF___ISINFF_02}: If its argument is not an infinity,
 *   @p{__isinff()} shall return 0.
 *   @traced_from{SRQ_LIBM_CLASS_003}
 *   @traces_to{LLRQ_LIBM_S_ISINF___ISINFF_02}
 *
 * @llr
 * - @llrid{LLRQ_LIBM_S_ISINF___ISINFF_01}: If the exponent field of @p f,
 *   @p{u.bits.exp}, is 255 and @p{u.bits.man} is 0, @p{__isinff()} shall return
 *   1.
 *   @traced_from{HLRQ_LIBM_S_ISINF___ISINFF_01}
 * - @llrid{LLRQ_LIBM_S_ISINF___ISINFF_02}: If the exponent field of @p f,
 *   @p{u.bits.exp}, is not 255, or @p{u.bits.man} is not 0, @p{__isinff()}
 *   shall return 0.
 *   @traced_from{HLRQ_LIBM_S_ISINF___ISINFF_02}
 *
 * @design
 * 1. Set @p{u.f} to @p f. @llrref{LLRQ_LIBM_S_ISINF___ISINFF_01},
 *    @llrref{LLRQ_LIBM_S_ISINF___ISINFF_02}
 * 2. Return 1 if @p{u.bits.exp} is equal to 255 and @p{u.bits.man} is equal to
 *    0, otherwise 0. @llrref{LLRQ_LIBM_S_ISINF___ISINFF_01},
 *    @llrref{LLRQ_LIBM_S_ISINF___ISINFF_02}
 *
 * @calls
 * None.
 */
int
__isinff(float f)
{
	ieee_f2bits_t u;

	u.f = f;
	return (u.bits.exp == 255 && u.bits.man == 0);
}

/**
 * @funcname __isinfl
 *
 * @description
 * Tells whether a long double is an infinity. The macro isinf() of <math.h>
 * calls it for an argument of any other size, a long double.
 *
 * @params
 * @table
 * @row{e, long double, [in] The number.}
 * @endtable
 *
 * @return 1 if @p e is an infinity, of either sign, 0 if it is not an infinity.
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
 * - @hlrid{HLRQ_LIBM_S_ISINF___ISINFL_01}: If its argument is an infinity, of
 *   either sign, @p{__isinfl()} shall return 1.
 *   @traced_from{SRQ_LIBM_CLASS_003}
 *   @traces_to{LLRQ_LIBM_S_ISINF___ISINFL_01}
 * - @hlrid{HLRQ_LIBM_S_ISINF___ISINFL_02}: If its argument is not an infinity,
 *   @p{__isinfl()} shall return 0.
 *   @traced_from{SRQ_LIBM_CLASS_003}
 *   @traces_to{LLRQ_LIBM_S_ISINF___ISINFL_02}
 *
 * @llr
 * - @llrid{LLRQ_LIBM_S_ISINF___ISINFL_01}: If the exponent field of @p e,
 *   @p{u.bits.exp}, is 32767 and @p{u.bits.manl} and @p{u.bits.manh} are both
 *   0, without the leading bit of the significand (@p{LDBL_NBIT}, which
 *   @p{mask_nbit_l()} clears on x86_64), @p{__isinfl()} shall return 1.
 *   @traced_from{HLRQ_LIBM_S_ISINF___ISINFL_01}
 * - @llrid{LLRQ_LIBM_S_ISINF___ISINFL_02}: If the exponent field of @p e,
 *   @p{u.bits.exp}, is not 32767, or @p{u.bits.manl} or @p{u.bits.manh} is not
 *   0, without the leading bit of the significand (@p{LDBL_NBIT}, which
 *   @p{mask_nbit_l()} clears on x86_64), @p{__isinfl()} shall return 0.
 *   @traced_from{HLRQ_LIBM_S_ISINF___ISINFL_02}
 *
 * @design
 * 1. Set @p{u.e} to @p e. @llrref{LLRQ_LIBM_S_ISINF___ISINFL_01},
 *    @llrref{LLRQ_LIBM_S_ISINF___ISINFL_02}
 * 2. Use the macro @p{mask_nbit_l()} with the argument @p u.
 *    @llrref{LLRQ_LIBM_S_ISINF___ISINFL_01},
 *    @llrref{LLRQ_LIBM_S_ISINF___ISINFL_02}
 * 3. Return 1 if @p{u.bits.exp} is equal to 32767 and @p{u.bits.manl} is equal
 *    to 0 and @p{u.bits.manh} is equal to 0, otherwise 0.
 *    @llrref{LLRQ_LIBM_S_ISINF___ISINFL_01},
 *    @llrref{LLRQ_LIBM_S_ISINF___ISINFL_02}
 *
 * @calls
 * None.
 */
int
__isinfl(long double e)
{
	ieee_l2bits_t u;

	u.e = e;
	mask_nbit_l(u);
	return (u.bits.exp == 32767 && u.bits.manl == 0 && u.bits.manh == 0);
}
