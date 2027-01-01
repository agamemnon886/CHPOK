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
 * Modified by Kirill Brazhnikov, 2026-12-31: sigaction(), sigsuspend(), and
 * what a function that handles a signal gets. struct sigevent, and which timer
 * has sent a signal.
 *
 * Modified by Kirill Brazhnikov, 2027-01-01: a message queue can send a signal,
 * too.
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
	a union in the standard, which lets the two functions of a struct
	sigaction share their place, too. So SIG_DFL and SIG_IGN are found also
	with the flag SA_SIGINFO.

	MISRA C:2025 Rule 11.1 and Rule 11.6 deviation (this header): in the
	standard, SIG_DFL and SIG_IGN have the type of a pointer to a function.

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
    /** Which timer has sent it, counted from 1, or which message queue, counted
     * on after the timers. 0: none of them. */
    unsigned int __source;
} siginfo_t;

/**
 * @typename __libc_notify_fn_t
 *
 * @description
 * A function that a thread calls when something has happened. Its argument is
 * the value of the struct sigevent.
 */
typedef void (*__libc_notify_fn_t)(union sigval value);

/**
 * @typename struct sigevent
 *
 * @description
 * How the partition learns that something has happened, such as the expiration
 * of a timer.
 */
struct sigevent {
    int sigev_notify; /**< The way: SIGEV_NONE, SIGEV_SIGNAL, SIGEV_THREAD. */
    int sigev_signo; /**< The number of the signal. */
    union sigval sigev_value; /**< A value for the signal or the function. */
    /** The function that a thread calls. */
    __libc_notify_fn_t sigev_notify_function;
    pthread_attr_t *sigev_notify_attributes; /**< Those of the thread. */
};

/**
 * @macroname __LIBC_REGISTERS
 *
 * @description
 * How many general registers an mcontext_t has room for: arm64 has 31.
 */
#define __LIBC_REGISTERS 31U

/**
 * @typename mcontext_t
 *
 * @description
 * The registers of a thread that a signal has interrupted.
 */
typedef struct {
    unsigned long long __pc; /**< The address of the next instruction. */
    unsigned long long __sp; /**< The stack pointer. */
    unsigned long long __flags; /**< The flags: RFLAGS or PSTATE. */
    /** The general registers. x86_64: rax, rbx, rcx, rdx, rsi, rdi, rbp, r8 to
     * r15, then nothing. arm64: x0 to x30. */
    unsigned long long __registers[__LIBC_REGISTERS];
} mcontext_t;

/**
 * @typename stack_t
 *
 * @description
 * A stack.
 */
typedef struct {
    void *ss_sp; /**< Its lowest address, or NULL if it isn't known. */
    size_t ss_size; /**< Its size in bytes, or 0. */
    int ss_flags; /**< No flags: 0. */
} stack_t;

/**
 * @typename ucontext_t
 *
 * @description
 * What a signal has interrupted: a function that handles the signal can read
 * it. A change has no effect.
 */
typedef struct __ucontext {
    struct __ucontext *uc_link; /**< The context after this one: NULL. */
    sigset_t uc_sigmask; /**< The signals that the thread has blocked. */
    stack_t uc_stack; /**< The stack of the thread, which isn't known. */
    mcontext_t uc_mcontext; /**< The registers of the thread. */
} ucontext_t;

/**
 * @typename struct sigaction
 *
 * @description
 * What the partition does when a signal comes.
 */
struct sigaction {
    union {
        void (*sa_handler)(int signo);
        void (*sa_sigaction)(int signo, siginfo_t *info, void *context);
    };
    /**<
     * The function that handles the signal: sa_sigaction with SA_SIGINFO, else
     * sa_handler, which can also be SIG_DFL or SIG_IGN.
     */
    sigset_t sa_mask; /**< The signals that the thread blocks meanwhile, too. */
    int sa_flags; /**< The flags: SA_RESTART, SA_SIGINFO, ... */
};

/**
 * @name Signals
 * The numbers of the signals of POSIX. The macro of a signal says what the
 * standard has it for. A partition gets those that it sends to itself with
 * sigqueue(), SIGABRT from abort(), and those of its own mistakes if a function
 * handles them: SIGBUS, SIGFPE, SIGILL and SIGSEGV.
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
 * The values of si_code that say how a signal was sent.
 * @{
 */

/**
 * @macroname SI_USER
 *
 * @description
 * With abort(), or with kill(), which the profile doesn't have.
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
 * By a message queue that was empty (mq_notify()).
 */
#define SI_MESGQ (-3)

/**
 * @macroname SI_ASYNCIO
 *
 * @description
 * By an asynchronous input or output, which the profile doesn't have.
 */
#define SI_ASYNCIO (-4)

/**
 * @macroname SI_ALARM
 *
 * @description
 * By alarm(). The standard has no name for this.
 */
#define SI_ALARM (-5)

/** @} */

/**
 * @name Ways of a notification
 * The values of sigev_notify.
 * @{
 */

/**
 * @macroname SIGEV_NONE
 *
 * @description
 * Nothing says it.
 */
#define SIGEV_NONE 0

/**
 * @macroname SIGEV_SIGNAL
 *
 * @description
 * A signal is sent.
 */
#define SIGEV_SIGNAL 1

/**
 * @macroname SIGEV_THREAD
 *
 * @description
 * A thread calls a function.
 */
#define SIGEV_THREAD 2

/** @} */

/**
 * @name Reasons of SIGILL
 * The values of si_code for an instruction that isn't valid.
 * @{
 */

/**
 * @macroname ILL_ILLOPC
 *
 * @description
 * The operation doesn't exist, or isn't allowed.
 */
