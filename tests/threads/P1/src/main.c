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
	Test of the two environments, partition P1: a POSIX partition
	(Environment="POSIX" in config.xml). Its main() is a thread, which runs in
	NORMAL mode and tests, one after the other:

	  main() itself, its arguments and its stack: config.xml gives it 16 KiB
	  the attributes of threads (pthread_attr_...())
	  threads: pthread_create(), pthread_self(), pthread_equal()
	  pthread_once()
	  the processor time of threads: pthread_getcpuclockid()
	  the services of ARINC 653 that create something, which such a partition
	  may call in NORMAL mode, too

	These are the processes that the services of ARINC 653 create:

	  HIGH      has a higher priority than main(): it runs as soon as main()
	            starts it. It isn't a thread of pthread_create(), so a thread
	            can't inherit its priority
	  LOW       has a lower one: it runs when main() waits
	  PERIODIC  runs in several periods
	  BIG       has a stack of 32 KiB
	  OWN       has a stack in an array of the application, which only the
	            kernel's own service can give it: ARINC 653 can't
	  ports     a queue and a sampling channel, with both ends in P1
	  error handler
	            gets an application error

	Then two processes create at the same time. CREATOR wakes up again and
	again, and creates a process each time. LOSER, with a low priority, tries
	all the time to create one with the name LOW, which is in use. The kernel
	writes the attributes of a new process into a free place before it knows
	whether all is right. So if CREATOR could interrupt LOSER in the middle of
	that, LOSER would go on writing into the place that CREATOR has just taken.
	At the end, each process of CREATOR has to have its own attributes.

	After that, the memory for stacks (Stacks in config.xml) and the places for
	processes (<Threads>) are used up, and pthread_create() has to say so.

	At last, main() returns. The partition must then write what is still in
	the buffer of stdout, the line with "DONE", and stop all its threads: one
	of them would write a line with "FAIL" a little later. P2 waits so long
	before it ends the test.
*/

/*
	MISRA C:2025 Rule 11.1 deviation (this file): ARINC 653 takes the
	function of a process as a SYSTEM_ADDRESS_TYPE.

	MISRA C:2025 Rule 21.10 deviation (this file): it reads the clocks of
	<time.h>.

	MISRA C:2025 Rule 21.12 deviation (this file): it checks that a thread
	starts with the floating-point environment of the one that creates it.
*/

#include <fenv.h>
#include <limits.h>
#include <pthread.h>
#include <sched.h>
#include <stdalign.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <time.h>
#include <errno.h>
#include <arinc653/types.h>
#include <arinc653/partition.h>
#include <arinc653/process.h>
#include <arinc653/time.h>
#include <arinc653/queueing.h>
#include <arinc653/sampling.h>
#include <arinc653/error.h>
#include <core/syscall.h>
#include "../../threads.h"

// The stacks, in bytes. The two sizes with KIB are those of config.xml.
#define KIB 1024U
#define MAIN_STACK_BYTES (16U * KIB)
#define ALL_STACKS_BYTES (193U * KIB)
#define STACK_BYTES (8U * KIB)
#define BIG_STACK_BYTES (32U * KIB)
// The stack of OWN: its last bytes aren't used, since a stack begins at a
// multiple of 16.
#define OWN_ODD_BYTES 5U
#define OWN_ALIGNMENT 16U
// What is in the array before OWN runs.
#define OWN_FILL 0xa5U
// A process that never starts doesn't use its stack.
#define SMALL_STACK_BYTES 16U
/*
	How far a variable of the first function of a process may be from the
	top of its stack.
*/
#define NEAR_BYTES (2U * KIB)

// The priorities: main() has the one in the middle of 1 to 238.
#define MAIN_PRIORITY 119
#define LEAST_PRIORITY 1
#define MOST_PRIORITY 238
#define LOSER_PRIORITY 5
#define LOW_PRIORITY 110
#define HIGH_PRIORITY 130
#define CREATOR_PRIORITY 140

// The processes of CREATOR have the priorities from RACER_PRIORITY on.
#define RACERS 60
#define RACER_PRIORITY 100
// The attributes that LOSER asks for: no other process has them.
#define WRONG_PRIORITY 77

// The largest message, and how many a queue holds, as in config.xml.
#define PORT_BYTES 8
#define PORT_MESSAGES 4
#define PORT_REFRESH (10 * SECOND)

#define PERIODS 3
// How often main() looks whether another process has finished.
#define MAX_WAITS 200

// How many functions pthread_attr_...() get attributes of the application,
// without pthread_attr_init().
#define ATTR_FUNCTIONS 11
// The largest stack: 1 GiB.
#define LARGEST_STACK_BYTES 0x40000000U
// The threads that call pthread_once() for the function that waits.
#define ONCE_THREADS 3
// A value that an object of type pthread_once_t never has.
#define ONCE_WRONG (-1)
/*
	How long the processor time is measured: ten times the window of P2 is much
	more than an emulator may be late. A thread that never waits gets the whole
	window of P1, as in config.xml.
*/
#define CPU_FRAMES 10
#define P1_WINDOW (40 * MILLISECOND)
#define CPU_TOLERANCE (CPU_FRAMES * (MAJOR_FRAME - P1_WINDOW) / 2)
/*
	The number of no thread, 2^32 - 255. If nobody looked whether it is too
	large, its clock would be CLOCK_MONOTONIC: 256, the clock of the thread 0,
	plus 2^32 - 255 is 1.
*/
#define NO_THREAD 0xffffff01U
// The name of a check that has a number.
#define NAME_BYTES 64

static volatile int32_t high_runs;
static volatile int32_t high_result;
static volatile int32_t low_runs;
static volatile int32_t periodic_runs;
static volatile int32_t errors;

/*
	The addresses of variables of processes, near the tops of their stacks.
	The stack of the first thread that main() creates begins where that of
	main() ends, and that of the error handler where that of BIG ends.
*/
static uintptr_t main_variable;
static uintptr_t big_variable;
static uintptr_t handler_variable;

static alignas(OWN_ALIGNMENT) uint8_t own_stack[STACK_BYTES];
static uintptr_t own_variable;
// The stack of the last thread, as small as possible.
static alignas(OWN_ALIGNMENT) uint8_t last_stack[PTHREAD_STACK_MIN];

// What the thread that noted() runs has found out.
static pthread_t noted_id;
static volatile int32_t noted_runs;
static void *volatile noted_arg;
static volatile bool noted_id_is_stored;
static uintptr_t noted_variable;

// What threads have found out about their floating-point environment.
static volatile int32_t found_rounding;
static volatile int32_t found_exceptions;

// The name and the result of the thread that another thread has created.
static volatile int32_t nested_result;
static pthread_t nested_id;

// pthread_once(): a function that is fast, and one that waits.
static pthread_once_t slow_once = PTHREAD_ONCE_INIT;
static volatile int32_t fast_runs;
static volatile int32_t slow_begun;
static volatile int32_t slow_ended;
static volatile int32_t callers_ended;
static volatile int32_t callers_correct;

// The thread that runs until main() stops it.
static volatile bool spin_stop;
static volatile int32_t spin_ended;

static PROCESS_ID_TYPE racer_pid[RACERS];
static volatile int32_t racers_created;
static volatile bool creator_done;
static volatile int32_t loser_tries;
static volatile int32_t loser_other_results;

static int32_t fails;

