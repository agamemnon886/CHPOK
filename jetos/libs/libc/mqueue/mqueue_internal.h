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
 *
 * Modified by Kirill Brazhnikov, 2027-01-01: QUEUE_NO_DESCRIPTOR.
 */

/*
	What the files of libc for message queues share.

	MISRA C:2025 Rule 20.15 deviation (this header): the names that begin
	with two underscores are reserved for the implementation, which this is.

	MISRA C:2025 Rule 21.10 deviation (this header): a time limit is a
	struct timespec of <time.h>.
*/

#ifndef LIBJET_MQUEUE_INTERNAL_H
#define LIBJET_MQUEUE_INTERNAL_H

#include <mqueue.h>
#include <stdbool.h>
#include <stdint.h>
#include <time.h>
#include <msection.h>
#include <posix_config.h>
#include "../pthread/pthread_internal.h"
#include "../signal/signal_internal.h"

/**
 * @typename __libc_queue_use_t
 *
 * @description
 * What a descriptor of a message queue is for.
 */
typedef struct {
    __libc_queue_t *queue; /**< The message queue. */
    bool may_receive; /**< Whether it is open for receiving. */
    bool may_send; /**< Whether it is open for sending. */
    bool is_nonblocking; /**< Whether the functions don't wait (O_NONBLOCK). */
} __libc_queue_use_t;

/**
 * @macroname QUEUE_NO_DESCRIPTOR
 *
 * @description
 * No descriptor: no function returns -1 as one.
 */
#define QUEUE_NO_DESCRIPTOR (-1)

/** @prototypes */
/*
	What a descriptor is for, or NULL if it isn't one of a message queue. In
	__libc_thread_section.
*/
__libc_queue_use_t *__libc_queue_find(mqd_t mqdes);

/*
	Gives a message to the first thread that waits for one, or puts it into
	the queue, which isn't full. Returns whether this has sent a signal: see
	__libc_queue_leave(). In __libc_thread_section.
*/
bool __libc_queue_add(__libc_queue_t *queue, const __libc_message_t *message);

/*
	Lets the calling thread wait until another one has received its message
	from a queue, or has given it one. waiting: the number of such threads
	that the queue has. use: whether it may wait. before: interruptions of
	the thread, before the function of the application has begun. Returns 0,
	EAGAIN if it may not wait, EINVAL if limit isn't a time, EBADF if the
	descriptor has been closed, or the errors of __libc_wait(). In
	__libc_thread_section.
*/
int __libc_queue_wait(unsigned int *waiting, const __libc_queue_use_t *use,
                      __libc_message_t *message, const struct timespec *limit,
                      uint64_t *place, uint32_t before);
/** @endprototypes */

/*
	Leaves __libc_thread_section, and lets a signal take effect if one was
	sent there.
*/
static inline void __libc_queue_leave(bool has_signal)
{
    if (has_signal) {
        __libc_signal_leave();
    } else {
        msection_leave(&__libc_thread_section);
    }
}

#endif /* LIBJET_MQUEUE_INTERNAL_H */
