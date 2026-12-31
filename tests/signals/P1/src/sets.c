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

// The checks of the sets of signals, and of those that a thread blocks.

// MISRA C:2025 Rule 21.5 deviation (this file): it tests <signal.h>.

#include <errno.h>
#include <limits.h>
#include <signal.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include "signals.h"

// The signals of the standard that aren't realtime signals.
#define NAMED 22

static const int named[NAMED] = {
    SIGHUP, SIGINT, SIGQUIT, SIGILL, SIGABRT, SIGBUS, SIGFPE, SIGKILL,
    SIGUSR1, SIGSEGV, SIGUSR2, SIGPIPE, SIGALRM, SIGTERM, SIGCHLD, SIGCONT,
    SIGSTOP, SIGTSTP, SIGTTIN, SIGTTOU, SIGURG, SIGWINCH
};
// The numbers that no signal has, and some that are none at all.
static const int wrong[] = {
    0, 5, 16, 24, 25, 26, 27, 29, 30, 31, NSIG_MAX, NSIG_MAX + 1, -1, INT_MAX,
    INT_MIN
};
#define WRONG (sizeof(wrong) / sizeof(wrong[0]))

// Whether a number is that of a signal, as the list above says.
static bool is_signal(int signo)
{
    bool result = (signo >= SIGRTMIN) && (signo <= SIGRTMAX);

    for (int32_t i = 0; i < NAMED; i++) {
        if (named[i] == signo) {
            result = true;
        }
    }

    return result;
}

/*
	Counts the signals from 1 to 63 for which sigismember() says something
	else than expected: that they all are in the set, or that none is, but
	one signal the other way round.
*/
static int32_t differences(const sigset_t *set, int all, int but)
{
    int32_t count = 0;

    for (int signo = 1; signo < NSIG_MAX; signo++) {
        int want = all;

        if (signo == but) {
            want = 1 - all;
        }
        if (is_signal(signo) && (sigismember(set, signo) != want)) {
            count++;
        }
    }

    return count;
}

static void test_numbers(void)
{
    int32_t same = 0;
    int32_t outside = 0;

    for (int32_t i = 0; i < NAMED; i++) {
        for (int32_t k = 0; k < i; k++) {
            if (named[i] == named[k]) {
                same++;
            }
        }
        if ((named[i] <= 0) || (named[i] >= SIGRTMIN)) {
            outside++;
        }
    }
    check("SRQ_LIBC_SIGNAL_002: no two signals have the same number", same, 0);
    check("  all are between 0 and SIGRTMIN", outside, 0);
    check("SRQ_LIBC_LIMITS_007: RTSIG_MAX", (SIGRTMAX - SIGRTMIN) + 1,
          RTSIG_MAX);
    check("  it is large enough", RTSIG_MAX >= _POSIX_RTSIG_MAX, true);
    check("  NSIG_MAX", SIGRTMAX < NSIG_MAX, true);
    check("  a set has a bit for each number",
          sizeof(sigset_t) == ((size_t) NSIG_MAX / (size_t) CHAR_BIT), true);
    check("  SIGQUEUE_MAX", SIGQUEUE_MAX >= _POSIX_SIGQUEUE_MAX, true);
}

static void test_one_signal(void)
{
    sigset_t set;
    int32_t failed = 0;
    int32_t wrong_bits = 0;

    (void) sigemptyset(&set);
    for (int signo = 1; signo < NSIG_MAX; signo++) {
        if (is_signal(signo)) {
            if (sigaddset(&set, signo) != 0) {
                failed++;
            }
            wrong_bits += differences(&set, 0, signo);
            if (sigdelset(&set, signo) != 0) {
                failed++;
            }
            wrong_bits += differences(&set, 0, 0);
        }
    }
    check("SRQ_LIBC_SIGNAL_005, 006: each signal alone", failed, 0);
    check("  only this one is in the set", wrong_bits, 0);

    (void) sigfillset(&set);
    check("  removed from all", sigdelset(&set, SIGUSR1), 0);
    check("  only this one isn't in the set", differences(&set, 1, SIGUSR1), 0);
    check("  added again", sigaddset(&set, SIGUSR1), 0);
    check("  all are in the set", differences(&set, 1, 0), 0);
}

