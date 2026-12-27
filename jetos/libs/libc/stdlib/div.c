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
 * Modified by Kirill Brazhnikov, 2026-12-10: imaxdiv() is added.
 *
 * Modified by Kirill Brazhnikov, 2026-12-27: the comments use the present names
 * of the libraries.
 */

/*
 * div(), ldiv(), lldiv() and imaxdiv() of libc: the quotient and the remainder
 * of the division of two signed integers.
 */

/**
 * @file
 * div(), ldiv(), lldiv() and imaxdiv() of libc.
 */

#include <stdlib.h>
#include <limits.h>
#include <inttypes.h>

/**
 * @funcname div
 *
 * @description
 * Divides two integers of type int: the quotient, truncated toward zero, and
 * the remainder, which has the sign of numer (C standard). Where the standard
 * leaves the result undefined it is defined: for denom 0 the quotient 0 and the
 * remainder numer, for INT_MIN / -1 the quotient INT_MIN and the remainder 0
 * (x86_64 would raise an exception, arm64 not).
 *
 * @params
 * @table
 * @row{numer, int, [in] The numerator.}
 * @row{denom, int, [in] The denominator.}
 * @endtable
 *
 * @return The quotient (quot) and the remainder (rem).
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{result, div_t, The value to return}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_DIV_DIV_01}: If @p denom is not 0, and @p numer is not
 *   @p{INT_MIN} or @p denom is not -1, @p div() shall return the quotient of
 *   @p numer by @p denom, truncated toward zero, in @p quot and the remainder,
 *   @p numer minus the quotient times @p denom, in @p rem.
 *   @traced_from{SRQ_LIBC_STDLIB_005}
 *   @traces_to{LLRQ_LIBC_DIV_DIV_03}
 * - @hlrid{HLRQ_LIBC_DIV_DIV_02}: If @p denom is 0, @p div() shall return 0 in
 *   @p quot and @p numer in @p rem.
 *   @traced_from{SRQ_LIBC_STDLIB_005}
 *   @traces_to{LLRQ_LIBC_DIV_DIV_01}
 * - @hlrid{HLRQ_LIBC_DIV_DIV_03}: If @p numer is @p{INT_MIN} and @p denom is
 *   -1, whose quotient is not representable, @p div() shall return @p{INT_MIN}
 *   in @p quot and 0 in @p rem.
 *   @traced_from{SRQ_LIBC_STDLIB_005}
 *   @traces_to{LLRQ_LIBC_DIV_DIV_02}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_DIV_DIV_01}: If @p denom is 0, @p div() shall return a
 *   @p{div_t} whose @p quot is 0 and whose @p rem is @p numer.
 *   @traced_from{HLRQ_LIBC_DIV_DIV_02}
 * - @llrid{LLRQ_LIBC_DIV_DIV_02}: If @p denom is -1 and @p numer is
 *   @p{INT_MIN}, @p div() shall return a @p{div_t} whose @p quot is @p{INT_MIN}
 *   and whose @p rem is 0.
 *   @traced_from{HLRQ_LIBC_DIV_DIV_03}
 * - @llrid{LLRQ_LIBC_DIV_DIV_03}: If @p denom is not 0, and @p numer is not
 *   @p{INT_MIN} or @p denom is not -1, @p div() shall return a @p{div_t} whose
 *   @p quot is @p{numer / denom} and whose @p rem is @p{numer % denom}.
 *   @traced_from{HLRQ_LIBC_DIV_DIV_01}
 *
 * @design
 * 1. If @p denom is equal to @p 0: @llrref{LLRQ_LIBC_DIV_DIV_01}
 *    1. Set @p result.quot to @p 0.
 *    2. Set @p result.rem to @p numer.
 * 2. Otherwise, if @p numer is equal to @p{INT_MIN} and @p denom is equal to
 *    @p{-1}: @llrref{LLRQ_LIBC_DIV_DIV_02}
 *    1. Set @p result.quot to @p{INT_MIN}.
 *    2. Set @p result.rem to @p 0.
 * 3. Otherwise: @llrref{LLRQ_LIBC_DIV_DIV_03}
 *    1. Set @p result.quot to @p{numer / denom}.
 *    2. Set @p result.rem to @p{numer % denom}.
 * 4. Return @p result. @llrref{LLRQ_LIBC_DIV_DIV_01},
 *    @llrref{LLRQ_LIBC_DIV_DIV_02}, @llrref{LLRQ_LIBC_DIV_DIV_03}
 *
 * @calls
 * None.
 */
