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
 * Modified by Kirill Brazhnikov, 2026-12-31: the checks of the scheduling
 * policies, and of clock().
 *
 * Modified by Kirill Brazhnikov, 2027-01-01: the size of the stack of a thread.
 */

/*
	Test of the two environments, partition P1: a POSIX partition
	(Environment="POSIX" in config.xml). Its main() is a thread, which runs
	in NORMAL mode. The first time, it only creates a thread that restarts
	the partition in the middle of a time slice. After that, it tests, one
	after the other:

	  main() itself, its arguments and its stack: config.xml gives it 16 KiB
	  the attributes of threads (pthread_attr_...())
	  threads: pthread_create(), pthread_self(), pthread_equal()
	  pthread_once()
	  the processor time of threads: pthread_getcpuclockid()
	  their scheduling: pthread_setschedparam(), pthread_setschedprio(),
	  sched_yield() and the time slices of SCHED_RR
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
	again, and creates a process each time. LOSER, with a low priority,
	tries all the time to create one with the name LOW, which is in use. The
	kernel writes the attributes of a new process into a free place before
	it knows whether all is right. So if CREATOR could interrupt LOSER in
	the middle of that, LOSER would go on writing into the place that
	CREATOR has just taken. At the end, each process of CREATOR has to have
	its own attributes.

	After that, the memory for stacks (Stacks in config.xml) and the places
	for processes (<Threads>) are used up, and pthread_create() has to say
	so.

	At last, main() returns. The partition must then write what is still in
	the buffer of stdout, the line with "DONE", and stop all its threads:
	one of them would write a line with "FAIL" a little later. P2 waits so
	long before it ends the test.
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
#include <msection.h>
#include "../../threads.h"

// The stacks, in bytes. The two sizes with KIB are those of config.xml.
#define KIB 1024U
#define MAIN_STACK_BYTES (16U * KIB)
#define ALL_STACKS_BYTES (265U * KIB)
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
#define ATTR_FUNCTIONS 13
// The largest stack: 1 GiB.
#define LARGEST_STACK_BYTES 0x40000000U
// The threads that call pthread_once() for the function that waits.
#define ONCE_THREADS 3
// A value that an object of type pthread_once_t never has.
#define ONCE_WRONG (-1)
/*
	For how many schedules the processor time is measured. A thread that
	never waits gets the whole window of P1, as in config.xml. main() itself
	and the kernel take a little of it. (The computer has no influence on
	the time: qemu_options.)
*/
#define CPU_FRAMES 10
#define P1_WINDOW (40 * MILLISECOND)
#define CPU_TOLERANCE (5 * MILLISECOND)
/*
	The number of no thread, 2^32 - 255. If nobody looked whether it is too
	large, its clock would be CLOCK_MONOTONIC: 256, the clock of the thread
	0, plus 2^32 - 255 is 1.
*/
#define NO_THREAD 0xffffff01U
/*
	The threads for the scheduling, A, B and C, have a lower priority than
	main(): they run when it waits. Each time that main() resumes one of
	them, it does what the variable work says:

	  WORK_NOTE     writes its letter into the array order
	  WORK_YIELD    writes it, lets the others run, and writes it again as a
	                small letter
	  WORK_RUN      runs without waiting until main() sets work_stop
	  WORK_PAUSE    does the same, but calls sched_yield() once, when it has
	                run for 20 ms, which is less than a time slice
	  WORK_SECTION  runs for 100 ms in a critical section, which is longer
	                than its time slice
*/
#define WORKERS 3
#define WORK_NOTE 0
#define WORK_YIELD 1
#define WORK_RUN 2
#define WORK_PAUSE 3
#define WORK_SECTION 4
#define PAUSE_TIME (20 * MILLISECOND)
#define SECTION_TIME (100 * MILLISECOND)
#define ORDER_BYTES 8
// They have LOW_PRIORITY at first. This one is lower.
#define LOWER_PRIORITY 100
#define WRONG_POLICY 77
/*
	The time slice, as in config.xml, and for how many schedules two threads
	share the processor. A time slice can only be a little longer than that.
	If it ended with a window of P1, or each time that main() interrupts it,
	the threads would take turns more often. If it began again then, it
	would have the 40 ms from one interruption to the next.
*/
#define TIME_SLICE (30 * MILLISECOND)
#define LONG_TIME_SLICE (31 * MILLISECOND)
#define SLICE_FRAMES 20
// So many are enough for a few time slices.
#define SHORT_FRAMES 2
// The partition has so many threads before it restarts: at least as many as
// there are before A, B and C afterwards.
#define THREADS_BEFORE 20
// Another one waits so long: the partition restarts before.
#define WAITER_TIME (100 * MILLISECOND)
// The first main() waits so long for the restart of the partition.
#define RESTART_TIME (10 * SECOND)
// The priorities of the kernel are from 1 to 239.
#define TOO_LARGE_PRIORITY 240U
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

