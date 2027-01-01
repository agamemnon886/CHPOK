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
 * Modified by Kirill Brazhnikov, 2027-01-01: the registration belongs to a
 * descriptor, which mq_close() can close.
 */

/*
	mq_notify() of libc: the partition is told once when a message comes to
	an empty message queue.

	A queue can have one signal on its way, for which there is always a
	place, and one call of a function that hasn't begun. Until the signal
	has reached a thread, or the call has begun, the partition counts as
	registered. So neither gets lost or mixed up with the next one.

	A registration ends when the descriptor that it was made with is
	closed.
*/

/*
	MISRA C:2025 Rule 21.5 deviation (this file): the notification of a
	message queue is a signal.
*/

/**
 * @file
 * mq_notify().
 */

#include <errno.h>
#include <mqueue.h>
#include <pthread.h>
#include <signal.h>
#include <stddef.h>
#include <msection.h>
#include <posix_config.h>
#include "../pthread/pthread_internal.h"
#include "../signal/signal_internal.h"
#include "mqueue_internal.h"

/**
 * @funcname reserve_notice
 *
 * @description
 * Finds out whether the partition can be registered at a message queue, and
 * lets no other thread register it in the meantime.
 *
 * @params
 * @table
 * @row{mqdes, mqd_t, [in] The descriptor of the message queue.}
 * @row{queue, __libc_queue_t **, [out] Where the message queue is stored.}
 * @endtable
 *
 * @return 0; EBADF if this isn't a descriptor of a message queue; EBUSY if the
 *         partition is registered already, or if its last signal or call is
 *         still on its way.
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
 * - @hlrid{HLRQ_LIBC_MQ_NOTIFY_RESERVE_NOTICE_01}: If @p mqdes is a descriptor
 *   of a message queue at which the partition is not registered, and no signal
 *   or call of this queue is on its way, @p reserve_notice() shall keep other
 *   threads from registering the partition, store the queue at @p queue and
 *   return 0.
 *   @traced_from{SRQ_LIBC_MQ_019, SRQ_LIBC_MQ_025}
 *   @traces_to{LLRQ_LIBC_MQ_NOTIFY_RESERVE_NOTICE_01}
 * - @hlrid{HLRQ_LIBC_MQ_NOTIFY_RESERVE_NOTICE_02}: If @p mqdes is not a
 *   descriptor of a message queue, @p reserve_notice() shall return @p{EBADF}.
 *   @traced_from{SRQ_LIBC_MQ_019}
 *   @traces_to{LLRQ_LIBC_MQ_NOTIFY_RESERVE_NOTICE_02}
 * - @hlrid{HLRQ_LIBC_MQ_NOTIFY_RESERVE_NOTICE_03}: If the partition is
 *   registered at the message queue, or another thread is registering it, or no
 *   thread has got the last signal of the queue yet, or the last call of a
 *   function for the queue has not begun yet, @p reserve_notice() shall return
 *   @p{EBUSY}.
 *   @traced_from{SRQ_LIBC_MQ_025}
 *   @traces_to{LLRQ_LIBC_MQ_NOTIFY_RESERVE_NOTICE_03}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_MQ_NOTIFY_RESERVE_NOTICE_01}: If @p{__libc_queue_find()}
 *   returns a use for @p{mqdes}, @p notice of its queue is
 *   @p{QUEUE_NOTICE_NONE} and @p calls of the @p notifier of the queue is 0,
 *   @p reserve_notice() shall set @p notice to @p{QUEUE_NOTICE_PREPARED} and
 *   @p notice_descriptor to @p{mqdes}, in the critical section
 *   @p{__libc_thread_section}, store the address of the queue at @p queue and
 *   return 0.
 *   @traced_from{HLRQ_LIBC_MQ_NOTIFY_RESERVE_NOTICE_01}
 * - @llrid{LLRQ_LIBC_MQ_NOTIFY_RESERVE_NOTICE_02}: If @p{__libc_queue_find()}
 *   returns NULL for @p{mqdes}, @p reserve_notice() shall return @p{EBADF}.
 *   @traced_from{HLRQ_LIBC_MQ_NOTIFY_RESERVE_NOTICE_02}
 * - @llrid{LLRQ_LIBC_MQ_NOTIFY_RESERVE_NOTICE_03}: If @p{__libc_queue_find()}
 *   returns a use, and @p notice of its queue is not @p{QUEUE_NOTICE_NONE} or
 *   @p calls of the @p notifier is greater than 0, @p reserve_notice() shall
 *   return @p{EBUSY} and leave the queue as it is.
 *   @traced_from{HLRQ_LIBC_MQ_NOTIFY_RESERVE_NOTICE_03}
 *
 * @design
 * 1. Set @p error to @p 0. @llrref{LLRQ_LIBC_MQ_NOTIFY_RESERVE_NOTICE_01}
 * 2. Call @p msection_enter() with the address of @p{__libc_thread_section}.
 *    @llrref{LLRQ_LIBC_MQ_NOTIFY_RESERVE_NOTICE_01}
 * 3. Set @p use to @p{__libc_queue_find(mqdes)}.
 *    @llrref{LLRQ_LIBC_MQ_NOTIFY_RESERVE_NOTICE_01},
 *    @llrref{LLRQ_LIBC_MQ_NOTIFY_RESERVE_NOTICE_02}
 * 4. If @p use is NULL: @llrref{LLRQ_LIBC_MQ_NOTIFY_RESERVE_NOTICE_02}
 *    1. Set @p error to @p{EBADF}.
 * 5. Otherwise, if @p{use->queue->notice} is not equal to
 *    @p{QUEUE_NOTICE_NONE}, or @p{use->queue->notifier.calls} is greater than
 *    @p{0U}: @llrref{LLRQ_LIBC_MQ_NOTIFY_RESERVE_NOTICE_03}
 *    1. Set @p error to @p{EBUSY}.
 * 6. Otherwise: @llrref{LLRQ_LIBC_MQ_NOTIFY_RESERVE_NOTICE_01}
 *    1. Set @p{use->queue->notice} to @p{QUEUE_NOTICE_PREPARED}.
 *    2. Set @p{use->queue->notice_descriptor} to @p mqdes.
 *    3. Set the pointer at @p queue to @p{use->queue}.
 * 7. Call @p msection_leave() with the address of @p{__libc_thread_section}.
 *    @llrref{LLRQ_LIBC_MQ_NOTIFY_RESERVE_NOTICE_01}
 * 8. Return @p error. @llrref{LLRQ_LIBC_MQ_NOTIFY_RESERVE_NOTICE_01},
 *    @llrref{LLRQ_LIBC_MQ_NOTIFY_RESERVE_NOTICE_02},
 *    @llrref{LLRQ_LIBC_MQ_NOTIFY_RESERVE_NOTICE_03}
 *
 * @calls
 * - msection_enter()
 * - `__libc_queue_find()`
 * - msection_leave()
 */
