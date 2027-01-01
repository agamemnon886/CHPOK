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

/*
	How messages come into a message queue, and how threads wait at it.

	A message goes to the first thread that waits for one, without a stay in
	the queue. And a thread that waits for room doesn't put its message into
	the queue itself: the thread that makes room does it. So no other thread
	can take the message, or the room, in between.
*/

/*
	MISRA C:2025 Rule 21.5 deviation (this file): the notification of a
	message queue is a signal.

	MISRA C:2025 Rule 21.10 deviation (this file): a time limit is a struct
	timespec of <time.h>.
*/

/**
 * @file
 * What sending and receiving have in common for the message queues of libc.
 */

#include <errno.h>
#include <signal.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <string.h>
#include <time.h>
#include <kernel_shared_data.h>
#include <posix_config.h>
#include "../pthread/pthread_internal.h"
#include "../signal/signal_internal.h"
#include "mqueue_internal.h"

/**
 * @funcname insert_message
 *
 * @description
 * Puts a message into a message queue that isn't full. Called in the critical
 * section of the threads.
 *
 * @params
 * @table
 * @row{queue, __libc_queue_t *, [in,out] The message queue.}
 * @row{message, const __libc_message_t *, [in] The message, which fits in a
 *   place of the queue.}
 * @endtable
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{i, uint32_t, The index of a place}
 * @row{place, size_t, The index of the place for the message}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_QUEUE_INSERT_MESSAGE_01}: @p insert_message() shall store
 *   the message with its length and its priority in the queue, behind those
 *   that have come before.
 *   @traced_from{SRQ_LIBC_MQ_010, SRQ_LIBC_MQ_011}
 *   @traces_to{LLRQ_LIBC_QUEUE_INSERT_MESSAGE_01,
 *     LLRQ_LIBC_QUEUE_INSERT_MESSAGE_02}
 * - @hlrid{HLRQ_LIBC_QUEUE_INSERT_MESSAGE_02}: @p insert_message() shall leave
 *   the other messages of the queue as they are.
 *   @traced_from{SRQ_LIBC_MQ_010}
 *   @traces_to{LLRQ_LIBC_QUEUE_INSERT_MESSAGE_01}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_QUEUE_INSERT_MESSAGE_01}: @p insert_message() shall
 *   increment @p count and @p last_number of @p{queue}, and store
 *   @p{last_number}, and @p length and @p priority of @p{message}, in the last
 *   one of the first @p max_count elements of its @p places whose @p number is
 *   0.
 *   @traced_from{HLRQ_LIBC_QUEUE_INSERT_MESSAGE_01,
 *     HLRQ_LIBC_QUEUE_INSERT_MESSAGE_02}
 * - @llrid{LLRQ_LIBC_QUEUE_INSERT_MESSAGE_02}: @p insert_message() shall call
 *   @p memcpy() once to copy @p length bytes from @p data of @p message to the
 *   byte of @p data of @p queue whose index is that of this element times
 *   @p{max_size}.
 *   @traced_from{HLRQ_LIBC_QUEUE_INSERT_MESSAGE_01}
 *
 * @design
 * 1. Set @p place to @p{0U}. @llrref{LLRQ_LIBC_QUEUE_INSERT_MESSAGE_01}
 * 2. Set @p i to @p{0U}; then while @p i is less than @p{queue->max_count},
 *    repeat (after each pass: increment @p i):
 *    @llrref{LLRQ_LIBC_QUEUE_INSERT_MESSAGE_01}
 *    1. If @p{queue->places[i].number} is equal to @p{0U}:
 *       1. Set @p place to @p i.
 * 3. Increment @p{queue->count}. @llrref{LLRQ_LIBC_QUEUE_INSERT_MESSAGE_01}
 * 4. Increment @p{queue->last_number}.
 *    @llrref{LLRQ_LIBC_QUEUE_INSERT_MESSAGE_01}
 * 5. Set @p{queue->places[place].number} to @p{queue->last_number}.
 *    @llrref{LLRQ_LIBC_QUEUE_INSERT_MESSAGE_01}
 * 6. Set @p{queue->places[place].length} to @p{message->length}.
 *    @llrref{LLRQ_LIBC_QUEUE_INSERT_MESSAGE_01}
 * 7. Set @p{queue->places[place].priority} to @p{message->priority}.
 *    @llrref{LLRQ_LIBC_QUEUE_INSERT_MESSAGE_01}
 * 8. Call @p memcpy() with the arguments the address of
 *    @p{queue->data[place * queue->max_size]}, @p{message->data} and
 *    @p{message->length}, and discard the result.
 *    @llrref{LLRQ_LIBC_QUEUE_INSERT_MESSAGE_02}
 *
 * @calls
 * - memcpy()
 */
