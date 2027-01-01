/*
 * Institute for System Programming of the Russian Academy of Sciences
 * Copyright (C) 2016 ISPRAS
 * Copyright (C) 2026-2027 Kirill Brazhnikov <agamemnon886@gmail.com>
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
 * results are cast to void; the name tables have room for the terminating
 * null character; deviations are documented where a guideline can't be
 * followed.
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
 * Modified by Kirill Brazhnikov, 2026-12-12: asctime() gives a null pointer and
 * EOVERFLOW for a member out of its range or a year outside 1000 to 9999,
 * instead of reading outside its tables; it has its requirements.
 *
 * Modified by Kirill Brazhnikov, 2026-12-27: the comments use the present names
 * of the libraries.
 *
 * Modified by Kirill Brazhnikov, 2027-01-01: __libc_asctime(), which was the
 * body of asctime(), for asctime_r() and ctime_r(), too.
 */

/**
 * @file
 * asctime() of libc, and the conversion for its relatives.
 */

#include <errno.h>
#include <stdint.h>
#include <stdio.h>
#include <time.h>
#include "time_internal.h"

/*
 * MISRA C:2025 Rule 21.6 and Rule 21.10 deviation (this file): it implements
 * asctime() of libc, which formats with snprintf().
 */

/**
 * @funcname __libc_asctime
 *
 * @description
 * Converts a broken-down time into a string of the form "Sun Sep 16 01:03:52
 * 1973\n": the common part of asctime(), asctime_r(), ctime() and ctime_r(). A
 * member out of its range, or a year outside 1000 to 9999, gives a null pointer
 * and @p{EOVERFLOW}.
 *
 * @params
 * @table
 * @row{timeptr, const struct tm *, [in] The broken-down time.}
 * @row{buf, char *, [out] The array for the string: 26 bytes.}
 * @endtable
 *
 * @return @p buf, or NULL with @p errno set.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{wday_name, static const char[TIME_DAYS_PER_WEEK][TIME_ABBREV_SIZE], The
 *   names of the days, from Sunday}
 * @row{mon_name, static const char[TIME_MONTHS_PER_YEAR][TIME_ABBREV_SIZE], The
 *   names of the months, from January}
 * @row{year, int64_t, The year}
 * @row{ret, char *, The result}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_ASCTIME___LIBC_ASCTIME_01}: If the members of @p timeptr
 *   are in their ranges (@p tm_wday from 0 to 6, @p tm_mon from 0 to 11,
 *   @p tm_mday from 1 to 31, @p tm_hour from 0 to 23, @p tm_min from 0 to 59,
 *   @p tm_sec from 0 to 60 and the year (@p tm_year plus 1900) from 1000 to
 *   9999), @p{__libc_asctime()} shall store at @p buf the abbreviated name of
 *   the day, a space, the abbreviated name of the month, the day of the month
 *   in 3 characters, a space, the hour, the minutes and the seconds in 2 digits
 *   each, separated by @p{:}, a space, the year, a newline and a null byte, and
 *   return @p buf.
 *   @traced_from{SRQ_LIBC_TIME_010, SRQ_LIBC_TIME_026}
 *   @traces_to{LLRQ_LIBC_ASCTIME___LIBC_ASCTIME_01,
 *     LLRQ_LIBC_ASCTIME___LIBC_ASCTIME_03}
 * - @hlrid{HLRQ_LIBC_ASCTIME___LIBC_ASCTIME_02}: If a member of @p timeptr is
 *   out of its range, @p{__libc_asctime()} shall set @p errno to @p{EOVERFLOW}
 *   and return NULL.
 *   @traced_from{SRQ_LIBC_TIME_022, SRQ_LIBC_ERRNO_003}
 *   @traces_to{LLRQ_LIBC_ASCTIME___LIBC_ASCTIME_01,
 *     LLRQ_LIBC_ASCTIME___LIBC_ASCTIME_02}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_ASCTIME___LIBC_ASCTIME_01}: @p{__libc_asctime()} shall
 *   take @p tm_year plus @p{TIME_TM_YEAR_BASE} as @p year, in 64 bits.
 *   @traced_from{HLRQ_LIBC_ASCTIME___LIBC_ASCTIME_01,
 *     HLRQ_LIBC_ASCTIME___LIBC_ASCTIME_02}
 * - @llrid{LLRQ_LIBC_ASCTIME___LIBC_ASCTIME_02}: If @p tm_wday less than 0 or
 *   not less than @p{TIME_DAYS_PER_WEEK}, @p tm_mon less than 0 or not less
 *   than @p{TIME_MONTHS_PER_YEAR}, @p tm_mday less than 1 or greater than
 *   @p{TIME_MDAY_MAX}, @p tm_hour less than 0 or not less than
 *   @p{TIME_HOURS_PER_DAY}, @p tm_min less than 0 or not less than
 *   @p{TIME_MINS_PER_HOUR}, @p tm_sec less than 0 or greater than
 *   @p{TIME_SEC_MAX}, or @p year less than @p{TIME_ASCTIME_YEAR_MIN} or greater
 *   than @p{TIME_ASCTIME_YEAR_MAX}, @p{__libc_asctime()} shall set @p errno to
 *   @p{EOVERFLOW} and return NULL.
 *   @traced_from{HLRQ_LIBC_ASCTIME___LIBC_ASCTIME_02}
 * - @llrid{LLRQ_LIBC_ASCTIME___LIBC_ASCTIME_03}: If all these members and
 *   @p year are in their ranges, @p{__libc_asctime()} shall call @p snprintf()
 *   once with @p buf, @p{TIME_ASCTIME_SIZE}, the format
 *   @p{"%.3s %.3s%3d %02d:%02d:%02d %%d\n"}, the name of the day of
 *   @p tm_wday, the name of the month of @p tm_mon, @p tm_mday, @p tm_hour,
 *   @p tm_min, @p tm_sec and @p year, and return @p buf.
 *   @traced_from{HLRQ_LIBC_ASCTIME___LIBC_ASCTIME_01}
 *
 * @design
 * 1. Set @p year to @p{(int64_t) timeptr->tm_year + TIME_TM_YEAR_BASE}.
 *    @llrref{LLRQ_LIBC_ASCTIME___LIBC_ASCTIME_01}
 * 2. Set @p ret to @p NULL. @llrref{LLRQ_LIBC_ASCTIME___LIBC_ASCTIME_02}
 * 3. If @p{timeptr->tm_wday} is less than @p 0 or greater than or equal to
 *    @p{TIME_DAYS_PER_WEEK}, @p{timeptr->tm_mon} less than @p 0 or greater than
 *    or equal to @p{TIME_MONTHS_PER_YEAR}, @p{timeptr->tm_mday} less than @p 1
 *    or greater than @p{TIME_MDAY_MAX}, @p{timeptr->tm_hour} less than @p 0 or
 *    greater than or equal to @p{TIME_HOURS_PER_DAY}, @p{timeptr->tm_min} less
 *    than @p 0 or greater than or equal to @p{TIME_MINS_PER_HOUR},
 *    @p{timeptr->tm_sec} less than @p 0 or greater than @p{TIME_SEC_MAX}, or
 *    @p year less than @p{TIME_ASCTIME_YEAR_MIN} or greater than
 *    @p{TIME_ASCTIME_YEAR_MAX}: @llrref{LLRQ_LIBC_ASCTIME___LIBC_ASCTIME_02}
 *    1. Set @p errno to @p{EOVERFLOW}.
 * 4. Otherwise: @llrref{LLRQ_LIBC_ASCTIME___LIBC_ASCTIME_03}
 *    1. Call @p snprintf() with the arguments @p buf, @p{TIME_ASCTIME_SIZE},
 *       @p{"%.3s %.3s%3d %02d:%02d:%02d %%d\n"},
 *       @p{wday_name[timeptr->tm_wday]}, @p{mon_name[timeptr->tm_mon]},
 *       @p{timeptr->tm_mday}, @p{timeptr->tm_hour}, @p{timeptr->tm_min},
 *       @p{timeptr->tm_sec} and @p{(int) year}, and discard the result.
 *    2. Set @p ret to @p buf.
 * 5. Return @p ret. @llrref{LLRQ_LIBC_ASCTIME___LIBC_ASCTIME_02},
 *    @llrref{LLRQ_LIBC_ASCTIME___LIBC_ASCTIME_03}
 *
 * @calls
 * - `__errno_location()`
 * - snprintf()
 */
