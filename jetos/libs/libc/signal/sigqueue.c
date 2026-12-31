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

// sigqueue() of libc.

/*
	MISRA C:2025 Rule 21.5 deviation (this file): it is a part of the
	library that provides <signal.h>.
*/

/**
 * @file
 * sigqueue() of libc.
 */

#include <errno.h>
#include <signal.h>
#include <unistd.h>
#include <msection.h>
#include "../pthread/pthread_internal.h"
#include "signal_internal.h"

/**
 * @funcname sigqueue
 *
 * @description
 * Sends a signal with a value to a process (POSIX.1-2024). A process is a
 * partition, and a partition can only send signals to itself: for its library,
 * the others don't exist.
 *
 * If no thread waits for the signal and at least one doesn't block it, it takes
 * effect before the function returns: so the function doesn't return if the
 * signal ends the partition.
 *
 * @params
 * @table
 * @row{pid, pid_t, [in] The ID of the process, as getpid() gives it.}
 * @row{signo, int, [in] The number of the signal, or 0 to send none.}
 * @row{value, union sigval, [in] The value.}
 * @endtable
 *
 * @return 0, or -1 with @p errno set.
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
 * @row{info, siginfo_t, The signal}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_SIGQUEUE_SIGQUEUE_01}: If @p pid is the ID of the calling
 *   process and @p signo the number of a signal, @p sigqueue() shall send the
 *   signal to the partition with the code @p{SI_QUEUE}, @p{pid}, the user 0 and
 *   @p{value}, and return 0.
 *   @traced_from{SRQ_LIBC_SIGNAL_011}
 *   @traces_to{LLRQ_LIBC_SIGQUEUE_SIGQUEUE_01, LLRQ_LIBC_SIGQUEUE_SIGQUEUE_02}
 * - @hlrid{HLRQ_LIBC_SIGQUEUE_SIGQUEUE_02}: If @p pid is the ID of the calling
 *   process and @p signo is 0, @p sigqueue() shall return 0 without sending a
 *   signal.
 *   @traced_from{SRQ_LIBC_SIGNAL_011}
 *   @traces_to{LLRQ_LIBC_SIGQUEUE_SIGQUEUE_03}
 * - @hlrid{HLRQ_LIBC_SIGQUEUE_SIGQUEUE_03}: If @p pid is not the ID of the
 *   calling process, @p sigqueue() shall set @p errno to @p{ESRCH} and return
 *   -1 without sending a signal.
 *   @traced_from{SRQ_LIBC_SIGNAL_011, SRQ_LIBC_ERRNO_003}
 *   @traces_to{LLRQ_LIBC_SIGQUEUE_SIGQUEUE_04}
 * - @hlrid{HLRQ_LIBC_SIGQUEUE_SIGQUEUE_04}: If @p pid is the ID of the calling
 *   process and @p signo is neither 0 nor the number of a signal, @p sigqueue()
 *   shall set @p errno to @p{EINVAL} and return -1.
 *   @traced_from{SRQ_LIBC_SIGNAL_011, SRQ_LIBC_ERRNO_003}
 *   @traces_to{LLRQ_LIBC_SIGQUEUE_SIGQUEUE_05}
 * - @hlrid{HLRQ_LIBC_SIGQUEUE_SIGQUEUE_05}: If no thread waits for the signal,
 *   and 32 signals are pending, @p sigqueue() shall set @p errno to @p{EAGAIN}
 *   and return -1 without sending the signal.
 *   @traced_from{SRQ_LIBC_SIGNAL_011, SRQ_LIBC_ERRNO_003}
 *   @traces_to{LLRQ_LIBC_SIGQUEUE_SIGQUEUE_02}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_SIGQUEUE_SIGQUEUE_01}: If @p pid is the result of
 *   @p getpid() and @p{__libc_is_signal()} returns true for @p{signo},
 *   @p sigqueue() shall call @p{__libc_signal_send()} once with a signal whose
 *   members @p{si_signo}, @p{si_code}, @p{si_pid}, @p si_uid and @p si_value
 *   are @p{signo}, @p{SI_QUEUE}, @p{pid}, 0 and @p{value}, and whose other ones
 *   are 0.
 *   @traced_from{HLRQ_LIBC_SIGQUEUE_SIGQUEUE_01}
 * - @llrid{LLRQ_LIBC_SIGQUEUE_SIGQUEUE_02}: In this case, @p sigqueue() shall
 *   do this in the critical section @p{__libc_thread_section}, leave it with
 *   @p{__libc_signal_leave()}, once, and return what @p{__libc_result()} makes
 *   of the result of @p{__libc_signal_send()}.
 *   @traced_from{HLRQ_LIBC_SIGQUEUE_SIGQUEUE_01,
 *     HLRQ_LIBC_SIGQUEUE_SIGQUEUE_05}
 * - @llrid{LLRQ_LIBC_SIGQUEUE_SIGQUEUE_03}: If @p pid is the result of
 *   @p getpid() and @p signo is 0, @p sigqueue() shall return 0.
 *   @traced_from{HLRQ_LIBC_SIGQUEUE_SIGQUEUE_02}
 * - @llrid{LLRQ_LIBC_SIGQUEUE_SIGQUEUE_04}: If @p pid is not the result of
 *   @p{getpid()}, @p sigqueue() shall set @p errno to @p{ESRCH} and return -1.
 *   @traced_from{HLRQ_LIBC_SIGQUEUE_SIGQUEUE_03}
 * - @llrid{LLRQ_LIBC_SIGQUEUE_SIGQUEUE_05}: If @p pid is the result of
 *   @p{getpid()}, @p signo is not 0 and @p{__libc_is_signal()} returns false
 *   for it, @p sigqueue() shall set @p errno to @p{EINVAL} and return -1.
 *   @traced_from{HLRQ_LIBC_SIGQUEUE_SIGQUEUE_04}
 *
 * @design
 * 1. Set @p info to a structure whose members @p{si_signo}, @p{si_code},
 *    @p si_pid and @p si_value are @p{signo}, @p{SI_QUEUE}, @p pid and
 *    @p{value}, and whose other ones are 0.
 *    @llrref{LLRQ_LIBC_SIGQUEUE_SIGQUEUE_01}
 * 2. Set @p error to @p 0. @llrref{LLRQ_LIBC_SIGQUEUE_SIGQUEUE_03}
 * 3. If @p pid is not equal to @p{getpid()}:
 *    @llrref{LLRQ_LIBC_SIGQUEUE_SIGQUEUE_04}
 *    1. Set @p error to @p{ESRCH}.
 * 4. Otherwise, if @p{__libc_is_signal(signo)} is true:
 *    @llrref{LLRQ_LIBC_SIGQUEUE_SIGQUEUE_01},
 *    @llrref{LLRQ_LIBC_SIGQUEUE_SIGQUEUE_02}
 *    1. Call @p msection_enter() with the address of @p{__libc_thread_section}.
 *       @llrref{LLRQ_LIBC_SIGQUEUE_SIGQUEUE_02}
 *    2. Set @p error to @p{__libc_signal_send(&info)}.
 *       @llrref{LLRQ_LIBC_SIGQUEUE_SIGQUEUE_01}
 *    3. Call @p{__libc_signal_leave()}. @llrref{LLRQ_LIBC_SIGQUEUE_SIGQUEUE_02}
 * 5. Otherwise, if @p signo is not equal to @p{0}:
 *    @llrref{LLRQ_LIBC_SIGQUEUE_SIGQUEUE_03},
 *    @llrref{LLRQ_LIBC_SIGQUEUE_SIGQUEUE_05}
 *    1. Set @p error to @p{EINVAL}. @llrref{LLRQ_LIBC_SIGQUEUE_SIGQUEUE_05}
 * 6. Return @p{__libc_result(error)}. @llrref{LLRQ_LIBC_SIGQUEUE_SIGQUEUE_02},
 *    @llrref{LLRQ_LIBC_SIGQUEUE_SIGQUEUE_03},
 *    @llrref{LLRQ_LIBC_SIGQUEUE_SIGQUEUE_04},
 *    @llrref{LLRQ_LIBC_SIGQUEUE_SIGQUEUE_05}
 *
 * @calls
 * - getpid()
 * - `__libc_is_signal()`
 * - msection_enter()
 * - `__libc_signal_send()`
 * - `__libc_signal_leave()`
 * - `__libc_result()`
 */
/*
	MISRA C:2025 Rule 19.2 deviation: the standard gives this function its
	prototype, in which the value is a union.
*/
int sigqueue(pid_t pid, int signo, union sigval value)
{
    const siginfo_t info = {
        .si_signo = signo,
        .si_code = SI_QUEUE,
        .si_pid = pid,
        .si_value = value
    };
    int error = 0;

    if (pid != getpid()) {
        error = ESRCH;
    } else if (__libc_is_signal(signo)) {
        msection_enter(&__libc_thread_section);
        error = __libc_signal_send(&info);
        __libc_signal_leave();
    } else if (signo != 0) {
        error = EINVAL;
    } else {
        // The caller only wants to know whether the process exists.
    }

    return __libc_result(error);
}
