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
 *
 * Modified by Kirill Brazhnikov, 2026-12-31: the ceiling of a mutex can
 * change.
 */

/*
	The checks of the mutexes with a priority ceiling: with which priority
	their owner runs, and its place among the other threads.

	MISRA C:2025 Rule 11.1 deviation (this file): ARINC 653 takes the
	function of a process as a SYSTEM_ADDRESS_TYPE.
*/

#include <errno.h>
#include <pthread.h>
#include <sched.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <arinc653/error.h>
#include <arinc653/process.h>
#include <arinc653/time.h>
#include "sync.h"

#define STACK_BYTES 8192
// A priority between the ceilings.
#define BETWEEN 140
/*
	For how many schedules two threads share the processor, and how often
	each of them has to run at least: only a time slice lets the other one
	run. The slices are 5 ms long.
*/
#define SLICE_FRAMES 10
#define LEAST_TURNS 10
/*
	How often main() suspends a thread that locks and unlocks a mutex all
	the time, and how long the thread runs in between: a little longer each
	time, so that it is somewhere else.
*/
#define SUSPENSIONS 400
#define SUSPENSION_TIME (MILLISECOND / 10)
#define SUSPENSION_STEP 700

static worker_t handler_worker = { .letter = 'H', .steps = "0lmt2lt1lu" };
static worker_t process_worker = { .letter = 'P', .steps = "2ltmc0lu" };

// Creates a mutex with a priority ceiling.
static void create(int32_t number, int ceiling)
{
    pthread_mutexattr_t attr;

    (void) pthread_mutexattr_init(&attr);
    (void) pthread_mutexattr_setprotocol(&attr, PTHREAD_PRIO_PROTECT);
    (void) pthread_mutexattr_setprioceiling(&attr, ceiling);
    check("SRQ_LIBC_PTHREAD_032: a mutex with a priority ceiling",
          pthread_mutex_init(&mutexes[number], &attr), 0);
}

static void lock(int32_t number)
{
    check("  pthread_mutex_lock()", pthread_mutex_lock(&mutexes[number]), 0);
}

static void unlock(int32_t number)
{
    check("  pthread_mutex_unlock()", pthread_mutex_unlock(&mutexes[number]),
          0);
}

// Checks with which priority main() runs, and which one it has itself.
static void check_priority(const char *name, int32_t running, int own)
{
    struct sched_param param = { .sched_priority = 0 };
    int policy = 0;

    check(name, priority_of(pthread_self()), running);
    (void) pthread_getschedparam(pthread_self(), &policy, &param);
    check("  its own priority", param.sched_priority, own);
}

static void set_main(int priority)
{
    check("  pthread_setschedprio() of main()",
          pthread_setschedprio(pthread_self(), priority), 0);
}

static void set_main_param(int policy, int priority)
{
    const struct sched_param param = { .sched_priority = priority };

    check("  pthread_setschedparam() of main()",
          pthread_setschedparam(pthread_self(), policy, &param), 0);
}

