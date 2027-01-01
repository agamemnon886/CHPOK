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
 */

/*
	The condition variables of libc. A condition variable is an object of
	the application, which only counts the threads that wait at it: each
	thread itself notes for what it waits (pthread_wait.c).

	A thread unlocks its mutex and begins to wait in one stay in the
	critical section of the threads. Another thread needs this section to
	lock the mutex, and also to wake a thread. So nobody can wake the
	threads in between, when the first thread would miss it.
*/

/*
	MISRA C:2025 Rule 21.10 deviation (this file): a time limit is a struct
	timespec of <time.h>.
*/

/**
 * @file
 * pthread_cond_init(), pthread_cond_destroy() and the functions of libc that
 * wait at a condition variable or wake the threads there.
 */

#include <errno.h>
#include <pthread.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <time.h>
#include <msection.h>
#include "pthread_internal.h"

/**
 * @funcname wait_at
 *
 * @description
 * Unlocks a mutex, waits at a condition variable and locks the mutex again: the
 * common part of pthread_cond_wait() and pthread_cond_timedwait().
 *
 * If a signal comes, the function that handles it runs while the thread doesn't
 * wait. Another thread could wake the threads just then. So this one doesn't
 * begin to wait again, but returns, and its caller looks whether it still has
 * to wait, as it always does.
 *
 * @params
 * @table
 * @row{cond, pthread_cond_t *, [in,out] The condition variable.}
 * @row{mutex, pthread_mutex_t *, [in,out] The mutex, which the calling thread
 *   owns.}
 * @row{limit, const struct timespec *, [in] The time limit, of the clock of the
 *   condition variable, or NULL for none.}
 * @endtable
 *
 * @return 0 if another thread has woken this one, or if a function has handled
 *         a signal; ETIMEDOUT if the time came first; EINVAL if one of the
 *         objects isn't initialized or the nanoseconds of the time are wrong;
 *         EPERM if the thread doesn't own the mutex; EDEADLK if it may not
 *         wait; or the error with which it couldn't lock the mutex again.
 *
 * @globals
 * @table
 * @row{__libc_thread_section, msection_t, The critical section of the threads
 *   and of what they wait for}
 * @endtable
 *
 * @locals
 * @table
 * @row{error, const int, The result of pthread_mutex_lock()}
 * @row{is_released, bool, Whether the thread has unlocked the mutex}
 * @row{place, uint64_t, The place of the thread among the waiting ones}
 * @row{result, int, The number to return}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_PTHREAD_COND_WAIT_AT_01}: If the calling thread owns the
 *   mutex at @p mutex, @p wait_at() shall unlock it and let the thread wait at
 *   the condition variable at @p cond, so that a thread that locks the mutex
 *   after that finds it waiting.
 *   @traced_from{SRQ_LIBC_PTHREAD_050, SRQ_LIBC_PTHREAD_051}
 *   @traces_to{LLRQ_LIBC_PTHREAD_COND_WAIT_AT_03,
 *     LLRQ_LIBC_PTHREAD_COND_WAIT_AT_07}
 * - @hlrid{HLRQ_LIBC_PTHREAD_COND_WAIT_AT_02}: When another thread wakes the
 *   waiting thread, @p wait_at() shall make this one the owner of the mutex
 *   again and return 0.
 *   @traced_from{SRQ_LIBC_PTHREAD_050}
 *   @traces_to{LLRQ_LIBC_PTHREAD_COND_WAIT_AT_04,
 *     LLRQ_LIBC_PTHREAD_COND_WAIT_AT_06}
 * - @hlrid{HLRQ_LIBC_PTHREAD_COND_WAIT_AT_03}: If the time at @p limit, of the
 *   clock of the condition variable, comes before that, or is over when the
 *   function is called, @p wait_at() shall make the calling thread the owner of
 *   the mutex again and return @p{ETIMEDOUT}.
 *   @traced_from{SRQ_LIBC_PTHREAD_052}
 *   @traces_to{LLRQ_LIBC_PTHREAD_COND_WAIT_AT_03,
 *     LLRQ_LIBC_PTHREAD_COND_WAIT_AT_04,
 *     LLRQ_LIBC_PTHREAD_COND_WAIT_AT_06}
 * - @hlrid{HLRQ_LIBC_PTHREAD_COND_WAIT_AT_04}: If a function handles a signal
 *   in the waiting thread, @p wait_at() shall then make this thread the owner
 *   of the mutex again and return 0.
 *   @traced_from{SRQ_LIBC_PTHREAD_055}
 *   @traces_to{LLRQ_LIBC_PTHREAD_COND_WAIT_AT_04,
 *     LLRQ_LIBC_PTHREAD_COND_WAIT_AT_05,
 *     LLRQ_LIBC_PTHREAD_COND_WAIT_AT_07}
 * - @hlrid{HLRQ_LIBC_PTHREAD_COND_WAIT_AT_05}: If the object at @p cond is not
 *   an initialized condition variable, the one at @p mutex is not an
 *   initialized mutex, or @p limit is not NULL and the nanoseconds there are
 *   less than 0 or greater than 999999999, @p wait_at() shall return
 *   @p{EINVAL} and leave the mutex as it is.
 *   @traced_from{SRQ_LIBC_PTHREAD_050, SRQ_LIBC_PTHREAD_052,
 *     SRQ_LIBC_PTHREAD_018}
 *   @traces_to{LLRQ_LIBC_PTHREAD_COND_WAIT_AT_01,
 *     LLRQ_LIBC_PTHREAD_COND_WAIT_AT_02}
 * - @hlrid{HLRQ_LIBC_PTHREAD_COND_WAIT_AT_06}: If the calling thread does not
 *   own the mutex, @p wait_at() shall return @p{EPERM} and leave it as it is.
 *   @traced_from{SRQ_LIBC_PTHREAD_050, SRQ_LIBC_PTHREAD_018}
 *   @traces_to{LLRQ_LIBC_PTHREAD_COND_WAIT_AT_02}
 * - @hlrid{HLRQ_LIBC_PTHREAD_COND_WAIT_AT_07}: If the calling thread may not
 *   wait, since it is the error handler or has locked the preemption,
 *   @p wait_at() shall return @p{EDEADLK}, and make the thread the owner of the
 *   mutex again unless another thread has waited for it.
 *   @traced_from{SRQ_LIBC_PTHREAD_050, SRQ_LIBC_PTHREAD_018}
 *   @traces_to{LLRQ_LIBC_PTHREAD_COND_WAIT_AT_04,
 *     LLRQ_LIBC_PTHREAD_COND_WAIT_AT_06}
 * - @hlrid{HLRQ_LIBC_PTHREAD_COND_WAIT_AT_08}: If the thread cannot lock the
 *   mutex after the wait, for example because its priority is higher than the
 *   priority ceiling now, @p wait_at() shall return the error number that
 *   @p pthread_mutex_lock() gives for it.
 *   @traced_from{SRQ_LIBC_PTHREAD_050, SRQ_LIBC_PTHREAD_018}
 *   @traces_to{LLRQ_LIBC_PTHREAD_COND_WAIT_AT_04}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_PTHREAD_COND_WAIT_AT_01}: If @p{__state} of @p cond is not
 *   @p{__PTHREAD_COND_VALID}, or @p{__libc_is_limit()} returns false for
 *   @p limit, @p wait_at() shall return @p{EINVAL} without calling
 *   @p{__libc_mutex_release()}, @p{__libc_wait()} or @p pthread_mutex_lock().
 *   @traced_from{HLRQ_LIBC_PTHREAD_COND_WAIT_AT_05}
 * - @llrid{LLRQ_LIBC_PTHREAD_COND_WAIT_AT_02}: If @p{__state} of @p cond is
 *   @p{__PTHREAD_COND_VALID}, @p{__libc_is_limit()} returns true for @p limit,
 *   and @p{__libc_mutex_release()}, called once with @p mutex, returns another
 *   number than 0, @p wait_at() shall return this number without calling
 *   @p{__libc_wait()} or @p pthread_mutex_lock().
 *   @traced_from{HLRQ_LIBC_PTHREAD_COND_WAIT_AT_05,
 *     HLRQ_LIBC_PTHREAD_COND_WAIT_AT_06}
 * - @llrid{LLRQ_LIBC_PTHREAD_COND_WAIT_AT_03}: If @p{__libc_mutex_release()}
 *   returns 0, @p wait_at() shall call @p{__libc_wait()} once with the address
 *   of @p{__waiting} of @p cond, @p{__clock} of @p cond, @p limit and the
 *   address of a place that is 0.
 *   @traced_from{HLRQ_LIBC_PTHREAD_COND_WAIT_AT_01,
 *     HLRQ_LIBC_PTHREAD_COND_WAIT_AT_03}
 * - @llrid{LLRQ_LIBC_PTHREAD_COND_WAIT_AT_04}: After @p{__libc_wait()},
 *   @p wait_at() shall call @p pthread_mutex_lock() once with @p mutex, and
 *   return its result if this is not 0.
 *   @traced_from{HLRQ_LIBC_PTHREAD_COND_WAIT_AT_02,
 *     HLRQ_LIBC_PTHREAD_COND_WAIT_AT_03,
 *     HLRQ_LIBC_PTHREAD_COND_WAIT_AT_04,
 *     HLRQ_LIBC_PTHREAD_COND_WAIT_AT_07,
 *     HLRQ_LIBC_PTHREAD_COND_WAIT_AT_08}
 * - @llrid{LLRQ_LIBC_PTHREAD_COND_WAIT_AT_05}: If @p pthread_mutex_lock()
 *   returns 0 and @p{__libc_wait()} has returned @p{EINTR}, @p wait_at() shall
 *   return 0.
 *   @traced_from{HLRQ_LIBC_PTHREAD_COND_WAIT_AT_04}
 * - @llrid{LLRQ_LIBC_PTHREAD_COND_WAIT_AT_06}: If @p pthread_mutex_lock()
 *   returns 0 and @p{__libc_wait()} has not returned @p{EINTR}, @p wait_at()
 *   shall return the result of @p{__libc_wait()}.
 *   @traced_from{HLRQ_LIBC_PTHREAD_COND_WAIT_AT_02,
 *     HLRQ_LIBC_PTHREAD_COND_WAIT_AT_03,
 *     HLRQ_LIBC_PTHREAD_COND_WAIT_AT_07}
 * - @llrid{LLRQ_LIBC_PTHREAD_COND_WAIT_AT_07}: @p wait_at() shall call
 *   @p{__libc_mutex_release()} and @p{__libc_wait()} between one call of
 *   @p msection_enter() and one of @p msection_leave() with
 *   @p{__libc_thread_section}, and @p pthread_mutex_lock() after them.
 *   @traced_from{HLRQ_LIBC_PTHREAD_COND_WAIT_AT_01,
 *     HLRQ_LIBC_PTHREAD_COND_WAIT_AT_04}
 *
 * @design
 * 1. Set @p place to @p{0U}. @llrref{LLRQ_LIBC_PTHREAD_COND_WAIT_AT_03}
 * 2. Set @p is_released to false. @llrref{LLRQ_LIBC_PTHREAD_COND_WAIT_AT_01},
 *    @llrref{LLRQ_LIBC_PTHREAD_COND_WAIT_AT_02}
 * 3. Set @p result to @p{EINVAL}. @llrref{LLRQ_LIBC_PTHREAD_COND_WAIT_AT_01}
 * 4. Call @p msection_enter() with the address of @p{__libc_thread_section}.
 *    @llrref{LLRQ_LIBC_PTHREAD_COND_WAIT_AT_07}
 * 5. If @p{cond->__state} is equal to @p{__PTHREAD_COND_VALID} and
 *    @p{__libc_is_limit(limit)} is true:
 *    @llrref{LLRQ_LIBC_PTHREAD_COND_WAIT_AT_01},
 *    @llrref{LLRQ_LIBC_PTHREAD_COND_WAIT_AT_02}
 *    1. Call @p{__libc_mutex_release()} with the argument @p mutex, and store
 *       the result in @p result. @llrref{LLRQ_LIBC_PTHREAD_COND_WAIT_AT_02}
 *    2. Set @p is_released to whether @p result is equal to @p 0.
 *       @llrref{LLRQ_LIBC_PTHREAD_COND_WAIT_AT_02},
 *       @llrref{LLRQ_LIBC_PTHREAD_COND_WAIT_AT_03}
 * 6. If @p is_released is true: @llrref{LLRQ_LIBC_PTHREAD_COND_WAIT_AT_01},
 *    @llrref{LLRQ_LIBC_PTHREAD_COND_WAIT_AT_02},
 *    @llrref{LLRQ_LIBC_PTHREAD_COND_WAIT_AT_03}
 *    1. Call @p{__libc_wait()} with the arguments @p{&cond->__waiting},
 *       @p{cond->__clock}, @p limit and @p{&place}, and store the result in
 *       @p result. @llrref{LLRQ_LIBC_PTHREAD_COND_WAIT_AT_03}
 * 7. Call @p msection_leave() with the address of @p{__libc_thread_section}.
 *    @llrref{LLRQ_LIBC_PTHREAD_COND_WAIT_AT_07}
 * 8. If @p is_released is true: @llrref{LLRQ_LIBC_PTHREAD_COND_WAIT_AT_01},
 *    @llrref{LLRQ_LIBC_PTHREAD_COND_WAIT_AT_02},
 *    @llrref{LLRQ_LIBC_PTHREAD_COND_WAIT_AT_04}
 *    1. Call @p pthread_mutex_lock() with the argument @p mutex, and store the
 *       result in @p error. @llrref{LLRQ_LIBC_PTHREAD_COND_WAIT_AT_04},
 *       @llrref{LLRQ_LIBC_PTHREAD_COND_WAIT_AT_07}
 *    2. If @p error is not equal to @p 0:
 *       @llrref{LLRQ_LIBC_PTHREAD_COND_WAIT_AT_04}
 *       1. Set @p result to @p error.
 *    3. Otherwise, if @p result is equal to @p{EINTR}:
 *       @llrref{LLRQ_LIBC_PTHREAD_COND_WAIT_AT_05},
 *       @llrref{LLRQ_LIBC_PTHREAD_COND_WAIT_AT_06}
 *       1. Set @p result to @p 0. @llrref{LLRQ_LIBC_PTHREAD_COND_WAIT_AT_05}
 * 9. Return @p result. @llrref{LLRQ_LIBC_PTHREAD_COND_WAIT_AT_01},
 *    @llrref{LLRQ_LIBC_PTHREAD_COND_WAIT_AT_02},
 *    @llrref{LLRQ_LIBC_PTHREAD_COND_WAIT_AT_04},
 *    @llrref{LLRQ_LIBC_PTHREAD_COND_WAIT_AT_05},
 *    @llrref{LLRQ_LIBC_PTHREAD_COND_WAIT_AT_06}
 *
 * @calls
 * - msection_enter()
 * - `__libc_is_limit()`
 * - `__libc_mutex_release()`
 * - `__libc_wait()`
 * - msection_leave()
 * - pthread_mutex_lock()
 */
