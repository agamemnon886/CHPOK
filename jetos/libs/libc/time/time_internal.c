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
 * Modified by Kirill Brazhnikov, 2026-11-03: MISRA C:2025: defines the
 * date constants declared in time_internal.h.
 *
 * Modified by Kirill Brazhnikov, 2026-12-12: the tables days_in_month, tm0_year
 * and t0_year, the variable timezone and the pointer current_locale_time are
 * removed, and global_tm is renamed __libc_time_tm: the dates are computed by
 * __libc_time_days_from_civil() and __libc_time_civil_from_days(), for any
 * year, __libc_time_seconds() gives the seconds of a broken-down time and
 * __libc_time_init() records the start of the partition for clock(); each
 * function has its requirements.
 *
 * Modified by Kirill Brazhnikov, 2026-12-24: if and else instead of the
 * conditional operator.
 *
 * Modified by Kirill Brazhnikov, 2026-12-27: the comments use the present names
 * of the libraries.
 *
 * Modified by Kirill Brazhnikov, 2026-12-31: __libc_time_init() and
 * __libc_time_start are removed: the kernel counts the time of clock().
 * __libc_time_nsecs(), __libc_time_split(), __libc_time_now(),
 * __libc_time_add() and __libc_time_check_clock().
 */

/**
 * @file
 * The data and the date computations shared by the <time.h> functions of libc.
 */

#include <errno.h>
#include <stdint.h>
#include <time.h>
#include <core/syscall.h>
#include "time_internal.h"

/*
 * MISRA C:2025 Rule 21.10 deviation (this file): it implements the internals of
 * the <time.h> functions of libc.
 */

/*
 * MISRA C:2025 Rule 5.10 deviation (this file): the shared data and
 * functions have names reserved for the implementation (__libc_), not to
 * take names of the application.
 */

/* The broken-down time of gmtime() and localtime(). */
struct tm __libc_time_tm;

/* The name of the time zone. */
const char __libc_time_utc[4] = "UTC";

/**
 * @funcname __libc_time_days_from_civil
 *
 * @description
 * Gives the number of days from 1 January 1970 to a date of the proleptic
 * Gregorian calendar, for any year (the algorithm of Howard Hinnant): the year
 * is counted from March, so that the leap day ends it, and the days by eras of
 * 400 years. A day outside the month counts the days after its first day.
 *
 * @params
 * @table
 * @row{year, int64_t, [in] The year.}
 * @row{month, int64_t, [in] The month, from 1 to 12.}
 * @row{day, int64_t, [in] The day of the month: 1 for its first day, more or
 *   less for the days after or before it.}
 * @endtable
 *
 * @return The number of days, negative before 1970.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{y, int64_t, The year, counted from March}
 * @row{era, int64_t, The era of 400 years of @p y}
 * @row{yoe, int64_t, The year of the era, 0 to 399}
 * @row{mp, int64_t, The month counted from March, 0 to 11}
 * @row{doy, int64_t, The day of the year counted from March}
 * @row{doe, int64_t, The day of the era}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_TIME_INTERNAL___LIBC_TIME_DAYS_FROM_CIVIL_01}: For a year,
 *   a month from 1 to 12 and a day, @p{__libc_time_days_from_civil()} shall
 *   return the number of days from 1 January 1970 to the day @p day of that
 *   month of that year (its first day plus @p day minus 1), negative before 1
 *   January 1970.
 *   @traced_from{SRQ_LIBC_TIME_005, SRQ_LIBC_TIME_006}
 *   @traces_to{LLRQ_LIBC_TIME_INTERNAL___LIBC_TIME_DAYS_FROM_CIVIL_01,
 *     LLRQ_LIBC_TIME_INTERNAL___LIBC_TIME_DAYS_FROM_CIVIL_02,
 *     LLRQ_LIBC_TIME_INTERNAL___LIBC_TIME_DAYS_FROM_CIVIL_03,
 *     LLRQ_LIBC_TIME_INTERNAL___LIBC_TIME_DAYS_FROM_CIVIL_04,
 *     LLRQ_LIBC_TIME_INTERNAL___LIBC_TIME_DAYS_FROM_CIVIL_05}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_TIME_INTERNAL___LIBC_TIME_DAYS_FROM_CIVIL_01}: If @p month
 *   is less than or equal to @p{TIME_FEBRUARY} (1 or 2),
 *   @p{__libc_time_days_from_civil()} shall count from the year before (@p y is
 *   @p year minus 1) and take @p month plus @p{TIME_MONTHS_PER_YEAR} minus
 *   @p{TIME_MARCH} as @p mp.
 *   @traced_from{HLRQ_LIBC_TIME_INTERNAL___LIBC_TIME_DAYS_FROM_CIVIL_01}
 * - @llrid{LLRQ_LIBC_TIME_INTERNAL___LIBC_TIME_DAYS_FROM_CIVIL_02}: If @p month
 *   is greater than @p{TIME_FEBRUARY}, @p{__libc_time_days_from_civil()} shall
 *   take @p year as @p y and @p month minus @p{TIME_MARCH} as @p mp.
 *   @traced_from{HLRQ_LIBC_TIME_INTERNAL___LIBC_TIME_DAYS_FROM_CIVIL_01}
 * - @llrid{LLRQ_LIBC_TIME_INTERNAL___LIBC_TIME_DAYS_FROM_CIVIL_03}: If @p y is
 *   0 or more, @p{__libc_time_days_from_civil()} shall take @p y divided by
 *   @p{TIME_YEARS_PER_ERA} as @p era.
 *   @traced_from{HLRQ_LIBC_TIME_INTERNAL___LIBC_TIME_DAYS_FROM_CIVIL_01}
 * - @llrid{LLRQ_LIBC_TIME_INTERNAL___LIBC_TIME_DAYS_FROM_CIVIL_04}: If @p y is
 *   negative, @p{__libc_time_days_from_civil()} shall take @p y minus
 *   @p{TIME_YEARS_PER_ERA} plus 1, divided by @p{TIME_YEARS_PER_ERA}, as @p era
 *   (rounded down).
 *   @traced_from{HLRQ_LIBC_TIME_INTERNAL___LIBC_TIME_DAYS_FROM_CIVIL_01}
 * - @llrid{LLRQ_LIBC_TIME_INTERNAL___LIBC_TIME_DAYS_FROM_CIVIL_05}:
 *   @p{__libc_time_days_from_civil()} shall return @p era times
 *   @p{TIME_DAYS_PER_ERA} plus @p doe minus @p{TIME_DAYS_TO_EPOCH}, where
 *   @p yoe is @p y minus @p era times @p{TIME_YEARS_PER_ERA}, @p doy is
 *   @p{TIME_MONTH_CYCLE_DAYS} times @p mp plus @p{TIME_MONTH_CYCLE_ROUND},
 *   divided by @p{TIME_MONTH_CYCLE_MONTHS}, plus @p day minus 1, and @p doe is
 *   @p yoe times @p{TIME_DAYS_PER_YEAR} plus @p yoe divided by
 *   @p{TIME_YEARS_PER_LEAP}, minus @p yoe divided by
 *   @p{TIME_YEARS_PER_CENTURY}, plus @p doy.
 *   @traced_from{HLRQ_LIBC_TIME_INTERNAL___LIBC_TIME_DAYS_FROM_CIVIL_01}
 *
 * @design
 * 1. If @p month is less than or equal to @p{TIME_FEBRUARY}:
 *    @llrref{LLRQ_LIBC_TIME_INTERNAL___LIBC_TIME_DAYS_FROM_CIVIL_01}
 *    1. Set @p y to @p{year - 1}.
 *    2. Set @p mp to @p{month + (TIME_MONTHS_PER_YEAR - TIME_MARCH)}.
 * 2. Otherwise: @llrref{LLRQ_LIBC_TIME_INTERNAL___LIBC_TIME_DAYS_FROM_CIVIL_02}
 *    1. Set @p y to @p year.
 *    2. Set @p mp to @p{month - TIME_MARCH}.
 * 3. If @p y is greater than or equal to @p 0:
 *    @llrref{LLRQ_LIBC_TIME_INTERNAL___LIBC_TIME_DAYS_FROM_CIVIL_03}
 *    1. Set @p era to @p{y / TIME_YEARS_PER_ERA}.
 * 4. Otherwise: @llrref{LLRQ_LIBC_TIME_INTERNAL___LIBC_TIME_DAYS_FROM_CIVIL_04}
 *    1. Set @p era to @p{(y - (TIME_YEARS_PER_ERA - 1)) / TIME_YEARS_PER_ERA}.
 * 5. Set @p yoe to @p{y - (era * TIME_YEARS_PER_ERA)}.
 *    @llrref{LLRQ_LIBC_TIME_INTERNAL___LIBC_TIME_DAYS_FROM_CIVIL_05}
 * 6. Set @p doy to @p{((((TIME_MONTH_CYCLE_DAYS * mp) + TIME_MONTH_CYCLE_ROUND)
 *    / TIME_MONTH_CYCLE_MONTHS) + day) - 1}.
 *    @llrref{LLRQ_LIBC_TIME_INTERNAL___LIBC_TIME_DAYS_FROM_CIVIL_05}
 * 7. Set @p doe to @p{(((yoe * TIME_DAYS_PER_YEAR) + (yoe /
 *    TIME_YEARS_PER_LEAP)) - (yoe / TIME_YEARS_PER_CENTURY)) + doy}.
 *    @llrref{LLRQ_LIBC_TIME_INTERNAL___LIBC_TIME_DAYS_FROM_CIVIL_05}
 * 8. Return @p{((era * TIME_DAYS_PER_ERA) + doe) - TIME_DAYS_TO_EPOCH}.
 *    @llrref{LLRQ_LIBC_TIME_INTERNAL___LIBC_TIME_DAYS_FROM_CIVIL_05}
 *
 * @calls
 * None.
 */
