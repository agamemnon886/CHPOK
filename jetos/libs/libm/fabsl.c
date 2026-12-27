/*-
 * SPDX-License-Identifier: BSD-3-Clause
 *
 * Copyright (c) 2003 Dag-Erling Smørgrav
 * Copyright (C) 2026 Kirill Brazhnikov <agamemnon886@gmail.com>
 * All rights reserved.
 *
 * Redistribution and use in source and binary forms, with or without
 * modification, are permitted provided that the following conditions
 * are met:
 * 1. Redistributions of source code must retain the above copyright
 *    notice, this list of conditions and the following disclaimer
 *    in this position and unchanged.
 * 2. Redistributions in binary form must reproduce the above copyright
 *    notice, this list of conditions and the following disclaimer in the
 *    documentation and/or other materials provided with the distribution.
 * 3. The name of the author may not be used to endorse or promote products
 *    derived from this software without specific prior written permission.
 *
 * THIS SOFTWARE IS PROVIDED BY THE AUTHOR ``AS IS'' AND ANY EXPRESS OR
 * IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE IMPLIED WARRANTIES
 * OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE ARE DISCLAIMED.
 * IN NO EVENT SHALL THE AUTHOR BE LIABLE FOR ANY DIRECT, INDIRECT,
 * INCIDENTAL, SPECIAL, EXEMPLARY, OR CONSEQUENTIAL DAMAGES (INCLUDING, BUT
 * NOT LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES; LOSS OF USE,
 * DATA, OR PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY
 * THEORY OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT
 * (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE OF
 * THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
 *
 * Modified by Kirill Brazhnikov, 2026-12-19: ported from FreeBSD
 * lib/msun/src/s_fabsl.c (main, 2813ca7d2514) to libpok's mathematical library,
 * as fabsl.c: the union is the typedef ieee_l2bits_t of libpok/libm/fpmath.h;
 * the alias of the binary128 name (__weak_reference), which libpok doesn't
 * have, is left out; the file and the function have Doxygen headers, with their
 * requirements.
 *
 * Modified by Kirill Brazhnikov, 2026-12-27: the comments use the present names
 * of the libraries.
 */

/**
 * @file
 * fabsl() of libm (FreeBSD msun).
 */

#include <math.h>
#include <float.h>

#include "fpmath.h"

/**
 * @funcname fabsl
 *
 * @description
 * Computes the absolute value of x (C standard): it clears the sign bit of x.
 *
 * @params
 * @table
 * @row{x, long double, [in] The argument.}
 * @endtable
 *
 * @return The magnitude of x.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{u, ieee_l2bits_t, @p x and its fields}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBM_FABSL_FABSL_01}: If @p x is finite and not zero,
 *   @p fabsl() shall return the magnitude of @p x, positive.
 *   @traced_from{SRQ_LIBM_POW_002}
 *   @traces_to{LLRQ_LIBM_FABSL_FABSL_01}
 * - @hlrid{HLRQ_LIBM_FABSL_FABSL_02}: If @p x is +0 or -0, @p fabsl() shall
 *   return +0.
 *   @traced_from{SRQ_LIBM_POW_002}
 *   @traces_to{LLRQ_LIBM_FABSL_FABSL_01}
 * - @hlrid{HLRQ_LIBM_FABSL_FABSL_03}: If @p x is an infinity, @p fabsl() shall
 *   return +infinity.
 *   @traced_from{SRQ_LIBM_POW_002}
 *   @traces_to{LLRQ_LIBM_FABSL_FABSL_01}
 * - @hlrid{HLRQ_LIBM_FABSL_FABSL_04}: If @p x is a NaN, @p fabsl() shall return
 *   a NaN.
 *   @traced_from{SRQ_LIBM_POW_002}
 *   @traces_to{LLRQ_LIBM_FABSL_FABSL_01}
 *
 * @llr
 * - @llrid{LLRQ_LIBM_FABSL_FABSL_01}: @p fabsl() shall return @p x with its
 *   sign bit, @p{u.bits.sign}, cleared.
 *   @traced_from{HLRQ_LIBM_FABSL_FABSL_01, HLRQ_LIBM_FABSL_FABSL_02,
 *     HLRQ_LIBM_FABSL_FABSL_03, HLRQ_LIBM_FABSL_FABSL_04}
 *
 * @design
 * 1. Set @p{u.e} to @p x. @llrref{LLRQ_LIBM_FABSL_FABSL_01}
 * 2. Set @p{u.bits.sign} to @p 0. @llrref{LLRQ_LIBM_FABSL_FABSL_01}
 * 3. Return @p{u.e}. @llrref{LLRQ_LIBM_FABSL_FABSL_01}
 *
 * @calls
 * None.
 */
long double
fabsl(long double x)
{
	ieee_l2bits_t u;

	u.e = x;
	u.bits.sign = 0;
	return (u.e);
}
