/*
 * Institute for System Programming of the Russian Academy of Sciences
 * Copyright (C) 2016 ISPRAS
 * Copyright (C) 2026 Kirill Brazhnikov <agamemnon886@gmail.com>
 *
 * This program is free software; you can redistribute it and/or
 * modify it under the terms of the GNU General Public License
 * as published by the Free Software Foundation, Version 3.
 *
 * This program is distributed in the hope # that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.
 *
 * See the GNU General Public License version 3 for more details.
 *
 * Modified by Kirill Brazhnikov, 2026-11-02: MISRA C:2025: braces around
 * all if/else/loop bodies; the result of the system call is compared with
 * POK_ERRNO_OK; deviations are documented where a guideline can't be
 * followed.
 *
 * Modified by Kirill Brazhnikov, 2026-11-03: MISRA C:2025:
 * clock_gettime() passes its clock ID to the kernel (it always asked for
 * CLOCK_REALTIME). Long lines are wrapped at 80 columns.
 *
 * Modified by Kirill Brazhnikov, 2026-11-08: Doxygen headers for the file
 * and its functions.
 *
 * Modified by Kirill Brazhnikov, 2026-11-14: the enum types are named with _e:
 * pok_ret_e (was pok_ret_t).
 *
 * Modified by Kirill Brazhnikov, 2026-12-05: the Doxygen comments are written
 * with the commands of misc/docs/Doxyfile.common (README.md, "Commands"):
 * code as @p, the tables as @table and @row (@params_macro and @d for
 * macros), the trace lists as @traced_from and @traces_to, the names in
 * @funcname, @typename, @macroname and @calls without backticks.
 *
 * Modified by Kirill Brazhnikov, 2026-12-12: the results of the kernel's
 * services are EOK and the error numbers of POSIX (<errno.h>) instead of the
 * POK_ERRNO_* codes, and their type is int32_t instead of pok_ret_e.
 * clock_gettime() sets errno when it fails, clock_getres() gives 1 nanosecond
 * for the two clocks, and both have their requirements.
 *
 * Modified by Kirill Brazhnikov, 2026-12-27: the comments use the present names
 * of the libraries.
 *
 * Modified by Kirill Brazhnikov, 2026-12-30: the clocks of the processor time
 * of threads: clock_getres() asks the kernel whether it knows a clock.
 *
 * Modified by Kirill Brazhnikov, 2026-12-31: the clock of the processor time of
 * the partition.
 */

/**
 * @file
 * clock_gettime() and clock_getres() of libc.
 */

#include <stddef.h>
#include <stdint.h>
#include <time.h>
#include <errno.h>
#include <core/syscall.h>
#include "time_internal.h"

/*
 * MISRA C:2025 Rule 21.10 deviation (this file): it implements some of the
 * <time.h> functions of libc.
 */