static void check(const char *name, int64_t got, int64_t want)
{
    if (got == want) {
        (void) printf("TEST %s: PASS\n", name);
    } else {
        (void) printf("TEST %s: FAIL (got %lld, want %lld)\n", name,
                      (long long) got, (long long) want);
        fails++;
    }
}

static void check_ret(const char *name, RETURN_CODE_TYPE got,
                      RETURN_CODE_TYPE want)
{
    check(name, (int64_t) got, (int64_t) want);
}

/*
	Creates an aperiodic process, but doesn't start it.

	returns    its identifier, or 0 if there is an error: ret has it
*/
static PROCESS_ID_TYPE create(const char *name, void (*entry)(void),
                              PRIORITY_TYPE priority, STACK_SIZE_TYPE stack,
                              RETURN_CODE_TYPE *ret)
{
    PROCESS_ID_TYPE pid = 0;
    PROCESS_ATTRIBUTE_TYPE attrs = {
        .PERIOD = INFINITE_TIME_VALUE,
        .TIME_CAPACITY = INFINITE_TIME_VALUE,
        .STACK_SIZE = stack,
        .BASE_PRIORITY = priority,
        .DEADLINE = SOFT,
        .ENTRY_POINT = (SYSTEM_ADDRESS_TYPE) entry,
    };

    (void) strncpy(attrs.NAME, name, sizeof(attrs.NAME));
    CREATE_PROCESS(&attrs, &pid, ret);
    return pid;
}

/*
	Returns the number that the services of ARINC 653 have for a thread: they
	count from 1. Only a test may look into a pthread_t.
*/
static PROCESS_ID_TYPE process_of(pthread_t thread)
{
    return (PROCESS_ID_TYPE) thread.__id + 1;
}

// Waits until a counter has reached a number, but not for ever.
static void wait_for(const volatile int32_t *counter, int32_t number)
{
    RETURN_CODE_TYPE ret;
    int32_t i;

    for (i = 0; (i < MAX_WAITS) && (*counter < number); i++) {
        TIMED_WAIT(MAJOR_FRAME, &ret);
    }
}

static void *never(void *arg);

static void high(void)
{
    pthread_t id = PTHREAD_NULL;

    high_result = pthread_create(&id, NULL, never, NULL);
    high_runs++;
    STOP_SELF();
}

static void low(void)
{
    low_runs++;
    STOP_SELF();
}

static void periodic(void)
{
    RETURN_CODE_TYPE ret;

    while (periodic_runs < PERIODS) {
        periodic_runs++;
        PERIODIC_WAIT(&ret);
    }
    STOP_SELF();
}

/*
	Whether a stack has a size: the next stack has to begin so many bytes
	below it. With the size 0: whether both addresses are near each other.

	MISRA C:2025 Rule 11.4 deviation (the callers): the distance between two
	stacks is that of two addresses, which are converted to numbers.

	upper, lower    the addresses of variables near the tops of the two stacks
*/
static bool has_size(uintptr_t upper, uintptr_t lower, uintptr_t size)
{
    uintptr_t distance = upper - lower;

    return ((distance + NEAR_BYTES) > size) &&
           (distance < (size + NEAR_BYTES));
}

static void big(void)
{
    int32_t variable = 0;

    // MISRA C:2025 Rule 11.4 deviation: see has_size().
    big_variable = (uintptr_t) &variable;
    STOP_SELF();
}

static void own(void)
{
    int32_t variable = 0;

    // MISRA C:2025 Rule 11.4 deviation: see has_size().
    own_variable = (uintptr_t) &variable;
    STOP_SELF();
}

static void error_handler(void)
{
    ERROR_STATUS_TYPE status;
    RETURN_CODE_TYPE ret;

    // MISRA C:2025 Rule 11.4 deviation: see has_size().
    handler_variable = (uintptr_t) &ret;
    for (;;) {
        GET_ERROR_STATUS(&status, &ret);
        if (ret != NO_ERROR) {
            break;
        }
        errors++;
    }
    STOP_SELF();
}

// The processes of CREATOR never start.
static void racer(void)
{
    STOP_SELF();
}

static void racer_name(PROCESS_NAME_TYPE name, int32_t number)
{
    (void) snprintf(name, sizeof(PROCESS_NAME_TYPE), "racer %d", (int) number);
}

static void creator(void)
{
    PROCESS_NAME_TYPE name;
    RETURN_CODE_TYPE ret;
    int32_t i;

    for (i = 0; i < RACERS; i++) {
        TIMED_WAIT(MILLISECOND, &ret);
        racer_name(name, i);
        racer_pid[i] = create(name, racer, RACER_PRIORITY + i,
                              SMALL_STACK_BYTES, &ret);
        if (ret == NO_ERROR) {
            racers_created++;
        }
    }
    creator_done = true;
    STOP_SELF();
}

static void loser(void)
{
    RETURN_CODE_TYPE ret;

    while (!creator_done) {
        (void) create("LOW", low, WRONG_PRIORITY, STACK_BYTES, &ret);
        loser_tries++;
        if (ret != NO_ACTION) {
            loser_other_results++;
        }
    }
    STOP_SELF();
}

// ---------------------------------------------------------------------------
// The functions of the threads
// ---------------------------------------------------------------------------

// Notes what the thread sees, and ends.
static void *noted(void *arg)
{
    int32_t variable = 0;

    // MISRA C:2025 Rule 11.4 deviation: see has_size().
    noted_variable = (uintptr_t) &variable;
    noted_arg = arg;
    noted_id_is_stored = pthread_equal(noted_id, pthread_self()) != 0;
    noted_runs++;
    return arg;
}

// The function of a thread that can't be created.
static void *never(void *arg)
{
    check("this thread doesn't run", 1, 0);
    return arg;
}

// Changes its own floating-point environment after it has looked at it.
static void *environment(void *arg)
{
    found_rounding = fegetround();
    found_exceptions = fetestexcept(FE_ALL_EXCEPT);
    (void) fesetround(FE_DOWNWARD);
    (void) feclearexcept(FE_ALL_EXCEPT);
    return arg;
}

// Creates another thread.
static void *nesting(void *arg)
{
    nested_result = pthread_create(&nested_id, NULL, noted, arg);
    return arg;
}

static void fast_function(void)
{
    fast_runs++;
}

// Waits before it ends, so that other threads come in between.
static void slow_function(void)
{
    RETURN_CODE_TYPE ret;

    slow_begun++;
    TIMED_WAIT(4 * MAJOR_FRAME, &ret);
    slow_ended++;
}

// Whenever pthread_once() returns, the function has to be at its end.
static void *once_caller(void *arg)
{
    if ((pthread_once(&slow_once, slow_function) == 0) && (slow_ended == 1)) {
        callers_correct++;
    }
    callers_ended++;
    return arg;
}

// Runs without waiting until main() stops it.
static void *spin(void *arg)
{
    while (!spin_stop) {
        // Only its processor time counts.
    }
    spin_ended++;
    return arg;
}

// Runs on when main() returns: the partition has to stop it.
static void *endless(void *arg)
{
    RETURN_CODE_TYPE ret;

    TIMED_WAIT(END_FRAMES * MAJOR_FRAME, &ret);
    (void) fputs("TEST the threads stop when main() returns: FAIL\n", stderr);
    return arg;
}

// ---------------------------------------------------------------------------
// The checks of the threads
// ---------------------------------------------------------------------------

