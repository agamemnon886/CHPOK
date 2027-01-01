/*
 * Copyright (C) 2027 Kirill Brazhnikov <agamemnon886@gmail.com>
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
 */

/*
	ctime_r() of libc: ctime() with an array of the caller.

	POSIX.1-2008 has this function and POSIX.1-2024 has removed it, so an
	application of the edition of 2024 may use its name for a function of
	its own. Therefore it has a file of its own, which is linked only if the
	application calls it, and no other function of the library calls it.
*/

/*
	MISRA C:2025 Rule 21.10 deviation (this file): it implements one of the
	functions of <time.h>.
*/

/**
 * @file
 * ctime_r() of libc (the conversion of ctime(), into an array of the caller).
 */

#include <stddef.h>
#include <time.h>
#include "time_internal.h"

/**
 * @funcname ctime_r
 *
 * @description
 * Converts a calendar time into the string of ctime(), but in an array of the
 * caller (POSIX.1-2008; POSIX.1-2024 has removed the function). So several
 * threads can call it at the same time.
 *
 * @params
 * @table
 * @row{timer, const time_t *, [in] The calendar time, in seconds since the
 *   Epoch.}
 * @row{buf, char *, [out] The array for the string: at least 26 bytes.}
 * @endtable
 *
 * @return @p buf, or NULL with @p errno set.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{ret, char *, The result}
 * @row{tm, struct tm, The broken-down local time}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_CTIME_R_CTIME_R_01}: If the year of the calendar time at
 *   @p timer is from 1000 to 9999, @p ctime_r() shall store the string that
 *   @p ctime() gives for it at @p buf, with a null byte at its end, and return
 *   @p buf.
 *   @traced_from{SRQ_LIBC_TIME_027}
 *   @traces_to{LLRQ_LIBC_CTIME_R_CTIME_R_01, LLRQ_LIBC_CTIME_R_CTIME_R_03}
 * - @hlrid{HLRQ_LIBC_CTIME_R_CTIME_R_02}: If this year is outside 1000 to 9999
 *   (it may not fit in @p tm_year), @p ctime_r() shall set @p errno to
 *   @p{EOVERFLOW} and return NULL.
 *   @traced_from{SRQ_LIBC_TIME_027, SRQ_LIBC_ERRNO_003}
 *   @traces_to{LLRQ_LIBC_CTIME_R_CTIME_R_01, LLRQ_LIBC_CTIME_R_CTIME_R_02,
 *     LLRQ_LIBC_CTIME_R_CTIME_R_03}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_CTIME_R_CTIME_R_01}: @p ctime_r() shall call
 *   @p localtime_r() once with @p timer and the address of @p tm.
 *   @traced_from{HLRQ_LIBC_CTIME_R_CTIME_R_01, HLRQ_LIBC_CTIME_R_CTIME_R_02}
 * - @llrid{LLRQ_LIBC_CTIME_R_CTIME_R_02}: If @p localtime_r() returns NULL,
 *   @p ctime_r() shall return NULL without calling @p{__libc_asctime()}.
 *   @traced_from{HLRQ_LIBC_CTIME_R_CTIME_R_02}
 * - @llrid{LLRQ_LIBC_CTIME_R_CTIME_R_03}: If @p localtime_r() returns an
 *   address, @p ctime_r() shall return the result of @p{__libc_asctime()},
 *   called once with the address of @p tm and @p buf.
 *   @traced_from{HLRQ_LIBC_CTIME_R_CTIME_R_01, HLRQ_LIBC_CTIME_R_CTIME_R_02}
 *
 * @design
 * 1. Set @p ret to NULL. @llrref{LLRQ_LIBC_CTIME_R_CTIME_R_02}
 * 2. If @p{localtime_r(timer, &tm)} is not NULL:
 *    @llrref{LLRQ_LIBC_CTIME_R_CTIME_R_01},
 *    @llrref{LLRQ_LIBC_CTIME_R_CTIME_R_02},
 *    @llrref{LLRQ_LIBC_CTIME_R_CTIME_R_03}
 *    1. Call @p{__libc_asctime()} with the arguments @p{&tm} and @p buf, and
 *       store the result in @p ret. @llrref{LLRQ_LIBC_CTIME_R_CTIME_R_03}
 * 3. Return @p ret. @llrref{LLRQ_LIBC_CTIME_R_CTIME_R_02},
 *    @llrref{LLRQ_LIBC_CTIME_R_CTIME_R_03}
 *
 * @calls
 * - localtime_r()
 * - `__libc_asctime()`
 */
char *ctime_r(const time_t *timer, char *buf)
{
    struct tm tm;
    char *ret = NULL;

    if (localtime_r(timer, &tm) != NULL) {
        ret = __libc_asctime(&tm, buf);
    }

    return ret;
}
