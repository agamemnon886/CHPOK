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
 * Modified by Kirill Brazhnikov, 2026-11-02: MISRA C:2025: the local
 * variable no longer hides time(); deviations are documented where a
 * guideline can't be followed.
 *
 * Modified by Kirill Brazhnikov, 2026-11-03: MISRA C:2025: one declarator
 * per declaration.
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
 * Modified by Kirill Brazhnikov, 2026-12-12: gmtime_r() converts any time whose
 * year fits in tm_year, before 1970 too, in constant time, with EOVERFLOW if
 * the year doesn't fit, and sets tm_gmtoff and tm_zone; the functions have
 * their requirements.
 *
 * Modified by Kirill Brazhnikov, 2026-12-27: the comments use the present names
 * of the libraries.
 */

/**
 * @file
 * gmtime() and gmtime_r() of libc.
 */

#include <errno.h>
#include <limits.h>
#include <stddef.h>
#include <stdint.h>
#include <time.h>
#include "time_internal.h"

/*
 * MISRA C:2025 Rule 21.10 deviation (this file): it implements some of the
 * <time.h> functions of libc.
 */

/**
 * @funcname gmtime_r
 *
 * @description
 * Converts a calendar time into a broken-down time in UTC, in a structure of
 * the caller (POSIX), for any time whose year fits in @p tm_year.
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
 * @table
 * @row{__libc_time_utc, const char[4], The name of the time zone, "UTC"}
 * @endtable
 *
 * @locals
 * @table
 * @row{days, int64_t, The days since 1 January 1970}
 * @row{secs, int64_t, The seconds since the start of that day}
 * @row{year, int64_t, The year}
 * @row{wday, int64_t, The day of the week, 0 (Sunday) to 6}
 * @row{month, int32_t, The month, 1 to 12}
 * @row{day, int32_t, The day of the month}
 * @row{ret, struct tm *, The result}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_GMTIME_GMTIME_R_01}: If the year of the calendar time at
 *   @p timer fits in @p tm_year (from @p{INT_MIN} plus 1900 to @p{INT_MAX} plus
 *   1900), @p gmtime_r() shall store at @p result the broken-down time in UTC
 *   of the calendar time at @p timer, with @p tm_wday and @p tm_yday,
 *   @p tm_isdst 0, @p tm_gmtoff 0 and @p tm_zone the string @p{"UTC"}, and
 *   return @p result.
 *   @traced_from{SRQ_LIBC_TIME_007}
 *   @traces_to{LLRQ_LIBC_GMTIME_GMTIME_R_01, LLRQ_LIBC_GMTIME_GMTIME_R_02,
 *     LLRQ_LIBC_GMTIME_GMTIME_R_04, LLRQ_LIBC_GMTIME_GMTIME_R_05}
 * - @hlrid{HLRQ_LIBC_GMTIME_GMTIME_R_02}: If the year of the calendar time at
 *   @p timer doesn't fit in @p tm_year, @p gmtime_r() shall set @p errno to
 *   @p{EOVERFLOW} and return NULL without writing at @p result.
 *   @traced_from{SRQ_LIBC_TIME_007, SRQ_LIBC_ERRNO_003}
 *   @traces_to{LLRQ_LIBC_GMTIME_GMTIME_R_01, LLRQ_LIBC_GMTIME_GMTIME_R_02,
 *     LLRQ_LIBC_GMTIME_GMTIME_R_03}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_GMTIME_GMTIME_R_01}: @p gmtime_r() shall take @p days as
 *   the time at @p timer divided by @p{TIME_SECS_PER_DAY} and @p secs as that
 *   time modulo @p{TIME_SECS_PER_DAY}, and if and only if @p secs is negative
 *   add @p{TIME_SECS_PER_DAY} to @p secs and subtract 1 from @p days.
 *   @traced_from{HLRQ_LIBC_GMTIME_GMTIME_R_01, HLRQ_LIBC_GMTIME_GMTIME_R_02}
 * - @llrid{LLRQ_LIBC_GMTIME_GMTIME_R_02}: @p gmtime_r() shall call
 *   @p{__libc_time_civil_from_days()} once with @p days and the addresses of
 *   @p year, @p month and @p day.
 *   @traced_from{HLRQ_LIBC_GMTIME_GMTIME_R_01, HLRQ_LIBC_GMTIME_GMTIME_R_02}
 * - @llrid{LLRQ_LIBC_GMTIME_GMTIME_R_03}: If @p year is less than @p{INT_MIN}
 *   plus @p{TIME_TM_YEAR_BASE} or greater than @p{INT_MAX} plus
 *   @p{TIME_TM_YEAR_BASE}, @p gmtime_r() shall set @p errno to @p{EOVERFLOW}
 *   and return NULL without writing at @p result.
 *   @traced_from{HLRQ_LIBC_GMTIME_GMTIME_R_02}
 * - @llrid{LLRQ_LIBC_GMTIME_GMTIME_R_04}: If @p year is from @p{INT_MIN} plus
 *   @p{TIME_TM_YEAR_BASE} to @p{INT_MAX} plus @p{TIME_TM_YEAR_BASE},
 *   @p gmtime_r() shall take @p days plus @p{TIME_EPOCH_WDAY}, modulo
 *   @p{TIME_DAYS_PER_WEEK}, plus @p{TIME_DAYS_PER_WEEK} if it is negative, as
 *   the day of the week.
 *   @traced_from{HLRQ_LIBC_GMTIME_GMTIME_R_01}
 * - @llrid{LLRQ_LIBC_GMTIME_GMTIME_R_05}: If @p year is from @p{INT_MIN} plus
 *   @p{TIME_TM_YEAR_BASE} to @p{INT_MAX} plus @p{TIME_TM_YEAR_BASE},
 *   @p gmtime_r() shall store @p secs modulo @p{TIME_SECS_PER_MIN} at
 *   @p{result->tm_sec}, @p secs divided by @p{TIME_SECS_PER_MIN}, modulo
 *   @p{TIME_MINS_PER_HOUR}, at @p{result->tm_min}, @p secs divided by
 *   @p{TIME_SECS_PER_HOUR} at @p{result->tm_hour}, @p day at
 *   @p{result->tm_mday}, @p month minus 1 at @p{result->tm_mon}, @p year minus
 *   @p{TIME_TM_YEAR_BASE} at @p{result->tm_year}, the day of the week at
 *   @p{result->tm_wday}, @p days minus the result of
 *   @p{__libc_time_days_from_civil()} for @p year, 1 and 1 at
 *   @p{result->tm_yday}, 0 at @p{result->tm_isdst} and @p{result->tm_gmtoff},
 *   and @p{__libc_time_utc} at @p{result->tm_zone}, and return @p result.
 *   @traced_from{HLRQ_LIBC_GMTIME_GMTIME_R_01}
 *
 * @design
 * 1. Set @p days to @p{*timer / TIME_SECS_PER_DAY}.
 *    @llrref{LLRQ_LIBC_GMTIME_GMTIME_R_01}
 * 2. Set @p secs to @p{*timer % TIME_SECS_PER_DAY}.
 *    @llrref{LLRQ_LIBC_GMTIME_GMTIME_R_01}
 * 3. Set @p ret to @p NULL. @llrref{LLRQ_LIBC_GMTIME_GMTIME_R_03}
 * 4. If @p secs is less than @p 0: @llrref{LLRQ_LIBC_GMTIME_GMTIME_R_01}
 *    1. Add @p{TIME_SECS_PER_DAY} to @p secs.
 *    2. Decrement @p days.
 * 5. Call @p{__libc_time_civil_from_days()} with the arguments @p days,
 *    @p{&year}, @p{&month} and @p{&day}. @llrref{LLRQ_LIBC_GMTIME_GMTIME_R_02}
 * 6. If @p year is less than @p{(int64_t) INT_MIN + TIME_TM_YEAR_BASE} or
 *    @p year is greater than @p{(int64_t) INT_MAX + TIME_TM_YEAR_BASE}:
 *    @llrref{LLRQ_LIBC_GMTIME_GMTIME_R_03}
 *    1. Set @p errno to @p{EOVERFLOW}.
 * 7. Otherwise: @llrref{LLRQ_LIBC_GMTIME_GMTIME_R_04},
 *    @llrref{LLRQ_LIBC_GMTIME_GMTIME_R_05}
 *    1. Set @p wday to @p{(days + TIME_EPOCH_WDAY) % TIME_DAYS_PER_WEEK}.
 *       @llrref{LLRQ_LIBC_GMTIME_GMTIME_R_04}
 *    2. If @p wday is less than @p 0: @llrref{LLRQ_LIBC_GMTIME_GMTIME_R_04}
 *       1. Add @p{TIME_DAYS_PER_WEEK} to @p wday.
 *    3. Set @p{result->tm_sec} to @p{(int) (secs % TIME_SECS_PER_MIN)},
 *       @p{result->tm_min} to
 *       @p{(int) ((secs / TIME_SECS_PER_MIN) % TIME_MINS_PER_HOUR)} and
 *       @p{result->tm_hour} to @p{(int) (secs / TIME_SECS_PER_HOUR)}.
 *       @llrref{LLRQ_LIBC_GMTIME_GMTIME_R_05}
 *    4. Set @p{result->tm_mday} to @p day, @p{result->tm_mon} to @p{month - 1},
 *       @p{result->tm_year} to @p{(int) (year - TIME_TM_YEAR_BASE)} and
 *       @p{result->tm_wday} to @p{(int) wday}.
 *       @llrref{LLRQ_LIBC_GMTIME_GMTIME_R_05}
 *    5. Call @p{__libc_time_days_from_civil()} with the arguments @p year, @p 1
 *       and @p 1, and set @p{result->tm_yday} to @p days minus the result, as
 *       @p{int}. @llrref{LLRQ_LIBC_GMTIME_GMTIME_R_05}
 *    6. Set @p{result->tm_isdst} and @p{result->tm_gmtoff} to @p 0, and
 *       @p{result->tm_zone} to @p{__libc_time_utc}.
 *       @llrref{LLRQ_LIBC_GMTIME_GMTIME_R_05}
 *    7. Set @p ret to @p result. @llrref{LLRQ_LIBC_GMTIME_GMTIME_R_05}
 * 8. Return @p ret. @llrref{LLRQ_LIBC_GMTIME_GMTIME_R_03},
 *    @llrref{LLRQ_LIBC_GMTIME_GMTIME_R_05}
 *
 * @calls
 * - `__libc_time_civil_from_days()`
 * - `__errno_location()`
 * - `__libc_time_days_from_civil()`
 */
