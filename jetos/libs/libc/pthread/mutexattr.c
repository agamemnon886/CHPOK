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
 */

/*
	The attributes of the mutexes that pthread_mutex_init() makes: the
	functions pthread_mutexattr_...() of libc. They only read and write an
	object of the application.
*/

/**
 * @file
 * pthread_mutexattr_init(), pthread_mutexattr_destroy() and the functions of
 * libc that read and set one attribute of a mutex.
 */

#include <errno.h>
#include <pthread.h>
#include <stdbool.h>
#include "pthread_internal.h"

/**
 * @funcname is_valid
 *
 * @description
 * Tells whether an object has the attributes of a mutex:
 * pthread_mutexattr_init() has filled it, and pthread_mutexattr_destroy()
 * hasn't ended its use.
 *
 * @params
 * @table
 * @row{attr, const pthread_mutexattr_t *, [in] The attributes.}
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
 * - @hlrid{HLRQ_LIBC_MUTEXATTR_IS_VALID_01}: If the attributes at @p attr are
 *   initialized and not destroyed, @p is_valid() shall return @p{true}.
 *   @traced_from{SRQ_LIBC_PTHREAD_018}
 *   @traces_to{LLRQ_LIBC_MUTEXATTR_IS_VALID_01}
 * - @hlrid{HLRQ_LIBC_MUTEXATTR_IS_VALID_02}: If the attributes at @p attr are
 *   not initialized or are destroyed, @p is_valid() shall return @p{false}.
 *   @traced_from{SRQ_LIBC_PTHREAD_018}
 *   @traces_to{LLRQ_LIBC_MUTEXATTR_IS_VALID_01}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_MUTEXATTR_IS_VALID_01}: @p is_valid() shall return true if
 *   @p{__state} of @p attr is @p{PTHREAD_MUTEXATTR_VALID}, and false if it is
 *   not.
 *   @traced_from{HLRQ_LIBC_MUTEXATTR_IS_VALID_01,
 *     HLRQ_LIBC_MUTEXATTR_IS_VALID_02}
 *
 * @design
 * 1. Return @p{attr->__state == PTHREAD_MUTEXATTR_VALID}.
 *    @llrref{LLRQ_LIBC_MUTEXATTR_IS_VALID_01}
 *
 * @calls
 * None.
 */
static bool is_valid(const pthread_mutexattr_t *attr)
{
    return attr->__state == PTHREAD_MUTEXATTR_VALID;
}

/**
 * @funcname pthread_mutexattr_init
 *
 * @description
 * Fills in the attributes of a mutex with their default values (POSIX.1-2024):
 * no priority ceiling. If the protocol PTHREAD_PRIO_PROTECT is set later, the
 * ceiling is the highest priority of a thread until
 * pthread_mutexattr_setprioceiling() sets another one.
 *
 * @params
 * @table
 * @row{attr, pthread_mutexattr_t *, [out] The attributes.}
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
 * - @hlrid{HLRQ_LIBC_MUTEXATTR_PTHREAD_MUTEXATTR_INIT_01}:
 *   @p pthread_mutexattr_init() shall store at @p attr the default attributes
 *   of a mutex and return 0: the protocol @p{PTHREAD_PRIO_NONE} and the
 *   priority ceiling 238.
 *   @traced_from{SRQ_LIBC_PTHREAD_028}
 *   @traces_to{LLRQ_LIBC_MUTEXATTR_PTHREAD_MUTEXATTR_INIT_01}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_MUTEXATTR_PTHREAD_MUTEXATTR_INIT_01}:
 *   @p pthread_mutexattr_init() shall set, in @p attr, @p{__state} to
 *   @p{PTHREAD_MUTEXATTR_VALID}, @p{__protocol} to @p{PTHREAD_PRIO_NONE} and
 *   @p{__prioceiling} to @p{PTHREAD_PRIORITY_MAX}, and return 0.
 *   @traced_from{HLRQ_LIBC_MUTEXATTR_PTHREAD_MUTEXATTR_INIT_01}
 *
 * @design
 * 1. Set @p{attr->__state} to @p{PTHREAD_MUTEXATTR_VALID}.
 *    @llrref{LLRQ_LIBC_MUTEXATTR_PTHREAD_MUTEXATTR_INIT_01}
 * 2. Set @p{attr->__protocol} to @p{PTHREAD_PRIO_NONE}.
 *    @llrref{LLRQ_LIBC_MUTEXATTR_PTHREAD_MUTEXATTR_INIT_01}
 * 3. Set @p{attr->__prioceiling} to @p{PTHREAD_PRIORITY_MAX}.
 *    @llrref{LLRQ_LIBC_MUTEXATTR_PTHREAD_MUTEXATTR_INIT_01}
 * 4. Return @p 0. @llrref{LLRQ_LIBC_MUTEXATTR_PTHREAD_MUTEXATTR_INIT_01}
 *
 * @calls
 * None.
 */
