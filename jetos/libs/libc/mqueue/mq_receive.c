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

// mq_receive() and mq_timedreceive() of libc.

/*
	MISRA C:2025 Rule 21.10 deviation (this file): a time limit is a struct
	timespec of <time.h>.
*/

/**
 * @file
 * mq_receive() and mq_timedreceive().
 */

#include <errno.h>
#include <mqueue.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <string.h>
#include <sys/types.h>
#include <time.h>
#include <kernel_shared_data.h>
#include <msection.h>
#include <posix_config.h>
#include "../pthread/pthread_internal.h"
#include "mqueue_internal.h"

/**
 * @funcname is_first
 *
 * @description
 * Tells whether the message in one place of a message queue is received before
 * that in another one: the one with the higher priority, and with the same
 * priority the one that has come earlier.
 *
 * @params
 * @table
 * @row{a, const __libc_queue_place_t *, [in] The one place.}
 * @row{b, const __libc_queue_place_t *, [in] The other place.}
 * @endtable
 *
 * @return true if the message in a comes first, or if only a has a message;
 *         false if not.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{result, bool, The answer}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_MQ_RECEIVE_IS_FIRST_01}: If the place @p a has a message,
 *   and the place @p b has none, or one with a lower priority, or one with the
 *   same priority that has come later, @p is_first() shall return true.
 *   @traced_from{SRQ_LIBC_MQ_011}
 *   @traces_to{LLRQ_LIBC_MQ_RECEIVE_IS_FIRST_02,
 *     LLRQ_LIBC_MQ_RECEIVE_IS_FIRST_03, LLRQ_LIBC_MQ_RECEIVE_IS_FIRST_04}
 * - @hlrid{HLRQ_LIBC_MQ_RECEIVE_IS_FIRST_02}: If the place @p a has no message,
 *   or the place @p b has one with a higher priority, or one with the same
 *   priority that has come earlier, @p is_first() shall return false.
 *   @traced_from{SRQ_LIBC_MQ_011}
 *   @traces_to{LLRQ_LIBC_MQ_RECEIVE_IS_FIRST_01,
 *     LLRQ_LIBC_MQ_RECEIVE_IS_FIRST_03, LLRQ_LIBC_MQ_RECEIVE_IS_FIRST_04}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_MQ_RECEIVE_IS_FIRST_01}: If @p number of @p a is 0,
 *   @p is_first() shall return false.
 *   @traced_from{HLRQ_LIBC_MQ_RECEIVE_IS_FIRST_02}
 * - @llrid{LLRQ_LIBC_MQ_RECEIVE_IS_FIRST_02}: If @p number of @p a is not 0 and
 *   @p number of @p b is 0, @p is_first() shall return true.
 *   @traced_from{HLRQ_LIBC_MQ_RECEIVE_IS_FIRST_01}
 * - @llrid{LLRQ_LIBC_MQ_RECEIVE_IS_FIRST_03}: If @p number of both is not 0 and
 *   their @p priority is not the same, @p is_first() shall return true if that
 *   of @p a is greater, and false if it is less.
 *   @traced_from{HLRQ_LIBC_MQ_RECEIVE_IS_FIRST_01,
 *     HLRQ_LIBC_MQ_RECEIVE_IS_FIRST_02}
 * - @llrid{LLRQ_LIBC_MQ_RECEIVE_IS_FIRST_04}: If @p number of both is not 0 and
 *   their @p priority is the same, @p is_first() shall return true if @p number
 *   of @p a is less than that of @p{b}, and false if it is not.
 *   @traced_from{HLRQ_LIBC_MQ_RECEIVE_IS_FIRST_01,
 *     HLRQ_LIBC_MQ_RECEIVE_IS_FIRST_02}
 *
 * @design
 * 1. Set @p result to @p{a->number != 0U}.
 *    @llrref{LLRQ_LIBC_MQ_RECEIVE_IS_FIRST_01},
 *    @llrref{LLRQ_LIBC_MQ_RECEIVE_IS_FIRST_02}
 * 2. If @p result is true and @p{b->number} is not equal to @p{0U}:
 *    @llrref{LLRQ_LIBC_MQ_RECEIVE_IS_FIRST_02},
 *    @llrref{LLRQ_LIBC_MQ_RECEIVE_IS_FIRST_03},
 *    @llrref{LLRQ_LIBC_MQ_RECEIVE_IS_FIRST_04}
 *    1. Set @p result to @p{a->priority > b->priority}.
 *       @llrref{LLRQ_LIBC_MQ_RECEIVE_IS_FIRST_03}
 *    2. If @p{a->priority} is equal to @p{b->priority}:
 *       @llrref{LLRQ_LIBC_MQ_RECEIVE_IS_FIRST_04}
 *       1. Set @p result to @p{a->number < b->number}.
 * 3. Return @p result. @llrref{LLRQ_LIBC_MQ_RECEIVE_IS_FIRST_01},
 *    @llrref{LLRQ_LIBC_MQ_RECEIVE_IS_FIRST_02},
 *    @llrref{LLRQ_LIBC_MQ_RECEIVE_IS_FIRST_03},
 *    @llrref{LLRQ_LIBC_MQ_RECEIVE_IS_FIRST_04}
 *
 * @calls
 * None.
 */
static bool is_first(const __libc_queue_place_t *a,
                     const __libc_queue_place_t *b)
{
    bool result = a->number != 0U;

    if (result && (b->number != 0U)) {
        result = a->priority > b->priority;
        if (a->priority == b->priority) {
            result = a->number < b->number;
        }
    }

    return result;
}