#define ILL_ILLOPC 1

/**
 * @macroname ILL_ILLOPN
 *
 * @description
 * An operand isn't valid.
 */
#define ILL_ILLOPN 2

/**
 * @macroname ILL_ILLADR
 *
 * @description
 * The addressing mode isn't valid.
 */
#define ILL_ILLADR 3

/**
 * @macroname ILL_ILLTRP
 *
 * @description
 * A trap that isn't valid.
 */
#define ILL_ILLTRP 4

/**
 * @macroname ILL_PRVOPC
 *
 * @description
 * A privileged operation.
 */
#define ILL_PRVOPC 5

/**
 * @macroname ILL_PRVREG
 *
 * @description
 * A privileged register.
 */
#define ILL_PRVREG 6

/**
 * @macroname ILL_COPROC
 *
 * @description
 * An error of a coprocessor.
 */
#define ILL_COPROC 7

/**
 * @macroname ILL_BADSTK
 *
 * @description
 * An error of the internal stack.
 */
#define ILL_BADSTK 8

/** @} */

/**
 * @name Reasons of SIGFPE
 * The values of si_code for an arithmetic error.
 * @{
 */

/**
 * @macroname FPE_INTDIV
 *
 * @description
 * An integer is divided by zero, or the quotient has no room.
 */
#define FPE_INTDIV 1

/**
 * @macroname FPE_INTOVF
 *
 * @description
 * An integer overflow.
 */
#define FPE_INTOVF 2

/**
 * @macroname FPE_FLTDIV
 *
 * @description
 * A floating-point number is divided by zero.
 */
#define FPE_FLTDIV 3

/**
 * @macroname FPE_FLTOVF
 *
 * @description
 * A floating-point overflow.
 */
#define FPE_FLTOVF 4

/**
 * @macroname FPE_FLTUND
 *
 * @description
 * A floating-point underflow.
 */
#define FPE_FLTUND 5

/**
 * @macroname FPE_FLTRES
 *
 * @description
 * A floating-point result that isn't exact.
 */
#define FPE_FLTRES 6

/**
 * @macroname FPE_FLTINV
 *
 * @description
 * A floating-point operation that isn't valid.
 */
#define FPE_FLTINV 7

/**
 * @macroname FPE_FLTSUB
 *
 * @description
 * A subscript that is out of range.
 */
#define FPE_FLTSUB 8

/** @} */

/**
 * @name Reasons of SIGSEGV
 * The values of si_code for a wrong access to memory.
 * @{
 */

/**
 * @macroname SEGV_MAPERR
 *
 * @description
 * There is no memory at the address.
 */
#define SEGV_MAPERR 1

/**
 * @macroname SEGV_ACCERR
 *
 * @description
 * The memory doesn't allow the access.
 */
#define SEGV_ACCERR 2

/** @} */

/**
 * @name Reasons of SIGBUS
 * The values of si_code for an access that isn't possible.
 * @{
 */

/**
 * @macroname BUS_ADRALN
 *
 * @description
 * The address has a wrong alignment.
 */
#define BUS_ADRALN 1

/**
 * @macroname BUS_ADRERR
 *
 * @description
 * There is no hardware at the address.
 */
#define BUS_ADRERR 2

/**
 * @macroname BUS_OBJERR
 *
 * @description
 * The hardware has failed.
 */
#define BUS_OBJERR 3

/** @} */

/**
 * @name Actions without a function
 * The values of sa_handler that aren't a function.
 * @{
 */

/**
 * @macroname SIG_DFL
 *
 * @description
 * The default action of the signal.
 */
#define SIG_DFL ((void (*)(int)) 0)

/**
 * @macroname SIG_IGN
 *
 * @description
 * The signal is ignored.
 */
#define SIG_IGN ((void (*)(int)) 1)

/** @} */

/**
 * @name Flags of an action
 * What sa_flags of a struct sigaction can contain.
 * @{
 */

/**
 * @macroname SA_NOCLDSTOP
 *
 * @description
 * For SIGCHLD. It has no effect: a partition has no child processes.
 */
#define SA_NOCLDSTOP 0x1

/**
 * @macroname SA_SIGINFO
 *
 * @description
 * The function gets three arguments: sa_sigaction.
 */
#define SA_SIGINFO 0x2

/**
 * @macroname SA_RESTART
 *
 * @description
 * A function that the signal interrupts goes on afterwards, instead of failing
 * with EINTR.
 */
#define SA_RESTART 0x4

/**
 * @macroname SA_NODEFER
 *
 * @description
 * The thread doesn't block the signal while the function handles it.
 */
#define SA_NODEFER 0x8

/**
 * @macroname SA_RESETHAND
 *
 * @description
 * The signal gets its default action when the function is called.
 */
#define SA_RESETHAND 0x10

/** @} */

/** @prototypes */
int pthread_sigmask(int how, const sigset_t *set, sigset_t *oset);
int sigaction(int sig, const struct sigaction *act, struct sigaction *oact);
int sigaddset(sigset_t *set, int signo);
int sigdelset(sigset_t *set, int signo);
int sigemptyset(sigset_t *set);
int sigfillset(sigset_t *set);
int sigismember(const sigset_t *set, int signo);
int sigpending(sigset_t *set);
int sigqueue(pid_t pid, int signo, union sigval value);
int sigsuspend(const sigset_t *sigmask);
int sigtimedwait(const sigset_t *set, siginfo_t *info,
                 const struct timespec *timeout);
int sigwait(const sigset_t *set, int *sig);
int sigwaitinfo(const sigset_t *set, siginfo_t *info);
/** @endprototypes */

#endif /* _LIBJET_SIGNAL_H */
