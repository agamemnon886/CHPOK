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
 *
 * Modified by Kirill Brazhnikov, 2026-12-31: the clock of a time limit is an
 * argument of __libc_wait(), and the result of a function comes from
 * __libc_result(). sem_clockwait() and sem_destroy() are new. A signal can
 * interrupt a thread that waits: try_semaphore().
 */

/*
	The semaphores of libc, whether they have a name or not. The value of a
	semaphore says how many threads can still lock it. If threads wait for
	it, the thread that unlocks it gives it to the first one of them: the
	value stays 0, and nobody else can lock it in between.
*/

/*
	MISRA C:2025 Rule 21.10 deviation (this file): a time limit is a struct
	timespec of <time.h>.
*/

/**
 * @file
 * sem_init(), sem_destroy() and the functions of libc that lock and unlock a
 * semaphore.
 */

#include <errno.h>
#include <limits.h>
#include <semaphore.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <time.h>
#include <kernel_shared_data.h>
#include <msection.h>
#include <posix_config.h>
#include "../pthread/pthread_internal.h"
#include "semaphore_internal.h"

/**
 * @funcname try_semaphore
 *
 * @description
 * Locks a semaphore, or lets the calling thread wait until it has locked the
 * semaphore, a time has come or a signal interrupts it. A function has handled
 * this signal when try_semaphore() returns.
 *
 * @params
 * @table
 * @row{sem, sem_t *, [in,out] The semaphore.}
 * @row{may_wait, bool, [in] Whether the thread waits if the value is 0.}
 * @row{clk_id, clockid_t, [in] The clock of the limit.}
 * @row{limit, const struct timespec *, [in] The time of this clock at which the
 *   wait ends, or NULL for none.}
 * @row{place, uint64_t *, [in,out] The place among the waiting threads, 0 at
 *   first.}
 * @row{before, uint32_t, [in] What @p interruptions of the calling thread was
 *   before: if it is another number now, a signal has come just before.}
 * @endtable
 *
 * @return 0; EINVAL if the object isn't a semaphore, or if the thread would
 *         have to wait and the clock or the time limit is none; EAGAIN if the
 *         value is 0 and the thread doesn't wait; EDEADLK if it may not wait;
 *         ETIMEDOUT if the time has come; EINTR if a signal has come before.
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
 * @row{error, int, The number of the error, or 0}
 * @row{self, const __libc_thread_t *, What libc keeps for the calling thread}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_SEMAPHORE_TRY_SEMAPHORE_01}: If the value of the semaphore
 *   at @p sem is greater than 0, @p try_semaphore() shall decrement it and
 *   return 0.
 *   @traced_from{SRQ_LIBC_SEM_010, SRQ_LIBC_SEM_011, SRQ_LIBC_SEM_012,
 *     SRQ_LIBC_SEM_017}
 *   @traces_to{LLRQ_LIBC_SEMAPHORE_TRY_SEMAPHORE_01,
 *     LLRQ_LIBC_SEMAPHORE_TRY_SEMAPHORE_06}
 * - @hlrid{HLRQ_LIBC_SEMAPHORE_TRY_SEMAPHORE_02}: If the value of the semaphore
 *   is 0 and @p may_wait is true, @p try_semaphore() shall wait until another
 *   thread unlocks the semaphore for the calling one, and then return 0.
 *   @traced_from{SRQ_LIBC_SEM_010, SRQ_LIBC_SEM_012, SRQ_LIBC_SEM_017}
 *   @traces_to{LLRQ_LIBC_SEMAPHORE_TRY_SEMAPHORE_05,
 *     LLRQ_LIBC_SEMAPHORE_TRY_SEMAPHORE_06}
 * - @hlrid{HLRQ_LIBC_SEMAPHORE_TRY_SEMAPHORE_03}: If the clock @p clk_id
 *   reaches the time of @p limit before that, @p try_semaphore() shall return
 *   @p{ETIMEDOUT}, and the semaphore is as before.
 *   @traced_from{SRQ_LIBC_SEM_012, SRQ_LIBC_SEM_017}
 *   @traces_to{LLRQ_LIBC_SEMAPHORE_TRY_SEMAPHORE_05}
 * - @hlrid{HLRQ_LIBC_SEMAPHORE_TRY_SEMAPHORE_04}: If the object at @p sem is
 *   not a semaphore, @p try_semaphore() shall return @p{EINVAL}.
 *   @traced_from{SRQ_LIBC_SEM_010}
 *   @traces_to{LLRQ_LIBC_SEMAPHORE_TRY_SEMAPHORE_02}
 * - @hlrid{HLRQ_LIBC_SEMAPHORE_TRY_SEMAPHORE_05}: If the value of the semaphore
 *   is 0 and @p may_wait is false, @p try_semaphore() shall return @p{EAGAIN}.
 *   @traced_from{SRQ_LIBC_SEM_011}
 *   @traces_to{LLRQ_LIBC_SEMAPHORE_TRY_SEMAPHORE_03}
 * - @hlrid{HLRQ_LIBC_SEMAPHORE_TRY_SEMAPHORE_06}: If the calling thread would
 *   have to wait, and the nanoseconds of @p limit are less than 0 or not less
 *   than 1000000000, @p try_semaphore() shall return @p{EINVAL} without
 *   waiting.
 *   @traced_from{SRQ_LIBC_SEM_012, SRQ_LIBC_SEM_017}
 *   @traces_to{LLRQ_LIBC_SEMAPHORE_TRY_SEMAPHORE_04}
 * - @hlrid{HLRQ_LIBC_SEMAPHORE_TRY_SEMAPHORE_07}: If the calling thread would
 *   have to wait and may not, @p try_semaphore() shall return @p{EDEADLK}.
 *   @traced_from{SRQ_LIBC_SEM_010, SRQ_LIBC_SEM_012, SRQ_LIBC_SEM_017}
 *   @traces_to{LLRQ_LIBC_SEMAPHORE_TRY_SEMAPHORE_05}
 * - @hlrid{HLRQ_LIBC_SEMAPHORE_TRY_SEMAPHORE_08}: If the calling thread would
 *   have to wait, and @p clk_id is neither @p{CLOCK_REALTIME} nor
 *   @p{CLOCK_MONOTONIC}, @p try_semaphore() shall return @p{EINVAL} without
 *   waiting.
 *   @traced_from{SRQ_LIBC_SEM_017}
 *   @traces_to{LLRQ_LIBC_SEMAPHORE_TRY_SEMAPHORE_05}
 * - @hlrid{HLRQ_LIBC_SEMAPHORE_TRY_SEMAPHORE_09}: If a signal comes for the
 *   calling thread while it waits, or a function has handled one just before so
 *   that @p before is no longer the number of interruptions, @p try_semaphore()
 *   shall return @p{EINTR}, and the semaphore is as before.
 *   @traced_from{SRQ_LIBC_SIGNAL_029}
 *   @traces_to{LLRQ_LIBC_SEMAPHORE_TRY_SEMAPHORE_05,
 *     LLRQ_LIBC_SEMAPHORE_TRY_SEMAPHORE_07}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_SEMAPHORE_TRY_SEMAPHORE_01}: If @p{__state} of @p sem is
 *   @p{SEMAPHORE_VALID} and its @p{__value} is greater than 0,
 *   @p try_semaphore() shall decrement @p{__value} and return 0.
 *   @traced_from{HLRQ_LIBC_SEMAPHORE_TRY_SEMAPHORE_01}
 * - @llrid{LLRQ_LIBC_SEMAPHORE_TRY_SEMAPHORE_02}: If @p{__state} of @p sem is
 *   not @p{SEMAPHORE_VALID}, @p try_semaphore() shall return @p{EINVAL} and
 *   leave the object as it is.
 *   @traced_from{HLRQ_LIBC_SEMAPHORE_TRY_SEMAPHORE_04}
 * - @llrid{LLRQ_LIBC_SEMAPHORE_TRY_SEMAPHORE_03}: If @p{__state} of @p sem is
 *   @p{SEMAPHORE_VALID}, its @p{__value} is 0 and @p may_wait is false,
 *   @p try_semaphore() shall return @p{EAGAIN} and leave the semaphore as it
 *   is.
 *   @traced_from{HLRQ_LIBC_SEMAPHORE_TRY_SEMAPHORE_05}
 * - @llrid{LLRQ_LIBC_SEMAPHORE_TRY_SEMAPHORE_04}: If @p{__state} of @p sem is
 *   @p{SEMAPHORE_VALID}, its @p{__value} is 0, @p may_wait is true and
 *   @p{__libc_is_limit()} returns false for @p limit, @p try_semaphore() shall
 *   return @p{EINVAL} without waiting.
 *   @traced_from{HLRQ_LIBC_SEMAPHORE_TRY_SEMAPHORE_06}
 * - @llrid{LLRQ_LIBC_SEMAPHORE_TRY_SEMAPHORE_05}: If @p{__state} of @p sem is
 *   @p{SEMAPHORE_VALID}, its @p{__value} is 0, @p may_wait is true,
 *   @p{__libc_is_limit()} returns true for @p{limit}, and @p interruptions of
 *   the calling thread is equal to @p{before}, @p try_semaphore() shall call
 *   @p{__libc_wait()} once with the address of its @p{__waiting}, @p clk_id,
 *   @p limit and @p place, and return the result.
 *   @traced_from{HLRQ_LIBC_SEMAPHORE_TRY_SEMAPHORE_02,
 *     HLRQ_LIBC_SEMAPHORE_TRY_SEMAPHORE_03,
 *     HLRQ_LIBC_SEMAPHORE_TRY_SEMAPHORE_07,
 *     HLRQ_LIBC_SEMAPHORE_TRY_SEMAPHORE_08,
 *     HLRQ_LIBC_SEMAPHORE_TRY_SEMAPHORE_09}
 * - @llrid{LLRQ_LIBC_SEMAPHORE_TRY_SEMAPHORE_06}: @p try_semaphore() shall do
 *   all this between one call of @p msection_enter() and one of
 *   @p msection_leave() with @p{__libc_thread_section}.
 *   @traced_from{HLRQ_LIBC_SEMAPHORE_TRY_SEMAPHORE_01,
 *     HLRQ_LIBC_SEMAPHORE_TRY_SEMAPHORE_02}
 * - @llrid{LLRQ_LIBC_SEMAPHORE_TRY_SEMAPHORE_07}: If @p{__state} of @p sem is
 *   @p{SEMAPHORE_VALID}, its @p{__value} is 0, @p may_wait is true,
 *   @p{__libc_is_limit()} returns true for @p{limit}, and @p interruptions of
 *   the calling thread is not equal to @p{before}, @p try_semaphore() shall
 *   return @p{EINTR} without waiting.
 *   @traced_from{HLRQ_LIBC_SEMAPHORE_TRY_SEMAPHORE_09}
 *
 * @design
 * 1. Set @p self to the address of
 *    @p{posix_config_threads[kshd.current_thread_id]}.
 *    @llrref{LLRQ_LIBC_SEMAPHORE_TRY_SEMAPHORE_05},
 *    @llrref{LLRQ_LIBC_SEMAPHORE_TRY_SEMAPHORE_07}
 * 2. Set @p error to @p 0. @llrref{LLRQ_LIBC_SEMAPHORE_TRY_SEMAPHORE_01}
 * 3. Call @p msection_enter() with the address of @p{__libc_thread_section}.
 *    @llrref{LLRQ_LIBC_SEMAPHORE_TRY_SEMAPHORE_06}
 * 4. If @p{sem->__state} is not equal to @p{SEMAPHORE_VALID}:
 *    @llrref{LLRQ_LIBC_SEMAPHORE_TRY_SEMAPHORE_02}
 *    1. Set @p error to @p{EINVAL}.
 * 5. Otherwise, if @p{sem->__value} is greater than @p{0U}:
 *    @llrref{LLRQ_LIBC_SEMAPHORE_TRY_SEMAPHORE_01}
 *    1. Decrement @p{sem->__value}.
 * 6. Otherwise, if @p may_wait is false:
 *    @llrref{LLRQ_LIBC_SEMAPHORE_TRY_SEMAPHORE_03}
 *    1. Set @p error to @p{EAGAIN}.
 * 7. Otherwise, if @p{__libc_is_limit(limit)} is false:
 *    @llrref{LLRQ_LIBC_SEMAPHORE_TRY_SEMAPHORE_04}
 *    1. Set @p error to @p{EINVAL}.
 * 8. Otherwise, if @p{self->interruptions} is not equal to @p{before}:
 *    @llrref{LLRQ_LIBC_SEMAPHORE_TRY_SEMAPHORE_07}
 *    1. Set @p error to @p{EINTR}.
 * 9. Otherwise: @llrref{LLRQ_LIBC_SEMAPHORE_TRY_SEMAPHORE_05}
 *    1. Call @p{__libc_wait()} with the arguments the address of
 *       @p{sem->__waiting}, @p clk_id, @p limit and @p place, and store the
 *       result in @p error.
 * 10. Call @p msection_leave() with the address of @p{__libc_thread_section}.
 *     @llrref{LLRQ_LIBC_SEMAPHORE_TRY_SEMAPHORE_06}
 * 11. Return @p error. @llrref{LLRQ_LIBC_SEMAPHORE_TRY_SEMAPHORE_01},
 *     @llrref{LLRQ_LIBC_SEMAPHORE_TRY_SEMAPHORE_02},
 *     @llrref{LLRQ_LIBC_SEMAPHORE_TRY_SEMAPHORE_03},
 *     @llrref{LLRQ_LIBC_SEMAPHORE_TRY_SEMAPHORE_04},
 *     @llrref{LLRQ_LIBC_SEMAPHORE_TRY_SEMAPHORE_05},
 *     @llrref{LLRQ_LIBC_SEMAPHORE_TRY_SEMAPHORE_07}
 *
 * @calls
 * - msection_enter()
 * - `__libc_is_limit()`
 * - `__libc_wait()`
 * - msection_leave()
 */
