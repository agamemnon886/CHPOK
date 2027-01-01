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
 * Modified by Kirill Brazhnikov, 2026-11-02: MISRA C:2025: the header
 * guard isn't a reserved identifier; braces around all if/else/loop
 * bodies; essentially Boolean conditions; deviations are documented where
 * a guideline can't be followed.
 *
 * Modified by Kirill Brazhnikov, 2026-11-03: MISRA C:2025: the date
 * constants are defined once, in time_internal.c, instead of in each file
 * that includes this header.
 *
 * Modified by Kirill Brazhnikov, 2026-11-08: Doxygen headers for the file
 * and its functions.
 *
 * Modified by Kirill Brazhnikov, 2026-11-13: the macro and the type of
 * strftime.c (TIME_FORMAT_DEPTH, time_format_state_t) are moved here from
 * libpok/libc/time/strftime.c.
 *
 * Modified by Kirill Brazhnikov, 2026-11-14: the Doxygen comment of the file is
 * removed (header files are not documented); the Doxygen headers of the static
 * inline functions are plain comments (they are not documented).
 *
 * Modified by Kirill Brazhnikov, 2026-12-05: the Doxygen comments are written
 * with the commands of misc/docs/Doxyfile.common (README.md, "Commands"):
 * code as @p, the tables as @table and @row (@params_macro and @d for
 * macros), the trace lists as @traced_from and @traces_to, the names in
 * @funcname, @typename, @macroname and @calls without backticks.
 *
 * Modified by Kirill Brazhnikov, 2026-12-12: days_in_month, tm0_year,
 * t0_year, current_locale_time, SECS_DAY and the inline leap_year() and
 * days_in_year() are removed, global_tm is __libc_time_tm, and the shared
 * data and date functions of the time area are declared (__libc_time_start,
 * __libc_time_utc, __libc_time_locale_c, __libc_time_days_from_civil(), ...);
 * locale_time_t has no name of the time zone (tm_zone gives it), and
 * TIME_MAX_WIDTH caps the widths of strftime(). The constants of the dates,
 * times and strings of dates are macros with their descriptions
 * (TIME_SECS_PER_DAY, TIME_DAYS_PER_ERA, ...).
 *
 * Modified by Kirill Brazhnikov, 2026-12-27: the comments use the present names
 * of the libraries.
 *
 * Modified by Kirill Brazhnikov, 2026-12-31: __libc_time_start is removed. What
 * the timers and the functions that sleep need.
 *
 * Modified by Kirill Brazhnikov, 2027-01-01: __libc_asctime().
 */

#ifndef LIBJET_TIME_TIME_INTERNAL_H
#define LIBJET_TIME_TIME_INTERNAL_H

/*
 * MISRA C:2025 Rule 21.10 deviation: this header is internal to the <time.h>
 * implementation of libc.
 */
#include <time.h>
#include <stdbool.h>
#include <stdint.h>

/**
 * @name Units of time
 * The conversions between the units of time.
 * @{
 */

/**
 * @macroname TIME_SECS_PER_MIN
 *
 * @description
 * The number of seconds in a minute.
 */
#define TIME_SECS_PER_MIN 60

/**
 * @macroname TIME_MINS_PER_HOUR
 *
 * @description
 * The number of minutes in an hour.
 */
#define TIME_MINS_PER_HOUR 60

/**
 * @macroname TIME_SECS_PER_HOUR
 *
 * @description
 * The number of seconds in an hour.
 */
#define TIME_SECS_PER_HOUR 3600

/**
 * @macroname TIME_HOURS_PER_DAY
 *
 * @description
 * The number of hours in a day.
 */
#define TIME_HOURS_PER_DAY 24

/**
 * @macroname TIME_SECS_PER_DAY
 *
 * @description
 * The number of seconds in a day (UTC without leap seconds, as POSIX counts the
 * seconds since the Epoch).
 */
#define TIME_SECS_PER_DAY 86400

/**
 * @macroname TIME_HOURS_PER_HALF_DAY
 *
 * @description
 * The number of hours from midnight to noon: the hours of the 12-hour clock
 * (%%I) and the length of AM and PM (%%p).
 */
