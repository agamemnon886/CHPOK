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

// mq_getattr() and mq_setattr() of libc.

/**
 * @file
 * mq_getattr() and mq_setattr(), the attributes of a message queue.
 */

#include <errno.h>
#include <fcntl.h>
#include <mqueue.h>
#include <stddef.h>
#include <msection.h>
#include "../pthread/pthread_internal.h"
#include "mqueue_internal.h"

/**
 * @funcname read_attributes
 *
 * @description
 * Stores the attributes of a message queue, and the flag of a descriptor of it.
 * Called in the critical section of the threads.
 *
 * @params
 * @table
 * @row{use, const __libc_queue_use_t *, [in] What the descriptor is for.}
 * @row{attr, struct mq_attr *, [out] The structure for the attributes.}
 * @endtable
 *
 * @globals
 * None.
 *
 * @locals
 * None.
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_MQ_ATTR_READ_ATTRIBUTES_01}: If the descriptor has the
 *   flag @p{O_NONBLOCK}, @p read_attributes() shall store this flag in
 *   @p mq_flags of @p{attr}.
 *   @traced_from{SRQ_LIBC_MQ_008}
 *   @traces_to{LLRQ_LIBC_MQ_ATTR_READ_ATTRIBUTES_01}
 * - @hlrid{HLRQ_LIBC_MQ_ATTR_READ_ATTRIBUTES_02}: If the descriptor does not
 *   have the flag @p{O_NONBLOCK}, @p read_attributes() shall store 0 in
 *   @p mq_flags of @p{attr}.
 *   @traced_from{SRQ_LIBC_MQ_008}
 *   @traces_to{LLRQ_LIBC_MQ_ATTR_READ_ATTRIBUTES_02}
 * - @hlrid{HLRQ_LIBC_MQ_ATTR_READ_ATTRIBUTES_03}: @p read_attributes() shall
 *   store, in @p attr, how many messages the queue can hold in @p{mq_maxmsg},
 *   the length of the longest message in @p{mq_msgsize}, and how many messages
 *   the queue has in @p{mq_curmsgs}.
 *   @traced_from{SRQ_LIBC_MQ_008}
 *   @traces_to{LLRQ_LIBC_MQ_ATTR_READ_ATTRIBUTES_03}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_MQ_ATTR_READ_ATTRIBUTES_01}: If @p is_nonblocking of
 *   @p use is true, @p read_attributes() shall set @p mq_flags of @p attr to
 *   @p{O_NONBLOCK}.
 *   @traced_from{HLRQ_LIBC_MQ_ATTR_READ_ATTRIBUTES_01}
 * - @llrid{LLRQ_LIBC_MQ_ATTR_READ_ATTRIBUTES_02}: If @p is_nonblocking of
 *   @p use is false, @p read_attributes() shall set @p mq_flags of @p attr to
 *   0.
 *   @traced_from{HLRQ_LIBC_MQ_ATTR_READ_ATTRIBUTES_02}
 * - @llrid{LLRQ_LIBC_MQ_ATTR_READ_ATTRIBUTES_03}: @p read_attributes() shall
 *   set @p{mq_maxmsg}, @p mq_msgsize and @p mq_curmsgs of @p attr to
 *   @p{max_count}, @p max_size and @p count of the queue of @p{use}.
 *   @traced_from{HLRQ_LIBC_MQ_ATTR_READ_ATTRIBUTES_03}
 *
 * @design
 * 1. Set @p{attr->mq_flags} to @p 0.
 *    @llrref{LLRQ_LIBC_MQ_ATTR_READ_ATTRIBUTES_02}
 * 2. If @p{use->is_nonblocking} is true:
 *    @llrref{LLRQ_LIBC_MQ_ATTR_READ_ATTRIBUTES_01}
 *    1. Set @p{attr->mq_flags} to @p{O_NONBLOCK}.
 * 3. Set @p{attr->mq_maxmsg} to @p{(long) use->queue->max_count}.
 *    @llrref{LLRQ_LIBC_MQ_ATTR_READ_ATTRIBUTES_03}
 * 4. Set @p{attr->mq_msgsize} to @p{(long) use->queue->max_size}.
 *    @llrref{LLRQ_LIBC_MQ_ATTR_READ_ATTRIBUTES_03}
 * 5. Set @p{attr->mq_curmsgs} to @p{(long) use->queue->count}.
 *    @llrref{LLRQ_LIBC_MQ_ATTR_READ_ATTRIBUTES_03}
 *
 * @calls
 * None.
 */
