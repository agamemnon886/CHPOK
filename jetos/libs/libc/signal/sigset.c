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

// The functions of libc for sets of signals.

/*
	MISRA C:2025 Rule 21.5 deviation (this file): it is a part of the
	library that provides <signal.h>.
*/

/**
 * @file
 * The functions of libc for sets of signals.
 */

#include <errno.h>
#include <signal.h>
#include "../pthread/pthread_internal.h"
#include "signal_internal.h"

/**
 * @funcname sigemptyset
 *
 * @description
 * Makes a set without any signal (POSIX.1-2024).
 *
 * @params
 * @table
 * @row{set, sigset_t *, [out] The set.}
 * @endtable
 *
 * @return 0.
 *
 * @globals
 * None.
 *
 * @locals
 * None.
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_SIGSET_SIGEMPTYSET_01}: @p sigemptyset() shall make the
 *   set at @p set one without any signal, and return 0.
 *   @traced_from{SRQ_LIBC_SIGNAL_003}
 *   @traces_to{LLRQ_LIBC_SIGSET_SIGEMPTYSET_01}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_SIGSET_SIGEMPTYSET_01}: @p sigemptyset() shall set the set
 *   at @p set to 0 and return 0.
 *   @traced_from{HLRQ_LIBC_SIGSET_SIGEMPTYSET_01}
 *
 * @design
 * 1. Set @p{*set} to @p{0U}. @llrref{LLRQ_LIBC_SIGSET_SIGEMPTYSET_01}
 * 2. Return @p 0. @llrref{LLRQ_LIBC_SIGSET_SIGEMPTYSET_01}
 *
 * @calls
 * None.
 */
int sigemptyset(sigset_t *set)
{
    *set = 0U;
    return 0;
}

/**
 * @funcname sigfillset
 *
 * @description
 * Makes a set of all signals (POSIX.1-2024).
 *
 * @params
 * @table
 * @row{set, sigset_t *, [out] The set.}
 * @endtable
 *
 * @return 0.
 *
 * @globals
 * None.
 *
 * @locals
 * None.
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_SIGSET_SIGFILLSET_01}: @p sigfillset() shall make the set
 *   at @p set one of all signals, and return 0.
 *   @traced_from{SRQ_LIBC_SIGNAL_004}
 *   @traces_to{LLRQ_LIBC_SIGSET_SIGFILLSET_01}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_SIGSET_SIGFILLSET_01}: @p sigfillset() shall set the set
 *   at @p set to @p{SIGNALS_ALL} and return 0.
 *   @traced_from{HLRQ_LIBC_SIGSET_SIGFILLSET_01}
 *
 * @design
 * 1. Set @p{*set} to @p{SIGNALS_ALL}. @llrref{LLRQ_LIBC_SIGSET_SIGFILLSET_01}
 * 2. Return @p 0. @llrref{LLRQ_LIBC_SIGSET_SIGFILLSET_01}
 *
 * @calls
 * None.
 */
int sigfillset(sigset_t *set)
{
    *set = SIGNALS_ALL;
    return 0;
}

