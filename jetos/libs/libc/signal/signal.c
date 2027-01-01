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
 * Modified by Kirill Brazhnikov, 2026-12-31: functions of the application can
 * handle signals (sigaction.c): request_handlers(), __libc_signal_suspend() and
 * what they need. discard_signals() and end_partition() have new names. A timer
 * can send a signal: note_delivery(), remove_signal() and
 * __libc_signal_withdraw().
 *
 * Modified by Kirill Brazhnikov, 2027-01-01: a signal that comes just before a
 * wait ends it, too. A message queue can send a signal: note_delivery().
 */

/*
	The signals of a partition. A process of POSIX is a partition: so a
	signal is sent to the partition, and one of its threads gets it.

	A signal that no thread waits for and that all threads block is pending
	until one of them takes it (sigwait()) or doesn't block it any more. The
	pending signals are in one array, in the order in which they were sent.
*/

/*
	MISRA C:2025 Rule 21.5 deviation (this file): it is a part of the
	library that provides <signal.h>.

	MISRA C:2025 Rule 21.10 deviation (this file): a time-out is a struct
	timespec of <time.h>.
*/

/**
 * @file
 * The signals of a partition in libc.
 */

#include <errno.h>
#include <limits.h>
#include <signal.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <string.h>
#include <time.h>
#include <core/syscall.h>
#include <kernel_shared_data.h>
#include <msection.h>
#include <posix_config.h>
#include "../pthread/pthread_internal.h"
#include "signal_internal.h"

/*
	How many signals are pending: posix_config_signals has them, in the
	order in which they were sent.
*/
static uint32_t pending_n;

// How many of them are from sigqueue(): at most SIGQUEUE_MAX.
static uint32_t queued_n;

sigset_t __libc_signals_caught;
sigset_t __libc_signals_ignored = SIGNALS_IGNORED;

// How many threads wait for a signal. Its address stands for all signals.
static unsigned int awaiting;

// How many threads wait until a function has handled a signal in them.
static unsigned int suspended;

/**
 * @funcname unblocked_signals
 *
 * @description
 * Gives the signals that at least one thread of the partition doesn't block. A
 * process that pthread_create() has not made, such as one of ARINC 653, gets no
 * signals, so it doesn't count. Its priority in posix_config_threads is 0.
 *
 * @return The set of these signals.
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
 * @row{i, uint32_t, The ID of a thread}
 * @row{result, sigset_t, The set}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_SIGNAL_UNBLOCKED_SIGNALS_01}: @p unblocked_signals() shall
 *   return the set of the signals that at least one thread of the partition
 *   does not block.
 *   @traced_from{SRQ_LIBC_SIGNAL_012, SRQ_LIBC_SIGNAL_013}
 *   @traces_to{LLRQ_LIBC_SIGNAL_UNBLOCKED_SIGNALS_01}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_SIGNAL_UNBLOCKED_SIGNALS_01}: @p unblocked_signals() shall
 *   return a set in which a bit is 1 if it is 0 in @p blocked of an element of
 *   @p{posix_config_threads} from 1 to @p{kshd.max_n_threads} minus 1 whose
 *   @p priority is not 0, and 0 if there is no such element.
 *   @traced_from{HLRQ_LIBC_SIGNAL_UNBLOCKED_SIGNALS_01}
 *
 * @design
 * 1. Set @p result to @p{0U}. @llrref{LLRQ_LIBC_SIGNAL_UNBLOCKED_SIGNALS_01}
 * 2. Set @p i to @p{1U}; then while @p i is less than @p{kshd.max_n_threads},
 *    repeat (after each pass: increment @p i):
 *    @llrref{LLRQ_LIBC_SIGNAL_UNBLOCKED_SIGNALS_01}
 *    1. If @p{posix_config_threads[i].priority} is not equal to @p{0U}:
 *       1. Add the bits @p{~posix_config_threads[i].blocked} to @p result.
 * 3. Return @p result. @llrref{LLRQ_LIBC_SIGNAL_UNBLOCKED_SIGNALS_01}
 *
 * @calls
 * None.
 */
static sigset_t unblocked_signals(void)
{
    sigset_t result = 0U;

    for (uint32_t i = 1U; i < kshd.max_n_threads; i++) {
        if (posix_config_threads[i].priority != 0U) {
            result |= ~posix_config_threads[i].blocked;
        }
    }

    return result;
}

/**
 * @funcname note_delivery
 *
 * @description
 * Tells the timer or the message queue that has sent a signal, if it was one of
 * them, that a thread has got it. Then it can send its next signal, and
 * timer_getoverrun() gives the overruns of this one. Called in the critical
 * section of the threads.
 *
 * @params
 * @table
 * @row{info, const siginfo_t *, [in] The signal.}
 * @endtable
 *
 * @globals
 * @table
 * @row{posix_config_timers, __libc_timer_t[], The timers of the partition}
 * @row{posix_config_timers_n, const uint32_t, How many there are}
 * @row{posix_config_queues, __libc_queue_t[], The message queues of the
 *   partition}
 * @endtable
 *
 * @locals
 * @table
 * @row{number, const uint32_t, The index of the message queue plus 1}
 * @row{timer, __libc_timer_t *, The timer}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_SIGNAL_NOTE_DELIVERY_01}: If a timer has sent the signal
 *   at @p info, @p note_delivery() shall let the timer send another signal, and
 *   let @p timer_getoverrun() give the overruns of this one from now on.
 *   @traced_from{SRQ_LIBC_TIMER_012, SRQ_LIBC_TIMER_017}
 *   @traces_to{LLRQ_LIBC_SIGNAL_NOTE_DELIVERY_01}
 * - @hlrid{HLRQ_LIBC_SIGNAL_NOTE_DELIVERY_02}: If @p sigqueue() has sent the
 *   signal at @p info, @p note_delivery() shall change nothing.
 *   @traced_from{SRQ_LIBC_TIMER_012}
 *   @traces_to{LLRQ_LIBC_SIGNAL_NOTE_DELIVERY_02}
 * - @hlrid{HLRQ_LIBC_SIGNAL_NOTE_DELIVERY_03}: If a message queue has sent the
 *   signal at @p info, @p note_delivery() shall let @p mq_notify() register the
 *   partition at this queue again.
 *   @traced_from{SRQ_LIBC_MQ_025}
 *   @traces_to{LLRQ_LIBC_SIGNAL_NOTE_DELIVERY_03}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_SIGNAL_NOTE_DELIVERY_01}: If @p{__source} of @p info is
 *   not 0 and not greater than @p{posix_config_timers_n}, @p note_delivery()
 *   shall set @p is_pending of the timer with the index @p{__source} minus 1 to
 *   false, and its @p delivered to its @p{overruns}.
 *   @traced_from{HLRQ_LIBC_SIGNAL_NOTE_DELIVERY_01}
 * - @llrid{LLRQ_LIBC_SIGNAL_NOTE_DELIVERY_02}: If @p{__source} of @p info is 0,
 *   @p note_delivery() shall change neither a timer nor a message queue.
 *   @traced_from{HLRQ_LIBC_SIGNAL_NOTE_DELIVERY_02}
 * - @llrid{LLRQ_LIBC_SIGNAL_NOTE_DELIVERY_03}: If @p{__source} of @p info is
 *   greater than @p{posix_config_timers_n}, @p note_delivery() shall set
 *   @p notice of the message queue with the index @p{__source} minus
 *   @p{posix_config_timers_n} minus 1 to @p{QUEUE_NOTICE_NONE}.
 *   @traced_from{HLRQ_LIBC_SIGNAL_NOTE_DELIVERY_03}
 *
 * @design
 * 1. If @p{info->__source} is greater than @p{posix_config_timers_n}:
 *    @llrref{LLRQ_LIBC_SIGNAL_NOTE_DELIVERY_03}
 *    1. Set @p number to @p{info->__source - posix_config_timers_n}.
 *    2. Set @p{posix_config_queues[number - 1U].notice} to
 *       @p{QUEUE_NOTICE_NONE}.
 * 2. Otherwise, if @p{info->__source} is not equal to @p{0U}:
 *    @llrref{LLRQ_LIBC_SIGNAL_NOTE_DELIVERY_01},
 *    @llrref{LLRQ_LIBC_SIGNAL_NOTE_DELIVERY_02}
 *    1. Set @p timer to the address of
 *       @p{posix_config_timers[info->__source - 1U]}.
 *       @llrref{LLRQ_LIBC_SIGNAL_NOTE_DELIVERY_01}
 *    2. Set @p{timer->is_pending} to false.
 *       @llrref{LLRQ_LIBC_SIGNAL_NOTE_DELIVERY_01}
 *    3. Set @p{timer->delivered} to @p{timer->overruns}.
 *       @llrref{LLRQ_LIBC_SIGNAL_NOTE_DELIVERY_01}
 *
 * @calls
 * None.
 */
static void note_delivery(const siginfo_t *info)
{
    if (info->__source > posix_config_timers_n) {
        const uint32_t number = info->__source - posix_config_timers_n;

        posix_config_queues[number - 1U].notice = QUEUE_NOTICE_NONE;
    } else if (info->__source != 0U) {
        __libc_timer_t *timer = &posix_config_timers[info->__source - 1U];

        timer->is_pending = false;
        timer->delivered = timer->overruns;
    } else {
        // It is from sigqueue().
    }
}

/**
 * @funcname remove_signal
 *
 * @description
 * Removes a pending signal. Those behind it move up. Called in the critical
 * section of the threads.
 *
 * @params
 * @table
 * @row{place, uint32_t, [in] The place of the signal, less than pending_n.}
 * @endtable
 *
 * @globals
 * @table
 * @row{posix_config_signals, siginfo_t[], The pending signals}
 * @row{pending_n, uint32_t, How many signals are pending}
 * @row{queued_n, uint32_t, How many of them are from sigqueue()}
 * @endtable
 *
 * @locals
 * @table
 * @row{i, uint32_t, The place of a signal}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_SIGNAL_REMOVE_SIGNAL_01}: @p remove_signal() shall remove
 *   the signal at @p place, and leave the others pending in the same order.
 *   @traced_from{SRQ_LIBC_SIGNAL_014, SRQ_LIBC_SIGNAL_019}
 *   @traces_to{LLRQ_LIBC_SIGNAL_REMOVE_SIGNAL_01,
 *     LLRQ_LIBC_SIGNAL_REMOVE_SIGNAL_02}
 * - @hlrid{HLRQ_LIBC_SIGNAL_REMOVE_SIGNAL_02}: If the signal at @p place is
 *   from @p{sigqueue()}, @p remove_signal() shall make room for another one of
 *   this function.
 *   @traced_from{SRQ_LIBC_SIGNAL_011, SRQ_LIBC_TIMER_012}
 *   @traces_to{LLRQ_LIBC_SIGNAL_REMOVE_SIGNAL_03}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_SIGNAL_REMOVE_SIGNAL_01}: @p remove_signal() shall
 *   decrement @p{pending_n}.
 *   @traced_from{HLRQ_LIBC_SIGNAL_REMOVE_SIGNAL_01}
 * - @llrid{LLRQ_LIBC_SIGNAL_REMOVE_SIGNAL_02}: @p remove_signal() shall move
 *   each element of @p{posix_config_signals} behind @p place, up to the last
 *   one, by one place to the front.
 *   @traced_from{HLRQ_LIBC_SIGNAL_REMOVE_SIGNAL_01}
 * - @llrid{LLRQ_LIBC_SIGNAL_REMOVE_SIGNAL_03}: If and only if @p{__source} of
 *   the element @p place is 0, @p remove_signal() shall decrement @p{queued_n}.
 *   @traced_from{HLRQ_LIBC_SIGNAL_REMOVE_SIGNAL_02}
 *
 * @design
 * 1. If @p{posix_config_signals[place].__source} is equal to @p{0U}:
 *    @llrref{LLRQ_LIBC_SIGNAL_REMOVE_SIGNAL_03}
 *    1. Decrement @p{queued_n}.
 * 2. Decrement @p{pending_n}. @llrref{LLRQ_LIBC_SIGNAL_REMOVE_SIGNAL_01}
 * 3. Set @p i to @p place; then while @p i is less than @p{pending_n}, repeat
 *    (after each pass: increment @p i):
 *    @llrref{LLRQ_LIBC_SIGNAL_REMOVE_SIGNAL_02}
 *    1. Set @p{posix_config_signals[i]} to @p{posix_config_signals[i + 1U]}.
 *
 * @calls
 * None.
 */
static void remove_signal(uint32_t place)
{
    if (posix_config_signals[place].__source == 0U) {
        queued_n--;
    }
    pending_n--;
    for (uint32_t i = place; i < pending_n; i++) {
        posix_config_signals[i] = posix_config_signals[i + 1U];
    }
}

/**
 * @funcname first_awaiting
 *
 * @description
 * Finds the thread that is the first one to get a signal among those that wait
 * for it.
 *
 * @params
 * @table
 * @row{set, sigset_t, [in] The set with this signal.}
 * @endtable
 *
 * @return The ID of the thread, or PTHREAD_ID_NONE if none waits for the
 *         signal.
 *
 * @globals
 * @table
 * @row{kshd, jet_kernel_shared_t, The data that the kernel shares with the
 *   partition}
 * @row{posix_config_threads, __libc_thread_t[], What libc keeps for each
 *   thread}
 * @row{awaiting, unsigned int, How many threads wait for a signal}
 * @endtable
 *
 * @locals
 * @table
 * @row{first, uint32_t, The ID of the first one of the threads looked at so
 *   far}
 * @row{i, uint32_t, The ID of a thread}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_SIGNAL_FIRST_AWAITING_01}: If threads wait for the signal
 *   of @p set, @p first_awaiting() shall return the ID of the one with the
 *   highest priority, and of several that which has waited the longest.
 *   @traced_from{SRQ_LIBC_SIGNAL_012}
 *   @traces_to{LLRQ_LIBC_SIGNAL_FIRST_AWAITING_01}
 * - @hlrid{HLRQ_LIBC_SIGNAL_FIRST_AWAITING_02}: If no thread waits for the
 *   signal of @p set, @p first_awaiting() shall return 0.
 *   @traced_from{SRQ_LIBC_SIGNAL_012}
 *   @traces_to{LLRQ_LIBC_SIGNAL_FIRST_AWAITING_02}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_SIGNAL_FIRST_AWAITING_01}: If @p waits_for of elements of
 *   @p{posix_config_threads} from 1 to @p{kshd.max_n_threads} minus 1 is the
 *   address of @p awaiting and their @p awaited has a signal of @p set,
 *   @p first_awaiting() shall return the index of that one of them for which
 *   @p{__libc_is_before()} returns true with each other one.
 *   @traced_from{HLRQ_LIBC_SIGNAL_FIRST_AWAITING_01}
 * - @llrid{LLRQ_LIBC_SIGNAL_FIRST_AWAITING_02}: If there is no such element,
 *   @p first_awaiting() shall return @p{PTHREAD_ID_NONE}.
 *   @traced_from{HLRQ_LIBC_SIGNAL_FIRST_AWAITING_02}
 *
 * @design
 * 1. Set @p first to @p{PTHREAD_ID_NONE}.
 *    @llrref{LLRQ_LIBC_SIGNAL_FIRST_AWAITING_02}
 * 2. Set @p i to @p{1U}; then while @p i is less than @p{kshd.max_n_threads},
 *    repeat (after each pass: increment @p i):
 *    @llrref{LLRQ_LIBC_SIGNAL_FIRST_AWAITING_01},
 *    @llrref{LLRQ_LIBC_SIGNAL_FIRST_AWAITING_02}
 *    1. If @p{posix_config_threads[i].waits_for} is equal to the address of
 *       @p awaiting, @p{posix_config_threads[i].awaited & set} is not equal to
 *       @p{0U}, and @p first is equal to @p{PTHREAD_ID_NONE} or
 *       @p{__libc_is_before(i, first)} is true:
 *       @llrref{LLRQ_LIBC_SIGNAL_FIRST_AWAITING_01}
 *       1. Set @p first to @p i.
 * 3. Return @p first. @llrref{LLRQ_LIBC_SIGNAL_FIRST_AWAITING_01},
 *    @llrref{LLRQ_LIBC_SIGNAL_FIRST_AWAITING_02}
 *
 * @calls
 * - `__libc_is_before()`
 */
