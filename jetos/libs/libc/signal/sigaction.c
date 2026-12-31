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
	sigaction() of libc, and how a function of the application handles a
	signal.

	The kernel interrupts a thread for a signal between two instructions of
	its own code, never in a critical section of the library. It stores the
	registers on the stack of the thread and enters __libc_signal_entry()
	there, which calls __libc_signal_dispatch(). While this one takes
	signals, no other one interrupts the thread, but while a function
	handles a signal, others can.
*/

/*
	MISRA C:2025 Rule 21.5 deviation (this file): it is a part of the
	library that provides <signal.h>.

	MISRA C:2025 Rule 21.12 deviation (this file): a function that handles a
	signal gets the default floating-point environment.

	MISRA C:2025 Rule 11.6 deviation (this file): SIG_DFL and SIG_IGN are
	functions that don't exist, and a siginfo_t has a pointer for the
	address of a mistake, which needn't be one.
*/

/**
 * @file
 * sigaction() of libc, and how a signal is handled.
 */

#include <errno.h>
#include <fenv.h>
#include <limits.h>
#include <signal.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <string.h>
#include <unistd.h>
#include <kernel_shared_data.h>
#include <msection.h>
#include <posix_config.h>
#include <uapi/signal_types.h>
#include "../pthread/pthread_internal.h"
#include "signal_internal.h"

// The actions of the signals, by their numbers. The first ones are SIG_DFL.
static struct sigaction actions[NSIG_MAX];

// The signals for the mistakes that the kernel reports: jet_signal_cause_e.
static const __libc_fault_t faults[JET_SIGNAL_CAUSES] = {
    [JET_SIGNAL_CAUSE_DIVISION] = { SIGFPE, FPE_INTDIV },
    [JET_SIGNAL_CAUSE_INSTRUCTION] = { SIGILL, ILL_ILLOPC },
    [JET_SIGNAL_CAUSE_ADDRESS] = { SIGSEGV, SEGV_MAPERR },
    [JET_SIGNAL_CAUSE_ACCESS] = { SIGSEGV, SEGV_ACCERR },
    [JET_SIGNAL_CAUSE_ALIGNMENT] = { SIGBUS, BUS_ADRALN }
};

_Static_assert(__LIBC_REGISTERS == JET_SIGNAL_REGISTERS,
               "an mcontext_t has room for all registers");

/**
 * @funcname caught_faults
 *
 * @description
 * Gives the mistakes of a thread for which the kernel has to enter the library:
 * those whose signals functions of the application handle.
 *
 * @return A bit for each of these mistakes, whose number is that of its
 *         jet_signal_cause_e.
 *
 * @globals
 * @table
 * @row{faults, const __libc_fault_t[6], The signals for the mistakes that the
 *   kernel reports}
 * @row{__libc_signals_caught, sigset_t, The signals that functions of the
 *   application handle}
 * @endtable
 *
 * @locals
 * @table
 * @row{i, uint32_t, The number of a mistake}
 * @row{result, uint32_t, The bits}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_SIGACTION_CAUGHT_FAULTS_01}: @p caught_faults() shall
 *   return the mistakes for whose signals the application has functions, and no
 *   others.
 *   @traced_from{SRQ_LIBC_SIGNAL_034}
 *   @traces_to{LLRQ_LIBC_SIGACTION_CAUGHT_FAULTS_01}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_SIGACTION_CAUGHT_FAULTS_01}: @p caught_faults() shall
 *   return a number whose bit @p i is 1 if @p i is from
 *   @p{JET_SIGNAL_CAUSE_DIVISION} to @p{JET_SIGNAL_CAUSES} minus 1 and the
 *   signal @p signo of the element @p i of @p{faults} is in
 *   @p{__libc_signals_caught}, and 0 if not.
 *   @traced_from{HLRQ_LIBC_SIGACTION_CAUGHT_FAULTS_01}
 *
 * @design
 * 1. Set @p result to @p{0U}. @llrref{LLRQ_LIBC_SIGACTION_CAUGHT_FAULTS_01}
 * 2. Set @p i to @p{(uint32_t) JET_SIGNAL_CAUSE_DIVISION}; then while @p i is
 *    less than @p{JET_SIGNAL_CAUSES}, repeat (after each pass: increment @p i):
 *    @llrref{LLRQ_LIBC_SIGACTION_CAUGHT_FAULTS_01}
 *    1. If @p{SIGNAL_SET(faults[i].signo) & __libc_signals_caught} is not equal
 *       to @p{0U}:
 *       1. Add the bit @p{1U << i} to @p result.
 * 3. Return @p result. @llrref{LLRQ_LIBC_SIGACTION_CAUGHT_FAULTS_01}
 *
 * @calls
 * None.
 */
static uint32_t caught_faults(void)
{
    uint32_t result = 0U;

    for (uint32_t i = (uint32_t) JET_SIGNAL_CAUSE_DIVISION;
         i < JET_SIGNAL_CAUSES; i++) {
        if ((SIGNAL_SET(faults[i].signo) & __libc_signals_caught) != 0U) {
            result |= 1U << i;
        }
    }

    return result;
}