/**
 * @funcname remove_message
 *
 * @description
 * Takes the oldest one of the messages with the highest priority out of a
 * message queue that isn't empty. Called in the critical section of the
 * threads.
 *
 * @params
 * @table
 * @row{queue, __libc_queue_t *, [in,out] The message queue.}
 * @row{message, __libc_message_t *, [in,out] The place for the message, whose
 *   buffer has room for it.}
 * @endtable
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{first, size_t, The index of the place whose message comes first}
 * @row{i, uint32_t, The index of a place}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_MQ_RECEIVE_REMOVE_MESSAGE_01}: @p remove_message() shall
 *   store the oldest one of the messages with the highest priority in the
 *   queue, its length and its priority at @p message, and remove it from the
 *   queue.
 *   @traced_from{SRQ_LIBC_MQ_011}
 *   @traces_to{LLRQ_LIBC_MQ_RECEIVE_REMOVE_MESSAGE_01,
 *     LLRQ_LIBC_MQ_RECEIVE_REMOVE_MESSAGE_02}
 * - @hlrid{HLRQ_LIBC_MQ_RECEIVE_REMOVE_MESSAGE_02}: @p remove_message() shall
 *   leave the other messages of the queue as they are.
 *   @traced_from{SRQ_LIBC_MQ_011}
 *   @traces_to{LLRQ_LIBC_MQ_RECEIVE_REMOVE_MESSAGE_02}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_MQ_RECEIVE_REMOVE_MESSAGE_01}: @p remove_message() shall
 *   copy @p length and @p priority of that one of the first @p max_count
 *   elements of @p places of @p queue for which @p is_first() returns true with
 *   each other one that has a message, to @p{message}, and call @p memcpy()
 *   once to copy @p length bytes to its @p buffer from the byte of @p data of
 *   @p queue whose index is that of the element times @p{max_size}.
 *   @traced_from{HLRQ_LIBC_MQ_RECEIVE_REMOVE_MESSAGE_01}
 * - @llrid{LLRQ_LIBC_MQ_RECEIVE_REMOVE_MESSAGE_02}: @p remove_message() shall
 *   then set @p number of this element to 0, decrement @p count of @p queue and
 *   change nothing else in it.
 *   @traced_from{HLRQ_LIBC_MQ_RECEIVE_REMOVE_MESSAGE_01,
 *     HLRQ_LIBC_MQ_RECEIVE_REMOVE_MESSAGE_02}
 *
 * @design
 * 1. Set @p first to @p{0U}. @llrref{LLRQ_LIBC_MQ_RECEIVE_REMOVE_MESSAGE_01}
 * 2. Set @p i to @p{1U}; then while @p i is less than @p{queue->max_count},
 *    repeat (after each pass: increment @p i):
 *    @llrref{LLRQ_LIBC_MQ_RECEIVE_REMOVE_MESSAGE_01}
 *    1. If @p{is_first(&queue->places[i], &queue->places[first])} is true:
 *       1. Set @p first to @p i.
 * 3. Set @p{message->length} to @p{queue->places[first].length}.
 *    @llrref{LLRQ_LIBC_MQ_RECEIVE_REMOVE_MESSAGE_01}
 * 4. Set @p{message->priority} to @p{queue->places[first].priority}.
 *    @llrref{LLRQ_LIBC_MQ_RECEIVE_REMOVE_MESSAGE_01}
 * 5. Call @p memcpy() with the arguments @p{message->buffer}, the address of
 *    @p{queue->data[first * queue->max_size]} and @p{message->length}, and
 *    discard the result. @llrref{LLRQ_LIBC_MQ_RECEIVE_REMOVE_MESSAGE_01}
 * 6. Set @p{queue->places[first].number} to @p{0U}.
 *    @llrref{LLRQ_LIBC_MQ_RECEIVE_REMOVE_MESSAGE_02}
 * 7. Decrement @p{queue->count}.
 *    @llrref{LLRQ_LIBC_MQ_RECEIVE_REMOVE_MESSAGE_02}
 *
 * @calls
 * - is_first()
 * - memcpy()
 */
static void remove_message(__libc_queue_t *queue, __libc_message_t *message)
{
    size_t first = 0U;

    for (uint32_t i = 1U; i < queue->max_count; i++) {
        if (is_first(&queue->places[i], &queue->places[first])) {
            first = i;
        }
    }
    message->length = queue->places[first].length;
    message->priority = queue->places[first].priority;
    (void) memcpy(message->buffer, &queue->data[first * queue->max_size],
                  message->length);
    queue->places[first].number = 0U;
    queue->count--;
}

