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

// The checks of what a signal does by default to the partition.

// MISRA C:2025 Rule 21.5 deviation (this file): it tests <signal.h>.

#include <errno.h>
#include <limits.h>
#include <signal.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <arinc653/error.h>
#include "signals.h"

// The signals that end the partition and aren't realtime signals.
static const int ending[] = {
    SIGHUP, SIGINT, SIGQUIT, SIGILL, SIGABRT, SIGBUS, SIGFPE, SIGKILL, SIGUSR1,
    SIGSEGV, SIGUSR2, SIGPIPE, SIGALRM, SIGTERM
};
#define ENDING (sizeof(ending) / sizeof(ending[0]))
// Those that have no effect.
static const int ignored[] = { SIGCHLD, SIGCONT, SIGURG, SIGWINCH };
#define IGNORED (sizeof(ignored) / sizeof(ignored[0]))

// Lets a thread block the signals of a set, and no others.
static void block(char letter, sigset_t set)
{
    worker_of(letter)->set = set;
    start(letter, HIGH, "b");
}

/*
	Whether the error handler has seen one application error since the last
	call, that of a signal, and that of a thread. It has stopped this thread
	then.
*/
static bool is_error(char letter, int signo)
{
    const worker_t *worker = worker_of(letter);
    char message[MESSAGE_BYTES];
    bool result;

    (void) snprintf(message, sizeof(message), "Signal %02d", signo);
    result = (seen.errors == 1) && (seen.code == (int32_t) APPLICATION_ERROR) &&
             (seen.failed == process_of(worker)) &&
             (seen.length == (int32_t) strlen(message)) &&
             (strcmp(seen.message, message) == 0);
    if (!result) {
        (void) printf("     %d errors, the last one: %d, \"%s\", process %d, "
                      "\"%s\" of %d expected\n", (int) seen.errors,
                      (int) seen.code, seen.message, (int) seen.failed,
                      message, (int) process_of(worker));
    }
    seen.errors = 0;

    return result;
}

/*
	The same, and the thread is started again if there was an error. It then
	blocks all signals.
*/
static bool has_ended(char letter, int signo)
{
    const bool is_stopped = seen.errors > 0;
    const bool result = is_error(letter, signo);

    if (is_stopped) {
        start_again(letter);
        block(letter, all_signals());
    }

    return result;
}

// Lets the thread D send a signal to the partition that it doesn't block.
static void send_unblocked(int signo)
{
    worker_t *d = worker_of('D');

    d->set = set_of(signo);
    d->signo = signo;
    d->value = 0;
    start('D', HIGH, "uq");
}

static void test_ending(void)
{
    int32_t failed = 0;

    for (size_t i = 0U; i < ENDING; i++) {
        send_unblocked(ending[i]);
        check_log("SRQ_LIBC_SIGNAL_015: a signal that ends the partition",
                  "Du");
        if (!has_ended('D', ending[i])) {
            failed++;
        }
        check_log("  the thread blocks all signals again", "Db");
    }
    check("  each one is an error of the thread that sends it", failed, 0);
    check("SRQ_LIBC_SIGNAL_019: the error handler can't wait", seen.waited,
          EDEADLK);

    failed = 0;
    for (int signo = SIGRTMIN; signo <= SIGRTMAX; signo++) {
        send_unblocked(signo);
        if (!has_ended('D', signo)) {
            failed++;
        }
        empty_log();
    }
    check("SRQ_LIBC_SIGNAL_015: each realtime signal", failed, 0);
    check_set("  nothing is pending", pending_signals(), 0U);
}

static void test_ignored(void)
{
    for (size_t i = 0U; i < IGNORED; i++) {
        send_unblocked(ignored[i]);
        block('D', all_signals());
        check_log("SRQ_LIBC_SIGNAL_017: a signal without an effect",
                  "Du Dq Db");
    }
    check("  no error", seen.errors, 0);
    check_set("  nothing is pending", pending_signals(), 0U);
}