static uint32_t first_awaiting(sigset_t set)
{
    uint32_t first = PTHREAD_ID_NONE;

    for (uint32_t i = 1U; i < kshd.max_n_threads; i++) {
        if ((posix_config_threads[i].waits_for == &awaiting) &&
            ((posix_config_threads[i].awaited & set) != 0U) &&
            ((first == PTHREAD_ID_NONE) || __libc_is_before(i, first))) {
            first = i;
        }
    }

    return first;
}

/**
 * @funcname give_signal
 *
 * @description
 * Gives a signal to the thread that is the first one to get it among those that
 * wait for it.
 *
 * @params
 * @table
 * @row{info, const siginfo_t *, [in] The signal.}
 * @endtable
 *
 * @return true if a thread has it now, false if none waits for it.
 *
 * @globals
 * @table
 * @row{posix_config_threads, __libc_thread_t[], What libc keeps for each
 *   thread}
 * @row{awaiting, unsigned int, How many threads wait for a signal}
 * @endtable
 *
 * @locals
 * @table
 * @row{first, uint32_t, The ID of the thread}
 * @row{is_given, bool, Whether it has the signal}
 * @row{set, const sigset_t, The set with the signal}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_SIGNAL_GIVE_SIGNAL_01}: If threads wait for the signal at
 *   @p info, @p give_signal() shall store it for the one with the highest
 *   priority, and of several that which has waited the longest, wake this
 *   thread and return true.
 *   @traced_from{SRQ_LIBC_SIGNAL_012}
 *   @traces_to{LLRQ_LIBC_SIGNAL_GIVE_SIGNAL_01,
 *     LLRQ_LIBC_SIGNAL_GIVE_SIGNAL_02}
 * - @hlrid{HLRQ_LIBC_SIGNAL_GIVE_SIGNAL_02}: If no thread waits for the signal
 *   at @p info, @p give_signal() shall return false.
 *   @traced_from{SRQ_LIBC_SIGNAL_012, SRQ_LIBC_SIGNAL_013}
 *   @traces_to{LLRQ_LIBC_SIGNAL_GIVE_SIGNAL_04}
 * - @hlrid{HLRQ_LIBC_SIGNAL_GIVE_SIGNAL_03}: If the wait of a thread has ended
 *   by its time limit, but the thread has not run yet, @p give_signal() shall
 *   pass over it as if it did not wait.
 *   @traced_from{SRQ_LIBC_SIGNAL_012, SRQ_LIBC_SIGNAL_021}
 *   @traces_to{LLRQ_LIBC_SIGNAL_GIVE_SIGNAL_03}
 * - @hlrid{HLRQ_LIBC_SIGNAL_GIVE_SIGNAL_04}: If a thread gets the signal at
 *   @p info, and a timer has sent it, @p give_signal() shall let the timer send
 *   another one.
 *   @traced_from{SRQ_LIBC_TIMER_012}
 *   @traces_to{LLRQ_LIBC_SIGNAL_GIVE_SIGNAL_05}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_SIGNAL_GIVE_SIGNAL_01}: While @p first_awaiting() returns
 *   a thread for the signal at @p info, and none is woken, @p give_signal()
 *   shall call @p{__libc_wake()} once with the address of @p awaiting and the
 *   thread.
 *   @traced_from{HLRQ_LIBC_SIGNAL_GIVE_SIGNAL_01}
 * - @llrid{LLRQ_LIBC_SIGNAL_GIVE_SIGNAL_02}: If @p{__libc_wake()} returns true,
 *   @p give_signal() shall copy the signal to where @p received of the element
 *   of the thread points, and return true.
 *   @traced_from{HLRQ_LIBC_SIGNAL_GIVE_SIGNAL_01}
 * - @llrid{LLRQ_LIBC_SIGNAL_GIVE_SIGNAL_03}: If @p{__libc_wake()} returns
 *   false, @p give_signal() shall store nothing and go on with the next result
 *   of @p first_awaiting().
 *   @traced_from{HLRQ_LIBC_SIGNAL_GIVE_SIGNAL_03}
 * - @llrid{LLRQ_LIBC_SIGNAL_GIVE_SIGNAL_04}: If @p first_awaiting() returns
 *   @p{PTHREAD_ID_NONE}, @p give_signal() shall return false without calling
 *   @p{__libc_wake()} again.
 *   @traced_from{HLRQ_LIBC_SIGNAL_GIVE_SIGNAL_02}
 * - @llrid{LLRQ_LIBC_SIGNAL_GIVE_SIGNAL_05}: If @p{__libc_wake()} returns true,
 *   @p give_signal() shall then call @p note_delivery() once with @p{info}.
 *   @traced_from{HLRQ_LIBC_SIGNAL_GIVE_SIGNAL_04}
 *
 * @design
 * 1. Set @p set to @p{SIGNAL_SET(info->si_signo)}.
 *    @llrref{LLRQ_LIBC_SIGNAL_GIVE_SIGNAL_01}
 * 2. Set @p first to @p{first_awaiting(set)}.
 *    @llrref{LLRQ_LIBC_SIGNAL_GIVE_SIGNAL_01},
 *    @llrref{LLRQ_LIBC_SIGNAL_GIVE_SIGNAL_04}
 * 3. Set @p is_given to false. @llrref{LLRQ_LIBC_SIGNAL_GIVE_SIGNAL_04}
 * 4. While @p first is not equal to @p{PTHREAD_ID_NONE} and @p is_given is
 *    false: @llrref{LLRQ_LIBC_SIGNAL_GIVE_SIGNAL_01},
 *    @llrref{LLRQ_LIBC_SIGNAL_GIVE_SIGNAL_02},
 *    @llrref{LLRQ_LIBC_SIGNAL_GIVE_SIGNAL_04},
 *    @llrref{LLRQ_LIBC_SIGNAL_GIVE_SIGNAL_05}
 *    1. Set @p is_given to @p{__libc_wake(&awaiting, first)}.
 *       @llrref{LLRQ_LIBC_SIGNAL_GIVE_SIGNAL_01}
 *    2. If @p is_given is true: @llrref{LLRQ_LIBC_SIGNAL_GIVE_SIGNAL_02},
 *       @llrref{LLRQ_LIBC_SIGNAL_GIVE_SIGNAL_05}
 *       1. Set @p{*posix_config_threads[first].received} to @p{*info}.
 *       2. Call @p note_delivery() with the argument @p info.
 *          @llrref{LLRQ_LIBC_SIGNAL_GIVE_SIGNAL_05}
 *    3. Otherwise: @llrref{LLRQ_LIBC_SIGNAL_GIVE_SIGNAL_03}
 *       1. Set @p first to @p{first_awaiting(set)}.
 * 5. Return @p is_given. @llrref{LLRQ_LIBC_SIGNAL_GIVE_SIGNAL_02},
 *    @llrref{LLRQ_LIBC_SIGNAL_GIVE_SIGNAL_04}
 *
 * @calls
 * - first_awaiting()
 * - `__libc_wake()`
 * - note_delivery()
 */
static bool give_signal(const siginfo_t *info)
{
    const sigset_t set = SIGNAL_SET(info->si_signo);
    uint32_t first = first_awaiting(set);
    bool is_given = false;

    while ((first != PTHREAD_ID_NONE) && !is_given) {
        is_given = __libc_wake(&awaiting, first);
        if (is_given) {
            *posix_config_threads[first].received = *info;
            note_delivery(info);
        } else {
            // Its time limit has just ended the wait: it gets nothing.
            first = first_awaiting(set);
        }
    }

    return is_given;
}

/**
 * @funcname __libc_signal_discard
 *
 * @description
 * Removes pending signals, which have no effect then.
 *
 * @params
 * @table
 * @row{set, sigset_t, [in] The set of these signals.}
 * @endtable
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{info, siginfo_t, A removed signal}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_SIGNAL___LIBC_SIGNAL_DISCARD_01}:
 *   @p{__libc_signal_discard()} shall remove all pending signals of @p set.
 *   @traced_from{SRQ_LIBC_SIGNAL_018, SRQ_LIBC_SIGNAL_027}
 *   @traces_to{LLRQ_LIBC_SIGNAL___LIBC_SIGNAL_DISCARD_01}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_SIGNAL___LIBC_SIGNAL_DISCARD_01}:
 *   @p{__libc_signal_discard()} shall call @p{__libc_signal_take()} with @p set
 *   until it returns false.
 *   @traced_from{HLRQ_LIBC_SIGNAL___LIBC_SIGNAL_DISCARD_01}
 *
 * @design
 * 1. While @p{__libc_signal_take(set, &info)} is true, repeat.
 *    @llrref{LLRQ_LIBC_SIGNAL___LIBC_SIGNAL_DISCARD_01}
 *
 * @calls
 * - `__libc_signal_take()`
 */
void __libc_signal_discard(sigset_t set)
{
    siginfo_t info;

    while (__libc_signal_take(set, &info)) {
        // The next one.
    }
}

/**
 * @funcname __libc_signal_end
 *
 * @description
 * Does what a signal does by default that ends or stops the partition. It never
 * returns.
 *
 * A signal that ends the partition is an application error, as abort() is: so
 * the configuration of the health monitor, or the error handler, says what
 * happens. If they let the thread go on, the partition goes to the IDLE mode.
 *
 * A signal that stops the partition only does the latter: nobody can send
 * SIGCONT to a partition that has stopped, so it never goes on.
 *
 * @params
 * @table
 * @row{signo, int, [in] The number of the signal.}
 * @endtable
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{digits, static const char[11], The digits}
 * @row{length, const size_t, The length of the message}
 * @row{message, char[10], The message of the application error}
 * @row{number, const unsigned int, The number of the signal}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_SIGNAL___LIBC_SIGNAL_END_01}: If @p signo is not SIGSTOP,
 *   SIGTSTP, SIGTTIN or SIGTTOU, @p{__libc_signal_end()} shall report an
 *   application error with the message @p{Signal}, a space and the number of
 *   the signal with two digits.
 *   @traced_from{SRQ_LIBC_SIGNAL_015}
 *   @traces_to{LLRQ_LIBC_SIGNAL___LIBC_SIGNAL_END_01}
 * - @hlrid{HLRQ_LIBC_SIGNAL___LIBC_SIGNAL_END_02}: If @p signo is SIGSTOP,
 *   SIGTSTP, SIGTTIN or SIGTTOU, or if the health monitor lets the thread go on
 *   after the application error, @p{__libc_signal_end()} shall set the
 *   partition to the IDLE mode.
 *   @traced_from{SRQ_LIBC_SIGNAL_015, SRQ_LIBC_SIGNAL_016}
 *   @traces_to{LLRQ_LIBC_SIGNAL___LIBC_SIGNAL_END_02,
 *     LLRQ_LIBC_SIGNAL___LIBC_SIGNAL_END_03}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_SIGNAL___LIBC_SIGNAL_END_01}: If @p signo is not in
 *   @p{SIGNALS_STOPPING}, @p{__libc_signal_end()} shall call
 *   @p pok_error_raise_application_error() once with @p{"Signal "}, the two
 *   digits of @p signo, and the length of this text without its null byte.
 *   @traced_from{HLRQ_LIBC_SIGNAL___LIBC_SIGNAL_END_01}
 * - @llrid{LLRQ_LIBC_SIGNAL___LIBC_SIGNAL_END_02}: If @p signo is in
 *   @p{SIGNALS_STOPPING}, @p{__libc_signal_end()} shall not report an error.
 *   @traced_from{HLRQ_LIBC_SIGNAL___LIBC_SIGNAL_END_02}
 * - @llrid{LLRQ_LIBC_SIGNAL___LIBC_SIGNAL_END_03}: After that,
 *   @p{__libc_signal_end()} shall call @p pok_partition_set_mode_current() with
 *   @p{POK_PARTITION_MODE_IDLE}, again each time it returns, ignoring its
 *   result, and never return.
 *   @traced_from{HLRQ_LIBC_SIGNAL___LIBC_SIGNAL_END_02}
 *
 * @design
 * 1. Set @p digits to @p{"0123456789"}.
 *    @llrref{LLRQ_LIBC_SIGNAL___LIBC_SIGNAL_END_01}
 * 2. Set @p message to @p{"Signal 00"}.
 *    @llrref{LLRQ_LIBC_SIGNAL___LIBC_SIGNAL_END_01}
 * 3. Set @p length to @p{strlen(message)}.
 *    @llrref{LLRQ_LIBC_SIGNAL___LIBC_SIGNAL_END_01}
 * 4. Set @p number to @p{(unsigned int) signo}.
 *    @llrref{LLRQ_LIBC_SIGNAL___LIBC_SIGNAL_END_01}
 * 5. If @p{SIGNAL_SET(signo) & SIGNALS_STOPPING} is equal to @p{0U}:
 *    @llrref{LLRQ_LIBC_SIGNAL___LIBC_SIGNAL_END_01},
 *    @llrref{LLRQ_LIBC_SIGNAL___LIBC_SIGNAL_END_02}
 *    1. Set @p{message[length - 2U]} to
 *       @p{digits[number / PTHREAD_DECIMAL_BASE]}.
 *       @llrref{LLRQ_LIBC_SIGNAL___LIBC_SIGNAL_END_01}
 *    2. Set @p{message[length - 1U]} to
 *       @p{digits[number % PTHREAD_DECIMAL_BASE]}.
 *       @llrref{LLRQ_LIBC_SIGNAL___LIBC_SIGNAL_END_01}
 *    3. Call @p pok_error_raise_application_error() with the arguments
 *       @p message and @p length, and discard the result.
 *       @llrref{LLRQ_LIBC_SIGNAL___LIBC_SIGNAL_END_01}
 * 6. Repeat forever: @llrref{LLRQ_LIBC_SIGNAL___LIBC_SIGNAL_END_03}
 *    1. Call @p pok_partition_set_mode_current() with the argument
 *       @p{POK_PARTITION_MODE_IDLE}, and discard the result.
 *
 * @calls
 * - strlen()
 * - pok_error_raise_application_error()
 * - pok_partition_set_mode_current()
 */