div_t div(int numer, int denom)
{
    div_t result;

    if (denom == 0) {
        result.quot = 0;
        result.rem = numer;
    } else if ((numer == INT_MIN) && (denom == -1)) {
        result.quot = INT_MIN;
        result.rem = 0;
    } else {
        result.quot = numer / denom;
        result.rem = numer % denom;
    }
    return result;
}

/**
 * @funcname ldiv
 *
 * @description
 * Divides two integers of type long: the quotient, truncated toward zero, and
 * the remainder, which has the sign of numer (C standard). Where the standard
 * leaves the result undefined it is defined: for denom 0 the quotient 0 and the
 * remainder numer, for LONG_MIN / -1 the quotient LONG_MIN and the remainder 0
 * (x86_64 would raise an exception, arm64 not).
 *
 * @params
 * @table
 * @row{numer, long, [in] The numerator.}
 * @row{denom, long, [in] The denominator.}
 * @endtable
 *
 * @return The quotient (quot) and the remainder (rem).
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{result, ldiv_t, The value to return}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_DIV_LDIV_01}: If @p denom is not 0, and @p numer is not
 *   @p{LONG_MIN} or @p denom is not -1, @p ldiv() shall return the quotient of
 *   @p numer by @p denom, truncated toward zero, in @p quot and the remainder,
 *   @p numer minus the quotient times @p denom, in @p rem.
 *   @traced_from{SRQ_LIBC_STDLIB_006}
 *   @traces_to{LLRQ_LIBC_DIV_LDIV_03}
 * - @hlrid{HLRQ_LIBC_DIV_LDIV_02}: If @p denom is 0, @p ldiv() shall return 0
 *   in @p quot and @p numer in @p rem.
 *   @traced_from{SRQ_LIBC_STDLIB_006}
 *   @traces_to{LLRQ_LIBC_DIV_LDIV_01}
 * - @hlrid{HLRQ_LIBC_DIV_LDIV_03}: If @p numer is @p{LONG_MIN} and @p denom is
 *   -1, whose quotient is not representable, @p ldiv() shall return
 *   @p{LONG_MIN} in @p quot and 0 in @p rem.
 *   @traced_from{SRQ_LIBC_STDLIB_006}
 *   @traces_to{LLRQ_LIBC_DIV_LDIV_02}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_DIV_LDIV_01}: If @p denom is 0, @p ldiv() shall return a
 *   @p{ldiv_t} whose @p quot is 0 and whose @p rem is @p numer.
 *   @traced_from{HLRQ_LIBC_DIV_LDIV_02}
 * - @llrid{LLRQ_LIBC_DIV_LDIV_02}: If @p denom is -1 and @p numer is
 *   @p{LONG_MIN}, @p ldiv() shall return a @p{ldiv_t} whose @p quot is
 *   @p{LONG_MIN} and whose @p rem is 0.
 *   @traced_from{HLRQ_LIBC_DIV_LDIV_03}
 * - @llrid{LLRQ_LIBC_DIV_LDIV_03}: If @p denom is not 0, and @p numer is not
 *   @p{LONG_MIN} or @p denom is not -1, @p ldiv() shall return a @p{ldiv_t}
 *   whose @p quot is @p{numer / denom} and whose @p rem is @p{numer % denom}.
 *   @traced_from{HLRQ_LIBC_DIV_LDIV_01}
 *
 * @design
 * 1. If @p denom is equal to @p 0: @llrref{LLRQ_LIBC_DIV_LDIV_01}
 *    1. Set @p result.quot to @p 0.
 *    2. Set @p result.rem to @p numer.
 * 2. Otherwise, if @p numer is equal to @p{LONG_MIN} and @p denom is equal to
 *    @p{-1}: @llrref{LLRQ_LIBC_DIV_LDIV_02}
 *    1. Set @p result.quot to @p{LONG_MIN}.
 *    2. Set @p result.rem to @p 0.
 * 3. Otherwise: @llrref{LLRQ_LIBC_DIV_LDIV_03}
 *    1. Set @p result.quot to @p{numer / denom}.
 *    2. Set @p result.rem to @p{numer % denom}.
 * 4. Return @p result. @llrref{LLRQ_LIBC_DIV_LDIV_01},
 *    @llrref{LLRQ_LIBC_DIV_LDIV_02}, @llrref{LLRQ_LIBC_DIV_LDIV_03}
 *
 * @calls
 * None.
 */
ldiv_t ldiv(long numer, long denom)
{
    ldiv_t result;

    if (denom == 0) {
        result.quot = 0;
        result.rem = numer;
    } else if ((numer == LONG_MIN) && (denom == -1)) {
        result.quot = LONG_MIN;
        result.rem = 0;
    } else {
        result.quot = numer / denom;
        result.rem = numer % denom;
    }
    return result;
}

