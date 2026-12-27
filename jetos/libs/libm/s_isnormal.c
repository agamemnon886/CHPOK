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
 * lib/msun/src/s_isnormal.c (main, 2813ca7d2514) to libpok's mathematical
 * library, for the macro isnormal() of <math.h>: the unions are the typedefs of
 * libpok/libm/fpmath.h (ieee_d2bits_t, ieee_f2bits_t, ieee_l2bits_t); the file
 * and the functions have Doxygen headers, with their requirements.
 *
 * Modified by Kirill Brazhnikov, 2026-12-27: the comments use the present names
 * of the libraries.
 */

/**
 * @file
 * @p{__isnormal()}, @p{__isnormalf()} and @p{__isnormall()} of libm (from
 * FreeBSD), which the macro isnormal() of <math.h> calls for a double, a float
 * and a long double.
 */

#include <math.h>

#include "fpmath.h"

/**
 * @funcname __isnormal
 *
 * @description
 * Tells whether a double is a normal number: neither a zero, a subnormal
 * number, an infinity nor a NaN. The macro isnormal() of <math.h> calls it for
 * an argument of the size of a double.
 *
 * @params
 * @table
 * @row{d, double, [in] The number.}
 * @endtable
 *
 * @return 1 if @p d is a normal number, of either sign, 0 if it is a zero, a
 * subnormal number, an infinity or a NaN.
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
 * - @hlrid{HLRQ_LIBM_S_ISNORMAL___ISNORMAL_01}: If its argument is a normal
 *   number, of either sign, @p{__isnormal()} shall return 1.
 *   @traced_from{SRQ_LIBM_CLASS_005}
 *   @traces_to{LLRQ_LIBM_S_ISNORMAL___ISNORMAL_01}
 * - @hlrid{HLRQ_LIBM_S_ISNORMAL___ISNORMAL_02}: If its argument is a zero, a
 *   subnormal number, an infinity or a NaN, @p{__isnormal()} shall return 0.
 *   @traced_from{SRQ_LIBM_CLASS_005}
 *   @traces_to{LLRQ_LIBM_S_ISNORMAL___ISNORMAL_02}
 *
 * @llr
 * - @llrid{LLRQ_LIBM_S_ISNORMAL___ISNORMAL_01}: If the exponent field of @p d,
 *   @p{u.bits.exp}, is neither 0 nor 2047, @p{__isnormal()} shall return 1.
 *   @traced_from{HLRQ_LIBM_S_ISNORMAL___ISNORMAL_01}
 * - @llrid{LLRQ_LIBM_S_ISNORMAL___ISNORMAL_02}: If the exponent field of @p d,
 *   @p{u.bits.exp}, is 0 or 2047, @p{__isnormal()} shall return 0.
 *   @traced_from{HLRQ_LIBM_S_ISNORMAL___ISNORMAL_02}
 *
 * @design
 * 1. Set @p{u.d} to @p d. @llrref{LLRQ_LIBM_S_ISNORMAL___ISNORMAL_01},
 *    @llrref{LLRQ_LIBM_S_ISNORMAL___ISNORMAL_02}
 * 2. Return 1 if @p{u.bits.exp} is not equal to 0 and @p{u.bits.exp} is not
 *    equal to 2047, otherwise 0. @llrref{LLRQ_LIBM_S_ISNORMAL___ISNORMAL_01},
 *    @llrref{LLRQ_LIBM_S_ISNORMAL___ISNORMAL_02}
 *
 * @calls
 * None.
 */
int
__isnormal(double d)
{
	ieee_d2bits_t u;

	u.d = d;
	return (u.bits.exp != 0 && u.bits.exp != 2047);
}