void __libc_signal_end(int signo)
{
    static const char digits[] = "0123456789";
    char message[] = "Signal 00";
    const size_t length = strlen(message);
    const unsigned int number = (unsigned int) signo;

    if ((SIGNAL_SET(signo) & SIGNALS_STOPPING) == 0U) {
        message[length - 2U] = digits[number / PTHREAD_DECIMAL_BASE];
        message[length - 1U] = digits[number % PTHREAD_DECIMAL_BASE];
        (void) pok_error_raise_application_error(message, length);
    }
    for (;;) {
        // Setting the IDLE mode doesn't return.
        (void) pok_partition_set_mode_current(POK_PARTITION_MODE_IDLE);
    }
}

/**
 * @funcname __libc_signal_pending
 *
 * @description
 * Gives the pending signals of the partition. Called in the critical section of
 * the threads.
 *
 * @return The set of these signals.
 *
 * @globals
 * @table
 * @row{posix_config_signals, siginfo_t[], The pending signals, in the order in
 *   which they were sent}
 * @row{pending_n, uint32_t, How many there are}
 * @endtable
 *
 * @locals
 * @table
 * @row{i, uint32_t, The place of a signal}
 * @row{result, sigset_t, The set}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_SIGNAL___LIBC_SIGNAL_PENDING_01}:
 *   @p{__libc_signal_pending()} shall return the set of the pending signals of
 *   the partition.
 *   @traced_from{SRQ_LIBC_SIGNAL_010}
 *   @traces_to{LLRQ_LIBC_SIGNAL___LIBC_SIGNAL_PENDING_01}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_SIGNAL___LIBC_SIGNAL_PENDING_01}:
 *   @p{__libc_signal_pending()} shall return a set in which the bit of a signal
 *   is 1 if @p si_signo of one of the first @p pending_n elements of
 *   @p{posix_config_signals} is its number, and 0 if none is.
 *   @traced_from{HLRQ_LIBC_SIGNAL___LIBC_SIGNAL_PENDING_01}
 *
 * @design
 * 1. Set @p result to @p{0U}.
 *    @llrref{LLRQ_LIBC_SIGNAL___LIBC_SIGNAL_PENDING_01}
 * 2. Set @p i to @p{0U}; then while @p i is less than @p{pending_n}, repeat
 *    (after each pass: increment @p i):
 *    @llrref{LLRQ_LIBC_SIGNAL___LIBC_SIGNAL_PENDING_01}
 *    1. Add the bit @p{SIGNAL_SET(posix_config_signals[i].si_signo)} to
 *       @p result.
 * 3. Return @p result. @llrref{LLRQ_LIBC_SIGNAL___LIBC_SIGNAL_PENDING_01}
 *
 * @calls
 * None.
 */
sigset_t __libc_signal_pending(void)
{
    sigset_t result = 0U;

    for (uint32_t i = 0U; i < pending_n; i++) {
        result |= SIGNAL_SET(posix_config_signals[i].si_signo);
    }

    return result;
}

/**
 * @funcname __libc_signal_take
 *
 * @description
 * Takes a pending signal of a set: the one with the lowest number, and of
 * several with this number the one that was sent first. If a timer has sent it,
 * the timer can send its next one. Called in the critical section of the
 * threads.
 *
 * @params
 * @table
 * @row{set, sigset_t, [in] The set.}
 * @row{info, siginfo_t *, [out] Where the signal is stored, if there is one.}
 * @endtable
 *
 * @return true if a signal of the set was pending, false if not.
 *
 * @globals
 * @table
 * @row{posix_config_signals, siginfo_t[], The pending signals, in the order in
 *   which they were sent}
 * @row{pending_n, uint32_t, How many there are}
 * @endtable
 *
 * @locals
 * @table
 * @row{first, uint32_t, The place of the signal, or pending_n}
 * @row{i, uint32_t, The place of a signal}
 * @row{is_found, bool, Whether there is one}
 * @row{signo, const int, The number of a signal}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_SIGNAL___LIBC_SIGNAL_TAKE_01}: If signals of @p set are
 *   pending, @p{__libc_signal_take()} shall store the one with the lowest
 *   number, and of several with this number the one that was sent first, at
 *   @p info, remove it from the pending ones and return true.
 *   @traced_from{SRQ_LIBC_SIGNAL_014, SRQ_LIBC_SIGNAL_019}
 *   @traces_to{LLRQ_LIBC_SIGNAL___LIBC_SIGNAL_TAKE_01,
 *     LLRQ_LIBC_SIGNAL___LIBC_SIGNAL_TAKE_02}
 * - @hlrid{HLRQ_LIBC_SIGNAL___LIBC_SIGNAL_TAKE_02}: If no signal of @p set is
 *   pending, @p{__libc_signal_take()} shall return false.
 *   @traced_from{SRQ_LIBC_SIGNAL_019}
 *   @traces_to{LLRQ_LIBC_SIGNAL___LIBC_SIGNAL_TAKE_03}
 * - @hlrid{HLRQ_LIBC_SIGNAL___LIBC_SIGNAL_TAKE_03}: If a timer has sent the
 *   signal that it takes, @p{__libc_signal_take()} shall let the timer send
 *   another one.
 *   @traced_from{SRQ_LIBC_TIMER_012}
 *   @traces_to{LLRQ_LIBC_SIGNAL___LIBC_SIGNAL_TAKE_04}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_SIGNAL___LIBC_SIGNAL_TAKE_01}: If the signals of the first
 *   @p pending_n elements of @p{posix_config_signals} contain some of @p set,
 *   @p{__libc_signal_take()} shall copy that one of them to @p info whose
 *   @p si_signo is the lowest, and whose place is the first one of those with
 *   this number, and return true.
 *   @traced_from{HLRQ_LIBC_SIGNAL___LIBC_SIGNAL_TAKE_01}
 * - @llrid{LLRQ_LIBC_SIGNAL___LIBC_SIGNAL_TAKE_02}: In this case,
 *   @p{__libc_signal_take()} shall call @p remove_signal() once with this
 *   place.
 *   @traced_from{HLRQ_LIBC_SIGNAL___LIBC_SIGNAL_TAKE_01}
 * - @llrid{LLRQ_LIBC_SIGNAL___LIBC_SIGNAL_TAKE_03}: If they contain none of
 *   @p set, @p{__libc_signal_take()} shall change nothing and return false.
 *   @traced_from{HLRQ_LIBC_SIGNAL___LIBC_SIGNAL_TAKE_02}
 * - @llrid{LLRQ_LIBC_SIGNAL___LIBC_SIGNAL_TAKE_04}: If they contain some of
 *   @p set, @p{__libc_signal_take()} shall then call @p note_delivery() once
 *   with @p{info}.
 *   @traced_from{HLRQ_LIBC_SIGNAL___LIBC_SIGNAL_TAKE_03}
 *
 * @design
 * 1. Set @p first to @p{pending_n}.
 *    @llrref{LLRQ_LIBC_SIGNAL___LIBC_SIGNAL_TAKE_01},
 *    @llrref{LLRQ_LIBC_SIGNAL___LIBC_SIGNAL_TAKE_03}
 * 2. Set @p i to @p{0U}; then while @p i is less than @p{pending_n}, repeat
 *    (after each pass: increment @p i):
 *    @llrref{LLRQ_LIBC_SIGNAL___LIBC_SIGNAL_TAKE_01},
 *    @llrref{LLRQ_LIBC_SIGNAL___LIBC_SIGNAL_TAKE_03}
 *    1. Set @p signo to @p{posix_config_signals[i].si_signo}.
 *       @llrref{LLRQ_LIBC_SIGNAL___LIBC_SIGNAL_TAKE_01}
 *    2. If @p{SIGNAL_SET(signo) & set} is not equal to @p{0U}, and @p first is
 *       equal to @p{pending_n} or @p signo is less than
 *       @p{posix_config_signals[first].si_signo}:
 *       @llrref{LLRQ_LIBC_SIGNAL___LIBC_SIGNAL_TAKE_01}
 *       1. Set @p first to @p i.
 * 3. Set @p is_found to @p{first < pending_n}.
 *    @llrref{LLRQ_LIBC_SIGNAL___LIBC_SIGNAL_TAKE_01},
 *    @llrref{LLRQ_LIBC_SIGNAL___LIBC_SIGNAL_TAKE_03}
 * 4. If @p is_found is true: @llrref{LLRQ_LIBC_SIGNAL___LIBC_SIGNAL_TAKE_01},
 *    @llrref{LLRQ_LIBC_SIGNAL___LIBC_SIGNAL_TAKE_02},
 *    @llrref{LLRQ_LIBC_SIGNAL___LIBC_SIGNAL_TAKE_03},
 *    @llrref{LLRQ_LIBC_SIGNAL___LIBC_SIGNAL_TAKE_04}
 *    1. Set @p{*info} to @p{posix_config_signals[first]}.
 *       @llrref{LLRQ_LIBC_SIGNAL___LIBC_SIGNAL_TAKE_01}
 *    2. Call @p remove_signal() with the argument @p first.
 *       @llrref{LLRQ_LIBC_SIGNAL___LIBC_SIGNAL_TAKE_02}
 *    3. Call @p note_delivery() with the argument @p info.
 *       @llrref{LLRQ_LIBC_SIGNAL___LIBC_SIGNAL_TAKE_04}
 * 5. Return @p is_found. @llrref{LLRQ_LIBC_SIGNAL___LIBC_SIGNAL_TAKE_01},
 *    @llrref{LLRQ_LIBC_SIGNAL___LIBC_SIGNAL_TAKE_03}
 *
 * @calls
 * - remove_signal()
 * - note_delivery()
 */
bool __libc_signal_take(sigset_t set, siginfo_t *info)
{
    uint32_t first = pending_n;
    bool is_found;

    for (uint32_t i = 0U; i < pending_n; i++) {
        const int signo = posix_config_signals[i].si_signo;

        if (((SIGNAL_SET(signo) & set) != 0U) &&
            ((first == pending_n) ||
             (signo < posix_config_signals[first].si_signo))) {
            first = i;
        }
    }
    is_found = first < pending_n;
    if (is_found) {
        *info = posix_config_signals[first];
        remove_signal(first);
        note_delivery(info);
    }

    return is_found;
}

/**
 * @funcname __libc_signal_withdraw
 *
 * @description
 * Removes the pending signal of a timer, if it has one: a timer has at most
 * one. Called in the critical section of the threads.
 *
 * @params
 * @table
 * @row{timer, unsigned int, [in] The index of the timer plus 1, as in the
 *   signal.}
 * @endtable
 *
 * @globals
 * @table
 * @row{posix_config_signals, siginfo_t[], The pending signals}
 * @row{pending_n, uint32_t, How many signals are pending}
 * @endtable
 *
 * @locals
 * @table
 * @row{place, uint32_t, The place of a signal}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_SIGNAL___LIBC_SIGNAL_WITHDRAW_01}: If a signal of the
 *   timer is pending, @p{__libc_signal_withdraw()} shall remove it, and leave
 *   the others pending in the same order.
 *   @traced_from{SRQ_LIBC_TIMER_008}
 *   @traces_to{LLRQ_LIBC_SIGNAL___LIBC_SIGNAL_WITHDRAW_01}
 * - @hlrid{HLRQ_LIBC_SIGNAL___LIBC_SIGNAL_WITHDRAW_02}: If no signal of the
 *   timer is pending, @p{__libc_signal_withdraw()} shall leave all signals
 *   pending.
 *   @traced_from{SRQ_LIBC_TIMER_008}
 *   @traces_to{LLRQ_LIBC_SIGNAL___LIBC_SIGNAL_WITHDRAW_02}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_SIGNAL___LIBC_SIGNAL_WITHDRAW_01}: If @p{__source} of one
 *   of the first @p pending_n elements of @p{posix_config_signals} is @p timer,
 *   @p{__libc_signal_withdraw()} shall call @p remove_signal() once with the
 *   place of the first of them.
 *   @traced_from{HLRQ_LIBC_SIGNAL___LIBC_SIGNAL_WITHDRAW_01}
 * - @llrid{LLRQ_LIBC_SIGNAL___LIBC_SIGNAL_WITHDRAW_02}: If @p{__source} of none
 *   of them is @p timer, @p{__libc_signal_withdraw()} shall change nothing.
 *   @traced_from{HLRQ_LIBC_SIGNAL___LIBC_SIGNAL_WITHDRAW_02}
 *
 * @design
 * 1. Set @p place to @p{0U}.
 *    @llrref{LLRQ_LIBC_SIGNAL___LIBC_SIGNAL_WITHDRAW_01}
 * 2. While @p place is less than @p{pending_n} and
 *    @p{posix_config_signals[place].__source} is not equal to @p timer:
 *    @llrref{LLRQ_LIBC_SIGNAL___LIBC_SIGNAL_WITHDRAW_01},
 *    @llrref{LLRQ_LIBC_SIGNAL___LIBC_SIGNAL_WITHDRAW_02}
 *    1. Increment @p place.
 * 3. If @p place is less than @p{pending_n}:
 *    @llrref{LLRQ_LIBC_SIGNAL___LIBC_SIGNAL_WITHDRAW_01},
 *    @llrref{LLRQ_LIBC_SIGNAL___LIBC_SIGNAL_WITHDRAW_02}
 *    1. Call @p remove_signal() with the argument @p place.
 *       @llrref{LLRQ_LIBC_SIGNAL___LIBC_SIGNAL_WITHDRAW_01}
 *
 * @calls
 * - remove_signal()
 */