static int wait_at(pthread_cond_t *cond, pthread_mutex_t *mutex,
                   const struct timespec *limit)
{
    uint64_t place = 0U;
    bool is_released = false;
    int result = EINVAL;

    msection_enter(&__libc_thread_section);
    if ((cond->__state == __PTHREAD_COND_VALID) && __libc_is_limit(limit)) {
        result = __libc_mutex_release(mutex);
        is_released = result == 0;
    }
    if (is_released) {
        result = __libc_wait(&cond->__waiting, cond->__clock, limit, &place);
    }
    msection_leave(&__libc_thread_section);

    // From here on, the condition variable may be gone.
    if (is_released) {
        const int error = pthread_mutex_lock(mutex);

        if (error != 0) {
            // The caller has to know that it doesn't own the mutex.
            result = error;
        } else if (result == EINTR) {
            result = 0;
        } else {
            // The thread was woken, its time has come, or it may not wait.
        }
    }

    return result;
}

/**
 * @funcname wake_threads
 *
 * @description
 * Wakes the first thread that waits at a condition variable, or all of them:
 * the common part of pthread_cond_signal() and pthread_cond_broadcast().
 *
 * @params
 * @table
 * @row{cond, pthread_cond_t *, [in,out] The condition variable.}
 * @row{is_all, bool, [in] Whether all of them are to be woken.}
 * @endtable
 *
 * @return 0; EINVAL if the condition variable isn't initialized.
 *
 * @globals
 * @table
 * @row{__libc_thread_section, msection_t, The critical section of the threads
 *   and of what they wait for}
 * @endtable
 *
 * @locals
 * @table
 * @row{result, int, The number to return}
 * @row{woken, uint32_t, The ID of the thread that was woken}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_PTHREAD_COND_WAKE_THREADS_01}: If @p is_all is false and
 *   threads wait at the condition variable at @p cond, @p wake_threads() shall
 *   wake the one with the highest priority, and of several that which has
 *   waited the longest, and return 0.
 *   @traced_from{SRQ_LIBC_PTHREAD_053}
 *   @traces_to{LLRQ_LIBC_PTHREAD_COND_WAKE_THREADS_02,
 *     LLRQ_LIBC_PTHREAD_COND_WAKE_THREADS_04}
 * - @hlrid{HLRQ_LIBC_PTHREAD_COND_WAKE_THREADS_02}: If @p is_all is true,
 *   @p wake_threads() shall wake all threads that wait at the condition
 *   variable and return 0.
 *   @traced_from{SRQ_LIBC_PTHREAD_054}
 *   @traces_to{LLRQ_LIBC_PTHREAD_COND_WAKE_THREADS_03,
 *     LLRQ_LIBC_PTHREAD_COND_WAKE_THREADS_04}
 * - @hlrid{HLRQ_LIBC_PTHREAD_COND_WAKE_THREADS_03}: If no thread waits at the
 *   condition variable, @p wake_threads() shall leave it as it is and return 0.
 *   @traced_from{SRQ_LIBC_PTHREAD_053, SRQ_LIBC_PTHREAD_054}
 *   @traces_to{LLRQ_LIBC_PTHREAD_COND_WAKE_THREADS_02,
 *     LLRQ_LIBC_PTHREAD_COND_WAKE_THREADS_03}
 * - @hlrid{HLRQ_LIBC_PTHREAD_COND_WAKE_THREADS_04}: If the object at @p cond is
 *   not an initialized condition variable, @p wake_threads() shall return
 *   @p{EINVAL}.
 *   @traced_from{SRQ_LIBC_PTHREAD_053, SRQ_LIBC_PTHREAD_054,
 *     SRQ_LIBC_PTHREAD_018}
 *   @traces_to{LLRQ_LIBC_PTHREAD_COND_WAKE_THREADS_01}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_PTHREAD_COND_WAKE_THREADS_01}: If @p{__state} of @p cond
 *   is not @p{__PTHREAD_COND_VALID}, @p wake_threads() shall return @p{EINVAL}
 *   without calling @p{__libc_wake_first()}.
 *   @traced_from{HLRQ_LIBC_PTHREAD_COND_WAKE_THREADS_04}
 * - @llrid{LLRQ_LIBC_PTHREAD_COND_WAKE_THREADS_02}: If @p{__state} of @p cond
 *   is @p{__PTHREAD_COND_VALID} and @p is_all is false, @p wake_threads() shall
 *   call @p{__libc_wake_first()} once with the address of @p{__waiting} of
 *   @p cond, and return 0.
 *   @traced_from{HLRQ_LIBC_PTHREAD_COND_WAKE_THREADS_01,
 *     HLRQ_LIBC_PTHREAD_COND_WAKE_THREADS_03}
 * - @llrid{LLRQ_LIBC_PTHREAD_COND_WAKE_THREADS_03}: If @p{__state} of @p cond
 *   is @p{__PTHREAD_COND_VALID} and @p is_all is true, @p wake_threads() shall
 *   call @p{__libc_wake_first()} with this address until it returns
 *   @p{PTHREAD_ID_NONE}, and return 0.
 *   @traced_from{HLRQ_LIBC_PTHREAD_COND_WAKE_THREADS_02,
 *     HLRQ_LIBC_PTHREAD_COND_WAKE_THREADS_03}
 * - @llrid{LLRQ_LIBC_PTHREAD_COND_WAKE_THREADS_04}: @p wake_threads() shall do
 *   all this between one call of @p msection_enter() and one of
 *   @p msection_leave() with @p{__libc_thread_section}.
 *   @traced_from{HLRQ_LIBC_PTHREAD_COND_WAKE_THREADS_01,
 *     HLRQ_LIBC_PTHREAD_COND_WAKE_THREADS_02}
 *
 * @design
 * 1. Set @p result to @p{EINVAL}.
 *    @llrref{LLRQ_LIBC_PTHREAD_COND_WAKE_THREADS_01}
 * 2. Call @p msection_enter() with the address of @p{__libc_thread_section}.
 *    @llrref{LLRQ_LIBC_PTHREAD_COND_WAKE_THREADS_04}
 * 3. If @p{cond->__state} is equal to @p{__PTHREAD_COND_VALID}:
 *    @llrref{LLRQ_LIBC_PTHREAD_COND_WAKE_THREADS_01},
 *    @llrref{LLRQ_LIBC_PTHREAD_COND_WAKE_THREADS_02},
 *    @llrref{LLRQ_LIBC_PTHREAD_COND_WAKE_THREADS_03}
 *    1. Repeat, as long as @p is_all is true and @p woken is not equal to
 *       @p{PTHREAD_ID_NONE}: @llrref{LLRQ_LIBC_PTHREAD_COND_WAKE_THREADS_02},
 *       @llrref{LLRQ_LIBC_PTHREAD_COND_WAKE_THREADS_03}
 *       1. Call @p{__libc_wake_first()} with the argument
 *          @p{&cond->__waiting}, and store the result in @p woken.
 *    2. Set @p result to @p 0.
 *       @llrref{LLRQ_LIBC_PTHREAD_COND_WAKE_THREADS_02},
 *       @llrref{LLRQ_LIBC_PTHREAD_COND_WAKE_THREADS_03}
 * 4. Call @p msection_leave() with the address of @p{__libc_thread_section}.
 *    @llrref{LLRQ_LIBC_PTHREAD_COND_WAKE_THREADS_04}
 * 5. Return @p result. @llrref{LLRQ_LIBC_PTHREAD_COND_WAKE_THREADS_01},
 *    @llrref{LLRQ_LIBC_PTHREAD_COND_WAKE_THREADS_02},
 *    @llrref{LLRQ_LIBC_PTHREAD_COND_WAKE_THREADS_03}
 *
 * @calls
 * - msection_enter()
 * - `__libc_wake_first()`
 * - msection_leave()
 */
