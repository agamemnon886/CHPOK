/*
 * Copyright (C) 2026-2027 Kirill Brazhnikov <agamemnon886@gmail.com>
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
 * Modified by Kirill Brazhnikov, 2026-12-31: the policy SCHED_RR is supported.
 *
 * Modified by Kirill Brazhnikov, 2027-01-01: pthread_attr_getstacksize() and
 * pthread_attr_setstacksize().
 */

/*
	The attributes of the threads that pthread_create() makes: the functions
	pthread_attr_...() of libc. They only read and write an object of the
	application.
*/

/**
 * @file
 * pthread_attr_init(), pthread_attr_destroy() and the functions of libc that
 * read and set one attribute of a thread.
 */

#include <errno.h>
#include <limits.h>
#include <pthread.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include "pthread_internal.h"

/**
 * @funcname is_valid
 *
 * @description
 * Tells whether an object has the attributes of a thread: pthread_attr_init()
 * has filled it, and pthread_attr_destroy() hasn't ended its use.
 *
 * @params
 * @table
 * @row{attr, const pthread_attr_t *, [in] The attributes.}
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
 * - @hlrid{HLRQ_LIBC_PTHREAD_ATTR_IS_VALID_01}: If the attributes at @p attr
 *   are initialized and not destroyed, @p is_valid() shall return @p{true}.
 *   @traced_from{SRQ_LIBC_PTHREAD_018}
 *   @traces_to{LLRQ_LIBC_PTHREAD_ATTR_IS_VALID_01}
 * - @hlrid{HLRQ_LIBC_PTHREAD_ATTR_IS_VALID_02}: If the attributes at @p attr
 *   are not initialized or are destroyed, @p is_valid() shall return @p{false}.
 *   @traced_from{SRQ_LIBC_PTHREAD_018}
 *   @traces_to{LLRQ_LIBC_PTHREAD_ATTR_IS_VALID_01}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_PTHREAD_ATTR_IS_VALID_01}: @p is_valid() shall return true
 *   if @p{__state} of @p attr is @p{PTHREAD_ATTR_VALID}, and false if it is
 *   not.
 *   @traced_from{HLRQ_LIBC_PTHREAD_ATTR_IS_VALID_01,
 *     HLRQ_LIBC_PTHREAD_ATTR_IS_VALID_02}
 *
 * @design
 * 1. Return @p{attr->__state == PTHREAD_ATTR_VALID}.
 *    @llrref{LLRQ_LIBC_PTHREAD_ATTR_IS_VALID_01}
 *
 * @calls
 * None.
 */
static bool is_valid(const pthread_attr_t *attr)
{
    return attr->__state == PTHREAD_ATTR_VALID;
}

/**
 * @funcname pthread_attr_init
 *
 * @description
 * Fills in the attributes of a thread with their default values (POSIX.1-2024):
 * the priority and the policy of the creating thread, or SCHED_FIFO and the
 * priority of main() if they are to be taken from the attributes, and a stack
 * of 8 KiB from the memory for the stacks of the partition.
 *
 * @params
 * @table
 * @row{attr, pthread_attr_t *, [out] The attributes.}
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
 * - @hlrid{HLRQ_LIBC_PTHREAD_ATTR_PTHREAD_ATTR_INIT_01}: @p pthread_attr_init()
 *   shall store at @p attr the default attributes of a thread and return 0:
 *   @p{PTHREAD_INHERIT_SCHED}, the policy @p{SCHED_FIFO}, the priority 119, the
 *   scope @p{PTHREAD_SCOPE_PROCESS}, and a stack of 8192 bytes without an
 *   address, which the partition takes from the memory for its stacks.
 *   @traced_from{SRQ_LIBC_PTHREAD_011}
 *   @traces_to{LLRQ_LIBC_PTHREAD_ATTR_PTHREAD_ATTR_INIT_01}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_PTHREAD_ATTR_PTHREAD_ATTR_INIT_01}: @p pthread_attr_init()
 *   shall set, in @p attr, @p{__state} to @p{PTHREAD_ATTR_VALID},
 *   @p{__inheritsched} to @p{PTHREAD_INHERIT_SCHED}, @p{__policy} to
 *   @p{SCHED_FIFO}, @p{__priority} to @p{PTHREAD_PRIORITY_MAIN}, @p{__scope} to
 *   @p{PTHREAD_SCOPE_PROCESS}, @p{__stackaddr} to NULL and @p{__stacksize} to
 *   @p{PTHREAD_STACK_DEFAULT}, and return 0.
 *   @traced_from{HLRQ_LIBC_PTHREAD_ATTR_PTHREAD_ATTR_INIT_01}
 *
 * @design
 * 1. Set @p{attr->__state} to @p{PTHREAD_ATTR_VALID}.
 *    @llrref{LLRQ_LIBC_PTHREAD_ATTR_PTHREAD_ATTR_INIT_01}
 * 2. Set @p{attr->__inheritsched} to @p{PTHREAD_INHERIT_SCHED}.
 *    @llrref{LLRQ_LIBC_PTHREAD_ATTR_PTHREAD_ATTR_INIT_01}
 * 3. Set @p{attr->__policy} to @p{SCHED_FIFO}.
 *    @llrref{LLRQ_LIBC_PTHREAD_ATTR_PTHREAD_ATTR_INIT_01}
 * 4. Set @p{attr->__priority} to @p{PTHREAD_PRIORITY_MAIN}.
 *    @llrref{LLRQ_LIBC_PTHREAD_ATTR_PTHREAD_ATTR_INIT_01}
 * 5. Set @p{attr->__scope} to @p{PTHREAD_SCOPE_PROCESS}.
 *    @llrref{LLRQ_LIBC_PTHREAD_ATTR_PTHREAD_ATTR_INIT_01}
 * 6. Set @p{attr->__stackaddr} to @p NULL.
 *    @llrref{LLRQ_LIBC_PTHREAD_ATTR_PTHREAD_ATTR_INIT_01}
 * 7. Set @p{attr->__stacksize} to @p{PTHREAD_STACK_DEFAULT}.
 *    @llrref{LLRQ_LIBC_PTHREAD_ATTR_PTHREAD_ATTR_INIT_01}
 * 8. Return @p 0. @llrref{LLRQ_LIBC_PTHREAD_ATTR_PTHREAD_ATTR_INIT_01}
 *
 * @calls
 * None.
 */
int pthread_attr_init(pthread_attr_t *attr)
{
    attr->__state = PTHREAD_ATTR_VALID;
    attr->__inheritsched = PTHREAD_INHERIT_SCHED;
    attr->__policy = SCHED_FIFO;
    attr->__priority = PTHREAD_PRIORITY_MAIN;
    attr->__scope = PTHREAD_SCOPE_PROCESS;
    attr->__stackaddr = NULL;
    attr->__stacksize = PTHREAD_STACK_DEFAULT;

    return 0;
}

/**
 * @funcname pthread_attr_destroy
 *
 * @description
 * Ends the use of the attributes of a thread (POSIX.1-2024). The threads that
 * were created with them aren't affected. pthread_attr_init() can fill in the
 * object again.
 *
 * @params
 * @table
 * @row{attr, pthread_attr_t *, [in,out] The attributes.}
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
 * - @hlrid{HLRQ_LIBC_PTHREAD_ATTR_PTHREAD_ATTR_DESTROY_01}: If the attributes
 *   at @p attr are initialized, @p pthread_attr_destroy() shall make them
 *   attributes that are not initialized and return 0.
 *   @traced_from{SRQ_LIBC_PTHREAD_012}
 *   @traces_to{LLRQ_LIBC_PTHREAD_ATTR_PTHREAD_ATTR_DESTROY_01}
 * - @hlrid{HLRQ_LIBC_PTHREAD_ATTR_PTHREAD_ATTR_DESTROY_02}: If the attributes
 *   at @p attr are not initialized, @p pthread_attr_destroy() shall return
 *   @p{EINVAL}.
 *   @traced_from{SRQ_LIBC_PTHREAD_012, SRQ_LIBC_PTHREAD_018}
 *   @traces_to{LLRQ_LIBC_PTHREAD_ATTR_PTHREAD_ATTR_DESTROY_02}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_PTHREAD_ATTR_PTHREAD_ATTR_DESTROY_01}: If @p is_valid()
 *   returns true for @p attr, @p pthread_attr_destroy() shall set @p{__state}
 *   of @p attr to 0 and return 0.
 *   @traced_from{HLRQ_LIBC_PTHREAD_ATTR_PTHREAD_ATTR_DESTROY_01}
 * - @llrid{LLRQ_LIBC_PTHREAD_ATTR_PTHREAD_ATTR_DESTROY_02}: If @p is_valid()
 *   returns false for @p attr, @p pthread_attr_destroy() shall return
 *   @p{EINVAL} and leave @p attr as it is.
 *   @traced_from{HLRQ_LIBC_PTHREAD_ATTR_PTHREAD_ATTR_DESTROY_02}
 *
 * @design
 * 1. Set @p result to @p{EINVAL}.
 *    @llrref{LLRQ_LIBC_PTHREAD_ATTR_PTHREAD_ATTR_DESTROY_02}
 * 2. If @p{is_valid(attr)} is true:
 *    @llrref{LLRQ_LIBC_PTHREAD_ATTR_PTHREAD_ATTR_DESTROY_01},
 *    @llrref{LLRQ_LIBC_PTHREAD_ATTR_PTHREAD_ATTR_DESTROY_02}
 *    1. Set @p{attr->__state} to @p{0U}.
 *       @llrref{LLRQ_LIBC_PTHREAD_ATTR_PTHREAD_ATTR_DESTROY_01}
 *    2. Set @p result to @p 0.
 *       @llrref{LLRQ_LIBC_PTHREAD_ATTR_PTHREAD_ATTR_DESTROY_01}
 * 3. Return @p result. @llrref{LLRQ_LIBC_PTHREAD_ATTR_PTHREAD_ATTR_DESTROY_01},
 *    @llrref{LLRQ_LIBC_PTHREAD_ATTR_PTHREAD_ATTR_DESTROY_02}
 *
 * @calls
 * - is_valid()
 */