static void test_priority(void)
{
    const struct timespec limit = in(SECOND);
    pthread_mutex_t copy;

    lock(CEILING_LOW);
    check_priority("SRQ_LIBC_PTHREAD_039: the priority ceiling", LOW_CEILING,
                   MAIN_PRIORITY);
    check("SRQ_LIBC_PTHREAD_032: pthread_mutex_init(), main() owns it",
          pthread_mutex_init(&mutexes[CEILING_LOW], NULL), EBUSY);
    lock(CEILING_HIGH);
    check_priority("SRQ_LIBC_PTHREAD_039: the highest of two ceilings",
                   HIGH_CEILING, MAIN_PRIORITY);
    check("SRQ_LIBC_PTHREAD_032: the first one is still in use",
          pthread_mutex_init(&mutexes[CEILING_LOW], NULL), EBUSY);
    unlock(CEILING_LOW);
    check_priority("  it unlocks the one with the lower ceiling",
                   HIGH_CEILING, MAIN_PRIORITY);
    unlock(CEILING_HIGH);
    check_priority("SRQ_LIBC_PTHREAD_039: its own priority again",
                   MAIN_PRIORITY, MAIN_PRIORITY);
    lock(CEILING_HIGH);
    lock(CEILING_LOW);
    check_priority("SRQ_LIBC_PTHREAD_039: the second ceiling is lower",
                   HIGH_CEILING, MAIN_PRIORITY);
    unlock(CEILING_HIGH);
    check_priority("SRQ_LIBC_PTHREAD_039: the ceiling that is left",
                   LOW_CEILING, MAIN_PRIORITY);

    // Nobody may use a copy of a mutex. It mustn't disturb the others.
    (void) memcpy(&copy, &mutexes[CEILING_LOW], sizeof(copy));
    check("a copy of a mutex", pthread_mutex_unlock(&copy), 0);
    check_priority("  the mutex itself still counts", LOW_CEILING,
                   MAIN_PRIORITY);
    unlock(CEILING_LOW);
    check_priority("  and now no longer", MAIN_PRIORITY, MAIN_PRIORITY);

    lock(CEILING_MAIN);
    check_priority("SRQ_LIBC_PTHREAD_034: a ceiling like its own priority",
                   MAIN_PRIORITY, MAIN_PRIORITY);
    unlock(CEILING_MAIN);
    set_main(BETWEEN);
    check("SRQ_LIBC_PTHREAD_034: pthread_mutex_lock(), too low a ceiling",
          pthread_mutex_lock(&mutexes[CEILING_LOW]), EINVAL);
    check("SRQ_LIBC_PTHREAD_035: pthread_mutex_trylock(), the same",
          pthread_mutex_trylock(&mutexes[CEILING_LOW]), EINVAL);
    check("SRQ_LIBC_PTHREAD_036: pthread_mutex_timedlock(), the same",
          pthread_mutex_timedlock(&mutexes[CEILING_LOW], &limit), EINVAL);
    check("  a higher ceiling",
          pthread_mutex_trylock(&mutexes[CEILING_HIGH]), 0);
    check_priority("  the priority", HIGH_CEILING, BETWEEN);
    unlock(CEILING_HIGH);
    set_main(MAIN_PRIORITY);
}

// Which threads run while main() owns a mutex, and after that.
static void test_place(void)
{
    lock(CEILING_LOW);
    start('A', SCHED_FIFO, HIGH, "n");
    check_log("SRQ_LIBC_PTHREAD_039: A can't preempt main()", "");
    unlock(CEILING_LOW);
    check_log("  now it can", "An");

    start('A', SCHED_FIFO, MAIN_PRIORITY, "n");
    lock(CEILING_LOW);
    unlock(CEILING_LOW);
    check_log("SRQ_LIBC_PTHREAD_040: main() goes on, A is behind it", "");
    (void) sched_yield();
    check_log("  sched_yield()", "An");

    // The thread that gets the mutex has the ceiling at once.
    lock(CEILING_LOW);
    start('A', SCHED_FIFO, LOW, "2lu");
    settle();
    start('B', SCHED_FIFO, HIGH, "n");
    unlock(CEILING_LOW);
    check_log("SRQ_LIBC_PTHREAD_039: A is before B with the mutex", "Al Bn");
    settle();
    check_log("  without it, it runs when main() waits", "Au");
}