static int wake_threads(pthread_cond_t *cond, bool is_all)
{
    int result = EINVAL;

    msection_enter(&__libc_thread_section);
    if (cond->__state == __PTHREAD_COND_VALID) {
        uint32_t woken;

        // None of them can wait again before this thread leaves the section.
        do {
            woken = __libc_wake_first(&cond->__waiting);
        } while (is_all && (woken != PTHREAD_ID_NONE));
        result = 0;
    }
    msection_leave(&__libc_thread_section);

    return result;
}

/**
 * @funcname pthread_cond_init
 *
 * @description
 * Makes an object a condition variable at which no thread waits
 * (POSIX.1-2024). The object may contain anything before, also a condition
 * variable that nobody uses any more.
 *
 * @params
 * @table
 * @row{cond, pthread_cond_t *, [out] The condition variable.}
 * @row{attr, const pthread_condattr_t *, [in] Its attributes, or NULL for the
 *   default ones.}
 * @endtable
 *
 * @return 0; EINVAL if the attributes aren't initialized; EBUSY if threads wait
 *         at the condition variable.
 *
 * @globals
 * @table
 * @row{__libc_thread_section, msection_t, The critical section of the threads
 *   and of what they wait for}
 * @endtable
 *
 * @locals
 * @table
 * @row{clock_id, clockid_t, The clock of the time limits}
 * @row{result, int, The number to return}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_PTHREAD_COND_PTHREAD_COND_INIT_01}: If the attributes at
 *   @p attr are initialized, @p pthread_cond_init() shall make the object at
 *   @p cond a condition variable with their clock, at which no thread waits,
 *   and return 0.
 *   @traced_from{SRQ_LIBC_PTHREAD_048}
 *   @traces_to{LLRQ_LIBC_PTHREAD_COND_PTHREAD_COND_INIT_02,
 *     LLRQ_LIBC_PTHREAD_COND_PTHREAD_COND_INIT_04}
 * - @hlrid{HLRQ_LIBC_PTHREAD_COND_PTHREAD_COND_INIT_02}: If @p attr is NULL,
 *   @p pthread_cond_init() shall do the same with the clock
 *   @p{CLOCK_REALTIME}.
 *   @traced_from{SRQ_LIBC_PTHREAD_048}
 *   @traces_to{LLRQ_LIBC_PTHREAD_COND_PTHREAD_COND_INIT_01,
 *     LLRQ_LIBC_PTHREAD_COND_PTHREAD_COND_INIT_04}
 * - @hlrid{HLRQ_LIBC_PTHREAD_COND_PTHREAD_COND_INIT_03}: If @p attr is not NULL
 *   and the attributes there are not initialized, @p pthread_cond_init() shall
 *   return @p{EINVAL} and leave the object as it is.
 *   @traced_from{SRQ_LIBC_PTHREAD_048, SRQ_LIBC_PTHREAD_018}
 *   @traces_to{LLRQ_LIBC_PTHREAD_COND_PTHREAD_COND_INIT_03}
 * - @hlrid{HLRQ_LIBC_PTHREAD_COND_PTHREAD_COND_INIT_04}: If threads wait at the
 *   condition variable at @p cond, @p pthread_cond_init() shall return
 *   @p{EBUSY} and leave it as it is.
 *   @traced_from{SRQ_LIBC_PTHREAD_048, SRQ_LIBC_PTHREAD_018}
 *   @traces_to{LLRQ_LIBC_PTHREAD_COND_PTHREAD_COND_INIT_05}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_PTHREAD_COND_PTHREAD_COND_INIT_01}: If @p attr is NULL,
 *   @p pthread_cond_init() shall take @p{CLOCK_REALTIME} as the clock without
 *   calling @p pthread_condattr_getclock().
 *   @traced_from{HLRQ_LIBC_PTHREAD_COND_PTHREAD_COND_INIT_02}
 * - @llrid{LLRQ_LIBC_PTHREAD_COND_PTHREAD_COND_INIT_02}: If @p attr is not
 *   NULL, @p pthread_cond_init() shall take the clock that
 *   @p pthread_condattr_getclock(), called once with @p attr, gives.
 *   @traced_from{HLRQ_LIBC_PTHREAD_COND_PTHREAD_COND_INIT_01}
 * - @llrid{LLRQ_LIBC_PTHREAD_COND_PTHREAD_COND_INIT_03}: If
 *   @p pthread_condattr_getclock() returns another number than 0,
 *   @p pthread_cond_init() shall return this number and leave @p cond as it is.
 *   @traced_from{HLRQ_LIBC_PTHREAD_COND_PTHREAD_COND_INIT_03}
 * - @llrid{LLRQ_LIBC_PTHREAD_COND_PTHREAD_COND_INIT_04}: If @p attr is NULL or
 *   @p pthread_condattr_getclock() returns 0, and @p{__libc_is_waited_for()}
 *   returns false for the address of @p{__waiting} of @p cond,
 *   @p pthread_cond_init() shall set, in @p cond, @p{__state} to
 *   @p{__PTHREAD_COND_VALID}, @p{__waiting} to 0 and @p{__clock} to the clock,
 *   in the critical section @p{__libc_thread_section}, and return 0.
 *   @traced_from{HLRQ_LIBC_PTHREAD_COND_PTHREAD_COND_INIT_01,
 *     HLRQ_LIBC_PTHREAD_COND_PTHREAD_COND_INIT_02}
 * - @llrid{LLRQ_LIBC_PTHREAD_COND_PTHREAD_COND_INIT_05}: If @p attr is NULL or
 *   @p pthread_condattr_getclock() returns 0, and @p{__libc_is_waited_for()}
 *   returns true for this address, @p pthread_cond_init() shall return
 *   @p{EBUSY} and leave @p cond as it is.
 *   @traced_from{HLRQ_LIBC_PTHREAD_COND_PTHREAD_COND_INIT_04}
 *
 * @design
 * 1. Set @p clock_id to @p{CLOCK_REALTIME}.
 *    @llrref{LLRQ_LIBC_PTHREAD_COND_PTHREAD_COND_INIT_01}
 * 2. Set @p result to @p 0.
 *    @llrref{LLRQ_LIBC_PTHREAD_COND_PTHREAD_COND_INIT_04}
 * 3. If @p attr is not NULL:
 *    @llrref{LLRQ_LIBC_PTHREAD_COND_PTHREAD_COND_INIT_01},
 *    @llrref{LLRQ_LIBC_PTHREAD_COND_PTHREAD_COND_INIT_02}
 *    1. Call @p pthread_condattr_getclock() with the arguments @p attr and
 *       @p{&clock_id}, and store the result in @p result.
 *       @llrref{LLRQ_LIBC_PTHREAD_COND_PTHREAD_COND_INIT_02},
 *       @llrref{LLRQ_LIBC_PTHREAD_COND_PTHREAD_COND_INIT_03}
 * 4. If @p result is equal to @p 0:
 *    @llrref{LLRQ_LIBC_PTHREAD_COND_PTHREAD_COND_INIT_03},
 *    @llrref{LLRQ_LIBC_PTHREAD_COND_PTHREAD_COND_INIT_04},
 *    @llrref{LLRQ_LIBC_PTHREAD_COND_PTHREAD_COND_INIT_05}
 *    1. Call @p msection_enter() with the address of
 *       @p{__libc_thread_section}.
 *       @llrref{LLRQ_LIBC_PTHREAD_COND_PTHREAD_COND_INIT_04}
 *    2. If @p{__libc_is_waited_for(&cond->__waiting)} is true:
 *       @llrref{LLRQ_LIBC_PTHREAD_COND_PTHREAD_COND_INIT_05}
 *       1. Set @p result to @p{EBUSY}.
 *    3. Otherwise: @llrref{LLRQ_LIBC_PTHREAD_COND_PTHREAD_COND_INIT_04}
 *       1. Set @p{cond->__state} to @p{__PTHREAD_COND_VALID}.
 *       2. Set @p{cond->__waiting} to @p{0U}.
 *       3. Set @p{cond->__clock} to @p clock_id.
 *    4. Call @p msection_leave() with the address of
 *       @p{__libc_thread_section}.
 *       @llrref{LLRQ_LIBC_PTHREAD_COND_PTHREAD_COND_INIT_04}
 * 5. Return @p result. @llrref{LLRQ_LIBC_PTHREAD_COND_PTHREAD_COND_INIT_03},
 *    @llrref{LLRQ_LIBC_PTHREAD_COND_PTHREAD_COND_INIT_04},
 *    @llrref{LLRQ_LIBC_PTHREAD_COND_PTHREAD_COND_INIT_05}
 *
 * @calls
 * - pthread_condattr_getclock()
 * - msection_enter()
 * - `__libc_is_waited_for()`
 * - msection_leave()
 */