// Returns 1 if a function has refused its attributes, 0 if not.
static int32_t is_refused(int result)
{
    int32_t refused = 0;

    if (result == EINVAL) {
        refused = 1;
    }
    return refused;
}

// Every function refuses attributes that are not initialized.
static void check_not_initialized(pthread_attr_t *attr, const char *name)
{
    struct sched_param param = { .sched_priority = MAIN_PRIORITY };
    void *address = NULL;
    size_t size = 0;
    int number = 0;
    int32_t refused = 0;

    refused += is_refused(pthread_attr_destroy(attr));
    refused += is_refused(pthread_attr_getinheritsched(attr, &number));
    refused += is_refused(pthread_attr_getschedparam(attr, &param));
    refused += is_refused(pthread_attr_getschedpolicy(attr, &number));
    refused += is_refused(pthread_attr_getscope(attr, &number));
    refused += is_refused(pthread_attr_getstack(attr, &address, &size));
    refused += is_refused(
        pthread_attr_setinheritsched(attr, PTHREAD_INHERIT_SCHED));
    refused += is_refused(pthread_attr_setschedparam(attr, &param));
    refused += is_refused(pthread_attr_setschedpolicy(attr, SCHED_FIFO));
    refused += is_refused(pthread_attr_setscope(attr, PTHREAD_SCOPE_PROCESS));
    refused += is_refused(
        pthread_attr_setstack(attr, own_stack, sizeof(own_stack)));
    check(name, refused, ATTR_FUNCTIONS);
}

static void check_priority(pthread_attr_t *attr, int priority, int result,
                           int now)
{
    struct sched_param param = { .sched_priority = priority };
    char name[NAME_BYTES];

    (void) snprintf(name, sizeof(name),
                    "SRQ_LIBC_PTHREAD_014: the priority %d", priority);
    check(name, pthread_attr_setschedparam(attr, &param), result);
    param.sched_priority = 0;
    (void) pthread_attr_getschedparam(attr, &param);
    check("  pthread_attr_getschedparam()", param.sched_priority, now);
}

static void check_stack(pthread_attr_t *attr, const char *name, void *address,
                        size_t size, int result)
{
    void *found_address = NULL;
    size_t found_size = 0;

    check(name, pthread_attr_setstack(attr, address, size), result);
    (void) pthread_attr_getstack(attr, &found_address, &found_size);
    check("  pthread_attr_getstack()",
          (found_address == address) && (found_size == size), result == 0);
}

static void test_attributes(void)
{
    pthread_attr_t attr;
    struct sched_param param = { .sched_priority = 0 };
    void *address = own_stack;
    size_t size = 0;
    int number = -1;

    errno = 0;
    (void) memset(&attr, 0, sizeof(attr));
    check_not_initialized(&attr, "SRQ_LIBC_PTHREAD_018: attributes that "
                          "aren't initialized");

    check("SRQ_LIBC_PTHREAD_011: pthread_attr_init()",
          pthread_attr_init(&attr), 0);
    check("pthread_attr_getinheritsched()",
          pthread_attr_getinheritsched(&attr, &number), 0);
    check("  the default", number, PTHREAD_INHERIT_SCHED);
    number = -1;
    check("pthread_attr_getschedpolicy()",
          pthread_attr_getschedpolicy(&attr, &number), 0);
    check("  the default", number, SCHED_FIFO);
    number = -1;
    check("pthread_attr_getscope()", pthread_attr_getscope(&attr, &number), 0);
    check("  the default", number, PTHREAD_SCOPE_PROCESS);
    check("pthread_attr_getschedparam()",
          pthread_attr_getschedparam(&attr, &param), 0);
    check("  the default", param.sched_priority, MAIN_PRIORITY);
    check("pthread_attr_getstack()",
          pthread_attr_getstack(&attr, &address, &size), 0);
    check("  the default address", address == NULL, true);
    check("  the default size", (int64_t) size, (int64_t) STACK_BYTES);

    check("SRQ_LIBC_PTHREAD_013: PTHREAD_EXPLICIT_SCHED",
          pthread_attr_setinheritsched(&attr, PTHREAD_EXPLICIT_SCHED), 0);
    (void) pthread_attr_getinheritsched(&attr, &number);
    check("  pthread_attr_getinheritsched()", number, PTHREAD_EXPLICIT_SCHED);
    check("SRQ_LIBC_PTHREAD_013: another value",
          pthread_attr_setinheritsched(&attr, PTHREAD_EXPLICIT_SCHED + 1),
          ENOTSUP);
    (void) pthread_attr_getinheritsched(&attr, &number);
    check("  pthread_attr_getinheritsched()", number, PTHREAD_EXPLICIT_SCHED);
    check("SRQ_LIBC_PTHREAD_013: PTHREAD_INHERIT_SCHED",
          pthread_attr_setinheritsched(&attr, PTHREAD_INHERIT_SCHED), 0);
    (void) pthread_attr_getinheritsched(&attr, &number);
    check("  pthread_attr_getinheritsched()", number, PTHREAD_INHERIT_SCHED);

    check_priority(&attr, LEAST_PRIORITY, 0, LEAST_PRIORITY);
    check_priority(&attr, MOST_PRIORITY, 0, MOST_PRIORITY);
    check_priority(&attr, LEAST_PRIORITY - 1, ENOTSUP, MOST_PRIORITY);
    check_priority(&attr, MOST_PRIORITY + 1, ENOTSUP, MOST_PRIORITY);

    check("SRQ_LIBC_PTHREAD_015: SCHED_OTHER",
          pthread_attr_setschedpolicy(&attr, SCHED_OTHER), 0);
    (void) pthread_attr_getschedpolicy(&attr, &number);
    check("  pthread_attr_getschedpolicy()", number, SCHED_OTHER);
    check("SRQ_LIBC_PTHREAD_015: SCHED_FIFO",
          pthread_attr_setschedpolicy(&attr, SCHED_FIFO), 0);
    check("SRQ_LIBC_PTHREAD_015: SCHED_RR",
          pthread_attr_setschedpolicy(&attr, SCHED_RR), ENOTSUP);
    (void) pthread_attr_getschedpolicy(&attr, &number);
    check("  pthread_attr_getschedpolicy()", number, SCHED_FIFO);
    check("SRQ_LIBC_PTHREAD_016: PTHREAD_SCOPE_PROCESS",
          pthread_attr_setscope(&attr, PTHREAD_SCOPE_PROCESS), 0);
    check("SRQ_LIBC_PTHREAD_016: PTHREAD_SCOPE_SYSTEM",
          pthread_attr_setscope(&attr, PTHREAD_SCOPE_SYSTEM), ENOTSUP);
    (void) pthread_attr_getscope(&attr, &number);
    check("  pthread_attr_getscope()", number, PTHREAD_SCOPE_PROCESS);

    check_stack(&attr, "SRQ_LIBC_PTHREAD_017: a stack", own_stack,
                sizeof(own_stack), 0);
    check_stack(&attr, "SRQ_LIBC_PTHREAD_017: the smallest stack", own_stack,
                PTHREAD_STACK_MIN, 0);
    check_stack(&attr, "SRQ_LIBC_PTHREAD_017: a stack that is too small",
                own_stack, (size_t) PTHREAD_STACK_MIN - OWN_ALIGNMENT, EINVAL);
    check_stack(&attr, "SRQ_LIBC_PTHREAD_017: a stack of 1 GiB", own_stack,
                LARGEST_STACK_BYTES, 0);
    check_stack(&attr, "SRQ_LIBC_PTHREAD_017: a stack of more", own_stack,
                LARGEST_STACK_BYTES + OWN_ALIGNMENT, EINVAL);
    check_stack(&attr, "SRQ_LIBC_PTHREAD_017: a size that isn't a multiple",
                own_stack, STACK_BYTES - 1U, EINVAL);
    check_stack(&attr, "SRQ_LIBC_PTHREAD_017: an odd address", &own_stack[1],
                PTHREAD_STACK_MIN, EINVAL);
    check_stack(&attr, "SRQ_LIBC_PTHREAD_017: no address", NULL, STACK_BYTES,
                EINVAL);

    check("SRQ_LIBC_PTHREAD_012: pthread_attr_destroy()",
          pthread_attr_destroy(&attr), 0);
    check_not_initialized(&attr, "SRQ_LIBC_PTHREAD_018: attributes that are "
                          "destroyed");
    check("HLRQ_LIBC_PTHREAD_CREATE_PTHREAD_CREATE_06: pthread_create() "
          "with them", pthread_create(&noted_id, &attr, never, NULL), EINVAL);
    check("SRQ_LIBC_PTHREAD_018: errno is as it was", errno, 0);
}