int pthread_attr_destroy(pthread_attr_t *attr)
{
    int result = EINVAL;

    if (is_valid(attr)) {
        attr->__state = 0U;
        result = 0;
    }

    return result;
}

/**
 * @funcname pthread_attr_getinheritsched
 *
 * @description
 * Gives the attribute inheritsched of the attributes of a thread
 * (POSIX.1-2024).
 *
 * @params
 * @table
 * @row{attr, const pthread_attr_t *, [in] The attributes.}
 * @row{inheritsched, int *, [out] @p{PTHREAD_INHERIT_SCHED} or
 *   @p{PTHREAD_EXPLICIT_SCHED}.}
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
 * - @hlrid{HLRQ_LIBC_PTHREAD_ATTR_PTHREAD_ATTR_GETINHERITSCHED_01}: If the
 *   attributes at @p attr are initialized, @p pthread_attr_getinheritsched()
 *   shall store at @p inheritsched whether a new thread inherits the priority
 *   and the policy of the creating thread (@p{PTHREAD_INHERIT_SCHED}) or has
 *   those of the attributes (@p{PTHREAD_EXPLICIT_SCHED}) and return 0.
 *   @traced_from{SRQ_LIBC_PTHREAD_013}
 *   @traces_to{LLRQ_LIBC_PTHREAD_ATTR_PTHREAD_ATTR_GETINHERITSCHED_01}
 * - @hlrid{HLRQ_LIBC_PTHREAD_ATTR_PTHREAD_ATTR_GETINHERITSCHED_02}: If the
 *   attributes at @p attr are not initialized,
 *   @p pthread_attr_getinheritsched() shall return @p{EINVAL}.
 *   @traced_from{SRQ_LIBC_PTHREAD_013, SRQ_LIBC_PTHREAD_018}
 *   @traces_to{LLRQ_LIBC_PTHREAD_ATTR_PTHREAD_ATTR_GETINHERITSCHED_02}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_PTHREAD_ATTR_PTHREAD_ATTR_GETINHERITSCHED_01}: If
 *   @p is_valid() returns true for @p attr, @p pthread_attr_getinheritsched()
 *   shall store @p{__inheritsched} of @p attr at @p inheritsched and return 0.
 *   @traced_from{HLRQ_LIBC_PTHREAD_ATTR_PTHREAD_ATTR_GETINHERITSCHED_01}
 * - @llrid{LLRQ_LIBC_PTHREAD_ATTR_PTHREAD_ATTR_GETINHERITSCHED_02}: If
 *   @p is_valid() returns false for @p attr, @p pthread_attr_getinheritsched()
 *   shall return @p{EINVAL} and store nothing.
 *   @traced_from{HLRQ_LIBC_PTHREAD_ATTR_PTHREAD_ATTR_GETINHERITSCHED_02}
 *
 * @design
 * 1. Set @p result to @p{EINVAL}.
 *    @llrref{LLRQ_LIBC_PTHREAD_ATTR_PTHREAD_ATTR_GETINHERITSCHED_02}
 * 2. If @p{is_valid(attr)} is true:
 *    @llrref{LLRQ_LIBC_PTHREAD_ATTR_PTHREAD_ATTR_GETINHERITSCHED_01},
 *    @llrref{LLRQ_LIBC_PTHREAD_ATTR_PTHREAD_ATTR_GETINHERITSCHED_02}
 *    1. Set @p{*inheritsched} to @p{attr->__inheritsched}.
 *       @llrref{LLRQ_LIBC_PTHREAD_ATTR_PTHREAD_ATTR_GETINHERITSCHED_01}
 *    2. Set @p result to @p 0.
 *       @llrref{LLRQ_LIBC_PTHREAD_ATTR_PTHREAD_ATTR_GETINHERITSCHED_01}
 * 3. Return @p result.
 *    @llrref{LLRQ_LIBC_PTHREAD_ATTR_PTHREAD_ATTR_GETINHERITSCHED_01},
 *    @llrref{LLRQ_LIBC_PTHREAD_ATTR_PTHREAD_ATTR_GETINHERITSCHED_02}
 *
 * @calls
 * - is_valid()
 */
int pthread_attr_getinheritsched(const pthread_attr_t *attr,
                                 int *inheritsched)
{
    int result = EINVAL;

    if (is_valid(attr)) {
        *inheritsched = attr->__inheritsched;
        result = 0;
    }

    return result;
}

/**
 * @funcname pthread_attr_setinheritsched
 *
 * @description
 * Sets the attribute inheritsched of the attributes of a thread (POSIX.1-2024).
 *
 * @params
 * @table
 * @row{attr, pthread_attr_t *, [in,out] The attributes.}
 * @row{inheritsched, int, [in] @p{PTHREAD_INHERIT_SCHED}: a new thread has the
 *   priority and the policy of the creating thread; @p{PTHREAD_EXPLICIT_SCHED}:
 *   it has those of the attributes.}
 * @endtable
 *
 * @return 0; EINVAL if the attributes aren't initialized; ENOTSUP if the
 *         library doesn't support the value.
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
 * - @hlrid{HLRQ_LIBC_PTHREAD_ATTR_PTHREAD_ATTR_SETINHERITSCHED_01}: If the
 *   attributes at @p attr are initialized and @p inheritsched is
 *   @p{PTHREAD_INHERIT_SCHED} or @p{PTHREAD_EXPLICIT_SCHED},
 *   @p pthread_attr_setinheritsched() shall make it the attribute inheritsched
 *   and return 0.
 *   @traced_from{SRQ_LIBC_PTHREAD_013}
 *   @traces_to{LLRQ_LIBC_PTHREAD_ATTR_PTHREAD_ATTR_SETINHERITSCHED_03}
 * - @hlrid{HLRQ_LIBC_PTHREAD_ATTR_PTHREAD_ATTR_SETINHERITSCHED_02}: If the
 *   attributes at @p attr are not initialized,
 *   @p pthread_attr_setinheritsched() shall return @p{EINVAL}.
 *   @traced_from{SRQ_LIBC_PTHREAD_013, SRQ_LIBC_PTHREAD_018}
 *   @traces_to{LLRQ_LIBC_PTHREAD_ATTR_PTHREAD_ATTR_SETINHERITSCHED_01}
 * - @hlrid{HLRQ_LIBC_PTHREAD_ATTR_PTHREAD_ATTR_SETINHERITSCHED_03}: If the
 *   attributes at @p attr are initialized and @p inheritsched is neither
 *   @p{PTHREAD_INHERIT_SCHED} nor @p{PTHREAD_EXPLICIT_SCHED},
 *   @p pthread_attr_setinheritsched() shall return @p{ENOTSUP} and leave them
 *   as they are.
 *   @traced_from{SRQ_LIBC_PTHREAD_013, SRQ_LIBC_PTHREAD_018}
 *   @traces_to{LLRQ_LIBC_PTHREAD_ATTR_PTHREAD_ATTR_SETINHERITSCHED_02}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_PTHREAD_ATTR_PTHREAD_ATTR_SETINHERITSCHED_01}: If
 *   @p is_valid() returns false for @p attr, @p pthread_attr_setinheritsched()
 *   shall return @p{EINVAL} and leave @p attr as it is.
 *   @traced_from{HLRQ_LIBC_PTHREAD_ATTR_PTHREAD_ATTR_SETINHERITSCHED_02}
 * - @llrid{LLRQ_LIBC_PTHREAD_ATTR_PTHREAD_ATTR_SETINHERITSCHED_02}: If
 *   @p is_valid() returns true for @p attr and @p inheritsched is neither
 *   @p{PTHREAD_INHERIT_SCHED} nor @p{PTHREAD_EXPLICIT_SCHED},
 *   @p pthread_attr_setinheritsched() shall return @p{ENOTSUP} and leave
 *   @p attr as it is.
 *   @traced_from{HLRQ_LIBC_PTHREAD_ATTR_PTHREAD_ATTR_SETINHERITSCHED_03}
 * - @llrid{LLRQ_LIBC_PTHREAD_ATTR_PTHREAD_ATTR_SETINHERITSCHED_03}: If
 *   @p is_valid() returns true for @p attr and @p inheritsched is
 *   @p{PTHREAD_INHERIT_SCHED} or @p{PTHREAD_EXPLICIT_SCHED},
 *   @p pthread_attr_setinheritsched() shall set @p{__inheritsched} of @p attr
 *   to @p inheritsched and return 0.
 *   @traced_from{HLRQ_LIBC_PTHREAD_ATTR_PTHREAD_ATTR_SETINHERITSCHED_01}
 *
 * @design
 * 1. Set @p result to @p 0.
 *    @llrref{LLRQ_LIBC_PTHREAD_ATTR_PTHREAD_ATTR_SETINHERITSCHED_03}
 * 2. If @p{is_valid(attr)} is false:
 *    @llrref{LLRQ_LIBC_PTHREAD_ATTR_PTHREAD_ATTR_SETINHERITSCHED_01}
 *    1. Set @p result to @p{EINVAL}.
 * 3. Otherwise, if @p inheritsched is not equal to @p{PTHREAD_INHERIT_SCHED}
 *    and @p inheritsched is not equal to @p{PTHREAD_EXPLICIT_SCHED}:
 *    @llrref{LLRQ_LIBC_PTHREAD_ATTR_PTHREAD_ATTR_SETINHERITSCHED_02}
 *    1. Set @p result to @p{ENOTSUP}.
 * 4. Otherwise: @llrref{LLRQ_LIBC_PTHREAD_ATTR_PTHREAD_ATTR_SETINHERITSCHED_03}
 *    1. Set @p{attr->__inheritsched} to @p inheritsched.
 * 5. Return @p result.
 *    @llrref{LLRQ_LIBC_PTHREAD_ATTR_PTHREAD_ATTR_SETINHERITSCHED_01},
 *    @llrref{LLRQ_LIBC_PTHREAD_ATTR_PTHREAD_ATTR_SETINHERITSCHED_02},
 *    @llrref{LLRQ_LIBC_PTHREAD_ATTR_PTHREAD_ATTR_SETINHERITSCHED_03}
 *
 * @calls
 * - is_valid()
 */