struct tm *gmtime_r(const time_t *timer, struct tm *result)
{
    int64_t days = *timer / TIME_SECS_PER_DAY;
    int64_t secs = *timer % TIME_SECS_PER_DAY;
    int64_t year;
    int64_t wday;
    int32_t month;
    int32_t day;
    struct tm *ret = NULL;

    if (secs < 0) {
        secs += TIME_SECS_PER_DAY;
        days--;
    }
    __libc_time_civil_from_days(days, &year, &month, &day);
    if ((year < ((int64_t) INT_MIN + TIME_TM_YEAR_BASE))
        || (year > ((int64_t) INT_MAX + TIME_TM_YEAR_BASE))) {
        errno = EOVERFLOW;
    } else {
        wday = (days + TIME_EPOCH_WDAY) % TIME_DAYS_PER_WEEK;
        if (wday < 0) {
            wday += TIME_DAYS_PER_WEEK;
        }
        result->tm_sec = (int) (secs % TIME_SECS_PER_MIN);
        result->tm_min = (int) ((secs / TIME_SECS_PER_MIN)
                                % TIME_MINS_PER_HOUR);
        result->tm_hour = (int) (secs / TIME_SECS_PER_HOUR);
        result->tm_mday = day;
        result->tm_mon = month - 1;
        result->tm_year = (int) (year - TIME_TM_YEAR_BASE);
        result->tm_wday = (int) wday;
        result->tm_yday = (int) (days
                                 - __libc_time_days_from_civil(year, 1, 1));
        result->tm_isdst = 0;
        result->tm_gmtoff = 0;
        result->tm_zone = __libc_time_utc;
        ret = result;
    }
    return ret;
}