static int try_semaphore(sem_t *sem, bool may_wait, clockid_t clk_id,
                         const struct timespec *limit, uint64_t *place,
                         uint32_t before)
{
    const __libc_thread_t *self =
        &posix_config_threads[kshd.current_thread_id];
    int error = 0;

    msection_enter(&__libc_thread_section);
    if (sem->__state != SEMAPHORE_VALID) {
        error = EINVAL;
    } else if (sem->__value > 0U) {
        sem->__value--;
    } else if (!may_wait) {
        error = EAGAIN;
    } else if (!__libc_is_limit(limit)) {
        error = EINVAL;
    } else if (self->interruptions != before) {
        // The signal has come after the last look at the number.
        error = EINTR;
    } else {
        // The thread that unlocks the semaphore gives it to this one.
        error = __libc_wait(&sem->__waiting, clk_id, limit, place);
    }
    msection_leave(&__libc_thread_section);

    return error;
}

/**
 * @funcname lock_semaphore
 *
 * @description
 * Locks a semaphore: the common part of sem_wait(), sem_trywait(),
 * sem_timedwait() and sem_clockwait().
 *
 * If a signal interrupts the thread, it waits again after a function has
 * handled the signal if the action of the signal has the flag SA_RESTART. This
 * function also finds that no signal was handled: another thread may have taken
 * it.
 *
 * @params
 * @table
 * @row{sem, sem_t *, [in,out] The semaphore.}
 * @row{may_wait, bool, [in] Whether the thread waits if the value is 0.}
 * @row{clk_id, clockid_t, [in] The clock of the limit.}
 * @row{limit, const struct timespec *, [in] The time of this clock at which the
 *   wait ends, or NULL for none.}
 * @endtable
 *
 * @return The result of try_semaphore(). EINTR only if a function has handled a
 *         signal without the flag SA_RESTART.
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
 * @row{place, uint64_t, The place among the waiting threads}
 * @row{self, const __libc_thread_t *, What libc keeps for the calling thread}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_SEMAPHORE_LOCK_SEMAPHORE_01}: @p lock_semaphore() shall
 *   lock the semaphore at @p sem, or return an error, as @p try_semaphore()
 *   does.
 *   @traced_from{SRQ_LIBC_SEM_010, SRQ_LIBC_SEM_011, SRQ_LIBC_SEM_012,
 *     SRQ_LIBC_SEM_017}
 *   @traces_to{LLRQ_LIBC_SEMAPHORE_LOCK_SEMAPHORE_01}
 * - @hlrid{HLRQ_LIBC_SEMAPHORE_LOCK_SEMAPHORE_02}: If a function handles a
 *   signal in the calling thread while it waits, and the action of the signal
 *   has not the flag @p{SA_RESTART}, @p lock_semaphore() shall return
 *   @p{EINTR}.
 *   @traced_from{SRQ_LIBC_SIGNAL_029}
 *   @traces_to{LLRQ_LIBC_SEMAPHORE_LOCK_SEMAPHORE_02}
 * - @hlrid{HLRQ_LIBC_SEMAPHORE_LOCK_SEMAPHORE_03}: If only signals whose
 *   actions have the flag @p{SA_RESTART} interrupt the calling thread,
 *   @p lock_semaphore() shall let it wait again after they were handled, with
 *   the same place among the waiting threads and until the same time.
 *   @traced_from{SRQ_LIBC_SIGNAL_029}
 *   @traces_to{LLRQ_LIBC_SEMAPHORE_LOCK_SEMAPHORE_03}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_SEMAPHORE_LOCK_SEMAPHORE_01}: @p lock_semaphore() shall
 *   call @p try_semaphore() with @p sem, @p may_wait, @p clk_id, @p{limit}, the
 *   address of a number that is 0 at first and @p interruptions of the calling
 *   thread at the start, and return its last result.
 *   @traced_from{HLRQ_LIBC_SEMAPHORE_LOCK_SEMAPHORE_01}
 * - @llrid{LLRQ_LIBC_SEMAPHORE_LOCK_SEMAPHORE_02}: If @p try_semaphore()
 *   returns @p{EINTR}, and @p interruptions of the calling thread is another
 *   number than at the start, @p lock_semaphore() shall return @p{EINTR}.
 *   @traced_from{HLRQ_LIBC_SEMAPHORE_LOCK_SEMAPHORE_02}
 * - @llrid{LLRQ_LIBC_SEMAPHORE_LOCK_SEMAPHORE_03}: If @p try_semaphore()
 *   returns @p{EINTR}, and @p interruptions of the calling thread is the same
 *   as at the start, @p lock_semaphore() shall call it again with the same
 *   arguments.
 *   @traced_from{HLRQ_LIBC_SEMAPHORE_LOCK_SEMAPHORE_03}
 *
 * @design
 * 1. Set @p self to the address of
 *    @p{posix_config_threads[kshd.current_thread_id]}.
 *    @llrref{LLRQ_LIBC_SEMAPHORE_LOCK_SEMAPHORE_02},
 *    @llrref{LLRQ_LIBC_SEMAPHORE_LOCK_SEMAPHORE_03}
 * 2. Set @p before to @p{self->interruptions}.
 *    @llrref{LLRQ_LIBC_SEMAPHORE_LOCK_SEMAPHORE_02},
 *    @llrref{LLRQ_LIBC_SEMAPHORE_LOCK_SEMAPHORE_03}
 * 3. Set @p place to @p{0U}. @llrref{LLRQ_LIBC_SEMAPHORE_LOCK_SEMAPHORE_01}
 * 4. Repeat the following while @p error is equal to @p{EINTR} and
 *    @p{self->interruptions} is equal to @p before (at least once):
 *    @llrref{LLRQ_LIBC_SEMAPHORE_LOCK_SEMAPHORE_01},
 *    @llrref{LLRQ_LIBC_SEMAPHORE_LOCK_SEMAPHORE_02},
 *    @llrref{LLRQ_LIBC_SEMAPHORE_LOCK_SEMAPHORE_03}
 *    1. Call @p try_semaphore() with the arguments @p sem, @p may_wait,
 *       @p clk_id, @p{limit}, the address of @p place and @p before, and store
 *       the result in @p error. @llrref{LLRQ_LIBC_SEMAPHORE_LOCK_SEMAPHORE_01}
 * 5. Return @p error. @llrref{LLRQ_LIBC_SEMAPHORE_LOCK_SEMAPHORE_01}
 *
 * @calls
 * - try_semaphore()
 */
