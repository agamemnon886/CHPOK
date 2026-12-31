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

// The checks of sigqueue(), of sigpending(), and of the order of the signals.

/*
	MISRA C:2025 Rule 19.2 deviation (this file): the value of a signal is a
	union in the standard.

	MISRA C:2025 Rule 21.5 deviation (this file): it tests <signal.h>.

	MISRA C:2025 Rule 21.10 deviation (this file): a time slice is a struct
	timespec of <time.h>.
*/

#include <errno.h>
#include <limits.h>
#include <pthread.h>
#include <sched.h>
#include <signal.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <time.h>
#include <unistd.h>
#include "signals.h"

#define THREADS "ABCDE"

// Takes a pending signal of all, and checks which one it is.
static void check_next(const char *name, int signo, int value)
{
    const sigset_t all = all_signals();
    siginfo_t info;

    (void) memset(&info, FILL, sizeof(info));
    check(name, sigwaitinfo(&all, &info), signo);
    check("  its value", info.si_value.sival_int, value);
}

static void test_process(void)
{
    const union sigval value = { .sival_int = 0 };
    struct timespec slice = { .tv_sec = 0, .tv_nsec = 0 };
    const pid_t self = getpid();
    // P2 has the ID 1.
    const pid_t others[] = { 0, 1, -1, self - 1, self + 1, INT_MAX, INT_MIN };
    const int none[] = { -1, 5, 31, NSIG_MAX, INT_MAX, INT_MIN };
    int32_t accepted = 0;

    check("SRQ_LIBC_UNISTD_005: getpid()", self, IDENTIFIER + 1);
    check("SRQ_LIBC_PTHREAD_027: sched_rr_get_interval(), this process",
          sched_rr_get_interval(self, &slice), 0);
    check("  the time slice", slice.tv_nsec, MILLISECOND);
    check_error("  another process", sched_rr_get_interval(self + 1, &slice),
                ESRCH);

    for (size_t i = 0U; i < (sizeof(others) / sizeof(others[0])); i++) {
        errno = 0;
        if ((sigqueue(others[i], SIGUSR1, value) != -1) || (errno != ESRCH)) {
            accepted++;
        }
        errno = 0;
        if ((sigqueue(others[i], 0, value) != -1) || (errno != ESRCH)) {
            accepted++;
        }
    }
    check("SRQ_LIBC_SIGNAL_011: sigqueue(), other processes", accepted, 0);
    accepted = 0;
    for (size_t i = 0U; i < (sizeof(none) / sizeof(none[0])); i++) {
        if (send(none[i], 0) != EINVAL) {
            accepted++;
        }
    }
    check("  numbers of no signal", accepted, 0);
    check("  no signal at all", send(0, 0), 0);
    check_set("  nothing is pending", pending_signals(), 0U);
}

static void test_information(void)
{
    const sigset_t all = all_signals();
    union sigval value;
    siginfo_t info;

    value.sival_ptr = &info;
    check("SRQ_LIBC_SIGNAL_011: sigqueue() with a pointer",
          sigqueue(getpid(), SIGUSR2, value), 0);
    check_set("SRQ_LIBC_SIGNAL_010: it is pending",
              pending_signals(), set_of(SIGUSR2));
    (void) memset(&info, FILL, sizeof(info));
    check("SRQ_LIBC_SIGNAL_020: sigwaitinfo()", sigwaitinfo(&all, &info),
          SIGUSR2);
    check("  si_signo", info.si_signo, SIGUSR2);
    check("  si_code", info.si_code, SI_QUEUE);
    check("  si_pid", info.si_pid, getpid());
    check("  si_uid", info.si_uid, 0);
    check("  si_value", info.si_value.sival_ptr == &info, true);
    check_set("  nothing is pending", pending_signals(), 0U);
}

static void test_order(void)
{
    const sigset_t some = set_of_two(SIGRTMAX, SIGRTMIN + 1);
    int signo = UNCHANGED;

    check("SRQ_LIBC_SIGNAL_014: seven signals", send(SIGRTMAX, 1) +
          send(SIGRTMIN, 2) + send(SIGUSR2, 3) + send(SIGRTMIN + 1, 4) +
          send(SIGRTMIN, 5) + send(SIGHUP, 6) + send(SIGRTMIN, 7), 0);
    check_set("SRQ_LIBC_SIGNAL_010: they are pending", pending_signals(),
              some | set_of_two(SIGRTMIN, SIGUSR2) | set_of(SIGHUP));
    check("SRQ_LIBC_SIGNAL_019: sigwait(), two of them",
          sigwait(&some, &signo), 0);
    check("  the lower number", signo, SIGRTMIN + 1);
    check_set("SRQ_LIBC_SIGNAL_010: the others are pending", pending_signals(),
              set_of_two(SIGRTMIN, SIGUSR2) | set_of_two(SIGHUP, SIGRTMAX));
    check_next("SRQ_LIBC_SIGNAL_014: the lowest number", SIGHUP, 6);
    check_next("  the next one", SIGUSR2, 3);
    check_next("  the first one of this number", SIGRTMIN, 2);
    check("  this signal is still pending",
          sigismember(&(const sigset_t) { pending_signals() }, SIGRTMIN), 1);
    check_next("  the second one", SIGRTMIN, 5);
    check_next("  the third one", SIGRTMIN, 7);
    check("  this signal isn't pending any more",
          sigismember(&(const sigset_t) { pending_signals() }, SIGRTMIN), 0);
    check_next("  the highest number", SIGRTMAX, 1);
    check_set("  nothing is pending", pending_signals(), 0U);
}