int64_t __libc_time_days_from_civil(int64_t year, int64_t month, int64_t day)
{
    int64_t y;
    int64_t mp;
    int64_t era;

    if (month <= TIME_FEBRUARY) {
        y = year - 1;
        mp = month + (TIME_MONTHS_PER_YEAR - TIME_MARCH);
    } else {
        y = year;
        mp = month - TIME_MARCH;
    }
    if (y >= 0) {
        era = y / TIME_YEARS_PER_ERA;
    } else {
        era = (y - (TIME_YEARS_PER_ERA - 1)) / TIME_YEARS_PER_ERA;
    }

    int64_t yoe = y - (era * TIME_YEARS_PER_ERA);
    int64_t doy = ((((TIME_MONTH_CYCLE_DAYS * mp) + TIME_MONTH_CYCLE_ROUND)
                    / TIME_MONTH_CYCLE_MONTHS) + day) - 1;
    int64_t doe = (((yoe * TIME_DAYS_PER_YEAR) + (yoe / TIME_YEARS_PER_LEAP))
                   - (yoe / TIME_YEARS_PER_CENTURY)) + doy;

    return ((era * TIME_DAYS_PER_ERA) + doe) - TIME_DAYS_TO_EPOCH;
}

/**
 * @funcname __libc_time_civil_from_days
 *
 * @description
 * Gives the date of the proleptic Gregorian calendar that is a number of days
 * after 1 January 1970, for any number (the algorithm of Howard Hinnant, the
 * inverse of __libc_time_days_from_civil()).
 *
 * @params
 * @table
 * @row{days, int64_t, [in] The number of days, negative before 1970.}
 * @row{year, int64_t *, [out] Where the year is stored.}
 * @row{month, int32_t *, [out] Where the month, from 1 to 12, is stored.}
 * @row{day, int32_t *, [out] Where the day of the month, from 1 to 31, is
 *   stored.}
 * @endtable
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{z, int64_t, The days counted from 1 March of the year 0}
 * @row{era, int64_t, The era of 400 years of @p z}
 * @row{doe, int64_t, The day of the era}
 * @row{yoe, int64_t, The year of the era, counted from March}
 * @row{doy, int64_t, The day of that year}
 * @row{mp, int64_t, The month counted from March, 0 to 11}
 * @row{m, int64_t, The month, 1 to 12}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_TIME_INTERNAL___LIBC_TIME_CIVIL_FROM_DAYS_01}:
 *   @p{__libc_time_civil_from_days()} shall store at @p year, @p month and
 *   @p day the date that is @p days days after 1 January 1970 (before it if
 *   @p days is negative).
 *   @traced_from{SRQ_LIBC_TIME_006}
 *   @traces_to{LLRQ_LIBC_TIME_INTERNAL___LIBC_TIME_CIVIL_FROM_DAYS_01,
 *     LLRQ_LIBC_TIME_INTERNAL___LIBC_TIME_CIVIL_FROM_DAYS_02,
 *     LLRQ_LIBC_TIME_INTERNAL___LIBC_TIME_CIVIL_FROM_DAYS_03,
 *     LLRQ_LIBC_TIME_INTERNAL___LIBC_TIME_CIVIL_FROM_DAYS_04,
 *     LLRQ_LIBC_TIME_INTERNAL___LIBC_TIME_CIVIL_FROM_DAYS_05,
 *     LLRQ_LIBC_TIME_INTERNAL___LIBC_TIME_CIVIL_FROM_DAYS_06,
 *     LLRQ_LIBC_TIME_INTERNAL___LIBC_TIME_CIVIL_FROM_DAYS_07}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_TIME_INTERNAL___LIBC_TIME_CIVIL_FROM_DAYS_01}: If @p days
 *   plus @p{TIME_DAYS_TO_EPOCH} (@p z) is 0 or more,
 *   @p{__libc_time_civil_from_days()} shall take @p z divided by
 *   @p{TIME_DAYS_PER_ERA} as @p era.
 *   @traced_from{HLRQ_LIBC_TIME_INTERNAL___LIBC_TIME_CIVIL_FROM_DAYS_01}
 * - @llrid{LLRQ_LIBC_TIME_INTERNAL___LIBC_TIME_CIVIL_FROM_DAYS_02}: If @p z is
 *   negative, @p{__libc_time_civil_from_days()} shall take @p z minus
 *   @p{TIME_DAYS_PER_ERA} plus 1, divided by @p{TIME_DAYS_PER_ERA}, as @p era
 *   (rounded down).
 *   @traced_from{HLRQ_LIBC_TIME_INTERNAL___LIBC_TIME_CIVIL_FROM_DAYS_01}
 * - @llrid{LLRQ_LIBC_TIME_INTERNAL___LIBC_TIME_CIVIL_FROM_DAYS_03}:
 *   @p{__libc_time_civil_from_days()} shall take @p doe as @p z minus @p era
 *   times @p{TIME_DAYS_PER_ERA}, @p yoe as @p doe minus @p doe divided by one
 *   less than @p{TIME_DAYS_PER_4_YEARS}, plus @p doe divided by
 *   @p{TIME_DAYS_PER_CENTURY}, minus @p doe divided by one less than
 *   @p{TIME_DAYS_PER_ERA}, all divided by @p{TIME_DAYS_PER_YEAR}, @p doy as
 *   @p doe minus (@p{TIME_DAYS_PER_YEAR} times @p yoe plus @p yoe divided by
 *   @p{TIME_YEARS_PER_LEAP} minus @p yoe divided by
 *   @p{TIME_YEARS_PER_CENTURY}), and @p mp as @p{TIME_MONTH_CYCLE_MONTHS} times
 *   @p doy plus @p{TIME_MONTH_CYCLE_ROUND}, divided by
 *   @p{TIME_MONTH_CYCLE_DAYS}.
 *   @traced_from{HLRQ_LIBC_TIME_INTERNAL___LIBC_TIME_CIVIL_FROM_DAYS_01}
 * - @llrid{LLRQ_LIBC_TIME_INTERNAL___LIBC_TIME_CIVIL_FROM_DAYS_04}: If @p mp is
 *   less than @p{TIME_MONTHS_MARCH_TO_DECEMBER},
 *   @p{__libc_time_civil_from_days()} shall take @p mp plus @p{TIME_MARCH} as
 *   the month @p m.
 *   @traced_from{HLRQ_LIBC_TIME_INTERNAL___LIBC_TIME_CIVIL_FROM_DAYS_01}
 * - @llrid{LLRQ_LIBC_TIME_INTERNAL___LIBC_TIME_CIVIL_FROM_DAYS_05}: If @p mp is
 *   @p{TIME_MONTHS_MARCH_TO_DECEMBER} or more,
 *   @p{__libc_time_civil_from_days()} shall take @p mp minus
 *   @p{TIME_MONTHS_PER_YEAR} plus @p{TIME_MARCH} as the month @p m.
 *   @traced_from{HLRQ_LIBC_TIME_INTERNAL___LIBC_TIME_CIVIL_FROM_DAYS_01}
 * - @llrid{LLRQ_LIBC_TIME_INTERNAL___LIBC_TIME_CIVIL_FROM_DAYS_06}:
 *   @p{__libc_time_civil_from_days()} shall store at @p day @p doy minus
 *   (@p{TIME_MONTH_CYCLE_DAYS} times @p mp plus @p{TIME_MONTH_CYCLE_ROUND})
 *   divided by @p{TIME_MONTH_CYCLE_MONTHS}, plus 1, at @p month @p m, and at
 *   @p year @p yoe plus @p era times @p{TIME_YEARS_PER_ERA}, plus 1 if @p m is
 *   less than or equal to @p{TIME_FEBRUARY}.
 *   @traced_from{HLRQ_LIBC_TIME_INTERNAL___LIBC_TIME_CIVIL_FROM_DAYS_01}
 * - @llrid{LLRQ_LIBC_TIME_INTERNAL___LIBC_TIME_CIVIL_FROM_DAYS_07}:
 *   @p{__libc_time_civil_from_days()} shall store at @p year @p yoe plus @p era
 *   times @p{TIME_YEARS_PER_ERA} if @p m is greater than @p{TIME_FEBRUARY}.
 *   @traced_from{HLRQ_LIBC_TIME_INTERNAL___LIBC_TIME_CIVIL_FROM_DAYS_01}
 *
 * @design
 * 1. Set @p z to @p{days + TIME_DAYS_TO_EPOCH}.
 *    @llrref{LLRQ_LIBC_TIME_INTERNAL___LIBC_TIME_CIVIL_FROM_DAYS_01},
 *    @llrref{LLRQ_LIBC_TIME_INTERNAL___LIBC_TIME_CIVIL_FROM_DAYS_02}
 * 2. If @p z is greater than or equal to @p 0:
 *    @llrref{LLRQ_LIBC_TIME_INTERNAL___LIBC_TIME_CIVIL_FROM_DAYS_01}
 *    1. Set @p era to @p{z / TIME_DAYS_PER_ERA}.
 * 3. Otherwise: @llrref{LLRQ_LIBC_TIME_INTERNAL___LIBC_TIME_CIVIL_FROM_DAYS_02}
 *    1. Set @p era to @p{(z - (TIME_DAYS_PER_ERA - 1)) / TIME_DAYS_PER_ERA}.
 * 4. Set @p doe to @p{z - (era * TIME_DAYS_PER_ERA)}.
 *    @llrref{LLRQ_LIBC_TIME_INTERNAL___LIBC_TIME_CIVIL_FROM_DAYS_03}
 * 5. Set @p yoe to @p{(((doe - (doe / (TIME_DAYS_PER_4_YEARS - 1))) + (doe /
 *    TIME_DAYS_PER_CENTURY)) - (doe / (TIME_DAYS_PER_ERA - 1))) /
 *    TIME_DAYS_PER_YEAR}.
 *    @llrref{LLRQ_LIBC_TIME_INTERNAL___LIBC_TIME_CIVIL_FROM_DAYS_03}
 * 6. Set @p doy to @p{doe - (((TIME_DAYS_PER_YEAR * yoe) + (yoe /
 *    TIME_YEARS_PER_LEAP)) - (yoe / TIME_YEARS_PER_CENTURY))}.
 *    @llrref{LLRQ_LIBC_TIME_INTERNAL___LIBC_TIME_CIVIL_FROM_DAYS_03}
 * 7. Set @p mp to @p{((TIME_MONTH_CYCLE_MONTHS * doy) + TIME_MONTH_CYCLE_ROUND)
 *    / TIME_MONTH_CYCLE_DAYS}.
 *    @llrref{LLRQ_LIBC_TIME_INTERNAL___LIBC_TIME_CIVIL_FROM_DAYS_03}
 * 8. If @p mp is less than @p{TIME_MONTHS_MARCH_TO_DECEMBER}:
 *    @llrref{LLRQ_LIBC_TIME_INTERNAL___LIBC_TIME_CIVIL_FROM_DAYS_04}
 *    1. Set @p m to @p{mp + TIME_MARCH}.
 * 9. Otherwise: @llrref{LLRQ_LIBC_TIME_INTERNAL___LIBC_TIME_CIVIL_FROM_DAYS_05}
 *    1. Set @p m to @p{mp - (TIME_MONTHS_PER_YEAR - TIME_MARCH)}.
 * 10. Set @p{*day} to @p{(int32_t) ((doy - (((TIME_MONTH_CYCLE_DAYS * mp) +
 *     TIME_MONTH_CYCLE_ROUND) / TIME_MONTH_CYCLE_MONTHS)) + 1)}.
 *     @llrref{LLRQ_LIBC_TIME_INTERNAL___LIBC_TIME_CIVIL_FROM_DAYS_06}
 * 11. Set @p{*month} to @p{(int32_t) m}.
 *     @llrref{LLRQ_LIBC_TIME_INTERNAL___LIBC_TIME_CIVIL_FROM_DAYS_06}
 * 12. If @p m is less than or equal to @p{TIME_FEBRUARY}:
 *     @llrref{LLRQ_LIBC_TIME_INTERNAL___LIBC_TIME_CIVIL_FROM_DAYS_06}
 *     1. Set @p{*year} to @p{(yoe + (era * TIME_YEARS_PER_ERA)) + 1}.
 * 13. Otherwise:
 *     @llrref{LLRQ_LIBC_TIME_INTERNAL___LIBC_TIME_CIVIL_FROM_DAYS_07}
 *     1. Set @p{*year} to @p{yoe + (era * TIME_YEARS_PER_ERA)}.
 *
 * @calls
 * None.
 */
