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
 * Modified by Kirill Brazhnikov, 2027-01-01: this was in time/timer_create.c
 * and time/timer.c, only for the timers. The message queues need it, too.
 */

/*
	The notifiers of libc: how the library calls a function of the
	application when something has happened, a timer has expired or a message
	has come (SIGEV_THREAD in a struct sigevent).

	A notifier has a thread of its own, which makes one call after the
	other. The standard wants a new thread for each one, but a partition can
	only have the threads for which its configuration has a place, and a
	thread that has ended keeps this place. The function can't tell the
	difference: it starts with the same environment each time.
*/

/*
	MISRA C:2025 Rule 19.2 and Rule 21.5 deviation (this file): the
	structure of an event is that of <signal.h>, and the argument of a
	function is a union there.

	MISRA C:2025 Rule 21.10 deviation (this file): a wait takes a clock of
	<time.h>.

	MISRA C:2025 Rule 21.12 deviation (this file): a function starts with
	the floating-point environment of a new thread.
*/

/**
 * @file
 * The threads of libc that call the functions of the application for timers and
 * message queues.
 */

#include <errno.h>
#include <fenv.h>
#include <limits.h>
#include <pthread.h>
#include <sched.h>
#include <signal.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <time.h>
#include <kernel_shared_data.h>
#include <msection.h>
#include <posix_config.h>
#include "../pthread/pthread_internal.h"
#include "signal_internal.h"

/**
 * @funcname take_call
 *
 * @description
 * Waits until the thread of a notifier has to call a function, and takes this
 * call. The function and its value are read here, as the notifier can get other
 * ones while the function runs.
 *
 * @params
 * @table
 * @row{notifier, __libc_notifier_t *, [in,out] The notifier.}
 * @row{function, __libc_notify_fn_t *, [out] The function.}
 * @row{value, union sigval *, [out] Its argument.}
 * @endtable
 *
 * @return true if there is a call; false if a signal has interrupted the wait.
 *
 * @globals
 * @table
 * @row{__libc_thread_section, msection_t, The critical section of the threads
 *   and of what they wait for}
 * @endtable
 *
 * @locals
 * @table
 * @row{place, uint64_t, The place among the waiting threads: there is only one}
 * @row{result, bool, Whether there is a call}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_NOTIFIER_TAKE_CALL_01}: If a call waits, or as soon as one
 *   comes, @p take_call() shall take it, store the function and the value of
 *   the notifier at @p function and @p value, and return true.
 *   @traced_from{SRQ_LIBC_TIMER_006, SRQ_LIBC_MQ_022}
 *   @traces_to{LLRQ_LIBC_NOTIFIER_TAKE_CALL_01,
 *     LLRQ_LIBC_NOTIFIER_TAKE_CALL_02}
 * - @hlrid{HLRQ_LIBC_NOTIFIER_TAKE_CALL_02}: If a signal interrupts the thread
 *   before that, @p take_call() shall return false after a function has handled
 *   it.
 *   @traced_from{SRQ_LIBC_TIMER_006, SRQ_LIBC_MQ_022}
 *   @traces_to{LLRQ_LIBC_NOTIFIER_TAKE_CALL_01,
 *     LLRQ_LIBC_NOTIFIER_TAKE_CALL_03}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_NOTIFIER_TAKE_CALL_01}: If and only if @p calls of
 *   @p notifier is 0 at the start of the critical section
 *   @p{__libc_thread_section}, @p take_call() shall call @p{__libc_wait()} once
 *   with the address of @p waiting of @p notifier, @p{CLOCK_MONOTONIC}, NULL
 *   and the address of a number that is 0.
 *   @traced_from{HLRQ_LIBC_NOTIFIER_TAKE_CALL_01,
 *     HLRQ_LIBC_NOTIFIER_TAKE_CALL_02}
 * - @llrid{LLRQ_LIBC_NOTIFIER_TAKE_CALL_02}: If @p calls of @p notifier is
 *   greater than 0 then, @p take_call() shall decrement it, store @p function
 *   of @p notifier at @p function and its @p value at @p value, and return
 *   true.
 *   @traced_from{HLRQ_LIBC_NOTIFIER_TAKE_CALL_01}
 * - @llrid{LLRQ_LIBC_NOTIFIER_TAKE_CALL_03}: If @p calls of @p notifier is
 *   still 0 then, @p take_call() shall return false.
 *   @traced_from{HLRQ_LIBC_NOTIFIER_TAKE_CALL_02}
 *
 * @design
 * 1. Set @p result to false. @llrref{LLRQ_LIBC_NOTIFIER_TAKE_CALL_03}
 * 2. Set @p place to @p{0U}. @llrref{LLRQ_LIBC_NOTIFIER_TAKE_CALL_01}
 * 3. Call @p msection_enter() with the address of @p{__libc_thread_section}.
 *    @llrref{LLRQ_LIBC_NOTIFIER_TAKE_CALL_01}
 * 4. If @p{notifier->calls} is equal to @p{0U}:
 *    @llrref{LLRQ_LIBC_NOTIFIER_TAKE_CALL_01}
 *    1. Call @p{__libc_wait()} with the arguments the address of
 *       @p{notifier->waiting}, @p{CLOCK_MONOTONIC}, NULL and the address of
 *       @p place, and discard the result.
 * 5. If @p{notifier->calls} is greater than @p{0U}:
 *    @llrref{LLRQ_LIBC_NOTIFIER_TAKE_CALL_02},
 *    @llrref{LLRQ_LIBC_NOTIFIER_TAKE_CALL_03}
 *    1. Decrement @p{notifier->calls}. @llrref{LLRQ_LIBC_NOTIFIER_TAKE_CALL_02}
 *    2. Set the function at @p function to @p{notifier->function}.
 *       @llrref{LLRQ_LIBC_NOTIFIER_TAKE_CALL_02}
 *    3. Set the value at @p value to @p{notifier->value}.
 *       @llrref{LLRQ_LIBC_NOTIFIER_TAKE_CALL_02}
 *    4. Set @p result to true. @llrref{LLRQ_LIBC_NOTIFIER_TAKE_CALL_02}
 * 6. Call @p msection_leave() with the address of @p{__libc_thread_section}.
 *    @llrref{LLRQ_LIBC_NOTIFIER_TAKE_CALL_01}
 * 7. Return @p result. @llrref{LLRQ_LIBC_NOTIFIER_TAKE_CALL_02},
 *    @llrref{LLRQ_LIBC_NOTIFIER_TAKE_CALL_03}
 *
 * @calls
 * - msection_enter()
 * - `__libc_wait()`
 * - msection_leave()
 */
