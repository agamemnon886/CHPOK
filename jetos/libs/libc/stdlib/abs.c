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
 * Modified by Kirill Brazhnikov, 2026-12-10: imaxabs() is added.
 *
 * Modified by Kirill Brazhnikov, 2026-12-27: the comments use the present names
 * of the libraries.
 */

/*
 * abs(), labs(), llabs() and imaxabs() of libc: the absolute values of the
 * signed integers.
 */

/**
 * @file
 * abs(), labs(), llabs() and imaxabs() of libc.
 */

#include <stdlib.h>
#include <limits.h>
#include <inttypes.h>

/**
 * @funcname abs
 *
 * @description
 * Gives the absolute value of an int (C standard); the absolute value of
 * INT_MIN, which is not representable, is INT_MIN itself.
 *
 * @params
 * @table
 * @row{i, int, [in] The integer.}
 * @endtable
 *
 * @return The absolute value of i, or INT_MIN if i is INT_MIN.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{result, int, The value to return}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_ABS_ABS_01}: If @p i is greater than or equal to 0,
 *   @p abs() shall return @p i.
 *   @traced_from{SRQ_LIBC_STDLIB_003}
 *   @traces_to{LLRQ_LIBC_ABS_ABS_02}
 * - @hlrid{HLRQ_LIBC_ABS_ABS_02}: If @p i is less than 0 and greater than
 *   @p{INT_MIN}, @p abs() shall return @p{-i}.
 *   @traced_from{SRQ_LIBC_STDLIB_003}
 *   @traces_to{LLRQ_LIBC_ABS_ABS_01}
 * - @hlrid{HLRQ_LIBC_ABS_ABS_03}: If @p i is @p{INT_MIN}, whose absolute value
 *   is not representable, @p abs() shall return @p{INT_MIN}.
 *   @traced_from{SRQ_LIBC_STDLIB_003}
 *   @traces_to{LLRQ_LIBC_ABS_ABS_02}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_ABS_ABS_01}: If @p i is less than 0 and is not equal to
 *   @p{INT_MIN}, @p abs() shall return @p{-i}.
 *   @traced_from{HLRQ_LIBC_ABS_ABS_02}
 * - @llrid{LLRQ_LIBC_ABS_ABS_02}: If @p i is greater than or equal to 0, or is
 *   equal to @p{INT_MIN}, @p abs() shall return @p i.
 *   @traced_from{HLRQ_LIBC_ABS_ABS_01, HLRQ_LIBC_ABS_ABS_03}
 *
 * @design
 * 1. Set @p result to @p i. @llrref{LLRQ_LIBC_ABS_ABS_02}
 * 2. If @p i is less than @p 0 and @p i is not equal to @p{INT_MIN}:
 *    @llrref{LLRQ_LIBC_ABS_ABS_01}
 *    1. Set @p result to @p{-i}.
 * 3. Return @p result. @llrref{LLRQ_LIBC_ABS_ABS_01},
 *    @llrref{LLRQ_LIBC_ABS_ABS_02}
 *
 * @calls
 * None.
 */
int abs(int i)
{
    int result = i;

    if ((i < 0) && (i != INT_MIN)) {
        result = -i;
    }
    return result;
}

/**
 * @funcname labs
 *
 * @description
 * Gives the absolute value of a long (C standard); the absolute value of
 * LONG_MIN, which is not representable, is LONG_MIN itself.
 *
 * @params
 * @table
 * @row{i, long, [in] The integer.}
 * @endtable
 *
 * @return The absolute value of i, or LONG_MIN if i is LONG_MIN.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{result, long, The value to return}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_ABS_LABS_01}: If @p i is greater than or equal to 0,
 *   @p labs() shall return @p i.
 *   @traced_from{SRQ_LIBC_STDLIB_004}
 *   @traces_to{LLRQ_LIBC_ABS_LABS_02}
 * - @hlrid{HLRQ_LIBC_ABS_LABS_02}: If @p i is less than 0 and greater than
 *   @p{LONG_MIN}, @p labs() shall return @p{-i}.
 *   @traced_from{SRQ_LIBC_STDLIB_004}
 *   @traces_to{LLRQ_LIBC_ABS_LABS_01}
 * - @hlrid{HLRQ_LIBC_ABS_LABS_03}: If @p i is @p{LONG_MIN}, whose absolute
 *   value is not representable, @p labs() shall return @p{LONG_MIN}.
 *   @traced_from{SRQ_LIBC_STDLIB_004}
 *   @traces_to{LLRQ_LIBC_ABS_LABS_02}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_ABS_LABS_01}: If @p i is less than 0 and is not equal to
 *   @p{LONG_MIN}, @p labs() shall return @p{-i}.
 *   @traced_from{HLRQ_LIBC_ABS_LABS_02}
 * - @llrid{LLRQ_LIBC_ABS_LABS_02}: If @p i is greater than or equal to 0, or is
 *   equal to @p{LONG_MIN}, @p labs() shall return @p i.
 *   @traced_from{HLRQ_LIBC_ABS_LABS_01, HLRQ_LIBC_ABS_LABS_03}
 *
 * @design
 * 1. Set @p result to @p i. @llrref{LLRQ_LIBC_ABS_LABS_02}
 * 2. If @p i is less than @p 0 and @p i is not equal to @p{LONG_MIN}:
 *    @llrref{LLRQ_LIBC_ABS_LABS_01}
 *    1. Set @p result to @p{-i}.
 * 3. Return @p result. @llrref{LLRQ_LIBC_ABS_LABS_01},
 *    @llrref{LLRQ_LIBC_ABS_LABS_02}
 *
 * @calls
 * None.
 */
