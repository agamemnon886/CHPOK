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
#include <time.h>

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

// Whether a number is that of a signal.
static inline bool __libc_is_signal(int signo)
{
    return (signo > 0) && (signo < NSIG_MAX) &&
           ((SIGNALS_ALL & SIGNAL_SET(signo)) != 0U);
}

/** @prototypes */
// The pending signals of the partition. In __libc_thread_section.
sigset_t __libc_signal_pending(void);

/*
	Takes a pending signal of a set: the one with the lowest number, and of
	several with this number the one that was sent first. Returns whether
	there is one. In __libc_thread_section.
*/
bool __libc_signal_take(sigset_t set, siginfo_t *info);

/*
	Sends a signal to the partition: gives it to a thread that waits for it,
	or lets it wait until a thread takes it. Returns 0, or EAGAIN if too
	many signals wait. In __libc_thread_section, which the caller then
	leaves with __libc_signal_leave().
*/
int __libc_signal_send(const siginfo_t *info);

/*
	Takes a signal of a set, or waits for one, but not longer than timeout
	(NULL: without a limit). Returns 0, ETIMEDOUT, EINVAL if the timeout
	isn't one, or EDEADLK if the thread may not wait.
*/
int __libc_signal_wait(sigset_t set, const struct timespec *timeout,
                       siginfo_t *info);

/*
	Leaves __libc_thread_section after a change of the pending signals or of
	those that a thread blocks: does what the signals that a thread doesn't
	block any more want. It doesn't return if one of them ends the
	partition.
*/
void __libc_signal_leave(void);
/** @endprototypes */

#endif /* LIBC_SIGNAL_INTERNAL_H */