// A thread for the scheduling.
typedef struct {
    pthread_t id;
    clockid_t its_clock;
    char letter;
    char small_letter;
    // How often it has begun to run after another one, with WORK_RUN.
    volatile int32_t turns;
} worker_t;

static worker_t workers[WORKERS] = {
    { .letter = 'A', .small_letter = 'a' },
    { .letter = 'B', .small_letter = 'b' },
    { .letter = 'C', .small_letter = 'c' }
};
static const worker_t *volatile last_worker;
static volatile int32_t work;
static volatile bool work_stop;
// The critical section of WORK_SECTION.
static msection_t work_section;
static char order[ORDER_BYTES];
static volatile int32_t order_length;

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
	Returns the number that the services of ARINC 653 have for a thread:
	they count from 1. Only a test may look into a pthread_t.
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

	upper, lower    the addresses of variables near the tops of the two
	stacks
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

// Does nothing.
static void *nothing(void *arg)
{
    return arg;
}

// Waits for a time-out, which comes only after the restart of the partition.
static void *waiter(void *arg)
{
    RETURN_CODE_TYPE ret;

    TIMED_WAIT(WAITER_TIME, &ret);
    check_ret("the partition restarts before", ret, INVALID_MODE);
    return arg;
}

// Restarts the partition.
static void *restarter(void *arg)
{
    RETURN_CODE_TYPE ret;

    SET_PARTITION_MODE(WARM_START, &ret);
    check_ret("SET_PARTITION_MODE() doesn't return", ret, NO_ERROR);
    return arg;
}

