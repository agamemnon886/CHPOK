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
 * Modified by Kirill Brazhnikov, 2027-01-01: after each call of a function, the
 * values that it has set for its thread go to their destructors.
 */

/*
	timer_create() and timer_delete() of libc.

	A timer with SIGEV_THREAD has a thread of its own, which calls the
	function for each expiration, one after the other. The standard wants a
	new thread for each one, but a partition can only have the threads for
	which its configuration has a place, and a thread that has ended keeps
	this place. The function can't tell the difference: it starts with the
	same environment each time.

	The thread stays with the timer when this is deleted, and serves the
	next one that needs the same stack.
*/

/*
	MISRA C:2025 Rule 21.5 deviation (this file): a timer sends signals.

	MISRA C:2025 Rule 21.10 deviation (this file): it is a part of the
	library that provides <time.h>.

	MISRA C:2025 Rule 21.12 deviation (this file): a function starts with
	the floating-point environment of a new thread.
*/

/**
 * @file
 * timer_create() and timer_delete(), and the threads that call the functions of
 * timers.
 */

#include <errno.h>
#include <fenv.h>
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
#include "../signal/signal_internal.h"
#include "timer_internal.h"

/**
 * @funcname take_call
 *
 * @description
 * Waits until the thread of a timer has to call its function, and takes this
 * call. The function and its value are read here, as the timer can be deleted
 * and created again while the function runs.
 *
 * @params
 * @table
 * @row{timer, __libc_timer_t *, [in,out] The timer.}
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
 * - @hlrid{HLRQ_LIBC_TIMER_CREATE_TAKE_CALL_01}: If a call waits, or as soon as
 *   one comes, @p take_call() shall take it, store the function and the value
 *   of the timer at @p function and @p value, and return true.
 *   @traced_from{SRQ_LIBC_TIMER_006}
 *   @traces_to{LLRQ_LIBC_TIMER_CREATE_TAKE_CALL_01,
 *     LLRQ_LIBC_TIMER_CREATE_TAKE_CALL_02}
 * - @hlrid{HLRQ_LIBC_TIMER_CREATE_TAKE_CALL_02}: If a signal interrupts the
 *   thread before that, @p take_call() shall return false after a function has
 *   handled it.
 *   @traced_from{SRQ_LIBC_TIMER_006}
 *   @traces_to{LLRQ_LIBC_TIMER_CREATE_TAKE_CALL_01,
 *     LLRQ_LIBC_TIMER_CREATE_TAKE_CALL_03}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_TIMER_CREATE_TAKE_CALL_01}: If and only if @p calls of
 *   @p timer is 0 at the start of the critical section
 *   @p{__libc_thread_section}, @p take_call() shall call @p{__libc_wait()} once
 *   with the address of @p waiting of @p timer, @p{CLOCK_MONOTONIC}, NULL and
 *   the address of a number that is 0.
 *   @traced_from{HLRQ_LIBC_TIMER_CREATE_TAKE_CALL_01,
 *     HLRQ_LIBC_TIMER_CREATE_TAKE_CALL_02}
 * - @llrid{LLRQ_LIBC_TIMER_CREATE_TAKE_CALL_02}: If @p calls of @p timer is
 *   greater than 0 then, @p take_call() shall decrement it, store @p function
 *   of @p timer at @p function and @p si_value of its @p info at @p value, and
 *   return true.
 *   @traced_from{HLRQ_LIBC_TIMER_CREATE_TAKE_CALL_01}
 * - @llrid{LLRQ_LIBC_TIMER_CREATE_TAKE_CALL_03}: If @p calls of @p timer is
 *   still 0 then, @p take_call() shall return false.
 *   @traced_from{HLRQ_LIBC_TIMER_CREATE_TAKE_CALL_02}
 *
 * @design
 * 1. Set @p result to false. @llrref{LLRQ_LIBC_TIMER_CREATE_TAKE_CALL_03}
 * 2. Set @p place to @p{0U}. @llrref{LLRQ_LIBC_TIMER_CREATE_TAKE_CALL_01}
 * 3. Call @p msection_enter() with the address of @p{__libc_thread_section}.
 *    @llrref{LLRQ_LIBC_TIMER_CREATE_TAKE_CALL_01}
 * 4. If @p{timer->calls} is equal to @p{0U}:
 *    @llrref{LLRQ_LIBC_TIMER_CREATE_TAKE_CALL_01}
 *    1. Call @p{__libc_wait()} with the arguments the address of
 *       @p{timer->waiting}, @p{CLOCK_MONOTONIC}, NULL and the address of
 *       @p place, and discard the result.
 * 5. If @p{timer->calls} is greater than @p{0U}:
 *    @llrref{LLRQ_LIBC_TIMER_CREATE_TAKE_CALL_02},
 *    @llrref{LLRQ_LIBC_TIMER_CREATE_TAKE_CALL_03}
 *    1. Decrement @p{timer->calls}.
 *       @llrref{LLRQ_LIBC_TIMER_CREATE_TAKE_CALL_02}
 *    2. Set the function at @p function to @p{timer->function}.
 *       @llrref{LLRQ_LIBC_TIMER_CREATE_TAKE_CALL_02}
 *    3. Set the value at @p value to @p{timer->info.si_value}.
 *       @llrref{LLRQ_LIBC_TIMER_CREATE_TAKE_CALL_02}
 *    4. Set @p result to true. @llrref{LLRQ_LIBC_TIMER_CREATE_TAKE_CALL_02}
 * 6. Call @p msection_leave() with the address of @p{__libc_thread_section}.
 *    @llrref{LLRQ_LIBC_TIMER_CREATE_TAKE_CALL_01}
 * 7. Return @p result. @llrref{LLRQ_LIBC_TIMER_CREATE_TAKE_CALL_02},
 *    @llrref{LLRQ_LIBC_TIMER_CREATE_TAKE_CALL_03}
 *
 * @calls
 * - msection_enter()
 * - `__libc_wait()`
 * - msection_leave()
 */
static bool take_call(__libc_timer_t *timer, __libc_notify_fn_t *function,
                      union sigval *value)
{
    bool result = false;
    uint64_t place = 0U;

    msection_enter(&__libc_thread_section);
    if (timer->calls == 0U) {
        (void) __libc_wait(&timer->waiting, CLOCK_MONOTONIC, NULL, &place);
    }
    if (timer->calls > 0U) {
        timer->calls--;
        *function = timer->function;
        *value = timer->info.si_value;
        result = true;
    }
    msection_leave(&__libc_thread_section);

    return result;
}