int pthread_attr_setinheritsched(pthread_attr_t *attr, int inheritsched)
{
    int result = 0;

    if (!is_valid(attr)) {
        result = EINVAL;
    } else if ((inheritsched != PTHREAD_INHERIT_SCHED) &&
               (inheritsched != PTHREAD_EXPLICIT_SCHED)) {
        result = ENOTSUP;
    } else {
        attr->__inheritsched = inheritsched;
    }

    return result;
}

/**
 * @funcname pthread_attr_getschedparam
 *
 * @description
 * Gives the scheduling parameters of the attributes of a thread (POSIX.1-2024).
 *
 * @params
 * @table
 * @row{attr, const pthread_attr_t *, [in] The attributes.}
 * @row{param, struct sched_param *, [out] The parameters: the priority.}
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
 * - @hlrid{HLRQ_LIBC_PTHREAD_ATTR_PTHREAD_ATTR_GETSCHEDPARAM_01}: If the
 *   attributes at @p attr are initialized, @p pthread_attr_getschedparam()
 *   shall store the priority of the attributes in @p sched_priority of @p param
 *   and return 0.
 *   @traced_from{SRQ_LIBC_PTHREAD_014}
 *   @traces_to{LLRQ_LIBC_PTHREAD_ATTR_PTHREAD_ATTR_GETSCHEDPARAM_01}
 * - @hlrid{HLRQ_LIBC_PTHREAD_ATTR_PTHREAD_ATTR_GETSCHEDPARAM_02}: If the
 *   attributes at @p attr are not initialized, @p pthread_attr_getschedparam()
 *   shall return @p{EINVAL}.
 *   @traced_from{SRQ_LIBC_PTHREAD_014, SRQ_LIBC_PTHREAD_018}
 *   @traces_to{LLRQ_LIBC_PTHREAD_ATTR_PTHREAD_ATTR_GETSCHEDPARAM_02}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_PTHREAD_ATTR_PTHREAD_ATTR_GETSCHEDPARAM_01}: If
 *   @p is_valid() returns true for @p attr, @p pthread_attr_getschedparam()
 *   shall store @p{__priority} of @p attr in @p sched_priority of @p param and
 *   return 0.
 *   @traced_from{HLRQ_LIBC_PTHREAD_ATTR_PTHREAD_ATTR_GETSCHEDPARAM_01}
 * - @llrid{LLRQ_LIBC_PTHREAD_ATTR_PTHREAD_ATTR_GETSCHEDPARAM_02}: If
 *   @p is_valid() returns false for @p attr, @p pthread_attr_getschedparam()
 *   shall return @p{EINVAL} and store nothing.
 *   @traced_from{HLRQ_LIBC_PTHREAD_ATTR_PTHREAD_ATTR_GETSCHEDPARAM_02}
 *
 * @design
 * 1. Set @p result to @p{EINVAL}.
 *    @llrref{LLRQ_LIBC_PTHREAD_ATTR_PTHREAD_ATTR_GETSCHEDPARAM_02}
 * 2. If @p{is_valid(attr)} is true:
 *    @llrref{LLRQ_LIBC_PTHREAD_ATTR_PTHREAD_ATTR_GETSCHEDPARAM_01},
 *    @llrref{LLRQ_LIBC_PTHREAD_ATTR_PTHREAD_ATTR_GETSCHEDPARAM_02}
 *    1. Set @p{param->sched_priority} to @p{attr->__priority}.
 *       @llrref{LLRQ_LIBC_PTHREAD_ATTR_PTHREAD_ATTR_GETSCHEDPARAM_01}
 *    2. Set @p result to @p 0.
 *       @llrref{LLRQ_LIBC_PTHREAD_ATTR_PTHREAD_ATTR_GETSCHEDPARAM_01}
 * 3. Return @p result.
 *    @llrref{LLRQ_LIBC_PTHREAD_ATTR_PTHREAD_ATTR_GETSCHEDPARAM_01},
 *    @llrref{LLRQ_LIBC_PTHREAD_ATTR_PTHREAD_ATTR_GETSCHEDPARAM_02}
 *
 * @calls
 * - is_valid()
 */
int pthread_attr_getschedparam(const pthread_attr_t *attr,
                               struct sched_param *param)
{
    int result = EINVAL;

    if (is_valid(attr)) {
        param->sched_priority = attr->__priority;
        result = 0;
    }

    return result;
}

