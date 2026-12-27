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
 * Modified by Kirill Brazhnikov, 2026-12-11: atof() is added.
 *
 * Modified by Kirill Brazhnikov, 2026-12-27: the comments use the present names
 * of the libraries.
 */

/*
 * atoi(), atol(), atoll() and atof() of libc: the conversion of
 * the decimal integer, or of the number, at the start of a string.
 */

/**
 * @file
 * atoi(), atol(), atoll() and atof() of libc.
 */

#include <stdlib.h>
#include <errno.h>
#include <limits.h>

/*
 * MISRA C:2025 Rule 22.8 and Rule 22.9 deviation (this file): the functions
 * keep errno unchanged, as their requirements say: they save errno before
 * they call strtol(), strtoll() or strtod() and set it back after, instead
 * of setting it to 0 and testing it; a number out of range gives the limit
 * of the type, or HUGE_VAL, which the value returned shows.
 */

/**
 * @funcname atoi
 *
 * @description
 * Converts the decimal integer at the start of a string, after its white space,
 * to an int, as strtol() does in base 10 (C standard), without changing errno;
 * an integer out of the range of an int gives INT_MIN or INT_MAX.
 *
 * @params
 * @table
 * @row{str, const char *, [in] The string.}
 * @endtable
 *
 * @return The value of the integer, INT_MIN or INT_MAX if it is out of range,
 * or 0 if there is none.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{saved, int, The value of errno before the call}
 * @row{value, long, The result of strtol()}
 * @row{result, int, The value to return}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_ATOI_ATOI_01}: If @p str holds, after its leading
 *   white-space bytes, a decimal integer (an optional @p{'+'} or @p{'-'} and
 *   the digits) from @p{INT_MIN} to @p{INT_MAX}, @p atoi() shall return its
 *   value.
 *   @traced_from{SRQ_LIBC_STDLIB_008}
 *   @traces_to{LLRQ_LIBC_ATOI_ATOI_01, LLRQ_LIBC_ATOI_ATOI_04}
 * - @hlrid{HLRQ_LIBC_ATOI_ATOI_02}: If @p str holds, after its leading
 *   white-space bytes, a decimal integer greater than @p{INT_MAX}, @p atoi()
 *   shall return @p{INT_MAX}.
 *   @traced_from{SRQ_LIBC_STDLIB_008}
 *   @traces_to{LLRQ_LIBC_ATOI_ATOI_01, LLRQ_LIBC_ATOI_ATOI_02}
 * - @hlrid{HLRQ_LIBC_ATOI_ATOI_03}: If @p str holds, after its leading
 *   white-space bytes, a decimal integer less than @p{INT_MIN}, @p atoi() shall
 *   return @p{INT_MIN}.
 *   @traced_from{SRQ_LIBC_STDLIB_008}
 *   @traces_to{LLRQ_LIBC_ATOI_ATOI_01, LLRQ_LIBC_ATOI_ATOI_03}
 * - @hlrid{HLRQ_LIBC_ATOI_ATOI_04}: If @p str holds no decimal integer after
 *   its leading white-space bytes, @p atoi() shall return 0.
 *   @traced_from{SRQ_LIBC_STDLIB_008}
 *   @traces_to{LLRQ_LIBC_ATOI_ATOI_01, LLRQ_LIBC_ATOI_ATOI_04}
 * - @hlrid{HLRQ_LIBC_ATOI_ATOI_05}: @p atoi() shall leave @p errno as it is.
 *   @traced_from{SRQ_LIBC_STDLIB_008}
 *   @traces_to{LLRQ_LIBC_ATOI_ATOI_01}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_ATOI_ATOI_01}: @p atoi() shall call @p strtol() once with
 *   @p str, @p NULL and 10, and set @p errno back to its value from before that
 *   call.
 *   @traced_from{HLRQ_LIBC_ATOI_ATOI_01, HLRQ_LIBC_ATOI_ATOI_02,
 *     HLRQ_LIBC_ATOI_ATOI_03, HLRQ_LIBC_ATOI_ATOI_04, HLRQ_LIBC_ATOI_ATOI_05}
 * - @llrid{LLRQ_LIBC_ATOI_ATOI_02}: If the result of @p strtol() is greater
 *   than @p{INT_MAX}, @p atoi() shall return @p{INT_MAX}.
 *   @traced_from{HLRQ_LIBC_ATOI_ATOI_02}
 * - @llrid{LLRQ_LIBC_ATOI_ATOI_03}: If the result of @p strtol() is less than
 *   @p{INT_MIN}, @p atoi() shall return @p{INT_MIN}.
 *   @traced_from{HLRQ_LIBC_ATOI_ATOI_03}
 * - @llrid{LLRQ_LIBC_ATOI_ATOI_04}: If the result of @p strtol() is from
 *   @p{INT_MIN} to @p{INT_MAX}, @p atoi() shall return it converted to @p int.
 *   @traced_from{HLRQ_LIBC_ATOI_ATOI_01, HLRQ_LIBC_ATOI_ATOI_04}
 *
 * @design
 * 1. Set @p saved to @p errno. @llrref{LLRQ_LIBC_ATOI_ATOI_01}
 * 2. Call @p strtol() with the arguments @p str, @p NULL and @p 10, and store
 *    the result in @p value. @llrref{LLRQ_LIBC_ATOI_ATOI_01}
 * 3. Set @p errno to @p saved. @llrref{LLRQ_LIBC_ATOI_ATOI_01}
 * 4. If @p value is greater than @p{INT_MAX}: @llrref{LLRQ_LIBC_ATOI_ATOI_02}
 *    1. Set @p result to @p{INT_MAX}.
 * 5. Otherwise, if @p value is less than @p{INT_MIN}:
 *    @llrref{LLRQ_LIBC_ATOI_ATOI_03}
 *    1. Set @p result to @p{INT_MIN}.
 * 6. Otherwise: @llrref{LLRQ_LIBC_ATOI_ATOI_04}
 *    1. Set @p result to @p{(int)value}.
 * 7. Return @p result. @llrref{LLRQ_LIBC_ATOI_ATOI_02},
 *    @llrref{LLRQ_LIBC_ATOI_ATOI_03}, @llrref{LLRQ_LIBC_ATOI_ATOI_04}
 *
 * @calls
 * - `__errno_location()`
 * - strtol()
 */
