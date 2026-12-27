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
 * nearbyintl() of libm: x rounded to an integral value in the
 * current rounding direction, without the inexact exception.
 */

/**
 * @file
 * nearbyintl() of libm.
 */

/*
 * MISRA C:2025 Rule 21.12 deviation: nearbyintl() has to leave the flag of the
 * inexact exception as it found it, which only the functions of <fenv.h> can
 * do, as the C standard and POSIX.1-2024 ask.
 */
#include <math.h>
#include <fenv.h>
#include <stdint.h>

/**
 * @funcname nearbyintl
 *
 * @description
 * Computes x rounded to an integral value in the current rounding direction
 * without raising the inexact exception (C standard): it rounds with rintl()
 * and clears the flag of @p{FE_INEXACT} if it was clear before.
 *
 * @params
 * @table
 * @row{x, long double, [in] The argument.}
 * @endtable
 *
 * @return x rounded to an integral value in the current rounding direction.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{raised, int32_t, The flag of FE_INEXACT before the rounding: not 0 if it
 *   was set}
 * @row{r, long double, The rounded value}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBM_NEARBYINTL_NEARBYINTL_01}: If @p x is finite and not an
 *   integral value, @p nearbyintl() shall return the integral value nearest to
 *   @p x in the current rounding direction, with the sign of @p x, and leave
 *   the flag of @p{FE_INEXACT} as it was.
 *   @traced_from{SRQ_LIBM_NEAR_003}
 *   @traces_to{LLRQ_LIBM_NEARBYINTL_NEARBYINTL_01,
 *     LLRQ_LIBM_NEARBYINTL_NEARBYINTL_02}
 * - @hlrid{HLRQ_LIBM_NEARBYINTL_NEARBYINTL_02}: If @p x is an integral value,
 *   +0, -0 or an infinity, @p nearbyintl() shall return @p x.
 *   @traced_from{SRQ_LIBM_NEAR_003}
 *   @traces_to{LLRQ_LIBM_NEARBYINTL_NEARBYINTL_01}
 * - @hlrid{HLRQ_LIBM_NEARBYINTL_NEARBYINTL_03}: If @p x is a quiet NaN,
 *   @p nearbyintl() shall return a NaN.
 *   @traced_from{SRQ_LIBM_NEAR_003}
 *   @traces_to{LLRQ_LIBM_NEARBYINTL_NEARBYINTL_01}
 * - @hlrid{HLRQ_LIBM_NEARBYINTL_NEARBYINTL_04}: If @p x is a signaling NaN,
 *   @p nearbyintl() shall return a NaN and raise @p{FE_INVALID}.
 *   @traced_from{SRQ_LIBM_NEAR_003}
 *   @traces_to{LLRQ_LIBM_NEARBYINTL_NEARBYINTL_01}
 *
 * @llr
 * - @llrid{LLRQ_LIBM_NEARBYINTL_NEARBYINTL_01}: @p nearbyintl() shall call
 *   @p fetestexcept() once with @p{FE_INEXACT}, then call @p rintl() once with
 *   @p x, and return the result of @p rintl().
 *   @traced_from{HLRQ_LIBM_NEARBYINTL_NEARBYINTL_01,
 *     HLRQ_LIBM_NEARBYINTL_NEARBYINTL_02, HLRQ_LIBM_NEARBYINTL_NEARBYINTL_03,
 *     HLRQ_LIBM_NEARBYINTL_NEARBYINTL_04}
 * - @llrid{LLRQ_LIBM_NEARBYINTL_NEARBYINTL_02}: If and only if
 *   @p fetestexcept() returned 0 (the flag of @p{FE_INEXACT} was clear),
 *   @p nearbyintl() shall call @p feclearexcept() once with @p{FE_INEXACT}
 *   after @p rintl().
 *   @traced_from{HLRQ_LIBM_NEARBYINTL_NEARBYINTL_01}
 *
 * @design
 * 1. Call @p fetestexcept() with the argument @p{FE_INEXACT}, and store the
 *    result in @p raised. @llrref{LLRQ_LIBM_NEARBYINTL_NEARBYINTL_01},
 *    @llrref{LLRQ_LIBM_NEARBYINTL_NEARBYINTL_02}
 * 2. Call @p rintl() with the argument @p x, and store the result in @p r.
 *    @llrref{LLRQ_LIBM_NEARBYINTL_NEARBYINTL_01}
 * 3. If @p raised is equal to @p 0: @llrref{LLRQ_LIBM_NEARBYINTL_NEARBYINTL_02}
 *    1. Call @p feclearexcept() with the argument @p{FE_INEXACT}, and discard
 *       the result.
 * 4. Return @p r. @llrref{LLRQ_LIBM_NEARBYINTL_NEARBYINTL_01}
 *
 * @calls
 * - fetestexcept()
 * - rintl()
 * - feclearexcept()
 */
long double nearbyintl(long double x)
{
    const int32_t raised = (int32_t) fetestexcept(FE_INEXACT);
    const long double r = rintl(x);

    if (raised == 0) {
        (void) feclearexcept(FE_INEXACT);
    }
    return r;
}
