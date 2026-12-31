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

// The checks of sigaction(), and of functions that handle signals.

/*
	MISRA C:2025 Rule 21.5 deviation (this file): it tests <signal.h>.

	MISRA C:2025 Rule 11.4 and Rule 11.6 deviation (this file): SIG_DFL and
	SIG_IGN are functions that don't exist, and the test looks at an address
	in the code.
*/

#include <errno.h>
#include <limits.h>
#include <pthread.h>
#include <semaphore.h>
#include <signal.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include "signals.h"

#define RESULT_BYTES 24

// What the function has got the last time, and what it blocked then.
static siginfo_t last_info;
static ucontext_t last_context;
static sigset_t last_blocked;
// What the function sends itself, or 0, and how often it still does it.
static int again;
static int32_t repeats;
// Whether the function lets the threads of lower priorities run.
static bool is_slow;

static void show_signal(int signo)
{
    char result[RESULT_BYTES];

    last_blocked = blocked_signals();
    (void) snprintf(result, sizeof(result), ":%d", signo);
    note_here('(', result);
    if (repeats > 0) {
        repeats--;
        (void) send(again, 0);
    }
    if (is_slow) {
        is_slow = false;
        settle();
    }
    note_here(')', result);
    // The thread that is interrupted doesn't notice it.
    errno = ERANGE;
}

static void handle_info(int signo, siginfo_t *info, void *context)
{
    // MISRA C:2025 Rule 11.5 deviation: the standard says so.
    const ucontext_t *interrupted = context;
    char result[RESULT_BYTES];

    last_info = *info;
    last_context = *interrupted;
    last_blocked = blocked_signals();
    (void) snprintf(result, sizeof(result), ":%d=%d", signo,
                    info->si_value.sival_int);
    note_here('i', result);
    errno = ERANGE;
}

// Calls no function of the library: the others run meanwhile.
static void stay_quiet(int signo)
{
    (void) signo;
    settle();
}

// Sets the action of a signal: a function with one argument.
static void set_handler(int signo, int flags, sigset_t mask)
{
    const struct sigaction action = {
        .sa_handler = show_signal,
        .sa_mask = mask,
        .sa_flags = flags
    };

    check("  sigaction()", sigaction(signo, &action, NULL), 0);
}

static void set_plain(int signo, void (*handler)(int signo))
{
    const struct sigaction action = { .sa_handler = handler };

    check("  sigaction()", sigaction(signo, &action, NULL), 0);
}

static void set_blocked(sigset_t set)
{
    (void) pthread_sigmask(SIG_SETMASK, &set, NULL);
}

static void test_sigaction(void)
{
    const struct sigaction action = {
        .sa_sigaction = handle_info,
        .sa_mask = set_of(SIGUSR2),
        .sa_flags = SA_SIGINFO | SA_RESTART
    };
    const struct sigaction ignore = { .sa_handler = SIG_IGN };
    struct sigaction old;

    errno = 0;
    check_error("SRQ_LIBC_SIGNAL_023: no signal", sigaction(0, &action, NULL),
                EINVAL);
    check_error("  NSIG_MAX", sigaction(NSIG_MAX, NULL, &old), EINVAL);
    check_error("  a negative number", sigaction(-1, NULL, &old), EINVAL);
    check_error("SRQ_LIBC_SIGNAL_023: SIGKILL can't be handled",
                sigaction(SIGKILL, &action, NULL), EINVAL);
    check_error("  nor ignored", sigaction(SIGKILL, &ignore, NULL), EINVAL);
    check_error("  SIGSTOP neither", sigaction(SIGSTOP, &ignore, NULL),
                EINVAL);
    (void) memset(&old, FILL, sizeof(old));
    check("  but its action can be read", sigaction(SIGKILL, NULL, &old), 0);
    check("  SIG_DFL", old.sa_handler == SIG_DFL, true);

    (void) memset(&old, FILL, sizeof(old));
    check("SRQ_LIBC_SIGNAL_023: sigaction()", sigaction(SIGUSR1, &action, &old),
          0);
    check("  the action before: SIG_DFL", old.sa_handler == SIG_DFL, true);
    check("SRQ_LIBC_SIGNAL_023: it only gives the action",
          sigaction(SIGUSR1, NULL, &old), 0);
    check("  the function", old.sa_sigaction == handle_info, true);
    check_set("  the set", old.sa_mask, set_of(SIGUSR2));
    check("  the flags", old.sa_flags, SA_SIGINFO | SA_RESTART);
    check("  neither: nothing happens", sigaction(SIGUSR1, NULL, NULL), 0);
    old = action;
    check("  the same object for both", sigaction(SIGUSR2, &old, &old), 0);
    check("  the action before", old.sa_handler == SIG_DFL, true);
    set_plain(SIGUSR2, SIG_DFL);
}

