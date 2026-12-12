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
 */

/**
 * @file
 * clock_gettime() of libpok.
 */

/*
 * MISRA C:2025 Rule 21.10 deviation: this file implements one of the
 * <time.h> functions of libpok's C library.
 */
#include <time.h>
#include <core/syscall.h>

/**
 * @funcname clock_gettime
 *
 * @description
 * Returns the time of a clock (POSIX): the clock_gettime syscall, in seconds
 * and nanoseconds.
 *
 * @params
 * @table
 * @row{clock_id, clockid_t, [in] The clock.}
 * @row{tp, struct timespec *, [out] Where the time is stored.}
 * @endtable
 *
 * @return 0, or -1 on an error (errno isn't set).
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{ret, int32_t, The result of the syscall}
 * @row{t, pok_time_t, The time, in nanoseconds}
 * @endtable
 *
 * @hlr
 *
 * @llr
 *
 * @design
 * 1. Set @p ret to
 *    @p{pok_syscall2(POK_SYSCALL_CLOCK_GETTIME, (uintptr_t)clock_id,}
 *    @p{(uintptr_t)&t)}.
 * 2. If @p ret is not equal to @p{EOK}:
 *    1. Return @p -1.
 * 3. Set @p{tp->tv_sec} to @p{t / 1000000000}.
 * 4. Set @p{tp->tv_nsec} to @p{t % 1000000000}.
 * 5. Return @p 0.
 *
 * @calls
 * - lja_do_syscall()
 */
int clock_gettime(clockid_t clock_id, struct timespec* tp)
{
    pok_time_t t;
    
    /*
     * MISRA C:2025 Rule 11.4 deviation: system call arguments are passed as
     * integers; the kernel converts the address back to a pointer.
     */
    int32_t ret = pok_syscall2(POK_SYSCALL_CLOCK_GETTIME, (uintptr_t)clock_id,
                                 (uintptr_t)&t);
    
    if(ret != EOK) {
        return -1; // TODO: set errno.
    }
    
    tp->tv_sec = t / 1000000000;
    tp->tv_nsec = t % 1000000000;
    
    return 0;
}
