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
 * Modified by Kirill Brazhnikov, 2026-12-31: sched_rr_get_interval() takes the
 * result of getpid().
 */

// The functions of <sched.h> in libc.

/**
 * @file
 * The functions of <sched.h> in libc.
 */

#include <errno.h>
#include <sched.h>
#include <time.h>
#include <unistd.h>
#include <core/syscall.h>
#include <posix_config.h>
#include "pthread_internal.h"

/*
	MISRA C:2025 Rule 21.10 deviation (this file): it stores a struct
	timespec of <time.h>.
*/

/**
 * @funcname sched_get_priority_max
 *
 * @description
 * Gives the highest priority that a thread can have with a scheduling policy
 * (POSIX.1-2024): the same one for all policies.
 *
 * @params
 * @table
 * @row{policy, int, [in] The policy.}
 * @endtable
 *
 * @return The priority, 238, or -1 with @p errno set.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{result, int, The number to return}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_SCHED_SCHED_GET_PRIORITY_MAX_01}: If @p policy is
 *   @p{SCHED_FIFO}, @p{SCHED_RR} or @p{SCHED_OTHER},
 *   @p sched_get_priority_max() shall return 238.
 *   @traced_from{SRQ_LIBC_PTHREAD_026}
 *   @traces_to{LLRQ_LIBC_SCHED_SCHED_GET_PRIORITY_MAX_01}
 * - @hlrid{HLRQ_LIBC_SCHED_SCHED_GET_PRIORITY_MAX_02}: If @p policy is another
 *   number, @p sched_get_priority_max() shall set @p errno to @p{EINVAL} and
 *   return -1.
 *   @traced_from{SRQ_LIBC_PTHREAD_026, SRQ_LIBC_ERRNO_003}
 *   @traces_to{LLRQ_LIBC_SCHED_SCHED_GET_PRIORITY_MAX_02}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_SCHED_SCHED_GET_PRIORITY_MAX_01}: If
 *   @p{__libc_is_policy()} returns true for @p policy,
 *   @p sched_get_priority_max() shall return @p{PTHREAD_PRIORITY_MAX}.
 *   @traced_from{HLRQ_LIBC_SCHED_SCHED_GET_PRIORITY_MAX_01}
 * - @llrid{LLRQ_LIBC_SCHED_SCHED_GET_PRIORITY_MAX_02}: If
 *   @p{__libc_is_policy()} returns false for @p policy,
 *   @p sched_get_priority_max() shall set @p errno to @p{EINVAL} and return -1.
 *   @traced_from{HLRQ_LIBC_SCHED_SCHED_GET_PRIORITY_MAX_02}
 *
 * @design
 * 1. Set @p result to @p -1. @llrref{LLRQ_LIBC_SCHED_SCHED_GET_PRIORITY_MAX_02}
 * 2. If @p{__libc_is_policy(policy)} is true:
 *    @llrref{LLRQ_LIBC_SCHED_SCHED_GET_PRIORITY_MAX_01}
 *    1. Set @p result to @p{PTHREAD_PRIORITY_MAX}.
 * 3. Otherwise: @llrref{LLRQ_LIBC_SCHED_SCHED_GET_PRIORITY_MAX_02}
 *    1. Set @p errno to @p{EINVAL}.
 * 4. Return @p result. @llrref{LLRQ_LIBC_SCHED_SCHED_GET_PRIORITY_MAX_01},
 *    @llrref{LLRQ_LIBC_SCHED_SCHED_GET_PRIORITY_MAX_02}
 *
 * @calls
 * - `__libc_is_policy()`
 * - `__errno_location()`
 */
int sched_get_priority_max(int policy)
{
    int result = -1;

    if (__libc_is_policy(policy)) {
        result = PTHREAD_PRIORITY_MAX;
    } else {
        errno = EINVAL;
    }

    return result;
}