/**
 * @funcname pthread_attr_setschedparam
 *
 * @description
 * Sets the scheduling parameters of the attributes of a thread (POSIX.1-2024).
 *
 * @params
 * @table
 * @row{attr, pthread_attr_t *, [in,out] The attributes.}
 * @row{param, const struct sched_param *, [in] The parameters: the priority,
 *   from 1 to 238.}
 * @endtable
 *
 * @return 0; EINVAL if the attributes aren't initialized; ENOTSUP if the
 *         library doesn't support the priority.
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
 * - @hlrid{HLRQ_LIBC_PTHREAD_ATTR_PTHREAD_ATTR_SETSCHEDPARAM_01}: If the
 *   attributes at @p attr are initialized and @p sched_priority of @p param is
 *   from 1 to 238, @p pthread_attr_setschedparam() shall make it the priority
 *   of the attributes and return 0.
 *   @traced_from{SRQ_LIBC_PTHREAD_014}
 *   @traces_to{LLRQ_LIBC_PTHREAD_ATTR_PTHREAD_ATTR_SETSCHEDPARAM_03}
 * - @hlrid{HLRQ_LIBC_PTHREAD_ATTR_PTHREAD_ATTR_SETSCHEDPARAM_02}: If the
 *   attributes at @p attr are not initialized, @p pthread_attr_setschedparam()
 *   shall return @p{EINVAL}.
 *   @traced_from{SRQ_LIBC_PTHREAD_014, SRQ_LIBC_PTHREAD_018}
 *   @traces_to{LLRQ_LIBC_PTHREAD_ATTR_PTHREAD_ATTR_SETSCHEDPARAM_01}
 * - @hlrid{HLRQ_LIBC_PTHREAD_ATTR_PTHREAD_ATTR_SETSCHEDPARAM_03}: If the
 *   attributes at @p attr are initialized and @p sched_priority of @p param is
 *   less than 1 or greater than 238, @p pthread_attr_setschedparam() shall
 *   return @p{ENOTSUP} and leave them as they are.
 *   @traced_from{SRQ_LIBC_PTHREAD_014, SRQ_LIBC_PTHREAD_018}
 *   @traces_to{LLRQ_LIBC_PTHREAD_ATTR_PTHREAD_ATTR_SETSCHEDPARAM_02}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_PTHREAD_ATTR_PTHREAD_ATTR_SETSCHEDPARAM_01}: If
 *   @p is_valid() returns false for @p attr, @p pthread_attr_setschedparam()
 *   shall return @p{EINVAL} and leave @p attr as it is.
 *   @traced_from{HLRQ_LIBC_PTHREAD_ATTR_PTHREAD_ATTR_SETSCHEDPARAM_02}
 * - @llrid{LLRQ_LIBC_PTHREAD_ATTR_PTHREAD_ATTR_SETSCHEDPARAM_02}: If
 *   @p is_valid() returns true for @p attr and @p sched_priority of @p param is
 *   less than @p{PTHREAD_PRIORITY_MIN} or greater than
 *   @p{PTHREAD_PRIORITY_MAX}, @p pthread_attr_setschedparam() shall return
 *   @p{ENOTSUP} and leave @p attr as it is.
 *   @traced_from{HLRQ_LIBC_PTHREAD_ATTR_PTHREAD_ATTR_SETSCHEDPARAM_03}
 * - @llrid{LLRQ_LIBC_PTHREAD_ATTR_PTHREAD_ATTR_SETSCHEDPARAM_03}: If
 *   @p is_valid() returns true for @p attr and @p sched_priority of @p param is
 *   from @p{PTHREAD_PRIORITY_MIN} to @p{PTHREAD_PRIORITY_MAX},
 *   @p pthread_attr_setschedparam() shall set @p{__priority} of @p attr to it
 *   and return 0.
 *   @traced_from{HLRQ_LIBC_PTHREAD_ATTR_PTHREAD_ATTR_SETSCHEDPARAM_01}
 *
 * @design
 * 1. Set @p result to @p 0.
 *    @llrref{LLRQ_LIBC_PTHREAD_ATTR_PTHREAD_ATTR_SETSCHEDPARAM_03}
 * 2. If @p{is_valid(attr)} is false:
 *    @llrref{LLRQ_LIBC_PTHREAD_ATTR_PTHREAD_ATTR_SETSCHEDPARAM_01}
 *    1. Set @p result to @p{EINVAL}.
 * 3. Otherwise, if @p{param->sched_priority} is less than
 *    @p{PTHREAD_PRIORITY_MIN} or @p{param->sched_priority} is greater than
 *    @p{PTHREAD_PRIORITY_MAX}:
 *    @llrref{LLRQ_LIBC_PTHREAD_ATTR_PTHREAD_ATTR_SETSCHEDPARAM_02}
 *    1. Set @p result to @p{ENOTSUP}.
 * 4. Otherwise: @llrref{LLRQ_LIBC_PTHREAD_ATTR_PTHREAD_ATTR_SETSCHEDPARAM_03}
 *    1. Set @p{attr->__priority} to @p{param->sched_priority}.
 * 5. Return @p result.
 *    @llrref{LLRQ_LIBC_PTHREAD_ATTR_PTHREAD_ATTR_SETSCHEDPARAM_01},
 *    @llrref{LLRQ_LIBC_PTHREAD_ATTR_PTHREAD_ATTR_SETSCHEDPARAM_02},
 *    @llrref{LLRQ_LIBC_PTHREAD_ATTR_PTHREAD_ATTR_SETSCHEDPARAM_03}
 *
 * @calls
 * - is_valid()
 */
int pthread_attr_setschedparam(pthread_attr_t *attr,
                               const struct sched_param *param)
{
    int result = 0;

    if (!is_valid(attr)) {
        result = EINVAL;
    } else if ((param->sched_priority < PTHREAD_PRIORITY_MIN) ||
               (param->sched_priority > PTHREAD_PRIORITY_MAX)) {
        result = ENOTSUP;
    } else {
        attr->__priority = param->sched_priority;
    }

    return result;
}

/**
 * @funcname pthread_attr_getschedpolicy
 *
 * @description
 * Gives the scheduling policy of the attributes of a thread (POSIX.1-2024).
 *
 * @params
 * @table
 * @row{attr, const pthread_attr_t *, [in] The attributes.}
 * @row{policy, int *, [out] The policy: @p{SCHED_FIFO}, @p{SCHED_RR} or
 *   @p{SCHED_OTHER}.}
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
 * - @hlrid{HLRQ_LIBC_PTHREAD_ATTR_PTHREAD_ATTR_GETSCHEDPOLICY_01}: If the
 *   attributes at @p attr are initialized, @p pthread_attr_getschedpolicy()
 *   shall store the scheduling policy of the attributes at @p policy and return
 *   0.
 *   @traced_from{SRQ_LIBC_PTHREAD_015}
 *   @traces_to{LLRQ_LIBC_PTHREAD_ATTR_PTHREAD_ATTR_GETSCHEDPOLICY_01}
 * - @hlrid{HLRQ_LIBC_PTHREAD_ATTR_PTHREAD_ATTR_GETSCHEDPOLICY_02}: If the
 *   attributes at @p attr are not initialized, @p pthread_attr_getschedpolicy()
 *   shall return @p{EINVAL}.
 *   @traced_from{SRQ_LIBC_PTHREAD_015, SRQ_LIBC_PTHREAD_018}
 *   @traces_to{LLRQ_LIBC_PTHREAD_ATTR_PTHREAD_ATTR_GETSCHEDPOLICY_02}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_PTHREAD_ATTR_PTHREAD_ATTR_GETSCHEDPOLICY_01}: If
 *   @p is_valid() returns true for @p attr, @p pthread_attr_getschedpolicy()
 *   shall store @p{__policy} of @p attr at @p policy and return 0.
 *   @traced_from{HLRQ_LIBC_PTHREAD_ATTR_PTHREAD_ATTR_GETSCHEDPOLICY_01}
 * - @llrid{LLRQ_LIBC_PTHREAD_ATTR_PTHREAD_ATTR_GETSCHEDPOLICY_02}: If
 *   @p is_valid() returns false for @p attr, @p pthread_attr_getschedpolicy()
 *   shall return @p{EINVAL} and store nothing.
 *   @traced_from{HLRQ_LIBC_PTHREAD_ATTR_PTHREAD_ATTR_GETSCHEDPOLICY_02}
 *
 * @design
 * 1. Set @p result to @p{EINVAL}.
 *    @llrref{LLRQ_LIBC_PTHREAD_ATTR_PTHREAD_ATTR_GETSCHEDPOLICY_02}
 * 2. If @p{is_valid(attr)} is true:
 *    @llrref{LLRQ_LIBC_PTHREAD_ATTR_PTHREAD_ATTR_GETSCHEDPOLICY_01},
 *    @llrref{LLRQ_LIBC_PTHREAD_ATTR_PTHREAD_ATTR_GETSCHEDPOLICY_02}
 *    1. Set @p{*policy} to @p{attr->__policy}.
 *       @llrref{LLRQ_LIBC_PTHREAD_ATTR_PTHREAD_ATTR_GETSCHEDPOLICY_01}
 *    2. Set @p result to @p 0.
 *       @llrref{LLRQ_LIBC_PTHREAD_ATTR_PTHREAD_ATTR_GETSCHEDPOLICY_01}
 * 3. Return @p result.
 *    @llrref{LLRQ_LIBC_PTHREAD_ATTR_PTHREAD_ATTR_GETSCHEDPOLICY_01},
 *    @llrref{LLRQ_LIBC_PTHREAD_ATTR_PTHREAD_ATTR_GETSCHEDPOLICY_02}
 *
 * @calls
 * - is_valid()
 */
int pthread_attr_getschedpolicy(const pthread_attr_t *attr, int *policy)
{
    int result = EINVAL;

    if (is_valid(attr)) {
        *policy = attr->__policy;
        result = 0;
    }

    return result;
}