static int lock_semaphore(sem_t *sem, bool may_wait, clockid_t clk_id,
                          const struct timespec *limit)
{
    const __libc_thread_t *self =
        &posix_config_threads[kshd.current_thread_id];
    const uint32_t before = self->interruptions;
    uint64_t place = 0U;
    int error;

    // The function that handles a signal has run when try_semaphore() returns.
    do {
        error = try_semaphore(sem, may_wait, clk_id, limit, &place, before);
    } while ((error == EINTR) && (self->interruptions == before));

    return error;
}

/**
 * @funcname sem_init
 *
 * @description
 * Initializes a semaphore without a name (POSIX.1-2024). What the object
 * contained before doesn't matter, also if it was a semaphore that
 * sem_destroy() hasn't destroyed. Only one for which threads wait is refused.
 *
 * @params
 * @table
 * @row{sem, sem_t *, [out] The semaphore.}
 * @row{pshared, int, [in] 0: the semaphore is for the threads of the partition.
 *   No other value is supported, since a partition is a process of its own.}
 * @row{value, unsigned int, [in] Its first value, at most @p{SEM_VALUE_MAX}.}
 * @endtable
 *
 * @return 0; -1 if there is an error, with its number in errno: EINVAL if the
 *         value is too large, ENOTSUP for a semaphore that is shared between
 *         processes, EBUSY if threads wait for the semaphore.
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
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_SEMAPHORE_SEM_INIT_01}: If @p pshared is 0, @p value is at
 *   most 2147483647 and no thread waits for a semaphore at @p sem,
 *   @p sem_init() shall make the object at @p sem a semaphore with the value
 *   @p value and return 0.
 *   @traced_from{SRQ_LIBC_SEM_003}
 *   @traces_to{LLRQ_LIBC_SEMAPHORE_SEM_INIT_01}
 * - @hlrid{HLRQ_LIBC_SEMAPHORE_SEM_INIT_02}: If @p value is greater than
 *   2147483647, @p sem_init() shall return -1 and store @p{EINVAL} in
 *   @p{errno}.
 *   @traced_from{SRQ_LIBC_SEM_003, SRQ_LIBC_ERRNO_003}
 *   @traces_to{LLRQ_LIBC_SEMAPHORE_SEM_INIT_02}
 * - @hlrid{HLRQ_LIBC_SEMAPHORE_SEM_INIT_03}: If @p value is at most 2147483647
 *   and @p pshared is not 0, @p sem_init() shall return -1 and store
 *   @p{ENOTSUP} in @p{errno}.
 *   @traced_from{SRQ_LIBC_SEM_003, SRQ_LIBC_ERRNO_003}
 *   @traces_to{LLRQ_LIBC_SEMAPHORE_SEM_INIT_03}
 * - @hlrid{HLRQ_LIBC_SEMAPHORE_SEM_INIT_04}: If @p value is at most 2147483647,
 *   @p pshared is 0 and threads wait for the semaphore at @p sem, @p sem_init()
 *   shall return -1, store @p{EBUSY} in @p{errno} and leave the semaphore as it
 *   is.
 *   @traced_from{SRQ_LIBC_SEM_003, SRQ_LIBC_ERRNO_003}
 *   @traces_to{LLRQ_LIBC_SEMAPHORE_SEM_INIT_04}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_SEMAPHORE_SEM_INIT_01}: If @p value is not greater than
 *   @p{SEM_VALUE_MAX}, @p pshared is 0 and @p{__libc_is_waited_for()} returns
 *   false for the address of @p{__waiting} of @p sem, @p sem_init() shall set,
 *   in @p sem, @p{__state} to @p{SEMAPHORE_VALID}, @p{__value} to @p value and
 *   @p{__waiting} to 0, in the critical section @p{__libc_thread_section}, and
 *   return 0.
 *   @traced_from{HLRQ_LIBC_SEMAPHORE_SEM_INIT_01}
 * - @llrid{LLRQ_LIBC_SEMAPHORE_SEM_INIT_02}: If @p value is greater than
 *   @p{SEM_VALUE_MAX}, @p sem_init() shall return the result of
 *   @p{__libc_result()} for @p{EINVAL} and leave @p sem as it is.
 *   @traced_from{HLRQ_LIBC_SEMAPHORE_SEM_INIT_02}
 * - @llrid{LLRQ_LIBC_SEMAPHORE_SEM_INIT_03}: If @p value is not greater than
 *   @p{SEM_VALUE_MAX} and @p pshared is not 0, @p sem_init() shall return the
 *   result of @p{__libc_result()} for @p{ENOTSUP} and leave @p sem as
 *   it is.
 *   @traced_from{HLRQ_LIBC_SEMAPHORE_SEM_INIT_03}
 * - @llrid{LLRQ_LIBC_SEMAPHORE_SEM_INIT_04}: If @p value is not greater than
 *   @p{SEM_VALUE_MAX}, @p pshared is 0 and @p{__libc_is_waited_for()} returns
 *   true for this address, @p sem_init() shall return the result of
 *   @p{__libc_result()} for @p{EBUSY} and leave @p sem as it is.
 *   @traced_from{HLRQ_LIBC_SEMAPHORE_SEM_INIT_04}
 *
 * @design
 * 1. Set @p error to @p 0. @llrref{LLRQ_LIBC_SEMAPHORE_SEM_INIT_01}
 * 2. Call @p msection_enter() with the address of @p{__libc_thread_section}.
 *    @llrref{LLRQ_LIBC_SEMAPHORE_SEM_INIT_01}
 * 3. If @p value is greater than @p{(unsigned int) SEM_VALUE_MAX}:
 *    @llrref{LLRQ_LIBC_SEMAPHORE_SEM_INIT_02}
 *    1. Set @p error to @p{EINVAL}.
 * 4. Otherwise, if @p pshared is not equal to @p 0:
 *    @llrref{LLRQ_LIBC_SEMAPHORE_SEM_INIT_03}
 *    1. Set @p error to @p{ENOTSUP}.
 * 5. Otherwise, if @p{__libc_is_waited_for(&sem->__waiting)} is true:
 *    @llrref{LLRQ_LIBC_SEMAPHORE_SEM_INIT_04}
 *    1. Set @p error to @p{EBUSY}.
 * 6. Otherwise: @llrref{LLRQ_LIBC_SEMAPHORE_SEM_INIT_01}
 *    1. Set @p{sem->__state} to @p{SEMAPHORE_VALID}.
 *    2. Set @p{sem->__value} to @p value.
 *    3. Set @p{sem->__waiting} to @p{0U}.
 * 7. Call @p msection_leave() with the address of @p{__libc_thread_section}.
 *    @llrref{LLRQ_LIBC_SEMAPHORE_SEM_INIT_01}
 * 8. Return @p{__libc_result(error)}.
 *    @llrref{LLRQ_LIBC_SEMAPHORE_SEM_INIT_01},
 *    @llrref{LLRQ_LIBC_SEMAPHORE_SEM_INIT_02},
 *    @llrref{LLRQ_LIBC_SEMAPHORE_SEM_INIT_03},
 *    @llrref{LLRQ_LIBC_SEMAPHORE_SEM_INIT_04}
 *
 * @calls
 * - msection_enter()
 * - `__libc_is_waited_for()`
 * - msection_leave()
 * - `__libc_result()`
 */