/**
 * @funcname set_action
 *
 * @description
 * Sets the action of a signal, and all that depends on it. Called in the
 * critical section of the threads.
 *
 * @params
 * @table
 * @row{signo, int, [in] The number of the signal.}
 * @row{action, const struct sigaction *, [in] The action.}
 * @endtable
 *
 * @globals
 * @table
 * @row{kshd, jet_kernel_shared_t, The data that the kernel shares with the
 *   partition}
 * @row{actions, struct sigaction[64], The actions of the signals}
 * @row{__libc_signals_caught, sigset_t, The signals that functions of the
 *   application handle}
 * @row{__libc_signals_ignored, sigset_t, The signals that have no effect}
 * @endtable
 *
 * @locals
 * @table
 * @row{set, const sigset_t, The set with this signal}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_SIGACTION_SET_ACTION_01}: @p set_action() shall make the
 *   action at @p action that of the signal @p signo.
 *   @traced_from{SRQ_LIBC_SIGNAL_023}
 *   @traces_to{LLRQ_LIBC_SIGACTION_SET_ACTION_01}
 * - @hlrid{HLRQ_LIBC_SIGACTION_SET_ACTION_02}: If the action is @p{SIG_IGN}, or
 *   @p{SIG_DFL} for a signal that has no effect by default, @p set_action()
 *   shall let the signal have no effect, and remove it if it is pending.
 *   @traced_from{SRQ_LIBC_SIGNAL_017, SRQ_LIBC_SIGNAL_027}
 *   @traces_to{LLRQ_LIBC_SIGACTION_SET_ACTION_02}
 * - @hlrid{HLRQ_LIBC_SIGACTION_SET_ACTION_03}: If the action is a function,
 *   @p set_action() shall let this function handle the signal when it takes
 *   effect.
 *   @traced_from{SRQ_LIBC_SIGNAL_024}
 *   @traces_to{LLRQ_LIBC_SIGACTION_SET_ACTION_03}
 * - @hlrid{HLRQ_LIBC_SIGACTION_SET_ACTION_04}: If the action is @p{SIG_DFL} for
 *   a signal that ends or stops the partition by default, @p set_action() shall
 *   let the signal do that when it takes effect.
 *   @traced_from{SRQ_LIBC_SIGNAL_015, SRQ_LIBC_SIGNAL_016}
 *   @traces_to{LLRQ_LIBC_SIGACTION_SET_ACTION_04}
 * - @hlrid{HLRQ_LIBC_SIGACTION_SET_ACTION_05}: If @p signo is the signal for a
 *   mistake of a thread, @p set_action() shall let the kernel treat the mistake
 *   as a signal exactly as long as the action is a function.
 *   @traced_from{SRQ_LIBC_SIGNAL_034}
 *   @traces_to{LLRQ_LIBC_SIGACTION_SET_ACTION_05}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_SIGACTION_SET_ACTION_01}: @p set_action() shall copy the
 *   action at @p action to the element @p signo of @p{actions}.
 *   @traced_from{HLRQ_LIBC_SIGACTION_SET_ACTION_01}
 * - @llrid{LLRQ_LIBC_SIGACTION_SET_ACTION_02}: If @p sa_handler of the action
 *   is @p{SIG_IGN}, or @p{SIG_DFL} for a signal in @p{SIGNALS_IGNORED},
 *   @p set_action() shall add the signal to @p{__libc_signals_ignored}, remove
 *   it from @p{__libc_signals_caught}, and call @p{__libc_signal_discard()}
 *   once with it.
 *   @traced_from{HLRQ_LIBC_SIGACTION_SET_ACTION_02}
 * - @llrid{LLRQ_LIBC_SIGACTION_SET_ACTION_03}: If @p sa_handler is neither
 *   @p{SIG_IGN} nor @p{SIG_DFL}, @p set_action() shall add the signal to
 *   @p{__libc_signals_caught} and remove it from @p{__libc_signals_ignored}.
 *   @traced_from{HLRQ_LIBC_SIGACTION_SET_ACTION_03}
 * - @llrid{LLRQ_LIBC_SIGACTION_SET_ACTION_04}: If @p sa_handler is @p{SIG_DFL}
 *   for a signal that is not in @p{SIGNALS_IGNORED}, @p set_action() shall
 *   remove the signal from both sets.
 *   @traced_from{HLRQ_LIBC_SIGACTION_SET_ACTION_04}
 * - @llrid{LLRQ_LIBC_SIGACTION_SET_ACTION_05}: After that, @p set_action()
 *   shall set @p{kshd.signal_faults} to the result of @p caught_faults().
 *   @traced_from{HLRQ_LIBC_SIGACTION_SET_ACTION_05}
 *
 * @design
 * 1. Set @p set to @p{SIGNAL_SET(signo)}.
 *    @llrref{LLRQ_LIBC_SIGACTION_SET_ACTION_02},
 *    @llrref{LLRQ_LIBC_SIGACTION_SET_ACTION_03},
 *    @llrref{LLRQ_LIBC_SIGACTION_SET_ACTION_04}
 * 2. Set @p{actions[signo]} to @p{*action}.
 *    @llrref{LLRQ_LIBC_SIGACTION_SET_ACTION_01}
 * 3. Clear the bits @p set in @p{__libc_signals_caught}.
 *    @llrref{LLRQ_LIBC_SIGACTION_SET_ACTION_02},
 *    @llrref{LLRQ_LIBC_SIGACTION_SET_ACTION_04}
 * 4. Clear the bits @p set in @p{__libc_signals_ignored}.
 *    @llrref{LLRQ_LIBC_SIGACTION_SET_ACTION_03},
 *    @llrref{LLRQ_LIBC_SIGACTION_SET_ACTION_04}
 * 5. If @p{action->sa_handler} is equal to @p{SIG_IGN}, or
 *    @p{action->sa_handler} is equal to @p{SIG_DFL} and
 *    @p{set & SIGNALS_IGNORED} is not equal to @p{0U}:
 *    @llrref{LLRQ_LIBC_SIGACTION_SET_ACTION_02}
 *    1. Add the bits @p set to @p{__libc_signals_ignored}.
 *    2. Call @p{__libc_signal_discard()} with the argument @p set.
 * 6. Otherwise, if @p{action->sa_handler} is not equal to @p{SIG_DFL}:
 *    @llrref{LLRQ_LIBC_SIGACTION_SET_ACTION_03}
 *    1. Add the bits @p set to @p{__libc_signals_caught}.
 * 7. Set @p{kshd.signal_faults} to @p{caught_faults()}.
 *    @llrref{LLRQ_LIBC_SIGACTION_SET_ACTION_05}
 *
 * @calls
 * - `__libc_signal_discard()`
 * - caught_faults()
 */
static void set_action(int signo, const struct sigaction *action)
{
    const sigset_t set = SIGNAL_SET(signo);

    actions[signo] = *action;
    __libc_signals_caught &= ~set;
    __libc_signals_ignored &= ~set;
    if ((action->sa_handler == SIG_IGN) ||
        ((action->sa_handler == SIG_DFL) && ((set & SIGNALS_IGNORED) != 0U))) {
        __libc_signals_ignored |= set;
        __libc_signal_discard(set);
    } else if (action->sa_handler != SIG_DFL) {
        __libc_signals_caught |= set;
    } else {
        // It ends or stops the partition.
    }
    kshd.signal_faults = caught_faults();
}

