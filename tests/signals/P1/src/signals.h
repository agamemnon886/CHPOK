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
 * Modified by Kirill Brazhnikov, 2026-12-31: the functions that handle signals.
 *
 * Modified by Kirill Brazhnikov, 2027-01-01: a condition variable, for which a
 * thread waits with the steps c and C.
 */

/*
	What the files of the test of signals share.

	MISRA C:2025 Rule 21.5 deviation (this header): the test is that of
	<signal.h>.

	MISRA C:2025 Rule 21.10 deviation (this header): the time-outs are those
	of <time.h>.
*/

#ifndef SIGNALS_H
#define SIGNALS_H

#include <pthread.h>
#include <semaphore.h>
#include <signal.h>
#include <stdbool.h>
#include <stdint.h>
#include <time.h>
#include <arinc653/types.h>
#include <arinc653/process.h>

#define MILLISECOND 1000000LL
#define SECOND (1000 * MILLISECOND)
// The schedule, as in config.xml: the window of P1, and all.
#define P1_WINDOW (40 * MILLISECOND)
#define MAJOR_FRAME (50 * MILLISECOND)
// The Identifier of P1, as in P1/config.xml.
#define IDENTIFIER 7

/*
	The priorities of the threads. With LOW and LOWER they run when main()
	waits, and with HIGH as soon as main() makes them ready.
*/
#define LOWER 90
#define LOW 100
#define MIDDLE 110
#define HIGH 125

// What an output of a function has before the call.
#define UNCHANGED (-7)
// What a wrong object is filled with.
#define FILL 0xa5
#define STEPS_BYTES 16
#define LOG_BYTES 200
#define MESSAGE_BYTES 16

/*
	A thread that main() lets do something. It does the steps of a text, one
	after the other, and writes each one into the log, with its letter
	before it. Behind it comes the result: the number of the signal, and its
	value after "=", or the name of the error ("Ai:32=5 Bt:EAGAIN").

	  w  sigwait() with its set
	  i  sigwaitinfo() with its set
	  t  sigtimedwait() with its set and its time-out
	  q  sigqueue() with its signal and its value
	  x  the same; not in the log
	  b  blocks the signals of its set, and no others
	  u  no longer blocks the signals of its set
	  p  sigpending(): the result is the set
	  n  only shows that the thread runs
	  z  pause()
	  y  sigsuspend() with its set
	  l  sem_wait() for the semaphore of the test
	  L  sem_timedwait() with its time-out from now on
	  m  pthread_mutex_lock() for the mutex of the test
	  M  pthread_mutex_timedlock() with its time-out from now on
	  o  pthread_mutex_unlock()
	  c  pthread_cond_wait() with the mutex and the condition variable
	  C  pthread_cond_timedwait() with its time-out from now on
	  a  abort()
	  f  a function of the test (worker_t); not in the log
	  d  waits as a service of ARINC 653 for its time-out; not in the log
	  s  suspends itself until main() resumes it; not in the log
	  e  ends the thread: its function returns; not in the log
*/
typedef struct {
    pthread_t id;
    char letter;
    char steps[STEPS_BYTES];
    sigset_t set;
    struct timespec timeout;
    int signo;
    int value;
    // The signals that it blocks when it starts.
    sigset_t inherited;
    // What the step f does.
    void (*function)(void);
    // How long the last step has taken (CLOCK_MONOTONIC).
    int64_t duration;
} worker_t;

// What the error handler has seen since main() has looked at it last.
typedef struct {
    volatile int32_t errors;
    volatile int32_t code;
    volatile PROCESS_ID_TYPE failed;
    volatile int32_t length;
    char message[MESSAGE_BYTES];
    // What sigwait() has returned in the error handler, which can't wait.
    volatile int32_t waited;
} seen_t;

extern int32_t fails;
extern seen_t seen;
// What the threads wait for.
extern sem_t shared_semaphore;
extern pthread_mutex_t shared_mutex;
extern pthread_cond_t shared_cond;

// Checks a number, and prints the result.
void check(const char *name, int64_t got, int64_t want);

// Checks a set of signals.
void check_set(const char *name, sigset_t got, sigset_t want);

// Checks that a function has returned -1 with an error in errno.
void check_error(const char *name, int result, int error);

// Checks the log of all threads, and empties it.
void check_log(const char *name, const char *want);

// Empties the log.
void empty_log(void);

// Returns the set of one signal, or of two.
sigset_t set_of(int signo);
sigset_t set_of_two(int signo, int other);

// Returns the set of all signals.
sigset_t all_signals(void);

// Returns the signals that the calling thread blocks, or that are pending.
sigset_t blocked_signals(void);
sigset_t pending_signals(void);

// Sends a signal to the partition. Returns the error number, or 0.
int send(int signo, int value);

// Returns the time of CLOCK_MONOTONIC in nanoseconds.
int64_t now(void);

// Returns an interval of some nanoseconds.
struct timespec interval_of(int64_t length);

// Creates the threads A to E and the process P. They wait.
void create_workers(void);

// Writes something into the log for the calling thread; main() is 'M'.
void note_here(char step, const char *result);

// Returns the thread with a letter, 'A' to 'E', or the process 'P'.
worker_t *worker_of(char letter);

// Returns the number that the services of ARINC 653 have for a thread.
PROCESS_ID_TYPE process_of(const worker_t *worker);

// Lets a thread, which waits, do steps with a priority.
void start(char letter, int priority, const char *steps);

// Lets a thread go on that has suspended itself (step s).
void go_on(char letter);

// Waits until a thread has done its steps, or waits for a signal.
void wait_for(char letter);

// Starts a thread again that the error handler has stopped.
void start_again(char letter);

// Lets the threads of lower priorities run for a whole schedule.
void settle(void);

// The checks of the sets, and of the numbers of the signals.
void test_sets(void);

// The checks of pthread_sigmask() and of the signals of a new thread.
void test_masks(void);

// The checks of sigqueue(), of sigpending() and of the order of signals.
void test_pending(void);

// The checks of the functions that wait for a signal.
void test_waiting(void);

// The checks of what a signal does by default.
void test_actions(void);

// The checks of sigaction(), and of functions that handle signals.
void test_handlers(void);

// The checks of functions that a signal interrupts.
void test_interrupted(void);

// The checks of the mistakes that become signals, and of the registers.
void test_faults(void);

// The checks of the kernel's part.
void test_service(void);

#endif // SIGNALS_H