static int reserve_notice(mqd_t mqdes, __libc_queue_t **queue)
{
    const __libc_queue_use_t *use;
    int error = 0;

    msection_enter(&__libc_thread_section);
    use = __libc_queue_find(mqdes);
    if (use == NULL) {
        error = EBADF;
    } else if ((use->queue->notice != QUEUE_NOTICE_NONE) ||
               (use->queue->notifier.calls > 0U)) {
        error = EBUSY;
    } else {
        use->queue->notice = QUEUE_NOTICE_PREPARED;
        use->queue->notice_descriptor = mqdes;
        *queue = use->queue;
    }
    msection_leave(&__libc_thread_section);

    return error;
}

/**
 * @funcname request_notice
 *
 * @description
 * Registers the partition at a message queue. If a thread has to call a
 * function, the queue gets it first, outside the critical section of the
 * threads.
 *
 * @params
 * @table
 * @row{mqdes, mqd_t, [in] The descriptor of the message queue.}
 * @row{event, const struct sigevent *, [in] How the partition is told.}
 * @endtable
 *
 * @return 0; EINVAL if there is no such way; EBADF if this isn't a descriptor
 *         of a message queue, or if it is closed in the meantime; EBUSY if the
 *         partition is registered already, or if its last signal or call is
 *         still on its way; EAGAIN if there is no thread for the function.
 *
 * @globals
 * @table
 * @row{__libc_thread_section, msection_t, The critical section of the threads
 *   and of what they wait for}
 * @endtable
 *
 * @locals
 * @table
 * @row{attr, pthread_attr_t, The attributes of the thread}
 * @row{error, int, The number of the error, or 0}
 * @row{queue, __libc_queue_t *, The message queue}
 * @row{thread_attr, const pthread_attr_t *, The address of attr, or NULL if no
 *   thread is needed}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_MQ_NOTIFY_REQUEST_NOTICE_01}: If the library can do what
 *   @p event asks for, @p mqdes is a descriptor of a message queue, the
 *   partition can be registered there, and there is a thread if one is needed,
 *   @p request_notice() shall register the partition, so that it is told in
 *   this way when a message comes to the empty queue, and return 0.
 *   @traced_from{SRQ_LIBC_MQ_019, SRQ_LIBC_MQ_021, SRQ_LIBC_MQ_022,
 *     SRQ_LIBC_MQ_023}
 *   @traces_to{LLRQ_LIBC_MQ_NOTIFY_REQUEST_NOTICE_03,
 *     LLRQ_LIBC_MQ_NOTIFY_REQUEST_NOTICE_04}
 * - @hlrid{HLRQ_LIBC_MQ_NOTIFY_REQUEST_NOTICE_02}: If the library can not do
 *   what @p event asks for, @p request_notice() shall return @p{EINVAL}.
 *   @traced_from{SRQ_LIBC_MQ_019, SRQ_LIBC_MQ_021, SRQ_LIBC_MQ_022}
 *   @traces_to{LLRQ_LIBC_MQ_NOTIFY_REQUEST_NOTICE_01}
 * - @hlrid{HLRQ_LIBC_MQ_NOTIFY_REQUEST_NOTICE_03}: If the library can do what
 *   @p event asks for, and @p mqdes is not a descriptor of a message queue,
 *   @p request_notice() shall return @p{EBADF}.
 *   @traced_from{SRQ_LIBC_MQ_019}
 *   @traces_to{LLRQ_LIBC_MQ_NOTIFY_REQUEST_NOTICE_02}
 * - @hlrid{HLRQ_LIBC_MQ_NOTIFY_REQUEST_NOTICE_04}: If there is no thread for
 *   the function of @p event, @p request_notice() shall return the error of
 *   @p{__libc_notifier_provide()}, and the partition is not registered.
 *   @traced_from{SRQ_LIBC_MQ_022}
 *   @traces_to{LLRQ_LIBC_MQ_NOTIFY_REQUEST_NOTICE_05}
 * - @hlrid{HLRQ_LIBC_MQ_NOTIFY_REQUEST_NOTICE_05}: If the partition is
 *   registered at the message queue, or its last signal or call is still on its
 *   way, @p request_notice() shall return @p{EBUSY}.
 *   @traced_from{SRQ_LIBC_MQ_025}
 *   @traces_to{LLRQ_LIBC_MQ_NOTIFY_REQUEST_NOTICE_02}
 * - @hlrid{HLRQ_LIBC_MQ_NOTIFY_REQUEST_NOTICE_06}: If another thread closes the
 *   descriptor before the partition is registered, @p request_notice() shall
 *   return @p{EBADF}, and the partition is not registered.
 *   @traced_from{SRQ_LIBC_MQ_027}
 *   @traces_to{LLRQ_LIBC_MQ_NOTIFY_REQUEST_NOTICE_06}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_MQ_NOTIFY_REQUEST_NOTICE_01}: If
 *   @p{__libc_notifier_check()} returns false for @p event and the attributes
 *   that @p{__libc_notifier_attr()} gives for it, @p request_notice() shall
 *   return @p{EINVAL}.
 *   @traced_from{HLRQ_LIBC_MQ_NOTIFY_REQUEST_NOTICE_02}
 * - @llrid{LLRQ_LIBC_MQ_NOTIFY_REQUEST_NOTICE_02}: If
 *   @p{__libc_notifier_check()} returns true, @p request_notice() shall call
 *   @p reserve_notice() once with @p{mqdes}, and return its result if this is
 *   not 0.
 *   @traced_from{HLRQ_LIBC_MQ_NOTIFY_REQUEST_NOTICE_03,
 *     HLRQ_LIBC_MQ_NOTIFY_REQUEST_NOTICE_05}
 * - @llrid{LLRQ_LIBC_MQ_NOTIFY_REQUEST_NOTICE_03}: If @p reserve_notice()
 *   returns 0, and the attributes are not NULL, @p request_notice() shall call
 *   @p{__libc_notifier_provide()} once with the address of @p notifier of the
 *   queue and the attributes, outside the critical section.
 *   @traced_from{HLRQ_LIBC_MQ_NOTIFY_REQUEST_NOTICE_01}
 * - @llrid{LLRQ_LIBC_MQ_NOTIFY_REQUEST_NOTICE_04}: If @p reserve_notice()
 *   returns 0, @p{__libc_notifier_provide()} was not called or returns 0, and
 *   @p notice_descriptor of the queue is then equal to @p{mqdes},
 *   @p request_notice() shall set, in the critical section
 *   @p{__libc_thread_section}, in the queue: @p notify to @p{sigev_notify}; in
 *   @p{info}, @p si_signo to @p{sigev_signo}, @p si_code to @p{SI_MESGQ} and
 *   @p si_value to @p{sigev_value}; in @p{notifier}, @p function to
 *   @p sigev_notify_function and @p value to @p{sigev_value}; @p notice to
 *   @p{QUEUE_NOTICE_WANTED}, and return 0.
 *   @traced_from{HLRQ_LIBC_MQ_NOTIFY_REQUEST_NOTICE_01}
 * - @llrid{LLRQ_LIBC_MQ_NOTIFY_REQUEST_NOTICE_05}: If
 *   @p{__libc_notifier_provide()} returns another number, @p request_notice()
 *   shall set only @p notice of the queue, to @p{QUEUE_NOTICE_NONE}, and return
 *   this number.
 *   @traced_from{HLRQ_LIBC_MQ_NOTIFY_REQUEST_NOTICE_04}
 * - @llrid{LLRQ_LIBC_MQ_NOTIFY_REQUEST_NOTICE_06}: If @p reserve_notice()
 *   returns 0, @p{__libc_notifier_provide()} was not called or returns 0, and
 *   @p notice_descriptor of the queue is then not equal to @p{mqdes},
 *   @p request_notice() shall set only @p notice of the queue, to
 *   @p{QUEUE_NOTICE_NONE}, and return @p{EBADF}.
 *   @traced_from{HLRQ_LIBC_MQ_NOTIFY_REQUEST_NOTICE_06}
 *
 * @design
 * 1. Set @p thread_attr to @p{__libc_notifier_attr(event, &attr)}.
 *    @llrref{LLRQ_LIBC_MQ_NOTIFY_REQUEST_NOTICE_01},
 *    @llrref{LLRQ_LIBC_MQ_NOTIFY_REQUEST_NOTICE_03}
 * 2. Set @p queue to NULL. @llrref{LLRQ_LIBC_MQ_NOTIFY_REQUEST_NOTICE_02}
 * 3. Set @p error to @p{EINVAL}. @llrref{LLRQ_LIBC_MQ_NOTIFY_REQUEST_NOTICE_01}
 * 4. If @p{__libc_notifier_check(event, thread_attr)} is true:
 *    @llrref{LLRQ_LIBC_MQ_NOTIFY_REQUEST_NOTICE_02}
 *    1. Set @p error to @p{reserve_notice(mqdes, &queue)}.
 * 5. If @p error is equal to @p{0}:
 *    @llrref{LLRQ_LIBC_MQ_NOTIFY_REQUEST_NOTICE_02},
 *    @llrref{LLRQ_LIBC_MQ_NOTIFY_REQUEST_NOTICE_03},
 *    @llrref{LLRQ_LIBC_MQ_NOTIFY_REQUEST_NOTICE_04},
 *    @llrref{LLRQ_LIBC_MQ_NOTIFY_REQUEST_NOTICE_05},
 *    @llrref{LLRQ_LIBC_MQ_NOTIFY_REQUEST_NOTICE_06}
 *    1. If @p thread_attr is not NULL:
 *       @llrref{LLRQ_LIBC_MQ_NOTIFY_REQUEST_NOTICE_03}
 *       1. Set @p error to
 *          @p{__libc_notifier_provide(&queue->notifier, thread_attr)}.
 *    2. Call @p msection_enter() with the address of @p{__libc_thread_section}.
 *       @llrref{LLRQ_LIBC_MQ_NOTIFY_REQUEST_NOTICE_04},
 *       @llrref{LLRQ_LIBC_MQ_NOTIFY_REQUEST_NOTICE_05}
 *    3. If @p error is equal to @p{0}, and @p{queue->notice_descriptor} is not
 *       equal to @p{mqdes}: @llrref{LLRQ_LIBC_MQ_NOTIFY_REQUEST_NOTICE_06}
 *       1. Set @p error to @p{EBADF}.
 *    4. If @p error is equal to @p{0}:
 *       @llrref{LLRQ_LIBC_MQ_NOTIFY_REQUEST_NOTICE_04}
 *       1. Set @p{queue->notify} to @p{event->sigev_notify}.
 *       2. Set @p{queue->info.si_signo} to @p{event->sigev_signo}.
 *       3. Set @p{queue->info.si_code} to @p{SI_MESGQ}.
 *       4. Set @p{queue->info.si_value} to @p{event->sigev_value}.
 *       5. Set @p{queue->notifier.function} to
 *          @p{event->sigev_notify_function}.
 *       6. Set @p{queue->notifier.value} to @p{event->sigev_value}.
 *       7. Set @p{queue->notice} to @p{QUEUE_NOTICE_WANTED}.
 *    5. Otherwise: @llrref{LLRQ_LIBC_MQ_NOTIFY_REQUEST_NOTICE_05},
 *       @llrref{LLRQ_LIBC_MQ_NOTIFY_REQUEST_NOTICE_06}
 *       1. Set @p{queue->notice} to @p{QUEUE_NOTICE_NONE}.
 *    6. Call @p msection_leave() with the address of @p{__libc_thread_section}.
 *       @llrref{LLRQ_LIBC_MQ_NOTIFY_REQUEST_NOTICE_04},
 *       @llrref{LLRQ_LIBC_MQ_NOTIFY_REQUEST_NOTICE_05}
 * 6. Return @p error. @llrref{LLRQ_LIBC_MQ_NOTIFY_REQUEST_NOTICE_01},
 *    @llrref{LLRQ_LIBC_MQ_NOTIFY_REQUEST_NOTICE_02},
 *    @llrref{LLRQ_LIBC_MQ_NOTIFY_REQUEST_NOTICE_04},
 *    @llrref{LLRQ_LIBC_MQ_NOTIFY_REQUEST_NOTICE_05},
 *    @llrref{LLRQ_LIBC_MQ_NOTIFY_REQUEST_NOTICE_06}
 *
 * @calls
 * - `__libc_notifier_attr()`
 * - `__libc_notifier_check()`
 * - reserve_notice()
 * - `__libc_notifier_provide()`
 * - msection_enter()
 * - msection_leave()
 */