int pthread_cond_init(pthread_cond_t *cond, const pthread_condattr_t *attr)
{
    clockid_t clock_id = CLOCK_REALTIME;
    int result = 0;

    if (attr != NULL) {
        result = pthread_condattr_getclock(attr, &clock_id);
    }
    if (result == 0) {
        msection_enter(&__libc_thread_section);
        if (__libc_is_waited_for(&cond->__waiting)) {
            result = EBUSY;
        } else {
            cond->__state = __PTHREAD_COND_VALID;
            cond->__waiting = 0U;
            cond->__clock = clock_id;
        }
        msection_leave(&__libc_thread_section);
    }

    return result;
}

/**
 * @funcname pthread_cond_destroy
 *
 * @description
 * Ends the use of a condition variable (POSIX.1-2024). pthread_cond_init() can
 * make the object one again. The threads that were woken before may still be on
 * their way out of pthread_cond_wait(): they don't use it any more.
 *
 * @params
 * @table
 * @row{cond, pthread_cond_t *, [in,out] The condition variable.}
 * @endtable
 *
 * @return 0; EINVAL if the condition variable isn't initialized; EBUSY if
 *         threads wait at it.
 *
 * @globals
 * @table
 * @row{__libc_thread_section, msection_t, The critical section of the threads
 *   and of what they wait for}
 * @endtable
 *
 * @locals
 * @table
 * @row{result, int, The number to return}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_PTHREAD_COND_PTHREAD_COND_DESTROY_01}: If no thread waits
 *   at the condition variable at @p cond, @p pthread_cond_destroy() shall make
 *   it an object that is not initialized and return 0.
 *   @traced_from{SRQ_LIBC_PTHREAD_056}
 *   @traces_to{LLRQ_LIBC_PTHREAD_COND_PTHREAD_COND_DESTROY_03}
 * - @hlrid{HLRQ_LIBC_PTHREAD_COND_PTHREAD_COND_DESTROY_02}: If the object at
 *   @p cond is not an initialized condition variable,
 *   @p pthread_cond_destroy() shall return @p{EINVAL}.
 *   @traced_from{SRQ_LIBC_PTHREAD_056, SRQ_LIBC_PTHREAD_018}
 *   @traces_to{LLRQ_LIBC_PTHREAD_COND_PTHREAD_COND_DESTROY_01}
 * - @hlrid{HLRQ_LIBC_PTHREAD_COND_PTHREAD_COND_DESTROY_03}: If threads wait at
 *   the condition variable, @p pthread_cond_destroy() shall return @p{EBUSY}
 *   and leave it as it is.
 *   @traced_from{SRQ_LIBC_PTHREAD_056, SRQ_LIBC_PTHREAD_018}
 *   @traces_to{LLRQ_LIBC_PTHREAD_COND_PTHREAD_COND_DESTROY_02}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_PTHREAD_COND_PTHREAD_COND_DESTROY_01}: If @p{__state} of
 *   @p cond is not @p{__PTHREAD_COND_VALID}, @p pthread_cond_destroy() shall
 *   return @p{EINVAL} and leave @p cond as it is.
 *   @traced_from{HLRQ_LIBC_PTHREAD_COND_PTHREAD_COND_DESTROY_02}
 * - @llrid{LLRQ_LIBC_PTHREAD_COND_PTHREAD_COND_DESTROY_02}: If @p{__state} of
 *   @p cond is @p{__PTHREAD_COND_VALID} and its @p{__waiting} is greater than
 *   0, @p pthread_cond_destroy() shall return @p{EBUSY} and leave @p cond as it
 *   is.
 *   @traced_from{HLRQ_LIBC_PTHREAD_COND_PTHREAD_COND_DESTROY_03}
 * - @llrid{LLRQ_LIBC_PTHREAD_COND_PTHREAD_COND_DESTROY_03}: If @p{__state} of
 *   @p cond is @p{__PTHREAD_COND_VALID} and its @p{__waiting} is 0,
 *   @p pthread_cond_destroy() shall set @p{__state} to 0, in the critical
 *   section @p{__libc_thread_section}, and return 0.
 *   @traced_from{HLRQ_LIBC_PTHREAD_COND_PTHREAD_COND_DESTROY_01}
 *
 * @design
 * 1. Set @p result to @p 0.
 *    @llrref{LLRQ_LIBC_PTHREAD_COND_PTHREAD_COND_DESTROY_03}
 * 2. Call @p msection_enter() with the address of @p{__libc_thread_section}.
 *    @llrref{LLRQ_LIBC_PTHREAD_COND_PTHREAD_COND_DESTROY_03}
 * 3. If @p{cond->__state} is not equal to @p{__PTHREAD_COND_VALID}:
 *    @llrref{LLRQ_LIBC_PTHREAD_COND_PTHREAD_COND_DESTROY_01}
 *    1. Set @p result to @p{EINVAL}.
 * 4. Otherwise, if @p{cond->__waiting} is greater than @p{0U}:
 *    @llrref{LLRQ_LIBC_PTHREAD_COND_PTHREAD_COND_DESTROY_02}
 *    1. Set @p result to @p{EBUSY}.
 * 5. Otherwise: @llrref{LLRQ_LIBC_PTHREAD_COND_PTHREAD_COND_DESTROY_03}
 *    1. Set @p{cond->__state} to @p{0U}.
 * 6. Call @p msection_leave() with the address of @p{__libc_thread_section}.
 *    @llrref{LLRQ_LIBC_PTHREAD_COND_PTHREAD_COND_DESTROY_03}
 * 7. Return @p result.
 *    @llrref{LLRQ_LIBC_PTHREAD_COND_PTHREAD_COND_DESTROY_01},
 *    @llrref{LLRQ_LIBC_PTHREAD_COND_PTHREAD_COND_DESTROY_02},
 *    @llrref{LLRQ_LIBC_PTHREAD_COND_PTHREAD_COND_DESTROY_03}
 *
 * @calls
 * - msection_enter()
 * - msection_leave()
 */
