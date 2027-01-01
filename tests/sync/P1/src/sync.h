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
 * Modified by Kirill Brazhnikov, 2026-12-31: the steps y and c of a
 * thread.
 *
 * Modified by Kirill Brazhnikov, 2027-01-01: the condition variables, with the
 * steps a, h, g and b.
 */

/*
	What the files of the test of mutexes, semaphores and condition
	variables share.

	MISRA C:2025 Rule 21.10 deviation (this header): the time limits are
	those of <time.h>.
*/

#ifndef SYNC_H
#define SYNC_H

#include <pthread.h>
#include <semaphore.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <time.h>
#include <arinc653/types.h>
#include <arinc653/process.h>

#define MILLISECOND 1000000LL
#define SECOND (1000 * MILLISECOND)
// The schedule, as in config.xml: the window of P1, and all.
#define P1_WINDOW (40 * MILLISECOND)
#define MAJOR_FRAME (50 * MILLISECOND)
// When P1 doesn't run.
#define GAP (MAJOR_FRAME - P1_WINDOW)
// The time slice of SCHED_RR, as in P1/config.xml.
#define TIME_SLICE (5 * MILLISECOND)

// The priorities: that of main(), the least and the greatest one.
#define MAIN_PRIORITY 119
#define LEAST_PRIORITY 1
#define MOST_PRIORITY 238
/*
	Those of the threads. With LOW and LOWER they run when main() waits, and
	with HIGH as soon as main() makes them ready.
*/
#define LOWER 90
#define LOW 100
#define MIDDLE 110
#define HIGH 125

/*
	The mutexes. The first ones have no priority ceiling. The ceiling of
	CEILING_LOW is higher than HIGH.
*/
#define MUTEXES 5
#define PLAIN 0
#define PLAIN_2 1
#define CEILING_LOW 2
#define CEILING_HIGH 3
#define CEILING_MAIN 4
#define LOW_CEILING 130
#define HIGH_CEILING 150
#define NEW_CEILING 160
// The semaphores without a name.
#define SEMAPHORES 2

// What a wrong object is filled with.
#define FILL 0xa5
// The steps of a thread, and the log of all, as texts.
#define STEPS_BYTES 16
#define LOG_BYTES 160

/*
	A thread that main() lets do something. It does the steps of a text, one
	after the other, and writes each one into the log, with its letter
	before it and, if the function has failed, the name of the error behind
	it ("Al Bl:EDEADLK"):

	  0 to 9  chooses the object for the next steps; not in the log
	  l       pthread_mutex_lock()
	  t       pthread_mutex_trylock()
	  m       pthread_mutex_timedlock(), with the time limit
	  u       pthread_mutex_unlock()
	  c       pthread_mutex_setprioceiling(), with NEW_CEILING
	  w       sem_wait()
	  v       sem_trywait()
	  x       sem_timedwait(), with the time limit
	  y       sem_clockwait() with CLOCK_MONOTONIC, with the time limit
	  p       sem_post()
	  a       pthread_cond_wait(), with the mutex
	  h       pthread_cond_timedwait(), with the mutex and the time limit
	  g       pthread_cond_signal()
	  b       pthread_cond_broadcast()
	  n       only shows that the thread runs
	  s       suspends itself until main() resumes it; not in the log
	  r       runs until main() sets run_stop; not in the log
	  k       does the same, but locks and unlocks the mutex all the time
*/
typedef struct {
    pthread_t id;
    char letter;
    char steps[STEPS_BYTES];
    /*
	The time limit, of CLOCK_REALTIME but for the step y and for a condition
	variable with another clock, and when the last step was done
	(CLOCK_REALTIME).
    */
    struct timespec limit;
    volatile int64_t done_at;
    // How often it has begun to run after another thread, and when first.
    volatile int32_t turns;
    volatile int64_t begun_at;
} worker_t;

extern pthread_mutex_t mutexes[MUTEXES];
extern sem_t semaphores[SEMAPHORES];
// The condition variable for each mutex.
extern pthread_cond_t conditions[MUTEXES];
extern volatile bool run_stop;
extern int32_t fails;

// Checks a number, and prints the result.
void check(const char *name, int64_t got, int64_t want);

// Whether two objects of a size have the same bytes.
bool is_same(const void *a, const void *b, size_t size);

// Checks the log of all threads, and empties it.
void check_log(const char *name, const char *want);

// Creates the threads. They wait.
void create_workers(void);

// Returns the thread with a letter, 'A' to 'F'.
worker_t *worker_of(char letter);

// Returns the number that the services of ARINC 653 have for a thread.
PROCESS_ID_TYPE process_of(pthread_t thread);

// Lets a thread, which waits, do steps, with a policy and a priority.
void start(char letter, int policy, int priority, const char *steps);

// Lets a thread go on that has suspended itself (step s).
void go_on(char letter);

// Lets the threads of lower priorities run for a whole schedule.
void settle(void);

// Does the steps of a text, as a thread.
void follow(worker_t *me);

// Returns the time of CLOCK_REALTIME in nanoseconds.
int64_t now(void);

// Returns a time of CLOCK_REALTIME in some nanoseconds.
struct timespec in(int64_t delay);

// Returns a time of CLOCK_MONOTONIC in some nanoseconds.
struct timespec in_monotonic(int64_t delay);

// Runs, without waiting, until a time of CLOCK_REALTIME has passed.
void run_until(const struct timespec *limit);

// Returns the priority with which a thread runs, as the kernel says.
int32_t priority_of(pthread_t thread);

// The checks of the mutexes.
void test_mutexes(void);

// The checks of the mutexes with a priority ceiling.
void test_ceilings(void);

// The checks of the semaphores, without and with a name.
void test_semaphores(void);

// The checks of the condition variables.
void test_conditions(void);

#endif // SYNC_H
