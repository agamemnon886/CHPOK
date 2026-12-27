/*-
 * SPDX-License-Identifier: BSD-2-Clause
 *
 * Copyright (c) 2003 Mike Barcroft <mike@FreeBSD.org>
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
 * lib/msun/src/s_signbit.c (main, 2813ca7d2514) to libpok's mathematical
 * library, for the macro signbit() of <math.h>: the unions are the typedefs of
 * libpok/libm/fpmath.h (ieee_d2bits_t, ieee_f2bits_t, ieee_l2bits_t); the file
 * and the functions have Doxygen headers, with their requirements.
 *
 * Modified by Kirill Brazhnikov, 2026-12-27: the comments use the present names
 * of the libraries.
 */

/**
 * @file
 * @p{__signbit()}, @p{__signbitf()} and @p{__signbitl()} of libm (from
 * FreeBSD), which the macro signbit() of <math.h> calls for a double, a float
 * and a long double.
 */

#include <math.h>

#include "fpmath.h"

/**
 * @funcname __signbit
 *
 * @description
 * Tells whether the sign of a double is negative, zeros and NaNs included. The
 * macro signbit() of <math.h> calls it for an argument of the size of a double.
 *
 * @params
 * @table
 * @row{d, double, [in] The number.}
 * @endtable
 *
 * @return 1 if the sign bit of @p d is set, 0 if it is not.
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
 * - @hlrid{HLRQ_LIBM_S_SIGNBIT___SIGNBIT_01}: If the sign of its argument is
 *   negative (a negative number, a negative zero, a negative infinity or a NaN
 *   with its sign bit set), @p{__signbit()} shall return 1.
 *   @traced_from{SRQ_LIBM_CLASS_006}
 *   @traces_to{LLRQ_LIBM_S_SIGNBIT___SIGNBIT_01}
 * - @hlrid{HLRQ_LIBM_S_SIGNBIT___SIGNBIT_02}: If the sign of its argument is
 *   positive, @p{__signbit()} shall return 0.
 *   @traced_from{SRQ_LIBM_CLASS_006}
 *   @traces_to{LLRQ_LIBM_S_SIGNBIT___SIGNBIT_01}
 *
 * @llr
 * - @llrid{LLRQ_LIBM_S_SIGNBIT___SIGNBIT_01}: @p{__signbit()} shall return the
 *   sign field of @p d, @p{u.bits.sign}: 1 if the sign bit is set, 0 if it is
 *   not.
 *   @traced_from{HLRQ_LIBM_S_SIGNBIT___SIGNBIT_01,
 *     HLRQ_LIBM_S_SIGNBIT___SIGNBIT_02}
 *
 * @design
 * 1. Set @p{u.d} to @p d. @llrref{LLRQ_LIBM_S_SIGNBIT___SIGNBIT_01}
 * 2. Return @p{u.bits.sign}. @llrref{LLRQ_LIBM_S_SIGNBIT___SIGNBIT_01}
 *
 * @calls
 * None.
 */
int
__signbit(double d)
{
	ieee_d2bits_t u;

	u.d = d;
	return (u.bits.sign);
}

/**
 * @funcname __signbitf
 *
 * @description
 * Tells whether the sign of a float is negative, zeros and NaNs included. The
 * macro signbit() of <math.h> calls it for an argument of the size of a float.
 *
 * @params
 * @table
 * @row{f, float, [in] The number.}
 * @endtable
 *
 * @return 1 if the sign bit of @p f is set, 0 if it is not.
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
 * - @hlrid{HLRQ_LIBM_S_SIGNBIT___SIGNBITF_01}: If the sign of its argument is
 *   negative (a negative number, a negative zero, a negative infinity or a NaN
 *   with its sign bit set), @p{__signbitf()} shall return 1.
 *   @traced_from{SRQ_LIBM_CLASS_006}
 *   @traces_to{LLRQ_LIBM_S_SIGNBIT___SIGNBITF_01}
 * - @hlrid{HLRQ_LIBM_S_SIGNBIT___SIGNBITF_02}: If the sign of its argument is
 *   positive, @p{__signbitf()} shall return 0.
 *   @traced_from{SRQ_LIBM_CLASS_006}
 *   @traces_to{LLRQ_LIBM_S_SIGNBIT___SIGNBITF_01}
 *
 * @llr
 * - @llrid{LLRQ_LIBM_S_SIGNBIT___SIGNBITF_01}: @p{__signbitf()} shall return
 *   the sign field of @p f, @p{u.bits.sign}: 1 if the sign bit is set, 0 if it
 *   is not.
 *   @traced_from{HLRQ_LIBM_S_SIGNBIT___SIGNBITF_01,
 *     HLRQ_LIBM_S_SIGNBIT___SIGNBITF_02}
 *
 * @design
 * 1. Set @p{u.f} to @p f. @llrref{LLRQ_LIBM_S_SIGNBIT___SIGNBITF_01}
 * 2. Return @p{u.bits.sign}. @llrref{LLRQ_LIBM_S_SIGNBIT___SIGNBITF_01}
 *
 * @calls
 * None.
 */
int
__signbitf(float f)
{
	ieee_f2bits_t u;

	u.f = f;
	return (u.bits.sign);
}

/**
 * @funcname __signbitl
 *
 * @description
 * Tells whether the sign of a long double is negative, zeros and NaNs included.
 * The macro signbit() of <math.h> calls it for an argument of any other size, a
 * long double.
 *
 * @params
 * @table
 * @row{e, long double, [in] The number.}
 * @endtable
 *
 * @return 1 if the sign bit of @p e is set, 0 if it is not.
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
 * - @hlrid{HLRQ_LIBM_S_SIGNBIT___SIGNBITL_01}: If the sign of its argument is
 *   negative (a negative number, a negative zero, a negative infinity or a NaN
 *   with its sign bit set), @p{__signbitl()} shall return 1.
 *   @traced_from{SRQ_LIBM_CLASS_006}
 *   @traces_to{LLRQ_LIBM_S_SIGNBIT___SIGNBITL_01}
 * - @hlrid{HLRQ_LIBM_S_SIGNBIT___SIGNBITL_02}: If the sign of its argument is
 *   positive, @p{__signbitl()} shall return 0.
 *   @traced_from{SRQ_LIBM_CLASS_006}
 *   @traces_to{LLRQ_LIBM_S_SIGNBIT___SIGNBITL_01}
 *
 * @llr
 * - @llrid{LLRQ_LIBM_S_SIGNBIT___SIGNBITL_01}: @p{__signbitl()} shall return
 *   the sign field of @p e, @p{u.bits.sign}: 1 if the sign bit is set, 0 if it
 *   is not.
 *   @traced_from{HLRQ_LIBM_S_SIGNBIT___SIGNBITL_01,
 *     HLRQ_LIBM_S_SIGNBIT___SIGNBITL_02}
 *
 * @design
 * 1. Set @p{u.e} to @p e. @llrref{LLRQ_LIBM_S_SIGNBIT___SIGNBITL_01}
 * 2. Return @p{u.bits.sign}. @llrref{LLRQ_LIBM_S_SIGNBIT___SIGNBITL_01}
 *
 * @calls
 * None.
 */
int
__signbitl(long double e)
{
	ieee_l2bits_t u;

	u.e = e;
	return (u.bits.sign);
}