int pthread_mutexattr_init(pthread_mutexattr_t *attr)
{
    attr->__state = PTHREAD_MUTEXATTR_VALID;
    attr->__protocol = PTHREAD_PRIO_NONE;
    attr->__prioceiling = PTHREAD_PRIORITY_MAX;

    return 0;
}

/**
 * @funcname pthread_mutexattr_destroy
 *
 * @description
 * Ends the use of the attributes of a mutex (POSIX.1-2024). The mutexes that
 * were initialized with them aren't affected. pthread_mutexattr_init() can fill
 * in the object again.
 *
 * @params
 * @table
 * @row{attr, pthread_mutexattr_t *, [in,out] The attributes.}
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
 * - @hlrid{HLRQ_LIBC_MUTEXATTR_PTHREAD_MUTEXATTR_DESTROY_01}: If the attributes
 *   at @p attr are initialized, @p pthread_mutexattr_destroy() shall make them
 *   attributes that are not initialized and return 0.
 *   @traced_from{SRQ_LIBC_PTHREAD_029}
 *   @traces_to{LLRQ_LIBC_MUTEXATTR_PTHREAD_MUTEXATTR_DESTROY_01}
 * - @hlrid{HLRQ_LIBC_MUTEXATTR_PTHREAD_MUTEXATTR_DESTROY_02}: If the attributes
 *   at @p attr are not initialized, @p pthread_mutexattr_destroy() shall return
 *   @p{EINVAL}.
 *   @traced_from{SRQ_LIBC_PTHREAD_029, SRQ_LIBC_PTHREAD_018}
 *   @traces_to{LLRQ_LIBC_MUTEXATTR_PTHREAD_MUTEXATTR_DESTROY_02}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_MUTEXATTR_PTHREAD_MUTEXATTR_DESTROY_01}: If @p is_valid()
 *   returns true for @p attr, @p pthread_mutexattr_destroy() shall set
 *   @p{__state} of @p attr to 0 and return 0.
 *   @traced_from{HLRQ_LIBC_MUTEXATTR_PTHREAD_MUTEXATTR_DESTROY_01}
 * - @llrid{LLRQ_LIBC_MUTEXATTR_PTHREAD_MUTEXATTR_DESTROY_02}: If @p is_valid()
 *   returns false for @p attr, @p pthread_mutexattr_destroy() shall return
 *   @p{EINVAL} and leave @p attr as it is.
 *   @traced_from{HLRQ_LIBC_MUTEXATTR_PTHREAD_MUTEXATTR_DESTROY_02}
 *
 * @design
 * 1. Set @p result to @p{EINVAL}.
 *    @llrref{LLRQ_LIBC_MUTEXATTR_PTHREAD_MUTEXATTR_DESTROY_02}
 * 2. If @p{is_valid(attr)} is true:
 *    @llrref{LLRQ_LIBC_MUTEXATTR_PTHREAD_MUTEXATTR_DESTROY_01},
 *    @llrref{LLRQ_LIBC_MUTEXATTR_PTHREAD_MUTEXATTR_DESTROY_02}
 *    1. Set @p{attr->__state} to @p{0U}.
 *       @llrref{LLRQ_LIBC_MUTEXATTR_PTHREAD_MUTEXATTR_DESTROY_01}
 *    2. Set @p result to @p 0.
 *       @llrref{LLRQ_LIBC_MUTEXATTR_PTHREAD_MUTEXATTR_DESTROY_01}
 * 3. Return @p result.
 *    @llrref{LLRQ_LIBC_MUTEXATTR_PTHREAD_MUTEXATTR_DESTROY_01},
 *    @llrref{LLRQ_LIBC_MUTEXATTR_PTHREAD_MUTEXATTR_DESTROY_02}
 *
 * @calls
 * - is_valid()
 */
