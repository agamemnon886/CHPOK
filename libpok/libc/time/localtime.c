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
 */

/**
 * @file
 * localtime() and localtime_r() of libpok.
 */

/*
 * MISRA C:2025 Rule 21.10 deviation: this file implements some of the
 * <time.h> functions of libpok's C library.
 */
#include <time.h>

#include "time_internal.h"

/**
 * @funcname localtime_r
 *
 * @description
 * Converts a calendar time to a broken-down local time (POSIX): gmtime_r() of a
 * "fake" time, whose UTC is the local time.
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
 * @row{timezone, long, The difference between UTC and local time, in seconds}
 * @endtable
 *
 * @locals
 * @table
 * @row{local_timer, time_t, The fake time}
 * @endtable
 *
 * @hlr
 *
 * @llr
 *
 * @design
 * 1. Set @p local_timer to @p{*timer - timezone}.
 * 2. Call @p gmtime_r() with the arguments the address of @p local_timer and
 *    @p timeptr, and return its result.
 *
 * @calls
 * - gmtime_r()
 */
struct tm *localtime_r(const time_t *timer, struct tm* timeptr)
{
    // "Fake" timer, for which UTC time is same as local time for given timer.
    time_t local_timer = *timer - timezone;
    
    return gmtime_r(&local_timer, timeptr);
}

/**
 * @funcname localtime
 *
 * @description
 * Converts a calendar time to a broken-down local time (C standard).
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
 * 1. Call @p localtime_r() with the arguments @p timer and the address of
 *    @p global_tm, and return its result.
 *
 * @calls
 * - localtime_r()
 */
struct tm *localtime(const time_t *timer)
{
    return localtime_r(timer, &global_tm);
}