static int request_notice(mqd_t mqdes, const struct sigevent *event)
{
    pthread_attr_t attr;
    const pthread_attr_t *thread_attr = __libc_notifier_attr(event, &attr);
    __libc_queue_t *queue = NULL;
    int error = EINVAL;

    if (__libc_notifier_check(event, thread_attr)) {
        error = reserve_notice(mqdes, &queue);
    }
    if (error == 0) {
        if (thread_attr != NULL) {
            error = __libc_notifier_provide(&queue->notifier, thread_attr);
        }
        msection_enter(&__libc_thread_section);
        if ((error == 0) && (queue->notice_descriptor != mqdes)) {
            // mq_close() has closed the descriptor in the meantime.
            error = EBADF;
        }
        if (error == 0) {
            queue->notify = event->sigev_notify;
            queue->info.si_signo = event->sigev_signo;
            queue->info.si_code = SI_MESGQ;
            queue->info.si_value = event->sigev_value;
            queue->notifier.function = event->sigev_notify_function;
            queue->notifier.value = event->sigev_value;
            queue->notice = QUEUE_NOTICE_WANTED;
        } else {
            queue->notice = QUEUE_NOTICE_NONE;
        }
        msection_leave(&__libc_thread_section);
    }

    return error;
}

/**
 * @funcname cancel_notice
 *
 * @description
 * Lets the partition no longer be registered at a message queue. A signal or a
 * call that is on its way comes all the same.
 *
 * @params
 * @table
 * @row{mqdes, mqd_t, [in] The descriptor of the message queue.}
 * @endtable
 *
 * @return 0; EBADF if this isn't a descriptor of a message queue; EINVAL if the
 *         partition isn't registered there.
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
 * - @hlrid{HLRQ_LIBC_MQ_NOTIFY_CANCEL_NOTICE_01}: If @p mqdes is a descriptor
 *   of a message queue at which the partition is registered, @p cancel_notice()
 *   shall end this and return 0.
 *   @traced_from{SRQ_LIBC_MQ_024}
 *   @traces_to{LLRQ_LIBC_MQ_NOTIFY_CANCEL_NOTICE_01}
 * - @hlrid{HLRQ_LIBC_MQ_NOTIFY_CANCEL_NOTICE_02}: If @p mqdes is not a
 *   descriptor of a message queue, @p cancel_notice() shall return @p{EBADF}.
 *   @traced_from{SRQ_LIBC_MQ_024}
 *   @traces_to{LLRQ_LIBC_MQ_NOTIFY_CANCEL_NOTICE_02}
 * - @hlrid{HLRQ_LIBC_MQ_NOTIFY_CANCEL_NOTICE_03}: If the partition is not
 *   registered at the message queue, @p cancel_notice() shall return
 *   @p{EINVAL}.
 *   @traced_from{SRQ_LIBC_MQ_024}
 *   @traces_to{LLRQ_LIBC_MQ_NOTIFY_CANCEL_NOTICE_03}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_MQ_NOTIFY_CANCEL_NOTICE_01}: If @p{__libc_queue_find()}
 *   returns a use for @p mqdes and @p notice of its queue is
 *   @p{QUEUE_NOTICE_WANTED}, @p cancel_notice() shall set it to
 *   @p{QUEUE_NOTICE_NONE}, in the critical section @p{__libc_thread_section},
 *   and return 0.
 *   @traced_from{HLRQ_LIBC_MQ_NOTIFY_CANCEL_NOTICE_01}
 * - @llrid{LLRQ_LIBC_MQ_NOTIFY_CANCEL_NOTICE_02}: If @p{__libc_queue_find()}
 *   returns NULL for @p{mqdes}, @p cancel_notice() shall return @p{EBADF}.
 *   @traced_from{HLRQ_LIBC_MQ_NOTIFY_CANCEL_NOTICE_02}
 * - @llrid{LLRQ_LIBC_MQ_NOTIFY_CANCEL_NOTICE_03}: If @p{__libc_queue_find()}
 *   returns a use, and @p notice of its queue is not @p{QUEUE_NOTICE_WANTED},
 *   @p cancel_notice() shall leave it as it is and return @p{EINVAL}.
 *   @traced_from{HLRQ_LIBC_MQ_NOTIFY_CANCEL_NOTICE_03}
 *
 * @design
 * 1. Set @p error to @p 0. @llrref{LLRQ_LIBC_MQ_NOTIFY_CANCEL_NOTICE_01}
 * 2. Call @p msection_enter() with the address of @p{__libc_thread_section}.
 *    @llrref{LLRQ_LIBC_MQ_NOTIFY_CANCEL_NOTICE_01}
 * 3. Set @p use to @p{__libc_queue_find(mqdes)}.
 *    @llrref{LLRQ_LIBC_MQ_NOTIFY_CANCEL_NOTICE_01},
 *    @llrref{LLRQ_LIBC_MQ_NOTIFY_CANCEL_NOTICE_02}
 * 4. If @p use is NULL: @llrref{LLRQ_LIBC_MQ_NOTIFY_CANCEL_NOTICE_02}
 *    1. Set @p error to @p{EBADF}.
 * 5. Otherwise, if @p{use->queue->notice} is not equal to
 *    @p{QUEUE_NOTICE_WANTED}: @llrref{LLRQ_LIBC_MQ_NOTIFY_CANCEL_NOTICE_03}
 *    1. Set @p error to @p{EINVAL}.
 * 6. Otherwise: @llrref{LLRQ_LIBC_MQ_NOTIFY_CANCEL_NOTICE_01}
 *    1. Set @p{use->queue->notice} to @p{QUEUE_NOTICE_NONE}.
 * 7. Call @p msection_leave() with the address of @p{__libc_thread_section}.
 *    @llrref{LLRQ_LIBC_MQ_NOTIFY_CANCEL_NOTICE_01}
 * 8. Return @p error. @llrref{LLRQ_LIBC_MQ_NOTIFY_CANCEL_NOTICE_01},
 *    @llrref{LLRQ_LIBC_MQ_NOTIFY_CANCEL_NOTICE_02},
 *    @llrref{LLRQ_LIBC_MQ_NOTIFY_CANCEL_NOTICE_03}
 *
 * @calls
 * - msection_enter()
 * - `__libc_queue_find()`
 * - msection_leave()
 */
