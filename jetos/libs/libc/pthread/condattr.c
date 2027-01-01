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
	The attributes of the condition variables that pthread_cond_init()
	makes: the functions pthread_condattr_...() of libc. They only read and
	write an object of the application.
*/

/*
	MISRA C:2025 Rule 21.10 deviation (this file): the clock of a condition
	variable is one of <time.h>.
*/

/**
 * @file
 * pthread_condattr_init(), pthread_condattr_destroy() and the functions of libc
 * that read and set the clock of a condition variable.
 */

#include <errno.h>
#include <pthread.h>
#include <stdbool.h>
#include <time.h>
#include "pthread_internal.h"

/**
 * @funcname is_valid
 *
 * @description
 * Tells whether an object has the attributes of a condition variable:
 * pthread_condattr_init() has filled it, and pthread_condattr_destroy() hasn't
 * ended its use.
 *
 * @params
 * @table
 * @row{attr, const pthread_condattr_t *, [in] The attributes.}
 * @endtable
 *
 * @return true if it has, false if not.
 *
 * @globals
 * None.
 *
 * @locals
 * None.
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_CONDATTR_IS_VALID_01}: If the attributes at @p attr are
 *   initialized and not destroyed, @p is_valid() shall return @p{true}.
 *   @traced_from{SRQ_LIBC_PTHREAD_018}
 *   @traces_to{LLRQ_LIBC_CONDATTR_IS_VALID_01}
 * - @hlrid{HLRQ_LIBC_CONDATTR_IS_VALID_02}: If the attributes at @p attr are
 *   not initialized or are destroyed, @p is_valid() shall return @p{false}.
 *   @traced_from{SRQ_LIBC_PTHREAD_018}
 *   @traces_to{LLRQ_LIBC_CONDATTR_IS_VALID_01}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_CONDATTR_IS_VALID_01}: @p is_valid() shall return true if
 *   @p{__state} of @p attr is @p{PTHREAD_CONDATTR_VALID}, and false if it is
 *   not.
 *   @traced_from{HLRQ_LIBC_CONDATTR_IS_VALID_01,
 *     HLRQ_LIBC_CONDATTR_IS_VALID_02}
 *
 * @design
 * 1. Return @p{attr->__state == PTHREAD_CONDATTR_VALID}.
 *    @llrref{LLRQ_LIBC_CONDATTR_IS_VALID_01}
 *
 * @calls
 * None.
 */
static bool is_valid(const pthread_condattr_t *attr)
{
    return attr->__state == PTHREAD_CONDATTR_VALID;
}

/**
 * @funcname pthread_condattr_init
 *
 * @description
 * Fills in the attributes of a condition variable with their default value
 * (POSIX.1-2024): the time limits are times of the calendar clock.
 *
 * @params
 * @table
 * @row{attr, pthread_condattr_t *, [out] The attributes.}
 * @endtable
 *
 * @return 0.
 *
 * @globals
 * None.
 *
 * @locals
 * None.
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_CONDATTR_PTHREAD_CONDATTR_INIT_01}:
 *   @p pthread_condattr_init() shall store at @p attr the default attributes of
 *   a condition variable, the clock @p{CLOCK_REALTIME}, and return 0.
 *   @traced_from{SRQ_LIBC_PTHREAD_045}
 *   @traces_to{LLRQ_LIBC_CONDATTR_PTHREAD_CONDATTR_INIT_01}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_CONDATTR_PTHREAD_CONDATTR_INIT_01}:
 *   @p pthread_condattr_init() shall set, in @p attr, @p{__state} to
 *   @p{PTHREAD_CONDATTR_VALID} and @p{__clock} to @p{CLOCK_REALTIME}, and
 *   return 0.
 *   @traced_from{HLRQ_LIBC_CONDATTR_PTHREAD_CONDATTR_INIT_01}
 *
 * @design
 * 1. Set @p{attr->__state} to @p{PTHREAD_CONDATTR_VALID}.
 *    @llrref{LLRQ_LIBC_CONDATTR_PTHREAD_CONDATTR_INIT_01}
 * 2. Set @p{attr->__clock} to @p{CLOCK_REALTIME}.
 *    @llrref{LLRQ_LIBC_CONDATTR_PTHREAD_CONDATTR_INIT_01}
 * 3. Return @p 0. @llrref{LLRQ_LIBC_CONDATTR_PTHREAD_CONDATTR_INIT_01}
 *
 * @calls
 * None.
 */