/**
 * @funcname pthread_attr_setschedpolicy
 *
 * @description
 * Sets the scheduling policy of the attributes of a thread (POSIX.1-2024).
 *
 * @params
 * @table
 * @row{attr, pthread_attr_t *, [in,out] The attributes.}
 * @row{policy, int, [in] The policy: @p{SCHED_FIFO}, @p{SCHED_RR}, or
 *   @p{SCHED_OTHER}, which the library treats as @p{SCHED_FIFO}.}
 * @endtable
 *
 * @return 0; EINVAL if the attributes aren't initialized; ENOTSUP if the
 *         library doesn't support the policy.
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
 * - @hlrid{HLRQ_LIBC_PTHREAD_ATTR_PTHREAD_ATTR_SETSCHEDPOLICY_01}: If the
 *   attributes at @p attr are initialized and @p policy is @p{SCHED_FIFO},
 *   @p{SCHED_RR} or @p{SCHED_OTHER}, @p pthread_attr_setschedpolicy() shall
 *   make it the scheduling policy of the attributes and return 0.
 *   @traced_from{SRQ_LIBC_PTHREAD_015}
 *   @traces_to{LLRQ_LIBC_PTHREAD_ATTR_PTHREAD_ATTR_SETSCHEDPOLICY_03}
 * - @hlrid{HLRQ_LIBC_PTHREAD_ATTR_PTHREAD_ATTR_SETSCHEDPOLICY_02}: If the
 *   attributes at @p attr are not initialized, @p pthread_attr_setschedpolicy()
 *   shall return @p{EINVAL}.
 *   @traced_from{SRQ_LIBC_PTHREAD_015, SRQ_LIBC_PTHREAD_018}
 *   @traces_to{LLRQ_LIBC_PTHREAD_ATTR_PTHREAD_ATTR_SETSCHEDPOLICY_01}
 * - @hlrid{HLRQ_LIBC_PTHREAD_ATTR_PTHREAD_ATTR_SETSCHEDPOLICY_03}: If the
 *   attributes at @p attr are initialized and @p policy is none of
 *   @p{SCHED_FIFO}, @p{SCHED_RR} and @p{SCHED_OTHER},
 *   @p pthread_attr_setschedpolicy() shall return @p{ENOTSUP} and leave them as
 *   they are.
 *   @traced_from{SRQ_LIBC_PTHREAD_015, SRQ_LIBC_PTHREAD_018}
 *   @traces_to{LLRQ_LIBC_PTHREAD_ATTR_PTHREAD_ATTR_SETSCHEDPOLICY_02}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_PTHREAD_ATTR_PTHREAD_ATTR_SETSCHEDPOLICY_01}: If
 *   @p is_valid() returns false for @p attr, @p pthread_attr_setschedpolicy()
 *   shall return @p{EINVAL} and leave @p attr as it is.
 *   @traced_from{HLRQ_LIBC_PTHREAD_ATTR_PTHREAD_ATTR_SETSCHEDPOLICY_02}
 * - @llrid{LLRQ_LIBC_PTHREAD_ATTR_PTHREAD_ATTR_SETSCHEDPOLICY_02}: If
 *   @p is_valid() returns true for @p attr and @p{__libc_is_policy()} returns
 *   false for @p policy, @p pthread_attr_setschedpolicy() shall return
 *   @p{ENOTSUP} and leave @p attr as it is.
 *   @traced_from{HLRQ_LIBC_PTHREAD_ATTR_PTHREAD_ATTR_SETSCHEDPOLICY_03}
 * - @llrid{LLRQ_LIBC_PTHREAD_ATTR_PTHREAD_ATTR_SETSCHEDPOLICY_03}: If
 *   @p is_valid() returns true for @p attr and @p{__libc_is_policy()} for
 *   @p policy, @p pthread_attr_setschedpolicy() shall set @p{__policy} of
 *   @p attr to @p policy and return 0.
 *   @traced_from{HLRQ_LIBC_PTHREAD_ATTR_PTHREAD_ATTR_SETSCHEDPOLICY_01}
 *
 * @design
 * 1. Set @p result to @p 0.
 *    @llrref{LLRQ_LIBC_PTHREAD_ATTR_PTHREAD_ATTR_SETSCHEDPOLICY_03}
 * 2. If @p{is_valid(attr)} is false:
 *    @llrref{LLRQ_LIBC_PTHREAD_ATTR_PTHREAD_ATTR_SETSCHEDPOLICY_01}
 *    1. Set @p result to @p{EINVAL}.
 * 3. Otherwise, if @p{__libc_is_policy(policy)} is false:
 *    @llrref{LLRQ_LIBC_PTHREAD_ATTR_PTHREAD_ATTR_SETSCHEDPOLICY_02}
 *    1. Set @p result to @p{ENOTSUP}.
 * 4. Otherwise: @llrref{LLRQ_LIBC_PTHREAD_ATTR_PTHREAD_ATTR_SETSCHEDPOLICY_03}
 *    1. Set @p{attr->__policy} to @p policy.
 * 5. Return @p result.
 *    @llrref{LLRQ_LIBC_PTHREAD_ATTR_PTHREAD_ATTR_SETSCHEDPOLICY_01},
 *    @llrref{LLRQ_LIBC_PTHREAD_ATTR_PTHREAD_ATTR_SETSCHEDPOLICY_02},
 *    @llrref{LLRQ_LIBC_PTHREAD_ATTR_PTHREAD_ATTR_SETSCHEDPOLICY_03}
 *
 * @calls
 * - is_valid()
 * - `__libc_is_policy()`
 */
int pthread_attr_setschedpolicy(pthread_attr_t *attr, int policy)
{
    int result = 0;

    if (!is_valid(attr)) {
        result = EINVAL;
    } else if (!__libc_is_policy(policy)) {
        result = ENOTSUP;
    } else {
        attr->__policy = policy;
    }

    return result;
}

/**
 * @funcname pthread_attr_getscope
 *
 * @description
 * Gives the contention scope of the attributes of a thread (POSIX.1-2024).
 *
 * @params
 * @table
 * @row{attr, const pthread_attr_t *, [in] The attributes.}
 * @row{contentionscope, int *, [out] The scope: @p{PTHREAD_SCOPE_PROCESS}.}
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
 * - @hlrid{HLRQ_LIBC_PTHREAD_ATTR_PTHREAD_ATTR_GETSCOPE_01}: If the attributes
 *   at @p attr are initialized, @p pthread_attr_getscope() shall store the
 *   contention scope of the attributes at @p contentionscope and return 0.
 *   @traced_from{SRQ_LIBC_PTHREAD_016}
 *   @traces_to{LLRQ_LIBC_PTHREAD_ATTR_PTHREAD_ATTR_GETSCOPE_01}
 * - @hlrid{HLRQ_LIBC_PTHREAD_ATTR_PTHREAD_ATTR_GETSCOPE_02}: If the attributes
 *   at @p attr are not initialized, @p pthread_attr_getscope() shall return
 *   @p{EINVAL}.
 *   @traced_from{SRQ_LIBC_PTHREAD_016, SRQ_LIBC_PTHREAD_018}
 *   @traces_to{LLRQ_LIBC_PTHREAD_ATTR_PTHREAD_ATTR_GETSCOPE_02}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_PTHREAD_ATTR_PTHREAD_ATTR_GETSCOPE_01}: If @p is_valid()
 *   returns true for @p attr, @p pthread_attr_getscope() shall store
 *   @p{__scope} of @p attr at @p contentionscope and return 0.
 *   @traced_from{HLRQ_LIBC_PTHREAD_ATTR_PTHREAD_ATTR_GETSCOPE_01}
 * - @llrid{LLRQ_LIBC_PTHREAD_ATTR_PTHREAD_ATTR_GETSCOPE_02}: If @p is_valid()
 *   returns false for @p attr, @p pthread_attr_getscope() shall return
 *   @p{EINVAL} and store nothing.
 *   @traced_from{HLRQ_LIBC_PTHREAD_ATTR_PTHREAD_ATTR_GETSCOPE_02}
 *
 * @design
 * 1. Set @p result to @p{EINVAL}.
 *    @llrref{LLRQ_LIBC_PTHREAD_ATTR_PTHREAD_ATTR_GETSCOPE_02}
 * 2. If @p{is_valid(attr)} is true:
 *    @llrref{LLRQ_LIBC_PTHREAD_ATTR_PTHREAD_ATTR_GETSCOPE_01},
 *    @llrref{LLRQ_LIBC_PTHREAD_ATTR_PTHREAD_ATTR_GETSCOPE_02}
 *    1. Set @p{*contentionscope} to @p{attr->__scope}.
 *       @llrref{LLRQ_LIBC_PTHREAD_ATTR_PTHREAD_ATTR_GETSCOPE_01}
 *    2. Set @p result to @p 0.
 *       @llrref{LLRQ_LIBC_PTHREAD_ATTR_PTHREAD_ATTR_GETSCOPE_01}
 * 3. Return @p result.
 *    @llrref{LLRQ_LIBC_PTHREAD_ATTR_PTHREAD_ATTR_GETSCOPE_01},
 *    @llrref{LLRQ_LIBC_PTHREAD_ATTR_PTHREAD_ATTR_GETSCOPE_02}
 *
 * @calls
 * - is_valid()
 */
int pthread_attr_getscope(const pthread_attr_t *attr, int *contentionscope)
{
    int result = EINVAL;

    if (is_valid(attr)) {
        *contentionscope = attr->__scope;
        result = 0;
    }

    return result;
}

