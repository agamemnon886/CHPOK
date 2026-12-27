/*
 * Copyright (C) 2026 Kirill Brazhnikov <agamemnon886@gmail.com>
 *
 * Redistribution and use in source and binary forms, with or without
 * modification, are permitted provided that the following conditions
 * are met:
 *
 * 1. Redistributions of source code must retain the above copyright
 *    notice, this list of conditions and the following disclaimer.
 *
 * 2. Redistributions in binary form must reproduce the above copyright
 *    notice, this list of conditions and the following disclaimer in the
 *    documentation and/or other materials provided with the distribution.
 *
 * THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS
 * "AS IS" AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT
 * LIMITED TO, THE IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR
 * A PARTICULAR PURPOSE ARE DISCLAIMED. IN NO EVENT SHALL THE COPYRIGHT
 * HOLDER OR CONTRIBUTORS BE LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL,
 * SPECIAL, EXEMPLARY, OR CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT
 * LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES; LOSS OF USE,
 * DATA, OR PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY
 * THEORY OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT
 * (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE
 * OF THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
 *
 * Modified by Kirill Brazhnikov, 2026-12-27: the comments use the present names
 * of the libraries.
 */

/*
 * tzset() and tzname of libc: the time zone of a partition is
 * UTC, without daylight saving time (there is no environment from which TZ
 * could be read).
 */

/**
 * @file
 * tzset() and tzname of libc.
 */

#include <time.h>

/*
 * MISRA C:2025 Rule 21.10 deviation (this file): it implements one of the
 * <time.h> functions of libc.
 */

/*
 * The names of standard time and of daylight saving time: the time zone is
 * UTC, without daylight saving time.
 */
static char tz_standard[] = "UTC";
static char tz_daylight[] = "UTC";

/* The names of the time zone (POSIX). */
char *tzname[2] = { tz_standard, tz_daylight };

/**
 * @funcname tzset
 *
 * @description
 * Sets @p tzname to the names of the time zone of the partition: UTC, without
 * daylight saving time, so both names are "UTC". There is no environment, so TZ
 * is not read.
 *
 * @globals
 * @table
 * @row{tzname, char *[2], The names of the time zone}
 * @row{tz_standard, char[4], The name of standard time, "UTC"}
 * @row{tz_daylight, char[4], The name of daylight saving time, "UTC"}
 * @endtable
 *
 * @locals
 * None.
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_TZSET_TZSET_01}: @p tzset() shall set @p{tzname[0]} and
 *   @p{tzname[1]} to strings that are the name of the time zone of the
 *   partition, @p{"UTC"}.
 *   @traced_from{SRQ_LIBC_TIME_014, SRQ_LIBC_TIME_017}
 *   @traces_to{LLRQ_LIBC_TZSET_TZSET_01}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_TZSET_TZSET_01}: @p tzset() shall set @p{tzname[0]} to
 *   @p tz_standard and @p{tzname[1]} to @p tz_daylight, two arrays that hold
 *   @p{"UTC"}.
 *   @traced_from{HLRQ_LIBC_TZSET_TZSET_01}
 *
 * @design
 * 1. Set @p{tzname[0]} to @p tz_standard. @llrref{LLRQ_LIBC_TZSET_TZSET_01}
 * 2. Set @p{tzname[1]} to @p tz_daylight. @llrref{LLRQ_LIBC_TZSET_TZSET_01}
 *
 * @calls
 * None.
 */
void tzset(void)
{
    tzname[0] = tz_standard;
    tzname[1] = tz_daylight;
}
