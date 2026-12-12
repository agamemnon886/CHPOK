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
 * Modified by Kirill Brazhnikov, 2026-11-02: MISRA C:2025: the header
 * guard isn't a reserved identifier.
 *
 * Modified by Kirill Brazhnikov, 2026-11-13: Doxygen comments for the file, its
 * types and its macros.
 *
 * Modified by Kirill Brazhnikov, 2026-11-14: the Doxygen comment of the file is
 * removed (header files are not documented).
 *
 * Modified by Kirill Brazhnikov, 2026-12-05: the Doxygen comments are written
 * with the commands of misc/docs/Doxyfile.common (README.md, "Commands"):
 * code as @p, the tables as @table and @row (@params_macro and @d for
 * macros), the trace lists as @traced_from and @traces_to, the names in
 * @funcname, @typename, @macroname and @calls without backticks.
 *
 * Modified by Kirill Brazhnikov, 2026-12-12: CLOCK_MONOTONIC (1) gives the
 * system time and CLOCK_REALTIME the calendar time, in nanoseconds;
 * CLOCK_PROCESS_CPUTIME_ID, which no service supported, is removed.
 */

#ifndef JET_UAPI_TIME_H
#define JET_UAPI_TIME_H

/**
 * @typename time_t
 *
 * @description
 * A calendar time, in seconds since the Epoch (POSIX).
 */
typedef long time_t;

// POSIX

/**
 * @typename clockid_t
 *
 * @description
 * The ID of a clock (POSIX): CLOCK_REALTIME or CLOCK_MONOTONIC.
 */
typedef int clockid_t;

/**
 * @name Clocks
 * The clocks of clock_gettime() (clockid_t).
 * @{
 */

/**
 * @macroname CLOCK_REALTIME
 *
 * @description
 * The real-time clock: the calendar time, in nanoseconds since the Epoch (the
 * calendar time read at the start of the module plus the system time).
 */
#define CLOCK_REALTIME 0

/**
 * @macroname CLOCK_MONOTONIC
 *
 * @description
 * The monotonic clock: the system time, in nanoseconds since the start of the
 * module, which never decreases.
 */
#define CLOCK_MONOTONIC 1

/** @} */

/**
 * @typename struct timespec
 *
 * @description
 * A time in seconds and nanoseconds (POSIX).
 */
struct timespec {
    time_t tv_sec; /**< The seconds. */
    long tv_nsec; /**< The nanoseconds (0 to 999999999). */
};


#endif /* JET_UAPI_TIME_H */
