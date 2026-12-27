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
 * timespec_get() of libc: the calendar time in seconds and nanoseconds, for the
 * time base TIME_UTC.
 */

/**
 * @file
 * timespec_get() of libc.
 */

#include <time.h>

/*
 * MISRA C:2025 Rule 21.10 deviation (this file): it implements one of the
 * <time.h> functions of libc.
 */

/**
 * @funcname timespec_get
 *
 * @description
 * Gives the calendar time, in seconds and nanoseconds since the Epoch, for the
 * time base @p{TIME_UTC} (C standard).
 *
 * @params
 * @table
 * @row{ts, struct timespec *, [out] Where the time is stored.}
 * @row{base, int, [in] The time base.}
 * @endtable
 *
 * @return @p base, or 0 if the time is not stored.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{ret, int, The result}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_TIMESPEC_GET_TIMESPEC_GET_01}: If @p base is @p{TIME_UTC}
 *   and the real-time clock is available, @p timespec_get() shall store the
 *   calendar time at @p ts, in seconds and nanoseconds since the Epoch, and
 *   return @p{TIME_UTC}.
 *   @traced_from{SRQ_LIBC_TIME_013, SRQ_LIBC_TIME_018}
 *   @traces_to{LLRQ_LIBC_TIMESPEC_GET_TIMESPEC_GET_01,
 *     LLRQ_LIBC_TIMESPEC_GET_TIMESPEC_GET_02}
 * - @hlrid{HLRQ_LIBC_TIMESPEC_GET_TIMESPEC_GET_02}: If @p base is not
 *   @p{TIME_UTC}, or the real-time clock is not available, @p timespec_get()
 *   shall return 0.
 *   @traced_from{SRQ_LIBC_TIME_013}
 *   @traces_to{LLRQ_LIBC_TIMESPEC_GET_TIMESPEC_GET_01,
 *     LLRQ_LIBC_TIMESPEC_GET_TIMESPEC_GET_03}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_TIMESPEC_GET_TIMESPEC_GET_01}: If and only if @p base is
 *   @p{TIME_UTC}, @p timespec_get() shall call @p clock_gettime() once with
 *   @p{CLOCK_REALTIME} and @p ts.
 *   @traced_from{HLRQ_LIBC_TIMESPEC_GET_TIMESPEC_GET_01,
 *     HLRQ_LIBC_TIMESPEC_GET_TIMESPEC_GET_02}
 * - @llrid{LLRQ_LIBC_TIMESPEC_GET_TIMESPEC_GET_02}: If @p base is @p{TIME_UTC}
 *   and @p clock_gettime() returns 0, @p timespec_get() shall return @p base.
 *   @traced_from{HLRQ_LIBC_TIMESPEC_GET_TIMESPEC_GET_01}
 * - @llrid{LLRQ_LIBC_TIMESPEC_GET_TIMESPEC_GET_03}: If @p base is not
 *   @p{TIME_UTC}, or @p clock_gettime() returns another value,
 *   @p timespec_get() shall return 0.
 *   @traced_from{HLRQ_LIBC_TIMESPEC_GET_TIMESPEC_GET_02}
 *
 * @design
 * 1. Set @p ret to @p 0. @llrref{LLRQ_LIBC_TIMESPEC_GET_TIMESPEC_GET_03}
 * 2. If @p base is equal to @p{TIME_UTC} and the result of @p clock_gettime()
 *    for @p{CLOCK_REALTIME} and @p ts is equal to @p 0:
 *    @llrref{LLRQ_LIBC_TIMESPEC_GET_TIMESPEC_GET_01},
 *    @llrref{LLRQ_LIBC_TIMESPEC_GET_TIMESPEC_GET_02}
 *    1. Set @p ret to @p base. @llrref{LLRQ_LIBC_TIMESPEC_GET_TIMESPEC_GET_02}
 * 3. Return @p ret. @llrref{LLRQ_LIBC_TIMESPEC_GET_TIMESPEC_GET_02},
 *    @llrref{LLRQ_LIBC_TIMESPEC_GET_TIMESPEC_GET_03}
 *
 * @calls
 * - clock_gettime()
 */
int timespec_get(struct timespec *ts, int base)
{
    int ret = 0;

    if ((base == TIME_UTC) && (clock_gettime(CLOCK_REALTIME, ts) == 0)) {
        ret = base;
    }
    return ret;
}
