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

// pause() of libc.

/*
	MISRA C:2025 Rule 21.5 deviation (this file): pause() waits for a signal
	of <signal.h>.
*/

/**
 * @file
 * pause() of libc.
 */

#include <stddef.h>
#include <unistd.h>
#include "../pthread/pthread_internal.h"
#include "../signal/signal_internal.h"

/**
 * @funcname pause
 *
 * @description
 * Waits until a function has handled a signal in the calling thread
 * (POSIX.1-2024). A signal that comes before the call doesn't count:
 * sigsuspend() can wait for such a one.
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
 * - @hlrid{HLRQ_LIBC_PAUSE_PAUSE_01}: @p pause() shall wait until a function
 *   has handled a signal in the calling thread, and then return -1 and store
 *   @p{EINTR} in @p{errno}.
 *   @traced_from{SRQ_LIBC_SIGNAL_031, SRQ_LIBC_ERRNO_003}
 *   @traces_to{LLRQ_LIBC_PAUSE_PAUSE_01}
 * - @hlrid{HLRQ_LIBC_PAUSE_PAUSE_02}: If the calling process is not a thread of
 *   POSIX, or may not wait, @p pause() shall return -1 and store @p{EDEADLK} in
 *   @p{errno}.
 *   @traced_from{SRQ_LIBC_SIGNAL_031, SRQ_LIBC_ERRNO_003}
 *   @traces_to{LLRQ_LIBC_PAUSE_PAUSE_01}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_PAUSE_PAUSE_01}: @p pause() shall call
 *   @p{__libc_signal_suspend()} once with NULL, and return the result of
 *   @p{__libc_result()} for its result.
 *   @traced_from{HLRQ_LIBC_PAUSE_PAUSE_01, HLRQ_LIBC_PAUSE_PAUSE_02}
 *
 * @design
 * 1. Return @p{__libc_result(__libc_signal_suspend(NULL))}.
 *    @llrref{LLRQ_LIBC_PAUSE_PAUSE_01}
 *
 * @calls
 * - `__libc_signal_suspend()`
 * - `__libc_result()`
 */
int pause(void)
{
    return __libc_result(__libc_signal_suspend(NULL));
}