int atoi(const char *str)
{
    int saved = errno;
    long value = strtol(str, NULL, 10);
    int result;

    errno = saved;
    if (value > (long) INT_MAX) {
        result = INT_MAX;
    } else if (value < (long) INT_MIN) {
        result = INT_MIN;
    } else {
        result = (int) value;
    }
    return result;
}

/**
 * @funcname atol
 *
 * @description
 * Converts the decimal integer at the start of a string, after its white space,
 * to a long, as strtol() does in base 10 (C standard), without changing errno.
 *
 * @params
 * @table
 * @row{nptr, const char *, [in] The string.}
 * @endtable
 *
 * @return The value of the integer, LONG_MIN or LONG_MAX if it is out of range,
 * or 0 if there is none.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{saved, int, The value of errno before the call}
 * @row{result, long, The value to return}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_ATOI_ATOL_01}: If @p nptr holds, after its leading
 *   white-space bytes, a decimal integer (an optional @p{'+'} or @p{'-'} and
 *   the digits) from @p{LONG_MIN} to @p{LONG_MAX}, @p atol() shall return its
 *   value.
 *   @traced_from{SRQ_LIBC_STDLIB_009}
 *   @traces_to{LLRQ_LIBC_ATOI_ATOL_01}
 * - @hlrid{HLRQ_LIBC_ATOI_ATOL_02}: If @p nptr holds, after its leading
 *   white-space bytes, a decimal integer (an optional @p{'+'} or @p{'-'} and
 *   the digits) greater than @p{LONG_MAX}, @p atol() shall return @p{LONG_MAX}.
 *   @traced_from{SRQ_LIBC_STDLIB_009}
 *   @traces_to{LLRQ_LIBC_ATOI_ATOL_01}
 * - @hlrid{HLRQ_LIBC_ATOI_ATOL_03}: If @p nptr holds, after its leading
 *   white-space bytes, a decimal integer (an optional @p{'+'} or @p{'-'} and
 *   the digits) less than @p{LONG_MIN}, @p atol() shall return @p{LONG_MIN}.
 *   @traced_from{SRQ_LIBC_STDLIB_009}
 *   @traces_to{LLRQ_LIBC_ATOI_ATOL_01}
 * - @hlrid{HLRQ_LIBC_ATOI_ATOL_04}: If @p nptr holds no decimal integer after
 *   its leading white-space bytes, @p atol() shall return 0.
 *   @traced_from{SRQ_LIBC_STDLIB_009}
 *   @traces_to{LLRQ_LIBC_ATOI_ATOL_01}
 * - @hlrid{HLRQ_LIBC_ATOI_ATOL_05}: @p atol() shall leave @p errno as it is.
 *   @traced_from{SRQ_LIBC_STDLIB_009}
 *   @traces_to{LLRQ_LIBC_ATOI_ATOL_01}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_ATOI_ATOL_01}: @p atol() shall call @p strtol() once with
 *   @p nptr, @p NULL and 10, set @p errno back to its value from before that
 *   call, and return the result of @p strtol().
 *   @traced_from{HLRQ_LIBC_ATOI_ATOL_01, HLRQ_LIBC_ATOI_ATOL_02,
 *     HLRQ_LIBC_ATOI_ATOL_03, HLRQ_LIBC_ATOI_ATOL_04, HLRQ_LIBC_ATOI_ATOL_05}
 *
 * @design
 * 1. Set @p saved to @p errno. @llrref{LLRQ_LIBC_ATOI_ATOL_01}
 * 2. Call @p strtol() with the arguments @p nptr, @p NULL and @p 10, and store
 *    the result in @p result. @llrref{LLRQ_LIBC_ATOI_ATOL_01}
 * 3. Set @p errno to @p saved. @llrref{LLRQ_LIBC_ATOI_ATOL_01}
 * 4. Return @p result. @llrref{LLRQ_LIBC_ATOI_ATOL_01}
 *
 * @calls
 * - `__errno_location()`
 * - strtol()
 */