int pthread_condattr_init(pthread_condattr_t *attr)
{
    attr->__state = PTHREAD_CONDATTR_VALID;
    attr->__clock = CLOCK_REALTIME;

    return 0;
}

/**
 * @funcname pthread_condattr_destroy
 *
 * @description
 * Ends the use of the attributes of a condition variable (POSIX.1-2024). The
 * condition variables that were initialized with them aren't affected.
 * pthread_condattr_init() can fill in the object again.
 *
 * @params
 * @table
 * @row{attr, pthread_condattr_t *, [in,out] The attributes.}
 * @endtable
 *
 * @return 0; EINVAL if the attributes aren't initialized.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{result, int, The number to return}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_CONDATTR_PTHREAD_CONDATTR_DESTROY_01}: If the attributes
 *   at @p attr are initialized, @p pthread_condattr_destroy() shall make them
 *   attributes that are not initialized and return 0.
 *   @traced_from{SRQ_LIBC_PTHREAD_046}
 *   @traces_to{LLRQ_LIBC_CONDATTR_PTHREAD_CONDATTR_DESTROY_01}
 * - @hlrid{HLRQ_LIBC_CONDATTR_PTHREAD_CONDATTR_DESTROY_02}: If the attributes
 *   at @p attr are not initialized, @p pthread_condattr_destroy() shall return
 *   @p{EINVAL}.
 *   @traced_from{SRQ_LIBC_PTHREAD_046, SRQ_LIBC_PTHREAD_018}
 *   @traces_to{LLRQ_LIBC_CONDATTR_PTHREAD_CONDATTR_DESTROY_02}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_CONDATTR_PTHREAD_CONDATTR_DESTROY_01}: If @p is_valid()
 *   returns true for @p attr, @p pthread_condattr_destroy() shall set
 *   @p{__state} of @p attr to 0 and return 0.
 *   @traced_from{HLRQ_LIBC_CONDATTR_PTHREAD_CONDATTR_DESTROY_01}
 * - @llrid{LLRQ_LIBC_CONDATTR_PTHREAD_CONDATTR_DESTROY_02}: If @p is_valid()
 *   returns false for @p attr, @p pthread_condattr_destroy() shall return
 *   @p{EINVAL} and leave @p attr as it is.
 *   @traced_from{HLRQ_LIBC_CONDATTR_PTHREAD_CONDATTR_DESTROY_02}
 *
 * @design
 * 1. Set @p result to @p{EINVAL}.
 *    @llrref{LLRQ_LIBC_CONDATTR_PTHREAD_CONDATTR_DESTROY_02}
 * 2. If @p{is_valid(attr)} is true:
 *    @llrref{LLRQ_LIBC_CONDATTR_PTHREAD_CONDATTR_DESTROY_01},
 *    @llrref{LLRQ_LIBC_CONDATTR_PTHREAD_CONDATTR_DESTROY_02}
 *    1. Set @p{attr->__state} to @p{0U}.
 *       @llrref{LLRQ_LIBC_CONDATTR_PTHREAD_CONDATTR_DESTROY_01}
 *    2. Set @p result to @p 0.
 *       @llrref{LLRQ_LIBC_CONDATTR_PTHREAD_CONDATTR_DESTROY_01}
 * 3. Return @p result.
 *    @llrref{LLRQ_LIBC_CONDATTR_PTHREAD_CONDATTR_DESTROY_01},
 *    @llrref{LLRQ_LIBC_CONDATTR_PTHREAD_CONDATTR_DESTROY_02}
 *
 * @calls
 * - is_valid()
 */
int pthread_condattr_destroy(pthread_condattr_t *attr)
{
    int result = EINVAL;

    if (is_valid(attr)) {
        attr->__state = 0U;
        result = 0;
    }

    return result;
}