/**
 * @funcname call_function
 *
 * @description
 * The thread of a timer. It calls the function of the timer for each
 * expiration, one call after the other, and never ends. Each call starts with
 * the floating-point environment of a new thread, whatever the last one has
 * left, and without the values that the last one has set for the keys: they go
 * to their destructors when the function returns.
 *
 * @params
 * @table
 * @row{arg, void *, [in,out] The timer.}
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
 * @row{self, const __libc_thread_t *, What libc keeps for the calling thread}
 * @row{timer, __libc_timer_t *, The timer}
 * @row{value, union sigval, The argument of the function}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_TIMER_CREATE_CALL_FUNCTION_01}: @p call_function() shall
 *   call the function of the timer once for each call that waits, with the
 *   value of the timer.
 *   @traced_from{SRQ_LIBC_TIMER_006}
 *   @traces_to{LLRQ_LIBC_TIMER_CREATE_CALL_FUNCTION_01}
 * - @hlrid{HLRQ_LIBC_TIMER_CREATE_CALL_FUNCTION_02}: @p call_function() shall
 *   give each call the floating-point environment with which the thread was
 *   created.
 *   @traced_from{SRQ_LIBC_TIMER_006}
 *   @traces_to{LLRQ_LIBC_TIMER_CREATE_CALL_FUNCTION_02}
 * - @hlrid{HLRQ_LIBC_TIMER_CREATE_CALL_FUNCTION_03}: After each call,
 *   @p call_function() shall give each value that the thread has for a key with
 *   a destructor to this destructor, and let the next call begin without
 *   values.
 *   @traced_from{SRQ_LIBC_TIMER_006, SRQ_LIBC_PTHREAD_059}
 *   @traces_to{LLRQ_LIBC_TIMER_CREATE_CALL_FUNCTION_03}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_TIMER_CREATE_CALL_FUNCTION_01}: If @p take_call() returns
 *   true, @p call_function() shall call the function that it has given once
 *   with the value that it has given; if not, only @p take_call() again.
 *   @traced_from{HLRQ_LIBC_TIMER_CREATE_CALL_FUNCTION_01}
 * - @llrid{LLRQ_LIBC_TIMER_CREATE_CALL_FUNCTION_02}: Before each call,
 *   @p call_function() shall call @p fesetenv() once with the address of
 *   @p environment of the calling thread.
 *   @traced_from{HLRQ_LIBC_TIMER_CREATE_CALL_FUNCTION_02}
 * - @llrid{LLRQ_LIBC_TIMER_CREATE_CALL_FUNCTION_03}: After each call,
 *   @p call_function() shall call @p{__libc_values_end()} once.
 *   @traced_from{HLRQ_LIBC_TIMER_CREATE_CALL_FUNCTION_03}
 *
 * @design
 * 1. Set @p self to the address of
 *    @p{posix_config_threads[kshd.current_thread_id]}.
 *    @llrref{LLRQ_LIBC_TIMER_CREATE_CALL_FUNCTION_02}
 * 2. Set @p timer to @p arg. @llrref{LLRQ_LIBC_TIMER_CREATE_CALL_FUNCTION_01}
 * 3. Repeat forever: @llrref{LLRQ_LIBC_TIMER_CREATE_CALL_FUNCTION_01}
 *    1. If @p{take_call(timer, &function, &value)} is true:
 *       1. Call @p fesetenv() with the address of @p{self->environment}, and
 *          discard the result. @llrref{LLRQ_LIBC_TIMER_CREATE_CALL_FUNCTION_02}
 *       2. Call the function @p function with the argument @p value.
 *          @llrref{LLRQ_LIBC_TIMER_CREATE_CALL_FUNCTION_01}
 *       3. Call @p{__libc_values_end()}.
 *          @llrref{LLRQ_LIBC_TIMER_CREATE_CALL_FUNCTION_03}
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
    __libc_timer_t *timer = arg;

    for (;;) {
        __libc_notify_fn_t function;
        union sigval value;

        if (take_call(timer, &function, &value)) {
            (void) fesetenv(&self->environment);
            function(value);
            __libc_values_end();
        }
    }
}

/**
 * @funcname fitness
 *
 * @description
 * Tells how well a timer fits a new use. One that already has a thread is kept
 * for a use that needs a thread, and a use that needs none takes it last. A
 * thread can't change its stack: with another one, the timer doesn't fit.
 *
 * @params
 * @table
 * @row{timer, const __libc_timer_t *, [in] The timer.}
 * @row{attr, const pthread_attr_t *, [in] The attributes of its thread, or NULL
 *   if it needs none.}
 * @endtable
 *
 * @return 0 if it doesn't fit, 1 if it does, 2 if it fits best.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{is_free, const bool, Whether nobody uses the timer}
 * @row{result, uint32_t, The number to return}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_TIMER_CREATE_FITNESS_01}: If the timer is used,
 *   @p fitness() shall return 0.
 *   @traced_from{SRQ_LIBC_TIMER_004}
 *   @traces_to{LLRQ_LIBC_TIMER_CREATE_FITNESS_01}
 * - @hlrid{HLRQ_LIBC_TIMER_CREATE_FITNESS_02}: If the timer is free and has a
 *   thread with another stack than @p attr, which is not NULL, @p fitness()
 *   shall return 0.
 *   @traced_from{SRQ_LIBC_TIMER_006}
 *   @traces_to{LLRQ_LIBC_TIMER_CREATE_FITNESS_02}
 * - @hlrid{HLRQ_LIBC_TIMER_CREATE_FITNESS_03}: If the timer is free, and it has
 *   a thread although @p attr is NULL, or no thread although @p attr is not
 *   NULL, @p fitness() shall return 1.
 *   @traced_from{SRQ_LIBC_TIMER_004, SRQ_LIBC_TIMER_006}
 *   @traces_to{LLRQ_LIBC_TIMER_CREATE_FITNESS_03,
 *     LLRQ_LIBC_TIMER_CREATE_FITNESS_04}
 * - @hlrid{HLRQ_LIBC_TIMER_CREATE_FITNESS_04}: If the timer is free, and it has
 *   no thread and @p attr is NULL, or a thread with the stack of @p attr,
 *   @p fitness() shall return 2.
 *   @traced_from{SRQ_LIBC_TIMER_004, SRQ_LIBC_TIMER_006}
 *   @traces_to{LLRQ_LIBC_TIMER_CREATE_FITNESS_05,
 *     LLRQ_LIBC_TIMER_CREATE_FITNESS_06}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_TIMER_CREATE_FITNESS_01}: If @p is_used of @p timer is
 *   true, @p fitness() shall return 0.
 *   @traced_from{HLRQ_LIBC_TIMER_CREATE_FITNESS_01}
 * - @llrid{LLRQ_LIBC_TIMER_CREATE_FITNESS_02}: If @p is_used is false,
 *   @p thread of @p timer is not @p{PTHREAD_ID_NONE}, @p attr is not NULL, and
 *   @p stack or @p stack_size of @p timer is not that of @p{attr}, @p fitness()
 *   shall return 0.
 *   @traced_from{HLRQ_LIBC_TIMER_CREATE_FITNESS_02}
 * - @llrid{LLRQ_LIBC_TIMER_CREATE_FITNESS_03}: If @p is_used is false,
 *   @p thread is @p{PTHREAD_ID_NONE} and @p attr is not NULL, @p fitness()
 *   shall return 1.
 *   @traced_from{HLRQ_LIBC_TIMER_CREATE_FITNESS_03}
 * - @llrid{LLRQ_LIBC_TIMER_CREATE_FITNESS_04}: If @p is_used is false,
 *   @p thread is not @p{PTHREAD_ID_NONE} and @p attr is NULL, @p fitness()
 *   shall return 1.
 *   @traced_from{HLRQ_LIBC_TIMER_CREATE_FITNESS_03}
 * - @llrid{LLRQ_LIBC_TIMER_CREATE_FITNESS_05}: If @p is_used is false,
 *   @p thread is @p{PTHREAD_ID_NONE} and @p attr is NULL, @p fitness() shall
 *   return 2.
 *   @traced_from{HLRQ_LIBC_TIMER_CREATE_FITNESS_04}
 * - @llrid{LLRQ_LIBC_TIMER_CREATE_FITNESS_06}: If @p is_used is false,
 *   @p thread is not @p{PTHREAD_ID_NONE}, @p attr is not NULL, and @p stack and
 *   @p stack_size of @p timer are those of @p{attr}, @p fitness() shall return
 *   2.
 *   @traced_from{HLRQ_LIBC_TIMER_CREATE_FITNESS_04}
 *
 * @design
 * 1. Set @p is_free to whether @p{timer->is_used} is false.
 *    @llrref{LLRQ_LIBC_TIMER_CREATE_FITNESS_01}
 * 2. Set @p result to @p{0U}. @llrref{LLRQ_LIBC_TIMER_CREATE_FITNESS_01},
 *    @llrref{LLRQ_LIBC_TIMER_CREATE_FITNESS_02}
 * 3. If @p is_free is true and @p{timer->thread} is equal to
 *    @p{PTHREAD_ID_NONE}: @llrref{LLRQ_LIBC_TIMER_CREATE_FITNESS_01},
 *    @llrref{LLRQ_LIBC_TIMER_CREATE_FITNESS_03},
 *    @llrref{LLRQ_LIBC_TIMER_CREATE_FITNESS_05}
 *    1. Set @p result to @p{1U}. @llrref{LLRQ_LIBC_TIMER_CREATE_FITNESS_03}
 *    2. If @p attr is NULL: @llrref{LLRQ_LIBC_TIMER_CREATE_FITNESS_05}
 *       1. Set @p result to @p{2U}.
 * 4. Otherwise, if @p is_free is true and @p attr is NULL:
 *    @llrref{LLRQ_LIBC_TIMER_CREATE_FITNESS_04}
 *    1. Set @p result to @p{1U}.
 * 5. Otherwise, if @p is_free is true, @p{timer->stack} is equal to
 *    @p{attr->__stackaddr} and @p{timer->stack_size} is equal to
 *    @p{attr->__stacksize}: @llrref{LLRQ_LIBC_TIMER_CREATE_FITNESS_02},
 *    @llrref{LLRQ_LIBC_TIMER_CREATE_FITNESS_06}
 *    1. Set @p result to @p{2U}. @llrref{LLRQ_LIBC_TIMER_CREATE_FITNESS_06}
 * 6. Return @p result. @llrref{LLRQ_LIBC_TIMER_CREATE_FITNESS_01},
 *    @llrref{LLRQ_LIBC_TIMER_CREATE_FITNESS_02},
 *    @llrref{LLRQ_LIBC_TIMER_CREATE_FITNESS_03},
 *    @llrref{LLRQ_LIBC_TIMER_CREATE_FITNESS_04},
 *    @llrref{LLRQ_LIBC_TIMER_CREATE_FITNESS_05},
 *    @llrref{LLRQ_LIBC_TIMER_CREATE_FITNESS_06}
 *
 * @calls
 * None.
 */