/**
 * @funcname lldiv
 *
 * @description
 * Divides two integers of type long long: the quotient, truncated toward zero,
 * and the remainder, which has the sign of numer (C standard). Where the
 * standard leaves the result undefined it is defined: for denom 0 the quotient
 * 0 and the remainder numer, for LLONG_MIN / -1 the quotient LLONG_MIN and the
 * remainder 0 (x86_64 would raise an exception, arm64 not).
 *
 * @params
 * @table
 * @row{numer, long long, [in] The numerator.}
 * @row{denom, long long, [in] The denominator.}
 * @endtable
 *
 * @return The quotient (quot) and the remainder (rem).
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{result, lldiv_t, The value to return}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_DIV_LLDIV_01}: If @p denom is not 0, and @p numer is not
 *   @p{LLONG_MIN} or @p denom is not -1, @p lldiv() shall return the quotient
 *   of @p numer by @p denom, truncated toward zero, in @p quot and the
 *   remainder, @p numer minus the quotient times @p denom, in @p rem.
 *   @traced_from{SRQ_LIBC_STDLIB_006}
 *   @traces_to{LLRQ_LIBC_DIV_LLDIV_03}
 * - @hlrid{HLRQ_LIBC_DIV_LLDIV_02}: If @p denom is 0, @p lldiv() shall return 0
 *   in @p quot and @p numer in @p rem.
 *   @traced_from{SRQ_LIBC_STDLIB_006}
 *   @traces_to{LLRQ_LIBC_DIV_LLDIV_01}
 * - @hlrid{HLRQ_LIBC_DIV_LLDIV_03}: If @p numer is @p{LLONG_MIN} and @p denom
 *   is -1, whose quotient is not representable, @p lldiv() shall return
 *   @p{LLONG_MIN} in @p quot and 0 in @p rem.
 *   @traced_from{SRQ_LIBC_STDLIB_006}
 *   @traces_to{LLRQ_LIBC_DIV_LLDIV_02}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_DIV_LLDIV_01}: If @p denom is 0, @p lldiv() shall return a
 *   @p{lldiv_t} whose @p quot is 0 and whose @p rem is @p numer.
 *   @traced_from{HLRQ_LIBC_DIV_LLDIV_02}
 * - @llrid{LLRQ_LIBC_DIV_LLDIV_02}: If @p denom is -1 and @p numer is
 *   @p{LLONG_MIN}, @p lldiv() shall return a @p{lldiv_t} whose @p quot is
 *   @p{LLONG_MIN} and whose @p rem is 0.
 *   @traced_from{HLRQ_LIBC_DIV_LLDIV_03}
 * - @llrid{LLRQ_LIBC_DIV_LLDIV_03}: If @p denom is not 0, and @p numer is not
 *   @p{LLONG_MIN} or @p denom is not -1, @p lldiv() shall return a @p{lldiv_t}
 *   whose @p quot is @p{numer / denom} and whose @p rem is @p{numer % denom}.
 *   @traced_from{HLRQ_LIBC_DIV_LLDIV_01}
 *
 * @design
 * 1. If @p denom is equal to @p 0: @llrref{LLRQ_LIBC_DIV_LLDIV_01}
 *    1. Set @p result.quot to @p 0.
 *    2. Set @p result.rem to @p numer.
 * 2. Otherwise, if @p numer is equal to @p{LLONG_MIN} and @p denom is equal to
 *    @p{-1}: @llrref{LLRQ_LIBC_DIV_LLDIV_02}
 *    1. Set @p result.quot to @p{LLONG_MIN}.
 *    2. Set @p result.rem to @p 0.
 * 3. Otherwise: @llrref{LLRQ_LIBC_DIV_LLDIV_03}
 *    1. Set @p result.quot to @p{numer / denom}.
 *    2. Set @p result.rem to @p{numer % denom}.
 * 4. Return @p result. @llrref{LLRQ_LIBC_DIV_LLDIV_01},
 *    @llrref{LLRQ_LIBC_DIV_LLDIV_02}, @llrref{LLRQ_LIBC_DIV_LLDIV_03}
 *
 * @calls
 * None.
 */
lldiv_t lldiv(long long numer, long long denom)
{
    lldiv_t result;

    if (denom == 0) {
        result.quot = 0;
        result.rem = numer;
    } else if ((numer == LLONG_MIN) && (denom == -1)) {
        result.quot = LLONG_MIN;
        result.rem = 0;
    } else {
        result.quot = numer / denom;
        result.rem = numer % denom;
    }
    return result;
}