static bool take_call(__libc_notifier_t *notifier, __libc_notify_fn_t *function,
                      union sigval *value)
{
    bool result = false;
    uint64_t place = 0U;

    msection_enter(&__libc_thread_section);
    if (notifier->calls == 0U) {
        (void) __libc_wait(&notifier->waiting, CLOCK_MONOTONIC, NULL, &place);
    }
    if (notifier->calls > 0U) {
        notifier->calls--;
        *function = notifier->function;
        *value = notifier->value;
        result = true;
    }
    msection_leave(&__libc_thread_section);

    return result;
}

/**
 * @funcname call_function
 *
 * @description
 * The thread of a notifier. It makes one call of the function after the other,
 * and never ends. Each call starts with the floating-point environment of a new
 * thread, whatever the last one has left, and without the values that the last
 * one has set for the keys: they go to their destructors when the function
 * returns.
 *
 * @params
 * @table
 * @row{arg, void *, [in,out] The notifier.}
 * @endtable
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
 * @row{function, __libc_notify_fn_t, The function}
 * @row{notifier, __libc_notifier_t *, The notifier}
 * @row{self, const __libc_thread_t *, What libc keeps for the calling thread}
 * @row{value, union sigval, The argument of the function}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_NOTIFIER_CALL_FUNCTION_01}: @p call_function() shall call
 *   the function of the notifier once for each call that waits, with the value
 *   of the notifier.
 *   @traced_from{SRQ_LIBC_TIMER_006, SRQ_LIBC_MQ_022}
 *   @traces_to{LLRQ_LIBC_NOTIFIER_CALL_FUNCTION_01}
 * - @hlrid{HLRQ_LIBC_NOTIFIER_CALL_FUNCTION_02}: @p call_function() shall give
 *   each call the floating-point environment with which the thread was created.
 *   @traced_from{SRQ_LIBC_TIMER_006, SRQ_LIBC_MQ_022}
 *   @traces_to{LLRQ_LIBC_NOTIFIER_CALL_FUNCTION_02}
 * - @hlrid{HLRQ_LIBC_NOTIFIER_CALL_FUNCTION_03}: After each call,
 *   @p call_function() shall give each value that the thread has for a key with
 *   a destructor to this destructor, and let the next call begin without
 *   values.
 *   @traced_from{SRQ_LIBC_TIMER_006, SRQ_LIBC_MQ_022, SRQ_LIBC_PTHREAD_059}
 *   @traces_to{LLRQ_LIBC_NOTIFIER_CALL_FUNCTION_03}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_NOTIFIER_CALL_FUNCTION_01}: If @p take_call() returns
 *   true, @p call_function() shall call the function that it has given once
 *   with the value that it has given; if not, only @p take_call() again.
 *   @traced_from{HLRQ_LIBC_NOTIFIER_CALL_FUNCTION_01}
 * - @llrid{LLRQ_LIBC_NOTIFIER_CALL_FUNCTION_02}: Before each call,
 *   @p call_function() shall call @p fesetenv() once with the address of
 *   @p environment of the calling thread.
 *   @traced_from{HLRQ_LIBC_NOTIFIER_CALL_FUNCTION_02}
 * - @llrid{LLRQ_LIBC_NOTIFIER_CALL_FUNCTION_03}: After each call,
 *   @p call_function() shall call @p{__libc_values_end()} once.
 *   @traced_from{HLRQ_LIBC_NOTIFIER_CALL_FUNCTION_03}
 *
 * @design
 * 1. Set @p self to the address of
 *    @p{posix_config_threads[kshd.current_thread_id]}.
 *    @llrref{LLRQ_LIBC_NOTIFIER_CALL_FUNCTION_02}
 * 2. Set @p notifier to @p arg. @llrref{LLRQ_LIBC_NOTIFIER_CALL_FUNCTION_01}
 * 3. Repeat forever: @llrref{LLRQ_LIBC_NOTIFIER_CALL_FUNCTION_01}
 *    1. If @p{take_call(notifier, &function, &value)} is true:
 *       1. Call @p fesetenv() with the address of @p{self->environment}, and
 *          discard the result. @llrref{LLRQ_LIBC_NOTIFIER_CALL_FUNCTION_02}
 *       2. Call the function @p function with the argument @p value.
 *          @llrref{LLRQ_LIBC_NOTIFIER_CALL_FUNCTION_01}
 *       3. Call @p{__libc_values_end()}.
 *          @llrref{LLRQ_LIBC_NOTIFIER_CALL_FUNCTION_03}
 *
 * @calls
 * - take_call()
 * - fesetenv()
 * - `function()` (indirect)
 * - `__libc_values_end()`
 */