/**
 * @funcname sched_get_priority_min
 *
 * @description
 * Gives the lowest priority that a thread can have with a scheduling policy
 * (POSIX.1-2024): the same one for all policies.
 *
 * @params
 * @table
 * @row{policy, int, [in] The policy.}
 * @endtable
 *
 * @return The priority, 1, or -1 with @p errno set.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{result, int, The number to return}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_SCHED_SCHED_GET_PRIORITY_MIN_01}: If @p policy is
 *   @p{SCHED_FIFO}, @p{SCHED_RR} or @p{SCHED_OTHER},
 *   @p sched_get_priority_min() shall return 1.
 *   @traced_from{SRQ_LIBC_PTHREAD_026}
 *   @traces_to{LLRQ_LIBC_SCHED_SCHED_GET_PRIORITY_MIN_01}
 * - @hlrid{HLRQ_LIBC_SCHED_SCHED_GET_PRIORITY_MIN_02}: If @p policy is another
 *   number, @p sched_get_priority_min() shall set @p errno to @p{EINVAL} and
 *   return -1.
 *   @traced_from{SRQ_LIBC_PTHREAD_026, SRQ_LIBC_ERRNO_003}
 *   @traces_to{LLRQ_LIBC_SCHED_SCHED_GET_PRIORITY_MIN_02}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_SCHED_SCHED_GET_PRIORITY_MIN_01}: If
 *   @p{__libc_is_policy()} returns true for @p policy,
 *   @p sched_get_priority_min() shall return @p{PTHREAD_PRIORITY_MIN}.
 *   @traced_from{HLRQ_LIBC_SCHED_SCHED_GET_PRIORITY_MIN_01}
 * - @llrid{LLRQ_LIBC_SCHED_SCHED_GET_PRIORITY_MIN_02}: If
 *   @p{__libc_is_policy()} returns false for @p policy,
 *   @p sched_get_priority_min() shall set @p errno to @p{EINVAL} and return -1.
 *   @traced_from{HLRQ_LIBC_SCHED_SCHED_GET_PRIORITY_MIN_02}
 *
 * @design
 * 1. Set @p result to @p -1. @llrref{LLRQ_LIBC_SCHED_SCHED_GET_PRIORITY_MIN_02}
 * 2. If @p{__libc_is_policy(policy)} is true:
 *    @llrref{LLRQ_LIBC_SCHED_SCHED_GET_PRIORITY_MIN_01}
 *    1. Set @p result to @p{PTHREAD_PRIORITY_MIN}.
 * 3. Otherwise: @llrref{LLRQ_LIBC_SCHED_SCHED_GET_PRIORITY_MIN_02}
 *    1. Set @p errno to @p{EINVAL}.
 * 4. Return @p result. @llrref{LLRQ_LIBC_SCHED_SCHED_GET_PRIORITY_MIN_01},
 *    @llrref{LLRQ_LIBC_SCHED_SCHED_GET_PRIORITY_MIN_02}
 *
 * @calls
 * - `__libc_is_policy()`
 * - `__errno_location()`
 */
int sched_get_priority_min(int policy)
{
    int result = -1;

    if (__libc_is_policy(policy)) {
        result = PTHREAD_PRIORITY_MIN;
    } else {
        errno = EINVAL;
    }

    return result;
}

