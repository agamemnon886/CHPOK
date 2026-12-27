/*
 * Copyright (C) 2026 Kirill Brazhnikov <agamemnon886@gmail.com>
 *
 * Redistribution and use in source and binary forms, with or without
 * modification, are permitted provided that the following conditions
 * are met:
 *
 * 1. Redistributions of source code must retain the above copyright
 *    notice, this list of conditions and the following disclaimer.
 *
 * 2. Redistributions in binary form must reproduce the above copyright
 *    notice, this list of conditions and the following disclaimer in the
 *    documentation and/or other materials provided with the distribution.
 *
 * THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS
 * "AS IS" AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT
 * LIMITED TO, THE IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR
 * A PARTICULAR PURPOSE ARE DISCLAIMED. IN NO EVENT SHALL THE COPYRIGHT
 * HOLDER OR CONTRIBUTORS BE LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL,
 * SPECIAL, EXEMPLARY, OR CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT
 * LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES; LOSS OF USE,
 * DATA, OR PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY
 * THEORY OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT
 * (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE
 * OF THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
 *
 * Modified by Kirill Brazhnikov, 2026-12-27: the comments use the present names
 * of the libraries.
 */

/*
 * ldexpl() of libm: x multiplied by 2 raised to the power n.
 */

/**
 * @file
 * ldexpl() of libm.
 */

#include <math.h>

/**
 * @funcname ldexpl
 *
 * @description
 * Computes x multiplied by 2 raised to the power n (C standard). With a radix
 * of 2, it is scalbnl(): it calls it.
 *
 * @params
 * @table
 * @row{x, long double, [in] The argument.}
 * @row{n, int, [in] The power of 2.}
 * @endtable
 *
 * @return x multiplied by 2 raised to the power n.
 *
 * @globals
 * None.
 *
 * @locals
 * None.
 *
 * @hlr
 * - @hlrid{HLRQ_LIBM_LDEXPL_LDEXPL_01}: If @p x is finite and not zero and the
 *   magnitude of @p x multiplied by 2 raised to the power @p n is not greater
 *   than the largest finite long double, @p ldexpl() shall return @p x
 *   multiplied by 2 raised to the power @p n, rounded to a long double in the
 *   current rounding direction.
 *   @traced_from{SRQ_LIBM_EXP_006}
 *   @traces_to{LLRQ_LIBM_LDEXPL_LDEXPL_01}
 * - @hlrid{HLRQ_LIBM_LDEXPL_LDEXPL_02}: If @p x is +0 or -0, @p ldexpl() shall
 *   return @p x.
 *   @traced_from{SRQ_LIBM_EXP_006}
 *   @traces_to{LLRQ_LIBM_LDEXPL_LDEXPL_01}
 * - @hlrid{HLRQ_LIBM_LDEXPL_LDEXPL_03}: If @p x is an infinity, @p ldexpl()
 *   shall return @p x.
 *   @traced_from{SRQ_LIBM_EXP_006}
 *   @traces_to{LLRQ_LIBM_LDEXPL_LDEXPL_01}
 * - @hlrid{HLRQ_LIBM_LDEXPL_LDEXPL_04}: If @p x is a NaN, @p ldexpl() shall
 *   return a NaN.
 *   @traced_from{SRQ_LIBM_EXP_006}
 *   @traces_to{LLRQ_LIBM_LDEXPL_LDEXPL_01}
 * - @hlrid{HLRQ_LIBM_LDEXPL_LDEXPL_05}: If @p x is finite and not zero and the
 *   magnitude of @p x multiplied by 2 raised to the power @p n is greater than
 *   the largest finite long double, @p ldexpl() shall return @p{HUGE_VALL} with
 *   the sign of @p x and raise @p{FE_OVERFLOW}, when the rounding direction is
 *   to nearest.
 *   @traced_from{SRQ_LIBM_EXP_006}
 *   @traces_to{LLRQ_LIBM_LDEXPL_LDEXPL_01}
 *
 * @llr
 * - @llrid{LLRQ_LIBM_LDEXPL_LDEXPL_01}: @p ldexpl() shall call @p scalbnl()
 *   once with @p x and @p n and return its result.
 *   @traced_from{HLRQ_LIBM_LDEXPL_LDEXPL_01, HLRQ_LIBM_LDEXPL_LDEXPL_02,
 *     HLRQ_LIBM_LDEXPL_LDEXPL_03, HLRQ_LIBM_LDEXPL_LDEXPL_04,
 *     HLRQ_LIBM_LDEXPL_LDEXPL_05}
 *
 * @design
 * 1. Call @p scalbnl() with the arguments @p x and @p n, and return its result.
 *    @llrref{LLRQ_LIBM_LDEXPL_LDEXPL_01}
 *
 * @calls
 * - scalbnl()
 */
long double ldexpl(long double x, int n)
{
    return scalbnl(x, n);
}