static uint32_t fitness(const __libc_timer_t *timer, const pthread_attr_t *attr)
{
    const bool is_free = !timer->is_used;
    uint32_t result = 0U;

    if (is_free && (timer->thread == PTHREAD_ID_NONE)) {
        result = 1U;
        if (attr == NULL) {
            result = 2U;
        }
    } else if (is_free && (attr == NULL)) {
        result = 1U;
    } else if (is_free && (timer->stack == attr->__stackaddr) &&
               (timer->stack_size == attr->__stacksize)) {
        result = 2U;
    } else {
        // It is used, or its thread has another stack.
    }

    return result;
}

/**
 * @funcname take_timer
 *
 * @description
 * Takes a timer that nobody uses, the one that fits best, and disarms it. The
 * first timer is that of alarm().
 *
 * @params
 * @table
 * @row{attr, const pthread_attr_t *, [in] The attributes of its thread, or NULL
 *   if it needs none.}
 * @endtable
 *
 * @return The timer, or NULL if none fits.
 *
 * @globals
 * @table
 * @row{posix_config_timers, __libc_timer_t[], The timers of the partition}
 * @row{posix_config_timers_n, const uint32_t, How many there are}
 * @row{__libc_thread_section, msection_t, The critical section of the threads
 *   and of what they wait for}
 * @endtable
 *
 * @locals
 * @table
 * @row{best, __libc_timer_t *, The timer that fits best}
 * @row{best_fitness, uint32_t, How well it fits}
 * @row{found, const uint32_t, How well a timer fits}
 * @row{i, uint32_t, The index of a timer}
 * @row{number, uint32_t, The index of the timer that fits best plus 1}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_TIMER_CREATE_TAKE_TIMER_01}: If a free timer fits @p attr,
 *   @p take_timer() shall return the one that fits best, disarmed, without a
 *   period, overruns and calls, and with another ID than it had before.
 *   @traced_from{SRQ_LIBC_TIMER_004}
 *   @traces_to{LLRQ_LIBC_TIMER_CREATE_TAKE_TIMER_01,
 *     LLRQ_LIBC_TIMER_CREATE_TAKE_TIMER_02}
 * - @hlrid{HLRQ_LIBC_TIMER_CREATE_TAKE_TIMER_02}: If no free timer fits
 *   @p attr, @p take_timer() shall return NULL.
 *   @traced_from{SRQ_LIBC_TIMER_004, SRQ_LIBC_TIMER_006}
 *   @traces_to{LLRQ_LIBC_TIMER_CREATE_TAKE_TIMER_03}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_TIMER_CREATE_TAKE_TIMER_01}: Of the timers from 1 to
 *   @p{posix_config_timers_n} minus 1, @p take_timer() shall return the one for
 *   which @p fitness() gives the greatest number for @p attr, and of several
 *   the first, if this number is not 0.
 *   @traced_from{HLRQ_LIBC_TIMER_CREATE_TAKE_TIMER_01}
 * - @llrid{LLRQ_LIBC_TIMER_CREATE_TAKE_TIMER_02}: If there is such a timer,
 *   @p take_timer() shall, in the critical section @p{__libc_thread_section},
 *   set its @p is_used to true, its @p uses to @p uses modulo
 *   @p{TIMER_USES_MAX} plus 1, and its @p expiry, @p period, @p overruns,
 *   @p delivered and @p calls to 0, and store its index plus 1 in @p{__timer}
 *   of its @p{info}.
 *   @traced_from{HLRQ_LIBC_TIMER_CREATE_TAKE_TIMER_01}
 * - @llrid{LLRQ_LIBC_TIMER_CREATE_TAKE_TIMER_03}: If @p fitness() gives 0 for
 *   each of these timers, @p take_timer() shall return NULL.
 *   @traced_from{HLRQ_LIBC_TIMER_CREATE_TAKE_TIMER_02}
 *
 * @design
 * 1. Set @p best to NULL. @llrref{LLRQ_LIBC_TIMER_CREATE_TAKE_TIMER_03}
 * 2. Set @p best_fitness to @p{0U}.
 *    @llrref{LLRQ_LIBC_TIMER_CREATE_TAKE_TIMER_01},
 *    @llrref{LLRQ_LIBC_TIMER_CREATE_TAKE_TIMER_03}
 * 3. Set @p number to @p{0U}. @llrref{LLRQ_LIBC_TIMER_CREATE_TAKE_TIMER_02}
 * 4. Call @p msection_enter() with the address of @p{__libc_thread_section}.
 *    @llrref{LLRQ_LIBC_TIMER_CREATE_TAKE_TIMER_02}
 * 5. Set @p i to @p{1U}; then while @p i is less than
 *    @p{posix_config_timers_n}, repeat (after each pass: increment @p i):
 *    @llrref{LLRQ_LIBC_TIMER_CREATE_TAKE_TIMER_01},
 *    @llrref{LLRQ_LIBC_TIMER_CREATE_TAKE_TIMER_03}
 *    1. Set @p found to @p{fitness(&posix_config_timers[i], attr)}.
 *    2. If @p found is greater than @p best_fitness:
 *       @llrref{LLRQ_LIBC_TIMER_CREATE_TAKE_TIMER_01}
 *       1. Set @p best to the address of @p{posix_config_timers[i]}.
 *       2. Set @p best_fitness to @p found.
 *       3. Set @p number to @p{i + 1U}.
 * 6. If @p best is not NULL: @llrref{LLRQ_LIBC_TIMER_CREATE_TAKE_TIMER_02}
 *    1. Set @p{best->is_used} to true.
 *    2. Set @p{best->uses} to @p{(best->uses % TIMER_USES_MAX) + 1U}.
 *    3. Set @p{best->expiry} to @p 0.
 *    4. Set @p{best->period} to @p 0.
 *    5. Set @p{best->overruns} to @p 0.
 *    6. Set @p{best->delivered} to @p 0.
 *    7. Set @p{best->calls} to @p{0U}.
 *    8. Set @p{best->info.__timer} to @p number.
 * 7. Call @p msection_leave() with the address of @p{__libc_thread_section}.
 *    @llrref{LLRQ_LIBC_TIMER_CREATE_TAKE_TIMER_02}
 * 8. Return @p best. @llrref{LLRQ_LIBC_TIMER_CREATE_TAKE_TIMER_01},
 *    @llrref{LLRQ_LIBC_TIMER_CREATE_TAKE_TIMER_03}
 *
 * @calls
 * - msection_enter()
 * - fitness()
 * - msection_leave()
 */
