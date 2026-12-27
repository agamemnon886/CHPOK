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
 * lib/msun/src/s_tgammaf.c (main, 2813ca7d2514): the conversions of the
 * argument to a double and of the result to a float are written out; the
 * comment that described the function is in its Doxygen header; the file and
 * the function have Doxygen headers, with their requirements.
 *
 * Modified by Kirill Brazhnikov, 2026-12-27: the comments use the present names
 * of the libraries.
 */

/**
 * @file
 * tgammaf() of libm (FreeBSD msun): the gamma function in float, computed with
 * tgamma().
 */

#include <math.h>

/**
 * @funcname tgammaf
 *
 * @description
 * Computes the gamma function of x in float (C standard), as tgamma() of x
 * converted to a double, converted to a float: as FreeBSD notes, the function
 * grows so fast that floats cover only a small range of it, which doesn't
 * deserve code of its own.
 *
 * @params
 * @table
 * @row{x, float, [in] The argument.}
 * @endtable
 *
 * @return The gamma function of x, or a NaN.
 *
 * @globals
 * None.
 *
 * @locals
 * None.
 *
 * @hlr
 * - @hlrid{HLRQ_LIBM_TGAMMAF_TGAMMAF_01}: If @p x is finite, not zero and not a
 *   negative integer and the magnitude of the gamma function of @p x is not
 *   greater than the largest finite float, @p tgammaf() shall return the gamma
 *   function of @p x within 2 ulp of the exact value when the rounding
 *   direction is to nearest.
 *   @traced_from{SRQ_LIBM_ERF_004, SRQ_LIBM_GEN_007}
 *   @traces_to{LLRQ_LIBM_TGAMMAF_TGAMMAF_01}
 * - @hlrid{HLRQ_LIBM_TGAMMAF_TGAMMAF_02}: If @p x is +0 or -0, @p tgammaf()
 *   shall return @p{HUGE_VALF} with the sign of @p x and raise
 *   @p{FE_DIVBYZERO}.
 *   @traced_from{SRQ_LIBM_ERF_004}
 *   @traces_to{LLRQ_LIBM_TGAMMAF_TGAMMAF_01}
 * - @hlrid{HLRQ_LIBM_TGAMMAF_TGAMMAF_03}: If @p x is a negative integer or
 *   -infinity, @p tgammaf() shall return a NaN and raise @p{FE_INVALID}.
 *   @traced_from{SRQ_LIBM_ERF_004}
 *   @traces_to{LLRQ_LIBM_TGAMMAF_TGAMMAF_01}
 * - @hlrid{HLRQ_LIBM_TGAMMAF_TGAMMAF_04}: If @p x is +infinity, @p tgammaf()
 *   shall return +infinity.
 *   @traced_from{SRQ_LIBM_ERF_004}
 *   @traces_to{LLRQ_LIBM_TGAMMAF_TGAMMAF_01}
 * - @hlrid{HLRQ_LIBM_TGAMMAF_TGAMMAF_05}: If @p x is a NaN, @p tgammaf() shall
 *   return a NaN.
 *   @traced_from{SRQ_LIBM_ERF_004}
 *   @traces_to{LLRQ_LIBM_TGAMMAF_TGAMMAF_01}
 * - @hlrid{HLRQ_LIBM_TGAMMAF_TGAMMAF_06}: If @p x is finite, not zero and not a
 *   negative integer and the magnitude of the gamma function of @p x is greater
 *   than the largest finite float, @p tgammaf() shall return @p{HUGE_VALF} with
 *   the sign of the gamma function of @p x and raise @p{FE_OVERFLOW}, when the
 *   rounding direction is to nearest.
 *   @traced_from{SRQ_LIBM_ERF_004}
 *   @traces_to{LLRQ_LIBM_TGAMMAF_TGAMMAF_01}
 *
 * @llr
 * - @llrid{LLRQ_LIBM_TGAMMAF_TGAMMAF_01}: @p tgammaf() shall call @p tgamma()
 *   once with @p x converted to a double and return its result converted to a
 *   float.
 *   @traced_from{HLRQ_LIBM_TGAMMAF_TGAMMAF_01, HLRQ_LIBM_TGAMMAF_TGAMMAF_02,
 *     HLRQ_LIBM_TGAMMAF_TGAMMAF_03, HLRQ_LIBM_TGAMMAF_TGAMMAF_04,
 *     HLRQ_LIBM_TGAMMAF_TGAMMAF_05, HLRQ_LIBM_TGAMMAF_TGAMMAF_06}
 *
 * @design
 * 1. Call @p tgamma() with the argument @p{(double) x}, and return its result
 *    converted to a float. @llrref{LLRQ_LIBM_TGAMMAF_TGAMMAF_01}
 *
 * @calls
 * - tgamma()
 */
float
tgammaf(float x)
{

	return ((float) tgamma((double) x));
}