static void *call_function(void *arg)
{
    const __libc_thread_t *self = &posix_config_threads[kshd.current_thread_id];
    // MISRA C:2025 Rule 11.5 deviation: the argument of a thread is a pointer
    // to void.
    __libc_notifier_t *notifier = arg;

    for (;;) {
        __libc_notify_fn_t function;
        union sigval value;

        if (take_call(notifier, &function, &value)) {
            (void) fesetenv(&self->environment);
            function(value);
            __libc_values_end();
        }
    }
}

/**
 * @funcname __libc_notifier_provide
 *
 * @description
 * Gives a notifier a thread for its function: a new one, or the one that it has
 * from an earlier use. This one then gets what a new thread would have: the
 * policy and the priority of the attributes, or those of the calling thread,
 * the signals that the calling thread blocks, and its floating-point
 * environment. Only its stack stays: with another one, there is no thread for
 * the notifier.
 *
 * A new thread counts as one of the threads of the application (Threads in
 * config.xml).
 *
 * @params
 * @table
 * @row{notifier, __libc_notifier_t *, [in,out] The notifier. No other thread
 *   gives it one now.}
 * @row{attr, const pthread_attr_t *, [in] The attributes. They have the stack
 *   of the thread, if there is one.}
 * @endtable
 *
 * @return 0; EAGAIN if the partition can have no other thread, or if that of
 *         the notifier has another stack; EINVAL if a thread can't have these
 *         attributes.
 *
 * @globals
 * @table
 * @row{kshd, jet_kernel_shared_t, The data that the kernel shares with the
 *   partition}
 * @row{posix_config_threads, __libc_thread_t[], What libc keeps for each
 *   thread}
 * @row{__libc_thread_section, msection_t, The critical section of the threads
 *   and of what they wait for}
 * @endtable
 *
 * @locals
 * @table
 * @row{error, int, The number to return}
 * @row{owner, __libc_thread_t *, What libc keeps for the thread}
 * @row{param, struct sched_param, The priority of the thread}
 * @row{policy, int, Its policy}
 * @row{thread, pthread_t, The thread}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_NOTIFIER___LIBC_NOTIFIER_PROVIDE_01}: If the notifier has
 *   no thread and the partition can have another one,
 *   @p{__libc_notifier_provide()} shall create it with the attributes at
 *   @p attr, and return 0.
 *   @traced_from{SRQ_LIBC_TIMER_006, SRQ_LIBC_MQ_022}
 *   @traces_to{LLRQ_LIBC_NOTIFIER___LIBC_NOTIFIER_PROVIDE_01}
 * - @hlrid{HLRQ_LIBC_NOTIFIER___LIBC_NOTIFIER_PROVIDE_02}: If the notifier has
 *   no thread and none can be created, @p{__libc_notifier_provide()} shall
 *   return the error of @p pthread_create().
 *   @traced_from{SRQ_LIBC_TIMER_006, SRQ_LIBC_MQ_022}
 *   @traces_to{LLRQ_LIBC_NOTIFIER___LIBC_NOTIFIER_PROVIDE_02}
 * - @hlrid{HLRQ_LIBC_NOTIFIER___LIBC_NOTIFIER_PROVIDE_03}: If the notifier has
 *   a thread with the stack of @p attr, @p{__libc_notifier_provide()} shall
 *   give it the policy and the priority of @p attr, or of the calling thread if
 *   @p attr inherits them, and return 0.
 *   @traced_from{SRQ_LIBC_TIMER_006, SRQ_LIBC_MQ_022}
 *   @traces_to{LLRQ_LIBC_NOTIFIER___LIBC_NOTIFIER_PROVIDE_03,
 *     LLRQ_LIBC_NOTIFIER___LIBC_NOTIFIER_PROVIDE_04}
 * - @hlrid{HLRQ_LIBC_NOTIFIER___LIBC_NOTIFIER_PROVIDE_04}: If the notifier has
 *   a thread with the stack of @p attr, @p{__libc_notifier_provide()} shall
 *   give it the blocked signals and the floating-point environment of the
 *   calling thread.
 *   @traced_from{SRQ_LIBC_TIMER_006, SRQ_LIBC_MQ_022}
 *   @traces_to{LLRQ_LIBC_NOTIFIER___LIBC_NOTIFIER_PROVIDE_05}
 * - @hlrid{HLRQ_LIBC_NOTIFIER___LIBC_NOTIFIER_PROVIDE_05}: If the notifier has
 *   a thread with another stack than @p attr, @p{__libc_notifier_provide()}
 *   shall leave the thread as it is and return @p{EAGAIN}.
 *   @traced_from{SRQ_LIBC_MQ_022}
 *   @traces_to{LLRQ_LIBC_NOTIFIER___LIBC_NOTIFIER_PROVIDE_06}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_NOTIFIER___LIBC_NOTIFIER_PROVIDE_01}: If @p thread of
 *   @p notifier is @p{PTHREAD_ID_NONE} and @p pthread_create() returns 0 for
 *   the function @p call_function() with the argument @p notifier and for
 *   @p attr, @p{__libc_notifier_provide()} shall store the ID of the thread and
 *   the address and the size of the stack of @p attr in @p notifier, and return
 *   0.
 *   @traced_from{HLRQ_LIBC_NOTIFIER___LIBC_NOTIFIER_PROVIDE_01}
 * - @llrid{LLRQ_LIBC_NOTIFIER___LIBC_NOTIFIER_PROVIDE_02}: If @p thread is
 *   @p{PTHREAD_ID_NONE} and @p pthread_create() returns another number,
 *   @p{__libc_notifier_provide()} shall leave @p notifier as it is and return
 *   this number.
 *   @traced_from{HLRQ_LIBC_NOTIFIER___LIBC_NOTIFIER_PROVIDE_02}
 * - @llrid{LLRQ_LIBC_NOTIFIER___LIBC_NOTIFIER_PROVIDE_03}: If @p thread is not
 *   @p{PTHREAD_ID_NONE}, @p stack and @p stack_size of @p notifier are those of
 *   @p{attr}, and @p{__inheritsched} of @p attr is not
 *   @p{PTHREAD_INHERIT_SCHED}, @p{__libc_notifier_provide()} shall call
 *   @p pthread_setschedparam() once for this thread with the policy and the
 *   priority of @p attr, and return the result.
 *   @traced_from{HLRQ_LIBC_NOTIFIER___LIBC_NOTIFIER_PROVIDE_03}
 * - @llrid{LLRQ_LIBC_NOTIFIER___LIBC_NOTIFIER_PROVIDE_04}: If @p thread is not
 *   @p{PTHREAD_ID_NONE}, @p stack and @p stack_size of @p notifier are those of
 *   @p{attr}, and @p{__inheritsched} of @p attr is @p{PTHREAD_INHERIT_SCHED},
 *   @p{__libc_notifier_provide()} shall call @p pthread_setschedparam() once
 *   for this thread with the policy and the priority that
 *   @p{__libc_thread_get_sched()} gives for the calling thread, and return the
 *   result.
 *   @traced_from{HLRQ_LIBC_NOTIFIER___LIBC_NOTIFIER_PROVIDE_03}
 * - @llrid{LLRQ_LIBC_NOTIFIER___LIBC_NOTIFIER_PROVIDE_05}: If @p thread is not
 *   @p{PTHREAD_ID_NONE}, and @p stack and @p stack_size of @p notifier are
 *   those of @p{attr}, @p{__libc_notifier_provide()} shall then, in the
 *   critical section @p{__libc_thread_section}, which it leaves with
 *   @p{__libc_signal_leave()}, call @p fegetenv() for @p environment of this
 *   thread and set its @p blocked to that of the calling thread.
 *   @traced_from{HLRQ_LIBC_NOTIFIER___LIBC_NOTIFIER_PROVIDE_04}
 * - @llrid{LLRQ_LIBC_NOTIFIER___LIBC_NOTIFIER_PROVIDE_06}: If @p thread is not
 *   @p{PTHREAD_ID_NONE}, and @p stack or @p stack_size of @p notifier is not
 *   that of @p{attr}, @p{__libc_notifier_provide()} shall change nothing and
 *   return @p{EAGAIN}.
 *   @traced_from{HLRQ_LIBC_NOTIFIER___LIBC_NOTIFIER_PROVIDE_05}
 *
 * @design
 * 1. Set @p{thread.__id} to @p{notifier->thread}.
 *    @llrref{LLRQ_LIBC_NOTIFIER___LIBC_NOTIFIER_PROVIDE_03}
 * 2. If @p{notifier->thread} is equal to @p{PTHREAD_ID_NONE}:
 *    @llrref{LLRQ_LIBC_NOTIFIER___LIBC_NOTIFIER_PROVIDE_01},
 *    @llrref{LLRQ_LIBC_NOTIFIER___LIBC_NOTIFIER_PROVIDE_02}
 *    1. Set @p error to
 *       @p{pthread_create(&thread, attr, call_function, notifier)}.
 *    2. If @p error is equal to @p{0}:
 *       @llrref{LLRQ_LIBC_NOTIFIER___LIBC_NOTIFIER_PROVIDE_01}
 *       1. Set @p{notifier->thread} to @p{thread.__id}.
 *       2. Set @p{notifier->stack} to @p{attr->__stackaddr}.
 *       3. Set @p{notifier->stack_size} to @p{attr->__stacksize}.
 * 3. Otherwise, if @p{notifier->stack} is not equal to @p{attr->__stackaddr},
 *    or @p{notifier->stack_size} is not equal to @p{attr->__stacksize}:
 *    @llrref{LLRQ_LIBC_NOTIFIER___LIBC_NOTIFIER_PROVIDE_06}
 *    1. Set @p error to @p{EAGAIN}.
 * 4. Otherwise: @llrref{LLRQ_LIBC_NOTIFIER___LIBC_NOTIFIER_PROVIDE_03},
 *    @llrref{LLRQ_LIBC_NOTIFIER___LIBC_NOTIFIER_PROVIDE_04},
 *    @llrref{LLRQ_LIBC_NOTIFIER___LIBC_NOTIFIER_PROVIDE_05}
 *    1. Set @p owner to the address of
 *       @p{posix_config_threads[notifier->thread]}.
 *       @llrref{LLRQ_LIBC_NOTIFIER___LIBC_NOTIFIER_PROVIDE_05}
 *    2. Set @p{param.sched_priority} to @p{attr->__priority}.
 *       @llrref{LLRQ_LIBC_NOTIFIER___LIBC_NOTIFIER_PROVIDE_03}
 *    3. Set @p policy to @p{attr->__policy}.
 *       @llrref{LLRQ_LIBC_NOTIFIER___LIBC_NOTIFIER_PROVIDE_03}
 *    4. If @p{attr->__inheritsched} is equal to @p{PTHREAD_INHERIT_SCHED}:
 *       @llrref{LLRQ_LIBC_NOTIFIER___LIBC_NOTIFIER_PROVIDE_04}
 *       1. Call @p{__libc_thread_get_sched()} with the arguments
 *          @p{kshd.current_thread_id}, the address of @p policy and the address
 *          of @p{param.sched_priority}.
 *    5. Set @p error to @p{pthread_setschedparam(thread, policy, &param)}.
 *       @llrref{LLRQ_LIBC_NOTIFIER___LIBC_NOTIFIER_PROVIDE_03}
 *    6. Call @p msection_enter() with the address of @p{__libc_thread_section}.
 *       @llrref{LLRQ_LIBC_NOTIFIER___LIBC_NOTIFIER_PROVIDE_05}
 *    7. Call @p fegetenv() with the address of @p{owner->environment}, and
 *       discard the result.
 *       @llrref{LLRQ_LIBC_NOTIFIER___LIBC_NOTIFIER_PROVIDE_05}
 *    8. Set @p{owner->blocked} to
 *       @p{posix_config_threads[kshd.current_thread_id].blocked}.
 *       @llrref{LLRQ_LIBC_NOTIFIER___LIBC_NOTIFIER_PROVIDE_05}
 *    9. Call @p{__libc_signal_leave()}.
 *       @llrref{LLRQ_LIBC_NOTIFIER___LIBC_NOTIFIER_PROVIDE_05}
 * 5. Return @p error. @llrref{LLRQ_LIBC_NOTIFIER___LIBC_NOTIFIER_PROVIDE_01},
 *    @llrref{LLRQ_LIBC_NOTIFIER___LIBC_NOTIFIER_PROVIDE_02},
 *    @llrref{LLRQ_LIBC_NOTIFIER___LIBC_NOTIFIER_PROVIDE_03},
 *    @llrref{LLRQ_LIBC_NOTIFIER___LIBC_NOTIFIER_PROVIDE_06}
 *
 * @calls
 * - pthread_create()
 * - `__libc_thread_get_sched()`
 * - pthread_setschedparam()
 * - msection_enter()
 * - fegetenv()
 * - `__libc_signal_leave()`
 */