int sem_init(sem_t *sem, int pshared, unsigned int value)
{
    int error = 0;

    msection_enter(&__libc_thread_section);
    if (value > (unsigned int) SEM_VALUE_MAX) {
        error = EINVAL;
    } else if (pshared != 0) {
        error = ENOTSUP;
    } else if (__libc_is_waited_for(&sem->__waiting)) {
        error = EBUSY;
    } else {
        sem->__state = SEMAPHORE_VALID;
        sem->__value = value;
        sem->__waiting = 0U;
    }
    msection_leave(&__libc_thread_section);

    return __libc_result(error);
}

/**
 * @funcname sem_destroy
 *
 * @description
 * Ends the use of a semaphore that sem_init() has initialized (POSIX.1-2024).
 * The other functions refuse it from then on, until sem_init() initializes it
 * again. A semaphore with a name, and one for which threads wait, are refused.
 *
 * @params
 * @table
 * @row{sem, sem_t *, [in,out] The semaphore.}
 * @endtable
 *
 * @return 0; -1 if there is an error, with its number in errno: EINVAL if the
 *         object isn't a semaphore, or if it has a name; EBUSY if threads wait
 *         for it.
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
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_SEMAPHORE_SEM_DESTROY_01}: If the object at @p sem is a
 *   semaphore without a name for which no thread waits, @p sem_destroy() shall
 *   let the other functions refuse it until it is initialized again, and return
 *   0.
 *   @traced_from{SRQ_LIBC_SEM_015}
 *   @traces_to{LLRQ_LIBC_SEMAPHORE_SEM_DESTROY_01}
 * - @hlrid{HLRQ_LIBC_SEMAPHORE_SEM_DESTROY_02}: If the object at @p sem is not
 *   a semaphore, @p sem_destroy() shall return -1, store @p{EINVAL} in
 *   @p{errno} and leave the object as it is.
 *   @traced_from{SRQ_LIBC_SEM_015, SRQ_LIBC_ERRNO_003}
 *   @traces_to{LLRQ_LIBC_SEMAPHORE_SEM_DESTROY_02}
 * - @hlrid{HLRQ_LIBC_SEMAPHORE_SEM_DESTROY_03}: If the object at @p sem is a
 *   semaphore that @p sem_open() has opened, @p sem_destroy() shall return -1,
 *   store @p{EINVAL} in @p{errno} and leave the semaphore as it is.
 *   @traced_from{SRQ_LIBC_SEM_015, SRQ_LIBC_ERRNO_003}
 *   @traces_to{LLRQ_LIBC_SEMAPHORE_SEM_DESTROY_03}
 * - @hlrid{HLRQ_LIBC_SEMAPHORE_SEM_DESTROY_04}: If the object at @p sem is a
 *   semaphore without a name, and threads wait for it, @p sem_destroy() shall
 *   return -1, store @p{EBUSY} in @p{errno} and leave the semaphore as it is.
 *   @traced_from{SRQ_LIBC_SEM_015, SRQ_LIBC_ERRNO_003}
 *   @traces_to{LLRQ_LIBC_SEMAPHORE_SEM_DESTROY_04}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_SEMAPHORE_SEM_DESTROY_01}: If @p{__state} of @p sem is
 *   @p{SEMAPHORE_VALID}, @p{__libc_find_named()} returns NULL for @p sem, and
 *   its @p{__waiting} is 0, @p sem_destroy() shall set @p{__state} to 0, in the
 *   critical section @p{__libc_thread_section}, and return 0.
 *   @traced_from{HLRQ_LIBC_SEMAPHORE_SEM_DESTROY_01}
 * - @llrid{LLRQ_LIBC_SEMAPHORE_SEM_DESTROY_02}: If @p{__state} of @p sem is not
 *   @p{SEMAPHORE_VALID}, @p sem_destroy() shall return the result of
 *   @p{__libc_result()} for @p{EINVAL} and leave the object as it is.
 *   @traced_from{HLRQ_LIBC_SEMAPHORE_SEM_DESTROY_02}
 * - @llrid{LLRQ_LIBC_SEMAPHORE_SEM_DESTROY_03}: If @p{__state} of @p sem is
 *   @p{SEMAPHORE_VALID} and @p{__libc_find_named()} does not return NULL for
 *   @p sem, @p sem_destroy() shall return the result of @p{__libc_result()} for
 *   @p{EINVAL} and leave the semaphore as it is.
 *   @traced_from{HLRQ_LIBC_SEMAPHORE_SEM_DESTROY_03}
 * - @llrid{LLRQ_LIBC_SEMAPHORE_SEM_DESTROY_04}: If @p{__state} of @p sem is
 *   @p{SEMAPHORE_VALID}, @p{__libc_find_named()} returns NULL for @p sem, and
 *   its @p{__waiting} is not 0, @p sem_destroy() shall return the result of
 *   @p{__libc_result()} for @p{EBUSY} and leave the semaphore as it is.
 *   @traced_from{HLRQ_LIBC_SEMAPHORE_SEM_DESTROY_04}
 *
 * @design
 * 1. Set @p error to @p 0. @llrref{LLRQ_LIBC_SEMAPHORE_SEM_DESTROY_01}
 * 2. Call @p msection_enter() with the address of @p{__libc_thread_section}.
 *    @llrref{LLRQ_LIBC_SEMAPHORE_SEM_DESTROY_01}
 * 3. If @p{sem->__state} is not equal to @p{SEMAPHORE_VALID} or
 *    @p{__libc_find_named(sem)} is not NULL:
 *    @llrref{LLRQ_LIBC_SEMAPHORE_SEM_DESTROY_02},
 *    @llrref{LLRQ_LIBC_SEMAPHORE_SEM_DESTROY_03}
 *    1. Set @p error to @p{EINVAL}.
 * 4. Otherwise, if @p{sem->__waiting} is greater than @p{0U}:
 *    @llrref{LLRQ_LIBC_SEMAPHORE_SEM_DESTROY_04}
 *    1. Set @p error to @p{EBUSY}.
 * 5. Otherwise: @llrref{LLRQ_LIBC_SEMAPHORE_SEM_DESTROY_01}
 *    1. Set @p{sem->__state} to @p{0U}.
 * 6. Call @p msection_leave() with the address of @p{__libc_thread_section}.
 *    @llrref{LLRQ_LIBC_SEMAPHORE_SEM_DESTROY_01}
 * 7. Return @p{__libc_result(error)}.
 *    @llrref{LLRQ_LIBC_SEMAPHORE_SEM_DESTROY_01},
 *    @llrref{LLRQ_LIBC_SEMAPHORE_SEM_DESTROY_02},
 *    @llrref{LLRQ_LIBC_SEMAPHORE_SEM_DESTROY_03},
 *    @llrref{LLRQ_LIBC_SEMAPHORE_SEM_DESTROY_04}
 *
 * @calls
 * - msection_enter()
 * - `__libc_find_named()`
 * - msection_leave()
 * - `__libc_result()`
 */
