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
 * all if/else/loop bodies; essentially Boolean conditions; time() returns
 * (time_t)-1 if the system call fails (the result was uninitialized);
 * deviations are documented where a guideline can't be followed.
 *
 * Modified by Kirill Brazhnikov, 2026-11-08: Doxygen headers for the file
 * and its functions.
 *
 * Modified by Kirill Brazhnikov, 2026-11-14: The function headers no longer
 * have a step for the declaration of a local variable; the @locals table
 * describes it, and an initialized one is set in a step.
 *
 * Modified by Kirill Brazhnikov, 2026-12-05: the Doxygen comments are written
 * with the commands of misc/docs/Doxyfile.common (README.md, "Commands"):
 * code as @p, the tables as @table and @row (@params_macro and @d for
 * macros), the trace lists as @traced_from and @traces_to, the names in
 * @funcname, @typename, @macroname and @calls without backticks.
 *
 * Modified by Kirill Brazhnikov, 2026-12-12: the results of the kernel's
 * services are EOK and the error numbers of POSIX (<errno.h>) instead of the
 * POK_ERRNO_* codes, and their type is int32_t instead of pok_ret_e. time()
 * names its argument tloc and has its requirements.
 *
 * Modified by Kirill Brazhnikov, 2026-12-27: the comments use the present names
 * of the libraries.
 */

/**
 * @file
 * time() of libc.
 */

#include <stddef.h>
#include <stdint.h>
#include <time.h>
#include <errno.h>
#include <core/syscall.h>

/*
 * MISRA C:2025 Rule 21.10 deviation (this file): it implements one of the
 * <time.h> functions of libc.
 */

/**
 * @funcname time
 *
 * @description
 * Gives the calendar time, in seconds since the Epoch (the time system call),
 * and stores it where its argument points unless it is a null pointer.
 *
 * @params
 * @table
 * @row{tloc, time_t *, [out] Where the time is also stored, or NULL.}
 * @endtable
 *
 * @return The calendar time, or -1 if it is not available.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{t, time_t, The time}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_TIME_TIME_01}: If the calendar time is available,
 *   @p time() shall return it, in seconds since the Epoch, and store it at
 *   @p tloc unless @p tloc is NULL.
 *   @traced_from{SRQ_LIBC_TIME_001}
 *   @traces_to{LLRQ_LIBC_TIME_TIME_01, LLRQ_LIBC_TIME_TIME_03,
 *     LLRQ_LIBC_TIME_TIME_04}
 * - @hlrid{HLRQ_LIBC_TIME_TIME_02}: If the calendar time is not available,
 *   @p time() shall return -1 and store -1 at @p tloc unless @p tloc is NULL.
 *   @traced_from{SRQ_LIBC_TIME_001}
 *   @traces_to{LLRQ_LIBC_TIME_TIME_02, LLRQ_LIBC_TIME_TIME_03,
 *     LLRQ_LIBC_TIME_TIME_04}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_TIME_TIME_01}: @p time() shall call @p pok_syscall1() once
 *   with @p{POK_SYSCALL_TIME} and the address of @p t, and keep @p t if it
 *   returns @p{EOK}.
 *   @traced_from{HLRQ_LIBC_TIME_TIME_01}
 * - @llrid{LLRQ_LIBC_TIME_TIME_02}: If @p pok_syscall1() returns another value,
 *   @p time() shall set @p t to -1.
 *   @traced_from{HLRQ_LIBC_TIME_TIME_02}
 * - @llrid{LLRQ_LIBC_TIME_TIME_03}: If and only if @p tloc is not NULL,
 *   @p time() shall store @p t at @p tloc.
 *   @traced_from{HLRQ_LIBC_TIME_TIME_01, HLRQ_LIBC_TIME_TIME_02}
 * - @llrid{LLRQ_LIBC_TIME_TIME_04}: @p time() shall return @p t.
 *   @traced_from{HLRQ_LIBC_TIME_TIME_01, HLRQ_LIBC_TIME_TIME_02}
 *
 * @design
 * 1. If @p{pok_syscall1(POK_SYSCALL_TIME, (uintptr_t) &t)} is not equal to
 *    @p{EOK}: @llrref{LLRQ_LIBC_TIME_TIME_01}, @llrref{LLRQ_LIBC_TIME_TIME_02}
 *    1. Set @p t to @p{(time_t) -1}. @llrref{LLRQ_LIBC_TIME_TIME_02}
 * 2. If @p tloc is not equal to @p NULL: @llrref{LLRQ_LIBC_TIME_TIME_03}
 *    1. Set @p{*tloc} to @p t.
 * 3. Return @p t. @llrref{LLRQ_LIBC_TIME_TIME_04}
 *
 * @calls
 * - lja_do_syscall()
 */
time_t time(time_t *tloc)
{
    time_t t;

    /*
     * MISRA C:2025 Rule 11.4 deviation: system call arguments are passed as
     * integers; the kernel converts the address back to a pointer.
     */
    if (pok_syscall1(POK_SYSCALL_TIME, (uintptr_t) &t) != EOK) {
        t = (time_t) -1;
    }
    if (tloc != NULL) {
        *tloc = t;
    }
    return t;
}
