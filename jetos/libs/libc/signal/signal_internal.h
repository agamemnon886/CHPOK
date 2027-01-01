/*
 * Copyright (C) 2026-2027 Kirill Brazhnikov <agamemnon886@gmail.com>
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
 * Modified by Kirill Brazhnikov, 2026-12-31: what sigaction(), sigsuspend() and
 * pause() need. __libc_signal_withdraw().
 *
 * Modified by Kirill Brazhnikov, 2027-01-01: the functions of notifier.c.
 */

// What the files of the signals of libc share.

/*
	MISRA C:2025 Rule 21.5 deviation (this header): it is a part of the
	library that provides <signal.h>.
*/
#ifndef LIBC_SIGNAL_INTERNAL_H
#define LIBC_SIGNAL_INTERNAL_H

#include <limits.h>
#include <signal.h>
#include <stdbool.h>
#include <stdint.h>
#include <time.h>
#include <posix_config.h>
#include <uapi/signal_types.h>

/**
 * @macroname SIGNAL_SET
 *
 * @description
 * The set with one signal, whose bit has the number of the signal.
 *
 * @params_macro
 * @row{signo, @d{The number of a signal, less than NSIG_MAX.}}
 * @endtable
 */
#define SIGNAL_SET(signo) ((sigset_t) 1U << (unsigned int) (signo))

/**
 * @name Sets of signals
 * The signals that the library treats in the same way.
 * @{
 */

/**
 * @macroname SIGNALS_STOPPING
 *
 * @description
 * The signals that stop the partition by default.
 */
#define SIGNALS_STOPPING \
    (SIGNAL_SET(SIGSTOP) | SIGNAL_SET(SIGTSTP) | SIGNAL_SET(SIGTTIN) | \
     SIGNAL_SET(SIGTTOU))

/**
 * @macroname SIGNALS_IGNORED
 *
 * @description
 * The signals that have no effect by default. SIGCONT is one of them, as a
 * partition that has stopped can't get it.
 */
#define SIGNALS_IGNORED \
    (SIGNAL_SET(SIGCHLD) | SIGNAL_SET(SIGCONT) | SIGNAL_SET(SIGURG) | \
     SIGNAL_SET(SIGWINCH))

/**
 * @macroname SIGNALS_ENDING
 *
 * @description
 * The signals that end the partition by default: the realtime signals, whose
 * numbers follow each other, and these ones.
 */
#define SIGNALS_ENDING \
    (SIGNAL_SET(SIGABRT) | SIGNAL_SET(SIGALRM) | SIGNAL_SET(SIGBUS) | \
     SIGNAL_SET(SIGFPE) | SIGNAL_SET(SIGHUP) | SIGNAL_SET(SIGILL) | \
     SIGNAL_SET(SIGINT) | SIGNAL_SET(SIGKILL) | SIGNAL_SET(SIGPIPE) | \
     SIGNAL_SET(SIGQUIT) | SIGNAL_SET(SIGSEGV) | SIGNAL_SET(SIGTERM) | \
     SIGNAL_SET(SIGUSR1) | SIGNAL_SET(SIGUSR2) | SIGNAL_SET(SIGRTMAX) | \
     (SIGNAL_SET(SIGRTMAX) - SIGNAL_SET(SIGRTMIN)))

/**
 * @macroname SIGNALS_ALL
 *
 * @description
 * All signals.
 */
#define SIGNALS_ALL (SIGNALS_ENDING | SIGNALS_STOPPING | SIGNALS_IGNORED)

/**
 * @macroname SIGNALS_BLOCKABLE
 *
 * @description
 * The signals that a thread can block, and for which it can wait: all but
 * SIGKILL and SIGSTOP.
 */
#define SIGNALS_BLOCKABLE \
    (SIGNALS_ALL & ~(SIGNAL_SET(SIGKILL) | SIGNAL_SET(SIGSTOP)))

/** @} */

/**
 * @typename __libc_fault_t
 *
 * @description
 * The signal for a mistake of a thread that the processor has found.
 */
