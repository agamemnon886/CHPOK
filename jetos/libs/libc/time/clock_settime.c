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
 */

// clock_settime() of libc.

/*
	MISRA C:2025 Rule 21.10 deviation (this file): it is a part of the
	library that provides <time.h>.
*/

/**
 * @file
 * clock_settime().
 */

#include <errno.h>
#include <time.h>
#include <core/syscall.h>
#include "../pthread/pthread_internal.h"
#include "time_internal.h"

/**
 * @funcname clock_settime
 *
 * @description
 * Sets the clock CLOCK_REALTIME (POSIX), which all partitions share. The
 * configuration says which partitions may do that (SetCalendarTime in
 * config.xml).
 *
 * Intervals and the clock CLOCK_MONOTONIC don't change, but the waits until a
 * time of CLOCK_REALTIME end when the clock shows it. The clock of the board
 * keeps its time: after a reset of the module, the old one is back.
 *
 * @params
 * @table
 * @row{clock_id, clockid_t, [in] The clock: CLOCK_REALTIME.}
 * @row{tp, const struct timespec *, [in] The time, since the Epoch.}
 * @endtable
 *
 * @return 0, or -1 with errno set to EINVAL for another clock or a time that
 *         the clock can't have, or EPERM if the partition may not set it.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{error, int, The error number, or 0}
 * @row{nsecs, const pok_time_t, The time in nanoseconds}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_CLOCK_SETTIME_CLOCK_SETTIME_01}: If @p clock_id is
 *   @p{CLOCK_REALTIME}, the time at @p tp is from 0 to 8589934592 seconds, and
 *   the partition may set the clock, @p clock_settime() shall set it to this
 *   time and return 0.
 *   @traced_from{SRQ_LIBC_TIME_025}
 *   @traces_to{LLRQ_LIBC_CLOCK_SETTIME_CLOCK_SETTIME_01}
 * - @hlrid{HLRQ_LIBC_CLOCK_SETTIME_CLOCK_SETTIME_02}: If the time at @p tp is
 *   negative, later than 8589934592 seconds, or its nanoseconds are negative or
 *   1000000000 or more, @p clock_settime() shall set @p errno to @p{EINVAL} and
 *   return -1.
 *   @traced_from{SRQ_LIBC_TIME_025, SRQ_LIBC_ERRNO_003}
 *   @traces_to{LLRQ_LIBC_CLOCK_SETTIME_CLOCK_SETTIME_01,
 *     LLRQ_LIBC_CLOCK_SETTIME_CLOCK_SETTIME_02}
 * - @hlrid{HLRQ_LIBC_CLOCK_SETTIME_CLOCK_SETTIME_03}: If @p clock_id is another
 *   clock, or none, @p clock_settime() shall set @p errno to @p{EINVAL} and
 *   return -1.
 *   @traced_from{SRQ_LIBC_TIME_025, SRQ_LIBC_ERRNO_003}
 *   @traces_to{LLRQ_LIBC_CLOCK_SETTIME_CLOCK_SETTIME_01}
 * - @hlrid{HLRQ_LIBC_CLOCK_SETTIME_CLOCK_SETTIME_04}: If the clock and the time
 *   are right, but the partition may not set the clock, @p clock_settime()
 *   shall set @p errno to @p{EPERM} and return -1.
 *   @traced_from{SRQ_LIBC_TIME_025, SRQ_LIBC_ERRNO_003}
 *   @traces_to{LLRQ_LIBC_CLOCK_SETTIME_CLOCK_SETTIME_01}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_CLOCK_SETTIME_CLOCK_SETTIME_01}: If @p tv_sec at @p tp is
 *   not negative and @p{__libc_is_limit()} returns true for @p tp,
 *   @p clock_settime() shall call @p jet_clock_settime() once with @p clock_id
 *   and the address of the result of @p{__libc_time_nsecs()} for @p tp, and
 *   return what @p{__libc_result()} makes of its result.
 *   @traced_from{HLRQ_LIBC_CLOCK_SETTIME_CLOCK_SETTIME_01,
 *     HLRQ_LIBC_CLOCK_SETTIME_CLOCK_SETTIME_02,
 *     HLRQ_LIBC_CLOCK_SETTIME_CLOCK_SETTIME_03,
 *     HLRQ_LIBC_CLOCK_SETTIME_CLOCK_SETTIME_04}
 * - @llrid{LLRQ_LIBC_CLOCK_SETTIME_CLOCK_SETTIME_02}: If @p tv_sec at @p tp is
 *   negative, or @p{__libc_is_limit()} returns false for @p tp,
 *   @p clock_settime() shall store @p{EINVAL} in @p errno and return -1 without
 *   a syscall.
 *   @traced_from{HLRQ_LIBC_CLOCK_SETTIME_CLOCK_SETTIME_02}
 *
 * @design
 * 1. Set @p error to @p{EINVAL}.
 *    @llrref{LLRQ_LIBC_CLOCK_SETTIME_CLOCK_SETTIME_02}
 * 2. If @p{tp->tv_sec} is greater than or equal to @p{0} and
 *    @p{__libc_is_limit(tp)} is true:
 *    @llrref{LLRQ_LIBC_CLOCK_SETTIME_CLOCK_SETTIME_01},
 *    @llrref{LLRQ_LIBC_CLOCK_SETTIME_CLOCK_SETTIME_02}
 *    1. Set @p nsecs to @p{__libc_time_nsecs(tp)}.
 *       @llrref{LLRQ_LIBC_CLOCK_SETTIME_CLOCK_SETTIME_01}
 *    2. Set @p error to @p{jet_clock_settime(clock_id, &nsecs)}.
 *       @llrref{LLRQ_LIBC_CLOCK_SETTIME_CLOCK_SETTIME_01}
 * 3. Return @p{__libc_result(error)}.
 *    @llrref{LLRQ_LIBC_CLOCK_SETTIME_CLOCK_SETTIME_01},
 *    @llrref{LLRQ_LIBC_CLOCK_SETTIME_CLOCK_SETTIME_02}
 *
 * @calls
 * - `__libc_is_limit()`
 * - `__libc_time_nsecs()`
 * - jet_clock_settime()
 * - `__libc_result()`
 */
int clock_settime(clockid_t clock_id, const struct timespec *tp)
{
    int error = EINVAL;

    if ((tp->tv_sec >= 0) && __libc_is_limit(tp)) {
        const pok_time_t nsecs = __libc_time_nsecs(tp);

        error = jet_clock_settime(clock_id, &nsecs);
    }

    return __libc_result(error);
}
