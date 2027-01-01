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
 * Modified by Kirill Brazhnikov, 2027-01-01: mq_close() can end a wait.
 */

// mq_send() and mq_timedsend() of libc.

/*
	MISRA C:2025 Rule 21.10 deviation (this file): a time limit is a struct
	timespec of <time.h>.
*/

/**
 * @file
 * mq_send() and mq_timedsend().
 */

#include <errno.h>
#include <limits.h>
#include <mqueue.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <time.h>
#include <kernel_shared_data.h>
#include <msection.h>
#include <posix_config.h>
#include "../pthread/pthread_internal.h"
#include "mqueue_internal.h"

/**
 * @funcname try_send
 *
 * @description
 * Sends a message to a message queue, or lets the calling thread wait until
 * another one has taken the message from it, a time has come, a signal
 * interrupts it or the descriptor is closed. A function has handled this signal
 * when try_send() returns.
 *
 * @params
 * @table
 * @row{mqdes, mqd_t, [in] The descriptor of the message queue.}
 * @row{message, __libc_message_t *, [in] The message.}
 * @row{limit, const struct timespec *, [in] The time of CLOCK_REALTIME at which
 *   the wait ends, or NULL for none.}
 * @row{place, uint64_t *, [in,out] The place among the waiting threads, 0 at
 *   first.}
 * @row{before, uint32_t, [in] What @p interruptions of the calling thread was
 *   before: if it is another number now, a signal has come just before.}
 * @endtable
 *
 * @return 0; EBADF if this isn't a descriptor of a message queue that is open
 *         for sending; EMSGSIZE if the message is too long; if the queue is
 *         full, the result of __libc_queue_wait().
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
 * @row{has_signal, bool, Whether a signal was sent}
 * @row{use, const __libc_queue_use_t *, What the descriptor is for}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_MQ_SEND_TRY_SEND_01}: If the descriptor is open for
 *   sending, the message is not longer than the queue allows and the queue is
 *   not full, @p try_send() shall add the message to the queue, tell the
 *   partition about it if it is registered there, and return 0.
 *   @traced_from{SRQ_LIBC_MQ_010, SRQ_LIBC_MQ_019}
 *   @traces_to{LLRQ_LIBC_MQ_SEND_TRY_SEND_03, LLRQ_LIBC_MQ_SEND_TRY_SEND_05}
 * - @hlrid{HLRQ_LIBC_MQ_SEND_TRY_SEND_02}: If the descriptor is open for
 *   sending, the message is not longer than the queue allows and the queue is
 *   full, @p try_send() shall wait until another thread has made room and put
 *   the message into the queue, and then return 0.
 *   @traced_from{SRQ_LIBC_MQ_012}
 *   @traces_to{LLRQ_LIBC_MQ_SEND_TRY_SEND_04, LLRQ_LIBC_MQ_SEND_TRY_SEND_05}
 * - @hlrid{HLRQ_LIBC_MQ_SEND_TRY_SEND_03}: If @p mqdes is not a descriptor of a
 *   message queue that is open for sending, @p try_send() shall return
 *   @p{EBADF}.
 *   @traced_from{SRQ_LIBC_MQ_007, SRQ_LIBC_MQ_010}
 *   @traces_to{LLRQ_LIBC_MQ_SEND_TRY_SEND_01}
 * - @hlrid{HLRQ_LIBC_MQ_SEND_TRY_SEND_04}: If the descriptor is open for
 *   sending and the message is longer than the queue allows, @p try_send()
 *   shall return @p{EMSGSIZE}, and the message does not come into the queue.
 *   @traced_from{SRQ_LIBC_MQ_010}
 *   @traces_to{LLRQ_LIBC_MQ_SEND_TRY_SEND_02}
 * - @hlrid{HLRQ_LIBC_MQ_SEND_TRY_SEND_05}: If the queue is full and the thread
 *   does not wait, or its wait ends before there is room, @p try_send() shall
 *   return the number of the error that says why, and the message does not come
 *   into the queue.
 *   @traced_from{SRQ_LIBC_MQ_012, SRQ_LIBC_MQ_014, SRQ_LIBC_MQ_017,
 *     SRQ_LIBC_MQ_028, SRQ_LIBC_SIGNAL_029}
 *   @traces_to{LLRQ_LIBC_MQ_SEND_TRY_SEND_04}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_MQ_SEND_TRY_SEND_01}: If @p{__libc_queue_find()} returns
 *   NULL for @p{mqdes}, or a use whose @p may_send is false, @p try_send()
 *   shall return @p{EBADF}.
 *   @traced_from{HLRQ_LIBC_MQ_SEND_TRY_SEND_03}
 * - @llrid{LLRQ_LIBC_MQ_SEND_TRY_SEND_02}: If @p may_send of the use is true
 *   and @p length of @p message is greater than @p max_size of its queue,
 *   @p try_send() shall return @p{EMSGSIZE}.
 *   @traced_from{HLRQ_LIBC_MQ_SEND_TRY_SEND_04}
 * - @llrid{LLRQ_LIBC_MQ_SEND_TRY_SEND_03}: If @p may_send is true, @p length is
 *   not greater than @p{max_size}, and @p count of the queue is less than its
 *   @p{max_count}, @p try_send() shall call @p{__libc_queue_add()} once with
 *   the queue and @p{message}, and return 0.
 *   @traced_from{HLRQ_LIBC_MQ_SEND_TRY_SEND_01}
 * - @llrid{LLRQ_LIBC_MQ_SEND_TRY_SEND_04}: If @p may_send is true, @p length is
 *   not greater than @p{max_size}, and @p count of the queue is not less than
 *   its @p{max_count}, @p try_send() shall call @p{__libc_queue_wait()} once
 *   with the address of @p senders of the queue, the use, @p{message},
 *   @p{limit}, @p place and @p{before}, and return the result.
 *   @traced_from{HLRQ_LIBC_MQ_SEND_TRY_SEND_02, HLRQ_LIBC_MQ_SEND_TRY_SEND_05}
 * - @llrid{LLRQ_LIBC_MQ_SEND_TRY_SEND_05}: @p try_send() shall do all this
 *   between one call of @p msection_enter() with @p{__libc_thread_section} and
 *   one of @p{__libc_queue_leave()}, which gets the result of
 *   @p{__libc_queue_add()}, or false if this was not called.
 *   @traced_from{HLRQ_LIBC_MQ_SEND_TRY_SEND_01, HLRQ_LIBC_MQ_SEND_TRY_SEND_02}
 *
 * @design
 * 1. Set @p has_signal to false. @llrref{LLRQ_LIBC_MQ_SEND_TRY_SEND_05}
 * 2. Set @p error to @p 0. @llrref{LLRQ_LIBC_MQ_SEND_TRY_SEND_03}
 * 3. Call @p msection_enter() with the address of @p{__libc_thread_section}.
 *    @llrref{LLRQ_LIBC_MQ_SEND_TRY_SEND_05}
 * 4. Set @p use to @p{__libc_queue_find(mqdes)}.
 *    @llrref{LLRQ_LIBC_MQ_SEND_TRY_SEND_01}
 * 5. If @p use is NULL or @p{use->may_send} is false:
 *    @llrref{LLRQ_LIBC_MQ_SEND_TRY_SEND_01}
 *    1. Set @p error to @p{EBADF}.
 * 6. Otherwise, if @p{message->length} is greater than
 *    @p{use->queue->max_size}: @llrref{LLRQ_LIBC_MQ_SEND_TRY_SEND_02}
 *    1. Set @p error to @p{EMSGSIZE}.
 * 7. Otherwise, if @p{use->queue->count} is less than
 *    @p{use->queue->max_count}: @llrref{LLRQ_LIBC_MQ_SEND_TRY_SEND_03}
 *    1. Set @p has_signal to @p{__libc_queue_add(use->queue, message)}.
 * 8. Otherwise: @llrref{LLRQ_LIBC_MQ_SEND_TRY_SEND_04}
 *    1. Call @p{__libc_queue_wait()} with the arguments the address of
 *       @p{use->queue->senders}, @p{use}, @p{message}, @p{limit}, @p place and
 *       @p before, and store the result in @p error.
 * 9. Call @p{__libc_queue_leave()} with the argument @p has_signal.
 *    @llrref{LLRQ_LIBC_MQ_SEND_TRY_SEND_05}
 * 10. Return @p error. @llrref{LLRQ_LIBC_MQ_SEND_TRY_SEND_01},
 *     @llrref{LLRQ_LIBC_MQ_SEND_TRY_SEND_02},
 *     @llrref{LLRQ_LIBC_MQ_SEND_TRY_SEND_03},
 *     @llrref{LLRQ_LIBC_MQ_SEND_TRY_SEND_04}
 *
 * @calls
 * - msection_enter()
 * - `__libc_queue_find()`
 * - `__libc_queue_add()`
 * - `__libc_queue_wait()`
 * - `__libc_queue_leave()`
 */