/*
	Creates a thread that runs noted(), waits until it has run, and checks what
	it has noted. A thread of a higher priority has to run before
	pthread_create() returns, any other one after that.
*/
static void check_thread(const char *name, const pthread_attr_t *attr,
                         PRIORITY_TYPE priority)
{
    PROCESS_STATUS_TYPE status;
    RETURN_CODE_TYPE ret;
    int32_t before = noted_runs;
    bool at_once = priority > MAIN_PRIORITY;

    noted_id = PTHREAD_NULL;
    noted_arg = NULL;
    noted_id_is_stored = false;
    check(name, pthread_create(&noted_id, attr, noted, &before), 0);
    check("  it has run by now", noted_runs != before, at_once);
    wait_for(&noted_runs, before + 1);
    check("  it runs once", noted_runs - before, 1);
    check("  it gets its argument", noted_arg == &before, true);
    check("  its ID is stored before it runs", noted_id_is_stored, true);
    check("  its ID is another one than that of main()",
          pthread_equal(noted_id, pthread_self()), 0);
    GET_PROCESS_STATUS(process_of(noted_id), &status, &ret);
    check_ret("  GET_PROCESS_STATUS()", ret, NO_ERROR);
    check("  its priority", status.ATTRIBUTES.BASE_PRIORITY, priority);
    check("  it has ended", (int64_t) status.PROCESS_STATE,
          (int64_t) DORMANT);
}

static void test_threads(void)
{
    struct sched_param param = { .sched_priority = HIGH_PRIORITY };
    pthread_attr_t attr;
    PROCESS_STATUS_TYPE status;
    PROCESS_ID_TYPE pid = 0;
    PROCESS_NAME_TYPE name;
    RETURN_CODE_TYPE ret;
    pthread_t id = PTHREAD_NULL;
    // MISRA C:2025 Rule 11.4 deviation: see has_size().
    const uintptr_t start = (uintptr_t) own_stack;

    check_thread("SRQ_LIBC_PTHREAD_005: pthread_create()", NULL,
                 MAIN_PRIORITY);
    GET_PROCESS_STATUS(process_of(noted_id), &status, &ret);
    check("SRQ_LIBC_PTHREAD_019: its name",
          strcmp(status.ATTRIBUTES.NAME, "pthread 1.1"), 0);
    check("  the size of its stack", (int64_t) status.ATTRIBUTES.STACK_SIZE,
          (int64_t) STACK_BYTES);
    check("SRQ_LIBC_PTHREAD_003: main() has a stack of 16 KiB",
          has_size(main_variable, noted_variable, MAIN_STACK_BYTES), true);

    (void) pthread_attr_init(&attr);
    (void) pthread_attr_setschedparam(&attr, &param);
    check_thread("HLRQ_LIBC_PTHREAD_CREATE_PTHREAD_CREATE_02: the priority "
                 "of main()", &attr, MAIN_PRIORITY);
    (void) pthread_attr_setinheritsched(&attr, PTHREAD_EXPLICIT_SCHED);
    check_thread("HLRQ_LIBC_PTHREAD_CREATE_PTHREAD_CREATE_03: a higher "
                 "priority", &attr, HIGH_PRIORITY);
    (void) pthread_attr_setstack(&attr, own_stack, sizeof(own_stack));
    check_thread("HLRQ_LIBC_PTHREAD_CREATE_PTHREAD_CREATE_04: a stack of the "
                 "application", &attr, HIGH_PRIORITY);
    check("  the thread has run there", (noted_variable > start) &&
          (noted_variable < (start + STACK_BYTES)), true);
    /*
	MISRA C:2025 Rule 11.6 deviation: an address that the partition may not
	write to.
    */
    (void) pthread_attr_setstack(&attr, (void *) (uintptr_t) STACK_BYTES,
                                 STACK_BYTES);
    check("HLRQ_LIBC_PTHREAD_CREATE_PTHREAD_CREATE_07: a stack outside the "
          "partition", pthread_create(&id, &attr, never, NULL), EINVAL);

    check("a thread that creates another one",
          pthread_create(&id, NULL, nesting, NULL), 0);
    wait_for(&noted_runs, noted_runs + 1);
    check("  its pthread_create()", nested_result, 0);
    (void) snprintf(name, sizeof(name), "pthread %u.1", id.__id);
    GET_PROCESS_ID(name, &pid, &ret);
    check_ret("SRQ_LIBC_PTHREAD_019: the name of the other one", ret,
              NO_ERROR);
    check("  it is that of the new thread", pid, process_of(nested_id));

    check("SRQ_LIBC_PTHREAD_009: pthread_equal() of the same IDs",
          pthread_equal(id, id), 1);
    check("SRQ_LIBC_PTHREAD_009: pthread_equal() of two IDs",
          pthread_equal(id, nested_id), 0);
    check("SRQ_LIBC_PTHREAD_009: PTHREAD_NULL isn't the ID of a thread",
          pthread_equal(PTHREAD_NULL, pthread_self()), 0);
    check("SRQ_LIBC_PTHREAD_009: PTHREAD_NULL is equal to itself",
          pthread_equal(PTHREAD_NULL, PTHREAD_NULL), 1);
}

static void test_environment(void)
{
    struct sched_param param = { .sched_priority = HIGH_PRIORITY };
    pthread_attr_t attr;
    pthread_t id = PTHREAD_NULL;

    (void) pthread_attr_init(&attr);
    (void) pthread_attr_setinheritsched(&attr, PTHREAD_EXPLICIT_SCHED);
    (void) pthread_attr_setschedparam(&attr, &param);
    (void) feclearexcept(FE_ALL_EXCEPT);
    (void) fesetround(FE_UPWARD);
    (void) feraiseexcept(FE_DIVBYZERO);
    check("a thread for the floating-point environment",
          pthread_create(&id, &attr, environment, NULL), 0);
    check("SRQ_LIBC_PTHREAD_006: it has the rounding direction of main()",
          found_rounding, FE_UPWARD);
    check("SRQ_LIBC_PTHREAD_006: it has the exceptions of main()",
          found_exceptions, FE_DIVBYZERO);
    check("the thread hasn't changed the rounding direction of main()",
          fegetround(), FE_UPWARD);
    check("the thread hasn't changed the exceptions of main()",
          fetestexcept(FE_ALL_EXCEPT), FE_DIVBYZERO);
    (void) feclearexcept(FE_ALL_EXCEPT);
    (void) fesetround(FE_TONEAREST);
}