/**
 * @funcname __isnormalf
 *
 * @description
 * Tells whether a float is a normal number: neither a zero, a subnormal number,
 * an infinity nor a NaN. The macro isnormal() of <math.h> calls it for an
 * argument of the size of a float.
 *
 * @params
 * @table
 * @row{f, float, [in] The number.}
 * @endtable
 *
 * @return 1 if @p f is a normal number, of either sign, 0 if it is a zero, a
 * subnormal number, an infinity or a NaN.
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
 * - @hlrid{HLRQ_LIBM_S_ISNORMAL___ISNORMALF_01}: If its argument is a normal
 *   number, of either sign, @p{__isnormalf()} shall return 1.
 *   @traced_from{SRQ_LIBM_CLASS_005}
 *   @traces_to{LLRQ_LIBM_S_ISNORMAL___ISNORMALF_01}
 * - @hlrid{HLRQ_LIBM_S_ISNORMAL___ISNORMALF_02}: If its argument is a zero, a
 *   subnormal number, an infinity or a NaN, @p{__isnormalf()} shall return 0.
 *   @traced_from{SRQ_LIBM_CLASS_005}
 *   @traces_to{LLRQ_LIBM_S_ISNORMAL___ISNORMALF_02}
 *
 * @llr
 * - @llrid{LLRQ_LIBM_S_ISNORMAL___ISNORMALF_01}: If the exponent field of @p f,
 *   @p{u.bits.exp}, is neither 0 nor 255, @p{__isnormalf()} shall return 1.
 *   @traced_from{HLRQ_LIBM_S_ISNORMAL___ISNORMALF_01}
 * - @llrid{LLRQ_LIBM_S_ISNORMAL___ISNORMALF_02}: If the exponent field of @p f,
 *   @p{u.bits.exp}, is 0 or 255, @p{__isnormalf()} shall return 0.
 *   @traced_from{HLRQ_LIBM_S_ISNORMAL___ISNORMALF_02}
 *
 * @design
 * 1. Set @p{u.f} to @p f. @llrref{LLRQ_LIBM_S_ISNORMAL___ISNORMALF_01},
 *    @llrref{LLRQ_LIBM_S_ISNORMAL___ISNORMALF_02}
 * 2. Return 1 if @p{u.bits.exp} is not equal to 0 and @p{u.bits.exp} is not
 *    equal to 255, otherwise 0. @llrref{LLRQ_LIBM_S_ISNORMAL___ISNORMALF_01},
 *    @llrref{LLRQ_LIBM_S_ISNORMAL___ISNORMALF_02}
 *
 * @calls
 * None.
 */
int
__isnormalf(float f)
{
	ieee_f2bits_t u;

	u.f = f;
	return (u.bits.exp != 0 && u.bits.exp != 255);
}

/**
 * @funcname __isnormall
 *
 * @description
 * Tells whether a long double is a normal number: neither a zero, a subnormal
 * number, an infinity nor a NaN. The macro isnormal() of <math.h> calls it for
 * an argument of any other size, a long double.
 *
 * @params
 * @table
 * @row{e, long double, [in] The number.}
 * @endtable
 *
 * @return 1 if @p e is a normal number, of either sign, 0 if it is a zero, a
 * subnormal number, an infinity or a NaN.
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
 * - @hlrid{HLRQ_LIBM_S_ISNORMAL___ISNORMALL_01}: If its argument is a normal
 *   number, of either sign, @p{__isnormall()} shall return 1.
 *   @traced_from{SRQ_LIBM_CLASS_005}
 *   @traces_to{LLRQ_LIBM_S_ISNORMAL___ISNORMALL_01}
 * - @hlrid{HLRQ_LIBM_S_ISNORMAL___ISNORMALL_02}: If its argument is a zero, a
 *   subnormal number, an infinity or a NaN, @p{__isnormall()} shall return 0.
 *   @traced_from{SRQ_LIBM_CLASS_005}
 *   @traces_to{LLRQ_LIBM_S_ISNORMAL___ISNORMALL_02}
 *
 * @llr
 * - @llrid{LLRQ_LIBM_S_ISNORMAL___ISNORMALL_01}: If the exponent field of @p e,
 *   @p{u.bits.exp}, is neither 0 nor 32767, @p{__isnormall()} shall return 1.
 *   @traced_from{HLRQ_LIBM_S_ISNORMAL___ISNORMALL_01}
 * - @llrid{LLRQ_LIBM_S_ISNORMAL___ISNORMALL_02}: If the exponent field of @p e,
 *   @p{u.bits.exp}, is 0 or 32767, @p{__isnormall()} shall return 0.
 *   @traced_from{HLRQ_LIBM_S_ISNORMAL___ISNORMALL_02}
 *
 * @design
 * 1. Set @p{u.e} to @p e. @llrref{LLRQ_LIBM_S_ISNORMAL___ISNORMALL_01},
 *    @llrref{LLRQ_LIBM_S_ISNORMAL___ISNORMALL_02}
 * 2. Return 1 if @p{u.bits.exp} is not equal to 0 and @p{u.bits.exp} is not
 *    equal to 32767, otherwise 0. @llrref{LLRQ_LIBM_S_ISNORMAL___ISNORMALL_01},
 *    @llrref{LLRQ_LIBM_S_ISNORMAL___ISNORMALL_02}
 *
 * @calls
 * None.
 */
int
__isnormall(long double e)
{
	ieee_l2bits_t u;

	u.e = e;
	return (u.bits.exp != 0 && u.bits.exp != 32767);
}
