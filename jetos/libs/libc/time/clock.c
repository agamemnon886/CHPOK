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
 * Modified by Kirill Brazhnikov, 2026-11-02: MISRA C:2025: the result of
 * the system call is compared with POK_ERRNO_OK; deviations are
 * documented where a guideline can't be followed.
 *
 * Modified by Kirill Brazhnikov, 2026-11-03: long lines are wrapped at 80
 * columns.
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
 * POK_ERRNO_* codes, and their type is int32_t instead of pok_ret_e. clock()
 * reads CLOCK_MONOTONIC, the system time, as CLOCK_REALTIME gives the calendar
 * time now. clock() counts the microseconds since the start of the partition
 * (CLOCKS_PER_SEC is one million) and has its requirements.
 *
 * Modified by Kirill Brazhnikov, 2026-12-27: the comments use the present names
 * of the libraries.
 */

/**
 * @file
 * clock() of libc.
 */

#include <stdint.h>
#include <time.h>
#include <errno.h>
#include <core/syscall.h>
#include "time_internal.h"

/*
 * MISRA C:2025 Rule 21.10 deviation (this file): it implements one of the
 * <time.h> functions of libc.
 */

/**
 * @funcname clock
 *
 * @description
 * Gives the processor time that the partition has used: the time of the
 * monotonic clock since the partition started, in microseconds
 * (@p{CLOCKS_PER_SEC} a second).
 *
 * @return The time, or -1 if it is not available.
 *
 * @globals
 * @table
 * @row{__libc_time_start, pok_time_t, The time of the monotonic clock at the
 *   start of the partition}
 * @endtable
 *
 * @locals
 * @table
 * @row{t, pok_time_t, The time of the monotonic clock}
 * @row{ret, clock_t, The result}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_CLOCK_CLOCK_01}: If the monotonic clock is available,
 *   @p clock() shall return the time of that clock since the start of the
 *   partition, in microseconds.
 *   @traced_from{SRQ_LIBC_TIME_002, SRQ_LIBC_TIME_003}
 *   @traces_to{LLRQ_LIBC_CLOCK_CLOCK_01}
 * - @hlrid{HLRQ_LIBC_CLOCK_CLOCK_02}: If the monotonic clock is not available,
 *   @p clock() shall return -1.
 *   @traced_from{SRQ_LIBC_TIME_002}
 *   @traces_to{LLRQ_LIBC_CLOCK_CLOCK_02}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_CLOCK_CLOCK_01}: If @p pok_syscall2(), called once with
 *   @p{POK_SYSCALL_CLOCK_GETTIME}, @p{CLOCK_MONOTONIC} and the address of @p t,
 *   returns @p{EOK}, @p clock() shall return @p t minus @p{__libc_time_start},
 *   divided by @p{TIME_NSECS_PER_USEC}.
 *   @traced_from{HLRQ_LIBC_CLOCK_CLOCK_01}
 * - @llrid{LLRQ_LIBC_CLOCK_CLOCK_02}: If @p pok_syscall2() returns another
 *   value, @p clock() shall return -1.
 *   @traced_from{HLRQ_LIBC_CLOCK_CLOCK_02}
 *
 * @design
 * 1. Set @p ret to @p{(clock_t) -1}. @llrref{LLRQ_LIBC_CLOCK_CLOCK_02}
 * 2. If @p{pok_syscall2(POK_SYSCALL_CLOCK_GETTIME, (uintptr_t) CLOCK_MONOTONIC,
 *    (uintptr_t) &t)} is equal to @p{EOK}: @llrref{LLRQ_LIBC_CLOCK_CLOCK_01}
 *    1. Set @p ret to
 *       @p{(clock_t) ((t - __libc_time_start) / TIME_NSECS_PER_USEC)}.
 * 3. Return @p ret. @llrref{LLRQ_LIBC_CLOCK_CLOCK_01},
 *    @llrref{LLRQ_LIBC_CLOCK_CLOCK_02}
 *
 * @calls
 * - lja_do_syscall()
 */
clock_t clock(void)
{
    pok_time_t t;
    clock_t ret = (clock_t) -1;

    /*
     * MISRA C:2025 Rule 11.4 deviation: system call arguments are passed as
     * integers; the kernel converts the address back to a pointer.
     */
    if (pok_syscall2(POK_SYSCALL_CLOCK_GETTIME, (uintptr_t) CLOCK_MONOTONIC,
                     (uintptr_t) &t) == EOK) {
        ret = (clock_t) ((t - __libc_time_start) / TIME_NSECS_PER_USEC);
    }
    return ret;
}