void __libc_signal_withdraw(unsigned int timer)
{
    uint32_t place = 0U;

    while ((place < pending_n) &&
           (posix_config_signals[place].__source != timer)) {
        place++;
    }
    if (place < pending_n) {
        remove_signal(place);
    }
}

/**
 * @funcname __libc_signal_send
 *
 * @description
 * Sends a signal to the partition. If a thread waits for the signal, it gets
 * it. If not, the signal is pending. Called in the critical section of the
 * threads, which the caller then leaves with __libc_signal_leave().
 *
 * There is room for the signals of sigqueue(), and for one signal of each timer
 * and of each message queue. So the signal of one of these, which sends no
 * other one while this is pending, always finds a place.
 *
 * A signal that stops the partition and the one that lets it go on cancel each
 * other.
 *
 * @params
 * @table
 * @row{info, const siginfo_t *, [in] The signal.}
 * @endtable
 *
 * @return 0, or EAGAIN if the signal is from sigqueue() and as many of these
 *         are pending as there is room for.
 *
 * @globals
 * @table
 * @row{posix_config_signals, siginfo_t[], The pending signals, in the order in
 *   which they were sent}
 * @row{pending_n, uint32_t, How many there are}
 * @row{queued_n, uint32_t, How many of them are from sigqueue()}
 * @endtable
 *
 * @locals
 * @table
 * @row{error, int, The error number, or 0}
 * @row{set, const sigset_t, The set with the signal}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_SIGNAL___LIBC_SIGNAL_SEND_01}: If a thread waits for the
 *   signal at @p info, @p{__libc_signal_send()} shall give it to this thread
 *   and return 0.
 *   @traced_from{SRQ_LIBC_SIGNAL_012}
 *   @traces_to{LLRQ_LIBC_SIGNAL___LIBC_SIGNAL_SEND_01}
 * - @hlrid{HLRQ_LIBC_SIGNAL___LIBC_SIGNAL_SEND_02}: If no thread waits for the
 *   signal at @p info, @p sigqueue() has sent it, and less than 32 such signals
 *   are pending, @p{__libc_signal_send()} shall make it pending, behind the
 *   others, and return 0.
 *   @traced_from{SRQ_LIBC_SIGNAL_011, SRQ_LIBC_SIGNAL_013, SRQ_LIBC_SIGNAL_014}
 *   @traces_to{LLRQ_LIBC_SIGNAL___LIBC_SIGNAL_SEND_02,
 *     LLRQ_LIBC_SIGNAL___LIBC_SIGNAL_SEND_06}
 * - @hlrid{HLRQ_LIBC_SIGNAL___LIBC_SIGNAL_SEND_03}: If no thread waits for the
 *   signal at @p info, @p sigqueue() has sent it, and 32 such signals are
 *   pending, @p{__libc_signal_send()} shall return @p{EAGAIN}.
 *   @traced_from{SRQ_LIBC_SIGNAL_011}
 *   @traces_to{LLRQ_LIBC_SIGNAL___LIBC_SIGNAL_SEND_03}
 * - @hlrid{HLRQ_LIBC_SIGNAL___LIBC_SIGNAL_SEND_04}: If the signal at @p info is
 *   SIGSTOP, SIGTSTP, SIGTTIN or SIGTTOU, @p{__libc_signal_send()} shall remove
 *   all pending signals SIGCONT.
 *   @traced_from{SRQ_LIBC_SIGNAL_018}
 *   @traces_to{LLRQ_LIBC_SIGNAL___LIBC_SIGNAL_SEND_04}
 * - @hlrid{HLRQ_LIBC_SIGNAL___LIBC_SIGNAL_SEND_05}: If the signal at @p info is
 *   SIGCONT, @p{__libc_signal_send()} shall remove all pending signals SIGSTOP,
 *   SIGTSTP, SIGTTIN and SIGTTOU.
 *   @traced_from{SRQ_LIBC_SIGNAL_018}
 *   @traces_to{LLRQ_LIBC_SIGNAL___LIBC_SIGNAL_SEND_05}
 * - @hlrid{HLRQ_LIBC_SIGNAL___LIBC_SIGNAL_SEND_06}: If no thread waits for the
 *   signal at @p info, and a timer or a message queue has sent it,
 *   @p{__libc_signal_send()} shall make it pending, behind the others, and
 *   return 0.
 *   @traced_from{SRQ_LIBC_TIMER_012, SRQ_LIBC_MQ_021}
 *   @traces_to{LLRQ_LIBC_SIGNAL___LIBC_SIGNAL_SEND_07}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_SIGNAL___LIBC_SIGNAL_SEND_01}: @p{__libc_signal_send()}
 *   shall call @p give_signal() once with @p info, and return 0 if the result
 *   is true.
 *   @traced_from{HLRQ_LIBC_SIGNAL___LIBC_SIGNAL_SEND_01}
 * - @llrid{LLRQ_LIBC_SIGNAL___LIBC_SIGNAL_SEND_02}: If the result is false,
 *   @p{__source} of @p info is 0, and @p queued_n is less than
 *   @p{SIGQUEUE_MAX}, @p{__libc_signal_send()} shall copy the signal at @p info
 *   to the element @p pending_n of @p{posix_config_signals}, increment
 *   @p pending_n and @p queued_n and return 0.
 *   @traced_from{HLRQ_LIBC_SIGNAL___LIBC_SIGNAL_SEND_02}
 * - @llrid{LLRQ_LIBC_SIGNAL___LIBC_SIGNAL_SEND_03}: If the result is false,
 *   @p{__source} of @p info is 0, and @p queued_n is not less than
 *   @p{SIGQUEUE_MAX}, @p{__libc_signal_send()} shall return @p{EAGAIN}.
 *   @traced_from{HLRQ_LIBC_SIGNAL___LIBC_SIGNAL_SEND_03}
 * - @llrid{LLRQ_LIBC_SIGNAL___LIBC_SIGNAL_SEND_04}: If @p si_signo of @p info
 *   is in @p{SIGNALS_STOPPING}, @p{__libc_signal_send()} shall call
 *   @p{__libc_signal_discard()} once with the set of @p{SIGCONT} before
 *   @p give_signal().
 *   @traced_from{HLRQ_LIBC_SIGNAL___LIBC_SIGNAL_SEND_04}
 * - @llrid{LLRQ_LIBC_SIGNAL___LIBC_SIGNAL_SEND_05}: If @p si_signo of @p info
 *   is @p{SIGCONT}, @p{__libc_signal_send()} shall call
 *   @p{__libc_signal_discard()} once with @p{SIGNALS_STOPPING} before
 *   @p give_signal().
 *   @traced_from{HLRQ_LIBC_SIGNAL___LIBC_SIGNAL_SEND_05}
 * - @llrid{LLRQ_LIBC_SIGNAL___LIBC_SIGNAL_SEND_06}: If @p si_signo of @p info
 *   is neither in @p{SIGNALS_STOPPING} nor @p{SIGCONT},
 *   @p{__libc_signal_send()} shall not call @p{__libc_signal_discard()}.
 *   @traced_from{HLRQ_LIBC_SIGNAL___LIBC_SIGNAL_SEND_02}
 * - @llrid{LLRQ_LIBC_SIGNAL___LIBC_SIGNAL_SEND_07}: If the result is false and
 *   @p{__source} of @p info is not 0, @p{__libc_signal_send()} shall copy the
 *   signal at @p info to the element @p pending_n of @p{posix_config_signals},
 *   increment @p pending_n and return 0.
 *   @traced_from{HLRQ_LIBC_SIGNAL___LIBC_SIGNAL_SEND_06}
 *
 * @design
 * 1. Set @p set to @p{SIGNAL_SET(info->si_signo)}.
 *    @llrref{LLRQ_LIBC_SIGNAL___LIBC_SIGNAL_SEND_04}
 * 2. Set @p error to @p 0. @llrref{LLRQ_LIBC_SIGNAL___LIBC_SIGNAL_SEND_01},
 *    @llrref{LLRQ_LIBC_SIGNAL___LIBC_SIGNAL_SEND_02},
 *    @llrref{LLRQ_LIBC_SIGNAL___LIBC_SIGNAL_SEND_07}
 * 3. If @p{set & SIGNALS_STOPPING} is not equal to @p{0U}:
 *    @llrref{LLRQ_LIBC_SIGNAL___LIBC_SIGNAL_SEND_04},
 *    @llrref{LLRQ_LIBC_SIGNAL___LIBC_SIGNAL_SEND_06}
 *    1. Call @p{__libc_signal_discard()} with the argument
 *       @p{SIGNAL_SET(SIGCONT)}.
 *       @llrref{LLRQ_LIBC_SIGNAL___LIBC_SIGNAL_SEND_04}
 * 4. Otherwise, if @p{info->si_signo} is equal to @p{SIGCONT}:
 *    @llrref{LLRQ_LIBC_SIGNAL___LIBC_SIGNAL_SEND_05},
 *    @llrref{LLRQ_LIBC_SIGNAL___LIBC_SIGNAL_SEND_06}
 *    1. Call @p{__libc_signal_discard()} with the argument
 *       @p{SIGNALS_STOPPING}. @llrref{LLRQ_LIBC_SIGNAL___LIBC_SIGNAL_SEND_05}
 * 5. If @p{give_signal(info)} is false:
 *    @llrref{LLRQ_LIBC_SIGNAL___LIBC_SIGNAL_SEND_01},
 *    @llrref{LLRQ_LIBC_SIGNAL___LIBC_SIGNAL_SEND_02},
 *    @llrref{LLRQ_LIBC_SIGNAL___LIBC_SIGNAL_SEND_03},
 *    @llrref{LLRQ_LIBC_SIGNAL___LIBC_SIGNAL_SEND_07}
 *    1. If @p{info->__source} is not equal to @p{0U}:
 *       @llrref{LLRQ_LIBC_SIGNAL___LIBC_SIGNAL_SEND_07}
 *       1. Set @p{posix_config_signals[pending_n]} to @p{*info}.
 *       2. Increment @p{pending_n}.
 *    2. Otherwise, if @p{queued_n} is less than @p{(uint32_t) SIGQUEUE_MAX}:
 *       @llrref{LLRQ_LIBC_SIGNAL___LIBC_SIGNAL_SEND_02}
 *       1. Set @p{posix_config_signals[pending_n]} to @p{*info}.
 *       2. Increment @p{pending_n}.
 *       3. Increment @p{queued_n}.
 *    3. Otherwise: @llrref{LLRQ_LIBC_SIGNAL___LIBC_SIGNAL_SEND_03}
 *       1. Set @p error to @p{EAGAIN}.
 * 6. Return @p error. @llrref{LLRQ_LIBC_SIGNAL___LIBC_SIGNAL_SEND_01},
 *    @llrref{LLRQ_LIBC_SIGNAL___LIBC_SIGNAL_SEND_02},
 *    @llrref{LLRQ_LIBC_SIGNAL___LIBC_SIGNAL_SEND_03},
 *    @llrref{LLRQ_LIBC_SIGNAL___LIBC_SIGNAL_SEND_07}
 *
 * @calls
 * - `__libc_signal_discard()`
 * - give_signal()
 */
int __libc_signal_send(const siginfo_t *info)
{
    const sigset_t set = SIGNAL_SET(info->si_signo);
    int error = 0;

    if ((set & SIGNALS_STOPPING) != 0U) {
        __libc_signal_discard(SIGNAL_SET(SIGCONT));
    } else if (info->si_signo == SIGCONT) {
        __libc_signal_discard(SIGNALS_STOPPING);
    } else {
        // It has nothing to do with stopping.
    }

    if (!give_signal(info)) {
        if (info->__source != 0U) {
            // There is room for one signal of each timer and message queue.
            posix_config_signals[pending_n] = *info;
            pending_n++;
        } else if (queued_n < (uint32_t) SIGQUEUE_MAX) {
            posix_config_signals[pending_n] = *info;
            pending_n++;
            queued_n++;
        } else {
            error = EAGAIN;
        }
    }

    return error;
}