static void test_calls(void)
{
    const uintptr_t here = (uintptr_t) &last_info;
    const sigset_t all = blocked_signals();

    // main() blocks the signal: it is pending, until main() no longer does.
    errno = EDOM;
    check("SRQ_LIBC_SIGNAL_024: sigqueue() of a signal that is blocked",
          send(SIGUSR1, 5), 0);
    check_log("  nothing happens yet", "");
    set_blocked(all & ~set_of(SIGUSR1));
    check_log("SRQ_LIBC_SIGNAL_024: it is handled at once", "Mi:10=5");
    check("SRQ_LIBC_SIGNAL_024: si_signo", last_info.si_signo, SIGUSR1);
    check("  si_code", last_info.si_code, SI_QUEUE);
    check("  si_pid", last_info.si_pid, getpid());
    check("  si_uid", last_info.si_uid, 0);
    check_set("SRQ_LIBC_SIGNAL_025: the thread blocks sa_mask and the signal",
              last_blocked, all);
    check_set("SRQ_LIBC_SIGNAL_025: and afterwards the same as before",
              blocked_signals(), all & ~set_of(SIGUSR1));
    check_set("SRQ_LIBC_SIGNAL_024: uc_sigmask", last_context.uc_sigmask,
              all & ~set_of(SIGUSR1));
    check("  uc_link", last_context.uc_link == NULL, true);
    check("  the counter is in the code of the partition",
          (last_context.uc_mcontext.__pc > 0U) &&
          (last_context.uc_mcontext.__pc < here), true);
    check("SRQ_LIBC_SIGNAL_036: errno is as before", errno, EDOM);
    errno = 0;

    set_blocked(all & ~set_of_two(SIGUSR1, SIGUSR2));
    check("SRQ_LIBC_SIGNAL_024: before sigqueue() returns", send(SIGUSR1, 6),
          0);
    check_log("  it is handled", "Mi:10=6");
    check_set("  the function blocks sa_mask, too", last_blocked, all);
    check_set("SRQ_LIBC_SIGNAL_024: uc_sigmask is what the thread blocked",
              last_context.uc_sigmask, all & ~set_of_two(SIGUSR1, SIGUSR2));

    // One argument, SA_NODEFER and SA_RESETHAND.
    set_handler(SIGUSR1, 0, 0U);
    set_blocked(0U);
    repeats = 2;
    again = SIGUSR1;
    (void) send(SIGUSR1, 0);
    check_log("SRQ_LIBC_SIGNAL_025: the signal doesn't interrupt its function",
              "M(:10 M):10 M(:10 M):10 M(:10 M):10");
    check_set("  it blocks only the signal", last_blocked, set_of(SIGUSR1));
    set_handler(SIGUSR1, SA_NODEFER, set_of(SIGHUP));
    repeats = 1;
    (void) send(SIGUSR1, 0);
    check_log("SRQ_LIBC_SIGNAL_025: with SA_NODEFER it does",
              "M(:10 M(:10 M):10 M):10");
    check_set("  it blocks only sa_mask", last_blocked, set_of(SIGHUP));
    set_handler(SIGUSR1, 0, 0U);
    set_handler(SIGUSR2, 0, 0U);
    repeats = 1;
    again = SIGUSR2;
    (void) send(SIGUSR1, 0);
    check_log("SRQ_LIBC_SIGNAL_025: another signal interrupts the function",
              "M(:10 M(:12 M):12 M):10");
    set_handler(SIGUSR1, 0, set_of(SIGUSR2));
    repeats = 1;
    (void) send(SIGUSR1, 0);
    check_log("SRQ_LIBC_SIGNAL_025: not if it is in sa_mask",
              "M(:10 M):10 M(:12 M):12");
    set_blocked(all);
}

