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
 * Modified by Kirill Brazhnikov, 2027-01-01: sigwait() waits again after a
 * signal that it doesn't take. The waits at a condition variable.
 */

// The checks of functions that a signal interrupts.

/*
	MISRA C:2025 Rule 21.5 deviation (this file): it tests <signal.h>.
*/

#include <errno.h>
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

#define RESULT_BYTES 16
// The signals: what they interrupt fails, or goes on (SA_RESTART).
#define FAILS SIGUSR1
#define RESTARTS SIGUSR2

// What the function does: it lets main() run, or sends itself a signal.
static bool lets_main_run;
static int next_signo;

static void answer(int signo)
{
    char result[RESULT_BYTES];
    const int next = next_signo;

    (void) snprintf(result, sizeof(result), ":%d", signo);
    note_here('h', result);
    next_signo = 0;
    if (next != 0) {
        (void) send(next, 0);
    }
    if (lets_main_run) {
        lets_main_run = false;
        settle();
    }
}

static void let_answer(int signo, int flags)
{
    const struct sigaction action = {
        .sa_handler = answer,
        .sa_flags = flags
    };

    check("  sigaction()", sigaction(signo, &action, NULL), 0);
}

// Sends a signal to a thread that waits, and lets it run.
static void interrupt(int signo)
{
    check("  sigqueue()", send(signo, 0), 0);
    settle();
}

static void test_semaphore(void)
{
    worker_t *a = worker_of('A');
    int value = UNCHANGED;

    start('A', LOW, "ul");
    settle();
    check_log("  A waits for the semaphore", "Au");
    interrupt(FAILS);
    check_log("SRQ_LIBC_SIGNAL_029: sem_wait() fails", "Ah:10 Al:EINTR");
    (void) sem_getvalue(&shared_semaphore, &value);
    check("  the semaphore is as before", value, 0);
    start('A', LOW, "l");
    settle();
    interrupt(RESTARTS);
    check_log("SRQ_LIBC_SIGNAL_029: with SA_RESTART it goes on", "Ah:12");
    (void) sem_post(&shared_semaphore);
    settle();
    check_log("  until it has the semaphore", "Al");

    a->timeout = interval_of(2 * SECOND);
    start('A', LOW, "L");
    settle();
    interrupt(FAILS);
    check_log("SRQ_LIBC_SIGNAL_029: sem_timedwait() fails",
              "Ah:10 AL:EINTR");
    a->timeout = interval_of(3 * MAJOR_FRAME);
    start('A', LOW, "L");
    settle();
    interrupt(RESTARTS);
    check_log("  with SA_RESTART it goes on", "Ah:12");
    settle();
    settle();
    check_log("SRQ_LIBC_SIGNAL_029: until the time that it had before",
              "AL:ETIMEDOUT");

    // The function of a signal that lets it go on gets one that doesn't.
    next_signo = FAILS;
    start('A', LOW, "l");
    settle();
    interrupt(RESTARTS);
    check_log("SRQ_LIBC_SIGNAL_029: two signals, one lets it fail",
              "Ah:12 Ah:10 Al:EINTR");

    // The signal comes, and then the semaphore, before A runs.
    start('A', LOW, "l");
    settle();
    (void) send(FAILS, 0);
    (void) sem_post(&shared_semaphore);
    settle();
    check_log("  first the signal, then the semaphore", "Ah:10 Al:EINTR");
    (void) sem_getvalue(&shared_semaphore, &value);
    check("  which nobody has locked", value, 1);
    start('A', LOW, "l");
    settle();
    check_log("  now A has", "Al");
    start('A', LOW, "l");
    settle();
    (void) sem_post(&shared_semaphore);
    (void) send(FAILS, 0);
    settle();
    check_log("  first the semaphore, then the signal", "Ah:10 Al");
}