void __libc_time_civil_from_days(int64_t days, int64_t *year,
                                 int32_t *month, int32_t *day)
{
    int64_t z = days + TIME_DAYS_TO_EPOCH;
    int64_t era;

    if (z >= 0) {
        era = z / TIME_DAYS_PER_ERA;
    } else {
        era = (z - (TIME_DAYS_PER_ERA - 1)) / TIME_DAYS_PER_ERA;
    }

    int64_t doe = z - (era * TIME_DAYS_PER_ERA);
    int64_t yoe = (((doe - (doe / (TIME_DAYS_PER_4_YEARS - 1)))
                    + (doe / TIME_DAYS_PER_CENTURY))
                   - (doe / (TIME_DAYS_PER_ERA - 1))) / TIME_DAYS_PER_YEAR;
    int64_t doy = doe - (((TIME_DAYS_PER_YEAR * yoe)
                          + (yoe / TIME_YEARS_PER_LEAP))
                         - (yoe / TIME_YEARS_PER_CENTURY));
    int64_t mp = ((TIME_MONTH_CYCLE_MONTHS * doy) + TIME_MONTH_CYCLE_ROUND)
        / TIME_MONTH_CYCLE_DAYS;
    int64_t m;

    if (mp < TIME_MONTHS_MARCH_TO_DECEMBER) {
        m = mp + TIME_MARCH;
    } else {
        m = mp - (TIME_MONTHS_PER_YEAR - TIME_MARCH);
    }
    *day = (int32_t) ((doy - (((TIME_MONTH_CYCLE_DAYS * mp)
                               + TIME_MONTH_CYCLE_ROUND)
                              / TIME_MONTH_CYCLE_MONTHS)) + 1);
    *month = (int32_t) m;
    if (m <= TIME_FEBRUARY) {
        *year = (yoe + (era * TIME_YEARS_PER_ERA)) + 1;
    } else {
        *year = yoe + (era * TIME_YEARS_PER_ERA);
    }
}