int sem_destroy(sem_t *sem)
{
    int error = 0;

    msection_enter(&__libc_thread_section);
    if ((sem->__state != SEMAPHORE_VALID) ||
        (__libc_find_named(sem) != NULL)) {
        error = EINVAL;
    } else if (sem->__waiting > 0U) {
        error = EBUSY;
    } else {
        sem->__state = 0U;
    }
    msection_leave(&__libc_thread_section);

    return __libc_result(error);
}

/**
 * @funcname sem_wait
 *
 * @description
 * Locks a semaphore (POSIX.1-2024): decrements its value. If it is 0, the
 * thread waits until another one unlocks the semaphore.
 *
 * @params
 * @table
 * @row{sem, sem_t *, [in,out] The semaphore.}
 * @endtable
 *
 * @return 0; -1 if there is an error, with its number in errno: EINVAL if the
 *         object isn't a semaphore, EINTR if a function has handled a signal
 *         without the flag SA_RESTART, EDEADLK if the thread may not wait.
 *
 * @globals
 * None.
 *
 * @locals
 * None.
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_SEMAPHORE_SEM_WAIT_01}: If the value of the semaphore at
 *   @p sem is greater than 0, @p sem_wait() shall decrement it and return 0.
 *   @traced_from{SRQ_LIBC_SEM_010}
 *   @traces_to{LLRQ_LIBC_SEMAPHORE_SEM_WAIT_01}
 * - @hlrid{HLRQ_LIBC_SEMAPHORE_SEM_WAIT_02}: If the value of the semaphore is
 *   0, @p sem_wait() shall wait until another thread unlocks the semaphore for
 *   the calling one, and then return 0.
 *   @traced_from{SRQ_LIBC_SEM_010}
 *   @traces_to{LLRQ_LIBC_SEMAPHORE_SEM_WAIT_01}
 * - @hlrid{HLRQ_LIBC_SEMAPHORE_SEM_WAIT_03}: If the object at @p sem is not a
 *   semaphore, or a named one that is not open, @p sem_wait() shall return -1
 *   and store @p{EINVAL} in @p{errno}.
 *   @traced_from{SRQ_LIBC_SEM_010, SRQ_LIBC_ERRNO_003}
 *   @traces_to{LLRQ_LIBC_SEMAPHORE_SEM_WAIT_01}
 * - @hlrid{HLRQ_LIBC_SEMAPHORE_SEM_WAIT_04}: If the calling thread would have
 *   to wait and may not, @p sem_wait() shall return -1 and store @p{EDEADLK} in
 *   @p{errno}.
 *   @traced_from{SRQ_LIBC_SEM_010, SRQ_LIBC_ERRNO_003}
 *   @traces_to{LLRQ_LIBC_SEMAPHORE_SEM_WAIT_01}
 * - @hlrid{HLRQ_LIBC_SEMAPHORE_SEM_WAIT_05}: If a function handles a signal in
 *   the calling thread while it waits, and the action of the signal has not the
 *   flag @p{SA_RESTART}, @p sem_wait() shall return -1 and store @p{EINTR} in
 *   @p{errno}.
 *   @traced_from{SRQ_LIBC_SIGNAL_029, SRQ_LIBC_ERRNO_003}
 *   @traces_to{LLRQ_LIBC_SEMAPHORE_SEM_WAIT_01}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_SEMAPHORE_SEM_WAIT_01}: @p sem_wait() shall call
 *   @p lock_semaphore() once with @p sem, true, @p{CLOCK_REALTIME} and NULL,
 *   and return the result of @p{__libc_result()} for its result.
 *   @traced_from{HLRQ_LIBC_SEMAPHORE_SEM_WAIT_01,
 *     HLRQ_LIBC_SEMAPHORE_SEM_WAIT_02, HLRQ_LIBC_SEMAPHORE_SEM_WAIT_03,
 *     HLRQ_LIBC_SEMAPHORE_SEM_WAIT_04, HLRQ_LIBC_SEMAPHORE_SEM_WAIT_05}
 *
 * @design
 * 1. Return
 *    @p{__libc_result(lock_semaphore(sem, true, CLOCK_REALTIME, NULL))}.
 *    @llrref{LLRQ_LIBC_SEMAPHORE_SEM_WAIT_01}
 *
 * @calls
 * - lock_semaphore()
 * - `__libc_result()`
 */
int sem_wait(sem_t *sem)
{
    return __libc_result(lock_semaphore(sem, true, CLOCK_REALTIME, NULL));
}

/**
 * @funcname sem_trywait
 *
 * @description
 * Locks a semaphore if its value isn't 0 (POSIX.1-2024). It never waits.
 *
 * @params
 * @table
 * @row{sem, sem_t *, [in,out] The semaphore.}
 * @endtable
 *
 * @return 0; -1 if there is an error, with its number in errno: EAGAIN if the
 *         value is 0, EINVAL if the object isn't a semaphore.
 *
 * @globals
 * None.
 *
 * @locals
 * None.
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_SEMAPHORE_SEM_TRYWAIT_01}: If the value of the semaphore
 *   at @p sem is greater than 0, @p sem_trywait() shall decrement it and return
 *   0.
 *   @traced_from{SRQ_LIBC_SEM_011}
 *   @traces_to{LLRQ_LIBC_SEMAPHORE_SEM_TRYWAIT_01}
 * - @hlrid{HLRQ_LIBC_SEMAPHORE_SEM_TRYWAIT_02}: If the value of the semaphore
 *   is 0, @p sem_trywait() shall return -1 without waiting and store @p{EAGAIN}
 *   in @p{errno}.
 *   @traced_from{SRQ_LIBC_SEM_011, SRQ_LIBC_ERRNO_003}
 *   @traces_to{LLRQ_LIBC_SEMAPHORE_SEM_TRYWAIT_01}
 * - @hlrid{HLRQ_LIBC_SEMAPHORE_SEM_TRYWAIT_03}: If the object at @p sem is not
 *   a semaphore, or a named one that is not open, @p sem_trywait() shall return
 *   -1 and store @p{EINVAL} in @p{errno}.
 *   @traced_from{SRQ_LIBC_SEM_011, SRQ_LIBC_ERRNO_003}
 *   @traces_to{LLRQ_LIBC_SEMAPHORE_SEM_TRYWAIT_01}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_SEMAPHORE_SEM_TRYWAIT_01}: @p sem_trywait() shall call
 *   @p lock_semaphore() once with @p sem, false, @p{CLOCK_REALTIME} and NULL,
 *   and return the result of @p{__libc_result()} for its result.
 *   @traced_from{HLRQ_LIBC_SEMAPHORE_SEM_TRYWAIT_01,
 *     HLRQ_LIBC_SEMAPHORE_SEM_TRYWAIT_02, HLRQ_LIBC_SEMAPHORE_SEM_TRYWAIT_03}
 *
 * @design
 * 1. Return
 *    @p{__libc_result(lock_semaphore(sem, false, CLOCK_REALTIME, NULL))}.
 *    @llrref{LLRQ_LIBC_SEMAPHORE_SEM_TRYWAIT_01}
 *
 * @calls
 * - lock_semaphore()
 * - `__libc_result()`
 */