int __libc_notifier_provide(__libc_notifier_t *notifier,
                            const pthread_attr_t *attr)
{
    pthread_t thread = { .__id = notifier->thread };
    int error;

    if (notifier->thread == PTHREAD_ID_NONE) {
        error = pthread_create(&thread, attr, call_function, notifier);
        if (error == 0) {
            notifier->thread = thread.__id;
            notifier->stack = attr->__stackaddr;
            notifier->stack_size = attr->__stacksize;
        }
    } else if ((notifier->stack != attr->__stackaddr) ||
               (notifier->stack_size != attr->__stacksize)) {
        error = EAGAIN;
    } else {
        __libc_thread_t *owner = &posix_config_threads[notifier->thread];
        struct sched_param param = { .sched_priority = attr->__priority };
        int policy = attr->__policy;

        if (attr->__inheritsched == PTHREAD_INHERIT_SCHED) {
            __libc_thread_get_sched(kshd.current_thread_id, &policy,
                                    &param.sched_priority);
        }
        error = pthread_setschedparam(thread, policy, &param);
        msection_enter(&__libc_thread_section);
        (void) fegetenv(&owner->environment);
        owner->blocked = posix_config_threads[kshd.current_thread_id].blocked;
        __libc_signal_leave();
    }

    return error;
}

