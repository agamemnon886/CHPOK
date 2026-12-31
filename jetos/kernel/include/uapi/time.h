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
 *
 * Modified by Kirill Brazhnikov, 2026-12-24: time_t and clockid_t are
 * taken from <sys/types.h> of posix/include, their one definition for the
 * kernel and libpok, where time_t is a long long (it was a long); the
 * include guard is a name reserved for the implementation, as libpok's
 * <time.h> includes this header.
 *
 * Modified by Kirill Brazhnikov, 2026-12-26: moved from
 * kernel/include/uapi/time.h; the comments name the files by their new places;
 * libpok has a link to it, no longer a copy.
 *
 * Modified by Kirill Brazhnikov, 2026-12-27: the comments use the present names
 * of the libraries.
 *
 * Modified by Kirill Brazhnikov, 2026-12-30: CLOCK_THREAD_CPUTIME_FIRST.
 *
 * Modified by Kirill Brazhnikov, 2026-12-31: CLOCK_PROCESS_CPUTIME_ID.
 */

/*
 * MISRA C:2025 Rule 20.15 deviation (this header): the <time.h> of libc
 * includes this header (a link in jetos/libs/include/uapi), so its include
 * guard is a name reserved for the implementation, so that an application
 * may use every other name.
 */
#ifndef _JET_UAPI_TIME_H
#define _JET_UAPI_TIME_H

#include <sys/types.h>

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

/**
 * @macroname CLOCK_PROCESS_CPUTIME_ID
 *
 * @description
 * The clock of the processor time that the partition has used, in nanoseconds
 * since it started: how long its processes have run together.
 */
#define CLOCK_PROCESS_CPUTIME_ID 2

/**
 * @macroname CLOCK_THREAD_CPUTIME_FIRST
 *
 * @description
 * The first of the clocks that count the processor time of the processes of a
 * partition, in nanoseconds since the creation of the process: the clock of the
 * process with the ID n is this number plus n.
 */
#define CLOCK_THREAD_CPUTIME_FIRST 256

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


#endif /* _JET_UAPI_TIME_H */