// The priority of a thread changes while a ceiling raises it.
static void test_changes(void)
{
    struct sched_param param = { .sched_priority = MIDDLE };
    const worker_t *a = worker_of('A');
    int policy = 0;

    lock(CEILING_LOW);
    // B has the same priority as main() now, and is ready behind it.
    start('B', SCHED_FIFO, LOW_CEILING, "n");
    set_main(LOW);
    check_priority("SRQ_LIBC_PTHREAD_041: a lower priority of its own",
                   LOW_CEILING, LOW);
    set_main(HIGH);
    check_priority("SRQ_LIBC_PTHREAD_041: a higher one, below the ceiling",
                   LOW_CEILING, HIGH);
    set_main_param(SCHED_FIFO, MIDDLE);
    check_priority("SRQ_LIBC_PTHREAD_041: pthread_setschedparam()",
                   LOW_CEILING, MIDDLE);
    check_log("  main() has kept its place", "");
    set_main_param(SCHED_FIFO, LOW_CEILING);
    check_priority("SRQ_LIBC_PTHREAD_041: a priority like the ceiling",
                   LOW_CEILING, LOW_CEILING);
    check_log("  main() has kept its place", "");
    set_main_param(SCHED_RR, MIDDLE);
    check_log("SRQ_LIBC_PTHREAD_041: a time slice, which only begins", "");
    set_main_param(SCHED_FIFO, MIDDLE);
    set_main_param(SCHED_FIFO, BETWEEN);
    check_priority("SRQ_LIBC_PTHREAD_041: a priority above the ceiling",
                   BETWEEN, BETWEEN);
    set_main_param(SCHED_FIFO, MIDDLE);
    check_priority("SRQ_LIBC_PTHREAD_041: and back below it", LOW_CEILING,
                   MIDDLE);
    check_log("  main() is before B", "");
    set_main(BETWEEN);
    check_priority("SRQ_LIBC_PTHREAD_041: pthread_setschedprio() above it",
                   BETWEEN, BETWEEN);
    unlock(CEILING_LOW);
    check_priority("  the priority stays", BETWEEN, BETWEEN);
    set_main(MAIN_PRIORITY);
    check_log("  B runs", "Bn");

    // The same for a thread that main() changes.
    start('A', SCHED_FIFO, LOW, "2lsu");
    settle();
    check_log("  A owns the mutex", "Al");
    check("SRQ_LIBC_PTHREAD_039: its priority", priority_of(a->id),
          LOW_CEILING);
    check("  pthread_setschedparam()",
          pthread_setschedparam(a->id, SCHED_RR, &param), 0);
    check("SRQ_LIBC_PTHREAD_041: it runs with the ceiling",
          priority_of(a->id), LOW_CEILING);
    (void) pthread_getschedparam(a->id, &policy, &param);
    check("  its own policy", policy, SCHED_RR);
    check("  its own priority", param.sched_priority, MIDDLE);
    go_on('A');
    settle();
    check_log("  A unlocks the mutex", "Au");
    check("SRQ_LIBC_PTHREAD_041: its new priority", priority_of(a->id),
          MIDDLE);
}

// Lets a thread and B run for some schedules, and stops them.
static void share(char letter)
{
    RETURN_CODE_TYPE ret;

    TIMED_WAIT(SLICE_FRAMES * MAJOR_FRAME, &ret);
    run_stop = true;
    settle();
    run_stop = false;
    (void) printf("     %c has begun to run %d times, B %d times\n", letter,
                  (int) worker_of(letter)->turns, (int) worker_of('B')->turns);
}

static void test_slices(void)
{
    struct sched_param param = { .sched_priority = LOW };
    const worker_t *a = worker_of('A');
    const worker_t *b = worker_of('B');
    const worker_t *f = worker_of('F');

    start('A', SCHED_RR, LOW, "2k");
    start('B', SCHED_RR, LOW, "r");
    share('A');
    check("SRQ_JET_THR_031: A locks a mutex all the time, but B runs, too",
          (a->turns >= LEAST_TURNS) && (b->turns >= LEAST_TURNS), true);

    // The policy of A changes while the ceiling raises it.
    start('A', SCHED_RR, LOW, "2lsur");
    settle();
    check("  pthread_setschedparam()",
          pthread_setschedparam(a->id, SCHED_FIFO, &param), 0);
    go_on('A');
    start('B', SCHED_RR, LOW, "r");
    share('A');
    check("SRQ_LIBC_PTHREAD_041: no time slices any more: A has run",
          a->turns, 1);
    check("  and B hasn't", b->turns, 0);
    // F has never had time slices.
    start('F', SCHED_FIFO, LOW, "2lsur");
    settle();
    check("  pthread_setschedparam()",
          pthread_setschedparam(f->id, SCHED_RR, &param), 0);
    go_on('F');
    start('B', SCHED_RR, LOW, "r");
    share('F');
    check("SRQ_LIBC_PTHREAD_041: time slices from now on",
          (f->turns >= LEAST_TURNS) && (b->turns >= LEAST_TURNS), true);
    check("SRQ_JET_THR_026: the first one is as long as the others",
          (b->begun_at - f->begun_at) >= (TIME_SLICE - MILLISECOND), true);
    check_log("  the log", "Al Au Fl Fu");
}