static void read_attributes(const __libc_queue_use_t *use, struct mq_attr *attr)
{
    attr->mq_flags = 0;
    if (use->is_nonblocking) {
        attr->mq_flags = O_NONBLOCK;
    }
    attr->mq_maxmsg = (long) use->queue->max_count;
    attr->mq_msgsize = (long) use->queue->max_size;
    attr->mq_curmsgs = (long) use->queue->count;
}

/**
 * @funcname mq_getattr
 *
 * @description
 * Gives the attributes of a message queue, how many messages it has, and the
 * flag O_NONBLOCK of the descriptor (POSIX.1-2024).
 *
 * @params
 * @table
 * @row{mqdes, mqd_t, [in] The descriptor of the message queue.}
 * @row{mqstat, struct mq_attr *, [out] The structure for them.}
 * @endtable
 *
 * @return 0; -1 with EBADF in errno if this isn't a descriptor of a message
 *         queue.
 *
 * @globals
 * @table
 * @row{__libc_thread_section, msection_t, The critical section of the threads
 *   and of what they wait for}
 * @endtable
 *
 * @locals
 * @table
 * @row{error, int, The number of the error, or 0}
 * @row{use, const __libc_queue_use_t *, What the descriptor is for}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_MQ_ATTR_MQ_GETATTR_01}: If @p mqdes is a descriptor of a
 *   message queue, @p mq_getattr() shall store its flag, the two attributes of
 *   the queue and the number of its messages at @p mqstat, and return 0.
 *   @traced_from{SRQ_LIBC_MQ_008}
 *   @traces_to{LLRQ_LIBC_MQ_ATTR_MQ_GETATTR_01}
 * - @hlrid{HLRQ_LIBC_MQ_ATTR_MQ_GETATTR_02}: If @p mqdes is not a descriptor of
 *   a message queue, @p mq_getattr() shall return -1, store @p{EBADF} in
 *   @p errno and leave the structure at @p mqstat as it is.
 *   @traced_from{SRQ_LIBC_MQ_008, SRQ_LIBC_ERRNO_003}
 *   @traces_to{LLRQ_LIBC_MQ_ATTR_MQ_GETATTR_02}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_MQ_ATTR_MQ_GETATTR_01}: If @p{__libc_queue_find()} returns
 *   what @p mqdes is for, @p mq_getattr() shall call @p read_attributes() once
 *   with it and @p{mqstat}, in the critical section @p{__libc_thread_section},
 *   and return 0.
 *   @traced_from{HLRQ_LIBC_MQ_ATTR_MQ_GETATTR_01}
 * - @llrid{LLRQ_LIBC_MQ_ATTR_MQ_GETATTR_02}: If @p{__libc_queue_find()} returns
 *   NULL for @p{mqdes}, @p mq_getattr() shall return the result of
 *   @p{__libc_result()} for @p{EBADF}.
 *   @traced_from{HLRQ_LIBC_MQ_ATTR_MQ_GETATTR_02}
 *
 * @design
 * 1. Set @p error to @p 0. @llrref{LLRQ_LIBC_MQ_ATTR_MQ_GETATTR_01}
 * 2. Call @p msection_enter() with the address of @p{__libc_thread_section}.
 *    @llrref{LLRQ_LIBC_MQ_ATTR_MQ_GETATTR_01}
 * 3. Set @p use to @p{__libc_queue_find(mqdes)}.
 *    @llrref{LLRQ_LIBC_MQ_ATTR_MQ_GETATTR_01},
 *    @llrref{LLRQ_LIBC_MQ_ATTR_MQ_GETATTR_02}
 * 4. If @p use is NULL: @llrref{LLRQ_LIBC_MQ_ATTR_MQ_GETATTR_02}
 *    1. Set @p error to @p{EBADF}.
 * 5. Otherwise: @llrref{LLRQ_LIBC_MQ_ATTR_MQ_GETATTR_01}
 *    1. Call @p read_attributes() with the arguments @p use and @p mqstat.
 * 6. Call @p msection_leave() with the address of @p{__libc_thread_section}.
 *    @llrref{LLRQ_LIBC_MQ_ATTR_MQ_GETATTR_01}
 * 7. Return @p{__libc_result(error)}. @llrref{LLRQ_LIBC_MQ_ATTR_MQ_GETATTR_01},
 *    @llrref{LLRQ_LIBC_MQ_ATTR_MQ_GETATTR_02}
 *
 * @calls
 * - msection_enter()
 * - `__libc_queue_find()`
 * - read_attributes()
 * - msection_leave()
 * - `__libc_result()`
 */