int pthread_mutexattr_destroy(pthread_mutexattr_t *attr)
{
    int result = EINVAL;

    if (is_valid(attr)) {
        attr->__state = 0U;
        result = 0;
    }

    return result;
}

/**
 * @funcname pthread_mutexattr_getprotocol
 *
 * @description
 * Gives the protocol of the attributes of a mutex (POSIX.1-2024).
 *
 * @params
 * @table
 * @row{attr, const pthread_mutexattr_t *, [in] The attributes.}
 * @row{protocol, int *, [out] @p{PTHREAD_PRIO_NONE} or
 *   @p{PTHREAD_PRIO_PROTECT}.}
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
 * - @hlrid{HLRQ_LIBC_MUTEXATTR_PTHREAD_MUTEXATTR_GETPROTOCOL_01}: If the
 *   attributes at @p attr are initialized, @p pthread_mutexattr_getprotocol()
 *   shall store the protocol at @p protocol and return 0.
 *   @traced_from{SRQ_LIBC_PTHREAD_030}
 *   @traces_to{LLRQ_LIBC_MUTEXATTR_PTHREAD_MUTEXATTR_GETPROTOCOL_01}
 * - @hlrid{HLRQ_LIBC_MUTEXATTR_PTHREAD_MUTEXATTR_GETPROTOCOL_02}: If the
 *   attributes at @p attr are not initialized,
 *   @p pthread_mutexattr_getprotocol() shall return @p{EINVAL} without storing
 *   anything.
 *   @traced_from{SRQ_LIBC_PTHREAD_030, SRQ_LIBC_PTHREAD_018}
 *   @traces_to{LLRQ_LIBC_MUTEXATTR_PTHREAD_MUTEXATTR_GETPROTOCOL_02}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_MUTEXATTR_PTHREAD_MUTEXATTR_GETPROTOCOL_01}: If
 *   @p is_valid() returns true for @p attr, @p pthread_mutexattr_getprotocol()
 *   shall store @p{__protocol} of @p attr at @p protocol and return 0.
 *   @traced_from{HLRQ_LIBC_MUTEXATTR_PTHREAD_MUTEXATTR_GETPROTOCOL_01}
 * - @llrid{LLRQ_LIBC_MUTEXATTR_PTHREAD_MUTEXATTR_GETPROTOCOL_02}: If
 *   @p is_valid() returns false for @p attr, @p pthread_mutexattr_getprotocol()
 *   shall return @p{EINVAL} and store nothing.
 *   @traced_from{HLRQ_LIBC_MUTEXATTR_PTHREAD_MUTEXATTR_GETPROTOCOL_02}
 *
 * @design
 * 1. Set @p result to @p{EINVAL}.
 *    @llrref{LLRQ_LIBC_MUTEXATTR_PTHREAD_MUTEXATTR_GETPROTOCOL_02}
 * 2. If @p{is_valid(attr)} is true:
 *    @llrref{LLRQ_LIBC_MUTEXATTR_PTHREAD_MUTEXATTR_GETPROTOCOL_01},
 *    @llrref{LLRQ_LIBC_MUTEXATTR_PTHREAD_MUTEXATTR_GETPROTOCOL_02}
 *    1. Set @p{*protocol} to @p{attr->__protocol}.
 *       @llrref{LLRQ_LIBC_MUTEXATTR_PTHREAD_MUTEXATTR_GETPROTOCOL_01}
 *    2. Set @p result to @p 0.
 *       @llrref{LLRQ_LIBC_MUTEXATTR_PTHREAD_MUTEXATTR_GETPROTOCOL_01}
 * 3. Return @p result.
 *    @llrref{LLRQ_LIBC_MUTEXATTR_PTHREAD_MUTEXATTR_GETPROTOCOL_01},
 *    @llrref{LLRQ_LIBC_MUTEXATTR_PTHREAD_MUTEXATTR_GETPROTOCOL_02}
 *
 * @calls
 * - is_valid()
 */
