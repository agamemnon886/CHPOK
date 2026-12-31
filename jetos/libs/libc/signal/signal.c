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

// The pending signals, in the order in which they were sent.
static siginfo_t pending_signals[SIGQUEUE_MAX];
static uint32_t pending_n;

// How many threads wait for a signal. Its address stands for all signals.
static unsigned int awaiting;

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
 *    @llrref{LLRQ_LIBC_SIGNAL_GIVE_SIGNAL_04}
 *    1. Set @p is_given to @p{__libc_wake(&awaiting, first)}.
 *       @llrref{LLRQ_LIBC_SIGNAL_GIVE_SIGNAL_01}
 *    2. If @p is_given is true: @llrref{LLRQ_LIBC_SIGNAL_GIVE_SIGNAL_02}
 *       1. Set @p{*posix_config_threads[first].received} to @p{*info}.
 *    3. Otherwise: @llrref{LLRQ_LIBC_SIGNAL_GIVE_SIGNAL_03}
 *       1. Set @p first to @p{first_awaiting(set)}.
 * 5. Return @p is_given. @llrref{LLRQ_LIBC_SIGNAL_GIVE_SIGNAL_02},
 *    @llrref{LLRQ_LIBC_SIGNAL_GIVE_SIGNAL_04}
 *
 * @calls
 * - first_awaiting()
 * - `__libc_wake()`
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
        } else {
            // Its time limit has just ended the wait: it gets nothing.
            first = first_awaiting(set);
        }
    }

    return is_given;
}

/**
 * @funcname discard_signals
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
 * - @hlrid{HLRQ_LIBC_SIGNAL_DISCARD_SIGNALS_01}: @p discard_signals() shall
 *   remove all pending signals of @p set.
 *   @traced_from{SRQ_LIBC_SIGNAL_018}
 *   @traces_to{LLRQ_LIBC_SIGNAL_DISCARD_SIGNALS_01}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_SIGNAL_DISCARD_SIGNALS_01}: @p discard_signals() shall
 *   call @p{__libc_signal_take()} with @p set until it returns false.
 *   @traced_from{HLRQ_LIBC_SIGNAL_DISCARD_SIGNALS_01}
 *
 * @design
 * 1. While @p{__libc_signal_take(set, &info)} is true, repeat.
 *    @llrref{LLRQ_LIBC_SIGNAL_DISCARD_SIGNALS_01}
 *
 * @calls
 * - `__libc_signal_take()`
 */
static void discard_signals(sigset_t set)
{
    siginfo_t info;

    while (__libc_signal_take(set, &info)) {
        // The next one.
    }
}