/**
 * @funcname sigaction
 *
 * @description
 * Reads and changes the action of a signal (POSIX.1-2024): what happens when it
 * takes effect. A function of the application can handle it, it can be ignored,
 * or have its default effect.
 *
 * The new action counts for signals that are pending already, too. The flag
 * SA_NOCLDSTOP has no effect, as a partition has no child processes.
 *
 * @params
 * @table
 * @row{sig, int, [in] The number of the signal.}
 * @row{act, const struct sigaction *, [in] The new action, or NULL if it stays
 *   the same.}
 * @row{oact, struct sigaction *, [out] Where the action before is stored, or
 *   NULL.}
 * @endtable
 *
 * @return 0, or -1 with EINVAL in errno if there is no such signal, or if the
 *         action of SIGKILL or SIGSTOP would change.
 *
 * @globals
 * @table
 * @row{kshd, jet_kernel_shared_t, The data that the kernel shares with the
 *   partition}
 * @row{actions, struct sigaction[64], The actions of the signals}
 * @row{__libc_thread_section, msection_t, The critical section of the threads
 *   and of what they wait for}
 * @endtable
 *
 * @locals
 * @table
 * @row{error, int, The number of the error, or 0}
 * @row{old, struct sigaction, The action before}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_SIGACTION_SIGACTION_01}: If @p sig is the number of a
 *   signal, and @p act is NULL or @p sig is neither @p{SIGKILL} nor
 *   @p{SIGSTOP}, @p sigaction() shall store the action of the signal at
 *   @p oact, if this is not NULL, and return 0.
 *   @traced_from{SRQ_LIBC_SIGNAL_023}
 *   @traces_to{LLRQ_LIBC_SIGACTION_SIGACTION_01,
 *     LLRQ_LIBC_SIGACTION_SIGACTION_04}
 * - @hlrid{HLRQ_LIBC_SIGACTION_SIGACTION_02}: If @p act is not NULL in this
 *   case, @p sigaction() shall make the action at @p act that of the signal.
 *   @traced_from{SRQ_LIBC_SIGNAL_023}
 *   @traces_to{LLRQ_LIBC_SIGACTION_SIGACTION_02,
 *     LLRQ_LIBC_SIGACTION_SIGACTION_03}
 * - @hlrid{HLRQ_LIBC_SIGACTION_SIGACTION_03}: If @p sig is not the number of a
 *   signal, @p sigaction() shall return -1 and store @p{EINVAL} in @p{errno}.
 *   @traced_from{SRQ_LIBC_SIGNAL_023, SRQ_LIBC_ERRNO_003}
 *   @traces_to{LLRQ_LIBC_SIGACTION_SIGACTION_05}
 * - @hlrid{HLRQ_LIBC_SIGACTION_SIGACTION_04}: If @p act is not NULL and @p sig
 *   is @p{SIGKILL} or @p{SIGSTOP}, @p sigaction() shall return -1, store
 *   @p{EINVAL} in @p{errno} and leave the action as it is.
 *   @traced_from{SRQ_LIBC_SIGNAL_023, SRQ_LIBC_ERRNO_003}
 *   @traces_to{LLRQ_LIBC_SIGACTION_SIGACTION_06}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_SIGACTION_SIGACTION_01}: If @p{__libc_is_signal()} returns
 *   true for @p sig, and @p act is NULL or the signal is in
 *   @p{SIGNALS_BLOCKABLE}, @p sigaction() shall copy the element @p sig of
 *   @p{actions}, as it was before the call, to @p oact if this is not NULL, and
 *   return 0.
 *   @traced_from{HLRQ_LIBC_SIGACTION_SIGACTION_01}
 * - @llrid{LLRQ_LIBC_SIGACTION_SIGACTION_02}: If @p act is not NULL in this
 *   case, @p sigaction() shall call @p set_action() once with @p sig and
 *   @p act, in the critical section @p{__libc_thread_section}, which it leaves
 *   with @p{__libc_signal_leave()}.
 *   @traced_from{HLRQ_LIBC_SIGACTION_SIGACTION_02}
 * - @llrid{LLRQ_LIBC_SIGACTION_SIGACTION_03}: In this case, @p sigaction()
 *   shall set @p{kshd.signal_entry} to the address of @p{__libc_signal_entry()}
 *   before that.
 *   @traced_from{HLRQ_LIBC_SIGACTION_SIGACTION_02}
 * - @llrid{LLRQ_LIBC_SIGACTION_SIGACTION_04}: If @p oact is NULL,
 *   @p sigaction() shall store no action.
 *   @traced_from{HLRQ_LIBC_SIGACTION_SIGACTION_01}
 * - @llrid{LLRQ_LIBC_SIGACTION_SIGACTION_05}: If @p{__libc_is_signal()} returns
 *   false for @p sig, @p sigaction() shall return the result of
 *   @p{__libc_result()} for @p{EINVAL} and change nothing.
 *   @traced_from{HLRQ_LIBC_SIGACTION_SIGACTION_03}
 * - @llrid{LLRQ_LIBC_SIGACTION_SIGACTION_06}: If @p act is not NULL and the
 *   signal is not in @p{SIGNALS_BLOCKABLE}, @p sigaction() shall return the
 *   result of @p{__libc_result()} for @p{EINVAL} and change nothing.
 *   @traced_from{HLRQ_LIBC_SIGACTION_SIGACTION_04}
 *
 * @design
 * 1. Set @p error to @p 0. @llrref{LLRQ_LIBC_SIGACTION_SIGACTION_01}
 * 2. If @p{__libc_is_signal(sig)} is false, or @p act is not NULL and
 *    @p{SIGNAL_SET(sig) & SIGNALS_BLOCKABLE} is equal to @p{0U}:
 *    @llrref{LLRQ_LIBC_SIGACTION_SIGACTION_05},
 *    @llrref{LLRQ_LIBC_SIGACTION_SIGACTION_06}
 *    1. Set @p error to @p{EINVAL}.
 * 3. Otherwise: @llrref{LLRQ_LIBC_SIGACTION_SIGACTION_01},
 *    @llrref{LLRQ_LIBC_SIGACTION_SIGACTION_02},
 *    @llrref{LLRQ_LIBC_SIGACTION_SIGACTION_03},
 *    @llrref{LLRQ_LIBC_SIGACTION_SIGACTION_04}
 *    1. Set @p{kshd.signal_entry} to @p{(uintptr_t) __libc_signal_entry}.
 *       @llrref{LLRQ_LIBC_SIGACTION_SIGACTION_03}
 *    2. Call @p msection_enter() with the address of @p{__libc_thread_section}.
 *       @llrref{LLRQ_LIBC_SIGACTION_SIGACTION_02}
 *    3. Set @p old to @p{actions[sig]}.
 *       @llrref{LLRQ_LIBC_SIGACTION_SIGACTION_01}
 *    4. If @p act is not NULL: @llrref{LLRQ_LIBC_SIGACTION_SIGACTION_02}
 *       1. Call @p set_action() with the arguments @p sig and @p act.
 *    5. Call @p{__libc_signal_leave()}.
 *       @llrref{LLRQ_LIBC_SIGACTION_SIGACTION_02}
 *    6. If @p oact is not NULL: @llrref{LLRQ_LIBC_SIGACTION_SIGACTION_01},
 *       @llrref{LLRQ_LIBC_SIGACTION_SIGACTION_04}
 *       1. Set @p{*oact} to @p old. @llrref{LLRQ_LIBC_SIGACTION_SIGACTION_01}
 * 4. Return @p{__libc_result(error)}.
 *    @llrref{LLRQ_LIBC_SIGACTION_SIGACTION_01},
 *    @llrref{LLRQ_LIBC_SIGACTION_SIGACTION_05},
 *    @llrref{LLRQ_LIBC_SIGACTION_SIGACTION_06}
 *
 * @calls
 * - `__libc_is_signal()`
 * - msection_enter()
 * - set_action()
 * - `__libc_signal_leave()`
 * - `__libc_result()`
 */
int sigaction(int sig, const struct sigaction *act, struct sigaction *oact)
{
    struct sigaction old;
    int error = 0;

    if (!__libc_is_signal(sig) ||
        ((act != NULL) && ((SIGNAL_SET(sig) & SIGNALS_BLOCKABLE) == 0U))) {
        error = EINVAL;
    } else {
	/*
	MISRA C:2025 Rule 11.1 deviation: the kernel takes the address of the
	function as an integer.
	*/
        kshd.signal_entry = (uintptr_t) __libc_signal_entry;
        msection_enter(&__libc_thread_section);
        old = actions[sig];
        if (act != NULL) {
            set_action(sig, act);
        }
        __libc_signal_leave();
        if (oact != NULL) {
            *oact = old;
        }
    }

    return __libc_result(error);
}