long labs(long i)
{
    long result = i;

    if ((i < 0) && (i != LONG_MIN)) {
        result = -i;
    }
    return result;
}

/**
 * @funcname llabs
 *
 * @description
 * Gives the absolute value of a long long (C standard); the absolute value of
 * LLONG_MIN, which is not representable, is LLONG_MIN itself.
 *
 * @params
 * @table
 * @row{i, long long, [in] The integer.}
 * @endtable
 *
 * @return The absolute value of i, or LLONG_MIN if i is LLONG_MIN.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{result, long long, The value to return}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_ABS_LLABS_01}: If @p i is greater than or equal to 0,
 *   @p llabs() shall return @p i.
 *   @traced_from{SRQ_LIBC_STDLIB_004}
 *   @traces_to{LLRQ_LIBC_ABS_LLABS_02}
 * - @hlrid{HLRQ_LIBC_ABS_LLABS_02}: If @p i is less than 0 and greater than
 *   @p{LLONG_MIN}, @p llabs() shall return @p{-i}.
 *   @traced_from{SRQ_LIBC_STDLIB_004}
 *   @traces_to{LLRQ_LIBC_ABS_LLABS_01}
 * - @hlrid{HLRQ_LIBC_ABS_LLABS_03}: If @p i is @p{LLONG_MIN}, whose absolute
 *   value is not representable, @p llabs() shall return @p{LLONG_MIN}.
 *   @traced_from{SRQ_LIBC_STDLIB_004}
 *   @traces_to{LLRQ_LIBC_ABS_LLABS_02}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_ABS_LLABS_01}: If @p i is less than 0 and is not equal to
 *   @p{LLONG_MIN}, @p llabs() shall return @p{-i}.
 *   @traced_from{HLRQ_LIBC_ABS_LLABS_02}
 * - @llrid{LLRQ_LIBC_ABS_LLABS_02}: If @p i is greater than or equal to 0, or
 *   is equal to @p{LLONG_MIN}, @p llabs() shall return @p i.
 *   @traced_from{HLRQ_LIBC_ABS_LLABS_01, HLRQ_LIBC_ABS_LLABS_03}
 *
 * @design
 * 1. Set @p result to @p i. @llrref{LLRQ_LIBC_ABS_LLABS_02}
 * 2. If @p i is less than @p 0 and @p i is not equal to @p{LLONG_MIN}:
 *    @llrref{LLRQ_LIBC_ABS_LLABS_01}
 *    1. Set @p result to @p{-i}.
 * 3. Return @p result. @llrref{LLRQ_LIBC_ABS_LLABS_01},
 *    @llrref{LLRQ_LIBC_ABS_LLABS_02}
 *
 * @calls
 * None.
 */
long long llabs(long long i)
{
    long long result = i;

    if ((i < 0) && (i != LLONG_MIN)) {
        result = -i;
    }
    return result;
}

/**
 * @funcname imaxabs
 *
 * @description
 * Gives the absolute value of an intmax_t (C standard); the absolute value of
 * INTMAX_MIN, which is not representable, is INTMAX_MIN itself.
 *
 * @params
 * @table
 * @row{j, intmax_t, [in] The integer.}
 * @endtable
 *
 * @return The absolute value of j, or INTMAX_MIN if j is INTMAX_MIN.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{result, intmax_t, The value to return}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_ABS_IMAXABS_01}: If @p j is greater than or equal to 0,
 *   @p imaxabs() shall return @p j.
 *   @traced_from{SRQ_LIBC_INTTYPES_001}
 *   @traces_to{LLRQ_LIBC_ABS_IMAXABS_02}
 * - @hlrid{HLRQ_LIBC_ABS_IMAXABS_02}: If @p j is less than 0 and greater than
 *   @p{INTMAX_MIN}, @p imaxabs() shall return @p{-j}.
 *   @traced_from{SRQ_LIBC_INTTYPES_001}
 *   @traces_to{LLRQ_LIBC_ABS_IMAXABS_01}
 * - @hlrid{HLRQ_LIBC_ABS_IMAXABS_03}: If @p j is @p{INTMAX_MIN}, whose absolute
 *   value is not representable, @p imaxabs() shall return @p{INTMAX_MIN}.
 *   @traced_from{SRQ_LIBC_INTTYPES_001}
 *   @traces_to{LLRQ_LIBC_ABS_IMAXABS_02}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_ABS_IMAXABS_01}: If @p j is less than 0 and is not equal
 *   to @p{INTMAX_MIN}, @p imaxabs() shall return @p{-j}.
 *   @traced_from{HLRQ_LIBC_ABS_IMAXABS_02}
 * - @llrid{LLRQ_LIBC_ABS_IMAXABS_02}: If @p j is greater than or equal to 0, or
 *   is equal to @p{INTMAX_MIN}, @p imaxabs() shall return @p j.
 *   @traced_from{HLRQ_LIBC_ABS_IMAXABS_01, HLRQ_LIBC_ABS_IMAXABS_03}
 *
 * @design
 * 1. Set @p result to @p j. @llrref{LLRQ_LIBC_ABS_IMAXABS_02}
 * 2. If @p j is less than @p 0 and @p j is not equal to @p{INTMAX_MIN}:
 *    @llrref{LLRQ_LIBC_ABS_IMAXABS_01}
 *    1. Set @p result to @p{-j}.
 * 3. Return @p result. @llrref{LLRQ_LIBC_ABS_IMAXABS_01},
 *    @llrref{LLRQ_LIBC_ABS_IMAXABS_02}
 *
 * @calls
 * None.
 */
intmax_t imaxabs(intmax_t j)
{
    intmax_t result = j;

    if ((j < 0) && (j != INTMAX_MIN)) {
        result = -j;
    }
    return result;
}
