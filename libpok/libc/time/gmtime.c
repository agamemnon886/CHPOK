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
 */

/**
 * @file
 * gmtime() and gmtime_r() of libpok.
 */

/*
 * MISRA C:2025 Rule 21.10 deviation: this file implements some of the
 * <time.h> functions of libpok's C library.
 */
#include <time.h>

#include "time_internal.h"

/**
 * @funcname gmtime_r
 *
 * @description
 * Converts a calendar time to a broken-down time in UTC (POSIX): days and
 * seconds of the day, then years and months counted one by one (day 0 was a
 * Thursday).
 *
 * @params
 * @table
 * @row{timer, const time_t *, [in] The calendar time.}
 * @row{timeptr, struct tm *, [out] Where the broken-down time is stored.}
 * @endtable
 *
 * @return timeptr.
 *
 * @globals
 * @table
 * @row{days_in_month, const int[2][12], The number of days of each month, in
 *   normal and leap years}
 * @row{t0_year, const int, The year of time 0 (1970)}
 * @row{tm0_year, const int, The year of tm_year 0 (1900)}
 * @endtable
 *
 * @locals
 * @table
 * @row{dayclock, int, The seconds since the day started}
 * @row{dayno, int, The days left}
 * @row{t, time_t, The calendar time}
 * @row{year, int, The year}
 * @endtable
 *
 * @hlr
 *
 * @llr
 *
 * @design
 * 1. Set @p t to the value at @p timer.
 * 2. Set @p year to @p t0_year.
 * 3. Set @p dayclock to @p{(int)(t % SECS_DAY)}.
 * 4. Set @p dayno to @p{(int)(t / SECS_DAY)}.
 * 5. Set @p{timeptr->tm_sec} to @p{dayclock % 60}.
 * 6. Set @p{timeptr->tm_min} to @p{(dayclock % 3600) / 60}.
 * 7. Set @p{timeptr->tm_hour} to @p{dayclock / 3600}.
 * 8. Set @p{timeptr->tm_wday} to @p{(dayno + 4) % 7}.
 * 9. While @p dayno is greater than or equal to @p{days_in_year(year)}:
 *    1. Subtract @p{days_in_year(year)} from @p dayno.
 *    2. Increment @p year.
 * 10. Set @p{timeptr->tm_year} to @p{year - tm0_year}.
 * 11. Set @p{timeptr->tm_yday} to @p dayno.
 * 12. Set @p{timeptr->tm_mon} to @p 0.
 * 13. While @p dayno is greater than or equal to
 *     @p{days_in_month[leap_year(year)][timeptr->tm_mon]}:
 *     1. Subtract @p{days_in_month[leap_year(year)][timeptr->tm_mon]} from
 *        @p dayno.
 *     2. Increment @p{timeptr->tm_mon}.
 * 14. Set @p{timeptr->tm_mday} to @p{dayno + 1}.
 * 15. Set @p{timeptr->tm_isdst} to @p 0.
 * 16. Return @p timeptr.
 *
 * @calls
 * - days_in_year()
 * - leap_year()
 */
struct tm *gmtime_r(const time_t *timer, struct tm* timeptr)
{
    time_t t = *timer;
    int dayclock;
    int dayno;
    int year = t0_year;
 
    /* Extract total number of days and number of seconds since day starts. */
    dayclock = (int)(t % SECS_DAY);
    dayno = (int)(t / SECS_DAY);
 
    timeptr->tm_sec = dayclock % 60;
    timeptr->tm_min = (dayclock % 3600) / 60;
    timeptr->tm_hour = dayclock / 3600;
    timeptr->tm_wday = (dayno + 4) % 7;       /* day 0 was a thursday */
 
    /* Just count years, one by one. */
    while (dayno >= days_in_year(year)) {
        dayno -= days_in_year(year);
        year++;
    }
 
    timeptr->tm_year = year - tm0_year;
    timeptr->tm_yday = dayno;
    timeptr->tm_mon = 0;
 
    /* Compute using tm_yday compute tm_mon and tm_mday. */
    while (dayno >= days_in_month[leap_year(year)][timeptr->tm_mon]) {
        dayno -= days_in_month[leap_year(year)][timeptr->tm_mon];
        timeptr->tm_mon++;
    }
 
    timeptr->tm_mday = dayno + 1;
    timeptr->tm_isdst = 0;

    return timeptr;
}

/**
 * @funcname gmtime
 *
 * @description
 * Converts a calendar time to a broken-down time in UTC (C standard).
 *
 * @params
 * @table
 * @row{timer, const time_t *, [in] The calendar time.}
 * @endtable
 *
 * @return The broken-down time (a static one).
 *
 * @globals
 * @table
 * @row{global_tm, struct tm, The broken-down time of gmtime() and localtime()}
 * @endtable
 *
 * @locals
 * None.
 *
 * @hlr
 *
 * @llr
 *
 * @design
 * 1. Call @p gmtime_r() with the arguments @p timer and the address of
 *    @p global_tm, and return its result.
 *
 * @calls
 * - gmtime_r()
 */
struct tm *gmtime(const time_t *timer)
{
    return gmtime_r(timer, &global_tm);
}