/*
	main() suspends A again and again, wherever it is. If it is in the
	middle of pthread_mutex_lock(), it still has to come to its end when
	main() calls a function that uses the same data.
*/
static void test_suspended(void)
{
    const pthread_t a = worker_of('A')->id;
    struct sched_param param = { .sched_priority = 0 };
    RETURN_CODE_TYPE ret;
    int32_t raised = 0;
    int32_t normal = 0;
    int policy = 0;

    start('A', SCHED_FIFO, LOW, "2k");
    for (int32_t i = 0; i < SUSPENSIONS; i++) {
        int32_t priority;

        TIMED_WAIT(SUSPENSION_TIME + (i * SUSPENSION_STEP), &ret);
        SUSPEND(process_of(a), &ret);
        (void) pthread_getschedparam(a, &policy, &param);
        priority = priority_of(a);
        if (param.sched_priority != LOW) {
            // Neither of both counters.
        } else if (priority == LOW_CEILING) {
            raised++;
        } else if (priority == LOW) {
            normal++;
        } else {
            // Neither of both counters.
        }
        RESUME(process_of(a), &ret);
    }
    run_stop = true;
    settle();
    run_stop = false;
    (void) printf("     it had the priority 130 %d times, 100 %d times\n",
                  (int) raised, (int) normal);
    check("SRQ_LIBC_PTHREAD_039: a thread that is suspended all the time",
          raised + normal, SUSPENSIONS);
    check("  sometimes in the middle of pthread_mutex_lock()", raised > 0,
          true);
    check("  it has its own priority at the end", priority_of(a), LOW);
    check("  nobody owns the mutex",
          pthread_mutex_trylock(&mutexes[CEILING_LOW]), 0);
    unlock(CEILING_LOW);
}

/*
	main() interrupts A again and again, and calls a function that uses the
	same data. If A is in the middle of pthread_mutex_lock() then, it goes
	on in place of main(), and gets the ceiling. So it is before main() from
	then on, and main() never finds it with this priority.
*/
static void test_interrupted(void)
{
    const pthread_t a = worker_of('A')->id;
    struct sched_param param;
    RETURN_CODE_TYPE ret;
    int32_t raised = 0;
    int policy;

    start('A', SCHED_FIFO, LOW, "2k");
    for (int32_t i = 0; i < SUSPENSIONS; i++) {
        TIMED_WAIT(SUSPENSION_TIME + (i * SUSPENSION_STEP), &ret);
        (void) pthread_getschedparam(a, &policy, &param);
        if (priority_of(a) != LOW) {
            raised++;
        }
    }
    run_stop = true;
    settle();
    run_stop = false;
    check("SRQ_LIBC_PTHREAD_039: main() never runs while A has the ceiling",
          raised, 0);
}

static void check_ceiling(const char *name, int32_t number, int want)
{
    int ceiling = 0;

    check(name, pthread_mutex_getprioceiling(&mutexes[number], &ceiling), 0);
    check("  the ceiling", ceiling, want);
}

// Checks that a mutex can't get a ceiling, and that nothing is stored.
static void check_no_ceiling(const char *name, pthread_mutex_t *mutex,
                             int ceiling, int error)
{
    int old_ceiling = 0;

    check(name, pthread_mutex_setprioceiling(mutex, ceiling, &old_ceiling),
          error);
    check("  nothing is stored", old_ceiling, 0);
}