/**
 * @funcname __libc_time_seconds
 *
 * @description
 * Gives the seconds since the Epoch of the members of a broken-down time, in
 * UTC, as mktime() computes them: each member is taken as it is, out of its
 * range too.
 *
 * @params
 * @table
 * @row{timeptr, const struct tm *, [in] The broken-down time.}
 * @endtable
 *
 * @return The number of seconds, negative before the Epoch.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{months, int64_t, @p tm_mon of @p timeptr}
 * @row{year, int64_t, The year}
 * @row{month, int64_t, The month, 0 to 11}
 * @row{days, int64_t, The days since 1 January 1970}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_TIME_INTERNAL___LIBC_TIME_SECONDS_01}:
 *   @p{__libc_time_seconds()} shall return the number of seconds from the Epoch
 *   to the time that the members @p tm_year, @p tm_mon, @p tm_mday, @p tm_hour,
 *   @p tm_min and @p tm_sec of @p timeptr give in UTC, each taken as it is, out
 *   of its range too.
 *   @traced_from{SRQ_LIBC_TIME_005, SRQ_LIBC_TIME_012}
 *   @traces_to{LLRQ_LIBC_TIME_INTERNAL___LIBC_TIME_SECONDS_01,
 *     LLRQ_LIBC_TIME_INTERNAL___LIBC_TIME_SECONDS_02,
 *     LLRQ_LIBC_TIME_INTERNAL___LIBC_TIME_SECONDS_03}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_TIME_INTERNAL___LIBC_TIME_SECONDS_01}:
 *   @p{__libc_time_seconds()} shall take as the year @p tm_year plus
 *   @p{TIME_TM_YEAR_BASE} plus @p tm_mon divided by @p{TIME_MONTHS_PER_YEAR},
 *   and as the month @p tm_mon modulo @p{TIME_MONTHS_PER_YEAR} (the remainder
 *   of that division).
 *   @traced_from{HLRQ_LIBC_TIME_INTERNAL___LIBC_TIME_SECONDS_01}
 * - @llrid{LLRQ_LIBC_TIME_INTERNAL___LIBC_TIME_SECONDS_02}: If and only if that
 *   month is negative, @p{__libc_time_seconds()} shall add
 *   @p{TIME_MONTHS_PER_YEAR} to it and take one year less.
 *   @traced_from{HLRQ_LIBC_TIME_INTERNAL___LIBC_TIME_SECONDS_01}
 * - @llrid{LLRQ_LIBC_TIME_INTERNAL___LIBC_TIME_SECONDS_03}:
 *   @p{__libc_time_seconds()} shall return the result of
 *   @p{__libc_time_days_from_civil()}, called once with the year, the month
 *   plus 1 and 1, plus @p tm_mday minus 1, times @p{TIME_SECS_PER_DAY}, plus
 *   @p tm_hour times @p{TIME_SECS_PER_HOUR}, @p tm_min times
 *   @p{TIME_SECS_PER_MIN} and @p tm_sec.
 *   @traced_from{HLRQ_LIBC_TIME_INTERNAL___LIBC_TIME_SECONDS_01}
 *
 * @design
 * 1. Set @p months to @p{timeptr->tm_mon}.
 *    @llrref{LLRQ_LIBC_TIME_INTERNAL___LIBC_TIME_SECONDS_01}
 * 2. Set @p year to @p{(int64_t) timeptr->tm_year + TIME_TM_YEAR_BASE + (months
 *    / TIME_MONTHS_PER_YEAR)}.
 *    @llrref{LLRQ_LIBC_TIME_INTERNAL___LIBC_TIME_SECONDS_01}
 * 3. Set @p month to @p{months % TIME_MONTHS_PER_YEAR}.
 *    @llrref{LLRQ_LIBC_TIME_INTERNAL___LIBC_TIME_SECONDS_01}
 * 4. If @p month is less than @p 0:
 *    @llrref{LLRQ_LIBC_TIME_INTERNAL___LIBC_TIME_SECONDS_02}
 *    1. Add @p{TIME_MONTHS_PER_YEAR} to @p month.
 *    2. Decrement @p year.
 * 5. Call @p{__libc_time_days_from_civil()} with the arguments @p year,
 *    @p{month + 1} and @p 1, and set @p days to the result plus
 *    @p{timeptr->tm_mday} minus 1.
 *    @llrref{LLRQ_LIBC_TIME_INTERNAL___LIBC_TIME_SECONDS_03}
 * 6. Return @p{(days * TIME_SECS_PER_DAY) + ((int64_t) timeptr->tm_hour *
 *    TIME_SECS_PER_HOUR) + ((int64_t) timeptr->tm_min * TIME_SECS_PER_MIN) +
 *    timeptr->tm_sec}. @llrref{LLRQ_LIBC_TIME_INTERNAL___LIBC_TIME_SECONDS_03}
 *
 * @calls
 * - `__libc_time_days_from_civil()`
 */