/**
 * @funcname pthread_condattr_getclock
 *
 * @description
 * Gives the clock of the attributes of a condition variable (POSIX.1-2024).
 *
 * @params
 * @table
 * @row{attr, const pthread_condattr_t *, [in] The attributes.}
 * @row{clock_id, clockid_t *, [out] @p{CLOCK_REALTIME} or
 *   @p{CLOCK_MONOTONIC}.}
 * @endtable
 *
 * @return 0; EINVAL if the attributes aren't initialized.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{result, int, The number to return}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_CONDATTR_PTHREAD_CONDATTR_GETCLOCK_01}: If the attributes
 *   at @p attr are initialized, @p pthread_condattr_getclock() shall store the
 *   clock at @p clock_id and return 0.
 *   @traced_from{SRQ_LIBC_PTHREAD_047}
 *   @traces_to{LLRQ_LIBC_CONDATTR_PTHREAD_CONDATTR_GETCLOCK_01}
 * - @hlrid{HLRQ_LIBC_CONDATTR_PTHREAD_CONDATTR_GETCLOCK_02}: If the attributes
 *   at @p attr are not initialized, @p pthread_condattr_getclock() shall return
 *   @p{EINVAL} without storing anything.
 *   @traced_from{SRQ_LIBC_PTHREAD_047, SRQ_LIBC_PTHREAD_018}
 *   @traces_to{LLRQ_LIBC_CONDATTR_PTHREAD_CONDATTR_GETCLOCK_02}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_CONDATTR_PTHREAD_CONDATTR_GETCLOCK_01}: If @p is_valid()
 *   returns true for @p attr, @p pthread_condattr_getclock() shall store
 *   @p{__clock} of @p attr at @p clock_id and return 0.
 *   @traced_from{HLRQ_LIBC_CONDATTR_PTHREAD_CONDATTR_GETCLOCK_01}
 * - @llrid{LLRQ_LIBC_CONDATTR_PTHREAD_CONDATTR_GETCLOCK_02}: If @p is_valid()
 *   returns false for @p attr, @p pthread_condattr_getclock() shall return
 *   @p{EINVAL} and store nothing.
 *   @traced_from{HLRQ_LIBC_CONDATTR_PTHREAD_CONDATTR_GETCLOCK_02}
 *
 * @design
 * 1. Set @p result to @p{EINVAL}.
 *    @llrref{LLRQ_LIBC_CONDATTR_PTHREAD_CONDATTR_GETCLOCK_02}
 * 2. If @p{is_valid(attr)} is true:
 *    @llrref{LLRQ_LIBC_CONDATTR_PTHREAD_CONDATTR_GETCLOCK_01},
 *    @llrref{LLRQ_LIBC_CONDATTR_PTHREAD_CONDATTR_GETCLOCK_02}
 *    1. Set @p{*clock_id} to @p{attr->__clock}.
 *       @llrref{LLRQ_LIBC_CONDATTR_PTHREAD_CONDATTR_GETCLOCK_01}
 *    2. Set @p result to @p 0.
 *       @llrref{LLRQ_LIBC_CONDATTR_PTHREAD_CONDATTR_GETCLOCK_01}
 * 3. Return @p result.
 *    @llrref{LLRQ_LIBC_CONDATTR_PTHREAD_CONDATTR_GETCLOCK_01},
 *    @llrref{LLRQ_LIBC_CONDATTR_PTHREAD_CONDATTR_GETCLOCK_02}
 *
 * @calls
 * - is_valid()
 */
int pthread_condattr_getclock(const pthread_condattr_t *attr,
                              clockid_t *clock_id)
{
    int result = EINVAL;

    if (is_valid(attr)) {
        *clock_id = attr->__clock;
        result = 0;
    }

    return result;
}

