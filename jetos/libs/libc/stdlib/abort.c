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
 * Modified by Kirill Brazhnikov, 2026-11-02: MISRA C:2025: discarded
 * results are cast to void.
 *
 * Modified by Kirill Brazhnikov, 2026-11-03: long lines are wrapped at 80
 * columns.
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
 * Modified by Kirill Brazhnikov, 2026-12-13: abort() never returns (_Noreturn):
 * if the health monitor lets the process go on after the application error
 * "Aborted" (now reported without its null byte), it sets the partition to IDLE
 * mode. Its header gets HLRs, LLRs and design links.
 *
 * Modified by Kirill Brazhnikov, 2026-12-24: abort() is defined without
 * _Noreturn, a promise that nothing would check.
 *
 * Modified by Kirill Brazhnikov, 2026-12-27: the comments use the present names
 * of the libraries.
 */

/**
 * @file
 * abort() of libc.
 */

#include <stdlib.h>
#include <core/syscall.h>

/*
 * MISRA C:2025 Rule 21.8 deviation (this file): it implements abort() of libc.
 */

/**
 * @funcname abort
 *
 * @description
 * Ends the partition abnormally (C standard, POSIX.1-2024): reports the
 * application error "Aborted" to the health monitor and, if the health monitor
 * lets the calling process go on, sets the partition to IDLE mode. It never
 * returns.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{abort_message, static const char[8], The message of the error, with its
 *   null byte}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_ABORT_ABORT_01}: @p abort() shall report the application
 *   error @p{Aborted}, 7 bytes, to the health monitor of the partition.
 *   @traced_from{SRQ_LIBC_STDLIB_002}
 *   @traces_to{LLRQ_LIBC_ABORT_ABORT_01}
 * - @hlrid{HLRQ_LIBC_ABORT_ABORT_02}: If the action of the health monitor lets
 *   the calling process go on, @p abort() shall set the partition to the mode
 *   @p{IDLE}.
 *   @traced_from{SRQ_LIBC_STDLIB_001, SRQ_LIBC_STDLIB_002}
 *   @traces_to{LLRQ_LIBC_ABORT_ABORT_02}
 * - @hlrid{HLRQ_LIBC_ABORT_ABORT_03}: @p abort() shall never return to its
 *   caller.
 *   @traced_from{SRQ_LIBC_STDLIB_001}
 *   @traces_to{LLRQ_LIBC_ABORT_ABORT_02}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_ABORT_ABORT_01}: @p abort() shall call
 *   @p pok_error_raise_application_error() once with @p abort_message and
 *   @p{sizeof(abort_message) - 1U}, ignoring its result.
 *   @traced_from{HLRQ_LIBC_ABORT_ABORT_01}
 * - @llrid{LLRQ_LIBC_ABORT_ABORT_02}: @p abort() shall then call
 *   @p pok_partition_set_mode_current() with @p{POK_PARTITION_MODE_IDLE}, again
 *   each time it returns, ignoring its result, and never return.
 *   @traced_from{HLRQ_LIBC_ABORT_ABORT_02, HLRQ_LIBC_ABORT_ABORT_03}
 *
 * @design
 * 1. Call @p pok_error_raise_application_error() with the arguments
 *    @p abort_message and @p{sizeof(abort_message) - 1U}, and discard the
 *    result. @llrref{LLRQ_LIBC_ABORT_ABORT_01}
 * 2. Repeat forever: @llrref{LLRQ_LIBC_ABORT_ABORT_02}
 *    1. Call @p pok_partition_set_mode_current() with the argument
 *       @p{POK_PARTITION_MODE_IDLE}, and discard the result.
 *
 * @calls
 * - pok_error_raise_application_error()
 * - pok_partition_set_mode_current()
 */
void abort(void)
{
    static const char abort_message[] = "Aborted";

    (void) pok_error_raise_application_error(abort_message,
                                             sizeof(abort_message) - 1U);
    for (;;) {
        /* Setting the IDLE mode doesn't return. */
        (void) pok_partition_set_mode_current(POK_PARTITION_MODE_IDLE);
    }
}