/**
 * @funcname end_partition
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
 * - @hlrid{HLRQ_LIBC_SIGNAL_END_PARTITION_01}: If @p signo is not SIGSTOP,
 *   SIGTSTP, SIGTTIN or SIGTTOU, @p end_partition() shall report an application
 *   error with the message @p{Signal}, a space and the number of the signal
 *   with two digits.
 *   @traced_from{SRQ_LIBC_SIGNAL_015}
 *   @traces_to{LLRQ_LIBC_SIGNAL_END_PARTITION_01}
 * - @hlrid{HLRQ_LIBC_SIGNAL_END_PARTITION_02}: If @p signo is SIGSTOP, SIGTSTP,
 *   SIGTTIN or SIGTTOU, or if the health monitor lets the thread go on after
 *   the application error, @p end_partition() shall set the partition to the
 *   IDLE mode.
 *   @traced_from{SRQ_LIBC_SIGNAL_015, SRQ_LIBC_SIGNAL_016}
 *   @traces_to{LLRQ_LIBC_SIGNAL_END_PARTITION_02,
 *     LLRQ_LIBC_SIGNAL_END_PARTITION_03}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_SIGNAL_END_PARTITION_01}: If @p signo is not in
 *   @p{SIGNALS_STOPPING}, @p end_partition() shall call
 *   @p pok_error_raise_application_error() once with @p{"Signal "}, the two
 *   digits of @p signo, and the length of this text without its null byte.
 *   @traced_from{HLRQ_LIBC_SIGNAL_END_PARTITION_01}
 * - @llrid{LLRQ_LIBC_SIGNAL_END_PARTITION_02}: If @p signo is in
 *   @p{SIGNALS_STOPPING}, @p end_partition() shall not report an error.
 *   @traced_from{HLRQ_LIBC_SIGNAL_END_PARTITION_02}
 * - @llrid{LLRQ_LIBC_SIGNAL_END_PARTITION_03}: After that, @p end_partition()
 *   shall call @p pok_partition_set_mode_current() with
 *   @p{POK_PARTITION_MODE_IDLE}, again each time it returns, ignoring its
 *   result, and never return.
 *   @traced_from{HLRQ_LIBC_SIGNAL_END_PARTITION_02}
 *
 * @design
 * 1. Set @p digits to @p{"0123456789"}.
 *    @llrref{LLRQ_LIBC_SIGNAL_END_PARTITION_01}
 * 2. Set @p message to @p{"Signal 00"}.
 *    @llrref{LLRQ_LIBC_SIGNAL_END_PARTITION_01}
 * 3. Set @p length to @p{strlen(message)}.
 *    @llrref{LLRQ_LIBC_SIGNAL_END_PARTITION_01}
 * 4. Set @p number to @p{(unsigned int) signo}.
 *    @llrref{LLRQ_LIBC_SIGNAL_END_PARTITION_01}
 * 5. If @p{SIGNAL_SET(signo) & SIGNALS_STOPPING} is equal to @p{0U}:
 *    @llrref{LLRQ_LIBC_SIGNAL_END_PARTITION_01},
 *    @llrref{LLRQ_LIBC_SIGNAL_END_PARTITION_02}
 *    1. Set @p{message[length - 2U]} to
 *       @p{digits[number / PTHREAD_DECIMAL_BASE]}.
 *       @llrref{LLRQ_LIBC_SIGNAL_END_PARTITION_01}
 *    2. Set @p{message[length - 1U]} to
 *       @p{digits[number % PTHREAD_DECIMAL_BASE]}.
 *       @llrref{LLRQ_LIBC_SIGNAL_END_PARTITION_01}
 *    3. Call @p pok_error_raise_application_error() with the arguments
 *       @p message and @p length, and discard the result.
 *       @llrref{LLRQ_LIBC_SIGNAL_END_PARTITION_01}
 * 6. Repeat forever: @llrref{LLRQ_LIBC_SIGNAL_END_PARTITION_03}
 *    1. Call @p pok_partition_set_mode_current() with the argument
 *       @p{POK_PARTITION_MODE_IDLE}, and discard the result.
 *
 * @calls
 * - strlen()
 * - pok_error_raise_application_error()
 * - pok_partition_set_mode_current()
 */