/**
 * @funcname imaxdiv
 *
 * @description
 * Divides two integers of type intmax_t: the quotient, truncated toward zero,
 * and the remainder, which has the sign of numer (C standard). Where the
 * standard leaves the result undefined it is defined: for denom 0 the quotient
 * 0 and the remainder numer, for INTMAX_MIN / -1 the quotient INTMAX_MIN and
 * the remainder 0 (x86_64 would raise an exception, arm64 not).
 *
 * @params
 * @table
 * @row{numer, intmax_t, [in] The numerator.}
 * @row{denom, intmax_t, [in] The denominator.}
 * @endtable
 *
 * @return The quotient (quot) and the remainder (rem).
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{result, imaxdiv_t, The value to return}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_DIV_IMAXDIV_01}: If @p denom is not 0, and @p numer is not
 *   @p{INTMAX_MIN} or @p denom is not -1, @p imaxdiv() shall return the
 *   quotient of @p numer by @p denom, truncated toward zero, in @p quot and the
 *   remainder, @p numer minus the quotient times @p denom, in @p rem.
 *   @traced_from{SRQ_LIBC_INTTYPES_002}
 *   @traces_to{LLRQ_LIBC_DIV_IMAXDIV_03}
 * - @hlrid{HLRQ_LIBC_DIV_IMAXDIV_02}: If @p denom is 0, @p imaxdiv() shall
 *   return 0 in @p quot and @p numer in @p rem.
 *   @traced_from{SRQ_LIBC_INTTYPES_002}
 *   @traces_to{LLRQ_LIBC_DIV_IMAXDIV_01}
 * - @hlrid{HLRQ_LIBC_DIV_IMAXDIV_03}: If @p numer is @p{INTMAX_MIN} and
 *   @p denom is -1, whose quotient is not representable, @p imaxdiv() shall
 *   return @p{INTMAX_MIN} in @p quot and 0 in @p rem.
 *   @traced_from{SRQ_LIBC_INTTYPES_002}
 *   @traces_to{LLRQ_LIBC_DIV_IMAXDIV_02}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_DIV_IMAXDIV_01}: If @p denom is 0, @p imaxdiv() shall
 *   return a @p{imaxdiv_t} whose @p quot is 0 and whose @p rem is @p numer.
 *   @traced_from{HLRQ_LIBC_DIV_IMAXDIV_02}
 * - @llrid{LLRQ_LIBC_DIV_IMAXDIV_02}: If @p denom is -1 and @p numer is
 *   @p{INTMAX_MIN}, @p imaxdiv() shall return a @p{imaxdiv_t} whose @p quot is
 *   @p{INTMAX_MIN} and whose @p rem is 0.
 *   @traced_from{HLRQ_LIBC_DIV_IMAXDIV_03}
 * - @llrid{LLRQ_LIBC_DIV_IMAXDIV_03}: If @p denom is not 0, and @p numer is not
 *   @p{INTMAX_MIN} or @p denom is not -1, @p imaxdiv() shall return a
 *   @p{imaxdiv_t} whose @p quot is @p{numer / denom} and whose @p rem is
 *   @p{numer % denom}.
 *   @traced_from{HLRQ_LIBC_DIV_IMAXDIV_01}
 *
 * @design
 * 1. If @p denom is equal to @p 0: @llrref{LLRQ_LIBC_DIV_IMAXDIV_01}
 *    1. Set @p result.quot to @p 0.
 *    2. Set @p result.rem to @p numer.
 * 2. Otherwise, if @p numer is equal to @p{INTMAX_MIN} and @p denom is equal to
 *    @p{-1}: @llrref{LLRQ_LIBC_DIV_IMAXDIV_02}
 *    1. Set @p result.quot to @p{INTMAX_MIN}.
 *    2. Set @p result.rem to @p 0.
 * 3. Otherwise: @llrref{LLRQ_LIBC_DIV_IMAXDIV_03}
 *    1. Set @p result.quot to @p{numer / denom}.
 *    2. Set @p result.rem to @p{numer % denom}.
 * 4. Return @p result. @llrref{LLRQ_LIBC_DIV_IMAXDIV_01},
 *    @llrref{LLRQ_LIBC_DIV_IMAXDIV_02}, @llrref{LLRQ_LIBC_DIV_IMAXDIV_03}
 *
 * @calls
 * None.
 */
imaxdiv_t imaxdiv(intmax_t numer, intmax_t denom)
{
    imaxdiv_t result;

    if (denom == 0) {
        result.quot = 0;
        result.rem = numer;
    } else if ((numer == INTMAX_MIN) && (denom == -1)) {
        result.quot = INTMAX_MIN;
        result.rem = 0;
    } else {
        result.quot = numer / denom;
        result.rem = numer % denom;
    }
    return result;
}