static void insert_message(__libc_queue_t *queue,
                           const __libc_message_t *message)
{
    size_t place = 0U;

    // The queue isn't full, so there is a free place.
    for (uint32_t i = 0U; i < queue->max_count; i++) {
        if (queue->places[i].number == 0U) {
            place = i;
        }
    }
    queue->count++;
    queue->last_number++;
    queue->places[place].number = queue->last_number;
    queue->places[place].length = message->length;
    queue->places[place].priority = message->priority;
    (void) memcpy(&queue->data[place * queue->max_size], message->data,
                  message->length);
}

/**
 * @funcname notify_partition
 *
 * @description
 * Tells the partition, which is registered, that a message has come to an empty
 * message queue: sends a signal, or lets a thread call a function. The
 * partition is no longer registered then.
 *
 * Called in the critical section of the threads. If a signal was sent, the
 * caller leaves the section with __libc_signal_leave().
 *
 * @params
 * @table
 * @row{queue, __libc_queue_t *, [in,out] The message queue.}
 * @endtable
 *
 * @return Whether a signal was sent.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{has_signal, bool, Whether a signal was sent}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_QUEUE_NOTIFY_PARTITION_01}: If the partition wants a
 *   signal, @p notify_partition() shall send it with the code @p{SI_MESGQ} and
 *   its value, and return true.
 *   @traced_from{SRQ_LIBC_MQ_021}
 *   @traces_to{LLRQ_LIBC_QUEUE_NOTIFY_PARTITION_01}
 * - @hlrid{HLRQ_LIBC_QUEUE_NOTIFY_PARTITION_02}: If the partition wants the
 *   call of a function, @p notify_partition() shall let the thread of the
 *   message queue call it once with its value, and return false.
 *   @traced_from{SRQ_LIBC_MQ_022}
 *   @traces_to{LLRQ_LIBC_QUEUE_NOTIFY_PARTITION_02}
 * - @hlrid{HLRQ_LIBC_QUEUE_NOTIFY_PARTITION_03}: If the partition wants
 *   neither, @p notify_partition() shall tell nobody and return false.
 *   @traced_from{SRQ_LIBC_MQ_023}
 *   @traces_to{LLRQ_LIBC_QUEUE_NOTIFY_PARTITION_03}
 * - @hlrid{HLRQ_LIBC_QUEUE_NOTIFY_PARTITION_04}: After that, no message shall
 *   let @p notify_partition() tell the partition anything, until @p mq_notify()
 *   registers it again.
 *   @traced_from{SRQ_LIBC_MQ_019, SRQ_LIBC_MQ_025}
 *   @traces_to{LLRQ_LIBC_QUEUE_NOTIFY_PARTITION_01,
 *     LLRQ_LIBC_QUEUE_NOTIFY_PARTITION_02, LLRQ_LIBC_QUEUE_NOTIFY_PARTITION_03}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_QUEUE_NOTIFY_PARTITION_01}: If @p notify of @p queue is
 *   @p{SIGEV_SIGNAL}, @p notify_partition() shall set its @p notice to
 *   @p{QUEUE_NOTICE_SENT}, then call @p{__libc_signal_send()} once with the
 *   address of its @p{info}, and return true.
 *   @traced_from{HLRQ_LIBC_QUEUE_NOTIFY_PARTITION_01,
 *     HLRQ_LIBC_QUEUE_NOTIFY_PARTITION_04}
 * - @llrid{LLRQ_LIBC_QUEUE_NOTIFY_PARTITION_02}: If @p notify of @p queue is
 *   @p{SIGEV_THREAD}, @p notify_partition() shall set its @p notice to
 *   @p{QUEUE_NOTICE_NONE}, call @p{__libc_notifier_call()} once with the
 *   address of its @p notifier and 1, and return false.
 *   @traced_from{HLRQ_LIBC_QUEUE_NOTIFY_PARTITION_02,
 *     HLRQ_LIBC_QUEUE_NOTIFY_PARTITION_04}
 * - @llrid{LLRQ_LIBC_QUEUE_NOTIFY_PARTITION_03}: If @p notify of @p queue is
 *   neither of them, @p notify_partition() shall set its @p notice to
 *   @p{QUEUE_NOTICE_NONE} and return false.
 *   @traced_from{HLRQ_LIBC_QUEUE_NOTIFY_PARTITION_03,
 *     HLRQ_LIBC_QUEUE_NOTIFY_PARTITION_04}
 *
 * @design
 * 1. Set @p has_signal to false. @llrref{LLRQ_LIBC_QUEUE_NOTIFY_PARTITION_02},
 *    @llrref{LLRQ_LIBC_QUEUE_NOTIFY_PARTITION_03}
 * 2. Set @p{queue->notice} to @p{QUEUE_NOTICE_NONE}.
 *    @llrref{LLRQ_LIBC_QUEUE_NOTIFY_PARTITION_02},
 *    @llrref{LLRQ_LIBC_QUEUE_NOTIFY_PARTITION_03}
 * 3. If @p{queue->notify} is equal to @p{SIGEV_SIGNAL}:
 *    @llrref{LLRQ_LIBC_QUEUE_NOTIFY_PARTITION_01}
 *    1. Set @p{queue->notice} to @p{QUEUE_NOTICE_SENT}.
 *    2. Call @p{__libc_signal_send()} with the address of @p{queue->info}, and
 *       discard the result.
 *    3. Set @p has_signal to true.
 * 4. Otherwise, if @p{queue->notify} is equal to @p{SIGEV_THREAD}:
 *    @llrref{LLRQ_LIBC_QUEUE_NOTIFY_PARTITION_02}
 *    1. Call @p{__libc_notifier_call()} with the arguments the address of
 *       @p{queue->notifier} and @p{1}.
 * 5. Return @p has_signal. @llrref{LLRQ_LIBC_QUEUE_NOTIFY_PARTITION_01},
 *    @llrref{LLRQ_LIBC_QUEUE_NOTIFY_PARTITION_02},
 *    @llrref{LLRQ_LIBC_QUEUE_NOTIFY_PARTITION_03}
 *
 * @calls
 * - `__libc_signal_send()`
 * - `__libc_notifier_call()`
 */