int64_t __libc_time_seconds(const struct tm *timeptr)
{
    int64_t months = timeptr->tm_mon;
    int64_t year = (int64_t) timeptr->tm_year + TIME_TM_YEAR_BASE
        + (months / TIME_MONTHS_PER_YEAR);
    int64_t month = months % TIME_MONTHS_PER_YEAR;
    int64_t days;

    if (month < 0) {
        month += TIME_MONTHS_PER_YEAR;
        year--;
    }
    days = (__libc_time_days_from_civil(year, month + 1, 1)
            + timeptr->tm_mday) - 1;
    return (days * TIME_SECS_PER_DAY)
        + ((int64_t) timeptr->tm_hour * TIME_SECS_PER_HOUR)
        + ((int64_t) timeptr->tm_min * TIME_SECS_PER_MIN) + timeptr->tm_sec;
}

/**
 * @funcname __libc_time_nsecs
 *
 * @description
 * Converts a time into nanoseconds, in which the kernel and the timers count. A
 * number that is too large for that stands for a time that never comes: it is
 * more than 292 years away.
 *
 * @params
 * @table
 * @row{t, const struct timespec *, [in] The time. Its nanoseconds are from 0 to
 *   999999999.}
 * @endtable
 *
 * @return The nanoseconds; 0 if the time is negative; TIME_NEVER if there are
 *         too many.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{result, int64_t, The number to return}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_TIME_INTERNAL___LIBC_TIME_NSECS_01}: If the time at @p t
 *   is not negative and less than 9223372036 seconds, @p{__libc_time_nsecs()}
 *   shall return its nanoseconds.
 *   @traced_from{SRQ_LIBC_TIMER_001, SRQ_LIBC_TIMER_002, SRQ_LIBC_TIMER_009}
 *   @traces_to{LLRQ_LIBC_TIME_INTERNAL___LIBC_TIME_NSECS_01}
 * - @hlrid{HLRQ_LIBC_TIME_INTERNAL___LIBC_TIME_NSECS_02}: If the time at @p t
 *   is negative, @p{__libc_time_nsecs()} shall return 0.
 *   @traced_from{SRQ_LIBC_TIMER_001, SRQ_LIBC_TIMER_002}
 *   @traces_to{LLRQ_LIBC_TIME_INTERNAL___LIBC_TIME_NSECS_02}
 * - @hlrid{HLRQ_LIBC_TIME_INTERNAL___LIBC_TIME_NSECS_03}: If the time at @p t
 *   has 9223372036 seconds or more, @p{__libc_time_nsecs()} shall return the
 *   largest @p{int64_t}.
 *   @traced_from{SRQ_LIBC_TIMER_001, SRQ_LIBC_TIMER_002, SRQ_LIBC_TIMER_009}
 *   @traces_to{LLRQ_LIBC_TIME_INTERNAL___LIBC_TIME_NSECS_03}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_TIME_INTERNAL___LIBC_TIME_NSECS_01}: If @p tv_sec at @p t
 *   is not negative and less than @p{TIME_NEVER / TIME_NSECS_PER_SEC},
 *   @p{__libc_time_nsecs()} shall return @p tv_sec times @p{TIME_NSECS_PER_SEC}
 *   plus @p{tv_nsec}.
 *   @traced_from{HLRQ_LIBC_TIME_INTERNAL___LIBC_TIME_NSECS_01}
 * - @llrid{LLRQ_LIBC_TIME_INTERNAL___LIBC_TIME_NSECS_02}: If @p tv_sec at @p t
 *   is negative, @p{__libc_time_nsecs()} shall return 0.
 *   @traced_from{HLRQ_LIBC_TIME_INTERNAL___LIBC_TIME_NSECS_02}
 * - @llrid{LLRQ_LIBC_TIME_INTERNAL___LIBC_TIME_NSECS_03}: If @p tv_sec at @p t
 *   is @p{TIME_NEVER / TIME_NSECS_PER_SEC} or more, @p{__libc_time_nsecs()}
 *   shall return @p{TIME_NEVER}.
 *   @traced_from{HLRQ_LIBC_TIME_INTERNAL___LIBC_TIME_NSECS_03}
 *
 * @design
 * 1. Set @p result to @p{TIME_NEVER}.
 *    @llrref{LLRQ_LIBC_TIME_INTERNAL___LIBC_TIME_NSECS_03}
 * 2. If @p{t->tv_sec} is less than @p{0}:
 *    @llrref{LLRQ_LIBC_TIME_INTERNAL___LIBC_TIME_NSECS_02}
 *    1. Set @p result to @p 0.
 * 3. Otherwise, if @p{t->tv_sec} is less than
 *    @p{TIME_NEVER / TIME_NSECS_PER_SEC}:
 *    @llrref{LLRQ_LIBC_TIME_INTERNAL___LIBC_TIME_NSECS_01}
 *    1. Set @p result to @p{(t->tv_sec * TIME_NSECS_PER_SEC) + t->tv_nsec}.
 * 4. Return @p result. @llrref{LLRQ_LIBC_TIME_INTERNAL___LIBC_TIME_NSECS_01},
 *    @llrref{LLRQ_LIBC_TIME_INTERNAL___LIBC_TIME_NSECS_02},
 *    @llrref{LLRQ_LIBC_TIME_INTERNAL___LIBC_TIME_NSECS_03}
 *
 * @calls
 * None.
 */
