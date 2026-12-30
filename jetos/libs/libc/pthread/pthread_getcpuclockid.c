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

// The clock of the processor time of a thread: pthread_getcpuclockid() of libc.

/**
 * @file
 * pthread_getcpuclockid() of libc.
 */

#include <errno.h>
#include <pthread.h>
#include <stdint.h>
#include <time.h>
#include <core/syscall.h>
#include <kernel_shared_data.h>

/*
	MISRA C:2025 Rule 21.10 deviation (this file): it takes the clock
	identifiers of <time.h>.
*/

/**
 * @funcname pthread_getcpuclockid
 *
 * @description
 * Gives the identifier of the clock that counts the processor time of a thread
 * (POSIX.1-2024): with it, clock_gettime() tells how long the thread has run
 * since its creation. The clock of a thread that has ended stands still.
 *
 * @params
 * @table
 * @row{thread_id, pthread_t, [in] The ID of the thread.}
 * @row{clock_id, clockid_t *, [out] Where the identifier is stored.}
 * @endtable
 *
 * @return 0, or ESRCH if there is no thread with this ID.
 *
 * @globals
 * @table
 * @row{kshd, jet_kernel_shared_t, The data that the kernel shares with the
 *   partition: the largest number of threads}
 * @endtable
 *
 * @locals
 * @table
 * @row{cpu_clock, clockid_t, The clock}
 * @row{result, int, The result}
 * @row{t, pok_time_t, The time of the clock (not used)}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_PTHREAD_GETCPUCLOCKID_PTHREAD_GETCPUCLOCKID_01}: If the
 *   partition has a thread with the ID @p thread_id, @p pthread_getcpuclockid()
 *   shall store the identifier of the clock of its processor time at
 *   @p clock_id and return 0.
 *   @traced_from{SRQ_LIBC_PTHREAD_020}
 *   @traces_to{LLRQ_LIBC_PTHREAD_GETCPUCLOCKID_PTHREAD_GETCPUCLOCKID_01}
 * - @hlrid{HLRQ_LIBC_PTHREAD_GETCPUCLOCKID_PTHREAD_GETCPUCLOCKID_02}: If the
 *   partition has no thread with the ID @p thread_id, which may be
 *   @p{PTHREAD_NULL}, @p pthread_getcpuclockid() shall return @p{ESRCH} without
 *   storing an identifier.
 *   @traced_from{SRQ_LIBC_PTHREAD_020, SRQ_LIBC_PTHREAD_018}
 *   @traces_to{LLRQ_LIBC_PTHREAD_GETCPUCLOCKID_PTHREAD_GETCPUCLOCKID_02,
 *     LLRQ_LIBC_PTHREAD_GETCPUCLOCKID_PTHREAD_GETCPUCLOCKID_03}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_PTHREAD_GETCPUCLOCKID_PTHREAD_GETCPUCLOCKID_01}: If
 *   @p{__id} of @p thread_id is less than @p{kshd.max_n_threads},
 *   @p pthread_getcpuclockid() shall call @p pok_syscall2() with
 *   @p{POK_SYSCALL_CLOCK_GETTIME}, @p{CLOCK_THREAD_CPUTIME_FIRST} plus @p{__id}
 *   of @p thread_id and the address of @p t, and, if the result is @p{EOK},
 *   store @p{CLOCK_THREAD_CPUTIME_FIRST} plus this number at @p clock_id and
 *   return 0.
 *   @traced_from{HLRQ_LIBC_PTHREAD_GETCPUCLOCKID_PTHREAD_GETCPUCLOCKID_01}
 * - @llrid{LLRQ_LIBC_PTHREAD_GETCPUCLOCKID_PTHREAD_GETCPUCLOCKID_02}: If
 *   @p{__id} of @p thread_id is less than @p{kshd.max_n_threads} and
 *   @p pok_syscall2() doesn't return @p{EOK}, @p pthread_getcpuclockid() shall
 *   return @p{ESRCH} and store nothing.
 *   @traced_from{HLRQ_LIBC_PTHREAD_GETCPUCLOCKID_PTHREAD_GETCPUCLOCKID_02}
 * - @llrid{LLRQ_LIBC_PTHREAD_GETCPUCLOCKID_PTHREAD_GETCPUCLOCKID_03}: If
 *   @p{__id} of @p thread_id is not less than @p{kshd.max_n_threads},
 *   @p pthread_getcpuclockid() shall return @p{ESRCH}, without calling
 *   @p pok_syscall2() and without storing anything.
 *   @traced_from{HLRQ_LIBC_PTHREAD_GETCPUCLOCKID_PTHREAD_GETCPUCLOCKID_02}
 *
 * @design
 * 1. Set @p result to @p{ESRCH}.
 *    @llrref{LLRQ_LIBC_PTHREAD_GETCPUCLOCKID_PTHREAD_GETCPUCLOCKID_02},
 *    @llrref{LLRQ_LIBC_PTHREAD_GETCPUCLOCKID_PTHREAD_GETCPUCLOCKID_03}
 * 2. If @p{thread_id.__id} is less than @p{kshd.max_n_threads}:
 *    @llrref{LLRQ_LIBC_PTHREAD_GETCPUCLOCKID_PTHREAD_GETCPUCLOCKID_01},
 *    @llrref{LLRQ_LIBC_PTHREAD_GETCPUCLOCKID_PTHREAD_GETCPUCLOCKID_02},
 *    @llrref{LLRQ_LIBC_PTHREAD_GETCPUCLOCKID_PTHREAD_GETCPUCLOCKID_03}
 *    1. Set @p cpu_clock to
 *       @p{CLOCK_THREAD_CPUTIME_FIRST + (clockid_t) thread_id.__id}.
 *       @llrref{LLRQ_LIBC_PTHREAD_GETCPUCLOCKID_PTHREAD_GETCPUCLOCKID_01}
 *    2. If the result of @p pok_syscall2(), called with the arguments
 *       @p{POK_SYSCALL_CLOCK_GETTIME}, @p{(uintptr_t) cpu_clock} and
 *       @p{(uintptr_t) &t}, is equal to @p{EOK}:
 *       @llrref{LLRQ_LIBC_PTHREAD_GETCPUCLOCKID_PTHREAD_GETCPUCLOCKID_01},
 *       @llrref{LLRQ_LIBC_PTHREAD_GETCPUCLOCKID_PTHREAD_GETCPUCLOCKID_02}
 *       1. Set @p{*clock_id} to @p cpu_clock.
 *          @llrref{LLRQ_LIBC_PTHREAD_GETCPUCLOCKID_PTHREAD_GETCPUCLOCKID_01}
 *       2. Set @p result to @p 0.
 *          @llrref{LLRQ_LIBC_PTHREAD_GETCPUCLOCKID_PTHREAD_GETCPUCLOCKID_01}
 * 3. Return @p result.
 *    @llrref{LLRQ_LIBC_PTHREAD_GETCPUCLOCKID_PTHREAD_GETCPUCLOCKID_01},
 *    @llrref{LLRQ_LIBC_PTHREAD_GETCPUCLOCKID_PTHREAD_GETCPUCLOCKID_02},
 *    @llrref{LLRQ_LIBC_PTHREAD_GETCPUCLOCKID_PTHREAD_GETCPUCLOCKID_03}
 *
 * @calls
 * - lja_do_syscall()
 */
int pthread_getcpuclockid(pthread_t thread_id, clockid_t *clock_id)
{
    int result = ESRCH;
    clockid_t cpu_clock;
    pok_time_t t;

    if (thread_id.__id < kshd.max_n_threads) {
        cpu_clock = CLOCK_THREAD_CPUTIME_FIRST + (clockid_t) thread_id.__id;
        /*
	The kernel knows the clock if there is such a thread.

	MISRA C:2025 Rule 11.4 deviation: system call arguments are passed as
	integers; the kernel converts the address back to a pointer.
        */
        if (pok_syscall2(POK_SYSCALL_CLOCK_GETTIME, (uintptr_t) cpu_clock,
                         (uintptr_t) &t) == EOK) {
            *clock_id = cpu_clock;
            result = 0;
        }
    }

    return result;
}
