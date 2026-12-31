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
 * Modified by Kirill Brazhnikov, 2026-12-31: another signal can interrupt the
 * thread that waits.
 */

// sigwait(), sigwaitinfo() and sigtimedwait() of libc.

/*
	MISRA C:2025 Rule 21.5 deviation (this file): it is a part of the
	library that provides <signal.h>.

	MISRA C:2025 Rule 21.10 deviation (this file): a time-out is a struct
	timespec of <time.h>.
*/

/**
 * @file
 * The functions of libc that wait for a signal.
 */

#include <errno.h>
#include <signal.h>
#include <stddef.h>
#include <time.h>
#include "../pthread/pthread_internal.h"
#include "signal_internal.h"

/**
 * @funcname sigwait
 *
 * @description
 * Waits until a signal of a set is pending, and takes it (POSIX.1-2024). The
 * calling thread should block the signals of the set.
 *
 * @params
 * @table
 * @row{set, const sigset_t *, [in] The set.}
 * @row{sig, int *, [out] Where the number of the signal is stored.}
 * @endtable
 *
 * @return 0, or EDEADLK if the thread may not wait (the error handler).
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{error, int, The error number, or 0}
 * @row{info, siginfo_t, The signal}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_SIGWAIT_SIGWAIT_01}: If a signal of the set at @p set
 *   other than SIGKILL and SIGSTOP is pending, or as soon as such a signal is
 *   sent, @p sigwait() shall take it, store its number at @p sig and return 0.
 *   @traced_from{SRQ_LIBC_SIGNAL_019}
 *   @traces_to{LLRQ_LIBC_SIGWAIT_SIGWAIT_01, LLRQ_LIBC_SIGWAIT_SIGWAIT_02}
 * - @hlrid{HLRQ_LIBC_SIGWAIT_SIGWAIT_02}: If the calling thread may not wait,
 *   and no such signal is pending, @p sigwait() shall return @p{EDEADLK}.
 *   @traced_from{SRQ_LIBC_SIGNAL_019}
 *   @traces_to{LLRQ_LIBC_SIGWAIT_SIGWAIT_01, LLRQ_LIBC_SIGWAIT_SIGWAIT_03}
 * - @hlrid{HLRQ_LIBC_SIGWAIT_SIGWAIT_03}: If a function handles another signal
 *   in the calling thread while it waits, @p sigwait() shall go on waiting.
 *   @traced_from{SRQ_LIBC_SIGNAL_030}
 *   @traces_to{LLRQ_LIBC_SIGWAIT_SIGWAIT_01}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_SIGWAIT_SIGWAIT_01}: @p sigwait() shall call
 *   @p{__libc_signal_wait()} once with the set at @p{set}, without a time-out
 *   and without failing after another signal, and return its result.
 *   @traced_from{HLRQ_LIBC_SIGWAIT_SIGWAIT_01, HLRQ_LIBC_SIGWAIT_SIGWAIT_02,
 *     HLRQ_LIBC_SIGWAIT_SIGWAIT_03}
 * - @llrid{LLRQ_LIBC_SIGWAIT_SIGWAIT_02}: If this result is 0, @p sigwait()
 *   shall store @p si_signo of the signal at @p sig.
 *   @traced_from{HLRQ_LIBC_SIGWAIT_SIGWAIT_01}
 * - @llrid{LLRQ_LIBC_SIGWAIT_SIGWAIT_03}: If this result is not 0, @p sigwait()
 *   shall store nothing at @p sig.
 *   @traced_from{HLRQ_LIBC_SIGWAIT_SIGWAIT_02}
 *
 * @design
 * 1. Call @p{__libc_signal_wait()} with the arguments @p{*set}, @p NULL, false
 *    and the address of @p info, and store the result in @p error.
 *    @llrref{LLRQ_LIBC_SIGWAIT_SIGWAIT_01}
 * 2. If @p error is equal to @p{0}: @llrref{LLRQ_LIBC_SIGWAIT_SIGWAIT_02},
 *    @llrref{LLRQ_LIBC_SIGWAIT_SIGWAIT_03}
 *    1. Set @p{*sig} to @p{info.si_signo}.
 *       @llrref{LLRQ_LIBC_SIGWAIT_SIGWAIT_02}
 * 3. Return @p error. @llrref{LLRQ_LIBC_SIGWAIT_SIGWAIT_01}
 *
 * @calls
 * - `__libc_signal_wait()`
 */