int pthread_cond_destroy(pthread_cond_t *cond)
{
    int result = 0;

    msection_enter(&__libc_thread_section);
    if (cond->__state != __PTHREAD_COND_VALID) {
        result = EINVAL;
    } else if (cond->__waiting > 0U) {
        result = EBUSY;
    } else {
        cond->__state = 0U;
    }
    msection_leave(&__libc_thread_section);

    return result;
}

/**
 * @funcname pthread_cond_wait
 *
 * @description
 * Unlocks a mutex, waits until another thread calls pthread_cond_signal() or
 * pthread_cond_broadcast() for a condition variable, and locks the mutex again
 * (POSIX.1-2024). The caller then has to look again whether its condition is
 * true: another thread may have changed it in between, and the wait also ends
 * when a function has handled a signal.
 *
 * @params
 * @table
 * @row{cond, pthread_cond_t *, [in,out] The condition variable.}
 * @row{mutex, pthread_mutex_t *, [in,out] The mutex, which the calling thread
 *   owns.}
 * @endtable
 *
 * @return 0; EINVAL if one of the objects isn't initialized; EPERM if the
 *         thread doesn't own the mutex; EDEADLK if it may not wait; or the
 *         error with which it couldn't lock the mutex again.
 *
 * @globals
 * None.
 *
 * @locals
 * None.
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_PTHREAD_COND_PTHREAD_COND_WAIT_01}: If the calling thread
 *   owns the mutex at @p mutex, @p pthread_cond_wait() shall unlock it, let the
 *   thread wait at the condition variable at @p cond until another thread wakes
 *   it, without a time limit, make it the owner of the mutex again and return
 *   0.
 *   @traced_from{SRQ_LIBC_PTHREAD_050, SRQ_LIBC_PTHREAD_051}
 *   @traces_to{LLRQ_LIBC_PTHREAD_COND_PTHREAD_COND_WAIT_01}
 * - @hlrid{HLRQ_LIBC_PTHREAD_COND_PTHREAD_COND_WAIT_02}: If a function handles
 *   a signal in the waiting thread, @p pthread_cond_wait() shall then make this
 *   thread the owner of the mutex again and return 0.
 *   @traced_from{SRQ_LIBC_PTHREAD_055}
 *   @traces_to{LLRQ_LIBC_PTHREAD_COND_PTHREAD_COND_WAIT_01}
 * - @hlrid{HLRQ_LIBC_PTHREAD_COND_PTHREAD_COND_WAIT_03}: If the object at
 *   @p cond is not an initialized condition variable or the one at @p mutex is
 *   not an initialized mutex, @p pthread_cond_wait() shall return @p{EINVAL}
 *   and leave the mutex as it is.
 *   @traced_from{SRQ_LIBC_PTHREAD_050, SRQ_LIBC_PTHREAD_018}
 *   @traces_to{LLRQ_LIBC_PTHREAD_COND_PTHREAD_COND_WAIT_01}
 * - @hlrid{HLRQ_LIBC_PTHREAD_COND_PTHREAD_COND_WAIT_04}: If the calling thread
 *   does not own the mutex, @p pthread_cond_wait() shall return @p{EPERM} and
 *   leave it as it is.
 *   @traced_from{SRQ_LIBC_PTHREAD_050, SRQ_LIBC_PTHREAD_018}
 *   @traces_to{LLRQ_LIBC_PTHREAD_COND_PTHREAD_COND_WAIT_01}
 * - @hlrid{HLRQ_LIBC_PTHREAD_COND_PTHREAD_COND_WAIT_05}: If the calling thread
 *   may not wait, since it is the error handler or has locked the preemption,
 *   @p pthread_cond_wait() shall return @p{EDEADLK}.
 *   @traced_from{SRQ_LIBC_PTHREAD_050, SRQ_LIBC_PTHREAD_018}
 *   @traces_to{LLRQ_LIBC_PTHREAD_COND_PTHREAD_COND_WAIT_01}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_PTHREAD_COND_PTHREAD_COND_WAIT_01}: @p pthread_cond_wait()
 *   shall call @p wait_at() once with @p cond, @p mutex and NULL, and return
 *   its result.
 *   @traced_from{HLRQ_LIBC_PTHREAD_COND_PTHREAD_COND_WAIT_01,
 *     HLRQ_LIBC_PTHREAD_COND_PTHREAD_COND_WAIT_02,
 *     HLRQ_LIBC_PTHREAD_COND_PTHREAD_COND_WAIT_03,
 *     HLRQ_LIBC_PTHREAD_COND_PTHREAD_COND_WAIT_04,
 *     HLRQ_LIBC_PTHREAD_COND_PTHREAD_COND_WAIT_05}
 *
 * @design
 * 1. Return the result of @p wait_at() with the arguments @p cond, @p mutex and
 *    NULL. @llrref{LLRQ_LIBC_PTHREAD_COND_PTHREAD_COND_WAIT_01}
 *
 * @calls
 * - wait_at()
 */