static void test_limit(void)
{
    int32_t failed = 0;

    for (int32_t i = 0; i < SIGQUEUE_MAX; i++) {
        if (send(SIGRTMIN + (int) (i % 2), (int) i) != 0) {
            failed++;
        }
    }
    check("SRQ_LIBC_LIMITS_007: SIGQUEUE_MAX signals", failed, 0);
    check("SRQ_LIBC_SIGNAL_011: one more", send(SIGHUP, 0), EAGAIN);
    check_set("  it isn't pending",
              pending_signals(), set_of_two(SIGRTMIN, SIGRTMIN + 1));
    check_next("  a signal is taken", SIGRTMIN, 0);
    check("  there is room for one", send(SIGRTMAX, UNCHANGED), 0);
    check("  but not for two", send(SIGRTMAX, 0), EAGAIN);

    failed = 0;
    for (int32_t i = 1; i < SIGQUEUE_MAX; i++) {
        const sigset_t both = set_of_two(SIGRTMIN, SIGRTMIN + 1);
        const int32_t value = (2 * i) % (SIGQUEUE_MAX - 1);
        siginfo_t info = { .si_signo = 0 };

        // First the even values, with SIGRTMIN, then the odd ones.
        if ((sigwaitinfo(&both, &info) != (SIGRTMIN + (int) (value % 2))) ||
            (info.si_value.sival_int != (int) value)) {
            // The last one, 31, isn't a remainder.
            if ((i != (SIGQUEUE_MAX - 1)) ||
                (info.si_value.sival_int != (SIGQUEUE_MAX - 1))) {
                failed++;
            }
        }
    }
    check("SRQ_LIBC_SIGNAL_014: all others, in their order", failed, 0);
    check_next("  the one that came later", SIGRTMAX, UNCHANGED);
    check_set("  nothing is pending", pending_signals(), 0U);
}

static void test_stop_and_continue(void)
{
    const sigset_t stopping = set_of(SIGTSTP) | set_of_two(SIGTTIN, SIGTTOU);

    check("SRQ_LIBC_SIGNAL_018: signals that stop, and another one",
          send(SIGTSTP, 0) + send(SIGTTIN, 0) + send(SIGTTOU, 0) +
          send(SIGTSTP, 0) + send(SIGUSR1, 1), 0);
    check_set("  they are pending",
              pending_signals(), stopping | set_of(SIGUSR1));
    check("  SIGCONT", send(SIGCONT, 0) + send(SIGCONT, 0), 0);
    check_set("  it has removed them",
              pending_signals(), set_of_two(SIGCONT, SIGUSR1));
    check("  SIGTTIN", send(SIGTTIN, 0), 0);
    check_set("  it has removed SIGCONT",
              pending_signals(), set_of_two(SIGTTIN, SIGUSR1));
    check("  SIGCONT", send(SIGCONT, 0), 0);
    check("  SIGTTOU", send(SIGTTOU, 0), 0);
    check_set("  it has removed SIGCONT",
              pending_signals(), set_of_two(SIGTTOU, SIGUSR1));
    check("  SIGCONT", send(SIGCONT, 0), 0);
    check("  SIGTSTP", send(SIGTSTP, 0), 0);
    check_set("  it has removed SIGCONT",
              pending_signals(), set_of_two(SIGTSTP, SIGUSR1));
    check_next("  the other signal is there", SIGUSR1, 1);
    check_next("  the last one, too", SIGTSTP, 0);
}

void test_pending(void)
{
    const sigset_t blocked = blocked_signals();
    int32_t others = 0;

    for (size_t i = 0U; i < strlen(THREADS); i++) {
        if (worker_of(THREADS[i])->inherited != blocked) {
            others++;
        }
    }
    check("SRQ_LIBC_PTHREAD_043: threads block what main() blocks", others, 0);
    check_set("  the process P blocks nothing", worker_of('P')->inherited, 0U);

    test_process();
    test_information();
    test_order();
    test_limit();
    test_stop_and_continue();
}