/**
 * @funcname pthread_attr_setscope
 *
 * @description
 * Sets the contention scope of the attributes of a thread (POSIX.1-2024).
 *
 * @params
 * @table
 * @row{attr, pthread_attr_t *, [in,out] The attributes.}
 * @row{contentionscope, int, [in] The scope: @p{PTHREAD_SCOPE_PROCESS}, the
 *   only one that the library supports.}
 * @endtable
 *
 * @return 0; EINVAL if the attributes aren't initialized; ENOTSUP if the
 *         library doesn't support the scope.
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
 * - @hlrid{HLRQ_LIBC_PTHREAD_ATTR_PTHREAD_ATTR_SETSCOPE_01}: If the attributes
 *   at @p attr are initialized and @p contentionscope is
 *   @p{PTHREAD_SCOPE_PROCESS}, @p pthread_attr_setscope() shall make it the
 *   contention scope of the attributes and return 0.
 *   @traced_from{SRQ_LIBC_PTHREAD_016}
 *   @traces_to{LLRQ_LIBC_PTHREAD_ATTR_PTHREAD_ATTR_SETSCOPE_03}
 * - @hlrid{HLRQ_LIBC_PTHREAD_ATTR_PTHREAD_ATTR_SETSCOPE_02}: If the attributes
 *   at @p attr are not initialized, @p pthread_attr_setscope() shall return
 *   @p{EINVAL}.
 *   @traced_from{SRQ_LIBC_PTHREAD_016, SRQ_LIBC_PTHREAD_018}
 *   @traces_to{LLRQ_LIBC_PTHREAD_ATTR_PTHREAD_ATTR_SETSCOPE_01}
 * - @hlrid{HLRQ_LIBC_PTHREAD_ATTR_PTHREAD_ATTR_SETSCOPE_03}: If the attributes
 *   at @p attr are initialized and @p contentionscope is not
 *   @p{PTHREAD_SCOPE_PROCESS}, @p pthread_attr_setscope() shall return
 *   @p{ENOTSUP} and leave them as they are.
 *   @traced_from{SRQ_LIBC_PTHREAD_016, SRQ_LIBC_PTHREAD_018}
 *   @traces_to{LLRQ_LIBC_PTHREAD_ATTR_PTHREAD_ATTR_SETSCOPE_02}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_PTHREAD_ATTR_PTHREAD_ATTR_SETSCOPE_01}: If @p is_valid()
 *   returns false for @p attr, @p pthread_attr_setscope() shall return
 *   @p{EINVAL} and leave @p attr as it is.
 *   @traced_from{HLRQ_LIBC_PTHREAD_ATTR_PTHREAD_ATTR_SETSCOPE_02}
 * - @llrid{LLRQ_LIBC_PTHREAD_ATTR_PTHREAD_ATTR_SETSCOPE_02}: If @p is_valid()
 *   returns true for @p attr and @p contentionscope is not
 *   @p{PTHREAD_SCOPE_PROCESS}, @p pthread_attr_setscope() shall return
 *   @p{ENOTSUP} and leave @p attr as it is.
 *   @traced_from{HLRQ_LIBC_PTHREAD_ATTR_PTHREAD_ATTR_SETSCOPE_03}
 * - @llrid{LLRQ_LIBC_PTHREAD_ATTR_PTHREAD_ATTR_SETSCOPE_03}: If @p is_valid()
 *   returns true for @p attr and @p contentionscope is
 *   @p{PTHREAD_SCOPE_PROCESS}, @p pthread_attr_setscope() shall set @p{__scope}
 *   of @p attr to @p contentionscope and return 0.
 *   @traced_from{HLRQ_LIBC_PTHREAD_ATTR_PTHREAD_ATTR_SETSCOPE_01}
 *
 * @design
 * 1. Set @p result to @p 0.
 *    @llrref{LLRQ_LIBC_PTHREAD_ATTR_PTHREAD_ATTR_SETSCOPE_03}
 * 2. If @p{is_valid(attr)} is false:
 *    @llrref{LLRQ_LIBC_PTHREAD_ATTR_PTHREAD_ATTR_SETSCOPE_01}
 *    1. Set @p result to @p{EINVAL}.
 * 3. Otherwise, if @p contentionscope is not equal to
 *    @p{PTHREAD_SCOPE_PROCESS}:
 *    @llrref{LLRQ_LIBC_PTHREAD_ATTR_PTHREAD_ATTR_SETSCOPE_02}
 *    1. Set @p result to @p{ENOTSUP}.
 * 4. Otherwise: @llrref{LLRQ_LIBC_PTHREAD_ATTR_PTHREAD_ATTR_SETSCOPE_03}
 *    1. Set @p{attr->__scope} to @p contentionscope.
 * 5. Return @p result.
 *    @llrref{LLRQ_LIBC_PTHREAD_ATTR_PTHREAD_ATTR_SETSCOPE_01},
 *    @llrref{LLRQ_LIBC_PTHREAD_ATTR_PTHREAD_ATTR_SETSCOPE_02},
 *    @llrref{LLRQ_LIBC_PTHREAD_ATTR_PTHREAD_ATTR_SETSCOPE_03}
 *
 * @calls
 * - is_valid()
 */
int pthread_attr_setscope(pthread_attr_t *attr, int contentionscope)
{
    int result = 0;

    if (!is_valid(attr)) {
        result = EINVAL;
    } else if (contentionscope != PTHREAD_SCOPE_PROCESS) {
        result = ENOTSUP;
    } else {
        attr->__scope = contentionscope;
    }

    return result;
}

/**
 * @funcname pthread_attr_getstack
 *
 * @description
 * Gives the stack of the attributes of a thread (POSIX.1-2024).
 *
 * @params
 * @table
 * @row{attr, const pthread_attr_t *, [in] The attributes.}
 * @row{stackaddr, void **, [out] The lowest address of the stack, or NULL if
 *   pthread_attr_setstack() hasn't set one.}
 * @row{stacksize, size_t *, [out] The size of the stack, in bytes.}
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
 * - @hlrid{HLRQ_LIBC_PTHREAD_ATTR_PTHREAD_ATTR_GETSTACK_01}: If the attributes
 *   at @p attr are initialized, @p pthread_attr_getstack() shall store the
 *   lowest address of the stack of the attributes at @p stackaddr, or @p{NULL}
 *   if none has been set, and its size at @p stacksize and return 0.
 *   @traced_from{SRQ_LIBC_PTHREAD_017}
 *   @traces_to{LLRQ_LIBC_PTHREAD_ATTR_PTHREAD_ATTR_GETSTACK_01}
 * - @hlrid{HLRQ_LIBC_PTHREAD_ATTR_PTHREAD_ATTR_GETSTACK_02}: If the attributes
 *   at @p attr are not initialized, @p pthread_attr_getstack() shall return
 *   @p{EINVAL}.
 *   @traced_from{SRQ_LIBC_PTHREAD_017, SRQ_LIBC_PTHREAD_018}
 *   @traces_to{LLRQ_LIBC_PTHREAD_ATTR_PTHREAD_ATTR_GETSTACK_02}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_PTHREAD_ATTR_PTHREAD_ATTR_GETSTACK_01}: If @p is_valid()
 *   returns true for @p attr, @p pthread_attr_getstack() shall store
 *   @p{__stackaddr} of @p attr at @p stackaddr and @p{__stacksize} at
 *   @p stacksize and return 0.
 *   @traced_from{HLRQ_LIBC_PTHREAD_ATTR_PTHREAD_ATTR_GETSTACK_01}
 * - @llrid{LLRQ_LIBC_PTHREAD_ATTR_PTHREAD_ATTR_GETSTACK_02}: If @p is_valid()
 *   returns false for @p attr, @p pthread_attr_getstack() shall return
 *   @p{EINVAL} and store nothing.
 *   @traced_from{HLRQ_LIBC_PTHREAD_ATTR_PTHREAD_ATTR_GETSTACK_02}
 *
 * @design
 * 1. Set @p result to @p{EINVAL}.
 *    @llrref{LLRQ_LIBC_PTHREAD_ATTR_PTHREAD_ATTR_GETSTACK_02}
 * 2. If @p{is_valid(attr)} is true:
 *    @llrref{LLRQ_LIBC_PTHREAD_ATTR_PTHREAD_ATTR_GETSTACK_01},
 *    @llrref{LLRQ_LIBC_PTHREAD_ATTR_PTHREAD_ATTR_GETSTACK_02}
 *    1. Set @p{*stackaddr} to @p{attr->__stackaddr}.
 *       @llrref{LLRQ_LIBC_PTHREAD_ATTR_PTHREAD_ATTR_GETSTACK_01}
 *    2. Set @p{*stacksize} to @p{attr->__stacksize}.
 *       @llrref{LLRQ_LIBC_PTHREAD_ATTR_PTHREAD_ATTR_GETSTACK_01}
 *    3. Set @p result to @p 0.
 *       @llrref{LLRQ_LIBC_PTHREAD_ATTR_PTHREAD_ATTR_GETSTACK_01}
 * 3. Return @p result.
 *    @llrref{LLRQ_LIBC_PTHREAD_ATTR_PTHREAD_ATTR_GETSTACK_01},
 *    @llrref{LLRQ_LIBC_PTHREAD_ATTR_PTHREAD_ATTR_GETSTACK_02}
 *
 * @calls
 * - is_valid()
 */