static int try_send(mqd_t mqdes, __libc_message_t *message,
                    const struct timespec *limit, uint64_t *place,
                    uint32_t before)
{
    const __libc_queue_use_t *use;
    bool has_signal = false;
    int error = 0;

    msection_enter(&__libc_thread_section);
    use = __libc_queue_find(mqdes);
    if ((use == NULL) || !use->may_send) {
        error = EBADF;
    } else if (message->length > use->queue->max_size) {
        error = EMSGSIZE;
    } else if (use->queue->count < use->queue->max_count) {
        has_signal = __libc_queue_add(use->queue, message);
    } else {
        // The thread that makes room takes the message from this one.
        error = __libc_queue_wait(&use->queue->senders, use, message, limit,
                                  place, before);
    }
    __libc_queue_leave(has_signal);

    return error;
}

/**
 * @funcname mq_timedsend
 *
 * @description
 * Sends a message to a message queue (POSIX.1-2024). If the queue is full, the
 * calling thread waits until there is room, but not longer than until a time of
 * CLOCK_REALTIME.
 *
 * If a signal interrupts the thread, it waits again after a function has
 * handled the signal if the action of the signal has the flag SA_RESTART. This
 * function also finds that no signal was handled: another thread may have taken
 * it.
 *
 * @params
 * @table
 * @row{mqdes, mqd_t, [in] The descriptor of the message queue.}
 * @row{msg_ptr, const char *, [in] The message.}
 * @row{msg_len, size_t, [in] Its length in bytes. It can be 0.}
 * @row{msg_prio, unsigned int, [in] Its priority, less than @p{MQ_PRIO_MAX}.}
 * @row{abstime, const struct timespec *, [in] The time, or NULL: the thread
 *   waits as long as it has to. It only counts if the thread has to wait.}
 * @endtable
 *
 * @return 0; -1 if there is an error, with its number in errno: EINVAL if the
 *         priority is too high, or if the thread would have to wait and the
 *         nanoseconds of the time are wrong; EBADF if this isn't a descriptor
 *         of a message queue that is open for sending, or if it is closed while
 *         the thread waits; EMSGSIZE if the message
 *         is too long; EAGAIN if the queue is full and the descriptor has the
 *         flag O_NONBLOCK; ETIMEDOUT if the time has come; EINTR if a function
 *         has handled a signal without the flag SA_RESTART; EDEADLK if the
 *         thread may not wait.
 *
 * @globals
 * @table
 * @row{kshd, jet_kernel_shared_t, The data that the kernel shares with the
 *   partition}
 * @row{posix_config_threads, __libc_thread_t[], What libc keeps for each
 *   thread}
 * @endtable
 *
 * @locals
 * @table
 * @row{before, const uint32_t, How many such signals have interrupted the
 *   thread before}
 * @row{error, int, The number of the error, or 0}
 * @row{message, __libc_message_t, The message}
 * @row{place, uint64_t, The place among the waiting threads}
 * @row{self, const __libc_thread_t *, What libc keeps for the calling thread}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_MQ_SEND_MQ_TIMEDSEND_01}: If @p msg_prio is less than 32,
 *   the descriptor is open for sending, the message is not longer than the
 *   queue allows, and the queue is not full or gets room before the time
 *   @p abstime of @p{CLOCK_REALTIME}, @p mq_timedsend() shall add the message
 *   to the queue with the priority @p msg_prio and return 0.
 *   @traced_from{SRQ_LIBC_MQ_010, SRQ_LIBC_MQ_012, SRQ_LIBC_MQ_016,
 *     SRQ_LIBC_MQ_017}
 *   @traces_to{LLRQ_LIBC_MQ_SEND_MQ_TIMEDSEND_01,
 *     LLRQ_LIBC_MQ_SEND_MQ_TIMEDSEND_02}
 * - @hlrid{HLRQ_LIBC_MQ_SEND_MQ_TIMEDSEND_02}: If @p msg_prio is 32 or more,
 *   @p mq_timedsend() shall return -1 and store @p{EINVAL} in @p{errno}.
 *   @traced_from{SRQ_LIBC_MQ_010, SRQ_LIBC_ERRNO_003}
 *   @traces_to{LLRQ_LIBC_MQ_SEND_MQ_TIMEDSEND_03}
 * - @hlrid{HLRQ_LIBC_MQ_SEND_MQ_TIMEDSEND_03}: If @p mqdes is not a descriptor
 *   of a message queue that is open for sending, @p mq_timedsend() shall return
 *   -1 and store @p{EBADF} in @p{errno}.
 *   @traced_from{SRQ_LIBC_MQ_007, SRQ_LIBC_MQ_010, SRQ_LIBC_ERRNO_003}
 *   @traces_to{LLRQ_LIBC_MQ_SEND_MQ_TIMEDSEND_02}
 * - @hlrid{HLRQ_LIBC_MQ_SEND_MQ_TIMEDSEND_04}: If the message is longer than
 *   the queue allows, @p mq_timedsend() shall return -1 and store @p{EMSGSIZE}
 *   in @p{errno}.
 *   @traced_from{SRQ_LIBC_MQ_010, SRQ_LIBC_ERRNO_003}
 *   @traces_to{LLRQ_LIBC_MQ_SEND_MQ_TIMEDSEND_02}
 * - @hlrid{HLRQ_LIBC_MQ_SEND_MQ_TIMEDSEND_05}: If the queue is full and the
 *   descriptor has the flag @p{O_NONBLOCK}, @p mq_timedsend() shall return -1
 *   and store @p{EAGAIN} in @p{errno}.
 *   @traced_from{SRQ_LIBC_MQ_014, SRQ_LIBC_ERRNO_003}
 *   @traces_to{LLRQ_LIBC_MQ_SEND_MQ_TIMEDSEND_02}
 * - @hlrid{HLRQ_LIBC_MQ_SEND_MQ_TIMEDSEND_06}: If the queue is full and the
 *   nanoseconds of @p abstime are less than 0 or not less than 1000000000,
 *   @p mq_timedsend() shall return -1 and store @p{EINVAL} in @p{errno}.
 *   @traced_from{SRQ_LIBC_MQ_017, SRQ_LIBC_ERRNO_003}
 *   @traces_to{LLRQ_LIBC_MQ_SEND_MQ_TIMEDSEND_02}
 * - @hlrid{HLRQ_LIBC_MQ_SEND_MQ_TIMEDSEND_07}: If the time comes before there
 *   is room for the message, @p mq_timedsend() shall return -1 and store
 *   @p{ETIMEDOUT} in @p{errno}.
 *   @traced_from{SRQ_LIBC_MQ_017, SRQ_LIBC_ERRNO_003}
 *   @traces_to{LLRQ_LIBC_MQ_SEND_MQ_TIMEDSEND_02}
 * - @hlrid{HLRQ_LIBC_MQ_SEND_MQ_TIMEDSEND_08}: If a function handles a signal
 *   in the calling thread while it waits, and the action of the signal has not
 *   the flag @p{SA_RESTART}, @p mq_timedsend() shall return -1 and store
 *   @p{EINTR} in @p{errno}.
 *   @traced_from{SRQ_LIBC_SIGNAL_029, SRQ_LIBC_ERRNO_003}
 *   @traces_to{LLRQ_LIBC_MQ_SEND_MQ_TIMEDSEND_02}
 * - @hlrid{HLRQ_LIBC_MQ_SEND_MQ_TIMEDSEND_09}: If only signals whose actions
 *   have the flag @p{SA_RESTART} interrupt the calling thread,
 *   @p mq_timedsend() shall let it wait again after they were handled, with the
 *   same place among the waiting threads and until the same time.
 *   @traced_from{SRQ_LIBC_SIGNAL_029}
 *   @traces_to{LLRQ_LIBC_MQ_SEND_MQ_TIMEDSEND_04}
 * - @hlrid{HLRQ_LIBC_MQ_SEND_MQ_TIMEDSEND_10}: If the calling thread would have
 *   to wait and may not, @p mq_timedsend() shall return -1 and store
 *   @p{EDEADLK} in @p{errno}.
 *   @traced_from{SRQ_LIBC_MQ_012, SRQ_LIBC_ERRNO_003}
 *   @traces_to{LLRQ_LIBC_MQ_SEND_MQ_TIMEDSEND_02}
 * - @hlrid{HLRQ_LIBC_MQ_SEND_MQ_TIMEDSEND_11}: If another thread closes the
 *   descriptor while the calling one waits, @p mq_timedsend() shall return -1
 *   and store @p{EBADF} in @p{errno}, and the message does not come into the
 *   queue.
 *   @traced_from{SRQ_LIBC_MQ_028, SRQ_LIBC_ERRNO_003}
 *   @traces_to{LLRQ_LIBC_MQ_SEND_MQ_TIMEDSEND_02}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_MQ_SEND_MQ_TIMEDSEND_01}: If @p msg_prio is less than
 *   @p{MQ_PRIO_MAX}, @p mq_timedsend() shall call @p try_send() with @p{mqdes},
 *   a message with @p{msg_ptr}, @p{msg_len}, @p{msg_prio}, @p mqdes and the
 *   error 0, @p{abstime}, the address of a number that is 0 at first and
 *   @p interruptions of the calling thread at the start.
 *   @traced_from{HLRQ_LIBC_MQ_SEND_MQ_TIMEDSEND_01}
 * - @llrid{LLRQ_LIBC_MQ_SEND_MQ_TIMEDSEND_02}: If @p try_send() returns another
 *   number than @p{EINTR}, or @p interruptions of the calling thread is another
 *   number than at the start, @p mq_timedsend() shall return the result of
 *   @p{__libc_result()} for the number that @p try_send() has returned.
 *   @traced_from{HLRQ_LIBC_MQ_SEND_MQ_TIMEDSEND_01,
 *     HLRQ_LIBC_MQ_SEND_MQ_TIMEDSEND_03, HLRQ_LIBC_MQ_SEND_MQ_TIMEDSEND_04,
 *     HLRQ_LIBC_MQ_SEND_MQ_TIMEDSEND_05, HLRQ_LIBC_MQ_SEND_MQ_TIMEDSEND_06,
 *     HLRQ_LIBC_MQ_SEND_MQ_TIMEDSEND_07, HLRQ_LIBC_MQ_SEND_MQ_TIMEDSEND_08,
 *     HLRQ_LIBC_MQ_SEND_MQ_TIMEDSEND_10, HLRQ_LIBC_MQ_SEND_MQ_TIMEDSEND_11}
 * - @llrid{LLRQ_LIBC_MQ_SEND_MQ_TIMEDSEND_03}: If @p msg_prio is not less than
 *   @p{MQ_PRIO_MAX}, @p mq_timedsend() shall return the result of
 *   @p{__libc_result()} for @p{EINVAL} without calling @p{try_send()}.
 *   @traced_from{HLRQ_LIBC_MQ_SEND_MQ_TIMEDSEND_02}
 * - @llrid{LLRQ_LIBC_MQ_SEND_MQ_TIMEDSEND_04}: If @p try_send() returns
 *   @p{EINTR}, and @p interruptions of the calling thread is the same as at the
 *   start, @p mq_timedsend() shall call it again with the same arguments.
 *   @traced_from{HLRQ_LIBC_MQ_SEND_MQ_TIMEDSEND_09}
 *
 * @design
 * 1. Set @p self to the address of
 *    @p{posix_config_threads[kshd.current_thread_id]}.
 *    @llrref{LLRQ_LIBC_MQ_SEND_MQ_TIMEDSEND_01},
 *    @llrref{LLRQ_LIBC_MQ_SEND_MQ_TIMEDSEND_02},
 *    @llrref{LLRQ_LIBC_MQ_SEND_MQ_TIMEDSEND_04}
 * 2. Set @p before to @p{self->interruptions}.
 *    @llrref{LLRQ_LIBC_MQ_SEND_MQ_TIMEDSEND_01},
 *    @llrref{LLRQ_LIBC_MQ_SEND_MQ_TIMEDSEND_02},
 *    @llrref{LLRQ_LIBC_MQ_SEND_MQ_TIMEDSEND_04}
 * 3. Set @p{message.data} to @p{msg_ptr}, @p{message.buffer} to NULL,
 *    @p{message.length} to @p{msg_len}, @p{message.priority} to @p{msg_prio},
 *    @p{message.descriptor} to @p mqdes and @p{message.error} to @p{0}.
 *    @llrref{LLRQ_LIBC_MQ_SEND_MQ_TIMEDSEND_01}
 * 4. Set @p place to @p{0U}. @llrref{LLRQ_LIBC_MQ_SEND_MQ_TIMEDSEND_01}
 * 5. Set @p error to @p{EINVAL}. @llrref{LLRQ_LIBC_MQ_SEND_MQ_TIMEDSEND_03}
 * 6. If @p msg_prio is less than @p{(unsigned int) MQ_PRIO_MAX}:
 *    @llrref{LLRQ_LIBC_MQ_SEND_MQ_TIMEDSEND_01},
 *    @llrref{LLRQ_LIBC_MQ_SEND_MQ_TIMEDSEND_03}
 *    1. Repeat the following while @p error is equal to @p{EINTR} and
 *       @p{self->interruptions} is equal to @p before (at least once):
 *       @llrref{LLRQ_LIBC_MQ_SEND_MQ_TIMEDSEND_01},
 *       @llrref{LLRQ_LIBC_MQ_SEND_MQ_TIMEDSEND_02},
 *       @llrref{LLRQ_LIBC_MQ_SEND_MQ_TIMEDSEND_04}
 *       1. Call @p try_send() with the arguments @p{mqdes}, the address of
 *          @p{message}, @p{abstime}, the address of @p place and @p before, and
 *          store the result in @p error.
 * 7. Return @p{__libc_result(error)}.
 *    @llrref{LLRQ_LIBC_MQ_SEND_MQ_TIMEDSEND_02},
 *    @llrref{LLRQ_LIBC_MQ_SEND_MQ_TIMEDSEND_03}
 *
 * @calls
 * - try_send()
 * - `__libc_result()`
 */