int pthread_cond_wait(pthread_cond_t *cond, pthread_mutex_t *mutex)
{
    return wait_at(cond, mutex, NULL);
}

/**
 * @funcname pthread_cond_timedwait
 *
 * @description
 * Waits at a condition variable as pthread_cond_wait() does, but at most until
 * a time (POSIX.1-2024). The clock of this time is that of the condition
 * variable (pthread_condattr_setclock()).
 *
 * @params
 * @table
 * @row{cond, pthread_cond_t *, [in,out] The condition variable.}
 * @row{mutex, pthread_mutex_t *, [in,out] The mutex, which the calling thread
 *   owns.}
 * @row{abstime, const struct timespec *, [in] The time.}
 * @endtable
 *
 * @return 0; ETIMEDOUT if the time came first; EINVAL if one of the objects
 *         isn't initialized or the nanoseconds of the time are wrong; EPERM if
 *         the thread doesn't own the mutex; EDEADLK if it may not wait; or the
 *         error with which it couldn't lock the mutex again.
 *
 * @globals
 * None.
 *
 * @locals
 * None.
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_PTHREAD_COND_PTHREAD_COND_TIMEDWAIT_01}: If the calling
 *   thread owns the mutex at @p mutex, @p pthread_cond_timedwait() shall unlock
 *   it, let the thread wait at the condition variable at @p cond, and, when
 *   another thread wakes it before the time at @p abstime, make it the owner of
 *   the mutex again and return 0.
 *   @traced_from{SRQ_LIBC_PTHREAD_052, SRQ_LIBC_PTHREAD_051}
 *   @traces_to{LLRQ_LIBC_PTHREAD_COND_PTHREAD_COND_TIMEDWAIT_01}
 * - @hlrid{HLRQ_LIBC_PTHREAD_COND_PTHREAD_COND_TIMEDWAIT_02}: If the time at
 *   @p abstime, of the clock of the condition variable, comes before that, or
 *   is over when the function is called, @p pthread_cond_timedwait() shall make
 *   the calling thread the owner of the mutex again and return @p{ETIMEDOUT}.
 *   @traced_from{SRQ_LIBC_PTHREAD_052, SRQ_LIBC_PTHREAD_018}
 *   @traces_to{LLRQ_LIBC_PTHREAD_COND_PTHREAD_COND_TIMEDWAIT_01}
 * - @hlrid{HLRQ_LIBC_PTHREAD_COND_PTHREAD_COND_TIMEDWAIT_03}: If a function
 *   handles a signal in the waiting thread, @p pthread_cond_timedwait() shall
 *   then make this thread the owner of the mutex again and return 0.
 *   @traced_from{SRQ_LIBC_PTHREAD_055}
 *   @traces_to{LLRQ_LIBC_PTHREAD_COND_PTHREAD_COND_TIMEDWAIT_01}
 * - @hlrid{HLRQ_LIBC_PTHREAD_COND_PTHREAD_COND_TIMEDWAIT_04}: If the object at
 *   @p cond is not an initialized condition variable, the one at @p mutex is
 *   not an initialized mutex, or the nanoseconds at @p abstime are less than 0
 *   or greater than 999999999, @p pthread_cond_timedwait() shall return
 *   @p{EINVAL} and leave the mutex as it is.
 *   @traced_from{SRQ_LIBC_PTHREAD_052, SRQ_LIBC_PTHREAD_018}
 *   @traces_to{LLRQ_LIBC_PTHREAD_COND_PTHREAD_COND_TIMEDWAIT_01}
 * - @hlrid{HLRQ_LIBC_PTHREAD_COND_PTHREAD_COND_TIMEDWAIT_05}: If the calling
 *   thread does not own the mutex, @p pthread_cond_timedwait() shall return
 *   @p{EPERM} and leave it as it is.
 *   @traced_from{SRQ_LIBC_PTHREAD_052, SRQ_LIBC_PTHREAD_018}
 *   @traces_to{LLRQ_LIBC_PTHREAD_COND_PTHREAD_COND_TIMEDWAIT_01}
 * - @hlrid{HLRQ_LIBC_PTHREAD_COND_PTHREAD_COND_TIMEDWAIT_06}: If the calling
 *   thread may not wait, since it is the error handler or has locked the
 *   preemption, @p pthread_cond_timedwait() shall return @p{EDEADLK}.
 *   @traced_from{SRQ_LIBC_PTHREAD_052, SRQ_LIBC_PTHREAD_018}
 *   @traces_to{LLRQ_LIBC_PTHREAD_COND_PTHREAD_COND_TIMEDWAIT_01}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_PTHREAD_COND_PTHREAD_COND_TIMEDWAIT_01}:
 *   @p pthread_cond_timedwait() shall call @p wait_at() once with @p cond,
 *   @p mutex and @p abstime, and return its result.
 *   @traced_from{HLRQ_LIBC_PTHREAD_COND_PTHREAD_COND_TIMEDWAIT_01,
 *     HLRQ_LIBC_PTHREAD_COND_PTHREAD_COND_TIMEDWAIT_02,
 *     HLRQ_LIBC_PTHREAD_COND_PTHREAD_COND_TIMEDWAIT_03,
 *     HLRQ_LIBC_PTHREAD_COND_PTHREAD_COND_TIMEDWAIT_04,
 *     HLRQ_LIBC_PTHREAD_COND_PTHREAD_COND_TIMEDWAIT_05,
 *     HLRQ_LIBC_PTHREAD_COND_PTHREAD_COND_TIMEDWAIT_06}
 *
 * @design
 * 1. Return the result of @p wait_at() with the arguments @p cond, @p mutex and
 *    @p abstime. @llrref{LLRQ_LIBC_PTHREAD_COND_PTHREAD_COND_TIMEDWAIT_01}
 *
 * @calls
 * - wait_at()
 */
