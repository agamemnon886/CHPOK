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
 * Modified by Kirill Brazhnikov, 2026-11-02: MISRA C:2025: deviations are
 * documented where a guideline can't be followed.
 *
 * Modified by Kirill Brazhnikov, 2026-11-08: Doxygen headers for the file
 * and its functions.
 *
 * Modified by Kirill Brazhnikov, 2026-12-05: the Doxygen comments are written
 * with the commands of misc/docs/Doxyfile.common (README.md, "Commands"):
 * code as @p, the tables as @table and @row (@params_macro and @d for
 * macros), the trace lists as @traced_from and @traces_to, the names in
 * @funcname, @typename, @macroname and @calls without backticks.
 *
 * Modified by Kirill Brazhnikov, 2026-12-12: ctime() gives a null pointer if
 * localtime() fails; it has its requirements.
 *
 * Modified by Kirill Brazhnikov, 2026-12-27: the comments use the present names
 * of the libraries.
 */

/**
 * @file
 * ctime() of libc.
 */

#include <stddef.h>
#include <time.h>

/*
 * MISRA C:2025 Rule 21.10 deviation (this file): it implements one of the
 * <time.h> functions of libc.
 */

/**
 * @funcname ctime
 *
 * @description
 * Converts a calendar time into a string as asctime(localtime()) does (C
 * standard; not thread-safe).
 *
 * @params
 * @table
 * @row{timer, const time_t *, [in] The calendar time, in seconds since the
 *   Epoch.}
 * @endtable
 *
 * @return The string of asctime(), or NULL with @p errno set.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{tm, struct tm *, The broken-down local time}
 * @row{ret, char *, The result}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_CTIME_CTIME_01}: If the year of the calendar time at
 *   @p timer is from 1000 to 9999, @p ctime() shall return the string that
 *   @p asctime() gives for the broken-down local time of that time.
 *   @traced_from{SRQ_LIBC_TIME_011}
 *   @traces_to{LLRQ_LIBC_CTIME_CTIME_01, LLRQ_LIBC_CTIME_CTIME_03}
 * - @hlrid{HLRQ_LIBC_CTIME_CTIME_02}: If the year of the calendar time at
 *   @p timer is outside 1000 to 9999 (it may not fit in @p tm_year), @p ctime()
 *   shall set @p errno to @p{EOVERFLOW} and return NULL.
 *   @traced_from{SRQ_LIBC_TIME_011, SRQ_LIBC_ERRNO_003}
 *   @traces_to{LLRQ_LIBC_CTIME_CTIME_01, LLRQ_LIBC_CTIME_CTIME_02,
 *     LLRQ_LIBC_CTIME_CTIME_03}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_CTIME_CTIME_01}: @p ctime() shall call @p localtime() once
 *   with @p timer.
 *   @traced_from{HLRQ_LIBC_CTIME_CTIME_01, HLRQ_LIBC_CTIME_CTIME_02}
 * - @llrid{LLRQ_LIBC_CTIME_CTIME_02}: If @p localtime() returns NULL,
 *   @p ctime() shall return NULL without calling @p asctime().
 *   @traced_from{HLRQ_LIBC_CTIME_CTIME_02}
 * - @llrid{LLRQ_LIBC_CTIME_CTIME_03}: If @p localtime() returns an address,
 *   @p ctime() shall return the result of @p asctime(), called once with that
 *   address.
 *   @traced_from{HLRQ_LIBC_CTIME_CTIME_01, HLRQ_LIBC_CTIME_CTIME_02}
 *
 * @design
 * 1. Call @p localtime() with the argument @p timer, and store the result in
 *    @p tm. @llrref{LLRQ_LIBC_CTIME_CTIME_01}
 * 2. Set @p ret to @p NULL. @llrref{LLRQ_LIBC_CTIME_CTIME_02}
 * 3. If @p tm is not equal to @p NULL: @llrref{LLRQ_LIBC_CTIME_CTIME_02},
 *    @llrref{LLRQ_LIBC_CTIME_CTIME_03}
 *    1. Call @p asctime() with the argument @p tm, and store the result in
 *       @p ret. @llrref{LLRQ_LIBC_CTIME_CTIME_03}
 * 4. Return @p ret. @llrref{LLRQ_LIBC_CTIME_CTIME_02},
 *    @llrref{LLRQ_LIBC_CTIME_CTIME_03}
 *
 * @calls
 * - localtime()
 * - asctime()
 */
char *ctime(const time_t *timer)
{
    struct tm *tm = localtime(timer);
    char *ret = NULL;

    if (tm != NULL) {
        ret = asctime(tm);
    }
    return ret;
}