static __libc_timer_t *take_timer(const pthread_attr_t *attr)
{
    __libc_timer_t *best = NULL;
    uint32_t best_fitness = 0U;
    uint32_t number = 0U;

    msection_enter(&__libc_thread_section);
    // The first one is that of alarm().
    for (uint32_t i = 1U; i < posix_config_timers_n; i++) {
        const uint32_t found = fitness(&posix_config_timers[i], attr);

        if (found > best_fitness) {
            best = &posix_config_timers[i];
            best_fitness = found;
            number = i + 1U;
        }
    }
    if (best != NULL) {
        best->is_used = true;
        best->uses = (best->uses % TIMER_USES_MAX) + 1U;
        best->expiry = 0;
        best->period = 0;
        best->overruns = 0;
        best->delivered = 0;
        best->calls = 0U;
        best->info.__timer = number;
    }
    msection_leave(&__libc_thread_section);

    return best;
}

/**
 * @funcname provide_thread
 *
 * @description
 * Gives a timer a thread for its function: a new one, or the one that it has
 * from an earlier use. This one then gets what a new thread would have: the
 * policy and the priority of the attributes, or those of the calling thread,
 * the signals that the calling thread blocks, and its floating-point
 * environment.
 *
 * A new thread counts as one of the threads of the application (Threads in
 * config.xml).
 *
 * @params
 * @table
 * @row{timer, __libc_timer_t *, [in,out] The timer.}
 * @row{attr, const pthread_attr_t *, [in] The attributes. They have the stack
 *   of the thread, if there is one.}
 * @endtable
 *
 * @return 0; EAGAIN if the partition can have no other thread; EINVAL if a
 *         thread can't have these attributes.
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
 * - @hlrid{HLRQ_LIBC_TIMER_CREATE_PROVIDE_THREAD_01}: If the timer has no
 *   thread and the partition can have another one, @p provide_thread() shall
 *   create it with the attributes at @p attr, and return 0.
 *   @traced_from{SRQ_LIBC_TIMER_006}
 *   @traces_to{LLRQ_LIBC_TIMER_CREATE_PROVIDE_THREAD_01}
 * - @hlrid{HLRQ_LIBC_TIMER_CREATE_PROVIDE_THREAD_02}: If the timer has no
 *   thread and none can be created, @p provide_thread() shall return the error
 *   of @p pthread_create().
 *   @traced_from{SRQ_LIBC_TIMER_006}
 *   @traces_to{LLRQ_LIBC_TIMER_CREATE_PROVIDE_THREAD_02}
 * - @hlrid{HLRQ_LIBC_TIMER_CREATE_PROVIDE_THREAD_03}: If the timer has a
 *   thread, @p provide_thread() shall give it the policy and the priority of
 *   @p attr, or of the calling thread if @p attr inherits them, and return 0.
 *   @traced_from{SRQ_LIBC_TIMER_006}
 *   @traces_to{LLRQ_LIBC_TIMER_CREATE_PROVIDE_THREAD_03,
 *     LLRQ_LIBC_TIMER_CREATE_PROVIDE_THREAD_04}
 * - @hlrid{HLRQ_LIBC_TIMER_CREATE_PROVIDE_THREAD_04}: If the timer has a
 *   thread, @p provide_thread() shall give it the blocked signals and the
 *   floating-point environment of the calling thread.
 *   @traced_from{SRQ_LIBC_TIMER_006}
 *   @traces_to{LLRQ_LIBC_TIMER_CREATE_PROVIDE_THREAD_05}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_TIMER_CREATE_PROVIDE_THREAD_01}: If @p thread of @p timer
 *   is @p{PTHREAD_ID_NONE} and @p pthread_create() returns 0 for the function
 *   @p call_function() with the argument @p timer and for @p attr,
 *   @p provide_thread() shall store the ID of the thread and the address and
 *   the size of the stack of @p attr in @p timer, and return 0.
 *   @traced_from{HLRQ_LIBC_TIMER_CREATE_PROVIDE_THREAD_01}
 * - @llrid{LLRQ_LIBC_TIMER_CREATE_PROVIDE_THREAD_02}: If @p thread is
 *   @p{PTHREAD_ID_NONE} and @p pthread_create() returns another number,
 *   @p provide_thread() shall leave @p timer as it is and return this number.
 *   @traced_from{HLRQ_LIBC_TIMER_CREATE_PROVIDE_THREAD_02}
 * - @llrid{LLRQ_LIBC_TIMER_CREATE_PROVIDE_THREAD_03}: If @p thread is not
 *   @p{PTHREAD_ID_NONE}, and @p{__inheritsched} of @p attr is not
 *   @p{PTHREAD_INHERIT_SCHED}, @p provide_thread() shall call
 *   @p pthread_setschedparam() once for this thread with the policy and the
 *   priority of @p attr, and return the result.
 *   @traced_from{HLRQ_LIBC_TIMER_CREATE_PROVIDE_THREAD_03}
 * - @llrid{LLRQ_LIBC_TIMER_CREATE_PROVIDE_THREAD_04}: If @p thread is not
 *   @p{PTHREAD_ID_NONE}, and @p{__inheritsched} of @p attr is
 *   @p{PTHREAD_INHERIT_SCHED}, @p provide_thread() shall call
 *   @p pthread_setschedparam() once for this thread with the policy and the
 *   priority that @p{__libc_thread_get_sched()} gives for the calling thread,
 *   and return the result.
 *   @traced_from{HLRQ_LIBC_TIMER_CREATE_PROVIDE_THREAD_03}
 * - @llrid{LLRQ_LIBC_TIMER_CREATE_PROVIDE_THREAD_05}: If @p thread is not
 *   @p{PTHREAD_ID_NONE}, @p provide_thread() shall then, in the critical
 *   section @p{__libc_thread_section}, which it leaves with
 *   @p{__libc_signal_leave()}, call @p fegetenv() for @p environment of this
 *   thread and set its @p blocked to that of the calling thread.
 *   @traced_from{HLRQ_LIBC_TIMER_CREATE_PROVIDE_THREAD_04}
 *
 * @design
 * 1. Set @p{thread.__id} to @p{timer->thread}.
 *    @llrref{LLRQ_LIBC_TIMER_CREATE_PROVIDE_THREAD_03}
 * 2. If @p{timer->thread} is equal to @p{PTHREAD_ID_NONE}:
 *    @llrref{LLRQ_LIBC_TIMER_CREATE_PROVIDE_THREAD_01},
 *    @llrref{LLRQ_LIBC_TIMER_CREATE_PROVIDE_THREAD_02}
 *    1. Set @p error to
 *       @p{pthread_create(&thread, attr, call_function, timer)}.
 *    2. If @p error is equal to @p{0}:
 *       @llrref{LLRQ_LIBC_TIMER_CREATE_PROVIDE_THREAD_01}
 *       1. Set @p{timer->thread} to @p{thread.__id}.
 *       2. Set @p{timer->stack} to @p{attr->__stackaddr}.
 *       3. Set @p{timer->stack_size} to @p{attr->__stacksize}.
 * 3. Otherwise: @llrref{LLRQ_LIBC_TIMER_CREATE_PROVIDE_THREAD_03},
 *    @llrref{LLRQ_LIBC_TIMER_CREATE_PROVIDE_THREAD_04},
 *    @llrref{LLRQ_LIBC_TIMER_CREATE_PROVIDE_THREAD_05}
 *    1. Set @p owner to the address of @p{posix_config_threads[timer->thread]}.
 *       @llrref{LLRQ_LIBC_TIMER_CREATE_PROVIDE_THREAD_05}
 *    2. Set @p{param.sched_priority} to @p{attr->__priority}.
 *       @llrref{LLRQ_LIBC_TIMER_CREATE_PROVIDE_THREAD_03}
 *    3. Set @p policy to @p{attr->__policy}.
 *       @llrref{LLRQ_LIBC_TIMER_CREATE_PROVIDE_THREAD_03}
 *    4. If @p{attr->__inheritsched} is equal to @p{PTHREAD_INHERIT_SCHED}:
 *       @llrref{LLRQ_LIBC_TIMER_CREATE_PROVIDE_THREAD_04}
 *       1. Call @p{__libc_thread_get_sched()} with the arguments
 *          @p{kshd.current_thread_id}, the address of @p policy and the address
 *          of @p{param.sched_priority}.
 *    5. Set @p error to @p{pthread_setschedparam(thread, policy, &param)}.
 *       @llrref{LLRQ_LIBC_TIMER_CREATE_PROVIDE_THREAD_03}
 *    6. Call @p msection_enter() with the address of @p{__libc_thread_section}.
 *       @llrref{LLRQ_LIBC_TIMER_CREATE_PROVIDE_THREAD_05}
 *    7. Call @p fegetenv() with the address of @p{owner->environment}, and
 *       discard the result. @llrref{LLRQ_LIBC_TIMER_CREATE_PROVIDE_THREAD_05}
 *    8. Set @p{owner->blocked} to
 *       @p{posix_config_threads[kshd.current_thread_id].blocked}.
 *       @llrref{LLRQ_LIBC_TIMER_CREATE_PROVIDE_THREAD_05}
 *    9. Call @p{__libc_signal_leave()}.
 *       @llrref{LLRQ_LIBC_TIMER_CREATE_PROVIDE_THREAD_05}
 * 4. Return @p error. @llrref{LLRQ_LIBC_TIMER_CREATE_PROVIDE_THREAD_01},
 *    @llrref{LLRQ_LIBC_TIMER_CREATE_PROVIDE_THREAD_02},
 *    @llrref{LLRQ_LIBC_TIMER_CREATE_PROVIDE_THREAD_03}
 *
 * @calls
 * - pthread_create()
 * - `__libc_thread_get_sched()`
 * - pthread_setschedparam()
 * - msection_enter()
 * - fegetenv()
 * - `__libc_signal_leave()`
 */