static void end_partition(int signo)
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
 * @row{pending_signals, siginfo_t[32], The pending signals, in the order in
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
 *   @p pending_signals is its number, and 0 if none is.
 *   @traced_from{HLRQ_LIBC_SIGNAL___LIBC_SIGNAL_PENDING_01}
 *
 * @design
 * 1. Set @p result to @p{0U}.
 *    @llrref{LLRQ_LIBC_SIGNAL___LIBC_SIGNAL_PENDING_01}
 * 2. Set @p i to @p{0U}; then while @p i is less than @p{pending_n}, repeat
 *    (after each pass: increment @p i):
 *    @llrref{LLRQ_LIBC_SIGNAL___LIBC_SIGNAL_PENDING_01}
 *    1. Add the bit @p{SIGNAL_SET(pending_signals[i].si_signo)} to @p result.
 * 3. Return @p result. @llrref{LLRQ_LIBC_SIGNAL___LIBC_SIGNAL_PENDING_01}
 *
 * @calls
 * None.
 */
sigset_t __libc_signal_pending(void)
{
    sigset_t result = 0U;

    for (uint32_t i = 0U; i < pending_n; i++) {
        result |= SIGNAL_SET(pending_signals[i].si_signo);
    }

    return result;
}

/**
 * @funcname __libc_signal_take
 *
 * @description
 * Takes a pending signal of a set: the one with the lowest number, and of
 * several with this number the one that was sent first. Called in the critical
 * section of the threads.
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
 * @row{pending_signals, siginfo_t[32], The pending signals, in the order in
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
 *
 * @llr
 * - @llrid{LLRQ_LIBC_SIGNAL___LIBC_SIGNAL_TAKE_01}: If the signals of the first
 *   @p pending_n elements of @p pending_signals contain some of @p set,
 *   @p{__libc_signal_take()} shall copy that one of them to @p info whose
 *   @p si_signo is the lowest, and whose place is the first one of those with
 *   this number, and return true.
 *   @traced_from{HLRQ_LIBC_SIGNAL___LIBC_SIGNAL_TAKE_01}
 * - @llrid{LLRQ_LIBC_SIGNAL___LIBC_SIGNAL_TAKE_02}: In this case,
 *   @p{__libc_signal_take()} shall move each element behind this one, up to the
 *   last one, by one place to the front, and decrement @p pending_n.
 *   @traced_from{HLRQ_LIBC_SIGNAL___LIBC_SIGNAL_TAKE_01}
 * - @llrid{LLRQ_LIBC_SIGNAL___LIBC_SIGNAL_TAKE_03}: If they contain none of
 *   @p set, @p{__libc_signal_take()} shall change nothing and return false.
 *   @traced_from{HLRQ_LIBC_SIGNAL___LIBC_SIGNAL_TAKE_02}
 *
 * @design
 * 1. Set @p first to @p{pending_n}.
 *    @llrref{LLRQ_LIBC_SIGNAL___LIBC_SIGNAL_TAKE_01},
 *    @llrref{LLRQ_LIBC_SIGNAL___LIBC_SIGNAL_TAKE_03}
 * 2. Set @p i to @p{0U}; then while @p i is less than @p{pending_n}, repeat
 *    (after each pass: increment @p i):
 *    @llrref{LLRQ_LIBC_SIGNAL___LIBC_SIGNAL_TAKE_01},
 *    @llrref{LLRQ_LIBC_SIGNAL___LIBC_SIGNAL_TAKE_03}
 *    1. Set @p signo to @p{pending_signals[i].si_signo}.
 *       @llrref{LLRQ_LIBC_SIGNAL___LIBC_SIGNAL_TAKE_01}
 *    2. If @p{SIGNAL_SET(signo) & set} is not equal to @p{0U}, and @p first is
 *       equal to @p pending_n or @p signo is less than
 *       @p{pending_signals[first].si_signo}:
 *       @llrref{LLRQ_LIBC_SIGNAL___LIBC_SIGNAL_TAKE_01}
 *       1. Set @p first to @p i.
 * 3. Set @p is_found to @p{first < pending_n}.
 *    @llrref{LLRQ_LIBC_SIGNAL___LIBC_SIGNAL_TAKE_01},
 *    @llrref{LLRQ_LIBC_SIGNAL___LIBC_SIGNAL_TAKE_03}
 * 4. If @p is_found is true: @llrref{LLRQ_LIBC_SIGNAL___LIBC_SIGNAL_TAKE_01},
 *    @llrref{LLRQ_LIBC_SIGNAL___LIBC_SIGNAL_TAKE_02},
 *    @llrref{LLRQ_LIBC_SIGNAL___LIBC_SIGNAL_TAKE_03}
 *    1. Set @p{*info} to @p{pending_signals[first]}.
 *       @llrref{LLRQ_LIBC_SIGNAL___LIBC_SIGNAL_TAKE_01}
 *    2. Decrement @p pending_n. @llrref{LLRQ_LIBC_SIGNAL___LIBC_SIGNAL_TAKE_02}
 *    3. Set @p i to @p{first}; then while @p i is less than @p{pending_n},
 *       repeat (after each pass: increment @p i):
 *       @llrref{LLRQ_LIBC_SIGNAL___LIBC_SIGNAL_TAKE_02}
 *       1. Set @p{pending_signals[i]} to @p{pending_signals[i + 1U]}.
 * 5. Return @p is_found. @llrref{LLRQ_LIBC_SIGNAL___LIBC_SIGNAL_TAKE_01},
 *    @llrref{LLRQ_LIBC_SIGNAL___LIBC_SIGNAL_TAKE_03}
 *
 * @calls
 * None.
 */
bool __libc_signal_take(sigset_t set, siginfo_t *info)
{
    uint32_t first = pending_n;
    bool is_found;

    for (uint32_t i = 0U; i < pending_n; i++) {
        const int signo = pending_signals[i].si_signo;

        if (((SIGNAL_SET(signo) & set) != 0U) &&
            ((first == pending_n) ||
             (signo < pending_signals[first].si_signo))) {
            first = i;
        }
    }
    is_found = first < pending_n;
    if (is_found) {
        *info = pending_signals[first];
        pending_n--;
        for (uint32_t i = first; i < pending_n; i++) {
            pending_signals[i] = pending_signals[i + 1U];
        }
    }

    return is_found;
}

/**
 * @funcname __libc_signal_send
 *
 * @description
 * Sends a signal to the partition. If a thread waits for the signal, it gets
 * it. If not, the signal is pending. Called in the critical section of the
 * threads, which the caller then leaves with __libc_signal_leave().
 *
 * A signal that stops the partition and the one that lets it go on cancel each
 * other.
 *
 * @params
 * @table
 * @row{info, const siginfo_t *, [in] The signal.}
 * @endtable
 *
 * @return 0, or EAGAIN if as many signals are pending as there is room for.
 *
 * @globals
 * @table
 * @row{pending_signals, siginfo_t[32], The pending signals, in the order in
 *   which they were sent}
 * @row{pending_n, uint32_t, How many there are}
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
 *   signal at @p info, and less than 32 signals are pending,
 *   @p{__libc_signal_send()} shall make it pending, behind the others, and
 *   return 0.
 *   @traced_from{SRQ_LIBC_SIGNAL_011, SRQ_LIBC_SIGNAL_013, SRQ_LIBC_SIGNAL_014}
 *   @traces_to{LLRQ_LIBC_SIGNAL___LIBC_SIGNAL_SEND_02,
 *     LLRQ_LIBC_SIGNAL___LIBC_SIGNAL_SEND_06}
 * - @hlrid{HLRQ_LIBC_SIGNAL___LIBC_SIGNAL_SEND_03}: If no thread waits for the
 *   signal at @p info, and 32 signals are pending, @p{__libc_signal_send()}
 *   shall return @p{EAGAIN}.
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
 *
 * @llr
 * - @llrid{LLRQ_LIBC_SIGNAL___LIBC_SIGNAL_SEND_01}: @p{__libc_signal_send()}
 *   shall call @p give_signal() once with @p info, and return 0 if the result
 *   is true.
 *   @traced_from{HLRQ_LIBC_SIGNAL___LIBC_SIGNAL_SEND_01}
 * - @llrid{LLRQ_LIBC_SIGNAL___LIBC_SIGNAL_SEND_02}: If the result is false and
 *   @p pending_n is less than @p{SIGQUEUE_MAX}, @p{__libc_signal_send()} shall
 *   copy the signal at @p info to the element @p pending_n of
 *   @p pending_signals, increment @p pending_n and return 0.
 *   @traced_from{HLRQ_LIBC_SIGNAL___LIBC_SIGNAL_SEND_02}
 * - @llrid{LLRQ_LIBC_SIGNAL___LIBC_SIGNAL_SEND_03}: If the result is false and
 *   @p pending_n is not less than @p{SIGQUEUE_MAX}, @p{__libc_signal_send()}
 *   shall return @p{EAGAIN}.
 *   @traced_from{HLRQ_LIBC_SIGNAL___LIBC_SIGNAL_SEND_03}
 * - @llrid{LLRQ_LIBC_SIGNAL___LIBC_SIGNAL_SEND_04}: If @p si_signo of @p info
 *   is in @p{SIGNALS_STOPPING}, @p{__libc_signal_send()} shall call
 *   @p discard_signals() once with the set of @p{SIGCONT} before
 *   @p give_signal().
 *   @traced_from{HLRQ_LIBC_SIGNAL___LIBC_SIGNAL_SEND_04}
 * - @llrid{LLRQ_LIBC_SIGNAL___LIBC_SIGNAL_SEND_05}: If @p si_signo of @p info
 *   is @p{SIGCONT}, @p{__libc_signal_send()} shall call @p discard_signals()
 *   once with @p{SIGNALS_STOPPING} before @p give_signal().
 *   @traced_from{HLRQ_LIBC_SIGNAL___LIBC_SIGNAL_SEND_05}
 * - @llrid{LLRQ_LIBC_SIGNAL___LIBC_SIGNAL_SEND_06}: If @p si_signo of @p info
 *   is neither in @p{SIGNALS_STOPPING} nor @p{SIGCONT},
 *   @p{__libc_signal_send()} shall not call @p discard_signals().
 *   @traced_from{HLRQ_LIBC_SIGNAL___LIBC_SIGNAL_SEND_02}
 *
 * @design
 * 1. Set @p set to @p{SIGNAL_SET(info->si_signo)}.
 *    @llrref{LLRQ_LIBC_SIGNAL___LIBC_SIGNAL_SEND_04}
 * 2. Set @p error to @p 0. @llrref{LLRQ_LIBC_SIGNAL___LIBC_SIGNAL_SEND_01},
 *    @llrref{LLRQ_LIBC_SIGNAL___LIBC_SIGNAL_SEND_02}
 * 3. If @p{set & SIGNALS_STOPPING} is not equal to @p{0U}:
 *    @llrref{LLRQ_LIBC_SIGNAL___LIBC_SIGNAL_SEND_04},
 *    @llrref{LLRQ_LIBC_SIGNAL___LIBC_SIGNAL_SEND_06}
 *    1. Call @p discard_signals() with the argument @p{SIGNAL_SET(SIGCONT)}.
 *       @llrref{LLRQ_LIBC_SIGNAL___LIBC_SIGNAL_SEND_04}
 * 4. Otherwise, if @p{info->si_signo} is equal to @p{SIGCONT}:
 *    @llrref{LLRQ_LIBC_SIGNAL___LIBC_SIGNAL_SEND_05},
 *    @llrref{LLRQ_LIBC_SIGNAL___LIBC_SIGNAL_SEND_06}
 *    1. Call @p discard_signals() with the argument @p{SIGNALS_STOPPING}.
 *       @llrref{LLRQ_LIBC_SIGNAL___LIBC_SIGNAL_SEND_05}
 * 5. If @p{give_signal(info)} is false:
 *    @llrref{LLRQ_LIBC_SIGNAL___LIBC_SIGNAL_SEND_01},
 *    @llrref{LLRQ_LIBC_SIGNAL___LIBC_SIGNAL_SEND_02},
 *    @llrref{LLRQ_LIBC_SIGNAL___LIBC_SIGNAL_SEND_03}
 *    1. If @p pending_n is less than @p{(uint32_t) SIGQUEUE_MAX}:
 *       @llrref{LLRQ_LIBC_SIGNAL___LIBC_SIGNAL_SEND_02}
 *       1. Set @p{pending_signals[pending_n]} to @p{*info}.
 *       2. Increment @p pending_n.
 *    2. Otherwise: @llrref{LLRQ_LIBC_SIGNAL___LIBC_SIGNAL_SEND_03}
 *       1. Set @p error to @p{EAGAIN}.
 * 6. Return @p error. @llrref{LLRQ_LIBC_SIGNAL___LIBC_SIGNAL_SEND_01},
 *    @llrref{LLRQ_LIBC_SIGNAL___LIBC_SIGNAL_SEND_02},
 *    @llrref{LLRQ_LIBC_SIGNAL___LIBC_SIGNAL_SEND_03}
 *
 * @calls
 * - discard_signals()
 * - give_signal()
 */
int __libc_signal_send(const siginfo_t *info)
{
    const sigset_t set = SIGNAL_SET(info->si_signo);
    int error = 0;

    if ((set & SIGNALS_STOPPING) != 0U) {
        discard_signals(SIGNAL_SET(SIGCONT));
    } else if (info->si_signo == SIGCONT) {
        discard_signals(SIGNALS_STOPPING);
    } else {
        // It has nothing to do with stopping.
    }

    if (!give_signal(info)) {
        if (pending_n < (uint32_t) SIGQUEUE_MAX) {
            pending_signals[pending_n] = *info;
            pending_n++;
        } else {
            error = EAGAIN;
        }
    }

    return error;
}

/**
 * @funcname __libc_signal_wait
 *
 * @description
 * Takes a pending signal of a set, or waits until another thread sends one. The
 * thread that sends it stores it for this one.
 *
 * @params
 * @table
 * @row{set, sigset_t, [in] The set. SIGKILL and SIGSTOP in it have no effect.}
 * @row{timeout, const struct timespec *, [in] How long the thread waits at
 *   most, or NULL if there is no limit.}
 * @row{info, siginfo_t *, [out] Where the signal is stored.}
 * @endtable
 *
 * @return 0; ETIMEDOUT if none has come in time; EINVAL if the time-out isn't
 *         one; EDEADLK if the thread may not wait (the error handler).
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
 * @row{awaited, const sigset_t, The signals for which the thread can wait}
 * @row{error, int, The error number, or 0}
 * @row{limit, struct timespec, When the wait ends}
 * @row{self, __libc_thread_t *, What libc keeps for the calling thread}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_SIGNAL___LIBC_SIGNAL_WAIT_01}: If a signal of @p set other
 *   than SIGKILL and SIGSTOP is pending, @p{__libc_signal_wait()} shall take it
 *   as @p{__libc_signal_take()} does, and return 0.
 *   @traced_from{SRQ_LIBC_SIGNAL_019}
 *   @traces_to{LLRQ_LIBC_SIGNAL___LIBC_SIGNAL_WAIT_01,
 *     LLRQ_LIBC_SIGNAL___LIBC_SIGNAL_WAIT_02,
 *     LLRQ_LIBC_SIGNAL___LIBC_SIGNAL_WAIT_05}
 * - @hlrid{HLRQ_LIBC_SIGNAL___LIBC_SIGNAL_WAIT_02}: If no such signal is
 *   pending, @p{__libc_signal_wait()} shall let the calling thread wait until
 *   another one sends such a signal, store it at @p info and return 0.
 *   @traced_from{SRQ_LIBC_SIGNAL_019}
 *   @traces_to{LLRQ_LIBC_SIGNAL___LIBC_SIGNAL_WAIT_01,
 *     LLRQ_LIBC_SIGNAL___LIBC_SIGNAL_WAIT_04,
 *     LLRQ_LIBC_SIGNAL___LIBC_SIGNAL_WAIT_05}
 * - @hlrid{HLRQ_LIBC_SIGNAL___LIBC_SIGNAL_WAIT_03}: If no such signal is
 *   pending, and none is sent within the time at @p timeout, measured by the
 *   clock @p{CLOCK_MONOTONIC}, @p{__libc_signal_wait()} shall return
 *   @p{ETIMEDOUT}.
 *   @traced_from{SRQ_LIBC_SIGNAL_021}
 *   @traces_to{LLRQ_LIBC_SIGNAL___LIBC_SIGNAL_WAIT_04}
 * - @hlrid{HLRQ_LIBC_SIGNAL___LIBC_SIGNAL_WAIT_04}: If no such signal is
 *   pending, and the nanoseconds at @p timeout are negative or 1000000000 or
 *   more, @p{__libc_signal_wait()} shall return @p{EINVAL} without waiting.
 *   @traced_from{SRQ_LIBC_SIGNAL_021}
 *   @traces_to{LLRQ_LIBC_SIGNAL___LIBC_SIGNAL_WAIT_03}
 * - @hlrid{HLRQ_LIBC_SIGNAL___LIBC_SIGNAL_WAIT_05}: If no such signal is
 *   pending, and the calling thread may not wait, @p{__libc_signal_wait()}
 *   shall return @p{EDEADLK}.
 *   @traced_from{SRQ_LIBC_SIGNAL_019}
 *   @traces_to{LLRQ_LIBC_SIGNAL___LIBC_SIGNAL_WAIT_04}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_SIGNAL___LIBC_SIGNAL_WAIT_01}: @p{__libc_signal_wait()}
 *   shall only use the signals of @p set that are in @p{SIGNALS_BLOCKABLE}.
 *   @traced_from{HLRQ_LIBC_SIGNAL___LIBC_SIGNAL_WAIT_01,
 *     HLRQ_LIBC_SIGNAL___LIBC_SIGNAL_WAIT_02}
 * - @llrid{LLRQ_LIBC_SIGNAL___LIBC_SIGNAL_WAIT_02}: If @p{__libc_signal_take()}
 *   returns true for them and @p info, @p{__libc_signal_wait()} shall return 0
 *   without waiting.
 *   @traced_from{HLRQ_LIBC_SIGNAL___LIBC_SIGNAL_WAIT_01}
 * - @llrid{LLRQ_LIBC_SIGNAL___LIBC_SIGNAL_WAIT_03}: If it returns false and
 *   @p{__libc_is_limit()} returns false for @p timeout,
 *   @p{__libc_signal_wait()} shall return @p{EINVAL} without waiting.
 *   @traced_from{HLRQ_LIBC_SIGNAL___LIBC_SIGNAL_WAIT_04}
 * - @llrid{LLRQ_LIBC_SIGNAL___LIBC_SIGNAL_WAIT_04}: If it returns false and
 *   @p{__libc_is_limit()} returns true for @p timeout, @p{__libc_signal_wait()}
 *   shall set @p awaited of the element of @p{posix_config_threads} for the
 *   calling thread to them and its @p received to @p info, call
 *   @p{__libc_wait()} once with the address of @p awaiting, @p{CLOCK_MONOTONIC}
 *   and the result of @p{__libc_limit_after()} for @p timeout, and return the
 *   result.
 *   @traced_from{HLRQ_LIBC_SIGNAL___LIBC_SIGNAL_WAIT_02,
 *     HLRQ_LIBC_SIGNAL___LIBC_SIGNAL_WAIT_03,
 *     HLRQ_LIBC_SIGNAL___LIBC_SIGNAL_WAIT_05}
 * - @llrid{LLRQ_LIBC_SIGNAL___LIBC_SIGNAL_WAIT_05}: @p{__libc_signal_wait()}
 *   shall do all this in the critical section @p{__libc_thread_section}.
 *   @traced_from{HLRQ_LIBC_SIGNAL___LIBC_SIGNAL_WAIT_01,
 *     HLRQ_LIBC_SIGNAL___LIBC_SIGNAL_WAIT_02}
 *
 * @design
 * 1. Set @p self to the address of
 *    @p{posix_config_threads[kshd.current_thread_id]}.
 *    @llrref{LLRQ_LIBC_SIGNAL___LIBC_SIGNAL_WAIT_04}
 * 2. Set @p awaited to @p{set & SIGNALS_BLOCKABLE}.
 *    @llrref{LLRQ_LIBC_SIGNAL___LIBC_SIGNAL_WAIT_01}
 * 3. Set @p error to @p 0. @llrref{LLRQ_LIBC_SIGNAL___LIBC_SIGNAL_WAIT_02}
 * 4. Call @p msection_enter() with the address of @p{__libc_thread_section}.
 *    @llrref{LLRQ_LIBC_SIGNAL___LIBC_SIGNAL_WAIT_05}
 * 5. If @p{__libc_signal_take(awaited, info)} is false:
 *    @llrref{LLRQ_LIBC_SIGNAL___LIBC_SIGNAL_WAIT_02},
 *    @llrref{LLRQ_LIBC_SIGNAL___LIBC_SIGNAL_WAIT_03},
 *    @llrref{LLRQ_LIBC_SIGNAL___LIBC_SIGNAL_WAIT_04}
 *    1. If @p{__libc_is_limit(timeout)} is false:
 *       @llrref{LLRQ_LIBC_SIGNAL___LIBC_SIGNAL_WAIT_03}
 *       1. Set @p error to @p{EINVAL}.
 *    2. Otherwise: @llrref{LLRQ_LIBC_SIGNAL___LIBC_SIGNAL_WAIT_04}
 *       1. Set @p{self->awaited} to @p awaited.
 *       2. Set @p{self->received} to @p info.
 *       3. Call @p{__libc_wait()} with the arguments the address of
 *          @p awaiting, @p{CLOCK_MONOTONIC} and
 *          @p{__libc_limit_after(timeout, &limit)}, and store the result in
 *          @p error.
 * 6. Call @p msection_leave() with the address of @p{__libc_thread_section}.
 *    @llrref{LLRQ_LIBC_SIGNAL___LIBC_SIGNAL_WAIT_05}
 * 7. Return @p error. @llrref{LLRQ_LIBC_SIGNAL___LIBC_SIGNAL_WAIT_02},
 *    @llrref{LLRQ_LIBC_SIGNAL___LIBC_SIGNAL_WAIT_03},
 *    @llrref{LLRQ_LIBC_SIGNAL___LIBC_SIGNAL_WAIT_04}
 *
 * @calls
 * - msection_enter()
 * - `__libc_signal_take()`
 * - `__libc_is_limit()`
 * - `__libc_wait()`
 * - `__libc_limit_after()`
 * - msection_leave()
 */
int __libc_signal_wait(sigset_t set, const struct timespec *timeout,
                       siginfo_t *info)
{
    __libc_thread_t *self = &posix_config_threads[kshd.current_thread_id];
    const sigset_t awaited = set & SIGNALS_BLOCKABLE;
    struct timespec limit;
    int error = 0;

    msection_enter(&__libc_thread_section);
    if (!__libc_signal_take(awaited, info)) {
        if (!__libc_is_limit(timeout)) {
            error = EINVAL;
        } else {
            // The thread that sends the signal stores it for this one.
            self->awaited = awaited;
            self->received = info;
            error = __libc_wait(&awaiting, CLOCK_MONOTONIC,
                                __libc_limit_after(timeout, &limit));
        }
    }
    msection_leave(&__libc_thread_section);

    return error;
}

/**
 * @funcname __libc_signal_leave
 *
 * @description
 * Leaves the critical section of the threads after a change of the pending
 * signals or of those that a thread blocks. A pending signal that at least one
 * thread doesn't block does what it does by default. If it ends or stops the
 * partition, the function doesn't return.
 *
 * It ends the partition outside the critical section, so that an error handler
 * can stop the thread.
 *
 * @globals
 * @table
 * @row{__libc_thread_section, msection_t, The critical section of the threads
 *   and of what they wait for}
 * @endtable
 *
 * @locals
 * @table
 * @row{ending, int, The number of the signal that ends or stops the partition,
 *   or 0}
 * @row{info, siginfo_t, A signal}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_SIGNAL___LIBC_SIGNAL_LEAVE_01}: If a pending signal that
 *   ends or stops the partition by default is not blocked by a thread,
 *   @p{__libc_signal_leave()} shall end or stop the partition with it, with the
 *   one with the lowest number if there are several.
 *   @traced_from{SRQ_LIBC_SIGNAL_013, SRQ_LIBC_SIGNAL_014, SRQ_LIBC_SIGNAL_015,
 *     SRQ_LIBC_SIGNAL_016}
 *   @traces_to{LLRQ_LIBC_SIGNAL___LIBC_SIGNAL_LEAVE_01,
 *     LLRQ_LIBC_SIGNAL___LIBC_SIGNAL_LEAVE_02,
 *     LLRQ_LIBC_SIGNAL___LIBC_SIGNAL_LEAVE_03}
 * - @hlrid{HLRQ_LIBC_SIGNAL___LIBC_SIGNAL_LEAVE_02}: If a pending signal that
 *   has no effect by default is not blocked by a thread,
 *   @p{__libc_signal_leave()} shall remove it.
 *   @traced_from{SRQ_LIBC_SIGNAL_013, SRQ_LIBC_SIGNAL_017}
 *   @traces_to{LLRQ_LIBC_SIGNAL___LIBC_SIGNAL_LEAVE_01,
 *     LLRQ_LIBC_SIGNAL___LIBC_SIGNAL_LEAVE_04}
 * - @hlrid{HLRQ_LIBC_SIGNAL___LIBC_SIGNAL_LEAVE_03}: If all threads block a
 *   pending signal, @p{__libc_signal_leave()} shall leave it pending.
 *   @traced_from{SRQ_LIBC_SIGNAL_013}
 *   @traces_to{LLRQ_LIBC_SIGNAL___LIBC_SIGNAL_LEAVE_01}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_SIGNAL___LIBC_SIGNAL_LEAVE_01}: @p{__libc_signal_leave()}
 *   shall call @p{__libc_signal_take()} with the set of @p unblocked_signals()
 *   until it returns false or a signal that is not in @p{SIGNALS_IGNORED}.
 *   @traced_from{HLRQ_LIBC_SIGNAL___LIBC_SIGNAL_LEAVE_01,
 *     HLRQ_LIBC_SIGNAL___LIBC_SIGNAL_LEAVE_02,
 *     HLRQ_LIBC_SIGNAL___LIBC_SIGNAL_LEAVE_03}
 * - @llrid{LLRQ_LIBC_SIGNAL___LIBC_SIGNAL_LEAVE_02}: After that,
 *   @p{__libc_signal_leave()} shall leave the critical section
 *   @p{__libc_thread_section}.
 *   @traced_from{HLRQ_LIBC_SIGNAL___LIBC_SIGNAL_LEAVE_01}
 * - @llrid{LLRQ_LIBC_SIGNAL___LIBC_SIGNAL_LEAVE_03}: If a signal that it has
 *   taken is not in @p{SIGNALS_IGNORED}, @p{__libc_signal_leave()} shall then
 *   call @p end_partition() once with its number.
 *   @traced_from{HLRQ_LIBC_SIGNAL___LIBC_SIGNAL_LEAVE_01}
 * - @llrid{LLRQ_LIBC_SIGNAL___LIBC_SIGNAL_LEAVE_04}: If all signals that it has
 *   taken are in @p{SIGNALS_IGNORED}, or it has taken none,
 *   @p{__libc_signal_leave()} shall return.
 *   @traced_from{HLRQ_LIBC_SIGNAL___LIBC_SIGNAL_LEAVE_02}
 *
 * @design
 * 1. Set @p ending to @p 0. @llrref{LLRQ_LIBC_SIGNAL___LIBC_SIGNAL_LEAVE_04}
 * 2. While @p ending is equal to @p 0 and
 *    @p{__libc_signal_take(unblocked_signals(), &info)} is true:
 *    @llrref{LLRQ_LIBC_SIGNAL___LIBC_SIGNAL_LEAVE_01}
 *    1. If @p{SIGNAL_SET(info.si_signo) & SIGNALS_IGNORED} is equal to @p{0U}:
 *       @llrref{LLRQ_LIBC_SIGNAL___LIBC_SIGNAL_LEAVE_01},
 *       @llrref{LLRQ_LIBC_SIGNAL___LIBC_SIGNAL_LEAVE_03}
 *       1. Set @p ending to @p{info.si_signo}.
 * 3. Call @p msection_leave() with the address of @p{__libc_thread_section}.
 *    @llrref{LLRQ_LIBC_SIGNAL___LIBC_SIGNAL_LEAVE_02}
 * 4. If @p ending is not equal to @p 0:
 *    @llrref{LLRQ_LIBC_SIGNAL___LIBC_SIGNAL_LEAVE_03},
 *    @llrref{LLRQ_LIBC_SIGNAL___LIBC_SIGNAL_LEAVE_04}
 *    1. Call @p end_partition() with the argument @p ending.
 *       @llrref{LLRQ_LIBC_SIGNAL___LIBC_SIGNAL_LEAVE_03}
 *
 * @calls
 * - unblocked_signals()
 * - `__libc_signal_take()`
 * - msection_leave()
 * - end_partition()
 */
void __libc_signal_leave(void)
{
    siginfo_t info;
    int ending = 0;

    while ((ending == 0) && __libc_signal_take(unblocked_signals(), &info)) {
        if ((SIGNAL_SET(info.si_signo) & SIGNALS_IGNORED) == 0U) {
            ending = info.si_signo;
        }
    }
    msection_leave(&__libc_thread_section);

    if (ending != 0) {
        end_partition(ending);
    }
}