int64_t __libc_time_nsecs(const struct timespec *t)
{
    int64_t result = TIME_NEVER;

    if (t->tv_sec < 0) {
        result = 0;
    } else if (t->tv_sec < (TIME_NEVER / TIME_NSECS_PER_SEC)) {
        result = (t->tv_sec * TIME_NSECS_PER_SEC) + t->tv_nsec;
    } else {
        // It is too far away.
    }

    return result;
}

/**
 * @funcname __libc_time_split
 *
 * @description
 * Converts nanoseconds into a time with seconds and nanoseconds.
 *
 * @params
 * @table
 * @row{nsecs, int64_t, [in] The nanoseconds, not negative.}
 * @row{t, struct timespec *, [out] The time.}
 * @endtable
 *
 * @globals
 * None.
 *
 * @locals
 * None.
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_TIME_INTERNAL___LIBC_TIME_SPLIT_01}:
 *   @p{__libc_time_split()} shall store at @p t the whole seconds of @p nsecs,
 *   and the nanoseconds that are left.
 *   @traced_from{SRQ_LIBC_TIMER_003, SRQ_LIBC_TIMER_013}
 *   @traces_to{LLRQ_LIBC_TIME_INTERNAL___LIBC_TIME_SPLIT_01}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_TIME_INTERNAL___LIBC_TIME_SPLIT_01}:
 *   @p{__libc_time_split()} shall set @p tv_sec at @p t to @p nsecs divided by
 *   @p{TIME_NSECS_PER_SEC}, and @p tv_nsec to the remainder.
 *   @traced_from{HLRQ_LIBC_TIME_INTERNAL___LIBC_TIME_SPLIT_01}
 *
 * @design
 * 1. Set @p{t->tv_sec} to @p{nsecs / TIME_NSECS_PER_SEC}.
 *    @llrref{LLRQ_LIBC_TIME_INTERNAL___LIBC_TIME_SPLIT_01}
 * 2. Set @p{t->tv_nsec} to @p{(long) (nsecs % TIME_NSECS_PER_SEC)}.
 *    @llrref{LLRQ_LIBC_TIME_INTERNAL___LIBC_TIME_SPLIT_01}
 *
 * @calls
 * None.
 */