static int provide_thread(__libc_timer_t *timer, const pthread_attr_t *attr)
{
    pthread_t thread = { .__id = timer->thread };
    int error;

    if (timer->thread == PTHREAD_ID_NONE) {
        error = pthread_create(&thread, attr, call_function, timer);
        if (error == 0) {
            timer->thread = thread.__id;
            timer->stack = attr->__stackaddr;
            timer->stack_size = attr->__stacksize;
        }
    } else {
        __libc_thread_t *owner = &posix_config_threads[timer->thread];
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
 * @funcname is_event
 *
 * @description
 * Tells whether a timer can do what a struct sigevent asks for when it expires.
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
 * - @hlrid{HLRQ_LIBC_TIMER_CREATE_IS_EVENT_01}: If @p event asks for a signal,
 *   and its number is that of a signal, @p is_event() shall return true.
 *   @traced_from{SRQ_LIBC_TIMER_005}
 *   @traces_to{LLRQ_LIBC_TIMER_CREATE_IS_EVENT_01}
 * - @hlrid{HLRQ_LIBC_TIMER_CREATE_IS_EVENT_02}: If @p event asks for a signal,
 *   and no signal has its number, @p is_event() shall return false.
 *   @traced_from{SRQ_LIBC_TIMER_005}
 *   @traces_to{LLRQ_LIBC_TIMER_CREATE_IS_EVENT_01}
 * - @hlrid{HLRQ_LIBC_TIMER_CREATE_IS_EVENT_03}: If @p event asks for the call
 *   of a function, has one, and @p attr is initialized, @p is_event() shall
 *   return true.
 *   @traced_from{SRQ_LIBC_TIMER_006}
 *   @traces_to{LLRQ_LIBC_TIMER_CREATE_IS_EVENT_02}
 * - @hlrid{HLRQ_LIBC_TIMER_CREATE_IS_EVENT_04}: If @p event asks for the call
 *   of a function, and has none or @p attr is not initialized, @p is_event()
 *   shall return false.
 *   @traced_from{SRQ_LIBC_TIMER_006}
 *   @traces_to{LLRQ_LIBC_TIMER_CREATE_IS_EVENT_03}
 * - @hlrid{HLRQ_LIBC_TIMER_CREATE_IS_EVENT_05}: If @p event asks that nobody is
 *   told, @p is_event() shall return true.
 *   @traced_from{SRQ_LIBC_TIMER_007}
 *   @traces_to{LLRQ_LIBC_TIMER_CREATE_IS_EVENT_04}
 * - @hlrid{HLRQ_LIBC_TIMER_CREATE_IS_EVENT_06}: If @p event asks for another
 *   way, @p is_event() shall return false.
 *   @traced_from{SRQ_LIBC_TIMER_005}
 *   @traces_to{LLRQ_LIBC_TIMER_CREATE_IS_EVENT_05}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_TIMER_CREATE_IS_EVENT_01}: If @p sigev_notify of @p event
 *   is @p{SIGEV_SIGNAL}, @p is_event() shall return the result of
 *   @p{__libc_is_signal()} for its @p{sigev_signo}.
 *   @traced_from{HLRQ_LIBC_TIMER_CREATE_IS_EVENT_01,
 *     HLRQ_LIBC_TIMER_CREATE_IS_EVENT_02}
 * - @llrid{LLRQ_LIBC_TIMER_CREATE_IS_EVENT_02}: If @p sigev_notify is
 *   @p{SIGEV_THREAD}, @p sigev_notify_function is not NULL, and @p{__state} of
 *   @p attr is @p{PTHREAD_ATTR_VALID}, @p is_event() shall return true.
 *   @traced_from{HLRQ_LIBC_TIMER_CREATE_IS_EVENT_03}
 * - @llrid{LLRQ_LIBC_TIMER_CREATE_IS_EVENT_03}: If @p sigev_notify is
 *   @p{SIGEV_THREAD}, and @p sigev_notify_function is NULL or @p{__state} of
 *   @p attr is another number, @p is_event() shall return false.
 *   @traced_from{HLRQ_LIBC_TIMER_CREATE_IS_EVENT_04}
 * - @llrid{LLRQ_LIBC_TIMER_CREATE_IS_EVENT_04}: If @p sigev_notify is
 *   @p{SIGEV_NONE}, @p is_event() shall return true.
 *   @traced_from{HLRQ_LIBC_TIMER_CREATE_IS_EVENT_05}
 * - @llrid{LLRQ_LIBC_TIMER_CREATE_IS_EVENT_05}: If @p sigev_notify is none of
 *   the three, @p is_event() shall return false.
 *   @traced_from{HLRQ_LIBC_TIMER_CREATE_IS_EVENT_06}
 *
 * @design
 * 1. If @p{event->sigev_notify} is equal to @p{SIGEV_SIGNAL}:
 *    @llrref{LLRQ_LIBC_TIMER_CREATE_IS_EVENT_01}
 *    1. Set @p result to @p{__libc_is_signal(event->sigev_signo)}.
 * 2. Otherwise, if @p{event->sigev_notify} is equal to @p{SIGEV_THREAD}:
 *    @llrref{LLRQ_LIBC_TIMER_CREATE_IS_EVENT_02},
 *    @llrref{LLRQ_LIBC_TIMER_CREATE_IS_EVENT_03}
 *    1. Set @p result to whether @p{event->sigev_notify_function} is not NULL
 *       and @p{attr->__state} is equal to @p{PTHREAD_ATTR_VALID}.
 * 3. Otherwise: @llrref{LLRQ_LIBC_TIMER_CREATE_IS_EVENT_04},
 *    @llrref{LLRQ_LIBC_TIMER_CREATE_IS_EVENT_05}
 *    1. Set @p result to whether @p{event->sigev_notify} is equal to
 *       @p{SIGEV_NONE}.
 * 4. Return @p result. @llrref{LLRQ_LIBC_TIMER_CREATE_IS_EVENT_01},
 *    @llrref{LLRQ_LIBC_TIMER_CREATE_IS_EVENT_02},
 *    @llrref{LLRQ_LIBC_TIMER_CREATE_IS_EVENT_03},
 *    @llrref{LLRQ_LIBC_TIMER_CREATE_IS_EVENT_04},
 *    @llrref{LLRQ_LIBC_TIMER_CREATE_IS_EVENT_05}
 *
 * @calls
 * - `__libc_is_signal()`
 */
static bool is_event(const struct sigevent *event, const pthread_attr_t *attr)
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
 * @funcname timer_create
 *
 * @description
 * Creates a timer, which is disarmed (POSIX). A partition can have as many as
 * its configuration says (Timers in config.xml).
 *
 * With SIGEV_THREAD, the timer has a thread that calls the function. It is one
 * of the threads of the application (Threads in config.xml). If the timer is
 * deleted, the thread waits for another timer that needs the same stack.
 *
 * @params
 * @table
 * @row{clockid, clockid_t, [in] The clock: CLOCK_REALTIME or CLOCK_MONOTONIC.}
 * @row{evp, struct sigevent *, [in] What the timer does when it expires. NULL:
 *   it sends SIGALRM with its ID as the value.}
 * @row{timerid, timer_t *, [out] Where the ID is stored.}
 * @endtable
 *
 * @return 0, or -1 with errno set to EINVAL if there is no such clock or no
 *         such way to tell the expiration, ENOTSUP if the clock counts a
 *         processor time, or EAGAIN if there is no timer or no thread left.
 *
 * @globals
 * @table
 * @row{posix_config_timers, __libc_timer_t[], The timers of the partition}
 * @endtable
 *
 * @locals
 * @table
 * @row{attr, pthread_attr_t, The attributes of the thread}
 * @row{error, int, The error number, or 0}
 * @row{event, struct sigevent, What the timer does}
 * @row{id, timer_t, The ID}
 * @row{number, const unsigned int, The index of the timer plus 1}
 * @row{thread_attr, const pthread_attr_t *, The address of attr, or NULL if the
 *   timer needs no thread}
 * @row{timer, __libc_timer_t *, The timer}
 * @row{whole_id, const unsigned int, The ID, before it gets its type}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_TIMER_CREATE_TIMER_CREATE_01}: If a timer is left,
 *   @p clockid is @p{CLOCK_REALTIME} or @p{CLOCK_MONOTONIC}, and the timer can
 *   do what @p evp asks for, @p timer_create() shall create a disarmed timer
 *   that does this when it expires, store its ID at @p timerid, which no other
 *   timer has, and return 0.
 *   @traced_from{SRQ_LIBC_TIMER_004, SRQ_LIBC_TIMER_005, SRQ_LIBC_TIMER_006,
 *     SRQ_LIBC_TIMER_007}
 *   @traces_to{LLRQ_LIBC_TIMER_CREATE_TIMER_CREATE_03,
 *     LLRQ_LIBC_TIMER_CREATE_TIMER_CREATE_04,
 *     LLRQ_LIBC_TIMER_CREATE_TIMER_CREATE_07}
 * - @hlrid{HLRQ_LIBC_TIMER_CREATE_TIMER_CREATE_02}: If @p evp is NULL, the
 *   timer that @p timer_create() creates shall send @p{SIGALRM} with its ID as
 *   the value when it expires.
 *   @traced_from{SRQ_LIBC_TIMER_005}
 *   @traces_to{LLRQ_LIBC_TIMER_CREATE_TIMER_CREATE_05}
 * - @hlrid{HLRQ_LIBC_TIMER_CREATE_TIMER_CREATE_03}: If @p clockid is not a
 *   clock, @p timer_create() shall set @p errno to @p{EINVAL} and return -1.
 *   @traced_from{SRQ_LIBC_TIMER_004, SRQ_LIBC_ERRNO_003}
 *   @traces_to{LLRQ_LIBC_TIMER_CREATE_TIMER_CREATE_01}
 * - @hlrid{HLRQ_LIBC_TIMER_CREATE_TIMER_CREATE_04}: If @p clockid counts a
 *   processor time, @p timer_create() shall set @p errno to @p{ENOTSUP} and
 *   return -1.
 *   @traced_from{SRQ_LIBC_TIMER_004, SRQ_LIBC_ERRNO_003}
 *   @traces_to{LLRQ_LIBC_TIMER_CREATE_TIMER_CREATE_01}
 * - @hlrid{HLRQ_LIBC_TIMER_CREATE_TIMER_CREATE_05}: If the timer can't do what
 *   @p evp asks for, @p timer_create() shall set @p errno to @p{EINVAL} and
 *   return -1.
 *   @traced_from{SRQ_LIBC_TIMER_005, SRQ_LIBC_TIMER_006, SRQ_LIBC_ERRNO_003}
 *   @traces_to{LLRQ_LIBC_TIMER_CREATE_TIMER_CREATE_02}
 * - @hlrid{HLRQ_LIBC_TIMER_CREATE_TIMER_CREATE_06}: If the partition has no
 *   timer left that fits, or no thread for its function, @p timer_create()
 *   shall set @p errno to @p{EAGAIN} and return -1.
 *   @traced_from{SRQ_LIBC_TIMER_004, SRQ_LIBC_TIMER_006, SRQ_LIBC_ERRNO_003}
 *   @traces_to{LLRQ_LIBC_TIMER_CREATE_TIMER_CREATE_06,
 *     LLRQ_LIBC_TIMER_CREATE_TIMER_CREATE_08}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_TIMER_CREATE_TIMER_CREATE_01}: If
 *   @p{__libc_time_check_clock()} does not return 0 for @p{clockid},
 *   @p timer_create() shall store its result in @p errno and return -1.
 *   @traced_from{HLRQ_LIBC_TIMER_CREATE_TIMER_CREATE_03,
 *     HLRQ_LIBC_TIMER_CREATE_TIMER_CREATE_04}
 * - @llrid{LLRQ_LIBC_TIMER_CREATE_TIMER_CREATE_02}: If it returns 0, and
 *   @p is_event() returns false for the structure at @p evp, @p timer_create()
 *   shall store @p{EINVAL} in @p errno and return -1.
 *   @traced_from{HLRQ_LIBC_TIMER_CREATE_TIMER_CREATE_05}
 * - @llrid{LLRQ_LIBC_TIMER_CREATE_TIMER_CREATE_03}: If @p take_timer() returns
 *   a timer, @p timer_create() shall set its @p clock_id to @p clockid, its
 *   @p notify and @p function to those of @p evp, and its @p info to the signal
 *   @p sigev_signo with the code @p{SI_TIMER}, the value @p sigev_value and the
 *   number in its @p{__timer} as before.
 *   @traced_from{HLRQ_LIBC_TIMER_CREATE_TIMER_CREATE_01}
 * - @llrid{LLRQ_LIBC_TIMER_CREATE_TIMER_CREATE_04}: If @p sigev_notify is
 *   @p{SIGEV_THREAD}, @p timer_create() shall call @p take_timer() and then
 *   @p provide_thread() with a copy of the attributes at
 *   @p sigev_notify_attributes, or with those of @p pthread_attr_init() if this
 *   is NULL; if @p sigev_notify is another number, only @p take_timer() with
 *   NULL.
 *   @traced_from{HLRQ_LIBC_TIMER_CREATE_TIMER_CREATE_01}
 * - @llrid{LLRQ_LIBC_TIMER_CREATE_TIMER_CREATE_05}: If @p evp is NULL,
 *   @p timer_create() shall use a structure with @p{SIGEV_SIGNAL}, @p{SIGALRM}
 *   and the ID in @p sival_int instead.
 *   @traced_from{HLRQ_LIBC_TIMER_CREATE_TIMER_CREATE_02}
 * - @llrid{LLRQ_LIBC_TIMER_CREATE_TIMER_CREATE_06}: If @p take_timer() returns
 *   NULL, @p timer_create() shall store @p{EAGAIN} in @p errno and return -1.
 *   @traced_from{HLRQ_LIBC_TIMER_CREATE_TIMER_CREATE_06}
 * - @llrid{LLRQ_LIBC_TIMER_CREATE_TIMER_CREATE_07}: If @p take_timer() returns
 *   a timer and @p provide_thread() is not called or returns 0,
 *   @p timer_create() shall store @p uses of the timer times @p{TIMER_ID_STEP}
 *   plus @p{__timer} of its @p info minus 1 at @p timerid, and return 0.
 *   @traced_from{HLRQ_LIBC_TIMER_CREATE_TIMER_CREATE_01}
 * - @llrid{LLRQ_LIBC_TIMER_CREATE_TIMER_CREATE_08}: If @p provide_thread() does
 *   not return 0, @p timer_create() shall set @p is_used of the timer to false,
 *   store the result in @p errno and return -1.
 *   @traced_from{HLRQ_LIBC_TIMER_CREATE_TIMER_CREATE_06}
 *
 * @design
 * 1. Set @p event to a @p{struct sigevent} whose @p sigev_notify is
 *    @p{SIGEV_SIGNAL}, whose @p sigev_signo is @p{SIGALRM}, and whose other
 *    members are 0. @llrref{LLRQ_LIBC_TIMER_CREATE_TIMER_CREATE_05}
 * 2. Set @p thread_attr to NULL.
 *    @llrref{LLRQ_LIBC_TIMER_CREATE_TIMER_CREATE_04}
 * 3. Set @p timer to NULL. @llrref{LLRQ_LIBC_TIMER_CREATE_TIMER_CREATE_01},
 *    @llrref{LLRQ_LIBC_TIMER_CREATE_TIMER_CREATE_02}
 * 4. Set @p id to @p 0. @llrref{LLRQ_LIBC_TIMER_CREATE_TIMER_CREATE_07}
 * 5. Set @p error to @p{__libc_time_check_clock(clockid)}.
 *    @llrref{LLRQ_LIBC_TIMER_CREATE_TIMER_CREATE_01}
 * 6. If @p evp is not NULL: @llrref{LLRQ_LIBC_TIMER_CREATE_TIMER_CREATE_03},
 *    @llrref{LLRQ_LIBC_TIMER_CREATE_TIMER_CREATE_05}
 *    1. Set @p event to the structure at @p evp.
 * 7. If @p{event.sigev_notify} is equal to @p{SIGEV_THREAD}:
 *    @llrref{LLRQ_LIBC_TIMER_CREATE_TIMER_CREATE_04}
 *    1. If @p{event.sigev_notify_attributes} is NULL:
 *       1. Call @p pthread_attr_init() with the address of @p attr, and discard
 *          the result.
 *    2. Otherwise:
 *       1. Set @p attr to the attributes at @p{event.sigev_notify_attributes}.
 *    3. Set @p thread_attr to the address of @p attr.
 * 8. If @p error is equal to @p{0}:
 *    @llrref{LLRQ_LIBC_TIMER_CREATE_TIMER_CREATE_02},
 *    @llrref{LLRQ_LIBC_TIMER_CREATE_TIMER_CREATE_04},
 *    @llrref{LLRQ_LIBC_TIMER_CREATE_TIMER_CREATE_06}
 *    1. If @p{is_event(&event, thread_attr)} is true:
 *       @llrref{LLRQ_LIBC_TIMER_CREATE_TIMER_CREATE_04},
 *       @llrref{LLRQ_LIBC_TIMER_CREATE_TIMER_CREATE_06}
 *       1. Set @p timer to @p{take_timer(thread_attr)}.
 *          @llrref{LLRQ_LIBC_TIMER_CREATE_TIMER_CREATE_04}
 *       2. If @p timer is NULL: @llrref{LLRQ_LIBC_TIMER_CREATE_TIMER_CREATE_06}
 *          1. Set @p error to @p{EAGAIN}.
 *    2. Otherwise: @llrref{LLRQ_LIBC_TIMER_CREATE_TIMER_CREATE_02}
 *       1. Set @p error to @p{EINVAL}.
 * 9. If @p timer is not NULL: @llrref{LLRQ_LIBC_TIMER_CREATE_TIMER_CREATE_03},
 *    @llrref{LLRQ_LIBC_TIMER_CREATE_TIMER_CREATE_04},
 *    @llrref{LLRQ_LIBC_TIMER_CREATE_TIMER_CREATE_05},
 *    @llrref{LLRQ_LIBC_TIMER_CREATE_TIMER_CREATE_07},
 *    @llrref{LLRQ_LIBC_TIMER_CREATE_TIMER_CREATE_08}
 *    1. Set @p number to @p{timer->info.__timer}.
 *       @llrref{LLRQ_LIBC_TIMER_CREATE_TIMER_CREATE_03},
 *       @llrref{LLRQ_LIBC_TIMER_CREATE_TIMER_CREATE_07}
 *    2. Set @p whole_id to
 *       @p{(timer->uses * (unsigned int) TIMER_ID_STEP) + (number - 1U)}.
 *       @llrref{LLRQ_LIBC_TIMER_CREATE_TIMER_CREATE_07}
 *    3. Set @p id to @p{(timer_t) whole_id}.
 *       @llrref{LLRQ_LIBC_TIMER_CREATE_TIMER_CREATE_07}
 *    4. If @p evp is NULL: @llrref{LLRQ_LIBC_TIMER_CREATE_TIMER_CREATE_05}
 *       1. Set @p{event.sigev_value.sival_int} to @p id.
 *    5. Set @p{timer->clock_id} to @p clockid.
 *       @llrref{LLRQ_LIBC_TIMER_CREATE_TIMER_CREATE_03}
 *    6. Set @p{timer->notify} to @p{event.sigev_notify}.
 *       @llrref{LLRQ_LIBC_TIMER_CREATE_TIMER_CREATE_03}
 *    7. Set @p{timer->function} to @p{event.sigev_notify_function}.
 *       @llrref{LLRQ_LIBC_TIMER_CREATE_TIMER_CREATE_03}
 *    8. Set @p{timer->info} to a @p{siginfo_t} whose @p si_signo is
 *       @p{event.sigev_signo}, whose @p si_code is @p{SI_TIMER}, whose
 *       @p si_value is @p{event.sigev_value}, whose @p{__timer} is @p number,
 *       and whose other members are 0.
 *       @llrref{LLRQ_LIBC_TIMER_CREATE_TIMER_CREATE_03}
 *    9. If @p thread_attr is not NULL:
 *       @llrref{LLRQ_LIBC_TIMER_CREATE_TIMER_CREATE_04}
 *       1. Set @p error to @p{provide_thread(timer, thread_attr)}.
 *    10. If @p error is equal to @p{0}:
 *        @llrref{LLRQ_LIBC_TIMER_CREATE_TIMER_CREATE_07}
 *        1. Set the ID at @p timerid to @p id.
 *    11. Otherwise: @llrref{LLRQ_LIBC_TIMER_CREATE_TIMER_CREATE_08}
 *        1. Set @p{timer->is_used} to false.
 * 10. Return @p{__libc_result(error)}.
 *     @llrref{LLRQ_LIBC_TIMER_CREATE_TIMER_CREATE_01},
 *     @llrref{LLRQ_LIBC_TIMER_CREATE_TIMER_CREATE_02},
 *     @llrref{LLRQ_LIBC_TIMER_CREATE_TIMER_CREATE_06},
 *     @llrref{LLRQ_LIBC_TIMER_CREATE_TIMER_CREATE_07},
 *     @llrref{LLRQ_LIBC_TIMER_CREATE_TIMER_CREATE_08}
 *
 * @calls
 * - `__libc_time_check_clock()`
 * - pthread_attr_init()
 * - is_event()
 * - take_timer()
 * - provide_thread()
 * - `__libc_result()`
 */