int sem_trywait(sem_t *sem)
{
    return __libc_result(lock_semaphore(sem, false, CLOCK_REALTIME, NULL));
}

/**
 * @funcname sem_timedwait
 *
 * @description
 * Locks a semaphore as sem_wait(), but waits only until a time (POSIX.1-2024).
 * The time counts only if the thread has to wait: if the value isn't 0, the
 * semaphore is locked, also if the time is over or wrong.
 *
 * @params
 * @table
 * @row{sem, sem_t *, [in,out] The semaphore.}
 * @row{abstime, const struct timespec *, [in] The time of CLOCK_REALTIME at
 *   which the wait ends.}
 * @endtable
 *
 * @return 0; -1 if there is an error, with its number in errno: ETIMEDOUT if
 *         the time has come before the thread got the semaphore, EINVAL if the
 *         object isn't a semaphore, or if the thread would have to wait and the
 *         nanoseconds of the time are wrong, EINTR if a function has handled
 *         a signal without the flag SA_RESTART, EDEADLK if it may not wait.
 *
 * @globals
 * None.
 *
 * @locals
 * None.
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_SEMAPHORE_SEM_TIMEDWAIT_01}: If the value of the semaphore
 *   at @p sem is greater than 0, @p sem_timedwait() shall decrement it and
 *   return 0, whatever @p abstime is.
 *   @traced_from{SRQ_LIBC_SEM_012}
 *   @traces_to{LLRQ_LIBC_SEMAPHORE_SEM_TIMEDWAIT_01}
 * - @hlrid{HLRQ_LIBC_SEMAPHORE_SEM_TIMEDWAIT_02}: If the value of the semaphore
 *   is 0, @p sem_timedwait() shall wait until another thread unlocks the
 *   semaphore for the calling one, and then return 0.
 *   @traced_from{SRQ_LIBC_SEM_012}
 *   @traces_to{LLRQ_LIBC_SEMAPHORE_SEM_TIMEDWAIT_01}
 * - @hlrid{HLRQ_LIBC_SEMAPHORE_SEM_TIMEDWAIT_03}: If the clock
 *   @p{CLOCK_REALTIME} reaches the time @p abstime before that, or has reached
 *   it before the call, @p sem_timedwait() shall return -1 and store
 *   @p{ETIMEDOUT} in @p{errno}.
 *   @traced_from{SRQ_LIBC_SEM_012, SRQ_LIBC_ERRNO_003}
 *   @traces_to{LLRQ_LIBC_SEMAPHORE_SEM_TIMEDWAIT_01}
 * - @hlrid{HLRQ_LIBC_SEMAPHORE_SEM_TIMEDWAIT_04}: If the object at @p sem is
 *   not a semaphore, or a named one that is not open, @p sem_timedwait() shall
 *   return -1 and store @p{EINVAL} in @p{errno}.
 *   @traced_from{SRQ_LIBC_SEM_012, SRQ_LIBC_ERRNO_003}
 *   @traces_to{LLRQ_LIBC_SEMAPHORE_SEM_TIMEDWAIT_01}
 * - @hlrid{HLRQ_LIBC_SEMAPHORE_SEM_TIMEDWAIT_05}: If the calling thread would
 *   have to wait, and the nanoseconds of @p abstime are less than 0 or not less
 *   than 1000000000, @p sem_timedwait() shall return -1 without waiting and
 *   store @p{EINVAL} in @p{errno}.
 *   @traced_from{SRQ_LIBC_SEM_012, SRQ_LIBC_ERRNO_003}
 *   @traces_to{LLRQ_LIBC_SEMAPHORE_SEM_TIMEDWAIT_01}
 * - @hlrid{HLRQ_LIBC_SEMAPHORE_SEM_TIMEDWAIT_06}: If the calling thread would
 *   have to wait and may not, @p sem_timedwait() shall return -1 and store
 *   @p{EDEADLK} in @p{errno}.
 *   @traced_from{SRQ_LIBC_SEM_012, SRQ_LIBC_ERRNO_003}
 *   @traces_to{LLRQ_LIBC_SEMAPHORE_SEM_TIMEDWAIT_01}
 * - @hlrid{HLRQ_LIBC_SEMAPHORE_SEM_TIMEDWAIT_07}: If a function handles a
 *   signal in the calling thread while it waits, and the action of the signal
 *   has not the flag @p{SA_RESTART}, @p sem_timedwait() shall return -1 and
 *   store @p{EINTR} in @p{errno}.
 *   @traced_from{SRQ_LIBC_SIGNAL_029, SRQ_LIBC_ERRNO_003}
 *   @traces_to{LLRQ_LIBC_SEMAPHORE_SEM_TIMEDWAIT_01}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_SEMAPHORE_SEM_TIMEDWAIT_01}: @p sem_timedwait() shall call
 *   @p lock_semaphore() once with @p sem, true, @p{CLOCK_REALTIME} and
 *   @p abstime, and return the result of @p{__libc_result()} for its result.
 *   @traced_from{HLRQ_LIBC_SEMAPHORE_SEM_TIMEDWAIT_01,
 *     HLRQ_LIBC_SEMAPHORE_SEM_TIMEDWAIT_02,
 *     HLRQ_LIBC_SEMAPHORE_SEM_TIMEDWAIT_03,
 *     HLRQ_LIBC_SEMAPHORE_SEM_TIMEDWAIT_04,
 *     HLRQ_LIBC_SEMAPHORE_SEM_TIMEDWAIT_05,
 *     HLRQ_LIBC_SEMAPHORE_SEM_TIMEDWAIT_06,
 *     HLRQ_LIBC_SEMAPHORE_SEM_TIMEDWAIT_07}
 *
 * @design
 * 1. Return
 *    @p{__libc_result(lock_semaphore(sem, true, CLOCK_REALTIME, abstime))}.
 *    @llrref{LLRQ_LIBC_SEMAPHORE_SEM_TIMEDWAIT_01}
 *
 * @calls
 * - lock_semaphore()
 * - `__libc_result()`
 */
int sem_timedwait(sem_t *sem, const struct timespec *abstime)
{
    return __libc_result(lock_semaphore(sem, true, CLOCK_REALTIME, abstime));
}

