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
 * lib/msun/src/e_remainderl.c (main, 2813ca7d2514) to libpok's mathematical
 * library, as remainderl.c: the alias of the binary128 name (__weak_reference),
 * which libpok doesn't have, is left out; the file and the function have
 * Doxygen headers, with their requirements.
 *
 * Modified by Kirill Brazhnikov, 2026-12-27: the comments use the present names
 * of the libraries.
 */

/**
 * @file
 * remainderl() of libm (FreeBSD msun).
 */

#include <math.h>
#include <float.h>

/**
 * @funcname remainderl
 *
 * @description
 * Computes the remainder of x divided by y as IEEE 754 defines it, x minus y
 * times the integral value nearest to x/y (C standard): remquol() computes it,
 * and the quotient that it stores is dropped.
 *
 * @params
 * @table
 * @row{x, long double, [in] The dividend.}
 * @row{y, long double, [in] The divisor.}
 * @endtable
 *
 * @return The remainder of x divided by y, or a NaN.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{quo, int, The last bits of the quotient, which remquol() stores}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBM_REMAINDERL_REMAINDERL_01}: If @p x is finite and not zero
 *   and @p y is finite and not zero, @p remainderl() shall return @p x minus n
 *   times @p y, exactly, with n the integral value nearest to the quotient of
 *   @p x by @p y, the even one if two are as near, as 0 with the sign of @p x
 *   if it is zero.
 *   @traced_from{SRQ_LIBM_REM_002}
 *   @traces_to{LLRQ_LIBM_REMAINDERL_REMAINDERL_01}
 * - @hlrid{HLRQ_LIBM_REMAINDERL_REMAINDERL_02}: If @p x is +0 or -0 and @p y is
 *   neither zero nor a NaN, @p remainderl() shall return @p x.
 *   @traced_from{SRQ_LIBM_REM_002}
 *   @traces_to{LLRQ_LIBM_REMAINDERL_REMAINDERL_01}
 * - @hlrid{HLRQ_LIBM_REMAINDERL_REMAINDERL_03}: If @p x is finite and @p y is
 *   an infinity, @p remainderl() shall return @p x.
 *   @traced_from{SRQ_LIBM_REM_002}
 *   @traces_to{LLRQ_LIBM_REMAINDERL_REMAINDERL_01}
 * - @hlrid{HLRQ_LIBM_REMAINDERL_REMAINDERL_04}: If @p x is an infinity or @p y
 *   is +0 or -0, and neither is a NaN, @p remainderl() shall return a NaN and
 *   raise @p{FE_INVALID}.
 *   @traced_from{SRQ_LIBM_REM_002}
 *   @traces_to{LLRQ_LIBM_REMAINDERL_REMAINDERL_01}
 * - @hlrid{HLRQ_LIBM_REMAINDERL_REMAINDERL_05}: If @p x or @p y is a NaN,
 *   @p remainderl() shall return a NaN.
 *   @traced_from{SRQ_LIBM_REM_002}
 *   @traces_to{LLRQ_LIBM_REMAINDERL_REMAINDERL_01}
 *
 * @llr
 * - @llrid{LLRQ_LIBM_REMAINDERL_REMAINDERL_01}: @p remainderl() shall call
 *   @p remquol() once with @p x, @p y and the address of @p quo and return its
 *   result.
 *   @traced_from{HLRQ_LIBM_REMAINDERL_REMAINDERL_01,
 *     HLRQ_LIBM_REMAINDERL_REMAINDERL_02, HLRQ_LIBM_REMAINDERL_REMAINDERL_03,
 *     HLRQ_LIBM_REMAINDERL_REMAINDERL_04, HLRQ_LIBM_REMAINDERL_REMAINDERL_05}
 *
 * @design
 * 1. Call @p remquol() with the arguments @p x, @p y and @p{&quo}, and return
 *    its result. @llrref{LLRQ_LIBM_REMAINDERL_REMAINDERL_01}
 *
 * @calls
 * - remquol()
 */
long double
remainderl(long double x, long double y)
{
	int quo;

	return (remquol(x, y, &quo));
}