/**
 * @funcname sched_rr_get_interval
 *
 * @description
 * Gives the length of a time slice of the policy SCHED_RR (POSIX.1-2024). It is
 * the same for all threads of the partition, the TimeSlice of its config.xml.
 *
 * @params
 * @table
 * @row{pid, pid_t, [in] The process: 0 or the result of getpid(), the calling
 *   one.}
 * @row{interval, struct timespec *, [out] Where the length is stored.}
 * @endtable
 *
 * @return 0, or -1 with @p errno set.
 *
 * @globals
 * @table
 * @row{posix_config_time_slice, const struct timespec, The length of a time
 *   slice}
 * @endtable
 *
 * @locals
 * @table
 * @row{result, int, The number to return}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_SCHED_SCHED_RR_GET_INTERVAL_01}: If @p pid is 0 or the ID
 *   of the calling process, @p sched_rr_get_interval() shall store the length
 *   of a time slice of the partition at @p interval, in seconds and
 *   nanoseconds, and return 0.
 *   @traced_from{SRQ_LIBC_PTHREAD_027}
 *   @traces_to{LLRQ_LIBC_SCHED_SCHED_RR_GET_INTERVAL_01}
 * - @hlrid{HLRQ_LIBC_SCHED_SCHED_RR_GET_INTERVAL_02}: If @p pid is neither 0
 *   nor the ID of the calling process, @p sched_rr_get_interval() shall set
 *   @p errno to @p{ESRCH} and return -1.
 *   @traced_from{SRQ_LIBC_PTHREAD_027, SRQ_LIBC_ERRNO_003}
 *   @traces_to{LLRQ_LIBC_SCHED_SCHED_RR_GET_INTERVAL_02}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_SCHED_SCHED_RR_GET_INTERVAL_01}: If @p pid is 0 or the
 *   result of @p getpid(), @p sched_rr_get_interval() shall copy
 *   @p{posix_config_time_slice} to @p interval and return 0.
 *   @traced_from{HLRQ_LIBC_SCHED_SCHED_RR_GET_INTERVAL_01}
 * - @llrid{LLRQ_LIBC_SCHED_SCHED_RR_GET_INTERVAL_02}: If @p pid is neither 0
 *   nor the result of @p getpid(), @p sched_rr_get_interval() shall set
 *   @p errno to @p{ESRCH}, store nothing at @p interval and return -1.
 *   @traced_from{HLRQ_LIBC_SCHED_SCHED_RR_GET_INTERVAL_02}
 *
 * @design
 * 1. Set @p result to @p -1. @llrref{LLRQ_LIBC_SCHED_SCHED_RR_GET_INTERVAL_02}
 * 2. If @p pid is equal to @p 0 or to @p{getpid()}:
 *    @llrref{LLRQ_LIBC_SCHED_SCHED_RR_GET_INTERVAL_01}
 *    1. Set @p{*interval} to @p{posix_config_time_slice}.
 *    2. Set @p result to @p 0.
 * 3. Otherwise: @llrref{LLRQ_LIBC_SCHED_SCHED_RR_GET_INTERVAL_02}
 *    1. Set @p errno to @p{ESRCH}.
 * 4. Return @p result. @llrref{LLRQ_LIBC_SCHED_SCHED_RR_GET_INTERVAL_01},
 *    @llrref{LLRQ_LIBC_SCHED_SCHED_RR_GET_INTERVAL_02}
 *
 * @calls
 * - getpid()
 * - `__errno_location()`
 */
int sched_rr_get_interval(pid_t pid, struct timespec *interval)
{
    int result = -1;

    if ((pid == 0) || (pid == getpid())) {
        *interval = posix_config_time_slice;
        result = 0;
    } else {
        errno = ESRCH;
    }

    return result;
}

/**
 * @funcname sched_yield
 *
 * @description
 * Lets the other ready threads of the priority of the calling thread run first
 * (POSIX.1-2024).
 *
 * @return 0.
 *
 * @globals
 * None.
 *
 * @locals
 * None.
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_SCHED_SCHED_YIELD_01}: @p sched_yield() shall put the
 *   calling thread behind the ready threads of its priority and return 0.
 *   @traced_from{SRQ_LIBC_PTHREAD_025}
 *   @traces_to{LLRQ_LIBC_SCHED_SCHED_YIELD_01}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_SCHED_SCHED_YIELD_01}: @p sched_yield() shall call
 *   @p pok_thread_yield() once and return 0.
 *   @traced_from{HLRQ_LIBC_SCHED_SCHED_YIELD_01}
 *
 * @design
 * 1. Call @p pok_thread_yield(), and discard the result.
 *    @llrref{LLRQ_LIBC_SCHED_SCHED_YIELD_01}
 * 2. Return @p 0. @llrref{LLRQ_LIBC_SCHED_SCHED_YIELD_01}
 *
 * @calls
 * - lja_do_syscall()
 */
int sched_yield(void)
{
    (void) pok_thread_yield();
    return 0;
}