/**
 * @funcname sem_clockwait
 *
 * @description
 * Locks a semaphore as sem_timedwait(), but the caller chooses the clock of the
 * time (POSIX.1-2024). The clock and the time count only if the thread has to
 * wait: if the value isn't 0, the semaphore is locked, whatever they are.
 *
 * @params
 * @table
 * @row{sem, sem_t *, [in,out] The semaphore.}
 * @row{clock_id, clockid_t, [in] The clock: CLOCK_REALTIME or CLOCK_MONOTONIC.}
 * @row{abstime, const struct timespec *, [in] The time of this clock at which
 *   the wait ends.}
 * @endtable
 *
 * @return 0; -1 if there is an error, with its number in errno: ETIMEDOUT if
 *         the time has come before the thread got the semaphore, EINVAL if the
 *         object isn't a semaphore, or if the thread would have to wait and the
 *         clock is another one or the nanoseconds of the time are wrong,
 *         EINTR if a function has handled a signal without the flag
 *         SA_RESTART, EDEADLK if it may not wait.
 *
 * @globals
 * None.
 *
 * @locals
 * None.
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_SEMAPHORE_SEM_CLOCKWAIT_01}: If the value of the semaphore
 *   at @p sem is greater than 0, @p sem_clockwait() shall decrement it and
 *   return 0, whatever @p clock_id and @p abstime are.
 *   @traced_from{SRQ_LIBC_SEM_017}
 *   @traces_to{LLRQ_LIBC_SEMAPHORE_SEM_CLOCKWAIT_01}
 * - @hlrid{HLRQ_LIBC_SEMAPHORE_SEM_CLOCKWAIT_02}: If the value of the semaphore
 *   is 0, @p sem_clockwait() shall wait until another thread unlocks the
 *   semaphore for the calling one, and then return 0.
 *   @traced_from{SRQ_LIBC_SEM_017}
 *   @traces_to{LLRQ_LIBC_SEMAPHORE_SEM_CLOCKWAIT_01}
 * - @hlrid{HLRQ_LIBC_SEMAPHORE_SEM_CLOCKWAIT_03}: If the clock @p clock_id
 *   reaches the time @p abstime before that, or has reached it before the call,
 *   @p sem_clockwait() shall return -1 and store @p{ETIMEDOUT} in @p{errno}.
 *   @traced_from{SRQ_LIBC_SEM_017, SRQ_LIBC_ERRNO_003}
 *   @traces_to{LLRQ_LIBC_SEMAPHORE_SEM_CLOCKWAIT_01}
 * - @hlrid{HLRQ_LIBC_SEMAPHORE_SEM_CLOCKWAIT_04}: If the object at @p sem is
 *   not a semaphore, or a named one that is not open, @p sem_clockwait() shall
 *   return -1 and store @p{EINVAL} in @p{errno}.
 *   @traced_from{SRQ_LIBC_SEM_017, SRQ_LIBC_ERRNO_003}
 *   @traces_to{LLRQ_LIBC_SEMAPHORE_SEM_CLOCKWAIT_01}
 * - @hlrid{HLRQ_LIBC_SEMAPHORE_SEM_CLOCKWAIT_05}: If the calling thread would
 *   have to wait, and @p clock_id is neither @p{CLOCK_REALTIME} nor
 *   @p{CLOCK_MONOTONIC}, @p sem_clockwait() shall return -1 without waiting and
 *   store @p{EINVAL} in @p{errno}.
 *   @traced_from{SRQ_LIBC_SEM_017, SRQ_LIBC_ERRNO_003}
 *   @traces_to{LLRQ_LIBC_SEMAPHORE_SEM_CLOCKWAIT_01}
 * - @hlrid{HLRQ_LIBC_SEMAPHORE_SEM_CLOCKWAIT_06}: If the calling thread would
 *   have to wait, and the nanoseconds of @p abstime are less than 0 or not less
 *   than 1000000000, @p sem_clockwait() shall return -1 without waiting and
 *   store @p{EINVAL} in @p{errno}.
 *   @traced_from{SRQ_LIBC_SEM_017, SRQ_LIBC_ERRNO_003}
 *   @traces_to{LLRQ_LIBC_SEMAPHORE_SEM_CLOCKWAIT_01}
 * - @hlrid{HLRQ_LIBC_SEMAPHORE_SEM_CLOCKWAIT_07}: If the calling thread would
 *   have to wait and may not, @p sem_clockwait() shall return -1 and store
 *   @p{EDEADLK} in @p{errno}.
 *   @traced_from{SRQ_LIBC_SEM_017, SRQ_LIBC_ERRNO_003}
 *   @traces_to{LLRQ_LIBC_SEMAPHORE_SEM_CLOCKWAIT_01}
 * - @hlrid{HLRQ_LIBC_SEMAPHORE_SEM_CLOCKWAIT_08}: If a function handles a
 *   signal in the calling thread while it waits, and the action of the signal
 *   has not the flag @p{SA_RESTART}, @p sem_clockwait() shall return -1 and
 *   store @p{EINTR} in @p{errno}.
 *   @traced_from{SRQ_LIBC_SIGNAL_029, SRQ_LIBC_ERRNO_003}
 *   @traces_to{LLRQ_LIBC_SEMAPHORE_SEM_CLOCKWAIT_01}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_SEMAPHORE_SEM_CLOCKWAIT_01}: @p sem_clockwait() shall call
 *   @p lock_semaphore() once with @p sem, true, @p clock_id and @p abstime, and
 *   return the result of @p{__libc_result()} for its result.
 *   @traced_from{HLRQ_LIBC_SEMAPHORE_SEM_CLOCKWAIT_01,
 *     HLRQ_LIBC_SEMAPHORE_SEM_CLOCKWAIT_02,
 *     HLRQ_LIBC_SEMAPHORE_SEM_CLOCKWAIT_03,
 *     HLRQ_LIBC_SEMAPHORE_SEM_CLOCKWAIT_04,
 *     HLRQ_LIBC_SEMAPHORE_SEM_CLOCKWAIT_05,
 *     HLRQ_LIBC_SEMAPHORE_SEM_CLOCKWAIT_06,
 *     HLRQ_LIBC_SEMAPHORE_SEM_CLOCKWAIT_07,
 *     HLRQ_LIBC_SEMAPHORE_SEM_CLOCKWAIT_08}
 *
 * @design
 * 1. Return @p{__libc_result(lock_semaphore(sem, true, clock_id, abstime))}.
 *    @llrref{LLRQ_LIBC_SEMAPHORE_SEM_CLOCKWAIT_01}
 *
 * @calls
 * - lock_semaphore()
 * - `__libc_result()`
 */
int sem_clockwait(sem_t *sem, clockid_t clock_id,
                  const struct timespec *abstime)
{
    return __libc_result(lock_semaphore(sem, true, clock_id, abstime));
}