/**
 * @funcname __libc_notifier_call
 *
 * @description
 * Lets the thread of a notifier call its function. If the function still runs,
 * the calls wait.
 *
 * Called in the critical section of the threads.
 *
 * @params
 * @table
 * @row{notifier, __libc_notifier_t *, [in,out] The notifier.}
 * @row{count, int64_t, [in] How many calls are needed, at least one.}
 * @endtable
 *
 * @globals
 * None.
 *
 * @locals
 * None.
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_NOTIFIER___LIBC_NOTIFIER_CALL_01}:
 *   @p{__libc_notifier_call()} shall let the thread of the notifier call its
 *   function @p count times more.
 *   @traced_from{SRQ_LIBC_TIMER_006, SRQ_LIBC_MQ_022}
 *   @traces_to{LLRQ_LIBC_NOTIFIER___LIBC_NOTIFIER_CALL_01,
 *     LLRQ_LIBC_NOTIFIER___LIBC_NOTIFIER_CALL_03}
 * - @hlrid{HLRQ_LIBC_NOTIFIER___LIBC_NOTIFIER_CALL_02}: If the calls that wait
 *   would be more than the largest @p{unsigned int}, @p{__libc_notifier_call()}
 *   shall let this number wait.
 *   @traced_from{SRQ_LIBC_TIMER_006}
 *   @traces_to{LLRQ_LIBC_NOTIFIER___LIBC_NOTIFIER_CALL_02}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_NOTIFIER___LIBC_NOTIFIER_CALL_01}: If @p count is less
 *   than @p{UINT_MAX} minus @p calls of @p notifier, @p{__libc_notifier_call()}
 *   shall add @p count to @p{calls}.
 *   @traced_from{HLRQ_LIBC_NOTIFIER___LIBC_NOTIFIER_CALL_01}
 * - @llrid{LLRQ_LIBC_NOTIFIER___LIBC_NOTIFIER_CALL_02}: If @p count is not less
 *   than @p{UINT_MAX} minus @p calls of @p notifier, @p{__libc_notifier_call()}
 *   shall set @p calls to @p{UINT_MAX}.
 *   @traced_from{HLRQ_LIBC_NOTIFIER___LIBC_NOTIFIER_CALL_02}
 * - @llrid{LLRQ_LIBC_NOTIFIER___LIBC_NOTIFIER_CALL_03}: Then
 *   @p{__libc_notifier_call()} shall call @p{__libc_wake_first()} once with the
 *   address of @p waiting of @p{notifier}.
 *   @traced_from{HLRQ_LIBC_NOTIFIER___LIBC_NOTIFIER_CALL_01}
 *
 * @design
 * 1. If @p count is less than @p{(int64_t) (UINT_MAX - notifier->calls)}:
 *    @llrref{LLRQ_LIBC_NOTIFIER___LIBC_NOTIFIER_CALL_01}
 *    1. Set @p{notifier->calls} to @p{notifier->calls + (unsigned int) count}.
 * 2. Otherwise: @llrref{LLRQ_LIBC_NOTIFIER___LIBC_NOTIFIER_CALL_02}
 *    1. Set @p{notifier->calls} to @p{UINT_MAX}.
 * 3. Call @p{__libc_wake_first()} with the address of @p{notifier->waiting},
 *    and discard the result.
 *    @llrref{LLRQ_LIBC_NOTIFIER___LIBC_NOTIFIER_CALL_03}
 *
 * @calls
 * - `__libc_wake_first()`
 */
