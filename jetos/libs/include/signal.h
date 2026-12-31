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
	The <signal.h> header of libc: the signals of POSIX
	(jetos/libs/libc/docs, chapter "Signals"). They need a POSIX partition,
	as the threads of <pthread.h>.

	MISRA C:2025 Rule 5.10 and Rule 20.15 deviation (this header): this is
	the <signal.h> header of JetOS's own C library, so it declares and
	defines the standard names. Its include guard is a name reserved for the
	implementation, so that an application may use every other name.

	MISRA C:2025 Rule 19.2 deviation (this header): the value of a signal is
	a union in the standard.

	MISRA C:2025 Rule 21.10 deviation (this header): the standard requires
	it to define the struct timespec of <time.h>.
*/
#ifndef _LIBJET_SIGNAL_H
#define _LIBJET_SIGNAL_H

#include <sys/types.h>
#include <time.h>

/**
 * @typename sig_atomic_t
 *
 * @description
 * An integer that is read and written as a whole, also if a signal comes.
 */
typedef int sig_atomic_t;

/**
 * @typename sigset_t
 *
 * @description
 * A set of signals: the bit with the number of a signal is 1 if it is in the
 * set.
 */
typedef unsigned long long sigset_t;

/**
 * @typename union sigval
 *
 * @description
 * The value that a signal carries: an integer or a pointer.
 */
union sigval {
    int sival_int; /**< The value as an integer. */
    void *sival_ptr; /**< The value as a pointer. */
};

/**
 * @typename siginfo_t
 *
 * @description
 * What is known about a signal that has come.
 */
typedef struct {
    int si_signo; /**< The number of the signal. */
    int si_code; /**< Where it comes from, such as SI_QUEUE. */
    pid_t si_pid; /**< The ID of the process that has sent it. */
    uid_t si_uid; /**< The user of this process: always 0. */
    void *si_addr; /**< The address of a fault. */
    int si_status; /**< The exit status of a child process. */
    union sigval si_value; /**< The value that it carries. */
} siginfo_t;

/**
 * @name Signals
 * The numbers of the signals of POSIX. The macro of a signal says what the
 * standard has it for; a partition only gets those that it sends to itself with
 * sigqueue().
 * @{
 */

/**
 * @macroname SIGHUP
 *
 * @description
 * A terminal hangs up. By default, the partition ends.
 */
#define SIGHUP 1

/**
 * @macroname SIGINT
 *
 * @description
 * A terminal interrupts the process. By default, the partition ends.
 */
#define SIGINT 2

/**
 * @macroname SIGQUIT
 *
 * @description
 * A terminal ends the process. By default, the partition ends.
 */
#define SIGQUIT 3

/**
 * @macroname SIGILL
 *
 * @description
 * An illegal instruction. By default, the partition ends.
 */
#define SIGILL 4

/**
 * @macroname SIGABRT
 *
 * @description
 * The process aborts. By default, the partition ends.
 */
#define SIGABRT 6

/**
 * @macroname SIGBUS
 *
 * @description
 * An access to a part of a memory object that isn't there. By default, the
 * partition ends.
 */
#define SIGBUS 7

/**
 * @macroname SIGFPE
 *
 * @description
 * A wrong arithmetic operation. By default, the partition ends.
 */
#define SIGFPE 8

/**
 * @macroname SIGKILL
 *
 * @description
 * Ends the process. It can't be blocked. By default, the partition ends.
 */
#define SIGKILL 9

/**
 * @macroname SIGUSR1
 *
 * @description
 * The first signal for the application. By default, the partition ends.
 */
#define SIGUSR1 10

/**
 * @macroname SIGSEGV
 *
 * @description
 * An access to memory that the process doesn't have. By default, the partition
 * ends.
 */
#define SIGSEGV 11

/**
 * @macroname SIGUSR2
 *
 * @description
 * The second signal for the application. By default, the partition ends.
 */
#define SIGUSR2 12

/**
 * @macroname SIGPIPE
 *
 * @description
 * An output that nobody reads. By default, the partition ends.
 */
#define SIGPIPE 13

/**
 * @macroname SIGALRM
 *
 * @description
 * The alarm clock. By default, the partition ends.
 */