static void test_wrong_numbers(void)
{
    sigset_t set = set_of(SIGUSR1);
    int32_t accepted = 0;

    errno = 0;
    for (size_t i = 0U; i < WRONG; i++) {
        if ((sigaddset(&set, wrong[i]) != -1) || (errno != EINVAL)) {
            accepted++;
        }
        errno = 0;
        if ((sigdelset(&set, wrong[i]) != -1) || (errno != EINVAL)) {
            accepted++;
        }
        errno = 0;
        if ((sigismember(&set, wrong[i]) != -1) || (errno != EINVAL)) {
            accepted++;
        }
        errno = 0;
    }
    check("SRQ_LIBC_SIGNAL_005, 006, 007: numbers of no signal", accepted, 0);
    check("  the set is as before", differences(&set, 0, SIGUSR1), 0);
}

void test_sets(void)
{
    sigset_t set;

    test_numbers();

    (void) memset(&set, FILL, sizeof(set));
    check("SRQ_LIBC_SIGNAL_003: sigemptyset()", sigemptyset(&set), 0);
    check("  no signal is in the set", differences(&set, 0, 0), 0);
    (void) memset(&set, FILL, sizeof(set));
    check("SRQ_LIBC_SIGNAL_004: sigfillset()", sigfillset(&set), 0);
    check("  all signals are in the set", differences(&set, 1, 0), 0);

    errno = 0;
    test_one_signal();
    check("SRQ_LIBC_ERRNO_003: no error, errno is as before", errno, 0);
    test_wrong_numbers();
}

void test_masks(void)
{
    const sigset_t first = set_of_two(SIGUSR1, SIGRTMIN);
    const sigset_t second = set_of_two(SIGUSR1, SIGTERM);
    sigset_t all = all_signals();
    sigset_t old;
    sigset_t set;

    check("SRQ_LIBC_SIGNAL_008: main() blocks nothing at first",
          differences(&(const sigset_t) { blocked_signals() }, 0, 0), 0);

    check("  SIG_BLOCK", pthread_sigmask(SIG_BLOCK, &first, NULL), 0);
    set = blocked_signals();
    check_set("  the signals are blocked", set, first);
    old = 0U;
    check("  SIG_BLOCK again", pthread_sigmask(SIG_BLOCK, &second, &old), 0);
    check_set("  the signals before", old, first);
    check_set("  both sets are blocked", blocked_signals(), first | second);
    old = 0U;
    check("  SIG_UNBLOCK", pthread_sigmask(SIG_UNBLOCK, &first, &old), 0);
    check_set("  the signals before", old, first | second);
    check_set("  one signal is left", blocked_signals(), set_of(SIGTERM));
    old = 0U;
    check("  SIG_SETMASK", pthread_sigmask(SIG_SETMASK, &first, &old), 0);
    check_set("  the signals before", old, set_of(SIGTERM));
    check_set("  only the new ones are blocked", blocked_signals(), first);
    // The same object for both arguments, which the standard doesn't forbid.
    set = second;
    check("  the old set into the new one",
          pthread_sigmask(SIG_SETMASK, &set, &set), 0);
    check_set("  the signals before", set, first);
    check_set("  the new ones are blocked", blocked_signals(), second);

    old = 0U;
    check("SRQ_LIBC_SIGNAL_008: without a set, any operation",
          pthread_sigmask(UNCHANGED, NULL, &old), 0);
    check_set("  the signals", old, second);
    check_set("  nothing has changed", blocked_signals(), second);
    old = 0U;
    check("  a wrong operation", pthread_sigmask(UNCHANGED, &first, &old),
          EINVAL);
    check_set("  nothing is stored", old, 0U);
    check_set("  nothing has changed", blocked_signals(), second);

    // This set has bits that no signal has.
    (void) memset(&set, UCHAR_MAX, sizeof(set));
    check("SRQ_LIBC_SIGNAL_009: SIG_SETMASK, all bits",
          pthread_sigmask(SIG_SETMASK, &set, NULL), 0);
    (void) sigdelset(&all, SIGKILL);
    (void) sigdelset(&all, SIGSTOP);
    check_set("  all signals but SIGKILL and SIGSTOP", blocked_signals(), all);
    set = set_of_two(SIGKILL, SIGSTOP);
    check("  SIG_BLOCK, these two", pthread_sigmask(SIG_BLOCK, &set, NULL), 0);
    check_set("  they aren't blocked", blocked_signals(), all);
}