void __libc_time_split(int64_t nsecs, struct timespec *t)
{
    t->tv_sec = nsecs / TIME_NSECS_PER_SEC;
    t->tv_nsec = (long) (nsecs % TIME_NSECS_PER_SEC);
}

/**
 * @funcname __libc_time_now
 *
 * @description
 * Reads the clock CLOCK_MONOTONIC, which all timers and sleeps use.
 *
 * @return The time in nanoseconds.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{now, struct timespec, The time}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_TIME_INTERNAL___LIBC_TIME_NOW_01}: @p{__libc_time_now()}
 *   shall return the time of the clock @p{CLOCK_MONOTONIC} in nanoseconds.
 *   @traced_from{SRQ_LIBC_TIMER_001, SRQ_LIBC_TIMER_011}
 *   @traces_to{LLRQ_LIBC_TIME_INTERNAL___LIBC_TIME_NOW_01}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_TIME_INTERNAL___LIBC_TIME_NOW_01}: @p{__libc_time_now()}
 *   shall call @p clock_gettime() once with @p{CLOCK_MONOTONIC}, and return
 *   what @p{__libc_time_nsecs()} makes of the time.
 *   @traced_from{HLRQ_LIBC_TIME_INTERNAL___LIBC_TIME_NOW_01}
 *
 * @design
 * 1. Call @p clock_gettime() with the arguments @p{CLOCK_MONOTONIC} and the
 *    address of @p now, and discard the result.
 *    @llrref{LLRQ_LIBC_TIME_INTERNAL___LIBC_TIME_NOW_01}
 * 2. Return @p{__libc_time_nsecs(&now)}.
 *    @llrref{LLRQ_LIBC_TIME_INTERNAL___LIBC_TIME_NOW_01}
 *
 * @calls
 * - clock_gettime()
 * - `__libc_time_nsecs()`
 */
int64_t __libc_time_now(void)
{
    struct timespec now;

    (void) clock_gettime(CLOCK_MONOTONIC, &now);

    return __libc_time_nsecs(&now);
}

/**
 * @funcname __libc_time_add
 *
 * @description
 * Adds two times in nanoseconds. A sum that is too large stands for a time that
 * never comes.
 *
 * @params
 * @table
 * @row{a, int64_t, [in] A time, not negative.}
 * @row{b, int64_t, [in] Another one, not negative.}
 * @endtable
 *
 * @return The sum, or TIME_NEVER if it is too large.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{result, int64_t, The number to return}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_TIME_INTERNAL___LIBC_TIME_ADD_01}: If the sum of @p a and
 *   @p b is less than the largest @p{int64_t}, @p{__libc_time_add()} shall
 *   return it.
 *   @traced_from{SRQ_LIBC_TIMER_001, SRQ_LIBC_TIMER_009}
 *   @traces_to{LLRQ_LIBC_TIME_INTERNAL___LIBC_TIME_ADD_01}
 * - @hlrid{HLRQ_LIBC_TIME_INTERNAL___LIBC_TIME_ADD_02}: If the sum of @p a and
 *   @p b is the largest @p{int64_t} or more, @p{__libc_time_add()} shall return
 *   the largest @p{int64_t}.
 *   @traced_from{SRQ_LIBC_TIMER_001, SRQ_LIBC_TIMER_009}
 *   @traces_to{LLRQ_LIBC_TIME_INTERNAL___LIBC_TIME_ADD_02}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_TIME_INTERNAL___LIBC_TIME_ADD_01}: If @p a is less than
 *   @p{TIME_NEVER} minus @p b, @p{__libc_time_add()} shall return the sum of
 *   @p a and @p b.
 *   @traced_from{HLRQ_LIBC_TIME_INTERNAL___LIBC_TIME_ADD_01}
 * - @llrid{LLRQ_LIBC_TIME_INTERNAL___LIBC_TIME_ADD_02}: If @p a is not less
 *   than @p{TIME_NEVER} minus @p b, @p{__libc_time_add()} shall return
 *   @p{TIME_NEVER}.
 *   @traced_from{HLRQ_LIBC_TIME_INTERNAL___LIBC_TIME_ADD_02}
 *
 * @design
 * 1. Set @p result to @p{TIME_NEVER}.
 *    @llrref{LLRQ_LIBC_TIME_INTERNAL___LIBC_TIME_ADD_02}
 * 2. If @p a is less than @p{TIME_NEVER - b}:
 *    @llrref{LLRQ_LIBC_TIME_INTERNAL___LIBC_TIME_ADD_01}
 *    1. Set @p result to @p{a + b}.
 * 3. Return @p result. @llrref{LLRQ_LIBC_TIME_INTERNAL___LIBC_TIME_ADD_01},
 *    @llrref{LLRQ_LIBC_TIME_INTERNAL___LIBC_TIME_ADD_02}
 *
 * @calls
 * None.
 */
int64_t __libc_time_add(int64_t a, int64_t b)
{
    int64_t result = TIME_NEVER;

    if (a < (TIME_NEVER - b)) {
        result = a + b;
    }

    return result;
}