/**
 * @funcname gmtime
 *
 * @description
 * Converts a calendar time into a broken-down time in UTC, in the structure of
 * the library (C standard; not thread-safe).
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
 * - @hlrid{HLRQ_LIBC_GMTIME_GMTIME_01}: If the year of the calendar time at
 *   @p timer fits in @p tm_year (from @p{INT_MIN} plus 1900 to @p{INT_MAX} plus
 *   1900), @p gmtime() shall store the broken-down time in UTC of the calendar
 *   time at @p timer, with @p tm_wday and @p tm_yday, @p tm_isdst 0,
 *   @p tm_gmtoff 0 and @p tm_zone the string @p{"UTC"} in the structure of the
 *   library and return its address.
 *   @traced_from{SRQ_LIBC_TIME_006}
 *   @traces_to{LLRQ_LIBC_GMTIME_GMTIME_01}
 * - @hlrid{HLRQ_LIBC_GMTIME_GMTIME_02}: If the year of the calendar time at
 *   @p timer doesn't fit in @p tm_year, @p gmtime() shall set @p errno to
 *   @p{EOVERFLOW} and return NULL.
 *   @traced_from{SRQ_LIBC_TIME_006, SRQ_LIBC_ERRNO_003}
 *   @traces_to{LLRQ_LIBC_GMTIME_GMTIME_01}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_GMTIME_GMTIME_01}: @p gmtime() shall return the result of
 *   @p gmtime_r(), called once with @p timer and the address of
 *   @p{__libc_time_tm}.
 *   @traced_from{HLRQ_LIBC_GMTIME_GMTIME_01, HLRQ_LIBC_GMTIME_GMTIME_02}
 *
 * @design
 * 1. Call @p gmtime_r() with the arguments @p timer and @p{&__libc_time_tm},
 *    and return the result. @llrref{LLRQ_LIBC_GMTIME_GMTIME_01}
 *
 * @calls
 * - gmtime_r()
 */
struct tm *gmtime(const time_t *timer)
{
    return gmtime_r(timer, &__libc_time_tm);
}