int mq_getattr(mqd_t mqdes, struct mq_attr *mqstat)
{
    const __libc_queue_use_t *use;
    int error = 0;

    msection_enter(&__libc_thread_section);
    use = __libc_queue_find(mqdes);
    if (use == NULL) {
        error = EBADF;
    } else {
        read_attributes(use, mqstat);
    }
    msection_leave(&__libc_thread_section);

    return __libc_result(error);
}

/**
 * @funcname mq_setattr
 *
 * @description
 * Sets or clears the flag O_NONBLOCK of a descriptor of a message queue
 * (POSIX.1-2024). The queue itself and its other descriptors stay as they are.
 *
 * @params
 * @table
 * @row{mqdes, mqd_t, [in] The descriptor of the message queue.}
 * @row{mqstat, const struct mq_attr *, [in] A structure whose mq_flags has the
 *   flag or not. Its other flags and members have no effect.}
 * @row{omqstat, struct mq_attr *, [out] The structure for what mq_getattr()
 *   would have given before, or NULL. It can be the same as mqstat.}
 * @endtable
 *
 * @return 0; -1 with EBADF in errno if this isn't a descriptor of a message
 *         queue.
 *
 * @globals
 * @table
 * @row{__libc_thread_section, msection_t, The critical section of the threads
 *   and of what they wait for}
 * @endtable
 *
 * @locals
 * @table
 * @row{error, int, The number of the error, or 0}
 * @row{flags, const unsigned long, The flags}
 * @row{use, __libc_queue_use_t *, What the descriptor is for}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_MQ_ATTR_MQ_SETATTR_01}: If @p mqdes is a descriptor of a
 *   message queue, @p mq_setattr() shall give it the flag @p{O_NONBLOCK} if
 *   @p mq_flags of @p mqstat contains it, take it away if not, and return 0.
 *   @traced_from{SRQ_LIBC_MQ_009}
 *   @traces_to{LLRQ_LIBC_MQ_ATTR_MQ_SETATTR_01}
 * - @hlrid{HLRQ_LIBC_MQ_ATTR_MQ_SETATTR_02}: If @p mqdes is a descriptor of a
 *   message queue and @p omqstat is not NULL, @p mq_setattr() shall store there
 *   what @p mq_getattr() would have stored before.
 *   @traced_from{SRQ_LIBC_MQ_009}
 *   @traces_to{LLRQ_LIBC_MQ_ATTR_MQ_SETATTR_02}
 * - @hlrid{HLRQ_LIBC_MQ_ATTR_MQ_SETATTR_03}: If @p mqdes is not a descriptor of
 *   a message queue, @p mq_setattr() shall return -1, store @p{EBADF} in
 *   @p errno and leave the structure at @p omqstat as it is.
 *   @traced_from{SRQ_LIBC_MQ_009, SRQ_LIBC_ERRNO_003}
 *   @traces_to{LLRQ_LIBC_MQ_ATTR_MQ_SETATTR_03}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_MQ_ATTR_MQ_SETATTR_01}: If @p{__libc_queue_find()} returns
 *   what @p mqdes is for, @p mq_setattr() shall set its @p is_nonblocking to
 *   true if @p{O_NONBLOCK} is set in @p mq_flags of @p{mqstat}, as it was at
 *   the call, and to false if it is not, in the critical section
 *   @p{__libc_thread_section}, and return 0.
 *   @traced_from{HLRQ_LIBC_MQ_ATTR_MQ_SETATTR_01}
 * - @llrid{LLRQ_LIBC_MQ_ATTR_MQ_SETATTR_02}: If and only if
 *   @p{__libc_queue_find()} returns this and @p omqstat is not NULL,
 *   @p mq_setattr() shall call @p read_attributes() once with it and @p omqstat
 *   before that.
 *   @traced_from{HLRQ_LIBC_MQ_ATTR_MQ_SETATTR_02}
 * - @llrid{LLRQ_LIBC_MQ_ATTR_MQ_SETATTR_03}: If @p{__libc_queue_find()} returns
 *   NULL for @p{mqdes}, @p mq_setattr() shall return the result of
 *   @p{__libc_result()} for @p{EBADF}.
 *   @traced_from{HLRQ_LIBC_MQ_ATTR_MQ_SETATTR_03}
 *
 * @design
 * 1. Set @p flags to @p{(unsigned long) mqstat->mq_flags}.
 *    @llrref{LLRQ_LIBC_MQ_ATTR_MQ_SETATTR_01}
 * 2. Set @p error to @p 0. @llrref{LLRQ_LIBC_MQ_ATTR_MQ_SETATTR_01}
 * 3. Call @p msection_enter() with the address of @p{__libc_thread_section}.
 *    @llrref{LLRQ_LIBC_MQ_ATTR_MQ_SETATTR_01}
 * 4. Set @p use to @p{__libc_queue_find(mqdes)}.
 *    @llrref{LLRQ_LIBC_MQ_ATTR_MQ_SETATTR_01},
 *    @llrref{LLRQ_LIBC_MQ_ATTR_MQ_SETATTR_03}
 * 5. If @p use is NULL: @llrref{LLRQ_LIBC_MQ_ATTR_MQ_SETATTR_03}
 *    1. Set @p error to @p{EBADF}.
 * 6. Otherwise: @llrref{LLRQ_LIBC_MQ_ATTR_MQ_SETATTR_01},
 *    @llrref{LLRQ_LIBC_MQ_ATTR_MQ_SETATTR_02}
 *    1. If @p omqstat is not NULL: @llrref{LLRQ_LIBC_MQ_ATTR_MQ_SETATTR_02}
 *       1. Call @p read_attributes() with the arguments @p use and @p omqstat.
 *    2. Set @p{use->is_nonblocking} to
 *       @p{(flags & (unsigned long) O_NONBLOCK) != 0U}.
 *       @llrref{LLRQ_LIBC_MQ_ATTR_MQ_SETATTR_01}
 * 7. Call @p msection_leave() with the address of @p{__libc_thread_section}.
 *    @llrref{LLRQ_LIBC_MQ_ATTR_MQ_SETATTR_01}
 * 8. Return @p{__libc_result(error)}. @llrref{LLRQ_LIBC_MQ_ATTR_MQ_SETATTR_01},
 *    @llrref{LLRQ_LIBC_MQ_ATTR_MQ_SETATTR_03}
 *
 * @calls
 * - msection_enter()
 * - `__libc_queue_find()`
 * - read_attributes()
 * - msection_leave()
 * - `__libc_result()`
 */
int mq_setattr(mqd_t mqdes, const struct mq_attr *mqstat,
               struct mq_attr *omqstat)
{
    // Read first: both can be the same structure.
    const unsigned long flags = (unsigned long) mqstat->mq_flags;
    __libc_queue_use_t *use;
    int error = 0;

    msection_enter(&__libc_thread_section);
    use = __libc_queue_find(mqdes);
    if (use == NULL) {
        error = EBADF;
    } else {
        if (omqstat != NULL) {
            read_attributes(use, omqstat);
        }
        use->is_nonblocking = (flags & (unsigned long) O_NONBLOCK) != 0U;
    }
    msection_leave(&__libc_thread_section);

    return __libc_result(error);
}