static void test_once(void)
{
    static pthread_once_t fast_once = PTHREAD_ONCE_INIT;
    static pthread_once_t wrong_once = ONCE_WRONG;
    LOCK_LEVEL_TYPE level = 0;
    RETURN_CODE_TYPE ret;
    pthread_t ids[ONCE_THREADS];
    int32_t created = 0;
    int32_t i;

    check("SRQ_LIBC_PTHREAD_010: pthread_once()",
          pthread_once(&fast_once, fast_function), 0);
    check("  it has called the function", fast_runs, 1);
    check("SRQ_LIBC_PTHREAD_010: pthread_once() again",
          pthread_once(&fast_once, fast_function), 0);
    check("  it hasn't called the function again", fast_runs, 1);
    check("HLRQ_LIBC_PTHREAD_ONCE_PTHREAD_ONCE_06: an object without its value",
          pthread_once(&wrong_once, fast_function), EINVAL);
    check("  it hasn't called the function", fast_runs, 1);

    // The first of these threads calls the function, which waits.
    for (i = 0; i < ONCE_THREADS; i++) {
        if (pthread_create(&ids[i], NULL, once_caller, NULL) == 0) {
            created++;
        }
    }
    check("threads that call pthread_once()", created, ONCE_THREADS);
    wait_for(&slow_begun, 1);
    check("  one of them is in the function", slow_begun, 1);
    check("  none of them has returned", callers_ended, 0);

    // With the preemption locked, main() may not wait for it.
    LOCK_PREEMPTION(&level, &ret);
    check("HLRQ_LIBC_PTHREAD_ONCE_PTHREAD_ONCE_04: no wait is possible",
          pthread_once(&slow_once, slow_function), EDEADLK);
    UNLOCK_PREEMPTION(&level, &ret);

    // The last one waits. If it is stopped, the others go on all the same.
    STOP(process_of(ids[ONCE_THREADS - 1]), &ret);
    check_ret("STOP() of a thread that waits in pthread_once()", ret,
              NO_ERROR);
    check("HLRQ_LIBC_PTHREAD_ONCE_PTHREAD_ONCE_03: pthread_once() waits",
          pthread_once(&slow_once, slow_function), 0);
    check("  the function has ended", slow_ended, 1);
    wait_for(&callers_ended, ONCE_THREADS - 1);
    check("HLRQ_LIBC_PTHREAD_ONCE_PTHREAD_ONCE_05: the other threads go on",
          callers_ended, ONCE_THREADS - 1);
    check("  for all of them, the function had ended", callers_correct,
          ONCE_THREADS - 1);
    check("  the function has run once", slow_begun, 1);
}

// Returns the time of a clock in nanoseconds, or -1 if there is no such clock.
static int64_t time_of(clockid_t clock_id)
{
    struct timespec now;
    int64_t result = -1;

    if (clock_gettime(clock_id, &now) == 0) {
        result = ((int64_t) now.tv_sec * SECOND) + now.tv_nsec;
    }
    return result;
}

// Returns the time of clock() in nanoseconds.
static int64_t used_time(void)
{
    return ((int64_t) clock() * SECOND) / CLOCKS_PER_SEC;
}

// Checks a time that was measured over CPU_FRAMES schedules.
static void check_time(const char *name, int64_t got, int64_t want)
{
    bool is_right = (got >= (want - CPU_TOLERANCE)) &&
                    (got <= (want + CPU_TOLERANCE));

    (void) printf("     %lld ms, %lld ms expected\n",
                  (long long) (got / MILLISECOND),
                  (long long) (want / MILLISECOND));
    check(name, is_right, true);
}

static void test_cpu_time(void)
{
    struct sched_param param = { .sched_priority = LOW_PRIORITY };
    pthread_t none = { .__id = NO_THREAD };
    struct timespec res = { .tv_sec = -1, .tv_nsec = -1 };
    pthread_attr_t attr;
    pthread_t id = PTHREAD_NULL;
    clockid_t main_clock = CLOCK_REALTIME;
    clockid_t its_clock = CLOCK_REALTIME;
    RETURN_CODE_TYPE ret;
    int64_t main_time;
    int64_t used;
    int64_t start;

    check("SRQ_LIBC_PTHREAD_020: pthread_getcpuclockid() of main()",
          pthread_getcpuclockid(pthread_self(), &main_clock), 0);
    check("SRQ_LIBC_TIME_021: clock_getres() of its clock",
          clock_getres(main_clock, &res), 0);
    check("  the resolution is 1 ns",
          ((int64_t) res.tv_sec * SECOND) + res.tv_nsec, 1);

    // main() doesn't wait: it has the processor in each window of P1.
    used = used_time();
    main_time = time_of(main_clock);
    start = time_of(CLOCK_MONOTONIC);
    while ((time_of(CLOCK_MONOTONIC) - start) < (CPU_FRAMES * MAJOR_FRAME)) {
        // Only the processor time counts.
    }
    check_time("SRQ_LIBC_TIME_023: the time of main(), without P2",
               time_of(main_clock) - main_time, CPU_FRAMES * P1_WINDOW);
    check_time("SRQ_LIBC_TIME_003: clock() without P2", used_time() - used,
               CPU_FRAMES * P1_WINDOW);

    // The thread has a lower priority than main(): it runs when main() waits.
    (void) pthread_attr_init(&attr);
    (void) pthread_attr_setinheritsched(&attr, PTHREAD_EXPLICIT_SCHED);
    (void) pthread_attr_setschedparam(&attr, &param);
    check("a thread that runs when main() waits",
          pthread_create(&id, &attr, spin, NULL), 0);
    check("SRQ_LIBC_PTHREAD_020: pthread_getcpuclockid() of the thread",
          pthread_getcpuclockid(id, &its_clock), 0);
    check("SRQ_LIBC_TIME_023: it hasn't run yet", time_of(its_clock), 0);
    used = used_time();
    main_time = time_of(main_clock);
    TIMED_WAIT(CPU_FRAMES * MAJOR_FRAME, &ret);
    check_time("SRQ_LIBC_TIME_023: the time of the thread, main() waits",
               time_of(its_clock), CPU_FRAMES * P1_WINDOW);
    check_time("SRQ_LIBC_TIME_023: the time of main(), which waits",
               time_of(main_clock) - main_time, 0);
    check_time("SRQ_LIBC_TIME_003: clock() counts all threads",
               used_time() - used, CPU_FRAMES * P1_WINDOW);

    // Now no thread runs.
    spin_stop = true;
    wait_for(&spin_ended, 1);
    start = time_of(its_clock);
    used = used_time();
    TIMED_WAIT(CPU_FRAMES * MAJOR_FRAME, &ret);
    check("SRQ_LIBC_TIME_023: the clock of a thread that has ended",
          time_of(its_clock) - start, 0);
    check_time("SRQ_LIBC_TIME_003: clock() while all threads wait",
               used_time() - used, 0);

    // The next place has no thread yet.
    check("SRQ_LIBC_PTHREAD_020: PTHREAD_NULL has no clock",
          pthread_getcpuclockid(PTHREAD_NULL, &its_clock), ESRCH);
    check("SRQ_LIBC_PTHREAD_020: a number that is too large",
          pthread_getcpuclockid(none, &its_clock), ESRCH);
    none.__id = id.__id + 1U;
    check("SRQ_LIBC_PTHREAD_020: a thread that isn't created yet",
          pthread_getcpuclockid(none, &its_clock), ESRCH);
    check("  no identifier is stored", time_of(its_clock), start);
    check("SRQ_LIBC_TIME_016: the clock of such a thread",
          time_of(its_clock + 1), -1);
    check("  its errno", errno, EINVAL);
}