#define TIME_HOURS_PER_HALF_DAY 12

/**
 * @macroname TIME_HALF_DAYS
 *
 * @description
 * The number of halves of a day, AM and PM: the number of their names in a
 * locale (locale_time_t).
 */
#define TIME_HALF_DAYS 2

/**
 * @macroname TIME_NSECS_PER_SEC
 *
 * @description
 * The number of nanoseconds in a second: JetOS gives the times of its clocks in
 * nanoseconds.
 */
#define TIME_NSECS_PER_SEC 1000000000

/**
 * @macroname TIME_NSECS_PER_USEC
 *
 * @description
 * The number of nanoseconds in a microsecond, the unit of clock()
 * (@p{CLOCKS_PER_SEC} is one million).
 */
#define TIME_NSECS_PER_USEC 1000

/**
 * @macroname TIME_RESOLUTION_NSECS
 *
 * @description
 * The resolution of @p{CLOCK_REALTIME} and @p{CLOCK_MONOTONIC} in nanoseconds
 * (clock_getres()): 1, the unit of the times that JetOS gives.
 */
#define TIME_RESOLUTION_NSECS 1

/**
 * @macroname TIME_NEVER
 *
 * @description
 * A time in nanoseconds that never comes, after 292 years: the largest number.
 */
#define TIME_NEVER INT64_MAX

/** @} */

/**
 * @name Calendar
 * The months, the days and the ranges of the members of a broken-down time
 * (struct tm).
 * @{
 */

/**
 * @macroname TIME_TM_YEAR_BASE
 *
 * @description
 * The year that @p tm_year 0 stands for: @p tm_year counts the years since
 * 1900.
 */
#define TIME_TM_YEAR_BASE 1900

/**
 * @macroname TIME_MONTHS_PER_YEAR
 *
 * @description
 * The number of months in a year: @p tm_mon is from 0 to 11.
 */
#define TIME_MONTHS_PER_YEAR 12

/**
 * @macroname TIME_FEBRUARY
 *
 * @description
 * The number of February, the month that ends a year counted from March
 * (__libc_time_days_from_civil()).
 */
#define TIME_FEBRUARY 2

/**
 * @macroname TIME_MARCH
 *
 * @description
 * The number of March, the first month of a year counted from March: the leap
 * day is then the last day of a year.
 */
#define TIME_MARCH 3

/**
 * @macroname TIME_DECEMBER
 *
 * @description
 * The number of December, the last month of a year.
 */
#define TIME_DECEMBER 12

/**
 * @macroname TIME_MONTHS_MARCH_TO_DECEMBER
 *
 * @description
 * The number of months from March to December: the months of a year counted
 * from March that are in the same calendar year.
 */
#define TIME_MONTHS_MARCH_TO_DECEMBER 10

/**
 * @macroname TIME_MDAY_MAX
 *
 * @description
 * The greatest day of a month (@p tm_mday), the last day of December.
 */
#define TIME_MDAY_MAX 31

/**
 * @macroname TIME_SEC_MAX
 *
 * @description
 * The greatest second of a minute (@p tm_sec): 60 for a leap second.
 */
#define TIME_SEC_MAX 60

/**
 * @macroname TIME_DAYS_PER_WEEK
 *
 * @description
 * The number of days in a week: @p tm_wday is from 0 (Sunday) to 6.
 */
#define TIME_DAYS_PER_WEEK 7

/**
 * @macroname TIME_EPOCH_WDAY
 *
 * @description
 * The day of the week of 1 January 1970, the Epoch: a Thursday (@p tm_wday 4).
 */
#define TIME_EPOCH_WDAY 4

/**
 * @macroname TIME_WEDNESDAY
 *
 * @description
 * Wednesday, as @p tm_wday counts the days.
 */
#define TIME_WEDNESDAY 3

/**
 * @macroname TIME_THURSDAY
 *
 * @description
 * Thursday, as @p tm_wday counts the days.
 */