int timer_create(clockid_t clockid, struct sigevent *evp, timer_t *timerid)
{
    struct sigevent event = {
        .sigev_notify = SIGEV_SIGNAL,
        .sigev_signo = SIGALRM
    };
    pthread_attr_t attr;
    const pthread_attr_t *thread_attr = NULL;
    __libc_timer_t *timer = NULL;
    timer_t id = 0;
    int error = __libc_time_check_clock(clockid);

    if (evp != NULL) {
        event = *evp;
    }
    if (event.sigev_notify == SIGEV_THREAD) {
        if (event.sigev_notify_attributes == NULL) {
            (void) pthread_attr_init(&attr);
        } else {
            attr = *event.sigev_notify_attributes;
        }
        thread_attr = &attr;
    }

    if (error == 0) {
        if (is_event(&event, thread_attr)) {
            timer = take_timer(thread_attr);
            if (timer == NULL) {
                error = EAGAIN;
            }
        } else {
            error = EINVAL;
        }
    }
    if (timer != NULL) {
        // take_timer() has stored the index of the timer plus 1.
        const unsigned int number = timer->info.__timer;
        const unsigned int whole_id =
            (timer->uses * (unsigned int) TIMER_ID_STEP) + (number - 1U);

        id = (timer_t) whole_id;
        if (evp == NULL) {
            event.sigev_value.sival_int = id;
        }
        timer->clock_id = clockid;
        timer->notify = event.sigev_notify;
        timer->function = event.sigev_notify_function;
        timer->info = (siginfo_t) {
            .si_signo = event.sigev_signo,
            .si_code = SI_TIMER,
            .si_value = event.sigev_value,
            .__timer = number
        };
        if (thread_attr != NULL) {
            error = provide_thread(timer, thread_attr);
        }
        if (error == 0) {
            *timerid = id;
        } else {
            timer->is_used = false;
        }
    }

    return __libc_result(error);
}