char *__libc_asctime(const struct tm *timeptr, char *buf)
{
    static const char wday_name[TIME_DAYS_PER_WEEK][TIME_ABBREV_SIZE] = {
        "Sun", "Mon", "Tue", "Wed", "Thu", "Fri", "Sat"
    };
    static const char mon_name[TIME_MONTHS_PER_YEAR][TIME_ABBREV_SIZE] = {
        "Jan", "Feb", "Mar", "Apr", "May", "Jun",
        "Jul", "Aug", "Sep", "Oct", "Nov", "Dec"
    };
    int64_t year = (int64_t) timeptr->tm_year + TIME_TM_YEAR_BASE;
    char *ret = NULL;

    if ((timeptr->tm_wday < 0) || (timeptr->tm_wday >= TIME_DAYS_PER_WEEK)
        || (timeptr->tm_mon < 0)
        || (timeptr->tm_mon >= TIME_MONTHS_PER_YEAR)
        || (timeptr->tm_mday < 1) || (timeptr->tm_mday > TIME_MDAY_MAX)
        || (timeptr->tm_hour < 0) || (timeptr->tm_hour >= TIME_HOURS_PER_DAY)
        || (timeptr->tm_min < 0) || (timeptr->tm_min >= TIME_MINS_PER_HOUR)
        || (timeptr->tm_sec < 0) || (timeptr->tm_sec > TIME_SEC_MAX)
        || (year < TIME_ASCTIME_YEAR_MIN) || (year > TIME_ASCTIME_YEAR_MAX)) {
        errno = EOVERFLOW;
    } else {
        (void) snprintf(buf, TIME_ASCTIME_SIZE,
                        "%.3s %.3s%3d %02d:%02d:%02d %d\n",
                        wday_name[timeptr->tm_wday],
                        mon_name[timeptr->tm_mon], timeptr->tm_mday,
                        timeptr->tm_hour, timeptr->tm_min, timeptr->tm_sec,
                        (int) year);
        ret = buf;
    }
    return ret;
}