// Signals that take effect when the thread that sends them doesn't block them
// any more.
static void test_unblocked(void)
{
    worker_t *d = worker_of('D');

    d->signo = SIGTERM;
    d->value = 0;
    d->set = set_of(SIGTERM);
    start('D', HIGH, "qnun");
    check_log("SRQ_LIBC_SIGNAL_013: a pending signal, then unblocked",
              "Dq Dn");
    check("  it has ended the thread", has_ended('D', SIGTERM), true);
    check_log("  the thread blocks all signals again", "Db");

    check("SRQ_LIBC_SIGNAL_013: three pending signals", send(SIGWINCH, 0) +
          send(SIGTERM, 0) + send(SIGHUP, 0), 0);
    d->set = set_of(SIGWINCH);
    start('D', HIGH, "u");
    check_log("  the one without an effect is unblocked", "Du");
    check_set("  the others are pending",
              pending_signals(), set_of_two(SIGHUP, SIGTERM));
    d->set = set_of_two(SIGHUP, SIGTERM);
    start('D', HIGH, "u");
    check("SRQ_LIBC_SIGNAL_014: both others, the lower number is first",
          is_error('D', SIGHUP), true);
    check_set("  the other one is still pending",
              pending_signals(), set_of(SIGTERM));
    // The thread still doesn't block it, and uses pthread_sigmask() at first.
    start_again('D');
    check("  it ends the thread when this runs again", has_ended('D', SIGTERM),
          true);
    check_log("  the thread blocks all signals again", "Db");
    check_set("  nothing is pending", pending_signals(), 0U);

    d->signo = SIGKILL;
    start('D', HIGH, "q");
    check_log("SRQ_LIBC_SIGNAL_009: SIGKILL can't be blocked", "");
    check("  it has ended the thread", has_ended('D', SIGKILL), true);
    check_log("  the thread blocks all signals again", "Db");
}

// Which threads count: those that live, but not an ARINC 653 process.
static void test_threads(void)
{
    worker_t *d = worker_of('D');

    // C waits, and doesn't block SIGUSR2.
    worker_of('C')->set = set_of(SIGUSR2);
    start('C', HIGH, "u");
    d->signo = SIGUSR2;
    d->value = 1;
    start('D', HIGH, "q");
    check_log("SRQ_LIBC_SIGNAL_013: another thread doesn't block the signal",
              "Cu");
    check("  it has ended the thread that sends it", has_ended('D', SIGUSR2),
          true);
    check_log("  the thread blocks all signals again", "Db");

    // A waits for the signal: it gets it, and C doesn't.
    worker_of('A')->set = set_of_two(SIGUSR2, SIGKILL);
    start('A', LOW, "i");
    settle();
    start('D', HIGH, "q");
    settle();
    check_log("SRQ_LIBC_SIGNAL_012: a third thread waits for the signal",
              "Dq Ai:12=1");
    check("  no error", seen.errors, 0);
    start('A', LOW, "i");
    settle();
    d->signo = SIGKILL;
    start('D', HIGH, "q");
    check("SRQ_LIBC_SIGNAL_019: nobody can wait for SIGKILL",
          has_ended('D', SIGKILL), true);
    check_log("  the other thread still waits", "Db");
    block('C', all_signals());
    check("  a signal for it", send(SIGUSR2, 2), 0);
    settle();
    check_log("  now it goes on", "Cb Ai:12=2");

    // The process P blocks nothing, and signals don't go to it.
    check("SRQ_LIBC_SIGNAL_013: a process of ARINC 653 doesn't count",
          send(SIGUSR1, 3), 0);
    start('A', HIGH, "p");
    start('P', HIGH, "p");
    check_log("SRQ_LIBC_SIGNAL_010: it is pending for a thread that blocks it",
              "Ap:0x400 Pp:0x0");
    check("  main() takes it", sigwaitinfo(&(const sigset_t) {
          set_of(SIGUSR1) }, NULL), SIGUSR1);

    // E doesn't block SIGUSR1 and ends.
    worker_of('E')->set = set_of(SIGUSR1);
    start('E', HIGH, "ue");
    d->signo = SIGUSR1;
    start('D', HIGH, "q");
    check_log("SRQ_LIBC_SIGNAL_022: a thread that has ended doesn't count",
              "Eu Dq");
    check("  no error", seen.errors, 0);
    check_set("  the signal is pending", pending_signals(), set_of(SIGUSR1));
    check("  main() takes it", sigwaitinfo(&(const sigset_t) {
          set_of(SIGUSR1) }, NULL), SIGUSR1);
}

void test_actions(void)
{
    test_ending();
    test_ignored();
    test_unblocked();
    test_threads();
}