/**
 * @funcname timer_delete
 *
 * @description
 * Deletes a timer (POSIX). It doesn't expire any more, and its signal is
 * removed if it is pending. If it calls a function, a call that has begun goes
 * on, but no other one follows.
 *
 * @params
 * @table
 * @row{timerid, timer_t, [in] The ID of the timer.}
 * @endtable
 *
 * @return 0, or -1 with errno set to EINVAL if there is no such timer.
 *
 * @globals
 * @table
 * @row{__libc_thread_section, msection_t, The critical section of the threads
 *   and of what they wait for}
 * @endtable
 *
 * @locals
 * @table
 * @row{error, int, The error number, or 0}
 * @row{timer, __libc_timer_t *, The timer}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_TIMER_CREATE_TIMER_DELETE_01}: If @p timerid is the ID of
 *   a timer, @p timer_delete() shall delete it, so that it neither sends
 *   signals nor calls its function any more, remove its pending signal, and
 *   return 0.
 *   @traced_from{SRQ_LIBC_TIMER_008}
 *   @traces_to{LLRQ_LIBC_TIMER_CREATE_TIMER_DELETE_01}
 * - @hlrid{HLRQ_LIBC_TIMER_CREATE_TIMER_DELETE_02}: If @p timerid is no such
 *   ID, @p timer_delete() shall set @p errno to @p{EINVAL} and return -1.
 *   @traced_from{SRQ_LIBC_TIMER_008, SRQ_LIBC_ERRNO_003}
 *   @traces_to{LLRQ_LIBC_TIMER_CREATE_TIMER_DELETE_02}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_TIMER_CREATE_TIMER_DELETE_01}: If @p{__libc_timer_find()}
 *   returns a timer, @p timer_delete() shall, in the critical section
 *   @p{__libc_thread_section}, call @p{__libc_signal_withdraw()} once with
 *   @p{__timer} of its @p info, set its @p is_pending and @p is_used to false
 *   and its @p expiry and @p calls to 0, and return 0.
 *   @traced_from{HLRQ_LIBC_TIMER_CREATE_TIMER_DELETE_01}
 * - @llrid{LLRQ_LIBC_TIMER_CREATE_TIMER_DELETE_02}: If @p{__libc_timer_find()}
 *   returns NULL, @p timer_delete() shall store @p{EINVAL} in @p errno and
 *   return -1.
 *   @traced_from{HLRQ_LIBC_TIMER_CREATE_TIMER_DELETE_02}
 *
 * @design
 * 1. Set @p error to @p 0. @llrref{LLRQ_LIBC_TIMER_CREATE_TIMER_DELETE_01}
 * 2. Call @p msection_enter() with the address of @p{__libc_thread_section}.
 *    @llrref{LLRQ_LIBC_TIMER_CREATE_TIMER_DELETE_01}
 * 3. Set @p timer to @p{__libc_timer_find(timerid)}.
 *    @llrref{LLRQ_LIBC_TIMER_CREATE_TIMER_DELETE_01},
 *    @llrref{LLRQ_LIBC_TIMER_CREATE_TIMER_DELETE_02}
 * 4. If @p timer is NULL: @llrref{LLRQ_LIBC_TIMER_CREATE_TIMER_DELETE_02}
 *    1. Set @p error to @p{EINVAL}.
 * 5. Otherwise: @llrref{LLRQ_LIBC_TIMER_CREATE_TIMER_DELETE_01}
 *    1. Call @p{__libc_signal_withdraw()} with the argument
 *       @p{timer->info.__timer}.
 *    2. Set @p{timer->is_pending} to false.
 *    3. Set @p{timer->expiry} to @p 0.
 *    4. Set @p{timer->calls} to @p{0U}.
 *    5. Set @p{timer->is_used} to false.
 * 6. Call @p msection_leave() with the address of @p{__libc_thread_section}.
 *    @llrref{LLRQ_LIBC_TIMER_CREATE_TIMER_DELETE_01}
 * 7. Return @p{__libc_result(error)}.
 *    @llrref{LLRQ_LIBC_TIMER_CREATE_TIMER_DELETE_01},
 *    @llrref{LLRQ_LIBC_TIMER_CREATE_TIMER_DELETE_02}
 *
 * @calls
 * - msection_enter()
 * - `__libc_timer_find()`
 * - `__libc_signal_withdraw()`
 * - msection_leave()
 * - `__libc_result()`
 */
int timer_delete(timer_t timerid)
{
    __libc_timer_t *timer;
    int error = 0;

    msection_enter(&__libc_thread_section);
    timer = __libc_timer_find(timerid);
    if (timer == NULL) {
        error = EINVAL;
    } else {
        __libc_signal_withdraw(timer->info.__timer);
        timer->is_pending = false;
        timer->expiry = 0;
        timer->calls = 0U;
        timer->is_used = false;
    }
    msection_leave(&__libc_thread_section);

    return __libc_result(error);
}