// ---------------------------------------------------------------------------
// The checks of the services of ARINC 653
// ---------------------------------------------------------------------------

/*
	Calls the kernel itself, with arguments that libarinc653 doesn't let
	through: pok_thread_create() refuses each of them.
*/
static void test_wrong_arguments(void)
{
    static const char name[MAX_NAME_LENGTH] = "OTHER";
    const pok_thread_attr_t right = {
        .priority = HIGH_PRIORITY,
        .period = INFINITE_TIME_VALUE,
        .deadline = DEADLINE_SOFT,
        .time_capacity = INFINITE_TIME_VALUE,
        .stack_size = STACK_BYTES,
    };
    const SYSTEM_ADDRESS_TYPE entry = (SYSTEM_ADDRESS_TYPE) high;
    pok_thread_attr_t attr = right;
    pok_thread_id_t id = 0;

    check("HLRQ_THREAD_POK_THREAD_CREATE_03: no attributes",
          pok_thread_create(name, entry, NULL, &id), EFAULT);
    check("HLRQ_THREAD_POK_THREAD_CREATE_03: no name",
          pok_thread_create(NULL, entry, &right, &id), EFAULT);
    check("HLRQ_THREAD_POK_THREAD_CREATE_03: no place for the identifier",
          pok_thread_create(name, entry, &right, NULL), EFAULT);
    attr.priority = 0;
    check("HLRQ_THREAD_POK_THREAD_CREATE_02: priority 0",
          pok_thread_create(name, entry, &attr, &id), ERANGE);
    attr.priority = MAX_PRIORITY_VALUE + 1;
    check("HLRQ_THREAD_POK_THREAD_CREATE_02: priority 240",
          pok_thread_create(name, entry, &attr, &id), ERANGE);
    attr = right;
    attr.period = MAJOR_FRAME;
    check("HLRQ_THREAD_POK_THREAD_CREATE_02: periodic, but no time capacity",
          pok_thread_create(name, entry, &attr, &id), ERANGE);
}

// A process on a stack that the application gives.
static void test_own_stack(void)
{
    static const char name[MAX_NAME_LENGTH] = "OWN";
    const SYSTEM_ADDRESS_TYPE entry = (SYSTEM_ADDRESS_TYPE) own;
    pok_thread_attr_t attr = {
        .priority = HIGH_PRIORITY,
        .period = INFINITE_TIME_VALUE,
        .deadline = DEADLINE_SOFT,
        .time_capacity = INFINITE_TIME_VALUE,
        .stack_size = 0,
        .stack_addr = own_stack,
    };
    // MISRA C:2025 Rule 11.4 deviation: see has_size().
    const uintptr_t start = (uintptr_t) own_stack;
    pok_thread_status_t status;
    SYSTEM_ADDRESS_TYPE found_entry = NULL;
    PROCESS_NAME_TYPE found_name;
    pok_thread_id_t id = 0;
    RETURN_CODE_TYPE ret;

    check("HLRQ_THREAD_POK_THREAD_CREATE_12: a stack of 0 bytes",
          pok_thread_create(name, entry, &attr, &id), EFAULT);
    // More than the partition has behind the array.
    attr.stack_size = UINT32_MAX;
    check("HLRQ_THREAD_POK_THREAD_CREATE_12: a stack that is too long",
          pok_thread_create(name, entry, &attr, &id), EFAULT);
    attr.stack_size = STACK_BYTES;
    /*
        MISRA C:2025 Rule 11.6 deviation: an address that the partition may not
        write to.
    */
    attr.stack_addr = (void *) (uintptr_t) STACK_BYTES;
    check("HLRQ_THREAD_POK_THREAD_CREATE_12: a stack outside the partition",
          pok_thread_create(name, entry, &attr, &id), EFAULT);

    (void) memset(own_stack, (int) OWN_FILL, sizeof(own_stack));
    attr.stack_addr = own_stack;
    attr.stack_size = STACK_BYTES - OWN_ODD_BYTES;
    check("SRQ_JET_MEM_025: a process with its own stack",
          pok_thread_create(name, entry, &attr, &id), EOK);
    check("HLRQ_THREAD_POK_THREAD_GET_STATUS_01: its status",
          pok_thread_get_status(id, found_name, &found_entry, &status), EOK);
    check("the status has the address of the stack",
          status.attributes.stack_addr == own_stack, true);
    check("the status has the size of the stack",
          (int64_t) status.attributes.stack_size,
          (int64_t) (STACK_BYTES - OWN_ODD_BYTES));
    START((PROCESS_ID_TYPE) id + 1, &ret);
    check_ret("START() of OWN", ret, NO_ERROR);
    check("OWN runs on its own stack",
          (own_variable > start) && (own_variable < (start + STACK_BYTES)),
          true);
    check("the stack begins at the end of the memory",
          has_size(start + STACK_BYTES, own_variable, 0U), true);
    check("nothing is written behind the last multiple of 16",
          own_stack[STACK_BYTES - OWN_ALIGNMENT], OWN_FILL);
}

