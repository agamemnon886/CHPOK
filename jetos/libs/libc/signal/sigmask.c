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

// pthread_sigmask() and sigpending() of libc.

/*
	MISRA C:2025 Rule 21.5 deviation (this file): it is a part of the
	library that provides <signal.h>.
*/

/**
 * @file
 * The signals that a thread blocks in libc.
 */

#include <errno.h>
#include <signal.h>
#include <stddef.h>
#include <kernel_shared_data.h>
#include <msection.h>
#include <posix_config.h>
#include "../pthread/pthread_internal.h"
#include "signal_internal.h"

/**
 * @funcname pthread_sigmask
 *
 * @description
 * Changes the set of the signals that the calling thread blocks, and gives the
 * one before (POSIX.1-2024). SIGKILL and SIGSTOP can't be blocked: the function
 * ignores them.
 *
 * If a pending signal isn't blocked any more, it takes effect before the
 * function returns.
 *
 * @params
 * @table
 * @row{how, int, [in] What to do with the set at set: SIG_BLOCK, SIG_UNBLOCK or
 *   SIG_SETMASK.}
 * @row{set, const sigset_t *, [in] The set, or NULL if nothing changes.}
 * @row{oset, sigset_t *, [out] Where the set before the call is stored, or
 *   NULL.}
 * @endtable
 *
 * @return 0, or EINVAL if how is none of these.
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
 * @row{error, int, The error number, or 0}
 * @row{given, sigset_t, The set at set, or an empty one}
 * @row{mask, sigset_t, The signals that the thread blocks after the call}
 * @row{old, sigset_t, Those that it blocks before}
 * @row{operation, int, What to do with the set}
 * @row{self, __libc_thread_t *, What libc keeps for the calling thread}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_SIGMASK_PTHREAD_SIGMASK_01}: If @p set is not NULL and
 *   @p how is @p{SIG_BLOCK}, the calling thread shall block the signals at
 *   @p set after @p pthread_sigmask() in addition to those before.
 *   @traced_from{SRQ_LIBC_SIGNAL_008}
 *   @traces_to{LLRQ_LIBC_SIGMASK_PTHREAD_SIGMASK_01}
 * - @hlrid{HLRQ_LIBC_SIGMASK_PTHREAD_SIGMASK_02}: If @p set is not NULL and
 *   @p how is @p{SIG_UNBLOCK}, the calling thread shall block the signals after
 *   @p pthread_sigmask() that it has blocked before and that are not at @p set.
 *   @traced_from{SRQ_LIBC_SIGNAL_008}
 *   @traces_to{LLRQ_LIBC_SIGMASK_PTHREAD_SIGMASK_02}
 * - @hlrid{HLRQ_LIBC_SIGMASK_PTHREAD_SIGMASK_03}: If @p set is not NULL and
 *   @p how is @p{SIG_SETMASK}, the calling thread shall block exactly the
 *   signals at @p set after @p pthread_sigmask().
 *   @traced_from{SRQ_LIBC_SIGNAL_008}
 *   @traces_to{LLRQ_LIBC_SIGMASK_PTHREAD_SIGMASK_03}
 * - @hlrid{HLRQ_LIBC_SIGMASK_PTHREAD_SIGMASK_04}: If @p set is NULL,
 *   @p pthread_sigmask() shall leave the signals that the calling thread blocks
 *   as they are, whatever @p how is, and return 0.
 *   @traced_from{SRQ_LIBC_SIGNAL_008}
 *   @traces_to{LLRQ_LIBC_SIGMASK_PTHREAD_SIGMASK_04}
 * - @hlrid{HLRQ_LIBC_SIGMASK_PTHREAD_SIGMASK_05}: If @p set is not NULL and
 *   @p how is none of these values, @p pthread_sigmask() shall return
 *   @p{EINVAL} and change nothing.
 *   @traced_from{SRQ_LIBC_SIGNAL_008}
 *   @traces_to{LLRQ_LIBC_SIGMASK_PTHREAD_SIGMASK_05}
 * - @hlrid{HLRQ_LIBC_SIGMASK_PTHREAD_SIGMASK_06}: If @p oset is not NULL and
 *   the function does not fail, @p pthread_sigmask() shall store the signals
 *   that the calling thread has blocked before the call at @p oset.
 *   @traced_from{SRQ_LIBC_SIGNAL_008}
 *   @traces_to{LLRQ_LIBC_SIGMASK_PTHREAD_SIGMASK_06}
 * - @hlrid{HLRQ_LIBC_SIGMASK_PTHREAD_SIGMASK_07}: The calling thread shall
 *   never block SIGKILL and SIGSTOP, whether they are at @p set or not.
 *   @traced_from{SRQ_LIBC_SIGNAL_009}
 *   @traces_to{LLRQ_LIBC_SIGMASK_PTHREAD_SIGMASK_07}
 * - @hlrid{HLRQ_LIBC_SIGMASK_PTHREAD_SIGMASK_08}: If pending signals are no
 *   longer blocked by the calling thread, @p pthread_sigmask() shall let them
 *   take effect before it returns.
 *   @traced_from{SRQ_LIBC_SIGNAL_013}
 *   @traces_to{LLRQ_LIBC_SIGMASK_PTHREAD_SIGMASK_08}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_SIGMASK_PTHREAD_SIGMASK_01}: If @p set is not NULL and
 *   @p how is @p{SIG_BLOCK}, @p pthread_sigmask() shall add the bits at @p set
 *   to @p blocked of the element of @p{posix_config_threads} for the calling
 *   thread, and return 0.
 *   @traced_from{HLRQ_LIBC_SIGMASK_PTHREAD_SIGMASK_01}
 * - @llrid{LLRQ_LIBC_SIGMASK_PTHREAD_SIGMASK_02}: If @p set is not NULL and
 *   @p how is @p{SIG_UNBLOCK}, @p pthread_sigmask() shall clear the bits at
 *   @p set in this @p{blocked}, and return 0.
 *   @traced_from{HLRQ_LIBC_SIGMASK_PTHREAD_SIGMASK_02}
 * - @llrid{LLRQ_LIBC_SIGMASK_PTHREAD_SIGMASK_03}: If @p set is not NULL and
 *   @p how is @p{SIG_SETMASK}, @p pthread_sigmask() shall set this @p blocked
 *   to the set at @p{set}, and return 0.
 *   @traced_from{HLRQ_LIBC_SIGMASK_PTHREAD_SIGMASK_03}
 * - @llrid{LLRQ_LIBC_SIGMASK_PTHREAD_SIGMASK_04}: If @p set is NULL,
 *   @p pthread_sigmask() shall leave this @p blocked as it is and return 0.
 *   @traced_from{HLRQ_LIBC_SIGMASK_PTHREAD_SIGMASK_04}
 * - @llrid{LLRQ_LIBC_SIGMASK_PTHREAD_SIGMASK_05}: If @p set is not NULL and
 *   @p how has another value, @p pthread_sigmask() shall leave this @p blocked
 *   as it is, store nothing at @p oset and return @p{EINVAL}.
 *   @traced_from{HLRQ_LIBC_SIGMASK_PTHREAD_SIGMASK_05}
 * - @llrid{LLRQ_LIBC_SIGMASK_PTHREAD_SIGMASK_06}: If @p oset is not NULL and
 *   the function returns 0, @p pthread_sigmask() shall store the value that
 *   this @p blocked had before at @p oset.
 *   @traced_from{HLRQ_LIBC_SIGMASK_PTHREAD_SIGMASK_06}
 * - @llrid{LLRQ_LIBC_SIGMASK_PTHREAD_SIGMASK_07}: @p pthread_sigmask() shall
 *   clear the bits in this @p blocked that are not in @p{SIGNALS_BLOCKABLE}.
 *   @traced_from{HLRQ_LIBC_SIGMASK_PTHREAD_SIGMASK_07}
 * - @llrid{LLRQ_LIBC_SIGMASK_PTHREAD_SIGMASK_08}: @p pthread_sigmask() shall do
 *   this in the critical section @p{__libc_thread_section}, and leave it with
 *   @p{__libc_signal_leave()}, once.
 *   @traced_from{HLRQ_LIBC_SIGMASK_PTHREAD_SIGMASK_08}
 *
 * @design
 * 1. Set @p self to the address of
 *    @p{posix_config_threads[kshd.current_thread_id]}.
 *    @llrref{LLRQ_LIBC_SIGMASK_PTHREAD_SIGMASK_01},
 *    @llrref{LLRQ_LIBC_SIGMASK_PTHREAD_SIGMASK_02},
 *    @llrref{LLRQ_LIBC_SIGMASK_PTHREAD_SIGMASK_03}
 * 2. Set @p given to @p{0U}. @llrref{LLRQ_LIBC_SIGMASK_PTHREAD_SIGMASK_04}
 * 3. Set @p operation to @p{SIG_BLOCK}.
 *    @llrref{LLRQ_LIBC_SIGMASK_PTHREAD_SIGMASK_04}
 * 4. Set @p error to @p 0. @llrref{LLRQ_LIBC_SIGMASK_PTHREAD_SIGMASK_01},
 *    @llrref{LLRQ_LIBC_SIGMASK_PTHREAD_SIGMASK_02},
 *    @llrref{LLRQ_LIBC_SIGMASK_PTHREAD_SIGMASK_03},
 *    @llrref{LLRQ_LIBC_SIGMASK_PTHREAD_SIGMASK_04}
 * 5. If @p set is not NULL: @llrref{LLRQ_LIBC_SIGMASK_PTHREAD_SIGMASK_01},
 *    @llrref{LLRQ_LIBC_SIGMASK_PTHREAD_SIGMASK_02},
 *    @llrref{LLRQ_LIBC_SIGMASK_PTHREAD_SIGMASK_03},
 *    @llrref{LLRQ_LIBC_SIGMASK_PTHREAD_SIGMASK_04},
 *    @llrref{LLRQ_LIBC_SIGMASK_PTHREAD_SIGMASK_05}
 *    1. Set @p given to @p{*set}.
 *    2. Set @p operation to @p how.
 * 6. Call @p msection_enter() with the address of @p{__libc_thread_section}.
 *    @llrref{LLRQ_LIBC_SIGMASK_PTHREAD_SIGMASK_08}
 * 7. Set @p old to @p{self->blocked}.
 *    @llrref{LLRQ_LIBC_SIGMASK_PTHREAD_SIGMASK_06}
 * 8. Set @p mask to @p old. @llrref{LLRQ_LIBC_SIGMASK_PTHREAD_SIGMASK_05}
 * 9. Depending on @p{operation}: @llrref{LLRQ_LIBC_SIGMASK_PTHREAD_SIGMASK_01},
 *    @llrref{LLRQ_LIBC_SIGMASK_PTHREAD_SIGMASK_02},
 *    @llrref{LLRQ_LIBC_SIGMASK_PTHREAD_SIGMASK_03},
 *    @llrref{LLRQ_LIBC_SIGMASK_PTHREAD_SIGMASK_05}
 *    1. Case @p{SIG_BLOCK}: @llrref{LLRQ_LIBC_SIGMASK_PTHREAD_SIGMASK_01},
 *       @llrref{LLRQ_LIBC_SIGMASK_PTHREAD_SIGMASK_04}
 *       1. Set @p mask to @p{old | given}.
 *       2. Leave the switch.
 *    2. Case @p{SIG_UNBLOCK}: @llrref{LLRQ_LIBC_SIGMASK_PTHREAD_SIGMASK_02}
 *       1. Set @p mask to @p{old & ~given}.
 *       2. Leave the switch.
 *    3. Case @p{SIG_SETMASK}: @llrref{LLRQ_LIBC_SIGMASK_PTHREAD_SIGMASK_03}
 *       1. Set @p mask to @p given.
 *       2. Leave the switch.
 *    4. Default: @llrref{LLRQ_LIBC_SIGMASK_PTHREAD_SIGMASK_05}
 *       1. Set @p error to @p{EINVAL}.
 *       2. Leave the switch.
 * 10. Set @p{self->blocked} to @p{mask & SIGNALS_BLOCKABLE}.
 *     @llrref{LLRQ_LIBC_SIGMASK_PTHREAD_SIGMASK_01},
 *     @llrref{LLRQ_LIBC_SIGMASK_PTHREAD_SIGMASK_02},
 *     @llrref{LLRQ_LIBC_SIGMASK_PTHREAD_SIGMASK_03},
 *     @llrref{LLRQ_LIBC_SIGMASK_PTHREAD_SIGMASK_07}
 * 11. Call @p{__libc_signal_leave()}.
 *     @llrref{LLRQ_LIBC_SIGMASK_PTHREAD_SIGMASK_08}
 * 12. If @p error is equal to @p 0 and @p oset is not NULL:
 *     @llrref{LLRQ_LIBC_SIGMASK_PTHREAD_SIGMASK_05},
 *     @llrref{LLRQ_LIBC_SIGMASK_PTHREAD_SIGMASK_06}
 *     1. Set @p{*oset} to @p old. @llrref{LLRQ_LIBC_SIGMASK_PTHREAD_SIGMASK_06}
 * 13. Return @p error. @llrref{LLRQ_LIBC_SIGMASK_PTHREAD_SIGMASK_01},
 *     @llrref{LLRQ_LIBC_SIGMASK_PTHREAD_SIGMASK_02},
 *     @llrref{LLRQ_LIBC_SIGMASK_PTHREAD_SIGMASK_03},
 *     @llrref{LLRQ_LIBC_SIGMASK_PTHREAD_SIGMASK_04},
 *     @llrref{LLRQ_LIBC_SIGMASK_PTHREAD_SIGMASK_05}
 *
 * @calls
 * - msection_enter()
 * - `__libc_signal_leave()`
 */