#define TIME_THURSDAY 4

/** @} */

/**
 * @name Gregorian calendar
 * The constants of the conversions between dates of the proleptic Gregorian
 * calendar and days since the Epoch (__libc_time_days_from_civil() and
 * __libc_time_civil_from_days(), the algorithms of Howard Hinnant). They count
 * the years from March, so that the leap day ends a year, and the days in eras
 * of 400 years, which all have the same number of days; an era starts on 1
 * March of a year that is a multiple of 400.
 * @{
 */

/**
 * @macroname TIME_DAYS_PER_YEAR
 *
 * @description
 * The number of days in a year that is not a leap year.
 */
#define TIME_DAYS_PER_YEAR 365

/**
 * @macroname TIME_YEARS_PER_LEAP
 *
 * @description
 * The number of years from one leap year to the next: a year that is a multiple
 * of 4 is a leap year, unless it is a multiple of 100 that is not a multiple of
 * 400.
 */
#define TIME_YEARS_PER_LEAP 4

/**
 * @macroname TIME_YEARS_PER_CENTURY
 *
 * @description
 * The number of years in a century: a year that is a multiple of 100 is not a
 * leap year, unless it is a multiple of 400. Also the divisor of the century
 * (%%C) and of the last two digits of a year (%%y, %%g).
 */
#define TIME_YEARS_PER_CENTURY 100

/**
 * @macroname TIME_YEARS_PER_ERA
 *
 * @description
 * The number of years in an era: the leap years repeat every 400 years.
 */
#define TIME_YEARS_PER_ERA 400

/**
 * @macroname TIME_DAYS_PER_4_YEARS
 *
 * @description
 * The number of days in 4 years from March, the last of which ends with a leap
 * day: 4 times 365 plus 1. Its last day, day 1460 of an era, is the first leap
 * day of the era.
 */
#define TIME_DAYS_PER_4_YEARS 1461

/**
 * @macroname TIME_DAYS_PER_CENTURY
 *
 * @description
 * The number of days in the first century of an era: 100 times 365 plus its 24
 * leap days. Day 36524 of an era is the first day of its year 100, which
 * follows a year without a leap day.
 */
#define TIME_DAYS_PER_CENTURY 36524

/**
 * @macroname TIME_DAYS_PER_ERA
 *
 * @description
 * The number of days in an era: 400 times 365 plus its 97 leap days. Its last
 * day, day 146096, is the leap day of its year 400.
 */
#define TIME_DAYS_PER_ERA 146097

/**
 * @macroname TIME_DAYS_TO_EPOCH
 *
 * @description
 * The number of days from 1 March of the year 0, the first day of an era, to 1
 * January 1970, the Epoch.
 */
#define TIME_DAYS_TO_EPOCH 719468

/**
 * @macroname TIME_MONTH_CYCLE_DAYS
 *
 * @description
 * The number of days of the 5 months from March to July (31, 30, 31, 30, 31):
 * the lengths of the months of a year counted from March repeat every 5 months,
 * so that (153 times the month plus 2) divided by 5 is the number of days
 * before the month.
 */
#define TIME_MONTH_CYCLE_DAYS 153

/**
 * @macroname TIME_MONTH_CYCLE_MONTHS
 *
 * @description
 * The number of months in a cycle of @p{TIME_MONTH_CYCLE_DAYS} days.
 */
#define TIME_MONTH_CYCLE_MONTHS 5

/**
 * @macroname TIME_MONTH_CYCLE_ROUND
 *
 * @description
 * The offset that makes the division by @p{TIME_MONTH_CYCLE_MONTHS} give the
 * days before each month (0, 31, 61, 92, 122, 153, ...) and its inverse give
 * the month of each day.
 */
#define TIME_MONTH_CYCLE_ROUND 2

/** @} */

/**
 * @name ISO 8601 weeks
 * The week-based year of ISO 8601 (%%G, %%g, %%V of strftime()): the weeks
 * start on Monday, and the first week of a year is the one with its first
 * Thursday.
 * @{
 */