/**
 * @funcname try_receive
 *
 * @description
 * Receives a message from a message queue, or lets the calling thread wait
 * until another one has given it a message, a time has come or a signal
 * interrupts it. A function has handled this signal when try_receive() returns.
 *
 * @params
 * @table
 * @row{mqdes, mqd_t, [in] The descriptor of the message queue.}
 * @row{message, __libc_message_t *, [in,out] The place for the message, with
 *   the length of its buffer.}
 * @row{limit, const struct timespec *, [in] The time of CLOCK_REALTIME at which
 *   the wait ends, or NULL for none.}
 * @row{place, uint64_t *, [in,out] The place among the waiting threads, 0 at
 *   first.}
 * @row{before, uint32_t, [in] What @p interruptions of the calling thread was
 *   before: if it is another number now, a signal has come just before.}
 * @endtable
 *
 * @return 0; EBADF if this isn't a descriptor of a message queue that is open
 *         for receiving; EMSGSIZE if the buffer is too short for the longest
 *         message; if the queue is empty, the result of __libc_queue_wait().
 *
 * @globals
 * @table
 * @row{posix_config_threads, __libc_thread_t[], What libc keeps for each
 *   thread}
 * @row{__libc_thread_section, msection_t, The critical section of the threads
 *   and of what they wait for}
 * @endtable
 *
 * @locals
 * @table
 * @row{error, int, The number of the error, or 0}
 * @row{has_signal, bool, Whether a signal was sent}
 * @row{sender, uint32_t, The ID of the thread whose message gets the room, or
 *   PTHREAD_ID_NONE}
 * @row{use, const __libc_queue_use_t *, What the descriptor is for}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_MQ_RECEIVE_TRY_RECEIVE_01}: If the descriptor is open for
 *   receiving, the buffer is long enough and the queue is not empty,
 *   @p try_receive() shall move the message that comes first from the queue to
 *   @p message and return 0.
 *   @traced_from{SRQ_LIBC_MQ_011}
 *   @traces_to{LLRQ_LIBC_MQ_RECEIVE_TRY_RECEIVE_03,
 *     LLRQ_LIBC_MQ_RECEIVE_TRY_RECEIVE_06}
 * - @hlrid{HLRQ_LIBC_MQ_RECEIVE_TRY_RECEIVE_02}: If threads wait for room in
 *   this queue, @p try_receive() shall then add to the queue the message of the
 *   one with the highest priority, and of several that which has waited the
 *   longest, and wake this thread.
 *   @traced_from{SRQ_LIBC_MQ_016, SRQ_LIBC_MQ_019}
 *   @traces_to{LLRQ_LIBC_MQ_RECEIVE_TRY_RECEIVE_04}
 * - @hlrid{HLRQ_LIBC_MQ_RECEIVE_TRY_RECEIVE_03}: If the descriptor is open for
 *   receiving, the buffer is long enough and the queue is empty,
 *   @p try_receive() shall wait until another thread gives the calling one a
 *   message, and then return 0.
 *   @traced_from{SRQ_LIBC_MQ_013}
 *   @traces_to{LLRQ_LIBC_MQ_RECEIVE_TRY_RECEIVE_05,
 *     LLRQ_LIBC_MQ_RECEIVE_TRY_RECEIVE_06}
 * - @hlrid{HLRQ_LIBC_MQ_RECEIVE_TRY_RECEIVE_04}: If @p mqdes is not a
 *   descriptor of a message queue that is open for receiving, @p try_receive()
 *   shall return @p{EBADF}.
 *   @traced_from{SRQ_LIBC_MQ_007, SRQ_LIBC_MQ_011}
 *   @traces_to{LLRQ_LIBC_MQ_RECEIVE_TRY_RECEIVE_01}
 * - @hlrid{HLRQ_LIBC_MQ_RECEIVE_TRY_RECEIVE_05}: If the descriptor is open for
 *   receiving and the buffer is shorter than the longest message that the queue
 *   allows, @p try_receive() shall return @p{EMSGSIZE}, and the message stays
 *   in the queue.
 *   @traced_from{SRQ_LIBC_MQ_011}
 *   @traces_to{LLRQ_LIBC_MQ_RECEIVE_TRY_RECEIVE_02}
 * - @hlrid{HLRQ_LIBC_MQ_RECEIVE_TRY_RECEIVE_06}: If the queue is empty and the
 *   thread does not wait, or its wait ends before it gets a message,
 *   @p try_receive() shall return the number of the error that says why.
 *   @traced_from{SRQ_LIBC_MQ_013, SRQ_LIBC_MQ_014, SRQ_LIBC_MQ_018,
 *     SRQ_LIBC_MQ_028, SRQ_LIBC_SIGNAL_029}
 *   @traces_to{LLRQ_LIBC_MQ_RECEIVE_TRY_RECEIVE_05}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_MQ_RECEIVE_TRY_RECEIVE_01}: If @p{__libc_queue_find()}
 *   returns NULL for @p{mqdes}, or a use whose @p may_receive is false,
 *   @p try_receive() shall return @p{EBADF}.
 *   @traced_from{HLRQ_LIBC_MQ_RECEIVE_TRY_RECEIVE_04}
 * - @llrid{LLRQ_LIBC_MQ_RECEIVE_TRY_RECEIVE_02}: If @p may_receive of the use
 *   is true and @p length of @p message is less than @p max_size of its queue,
 *   @p try_receive() shall return @p{EMSGSIZE}.
 *   @traced_from{HLRQ_LIBC_MQ_RECEIVE_TRY_RECEIVE_05}
 * - @llrid{LLRQ_LIBC_MQ_RECEIVE_TRY_RECEIVE_03}: If @p may_receive is true,
 *   @p length is not less than @p{max_size}, and @p count of the queue is
 *   greater than 0, @p try_receive() shall call @p remove_message() once with
 *   the queue and @p{message}, and return 0.
 *   @traced_from{HLRQ_LIBC_MQ_RECEIVE_TRY_RECEIVE_01}
 * - @llrid{LLRQ_LIBC_MQ_RECEIVE_TRY_RECEIVE_04}: If and only if
 *   @p remove_message() was called and @p{__libc_wake_first()} then returns the
 *   ID of a thread for @p senders of the queue, @p try_receive() shall call
 *   @p{__libc_queue_add()} once with the queue and @p message of this element
 *   of @p{posix_config_threads}.
 *   @traced_from{HLRQ_LIBC_MQ_RECEIVE_TRY_RECEIVE_02}
 * - @llrid{LLRQ_LIBC_MQ_RECEIVE_TRY_RECEIVE_05}: If @p may_receive is true,
 *   @p length is not less than @p{max_size}, and @p count of the queue is 0,
 *   @p try_receive() shall call @p{__libc_queue_wait()} once with the address
 *   of @p receivers of the queue, the use, @p{message}, @p{limit}, @p place and
 *   @p{before}, and return the result.
 *   @traced_from{HLRQ_LIBC_MQ_RECEIVE_TRY_RECEIVE_03,
 *     HLRQ_LIBC_MQ_RECEIVE_TRY_RECEIVE_06}
 * - @llrid{LLRQ_LIBC_MQ_RECEIVE_TRY_RECEIVE_06}: @p try_receive() shall do all
 *   this between one call of @p msection_enter() with @p{__libc_thread_section}
 *   and one of @p{__libc_queue_leave()}, which gets the result of
 *   @p{__libc_queue_add()}, or false if this was not called.
 *   @traced_from{HLRQ_LIBC_MQ_RECEIVE_TRY_RECEIVE_01,
 *     HLRQ_LIBC_MQ_RECEIVE_TRY_RECEIVE_03}
 *
 * @design
 * 1. Set @p has_signal to false. @llrref{LLRQ_LIBC_MQ_RECEIVE_TRY_RECEIVE_06}
 * 2. Set @p error to @p 0. @llrref{LLRQ_LIBC_MQ_RECEIVE_TRY_RECEIVE_03}
 * 3. Call @p msection_enter() with the address of @p{__libc_thread_section}.
 *    @llrref{LLRQ_LIBC_MQ_RECEIVE_TRY_RECEIVE_06}
 * 4. Set @p use to @p{__libc_queue_find(mqdes)}.
 *    @llrref{LLRQ_LIBC_MQ_RECEIVE_TRY_RECEIVE_01}
 * 5. If @p use is NULL or @p{use->may_receive} is false:
 *    @llrref{LLRQ_LIBC_MQ_RECEIVE_TRY_RECEIVE_01}
 *    1. Set @p error to @p{EBADF}.
 * 6. Otherwise, if @p{message->length} is less than @p{use->queue->max_size}:
 *    @llrref{LLRQ_LIBC_MQ_RECEIVE_TRY_RECEIVE_02}
 *    1. Set @p error to @p{EMSGSIZE}.
 * 7. Otherwise, if @p{use->queue->count} is greater than @p{0U}:
 *    @llrref{LLRQ_LIBC_MQ_RECEIVE_TRY_RECEIVE_03},
 *    @llrref{LLRQ_LIBC_MQ_RECEIVE_TRY_RECEIVE_04}
 *    1. Call @p remove_message() with the arguments @p{use->queue} and
 *       @p message. @llrref{LLRQ_LIBC_MQ_RECEIVE_TRY_RECEIVE_03}
 *    2. Set @p sender to @p{__libc_wake_first(&use->queue->senders)}.
 *       @llrref{LLRQ_LIBC_MQ_RECEIVE_TRY_RECEIVE_04}
 *    3. If @p sender is not equal to @p{PTHREAD_ID_NONE}:
 *       @llrref{LLRQ_LIBC_MQ_RECEIVE_TRY_RECEIVE_04}
 *       1. Call @p{__libc_queue_add()} with the arguments @p{use->queue} and
 *          @p{posix_config_threads[sender].message}, and store the result in
 *          @p has_signal.
 * 8. Otherwise: @llrref{LLRQ_LIBC_MQ_RECEIVE_TRY_RECEIVE_05}
 *    1. Call @p{__libc_queue_wait()} with the arguments the address of
 *       @p{use->queue->receivers}, @p{use}, @p{message}, @p{limit}, @p place
 *       and @p before, and store the result in @p error.
 * 9. Call @p{__libc_queue_leave()} with the argument @p has_signal.
 *    @llrref{LLRQ_LIBC_MQ_RECEIVE_TRY_RECEIVE_06}
 * 10. Return @p error. @llrref{LLRQ_LIBC_MQ_RECEIVE_TRY_RECEIVE_01},
 *     @llrref{LLRQ_LIBC_MQ_RECEIVE_TRY_RECEIVE_02},
 *     @llrref{LLRQ_LIBC_MQ_RECEIVE_TRY_RECEIVE_03},
 *     @llrref{LLRQ_LIBC_MQ_RECEIVE_TRY_RECEIVE_05}
 *
 * @calls
 * - msection_enter()
 * - `__libc_queue_find()`
 * - remove_message()
 * - `__libc_wake_first()`
 * - `__libc_queue_add()`
 * - `__libc_queue_wait()`
 * - `__libc_queue_leave()`
 */
