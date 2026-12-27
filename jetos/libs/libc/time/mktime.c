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
 * all if/else/loop bodies; discarded results are cast to void; deviations
 * are documented where a guideline can't be followed.
 *
 * Modified by Kirill Brazhnikov, 2026-11-03: MISRA C:2025: operands of
 * mixed precedence are parenthesized.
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
 * Modified by Kirill Brazhnikov, 2026-12-12: mktime() takes every member as it
 * is, before 1970 too, sets them in their ranges through gmtime_r(), and gives
 * EOVERFLOW if the year doesn't fit in tm_year; it has its requirements.
 *
 * Modified by Kirill Brazhnikov, 2026-12-27: the comments use the present names
 * of the libraries.
 */

/**
 * @file
 * mktime() of libc.
 */

#include <stdint.h>
#include <time.h>
#include "time_internal.h"

/*
 * MISRA C:2025 Rule 21.10 deviation (this file): it implements one of the
 * <time.h> functions of libc.
 */

/**
 * @funcname mktime
 *
 * @description
 * Converts a broken-down local time into a calendar time (C standard): the time
 * zone is UTC; the members are taken as they are, out of their ranges too, and
 * are then set to the broken-down time of the result, in their ranges.
 * @p tm_isdst is ignored: UTC has no daylight saving time.
 *
 * @params
 * @table
 * @row{timeptr, struct tm *, [in,out] The broken-down time.}
 * @endtable
 *
 * @return The calendar time, or -1 with @p errno set.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{norm, struct tm, The broken-down time of the result}
 * @row{t, time_t, The calendar time}
 * @row{result, time_t, The result}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_MKTIME_MKTIME_01}: If the year of the time that the
 *   members of @p timeptr give (each taken as it is, in UTC, @p tm_isdst
 *   ignored) fits in @p tm_year, @p mktime() shall set @p tzname as @p tzset()
 *   does, set the members of @p timeptr to the broken-down time in UTC of that
 *   time, in their ranges, with @p tm_wday, @p tm_yday, @p tm_isdst 0,
 *   @p tm_gmtoff 0 and @p tm_zone @p{"UTC"}, and return it in seconds since the
 *   Epoch.
 *   @traced_from{SRQ_LIBC_TIME_005, SRQ_LIBC_TIME_017}
 *   @traces_to{LLRQ_LIBC_MKTIME_MKTIME_01, LLRQ_LIBC_MKTIME_MKTIME_02}
 * - @hlrid{HLRQ_LIBC_MKTIME_MKTIME_02}: If the year of that time doesn't fit in
 *   @p tm_year, @p mktime() shall set @p errno to @p{EOVERFLOW}, leave
 *   @p{*timeptr} as it is and return -1.
 *   @traced_from{SRQ_LIBC_TIME_005, SRQ_LIBC_ERRNO_003}
 *   @traces_to{LLRQ_LIBC_MKTIME_MKTIME_01, LLRQ_LIBC_MKTIME_MKTIME_03}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_MKTIME_MKTIME_01}: @p mktime() shall call @p tzset() once,
 *   then @p{__libc_time_seconds()} once with @p timeptr, and @p gmtime_r() once
 *   with the address of its result and the address of @p norm.
 *   @traced_from{HLRQ_LIBC_MKTIME_MKTIME_01, HLRQ_LIBC_MKTIME_MKTIME_02}
 * - @llrid{LLRQ_LIBC_MKTIME_MKTIME_02}: If @p gmtime_r() returns an address,
 *   @p mktime() shall copy @p norm to @p{*timeptr} and return the result of
 *   @p{__libc_time_seconds()}.
 *   @traced_from{HLRQ_LIBC_MKTIME_MKTIME_01}
 * - @llrid{LLRQ_LIBC_MKTIME_MKTIME_03}: If @p gmtime_r() returns NULL,
 *   @p mktime() shall return -1 without writing at @p timeptr.
 *   @traced_from{HLRQ_LIBC_MKTIME_MKTIME_02}
 *
 * @design
 * 1. Set @p result to @p{(time_t) -1}. @llrref{LLRQ_LIBC_MKTIME_MKTIME_03}
 * 2. Call @p tzset(). @llrref{LLRQ_LIBC_MKTIME_MKTIME_01}
 * 3. Call @p{__libc_time_seconds()} with the argument @p timeptr, and store the
 *    result in @p t. @llrref{LLRQ_LIBC_MKTIME_MKTIME_01}
 * 4. If the result of @p gmtime_r() for @p{&t} and @p{&norm} is not equal to
 *    @p NULL: @llrref{LLRQ_LIBC_MKTIME_MKTIME_01},
 *    @llrref{LLRQ_LIBC_MKTIME_MKTIME_02}
 *    1. Set @p{*timeptr} to @p norm. @llrref{LLRQ_LIBC_MKTIME_MKTIME_02}
 *    2. Set @p result to @p t. @llrref{LLRQ_LIBC_MKTIME_MKTIME_02}
 * 5. Return @p result. @llrref{LLRQ_LIBC_MKTIME_MKTIME_02},
 *    @llrref{LLRQ_LIBC_MKTIME_MKTIME_03}
 *
 * @calls
 * - tzset()
 * - `__libc_time_seconds()`
 * - gmtime_r()
 */
time_t mktime(struct tm *timeptr)
{
    struct tm norm;
    time_t t;
    time_t result = (time_t) -1;

    tzset();
    t = (time_t) __libc_time_seconds(timeptr);
    if (gmtime_r(&t, &norm) != NULL) {
        *timeptr = norm;
        result = t;
    }
    return result;
}