// Writes a letter behind the others in the array order.
static void write_letter(char letter)
{
    if (order_length < (ORDER_BYTES - 1)) {
        order[order_length] = letter;
        order_length++;
    }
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

// Runs without waiting until main() stops it, or for some processor time.
static void run(worker_t *me, int64_t duration)
{
    const int64_t start = time_of(me->its_clock);

    while (!work_stop && ((time_of(me->its_clock) - start) < duration)) {
        if (last_worker != me) {
            last_worker = me;
            me->turns++;
        }
    }
}

// A, B and C.
static void *worker(void *arg)
{
    // MISRA C:2025 Rule 11.5 deviation: the argument of a thread is a void *.
    worker_t *me = arg;
    RETURN_CODE_TYPE ret;

    for (;;) {
        SUSPEND_SELF(INFINITE_TIME_VALUE, &ret);
        if (work == WORK_RUN) {
            run(me, INT64_MAX);
        } else if (work == WORK_PAUSE) {
            run(me, PAUSE_TIME);
            (void) sched_yield();
            run(me, INT64_MAX);
        } else if (work == WORK_SECTION) {
            msection_enter(&work_section);
            run(me, SECTION_TIME);
            msection_leave(&work_section);
        } else {
            write_letter(me->letter);
            if (work == WORK_YIELD) {
                (void) sched_yield();
                write_letter(me->small_letter);
            }
        }
    }
    return NULL;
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
    refused += is_refused(pthread_attr_getstacksize(attr, &size));
    refused += is_refused(pthread_attr_setstacksize(attr, STACK_BYTES));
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

// Checks that the attributes refuse a size, or take it.
static void check_size(pthread_attr_t *attr, const char *name, size_t size,
                       int result)
{
    size_t before = 0U;
    size_t want = size;
    size_t found = 0U;

    (void) pthread_attr_getstacksize(attr, &before);
    if (result != 0) {
        want = before;
    }
    check(name, pthread_attr_setstacksize(attr, size), result);
    check("  pthread_attr_getstacksize()",
          pthread_attr_getstacksize(attr, &found), 0);
    check("  the size", (int64_t) found, (int64_t) want);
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
    check("SRQ_LIBC_PTHREAD_015: SCHED_RR",
          pthread_attr_setschedpolicy(&attr, SCHED_RR), 0);
    (void) pthread_attr_getschedpolicy(&attr, &number);
    check("  pthread_attr_getschedpolicy()", number, SCHED_RR);
    check("SRQ_LIBC_PTHREAD_015: SCHED_FIFO",
          pthread_attr_setschedpolicy(&attr, SCHED_FIFO), 0);
    check("SRQ_LIBC_PTHREAD_015: another policy",
          pthread_attr_setschedpolicy(&attr, WRONG_POLICY), ENOTSUP);
    (void) pthread_attr_getschedpolicy(&attr, &number);
    check("  pthread_attr_getschedpolicy()", number, SCHED_FIFO);
    check("SRQ_LIBC_PTHREAD_016: PTHREAD_SCOPE_PROCESS",
          pthread_attr_setscope(&attr, PTHREAD_SCOPE_PROCESS), 0);
    check("SRQ_LIBC_PTHREAD_016: PTHREAD_SCOPE_SYSTEM",
          pthread_attr_setscope(&attr, PTHREAD_SCOPE_SYSTEM), ENOTSUP);
    (void) pthread_attr_getscope(&attr, &number);
    check("  pthread_attr_getscope()", number, PTHREAD_SCOPE_PROCESS);

    check_size(&attr, "SRQ_LIBC_PTHREAD_061: a size", BIG_STACK_BYTES, 0);
    check_size(&attr, "SRQ_LIBC_PTHREAD_061: the smallest one",
               PTHREAD_STACK_MIN, 0);
    check_size(&attr, "SRQ_LIBC_PTHREAD_061: a smaller one",
               (size_t) PTHREAD_STACK_MIN - 1U, EINVAL);
    check_size(&attr, "SRQ_LIBC_PTHREAD_061: 1 GiB", LARGEST_STACK_BYTES, 0);
    check_size(&attr, "SRQ_LIBC_PTHREAD_061: more", LARGEST_STACK_BYTES + 1U,
               EINVAL);
    check_size(&attr, "SRQ_LIBC_PTHREAD_061: a size that isn't a multiple",
               STACK_BYTES + 1U, 0);

    check_stack(&attr, "SRQ_LIBC_PTHREAD_017: a stack", own_stack,
                sizeof(own_stack), 0);
    check_size(&attr, "SRQ_LIBC_PTHREAD_061: another size of this stack",
               PTHREAD_STACK_MIN, 0);
    (void) pthread_attr_getstack(&attr, &address, &size);
    check("  its address is the same", address == own_stack, true);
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
	Creates a thread that runs noted(), waits until it has run, and checks
	what it has noted. A thread of a higher priority has to run before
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
    uintptr_t large_variable;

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
    // The next stack begins below this one, which the kernel rounds up to a
    // multiple of 16 bytes.
    (void) pthread_attr_init(&attr);
    (void) pthread_attr_setstacksize(&attr, BIG_STACK_BYTES + 1U);
    check_thread("SRQ_LIBC_PTHREAD_061: a stack of 32 KiB and a byte", &attr,
                 MAIN_PRIORITY);
    GET_PROCESS_STATUS(process_of(noted_id), &status, &ret);
    check("  the size of its stack", (int64_t) status.ATTRIBUTES.STACK_SIZE,
          (int64_t) BIG_STACK_BYTES + 1);
    large_variable = noted_variable;
    check_thread("  the next thread", NULL, MAIN_PRIORITY);
    check("SRQ_LIBC_PTHREAD_061: its stack is behind these bytes",
          has_size(large_variable, noted_variable, BIG_STACK_BYTES), true);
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

// Returns the time of clock() in nanoseconds.
static int64_t used_time(void)
{
    return ((int64_t) clock() * SECOND) / CLOCKS_PER_SEC;
}

// Checks a time that was measured: it may be a little shorter or longer.
static void check_time(const char *name, int64_t got, int64_t want,
                       int64_t tolerance)
{
    bool is_right = (got >= (want - tolerance)) &&
                    (got <= (want + tolerance));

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
               time_of(main_clock) - main_time, CPU_FRAMES * P1_WINDOW,
               CPU_TOLERANCE);
    check_time("SRQ_LIBC_TIME_003: clock() without P2", used_time() - used,
               CPU_FRAMES * P1_WINDOW, CPU_TOLERANCE);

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
               time_of(its_clock), CPU_FRAMES * P1_WINDOW, CPU_TOLERANCE);
    check_time("SRQ_LIBC_TIME_023: the time of main(), which waits",
               time_of(main_clock) - main_time, 0, CPU_TOLERANCE);
    check_time("SRQ_LIBC_TIME_003: clock() counts all threads",
               used_time() - used, CPU_FRAMES * P1_WINDOW, CPU_TOLERANCE);

    // Now no thread runs.
    spin_stop = true;
    wait_for(&spin_ended, 1);
    start = time_of(its_clock);
    used = used_time();
    TIMED_WAIT(CPU_FRAMES * MAJOR_FRAME, &ret);
    check("SRQ_LIBC_TIME_023: the clock of a thread that has ended",
          time_of(its_clock) - start, 0);
    check_time("SRQ_LIBC_TIME_003: clock() while all threads wait",
               used_time() - used, 0, CPU_TOLERANCE);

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

// Checks what pthread_getschedparam() says of a thread.
static void check_schedparam(const char *name, pthread_t id, int policy,
                             int priority)
{
    struct sched_param param = { .sched_priority = -1 };
    int found = -1;

    check(name, pthread_getschedparam(id, &found, &param), 0);
    check("  its policy", found, policy);
    check("  its priority", param.sched_priority, priority);
}

static void test_schedparam(void)
{
    const pthread_t none = { .__id = NO_THREAD };
    struct sched_param param = { .sched_priority = HIGH_PRIORITY };
    pthread_t id = PTHREAD_NULL;
    pthread_t later;
    PROCESS_STATUS_TYPE status;
    RETURN_CODE_TYPE ret;
    int policy;

    check_schedparam("SRQ_LIBC_PTHREAD_021: pthread_getschedparam() of main()",
                     pthread_self(), SCHED_FIFO, MAIN_PRIORITY);
    check("SRQ_LIBC_PTHREAD_022: pthread_setschedparam() of main()",
          pthread_setschedparam(pthread_self(), SCHED_RR, &param), 0);
    check_schedparam("  pthread_getschedparam()", pthread_self(), SCHED_RR,
                     HIGH_PRIORITY);
    GET_PROCESS_STATUS(process_of(pthread_self()), &status, &ret);
    check("  the kernel has the priority, too", status.CURRENT_PRIORITY,
          HIGH_PRIORITY);
    check("a thread that inherits both",
          pthread_create(&id, NULL, nothing, NULL), 0);
    check_schedparam("SRQ_LIBC_PTHREAD_013: it has inherited them", id,
                     SCHED_RR, HIGH_PRIORITY);
    check("SRQ_LIBC_PTHREAD_023: pthread_setschedprio()",
          pthread_setschedprio(pthread_self(), MAIN_PRIORITY), 0);

    // Wrong values change nothing.
    check("SRQ_LIBC_PTHREAD_022: another policy",
          pthread_setschedparam(pthread_self(), WRONG_POLICY, &param),
          ENOTSUP);
    param.sched_priority = LEAST_PRIORITY - 1;
    check("SRQ_LIBC_PTHREAD_022: a priority of 0",
          pthread_setschedparam(pthread_self(), SCHED_FIFO, &param), ENOTSUP);
    param.sched_priority = MOST_PRIORITY + 1;
    check("SRQ_LIBC_PTHREAD_022: a priority of 239",
          pthread_setschedparam(pthread_self(), SCHED_FIFO, &param), ENOTSUP);
    check("SRQ_LIBC_PTHREAD_023: a priority of 0",
          pthread_setschedprio(pthread_self(), LEAST_PRIORITY - 1), EINVAL);
    check("SRQ_LIBC_PTHREAD_023: a priority of 239",
          pthread_setschedprio(pthread_self(), MOST_PRIORITY + 1), EINVAL);
    check_schedparam("  main() has the values from before", pthread_self(),
                     SCHED_RR, MAIN_PRIORITY);

    // The next place has no thread yet.
    param.sched_priority = MAIN_PRIORITY;
    later.__id = id.__id + 1U;
    check("SRQ_LIBC_PTHREAD_021: PTHREAD_NULL",
          pthread_getschedparam(PTHREAD_NULL, &policy, &param), ESRCH);
    check("SRQ_LIBC_PTHREAD_021: a number that is too large",
          pthread_getschedparam(none, &policy, &param), ESRCH);
    check("SRQ_LIBC_PTHREAD_021: a thread that isn't created yet",
          pthread_getschedparam(later, &policy, &param), ESRCH);
    check("SRQ_LIBC_PTHREAD_022: a thread that isn't created yet",
          pthread_setschedparam(later, SCHED_FIFO, &param), ESRCH);
    check("SRQ_LIBC_PTHREAD_023: a thread that isn't created yet",
          pthread_setschedprio(later, MAIN_PRIORITY), ESRCH);
    check("main() has its own policy again",
          pthread_setschedparam(pthread_self(), SCHED_FIFO, &param), 0);
    check("  the priority of param is unchanged", param.sched_priority,
          MAIN_PRIORITY);
}

static void test_sched_functions(void)
{
    static const int policies[] = { SCHED_FIFO, SCHED_RR, SCHED_OTHER };
    struct timespec interval = { .tv_sec = -1, .tv_nsec = -1 };
    size_t i;

    for (i = 0; i < (sizeof(policies) / sizeof(policies[0])); i++) {
        check("SRQ_LIBC_PTHREAD_026: sched_get_priority_max()",
              sched_get_priority_max(policies[i]), MOST_PRIORITY);
        check("SRQ_LIBC_PTHREAD_026: sched_get_priority_min()",
              sched_get_priority_min(policies[i]), LEAST_PRIORITY);
    }
    errno = 0;
    check("SRQ_LIBC_PTHREAD_026: the highest one of another policy",
          sched_get_priority_max(WRONG_POLICY), -1);
    check("  its errno", errno, EINVAL);
    errno = 0;
    check("SRQ_LIBC_PTHREAD_026: the lowest one of another policy",
          sched_get_priority_min(WRONG_POLICY), -1);
    check("  its errno", errno, EINVAL);

    errno = 0;
    check("SRQ_LIBC_PTHREAD_027: another process",
          sched_rr_get_interval(1, &interval), -1);
    check("  its errno", errno, ESRCH);
    check("SRQ_LIBC_PTHREAD_027: sched_rr_get_interval()",
          sched_rr_get_interval(0, &interval), 0);
    check("SRQ_JET_CFG_024: the TimeSlice of config.xml",
          ((int64_t) interval.tv_sec * SECOND) + interval.tv_nsec, TIME_SLICE);
}

// Returns what the test knows of the thread with a letter.
static worker_t *worker_of(char letter)
{
    return &workers[letter - 'A'];
}

// Gives a thread a policy and a priority. It goes behind the ready ones.
static void set_worker(char letter, int policy, int priority)
{
    const struct sched_param param = { .sched_priority = priority };

    if (pthread_setschedparam(worker_of(letter)->id, policy, &param) != 0) {
        check("SRQ_LIBC_PTHREAD_022: pthread_setschedparam()", 1, 0);
    }
}

// Gives a thread a priority with pthread_setschedprio().
static void set_priority(char letter, int priority)
{
    if (pthread_setschedprio(worker_of(letter)->id, priority) != 0) {
        check("SRQ_LIBC_PTHREAD_023: pthread_setschedprio()", 1, 0);
    }
}

// Makes threads ready, one after the other. They can't run before main() waits.
static void resume(const char *letters)
{
    RETURN_CODE_TYPE ret;
    int32_t i;

    for (i = 0; letters[i] != '\0'; i++) {
        RESUME(process_of(worker_of(letters[i])->id), &ret);
    }
}

// Lets the threads run, and checks in which order they have written.
static void check_order(const char *name, const char *expected)
{
    RETURN_CODE_TYPE ret;

    TIMED_WAIT(MAJOR_FRAME, &ret);
    order[order_length] = '\0';
    (void) printf("     the order: %s, expected %s\n", order, expected);
    check(name, strcmp(order, expected), 0);
    order_length = 0;
}

static void create_workers(void)
{
    struct sched_param param = { .sched_priority = LOW_PRIORITY };
    pthread_attr_t attr;
    RETURN_CODE_TYPE ret;
    int32_t created = 0;
    int32_t i;

    (void) pthread_attr_init(&attr);
    (void) pthread_attr_setinheritsched(&attr, PTHREAD_EXPLICIT_SCHED);
    (void) pthread_attr_setschedparam(&attr, &param);
    for (i = 0; i < WORKERS; i++) {
        if (workers[i].letter == 'C') {
            (void) pthread_attr_setschedpolicy(&attr, SCHED_RR);
        }
        if ((pthread_create(&workers[i].id, &attr, worker,
                            &workers[i]) == 0) &&
            (pthread_getcpuclockid(workers[i].id,
                                   &workers[i].its_clock) == 0)) {
            created++;
        }
    }
    check("the threads for the scheduling", created, WORKERS);
    // Each of them runs until it suspends itself.
    TIMED_WAIT(MAJOR_FRAME, &ret);
}

static void test_order(void)
{
    work = WORK_NOTE;
    resume("ABC");
    check_order("SRQ_JET_THR_004: the thread that is ready longest is first",
                "ABC");
    resume("ABC");
    set_priority('A', LOW_PRIORITY);
    check_order("SRQ_JET_THR_029: the same priority: A keeps its place", "ABC");
    resume("ABC");
    set_worker('A', SCHED_FIFO, LOW_PRIORITY);
    check_order("SRQ_JET_THR_028: pthread_setschedparam(): A goes behind them",
                "BCA");

    // Both get the lower priority, first B, then A.
    resume("ABC");
    set_priority('B', LOWER_PRIORITY);
    set_priority('A', LOWER_PRIORITY);
    check_order("SRQ_JET_THR_029: a lower priority: A goes before B", "CAB");
    // B gets the higher one, which C has.
    resume("CAB");
    set_priority('B', LOW_PRIORITY);
    check_order("SRQ_JET_THR_029: a higher priority: B goes behind C", "CBA");
    set_priority('A', LOW_PRIORITY);
    resume("AB");
    set_worker('B', SCHED_FIFO, LOWER_PRIORITY);
    set_worker('A', SCHED_FIFO, LOWER_PRIORITY);
    check_order("SRQ_JET_THR_028: a lower priority: A goes behind B", "BA");

    work = WORK_YIELD;
    resume("AB");
    check_order("SRQ_LIBC_PTHREAD_025: sched_yield()", "ABab");
    set_worker('A', SCHED_FIFO, LOW_PRIORITY);
    set_worker('B', SCHED_FIFO, LOW_PRIORITY);

    // A isn't ready when it gets the lower priority: it still waits then.
    work = WORK_NOTE;
    set_priority('A', LOWER_PRIORITY);
    check_order("SRQ_JET_THR_029: a thread that waits isn't ready after it",
                "");
    resume("AB");
    check_order("SRQ_JET_THR_029: but it has the lower priority", "BA");
    set_priority('A', LOW_PRIORITY);
}

// What A and B have done while main() let them run.
typedef struct {
    // The part of the time that belongs to the windows of P1.
    int64_t windows;
    // The processor time of each thread, and how often it began to run.
    int64_t times[WORKERS];
    int32_t turns[WORKERS];
} share_t;

/*
	Lets some threads run without waiting, for a number of schedules. main()
	interrupts them once in each schedule. how is WORK_RUN or WORK_PAUSE.
*/
static share_t run_workers(const char *letters, int32_t frames, int32_t how)
{
    share_t share;
    int64_t start;
    RETURN_CODE_TYPE ret;
    int32_t i;

    work = how;
    work_stop = false;
    last_worker = NULL;
    for (i = 0; i < WORKERS; i++) {
        workers[i].turns = 0;
        share.times[i] = -time_of(workers[i].its_clock);
    }
    start = time_of(CLOCK_MONOTONIC);
    resume(letters);
    for (i = 0; i < frames; i++) {
        TIMED_WAIT(MAJOR_FRAME, &ret);
    }
    for (i = 0; i < WORKERS; i++) {
        share.times[i] += time_of(workers[i].its_clock);
        share.turns[i] = workers[i].turns;
    }
    share.windows = ((time_of(CLOCK_MONOTONIC) - start) * P1_WINDOW) /
                    MAJOR_FRAME;
    (void) printf("     A: %d ms, B: %d ms, C: %d ms, turns: %d, %d and %d\n",
                  (int) (share.times[0] / MILLISECOND),
                  (int) (share.times[1] / MILLISECOND),
                  (int) (share.times[2] / MILLISECOND),
                  (int) share.turns[0], (int) share.turns[1],
                  (int) share.turns[2]);

    // They suspend themselves again.
    work_stop = true;
    TIMED_WAIT(MAJOR_FRAME, &ret);
    return share;
}

static void test_time_slices(void)
{
    share_t share;
    int64_t used;
    int32_t turns;

    // The attributes of C have SCHED_RR, and those of A and B SCHED_FIFO.
    share = run_workers("AB", SHORT_FRAMES, WORK_RUN);
    check("SRQ_JET_THR_028: a new thread has no time slices", share.times[1],
          0);
    share = run_workers("CA", SHORT_FRAMES, WORK_RUN);
    check_time("SRQ_LIBC_PTHREAD_024: a new thread with SCHED_RR has them",
               share.times[2], TIME_SLICE, CPU_TOLERANCE);

    set_worker('A', SCHED_RR, LOW_PRIORITY);
    set_worker('B', SCHED_RR, LOW_PRIORITY);
    share = run_workers("AB", SLICE_FRAMES, WORK_RUN);
    check_time("SRQ_LIBC_PTHREAD_024: SCHED_RR: A has half of the time",
               share.times[0], share.windows / 2, TIME_SLICE);
    check_time("SRQ_LIBC_PTHREAD_024: SCHED_RR: B has half of the time",
               share.times[1], share.windows / 2, TIME_SLICE);
    // The last time slice isn't over.
    used = share.times[0] + share.times[1];
    turns = share.turns[0] + share.turns[1];
    check("SRQ_JET_THR_027: no time slice is too short",
          turns <= ((used / TIME_SLICE) + 1), true);
    check("SRQ_JET_THR_027: no time slice begins again",
          turns >= (used / LONG_TIME_SLICE), true);

    /*
	A and B run for 20 ms each. After sched_yield(), each has a whole time
	slice: A has 30 ms of it, and B the last 10 ms.
    */
    share = run_workers("AB", SHORT_FRAMES, WORK_PAUSE);
    check("SRQ_JET_THR_026: sched_yield() begins a new time slice: turns of A",
          share.turns[0], 2);
    check("  turns of B", share.turns[1], 2);
    check_time("  the time of A", share.times[0], PAUSE_TIME + TIME_SLICE,
               CPU_TOLERANCE);

    share = run_workers("A", CPU_FRAMES, WORK_RUN);
    check_time("SRQ_JET_THR_026: SCHED_RR: A alone has the whole time",
               share.times[0], share.windows, CPU_TOLERANCE);

    // After its time slice, A goes behind B, which runs on.
    set_worker('B', SCHED_FIFO, LOW_PRIORITY);
    share = run_workers("AB", CPU_FRAMES, WORK_RUN);
    check("SRQ_LIBC_PTHREAD_024: SCHED_RR and SCHED_FIFO: A runs once",
          share.turns[0], 1);
    check("  B runs once", share.turns[1], 1);
    check_time("  A has one time slice", share.times[0], TIME_SLICE,
               CPU_TOLERANCE);

    set_worker('A', SCHED_FIFO, LOW_PRIORITY);
    share = run_workers("AB", CPU_FRAMES, WORK_RUN);
    check_time("SRQ_LIBC_PTHREAD_024: SCHED_FIFO: A runs until it waits",
               share.times[0], share.windows, CPU_TOLERANCE);
    check("  B doesn't run at all", share.times[1], 0);
    set_worker('A', SCHED_OTHER, LOW_PRIORITY);
    set_worker('B', SCHED_OTHER, LOW_PRIORITY);
    set_worker('C', SCHED_OTHER, LOW_PRIORITY);
    share = run_workers("AB", CPU_FRAMES, WORK_RUN);
    check_time("SRQ_LIBC_PTHREAD_024: SCHED_OTHER: A runs until it waits",
               share.times[0], share.windows, CPU_TOLERANCE);
    check("  B doesn't run at all", share.times[1], 0);
}

/*
	main() suspends A in its critical section and wants to enter it, too. A
	has to run on until it leaves the section. In the meantime, its time
	slice ends, although it isn't among the ready threads.
*/
static void test_suspended_owner(void)
{
    const worker_t *a = worker_of('A');
    int64_t start;
    RETURN_CODE_TYPE ret;

    msection_init(&work_section);
    set_worker('A', SCHED_RR, LOW_PRIORITY);
    work = WORK_SECTION;
    work_stop = false;
    start = time_of(a->its_clock);
    resume("A");
    TIMED_WAIT(PAUSE_TIME, &ret);
    SUSPEND(process_of(a->id), &ret);
    check_ret("main() suspends A in a critical section", ret, NO_ERROR);
    msection_enter(&work_section);
    check_time("SRQ_JET_SYNC_001: A runs until it has left the section",
               time_of(a->its_clock) - start, SECTION_TIME, CPU_TOLERANCE);
    msection_leave(&work_section);

    // It suspends itself again.
    resume("A");
    TIMED_WAIT(MAJOR_FRAME, &ret);
    set_worker('A', SCHED_OTHER, LOW_PRIORITY);
}

// Calls the kernel itself, with arguments that libc doesn't let through.
static void test_kernel_scheduling(void)
{
    const uint32_t id = workers[0].id.__id;

    check("HLRQ_THREAD_JET_THREAD_SET_SCHEDPARAM_02: the main process",
          jet_thread_set_schedparam(0U, LOW_PRIORITY, 0U), ESRCH);
    check("HLRQ_THREAD_JET_THREAD_SET_SCHEDPARAM_03: a priority of 0",
          jet_thread_set_schedparam(id, 0U, 0U), ERANGE);
    check("HLRQ_THREAD_JET_THREAD_SET_SCHEDPARAM_03: a priority of 240",
          jet_thread_set_schedparam(id, TOO_LARGE_PRIORITY, 0U), ERANGE);
    check("HLRQ_THREAD_JET_THREAD_SET_SCHEDPRIO_04: the main process",
          jet_thread_set_schedprio(0U, LOW_PRIORITY, 0U), ESRCH);
    check("HLRQ_THREAD_JET_THREAD_SET_SCHEDPRIO_05: a priority of 0",
          jet_thread_set_schedprio(id, 0U, 0U), ERANGE);
    check("HLRQ_THREAD_JET_THREAD_SET_SCHEDPRIO_05: a priority of 240",
          jet_thread_set_schedprio(id, TOO_LARGE_PRIORITY, 0U), ERANGE);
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
	Uses up the memory for stacks and then the places for processes. The
	thread that runs endless() is the last one with a stack of that memory.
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
	Tells P2 that this partition ends now. The last line stays in the buffer
	of stdout: it is only written if main() ends as it should.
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

/*
	Restarts the partition from a thread that has a time slice, while main()
	and another thread wait for time-outs: after the restart, neither the
	end of the time slice nor the time-outs may be left, and the new threads
	that get the places of these ones have no time slices.
*/
static void restart_partition(void)
{
    struct sched_param param = { .sched_priority = HIGH_PRIORITY };
    pthread_attr_t attr;
    pthread_t id = PTHREAD_NULL;
    RETURN_CODE_TYPE ret;
    int32_t created = 0;
    int32_t i;

    // This thread waits already when pthread_create() returns.
    (void) pthread_attr_init(&attr);
    (void) pthread_attr_setinheritsched(&attr, PTHREAD_EXPLICIT_SCHED);
    (void) pthread_attr_setschedparam(&attr, &param);
    check("a thread that waits when the partition restarts",
          pthread_create(&id, &attr, waiter, NULL), 0);

    param.sched_priority = LOW_PRIORITY;
    (void) pthread_attr_setschedparam(&attr, &param);
    (void) pthread_attr_setschedpolicy(&attr, SCHED_RR);
    for (i = 0; i < THREADS_BEFORE; i++) {
        if (pthread_create(&id, &attr, restarter, NULL) == 0) {
            created++;
        }
    }
    check("the threads that restart the partition", created, THREADS_BEFORE);
    // The first one of them does it.
    TIMED_WAIT(RESTART_TIME, &ret);
    check("the partition has restarted", 0, 1);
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
    if (status.START_CONDITION != PARTITION_RESTART) {
        restart_partition();
    }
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
    test_schedparam();
    test_sched_functions();
    create_workers();
    test_time_slices();
    test_suspended_owner();
    test_order();
    test_kernel_scheduling();
    test_processes();
    test_own_stack();
    test_ports();
    test_error_handler();
    test_race();
    test_limits();
    end();
    return 0;
}