/**
 * @funcname await_signal
 *
 * @description
 * Takes a pending signal of a set, or waits until another thread sends one, a
 * time has come, or a signal that is not in the set interrupts the thread. The
 * thread that sends the signal stores it for this one. If another signal has
 * interrupted the thread, a function has handled it when await_signal()
 * returns.
 *
 * @params
 * @table
 * @row{awaited, sigset_t, [in] The set, without SIGKILL and SIGSTOP.}
 * @row{timeout, const struct timespec *, [in] The time-out of the caller: only
 *   whether it is one counts.}
 * @row{limit, const struct timespec *, [in] When the wait ends
 *   (CLOCK_MONOTONIC), or NULL if there is no limit.}
 * @row{place, uint64_t *, [in,out] The place among the waiting threads, 0 at
 *   first.}
 * @row{before, uint32_t, [in] What @p interruptions of the calling thread was
 *   before: if it is another number now, a signal has come just before.}
 * @row{info, siginfo_t *, [out] Where the signal is stored.}
 * @endtable
 *
 * @return 0; ETIMEDOUT if none has come in time; EINTR if another signal has
 *         interrupted the thread; EINVAL if the time-out isn't one; EDEADLK if
 *         the thread may not wait (the error handler).
 *
 * @globals
 * @table
 * @row{kshd, jet_kernel_shared_t, The data that the kernel shares with the
 *   partition}
 * @row{posix_config_threads, __libc_thread_t[], What libc keeps for each
 *   thread}
 * @row{awaiting, unsigned int, How many threads wait for a signal}
 * @row{__libc_thread_section, msection_t, The critical section of the threads
 *   and of what they wait for}
 * @endtable
 *
 * @locals
 * @table
 * @row{error, int, The error number, or 0}
 * @row{self, __libc_thread_t *, What libc keeps for the calling thread}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_SIGNAL_AWAIT_SIGNAL_01}: If a signal of @p awaited is
 *   pending, @p await_signal() shall take it as @p{__libc_signal_take()} does,
 *   and return 0.
 *   @traced_from{SRQ_LIBC_SIGNAL_019}
 *   @traces_to{LLRQ_LIBC_SIGNAL_AWAIT_SIGNAL_01,
 *     LLRQ_LIBC_SIGNAL_AWAIT_SIGNAL_04}
 * - @hlrid{HLRQ_LIBC_SIGNAL_AWAIT_SIGNAL_02}: If no signal of @p awaited is
 *   pending, @p await_signal() shall let the calling thread wait until another
 *   one sends such a signal, store it at @p info and return 0.
 *   @traced_from{SRQ_LIBC_SIGNAL_019}
 *   @traces_to{LLRQ_LIBC_SIGNAL_AWAIT_SIGNAL_03,
 *     LLRQ_LIBC_SIGNAL_AWAIT_SIGNAL_04}
 * - @hlrid{HLRQ_LIBC_SIGNAL_AWAIT_SIGNAL_03}: If the time @p limit comes before
 *   that, @p await_signal() shall return @p{ETIMEDOUT}.
 *   @traced_from{SRQ_LIBC_SIGNAL_021}
 *   @traces_to{LLRQ_LIBC_SIGNAL_AWAIT_SIGNAL_03}
 * - @hlrid{HLRQ_LIBC_SIGNAL_AWAIT_SIGNAL_04}: If no signal of @p awaited is
 *   pending, and the nanoseconds at @p timeout are negative or 1000000000 or
 *   more, @p await_signal() shall return @p{EINVAL} without waiting.
 *   @traced_from{SRQ_LIBC_SIGNAL_021}
 *   @traces_to{LLRQ_LIBC_SIGNAL_AWAIT_SIGNAL_02}
 * - @hlrid{HLRQ_LIBC_SIGNAL_AWAIT_SIGNAL_05}: If no signal of @p awaited is
 *   pending, and the calling thread may not wait, @p await_signal() shall
 *   return @p{EDEADLK}.
 *   @traced_from{SRQ_LIBC_SIGNAL_019}
 *   @traces_to{LLRQ_LIBC_SIGNAL_AWAIT_SIGNAL_03}
 * - @hlrid{HLRQ_LIBC_SIGNAL_AWAIT_SIGNAL_06}: If another signal interrupts the
 *   calling thread while it waits, or a function has handled one just before so
 *   that @p before is no longer the number of interruptions, @p await_signal()
 *   shall return @p{EINTR}.
 *   @traced_from{SRQ_LIBC_SIGNAL_029, SRQ_LIBC_SIGNAL_030}
 *   @traces_to{LLRQ_LIBC_SIGNAL_AWAIT_SIGNAL_03,
 *     LLRQ_LIBC_SIGNAL_AWAIT_SIGNAL_05}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_SIGNAL_AWAIT_SIGNAL_01}: If @p{__libc_signal_take()}
 *   returns true for @p awaited and @p info, @p await_signal() shall return 0
 *   without waiting.
 *   @traced_from{HLRQ_LIBC_SIGNAL_AWAIT_SIGNAL_01}
 * - @llrid{LLRQ_LIBC_SIGNAL_AWAIT_SIGNAL_02}: If it returns false and
 *   @p{__libc_is_limit()} returns false for @p timeout, @p await_signal() shall
 *   return @p{EINVAL} without waiting.
 *   @traced_from{HLRQ_LIBC_SIGNAL_AWAIT_SIGNAL_04}
 * - @llrid{LLRQ_LIBC_SIGNAL_AWAIT_SIGNAL_03}: If it returns false,
 *   @p{__libc_is_limit()} returns true for @p{timeout}, and @p interruptions of
 *   the calling thread is equal to @p{before}, @p await_signal() shall set
 *   @p awaited of the element of @p{posix_config_threads} for the calling
 *   thread to @p awaited and its @p received to @p info, call @p{__libc_wait()}
 *   once with the address of @p{awaiting}, @p{CLOCK_MONOTONIC}, @p limit and
 *   @p place, and return the result.
 *   @traced_from{HLRQ_LIBC_SIGNAL_AWAIT_SIGNAL_02,
 *     HLRQ_LIBC_SIGNAL_AWAIT_SIGNAL_03, HLRQ_LIBC_SIGNAL_AWAIT_SIGNAL_05,
 *     HLRQ_LIBC_SIGNAL_AWAIT_SIGNAL_06}
 * - @llrid{LLRQ_LIBC_SIGNAL_AWAIT_SIGNAL_04}: @p await_signal() shall do all
 *   this in the critical section @p{__libc_thread_section}.
 *   @traced_from{HLRQ_LIBC_SIGNAL_AWAIT_SIGNAL_01,
 *     HLRQ_LIBC_SIGNAL_AWAIT_SIGNAL_02}
 * - @llrid{LLRQ_LIBC_SIGNAL_AWAIT_SIGNAL_05}: If @p{__libc_signal_take()}
 *   returns false, @p{__libc_is_limit()} returns true for @p{timeout}, and
 *   @p interruptions of the calling thread is not equal to @p{before},
 *   @p await_signal() shall return @p{EINTR} without waiting.
 *   @traced_from{HLRQ_LIBC_SIGNAL_AWAIT_SIGNAL_06}
 *
 * @design
 * 1. Set @p self to the address of
 *    @p{posix_config_threads[kshd.current_thread_id]}.
 *    @llrref{LLRQ_LIBC_SIGNAL_AWAIT_SIGNAL_03}
 * 2. Set @p error to @p 0. @llrref{LLRQ_LIBC_SIGNAL_AWAIT_SIGNAL_01}
 * 3. Call @p msection_enter() with the address of @p{__libc_thread_section}.
 *    @llrref{LLRQ_LIBC_SIGNAL_AWAIT_SIGNAL_04}
 * 4. If @p{__libc_signal_take(awaited, info)} is false:
 *    @llrref{LLRQ_LIBC_SIGNAL_AWAIT_SIGNAL_01},
 *    @llrref{LLRQ_LIBC_SIGNAL_AWAIT_SIGNAL_02},
 *    @llrref{LLRQ_LIBC_SIGNAL_AWAIT_SIGNAL_03},
 *    @llrref{LLRQ_LIBC_SIGNAL_AWAIT_SIGNAL_05}
 *    1. If @p{__libc_is_limit(timeout)} is false:
 *       @llrref{LLRQ_LIBC_SIGNAL_AWAIT_SIGNAL_02}
 *       1. Set @p error to @p{EINVAL}.
 *    2. Otherwise, if @p{self->interruptions} is not equal to @p{before}:
 *       @llrref{LLRQ_LIBC_SIGNAL_AWAIT_SIGNAL_05}
 *       1. Set @p error to @p{EINTR}.
 *    3. Otherwise: @llrref{LLRQ_LIBC_SIGNAL_AWAIT_SIGNAL_03}
 *       1. Set @p{self->awaited} to @p awaited.
 *       2. Set @p{self->received} to @p info.
 *       3. Call @p{__libc_wait()} with the arguments the address of
 *          @p{awaiting}, @p{CLOCK_MONOTONIC}, @p limit and @p place, and store
 *          the result in @p error.
 * 5. Call @p msection_leave() with the address of @p{__libc_thread_section}.
 *    @llrref{LLRQ_LIBC_SIGNAL_AWAIT_SIGNAL_04}
 * 6. Return @p error. @llrref{LLRQ_LIBC_SIGNAL_AWAIT_SIGNAL_01},
 *    @llrref{LLRQ_LIBC_SIGNAL_AWAIT_SIGNAL_02},
 *    @llrref{LLRQ_LIBC_SIGNAL_AWAIT_SIGNAL_03},
 *    @llrref{LLRQ_LIBC_SIGNAL_AWAIT_SIGNAL_05}
 *
 * @calls
 * - msection_enter()
 * - `__libc_signal_take()`
 * - `__libc_is_limit()`
 * - `__libc_wait()`
 * - msection_leave()
 */
static int await_signal(sigset_t awaited, const struct timespec *timeout,
                        const struct timespec *limit, uint64_t *place,
                        uint32_t before, siginfo_t *info)
{
    __libc_thread_t *self = &posix_config_threads[kshd.current_thread_id];
    int error = 0;

    msection_enter(&__libc_thread_section);
    if (!__libc_signal_take(awaited, info)) {
        if (!__libc_is_limit(timeout)) {
            error = EINVAL;
        } else if (self->interruptions != before) {
            // The signal has come after the last look at the number.
            error = EINTR;
        } else {
            // The thread that sends the signal stores it for this one.
            self->awaited = awaited;
            self->received = info;
            error = __libc_wait(&awaiting, CLOCK_MONOTONIC, limit, place);
        }
    }
    msection_leave(&__libc_thread_section);

    return error;
}

/**
 * @funcname __libc_signal_wait
 *
 * @description
 * Takes a pending signal of a set, or waits until another thread sends one: the
 * common part of sigwait(), sigwaitinfo() and sigtimedwait().
 *
 * Another signal, which is not in the set, can interrupt the thread. After a
 * function has handled it, the thread waits again until the same time, unless
 * the caller wants to know of it and the action of the signal has not the flag
 * SA_RESTART.
 *
 * @params
 * @table
 * @row{set, sigset_t, [in] The set. SIGKILL and SIGSTOP in it have no effect.}
 * @row{timeout, const struct timespec *, [in] How long the thread waits at
 *   most, or NULL if there is no limit.}
 * @row{may_fail, bool, [in] Whether a signal without the flag SA_RESTART lets
 *   the function fail.}
 * @row{info, siginfo_t *, [out] Where the signal is stored.}
 * @endtable
 *
 * @return 0; ETIMEDOUT if none has come in time; EINTR if a function has
 *         handled another signal, only if @p may_fail is true; EINVAL if the
 *         time-out isn't one; EDEADLK if the thread may not wait (the error
 *         handler).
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
 * @row{before, uint32_t, How many signals without the flag SA_RESTART have
 *   interrupted the thread before}
 * @row{error, int, The error number, or 0}
 * @row{limit, struct timespec, When the wait ends}
 * @row{place, uint64_t, The place among the waiting threads}
 * @row{self, const __libc_thread_t *, What libc keeps for the calling thread}
 * @row{until, const struct timespec *, The address of limit, or NULL if there
 *   is no limit}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_SIGNAL___LIBC_SIGNAL_WAIT_01}: If a signal of @p set other
 *   than SIGKILL and SIGSTOP is pending, or as soon as another thread sends
 *   one, @p{__libc_signal_wait()} shall take it, store it at @p info and return
 *   0.
 *   @traced_from{SRQ_LIBC_SIGNAL_019}
 *   @traces_to{LLRQ_LIBC_SIGNAL___LIBC_SIGNAL_WAIT_01,
 *     LLRQ_LIBC_SIGNAL___LIBC_SIGNAL_WAIT_02}
 * - @hlrid{HLRQ_LIBC_SIGNAL___LIBC_SIGNAL_WAIT_02}: If none is sent within the
 *   time at @p timeout, measured by the clock @p{CLOCK_MONOTONIC},
 *   @p{__libc_signal_wait()} shall return @p{ETIMEDOUT}.
 *   @traced_from{SRQ_LIBC_SIGNAL_021}
 *   @traces_to{LLRQ_LIBC_SIGNAL___LIBC_SIGNAL_WAIT_02}
 * - @hlrid{HLRQ_LIBC_SIGNAL___LIBC_SIGNAL_WAIT_03}: If a function handles
 *   another signal in the calling thread while it waits, the action of this
 *   signal has not the flag @p{SA_RESTART}, and @p may_fail is true,
 *   @p{__libc_signal_wait()} shall return @p{EINTR}.
 *   @traced_from{SRQ_LIBC_SIGNAL_029}
 *   @traces_to{LLRQ_LIBC_SIGNAL___LIBC_SIGNAL_WAIT_03}
 * - @hlrid{HLRQ_LIBC_SIGNAL___LIBC_SIGNAL_WAIT_04}: If @p may_fail is false, or
 *   all signals that interrupt the calling thread have the flag @p{SA_RESTART},
 *   @p{__libc_signal_wait()} shall let the thread wait again after a function
 *   has handled such a signal, with the same place among the waiting threads
 *   and until the same time.
 *   @traced_from{SRQ_LIBC_SIGNAL_029, SRQ_LIBC_SIGNAL_030}
 *   @traces_to{LLRQ_LIBC_SIGNAL___LIBC_SIGNAL_WAIT_04}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_SIGNAL___LIBC_SIGNAL_WAIT_01}: @p{__libc_signal_wait()}
 *   shall only use the signals of @p set that are in @p{SIGNALS_BLOCKABLE}.
 *   @traced_from{HLRQ_LIBC_SIGNAL___LIBC_SIGNAL_WAIT_01}
 * - @llrid{LLRQ_LIBC_SIGNAL___LIBC_SIGNAL_WAIT_02}: @p{__libc_signal_wait()}
 *   shall call @p await_signal() with these signals, @p timeout, the time that
 *   @p{__libc_limit_after()} has given for @p timeout once at the start, the
 *   address of a number that is 0 at first, @p interruptions of the calling
 *   thread (the number at the start if @p may_fail is true, and the one just
 *   before the call if it is false), and @p info, and return its last result.
 *   @traced_from{HLRQ_LIBC_SIGNAL___LIBC_SIGNAL_WAIT_01,
 *     HLRQ_LIBC_SIGNAL___LIBC_SIGNAL_WAIT_02}
 * - @llrid{LLRQ_LIBC_SIGNAL___LIBC_SIGNAL_WAIT_03}: If @p await_signal()
 *   returns @p{EINTR}, @p may_fail is true, and @p interruptions of the calling
 *   thread is another number than at the start, @p{__libc_signal_wait()} shall
 *   return @p{EINTR}.
 *   @traced_from{HLRQ_LIBC_SIGNAL___LIBC_SIGNAL_WAIT_03}
 * - @llrid{LLRQ_LIBC_SIGNAL___LIBC_SIGNAL_WAIT_04}: If @p await_signal()
 *   returns @p{EINTR}, and @p may_fail is false or @p interruptions of the
 *   calling thread is the same as at the start, @p{__libc_signal_wait()} shall
 *   call it again.
 *   @traced_from{HLRQ_LIBC_SIGNAL___LIBC_SIGNAL_WAIT_04}
 *
 * @design
 * 1. Set @p self to the address of
 *    @p{posix_config_threads[kshd.current_thread_id]}.
 *    @llrref{LLRQ_LIBC_SIGNAL___LIBC_SIGNAL_WAIT_03},
 *    @llrref{LLRQ_LIBC_SIGNAL___LIBC_SIGNAL_WAIT_04}
 * 2. Set @p before to @p{self->interruptions}.
 *    @llrref{LLRQ_LIBC_SIGNAL___LIBC_SIGNAL_WAIT_03},
 *    @llrref{LLRQ_LIBC_SIGNAL___LIBC_SIGNAL_WAIT_04}
 * 3. Set @p until to @p{__libc_limit_after(timeout, &limit)}.
 *    @llrref{LLRQ_LIBC_SIGNAL___LIBC_SIGNAL_WAIT_02}
 * 4. Set @p place to @p{0U}. @llrref{LLRQ_LIBC_SIGNAL___LIBC_SIGNAL_WAIT_02}
 * 5. Repeat the following while @p error is equal to @p{EINTR}, and @p may_fail
 *    is false or @p{self->interruptions} is equal to @p before (at least once):
 *    @llrref{LLRQ_LIBC_SIGNAL___LIBC_SIGNAL_WAIT_02},
 *    @llrref{LLRQ_LIBC_SIGNAL___LIBC_SIGNAL_WAIT_03},
 *    @llrref{LLRQ_LIBC_SIGNAL___LIBC_SIGNAL_WAIT_04}
 *    1. If @p may_fail is false:
 *       @llrref{LLRQ_LIBC_SIGNAL___LIBC_SIGNAL_WAIT_02}
 *       1. Set @p before to @p{self->interruptions}.
 *    2. Call @p await_signal() with the arguments @p{set & SIGNALS_BLOCKABLE},
 *       @p timeout, @p until, the address of @p{place}, @p before and @p info,
 *       and store the result in @p error.
 *       @llrref{LLRQ_LIBC_SIGNAL___LIBC_SIGNAL_WAIT_01},
 *       @llrref{LLRQ_LIBC_SIGNAL___LIBC_SIGNAL_WAIT_02}
 * 6. Return @p error. @llrref{LLRQ_LIBC_SIGNAL___LIBC_SIGNAL_WAIT_02},
 *    @llrref{LLRQ_LIBC_SIGNAL___LIBC_SIGNAL_WAIT_03}
 *
 * @calls
 * - `__libc_limit_after()`
 * - await_signal()
 */