int pthread_attr_getstack(const pthread_attr_t *attr, void **stackaddr,
                          size_t *stacksize)
{
    int result = EINVAL;

    if (is_valid(attr)) {
        *stackaddr = attr->__stackaddr;
        *stacksize = attr->__stacksize;
        result = 0;
    }

    return result;
}

/**
 * @funcname pthread_attr_setstack
 *
 * @description
 * Sets the stack of the attributes of a thread (POSIX.1-2024): memory of the
 * application, which must stay the stack of the one thread that is created with
 * it.
 *
 * @params
 * @table
 * @row{attr, pthread_attr_t *, [in,out] The attributes.}
 * @row{stackaddr, void *, [in] The lowest address of the memory, a multiple of
 *   16.}
 * @row{stacksize, size_t, [in] Its size in bytes, a multiple of 16 and at least
 *   PTHREAD_STACK_MIN.}
 * @endtable
 *
 * @return 0; EINVAL if the attributes aren't initialized or the memory can't be
 *         a stack.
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
 * - @hlrid{HLRQ_LIBC_PTHREAD_ATTR_PTHREAD_ATTR_SETSTACK_01}: If the attributes
 *   at @p attr are initialized, @p stackaddr is not NULL, @p stackaddr and
 *   @p stacksize are multiples of 16, and @p stacksize is from 4096 to
 *   1073741824, @p pthread_attr_setstack() shall make the @p stacksize bytes
 *   from @p stackaddr on the stack of the attributes and return 0.
 *   @traced_from{SRQ_LIBC_PTHREAD_017}
 *   @traces_to{LLRQ_LIBC_PTHREAD_ATTR_PTHREAD_ATTR_SETSTACK_03}
 * - @hlrid{HLRQ_LIBC_PTHREAD_ATTR_PTHREAD_ATTR_SETSTACK_02}: If the attributes
 *   at @p attr are not initialized, @p pthread_attr_setstack() shall return
 *   @p{EINVAL}.
 *   @traced_from{SRQ_LIBC_PTHREAD_017, SRQ_LIBC_PTHREAD_018}
 *   @traces_to{LLRQ_LIBC_PTHREAD_ATTR_PTHREAD_ATTR_SETSTACK_01}
 * - @hlrid{HLRQ_LIBC_PTHREAD_ATTR_PTHREAD_ATTR_SETSTACK_03}: If the attributes
 *   at @p attr are initialized, and @p stackaddr is NULL, @p stackaddr or
 *   @p stacksize is not a multiple of 16, or @p stacksize is less than 4096 or
 *   greater than 1073741824, @p pthread_attr_setstack() shall return @p{EINVAL}
 *   and leave them as they are.
 *   @traced_from{SRQ_LIBC_PTHREAD_017, SRQ_LIBC_PTHREAD_018}
 *   @traces_to{LLRQ_LIBC_PTHREAD_ATTR_PTHREAD_ATTR_SETSTACK_02}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_PTHREAD_ATTR_PTHREAD_ATTR_SETSTACK_01}: If @p is_valid()
 *   returns false for @p attr, @p pthread_attr_setstack() shall return
 *   @p{EINVAL} and leave @p attr as it is.
 *   @traced_from{HLRQ_LIBC_PTHREAD_ATTR_PTHREAD_ATTR_SETSTACK_02}
 * - @llrid{LLRQ_LIBC_PTHREAD_ATTR_PTHREAD_ATTR_SETSTACK_02}: If @p is_valid()
 *   returns true for @p attr, and @p stackaddr is NULL, @p stackaddr or
 *   @p stacksize is not a multiple of @p{PTHREAD_STACK_ALIGN}, or @p stacksize
 *   is less than @p{PTHREAD_STACK_MIN} or greater than @p{PTHREAD_STACK_MAX},
 *   @p pthread_attr_setstack() shall return @p{EINVAL} and leave @p attr as it
 *   is.
 *   @traced_from{HLRQ_LIBC_PTHREAD_ATTR_PTHREAD_ATTR_SETSTACK_03}
 * - @llrid{LLRQ_LIBC_PTHREAD_ATTR_PTHREAD_ATTR_SETSTACK_03}: If @p is_valid()
 *   returns true for @p attr, @p stackaddr is not NULL, @p stackaddr and
 *   @p stacksize are multiples of @p{PTHREAD_STACK_ALIGN}, and @p stacksize is
 *   from @p{PTHREAD_STACK_MIN} to @p{PTHREAD_STACK_MAX},
 *   @p pthread_attr_setstack() shall set @p{__stackaddr} of @p attr to
 *   @p stackaddr and @p{__stacksize} to @p stacksize, and return 0.
 *   @traced_from{HLRQ_LIBC_PTHREAD_ATTR_PTHREAD_ATTR_SETSTACK_01}
 *
 * @design
 * 1. Set @p result to @p{EINVAL}.
 *    @llrref{LLRQ_LIBC_PTHREAD_ATTR_PTHREAD_ATTR_SETSTACK_01},
 *    @llrref{LLRQ_LIBC_PTHREAD_ATTR_PTHREAD_ATTR_SETSTACK_02}
 * 2. If @p{is_valid(attr)} is true, @p stackaddr is not NULL,
 *    @p{((uintptr_t) stackaddr % PTHREAD_STACK_ALIGN)} is equal to @p{0U},
 *    @p{(stacksize % PTHREAD_STACK_ALIGN)} is equal to @p{0U}, @p stacksize is
 *    greater than or equal to @p{(size_t) PTHREAD_STACK_MIN} and @p stacksize
 *    is less than or equal to @p{PTHREAD_STACK_MAX}:
 *    @llrref{LLRQ_LIBC_PTHREAD_ATTR_PTHREAD_ATTR_SETSTACK_01},
 *    @llrref{LLRQ_LIBC_PTHREAD_ATTR_PTHREAD_ATTR_SETSTACK_02},
 *    @llrref{LLRQ_LIBC_PTHREAD_ATTR_PTHREAD_ATTR_SETSTACK_03}
 *    1. Set @p{attr->__stackaddr} to @p stackaddr.
 *       @llrref{LLRQ_LIBC_PTHREAD_ATTR_PTHREAD_ATTR_SETSTACK_03}
 *    2. Set @p{attr->__stacksize} to @p stacksize.
 *       @llrref{LLRQ_LIBC_PTHREAD_ATTR_PTHREAD_ATTR_SETSTACK_03}
 *    3. Set @p result to @p 0.
 *       @llrref{LLRQ_LIBC_PTHREAD_ATTR_PTHREAD_ATTR_SETSTACK_03}
 * 3. Return @p result.
 *    @llrref{LLRQ_LIBC_PTHREAD_ATTR_PTHREAD_ATTR_SETSTACK_01},
 *    @llrref{LLRQ_LIBC_PTHREAD_ATTR_PTHREAD_ATTR_SETSTACK_02},
 *    @llrref{LLRQ_LIBC_PTHREAD_ATTR_PTHREAD_ATTR_SETSTACK_03}
 *
 * @calls
 * - is_valid()
 */
int pthread_attr_setstack(pthread_attr_t *attr, void *stackaddr,
                          size_t stacksize)
{
    int result = EINVAL;

    /*
	MISRA C:2025 Rule 11.6 deviation: whether an address is a multiple of a
	number can only be told from its value.
    */
    if (is_valid(attr) && (stackaddr != NULL) &&
        (((uintptr_t) stackaddr % PTHREAD_STACK_ALIGN) == 0U) &&
        ((stacksize % PTHREAD_STACK_ALIGN) == 0U) &&
        (stacksize >= (size_t) PTHREAD_STACK_MIN) &&
        (stacksize <= PTHREAD_STACK_MAX)) {
        attr->__stackaddr = stackaddr;
        attr->__stacksize = stacksize;
        result = 0;
    }

    return result;
}