static int try_receive(mqd_t mqdes, __libc_message_t *message,
                       const struct timespec *limit, uint64_t *place,
                       uint32_t before)
{
    const __libc_queue_use_t *use;
    bool has_signal = false;
    int error = 0;

    msection_enter(&__libc_thread_section);
    use = __libc_queue_find(mqdes);
    if ((use == NULL) || !use->may_receive) {
        error = EBADF;
    } else if (message->length < use->queue->max_size) {
        error = EMSGSIZE;
    } else if (use->queue->count > 0U) {
        uint32_t sender;

        remove_message(use->queue, message);
        // There is room for the message of a thread that waits.
        sender = __libc_wake_first(&use->queue->senders);
        if (sender != PTHREAD_ID_NONE) {
            has_signal = __libc_queue_add(use->queue,
                                          posix_config_threads[sender].message);
        }
    } else {
        // The thread that sends a message gives it to this one.
        error = __libc_queue_wait(&use->queue->receivers, use, message, limit,
                                  place, before);
    }
    __libc_queue_leave(has_signal);

    return error;
}

/**
 * @funcname mq_timedreceive
 *
 * @description
 * Receives the oldest one of the messages with the highest priority from a
 * message queue (POSIX.1-2024). If the queue is empty, the calling thread waits
 * for a message, but not longer than until a time of CLOCK_REALTIME.
 *
 * If a signal interrupts the thread, it waits again after a function has
 * handled the signal if the action of the signal has the flag SA_RESTART. This
 * function also finds that no signal was handled: another thread may have taken
 * it.
 *
 * @params
 * @table
 * @row{mqdes, mqd_t, [in] The descriptor of the message queue.}
 * @row{msg_ptr, char *, [out] The buffer for the message.}
 * @row{msg_len, size_t, [in] The length of the buffer, at least that of the
 *   longest message that the queue allows.}
 * @row{msg_prio, unsigned int *, [out] Where the priority of the message is
 *   stored, or NULL.}
 * @row{abstime, const struct timespec *, [in] The time, or NULL: the thread
 *   waits as long as it has to. It only counts if the thread has to wait.}
 * @endtable
 *
 * @return The length of the message; -1 if there is an error, with its number
 *         in errno: EBADF if this isn't a descriptor of a message queue that is
 *         open for receiving, or if it is closed while the thread waits;
 *         EMSGSIZE if the buffer is too short; EAGAIN if
 *         the queue is empty and the descriptor has the flag O_NONBLOCK; EINVAL
 *         if the thread would have to wait and the nanoseconds of the time are
 *         wrong; ETIMEDOUT if the time has come; EINTR if a function has
 *         handled a signal without the flag SA_RESTART; EDEADLK if the thread
 *         may not wait.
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
 * @row{message, __libc_message_t, The place for the message}
 * @row{place, uint64_t, The place among the waiting threads}
 * @row{result, ssize_t, The number to return}
 * @row{self, const __libc_thread_t *, What libc keeps for the calling thread}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_MQ_RECEIVE_MQ_TIMEDRECEIVE_01}: If the descriptor is open
 *   for receiving, the buffer is at least as long as the longest message that
 *   the queue allows, and the queue has a message or gets one before the time
 *   @p abstime of @p{CLOCK_REALTIME}, @p mq_timedreceive() shall store the
 *   oldest one of those with the highest priority at @p{msg_ptr}, remove it
 *   from the queue and return its length.
 *   @traced_from{SRQ_LIBC_MQ_011, SRQ_LIBC_MQ_013, SRQ_LIBC_MQ_015,
 *     SRQ_LIBC_MQ_018}
 *   @traces_to{LLRQ_LIBC_MQ_RECEIVE_MQ_TIMEDRECEIVE_01,
 *     LLRQ_LIBC_MQ_RECEIVE_MQ_TIMEDRECEIVE_02}
 * - @hlrid{HLRQ_LIBC_MQ_RECEIVE_MQ_TIMEDRECEIVE_02}: If it has received a
 *   message and @p msg_prio is not NULL, @p mq_timedreceive() shall store the
 *   priority of the message at @p{msg_prio}.
 *   @traced_from{SRQ_LIBC_MQ_011}
 *   @traces_to{LLRQ_LIBC_MQ_RECEIVE_MQ_TIMEDRECEIVE_03}
 * - @hlrid{HLRQ_LIBC_MQ_RECEIVE_MQ_TIMEDRECEIVE_03}: If @p mqdes is not a
 *   descriptor of a message queue that is open for receiving,
 *   @p mq_timedreceive() shall return -1 and store @p{EBADF} in @p{errno}.
 *   @traced_from{SRQ_LIBC_MQ_007, SRQ_LIBC_MQ_011, SRQ_LIBC_ERRNO_003}
 *   @traces_to{LLRQ_LIBC_MQ_RECEIVE_MQ_TIMEDRECEIVE_04}
 * - @hlrid{HLRQ_LIBC_MQ_RECEIVE_MQ_TIMEDRECEIVE_04}: If the buffer is shorter
 *   than the longest message that the queue allows, @p mq_timedreceive() shall
 *   return -1 and store @p{EMSGSIZE} in @p{errno}.
 *   @traced_from{SRQ_LIBC_MQ_011, SRQ_LIBC_ERRNO_003}
 *   @traces_to{LLRQ_LIBC_MQ_RECEIVE_MQ_TIMEDRECEIVE_04}
 * - @hlrid{HLRQ_LIBC_MQ_RECEIVE_MQ_TIMEDRECEIVE_05}: If the queue is empty and
 *   the descriptor has the flag @p{O_NONBLOCK}, @p mq_timedreceive() shall
 *   return -1 and store @p{EAGAIN} in @p{errno}.
 *   @traced_from{SRQ_LIBC_MQ_014, SRQ_LIBC_ERRNO_003}
 *   @traces_to{LLRQ_LIBC_MQ_RECEIVE_MQ_TIMEDRECEIVE_04}
 * - @hlrid{HLRQ_LIBC_MQ_RECEIVE_MQ_TIMEDRECEIVE_06}: If the queue is empty and
 *   the nanoseconds of @p abstime are less than 0 or not less than 1000000000,
 *   @p mq_timedreceive() shall return -1 and store @p{EINVAL} in @p{errno}.
 *   @traced_from{SRQ_LIBC_MQ_018, SRQ_LIBC_ERRNO_003}
 *   @traces_to{LLRQ_LIBC_MQ_RECEIVE_MQ_TIMEDRECEIVE_04}
 * - @hlrid{HLRQ_LIBC_MQ_RECEIVE_MQ_TIMEDRECEIVE_07}: If the time comes before a
 *   message, @p mq_timedreceive() shall return -1 and store @p{ETIMEDOUT} in
 *   @p{errno}.
 *   @traced_from{SRQ_LIBC_MQ_018, SRQ_LIBC_ERRNO_003}
 *   @traces_to{LLRQ_LIBC_MQ_RECEIVE_MQ_TIMEDRECEIVE_04}
 * - @hlrid{HLRQ_LIBC_MQ_RECEIVE_MQ_TIMEDRECEIVE_08}: If a function handles a
 *   signal in the calling thread while it waits, and the action of the signal
 *   has not the flag @p{SA_RESTART}, @p mq_timedreceive() shall return -1 and
 *   store @p{EINTR} in @p{errno}.
 *   @traced_from{SRQ_LIBC_SIGNAL_029, SRQ_LIBC_ERRNO_003}
 *   @traces_to{LLRQ_LIBC_MQ_RECEIVE_MQ_TIMEDRECEIVE_04}
 * - @hlrid{HLRQ_LIBC_MQ_RECEIVE_MQ_TIMEDRECEIVE_09}: If only signals whose
 *   actions have the flag @p{SA_RESTART} interrupt the calling thread,
 *   @p mq_timedreceive() shall let it wait again after they were handled, with
 *   the same place among the waiting threads and until the same time.
 *   @traced_from{SRQ_LIBC_SIGNAL_029}
 *   @traces_to{LLRQ_LIBC_MQ_RECEIVE_MQ_TIMEDRECEIVE_05}
 * - @hlrid{HLRQ_LIBC_MQ_RECEIVE_MQ_TIMEDRECEIVE_10}: If the calling thread
 *   would have to wait and may not, @p mq_timedreceive() shall return -1 and
 *   store @p{EDEADLK} in @p{errno}.
 *   @traced_from{SRQ_LIBC_MQ_013, SRQ_LIBC_ERRNO_003}
 *   @traces_to{LLRQ_LIBC_MQ_RECEIVE_MQ_TIMEDRECEIVE_04}
 * - @hlrid{HLRQ_LIBC_MQ_RECEIVE_MQ_TIMEDRECEIVE_11}: If another thread closes
 *   the descriptor while the calling one waits, @p mq_timedreceive() shall
 *   return -1 and store @p{EBADF} in @p{errno}.
 *   @traced_from{SRQ_LIBC_MQ_028, SRQ_LIBC_ERRNO_003}
 *   @traces_to{LLRQ_LIBC_MQ_RECEIVE_MQ_TIMEDRECEIVE_04}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_MQ_RECEIVE_MQ_TIMEDRECEIVE_01}: @p mq_timedreceive() shall
 *   call @p try_receive() with @p{mqdes}, a message with the buffer
 *   @p{msg_ptr}, the length @p{msg_len}, the descriptor @p mqdes and the error
 *   0, @p{abstime}, the address of a number that is 0 at first and
 *   @p interruptions of the calling thread at the start.
 *   @traced_from{HLRQ_LIBC_MQ_RECEIVE_MQ_TIMEDRECEIVE_01}
 * - @llrid{LLRQ_LIBC_MQ_RECEIVE_MQ_TIMEDRECEIVE_02}: If @p try_receive()
 *   returns 0, @p mq_timedreceive() shall return @p length of this message.
 *   @traced_from{HLRQ_LIBC_MQ_RECEIVE_MQ_TIMEDRECEIVE_01}
 * - @llrid{LLRQ_LIBC_MQ_RECEIVE_MQ_TIMEDRECEIVE_03}: If and only if
 *   @p try_receive() returns 0 and @p msg_prio is not NULL,
 *   @p mq_timedreceive() shall store @p priority of this message at
 *   @p{msg_prio}.
 *   @traced_from{HLRQ_LIBC_MQ_RECEIVE_MQ_TIMEDRECEIVE_02}
 * - @llrid{LLRQ_LIBC_MQ_RECEIVE_MQ_TIMEDRECEIVE_04}: If @p try_receive()
 *   returns a number that is neither 0 nor @p{EINTR}, or @p{EINTR} and
 *   @p interruptions of the calling thread is another number than at the start,
 *   @p mq_timedreceive() shall store this number in @p errno and return -1.
 *   @traced_from{HLRQ_LIBC_MQ_RECEIVE_MQ_TIMEDRECEIVE_03,
 *     HLRQ_LIBC_MQ_RECEIVE_MQ_TIMEDRECEIVE_04,
 *     HLRQ_LIBC_MQ_RECEIVE_MQ_TIMEDRECEIVE_05,
 *     HLRQ_LIBC_MQ_RECEIVE_MQ_TIMEDRECEIVE_06,
 *     HLRQ_LIBC_MQ_RECEIVE_MQ_TIMEDRECEIVE_07,
 *     HLRQ_LIBC_MQ_RECEIVE_MQ_TIMEDRECEIVE_08,
 *     HLRQ_LIBC_MQ_RECEIVE_MQ_TIMEDRECEIVE_10,
 *     HLRQ_LIBC_MQ_RECEIVE_MQ_TIMEDRECEIVE_11}
 * - @llrid{LLRQ_LIBC_MQ_RECEIVE_MQ_TIMEDRECEIVE_05}: If @p try_receive()
 *   returns @p{EINTR}, and @p interruptions of the calling thread is the same
 *   as at the start, @p mq_timedreceive() shall call it again with the same
 *   arguments.
 *   @traced_from{HLRQ_LIBC_MQ_RECEIVE_MQ_TIMEDRECEIVE_09}
 *
 * @design
 * 1. Set @p self to the address of
 *    @p{posix_config_threads[kshd.current_thread_id]}.
 *    @llrref{LLRQ_LIBC_MQ_RECEIVE_MQ_TIMEDRECEIVE_01},
 *    @llrref{LLRQ_LIBC_MQ_RECEIVE_MQ_TIMEDRECEIVE_04},
 *    @llrref{LLRQ_LIBC_MQ_RECEIVE_MQ_TIMEDRECEIVE_05}
 * 2. Set @p before to @p{self->interruptions}.
 *    @llrref{LLRQ_LIBC_MQ_RECEIVE_MQ_TIMEDRECEIVE_01},
 *    @llrref{LLRQ_LIBC_MQ_RECEIVE_MQ_TIMEDRECEIVE_04},
 *    @llrref{LLRQ_LIBC_MQ_RECEIVE_MQ_TIMEDRECEIVE_05}
 * 3. Set @p{message.data} to NULL, @p{message.buffer} to @p{msg_ptr},
 *    @p{message.length} to @p{msg_len}, @p{message.priority} to @p{0U},
 *    @p{message.descriptor} to @p mqdes and @p{message.error} to @p{0}.
 *    @llrref{LLRQ_LIBC_MQ_RECEIVE_MQ_TIMEDRECEIVE_01}
 * 4. Set @p place to @p{0U}. @llrref{LLRQ_LIBC_MQ_RECEIVE_MQ_TIMEDRECEIVE_01}
 * 5. Set @p result to @p{-1}. @llrref{LLRQ_LIBC_MQ_RECEIVE_MQ_TIMEDRECEIVE_04}
 * 6. Repeat the following while @p error is equal to @p{EINTR} and
 *    @p{self->interruptions} is equal to @p before (at least once):
 *    @llrref{LLRQ_LIBC_MQ_RECEIVE_MQ_TIMEDRECEIVE_01},
 *    @llrref{LLRQ_LIBC_MQ_RECEIVE_MQ_TIMEDRECEIVE_04},
 *    @llrref{LLRQ_LIBC_MQ_RECEIVE_MQ_TIMEDRECEIVE_05}
 *    1. Call @p try_receive() with the arguments @p{mqdes}, the address of
 *       @p{message}, @p{abstime}, the address of @p place and @p before, and
 *       store the result in @p error.
 * 7. If @p error is not equal to @p{0}:
 *    @llrref{LLRQ_LIBC_MQ_RECEIVE_MQ_TIMEDRECEIVE_04}
 *    1. Set @p errno to @p error.
 * 8. Otherwise: @llrref{LLRQ_LIBC_MQ_RECEIVE_MQ_TIMEDRECEIVE_02},
 *    @llrref{LLRQ_LIBC_MQ_RECEIVE_MQ_TIMEDRECEIVE_03}
 *    1. Set @p result to @p{(ssize_t) message.length}.
 *       @llrref{LLRQ_LIBC_MQ_RECEIVE_MQ_TIMEDRECEIVE_02}
 *    2. If @p msg_prio is not NULL:
 *       @llrref{LLRQ_LIBC_MQ_RECEIVE_MQ_TIMEDRECEIVE_03}
 *       1. Set the number at @p msg_prio to @p{message.priority}.
 * 9. Return @p result. @llrref{LLRQ_LIBC_MQ_RECEIVE_MQ_TIMEDRECEIVE_02},
 *    @llrref{LLRQ_LIBC_MQ_RECEIVE_MQ_TIMEDRECEIVE_04}
 *
 * @calls
 * - try_receive()
 * - `__libc_get_errno_addr()`
 */