int __libc_signal_wait(sigset_t set, const struct timespec *timeout,
                       bool may_fail, siginfo_t *info)
{
    const __libc_thread_t *self =
        &posix_config_threads[kshd.current_thread_id];
    uint32_t before = self->interruptions;
    struct timespec limit;
    const struct timespec *until = __libc_limit_after(timeout, &limit);
    uint64_t place = 0U;
    int error;

    // The function that handles a signal has run when await_signal() returns.
    do {
        if (!may_fail) {
            before = self->interruptions;
        }
        error = await_signal(set & SIGNALS_BLOCKABLE, timeout, until, &place,
                             before, info);
    } while ((error == EINTR) &&
             (!may_fail || (self->interruptions == before)));

    return error;
}

/**
 * @funcname is_taker
 *
 * @description
 * Tells whether a thread can take a signal of a set: it is a thread of POSIX,
 * and doesn't block all of them.
 *
 * @params
 * @table
 * @row{id, uint32_t, [in] The ID of the thread.}
 * @row{set, sigset_t, [in] The set.}
 * @endtable
 *
 * @return true if it can, false if not.
 *
 * @globals
 * @table
 * @row{posix_config_threads, __libc_thread_t[], What libc keeps for each
 *   thread}
 * @endtable
 *
 * @locals
 * None.
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_SIGNAL_IS_TAKER_01}: If @p id is a thread of POSIX that
 *   does not block at least one signal of @p set, @p is_taker() shall return
 *   true.
 *   @traced_from{SRQ_LIBC_SIGNAL_013, SRQ_LIBC_SIGNAL_028}
 *   @traces_to{LLRQ_LIBC_SIGNAL_IS_TAKER_01}
 * - @hlrid{HLRQ_LIBC_SIGNAL_IS_TAKER_02}: If @p id is not a thread of POSIX,
 *   @p is_taker() shall return false.
 *   @traced_from{SRQ_LIBC_SIGNAL_028}
 *   @traces_to{LLRQ_LIBC_SIGNAL_IS_TAKER_02}
 * - @hlrid{HLRQ_LIBC_SIGNAL_IS_TAKER_03}: If the thread @p id blocks all
 *   signals of @p set, or @p set is empty, @p is_taker() shall return false.
 *   @traced_from{SRQ_LIBC_SIGNAL_013}
 *   @traces_to{LLRQ_LIBC_SIGNAL_IS_TAKER_03}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_SIGNAL_IS_TAKER_01}: If @p priority of the element @p id
 *   of @p{posix_config_threads} is not 0, and a bit of @p set is 0 in its
 *   @p blocked, @p is_taker() shall return true.
 *   @traced_from{HLRQ_LIBC_SIGNAL_IS_TAKER_01}
 * - @llrid{LLRQ_LIBC_SIGNAL_IS_TAKER_02}: If @p priority of this element is 0,
 *   @p is_taker() shall return false.
 *   @traced_from{HLRQ_LIBC_SIGNAL_IS_TAKER_02}
 * - @llrid{LLRQ_LIBC_SIGNAL_IS_TAKER_03}: If all bits of @p set are 1 in
 *   @p blocked of this element, @p is_taker() shall return false.
 *   @traced_from{HLRQ_LIBC_SIGNAL_IS_TAKER_03}
 *
 * @design
 * 1. Return whether @p{posix_config_threads[id].priority} is not equal to
 *    @p{0U} and @p{set & ~posix_config_threads[id].blocked} is not equal to
 *    @p{0U}. @llrref{LLRQ_LIBC_SIGNAL_IS_TAKER_01},
 *    @llrref{LLRQ_LIBC_SIGNAL_IS_TAKER_02},
 *    @llrref{LLRQ_LIBC_SIGNAL_IS_TAKER_03}
 *
 * @calls
 * None.
 */
static bool is_taker(uint32_t id, sigset_t set)
{
    return (posix_config_threads[id].priority != 0U) &&
           ((set & ~posix_config_threads[id].blocked) != 0U);
}

/**
 * @funcname first_taker
 *
 * @description
 * Finds the thread that is the first one to take a signal of a set: the one
 * with the highest priority, and of several the one that was created first.
 *
 * @params
 * @table
 * @row{set, sigset_t, [in] The set.}
 * @endtable
 *
 * @return The ID of the thread, or PTHREAD_ID_NONE if there is none.
 *
 * @globals
 * @table
 * @row{kshd, jet_kernel_shared_t, The data that the kernel shares with the
 *   partition}
 * @endtable
 *
 * @locals
 * @table
 * @row{first, uint32_t, The first one of those that were looked at}
 * @row{i, uint32_t, The ID of a thread}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_SIGNAL_FIRST_TAKER_01}: If threads can take a signal of
 *   @p set, @p first_taker() shall return the one with the highest priority of
 *   them, and of several the one that was created first.
 *   @traced_from{SRQ_LIBC_SIGNAL_028}
 *   @traces_to{LLRQ_LIBC_SIGNAL_FIRST_TAKER_01}
 * - @hlrid{HLRQ_LIBC_SIGNAL_FIRST_TAKER_02}: If no thread can take a signal of
 *   @p set, @p first_taker() shall return 0.
 *   @traced_from{SRQ_LIBC_SIGNAL_013}
 *   @traces_to{LLRQ_LIBC_SIGNAL_FIRST_TAKER_02}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_SIGNAL_FIRST_TAKER_01}: Of the threads from 1 to
 *   @p{kshd.max_n_threads} minus 1 for which @p is_taker() returns true with
 *   @p{set}, @p first_taker() shall return the one with the greatest
 *   @p priority in @p{kshd.tshd}, and of several the one with the lowest ID.
 *   @traced_from{HLRQ_LIBC_SIGNAL_FIRST_TAKER_01}
 * - @llrid{LLRQ_LIBC_SIGNAL_FIRST_TAKER_02}: If there is no such thread,
 *   @p first_taker() shall return @p{PTHREAD_ID_NONE}.
 *   @traced_from{HLRQ_LIBC_SIGNAL_FIRST_TAKER_02}
 *
 * @design
 * 1. Set @p first to @p{PTHREAD_ID_NONE}.
 *    @llrref{LLRQ_LIBC_SIGNAL_FIRST_TAKER_02}
 * 2. Set @p i to @p{1U}; then while @p i is less than @p{kshd.max_n_threads},
 *    repeat (after each pass: increment @p i):
 *    @llrref{LLRQ_LIBC_SIGNAL_FIRST_TAKER_01},
 *    @llrref{LLRQ_LIBC_SIGNAL_FIRST_TAKER_02}
 *    1. If @p{is_taker(i, set)} is true, and @p first is equal to
 *       @p{PTHREAD_ID_NONE} or @p{kshd.tshd[i].priority} is greater than
 *       @p{kshd.tshd[first].priority}:
 *       1. Set @p first to @p i. @llrref{LLRQ_LIBC_SIGNAL_FIRST_TAKER_01}
 * 3. Return @p first. @llrref{LLRQ_LIBC_SIGNAL_FIRST_TAKER_01},
 *    @llrref{LLRQ_LIBC_SIGNAL_FIRST_TAKER_02}
 *
 * @calls
 * - is_taker()
 */
static uint32_t first_taker(sigset_t set)
{
    uint32_t first = PTHREAD_ID_NONE;

    for (uint32_t i = 1U; i < kshd.max_n_threads; i++) {
        if (is_taker(i, set) &&
            ((first == PTHREAD_ID_NONE) ||
             (kshd.tshd[i].priority > kshd.tshd[first].priority))) {
            first = i;
        }
    }

    return first;
}

/**
 * @funcname request_handlers
 *
 * @description
 * Chooses a thread for each pending signal that a function of the application
 * handles, if a thread does not block it. The kernel interrupts the calling
 * thread when it leaves the critical section, and another one as soon as it
 * runs. If such a thread waits in the library, its wait ends.
 *
 * The signals stay pending until the thread takes them itself: if it blocks one
 * of them before that, another thread can have it. Called in the critical
 * section of the threads.
 *
 * @globals
 * @table
 * @row{kshd, jet_kernel_shared_t, The data that the kernel shares with the
 *   partition}
 * @row{posix_config_threads, __libc_thread_t[], What libc keeps for each
 *   thread}
 * @row{__libc_signals_caught, sigset_t, The signals that functions of the
 *   application handle}
 * @endtable
 *
 * @locals
 * @table
 * @row{id, uint32_t, The ID of a thread}
 * @row{left, sigset_t, The signals that have no thread yet}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_SIGNAL_REQUEST_HANDLERS_01}: If a function handles a
 *   pending signal, and the calling thread is a thread of POSIX that does not
 *   block it, @p request_handlers() shall let this signal interrupt the calling
 *   thread.
 *   @traced_from{SRQ_LIBC_SIGNAL_024, SRQ_LIBC_SIGNAL_028}
 *   @traces_to{LLRQ_LIBC_SIGNAL_REQUEST_HANDLERS_01,
 *     LLRQ_LIBC_SIGNAL_REQUEST_HANDLERS_02}
 * - @hlrid{HLRQ_LIBC_SIGNAL_REQUEST_HANDLERS_02}: If a function handles a
 *   pending signal, and the calling thread cannot take it,
 *   @p request_handlers() shall let it interrupt the thread with the highest
 *   priority that does not block it, and of several the one that was created
 *   first.
 *   @traced_from{SRQ_LIBC_SIGNAL_024, SRQ_LIBC_SIGNAL_028}
 *   @traces_to{LLRQ_LIBC_SIGNAL_REQUEST_HANDLERS_02,
 *     LLRQ_LIBC_SIGNAL_REQUEST_HANDLERS_03}
 * - @hlrid{HLRQ_LIBC_SIGNAL_REQUEST_HANDLERS_03}: If all threads block a
 *   pending signal, or no function handles it, @p request_handlers() shall
 *   interrupt no thread for it.
 *   @traced_from{SRQ_LIBC_SIGNAL_013}
 *   @traces_to{LLRQ_LIBC_SIGNAL_REQUEST_HANDLERS_04}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_SIGNAL_REQUEST_HANDLERS_01}: If @p is_taker() returns true
 *   for the calling thread and the signals that are pending and in
 *   @p{__libc_signals_caught}, @p request_handlers() shall choose the calling
 *   thread first.
 *   @traced_from{HLRQ_LIBC_SIGNAL_REQUEST_HANDLERS_01}
 * - @llrid{LLRQ_LIBC_SIGNAL_REQUEST_HANDLERS_02}: For each thread that it
 *   chooses, @p request_handlers() shall set @p signal_request in @p{kshd.tshd}
 *   to 1, call @p{__libc_interrupt()} once, and go on with those of the signals
 *   that are in @p blocked of the thread.
 *   @traced_from{HLRQ_LIBC_SIGNAL_REQUEST_HANDLERS_01,
 *     HLRQ_LIBC_SIGNAL_REQUEST_HANDLERS_02}
 * - @llrid{LLRQ_LIBC_SIGNAL_REQUEST_HANDLERS_03}: For the signals that are
 *   left, or for all if the calling thread cannot take one,
 *   @p request_handlers() shall choose the thread that @p first_taker()
 *   returns.
 *   @traced_from{HLRQ_LIBC_SIGNAL_REQUEST_HANDLERS_02}
 * - @llrid{LLRQ_LIBC_SIGNAL_REQUEST_HANDLERS_04}: When @p first_taker() returns
 *   @p{PTHREAD_ID_NONE}, @p request_handlers() shall choose no other thread.
 *   @traced_from{HLRQ_LIBC_SIGNAL_REQUEST_HANDLERS_03}
 *
 * @design
 * 1. Set @p left to @p{__libc_signal_pending() & __libc_signals_caught}.
 *    @llrref{LLRQ_LIBC_SIGNAL_REQUEST_HANDLERS_01},
 *    @llrref{LLRQ_LIBC_SIGNAL_REQUEST_HANDLERS_03}
 * 2. Set @p id to @p{kshd.current_thread_id}.
 *    @llrref{LLRQ_LIBC_SIGNAL_REQUEST_HANDLERS_01}
 * 3. If @p{is_taker(id, left)} is false:
 *    @llrref{LLRQ_LIBC_SIGNAL_REQUEST_HANDLERS_01},
 *    @llrref{LLRQ_LIBC_SIGNAL_REQUEST_HANDLERS_03}
 *    1. Set @p id to @p{first_taker(left)}.
 *       @llrref{LLRQ_LIBC_SIGNAL_REQUEST_HANDLERS_03}
 * 4. While @p id is not equal to @p{PTHREAD_ID_NONE}:
 *    @llrref{LLRQ_LIBC_SIGNAL_REQUEST_HANDLERS_02},
 *    @llrref{LLRQ_LIBC_SIGNAL_REQUEST_HANDLERS_03},
 *    @llrref{LLRQ_LIBC_SIGNAL_REQUEST_HANDLERS_04}
 *    1. Set @p{kshd.tshd[id].signal_request} to @p{1U}.
 *       @llrref{LLRQ_LIBC_SIGNAL_REQUEST_HANDLERS_02}
 *    2. Call @p{__libc_interrupt()} with the argument @p id.
 *       @llrref{LLRQ_LIBC_SIGNAL_REQUEST_HANDLERS_02}
 *    3. Set @p left to @p{left & posix_config_threads[id].blocked}.
 *       @llrref{LLRQ_LIBC_SIGNAL_REQUEST_HANDLERS_02}
 *    4. Set @p id to @p{first_taker(left)}.
 *       @llrref{LLRQ_LIBC_SIGNAL_REQUEST_HANDLERS_03}
 *
 * @calls
 * - `__libc_signal_pending()`
 * - is_taker()
 * - first_taker()
 * - `__libc_interrupt()`
 */