static bool notify_partition(__libc_queue_t *queue)
{
    bool has_signal = false;

    queue->notice = QUEUE_NOTICE_NONE;
    if (queue->notify == SIGEV_SIGNAL) {
        // Before the signal, which a thread may get at once.
        queue->notice = QUEUE_NOTICE_SENT;
        // The queue has a place for its signal: there is no error.
        (void) __libc_signal_send(&queue->info);
        has_signal = true;
    } else if (queue->notify == SIGEV_THREAD) {
        __libc_notifier_call(&queue->notifier, 1);
    } else {
        // SIGEV_NONE: nobody is told.
    }

    return has_signal;
}

/**
 * @funcname __libc_queue_add
 *
 * @description
 * Adds a message to a message queue that isn't full. If a thread waits for a
 * message, it gets this one, and the queue stays empty.
 *
 * Called in the critical section of the threads, which the caller then leaves
 * with __libc_queue_leave().
 *
 * @params
 * @table
 * @row{queue, __libc_queue_t *, [in,out] The message queue.}
 * @row{message, const __libc_message_t *, [in] The message, which isn't longer
 *   than the queue allows.}
 * @endtable
 *
 * @return Whether a signal was sent.
 *
 * @globals
 * @table
 * @row{posix_config_threads, __libc_thread_t[], What libc keeps for each
 *   thread}
 * @endtable
 *
 * @locals
 * @table
 * @row{has_signal, bool, Whether a signal was sent}
 * @row{received, __libc_message_t *, The message of the thread that gets it}
 * @row{receiver, const uint32_t, The ID of this thread, or PTHREAD_ID_NONE}
 * @row{was_empty, const bool, Whether the queue has had no message}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_QUEUE___LIBC_QUEUE_ADD_01}: If threads wait for a message
 *   of the queue, @p{__libc_queue_add()} shall give the message with its length
 *   and its priority to the one with the highest priority, and of several to
 *   that which has waited the longest, wake this thread, leave the queue empty
 *   and return false.
 *   @traced_from{SRQ_LIBC_MQ_015, SRQ_LIBC_MQ_020}
 *   @traces_to{LLRQ_LIBC_QUEUE___LIBC_QUEUE_ADD_01}
 * - @hlrid{HLRQ_LIBC_QUEUE___LIBC_QUEUE_ADD_02}: If no thread waits for a
 *   message of the queue, @p{__libc_queue_add()} shall put the message into the
 *   queue.
 *   @traced_from{SRQ_LIBC_MQ_010}
 *   @traces_to{LLRQ_LIBC_QUEUE___LIBC_QUEUE_ADD_02}
 * - @hlrid{HLRQ_LIBC_QUEUE___LIBC_QUEUE_ADD_03}: If no thread waits, the queue
 *   has been empty and the partition is registered at it for a signal,
 *   @p{__libc_queue_add()} shall send this signal and return true.
 *   @traced_from{SRQ_LIBC_MQ_019, SRQ_LIBC_MQ_021}
 *   @traces_to{LLRQ_LIBC_QUEUE___LIBC_QUEUE_ADD_03}
 * - @hlrid{HLRQ_LIBC_QUEUE___LIBC_QUEUE_ADD_04}: If no thread waits, and the
 *   queue has not been empty or the partition is not registered at it,
 *   @p{__libc_queue_add()} shall tell nobody and return false.
 *   @traced_from{SRQ_LIBC_MQ_019, SRQ_LIBC_MQ_024}
 *   @traces_to{LLRQ_LIBC_QUEUE___LIBC_QUEUE_ADD_04}
 * - @hlrid{HLRQ_LIBC_QUEUE___LIBC_QUEUE_ADD_05}: If no thread waits, the queue
 *   has been empty and the partition is registered at it for something else
 *   than a signal, @p{__libc_queue_add()} shall tell the partition in this way
 *   that a message has come, and return false.
 *   @traced_from{SRQ_LIBC_MQ_019, SRQ_LIBC_MQ_022, SRQ_LIBC_MQ_023}
 *   @traces_to{LLRQ_LIBC_QUEUE___LIBC_QUEUE_ADD_03}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_QUEUE___LIBC_QUEUE_ADD_01}: If @p{__libc_wake_first()}
 *   returns the ID of a thread for @p receivers of @p{queue},
 *   @p{__libc_queue_add()} shall copy @p length and @p priority of @p message
 *   to @p message of this element of @p{posix_config_threads}, call @p memcpy()
 *   once to copy the @p length bytes at its @p data to @p buffer there, and
 *   return false.
 *   @traced_from{HLRQ_LIBC_QUEUE___LIBC_QUEUE_ADD_01}
 * - @llrid{LLRQ_LIBC_QUEUE___LIBC_QUEUE_ADD_02}: If @p{__libc_wake_first()}
 *   returns @p{PTHREAD_ID_NONE}, @p{__libc_queue_add()} shall call
 *   @p insert_message() once with @p queue and @p{message}.
 *   @traced_from{HLRQ_LIBC_QUEUE___LIBC_QUEUE_ADD_02}
 * - @llrid{LLRQ_LIBC_QUEUE___LIBC_QUEUE_ADD_03}: If @p{__libc_wake_first()}
 *   returns @p{PTHREAD_ID_NONE}, @p count of @p queue was 0 and its @p notice
 *   is @p{QUEUE_NOTICE_WANTED}, @p{__libc_queue_add()} shall then call
 *   @p notify_partition() once with @p queue and return the result.
 *   @traced_from{HLRQ_LIBC_QUEUE___LIBC_QUEUE_ADD_03,
 *     HLRQ_LIBC_QUEUE___LIBC_QUEUE_ADD_05}
 * - @llrid{LLRQ_LIBC_QUEUE___LIBC_QUEUE_ADD_04}: If @p{__libc_wake_first()}
 *   returns @p{PTHREAD_ID_NONE}, and @p count of @p queue was not 0 or its
 *   @p notice is not @p{QUEUE_NOTICE_WANTED}, @p{__libc_queue_add()} shall
 *   return false.
 *   @traced_from{HLRQ_LIBC_QUEUE___LIBC_QUEUE_ADD_04}
 *
 * @design
 * 1. Set @p was_empty to whether @p{queue->count} is equal to @p{0U}.
 *    @llrref{LLRQ_LIBC_QUEUE___LIBC_QUEUE_ADD_03},
 *    @llrref{LLRQ_LIBC_QUEUE___LIBC_QUEUE_ADD_04}
 * 2. Set @p receiver to @p{__libc_wake_first(&queue->receivers)}.
 *    @llrref{LLRQ_LIBC_QUEUE___LIBC_QUEUE_ADD_01},
 *    @llrref{LLRQ_LIBC_QUEUE___LIBC_QUEUE_ADD_02}
 * 3. Set @p has_signal to false. @llrref{LLRQ_LIBC_QUEUE___LIBC_QUEUE_ADD_01},
 *    @llrref{LLRQ_LIBC_QUEUE___LIBC_QUEUE_ADD_04}
 * 4. If @p receiver is not equal to @p{PTHREAD_ID_NONE}:
 *    @llrref{LLRQ_LIBC_QUEUE___LIBC_QUEUE_ADD_01}
 *    1. Set @p received to @p{posix_config_threads[receiver].message}.
 *    2. Set @p{received->length} to @p{message->length}.
 *    3. Set @p{received->priority} to @p{message->priority}.
 *    4. Call @p memcpy() with the arguments @p{received->buffer},
 *       @p{message->data} and @p{message->length}, and discard the result.
 * 5. Otherwise: @llrref{LLRQ_LIBC_QUEUE___LIBC_QUEUE_ADD_02},
 *    @llrref{LLRQ_LIBC_QUEUE___LIBC_QUEUE_ADD_03},
 *    @llrref{LLRQ_LIBC_QUEUE___LIBC_QUEUE_ADD_04}
 *    1. Call @p insert_message() with the arguments @p queue and @p message.
 *       @llrref{LLRQ_LIBC_QUEUE___LIBC_QUEUE_ADD_02}
 *    2. If @p was_empty is true and @p{queue->notice} is equal to
 *       @p{QUEUE_NOTICE_WANTED}: @llrref{LLRQ_LIBC_QUEUE___LIBC_QUEUE_ADD_03},
 *       @llrref{LLRQ_LIBC_QUEUE___LIBC_QUEUE_ADD_04}
 *       1. Set @p has_signal to @p{notify_partition(queue)}.
 *          @llrref{LLRQ_LIBC_QUEUE___LIBC_QUEUE_ADD_03}
 * 6. Return @p has_signal. @llrref{LLRQ_LIBC_QUEUE___LIBC_QUEUE_ADD_01},
 *    @llrref{LLRQ_LIBC_QUEUE___LIBC_QUEUE_ADD_03},
 *    @llrref{LLRQ_LIBC_QUEUE___LIBC_QUEUE_ADD_04}
 *
 * @calls
 * - `__libc_wake_first()`
 * - memcpy()
 * - insert_message()
 * - notify_partition()
 */
