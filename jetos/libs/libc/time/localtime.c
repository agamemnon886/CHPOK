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
 * Modified by Kirill Brazhnikov, 2026-12-12: the local time is UTC:
 * localtime_r() gives the time of gmtime_r() and localtime() calls tzset()
 * first; the functions have their requirements.
 *
 * Modified by Kirill Brazhnikov, 2026-12-27: the comments use the present names
 * of the libraries.
 */

/**
 * @file
 * localtime() and localtime_r() of libc.
 */

#include <time.h>
#include "time_internal.h"

/*
 * MISRA C:2025 Rule 21.10 deviation (this file): it implements some of the
 * <time.h> functions of libc.
 */

/**
 * @funcname localtime_r
 *
 * @description
 * Converts a calendar time into a broken-down local time, in a structure of the
 * caller (POSIX): the time zone is UTC, so it is the time of gmtime_r().
 *
 * @params
 * @table
 * @row{timer, const time_t *, [in] The calendar time, in seconds since the
 *   Epoch.}
 * @row{result, struct tm *, [out] Where the broken-down time is stored.}
 * @endtable
 *
 * @return @p result, or NULL with @p errno set if the year doesn't fit.
 *
 * @globals
 * None.
 *
 * @locals
 * None.
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_LOCALTIME_LOCALTIME_R_01}: If the year of the calendar
 *   time at @p timer fits in @p tm_year (from @p{INT_MIN} plus 1900 to
 *   @p{INT_MAX} plus 1900), @p localtime_r() shall store at @p result the
 *   broken-down time in UTC of the calendar time at @p timer, with @p tm_wday
 *   and @p tm_yday, @p tm_isdst 0, @p tm_gmtoff 0 and @p tm_zone the string
 *   @p{"UTC"}, the local time, and return @p result.
 *   @traced_from{SRQ_LIBC_TIME_009, SRQ_LIBC_TIME_017}
 *   @traces_to{LLRQ_LIBC_LOCALTIME_LOCALTIME_R_01}
 * - @hlrid{HLRQ_LIBC_LOCALTIME_LOCALTIME_R_02}: If the year of the calendar
 *   time at @p timer doesn't fit in @p tm_year, @p localtime_r() shall set
 *   @p errno to @p{EOVERFLOW} and return NULL without writing at @p result.
 *   @traced_from{SRQ_LIBC_TIME_009, SRQ_LIBC_ERRNO_003}
 *   @traces_to{LLRQ_LIBC_LOCALTIME_LOCALTIME_R_01}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_LOCALTIME_LOCALTIME_R_01}: @p localtime_r() shall return
 *   the result of @p gmtime_r(), called once with @p timer and @p result.
 *   @traced_from{HLRQ_LIBC_LOCALTIME_LOCALTIME_R_01,
 *     HLRQ_LIBC_LOCALTIME_LOCALTIME_R_02}
 *
 * @design
 * 1. Call @p gmtime_r() with the arguments @p timer and @p result, and return
 *    the result. @llrref{LLRQ_LIBC_LOCALTIME_LOCALTIME_R_01}
 *
 * @calls
 * - gmtime_r()
 */
struct tm *localtime_r(const time_t *timer, struct tm *result)
{
    return gmtime_r(timer, result);
}

/**
 * @funcname localtime
 *
 * @description
 * Converts a calendar time into a broken-down local time, in the structure of
 * the library (C standard; not thread-safe), after tzset(): the time zone is
 * UTC.
 *
 * @params
 * @table
 * @row{timer, const time_t *, [in] The calendar time, in seconds since the
 *   Epoch.}
 * @endtable
 *
 * @return The address of the structure, or NULL with @p errno set.
 *
 * @globals
 * @table
 * @row{__libc_time_tm, struct tm, The broken-down time of gmtime() and
 *   localtime()}
 * @endtable
 *
 * @locals
 * None.
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_LOCALTIME_LOCALTIME_01}: If the year of the calendar time
 *   at @p timer fits in @p tm_year (from @p{INT_MIN} plus 1900 to @p{INT_MAX}
 *   plus 1900), @p localtime() shall set @p tzname as @p tzset() does, store
 *   the broken-down time in UTC of the calendar time at @p timer, with
 *   @p tm_wday and @p tm_yday, @p tm_isdst 0, @p tm_gmtoff 0 and @p tm_zone the
 *   string @p{"UTC"}, the local time, in the structure of the library and
 *   return its address.
 *   @traced_from{SRQ_LIBC_TIME_008, SRQ_LIBC_TIME_017}
 *   @traces_to{LLRQ_LIBC_LOCALTIME_LOCALTIME_01}
 * - @hlrid{HLRQ_LIBC_LOCALTIME_LOCALTIME_02}: If the year of the calendar time
 *   at @p timer doesn't fit in @p tm_year, @p localtime() shall set @p errno to
 *   @p{EOVERFLOW} and return NULL.
 *   @traced_from{SRQ_LIBC_TIME_008, SRQ_LIBC_ERRNO_003}
 *   @traces_to{LLRQ_LIBC_LOCALTIME_LOCALTIME_01}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_LOCALTIME_LOCALTIME_01}: @p localtime() shall call
 *   @p tzset() once, then return the result of @p localtime_r(), called once
 *   with @p timer and the address of @p{__libc_time_tm}.
 *   @traced_from{HLRQ_LIBC_LOCALTIME_LOCALTIME_01,
 *     HLRQ_LIBC_LOCALTIME_LOCALTIME_02}
 *
 * @design
 * 1. Call @p tzset(). @llrref{LLRQ_LIBC_LOCALTIME_LOCALTIME_01}
 * 2. Call @p localtime_r() with the arguments @p timer and @p{&__libc_time_tm},
 *    and return the result. @llrref{LLRQ_LIBC_LOCALTIME_LOCALTIME_01}
 *
 * @calls
 * - tzset()
 * - localtime_r()
 */
struct tm *localtime(const time_t *timer)
{
    tzset();
    return localtime_r(timer, &__libc_time_tm);
}