/**
 * @macroname TIME_ISO_WEEK_OFFSET
 *
 * @description
 * The offset of the week number of ISO 8601: the day of the year (from 1) minus
 * the day of the week (1 for Monday to 7 for Sunday) plus 10, divided by 7, is
 * the week number of the day, 0 for a week of the year before and 53 for a week
 * that may be of the year after.
 */
#define TIME_ISO_WEEK_OFFSET 10

/**
 * @macroname TIME_ISO_WEEKS_LONG
 *
 * @description
 * The number of weeks of a long week-based year, whose 31 December is a
 * Thursday or whose 31 December before is a Wednesday.
 */
#define TIME_ISO_WEEKS_LONG 53

/**
 * @macroname TIME_ISO_WEEKS_SHORT
 *
 * @description
 * The number of weeks of the other week-based years.
 */
#define TIME_ISO_WEEKS_SHORT 52

/** @} */

/**
 * @name Strings of dates
 * The sizes and widths of the strings of asctime() and strftime().
 * @{
 */

/**
 * @macroname TIME_ABBREV_SIZE
 *
 * @description
 * The size of an abbreviated name of a day or a month of asctime(): 3 letters
 * and a null byte.
 */
#define TIME_ABBREV_SIZE 4

/**
 * @macroname TIME_ASCTIME_SIZE
 *
 * @description
 * The size of the string of asctime(), @p{"Sun Sep 16 01:03:52 1973\n"} and a
 * null byte.
 */
#define TIME_ASCTIME_SIZE 26

/**
 * @macroname TIME_ASCTIME_YEAR_MIN
 *
 * @description
 * The first year that asctime() converts: the years of 4 digits fit its string.
 */
#define TIME_ASCTIME_YEAR_MIN 1000

/**
 * @macroname TIME_ASCTIME_YEAR_MAX
 *
 * @description
 * The last year that asctime() converts.
 */
#define TIME_ASCTIME_YEAR_MAX 9999

/**
 * @macroname TIME_DECIMAL_BASE
 *
 * @description
 * The base of the decimal numbers that strftime() writes and of the widths that
 * it reads.
 */
#define TIME_DECIMAL_BASE 10U

/**
 * @macroname TIME_NUMBER_SIZE
 *
 * @description
 * The size of the buffer of a number of strftime() (time_print_number()): the
 * 19 digits and the sign of a 64-bit number, with room to spare; the greatest
 * width of a padded number.
 */
#define TIME_NUMBER_SIZE 24U

/**
 * @macroname TIME_NO_WIDTH
 *
 * @description
 * The width of a number of strftime() written without padding: at least one
 * digit (%%u, %%w, %%s).
 */
#define TIME_NO_WIDTH 1U

/**
 * @macroname TIME_FIELD_DIGITS
 *
 * @description
 * The number of digits of the fields of two digits of strftime(): the day, the
 * month, the hour, the minute, the second, a week number and the last digits of
 * a year.
 */
#define TIME_FIELD_DIGITS 2U

/**
 * @macroname TIME_YDAY_DIGITS
 *
 * @description
 * The number of digits of the day of the year (%%j).
 */
#define TIME_YDAY_DIGITS 3U

/**
 * @macroname TIME_ZONE_DIGITS
 *
 * @description
 * The number of digits of the offset from UTC (%%z): the hours and the minutes,
 * hhmm.
 */
#define TIME_ZONE_DIGITS 4U

/**
 * @macroname TIME_HHMM_HOURS
 *
 * @description
 * The factor of the hours in the number hhmm of the offset from UTC (%%z): the
 * hours times 100 plus the minutes.
 */
#define TIME_HHMM_HOURS 100

/**
 * @macroname TIME_CENTURY_DIGITS
 *
 * @description
 * The number of digits of the century (%%C) without a flag and a width, and the
 * length of its field above which the flag + writes a plus sign.
 */
#define TIME_CENTURY_DIGITS 2U

/**
 * @macroname TIME_YEAR_DIGITS
 *
 * @description
 * The length of the field of a year (%%Y, %%G, the year of %%F) above which the
 * flag + writes a plus sign.
 */