// pthread_mutex_getprioceiling() and pthread_mutex_setprioceiling().
static void test_change(void)
{
    pthread_mutex_t *mutex = &mutexes[CEILING_LOW];
    pthread_mutex_t none;
    int ceiling = 0;

    (void) memset(&none, FILL, sizeof(none));
    check("SRQ_LIBC_PTHREAD_044: an object that isn't initialized",
          pthread_mutex_getprioceiling(&none, &ceiling), EINVAL);
    check("SRQ_LIBC_PTHREAD_044: a mutex without a ceiling",
          pthread_mutex_getprioceiling(&mutexes[PLAIN], &ceiling), EINVAL);
    check("  nothing is stored", ceiling, 0);
    check_no_ceiling("SRQ_LIBC_PTHREAD_044: the same for a change", &none,
                     HIGH, EINVAL);
    check_no_ceiling("  a mutex without a ceiling", &mutexes[PLAIN], HIGH,
                     EINVAL);
    check_ceiling("SRQ_LIBC_PTHREAD_044: pthread_mutex_getprioceiling()",
                  CEILING_LOW, LOW_CEILING);
    check_no_ceiling("SRQ_LIBC_PTHREAD_044: a ceiling that is too low", mutex,
                     LEAST_PRIORITY - 1, EINVAL);
    check_no_ceiling("  one that is too high", mutex, MOST_PRIORITY + 1,
                     EINVAL);
    check_ceiling("  the ceiling is as before", CEILING_LOW, LOW_CEILING);

    check("SRQ_LIBC_PTHREAD_044: pthread_mutex_setprioceiling()",
          pthread_mutex_setprioceiling(mutex, HIGH_CEILING, &ceiling), 0);
    check("  the old one", ceiling, LOW_CEILING);
    check_ceiling("  the new one", CEILING_LOW, HIGH_CEILING);
    check_priority("  main() has its own priority", MAIN_PRIORITY,
                   MAIN_PRIORITY);
    lock(CEILING_LOW);
    check_priority("SRQ_LIBC_PTHREAD_039: the new ceiling counts",
                   HIGH_CEILING, MAIN_PRIORITY);
    check_no_ceiling("SRQ_LIBC_PTHREAD_044: main() owns the mutex", mutex,
                     HIGH, EDEADLK);
    check_ceiling("  the ceiling is as before", CEILING_LOW, HIGH_CEILING);
    unlock(CEILING_LOW);
    check("  the highest ceiling",
          pthread_mutex_setprioceiling(mutex, MOST_PRIORITY, &ceiling), 0);
    check("  back to the first one",
          pthread_mutex_setprioceiling(mutex, LOW_CEILING, &ceiling), 0);
    check("  the old one", ceiling, MOST_PRIORITY);

    set_main(BETWEEN);
    check_no_ceiling("SRQ_LIBC_PTHREAD_044: main() is above the ceiling",
                     mutex, HIGH_CEILING, EINVAL);
    set_main(MAIN_PRIORITY);
    check_ceiling("  the ceiling is as before", CEILING_LOW, LOW_CEILING);

    // B waits for the mutex, and C for the one that B gives back.
    start('A', SCHED_FIFO, HIGH, "2lsu");
    start('B', SCHED_FIFO, HIGH, "2c");
    check_log("SRQ_LIBC_PTHREAD_044: it waits as long as A owns the mutex",
              "Al");
    check_ceiling("  the ceiling is as before", CEILING_LOW, LOW_CEILING);
    start('C', SCHED_FIFO, HIGH, "2lsu");
    go_on('A');
    settle();
    // Each one goes on with the ceiling as soon as it owns the mutex.
    check_log("  A gives it to B, which changes it and gives it to C",
              "Cl Bc Au");
    check_ceiling("  the ceiling is the new one", CEILING_LOW, NEW_CEILING);
    check("SRQ_LIBC_PTHREAD_039: C runs with it",
          priority_of(worker_of('C')->id), NEW_CEILING);
    check("  B has its own priority", priority_of(worker_of('B')->id), HIGH);
    go_on('C');
    settle();
    check_log("  C unlocks it", "Cu");
    check("  back to the first ceiling",
          pthread_mutex_setprioceiling(mutex, LOW_CEILING, &ceiling), 0);
}