int pthread_cond_timedwait(pthread_cond_t *cond, pthread_mutex_t *mutex,
                           const struct timespec *abstime)
{
    return wait_at(cond, mutex, abstime);
}

/**
 * @funcname pthread_cond_signal
 *
 * @description
 * Wakes one thread that waits at a condition variable (POSIX.1-2024): the one
 * with the highest priority, and of several that which has waited the longest.
 * The calling thread usually owns the mutex of the waiting ones, but needn't.
 *
 * @params
 * @table
 * @row{cond, pthread_cond_t *, [in,out] The condition variable.}
 * @endtable
 *
 * @return 0; EINVAL if the condition variable isn't initialized.
 *
 * @globals
 * None.
 *
 * @locals
 * None.
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_PTHREAD_COND_PTHREAD_COND_SIGNAL_01}: If threads wait at
 *   the condition variable at @p cond, @p pthread_cond_signal() shall wake the
 *   one with the highest priority, and of several that which has waited the
 *   longest, and return 0.
 *   @traced_from{SRQ_LIBC_PTHREAD_053}
 *   @traces_to{LLRQ_LIBC_PTHREAD_COND_PTHREAD_COND_SIGNAL_01}
 * - @hlrid{HLRQ_LIBC_PTHREAD_COND_PTHREAD_COND_SIGNAL_02}: If no thread waits
 *   at the condition variable, @p pthread_cond_signal() shall leave it as it is
 *   and return 0.
 *   @traced_from{SRQ_LIBC_PTHREAD_053}
 *   @traces_to{LLRQ_LIBC_PTHREAD_COND_PTHREAD_COND_SIGNAL_01}
 * - @hlrid{HLRQ_LIBC_PTHREAD_COND_PTHREAD_COND_SIGNAL_03}: If the object at
 *   @p cond is not an initialized condition variable, @p pthread_cond_signal()
 *   shall return @p{EINVAL}.
 *   @traced_from{SRQ_LIBC_PTHREAD_053, SRQ_LIBC_PTHREAD_018}
 *   @traces_to{LLRQ_LIBC_PTHREAD_COND_PTHREAD_COND_SIGNAL_01}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_PTHREAD_COND_PTHREAD_COND_SIGNAL_01}:
 *   @p pthread_cond_signal() shall call @p wake_threads() once with @p cond and
 *   false, and return its result.
 *   @traced_from{HLRQ_LIBC_PTHREAD_COND_PTHREAD_COND_SIGNAL_01,
 *     HLRQ_LIBC_PTHREAD_COND_PTHREAD_COND_SIGNAL_02,
 *     HLRQ_LIBC_PTHREAD_COND_PTHREAD_COND_SIGNAL_03}
 *
 * @design
 * 1. Return the result of @p wake_threads() with the arguments @p cond and
 *    false. @llrref{LLRQ_LIBC_PTHREAD_COND_PTHREAD_COND_SIGNAL_01}
 *
 * @calls
 * - wake_threads()
 */