static int cancel_notice(mqd_t mqdes)
{
    const __libc_queue_use_t *use;
    int error = 0;

    msection_enter(&__libc_thread_section);
    use = __libc_queue_find(mqdes);
    if (use == NULL) {
        error = EBADF;
    } else if (use->queue->notice != QUEUE_NOTICE_WANTED) {
        error = EINVAL;
    } else {
        use->queue->notice = QUEUE_NOTICE_NONE;
    }
    msection_leave(&__libc_thread_section);

    return error;
}

/**
 * @funcname mq_notify
 *
 * @description
 * Registers the partition at a message queue: it is told once when a message
 * comes to the queue while this is empty and no thread waits for a message
 * (POSIX.1-2024). With NULL, it ends this.
 *
 * With SIGEV_THREAD, the queue has a thread that calls the function. It is one
 * of the threads of the application (Threads in config.xml), and it stays with
 * the queue: so it can not get another stack later.
 *
 * Until a thread has got the signal, or the call of the function has begun, the
 * partition can not be registered at the same queue again. So no notification
 * is lost. When mq_close() closes the descriptor, the registration ends.
 *
 * @params
 * @table
 * @row{mqdes, mqd_t, [in] The descriptor of the message queue.}
 * @row{notification, const struct sigevent *, [in] How the partition is told,
 *   or NULL.}
 * @endtable
 *
 * @return 0; -1 if there is an error, with its number in errno: EBADF if this
 *         isn't a descriptor of a message queue, or if it is closed in the
 *         meantime; EBUSY if the partition is registered already, or if its
 *         last signal or call is still on its way; EINVAL if there is no such
 *         way to tell it, or if notification is NULL and the partition isn't
 *         registered; EAGAIN if there is no thread for the function.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{error, int, The number of the error, or 0}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_MQ_NOTIFY_MQ_NOTIFY_01}: If @p notification is not NULL,
 *   the library can do what it asks for, the partition is not registered at the
 *   message queue of @p{mqdes}, none of its signals and calls is on its way,
 *   and there is a thread if a function is to be called, @p mq_notify() shall
 *   register the partition and return 0.
 *   @traced_from{SRQ_LIBC_MQ_019, SRQ_LIBC_MQ_021, SRQ_LIBC_MQ_022,
 *     SRQ_LIBC_MQ_023}
 *   @traces_to{LLRQ_LIBC_MQ_NOTIFY_MQ_NOTIFY_01}
 * - @hlrid{HLRQ_LIBC_MQ_NOTIFY_MQ_NOTIFY_02}: If @p notification is NULL and
 *   the partition is registered at the message queue of @p{mqdes},
 *   @p mq_notify() shall end this and return 0.
 *   @traced_from{SRQ_LIBC_MQ_024}
 *   @traces_to{LLRQ_LIBC_MQ_NOTIFY_MQ_NOTIFY_02}
 * - @hlrid{HLRQ_LIBC_MQ_NOTIFY_MQ_NOTIFY_03}: If @p mqdes is not a descriptor
 *   of a message queue, @p mq_notify() shall return -1 and store @p{EBADF} in
 *   @p{errno}, unless it stores @p{EINVAL} for @p{notification}.
 *   @traced_from{SRQ_LIBC_MQ_019, SRQ_LIBC_MQ_024, SRQ_LIBC_ERRNO_003}
 *   @traces_to{LLRQ_LIBC_MQ_NOTIFY_MQ_NOTIFY_01,
 *     LLRQ_LIBC_MQ_NOTIFY_MQ_NOTIFY_02}
 * - @hlrid{HLRQ_LIBC_MQ_NOTIFY_MQ_NOTIFY_04}: If @p notification is not NULL
 *   and asks for something that the library can not do, @p mq_notify() shall
 *   return -1 and store @p{EINVAL} in @p{errno}.
 *   @traced_from{SRQ_LIBC_MQ_019, SRQ_LIBC_MQ_021, SRQ_LIBC_MQ_022,
 *     SRQ_LIBC_ERRNO_003}
 *   @traces_to{LLRQ_LIBC_MQ_NOTIFY_MQ_NOTIFY_01}
 * - @hlrid{HLRQ_LIBC_MQ_NOTIFY_MQ_NOTIFY_05}: If @p notification is not NULL,
 *   and the partition is registered at the message queue already, or its last
 *   signal or call is still on its way, @p mq_notify() shall return -1 and
 *   store @p{EBUSY} in @p{errno}.
 *   @traced_from{SRQ_LIBC_MQ_025, SRQ_LIBC_ERRNO_003}
 *   @traces_to{LLRQ_LIBC_MQ_NOTIFY_MQ_NOTIFY_01}
 * - @hlrid{HLRQ_LIBC_MQ_NOTIFY_MQ_NOTIFY_06}: If @p notification asks for the
 *   call of a function, and the partition can have no other thread, or that of
 *   the message queue has another stack, @p mq_notify() shall return -1, store
 *   @p{EAGAIN} in @p errno and not register the partition.
 *   @traced_from{SRQ_LIBC_MQ_022, SRQ_LIBC_ERRNO_003}
 *   @traces_to{LLRQ_LIBC_MQ_NOTIFY_MQ_NOTIFY_01}
 * - @hlrid{HLRQ_LIBC_MQ_NOTIFY_MQ_NOTIFY_07}: If @p notification is NULL and
 *   the partition is not registered at the message queue, @p mq_notify() shall
 *   return -1 and store @p{EINVAL} in @p{errno}.
 *   @traced_from{SRQ_LIBC_MQ_024, SRQ_LIBC_ERRNO_003}
 *   @traces_to{LLRQ_LIBC_MQ_NOTIFY_MQ_NOTIFY_02}
 * - @hlrid{HLRQ_LIBC_MQ_NOTIFY_MQ_NOTIFY_08}: If another thread closes the
 *   descriptor before the partition is registered, @p mq_notify() shall return
 *   -1, store @p{EBADF} in @p errno and not register the partition.
 *   @traced_from{SRQ_LIBC_MQ_027, SRQ_LIBC_ERRNO_003}
 *   @traces_to{LLRQ_LIBC_MQ_NOTIFY_MQ_NOTIFY_01}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_MQ_NOTIFY_MQ_NOTIFY_01}: If @p notification is not NULL,
 *   @p mq_notify() shall call @p request_notice() once with @p mqdes and
 *   @p{notification}, and return the result of @p{__libc_result()} for its
 *   result.
 *   @traced_from{HLRQ_LIBC_MQ_NOTIFY_MQ_NOTIFY_01,
 *     HLRQ_LIBC_MQ_NOTIFY_MQ_NOTIFY_03, HLRQ_LIBC_MQ_NOTIFY_MQ_NOTIFY_04,
 *     HLRQ_LIBC_MQ_NOTIFY_MQ_NOTIFY_05, HLRQ_LIBC_MQ_NOTIFY_MQ_NOTIFY_06,
 *     HLRQ_LIBC_MQ_NOTIFY_MQ_NOTIFY_08}
 * - @llrid{LLRQ_LIBC_MQ_NOTIFY_MQ_NOTIFY_02}: If @p notification is NULL,
 *   @p mq_notify() shall call @p cancel_notice() once with @p{mqdes}, and
 *   return the result of @p{__libc_result()} for its result.
 *   @traced_from{HLRQ_LIBC_MQ_NOTIFY_MQ_NOTIFY_02,
 *     HLRQ_LIBC_MQ_NOTIFY_MQ_NOTIFY_03, HLRQ_LIBC_MQ_NOTIFY_MQ_NOTIFY_07}
 *
 * @design
 * 1. If @p notification is NULL: @llrref{LLRQ_LIBC_MQ_NOTIFY_MQ_NOTIFY_02}
 *    1. Set @p error to @p{cancel_notice(mqdes)}.
 * 2. Otherwise: @llrref{LLRQ_LIBC_MQ_NOTIFY_MQ_NOTIFY_01}
 *    1. Set @p error to @p{request_notice(mqdes, notification)}.
 * 3. Return @p{__libc_result(error)}.
 *    @llrref{LLRQ_LIBC_MQ_NOTIFY_MQ_NOTIFY_01},
 *    @llrref{LLRQ_LIBC_MQ_NOTIFY_MQ_NOTIFY_02}
 *
 * @calls
 * - cancel_notice()
 * - request_notice()
 * - `__libc_result()`
 */
int mq_notify(mqd_t mqdes, const struct sigevent *notification)
{
    int error;

    if (notification == NULL) {
        error = cancel_notice(mqdes);
    } else {
        error = request_notice(mqdes, notification);
    }

    return __libc_result(error);
}