/**
 * @funcname take_own_signal
 *
 * @description
 * Finds the signal that a thread has for itself alone, and that is never
 * pending: that of a mistake that it has just made, or SIGABRT in abort().
 * Called in the critical section of the threads.
 *
 * @params
 * @table
 * @row{context, const jet_signal_context_t *, [in] What the kernel has stored:
 *   the registers of the thread, and the reason.}
 * @row{info, siginfo_t *, [out] Where the signal is stored.}
 * @endtable
 *
 * @return true if there is one, false if not.
 *
 * @globals
 * @table
 * @row{kshd, jet_kernel_shared_t, The data that the kernel shares with the
 *   partition}
 * @row{faults, const __libc_fault_t[6], The signals for the mistakes that the
 *   kernel reports}
 * @row{__libc_signals_caught, sigset_t, The signals that functions of the
 *   application handle}
 * @endtable
 *
 * @locals
 * @table
 * @row{fault, const __libc_fault_t *, The signal for the mistake}
 * @row{is_found, bool, The answer}
 * @row{raised, const int, The signal that the thread sends itself, or 0}
 * @row{shared, jet_thread_shared_data_t *, The shared data of the thread}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_SIGACTION_TAKE_OWN_SIGNAL_01}: If the kernel has
 *   interrupted the thread for a mistake, @p take_own_signal() shall store the
 *   signal for it at @p info, with the code of the mistake and its address, and
 *   return true: @p{SIGFPE} with @p{FPE_INTDIV} for a division, @p{SIGILL} with
 *   @p{ILL_ILLOPC} for an instruction, @p{SIGSEGV} with @p{SEGV_MAPERR} for an
 *   address without memory, @p{SIGSEGV} with @p{SEGV_ACCERR} for an access that
 *   is not allowed, and @p{SIGBUS} with @p{BUS_ADRALN} for a wrong alignment.
 *   @traced_from{SRQ_LIBC_SIGNAL_034}
 *   @traces_to{LLRQ_LIBC_SIGACTION_TAKE_OWN_SIGNAL_01}
 * - @hlrid{HLRQ_LIBC_SIGACTION_TAKE_OWN_SIGNAL_02}: If the thread has called
 *   @p{abort()}, and a function handles @p{SIGABRT}, @p take_own_signal() shall
 *   store this signal at @p info, with the code @p{SI_USER} and the ID of the
 *   process, and return true.
 *   @traced_from{SRQ_LIBC_SIGNAL_037}
 *   @traces_to{LLRQ_LIBC_SIGACTION_TAKE_OWN_SIGNAL_02,
 *     LLRQ_LIBC_SIGACTION_TAKE_OWN_SIGNAL_04}
 * - @hlrid{HLRQ_LIBC_SIGACTION_TAKE_OWN_SIGNAL_03}: If neither is the case,
 *   @p take_own_signal() shall return false.
 *   @traced_from{SRQ_LIBC_SIGNAL_024, SRQ_LIBC_SIGNAL_037}
 *   @traces_to{LLRQ_LIBC_SIGACTION_TAKE_OWN_SIGNAL_03,
 *     LLRQ_LIBC_SIGACTION_TAKE_OWN_SIGNAL_04}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_SIGACTION_TAKE_OWN_SIGNAL_01}: If @p cause of @p context
 *   is not @p{JET_SIGNAL_CAUSE_REQUEST}, @p take_own_signal() shall set, in
 *   @p info, @p si_signo and @p si_code to @p signo and @p code of the element
 *   @p cause of @p{faults}, @p si_addr to @p address of @p context, and the
 *   rest to 0, and return true.
 *   @traced_from{HLRQ_LIBC_SIGACTION_TAKE_OWN_SIGNAL_01}
 * - @llrid{LLRQ_LIBC_SIGACTION_TAKE_OWN_SIGNAL_02}: If @p cause is
 *   @p{JET_SIGNAL_CAUSE_REQUEST} and @p signal_raised of the calling thread is
 *   a signal in @p{__libc_signals_caught}, @p take_own_signal() shall set, in
 *   @p info, @p si_signo to it, @p si_code to @p{SI_USER}, @p si_pid to the
 *   result of @p getpid(), and the rest to 0, and return true.
 *   @traced_from{HLRQ_LIBC_SIGACTION_TAKE_OWN_SIGNAL_02}
 * - @llrid{LLRQ_LIBC_SIGACTION_TAKE_OWN_SIGNAL_03}: If @p cause is
 *   @p{JET_SIGNAL_CAUSE_REQUEST} and @p signal_raised is 0 or a signal that is
 *   not in this set, @p take_own_signal() shall return false.
 *   @traced_from{HLRQ_LIBC_SIGACTION_TAKE_OWN_SIGNAL_03}
 * - @llrid{LLRQ_LIBC_SIGACTION_TAKE_OWN_SIGNAL_04}: @p take_own_signal() shall
 *   set @p signal_raised of the calling thread to 0.
 *   @traced_from{HLRQ_LIBC_SIGACTION_TAKE_OWN_SIGNAL_02,
 *     HLRQ_LIBC_SIGACTION_TAKE_OWN_SIGNAL_03}
 *
 * @design
 * 1. Set @p shared to the address of @p{kshd.tshd[kshd.current_thread_id]}.
 *    @llrref{LLRQ_LIBC_SIGACTION_TAKE_OWN_SIGNAL_02},
 *    @llrref{LLRQ_LIBC_SIGACTION_TAKE_OWN_SIGNAL_03},
 *    @llrref{LLRQ_LIBC_SIGACTION_TAKE_OWN_SIGNAL_04}
 * 2. Set @p raised to @p{(int) shared->signal_raised}.
 *    @llrref{LLRQ_LIBC_SIGACTION_TAKE_OWN_SIGNAL_02},
 *    @llrref{LLRQ_LIBC_SIGACTION_TAKE_OWN_SIGNAL_03}
 * 3. Set @p is_found to true. @llrref{LLRQ_LIBC_SIGACTION_TAKE_OWN_SIGNAL_01},
 *    @llrref{LLRQ_LIBC_SIGACTION_TAKE_OWN_SIGNAL_02}
 * 4. Set @p{shared->signal_raised} to @p{0U}.
 *    @llrref{LLRQ_LIBC_SIGACTION_TAKE_OWN_SIGNAL_04}
 * 5. Call @p memset() with the arguments @p info, @p 0 and @p{sizeof(*info)},
 *    and discard the result. @llrref{LLRQ_LIBC_SIGACTION_TAKE_OWN_SIGNAL_01},
 *    @llrref{LLRQ_LIBC_SIGACTION_TAKE_OWN_SIGNAL_02}
 * 6. If @p{context->cause} is not equal to
 *    @p{(uint64_t) JET_SIGNAL_CAUSE_REQUEST}:
 *    @llrref{LLRQ_LIBC_SIGACTION_TAKE_OWN_SIGNAL_01}
 *    1. Set @p fault to the address of @p{faults[context->cause]}.
 *    2. Set @p{info->si_signo} to @p{fault->signo}.
 *    3. Set @p{info->si_code} to @p{fault->code}.
 *    4. Set @p{info->si_addr} to @p{(void *) context->address}.
 * 7. Otherwise, if @p{SIGNAL_SET(raised) & __libc_signals_caught} is not equal
 *    to @p{0U}: @llrref{LLRQ_LIBC_SIGACTION_TAKE_OWN_SIGNAL_02}
 *    1. Set @p{info->si_signo} to @p raised.
 *    2. Set @p{info->si_code} to @p{SI_USER}.
 *    3. Set @p{info->si_pid} to @p{getpid()}.
 * 8. Otherwise: @llrref{LLRQ_LIBC_SIGACTION_TAKE_OWN_SIGNAL_03}
 *    1. Set @p is_found to false.
 * 9. Return @p is_found. @llrref{LLRQ_LIBC_SIGACTION_TAKE_OWN_SIGNAL_01},
 *    @llrref{LLRQ_LIBC_SIGACTION_TAKE_OWN_SIGNAL_02},
 *    @llrref{LLRQ_LIBC_SIGACTION_TAKE_OWN_SIGNAL_03}
 *
 * @calls
 * - memset()
 * - getpid()
 */
static bool take_own_signal(const jet_signal_context_t *context,
                            siginfo_t *info)
{
    jet_thread_shared_data_t *shared = &kshd.tshd[kshd.current_thread_id];
    const int raised = (int) shared->signal_raised;
    bool is_found = true;

    shared->signal_raised = 0U;
    (void) memset(info, 0, sizeof(*info));
    if (context->cause != (uint64_t) JET_SIGNAL_CAUSE_REQUEST) {
        const __libc_fault_t *fault = &faults[context->cause];

        info->si_signo = fault->signo;
        info->si_code = fault->code;
        info->si_addr = (void *) context->address;
    } else if ((SIGNAL_SET(raised) & __libc_signals_caught) != 0U) {
        info->si_signo = raised;
        info->si_code = SI_USER;
        info->si_pid = getpid();
    } else {
        is_found = false;
    }

    return is_found;
}