/**
 * @funcname sem_post
 *
 * @description
 * Unlocks a semaphore (POSIX.1-2024). If threads wait for it, the one with the
 * highest priority has locked it now, and of several that which has waited the
 * longest. If none waits, the value is incremented.
 *
 * @params
 * @table
 * @row{sem, sem_t *, [in,out] The semaphore.}
 * @endtable
 *
 * @return 0; -1 if there is an error, with its number in errno: EINVAL if the
 *         object isn't a semaphore, EOVERFLOW if its value would be too large.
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
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_SEMAPHORE_SEM_POST_01}: If no thread waits for the
 *   semaphore at @p sem and its value is less than 2147483647, @p sem_post()
 *   shall increment the value and return 0.
 *   @traced_from{SRQ_LIBC_SEM_013}
 *   @traces_to{LLRQ_LIBC_SEMAPHORE_SEM_POST_02,
 *     LLRQ_LIBC_SEMAPHORE_SEM_POST_05}
 * - @hlrid{HLRQ_LIBC_SEMAPHORE_SEM_POST_02}: If threads wait for the semaphore,
 *   @p sem_post() shall lock it for the one with the highest priority, and of
 *   several for that which has waited the longest, let it go on, leave the
 *   value 0 and return 0.
 *   @traced_from{SRQ_LIBC_SEM_013}
 *   @traces_to{LLRQ_LIBC_SEMAPHORE_SEM_POST_01,
 *     LLRQ_LIBC_SEMAPHORE_SEM_POST_05}
 * - @hlrid{HLRQ_LIBC_SEMAPHORE_SEM_POST_03}: If the value of the semaphore is
 *   2147483647, @p sem_post() shall return -1, store @p{EOVERFLOW} in @p{errno}
 *   and leave the semaphore as it is.
 *   @traced_from{SRQ_LIBC_SEM_013, SRQ_LIBC_ERRNO_003}
 *   @traces_to{LLRQ_LIBC_SEMAPHORE_SEM_POST_03}
 * - @hlrid{HLRQ_LIBC_SEMAPHORE_SEM_POST_04}: If the object at @p sem is not a
 *   semaphore, or a named one that is not open, @p sem_post() shall return -1
 *   and store @p{EINVAL} in @p{errno}.
 *   @traced_from{SRQ_LIBC_SEM_013, SRQ_LIBC_ERRNO_003}
 *   @traces_to{LLRQ_LIBC_SEMAPHORE_SEM_POST_04}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_SEMAPHORE_SEM_POST_01}: If @p{__state} of @p sem is
 *   @p{SEMAPHORE_VALID}, @p sem_post() shall call @p{__libc_wake_first()} once
 *   with the address of its @p{__waiting}, and return 0 without changing
 *   @p{__value} if the result is not @p{PTHREAD_ID_NONE}.
 *   @traced_from{HLRQ_LIBC_SEMAPHORE_SEM_POST_02}
 * - @llrid{LLRQ_LIBC_SEMAPHORE_SEM_POST_02}: If the result is
 *   @p{PTHREAD_ID_NONE} and @p{__value} of @p sem is less than
 *   @p{SEM_VALUE_MAX}, @p sem_post() shall increment @p{__value} and return 0.
 *   @traced_from{HLRQ_LIBC_SEMAPHORE_SEM_POST_01}
 * - @llrid{LLRQ_LIBC_SEMAPHORE_SEM_POST_03}: If the result is
 *   @p{PTHREAD_ID_NONE} and @p{__value} of @p sem is not less than
 *   @p{SEM_VALUE_MAX}, @p sem_post() shall return the result of
 *   @p{__libc_result()} for @p{EOVERFLOW} and leave @p{__value} as it
 *   is.
 *   @traced_from{HLRQ_LIBC_SEMAPHORE_SEM_POST_03}
 * - @llrid{LLRQ_LIBC_SEMAPHORE_SEM_POST_04}: If @p{__state} of @p sem is not
 *   @p{SEMAPHORE_VALID}, @p sem_post() shall return the result of
 *   @p{__libc_result()} for @p{EINVAL} and leave the object as it is.
 *   @traced_from{HLRQ_LIBC_SEMAPHORE_SEM_POST_04}
 * - @llrid{LLRQ_LIBC_SEMAPHORE_SEM_POST_05}: @p sem_post() shall do all this
 *   between one call of @p msection_enter() and one of @p msection_leave() with
 *   @p{__libc_thread_section}.
 *   @traced_from{HLRQ_LIBC_SEMAPHORE_SEM_POST_01,
 *     HLRQ_LIBC_SEMAPHORE_SEM_POST_02}
 *
 * @design
 * 1. Set @p error to @p 0. @llrref{LLRQ_LIBC_SEMAPHORE_SEM_POST_01},
 *    @llrref{LLRQ_LIBC_SEMAPHORE_SEM_POST_02}
 * 2. Call @p msection_enter() with the address of @p{__libc_thread_section}.
 *    @llrref{LLRQ_LIBC_SEMAPHORE_SEM_POST_05}
 * 3. If @p{sem->__state} is not equal to @p{SEMAPHORE_VALID}:
 *    @llrref{LLRQ_LIBC_SEMAPHORE_SEM_POST_04}
 *    1. Set @p error to @p{EINVAL}.
 * 4. Otherwise, if @p{__libc_wake_first(&sem->__waiting)} is equal to
 *    @p{PTHREAD_ID_NONE}: @llrref{LLRQ_LIBC_SEMAPHORE_SEM_POST_01},
 *    @llrref{LLRQ_LIBC_SEMAPHORE_SEM_POST_02},
 *    @llrref{LLRQ_LIBC_SEMAPHORE_SEM_POST_03}
 *    1. If @p{sem->__value} is less than @p{(unsigned int) SEM_VALUE_MAX}:
 *       @llrref{LLRQ_LIBC_SEMAPHORE_SEM_POST_02}
 *       1. Increment @p{sem->__value}.
 *    2. Otherwise: @llrref{LLRQ_LIBC_SEMAPHORE_SEM_POST_03}
 *       1. Set @p error to @p{EOVERFLOW}.
 * 5. Call @p msection_leave() with the address of @p{__libc_thread_section}.
 *    @llrref{LLRQ_LIBC_SEMAPHORE_SEM_POST_05}
 * 6. Return @p{__libc_result(error)}.
 *    @llrref{LLRQ_LIBC_SEMAPHORE_SEM_POST_01},
 *    @llrref{LLRQ_LIBC_SEMAPHORE_SEM_POST_02},
 *    @llrref{LLRQ_LIBC_SEMAPHORE_SEM_POST_03},
 *    @llrref{LLRQ_LIBC_SEMAPHORE_SEM_POST_04}
 *
 * @calls
 * - msection_enter()
 * - `__libc_wake_first()`
 * - msection_leave()
 * - `__libc_result()`
 */
int sem_post(sem_t *sem)
{
    int error = 0;

    msection_enter(&__libc_thread_section);
    if (sem->__state != SEMAPHORE_VALID) {
        error = EINVAL;
    } else if (__libc_wake_first(&sem->__waiting) == PTHREAD_ID_NONE) {
        if (sem->__value < (unsigned int) SEM_VALUE_MAX) {
            sem->__value++;
        } else {
            error = EOVERFLOW;
        }
    } else {
        // The woken thread has the semaphore: its value stays 0.
    }
    msection_leave(&__libc_thread_section);

    return __libc_result(error);
}

/**
 * @funcname sem_getvalue
 *
 * @description
 * Gives the value of a semaphore (POSIX.1-2024). If threads wait for it, this
 * is 0.
 *
 * @params
 * @table
 * @row{sem, sem_t *, [in] The semaphore.}
 * @row{sval, int *, [out] Its value.}
 * @endtable
 *
 * @return 0; -1 with EINVAL in errno if the object isn't a semaphore.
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
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_SEMAPHORE_SEM_GETVALUE_01}: If the object at @p sem is a
 *   semaphore, @p sem_getvalue() shall store its value at @p sval and return 0.
 *   @traced_from{SRQ_LIBC_SEM_014}
 *   @traces_to{LLRQ_LIBC_SEMAPHORE_SEM_GETVALUE_01}
 * - @hlrid{HLRQ_LIBC_SEMAPHORE_SEM_GETVALUE_02}: If the object at @p sem is not
 *   a semaphore, or a named one that is not open, @p sem_getvalue() shall
 *   return -1 and store @p{EINVAL} in @p{errno}.
 *   @traced_from{SRQ_LIBC_SEM_014, SRQ_LIBC_ERRNO_003}
 *   @traces_to{LLRQ_LIBC_SEMAPHORE_SEM_GETVALUE_02}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_SEMAPHORE_SEM_GETVALUE_01}: If @p{__state} of @p sem is
 *   @p{SEMAPHORE_VALID}, @p sem_getvalue() shall store @p{__value} of @p sem at
 *   @p sval, in the critical section @p{__libc_thread_section}, and return 0.
 *   @traced_from{HLRQ_LIBC_SEMAPHORE_SEM_GETVALUE_01}
 * - @llrid{LLRQ_LIBC_SEMAPHORE_SEM_GETVALUE_02}: If @p{__state} of @p sem is
 *   not @p{SEMAPHORE_VALID}, @p sem_getvalue() shall return the result of
 *   @p{__libc_result()} for @p{EINVAL} and store nothing at @p sval.
 *   @traced_from{HLRQ_LIBC_SEMAPHORE_SEM_GETVALUE_02}
 *
 * @design
 * 1. Set @p error to @p{EINVAL}. @llrref{LLRQ_LIBC_SEMAPHORE_SEM_GETVALUE_02}
 * 2. Call @p msection_enter() with the address of @p{__libc_thread_section}.
 *    @llrref{LLRQ_LIBC_SEMAPHORE_SEM_GETVALUE_01}
 * 3. If @p{sem->__state} is equal to @p{SEMAPHORE_VALID}:
 *    @llrref{LLRQ_LIBC_SEMAPHORE_SEM_GETVALUE_01},
 *    @llrref{LLRQ_LIBC_SEMAPHORE_SEM_GETVALUE_02}
 *    1. Set @p{*sval} to @p{(int) sem->__value}.
 *       @llrref{LLRQ_LIBC_SEMAPHORE_SEM_GETVALUE_01}
 *    2. Set @p error to @p 0. @llrref{LLRQ_LIBC_SEMAPHORE_SEM_GETVALUE_01}
 * 4. Call @p msection_leave() with the address of @p{__libc_thread_section}.
 *    @llrref{LLRQ_LIBC_SEMAPHORE_SEM_GETVALUE_01}
 * 5. Return @p{__libc_result(error)}.
 *    @llrref{LLRQ_LIBC_SEMAPHORE_SEM_GETVALUE_01},
 *    @llrref{LLRQ_LIBC_SEMAPHORE_SEM_GETVALUE_02}
 *
 * @calls
 * - msection_enter()
 * - msection_leave()
 * - `__libc_result()`
 */
/*
	MISRA C:2025 Rule 8.13 deviation: the standard gives this function its
	prototype, in which sem isn't a pointer to a const object.
*/
int sem_getvalue(sem_t *sem, int *sval)
{
    int error = EINVAL;

    msection_enter(&__libc_thread_section);
    if (sem->__state == SEMAPHORE_VALID) {
        *sval = (int) sem->__value;
        error = 0;
    }
    msection_leave(&__libc_thread_section);

    return __libc_result(error);
}