static void test_mutex(void)
{
    worker_t *a = worker_of('A');

    check("  pthread_mutex_lock()", pthread_mutex_lock(&shared_mutex), 0);
    start('A', LOW, "mo");
    settle();
    start('B', LOW, "mo");
    settle();
    interrupt(FAILS);
    check_log("SRQ_LIBC_SIGNAL_030: pthread_mutex_lock() goes on", "Ah:10");
    check("  pthread_mutex_unlock()", pthread_mutex_unlock(&shared_mutex), 0);
    settle();
    check_log("SRQ_LIBC_SIGNAL_030: A has kept its place before B",
              "Am Ao Bm Bo");

    check("  pthread_mutex_lock()", pthread_mutex_lock(&shared_mutex), 0);
    a->timeout = interval_of(3 * MAJOR_FRAME);
    start('A', LOW, "M");
    settle();
    interrupt(FAILS);
    check_log("SRQ_LIBC_SIGNAL_030: so does pthread_mutex_timedlock()",
              "Ah:10");
    settle();
    settle();
    check_log("  until the time", "AM:ETIMEDOUT");
    check("  pthread_mutex_unlock()", pthread_mutex_unlock(&shared_mutex), 0);
}

/*
	Another thread can wake the threads while the function runs, and A
	doesn't wait then. So its wait has to end.
*/
static void test_condition(void)
{
    worker_t *a = worker_of('A');

    a->timeout = interval_of(3 * MAJOR_FRAME);
    start('A', LOW, "mco");
    settle();
    check_log("  A waits at the condition variable", "Am");
    interrupt(FAILS);
    check_log("SRQ_LIBC_PTHREAD_055: pthread_cond_wait() returns 0",
              "Ah:10 Ac Ao");
    start('A', LOW, "mco");
    settle();
    interrupt(RESTARTS);
    check_log("SRQ_LIBC_PTHREAD_055: also with SA_RESTART", "Am Ah:12 Ac Ao");
    start('A', LOW, "mCo");
    settle();
    interrupt(FAILS);
    check_log("SRQ_LIBC_PTHREAD_055: pthread_cond_timedwait() returns 0",
              "Am Ah:10 AC Ao");

    // The function runs without the mutex, which A then has to lock again.
    start('A', LOW, "mco");
    settle();
    check("  pthread_mutex_lock()", pthread_mutex_lock(&shared_mutex), 0);
    interrupt(FAILS);
    check_log("SRQ_LIBC_PTHREAD_055: A has to lock the mutex again",
              "Am Ah:10");
    check("  pthread_mutex_unlock()", pthread_mutex_unlock(&shared_mutex), 0);
    settle();
    check_log("  now it can", "Ac Ao");

    // The signal of POSIX comes first: B gets the one for a thread.
    start('A', LOW, "mco");
    settle();
    start('B', LOWER, "mco");
    settle();
    (void) send(FAILS, 0);
    check("  pthread_cond_signal()", pthread_cond_signal(&shared_cond), 0);
    settle();
    check_log("SRQ_LIBC_PTHREAD_055: A doesn't take it from B",
              "Am Bm Ah:10 Ac Ao Bc Bo");
}

static void test_sigwait(void)
{
    worker_t *a = worker_of('A');

    a->set = set_of(SIGHUP);
    start('A', LOW, "w");
    settle();
    interrupt(FAILS);
    check_log("SRQ_LIBC_SIGNAL_030: sigwait() goes on", "Ah:10");
    // It would never run if A only tried again and again.
    start('B', LOWER, "n");
    settle();
    check_log("  by waiting again", "Bn");
    interrupt(SIGHUP);
    check_log("  until its signal comes", "Aw:1");
    start('A', LOW, "i");
    settle();
    interrupt(FAILS);
    check_log("SRQ_LIBC_SIGNAL_029: sigwaitinfo() fails", "Ah:10 Ai:EINTR");
    start('A', LOW, "i");
    settle();
    interrupt(RESTARTS);
    check_log("  with SA_RESTART it goes on", "Ah:12");
    interrupt(SIGHUP);
    check_log("  until its signal comes", "Ai:1=0");
    a->timeout = interval_of(3 * MAJOR_FRAME);
    start('A', LOW, "t");
    settle();
    interrupt(FAILS);
    check_log("SRQ_LIBC_SIGNAL_029: sigtimedwait() fails", "Ah:10 At:EINTR");
    start('A', LOW, "t");
    settle();
    interrupt(RESTARTS);
    settle();
    settle();
    check_log("  with SA_RESTART it goes on until the time",
              "Ah:12 At:EAGAIN");
}