/**
 * @funcname handle_signal
 *
 * @description
 * Lets the function of the application handle a signal in the calling thread,
 * which other signals can interrupt meanwhile. Called in the critical section
 * of the threads, which it leaves while the function runs.
 *
 * The function may leave with longjmp(): then handle_signal() doesn't return,
 * and the thread goes on blocking the signals that it blocks in the function.
 *
 * @params
 * @table
 * @row{info, const siginfo_t *, [in] The signal.}
 * @row{context, const jet_signal_context_t *, [in] What the kernel has stored:
 *   the registers of the thread, and the reason.}
 * @endtable
 *
 * @globals
 * @table
 * @row{kshd, jet_kernel_shared_t, The data that the kernel shares with the
 *   partition}
 * @row{posix_config_threads, __libc_thread_t[], What libc keeps for each
 *   thread}
 * @row{actions, struct sigaction[64], The actions of the signals}
 * @row{__libc_thread_section, msection_t, The critical section of the threads
 *   and of what they wait for}
 * @endtable
 *
 * @locals
 * @table
 * @row{action, const struct sigaction, The action of the signal}
 * @row{before, const sigset_t, The signals that the thread blocks at first}
 * @row{default_action, static const struct sigaction, The action SIG_DFL}
 * @row{flags, const unsigned int, The flags of the action}
 * @row{given, siginfo_t, The signal, for the function}
 * @row{i, uint32_t, The number of a register}
 * @row{interrupted, ucontext_t, What the signal has interrupted, for the
 *   function}
 * @row{self, __libc_thread_t *, What libc keeps for the calling thread}
 * @row{signo, const int, The number of the signal}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_SIGACTION_HANDLE_SIGNAL_01}: If the action of the signal
 *   has the flag @p{SA_SIGINFO}, @p handle_signal() shall call its function
 *   once with the number of the signal, a copy of @p info, and the registers of
 *   the thread and the signals that it blocks.
 *   @traced_from{SRQ_LIBC_SIGNAL_024}
 *   @traces_to{LLRQ_LIBC_SIGACTION_HANDLE_SIGNAL_01,
 *     LLRQ_LIBC_SIGACTION_HANDLE_SIGNAL_02}
 * - @hlrid{HLRQ_LIBC_SIGACTION_HANDLE_SIGNAL_02}: If the action of the signal
 *   has not the flag @p{SA_SIGINFO}, @p handle_signal() shall call its function
 *   once with the number of the signal.
 *   @traced_from{SRQ_LIBC_SIGNAL_024}
 *   @traces_to{LLRQ_LIBC_SIGACTION_HANDLE_SIGNAL_03}
 * - @hlrid{HLRQ_LIBC_SIGACTION_HANDLE_SIGNAL_03}: While the function runs, the
 *   calling thread shall block the signals that it has blocked before, those of
 *   @p{sa_mask}, and, without the flag @p{SA_NODEFER}, the signal itself.
 *   @traced_from{SRQ_LIBC_SIGNAL_025}
 *   @traces_to{LLRQ_LIBC_SIGACTION_HANDLE_SIGNAL_04,
 *     LLRQ_LIBC_SIGACTION_HANDLE_SIGNAL_05}
 * - @hlrid{HLRQ_LIBC_SIGACTION_HANDLE_SIGNAL_04}: When the function returns,
 *   the calling thread shall block the same signals as before.
 *   @traced_from{SRQ_LIBC_SIGNAL_025}
 *   @traces_to{LLRQ_LIBC_SIGACTION_HANDLE_SIGNAL_06}
 * - @hlrid{HLRQ_LIBC_SIGACTION_HANDLE_SIGNAL_05}: If the action has the flag
 *   @p{SA_RESETHAND}, and the signal is not @p{SIGILL}, @p handle_signal()
 *   shall set the action to @p{SIG_DFL} before the function runs.
 *   @traced_from{SRQ_LIBC_SIGNAL_026}
 *   @traces_to{LLRQ_LIBC_SIGACTION_HANDLE_SIGNAL_07}
 * - @hlrid{HLRQ_LIBC_SIGACTION_HANDLE_SIGNAL_06}: @p handle_signal() shall let
 *   the function begin with the default floating-point environment.
 *   @traced_from{SRQ_LIBC_SIGNAL_038}
 *   @traces_to{LLRQ_LIBC_SIGACTION_HANDLE_SIGNAL_08}
 * - @hlrid{HLRQ_LIBC_SIGACTION_HANDLE_SIGNAL_07}: @p handle_signal() shall let
 *   other signals interrupt the function that the thread does not block.
 *   @traced_from{SRQ_LIBC_SIGNAL_025}
 *   @traces_to{LLRQ_LIBC_SIGACTION_HANDLE_SIGNAL_09}
 * - @hlrid{HLRQ_LIBC_SIGACTION_HANDLE_SIGNAL_08}: If the action has not the
 *   flag @p{SA_RESTART}, @p handle_signal() shall let a function that the
 *   signal has interrupted fail with @p{EINTR}.
 *   @traced_from{SRQ_LIBC_SIGNAL_029}
 *   @traces_to{LLRQ_LIBC_SIGACTION_HANDLE_SIGNAL_10}
 * - @hlrid{HLRQ_LIBC_SIGACTION_HANDLE_SIGNAL_09}: @p handle_signal() shall let
 *   @p{pause()} and @p{sigsuspend()} return in the calling thread.
 *   @traced_from{SRQ_LIBC_SIGNAL_031, SRQ_LIBC_SIGNAL_032}
 *   @traces_to{LLRQ_LIBC_SIGACTION_HANDLE_SIGNAL_11}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_SIGACTION_HANDLE_SIGNAL_01}: If the bit @p{SA_SIGINFO} is
 *   1 in @p sa_flags of the element @p si_signo of @p{actions},
 *   @p handle_signal() shall call its @p sa_sigaction once with @p si_signo,
 *   the address of a copy of @p info and that of a @p{ucontext_t}.
 *   @traced_from{HLRQ_LIBC_SIGACTION_HANDLE_SIGNAL_01}
 * - @llrid{LLRQ_LIBC_SIGACTION_HANDLE_SIGNAL_02}: In this @p{ucontext_t},
 *   @p uc_sigmask shall be @p blocked of the calling thread at the start,
 *   @p{uc_mcontext} have @p pc, @p sp, @p flags and the 31 @p registers of
 *   @p context, and all else be 0.
 *   @traced_from{HLRQ_LIBC_SIGACTION_HANDLE_SIGNAL_01}
 * - @llrid{LLRQ_LIBC_SIGACTION_HANDLE_SIGNAL_03}: If this bit is 0,
 *   @p handle_signal() shall call @p sa_handler of this action once with
 *   @p si_signo.
 *   @traced_from{HLRQ_LIBC_SIGACTION_HANDLE_SIGNAL_02}
 * - @llrid{LLRQ_LIBC_SIGACTION_HANDLE_SIGNAL_04}: Before that,
 *   @p handle_signal() shall add to @p blocked of the calling thread the
 *   signals of @p sa_mask that are in @p{SIGNALS_BLOCKABLE}, and the signal
 *   itself if the bit @p{SA_NODEFER} is 0 in @p{sa_flags}.
 *   @traced_from{HLRQ_LIBC_SIGACTION_HANDLE_SIGNAL_03}
 * - @llrid{LLRQ_LIBC_SIGACTION_HANDLE_SIGNAL_05}: If the bit @p{SA_NODEFER} is
 *   1, @p handle_signal() shall not add the signal itself.
 *   @traced_from{HLRQ_LIBC_SIGACTION_HANDLE_SIGNAL_03}
 * - @llrid{LLRQ_LIBC_SIGACTION_HANDLE_SIGNAL_06}: After that,
 *   @p handle_signal() shall set @p blocked to what it was at the start, in the
 *   critical section @p{__libc_thread_section}, in which it returns.
 *   @traced_from{HLRQ_LIBC_SIGACTION_HANDLE_SIGNAL_04}
 * - @llrid{LLRQ_LIBC_SIGACTION_HANDLE_SIGNAL_07}: If the bit @p{SA_RESETHAND}
 *   is 1 and @p si_signo is not @p{SIGILL}, @p handle_signal() shall call
 *   @p set_action() once with the signal and an action whose members are all 0,
 *   before it calls the function.
 *   @traced_from{HLRQ_LIBC_SIGACTION_HANDLE_SIGNAL_05}
 * - @llrid{LLRQ_LIBC_SIGACTION_HANDLE_SIGNAL_08}: Right before the function,
 *   @p handle_signal() shall call @p fesetenv() once with @p{FE_DFL_ENV},
 *   ignoring its result.
 *   @traced_from{HLRQ_LIBC_SIGACTION_HANDLE_SIGNAL_06}
 * - @llrid{LLRQ_LIBC_SIGACTION_HANDLE_SIGNAL_09}: @p handle_signal() shall
 *   leave the section with @p{__libc_signal_leave()} and call
 *   @p{__libc_signals_on()} once before the function, and set @p signals_on of
 *   the thread to 0 after it.
 *   @traced_from{HLRQ_LIBC_SIGACTION_HANDLE_SIGNAL_07}
 * - @llrid{LLRQ_LIBC_SIGACTION_HANDLE_SIGNAL_10}: If the bit @p{SA_RESTART} is
 *   0, @p handle_signal() shall increment @p interruptions of the calling
 *   thread, and leave it as it is if the bit is 1.
 *   @traced_from{HLRQ_LIBC_SIGACTION_HANDLE_SIGNAL_08}
 * - @llrid{LLRQ_LIBC_SIGACTION_HANDLE_SIGNAL_11}: @p handle_signal() shall
 *   increment @p handled of the calling thread.
 *   @traced_from{HLRQ_LIBC_SIGACTION_HANDLE_SIGNAL_09}
 *
 * @design
 * 1. Set @p self to the address of
 *    @p{posix_config_threads[kshd.current_thread_id]}.
 *    @llrref{LLRQ_LIBC_SIGACTION_HANDLE_SIGNAL_04}
 * 2. Set @p signo to @p{info->si_signo}.
 *    @llrref{LLRQ_LIBC_SIGACTION_HANDLE_SIGNAL_01},
 *    @llrref{LLRQ_LIBC_SIGACTION_HANDLE_SIGNAL_03}
 * 3. Set @p action to @p{actions[signo]}.
 *    @llrref{LLRQ_LIBC_SIGACTION_HANDLE_SIGNAL_01},
 *    @llrref{LLRQ_LIBC_SIGACTION_HANDLE_SIGNAL_03}
 * 4. Set @p flags to @p{(unsigned int) action.sa_flags}.
 *    @llrref{LLRQ_LIBC_SIGACTION_HANDLE_SIGNAL_01},
 *    @llrref{LLRQ_LIBC_SIGACTION_HANDLE_SIGNAL_04},
 *    @llrref{LLRQ_LIBC_SIGACTION_HANDLE_SIGNAL_07},
 *    @llrref{LLRQ_LIBC_SIGACTION_HANDLE_SIGNAL_10}
 * 5. Set @p before to @p{self->blocked}.
 *    @llrref{LLRQ_LIBC_SIGACTION_HANDLE_SIGNAL_02},
 *    @llrref{LLRQ_LIBC_SIGACTION_HANDLE_SIGNAL_06}
 * 6. Set @p given to @p{*info}. @llrref{LLRQ_LIBC_SIGACTION_HANDLE_SIGNAL_01}
 * 7. Set @p{interrupted.uc_sigmask} to @p before, and the other members of
 *    @p interrupted to zero. @llrref{LLRQ_LIBC_SIGACTION_HANDLE_SIGNAL_02}
 * 8. Set @p{interrupted.uc_mcontext.__pc} to @p{context->pc}.
 *    @llrref{LLRQ_LIBC_SIGACTION_HANDLE_SIGNAL_02}
 * 9. Set @p{interrupted.uc_mcontext.__sp} to @p{context->sp}.
 *    @llrref{LLRQ_LIBC_SIGACTION_HANDLE_SIGNAL_02}
 * 10. Set @p{interrupted.uc_mcontext.__flags} to @p{context->flags}.
 *     @llrref{LLRQ_LIBC_SIGACTION_HANDLE_SIGNAL_02}
 * 11. Set @p i to @p{0U}; then while @p i is less than
 *     @p{JET_SIGNAL_REGISTERS}, repeat (after each pass: increment @p i):
 *     @llrref{LLRQ_LIBC_SIGACTION_HANDLE_SIGNAL_02}
 *     1. Set @p{interrupted.uc_mcontext.__registers[i]} to
 *        @p{context->registers[i]}.
 * 12. Set @p{self->blocked} to
 *     @p{before | (action.sa_mask & SIGNALS_BLOCKABLE)}.
 *     @llrref{LLRQ_LIBC_SIGACTION_HANDLE_SIGNAL_04}
 * 13. If @p{flags & (unsigned int) SA_NODEFER} is equal to @p{0U}:
 *     @llrref{LLRQ_LIBC_SIGACTION_HANDLE_SIGNAL_04},
 *     @llrref{LLRQ_LIBC_SIGACTION_HANDLE_SIGNAL_05}
 *     1. Add the bit @p{SIGNAL_SET(signo)} to @p{self->blocked}.
 *        @llrref{LLRQ_LIBC_SIGACTION_HANDLE_SIGNAL_04}
 * 14. If @p{flags & (unsigned int) SA_RESETHAND} is not equal to @p{0U} and
 *     @p signo is not equal to @p{SIGILL}:
 *     @llrref{LLRQ_LIBC_SIGACTION_HANDLE_SIGNAL_07}
 *     1. Call @p set_action() with the arguments @p signo and the address of
 *        @p{default_action}.
 * 15. Increment @p{self->handled}.
 *     @llrref{LLRQ_LIBC_SIGACTION_HANDLE_SIGNAL_11}
 * 16. If @p{flags & (unsigned int) SA_RESTART} is equal to @p{0U}:
 *     @llrref{LLRQ_LIBC_SIGACTION_HANDLE_SIGNAL_10}
 *     1. Increment @p{self->interruptions}.
 * 17. Call @p{__libc_signal_leave()}.
 *     @llrref{LLRQ_LIBC_SIGACTION_HANDLE_SIGNAL_09}
 * 18. Call @p fesetenv() with the argument @p{FE_DFL_ENV}, and discard the
 *     result. @llrref{LLRQ_LIBC_SIGACTION_HANDLE_SIGNAL_08}
 * 19. Call @p{__libc_signals_on()}.
 *     @llrref{LLRQ_LIBC_SIGACTION_HANDLE_SIGNAL_09}
 * 20. If @p{flags & (unsigned int) SA_SIGINFO} is not equal to @p{0U}:
 *     @llrref{LLRQ_LIBC_SIGACTION_HANDLE_SIGNAL_01}
 *     1. Call the function @p{action.sa_sigaction} with the arguments @p signo,
 *        the address of @p given and the address of @p interrupted.
 * 21. Otherwise: @llrref{LLRQ_LIBC_SIGACTION_HANDLE_SIGNAL_03}
 *     1. Call the function @p{action.sa_handler} with the argument @p signo.
 * 22. Set @p{kshd.tshd[kshd.current_thread_id].signals_on} to @p{0U}.
 *     @llrref{LLRQ_LIBC_SIGACTION_HANDLE_SIGNAL_09}
 * 23. Call @p msection_enter() with the address of @p{__libc_thread_section}.
 *     @llrref{LLRQ_LIBC_SIGACTION_HANDLE_SIGNAL_06}
 * 24. Set @p{self->blocked} to @p before.
 *     @llrref{LLRQ_LIBC_SIGACTION_HANDLE_SIGNAL_06}
 *
 * @calls
 * - set_action()
 * - `__libc_signal_leave()`
 * - fesetenv()
 * - `__libc_signals_on()`
 * - `action.sa_sigaction()` (indirect)
 * - `action.sa_handler()` (indirect)
 * - msection_enter()
 */