#define TIME_YEAR_DIGITS 4U

/**
 * @macroname TIME_MONTH_DAY_SIZE
 *
 * @description
 * The number of bytes of %%F after the year, "-mm-dd": the width of %%F less
 * this is the width of its year.
 */
#define TIME_MONTH_DAY_SIZE 6U

/** @} */

/**
 * @typename locale_time_t
 *
 * @description
 * The names and formats of dates and times of a locale (strftime()).
 */
typedef struct {
    /** The days of the week, from Sunday. */
    const char *weekday[TIME_DAYS_PER_WEEK];
    /** Their abbreviations. */
    const char *weekday_abbrev[TIME_DAYS_PER_WEEK];
    /** The months, from January. */
    const char *month[TIME_MONTHS_PER_YEAR];
    /** Their abbreviations. */
    const char *month_abbrev[TIME_MONTHS_PER_YEAR];
    const char *date_time_format; /**< The format of '%%c'. */
    const char *am_pm[TIME_HALF_DAYS]; /**< AM and PM, for '%%p'. */
    const char *time_12_format; /**< The format of '%%r'. */
    const char *date_format; /**< The format of '%%x'. */
    const char *time_format; /**< The format of '%%X'. */
} locale_time_t;

/**
 * @macroname TIME_FORMAT_DEPTH
 *
 * @description
 * The depth of the stack of the formats being processed by strftime()
 * (time_format()). Conversions may be defined by other formats ("%c" is "%a %b
 * %e %T %Y", whose "%T" is "%H:%M:%S"). The formats being processed are kept in
 * a small stack instead of calling the formatter recursively (Rule 17.2).
 */
#define TIME_FORMAT_DEPTH 3U

/**
 * @macroname TIME_MAX_WIDTH
 *
 * @description
 * The greatest minimum field width of a conversion specification of
 * strftime(): a greater one is read as this one.
 */
#define TIME_MAX_WIDTH 1000U

/**
 * @typename time_format_state_t
 *
 * @description
 * The output of strftime(): where the next character goes, the room left and
 * the bytes used.
 */
typedef struct {
    char *out; /**< Where the next byte goes. */
    /** Bytes left in the output, including the terminating '\0'. */
    size_t n;
    size_t bytes_used_total; /**< Total number of bytes used. */
} time_format_state_t;

/*
 * The broken-down time of gmtime() and localtime(), the name "UTC" of the time
 * zone and the names and formats of the C locale.
 */
/** @prototypes */
extern struct tm __libc_time_tm;
extern const char __libc_time_utc[4];
extern const locale_time_t __libc_time_locale_c;

int64_t __libc_time_days_from_civil(int64_t year, int64_t month, int64_t day);
void __libc_time_civil_from_days(int64_t days, int64_t *year,
                                 int32_t *month, int32_t *day);
int64_t __libc_time_seconds(const struct tm *timeptr);

/*
	Writes the string of asctime() into an array of TIME_ASCTIME_SIZE bytes.
	Returns the array, or NULL with an error in errno.
*/
char *__libc_asctime(const struct tm *timeptr, char *buf);

/*
	The nanoseconds of a time whose member tv_nsec is right: 0 if it is
	negative, TIME_NEVER if there are too many.
*/
int64_t __libc_time_nsecs(const struct timespec *t);

// Makes a struct timespec of nanoseconds that aren't negative.
void __libc_time_split(int64_t nsecs, struct timespec *t);

// The time of CLOCK_MONOTONIC, in nanoseconds.
int64_t __libc_time_now(void);

/*
	Whether a function can wait for a time of a clock: 0, ENOTSUP if the
	clock counts a processor time, or EINVAL if there is no such clock.
*/
int __libc_time_check_clock(clockid_t clock_id);

// The sum of two times that aren't negative, but at most TIME_NEVER.
int64_t __libc_time_add(int64_t a, int64_t b);
/** @endprototypes */

#endif /*LIBJET_TIME_TIME_INTERNAL_H*/