#define SIGALRM 14

/**
 * @macroname SIGTERM
 *
 * @description
 * Asks the process to end. By default, the partition ends.
 */
#define SIGTERM 15

/**
 * @macroname SIGCHLD
 *
 * @description
 * A child process has ended or stopped. By default, nothing happens.
 */
#define SIGCHLD 17

/**
 * @macroname SIGCONT
 *
 * @description
 * A stopped process goes on. By default, nothing happens.
 */
#define SIGCONT 18

/**
 * @macroname SIGSTOP
 *
 * @description
 * Stops the process. It can't be blocked. By default, the partition stops.
 */
#define SIGSTOP 19

/**
 * @macroname SIGTSTP
 *
 * @description
 * A terminal stops the process. By default, the partition stops.
 */
#define SIGTSTP 20

/**
 * @macroname SIGTTIN
 *
 * @description
 * A process in the background reads from the terminal. By default, the
 * partition stops.
 */
#define SIGTTIN 21

/**
 * @macroname SIGTTOU
 *
 * @description
 * A process in the background writes to the terminal. By default, the partition
 * stops.
 */
#define SIGTTOU 22

/**
 * @macroname SIGURG
 *
 * @description
 * A socket has urgent data. By default, nothing happens.
 */
#define SIGURG 23

/**
 * @macroname SIGWINCH
 *
 * @description
 * The size of a terminal has changed. By default, nothing happens.
 */
#define SIGWINCH 28

/** @} */

/**
 * @name Realtime signals
 * The signals for the application, whose numbers follow each other. By default,
 * the partition ends.
 * @{
 */

/**
 * @macroname SIGRTMIN
 *
 * @description
 * The first realtime signal, which comes before the others.
 */
#define SIGRTMIN 32

/**
 * @macroname SIGRTMAX
 *
 * @description
 * The last realtime signal.
 */
#define SIGRTMAX 63

/** @} */

/**
 * @name Operations of pthread_sigmask()
 * What pthread_sigmask() does with its set and the signals that the thread
 * blocks.
 * @{
 */

/**
 * @macroname SIG_BLOCK
 *
 * @description
 * The thread blocks the signals of the set, too.
 */
#define SIG_BLOCK 0

/**
 * @macroname SIG_UNBLOCK
 *
 * @description
 * The thread no longer blocks the signals of the set.
 */
#define SIG_UNBLOCK 1

/**
 * @macroname SIG_SETMASK
 *
 * @description
 * The thread blocks the signals of the set, and no others.
 */
#define SIG_SETMASK 2

/** @} */

/**
 * @name Origins of signals
 * The values of si_code that say how a signal was sent. All but SI_QUEUE belong
 * to functions that the profile doesn't have.
 * @{
 */

/**
 * @macroname SI_USER
 *
 * @description
 * With kill().
 */
#define SI_USER 0

/**
 * @macroname SI_QUEUE
 *
 * @description
 * With sigqueue().
 */
#define SI_QUEUE (-1)

/**
 * @macroname SI_TIMER
 *
 * @description
 * By a timer.
 */
#define SI_TIMER (-2)

/**
 * @macroname SI_MESGQ
 *
 * @description
 * By a message queue that was empty.
 */
#define SI_MESGQ (-3)

/**
 * @macroname SI_ASYNCIO
 *
 * @description
 * By an asynchronous input or output.
 */
#define SI_ASYNCIO (-4)

/** @} */

/** @prototypes */
int pthread_sigmask(int how, const sigset_t *set, sigset_t *oset);
int sigaddset(sigset_t *set, int signo);
int sigdelset(sigset_t *set, int signo);
int sigemptyset(sigset_t *set);
int sigfillset(sigset_t *set);
int sigismember(const sigset_t *set, int signo);
int sigpending(sigset_t *set);
int sigqueue(pid_t pid, int signo, union sigval value);
int sigtimedwait(const sigset_t *set, siginfo_t *info,
                 const struct timespec *timeout);
int sigwait(const sigset_t *set, int *sig);
int sigwaitinfo(const sigset_t *set, siginfo_t *info);
/** @endprototypes */

#endif /* _LIBJET_SIGNAL_H */