static void handle_signal(const siginfo_t *info,
                          const jet_signal_context_t *context)
{
    static const struct sigaction default_action;
    __libc_thread_t *self = &posix_config_threads[kshd.current_thread_id];
    const int signo = info->si_signo;
    const struct sigaction action = actions[signo];
    const unsigned int flags = (unsigned int) action.sa_flags;
    const sigset_t before = self->blocked;
    siginfo_t given = *info;
    ucontext_t interrupted = { .uc_sigmask = before };

    interrupted.uc_mcontext.__pc = context->pc;
    interrupted.uc_mcontext.__sp = context->sp;
    interrupted.uc_mcontext.__flags = context->flags;
    for (uint32_t i = 0U; i < JET_SIGNAL_REGISTERS; i++) {
        interrupted.uc_mcontext.__registers[i] = context->registers[i];
    }

    self->blocked = before | (action.sa_mask & SIGNALS_BLOCKABLE);
    if ((flags & (unsigned int) SA_NODEFER) == 0U) {
        self->blocked |= SIGNAL_SET(signo);
    }
    if (((flags & (unsigned int) SA_RESETHAND) != 0U) && (signo != SIGILL)) {
        set_action(signo, &default_action);
    }
    self->handled++;
    if ((flags & (unsigned int) SA_RESTART) == 0U) {
        self->interruptions++;
    }
    // Another thread may get the signals that this one blocks now.
    __libc_signal_leave();

    // The function begins as a thread does, whatever has been interrupted.
    (void) fesetenv(FE_DFL_ENV);
    __libc_signals_on();
    if ((flags & (unsigned int) SA_SIGINFO) != 0U) {
        action.sa_sigaction(signo, &given, &interrupted);
    } else {
        action.sa_handler(signo);
    }
    kshd.tshd[kshd.current_thread_id].signals_on = 0U;

    msection_enter(&__libc_thread_section);
    self->blocked = before;
}