static bool has_default(int signo)
{
    struct sigaction old = { .sa_handler = show_signal };

    (void) sigaction(signo, NULL, &old);
    return old.sa_handler == SIG_DFL;
}

static void test_reset(void)
{
    const sigset_t all = blocked_signals();

    set_handler(SIGWINCH, SA_RESETHAND, 0U);
    set_handler(SIGILL, SA_RESETHAND, 0U);
    check("SRQ_LIBC_SIGNAL_026: SA_RESETHAND: before the signal",
          has_default(SIGWINCH), false);
    set_blocked(0U);
    (void) send(SIGWINCH, 0);
    check_log("  the function handles it once", "M(:28 M):28");
    check("SRQ_LIBC_SIGNAL_026: then the action is SIG_DFL",
          has_default(SIGWINCH), true);
    (void) send(SIGWINCH, 0);
    check_log("  which is to ignore this signal", "");
    (void) send(SIGILL, 0);
    check_log("  SIGILL", "M(:4 M):4");
    check("SRQ_LIBC_SIGNAL_026: SIGILL keeps its action", has_default(SIGILL),
          false);
    set_plain(SIGILL, SIG_DFL);
    set_blocked(all);
}

// Signals that are ignored, or that have an action when they come or later.
static void test_ignoring(void)
{
    const sigset_t all = blocked_signals();

    set_plain(SIGUSR1, SIG_IGN);
    set_blocked(0U);
    (void) send(SIGUSR1, 0);
    check_log("SRQ_LIBC_SIGNAL_017: SIG_IGN: main() goes on", "");
    set_blocked(all);

    set_handler(SIGUSR1, 0, 0U);
    set_handler(SIGURG, 0, 0U);
    (void) send(SIGUSR1, 0);
    (void) send(SIGUSR1, 0);
    (void) send(SIGURG, 0);
    (void) send(SIGUSR2, 0);
    check_set("  three signals are pending", pending_signals(),
              set_of_two(SIGUSR1, SIGURG) | set_of(SIGUSR2));
    set_plain(SIGUSR1, SIG_IGN);
    check_set("SRQ_LIBC_SIGNAL_027: SIG_IGN discards the pending ones",
              pending_signals(), set_of_two(SIGURG, SIGUSR2));
    set_plain(SIGURG, SIG_DFL);
    check_set("SRQ_LIBC_SIGNAL_027: so does SIG_DFL if it ignores them",
              pending_signals(), set_of(SIGUSR2));
    set_plain(SIGUSR2, SIG_DFL);
    check_set("SRQ_LIBC_SIGNAL_027: but not if it ends the partition",
              pending_signals(), set_of(SIGUSR2));
    set_handler(SIGUSR2, 0, 0U);
    set_blocked(all & ~set_of(SIGUSR2));
    check_log("SRQ_LIBC_SIGNAL_024: the action when it is delivered counts",
              "M(:12 M):12");
    set_blocked(all);
}

// Several signals at once.
static void test_sequence(void)
{
    const sigset_t all = blocked_signals();

    set_handler(SIGRTMIN, 0, all_signals());
    set_handler(SIGRTMIN + 1, 0, all_signals());
    (void) send(SIGRTMIN + 1, 0);
    (void) send(SIGRTMIN, 0);
    (void) send(SIGRTMIN + 1, 0);
    set_blocked(0U);
    check_log("SRQ_LIBC_SIGNAL_014: the lowest number first",
              "M(:32 M):32 M(:33 M):33 M(:33 M):33");
    set_blocked(all);
    set_handler(SIGRTMIN, 0, 0U);
    (void) send(SIGRTMIN, 0);
    (void) send(SIGRTMIN + 1, 0);
    set_blocked(0U);
    check_log("SRQ_LIBC_SIGNAL_025: without sa_mask the second one interrupts",
              "M(:33 M):33 M(:32 M):32");
    set_blocked(all);
}