static void request_handlers(void)
{
    sigset_t left = __libc_signal_pending() & __libc_signals_caught;
    uint32_t id = kshd.current_thread_id;

    if (!is_taker(id, left)) {
        id = first_taker(left);
    }
    while (id != PTHREAD_ID_NONE) {
        kshd.tshd[id].signal_request = 1U;
        __libc_interrupt(id);
        left &= posix_config_threads[id].blocked;
        id = first_taker(left);
    }
}

/**
 * @funcname act_on_signals
 *
 * @description
 * Lets the pending signals that at least one thread doesn't block take effect,
 * as far as this is possible in the critical section of the threads: those that
 * are ignored are removed, and those that functions handle get their threads.
 * The caller has to end the partition.
 *
 * @return The number of the signal that ends or stops the partition, or 0 if
 *         there is none.
 *
 * @globals
 * @table
 * @row{__libc_signals_caught, sigset_t, The signals that functions of the
 *   application handle}
 * @row{__libc_signals_ignored, sigset_t, The signals that have no effect}
 * @endtable
 *
 * @locals
 * @table
 * @row{ending, int, The number to return}
 * @row{info, siginfo_t, A signal}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_SIGNAL_ACT_ON_SIGNALS_01}: If a pending signal whose
 *   default action ends or stops the partition has this action, and a thread
 *   does not block it, @p act_on_signals() shall take it, and return its
 *   number, that of the one with the lowest number if there are several.
 *   @traced_from{SRQ_LIBC_SIGNAL_013, SRQ_LIBC_SIGNAL_014, SRQ_LIBC_SIGNAL_015,
 *     SRQ_LIBC_SIGNAL_016}
 *   @traces_to{LLRQ_LIBC_SIGNAL_ACT_ON_SIGNALS_01,
 *     LLRQ_LIBC_SIGNAL_ACT_ON_SIGNALS_02}
 * - @hlrid{HLRQ_LIBC_SIGNAL_ACT_ON_SIGNALS_02}: If a pending signal has no
 *   effect, and a thread does not block it, @p act_on_signals() shall remove
 *   it.
 *   @traced_from{SRQ_LIBC_SIGNAL_013, SRQ_LIBC_SIGNAL_017}
 *   @traces_to{LLRQ_LIBC_SIGNAL_ACT_ON_SIGNALS_01,
 *     LLRQ_LIBC_SIGNAL_ACT_ON_SIGNALS_03}
 * - @hlrid{HLRQ_LIBC_SIGNAL_ACT_ON_SIGNALS_03}: If a function handles a pending
 *   signal, and a thread does not block it, @p act_on_signals() shall let the
 *   signal interrupt a thread, as @p request_handlers() does.
 *   @traced_from{SRQ_LIBC_SIGNAL_013, SRQ_LIBC_SIGNAL_024}
 *   @traces_to{LLRQ_LIBC_SIGNAL_ACT_ON_SIGNALS_04}
 * - @hlrid{HLRQ_LIBC_SIGNAL_ACT_ON_SIGNALS_04}: If all threads block a pending
 *   signal, @p act_on_signals() shall leave it pending.
 *   @traced_from{SRQ_LIBC_SIGNAL_013}
 *   @traces_to{LLRQ_LIBC_SIGNAL_ACT_ON_SIGNALS_01}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_SIGNAL_ACT_ON_SIGNALS_01}: @p act_on_signals() shall call
 *   @p{__libc_signal_take()} with the signals of @p unblocked_signals() that
 *   are not in @p{__libc_signals_caught}, until it returns false or a signal
 *   that is not in @p{__libc_signals_ignored}.
 *   @traced_from{HLRQ_LIBC_SIGNAL_ACT_ON_SIGNALS_01,
 *     HLRQ_LIBC_SIGNAL_ACT_ON_SIGNALS_02, HLRQ_LIBC_SIGNAL_ACT_ON_SIGNALS_04}
 * - @llrid{LLRQ_LIBC_SIGNAL_ACT_ON_SIGNALS_02}: If it has taken a signal that
 *   is not in @p{__libc_signals_ignored}, @p act_on_signals() shall return its
 *   number.
 *   @traced_from{HLRQ_LIBC_SIGNAL_ACT_ON_SIGNALS_01}
 * - @llrid{LLRQ_LIBC_SIGNAL_ACT_ON_SIGNALS_03}: If all signals that it has
 *   taken are in @p{__libc_signals_ignored}, or it has taken none,
 *   @p act_on_signals() shall return 0.
 *   @traced_from{HLRQ_LIBC_SIGNAL_ACT_ON_SIGNALS_02}
 * - @llrid{LLRQ_LIBC_SIGNAL_ACT_ON_SIGNALS_04}: After that, @p act_on_signals()
 *   shall call @p request_handlers() once.
 *   @traced_from{HLRQ_LIBC_SIGNAL_ACT_ON_SIGNALS_03}
 *
 * @design
 * 1. Set @p ending to @p 0. @llrref{LLRQ_LIBC_SIGNAL_ACT_ON_SIGNALS_03}
 * 2. While @p ending is equal to @p 0 and
 *    @p{__libc_signal_take(unblocked_signals() & ~__libc_signals_caught,
 *    &info)} is true: @llrref{LLRQ_LIBC_SIGNAL_ACT_ON_SIGNALS_01}
 *    1. If @p{SIGNAL_SET(info.si_signo) & __libc_signals_ignored} is equal to
 *       @p{0U}: @llrref{LLRQ_LIBC_SIGNAL_ACT_ON_SIGNALS_01},
 *       @llrref{LLRQ_LIBC_SIGNAL_ACT_ON_SIGNALS_02}
 *       1. Set @p ending to @p{info.si_signo}.
 * 3. Call @p request_handlers(). @llrref{LLRQ_LIBC_SIGNAL_ACT_ON_SIGNALS_04}
 * 4. Return @p ending. @llrref{LLRQ_LIBC_SIGNAL_ACT_ON_SIGNALS_02},
 *    @llrref{LLRQ_LIBC_SIGNAL_ACT_ON_SIGNALS_03}
 *
 * @calls
 * - unblocked_signals()
 * - `__libc_signal_take()`
 * - request_handlers()
 */
static int act_on_signals(void)
{
    siginfo_t info;
    int ending = 0;

    while ((ending == 0) &&
           __libc_signal_take(unblocked_signals() & ~__libc_signals_caught,
                              &info)) {
        if ((SIGNAL_SET(info.si_signo) & __libc_signals_ignored) == 0U) {
            ending = info.si_signo;
        }
    }
    request_handlers();

    return ending;
}

/**
 * @funcname leave_section
 *
 * @description
 * Leaves the critical section of the threads after act_on_signals(). If a
 * signal ends or stops the partition, this happens here, outside the section,
 * so that an error handler can stop the thread. Then the function does not
 * return.
 *
 * If the calling thread has a signal that a function handles, the kernel
 * interrupts it here.
 *
 * @params
 * @table
 * @row{ending, int, [in] The number of the signal that ends or stops the
 *   partition, or 0.}
 * @endtable
 *
 * @globals
 * @table
 * @row{kshd, jet_kernel_shared_t, The data that the kernel shares with the
 *   partition}
 * @row{__libc_thread_section, msection_t, The critical section of the threads
 *   and of what they wait for}
 * @endtable
 *
 * @locals
 * None.
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_SIGNAL_LEAVE_SECTION_01}: If @p ending is not 0,
 *   @p leave_section() shall end or stop the partition with this signal.
 *   @traced_from{SRQ_LIBC_SIGNAL_015, SRQ_LIBC_SIGNAL_016}
 *   @traces_to{LLRQ_LIBC_SIGNAL_LEAVE_SECTION_02,
 *     LLRQ_LIBC_SIGNAL_LEAVE_SECTION_03}
 * - @hlrid{HLRQ_LIBC_SIGNAL_LEAVE_SECTION_02}: If @p ending is not 0,
 *   @p leave_section() shall not let another signal interrupt the calling
 *   thread before that.
 *   @traced_from{SRQ_LIBC_SIGNAL_015, SRQ_LIBC_SIGNAL_016}
 *   @traces_to{LLRQ_LIBC_SIGNAL_LEAVE_SECTION_01}
 * - @hlrid{HLRQ_LIBC_SIGNAL_LEAVE_SECTION_03}: If @p ending is 0,
 *   @p leave_section() shall return.
 *   @traced_from{SRQ_LIBC_SIGNAL_017, SRQ_LIBC_SIGNAL_024}
 *   @traces_to{LLRQ_LIBC_SIGNAL_LEAVE_SECTION_02,
 *     LLRQ_LIBC_SIGNAL_LEAVE_SECTION_04}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_SIGNAL_LEAVE_SECTION_01}: If @p ending is not 0,
 *   @p leave_section() shall set @p signals_on of the calling thread in
 *   @p{kshd.tshd} to 0 before it leaves the section.
 *   @traced_from{HLRQ_LIBC_SIGNAL_LEAVE_SECTION_02}
 * - @llrid{LLRQ_LIBC_SIGNAL_LEAVE_SECTION_02}: @p leave_section() shall call
 *   @p msection_leave() once with @p{__libc_thread_section}.
 *   @traced_from{HLRQ_LIBC_SIGNAL_LEAVE_SECTION_01,
 *     HLRQ_LIBC_SIGNAL_LEAVE_SECTION_03}
 * - @llrid{LLRQ_LIBC_SIGNAL_LEAVE_SECTION_03}: If @p ending is not 0,
 *   @p leave_section() shall then call @p{__libc_signal_end()} once with it.
 *   @traced_from{HLRQ_LIBC_SIGNAL_LEAVE_SECTION_01}
 * - @llrid{LLRQ_LIBC_SIGNAL_LEAVE_SECTION_04}: If @p ending is 0,
 *   @p leave_section() shall call only @p msection_leave().
 *   @traced_from{HLRQ_LIBC_SIGNAL_LEAVE_SECTION_03}
 *
 * @design
 * 1. If @p ending is not equal to @p 0:
 *    @llrref{LLRQ_LIBC_SIGNAL_LEAVE_SECTION_01},
 *    @llrref{LLRQ_LIBC_SIGNAL_LEAVE_SECTION_04}
 *    1. Set @p{kshd.tshd[kshd.current_thread_id].signals_on} to @p{0U}.
 *       @llrref{LLRQ_LIBC_SIGNAL_LEAVE_SECTION_01}
 * 2. Call @p msection_leave() with the address of @p{__libc_thread_section}.
 *    @llrref{LLRQ_LIBC_SIGNAL_LEAVE_SECTION_02}
 * 3. If @p ending is not equal to @p 0:
 *    @llrref{LLRQ_LIBC_SIGNAL_LEAVE_SECTION_03},
 *    @llrref{LLRQ_LIBC_SIGNAL_LEAVE_SECTION_04}
 *    1. Call @p{__libc_signal_end()} with the argument @p ending.
 *       @llrref{LLRQ_LIBC_SIGNAL_LEAVE_SECTION_03}
 *
 * @calls
 * - msection_leave()
 * - `__libc_signal_end()`
 */
static void leave_section(int ending)
{
    if (ending != 0) {
        // No function that handles a signal can come in between.
        kshd.tshd[kshd.current_thread_id].signals_on = 0U;
    }
    msection_leave(&__libc_thread_section);
    if (ending != 0) {
        __libc_signal_end(ending);
    }
}

/**
 * @funcname __libc_signal_leave
 *
 * @description
 * Leaves the critical section of the threads after a change of the pending
 * signals, of their actions, or of the signals that a thread blocks. The
 * pending signals that at least one thread doesn't block take effect. If one of
 * them ends or stops the partition, the function doesn't return.
 *
 * @globals
 * None.
 *
 * @locals
 * None.
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_SIGNAL___LIBC_SIGNAL_LEAVE_01}: If a pending signal that a
 *   thread does not block ends or stops the partition,
 *   @p{__libc_signal_leave()} shall end or stop the partition with it, with the
 *   one with the lowest number if there are several.
 *   @traced_from{SRQ_LIBC_SIGNAL_013, SRQ_LIBC_SIGNAL_014, SRQ_LIBC_SIGNAL_015,
 *     SRQ_LIBC_SIGNAL_016}
 *   @traces_to{LLRQ_LIBC_SIGNAL___LIBC_SIGNAL_LEAVE_01}
 * - @hlrid{HLRQ_LIBC_SIGNAL___LIBC_SIGNAL_LEAVE_02}: If a pending signal that a
 *   thread does not block has no effect, @p{__libc_signal_leave()} shall remove
 *   it.
 *   @traced_from{SRQ_LIBC_SIGNAL_013, SRQ_LIBC_SIGNAL_017}
 *   @traces_to{LLRQ_LIBC_SIGNAL___LIBC_SIGNAL_LEAVE_01}
 * - @hlrid{HLRQ_LIBC_SIGNAL___LIBC_SIGNAL_LEAVE_03}: If all threads block a
 *   pending signal, @p{__libc_signal_leave()} shall leave it pending.
 *   @traced_from{SRQ_LIBC_SIGNAL_013}
 *   @traces_to{LLRQ_LIBC_SIGNAL___LIBC_SIGNAL_LEAVE_01}
 * - @hlrid{HLRQ_LIBC_SIGNAL___LIBC_SIGNAL_LEAVE_04}: If a function handles a
 *   pending signal, and the calling thread does not block it,
 *   @p{__libc_signal_leave()} shall return after the function has handled it.
 *   @traced_from{SRQ_LIBC_SIGNAL_024, SRQ_LIBC_SIGNAL_028}
 *   @traces_to{LLRQ_LIBC_SIGNAL___LIBC_SIGNAL_LEAVE_01}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_SIGNAL___LIBC_SIGNAL_LEAVE_01}: @p{__libc_signal_leave()}
 *   shall call @p act_on_signals() once, and then @p leave_section() once with
 *   the result.
 *   @traced_from{HLRQ_LIBC_SIGNAL___LIBC_SIGNAL_LEAVE_01,
 *     HLRQ_LIBC_SIGNAL___LIBC_SIGNAL_LEAVE_02,
 *     HLRQ_LIBC_SIGNAL___LIBC_SIGNAL_LEAVE_03,
 *     HLRQ_LIBC_SIGNAL___LIBC_SIGNAL_LEAVE_04}
 *
 * @design
 * 1. Call @p leave_section() with the argument @p{act_on_signals()}.
 *    @llrref{LLRQ_LIBC_SIGNAL___LIBC_SIGNAL_LEAVE_01}
 *
 * @calls
 * - act_on_signals()
 * - leave_section()
 */