ssize_t mq_timedreceive(mqd_t mqdes, char *msg_ptr, size_t msg_len,
                        unsigned int *msg_prio, const struct timespec *abstime)
{
    const __libc_thread_t *self =
        &posix_config_threads[kshd.current_thread_id];
    const uint32_t before = self->interruptions;
    __libc_message_t message = {
        .data = NULL,
        .buffer = msg_ptr,
        .length = msg_len,
        .priority = 0U,
        .descriptor = mqdes,
        .error = 0
    };
    uint64_t place = 0U;
    ssize_t result = -1;
    int error;

    // The function that handles a signal has run when try_receive() returns.
    do {
        error = try_receive(mqdes, &message, abstime, &place, before);
    } while ((error == EINTR) && (self->interruptions == before));
    if (error != 0) {
        errno = error;
    } else {
        result = (ssize_t) message.length;
        if (msg_prio != NULL) {
            *msg_prio = message.priority;
        }
    }

    return result;
}

/**
 * @funcname mq_receive
 *
 * @description
 * Receives the oldest one of the messages with the highest priority from a
 * message queue (POSIX.1-2024). If the queue is empty, the calling thread waits
 * for a message.
 *
 * @params
 * @table
 * @row{mqdes, mqd_t, [in] The descriptor of the message queue.}
 * @row{msg_ptr, char *, [out] The buffer for the message.}
 * @row{msg_len, size_t, [in] The length of the buffer, at least that of the
 *   longest message that the queue allows.}
 * @row{msg_prio, unsigned int *, [out] Where the priority of the message is
 *   stored, or NULL.}
 * @endtable
 *
 * @return The length of the message; -1 if there is an error, with its number
 *         in errno: those of mq_timedreceive() but for EINVAL and ETIMEDOUT.
 *
 * @globals
 * None.
 *
 * @locals
 * None.
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_MQ_RECEIVE_MQ_RECEIVE_01}: If the descriptor is open for
 *   receiving, the buffer is at least as long as the longest message that the
 *   queue allows, and the queue has a message or gets one, @p mq_receive()
 *   shall store the oldest one of those with the highest priority at
 *   @p{msg_ptr}, and its priority at @p msg_prio if this is not NULL, remove it
 *   from the queue and return its length.
 *   @traced_from{SRQ_LIBC_MQ_011, SRQ_LIBC_MQ_013, SRQ_LIBC_MQ_015}
 *   @traces_to{LLRQ_LIBC_MQ_RECEIVE_MQ_RECEIVE_01}
 * - @hlrid{HLRQ_LIBC_MQ_RECEIVE_MQ_RECEIVE_02}: If @p mqdes is not a descriptor
 *   of a message queue that is open for receiving, @p mq_receive() shall return
 *   -1 and store @p{EBADF} in @p{errno}.
 *   @traced_from{SRQ_LIBC_MQ_007, SRQ_LIBC_MQ_011, SRQ_LIBC_ERRNO_003}
 *   @traces_to{LLRQ_LIBC_MQ_RECEIVE_MQ_RECEIVE_01}
 * - @hlrid{HLRQ_LIBC_MQ_RECEIVE_MQ_RECEIVE_03}: If the buffer is shorter than
 *   the longest message that the queue allows, @p mq_receive() shall return -1
 *   and store @p{EMSGSIZE} in @p{errno}.
 *   @traced_from{SRQ_LIBC_MQ_011, SRQ_LIBC_ERRNO_003}
 *   @traces_to{LLRQ_LIBC_MQ_RECEIVE_MQ_RECEIVE_01}
 * - @hlrid{HLRQ_LIBC_MQ_RECEIVE_MQ_RECEIVE_04}: If the queue is empty and the
 *   descriptor has the flag @p{O_NONBLOCK}, @p mq_receive() shall return -1 and
 *   store @p{EAGAIN} in @p{errno}.
 *   @traced_from{SRQ_LIBC_MQ_014, SRQ_LIBC_ERRNO_003}
 *   @traces_to{LLRQ_LIBC_MQ_RECEIVE_MQ_RECEIVE_01}
 * - @hlrid{HLRQ_LIBC_MQ_RECEIVE_MQ_RECEIVE_05}: If a function handles a signal
 *   in the calling thread while it waits, and the action of the signal has not
 *   the flag @p{SA_RESTART}, @p mq_receive() shall return -1 and store
 *   @p{EINTR} in @p{errno}.
 *   @traced_from{SRQ_LIBC_SIGNAL_029, SRQ_LIBC_ERRNO_003}
 *   @traces_to{LLRQ_LIBC_MQ_RECEIVE_MQ_RECEIVE_01}
 * - @hlrid{HLRQ_LIBC_MQ_RECEIVE_MQ_RECEIVE_06}: If the calling thread would
 *   have to wait and may not, @p mq_receive() shall return -1 and store
 *   @p{EDEADLK} in @p{errno}.
 *   @traced_from{SRQ_LIBC_MQ_013, SRQ_LIBC_ERRNO_003}
 *   @traces_to{LLRQ_LIBC_MQ_RECEIVE_MQ_RECEIVE_01}
 * - @hlrid{HLRQ_LIBC_MQ_RECEIVE_MQ_RECEIVE_07}: If another thread closes the
 *   descriptor while the calling one waits, @p mq_receive() shall return -1 and
 *   store @p{EBADF} in @p{errno}.
 *   @traced_from{SRQ_LIBC_MQ_028, SRQ_LIBC_ERRNO_003}
 *   @traces_to{LLRQ_LIBC_MQ_RECEIVE_MQ_RECEIVE_01}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_MQ_RECEIVE_MQ_RECEIVE_01}: @p mq_receive() shall call
 *   @p mq_timedreceive() once with its arguments and NULL for the time, and
 *   return the result.
 *   @traced_from{HLRQ_LIBC_MQ_RECEIVE_MQ_RECEIVE_01,
 *     HLRQ_LIBC_MQ_RECEIVE_MQ_RECEIVE_02, HLRQ_LIBC_MQ_RECEIVE_MQ_RECEIVE_03,
 *     HLRQ_LIBC_MQ_RECEIVE_MQ_RECEIVE_04, HLRQ_LIBC_MQ_RECEIVE_MQ_RECEIVE_05,
 *     HLRQ_LIBC_MQ_RECEIVE_MQ_RECEIVE_06, HLRQ_LIBC_MQ_RECEIVE_MQ_RECEIVE_07}
 *
 * @design
 * 1. Return @p{mq_timedreceive(mqdes, msg_ptr, msg_len, msg_prio, NULL)}.
 *    @llrref{LLRQ_LIBC_MQ_RECEIVE_MQ_RECEIVE_01}
 *
 * @calls
 * - mq_timedreceive()
 */
ssize_t mq_receive(mqd_t mqdes, char *msg_ptr, size_t msg_len,
                   unsigned int *msg_prio)
{
    return mq_timedreceive(mqdes, msg_ptr, msg_len, msg_prio, NULL);
}