int pthread_sigmask(int how, const sigset_t *set, sigset_t *oset)
{
    __libc_thread_t *self = &posix_config_threads[kshd.current_thread_id];
    // Without a set, no signal is added.
    sigset_t given = 0U;
    int operation = SIG_BLOCK;
    sigset_t old;
    sigset_t mask;
    int error = 0;

    if (set != NULL) {
        given = *set;
        operation = how;
    }

    msection_enter(&__libc_thread_section);
    old = self->blocked;
    mask = old;
    switch (operation) {
    case SIG_BLOCK:
        mask = old | given;
        break;
    case SIG_UNBLOCK:
        mask = old & ~given;
        break;
    case SIG_SETMASK:
        mask = given;
        break;
    default:
        error = EINVAL;
        break;
    }
    self->blocked = mask & SIGNALS_BLOCKABLE;
    __libc_signal_leave();

    if ((error == 0) && (oset != NULL)) {
        *oset = old;
    }

    return error;
}

/**
 * @funcname sigpending
 *
 * @description
 * Gives the pending signals that the calling thread blocks (POSIX.1-2024).
 *
 * @params
 * @table
 * @row{set, sigset_t *, [out] Where the set of these signals is stored.}
 * @endtable
 *
 * @return 0.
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
 * @row{pending, sigset_t, The set}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_SIGMASK_SIGPENDING_01}: @p sigpending() shall store the
 *   set of the signals that are pending and that the calling thread blocks at
 *   @p set, and return 0.
 *   @traced_from{SRQ_LIBC_SIGNAL_010}
 *   @traces_to{LLRQ_LIBC_SIGMASK_SIGPENDING_01}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_SIGMASK_SIGPENDING_01}: @p sigpending() shall store the
 *   signals of @p{__libc_signal_pending()} that are in @p blocked of the
 *   element of @p{posix_config_threads} for the calling thread, both read in
 *   the critical section @p{__libc_thread_section}, at @p set, and return 0.
 *   @traced_from{HLRQ_LIBC_SIGMASK_SIGPENDING_01}
 *
 * @design
 * 1. Call @p msection_enter() with the address of @p{__libc_thread_section}.
 *    @llrref{LLRQ_LIBC_SIGMASK_SIGPENDING_01}
 * 2. Set @p pending to @p{__libc_signal_pending() &
 *    posix_config_threads[kshd.current_thread_id].blocked}.
 *    @llrref{LLRQ_LIBC_SIGMASK_SIGPENDING_01}
 * 3. Call @p msection_leave() with the address of @p{__libc_thread_section}.
 *    @llrref{LLRQ_LIBC_SIGMASK_SIGPENDING_01}
 * 4. Set @p{*set} to @p pending. @llrref{LLRQ_LIBC_SIGMASK_SIGPENDING_01}
 * 5. Return @p 0. @llrref{LLRQ_LIBC_SIGMASK_SIGPENDING_01}
 *
 * @calls
 * - msection_enter()
 * - `__libc_signal_pending()`
 * - msection_leave()
 */
int sigpending(sigset_t *set)
{
    sigset_t pending;

    msection_enter(&__libc_thread_section);
    pending = __libc_signal_pending() &
              posix_config_threads[kshd.current_thread_id].blocked;
    msection_leave(&__libc_thread_section);
    *set = pending;

    return 0;
}
