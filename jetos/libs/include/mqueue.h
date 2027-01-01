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
 * Modified by Kirill Brazhnikov, 2027-01-01: mq_close() and mq_unlink().
 */

/*
	The <mqueue.h> header of libc: the message queues of POSIX
	(jetos/libs/libc/docs, chapter "Message queues"). They need a POSIX
	partition, as the threads of <pthread.h>.

	MISRA C:2025 Rule 5.10 and Rule 20.15 deviation (this header): this is
	the <mqueue.h> header of JetOS's own C library, so it declares and
	defines the standard names. Its include guard is a name reserved for the
	implementation, so that an application may use every other name.

	MISRA C:2025 Rule 21.10 deviation (this header): the standard requires
	it to define the struct timespec of <time.h>.
*/
#ifndef _LIBJET_MQUEUE_H
#define _LIBJET_MQUEUE_H

#include <fcntl.h>
#include <time.h>
#include <sys/types.h>

/**
 * @typename mqd_t
 *
 * @description
 * The descriptor of a message queue.
 */
typedef int mqd_t;

/**
 * @typename struct mq_attr
 *
 * @description
 * The attributes of a message queue.
 */
struct mq_attr {
    long mq_flags; /**< The flags of a descriptor: O_NONBLOCK or 0. */
    long mq_maxmsg; /**< How many messages the queue can hold. */
    long mq_msgsize; /**< The length of the longest message. */
    long mq_curmsgs; /**< How many messages the queue has. */
};

// The structure for mq_notify(), which <signal.h> defines.
struct sigevent;

/** @prototypes */
int mq_close(mqd_t mqdes);
int mq_getattr(mqd_t mqdes, struct mq_attr *mqstat);
int mq_notify(mqd_t mqdes, const struct sigevent *notification);
mqd_t mq_open(const char *name, int oflag, ...);
ssize_t mq_receive(mqd_t mqdes, char *msg_ptr, size_t msg_len,
                   unsigned int *msg_prio);
int mq_send(mqd_t mqdes, const char *msg_ptr, size_t msg_len,
            unsigned int msg_prio);
int mq_setattr(mqd_t mqdes, const struct mq_attr *mqstat,
               struct mq_attr *omqstat);
ssize_t mq_timedreceive(mqd_t mqdes, char *msg_ptr, size_t msg_len,
                        unsigned int *msg_prio,
                        const struct timespec *abstime);
int mq_timedsend(mqd_t mqdes, const char *msg_ptr, size_t msg_len,
                 unsigned int msg_prio, const struct timespec *abstime);
int mq_unlink(const char *name);
/** @endprototypes */

#endif /* _LIBJET_MQUEUE_H */