bool __libc_queue_add(__libc_queue_t *queue, const __libc_message_t *message)
{
    const bool was_empty = queue->count == 0U;
    const uint32_t receiver = __libc_wake_first(&queue->receivers);
    bool has_signal = false;

    if (receiver != PTHREAD_ID_NONE) {
        // It goes on when the calling thread has left the section.
        __libc_message_t *received = posix_config_threads[receiver].message;

        received->length = message->length;
        received->priority = message->priority;
        (void) memcpy(received->buffer, message->data, message->length);
    } else {
        insert_message(queue, message);
        if (was_empty && (queue->notice == QUEUE_NOTICE_WANTED)) {
            has_signal = notify_partition(queue);
        }
    }

    return has_signal;
}

/**
 * @funcname __libc_queue_wait
 *
 * @description
 * Lets the calling thread wait at a message queue until another one has
 * received its message or has given it one, a time has come, a signal
 * interrupts it, or its descriptor is closed. Called in the critical section of
 * the threads, which the thread leaves while it waits.
 *
 * @params
 * @table
 * @row{waiting, unsigned int *, [in,out] How many threads wait for the same:
 *   @p receivers or @p senders of the queue.}
 * @row{use, const __libc_queue_use_t *, [in] What the descriptor of the queue
 *   is for.}
 * @row{message, __libc_message_t *, [in,out] The message that the thread sends,
 *   or the place for the one that it receives.}
 * @row{limit, const struct timespec *, [in] The time of CLOCK_REALTIME at which
 *   the wait ends, or NULL for none.}
 * @row{place, uint64_t *, [in,out] The place among the waiting threads, 0 at
 *   first.}
 * @row{before, uint32_t, [in] What @p interruptions of the calling thread was
 *   before: if it is another number now, a signal has come just before.}
 * @endtable
 *
 * @return 0; EAGAIN if the descriptor has the flag O_NONBLOCK; EINVAL if the
 *         time limit is none; ETIMEDOUT if the time has come; EINTR if a signal
 *         has come before; EDEADLK if the thread may not wait; EBADF if the
 *         descriptor was closed before.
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
 * @row{error, int, The number of the error, or 0}
 * @row{self, __libc_thread_t *, What libc keeps for the calling thread}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_QUEUE___LIBC_QUEUE_WAIT_01}: If the descriptor has not the
 *   flag @p{O_NONBLOCK}, @p{__libc_queue_wait()} shall wait until another
 *   thread has received the message of the calling one or has given it one, and
 *   then return 0.
 *   @traced_from{SRQ_LIBC_MQ_012, SRQ_LIBC_MQ_013}
 *   @traces_to{LLRQ_LIBC_QUEUE___LIBC_QUEUE_WAIT_04,
 *     LLRQ_LIBC_QUEUE___LIBC_QUEUE_WAIT_06}
 * - @hlrid{HLRQ_LIBC_QUEUE___LIBC_QUEUE_WAIT_02}: If the descriptor has the
 *   flag @p{O_NONBLOCK}, @p{__libc_queue_wait()} shall return @p{EAGAIN}
 *   without waiting.
 *   @traced_from{SRQ_LIBC_MQ_014}
 *   @traces_to{LLRQ_LIBC_QUEUE___LIBC_QUEUE_WAIT_01}
 * - @hlrid{HLRQ_LIBC_QUEUE___LIBC_QUEUE_WAIT_03}: If the descriptor has not
 *   this flag, and the nanoseconds of @p limit are less than 0 or not less than
 *   1000000000, @p{__libc_queue_wait()} shall return @p{EINVAL} without
 *   waiting.
 *   @traced_from{SRQ_LIBC_MQ_017, SRQ_LIBC_MQ_018}
 *   @traces_to{LLRQ_LIBC_QUEUE___LIBC_QUEUE_WAIT_02}
 * - @hlrid{HLRQ_LIBC_QUEUE___LIBC_QUEUE_WAIT_04}: If @p{CLOCK_REALTIME} reaches
 *   the time of @p limit before another thread has woken the calling one,
 *   @p{__libc_queue_wait()} shall return @p{ETIMEDOUT}.
 *   @traced_from{SRQ_LIBC_MQ_017, SRQ_LIBC_MQ_018}
 *   @traces_to{LLRQ_LIBC_QUEUE___LIBC_QUEUE_WAIT_04,
 *     LLRQ_LIBC_QUEUE___LIBC_QUEUE_WAIT_05}
 * - @hlrid{HLRQ_LIBC_QUEUE___LIBC_QUEUE_WAIT_05}: If a signal comes for the
 *   calling thread while it waits, or a function has handled one just before so
 *   that @p before is no longer the number of interruptions,
 *   @p{__libc_queue_wait()} shall return @p{EINTR}.
 *   @traced_from{SRQ_LIBC_SIGNAL_029}
 *   @traces_to{LLRQ_LIBC_QUEUE___LIBC_QUEUE_WAIT_03,
 *     LLRQ_LIBC_QUEUE___LIBC_QUEUE_WAIT_04,
 *     LLRQ_LIBC_QUEUE___LIBC_QUEUE_WAIT_05}
 * - @hlrid{HLRQ_LIBC_QUEUE___LIBC_QUEUE_WAIT_06}: If the calling thread would
 *   have to wait and may not, @p{__libc_queue_wait()} shall return @p{EDEADLK}.
 *   @traced_from{SRQ_LIBC_MQ_012, SRQ_LIBC_MQ_013}
 *   @traces_to{LLRQ_LIBC_QUEUE___LIBC_QUEUE_WAIT_04,
 *     LLRQ_LIBC_QUEUE___LIBC_QUEUE_WAIT_05}
 * - @hlrid{HLRQ_LIBC_QUEUE___LIBC_QUEUE_WAIT_07}: If the descriptor is closed
 *   while the calling thread waits, @p{__libc_queue_wait()} shall return
 *   @p{EBADF}.
 *   @traced_from{SRQ_LIBC_MQ_028}
 *   @traces_to{LLRQ_LIBC_QUEUE___LIBC_QUEUE_WAIT_06}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_QUEUE___LIBC_QUEUE_WAIT_01}: If @p is_nonblocking of
 *   @p use is true, @p{__libc_queue_wait()} shall return @p{EAGAIN}.
 *   @traced_from{HLRQ_LIBC_QUEUE___LIBC_QUEUE_WAIT_02}
 * - @llrid{LLRQ_LIBC_QUEUE___LIBC_QUEUE_WAIT_02}: If @p is_nonblocking of
 *   @p use is false and @p{__libc_is_limit()} returns false for @p{limit},
 *   @p{__libc_queue_wait()} shall return @p{EINVAL}.
 *   @traced_from{HLRQ_LIBC_QUEUE___LIBC_QUEUE_WAIT_03}
 * - @llrid{LLRQ_LIBC_QUEUE___LIBC_QUEUE_WAIT_03}: If @p is_nonblocking of
 *   @p use is false, @p{__libc_is_limit()} returns true for @p{limit}, and
 *   @p interruptions of the calling thread is not equal to @p{before},
 *   @p{__libc_queue_wait()} shall return @p{EINTR} without waiting.
 *   @traced_from{HLRQ_LIBC_QUEUE___LIBC_QUEUE_WAIT_05}
 * - @llrid{LLRQ_LIBC_QUEUE___LIBC_QUEUE_WAIT_04}: If @p is_nonblocking of
 *   @p use is false, @p{__libc_is_limit()} returns true for @p{limit}, and
 *   @p interruptions of the calling thread is equal to @p{before},
 *   @p{__libc_queue_wait()} shall set @p message of this element of
 *   @p{posix_config_threads} to @p message and call @p{__libc_wait()} once with
 *   @p{waiting}, @p{CLOCK_REALTIME}, @p limit and @p{place}.
 *   @traced_from{HLRQ_LIBC_QUEUE___LIBC_QUEUE_WAIT_01,
 *     HLRQ_LIBC_QUEUE___LIBC_QUEUE_WAIT_04,
 *     HLRQ_LIBC_QUEUE___LIBC_QUEUE_WAIT_05,
 *     HLRQ_LIBC_QUEUE___LIBC_QUEUE_WAIT_06}
 * - @llrid{LLRQ_LIBC_QUEUE___LIBC_QUEUE_WAIT_05}: If @p{__libc_wait()} returns
 *   another number than 0, @p{__libc_queue_wait()} shall return this number.
 *   @traced_from{HLRQ_LIBC_QUEUE___LIBC_QUEUE_WAIT_04,
 *     HLRQ_LIBC_QUEUE___LIBC_QUEUE_WAIT_05,
 *     HLRQ_LIBC_QUEUE___LIBC_QUEUE_WAIT_06}
 * - @llrid{LLRQ_LIBC_QUEUE___LIBC_QUEUE_WAIT_06}: If @p{__libc_wait()} returns
 *   0, @p{__libc_queue_wait()} shall return @p error of @p{message}.
 *   @traced_from{HLRQ_LIBC_QUEUE___LIBC_QUEUE_WAIT_01,
 *     HLRQ_LIBC_QUEUE___LIBC_QUEUE_WAIT_07}
 *
 * @design
 * 1. Set @p self to the address of
 *    @p{posix_config_threads[kshd.current_thread_id]}.
 *    @llrref{LLRQ_LIBC_QUEUE___LIBC_QUEUE_WAIT_03},
 *    @llrref{LLRQ_LIBC_QUEUE___LIBC_QUEUE_WAIT_04}
 * 2. If @p{use->is_nonblocking} is true:
 *    @llrref{LLRQ_LIBC_QUEUE___LIBC_QUEUE_WAIT_01}
 *    1. Set @p error to @p{EAGAIN}.
 * 3. Otherwise, if @p{__libc_is_limit(limit)} is false:
 *    @llrref{LLRQ_LIBC_QUEUE___LIBC_QUEUE_WAIT_02}
 *    1. Set @p error to @p{EINVAL}.
 * 4. Otherwise, if @p{self->interruptions} is not equal to @p{before}:
 *    @llrref{LLRQ_LIBC_QUEUE___LIBC_QUEUE_WAIT_03}
 *    1. Set @p error to @p{EINTR}.
 * 5. Otherwise: @llrref{LLRQ_LIBC_QUEUE___LIBC_QUEUE_WAIT_04},
 *    @llrref{LLRQ_LIBC_QUEUE___LIBC_QUEUE_WAIT_05},
 *    @llrref{LLRQ_LIBC_QUEUE___LIBC_QUEUE_WAIT_06}
 *    1. Set @p{self->message} to @p message.
 *       @llrref{LLRQ_LIBC_QUEUE___LIBC_QUEUE_WAIT_04}
 *    2. Call @p{__libc_wait()} with the arguments @p{waiting},
 *       @p{CLOCK_REALTIME}, @p limit and @p place, and store the result in
 *       @p error. @llrref{LLRQ_LIBC_QUEUE___LIBC_QUEUE_WAIT_04}
 *    3. If @p error is equal to @p{0}:
 *       @llrref{LLRQ_LIBC_QUEUE___LIBC_QUEUE_WAIT_05},
 *       @llrref{LLRQ_LIBC_QUEUE___LIBC_QUEUE_WAIT_06}
 *       1. Set @p error to @p{message->error}.
 *          @llrref{LLRQ_LIBC_QUEUE___LIBC_QUEUE_WAIT_06}
 * 6. Return @p error. @llrref{LLRQ_LIBC_QUEUE___LIBC_QUEUE_WAIT_01},
 *    @llrref{LLRQ_LIBC_QUEUE___LIBC_QUEUE_WAIT_02},
 *    @llrref{LLRQ_LIBC_QUEUE___LIBC_QUEUE_WAIT_03},
 *    @llrref{LLRQ_LIBC_QUEUE___LIBC_QUEUE_WAIT_05},
 *    @llrref{LLRQ_LIBC_QUEUE___LIBC_QUEUE_WAIT_06}
 *
 * @calls
 * - `__libc_is_limit()`
 * - `__libc_wait()`
 */
int __libc_queue_wait(unsigned int *waiting, const __libc_queue_use_t *use,
                      __libc_message_t *message, const struct timespec *limit,
                      uint64_t *place, uint32_t before)
{
    __libc_thread_t *self = &posix_config_threads[kshd.current_thread_id];
    int error;

    if (use->is_nonblocking) {
        error = EAGAIN;
    } else if (!__libc_is_limit(limit)) {
        error = EINVAL;
    } else if (self->interruptions != before) {
        // The signal has come after the last look at the number.
        error = EINTR;
    } else {
        self->message = message;
        error = __libc_wait(waiting, CLOCK_REALTIME, limit, place);
        if (error == 0) {
            // mq_close() wakes the thread, too.
            error = message->error;
        }
    }

    return error;
}