int mq_timedsend(mqd_t mqdes, const char *msg_ptr, size_t msg_len,
                 unsigned int msg_prio, const struct timespec *abstime)
{
    const __libc_thread_t *self =
        &posix_config_threads[kshd.current_thread_id];
    const uint32_t before = self->interruptions;
    __libc_message_t message = {
        .data = msg_ptr,
        .buffer = NULL,
        .length = msg_len,
        .priority = msg_prio,
        .descriptor = mqdes,
        .error = 0
    };
    uint64_t place = 0U;
    int error = EINVAL;

    if (msg_prio < (unsigned int) MQ_PRIO_MAX) {
        // The function that handles a signal has run when try_send() returns.
        do {
            error = try_send(mqdes, &message, abstime, &place, before);
        } while ((error == EINTR) && (self->interruptions == before));
    }

    return __libc_result(error);
}

/**
 * @funcname mq_send
 *
 * @description
 * Sends a message to a message queue (POSIX.1-2024). If the queue is full, the
 * calling thread waits until there is room.
 *
 * @params
 * @table
 * @row{mqdes, mqd_t, [in] The descriptor of the message queue.}
 * @row{msg_ptr, const char *, [in] The message.}
 * @row{msg_len, size_t, [in] Its length in bytes. It can be 0.}
 * @row{msg_prio, unsigned int, [in] Its priority, less than @p{MQ_PRIO_MAX}.}
 * @endtable
 *
 * @return 0; -1 if there is an error, with its number in errno: those of
 *         mq_timedsend() but for ETIMEDOUT.
 *
 * @globals
 * None.
 *
 * @locals
 * None.
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_MQ_SEND_MQ_SEND_01}: If @p msg_prio is less than 32, the
 *   descriptor is open for sending, the message is not longer than the queue
 *   allows, and the queue is not full or gets room, @p mq_send() shall add the
 *   message to the queue with the priority @p msg_prio and return 0.
 *   @traced_from{SRQ_LIBC_MQ_010, SRQ_LIBC_MQ_012, SRQ_LIBC_MQ_016}
 *   @traces_to{LLRQ_LIBC_MQ_SEND_MQ_SEND_01}
 * - @hlrid{HLRQ_LIBC_MQ_SEND_MQ_SEND_02}: If @p msg_prio is 32 or more,
 *   @p mq_send() shall return -1 and store @p{EINVAL} in @p{errno}.
 *   @traced_from{SRQ_LIBC_MQ_010, SRQ_LIBC_ERRNO_003}
 *   @traces_to{LLRQ_LIBC_MQ_SEND_MQ_SEND_01}
 * - @hlrid{HLRQ_LIBC_MQ_SEND_MQ_SEND_03}: If @p mqdes is not a descriptor of a
 *   message queue that is open for sending, @p mq_send() shall return -1 and
 *   store @p{EBADF} in @p{errno}.
 *   @traced_from{SRQ_LIBC_MQ_007, SRQ_LIBC_MQ_010, SRQ_LIBC_ERRNO_003}
 *   @traces_to{LLRQ_LIBC_MQ_SEND_MQ_SEND_01}
 * - @hlrid{HLRQ_LIBC_MQ_SEND_MQ_SEND_04}: If the message is longer than the
 *   queue allows, @p mq_send() shall return -1 and store @p{EMSGSIZE} in
 *   @p{errno}.
 *   @traced_from{SRQ_LIBC_MQ_010, SRQ_LIBC_ERRNO_003}
 *   @traces_to{LLRQ_LIBC_MQ_SEND_MQ_SEND_01}
 * - @hlrid{HLRQ_LIBC_MQ_SEND_MQ_SEND_05}: If the queue is full and the
 *   descriptor has the flag @p{O_NONBLOCK}, @p mq_send() shall return -1 and
 *   store @p{EAGAIN} in @p{errno}.
 *   @traced_from{SRQ_LIBC_MQ_014, SRQ_LIBC_ERRNO_003}
 *   @traces_to{LLRQ_LIBC_MQ_SEND_MQ_SEND_01}
 * - @hlrid{HLRQ_LIBC_MQ_SEND_MQ_SEND_06}: If a function handles a signal in the
 *   calling thread while it waits, and the action of the signal has not the
 *   flag @p{SA_RESTART}, @p mq_send() shall return -1 and store @p{EINTR} in
 *   @p{errno}.
 *   @traced_from{SRQ_LIBC_SIGNAL_029, SRQ_LIBC_ERRNO_003}
 *   @traces_to{LLRQ_LIBC_MQ_SEND_MQ_SEND_01}
 * - @hlrid{HLRQ_LIBC_MQ_SEND_MQ_SEND_07}: If the calling thread would have to
 *   wait and may not, @p mq_send() shall return -1 and store @p{EDEADLK} in
 *   @p{errno}.
 *   @traced_from{SRQ_LIBC_MQ_012, SRQ_LIBC_ERRNO_003}
 *   @traces_to{LLRQ_LIBC_MQ_SEND_MQ_SEND_01}
 * - @hlrid{HLRQ_LIBC_MQ_SEND_MQ_SEND_08}: If another thread closes the
 *   descriptor while the calling one waits, @p mq_send() shall return -1 and
 *   store @p{EBADF} in @p{errno}, and the message does not come into the queue.
 *   @traced_from{SRQ_LIBC_MQ_028, SRQ_LIBC_ERRNO_003}
 *   @traces_to{LLRQ_LIBC_MQ_SEND_MQ_SEND_01}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_MQ_SEND_MQ_SEND_01}: @p mq_send() shall call
 *   @p mq_timedsend() once with its arguments and NULL for the time, and return
 *   the result.
 *   @traced_from{HLRQ_LIBC_MQ_SEND_MQ_SEND_01, HLRQ_LIBC_MQ_SEND_MQ_SEND_02,
 *     HLRQ_LIBC_MQ_SEND_MQ_SEND_03, HLRQ_LIBC_MQ_SEND_MQ_SEND_04,
 *     HLRQ_LIBC_MQ_SEND_MQ_SEND_05, HLRQ_LIBC_MQ_SEND_MQ_SEND_06,
 *     HLRQ_LIBC_MQ_SEND_MQ_SEND_07, HLRQ_LIBC_MQ_SEND_MQ_SEND_08}
 *
 * @design
 * 1. Return @p{mq_timedsend(mqdes, msg_ptr, msg_len, msg_prio, NULL)}.
 *    @llrref{LLRQ_LIBC_MQ_SEND_MQ_SEND_01}
 *
 * @calls
 * - mq_timedsend()
 */
int mq_send(mqd_t mqdes, const char *msg_ptr, size_t msg_len,
            unsigned int msg_prio)
{
    return mq_timedsend(mqdes, msg_ptr, msg_len, msg_prio, NULL);
}