static void test_processes(void)
{
    PROCESS_ATTRIBUTE_TYPE attrs = {
        .NAME = "PERIODIC",
        .PERIOD = MAJOR_FRAME,
        .TIME_CAPACITY = MAJOR_FRAME,
        .STACK_SIZE = STACK_BYTES,
        .BASE_PRIORITY = HIGH_PRIORITY,
        .DEADLINE = SOFT,
        .ENTRY_POINT = (SYSTEM_ADDRESS_TYPE) periodic,
    };
    PROCESS_STATUS_TYPE status;
    PROCESS_ID_TYPE pid;
    PROCESS_ID_TYPE found;
    RETURN_CODE_TYPE ret;

    pid = create("HIGH", high, HIGH_PRIORITY, STACK_BYTES, &ret);
    check_ret("SRQ_JET_PART_020: CREATE_PROCESS() in NORMAL mode", ret,
              NO_ERROR);
    GET_PROCESS_STATUS(pid, &status, &ret);
    check_ret("GET_PROCESS_STATUS() of the new process", ret, NO_ERROR);
    check("the new process is dormant", (int64_t) status.PROCESS_STATE,
          (int64_t) DORMANT);
    check("the new process has its priority",
          status.ATTRIBUTES.BASE_PRIORITY, HIGH_PRIORITY);
    GET_PROCESS_ID("HIGH", &found, &ret);
    check_ret("GET_PROCESS_ID() of the new process", ret, NO_ERROR);
    check("GET_PROCESS_ID() finds the new process", found, pid);
    START(pid, &ret);
    check_ret("START() of the new process", ret, NO_ERROR);
    check("the new process has run before main() goes on", high_runs, 1);
    check("HLRQ_LIBC_PTHREAD_CREATE_PTHREAD_CREATE_07: its pthread_create()",
          high_result, EINVAL);

    // The checks of the arguments are the same as before NORMAL mode.
    (void) create("high", high, HIGH_PRIORITY, STACK_BYTES, &ret);
    check_ret("CREATE_PROCESS() with a name in use", ret, NO_ACTION);
    (void) create("OTHER", high, MAX_PRIORITY_VALUE + 1, STACK_BYTES, &ret);
    check_ret("CREATE_PROCESS() with a wrong priority", ret, INVALID_PARAM);
    (void) create("OTHER", NULL, HIGH_PRIORITY, STACK_BYTES, &ret);
    check_ret("CREATE_PROCESS() without a function", ret, INVALID_PARAM);
    (void) create("OTHER", high, HIGH_PRIORITY, ALL_STACKS_BYTES, &ret);
    check_ret("CREATE_PROCESS() with a stack as large as all together", ret,
              INVALID_CONFIG);

    test_wrong_arguments();

    pid = create("LOW", low, LOW_PRIORITY, STACK_BYTES, &ret);
    check_ret("CREATE_PROCESS() of LOW", ret, NO_ERROR);
    START(pid, &ret);
    check_ret("START() of LOW", ret, NO_ERROR);
    check("LOW doesn't run before main() waits", low_runs, 0);
    wait_for(&low_runs, 1);
    check("LOW runs when main() waits", low_runs, 1);

    CREATE_PROCESS(&attrs, &pid, &ret);
    check_ret("CREATE_PROCESS() of PERIODIC", ret, NO_ERROR);
    START(pid, &ret);
    check_ret("START() of PERIODIC", ret, NO_ERROR);
    wait_for(&periodic_runs, PERIODS);
    check("PERIODIC runs in each period", periodic_runs, PERIODS);

    pid = create("BIG", big, HIGH_PRIORITY, BIG_STACK_BYTES, &ret);
    check_ret("CREATE_PROCESS() with a stack of 32 KiB", ret, NO_ERROR);
    START(pid, &ret);
    check_ret("START() of BIG", ret, NO_ERROR);
}

static void test_ports(void)
{
    APEX_BYTE message[PORT_BYTES] = "ab";
    QUEUING_PORT_ID_TYPE source = 0;
    QUEUING_PORT_ID_TYPE destination = 0;
    SAMPLING_PORT_ID_TYPE sampling_source = 0;
    SAMPLING_PORT_ID_TYPE sampling_destination = 0;
    MESSAGE_SIZE_TYPE length = 0;
    VALIDITY_TYPE validity = INVALID;
    RETURN_CODE_TYPE ret;

    CREATE_QUEUING_PORT("QOUT", PORT_BYTES, PORT_MESSAGES, SOURCE, FIFO,
                        &source, &ret);
    check_ret("SRQ_JET_PART_020: CREATE_QUEUING_PORT() in NORMAL mode", ret,
              NO_ERROR);
    CREATE_QUEUING_PORT("QOUT", PORT_BYTES, PORT_MESSAGES, SOURCE, FIFO,
                        &source, &ret);
    check_ret("CREATE_QUEUING_PORT() twice", ret, NO_ACTION);
    SEND_QUEUING_MESSAGE(source, message, 1, 0, &ret);
    check_ret("SEND_QUEUING_MESSAGE() before the destination is there", ret,
              NO_ERROR);
    CREATE_QUEUING_PORT("QIN", PORT_BYTES + 1, PORT_MESSAGES, DESTINATION,
                        FIFO, &destination, &ret);
    check_ret("CREATE_QUEUING_PORT() with a wrong size", ret, INVALID_CONFIG);
    CREATE_QUEUING_PORT("QIN", PORT_BYTES, PORT_MESSAGES, DESTINATION, FIFO,
                        &destination, &ret);
    check_ret("CREATE_QUEUING_PORT() of the destination", ret, NO_ERROR);
    RECEIVE_QUEUING_MESSAGE(destination, 0, message, &length, &ret);
    check_ret("a message to a port that isn't created is lost", ret,
              NOT_AVAILABLE);
    SEND_QUEUING_MESSAGE(source, message, 1, 0, &ret);
    check_ret("SEND_QUEUING_MESSAGE()", ret, NO_ERROR);
    message[0] = 0;
    RECEIVE_QUEUING_MESSAGE(destination, 0, message, &length, &ret);
    check_ret("RECEIVE_QUEUING_MESSAGE()", ret, NO_ERROR);
    check("RECEIVE_QUEUING_MESSAGE(): the length", length, 1);
    check("RECEIVE_QUEUING_MESSAGE(): the message", message[0], 'a');

    CREATE_SAMPLING_PORT("SOUT", PORT_BYTES, SOURCE, PORT_REFRESH,
                         &sampling_source, &ret);
    check_ret("SRQ_JET_PART_020: CREATE_SAMPLING_PORT() in NORMAL mode", ret,
              NO_ERROR);
    CREATE_SAMPLING_PORT("SOUT", PORT_BYTES, SOURCE, PORT_REFRESH,
                         &sampling_source, &ret);
    check_ret("CREATE_SAMPLING_PORT() twice", ret, NO_ACTION);
    CREATE_SAMPLING_PORT("SIN", PORT_BYTES, DESTINATION, PORT_REFRESH,
                         &sampling_destination, &ret);
    check_ret("CREATE_SAMPLING_PORT() of the destination", ret, NO_ERROR);
    WRITE_SAMPLING_MESSAGE(sampling_source, message, 2, &ret);
    check_ret("WRITE_SAMPLING_MESSAGE()", ret, NO_ERROR);
    message[1] = 0;
    READ_SAMPLING_MESSAGE(sampling_destination, message, &length, &validity,
                          &ret);
    check_ret("READ_SAMPLING_MESSAGE()", ret, NO_ERROR);
    check("READ_SAMPLING_MESSAGE(): the length", length, 2);
    check("READ_SAMPLING_MESSAGE(): the message", message[1], 'b');
    check("READ_SAMPLING_MESSAGE(): the validity", (int64_t) validity,
          (int64_t) VALID);
}

static void test_error_handler(void)
{
    static const APEX_BYTE message[] = "an error for the error handler";
    RETURN_CODE_TYPE ret;

    CONFIGURE_ERROR_HANDLER(PROCESSES_PAUSE, CORE_AFFINITY_NO_PREFERENCE,
                            &ret);
    check_ret("CONFIGURE_ERROR_HANDLER() without one", ret, INVALID_CONFIG);
    CREATE_ERROR_HANDLER(NULL, STACK_BYTES, &ret);
    check_ret("CREATE_ERROR_HANDLER() without a function", ret,
              INVALID_CONFIG);
    CREATE_ERROR_HANDLER((SYSTEM_ADDRESS_TYPE) error_handler,
                         ALL_STACKS_BYTES, &ret);
    check_ret("CREATE_ERROR_HANDLER() with a stack as large as all together",
              ret, INVALID_CONFIG);
    CREATE_ERROR_HANDLER((SYSTEM_ADDRESS_TYPE) error_handler, STACK_BYTES,
                         &ret);
    check_ret("SRQ_JET_PART_020: CREATE_ERROR_HANDLER() in NORMAL mode", ret,
              NO_ERROR);
    CREATE_ERROR_HANDLER((SYSTEM_ADDRESS_TYPE) error_handler, STACK_BYTES,
                         &ret);
    check_ret("CREATE_ERROR_HANDLER() twice", ret, NO_ACTION);
    CONFIGURE_ERROR_HANDLER(PROCESSES_SCHEDULED, CORE_AFFINITY_NO_PREFERENCE,
                            &ret);
    check_ret("SRQ_JET_PART_020: CONFIGURE_ERROR_HANDLER() in NORMAL mode",
              ret, NO_ERROR);
    RAISE_APPLICATION_ERROR(APPLICATION_ERROR, message,
                            (ERROR_MESSAGE_SIZE_TYPE) sizeof(message), &ret);
    check_ret("RAISE_APPLICATION_ERROR()", ret, NO_ERROR);
    check("the error handler has run, for one error", errors, 1);
    check("BIG has a stack of 32 KiB",
          has_size(big_variable, handler_variable, BIG_STACK_BYTES), true);
}

