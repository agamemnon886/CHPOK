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
 * guard isn't a reserved identifier; no restrict qualifiers; deviations
 * are documented where a guideline can't be followed.
 *
 * Modified by Kirill Brazhnikov, 2026-11-03: long lines are wrapped at 80
 * columns.
 *
 * Modified by Kirill Brazhnikov, 2026-11-13: the function declarations are
 * hidden from Doxygen (\cond): only the definitions of the functions are
 * documented.
 *
 * Modified by Kirill Brazhnikov, 2026-12-05: the Doxygen comments are written
 * with the commands of misc/docs/Doxyfile.common (README.md, "Commands"):
 * code as @p, the tables as @table and @row (@params_macro and @d for
 * macros), the trace lists as @traced_from and @traces_to, the names in
 * @funcname, @typename, @macroname and @calls without backticks; the
 * function declarations of a header are hidden by the prototypes commands.
 *
 * Modified by Kirill Brazhnikov, 2026-12-12: the header follows POSIX.1-2024:
 * struct tm has tm_gmtoff and tm_zone, tzname replaces timezone, and
 * timespec_get() with TIME_UTC, tzset() and clock_getres() are declared;
 * CLOCKS_PER_SEC is one million; the parameter of time() is named tloc.
 *
 * Modified by Kirill Brazhnikov, 2026-12-24: the include guard is a name
 * reserved for the implementation, _LIBJET_TIME_H, so that an application may
 * use every other name. The header makes visible only the names that the
 * standard allows it to: clock_t is defined in <sys/types.h> (with time_t and
 * clockid_t, its one definition), <stdint.h> is no longer included, and only
 * size_t and NULL are taken from <stddef.h>.
 *
 * Modified by Kirill Brazhnikov, 2026-12-27: the comments use the present names
 * of the libraries.
 *
 * Modified by Kirill Brazhnikov, 2026-12-31: the functions that sleep, the
 * timers of POSIX, struct itimerspec and TIMER_ABSTIME. clock_settime().
 *
 * Modified by Kirill Brazhnikov, 2027-01-01: asctime_r() and ctime_r() are
 * declared, unless the application asks for the edition of 2024 of POSIX.1,
 * which has removed them.
 */

/*
 * MISRA C:2025 Rule 5.10 and Rule 20.15 deviation (this header): this is the
 * <time.h> header of JetOS's own C library (partitions are built freestanding,
 * without the system one), so it declares the standard names and defines
 * CLOCKS_PER_SEC and TIME_UTC. Its include guard is a name reserved for the
 * implementation, so that an application may use every other name.
 *
 * MISRA C:2025 Rule 20.15 deviation: __need_size_t and __need_NULL are the
 * names that <stddef.h> takes to define only size_t and NULL, so that
 * this header doesn't define the other names of <stddef.h>, which the
 * standard doesn't allow it to.
 */
#ifndef _LIBJET_TIME_H
#define _LIBJET_TIME_H

#define __need_size_t
#define __need_NULL
#include <stddef.h>
#include <sys/types.h>
#include <uapi/time.h>

/**
 * @macroname CLOCKS_PER_SEC
 *
 * @description
 * The number of units of clock() in a second: one million (clock() counts
 * microseconds).
 */
#define CLOCKS_PER_SEC ((clock_t) 1000000)

/**
 * @macroname TIME_UTC
 *
 * @description
 * The time base of timespec_get(): the calendar time in UTC, 1.
 */
#define TIME_UTC 1

/**
 * @macroname TIMER_ABSTIME
 *
 * @description
 * A flag for timer_settime() and clock_nanosleep(): the time is one of the
 * clock, not an interval from now on.
 */
#define TIMER_ABSTIME 1

/**
 * @typename struct itimerspec
 *
 * @description
 * When a POSIX timer expires.
 */
struct itimerspec {
    struct timespec it_interval; /**< Its period, or 0 if it has none. */
    struct timespec it_value; /**< The next time, or 0 if it is disarmed. */
};

/**
 * @typename struct tm
 *
 * @description
 * A broken-down time (the POSIX structure, which keeps its tag).
 */
struct tm
{
    int tm_sec; /**< Seconds after the minute (0-60). */
    int tm_min; /**< Minutes after the hour (0-59). */
    int tm_hour; /**< Hours since midnight (0-23). */
    int tm_mday; /**< Day of the month (1-31). */
    int tm_mon; /**< Months since January (0-11). */
    int tm_year; /**< Years since 1900. */
    int tm_wday; /**< Days since Sunday (0-6). */
    int tm_yday; /**< Days since January 1 (0-365). */
    /**
     * Daylight saving time: positive if in effect, 0 if not, negative if
     * unknown.
     */
    int tm_isdst;
    long tm_gmtoff; /**< Seconds east of UTC: 0, the zone is UTC. */
    const char *tm_zone; /**< The name of the time zone: "UTC". */
};

/** @prototypes */
clock_t clock(void);
double difftime(time_t time1, time_t time0);
time_t mktime(struct tm *timeptr);
time_t time(time_t *tloc);
char *asctime(const struct tm *timeptr);
char *ctime(const time_t *timer);
struct tm *gmtime(const time_t *timer);
struct tm *gmtime_r(const time_t *timer, struct tm *result);
struct tm *localtime(const time_t *timer);
struct tm *localtime_r(const time_t *timer, struct tm *result);
size_t strftime(char *s, size_t maxsize, const char *format,
                const struct tm *timeptr);
int timespec_get(struct timespec *ts, int base);
void tzset(void);
int clock_getres(clockid_t clock_id, struct timespec *res);
int clock_gettime(clockid_t clock_id, struct timespec *tp);
int clock_nanosleep(clockid_t clock_id, int flags, const struct timespec *rqtp,
                    struct timespec *rmtp);
int clock_settime(clockid_t clock_id, const struct timespec *tp);
int nanosleep(const struct timespec *rqtp, struct timespec *rmtp);

// <signal.h> has the structure.
struct sigevent;
int timer_create(clockid_t clockid, struct sigevent *evp, timer_t *timerid);
int timer_delete(timer_t timerid);
int timer_getoverrun(timer_t timerid);
int timer_gettime(timer_t timerid, struct itimerspec *value);
int timer_settime(timer_t timerid, int flags, const struct itimerspec *value,
                  struct itimerspec *ovalue);

extern char *tzname[2];
/** @endprototypes */

/*
 * POSIX.1-2008 has asctime_r() and ctime_r(), and POSIX.1-2024 has removed
 * them: an application that asks for the edition of 2024 (_POSIX_C_SOURCE from
 * 202405L or _XOPEN_SOURCE from 800 on) may use the names for something else.
 */
#if !(defined(_POSIX_C_SOURCE) && (_POSIX_C_SOURCE >= 202405L)) && \
    !(defined(_XOPEN_SOURCE) && (_XOPEN_SOURCE >= 800))
/** @prototypes */
char *asctime_r(const struct tm *tm, char *buf);
char *ctime_r(const time_t *timer, char *buf);
/** @endprototypes */
#endif

#endif /* _LIBJET_TIME_H */
