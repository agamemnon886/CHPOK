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

// sigsuspend() of libc.

/*
	MISRA C:2025 Rule 21.5 deviation (this file): it is a part of the
	library that provides <signal.h>.
*/

/**
 * @file
 * sigsuspend() of libc.
 */

#include <signal.h>
#include "../pthread/pthread_internal.h"
#include "signal_internal.h"

/**
 * @funcname sigsuspend
 *
 * @description
 * Waits until a function has handled a signal in the calling thread, which
 * blocks other signals meanwhile (POSIX.1-2024). So a thread that blocks a
 * signal can wait for it without missing it.
 *
 * @params
 * @table
 * @row{sigmask, const sigset_t *, [in] The signals that the thread blocks
 *   meanwhile. SIGKILL and SIGSTOP in it have no effect.}
 * @endtable
 *
 * @return -1, with EINTR in errno after the signal, or EDEADLK if the thread
 *         may not wait or isn't a thread of POSIX.
 *
 * @globals
 * None.
 *
 * @locals
 * None.
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_SIGSUSPEND_SIGSUSPEND_01}: @p sigsuspend() shall let the
 *   calling thread block the signals at @p sigmask instead of its own ones,
 *   wait until a function has handled a signal in the thread, and then return
 *   -1 and store @p{EINTR} in @p{errno}.
 *   @traced_from{SRQ_LIBC_SIGNAL_032, SRQ_LIBC_ERRNO_003}
 *   @traces_to{LLRQ_LIBC_SIGSUSPEND_SIGSUSPEND_01}
 * - @hlrid{HLRQ_LIBC_SIGSUSPEND_SIGSUSPEND_02}: When @p sigsuspend() returns,
 *   the calling thread shall block the same signals as before the call.
 *   @traced_from{SRQ_LIBC_SIGNAL_032}
 *   @traces_to{LLRQ_LIBC_SIGSUSPEND_SIGSUSPEND_01}
 * - @hlrid{HLRQ_LIBC_SIGSUSPEND_SIGSUSPEND_03}: If the calling process is not a
 *   thread of POSIX, or may not wait, @p sigsuspend() shall return -1 and store
 *   @p{EDEADLK} in @p{errno}.
 *   @traced_from{SRQ_LIBC_SIGNAL_032, SRQ_LIBC_ERRNO_003}
 *   @traces_to{LLRQ_LIBC_SIGSUSPEND_SIGSUSPEND_01}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_SIGSUSPEND_SIGSUSPEND_01}: @p sigsuspend() shall call
 *   @p{__libc_signal_suspend()} once with @p sigmask, and return the result of
 *   @p{__libc_result()} for its result.
 *   @traced_from{HLRQ_LIBC_SIGSUSPEND_SIGSUSPEND_01,
 *     HLRQ_LIBC_SIGSUSPEND_SIGSUSPEND_02, HLRQ_LIBC_SIGSUSPEND_SIGSUSPEND_03}
 *
 * @design
 * 1. Return @p{__libc_result(__libc_signal_suspend(sigmask))}.
 *    @llrref{LLRQ_LIBC_SIGSUSPEND_SIGSUSPEND_01}
 *
 * @calls
 * - `__libc_signal_suspend()`
 * - `__libc_result()`
 */
int sigsuspend(const sigset_t *sigmask)
{
    return __libc_result(__libc_signal_suspend(sigmask));
}