/**
 * @funcname pthread_condattr_setclock
 *
 * @description
 * Sets the clock of the attributes of a condition variable (POSIX.1-2024): the
 * one whose times pthread_cond_timedwait() gets.
 *
 * @params
 * @table
 * @row{attr, pthread_condattr_t *, [in,out] The attributes.}
 * @row{clock_id, clockid_t, [in] @p{CLOCK_REALTIME} or @p{CLOCK_MONOTONIC}.}
 * @endtable
 *
 * @return 0; EINVAL if the attributes aren't initialized, or for another clock.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{result, int, The number to return}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_CONDATTR_PTHREAD_CONDATTR_SETCLOCK_01}: If the attributes
 *   at @p attr are initialized and @p clock_id is @p{CLOCK_REALTIME} or
 *   @p{CLOCK_MONOTONIC}, @p pthread_condattr_setclock() shall set the clock of
 *   the attributes to @p clock_id and return 0.
 *   @traced_from{SRQ_LIBC_PTHREAD_047}
 *   @traces_to{LLRQ_LIBC_CONDATTR_PTHREAD_CONDATTR_SETCLOCK_01}
 * - @hlrid{HLRQ_LIBC_CONDATTR_PTHREAD_CONDATTR_SETCLOCK_02}: If the attributes
 *   at @p attr are not initialized, @p pthread_condattr_setclock() shall return
 *   @p{EINVAL}.
 *   @traced_from{SRQ_LIBC_PTHREAD_047, SRQ_LIBC_PTHREAD_018}
 *   @traces_to{LLRQ_LIBC_CONDATTR_PTHREAD_CONDATTR_SETCLOCK_02}
 * - @hlrid{HLRQ_LIBC_CONDATTR_PTHREAD_CONDATTR_SETCLOCK_03}: If @p clock_id is
 *   another clock, also one that counts a processor time, or none,
 *   @p pthread_condattr_setclock() shall return @p{EINVAL} and leave the
 *   attributes as they are.
 *   @traced_from{SRQ_LIBC_PTHREAD_047, SRQ_LIBC_PTHREAD_018}
 *   @traces_to{LLRQ_LIBC_CONDATTR_PTHREAD_CONDATTR_SETCLOCK_03}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_CONDATTR_PTHREAD_CONDATTR_SETCLOCK_01}: If @p is_valid()
 *   returns true for @p attr and @p clock_id is @p{CLOCK_REALTIME} or
 *   @p{CLOCK_MONOTONIC}, @p pthread_condattr_setclock() shall set @p{__clock}
 *   of @p attr to @p clock_id and return 0.
 *   @traced_from{HLRQ_LIBC_CONDATTR_PTHREAD_CONDATTR_SETCLOCK_01}
 * - @llrid{LLRQ_LIBC_CONDATTR_PTHREAD_CONDATTR_SETCLOCK_02}: If @p is_valid()
 *   returns false for @p attr, @p pthread_condattr_setclock() shall return
 *   @p{EINVAL} and leave @p attr as it is.
 *   @traced_from{HLRQ_LIBC_CONDATTR_PTHREAD_CONDATTR_SETCLOCK_02}
 * - @llrid{LLRQ_LIBC_CONDATTR_PTHREAD_CONDATTR_SETCLOCK_03}: If @p clock_id is
 *   neither @p{CLOCK_REALTIME} nor @p{CLOCK_MONOTONIC},
 *   @p pthread_condattr_setclock() shall return @p{EINVAL} and leave @p attr as
 *   it is.
 *   @traced_from{HLRQ_LIBC_CONDATTR_PTHREAD_CONDATTR_SETCLOCK_03}
 *
 * @design
 * 1. Set @p result to @p{EINVAL}.
 *    @llrref{LLRQ_LIBC_CONDATTR_PTHREAD_CONDATTR_SETCLOCK_02},
 *    @llrref{LLRQ_LIBC_CONDATTR_PTHREAD_CONDATTR_SETCLOCK_03}
 * 2. If @p{is_valid(attr)} is true, and @p clock_id is equal to
 *    @p{CLOCK_REALTIME} or @p{CLOCK_MONOTONIC}:
 *    @llrref{LLRQ_LIBC_CONDATTR_PTHREAD_CONDATTR_SETCLOCK_01},
 *    @llrref{LLRQ_LIBC_CONDATTR_PTHREAD_CONDATTR_SETCLOCK_02},
 *    @llrref{LLRQ_LIBC_CONDATTR_PTHREAD_CONDATTR_SETCLOCK_03}
 *    1. Set @p{attr->__clock} to @p clock_id.
 *       @llrref{LLRQ_LIBC_CONDATTR_PTHREAD_CONDATTR_SETCLOCK_01}
 *    2. Set @p result to @p 0.
 *       @llrref{LLRQ_LIBC_CONDATTR_PTHREAD_CONDATTR_SETCLOCK_01}
 * 3. Return @p result.
 *    @llrref{LLRQ_LIBC_CONDATTR_PTHREAD_CONDATTR_SETCLOCK_01},
 *    @llrref{LLRQ_LIBC_CONDATTR_PTHREAD_CONDATTR_SETCLOCK_02},
 *    @llrref{LLRQ_LIBC_CONDATTR_PTHREAD_CONDATTR_SETCLOCK_03}
 *
 * @calls
 * - is_valid()
 */
int pthread_condattr_setclock(pthread_condattr_t *attr, clockid_t clock_id)
{
    int result = EINVAL;

    if (is_valid(attr) &&
        ((clock_id == CLOCK_REALTIME) || (clock_id == CLOCK_MONOTONIC))) {
        attr->__clock = clock_id;
        result = 0;
    }

    return result;
}