/**
 * @funcname sigaddset
 *
 * @description
 * Adds a signal to a set (POSIX.1-2024).
 *
 * @params
 * @table
 * @row{set, sigset_t *, [in,out] The set.}
 * @row{signo, int, [in] The number of the signal.}
 * @endtable
 *
 * @return 0, or -1 with @p errno set.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{error, int, The error number, or 0}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_SIGSET_SIGADDSET_01}: If @p signo is the number of a
 *   signal, @p sigaddset() shall add this signal to the set at @p set, leave
 *   the others as they are, and return 0.
 *   @traced_from{SRQ_LIBC_SIGNAL_005}
 *   @traces_to{LLRQ_LIBC_SIGSET_SIGADDSET_01}
 * - @hlrid{HLRQ_LIBC_SIGSET_SIGADDSET_02}: If @p signo is not the number of a
 *   signal, @p sigaddset() shall set @p errno to @p{EINVAL} and return -1.
 *   @traced_from{SRQ_LIBC_SIGNAL_005, SRQ_LIBC_ERRNO_003}
 *   @traces_to{LLRQ_LIBC_SIGSET_SIGADDSET_02}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_SIGSET_SIGADDSET_01}: If @p{__libc_is_signal()} is true
 *   for @p signo, @p sigaddset() shall set the bit @p signo of the set at
 *   @p set, leave the other bits as they are, and return 0.
 *   @traced_from{HLRQ_LIBC_SIGSET_SIGADDSET_01}
 * - @llrid{LLRQ_LIBC_SIGSET_SIGADDSET_02}: If @p{__libc_is_signal()} is false
 *   for @p signo, @p sigaddset() shall leave the set at @p set as it is, set
 *   @p errno to @p{EINVAL} and return -1.
 *   @traced_from{HLRQ_LIBC_SIGSET_SIGADDSET_02}
 *
 * @design
 * 1. Set @p error to @p{EINVAL}. @llrref{LLRQ_LIBC_SIGSET_SIGADDSET_02}
 * 2. If @p{__libc_is_signal(signo)} is true:
 *    @llrref{LLRQ_LIBC_SIGSET_SIGADDSET_01}
 *    1. Add the bit @p{SIGNAL_SET(signo)} to @p{*set}.
 *    2. Set @p error to @p 0.
 * 3. Return @p{__libc_result(error)}. @llrref{LLRQ_LIBC_SIGSET_SIGADDSET_01},
 *    @llrref{LLRQ_LIBC_SIGSET_SIGADDSET_02}
 *
 * @calls
 * - `__libc_is_signal()`
 * - `__libc_result()`
 */
int sigaddset(sigset_t *set, int signo)
{
    int error = EINVAL;

    if (__libc_is_signal(signo)) {
        *set |= SIGNAL_SET(signo);
        error = 0;
    }

    return __libc_result(error);
}

/**
 * @funcname sigdelset
 *
 * @description
 * Removes a signal from a set (POSIX.1-2024).
 *
 * @params
 * @table
 * @row{set, sigset_t *, [in,out] The set.}
 * @row{signo, int, [in] The number of the signal.}
 * @endtable
 *
 * @return 0, or -1 with @p errno set.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{error, int, The error number, or 0}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_SIGSET_SIGDELSET_01}: If @p signo is the number of a
 *   signal, @p sigdelset() shall remove this signal from the set at @p set,
 *   leave the others as they are, and return 0.
 *   @traced_from{SRQ_LIBC_SIGNAL_006}
 *   @traces_to{LLRQ_LIBC_SIGSET_SIGDELSET_01}
 * - @hlrid{HLRQ_LIBC_SIGSET_SIGDELSET_02}: If @p signo is not the number of a
 *   signal, @p sigdelset() shall set @p errno to @p{EINVAL} and return -1.
 *   @traced_from{SRQ_LIBC_SIGNAL_006, SRQ_LIBC_ERRNO_003}
 *   @traces_to{LLRQ_LIBC_SIGSET_SIGDELSET_02}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_SIGSET_SIGDELSET_01}: If @p{__libc_is_signal()} is true
 *   for @p signo, @p sigdelset() shall clear the bit @p signo of the set at
 *   @p set, leave the other bits as they are, and return 0.
 *   @traced_from{HLRQ_LIBC_SIGSET_SIGDELSET_01}
 * - @llrid{LLRQ_LIBC_SIGSET_SIGDELSET_02}: If @p{__libc_is_signal()} is false
 *   for @p signo, @p sigdelset() shall leave the set at @p set as it is, set
 *   @p errno to @p{EINVAL} and return -1.
 *   @traced_from{HLRQ_LIBC_SIGSET_SIGDELSET_02}
 *
 * @design
 * 1. Set @p error to @p{EINVAL}. @llrref{LLRQ_LIBC_SIGSET_SIGDELSET_02}
 * 2. If @p{__libc_is_signal(signo)} is true:
 *    @llrref{LLRQ_LIBC_SIGSET_SIGDELSET_01}
 *    1. Clear the bit @p{SIGNAL_SET(signo)} of @p{*set}.
 *    2. Set @p error to @p 0.
 * 3. Return @p{__libc_result(error)}. @llrref{LLRQ_LIBC_SIGSET_SIGDELSET_01},
 *    @llrref{LLRQ_LIBC_SIGSET_SIGDELSET_02}
 *
 * @calls
 * - `__libc_is_signal()`
 * - `__libc_result()`
 */