int pthread_mutexattr_getprotocol(const pthread_mutexattr_t *attr,
                                  int *protocol)
{
    int result = EINVAL;

    if (is_valid(attr)) {
        *protocol = attr->__protocol;
        result = 0;
    }

    return result;
}

/**
 * @funcname pthread_mutexattr_setprotocol
 *
 * @description
 * Sets the protocol of the attributes of a mutex (POSIX.1-2024): whether the
 * mutexes have a priority ceiling.
 *
 * @params
 * @table
 * @row{attr, pthread_mutexattr_t *, [in,out] The attributes.}
 * @row{protocol, int, [in] @p{PTHREAD_PRIO_NONE} or @p{PTHREAD_PRIO_PROTECT}.}
 * @endtable
 *
 * @return 0; EINVAL if the attributes aren't initialized; ENOTSUP for another
 *         protocol, also for PTHREAD_PRIO_INHERIT.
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
 * - @hlrid{HLRQ_LIBC_MUTEXATTR_PTHREAD_MUTEXATTR_SETPROTOCOL_01}: If the
 *   attributes at @p attr are initialized and @p protocol is
 *   @p{PTHREAD_PRIO_NONE} or @p{PTHREAD_PRIO_PROTECT},
 *   @p pthread_mutexattr_setprotocol() shall make it the protocol of the
 *   attributes and return 0.
 *   @traced_from{SRQ_LIBC_PTHREAD_030}
 *   @traces_to{LLRQ_LIBC_MUTEXATTR_PTHREAD_MUTEXATTR_SETPROTOCOL_01}
 * - @hlrid{HLRQ_LIBC_MUTEXATTR_PTHREAD_MUTEXATTR_SETPROTOCOL_02}: If the
 *   attributes at @p attr are not initialized,
 *   @p pthread_mutexattr_setprotocol() shall return @p{EINVAL}.
 *   @traced_from{SRQ_LIBC_PTHREAD_030, SRQ_LIBC_PTHREAD_018}
 *   @traces_to{LLRQ_LIBC_MUTEXATTR_PTHREAD_MUTEXATTR_SETPROTOCOL_02}
 * - @hlrid{HLRQ_LIBC_MUTEXATTR_PTHREAD_MUTEXATTR_SETPROTOCOL_03}: If the
 *   attributes at @p attr are initialized and @p protocol is neither
 *   @p{PTHREAD_PRIO_NONE} nor @p{PTHREAD_PRIO_PROTECT},
 *   @p pthread_mutexattr_setprotocol() shall return @p{ENOTSUP} without
 *   changing the attributes.
 *   @traced_from{SRQ_LIBC_PTHREAD_030, SRQ_LIBC_PTHREAD_018}
 *   @traces_to{LLRQ_LIBC_MUTEXATTR_PTHREAD_MUTEXATTR_SETPROTOCOL_03}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_MUTEXATTR_PTHREAD_MUTEXATTR_SETPROTOCOL_01}: If
 *   @p is_valid() returns true for @p attr, and @p protocol is
 *   @p{PTHREAD_PRIO_NONE} or @p{PTHREAD_PRIO_PROTECT},
 *   @p pthread_mutexattr_setprotocol() shall set @p{__protocol} of @p attr to
 *   @p protocol and return 0.
 *   @traced_from{HLRQ_LIBC_MUTEXATTR_PTHREAD_MUTEXATTR_SETPROTOCOL_01}
 * - @llrid{LLRQ_LIBC_MUTEXATTR_PTHREAD_MUTEXATTR_SETPROTOCOL_02}: If
 *   @p is_valid() returns false for @p attr, @p pthread_mutexattr_setprotocol()
 *   shall return @p{EINVAL} and leave @p attr as it is.
 *   @traced_from{HLRQ_LIBC_MUTEXATTR_PTHREAD_MUTEXATTR_SETPROTOCOL_02}
 * - @llrid{LLRQ_LIBC_MUTEXATTR_PTHREAD_MUTEXATTR_SETPROTOCOL_03}: If
 *   @p is_valid() returns true for @p attr, and @p protocol is neither
 *   @p{PTHREAD_PRIO_NONE} nor @p{PTHREAD_PRIO_PROTECT},
 *   @p pthread_mutexattr_setprotocol() shall return @p{ENOTSUP} and leave
 *   @p attr as it is.
 *   @traced_from{HLRQ_LIBC_MUTEXATTR_PTHREAD_MUTEXATTR_SETPROTOCOL_03}
 *
 * @design
 * 1. Set @p result to @p 0.
 *    @llrref{LLRQ_LIBC_MUTEXATTR_PTHREAD_MUTEXATTR_SETPROTOCOL_01}
 * 2. If @p{is_valid(attr)} is false:
 *    @llrref{LLRQ_LIBC_MUTEXATTR_PTHREAD_MUTEXATTR_SETPROTOCOL_02}
 *    1. Set @p result to @p{EINVAL}.
 * 3. Otherwise, if @p protocol is not equal to @p{PTHREAD_PRIO_NONE} and
 *    @p protocol is not equal to @p{PTHREAD_PRIO_PROTECT}:
 *    @llrref{LLRQ_LIBC_MUTEXATTR_PTHREAD_MUTEXATTR_SETPROTOCOL_03}
 *    1. Set @p result to @p{ENOTSUP}.
 * 4. Otherwise: @llrref{LLRQ_LIBC_MUTEXATTR_PTHREAD_MUTEXATTR_SETPROTOCOL_01}
 *    1. Set @p{attr->__protocol} to @p protocol.
 * 5. Return @p result.
 *    @llrref{LLRQ_LIBC_MUTEXATTR_PTHREAD_MUTEXATTR_SETPROTOCOL_01},
 *    @llrref{LLRQ_LIBC_MUTEXATTR_PTHREAD_MUTEXATTR_SETPROTOCOL_02},
 *    @llrref{LLRQ_LIBC_MUTEXATTR_PTHREAD_MUTEXATTR_SETPROTOCOL_03}
 *
 * @calls
 * - is_valid()
 */