/**
 * @funcname clock_gettime
 *
 * @description
 * Gives the time of a clock, in seconds and nanoseconds (the clock_gettime
 * system call): the calendar time for CLOCK_REALTIME, the time since JetOS
 * started for CLOCK_MONOTONIC, the processor time that the partition has used
 * for CLOCK_PROCESS_CPUTIME_ID, the processor time of a thread for its clock
 * (pthread_getcpuclockid()).
 *
 * @params
 * @table
 * @row{clock_id, clockid_t, [in] The clock.}
 * @row{tp, struct timespec *, [out] Where the time is stored.}
 * @endtable
 *
 * @return 0, or -1 with @p errno set.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{t, pok_time_t, The time, in nanoseconds}
 * @row{err, int32_t, The result of the system call}
 * @row{ret, int, The result}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_CLOCK_GETTIME_CLOCK_GETTIME_01}: If @p clock_id is
 *   @p{CLOCK_REALTIME}, @p{CLOCK_MONOTONIC}, @p{CLOCK_PROCESS_CPUTIME_ID} or
 *   the clock of a thread of the partition, @p clock_gettime() shall store at
 *   @p tp the time of that clock, in seconds and nanoseconds, and return 0.
 *   @traced_from{SRQ_LIBC_TIME_016, SRQ_LIBC_TIME_018, SRQ_LIBC_TIME_019,
 *     SRQ_LIBC_TIME_023, SRQ_LIBC_TIME_024}
 *   @traces_to{LLRQ_LIBC_CLOCK_GETTIME_CLOCK_GETTIME_01,
 *     LLRQ_LIBC_CLOCK_GETTIME_CLOCK_GETTIME_02}
 * - @hlrid{HLRQ_LIBC_CLOCK_GETTIME_CLOCK_GETTIME_02}: If @p clock_id names
 *   another clock, @p clock_gettime() shall set @p errno to @p{EINVAL} and
 *   return -1.
 *   @traced_from{SRQ_LIBC_TIME_016, SRQ_LIBC_ERRNO_003}
 *   @traces_to{LLRQ_LIBC_CLOCK_GETTIME_CLOCK_GETTIME_01,
 *     LLRQ_LIBC_CLOCK_GETTIME_CLOCK_GETTIME_03}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_CLOCK_GETTIME_CLOCK_GETTIME_01}: @p clock_gettime() shall
 *   call @p pok_syscall2() once with @p{POK_SYSCALL_CLOCK_GETTIME}, @p clock_id
 *   and the address of @p t.
 *   @traced_from{HLRQ_LIBC_CLOCK_GETTIME_CLOCK_GETTIME_01,
 *     HLRQ_LIBC_CLOCK_GETTIME_CLOCK_GETTIME_02}
 * - @llrid{LLRQ_LIBC_CLOCK_GETTIME_CLOCK_GETTIME_02}: If @p pok_syscall2()
 *   returns @p{EOK}, @p clock_gettime() shall store @p t divided by
 *   @p{TIME_NSECS_PER_SEC} at @p{tp->tv_sec} and @p t modulo
 *   @p{TIME_NSECS_PER_SEC} at @p{tp->tv_nsec}, and return 0.
 *   @traced_from{HLRQ_LIBC_CLOCK_GETTIME_CLOCK_GETTIME_01}
 * - @llrid{LLRQ_LIBC_CLOCK_GETTIME_CLOCK_GETTIME_03}: If @p pok_syscall2()
 *   returns another value, @p clock_gettime() shall set @p errno to that value
 *   and return -1.
 *   @traced_from{HLRQ_LIBC_CLOCK_GETTIME_CLOCK_GETTIME_02}
 *
 * @design
 * 1. Set @p ret to @p -1. @llrref{LLRQ_LIBC_CLOCK_GETTIME_CLOCK_GETTIME_03}
 * 2. Call @p pok_syscall2() with the arguments @p{POK_SYSCALL_CLOCK_GETTIME},
 *    @p{(uintptr_t) clock_id} and @p{(uintptr_t) &t}, and store the result in
 *    @p err. @llrref{LLRQ_LIBC_CLOCK_GETTIME_CLOCK_GETTIME_01}
 * 3. If @p err is not equal to @p{EOK}:
 *    @llrref{LLRQ_LIBC_CLOCK_GETTIME_CLOCK_GETTIME_03}
 *    1. Set @p errno to @p err.
 * 4. Otherwise: @llrref{LLRQ_LIBC_CLOCK_GETTIME_CLOCK_GETTIME_02}
 *    1. Set @p{tp->tv_sec} to @p{(time_t) (t / TIME_NSECS_PER_SEC)}.
 *    2. Set @p{tp->tv_nsec} to @p{(long) (t % TIME_NSECS_PER_SEC)}.
 *    3. Set @p ret to @p 0.
 * 5. Return @p ret. @llrref{LLRQ_LIBC_CLOCK_GETTIME_CLOCK_GETTIME_02},
 *    @llrref{LLRQ_LIBC_CLOCK_GETTIME_CLOCK_GETTIME_03}
 *
 * @calls
 * - lja_do_syscall()
 * - `__errno_location()`
 */
int clock_gettime(clockid_t clock_id, struct timespec *tp)
{
    pok_time_t t;
    int32_t err;
    int ret = -1;

    /*
     * MISRA C:2025 Rule 11.4 deviation: system call arguments are passed as
     * integers; the kernel converts the address back to a pointer.
     */
    err = pok_syscall2(POK_SYSCALL_CLOCK_GETTIME, (uintptr_t) clock_id,
                       (uintptr_t) &t);
    if (err != EOK) {
        errno = err;
    } else {
        tp->tv_sec = (time_t) (t / TIME_NSECS_PER_SEC);
        tp->tv_nsec = (long) (t % TIME_NSECS_PER_SEC);
        ret = 0;
    }
    return ret;
}