/*
	Which thread handles a signal. A and B wait for a semaphore, and go on
	with that after each signal.
*/
static void test_takers(void)
{
    const struct sigaction quiet = {
        .sa_handler = stay_quiet,
        .sa_mask = set_of(SIGUSR2),
        .sa_flags = SA_RESTART
    };
    const sigset_t all = blocked_signals();
    worker_t *a = worker_of('A');
    worker_t *b = worker_of('B');

    check("  sem_init()", sem_init(&shared_semaphore, 0, 0U), 0);
    set_handler(SIGUSR2, SA_RESTART, 0U);
    set_handler(SIGUSR1, SA_RESTART, set_of(SIGUSR2));
    a->set = all & ~set_of_two(SIGUSR1, SIGUSR2);
    b->set = all & ~set_of(SIGUSR2);
    start('A', LOW, "bl");
    start('B', LOW, "bl");
    settle();
    check_log("  A and B don't block SIGUSR2", "Ab Bb");
    set_blocked(b->set);
    (void) send(SIGUSR2, 0);
    check_log("SRQ_LIBC_SIGNAL_028: the calling thread, if it can",
              "M(:12 M):12");
    set_blocked(all);
    (void) send(SIGUSR2, 0);
    check_log("  main() has a higher priority than the others", "");
    settle();
    check_log("SRQ_LIBC_SIGNAL_028: A, which main() has created before B",
              "A(:12 A):12");
    (void) pthread_setschedprio(b->id, MIDDLE);
    (void) send(SIGUSR2, 0);
    settle();
    check_log("SRQ_LIBC_SIGNAL_028: B, which has the higher priority now",
              "B(:12 B):12");
    (void) pthread_setschedprio(a->id, HIGH);
    (void) send(SIGUSR2, 0);
    check_log("SRQ_LIBC_SIGNAL_028: A, before main() goes on", "A(:12 A):12");

    // While A handles SIGUSR1, it blocks SIGUSR2.
    (void) pthread_setschedprio(a->id, MIDDLE);
    (void) pthread_setschedprio(b->id, LOW);
    is_slow = true;
    (void) send(SIGUSR1, 0);
    (void) send(SIGUSR2, 0);
    settle();
    settle();
    check_log("SRQ_LIBC_SIGNAL_028: B gets the one that A blocks meanwhile",
              "A(:10 B(:12 B):12 A):10");

    // The same with a function that calls nothing of the library.
    check("  sigaction()", sigaction(SIGUSR1, &quiet, NULL), 0);
    (void) send(SIGUSR1, 0);
    (void) send(SIGUSR2, 0);
    settle();
    settle();
    settle();
    check_log("  also if the function calls nothing", "B(:12 B):12");
    set_handler(SIGUSR1, SA_RESTART, set_of(SIGUSR2));

    // A thread that waits for the signal comes before a function.
    (void) sem_post(&shared_semaphore);
    (void) sem_post(&shared_semaphore);
    settle();
    check_log("  A and B don't wait any more", "Al Bl");
    b->set = set_of(SIGUSR2);
    start('B', LOW, "w");
    settle();
    set_blocked(all & ~set_of(SIGUSR2));
    (void) send(SIGUSR2, 0);
    set_blocked(all);
    settle();
    check_log("SRQ_LIBC_SIGNAL_012: a thread in sigwait() comes first",
              "Bw:12");

    // SIGUSR1 has to wait for A, which has suspended itself.
    a->set = all & ~set_of(SIGUSR1);
    b->set = all & ~set_of(SIGUSR2);
    start('A', MIDDLE, "bs");
    start('B', LOW, "bl");
    settle();
    (void) send(SIGUSR1, 0);
    (void) send(SIGUSR2, 0);
    settle();
    check_log("SRQ_LIBC_SIGNAL_028: B gets its signal although A can't run",
              "Ab Bb B(:12 B):12");
    go_on('A');
    settle();
    check_log("  A gets its signal as soon as it goes on", "A(:10 A):10");
    (void) sem_post(&shared_semaphore);
    settle();
    empty_log();
    set_plain(SIGUSR1, SIG_DFL);
    set_plain(SIGUSR2, SIG_DFL);
    b->set = all;
    start('A', LOW, "b");
    a->set = all;
    start('B', LOW, "b");
    settle();
    empty_log();
}

void test_handlers(void)
{
    test_sigaction();
    test_calls();
    test_reset();
    test_ignoring();
    test_sequence();
    test_takers();
}