int sigwait(const sigset_t *set, int *sig)
{
    siginfo_t info;
    const int error = __libc_signal_wait(*set, NULL, false, &info);

    if (error == 0) {
        *sig = info.si_signo;
    }

    return error;
}

/**
 * @funcname sigwaitinfo
 *
 * @description
 * Waits until a signal of a set is pending, takes it, and gives all that is
 * known about it (POSIX.1-2024). The calling thread should block the signals of
 * the set.
 *
 * @params
 * @table
 * @row{set, const sigset_t *, [in] The set.}
 * @row{info, siginfo_t *, [out] Where the signal is stored, or NULL.}
 * @endtable
 *
 * @return The number of the signal, or -1 with @p errno set.
 *
 * @globals
 * None.
 *
 * @locals
 * None.
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_SIGWAIT_SIGWAITINFO_01}: If a signal of the set at @p set
 *   other than SIGKILL and SIGSTOP is pending, or as soon as such a signal is
 *   sent, @p sigwaitinfo() shall take it, store it at @p info if this is not
 *   NULL, and return its number.
 *   @traced_from{SRQ_LIBC_SIGNAL_020}
 *   @traces_to{LLRQ_LIBC_SIGWAIT_SIGWAITINFO_01}
 * - @hlrid{HLRQ_LIBC_SIGWAIT_SIGWAITINFO_02}: If the calling thread may not
 *   wait, and no such signal is pending, @p sigwaitinfo() shall set @p errno to
 *   @p{EDEADLK} and return -1.
 *   @traced_from{SRQ_LIBC_SIGNAL_020, SRQ_LIBC_ERRNO_003}
 *   @traces_to{LLRQ_LIBC_SIGWAIT_SIGWAITINFO_01}
 * - @hlrid{HLRQ_LIBC_SIGWAIT_SIGWAITINFO_03}: If a function handles another
 *   signal in the calling thread while it waits, and the action of this signal
 *   has not the flag @p{SA_RESTART}, @p sigwaitinfo() shall set @p errno to
 *   @p{EINTR} and return -1.
 *   @traced_from{SRQ_LIBC_SIGNAL_029, SRQ_LIBC_ERRNO_003}
 *   @traces_to{LLRQ_LIBC_SIGWAIT_SIGWAITINFO_01}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_SIGWAIT_SIGWAITINFO_01}: @p sigwaitinfo() shall call
 *   @p sigtimedwait() once with @p{set}, @p info and no time-out, and return
 *   its result.
 *   @traced_from{HLRQ_LIBC_SIGWAIT_SIGWAITINFO_01,
 *     HLRQ_LIBC_SIGWAIT_SIGWAITINFO_02, HLRQ_LIBC_SIGWAIT_SIGWAITINFO_03}
 *
 * @design
 * 1. Return @p{sigtimedwait(set, info, NULL)}.
 *    @llrref{LLRQ_LIBC_SIGWAIT_SIGWAITINFO_01}
 *
 * @calls
 * - sigtimedwait()
 */
int sigwaitinfo(const sigset_t *set, siginfo_t *info)
{
    return sigtimedwait(set, info, NULL);
}