int sigdelset(sigset_t *set, int signo)
{
    int error = EINVAL;

    if (__libc_is_signal(signo)) {
        *set &= ~SIGNAL_SET(signo);
        error = 0;
    }

    return __libc_result(error);
}

/**
 * @funcname sigismember
 *
 * @description
 * Tells whether a signal is in a set (POSIX.1-2024).
 *
 * @params
 * @table
 * @row{set, const sigset_t *, [in] The set.}
 * @row{signo, int, [in] The number of the signal.}
 * @endtable
 *
 * @return 1 if it is, 0 if not, or -1 with @p errno set.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{result, int, The number to return}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_SIGSET_SIGISMEMBER_01}: If the signal @p signo is in the
 *   set at @p set, @p sigismember() shall return 1.
 *   @traced_from{SRQ_LIBC_SIGNAL_007}
 *   @traces_to{LLRQ_LIBC_SIGSET_SIGISMEMBER_01}
 * - @hlrid{HLRQ_LIBC_SIGSET_SIGISMEMBER_02}: If @p signo is the number of a
 *   signal that is not in the set at @p set, @p sigismember() shall return 0.
 *   @traced_from{SRQ_LIBC_SIGNAL_007}
 *   @traces_to{LLRQ_LIBC_SIGSET_SIGISMEMBER_02}
 * - @hlrid{HLRQ_LIBC_SIGSET_SIGISMEMBER_03}: If @p signo is not the number of a
 *   signal, @p sigismember() shall set @p errno to @p{EINVAL} and return -1.
 *   @traced_from{SRQ_LIBC_SIGNAL_007, SRQ_LIBC_ERRNO_003}
 *   @traces_to{LLRQ_LIBC_SIGSET_SIGISMEMBER_03}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_SIGSET_SIGISMEMBER_01}: If @p{__libc_is_signal()} is true
 *   for @p signo and the bit @p signo of the set at @p set is 1,
 *   @p sigismember() shall return 1.
 *   @traced_from{HLRQ_LIBC_SIGSET_SIGISMEMBER_01}
 * - @llrid{LLRQ_LIBC_SIGSET_SIGISMEMBER_02}: If @p{__libc_is_signal()} is true
 *   for @p signo and the bit @p signo of the set at @p set is 0,
 *   @p sigismember() shall return 0.
 *   @traced_from{HLRQ_LIBC_SIGSET_SIGISMEMBER_02}
 * - @llrid{LLRQ_LIBC_SIGSET_SIGISMEMBER_03}: If @p{__libc_is_signal()} is false
 *   for @p signo, @p sigismember() shall set @p errno to @p{EINVAL} and return
 *   -1.
 *   @traced_from{HLRQ_LIBC_SIGSET_SIGISMEMBER_03}
 *
 * @design
 * 1. Set @p result to @p 0. @llrref{LLRQ_LIBC_SIGSET_SIGISMEMBER_02}
 * 2. If @p{__libc_is_signal(signo)} is false:
 *    @llrref{LLRQ_LIBC_SIGSET_SIGISMEMBER_03}
 *    1. Set @p result to @p{__libc_result(EINVAL)}.
 * 3. Otherwise, if @p{*set & SIGNAL_SET(signo)} is not equal to @p{0U}:
 *    @llrref{LLRQ_LIBC_SIGSET_SIGISMEMBER_01},
 *    @llrref{LLRQ_LIBC_SIGSET_SIGISMEMBER_02}
 *    1. Set @p result to @p 1. @llrref{LLRQ_LIBC_SIGSET_SIGISMEMBER_01}
 * 4. Return @p result. @llrref{LLRQ_LIBC_SIGSET_SIGISMEMBER_01},
 *    @llrref{LLRQ_LIBC_SIGSET_SIGISMEMBER_02},
 *    @llrref{LLRQ_LIBC_SIGSET_SIGISMEMBER_03}
 *
 * @calls
 * - `__libc_is_signal()`
 * - `__libc_result()`
 */
int sigismember(const sigset_t *set, int signo)
{
    int result = 0;

    if (!__libc_is_signal(signo)) {
        result = __libc_result(EINVAL);
    } else if ((*set & SIGNAL_SET(signo)) != 0U) {
        result = 1;
    } else {
        // It isn't in the set.
    }

    return result;
}