static void test_pause(void)
{
    const sigset_t all = blocked_signals();
    worker_t *a = worker_of('A');
    const worker_t *b = worker_of('B');

    start('A', LOW, "z");
    settle();
    check_log("SRQ_LIBC_SIGNAL_031: pause() waits", "");
    interrupt(FAILS);
    check_log("SRQ_LIBC_SIGNAL_031: until a function has handled a signal",
              "Ah:10 Az:EINTR");
    start('A', LOW, "z");
    settle();
    interrupt(RESTARTS);
    check_log("SRQ_LIBC_SIGNAL_031: also with SA_RESTART", "Ah:12 Az:EINTR");
    a->set = set_of(SIGCHLD);
    start('A', LOW, "uz");
    settle();
    interrupt(SIGCHLD);
    interrupt(SIGHUP);
    check_log("SRQ_LIBC_SIGNAL_031: not for one that is ignored or blocked",
              "Au");
    // B takes the signal before A runs, although A was to handle it.
    (void) send(FAILS, 0);
    (void) pthread_setschedprio(b->id, HIGH);
    worker_of('B')->set = set_of(FAILS);
    start('B', HIGH, "w");
    settle();
    check_log("  nor for one that another thread takes", "Bw:10");
    interrupt(FAILS);
    check_log("  A still waits", "Ah:10 Az:EINTR");

    a->set = all & ~set_of(SIGHUP);
    start('A', LOW, "yp");
    settle();
    check_log("SRQ_LIBC_SIGNAL_032: sigsuspend() of a pending signal",
              "Ah:1 Ay:EINTR Ap:0x0");
    start('A', LOW, "y");
    settle();
    (void) send(FAILS, 0);
    settle();
    check_log("SRQ_LIBC_SIGNAL_032: it blocks the others meanwhile", "");
    interrupt(SIGHUP);
    check_log("SRQ_LIBC_SIGNAL_032: and the former ones afterwards",
              "Ah:1 Ah:10 Ay:EINTR");

    // This signal ends the partition as soon as A doesn't block it.
    (void) send(SIGTERM, 0);
    a->set = all & ~set_of(SIGTERM);
    seen.errors = 0;
    start('A', LOW, "y");
    settle();
    check("SRQ_LIBC_SIGNAL_032: a pending signal ends the partition",
          seen.errors, 1);
    check("  the message", strcmp(seen.message, "Signal 15"), 0);
    start_again('A');
    a->set = all & ~set_of_two(FAILS, RESTARTS);
    start('A', LOW, "b");
    settle();
    empty_log();

    start('P', LOW, "z");
    settle();
    check_log("SRQ_LIBC_SIGNAL_031: a process that isn't a thread of POSIX",
              "Pz:EDEADLK");
}

// A service of ARINC 653 isn't interrupted.
static void test_arinc(void)
{
    worker_t *a = worker_of('A');

    a->timeout = interval_of(3 * MAJOR_FRAME);
    start('A', LOW, "dn");
    settle();
    interrupt(FAILS);
    check_log("SRQ_LIBC_SIGNAL_033: A waits in TIMED_WAIT()", "");
    settle();
    settle();
    check_log("SRQ_LIBC_SIGNAL_033: the function runs when it returns",
              "Ah:10 An");
}

void test_interrupted(void)
{
    const sigset_t all = blocked_signals();
    worker_t *a = worker_of('A');

    let_answer(FAILS, 0);
    let_answer(RESTARTS, SA_RESTART);
    let_answer(SIGHUP, 0);
    // Only A doesn't block the two signals.
    a->set = set_of_two(FAILS, RESTARTS);
    test_semaphore();
    test_mutex();
    test_condition();
    test_sigwait();
    test_pause();
    test_arinc();
    a->set = all;
    start('A', LOW, "b");
    settle();
    empty_log();
    check_set("  no signal is pending", pending_signals(), 0U);
}
