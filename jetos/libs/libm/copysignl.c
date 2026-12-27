/*-
 * SPDX-License-Identifier: BSD-2-Clause
 *
 * Copyright (c) 2004 Stefan Farfeleder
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
 * THIS SOFTWARE IS PROVIDED BY AUTHOR AND CONTRIBUTORS ``AS IS'' AND
 * ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE
 * IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE
 * ARE DISCLAIMED.  IN NO EVENT SHALL AUTHOR OR CONTRIBUTORS BE LIABLE
 * FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR CONSEQUENTIAL
 * DAMAGES (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS
 * OR SERVICES; LOSS OF USE, DATA, OR PROFITS; OR BUSINESS INTERRUPTION)
 * HOWEVER CAUSED AND ON ANY THEORY OF LIABILITY, WHETHER IN CONTRACT, STRICT
 * LIABILITY, OR TORT (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY
 * OUT OF THE USE OF THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF
 * SUCH DAMAGE.
 *
 * Modified by Kirill Brazhnikov, 2026-12-19: ported from FreeBSD
 * lib/msun/src/s_copysignl.c (main, 2813ca7d2514) to libpok's mathematical
 * library, as copysignl.c: the unions are the typedef ieee_l2bits_t of
 * libpok/libm/fpmath.h; the alias of the binary128 name (__weak_reference),
 * which libpok doesn't have, is left out; the file and the function have
 * Doxygen headers, with their requirements.
 *
 * Modified by Kirill Brazhnikov, 2026-12-27: the comments use the present names
 * of the libraries.
 */

/**
 * @file
 * copysignl() of libm (FreeBSD msun).
 */

#include <math.h>
#include <float.h>

#include "fpmath.h"

/**
 * @funcname copysignl
 *
 * @description
 * Computes the value with the magnitude of x and the sign of y (C standard): it
 * copies the sign bit of y into x.
 *
 * @params
 * @table
 * @row{x, long double, [in] The magnitude.}
 * @row{y, long double, [in] The sign.}
 * @endtable
 *
 * @return x with the sign of y.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{ux, ieee_l2bits_t, @p x and its fields}
 * @row{uy, ieee_l2bits_t, @p y and its fields}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBM_COPYSIGNL_COPYSIGNL_01}: @p copysignl() shall return the
 *   value with the magnitude of @p x and the sign of @p y, a NaN if @p x is a
 *   NaN.
 *   @traced_from{SRQ_LIBM_MANIP_001}
 *   @traces_to{LLRQ_LIBM_COPYSIGNL_COPYSIGNL_01}
 *
 * @llr
 * - @llrid{LLRQ_LIBM_COPYSIGNL_COPYSIGNL_01}: @p copysignl() shall return @p x
 *   with its sign bit, @p{ux.bits.sign}, set to the sign bit of @p y,
 *   @p{uy.bits.sign}.
 *   @traced_from{HLRQ_LIBM_COPYSIGNL_COPYSIGNL_01}
 *
 * @design
 * 1. Set @p{ux.e} to @p x. @llrref{LLRQ_LIBM_COPYSIGNL_COPYSIGNL_01}
 * 2. Set @p{uy.e} to @p y. @llrref{LLRQ_LIBM_COPYSIGNL_COPYSIGNL_01}
 * 3. Set @p{ux.bits.sign} to @p{uy.bits.sign}.
 *    @llrref{LLRQ_LIBM_COPYSIGNL_COPYSIGNL_01}
 * 4. Return @p{ux.e}. @llrref{LLRQ_LIBM_COPYSIGNL_COPYSIGNL_01}
 *
 * @calls
 * None.
 */
long double
copysignl(long double x, long double y)
{
	ieee_l2bits_t ux, uy;

	ux.e = x;
	uy.e = y;
	ux.bits.sign = uy.bits.sign;
	return (ux.e);
}