static void error_handler(void)
{
    ERROR_STATUS_TYPE status;
    RETURN_CODE_TYPE ret = NO_ERROR;

    follow(&handler_worker);
    while (ret == NO_ERROR) {
        GET_ERROR_STATUS(&status, &ret);
    }
    STOP_SELF();
}

static void process(void)
{
    follow(&process_worker);
    STOP_SELF();
}

// The error handler and a process of ARINC 653 aren't threads of POSIX.
static void test_processes(void)
{
    static const APEX_BYTE message[] = "an error for the error handler";
    PROCESS_ATTRIBUTE_TYPE attrs = {
        .NAME = "PROCESS",
        .PERIOD = INFINITE_TIME_VALUE,
        .TIME_CAPACITY = INFINITE_TIME_VALUE,
        .STACK_SIZE = STACK_BYTES,
        .BASE_PRIORITY = LOW,
        .DEADLINE = SOFT,
        .ENTRY_POINT = (SYSTEM_ADDRESS_TYPE) process,
    };
    PROCESS_ID_TYPE pid = 0;
    RETURN_CODE_TYPE ret;

    lock(PLAIN);
    CREATE_ERROR_HANDLER((SYSTEM_ADDRESS_TYPE) error_handler, STACK_BYTES,
                         &ret);
    check("CREATE_ERROR_HANDLER()", (int64_t) ret, (int64_t) NO_ERROR);
    handler_worker.limit = in(SECOND);
    RAISE_APPLICATION_ERROR(APPLICATION_ERROR, message,
                            (ERROR_MESSAGE_SIZE_TYPE) sizeof(message), &ret);
    check("RAISE_APPLICATION_ERROR()", (int64_t) ret, (int64_t) NO_ERROR);
    check_log("SRQ_LIBC_PTHREAD_042: the error handler, which never waits",
              "Hl:EDEADLK Hm:EDEADLK Ht:EBUSY Hl:EINVAL Ht:EINVAL Hl Hu");

    CREATE_PROCESS(&attrs, &pid, &ret);
    check("CREATE_PROCESS()", (int64_t) ret, (int64_t) NO_ERROR);
    process_worker.limit = in(SECOND);
    START(pid, &ret);
    check("START()", (int64_t) ret, (int64_t) NO_ERROR);
    settle();
    check_log("SRQ_LIBC_PTHREAD_042: a process, a mutex with a ceiling",
              "Pl:EINVAL Pt:EINVAL Pm:EINVAL Pc:EINVAL");
    unlock(PLAIN);
    settle();
    check_log("  one without a ceiling", "Pl Pu");
}

// A thread that nobody raises, whatever happens to the one that creates it.
static void *nothing(void *arg)
{
    return arg;
}

static void test_inherited(void)
{
    struct sched_param param = { .sched_priority = 0 };
    pthread_t id = PTHREAD_NULL;
    int policy = 0;

    lock(CEILING_LOW);
    check("pthread_create() while a ceiling raises main()",
          pthread_create(&id, NULL, nothing, NULL), 0);
    (void) pthread_getschedparam(id, &policy, &param);
    check("SRQ_LIBC_PTHREAD_013: the thread inherits its own priority",
          param.sched_priority, MAIN_PRIORITY);
    check("  it runs with this priority", priority_of(id), MAIN_PRIORITY);
    unlock(CEILING_LOW);
}

void test_ceilings(void)
{
    create(CEILING_LOW, LOW_CEILING);
    create(CEILING_HIGH, HIGH_CEILING);
    create(CEILING_MAIN, MAIN_PRIORITY);
    test_priority();
    test_place();
    test_changes();
    test_change();
    test_slices();
    test_suspended();
    test_interrupted();
    test_processes();
    test_inherited();
}