void __libc_notifier_call(__libc_notifier_t *notifier, int64_t count)
{
    if (count < (int64_t) (UINT_MAX - notifier->calls)) {
        notifier->calls += (unsigned int) count;
    } else {
        notifier->calls = UINT_MAX;
    }
    (void) __libc_wake_first(&notifier->waiting);
}

/**
 * @funcname __libc_notifier_check
 *
 * @description
 * Tells whether the library can do what a struct sigevent asks for.
 *
 * @params
 * @table
 * @row{event, const struct sigevent *, [in] The structure.}
 * @row{attr, const pthread_attr_t *, [in] The attributes of the thread, or NULL
 *   if sigev_notify isn't SIGEV_THREAD.}
 * @endtable
 *
 * @return true if it can, false if not.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{result, bool, The value to return}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_NOTIFIER___LIBC_NOTIFIER_CHECK_01}: If @p event asks for a
 *   signal, and its number is that of a signal, @p{__libc_notifier_check()}
 *   shall return true.
 *   @traced_from{SRQ_LIBC_TIMER_005, SRQ_LIBC_MQ_021}
 *   @traces_to{LLRQ_LIBC_NOTIFIER___LIBC_NOTIFIER_CHECK_01}
 * - @hlrid{HLRQ_LIBC_NOTIFIER___LIBC_NOTIFIER_CHECK_02}: If @p event asks for a
 *   signal, and no signal has its number, @p{__libc_notifier_check()} shall
 *   return false.
 *   @traced_from{SRQ_LIBC_TIMER_005, SRQ_LIBC_MQ_021}
 *   @traces_to{LLRQ_LIBC_NOTIFIER___LIBC_NOTIFIER_CHECK_01}
 * - @hlrid{HLRQ_LIBC_NOTIFIER___LIBC_NOTIFIER_CHECK_03}: If @p event asks for
 *   the call of a function, has one, and @p attr is initialized,
 *   @p{__libc_notifier_check()} shall return true.
 *   @traced_from{SRQ_LIBC_TIMER_006, SRQ_LIBC_MQ_022}
 *   @traces_to{LLRQ_LIBC_NOTIFIER___LIBC_NOTIFIER_CHECK_02}
 * - @hlrid{HLRQ_LIBC_NOTIFIER___LIBC_NOTIFIER_CHECK_04}: If @p event asks for
 *   the call of a function, and has none or @p attr is not initialized,
 *   @p{__libc_notifier_check()} shall return false.
 *   @traced_from{SRQ_LIBC_TIMER_006, SRQ_LIBC_MQ_022}
 *   @traces_to{LLRQ_LIBC_NOTIFIER___LIBC_NOTIFIER_CHECK_03}
 * - @hlrid{HLRQ_LIBC_NOTIFIER___LIBC_NOTIFIER_CHECK_05}: If @p event asks that
 *   nobody is told, @p{__libc_notifier_check()} shall return true.
 *   @traced_from{SRQ_LIBC_TIMER_007, SRQ_LIBC_MQ_023}
 *   @traces_to{LLRQ_LIBC_NOTIFIER___LIBC_NOTIFIER_CHECK_04}
 * - @hlrid{HLRQ_LIBC_NOTIFIER___LIBC_NOTIFIER_CHECK_06}: If @p event asks for
 *   another way, @p{__libc_notifier_check()} shall return false.
 *   @traced_from{SRQ_LIBC_TIMER_005, SRQ_LIBC_MQ_021}
 *   @traces_to{LLRQ_LIBC_NOTIFIER___LIBC_NOTIFIER_CHECK_05}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_NOTIFIER___LIBC_NOTIFIER_CHECK_01}: If @p sigev_notify of
 *   @p event is @p{SIGEV_SIGNAL}, @p{__libc_notifier_check()} shall return the
 *   result of @p{__libc_is_signal()} for its @p{sigev_signo}.
 *   @traced_from{HLRQ_LIBC_NOTIFIER___LIBC_NOTIFIER_CHECK_01,
 *     HLRQ_LIBC_NOTIFIER___LIBC_NOTIFIER_CHECK_02}
 * - @llrid{LLRQ_LIBC_NOTIFIER___LIBC_NOTIFIER_CHECK_02}: If @p sigev_notify is
 *   @p{SIGEV_THREAD}, @p sigev_notify_function is not NULL, and @p{__state} of
 *   @p attr is @p{PTHREAD_ATTR_VALID}, @p{__libc_notifier_check()} shall return
 *   true.
 *   @traced_from{HLRQ_LIBC_NOTIFIER___LIBC_NOTIFIER_CHECK_03}
 * - @llrid{LLRQ_LIBC_NOTIFIER___LIBC_NOTIFIER_CHECK_03}: If @p sigev_notify is
 *   @p{SIGEV_THREAD}, and @p sigev_notify_function is NULL or @p{__state} of
 *   @p attr is another number, @p{__libc_notifier_check()} shall return false.
 *   @traced_from{HLRQ_LIBC_NOTIFIER___LIBC_NOTIFIER_CHECK_04}
 * - @llrid{LLRQ_LIBC_NOTIFIER___LIBC_NOTIFIER_CHECK_04}: If @p sigev_notify is
 *   @p{SIGEV_NONE}, @p{__libc_notifier_check()} shall return true.
 *   @traced_from{HLRQ_LIBC_NOTIFIER___LIBC_NOTIFIER_CHECK_05}
 * - @llrid{LLRQ_LIBC_NOTIFIER___LIBC_NOTIFIER_CHECK_05}: If @p sigev_notify is
 *   none of the three, @p{__libc_notifier_check()} shall return false.
 *   @traced_from{HLRQ_LIBC_NOTIFIER___LIBC_NOTIFIER_CHECK_06}
 *
 * @design
 * 1. If @p{event->sigev_notify} is equal to @p{SIGEV_SIGNAL}:
 *    @llrref{LLRQ_LIBC_NOTIFIER___LIBC_NOTIFIER_CHECK_01}
 *    1. Set @p result to @p{__libc_is_signal(event->sigev_signo)}.
 * 2. Otherwise, if @p{event->sigev_notify} is equal to @p{SIGEV_THREAD}:
 *    @llrref{LLRQ_LIBC_NOTIFIER___LIBC_NOTIFIER_CHECK_02},
 *    @llrref{LLRQ_LIBC_NOTIFIER___LIBC_NOTIFIER_CHECK_03}
 *    1. Set @p result to whether @p{event->sigev_notify_function} is not NULL
 *       and @p{attr->__state} is equal to @p{PTHREAD_ATTR_VALID}.
 * 3. Otherwise: @llrref{LLRQ_LIBC_NOTIFIER___LIBC_NOTIFIER_CHECK_04},
 *    @llrref{LLRQ_LIBC_NOTIFIER___LIBC_NOTIFIER_CHECK_05}
 *    1. Set @p result to whether @p{event->sigev_notify} is equal to
 *       @p{SIGEV_NONE}.
 * 4. Return @p result. @llrref{LLRQ_LIBC_NOTIFIER___LIBC_NOTIFIER_CHECK_01},
 *    @llrref{LLRQ_LIBC_NOTIFIER___LIBC_NOTIFIER_CHECK_02},
 *    @llrref{LLRQ_LIBC_NOTIFIER___LIBC_NOTIFIER_CHECK_03},
 *    @llrref{LLRQ_LIBC_NOTIFIER___LIBC_NOTIFIER_CHECK_04},
 *    @llrref{LLRQ_LIBC_NOTIFIER___LIBC_NOTIFIER_CHECK_05}
 *
 * @calls
 * - `__libc_is_signal()`
 */