typedef struct {
    int signo; /**< The number of the signal. */
    int code; /**< Its si_code. */
} __libc_fault_t;

// Whether a number is that of a signal.
static inline bool __libc_is_signal(int signo)
{
    return (signo > 0) && (signo < NSIG_MAX) &&
           ((SIGNALS_ALL & SIGNAL_SET(signo)) != 0U);
}

/** @prototypes */
/*
	The signals that functions of the application handle, and those that
	have no effect. In __libc_thread_section.
*/
extern sigset_t __libc_signals_caught;
extern sigset_t __libc_signals_ignored;

// The pending signals of the partition. In __libc_thread_section.
sigset_t __libc_signal_pending(void);

/*
	Takes a pending signal of a set: the one with the lowest number, and of
	several with this number the one that was sent first. Returns whether
	there is one. In __libc_thread_section.
*/
bool __libc_signal_take(sigset_t set, siginfo_t *info);

// Discards the pending signals of a set. In __libc_thread_section.
void __libc_signal_discard(sigset_t set);

// Removes the pending signal of a timer, if it has one: info.__source. In
// __libc_thread_section.
void __libc_signal_withdraw(unsigned int timer);

/*
	Sends a signal to the partition: gives it to a thread that waits for it,
	or lets it wait until a thread takes it. Returns 0, or EAGAIN if too
	many signals wait, but never for the only signal of a timer or of a
	message queue. In
	__libc_thread_section, which the caller then leaves with
	__libc_signal_leave().
*/
int __libc_signal_send(const siginfo_t *info);

/*
	Takes a signal of a set, or waits for one, but not longer than timeout
	(NULL: without a limit). Returns 0, ETIMEDOUT, EINVAL if the timeout
	isn't one, EDEADLK if the thread may not wait, or, only if may_fail is
	true, EINTR if a function has handled another signal meanwhile.
*/
int __libc_signal_wait(sigset_t set, const struct timespec *timeout,
                       bool may_fail, siginfo_t *info);

/*
	Waits until a function has handled a signal in the calling thread, which
	blocks the signals of mask meanwhile (NULL: the same as before). Returns
	EINTR, or EDEADLK if the thread may not wait.
*/
int __libc_signal_suspend(const sigset_t *mask);

/*
	Leaves __libc_thread_section after a change of the pending signals, of
	their actions or of the signals that a thread blocks: does what the
	signals that a thread doesn't block any more want. It doesn't return if
	one of them ends the partition.
*/
void __libc_signal_leave(void);

/*
	Ends the partition for a signal: as abort(), or by stopping it. It
	doesn't return.
*/
void __libc_signal_end(int signo);

/*
	Where the kernel enters the library in a thread that it interrupts, with
	the address of the context, a jet_signal_context_t, as the argument and
	as the stack pointer. In entry_x86_64.S and entry_arm64.S.
*/
void __libc_signal_entry(void);

// Handles the signals of an interrupted thread. __libc_signal_entry() calls it.
void __libc_signal_dispatch(const jet_signal_context_t *context);

/*
	The attributes of the thread that a struct sigevent asks for, copied to
	attr, or NULL if it doesn't ask for a thread.
*/
const pthread_attr_t *__libc_notifier_attr(const struct sigevent *event,
                                           pthread_attr_t *attr);

/*
	Whether the library can do what a struct sigevent asks for. attr: what
	__libc_notifier_attr() has returned for it.
*/
bool __libc_notifier_check(const struct sigevent *event,
                           const pthread_attr_t *attr);

/*
	Gives a notifier a thread with these attributes, or lets its thread have
	them. Returns 0, EAGAIN if no thread is left or its own has another
	stack, or EINVAL. Only one thread may do this for a notifier at a time.
*/
int __libc_notifier_provide(__libc_notifier_t *notifier,
                            const pthread_attr_t *attr);

/*
	Lets the thread of a notifier call its function count times more. In
	__libc_thread_section.
*/
void __libc_notifier_call(__libc_notifier_t *notifier, int64_t count);
/** @endprototypes */

#endif /* LIBC_SIGNAL_INTERNAL_H */