/**
 * @funcname sigtimedwait
 *
 * @description
 * Does the same as sigwaitinfo(), but only waits for a time (POSIX.1-2024).
 *
 * The standard leaves it open what the function does without a time-out: here
 * it waits as long as sigwaitinfo().
 *
 * @params
 * @table
 * @row{set, const sigset_t *, [in] The set.}
 * @row{info, siginfo_t *, [out] Where the signal is stored, or NULL.}
 * @row{timeout, const struct timespec *, [in] How long the thread waits at
 *   most, measured by CLOCK_MONOTONIC, or NULL if there is no limit.}
 * @endtable
 *
 * @return The number of the signal, or -1 with @p errno set.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{error, int, The error number, or 0}
 * @row{received, siginfo_t, The signal}
 * @row{result, int, The number to return}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_SIGWAIT_SIGTIMEDWAIT_01}: If a signal of the set at @p set
 *   other than SIGKILL and SIGSTOP is pending, or is sent before the time at
 *   @p timeout is over, @p sigtimedwait() shall take it, store it at @p info if
 *   this is not NULL, and return its number.
 *   @traced_from{SRQ_LIBC_SIGNAL_021}
 *   @traces_to{LLRQ_LIBC_SIGWAIT_SIGTIMEDWAIT_01,
 *     LLRQ_LIBC_SIGWAIT_SIGTIMEDWAIT_02, LLRQ_LIBC_SIGWAIT_SIGTIMEDWAIT_03}
 * - @hlrid{HLRQ_LIBC_SIGWAIT_SIGTIMEDWAIT_02}: If no such signal is pending,
 *   and none is sent before the time at @p timeout is over, @p sigtimedwait()
 *   shall set @p errno to @p{EAGAIN} and return -1.
 *   @traced_from{SRQ_LIBC_SIGNAL_021, SRQ_LIBC_ERRNO_003}
 *   @traces_to{LLRQ_LIBC_SIGWAIT_SIGTIMEDWAIT_04}
 * - @hlrid{HLRQ_LIBC_SIGWAIT_SIGTIMEDWAIT_03}: If no such signal is pending,
 *   and the nanoseconds at @p timeout are negative or 1000000000 or more,
 *   @p sigtimedwait() shall set @p errno to @p{EINVAL} and return -1 without
 *   waiting.
 *   @traced_from{SRQ_LIBC_SIGNAL_021, SRQ_LIBC_ERRNO_003}
 *   @traces_to{LLRQ_LIBC_SIGWAIT_SIGTIMEDWAIT_05}
 * - @hlrid{HLRQ_LIBC_SIGWAIT_SIGTIMEDWAIT_04}: If @p timeout is NULL,
 *   @p sigtimedwait() shall wait without a limit.
 *   @traced_from{SRQ_LIBC_SIGNAL_020, SRQ_LIBC_SIGNAL_021}
 *   @traces_to{LLRQ_LIBC_SIGWAIT_SIGTIMEDWAIT_01}
 * - @hlrid{HLRQ_LIBC_SIGWAIT_SIGTIMEDWAIT_05}: If no such signal is pending,
 *   and the calling thread may not wait, @p sigtimedwait() shall set @p errno
 *   to @p{EDEADLK} and return -1.
 *   @traced_from{SRQ_LIBC_SIGNAL_021, SRQ_LIBC_ERRNO_003}
 *   @traces_to{LLRQ_LIBC_SIGWAIT_SIGTIMEDWAIT_05}
 * - @hlrid{HLRQ_LIBC_SIGWAIT_SIGTIMEDWAIT_06}: If a function handles another
 *   signal in the calling thread while it waits, and the action of this signal
 *   has not the flag @p{SA_RESTART}, @p sigtimedwait() shall set @p errno to
 *   @p{EINTR} and return -1.
 *   @traced_from{SRQ_LIBC_SIGNAL_029, SRQ_LIBC_ERRNO_003}
 *   @traces_to{LLRQ_LIBC_SIGWAIT_SIGTIMEDWAIT_05}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_SIGWAIT_SIGTIMEDWAIT_01}: @p sigtimedwait() shall call
 *   @p{__libc_signal_wait()} once with the set at @p set and @p timeout,
 *   letting it fail after another signal.
 *   @traced_from{HLRQ_LIBC_SIGWAIT_SIGTIMEDWAIT_01,
 *     HLRQ_LIBC_SIGWAIT_SIGTIMEDWAIT_04}
 * - @llrid{LLRQ_LIBC_SIGWAIT_SIGTIMEDWAIT_02}: If this returns 0,
 *   @p sigtimedwait() shall return @p si_signo of the signal.
 *   @traced_from{HLRQ_LIBC_SIGWAIT_SIGTIMEDWAIT_01}
 * - @llrid{LLRQ_LIBC_SIGWAIT_SIGTIMEDWAIT_03}: If this returns 0 and @p info is
 *   not NULL, @p sigtimedwait() shall copy the signal to @p info.
 *   @traced_from{HLRQ_LIBC_SIGWAIT_SIGTIMEDWAIT_01}
 * - @llrid{LLRQ_LIBC_SIGWAIT_SIGTIMEDWAIT_04}: If this returns @p{ETIMEDOUT},
 *   @p sigtimedwait() shall set @p errno to @p{EAGAIN}, store nothing at
 *   @p info and return -1.
 *   @traced_from{HLRQ_LIBC_SIGWAIT_SIGTIMEDWAIT_02}
 * - @llrid{LLRQ_LIBC_SIGWAIT_SIGTIMEDWAIT_05}: If this returns another number,
 *   @p sigtimedwait() shall set @p errno to it, store nothing at @p info and
 *   return -1.
 *   @traced_from{HLRQ_LIBC_SIGWAIT_SIGTIMEDWAIT_03,
 *     HLRQ_LIBC_SIGWAIT_SIGTIMEDWAIT_05, HLRQ_LIBC_SIGWAIT_SIGTIMEDWAIT_06}
 *
 * @design
 * 1. Call @p{__libc_signal_wait()} with the arguments @p{*set}, @p timeout,
 *    true and the address of @p received, and store the result in @p error.
 *    @llrref{LLRQ_LIBC_SIGWAIT_SIGTIMEDWAIT_01}
 * 2. If @p error is equal to @p{0}: @llrref{LLRQ_LIBC_SIGWAIT_SIGTIMEDWAIT_02},
 *    @llrref{LLRQ_LIBC_SIGWAIT_SIGTIMEDWAIT_03}
 *    1. Set @p result to @p{received.si_signo}.
 *       @llrref{LLRQ_LIBC_SIGWAIT_SIGTIMEDWAIT_02}
 *    2. If @p info is not NULL: @llrref{LLRQ_LIBC_SIGWAIT_SIGTIMEDWAIT_03}
 *       1. Set @p{*info} to @p received.
 * 3. Otherwise, if @p error is equal to @p{ETIMEDOUT}:
 *    @llrref{LLRQ_LIBC_SIGWAIT_SIGTIMEDWAIT_04}
 *    1. Set @p result to @p{__libc_result(EAGAIN)}.
 * 4. Otherwise: @llrref{LLRQ_LIBC_SIGWAIT_SIGTIMEDWAIT_05}
 *    1. Set @p result to @p{__libc_result(error)}.
 * 5. Return @p result. @llrref{LLRQ_LIBC_SIGWAIT_SIGTIMEDWAIT_02},
 *    @llrref{LLRQ_LIBC_SIGWAIT_SIGTIMEDWAIT_04},
 *    @llrref{LLRQ_LIBC_SIGWAIT_SIGTIMEDWAIT_05}
 *
 * @calls
 * - `__libc_signal_wait()`
 * - `__libc_result()`
 */
int sigtimedwait(const sigset_t *set, siginfo_t *info,
                 const struct timespec *timeout)
{
    siginfo_t received;
    const int error = __libc_signal_wait(*set, timeout, true,
                                         &received);
    int result;

    if (error == 0) {
        result = received.si_signo;
        if (info != NULL) {
            *info = received;
        }
    } else if (error == ETIMEDOUT) {
        result = __libc_result(EAGAIN);
    } else {
        result = __libc_result(error);
    }

    return result;
}