bool __libc_notifier_check(const struct sigevent *event,
                           const pthread_attr_t *attr)
{
    bool result = false;

    if (event->sigev_notify == SIGEV_SIGNAL) {
        result = __libc_is_signal(event->sigev_signo);
    } else if (event->sigev_notify == SIGEV_THREAD) {
        result = (event->sigev_notify_function != NULL) &&
                 (attr->__state == PTHREAD_ATTR_VALID);
    } else {
        result = event->sigev_notify == SIGEV_NONE;
    }

    return result;
}

/**
 * @funcname __libc_notifier_attr
 *
 * @description
 * Gives the attributes of the thread that a struct sigevent asks for. They are
 * copied, so that the application can change its own ones.
 *
 * @params
 * @table
 * @row{event, const struct sigevent *, [in] The structure.}
 * @row{attr, pthread_attr_t *, [out] Where the attributes are stored, if it
 *   asks for a thread.}
 * @endtable
 *
 * @return attr, or NULL if sigev_notify isn't SIGEV_THREAD.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{result, const pthread_attr_t *, The address to return}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_NOTIFIER___LIBC_NOTIFIER_ATTR_01}: If @p event asks for
 *   the call of a function and has attributes, @p{__libc_notifier_attr()} shall
 *   copy them to @p attr and return @p{attr}.
 *   @traced_from{SRQ_LIBC_TIMER_006, SRQ_LIBC_MQ_022}
 *   @traces_to{LLRQ_LIBC_NOTIFIER___LIBC_NOTIFIER_ATTR_01}
 * - @hlrid{HLRQ_LIBC_NOTIFIER___LIBC_NOTIFIER_ATTR_02}: If @p event asks for
 *   the call of a function and has no attributes, @p{__libc_notifier_attr()}
 *   shall store the default attributes at @p attr and return @p{attr}.
 *   @traced_from{SRQ_LIBC_TIMER_006, SRQ_LIBC_MQ_022}
 *   @traces_to{LLRQ_LIBC_NOTIFIER___LIBC_NOTIFIER_ATTR_02}
 * - @hlrid{HLRQ_LIBC_NOTIFIER___LIBC_NOTIFIER_ATTR_03}: If @p event does not
 *   ask for the call of a function, @p{__libc_notifier_attr()} shall return
 *   NULL.
 *   @traced_from{SRQ_LIBC_TIMER_005, SRQ_LIBC_TIMER_007, SRQ_LIBC_MQ_021,
 *     SRQ_LIBC_MQ_023}
 *   @traces_to{LLRQ_LIBC_NOTIFIER___LIBC_NOTIFIER_ATTR_03}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_NOTIFIER___LIBC_NOTIFIER_ATTR_01}: If @p sigev_notify of
 *   @p event is @p{SIGEV_THREAD} and its @p sigev_notify_attributes is not
 *   NULL, @p{__libc_notifier_attr()} shall copy the attributes there to @p attr
 *   and return @p{attr}.
 *   @traced_from{HLRQ_LIBC_NOTIFIER___LIBC_NOTIFIER_ATTR_01}
 * - @llrid{LLRQ_LIBC_NOTIFIER___LIBC_NOTIFIER_ATTR_02}: If @p sigev_notify is
 *   @p{SIGEV_THREAD} and @p sigev_notify_attributes is NULL,
 *   @p{__libc_notifier_attr()} shall call @p pthread_attr_init() once with
 *   @p attr and return @p{attr}.
 *   @traced_from{HLRQ_LIBC_NOTIFIER___LIBC_NOTIFIER_ATTR_02}
 * - @llrid{LLRQ_LIBC_NOTIFIER___LIBC_NOTIFIER_ATTR_03}: If @p sigev_notify is
 *   not @p{SIGEV_THREAD}, @p{__libc_notifier_attr()} shall return NULL and
 *   leave @p attr as it is.
 *   @traced_from{HLRQ_LIBC_NOTIFIER___LIBC_NOTIFIER_ATTR_03}
 *
 * @design
 * 1. Set @p result to NULL. @llrref{LLRQ_LIBC_NOTIFIER___LIBC_NOTIFIER_ATTR_03}
 * 2. If @p{event->sigev_notify} is equal to @p{SIGEV_THREAD}:
 *    @llrref{LLRQ_LIBC_NOTIFIER___LIBC_NOTIFIER_ATTR_01},
 *    @llrref{LLRQ_LIBC_NOTIFIER___LIBC_NOTIFIER_ATTR_02},
 *    @llrref{LLRQ_LIBC_NOTIFIER___LIBC_NOTIFIER_ATTR_03}
 *    1. If @p{event->sigev_notify_attributes} is NULL:
 *       @llrref{LLRQ_LIBC_NOTIFIER___LIBC_NOTIFIER_ATTR_02}
 *       1. Call @p pthread_attr_init() with the argument @p attr, and discard
 *          the result.
 *    2. Otherwise: @llrref{LLRQ_LIBC_NOTIFIER___LIBC_NOTIFIER_ATTR_01}
 *       1. Set the attributes at @p attr to those at
 *          @p{event->sigev_notify_attributes}.
 *    3. Set @p result to @p attr.
 *       @llrref{LLRQ_LIBC_NOTIFIER___LIBC_NOTIFIER_ATTR_01},
 *       @llrref{LLRQ_LIBC_NOTIFIER___LIBC_NOTIFIER_ATTR_02}
 * 3. Return @p result. @llrref{LLRQ_LIBC_NOTIFIER___LIBC_NOTIFIER_ATTR_01},
 *    @llrref{LLRQ_LIBC_NOTIFIER___LIBC_NOTIFIER_ATTR_02},
 *    @llrref{LLRQ_LIBC_NOTIFIER___LIBC_NOTIFIER_ATTR_03}
 *
 * @calls
 * - pthread_attr_init()
 */
const pthread_attr_t *__libc_notifier_attr(const struct sigevent *event,
                                           pthread_attr_t *attr)
{
    const pthread_attr_t *result = NULL;

    if (event->sigev_notify == SIGEV_THREAD) {
        if (event->sigev_notify_attributes == NULL) {
            (void) pthread_attr_init(attr);
        } else {
            *attr = *event->sigev_notify_attributes;
        }
        result = attr;
    }

    return result;
}