/**
 * @funcname pthread_attr_getstacksize
 *
 * @description
 * Gives the size of the stack of the attributes of a thread (POSIX.1-2024).
 *
 * @params
 * @table
 * @row{attr, const pthread_attr_t *, [in] The attributes.}
 * @row{stacksize, size_t *, [out] The size of the stack, in bytes.}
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
 * - @hlrid{HLRQ_LIBC_PTHREAD_ATTR_PTHREAD_ATTR_GETSTACKSIZE_01}: If the
 *   attributes at @p attr are initialized, @p pthread_attr_getstacksize() shall
 *   store the size of the stack at @p stacksize, 8192 if none has been set, and
 *   return 0.
 *   @traced_from{SRQ_LIBC_PTHREAD_061}
 *   @traces_to{LLRQ_LIBC_PTHREAD_ATTR_PTHREAD_ATTR_GETSTACKSIZE_01}
 * - @hlrid{HLRQ_LIBC_PTHREAD_ATTR_PTHREAD_ATTR_GETSTACKSIZE_02}: If the
 *   attributes at @p attr are not initialized, @p pthread_attr_getstacksize()
 *   shall return @p{EINVAL} without storing anything.
 *   @traced_from{SRQ_LIBC_PTHREAD_061, SRQ_LIBC_PTHREAD_018}
 *   @traces_to{LLRQ_LIBC_PTHREAD_ATTR_PTHREAD_ATTR_GETSTACKSIZE_02}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_PTHREAD_ATTR_PTHREAD_ATTR_GETSTACKSIZE_01}: If
 *   @p is_valid() returns true for @p attr, @p pthread_attr_getstacksize()
 *   shall store @p{__stacksize} of @p attr at @p stacksize and return 0.
 *   @traced_from{HLRQ_LIBC_PTHREAD_ATTR_PTHREAD_ATTR_GETSTACKSIZE_01}
 * - @llrid{LLRQ_LIBC_PTHREAD_ATTR_PTHREAD_ATTR_GETSTACKSIZE_02}: If
 *   @p is_valid() returns false for @p attr, @p pthread_attr_getstacksize()
 *   shall return @p{EINVAL} and store nothing.
 *   @traced_from{HLRQ_LIBC_PTHREAD_ATTR_PTHREAD_ATTR_GETSTACKSIZE_02}
 *
 * @design
 * 1. Set @p result to @p{EINVAL}.
 *    @llrref{LLRQ_LIBC_PTHREAD_ATTR_PTHREAD_ATTR_GETSTACKSIZE_02}
 * 2. If @p{is_valid(attr)} is true:
 *    @llrref{LLRQ_LIBC_PTHREAD_ATTR_PTHREAD_ATTR_GETSTACKSIZE_01},
 *    @llrref{LLRQ_LIBC_PTHREAD_ATTR_PTHREAD_ATTR_GETSTACKSIZE_02}
 *    1. Set @p{*stacksize} to @p{attr->__stacksize}.
 *       @llrref{LLRQ_LIBC_PTHREAD_ATTR_PTHREAD_ATTR_GETSTACKSIZE_01}
 *    2. Set @p result to @p 0.
 *       @llrref{LLRQ_LIBC_PTHREAD_ATTR_PTHREAD_ATTR_GETSTACKSIZE_01}
 * 3. Return @p result.
 *    @llrref{LLRQ_LIBC_PTHREAD_ATTR_PTHREAD_ATTR_GETSTACKSIZE_01},
 *    @llrref{LLRQ_LIBC_PTHREAD_ATTR_PTHREAD_ATTR_GETSTACKSIZE_02}
 *
 * @calls
 * - is_valid()
 */
int pthread_attr_getstacksize(const pthread_attr_t *attr, size_t *stacksize)
{
    int result = EINVAL;

    if (is_valid(attr)) {
        *stacksize = attr->__stacksize;
        result = 0;
    }

    return result;
}

/**
 * @funcname pthread_attr_setstacksize
 *
 * @description
 * Sets the size of the stack of the attributes of a thread (POSIX.1-2024). The
 * stack comes from the memory for the stacks of the partition, which the kernel
 * hands out in multiples of 16 bytes, unless pthread_attr_setstack() has given
 * memory of the application: then this has to have the new size.
 *
 * @params
 * @table
 * @row{attr, pthread_attr_t *, [in,out] The attributes.}
 * @row{stacksize, size_t, [in] The size in bytes, at least PTHREAD_STACK_MIN.}
 * @endtable
 *
 * @return 0; EINVAL if the attributes aren't initialized or a stack can't have
 *         this size.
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
 * - @hlrid{HLRQ_LIBC_PTHREAD_ATTR_PTHREAD_ATTR_SETSTACKSIZE_01}: If the
 *   attributes at @p attr are initialized and @p stacksize is from 4096 to
 *   1073741824, @p pthread_attr_setstacksize() shall set the size of the stack
 *   of the attributes to @p stacksize, leave its address as it is, and return
 *   0.
 *   @traced_from{SRQ_LIBC_PTHREAD_061}
 *   @traces_to{LLRQ_LIBC_PTHREAD_ATTR_PTHREAD_ATTR_SETSTACKSIZE_01}
 * - @hlrid{HLRQ_LIBC_PTHREAD_ATTR_PTHREAD_ATTR_SETSTACKSIZE_02}: If the
 *   attributes at @p attr are not initialized, @p pthread_attr_setstacksize()
 *   shall return @p{EINVAL}.
 *   @traced_from{SRQ_LIBC_PTHREAD_061, SRQ_LIBC_PTHREAD_018}
 *   @traces_to{LLRQ_LIBC_PTHREAD_ATTR_PTHREAD_ATTR_SETSTACKSIZE_02}
 * - @hlrid{HLRQ_LIBC_PTHREAD_ATTR_PTHREAD_ATTR_SETSTACKSIZE_03}: If
 *   @p stacksize is less than 4096 or greater than 1073741824,
 *   @p pthread_attr_setstacksize() shall return @p{EINVAL} and leave the
 *   attributes as they are.
 *   @traced_from{SRQ_LIBC_PTHREAD_061, SRQ_LIBC_PTHREAD_018}
 *   @traces_to{LLRQ_LIBC_PTHREAD_ATTR_PTHREAD_ATTR_SETSTACKSIZE_03}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_PTHREAD_ATTR_PTHREAD_ATTR_SETSTACKSIZE_01}: If
 *   @p is_valid() returns true for @p attr and @p stacksize is from
 *   @p{PTHREAD_STACK_MIN} to @p{PTHREAD_STACK_MAX},
 *   @p pthread_attr_setstacksize() shall set @p{__stacksize} of @p attr to
 *   @p stacksize and return 0.
 *   @traced_from{HLRQ_LIBC_PTHREAD_ATTR_PTHREAD_ATTR_SETSTACKSIZE_01}
 * - @llrid{LLRQ_LIBC_PTHREAD_ATTR_PTHREAD_ATTR_SETSTACKSIZE_02}: If
 *   @p is_valid() returns false for @p attr, @p pthread_attr_setstacksize()
 *   shall return @p{EINVAL} and leave @p attr as it is.
 *   @traced_from{HLRQ_LIBC_PTHREAD_ATTR_PTHREAD_ATTR_SETSTACKSIZE_02}
 * - @llrid{LLRQ_LIBC_PTHREAD_ATTR_PTHREAD_ATTR_SETSTACKSIZE_03}: If
 *   @p stacksize is less than @p{PTHREAD_STACK_MIN} or greater than
 *   @p{PTHREAD_STACK_MAX}, @p pthread_attr_setstacksize() shall return
 *   @p{EINVAL} and leave @p attr as it is.
 *   @traced_from{HLRQ_LIBC_PTHREAD_ATTR_PTHREAD_ATTR_SETSTACKSIZE_03}
 *
 * @design
 * 1. Set @p result to @p{EINVAL}.
 *    @llrref{LLRQ_LIBC_PTHREAD_ATTR_PTHREAD_ATTR_SETSTACKSIZE_02},
 *    @llrref{LLRQ_LIBC_PTHREAD_ATTR_PTHREAD_ATTR_SETSTACKSIZE_03}
 * 2. If @p{is_valid(attr)} is true, @p stacksize is greater than or equal to
 *    @p{(size_t) PTHREAD_STACK_MIN} and @p stacksize is less than or equal to
 *    @p{PTHREAD_STACK_MAX}:
 *    @llrref{LLRQ_LIBC_PTHREAD_ATTR_PTHREAD_ATTR_SETSTACKSIZE_01},
 *    @llrref{LLRQ_LIBC_PTHREAD_ATTR_PTHREAD_ATTR_SETSTACKSIZE_02},
 *    @llrref{LLRQ_LIBC_PTHREAD_ATTR_PTHREAD_ATTR_SETSTACKSIZE_03}
 *    1. Set @p{attr->__stacksize} to @p stacksize.
 *       @llrref{LLRQ_LIBC_PTHREAD_ATTR_PTHREAD_ATTR_SETSTACKSIZE_01}
 *    2. Set @p result to @p 0.
 *       @llrref{LLRQ_LIBC_PTHREAD_ATTR_PTHREAD_ATTR_SETSTACKSIZE_01}
 * 3. Return @p result.
 *    @llrref{LLRQ_LIBC_PTHREAD_ATTR_PTHREAD_ATTR_SETSTACKSIZE_01},
 *    @llrref{LLRQ_LIBC_PTHREAD_ATTR_PTHREAD_ATTR_SETSTACKSIZE_02},
 *    @llrref{LLRQ_LIBC_PTHREAD_ATTR_PTHREAD_ATTR_SETSTACKSIZE_03}
 *
 * @calls
 * - is_valid()
 */
int pthread_attr_setstacksize(pthread_attr_t *attr, size_t stacksize)
{
    int result = EINVAL;

    if (is_valid(attr) && (stacksize >= (size_t) PTHREAD_STACK_MIN) &&
        (stacksize <= PTHREAD_STACK_MAX)) {
        attr->__stacksize = stacksize;
        result = 0;
    }

    return result;
}