long atol(const char *nptr)
{
    int saved = errno;
    long result = strtol(nptr, NULL, 10);

    errno = saved;
    return result;
}

/**
 * @funcname atoll
 *
 * @description
 * Converts the decimal integer at the start of a string, after its white space,
 * to a long long, as strtoll() does in base 10 (C standard), without changing
 * errno.
 *
 * @params
 * @table
 * @row{nptr, const char *, [in] The string.}
 * @endtable
 *
 * @return The value of the integer, LLONG_MIN or LLONG_MAX if it is out of
 * range, or 0 if there is none.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{saved, int, The value of errno before the call}
 * @row{result, long long, The value to return}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_ATOI_ATOLL_01}: If @p nptr holds, after its leading
 *   white-space bytes, a decimal integer (an optional @p{'+'} or @p{'-'} and
 *   the digits) from @p{LLONG_MIN} to @p{LLONG_MAX}, @p atoll() shall return
 *   its value.
 *   @traced_from{SRQ_LIBC_STDLIB_009}
 *   @traces_to{LLRQ_LIBC_ATOI_ATOLL_01}
 * - @hlrid{HLRQ_LIBC_ATOI_ATOLL_02}: If @p nptr holds, after its leading
 *   white-space bytes, a decimal integer (an optional @p{'+'} or @p{'-'} and
 *   the digits) greater than @p{LLONG_MAX}, @p atoll() shall return
 *   @p{LLONG_MAX}.
 *   @traced_from{SRQ_LIBC_STDLIB_009}
 *   @traces_to{LLRQ_LIBC_ATOI_ATOLL_01}
 * - @hlrid{HLRQ_LIBC_ATOI_ATOLL_03}: If @p nptr holds, after its leading
 *   white-space bytes, a decimal integer (an optional @p{'+'} or @p{'-'} and
 *   the digits) less than @p{LLONG_MIN}, @p atoll() shall return @p{LLONG_MIN}.
 *   @traced_from{SRQ_LIBC_STDLIB_009}
 *   @traces_to{LLRQ_LIBC_ATOI_ATOLL_01}
 * - @hlrid{HLRQ_LIBC_ATOI_ATOLL_04}: If @p nptr holds no decimal integer after
 *   its leading white-space bytes, @p atoll() shall return 0.
 *   @traced_from{SRQ_LIBC_STDLIB_009}
 *   @traces_to{LLRQ_LIBC_ATOI_ATOLL_01}
 * - @hlrid{HLRQ_LIBC_ATOI_ATOLL_05}: @p atoll() shall leave @p errno as it is.
 *   @traced_from{SRQ_LIBC_STDLIB_009}
 *   @traces_to{LLRQ_LIBC_ATOI_ATOLL_01}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_ATOI_ATOLL_01}: @p atoll() shall call @p strtoll() once
 *   with @p nptr, @p NULL and 10, set @p errno back to its value from before
 *   that call, and return the result of @p strtoll().
 *   @traced_from{HLRQ_LIBC_ATOI_ATOLL_01, HLRQ_LIBC_ATOI_ATOLL_02,
 *     HLRQ_LIBC_ATOI_ATOLL_03, HLRQ_LIBC_ATOI_ATOLL_04,
 *     HLRQ_LIBC_ATOI_ATOLL_05}
 *
 * @design
 * 1. Set @p saved to @p errno. @llrref{LLRQ_LIBC_ATOI_ATOLL_01}
 * 2. Call @p strtoll() with the arguments @p nptr, @p NULL and @p 10, and store
 *    the result in @p result. @llrref{LLRQ_LIBC_ATOI_ATOLL_01}
 * 3. Set @p errno to @p saved. @llrref{LLRQ_LIBC_ATOI_ATOLL_01}
 * 4. Return @p result. @llrref{LLRQ_LIBC_ATOI_ATOLL_01}
 *
 * @calls
 * - `__errno_location()`
 * - strtoll()
 */
