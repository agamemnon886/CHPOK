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
	asctime_r() of libc: asctime() with an array of the caller.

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
 * asctime_r() of libc (the conversion of asctime(), into an array of the
 * caller).
 */

#include <time.h>
#include "time_internal.h"

/**
 * @funcname asctime_r
 *
 * @description
 * Converts a broken-down time into the string of asctime(), but in an array of
 * the caller (POSIX.1-2008; POSIX.1-2024 has removed the function). So several
 * threads can call it at the same time.
 *
 * @params
 * @table
 * @row{tm, const struct tm *, [in] The broken-down time.}
 * @row{buf, char *, [out] The array for the string: at least 26 bytes.}
 * @endtable
 *
 * @return @p buf, or NULL with @p errno set.
 *
 * @globals
 * None.
 *
 * @locals
 * None.
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_ASCTIME_R_ASCTIME_R_01}: If @p asctime() can convert the
 *   broken-down time at @p tm, @p asctime_r() shall store the string that
 *   @p asctime() gives for it at @p buf, with a null byte at its end, and
 *   return @p buf.
 *   @traced_from{SRQ_LIBC_TIME_026}
 *   @traces_to{LLRQ_LIBC_ASCTIME_R_ASCTIME_R_01}
 * - @hlrid{HLRQ_LIBC_ASCTIME_R_ASCTIME_R_02}: If a member at @p tm is out of
 *   its range or the year is outside 1000 to 9999, @p asctime_r() shall set
 *   @p errno to @p{EOVERFLOW} and return NULL.
 *   @traced_from{SRQ_LIBC_TIME_026, SRQ_LIBC_ERRNO_003}
 *   @traces_to{LLRQ_LIBC_ASCTIME_R_ASCTIME_R_01}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_ASCTIME_R_ASCTIME_R_01}: @p asctime_r() shall call
 *   @p{__libc_asctime()} once with @p tm and @p buf, and return its result.
 *   @traced_from{HLRQ_LIBC_ASCTIME_R_ASCTIME_R_01,
 *     HLRQ_LIBC_ASCTIME_R_ASCTIME_R_02}
 *
 * @design
 * 1. Return the result of @p{__libc_asctime()} with the arguments @p tm and
 *    @p buf. @llrref{LLRQ_LIBC_ASCTIME_R_ASCTIME_R_01}
 *
 * @calls
 * - `__libc_asctime()`
 */
char *asctime_r(const struct tm *tm, char *buf)
{
    return __libc_asctime(tm, buf);
}