void __libc_signal_leave(void)
{
    leave_section(act_on_signals());
}

/**
 * @funcname __libc_signal_suspend
 *
 * @description
 * Waits until a function has handled a signal in the calling thread: the common
 * part of pause() and sigsuspend().
 *
 * A process that is not a thread of POSIX gets no signals: it would wait for
 * ever, so it does not wait at all.
 *
 * @params
 * @table
 * @row{mask, const sigset_t *, [in] The signals that the thread blocks
 *   meanwhile, or NULL for the same as before.}
 * @endtable
 *
 * @return EINTR if a function has handled a signal; EDEADLK if the thread may
 *         not wait, or gets no signals.
 *
 * @globals
 * @table
 * @row{kshd, jet_kernel_shared_t, The data that the kernel shares with the
 *   partition}
 * @row{posix_config_threads, __libc_thread_t[], What libc keeps for each
 *   thread}
 * @row{suspended, unsigned int, How many threads wait here}
 * @row{__libc_thread_section, msection_t, The critical section of the threads
 *   and of what they wait for}
 * @endtable
 *
 * @locals
 * @table
 * @row{before, const sigset_t, The signals that the thread blocks at first}
 * @row{blocked, sigset_t, Those that it blocks meanwhile}
 * @row{ending, int, The signal that ends or stops the partition, or 0}
 * @row{error, int, The number to return}
 * @row{handled, const uint32_t, How many signals the thread has handled at
 *   first}
 * @row{place, uint64_t, The place among the waiting threads}
 * @row{self, __libc_thread_t *, What libc keeps for the calling thread}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_SIGNAL___LIBC_SIGNAL_SUSPEND_01}:
 *   @p{__libc_signal_suspend()} shall wait until a function has handled a
 *   signal in the calling thread, and then return @p{EINTR}.
 *   @traced_from{SRQ_LIBC_SIGNAL_031, SRQ_LIBC_SIGNAL_032}
 *   @traces_to{LLRQ_LIBC_SIGNAL___LIBC_SIGNAL_SUSPEND_01,
 *     LLRQ_LIBC_SIGNAL___LIBC_SIGNAL_SUSPEND_04,
 *     LLRQ_LIBC_SIGNAL___LIBC_SIGNAL_SUSPEND_05,
 *     LLRQ_LIBC_SIGNAL___LIBC_SIGNAL_SUSPEND_07}
 * - @hlrid{HLRQ_LIBC_SIGNAL___LIBC_SIGNAL_SUSPEND_02}: If @p mask is not NULL,
 *   the calling thread shall block the signals at @p mask other than SIGKILL
 *   and SIGSTOP, and no others, while it waits.
 *   @traced_from{SRQ_LIBC_SIGNAL_032}
 *   @traces_to{LLRQ_LIBC_SIGNAL___LIBC_SIGNAL_SUSPEND_02}
 * - @hlrid{HLRQ_LIBC_SIGNAL___LIBC_SIGNAL_SUSPEND_03}: When
 *   @p{__libc_signal_suspend()} returns, the calling thread shall block the
 *   same signals as before the call.
 *   @traced_from{SRQ_LIBC_SIGNAL_031, SRQ_LIBC_SIGNAL_032}
 *   @traces_to{LLRQ_LIBC_SIGNAL___LIBC_SIGNAL_SUSPEND_06}
 * - @hlrid{HLRQ_LIBC_SIGNAL___LIBC_SIGNAL_SUSPEND_04}: If the calling process
 *   is not a thread of POSIX, or may not wait, @p{__libc_signal_suspend()}
 *   shall return @p{EDEADLK}.
 *   @traced_from{SRQ_LIBC_SIGNAL_031, SRQ_LIBC_SIGNAL_032}
 *   @traces_to{LLRQ_LIBC_SIGNAL___LIBC_SIGNAL_SUSPEND_03,
 *     LLRQ_LIBC_SIGNAL___LIBC_SIGNAL_SUSPEND_05}
 * - @hlrid{HLRQ_LIBC_SIGNAL___LIBC_SIGNAL_SUSPEND_05}: If a pending signal ends
 *   or stops the partition by default, and the thread does not block it
 *   meanwhile, @p{__libc_signal_suspend()} shall end or stop the partition with
 *   it.
 *   @traced_from{SRQ_LIBC_SIGNAL_015, SRQ_LIBC_SIGNAL_016, SRQ_LIBC_SIGNAL_032}
 *   @traces_to{LLRQ_LIBC_SIGNAL___LIBC_SIGNAL_SUSPEND_04}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_SIGNAL___LIBC_SIGNAL_SUSPEND_01}: As long as
 *   @p{__libc_wait()} returns @p{EINTR} and @p handled of the calling thread
 *   has not changed since the start, @p{__libc_signal_suspend()} shall do the
 *   following again: enter the critical section @p{__libc_thread_section}, set
 *   @p blocked of the thread, call @p act_on_signals() once, wait, and call
 *   @p leave_section() once with the result of @p act_on_signals().
 *   @traced_from{HLRQ_LIBC_SIGNAL___LIBC_SIGNAL_SUSPEND_01}
 * - @llrid{LLRQ_LIBC_SIGNAL___LIBC_SIGNAL_SUSPEND_02}: If @p mask is not NULL,
 *   @p{__libc_signal_suspend()} shall set @p blocked to the signals at @p mask
 *   that are in @p{SIGNALS_BLOCKABLE}, and else to what it was at the start.
 *   @traced_from{HLRQ_LIBC_SIGNAL___LIBC_SIGNAL_SUSPEND_02}
 * - @llrid{LLRQ_LIBC_SIGNAL___LIBC_SIGNAL_SUSPEND_03}: If @p priority of the
 *   calling thread in @p{posix_config_threads} is 0,
 *   @p{__libc_signal_suspend()} shall return @p{EDEADLK} without waiting.
 *   @traced_from{HLRQ_LIBC_SIGNAL___LIBC_SIGNAL_SUSPEND_04}
 * - @llrid{LLRQ_LIBC_SIGNAL___LIBC_SIGNAL_SUSPEND_04}: If @p act_on_signals()
 *   does not return 0, @p{__libc_signal_suspend()} shall not call
 *   @p{__libc_wait()} before @p leave_section().
 *   @traced_from{HLRQ_LIBC_SIGNAL___LIBC_SIGNAL_SUSPEND_01,
 *     HLRQ_LIBC_SIGNAL___LIBC_SIGNAL_SUSPEND_05}
 * - @llrid{LLRQ_LIBC_SIGNAL___LIBC_SIGNAL_SUSPEND_05}: If @p act_on_signals()
 *   returns 0, and @p handled of the calling thread is still the same as at the
 *   start, @p{__libc_signal_suspend()} shall call @p{__libc_wait()} once with
 *   the address of @p{suspended}, @p{CLOCK_MONOTONIC}, NULL and the address of
 *   a number that is 0 at first, and return its last result.
 *   @traced_from{HLRQ_LIBC_SIGNAL___LIBC_SIGNAL_SUSPEND_01,
 *     HLRQ_LIBC_SIGNAL___LIBC_SIGNAL_SUSPEND_04}
 * - @llrid{LLRQ_LIBC_SIGNAL___LIBC_SIGNAL_SUSPEND_06}: At its end,
 *   @p{__libc_signal_suspend()} shall call @p pthread_sigmask() once with
 *   @p{SIG_SETMASK} and what @p blocked was at the start, ignoring its result.
 *   @traced_from{HLRQ_LIBC_SIGNAL___LIBC_SIGNAL_SUSPEND_03}
 * - @llrid{LLRQ_LIBC_SIGNAL___LIBC_SIGNAL_SUSPEND_07}: If @p handled of the
 *   calling thread has changed since the start when @p act_on_signals() has
 *   returned, @p{__libc_signal_suspend()} shall return @p{EINTR} without
 *   calling @p{__libc_wait()} again.
 *   @traced_from{HLRQ_LIBC_SIGNAL___LIBC_SIGNAL_SUSPEND_01}
 *
 * @design
 * 1. Set @p self to the address of
 *    @p{posix_config_threads[kshd.current_thread_id]}.
 *    @llrref{LLRQ_LIBC_SIGNAL___LIBC_SIGNAL_SUSPEND_01}
 * 2. Set @p before to @p{self->blocked}.
 *    @llrref{LLRQ_LIBC_SIGNAL___LIBC_SIGNAL_SUSPEND_02},
 *    @llrref{LLRQ_LIBC_SIGNAL___LIBC_SIGNAL_SUSPEND_06}
 * 3. Set @p handled to @p{self->handled}.
 *    @llrref{LLRQ_LIBC_SIGNAL___LIBC_SIGNAL_SUSPEND_01}
 * 4. Set @p blocked to @p before.
 *    @llrref{LLRQ_LIBC_SIGNAL___LIBC_SIGNAL_SUSPEND_02}
 * 5. Set @p place to @p{0U}. @llrref{LLRQ_LIBC_SIGNAL___LIBC_SIGNAL_SUSPEND_05}
 * 6. Set @p error to @p{EDEADLK}.
 *    @llrref{LLRQ_LIBC_SIGNAL___LIBC_SIGNAL_SUSPEND_03}
 * 7. If @p mask is not NULL: @llrref{LLRQ_LIBC_SIGNAL___LIBC_SIGNAL_SUSPEND_02}
 *    1. Set @p blocked to @p{*mask & SIGNALS_BLOCKABLE}.
 * 8. If @p{self->priority} is not equal to @p{0U}:
 *    @llrref{LLRQ_LIBC_SIGNAL___LIBC_SIGNAL_SUSPEND_01},
 *    @llrref{LLRQ_LIBC_SIGNAL___LIBC_SIGNAL_SUSPEND_03}
 *    1. Set @p error to @p{EINTR}.
 *       @llrref{LLRQ_LIBC_SIGNAL___LIBC_SIGNAL_SUSPEND_01}
 * 9. While @p error is equal to @p{EINTR} and @p{self->handled} is equal to
 *    @p handled: @llrref{LLRQ_LIBC_SIGNAL___LIBC_SIGNAL_SUSPEND_01}
 *    1. Call @p msection_enter() with the address of @p{__libc_thread_section}.
 *       @llrref{LLRQ_LIBC_SIGNAL___LIBC_SIGNAL_SUSPEND_01}
 *    2. Set @p{self->blocked} to @p blocked.
 *       @llrref{LLRQ_LIBC_SIGNAL___LIBC_SIGNAL_SUSPEND_01},
 *       @llrref{LLRQ_LIBC_SIGNAL___LIBC_SIGNAL_SUSPEND_02}
 *    3. Call @p act_on_signals(), and store the result in @p ending.
 *       @llrref{LLRQ_LIBC_SIGNAL___LIBC_SIGNAL_SUSPEND_01}
 *    4. If @p ending is equal to @p 0 and @p{self->handled} is equal to
 *       @p{handled}: @llrref{LLRQ_LIBC_SIGNAL___LIBC_SIGNAL_SUSPEND_04},
 *       @llrref{LLRQ_LIBC_SIGNAL___LIBC_SIGNAL_SUSPEND_05},
 *       @llrref{LLRQ_LIBC_SIGNAL___LIBC_SIGNAL_SUSPEND_07}
 *       1. Call @p{__libc_wait()} with the arguments the address of
 *          @p{suspended}, @p{CLOCK_MONOTONIC}, @p NULL and the address of
 *          @p place, and store the result in @p error.
 *          @llrref{LLRQ_LIBC_SIGNAL___LIBC_SIGNAL_SUSPEND_05}
 *    5. Call @p leave_section() with the argument @p ending.
 *       @llrref{LLRQ_LIBC_SIGNAL___LIBC_SIGNAL_SUSPEND_01}
 * 10. Call @p pthread_sigmask() with the arguments @p{SIG_SETMASK}, the address
 *     of @p before and @p NULL, and discard the result.
 *     @llrref{LLRQ_LIBC_SIGNAL___LIBC_SIGNAL_SUSPEND_06}
 * 11. Return @p error. @llrref{LLRQ_LIBC_SIGNAL___LIBC_SIGNAL_SUSPEND_03},
 *     @llrref{LLRQ_LIBC_SIGNAL___LIBC_SIGNAL_SUSPEND_05},
 *     @llrref{LLRQ_LIBC_SIGNAL___LIBC_SIGNAL_SUSPEND_07}
 *
 * @calls
 * - msection_enter()
 * - act_on_signals()
 * - `__libc_wait()`
 * - leave_section()
 * - pthread_sigmask()
 */
int __libc_signal_suspend(const sigset_t *mask)
{
    __libc_thread_t *self = &posix_config_threads[kshd.current_thread_id];
    const sigset_t before = self->blocked;
    const uint32_t handled = self->handled;
    sigset_t blocked = before;
    uint64_t place = 0U;
    int error = EDEADLK;

    if (mask != NULL) {
        blocked = *mask & SIGNALS_BLOCKABLE;
    }
    // A signal can only interrupt a thread of POSIX.
    if (self->priority != 0U) {
        error = EINTR;
    }
    while ((error == EINTR) && (self->handled == handled)) {
        int ending;

        msection_enter(&__libc_thread_section);
        self->blocked = blocked;
        ending = act_on_signals();
        // A signal may have come since the last look at the number.
        if ((ending == 0) && (self->handled == handled)) {
            error = __libc_wait(&suspended, CLOCK_MONOTONIC, NULL, &place);
        }
        // The functions that handle signals run here.
        leave_section(ending);
    }
    (void) pthread_sigmask(SIG_SETMASK, &before, NULL);

    return error;
}