/**
 * @funcname __libc_signal_dispatch
 *
 * @description
 * Handles the signals of the calling thread, which the kernel has interrupted:
 * its own one first, then the pending ones that it doesn't block, one after the
 * other. @p{__libc_signal_entry()} calls it. When it returns, the thread goes
 * on where it was.
 *
 * If the thread has made a mistake and blocks the signal for it, it can't go
 * on: the instruction would fail again. The standard leaves it open what
 * happens then. Here, the partition ends as with the default action.
 *
 * @params
 * @table
 * @row{context, const jet_signal_context_t *, [in] What the kernel has stored:
 *   the registers of the thread, and the reason.}
 * @endtable
 *
 * @globals
 * @table
 * @row{kshd, jet_kernel_shared_t, The data that the kernel shares with the
 *   partition}
 * @row{posix_config_threads, __libc_thread_t[], What libc keeps for each
 *   thread}
 * @row{__libc_signals_caught, sigset_t, The signals that functions of the
 *   application handle}
 * @row{__libc_thread_section, msection_t, The critical section of the threads
 *   and of what they wait for}
 * @row{errno, int, The error number of the thread}
 * @endtable
 *
 * @locals
 * @table
 * @row{error, const int, The error number of the interrupted code}
 * @row{id, const uint32_t, The ID of the calling thread}
 * @row{info, siginfo_t, A signal}
 * @row{is_found, bool, Whether there is one}
 * @row{self, const __libc_thread_t *, What libc keeps for the calling thread}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_SIGACTION___LIBC_SIGNAL_DISPATCH_01}: If the kernel has
 *   interrupted the thread for a mistake whose signal the thread does not
 *   block, or the thread has called @p{abort()}, @p{__libc_signal_dispatch()}
 *   shall let the function of the signal handle it.
 *   @traced_from{SRQ_LIBC_SIGNAL_034, SRQ_LIBC_SIGNAL_037}
 *   @traces_to{LLRQ_LIBC_SIGACTION___LIBC_SIGNAL_DISPATCH_01,
 *     LLRQ_LIBC_SIGACTION___LIBC_SIGNAL_DISPATCH_02}
 * - @hlrid{HLRQ_LIBC_SIGACTION___LIBC_SIGNAL_DISPATCH_02}: If the thread blocks
 *   the signal for its mistake, @p{__libc_signal_dispatch()} shall end the
 *   partition as with the default action of the signal.
 *   @traced_from{SRQ_LIBC_SIGNAL_035}
 *   @traces_to{LLRQ_LIBC_SIGACTION___LIBC_SIGNAL_DISPATCH_03}
 * - @hlrid{HLRQ_LIBC_SIGACTION___LIBC_SIGNAL_DISPATCH_03}:
 *   @p{__libc_signal_dispatch()} shall let the functions of all pending signals
 *   that the thread does not block handle them in the calling thread, the one
 *   with the lowest number first, and of several with the same number the one
 *   that was sent first.
 *   @traced_from{SRQ_LIBC_SIGNAL_014, SRQ_LIBC_SIGNAL_024}
 *   @traces_to{LLRQ_LIBC_SIGACTION___LIBC_SIGNAL_DISPATCH_04}
 * - @hlrid{HLRQ_LIBC_SIGACTION___LIBC_SIGNAL_DISPATCH_04}: When
 *   @p{__libc_signal_dispatch()} returns, @p{errno} of the thread shall be the
 *   same as before.
 *   @traced_from{SRQ_LIBC_SIGNAL_036}
 *   @traces_to{LLRQ_LIBC_SIGACTION___LIBC_SIGNAL_DISPATCH_05}
 * - @hlrid{HLRQ_LIBC_SIGACTION___LIBC_SIGNAL_DISPATCH_05}: If the thread blocks
 *   a signal while it handles another one, @p{__libc_signal_dispatch()} shall
 *   let another thread that does not block it have it.
 *   @traced_from{SRQ_LIBC_SIGNAL_028}
 *   @traces_to{LLRQ_LIBC_SIGACTION___LIBC_SIGNAL_DISPATCH_06}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_SIGACTION___LIBC_SIGNAL_DISPATCH_01}:
 *   @p{__libc_signal_dispatch()} shall enter the critical section
 *   @p{__libc_thread_section}, set @p signal_request of the calling thread to
 *   0, and call @p take_own_signal() once with @p context.
 *   @traced_from{HLRQ_LIBC_SIGACTION___LIBC_SIGNAL_DISPATCH_01}
 * - @llrid{LLRQ_LIBC_SIGACTION___LIBC_SIGNAL_DISPATCH_02}: If
 *   @p take_own_signal() returns true, and @p cause of @p context is
 *   @p{JET_SIGNAL_CAUSE_REQUEST} or the thread does not block the signal,
 *   @p{__libc_signal_dispatch()} shall call @p handle_signal() once with the
 *   signal and @p context.
 *   @traced_from{HLRQ_LIBC_SIGACTION___LIBC_SIGNAL_DISPATCH_01}
 * - @llrid{LLRQ_LIBC_SIGACTION___LIBC_SIGNAL_DISPATCH_03}: If @p cause of
 *   @p context is not @p{JET_SIGNAL_CAUSE_REQUEST} and the thread blocks the
 *   signal, @p{__libc_signal_dispatch()} shall leave the section and call
 *   @p{__libc_signal_end()} once with its number.
 *   @traced_from{HLRQ_LIBC_SIGACTION___LIBC_SIGNAL_DISPATCH_02}
 * - @llrid{LLRQ_LIBC_SIGACTION___LIBC_SIGNAL_DISPATCH_04}: After that,
 *   @p{__libc_signal_dispatch()} shall call @p handle_signal() for each signal
 *   that @p{__libc_signal_take()} gives for the signals in
 *   @p{__libc_signals_caught} that the thread does not block, each time setting
 *   @p signal_request to 0 before it takes the next one.
 *   @traced_from{HLRQ_LIBC_SIGACTION___LIBC_SIGNAL_DISPATCH_03}
 * - @llrid{LLRQ_LIBC_SIGACTION___LIBC_SIGNAL_DISPATCH_05}:
 *   @p{__libc_signal_dispatch()} shall set @p{errno} to the number that it had
 *   at the start.
 *   @traced_from{HLRQ_LIBC_SIGACTION___LIBC_SIGNAL_DISPATCH_04}
 * - @llrid{LLRQ_LIBC_SIGACTION___LIBC_SIGNAL_DISPATCH_06}: When no signal is
 *   left, @p{__libc_signal_dispatch()} shall leave the section with
 *   @p{__libc_signal_leave()}.
 *   @traced_from{HLRQ_LIBC_SIGACTION___LIBC_SIGNAL_DISPATCH_05}
 *
 * @design
 * 1. Set @p id to @p{kshd.current_thread_id}.
 *    @llrref{LLRQ_LIBC_SIGACTION___LIBC_SIGNAL_DISPATCH_01}
 * 2. Set @p self to the address of @p{posix_config_threads[id]}.
 *    @llrref{LLRQ_LIBC_SIGACTION___LIBC_SIGNAL_DISPATCH_02},
 *    @llrref{LLRQ_LIBC_SIGACTION___LIBC_SIGNAL_DISPATCH_03},
 *    @llrref{LLRQ_LIBC_SIGACTION___LIBC_SIGNAL_DISPATCH_04}
 * 3. Set @p error to @p{errno}.
 *    @llrref{LLRQ_LIBC_SIGACTION___LIBC_SIGNAL_DISPATCH_05}
 * 4. Call @p msection_enter() with the address of @p{__libc_thread_section}.
 *    @llrref{LLRQ_LIBC_SIGACTION___LIBC_SIGNAL_DISPATCH_01}
 * 5. Set @p{kshd.tshd[id].signal_request} to @p{0U}.
 *    @llrref{LLRQ_LIBC_SIGACTION___LIBC_SIGNAL_DISPATCH_01}
 * 6. Call @p take_own_signal() with the arguments @p context and the address of
 *    @p info, and store the result in @p is_found.
 *    @llrref{LLRQ_LIBC_SIGACTION___LIBC_SIGNAL_DISPATCH_01}
 * 7. If @p{context->cause} is not equal to
 *    @p{(uint64_t) JET_SIGNAL_CAUSE_REQUEST} and
 *    @p{SIGNAL_SET(info.si_signo) & self->blocked} is not equal to @p{0U}:
 *    @llrref{LLRQ_LIBC_SIGACTION___LIBC_SIGNAL_DISPATCH_02},
 *    @llrref{LLRQ_LIBC_SIGACTION___LIBC_SIGNAL_DISPATCH_03}
 *    1. Call @p msection_leave() with the address of @p{__libc_thread_section}.
 *       @llrref{LLRQ_LIBC_SIGACTION___LIBC_SIGNAL_DISPATCH_03}
 *    2. Call @p{__libc_signal_end()} with the argument @p{info.si_signo}.
 *       @llrref{LLRQ_LIBC_SIGACTION___LIBC_SIGNAL_DISPATCH_03}
 * 8. If @p is_found is false:
 *    @llrref{LLRQ_LIBC_SIGACTION___LIBC_SIGNAL_DISPATCH_02},
 *    @llrref{LLRQ_LIBC_SIGACTION___LIBC_SIGNAL_DISPATCH_04}
 *    1. Set @p is_found to @p{__libc_signal_take(__libc_signals_caught &
 *       ~self->blocked, &info)}.
 *       @llrref{LLRQ_LIBC_SIGACTION___LIBC_SIGNAL_DISPATCH_04}
 * 9. While @p is_found is true:
 *    @llrref{LLRQ_LIBC_SIGACTION___LIBC_SIGNAL_DISPATCH_02},
 *    @llrref{LLRQ_LIBC_SIGACTION___LIBC_SIGNAL_DISPATCH_04}
 *    1. Call @p handle_signal() with the arguments the address of @p info and
 *       @p context.
 *    2. Set @p{kshd.tshd[id].signal_request} to @p{0U}.
 *       @llrref{LLRQ_LIBC_SIGACTION___LIBC_SIGNAL_DISPATCH_04}
 *    3. Set @p is_found to @p{__libc_signal_take(__libc_signals_caught &
 *       ~self->blocked, &info)}.
 *       @llrref{LLRQ_LIBC_SIGACTION___LIBC_SIGNAL_DISPATCH_04}
 * 10. Call @p{__libc_signal_leave()}.
 *     @llrref{LLRQ_LIBC_SIGACTION___LIBC_SIGNAL_DISPATCH_06}
 * 11. Set @p{errno} to @p error.
 *     @llrref{LLRQ_LIBC_SIGACTION___LIBC_SIGNAL_DISPATCH_05}
 *
 * @calls
 * - msection_enter()
 * - take_own_signal()
 * - msection_leave()
 * - `__libc_signal_end()`
 * - `__libc_signal_take()`
 * - handle_signal()
 * - `__libc_signal_leave()`
 */
void __libc_signal_dispatch(const jet_signal_context_t *context)
{
    const uint32_t id = kshd.current_thread_id;
    const __libc_thread_t *self = &posix_config_threads[id];
    // The thread may just be about to read it.
    const int error = errno;
    siginfo_t info;
    bool is_found;

    msection_enter(&__libc_thread_section);
    kshd.tshd[id].signal_request = 0U;
    is_found = take_own_signal(context, &info);
    if ((context->cause != (uint64_t) JET_SIGNAL_CAUSE_REQUEST) &&
        ((SIGNAL_SET(info.si_signo) & self->blocked) != 0U)) {
        // The thread would only make the same mistake again.
        msection_leave(&__libc_thread_section);
        __libc_signal_end(info.si_signo);
    }
    if (!is_found) {
        is_found = __libc_signal_take(__libc_signals_caught & ~self->blocked,
                                      &info);
    }
    while (is_found) {
        handle_signal(&info, context);
        kshd.tshd[id].signal_request = 0U;
        is_found = __libc_signal_take(__libc_signals_caught & ~self->blocked,
                                      &info);
    }
    __libc_signal_leave();
    errno = error;
}
