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
 * llrintf() of libm: x rounded to the nearest integral value
 * in the current rounding direction, as a long long.
 */

/**
 * @file
 * llrintf() of libm.
 */

/*
 * MISRA C:2025 Rule 21.12 deviation: llrintf() raises the invalid exception for
 * a value that it can't convert, which only the functions of <fenv.h> can do,
 * as the C standard and POSIX.1-2024 ask.
 */
#include <math.h>
#include <fenv.h>
#include <limits.h>
#include "math_private.h"

/**
 * @funcname llrintf
 *
 * @description
 * Computes x rounded to the nearest integral value in the current rounding
 * direction, as a long long (C standard), or @p{LLONG_MIN} with the invalid
 * exception if that value is a NaN, an infinity or outside the 64-bit range: it
 * rounds with rintf() and converts the value if it is in range.
 *
 * @params
 * @table
 * @row{x, float, [in] The argument.}
 * @endtable
 *
 * @return x rounded to an integral value, or @p{LLONG_MIN}.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{r, float, The rounded value}
 * @row{result, long long, The value to return}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBM_LLRINTF_LLRINTF_01}: If @p x is an integral value at least
 *   -2 raised to the power 63 and less than 2 raised to the power 63,
 *   @p llrintf() shall return @p x.
 *   @traced_from{SRQ_LIBM_NEAR_006}
 *   @traces_to{LLRQ_LIBM_LLRINTF_LLRINTF_01, LLRQ_LIBM_LLRINTF_LLRINTF_02}
 * - @hlrid{HLRQ_LIBM_LLRINTF_LLRINTF_02}: If @p x is finite and not an integral
 *   value and the integral value nearest to @p x in the current rounding
 *   direction is at least -2 raised to the power 63 and less than 2 raised to
 *   the power 63, @p llrintf() shall return that integral value and raise
 *   @p{FE_INEXACT}.
 *   @traced_from{SRQ_LIBM_NEAR_006}
 *   @traces_to{LLRQ_LIBM_LLRINTF_LLRINTF_01, LLRQ_LIBM_LLRINTF_LLRINTF_02}
 * - @hlrid{HLRQ_LIBM_LLRINTF_LLRINTF_03}: If @p x is a NaN or an infinity, or
 *   the integral value nearest to @p x in the current rounding direction is
 *   less than -2 raised to the power 63 or at least 2 raised to the power 63,
 *   @p llrintf() shall return @p{LLONG_MIN} and raise @p{FE_INVALID}.
 *   @traced_from{SRQ_LIBM_NEAR_006}
 *   @traces_to{LLRQ_LIBM_LLRINTF_LLRINTF_01, LLRQ_LIBM_LLRINTF_LLRINTF_03}
 *
 * @llr
 * - @llrid{LLRQ_LIBM_LLRINTF_LLRINTF_01}: @p llrintf() shall call @p rintf()
 *   once with @p x and set @p r to its result.
 *   @traced_from{HLRQ_LIBM_LLRINTF_LLRINTF_01, HLRQ_LIBM_LLRINTF_LLRINTF_02,
 *     HLRQ_LIBM_LLRINTF_LLRINTF_03}
 * - @llrid{LLRQ_LIBM_LLRINTF_LLRINTF_02}: If @p r, converted to a double, is at
 *   least @p{-LIBM_INT64_LIMIT} and less than @p{LIBM_INT64_LIMIT},
 *   @p llrintf() shall return @p r converted to @p{long long}.
 *   @traced_from{HLRQ_LIBM_LLRINTF_LLRINTF_01, HLRQ_LIBM_LLRINTF_LLRINTF_02}
 * - @llrid{LLRQ_LIBM_LLRINTF_LLRINTF_03}: If @p r, converted to a double, is
 *   less than @p{-LIBM_INT64_LIMIT}, at least @p{LIBM_INT64_LIMIT} or a NaN,
 *   @p llrintf() shall call @p feraiseexcept() once with @p{FE_INVALID} and
 *   return @p{LLONG_MIN}.
 *   @traced_from{HLRQ_LIBM_LLRINTF_LLRINTF_03}
 *
 * @design
 * 1. Call @p rintf() with the argument @p x, and store the result in @p r.
 *    @llrref{LLRQ_LIBM_LLRINTF_LLRINTF_01}
 * 2. Set @p result to @p{LLONG_MIN}. @llrref{LLRQ_LIBM_LLRINTF_LLRINTF_03}
 * 3. If @p{(double) r} is greater than or equal to @p{-LIBM_INT64_LIMIT} and
 *    @p{(double) r} is less than @p{LIBM_INT64_LIMIT}:
 *    @llrref{LLRQ_LIBM_LLRINTF_LLRINTF_02}
 *    1. Set @p result to @p{(long long) r}.
 * 4. Otherwise: @llrref{LLRQ_LIBM_LLRINTF_LLRINTF_03}
 *    1. Call @p feraiseexcept() with the argument @p{FE_INVALID}, and discard
 *       the result.
 * 5. Return @p result. @llrref{LLRQ_LIBM_LLRINTF_LLRINTF_02},
 *    @llrref{LLRQ_LIBM_LLRINTF_LLRINTF_03}
 *
 * @calls
 * - rintf()
 * - feraiseexcept()
 */
long long llrintf(float x)
{
    const float r = rintf(x);
    long long result = LLONG_MIN;

    if (((double) r >= -LIBM_INT64_LIMIT) && ((double) r < LIBM_INT64_LIMIT)) {
        result = (long long) r;
    } else {
        (void) feraiseexcept(FE_INVALID);
    }
    return result;
}
