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
 * Modified by Kirill Brazhnikov, 2026-11-02: MISRA C:2025: the operands
 * are converted to double before the subtraction; deviations are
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
 * Modified by Kirill Brazhnikov, 2026-12-12: difftime() has its requirements.
 *
 * Modified by Kirill Brazhnikov, 2026-12-27: the comments use the present names
 * of the libraries.
 */

/**
 * @file
 * difftime() of libc.
 */

#include <time.h>

/*
 * MISRA C:2025 Rule 21.10 deviation (this file): it implements one of the
 * <time.h> functions of libc.
 */

/**
 * @funcname difftime
 *
 * @description
 * Gives the difference of two calendar times, in seconds, as a double (C
 * standard).
 *
 * @params
 * @table
 * @row{time1, time_t, [in] The later time.}
 * @row{time0, time_t, [in] The earlier time.}
 * @endtable
 *
 * @return @p time1 minus @p time0, in seconds.
 *
 * @globals
 * None.
 *
 * @locals
 * None.
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_DIFFTIME_DIFFTIME_01}: @p difftime() shall return @p time1
 *   minus @p time0, in seconds, as a @p{double}.
 *   @traced_from{SRQ_LIBC_TIME_004}
 *   @traces_to{LLRQ_LIBC_DIFFTIME_DIFFTIME_01}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_DIFFTIME_DIFFTIME_01}: @p difftime() shall return @p time1
 *   converted to @p{double} minus @p time0 converted to @p{double}.
 *   @traced_from{HLRQ_LIBC_DIFFTIME_DIFFTIME_01}
 *
 * @design
 * 1. Return @p{(double) time1 - (double) time0}.
 *    @llrref{LLRQ_LIBC_DIFFTIME_DIFFTIME_01}
 *
 * @calls
 * None.
 */
double difftime(time_t time1, time_t time0)
{
    return (double) time1 - (double) time0;
}
