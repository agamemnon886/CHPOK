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
	pthread_once() of libc: calls a function only the first time.

	A thread that comes while another one is in this function has to wait
	until it has returned. All objects of type pthread_once_t share one
	critical section and one queue: the calls are rare, and each thread that
	wakes up looks at its own object again.
*/

/**
 * @file
 * pthread_once() of libc.
 */

#include <errno.h>
#include <pthread.h>
#include <stdint.h>
#include <kernel_shared_data.h>
#include <msection.h>
#include "pthread_internal.h"

/**
 * @funcname pthread_once
 *
 * @description
 * Calls a function if no call with the same object has done it before
 * (POSIX.1-2024). When it returns 0, the function has returned, also if another
 * thread has called it.
 *
 * @params
 * @table
 * @row{once_control, pthread_once_t *, [in,out] The object, PTHREAD_ONCE_INIT
 *   at first.}
 * @row{init_routine, void (*)(void), [in] The function.}
 * @endtable
 *
 * @return 0; EINVAL if the object at @p once_control has a value that the
 *         library never gives it; EDEADLK if the calling thread would have to
 *         wait and may not.
 *
 * @globals
 * @table
 * @row{kshd, jet_kernel_shared_t, The data that the kernel shares with the
 *   partition: the ID of the current process}
 * @endtable
 *
 * @locals
 * @table
 * @row{error, int32_t, The result of the last wait, then that of the function}
 * @row{once_queue, static msection_wq_t, The threads that wait until a function
 *   has returned}
 * @row{once_section, static msection_t, The critical section of all objects of
 *   type pthread_once_t}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_PTHREAD_ONCE_PTHREAD_ONCE_01}: The first time that
 *   @p pthread_once() is called with an object that has the value
 *   @p{PTHREAD_ONCE_INIT}, it shall call @p init_routine once and return 0
 *   after this function has returned.
 *   @traced_from{SRQ_LIBC_PTHREAD_010}
 *   @traces_to{LLRQ_LIBC_PTHREAD_ONCE_PTHREAD_ONCE_03}
 * - @hlrid{HLRQ_LIBC_PTHREAD_ONCE_PTHREAD_ONCE_02}: If the function for the
 *   object at @p once_control has returned before, @p pthread_once() shall
 *   return 0 without calling a function.
 *   @traced_from{SRQ_LIBC_PTHREAD_010}
 *   @traces_to{LLRQ_LIBC_PTHREAD_ONCE_PTHREAD_ONCE_04}
 * - @hlrid{HLRQ_LIBC_PTHREAD_ONCE_PTHREAD_ONCE_03}: If another thread is in the
 *   function for the object at @p once_control, @p pthread_once() shall wait
 *   until it has returned, and then return 0 without calling a function.
 *   @traced_from{SRQ_LIBC_PTHREAD_010}
 *   @traces_to{LLRQ_LIBC_PTHREAD_ONCE_PTHREAD_ONCE_01,
 *     LLRQ_LIBC_PTHREAD_ONCE_PTHREAD_ONCE_03,
 *     LLRQ_LIBC_PTHREAD_ONCE_PTHREAD_ONCE_04}
 * - @hlrid{HLRQ_LIBC_PTHREAD_ONCE_PTHREAD_ONCE_04}: If the calling thread would
 *   have to wait and may not (it has locked the preemption, or it is the error
 *   handler), @p pthread_once() shall return @p{EDEADLK} without calling a
 *   function.
 *   @traced_from{SRQ_LIBC_PTHREAD_010, SRQ_LIBC_PTHREAD_018}
 *   @traces_to{LLRQ_LIBC_PTHREAD_ONCE_PTHREAD_ONCE_02}
 * - @hlrid{HLRQ_LIBC_PTHREAD_ONCE_PTHREAD_ONCE_05}: If the calling thread is
 *   stopped while it waits, @p pthread_once() shall let the other threads that
 *   wait go on as without it.
 *   @traced_from{SRQ_LIBC_PTHREAD_010}
 *   @traces_to{LLRQ_LIBC_PTHREAD_ONCE_PTHREAD_ONCE_02}
 * - @hlrid{HLRQ_LIBC_PTHREAD_ONCE_PTHREAD_ONCE_06}: If the object at
 *   @p once_control has neither the value @p{PTHREAD_ONCE_INIT} nor one that an
 *   earlier call has given it, @p pthread_once() shall return @p{EINVAL}
 *   without calling a function.
 *   @traced_from{SRQ_LIBC_PTHREAD_010, SRQ_LIBC_PTHREAD_018}
 *   @traces_to{LLRQ_LIBC_PTHREAD_ONCE_PTHREAD_ONCE_05}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_PTHREAD_ONCE_PTHREAD_ONCE_01}: @p pthread_once() shall
 *   read and write the object at @p once_control only in the critical section
 *   @p{once_section}, and, while the object is @p{PTHREAD_ONCE_RUNNING} and no
 *   wait has failed, put the thread at the end of @p{once_queue} with
 *   @p msection_wq_add() and call @p msection_wait() with an infinite time-out.
 *   @traced_from{HLRQ_LIBC_PTHREAD_ONCE_PTHREAD_ONCE_03}
 * - @llrid{LLRQ_LIBC_PTHREAD_ONCE_PTHREAD_ONCE_02}: If @p msection_wait()
 *   doesn't return @p{EOK}, @p pthread_once() shall take the thread out of
 *   @p{once_queue} with @p msection_wq_del(), and return the result of
 *   @p msection_wait() without calling @p init_routine.
 *   @traced_from{HLRQ_LIBC_PTHREAD_ONCE_PTHREAD_ONCE_04,
 *     HLRQ_LIBC_PTHREAD_ONCE_PTHREAD_ONCE_05}
 * - @llrid{LLRQ_LIBC_PTHREAD_ONCE_PTHREAD_ONCE_03}: If no wait has failed and
 *   the object is @p{PTHREAD_ONCE_INIT}, @p pthread_once() shall set it to
 *   @p{PTHREAD_ONCE_RUNNING}, call @p init_routine once outside
 *   @p{once_section}, then set the object to @p{PTHREAD_ONCE_DONE}, wake all
 *   threads of @p{once_queue} with @p msection_wq_notify(), take them out of
 *   it, and return 0.
 *   @traced_from{HLRQ_LIBC_PTHREAD_ONCE_PTHREAD_ONCE_01,
 *     HLRQ_LIBC_PTHREAD_ONCE_PTHREAD_ONCE_03}
 * - @llrid{LLRQ_LIBC_PTHREAD_ONCE_PTHREAD_ONCE_04}: If no wait has failed and
 *   the object is @p{PTHREAD_ONCE_DONE}, @p pthread_once() shall return 0
 *   without calling @p init_routine.
 *   @traced_from{HLRQ_LIBC_PTHREAD_ONCE_PTHREAD_ONCE_02,
 *     HLRQ_LIBC_PTHREAD_ONCE_PTHREAD_ONCE_03}
 * - @llrid{LLRQ_LIBC_PTHREAD_ONCE_PTHREAD_ONCE_05}: If no wait has failed and
 *   the object is neither @p{PTHREAD_ONCE_INIT} nor @p{PTHREAD_ONCE_DONE},
 *   @p pthread_once() shall return @p{EINVAL} without calling @p init_routine.
 *   @traced_from{HLRQ_LIBC_PTHREAD_ONCE_PTHREAD_ONCE_06}
 *
 * @design
 * 1. Set @p error to @p{EOK}. @llrref{LLRQ_LIBC_PTHREAD_ONCE_PTHREAD_ONCE_01}
 * 2. Call @p msection_enter() with the address of @p{once_section}.
 *    @llrref{LLRQ_LIBC_PTHREAD_ONCE_PTHREAD_ONCE_01}
 * 3. While @p{*once_control} is equal to @p{PTHREAD_ONCE_RUNNING} and @p error
 *    is equal to @p{EOK}: @llrref{LLRQ_LIBC_PTHREAD_ONCE_PTHREAD_ONCE_01}
 *    1. Call @p msection_wq_add() with the arguments the address of
 *       @p{once_queue} and @p{JET_THREAD_ID_NONE}.
 *    2. Call @p msection_wait() with the arguments the address of
 *       @p{once_section} and @p{POK_TIME_INFINITY}, and store the result in
 *       @p error.
 * 4. If @p error is not equal to @p{EOK}:
 *    @llrref{LLRQ_LIBC_PTHREAD_ONCE_PTHREAD_ONCE_02}
 *    1. Call @p msection_wq_del() with the arguments the address of
 *       @p{once_queue} and @p{kshd.current_thread_id}.
 * 5. Otherwise, if @p{*once_control} is equal to @p{PTHREAD_ONCE_INIT}:
 *    @llrref{LLRQ_LIBC_PTHREAD_ONCE_PTHREAD_ONCE_03}
 *    1. Set @p{*once_control} to @p{PTHREAD_ONCE_RUNNING}.
 *    2. Call @p msection_leave() with the address of @p{once_section}.
 *    3. Call the function @p init_routine.
 *    4. Call @p msection_enter() with the address of @p{once_section}.
 *    5. Set @p{*once_control} to @p{PTHREAD_ONCE_DONE}.
 *    6. Call @p msection_wq_notify() with the arguments the address of
 *       @p{once_section}, the address of @p{once_queue} and @p{TRUE}, and
 *       discard the result.
 *    7. While @p{once_queue.first} is not equal to @p{JET_THREAD_ID_NONE}:
 *       1. Call @p msection_wq_del() with the arguments the address of
 *          @p{once_queue} and @p{once_queue.first}.
 * 6. Otherwise, if @p{*once_control} is not equal to @p{PTHREAD_ONCE_DONE}:
 *    @llrref{LLRQ_LIBC_PTHREAD_ONCE_PTHREAD_ONCE_04},
 *    @llrref{LLRQ_LIBC_PTHREAD_ONCE_PTHREAD_ONCE_05}
 *    1. Set @p error to @p{EINVAL}.
 *       @llrref{LLRQ_LIBC_PTHREAD_ONCE_PTHREAD_ONCE_05}
 * 7. Call @p msection_leave() with the address of @p{once_section}.
 *    @llrref{LLRQ_LIBC_PTHREAD_ONCE_PTHREAD_ONCE_01},
 *    @llrref{LLRQ_LIBC_PTHREAD_ONCE_PTHREAD_ONCE_04}
 * 8. Return @p error. @llrref{LLRQ_LIBC_PTHREAD_ONCE_PTHREAD_ONCE_02},
 *    @llrref{LLRQ_LIBC_PTHREAD_ONCE_PTHREAD_ONCE_03},
 *    @llrref{LLRQ_LIBC_PTHREAD_ONCE_PTHREAD_ONCE_04},
 *    @llrref{LLRQ_LIBC_PTHREAD_ONCE_PTHREAD_ONCE_05}
 *
 * @calls
 * - msection_enter()
 * - msection_wq_add()
 * - msection_wait()
 * - msection_wq_del()
 * - msection_leave()
 * - `init_routine()` (indirect)
 * - msection_wq_notify()
 */