/**
 * @funcname __libc_time_check_clock
 *
 * @description
 * Tells whether a thread can wait for a time of a clock. The clocks that count
 * the processor time of a thread or of the partition stand still while it
 * waits.
 *
 * @params
 * @table
 * @row{clock_id, clockid_t, [in] The ID of the clock.}
 * @endtable
 *
 * @return 0 if it can; ENOTSUP if the clock counts a processor time; EINVAL if
 *         there is no such clock.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{error, int, The number to return}
 * @row{now, pok_time_t, The time of the clock, which nobody needs}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_TIME_INTERNAL___LIBC_TIME_CHECK_CLOCK_01}: If @p clock_id
 *   is @p{CLOCK_REALTIME} or @p{CLOCK_MONOTONIC}, @p{__libc_time_check_clock()}
 *   shall return 0.
 *   @traced_from{SRQ_LIBC_TIMER_002, SRQ_LIBC_TIMER_004}
 *   @traces_to{LLRQ_LIBC_TIME_INTERNAL___LIBC_TIME_CHECK_CLOCK_01}
 * - @hlrid{HLRQ_LIBC_TIME_INTERNAL___LIBC_TIME_CHECK_CLOCK_02}: If @p clock_id
 *   is another clock of the kernel, @p{__libc_time_check_clock()} shall return
 *   @p{ENOTSUP}.
 *   @traced_from{SRQ_LIBC_TIMER_002, SRQ_LIBC_TIMER_004}
 *   @traces_to{LLRQ_LIBC_TIME_INTERNAL___LIBC_TIME_CHECK_CLOCK_02}
 * - @hlrid{HLRQ_LIBC_TIME_INTERNAL___LIBC_TIME_CHECK_CLOCK_03}: If the kernel
 *   has no clock @p clock_id, @p{__libc_time_check_clock()} shall return
 *   @p{EINVAL}.
 *   @traced_from{SRQ_LIBC_TIMER_002, SRQ_LIBC_TIMER_004}
 *   @traces_to{LLRQ_LIBC_TIME_INTERNAL___LIBC_TIME_CHECK_CLOCK_03}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_TIME_INTERNAL___LIBC_TIME_CHECK_CLOCK_01}: If @p clock_id
 *   is @p{CLOCK_REALTIME} or @p{CLOCK_MONOTONIC}, @p{__libc_time_check_clock()}
 *   shall return 0 without a syscall.
 *   @traced_from{HLRQ_LIBC_TIME_INTERNAL___LIBC_TIME_CHECK_CLOCK_01}
 * - @llrid{LLRQ_LIBC_TIME_INTERNAL___LIBC_TIME_CHECK_CLOCK_02}: If @p clock_id
 *   is neither of them, and the syscall @p{POK_SYSCALL_CLOCK_GETTIME} for it
 *   returns @p{EOK}, @p{__libc_time_check_clock()} shall return @p{ENOTSUP}.
 *   @traced_from{HLRQ_LIBC_TIME_INTERNAL___LIBC_TIME_CHECK_CLOCK_02}
 * - @llrid{LLRQ_LIBC_TIME_INTERNAL___LIBC_TIME_CHECK_CLOCK_03}: If @p clock_id
 *   is neither of them, and this syscall does not return @p{EOK},
 *   @p{__libc_time_check_clock()} shall return @p{EINVAL}.
 *   @traced_from{HLRQ_LIBC_TIME_INTERNAL___LIBC_TIME_CHECK_CLOCK_03}
 *
 * @design
 * 1. Set @p error to @p 0.
 *    @llrref{LLRQ_LIBC_TIME_INTERNAL___LIBC_TIME_CHECK_CLOCK_01}
 * 2. If @p clock_id is not equal to @p{CLOCK_REALTIME} and not equal to
 *    @p{CLOCK_MONOTONIC}:
 *    @llrref{LLRQ_LIBC_TIME_INTERNAL___LIBC_TIME_CHECK_CLOCK_01},
 *    @llrref{LLRQ_LIBC_TIME_INTERNAL___LIBC_TIME_CHECK_CLOCK_02},
 *    @llrref{LLRQ_LIBC_TIME_INTERNAL___LIBC_TIME_CHECK_CLOCK_03}
 *    1. If @p pok_syscall2() with the arguments @p{POK_SYSCALL_CLOCK_GETTIME},
 *       @p clock_id and the address of @p now returns @p{EOK}:
 *       @llrref{LLRQ_LIBC_TIME_INTERNAL___LIBC_TIME_CHECK_CLOCK_02}
 *       1. Set @p error to @p{ENOTSUP}.
 *    2. Otherwise: @llrref{LLRQ_LIBC_TIME_INTERNAL___LIBC_TIME_CHECK_CLOCK_03}
 *       1. Set @p error to @p{EINVAL}.
 * 3. Return @p error.
 *    @llrref{LLRQ_LIBC_TIME_INTERNAL___LIBC_TIME_CHECK_CLOCK_01},
 *    @llrref{LLRQ_LIBC_TIME_INTERNAL___LIBC_TIME_CHECK_CLOCK_02},
 *    @llrref{LLRQ_LIBC_TIME_INTERNAL___LIBC_TIME_CHECK_CLOCK_03}
 *
 * @calls
 * - pok_syscall2()
 */
int __libc_time_check_clock(clockid_t clock_id)
{
    pok_time_t now;
    int error = 0;

    if ((clock_id != CLOCK_REALTIME) && (clock_id != CLOCK_MONOTONIC)) {
        /*
         * The kernel knows all clocks. The others count a processor time.
         *
         * MISRA C:2025 Rule 11.4 deviation: system call arguments are passed as
         * integers; the kernel converts the address back to a pointer.
         */
        if (pok_syscall2(POK_SYSCALL_CLOCK_GETTIME, (uintptr_t) clock_id,
                         (uintptr_t) &now) == EOK) {
            error = ENOTSUP;
        } else {
            error = EINVAL;
        }
    }

    return error;
}