int pthread_cond_signal(pthread_cond_t *cond)
{
    return wake_threads(cond, false);
}

/**
 * @funcname pthread_cond_broadcast
 *
 * @description
 * Wakes all threads that wait at a condition variable (POSIX.1-2024). They get
 * their mutex one after the other, the one with the highest priority first.
 *
 * @params
 * @table
 * @row{cond, pthread_cond_t *, [in,out] The condition variable.}
 * @endtable
 *
 * @return 0; EINVAL if the condition variable isn't initialized.
 *
 * @globals
 * None.
 *
 * @locals
 * None.
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_PTHREAD_COND_PTHREAD_COND_BROADCAST_01}:
 *   @p pthread_cond_broadcast() shall wake all threads that wait at the
 *   condition variable at @p cond, also if there is none, and return 0.
 *   @traced_from{SRQ_LIBC_PTHREAD_054}
 *   @traces_to{LLRQ_LIBC_PTHREAD_COND_PTHREAD_COND_BROADCAST_01}
 * - @hlrid{HLRQ_LIBC_PTHREAD_COND_PTHREAD_COND_BROADCAST_02}: If the object at
 *   @p cond is not an initialized condition variable,
 *   @p pthread_cond_broadcast() shall return @p{EINVAL}.
 *   @traced_from{SRQ_LIBC_PTHREAD_054, SRQ_LIBC_PTHREAD_018}
 *   @traces_to{LLRQ_LIBC_PTHREAD_COND_PTHREAD_COND_BROADCAST_01}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_PTHREAD_COND_PTHREAD_COND_BROADCAST_01}:
 *   @p pthread_cond_broadcast() shall call @p wake_threads() once with @p cond
 *   and true, and return its result.
 *   @traced_from{HLRQ_LIBC_PTHREAD_COND_PTHREAD_COND_BROADCAST_01,
 *     HLRQ_LIBC_PTHREAD_COND_PTHREAD_COND_BROADCAST_02}
 *
 * @design
 * 1. Return the result of @p wake_threads() with the arguments @p cond and
 *    true. @llrref{LLRQ_LIBC_PTHREAD_COND_PTHREAD_COND_BROADCAST_01}
 *
 * @calls
 * - wake_threads()
 */
int pthread_cond_broadcast(pthread_cond_t *cond)
{
    return wake_threads(cond, true);
}