/**
 * @funcname clock_getres
 *
 * @description
 * Gives the resolution of a clock: 1 nanosecond, the unit of the times that
 * JetOS gives, for all clocks.
 *
 * @params
 * @table
 * @row{clock_id, clockid_t, [in] The clock.}
 * @row{res, struct timespec *, [out] Where the resolution is stored, or NULL.}
 * @endtable
 *
 * @return 0, or -1 with @p errno set.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{t, pok_time_t, The time of the clock (not used)}
 * @row{err, int32_t, The result of the system call}
 * @row{ret, int, The result}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_CLOCK_GETTIME_CLOCK_GETRES_01}: If @p clock_id is
 *   @p{CLOCK_REALTIME}, @p{CLOCK_MONOTONIC}, @p{CLOCK_PROCESS_CPUTIME_ID} or
 *   the clock of a thread of the partition, @p clock_getres() shall store 0
 *   seconds and 1 nanosecond at @p res unless @p res is NULL, and return 0.
 *   @traced_from{SRQ_LIBC_TIME_015, SRQ_LIBC_TIME_021}
 *   @traces_to{LLRQ_LIBC_CLOCK_GETTIME_CLOCK_GETRES_01,
 *     LLRQ_LIBC_CLOCK_GETTIME_CLOCK_GETRES_02,
 *     LLRQ_LIBC_CLOCK_GETTIME_CLOCK_GETRES_04}
 * - @hlrid{HLRQ_LIBC_CLOCK_GETTIME_CLOCK_GETRES_02}: If @p clock_id names
 *   another clock, @p clock_getres() shall set @p errno to @p{EINVAL} and
 *   return -1.
 *   @traced_from{SRQ_LIBC_TIME_015, SRQ_LIBC_ERRNO_003}
 *   @traces_to{LLRQ_LIBC_CLOCK_GETTIME_CLOCK_GETRES_03,
 *     LLRQ_LIBC_CLOCK_GETTIME_CLOCK_GETRES_04}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_CLOCK_GETTIME_CLOCK_GETRES_01}: If @p pok_syscall2()
 *   returns @p{EOK} and @p res is not NULL, @p clock_getres() shall set
 *   @p{res->tv_sec} to 0 and @p{res->tv_nsec} to @p{TIME_RESOLUTION_NSECS}.
 *   @traced_from{HLRQ_LIBC_CLOCK_GETTIME_CLOCK_GETRES_01}
 * - @llrid{LLRQ_LIBC_CLOCK_GETTIME_CLOCK_GETRES_02}: If @p pok_syscall2()
 *   returns @p{EOK}, @p clock_getres() shall return 0.
 *   @traced_from{HLRQ_LIBC_CLOCK_GETTIME_CLOCK_GETRES_01}
 * - @llrid{LLRQ_LIBC_CLOCK_GETTIME_CLOCK_GETRES_03}: If @p pok_syscall2()
 *   returns another value, @p clock_getres() shall set @p errno to that value
 *   and return -1.
 *   @traced_from{HLRQ_LIBC_CLOCK_GETTIME_CLOCK_GETRES_02}
 * - @llrid{LLRQ_LIBC_CLOCK_GETTIME_CLOCK_GETRES_04}: @p clock_getres() shall
 *   call @p pok_syscall2() once with @p{POK_SYSCALL_CLOCK_GETTIME}, @p clock_id
 *   and the address of @p t.
 *   @traced_from{HLRQ_LIBC_CLOCK_GETTIME_CLOCK_GETRES_01,
 *     HLRQ_LIBC_CLOCK_GETTIME_CLOCK_GETRES_02}
 *
 * @design
 * 1. Set @p ret to @p -1. @llrref{LLRQ_LIBC_CLOCK_GETTIME_CLOCK_GETRES_03}
 * 2. Call @p pok_syscall2() with the arguments @p{POK_SYSCALL_CLOCK_GETTIME},
 *    @p{(uintptr_t) clock_id} and @p{(uintptr_t) &t}, and store the result in
 *    @p err. @llrref{LLRQ_LIBC_CLOCK_GETTIME_CLOCK_GETRES_04}
 * 3. If @p err is not equal to @p{EOK}:
 *    @llrref{LLRQ_LIBC_CLOCK_GETTIME_CLOCK_GETRES_03}
 *    1. Set @p errno to @p err.
 * 4. Otherwise: @llrref{LLRQ_LIBC_CLOCK_GETTIME_CLOCK_GETRES_01},
 *    @llrref{LLRQ_LIBC_CLOCK_GETTIME_CLOCK_GETRES_02}
 *    1. If @p res is not equal to @p NULL:
 *       @llrref{LLRQ_LIBC_CLOCK_GETTIME_CLOCK_GETRES_01}
 *       1. Set @p{res->tv_sec} to @p 0.
 *       2. Set @p{res->tv_nsec} to @p{TIME_RESOLUTION_NSECS}.
 *    2. Set @p ret to @p 0. @llrref{LLRQ_LIBC_CLOCK_GETTIME_CLOCK_GETRES_02}
 * 5. Return @p ret. @llrref{LLRQ_LIBC_CLOCK_GETTIME_CLOCK_GETRES_02},
 *    @llrref{LLRQ_LIBC_CLOCK_GETTIME_CLOCK_GETRES_03}
 *
 * @calls
 * - lja_do_syscall()
 * - `__errno_location()`
 */
int clock_getres(clockid_t clock_id, struct timespec *res)
{
    pok_time_t t;
    int32_t err;
    int ret = -1;

    /*
     * The kernel knows which clocks there are. All have the same resolution.
     *
     * MISRA C:2025 Rule 11.4 deviation: system call arguments are passed as
     * integers; the kernel converts the address back to a pointer.
     */
    err = pok_syscall2(POK_SYSCALL_CLOCK_GETTIME, (uintptr_t) clock_id,
                       (uintptr_t) &t);
    if (err != EOK) {
        errno = err;
    } else {
        if (res != NULL) {
            res->tv_sec = 0;
            res->tv_nsec = TIME_RESOLUTION_NSECS;
        }
        ret = 0;
    }
    return ret;
}