int pthread_once(pthread_once_t *once_control, void (*init_routine)(void))
{
    static msection_t once_section = {
        .owner = JET_THREAD_ID_NONE,
        .msection_kernel_flags = 0U
    };
    static msection_wq_t once_queue = {
        .first = JET_THREAD_ID_NONE,
        .last = JET_THREAD_ID_NONE
    };
    int32_t error = EOK;

    msection_enter(&once_section);
    while ((*once_control == PTHREAD_ONCE_RUNNING) && (error == EOK)) {
        msection_wq_add(&once_queue, JET_THREAD_ID_NONE);
        error = msection_wait(&once_section, POK_TIME_INFINITY);
    }

    if (error != EOK) {
        msection_wq_del(&once_queue, kshd.current_thread_id);
    } else if (*once_control == PTHREAD_ONCE_INIT) {
        *once_control = PTHREAD_ONCE_RUNNING;
        // The function may take long, and call pthread_once() itself.
        msection_leave(&once_section);
        init_routine();
        msection_enter(&once_section);
        *once_control = PTHREAD_ONCE_DONE;

        (void) msection_wq_notify(&once_section, &once_queue, TRUE);
        while (once_queue.first != JET_THREAD_ID_NONE) {
            msection_wq_del(&once_queue, once_queue.first);
        }
    } else if (*once_control != PTHREAD_ONCE_DONE) {
        // PTHREAD_ONCE_INIT hasn't initialised the object.
        error = EINVAL;
    } else {
        // The function has returned before.
    }
    msection_leave(&once_section);

    return error;
}