// Two processes create at the same time.
static void test_race(void)
{
    PROCESS_STATUS_TYPE status;
    PROCESS_NAME_TYPE name;
    PROCESS_ID_TYPE pid;
    RETURN_CODE_TYPE ret;
    int32_t correct = 0;
    int32_t i;

    pid = create("LOSER", loser, LOSER_PRIORITY, STACK_BYTES, &ret);
    check_ret("CREATE_PROCESS() of LOSER", ret, NO_ERROR);
    START(pid, &ret);
    check_ret("START() of LOSER", ret, NO_ERROR);
    pid = create("CREATOR", creator, CREATOR_PRIORITY, STACK_BYTES, &ret);
    check_ret("CREATE_PROCESS() of CREATOR", ret, NO_ERROR);
    START(pid, &ret);
    check_ret("START() of CREATOR", ret, NO_ERROR);
    wait_for(&racers_created, RACERS);
    check("CREATOR has created all its processes", racers_created, RACERS);
    check("LOSER has tried it at least as often", loser_tries >= RACERS, true);
    check("LOSER was refused each time, as the name is in use",
          loser_other_results, 0);

    for (i = 0; i < RACERS; i++) {
        racer_name(name, i);
        GET_PROCESS_STATUS(racer_pid[i], &status, &ret);
        if ((ret == NO_ERROR) && (racer_pid[i] == (racer_pid[0] + i)) &&
            (strcmp(status.ATTRIBUTES.NAME, name) == 0) &&
            (status.ATTRIBUTES.BASE_PRIORITY == (RACER_PRIORITY + i)) &&
            (status.ATTRIBUTES.STACK_SIZE == SMALL_STACK_BYTES) &&
            (status.ATTRIBUTES.ENTRY_POINT == (SYSTEM_ADDRESS_TYPE) racer)) {
            correct++;
        }
    }
    check("SRQ_JET_PART_021: each process of CREATOR has its attributes",
          correct, RACERS);

}

/*
	Uses up the memory for stacks and then the places for processes. The thread
	that runs endless() is the last one with a stack of that memory.
*/
static void test_limits(void)
{
    struct sched_param param = { .sched_priority = LOW_PRIORITY };
    pthread_attr_t attr;
    pthread_t id = PTHREAD_NULL;
    RETURN_CODE_TYPE ret;

    check("the last thread for which there is a stack",
          pthread_create(&id, NULL, endless, NULL), 0);
    check("HLRQ_LIBC_PTHREAD_CREATE_PTHREAD_CREATE_05: no stack is left",
          pthread_create(&id, NULL, never, NULL), EAGAIN);

    (void) pthread_attr_init(&attr);
    (void) pthread_attr_setinheritsched(&attr, PTHREAD_EXPLICIT_SCHED);
    (void) pthread_attr_setschedparam(&attr, &param);
    (void) pthread_attr_setstack(&attr, last_stack, sizeof(last_stack));
    check_thread("the last thread for which there is a place", &attr,
                 LOW_PRIORITY);
    check("HLRQ_LIBC_PTHREAD_CREATE_PTHREAD_CREATE_05: no place is left",
          pthread_create(&id, &attr, never, NULL), EAGAIN);
    (void) create("OTHER", high, HIGH_PRIORITY, SMALL_STACK_BYTES, &ret);
    check_ret("CREATE_PROCESS() of one process too many", ret,
              INVALID_CONFIG);
}

/*
	Tells P2 that this partition ends now. The last line stays in the buffer of
	stdout: it is only written if main() ends as it should.
*/
static void end(void)
{
    static char buffer[BUFSIZ];
    const APEX_BYTE message[END_BYTES] = "end";
    QUEUING_PORT_ID_TYPE port = 0;
    RETURN_CODE_TYPE ret;

    CREATE_QUEUING_PORT(END_OUT, END_BYTES, END_MESSAGES, SOURCE, FIFO, &port,
                        &ret);
    check_ret("CREATE_QUEUING_PORT() for the end", ret, NO_ERROR);
    SEND_QUEUING_MESSAGE(port, message, END_BYTES, 0, &ret);
    check_ret("SEND_QUEUING_MESSAGE() of the end", ret, NO_ERROR);
    check("setvbuf()", setvbuf(stdout, buffer, _IOFBF, sizeof(buffer)), 0);
    (void) printf("P1 DONE: %d failure(s)\n", (int) fails);
}

int main(int argc, char *argv[])
{
    PARTITION_STATUS_TYPE status;
    PROCESS_STATUS_TYPE own_status;
    PROCESS_ID_TYPE pid = 0;
    RETURN_CODE_TYPE ret;

    // MISRA C:2025 Rule 11.4 deviation: see has_size().
    main_variable = (uintptr_t) &ret;

    check("SRQ_LIBC_PTHREAD_003: main() has no arguments", argc, 0);
    check("  the array ends with NULL", argv[0] == NULL, true);
    GET_PARTITION_STATUS(&status, &ret);
    check_ret("GET_PARTITION_STATUS()", ret, NO_ERROR);
    check("SRQ_LIBC_PTHREAD_003: main() runs in NORMAL mode",
          (int64_t) status.OPERATING_MODE, (int64_t) NORMAL);
    GET_MY_ID(&pid, &ret);
    check_ret("GET_MY_ID()", ret, NO_ERROR);
    check("SRQ_LIBC_PTHREAD_008: pthread_self() of main()",
          process_of(pthread_self()), pid);
    GET_PROCESS_STATUS(pid, &own_status, &ret);
    check_ret("GET_PROCESS_STATUS() of main()", ret, NO_ERROR);
    check("SRQ_LIBC_PTHREAD_019: the name of its thread",
          strcmp(own_status.ATTRIBUTES.NAME, "main()"), 0);
    check("SRQ_LIBC_PTHREAD_003: its priority",
          own_status.ATTRIBUTES.BASE_PRIORITY, MAIN_PRIORITY);
    check("SRQ_LIBC_PTHREAD_003: the size of its stack",
          (int64_t) own_status.ATTRIBUTES.STACK_SIZE,
          (int64_t) MAIN_STACK_BYTES);

    test_attributes();
    test_threads();
    test_environment();
    test_once();
    test_cpu_time();
    test_processes();
    test_own_stack();
    test_ports();
    test_error_handler();
    test_race();
    test_limits();
    end();
    return 0;
}