int pthread_mutexattr_setprotocol(pthread_mutexattr_t *attr, int protocol)
{
    int result = 0;

    if (!is_valid(attr)) {
        result = EINVAL;
    } else if ((protocol != PTHREAD_PRIO_NONE) &&
               (protocol != PTHREAD_PRIO_PROTECT)) {
        result = ENOTSUP;
    } else {
        attr->__protocol = protocol;
    }

    return result;
}

/**
 * @funcname pthread_mutexattr_getprioceiling
 *
 * @description
 * Gives the priority ceiling of the attributes of a mutex (POSIX.1-2024).
 *
 * @params
 * @table
 * @row{attr, const pthread_mutexattr_t *, [in] The attributes.}
 * @row{prioceiling, int *, [out] The priority ceiling, from 1 to 238.}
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
 * - @hlrid{HLRQ_LIBC_MUTEXATTR_PTHREAD_MUTEXATTR_GETPRIOCEILING_01}: If the
 *   attributes at @p attr are initialized,
 *   @p pthread_mutexattr_getprioceiling() shall store the priority ceiling at
 *   @p prioceiling and return 0.
 *   @traced_from{SRQ_LIBC_PTHREAD_031}
 *   @traces_to{LLRQ_LIBC_MUTEXATTR_PTHREAD_MUTEXATTR_GETPRIOCEILING_01}
 * - @hlrid{HLRQ_LIBC_MUTEXATTR_PTHREAD_MUTEXATTR_GETPRIOCEILING_02}: If the
 *   attributes at @p attr are not initialized,
 *   @p pthread_mutexattr_getprioceiling() shall return @p{EINVAL} without
 *   storing anything.
 *   @traced_from{SRQ_LIBC_PTHREAD_031, SRQ_LIBC_PTHREAD_018}
 *   @traces_to{LLRQ_LIBC_MUTEXATTR_PTHREAD_MUTEXATTR_GETPRIOCEILING_02}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_MUTEXATTR_PTHREAD_MUTEXATTR_GETPRIOCEILING_01}: If
 *   @p is_valid() returns true for @p attr,
 *   @p pthread_mutexattr_getprioceiling() shall store @p{__prioceiling} of
 *   @p attr at @p prioceiling and return 0.
 *   @traced_from{HLRQ_LIBC_MUTEXATTR_PTHREAD_MUTEXATTR_GETPRIOCEILING_01}
 * - @llrid{LLRQ_LIBC_MUTEXATTR_PTHREAD_MUTEXATTR_GETPRIOCEILING_02}: If
 *   @p is_valid() returns false for @p attr,
 *   @p pthread_mutexattr_getprioceiling() shall return @p{EINVAL} and store
 *   nothing.
 *   @traced_from{HLRQ_LIBC_MUTEXATTR_PTHREAD_MUTEXATTR_GETPRIOCEILING_02}
 *
 * @design
 * 1. Set @p result to @p{EINVAL}.
 *    @llrref{LLRQ_LIBC_MUTEXATTR_PTHREAD_MUTEXATTR_GETPRIOCEILING_02}
 * 2. If @p{is_valid(attr)} is true:
 *    @llrref{LLRQ_LIBC_MUTEXATTR_PTHREAD_MUTEXATTR_GETPRIOCEILING_01},
 *    @llrref{LLRQ_LIBC_MUTEXATTR_PTHREAD_MUTEXATTR_GETPRIOCEILING_02}
 *    1. Set @p{*prioceiling} to @p{attr->__prioceiling}.
 *       @llrref{LLRQ_LIBC_MUTEXATTR_PTHREAD_MUTEXATTR_GETPRIOCEILING_01}
 *    2. Set @p result to @p 0.
 *       @llrref{LLRQ_LIBC_MUTEXATTR_PTHREAD_MUTEXATTR_GETPRIOCEILING_01}
 * 3. Return @p result.
 *    @llrref{LLRQ_LIBC_MUTEXATTR_PTHREAD_MUTEXATTR_GETPRIOCEILING_01},
 *    @llrref{LLRQ_LIBC_MUTEXATTR_PTHREAD_MUTEXATTR_GETPRIOCEILING_02}
 *
 * @calls
 * - is_valid()
 */