/**
 * @funcname asctime
 *
 * @description
 * Converts a broken-down time into a string of the form "Sun Sep 16 01:03:52
 * 1973\n" in an array of the library (C standard; not thread-safe). A member
 * out of its range, or a year outside 1000 to 9999, gives a null pointer and
 * @p{EOVERFLOW}.
 *
 * @params
 * @table
 * @row{timeptr, const struct tm *, [in] The broken-down time.}
 * @endtable
 *
 * @return The address of the string, or NULL with @p errno set.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{result, static char[TIME_ASCTIME_SIZE], The string}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_ASCTIME_ASCTIME_01}: If the members of @p timeptr are in
 *   their ranges (@p tm_wday from 0 to 6, @p tm_mon from 0 to 11, @p tm_mday
 *   from 1 to 31, @p tm_hour from 0 to 23, @p tm_min from 0 to 59, @p tm_sec
 *   from 0 to 60 and the year (@p tm_year plus 1900) from 1000 to 9999),
 *   @p asctime() shall store in its array the abbreviated name of the day, a
 *   space, the abbreviated name of the month, the day of the month in 3
 *   characters, a space, the hour, the minutes and the seconds in 2 digits
 *   each, separated by @p{:}, a space, the year and a newline, and return the
 *   address of the array.
 *   @traced_from{SRQ_LIBC_TIME_010}
 *   @traces_to{LLRQ_LIBC_ASCTIME_ASCTIME_01}
 * - @hlrid{HLRQ_LIBC_ASCTIME_ASCTIME_02}: If a member of @p timeptr is out of
 *   its range, @p asctime() shall set @p errno to @p{EOVERFLOW} and return
 *   NULL.
 *   @traced_from{SRQ_LIBC_TIME_022, SRQ_LIBC_ERRNO_003}
 *   @traces_to{LLRQ_LIBC_ASCTIME_ASCTIME_01}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_ASCTIME_ASCTIME_01}: @p asctime() shall call
 *   @p{__libc_asctime()} once with @p timeptr and @p result, and return its
 *   result.
 *   @traced_from{HLRQ_LIBC_ASCTIME_ASCTIME_01, HLRQ_LIBC_ASCTIME_ASCTIME_02}
 *
 * @design
 * 1. Return the result of @p{__libc_asctime()} with the arguments @p timeptr
 *    and @p result. @llrref{LLRQ_LIBC_ASCTIME_ASCTIME_01}
 *
 * @calls
 * - `__libc_asctime()`
 */
char *asctime(const struct tm *timeptr)
{
    static char result[TIME_ASCTIME_SIZE];

    return __libc_asctime(timeptr, result);
}