long long atoll(const char *nptr)
{
    int saved = errno;
    long long result = strtoll(nptr, NULL, 10);

    errno = saved;
    return result;
}

/**
 * @funcname atof
 *
 * @description
 * Converts the number at the start of a string, after its white space, to a
 * double, as strtod() does (C standard), without changing errno.
 *
 * @params
 * @table
 * @row{str, const char *, [in] The string.}
 * @endtable
 *
 * @return The value of the number, HUGE_VAL with its sign if it overflows, or 0
 * if there is none.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{saved, int, The value of errno before the call}
 * @row{value, double, The result of strtod()}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_ATOI_ATOF_01}: If @p str holds, after its leading
 *   white-space bytes, a number that @p strtod() converts, @p atof() shall
 *   return the value that @p strtod() returns for it.
 *   @traced_from{SRQ_LIBC_STDLIB_007}
 *   @traces_to{LLRQ_LIBC_ATOI_ATOF_01}
 * - @hlrid{HLRQ_LIBC_ATOI_ATOF_02}: If @p str holds no such number after its
 *   leading white-space bytes, @p atof() shall return 0.
 *   @traced_from{SRQ_LIBC_STDLIB_007}
 *   @traces_to{LLRQ_LIBC_ATOI_ATOF_01}
 * - @hlrid{HLRQ_LIBC_ATOI_ATOF_03}: @p atof() shall leave @p errno as it is.
 *   @traced_from{SRQ_LIBC_STDLIB_007}
 *   @traces_to{LLRQ_LIBC_ATOI_ATOF_01}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_ATOI_ATOF_01}: @p atof() shall call @p strtod() once with
 *   @p str and @p NULL, set @p errno back to its value from before that call,
 *   and return the result of @p strtod().
 *   @traced_from{HLRQ_LIBC_ATOI_ATOF_01, HLRQ_LIBC_ATOI_ATOF_02,
 *     HLRQ_LIBC_ATOI_ATOF_03}
 *
 * @design
 * 1. Set @p saved to @p errno. @llrref{LLRQ_LIBC_ATOI_ATOF_01}
 * 2. Call @p strtod() with the arguments @p str and @p NULL, and store the
 *    result in @p value. @llrref{LLRQ_LIBC_ATOI_ATOF_01}
 * 3. Set @p errno to @p saved. @llrref{LLRQ_LIBC_ATOI_ATOF_01}
 * 4. Return @p value. @llrref{LLRQ_LIBC_ATOI_ATOF_01}
 *
 * @calls
 * - `__errno_location()`
 * - strtod()
 */
double atof(const char *str)
{
    int saved = errno;
    double value = strtod(str, NULL);

    errno = saved;
    return value;
}