int pthread_mutexattr_getprioceiling(const pthread_mutexattr_t *attr,
                                     int *prioceiling)
{
    int result = EINVAL;

    if (is_valid(attr)) {
        *prioceiling = attr->__prioceiling;
        result = 0;
    }

    return result;
}

/**
 * @funcname pthread_mutexattr_setprioceiling
 *
 * @description
 * Sets the priority ceiling of the attributes of a mutex (POSIX.1-2024). It
 * counts for the mutexes with the protocol PTHREAD_PRIO_PROTECT.
 *
 * @params
 * @table
 * @row{attr, pthread_mutexattr_t *, [in,out] The attributes.}
 * @row{prioceiling, int, [in] The priority ceiling, from 1 to 238.}
 * @endtable
 *
 * @return 0; EINVAL if the attributes aren't initialized, or for a wrong
 *         priority.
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
 * - @hlrid{HLRQ_LIBC_MUTEXATTR_PTHREAD_MUTEXATTR_SETPRIOCEILING_01}: If the
 *   attributes at @p attr are initialized and @p prioceiling is from 1 to 238,
 *   @p pthread_mutexattr_setprioceiling() shall make it the priority ceiling of
 *   the attributes and return 0.
 *   @traced_from{SRQ_LIBC_PTHREAD_031}
 *   @traces_to{LLRQ_LIBC_MUTEXATTR_PTHREAD_MUTEXATTR_SETPRIOCEILING_01}
 * - @hlrid{HLRQ_LIBC_MUTEXATTR_PTHREAD_MUTEXATTR_SETPRIOCEILING_02}: If the
 *   attributes at @p attr are not initialized,
 *   @p pthread_mutexattr_setprioceiling() shall return @p{EINVAL}.
 *   @traced_from{SRQ_LIBC_PTHREAD_031, SRQ_LIBC_PTHREAD_018}
 *   @traces_to{LLRQ_LIBC_MUTEXATTR_PTHREAD_MUTEXATTR_SETPRIOCEILING_02}
 * - @hlrid{HLRQ_LIBC_MUTEXATTR_PTHREAD_MUTEXATTR_SETPRIOCEILING_03}: If the
 *   attributes at @p attr are initialized and @p prioceiling is outside 1 to
 *   238, @p pthread_mutexattr_setprioceiling() shall return @p{EINVAL} without
 *   changing the attributes.
 *   @traced_from{SRQ_LIBC_PTHREAD_031, SRQ_LIBC_PTHREAD_018}
 *   @traces_to{LLRQ_LIBC_MUTEXATTR_PTHREAD_MUTEXATTR_SETPRIOCEILING_03}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_MUTEXATTR_PTHREAD_MUTEXATTR_SETPRIOCEILING_01}: If
 *   @p is_valid() returns true for @p attr and @p{__libc_is_priority()} true
 *   for @p prioceiling, @p pthread_mutexattr_setprioceiling() shall set
 *   @p{__prioceiling} of @p attr to @p prioceiling and return 0.
 *   @traced_from{HLRQ_LIBC_MUTEXATTR_PTHREAD_MUTEXATTR_SETPRIOCEILING_01}
 * - @llrid{LLRQ_LIBC_MUTEXATTR_PTHREAD_MUTEXATTR_SETPRIOCEILING_02}: If
 *   @p is_valid() returns false for @p attr,
 *   @p pthread_mutexattr_setprioceiling() shall return @p{EINVAL} and leave
 *   @p attr as it is.
 *   @traced_from{HLRQ_LIBC_MUTEXATTR_PTHREAD_MUTEXATTR_SETPRIOCEILING_02}
 * - @llrid{LLRQ_LIBC_MUTEXATTR_PTHREAD_MUTEXATTR_SETPRIOCEILING_03}: If
 *   @p is_valid() returns true for @p attr and @p{__libc_is_priority()} false
 *   for @p prioceiling, @p pthread_mutexattr_setprioceiling() shall return
 *   @p{EINVAL} and leave @p attr as it is.
 *   @traced_from{HLRQ_LIBC_MUTEXATTR_PTHREAD_MUTEXATTR_SETPRIOCEILING_03}
 *
 * @design
 * 1. Set @p result to @p{EINVAL}.
 *    @llrref{LLRQ_LIBC_MUTEXATTR_PTHREAD_MUTEXATTR_SETPRIOCEILING_02},
 *    @llrref{LLRQ_LIBC_MUTEXATTR_PTHREAD_MUTEXATTR_SETPRIOCEILING_03}
 * 2. If @p{is_valid(attr)} is true and @p{__libc_is_priority(prioceiling)} is
 *    true: @llrref{LLRQ_LIBC_MUTEXATTR_PTHREAD_MUTEXATTR_SETPRIOCEILING_01},
 *    @llrref{LLRQ_LIBC_MUTEXATTR_PTHREAD_MUTEXATTR_SETPRIOCEILING_02},
 *    @llrref{LLRQ_LIBC_MUTEXATTR_PTHREAD_MUTEXATTR_SETPRIOCEILING_03}
 *    1. Set @p{attr->__prioceiling} to @p prioceiling.
 *       @llrref{LLRQ_LIBC_MUTEXATTR_PTHREAD_MUTEXATTR_SETPRIOCEILING_01}
 *    2. Set @p result to @p 0.
 *       @llrref{LLRQ_LIBC_MUTEXATTR_PTHREAD_MUTEXATTR_SETPRIOCEILING_01}
 * 3. Return @p result.
 *    @llrref{LLRQ_LIBC_MUTEXATTR_PTHREAD_MUTEXATTR_SETPRIOCEILING_01},
 *    @llrref{LLRQ_LIBC_MUTEXATTR_PTHREAD_MUTEXATTR_SETPRIOCEILING_02},
 *    @llrref{LLRQ_LIBC_MUTEXATTR_PTHREAD_MUTEXATTR_SETPRIOCEILING_03}
 *
 * @calls
 * - is_valid()
 * - `__libc_is_priority()`
 */
int pthread_mutexattr_setprioceiling(pthread_mutexattr_t *attr,
                                     int prioceiling)
{
    int result = EINVAL;

    if (is_valid(attr) && __libc_is_priority(prioceiling)) {
        attr->__prioceiling = prioceiling;
        result = 0;
    }

    return result;
}
