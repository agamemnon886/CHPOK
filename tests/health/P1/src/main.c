/*
 * Copyright (C) 2027 Kirill Brazhnikov <agamemnon886@gmail.com>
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
	Test of the health monitoring, partition P1: the functions of FACE
	(<FACE/HMFM.h>) in a POSIX partition.

	The partition starts twice. The first time, it has no fault handler, so
	the fault that main() raises is handled as config.xml says: the
	partition starts again. The second time, it has one, which gets the
	faults of main() and of other threads, and writes down what it sees. At
	the end, the fault handler raises a fault itself. This stops the
	partition for good: P3 looks whether it has.

	MISRA C:2025 Rule 11.1, Rule 11.4 and Rule 11.6 deviation (this file):
	an address in the code is compared with the one of a fault, ARINC 653
	takes the function of a process as an address, and the test uses a wrong
	one.

	MISRA C:2025 Rule 21.10 deviation (this file): the threads wait with a
	function of <time.h>.

	MISRA C:2025 Rule 21.15 deviation (this file): the ID of a thread in a
	fault has the bytes of a pthread_t.

	MISRA C:2025 Dir 1.2 and Dir 4.3 deviation (this file): only assembly
	code is sure to divide by zero.
*/

#include <errno.h>
#include <pthread.h>
#include <sched.h>
#include <semaphore.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <time.h>
#include <FACE/HMFM.h>
#include <arinc653/types.h>
#include <arinc653/error.h>
#include <arinc653/partition.h>
#include <arinc653/process.h>
#include <core/syscall.h>
#include "../../health.h"

// The priorities of the threads: main() has 119.
#define LOWEST 1
#define LOW 100
#define HIGHEST 238

#define STACK_BYTES 8192U
// The smallest stack of a thread (PTHREAD_STACK_MIN).
#define SMALLEST_STACK 4096U
// The most bytes of a message, as FACE says.
#define MESSAGE_BYTES 128
// The instruction with the mistake is in the first bytes of its function.
#define CODE_BYTES 256U
// The processes that miss their deadline, and how long they may run.
#define SLOW_PROCESSES 2
#define CAPACITY (5 * MILLISECOND)
// After that, both have missed it.
#define LATER (60 * MILLISECOND)

// What the fault handler does.
typedef enum {
    TAKE_ALL, // gets all faults that there are
    TAKE_ONE, // gets one fault
    TAKE_NONE, // gets none
    TAKE_WRONG, // asks with wrong addresses, and then gets one
    RAISE_AGAIN // raises a fault itself
} order_e;

#define FAULTS_MAX 4

// What a thread does.
typedef enum {
    RAISE_FAULT, // raises a fault of the application
    STAY_ALIVE, // counts as long as the partition runs
    WRITE_NOWHERE, // writes to an address without memory
    CALL_NOBODY, // makes a system call that doesn't exist
    DIVIDE // divides by zero
} job_e;

// What the fault handler has seen since forget().
typedef struct {
    // How often it has run, and how many faults it has got.
    int32_t runs;
    int32_t count;
    FACE_HMFM_FAULT_STATUS_TYPE faults[FAULTS_MAX];
    // The result when it has asked for the last time.
    FACE_HMFM_RETURN_CODE_TYPE last;
    // The results for two wrong addresses.
    FACE_HMFM_RETURN_CODE_TYPE wrong[2];
    // Its own ID, and the result of pthread_mutex_lock().
    pthread_t self;
    int lock;
} seen_t;

static volatile order_e order = TAKE_ALL;
static seen_t seen;
static pthread_mutex_t mutex = PTHREAD_MUTEX_INITIALIZER;
// The fault handler gives it for each fault.
static sem_t handled;

static void check(const char *name, int64_t got, int64_t want)
{
    if (got == want) {
        (void) printf("TEST %s: PASS\n", name);
    } else {
        (void) printf("TEST %s: FAIL (got %lld, want %lld)\n", name,
                      (long long) got, (long long) want);
        NOTES_P1->fails++;
    }
}

static void wait_for(int64_t nanoseconds)
{
    const struct timespec interval = {
        .tv_sec = 0,
        .tv_nsec = (long) nanoseconds
    };

    (void) nanosleep(&interval, NULL);
}

static void forget(order_e next)
{
    (void) memset(&seen, 0, sizeof(seen));
    order = next;
}

// The thread of a fault: its ID has the bytes of a pthread_t.
static pthread_t thread_of(const FACE_HMFM_FAULT_STATUS_TYPE *fault)
{
    pthread_t thread;

    (void) memcpy(&thread, &fault->FAILED_THREAD_ID, sizeof(thread));
    return thread;
}

// Whether the message of a fault begins with a text.
static bool has_message(const FACE_HMFM_FAULT_STATUS_TYPE *fault,
                        const char *text, size_t length)
{
    bool result = true;

    for (size_t i = 0U; i < length; i++) {
        if ((char) fault->MESSAGE[i] != text[i]) {
            result = false;
        }
    }
    return result;
}

/*
	Gets a fault. A thread that has made a mistake would make it again and
	again, so STOP() of ARINC 653 ends it: its processes count from 1.
*/
static bool get_fault(void)
{
    FACE_HMFM_FAULT_STATUS_TYPE *fault = &seen.faults[seen.count];
    RETURN_CODE_TYPE ret;

    FACE_HMFM_Get_Fault_Status(fault, &seen.last);
    if (seen.last == FACE_HMFM_NO_ERROR) {
        seen.count++;
        if (fault->CODE != FACE_HMFM_APPLICATION_ERROR) {
            STOP((PROCESS_ID_TYPE) fault->FAILED_THREAD_ID + 1, &ret);
        }
        (void) sem_post(&handled);
    }
    return seen.last == FACE_HMFM_NO_ERROR;
}

static void handle_fault(void)
{
    FACE_HMFM_RETURN_CODE_TYPE ret;
    bool is_more = true;

    seen.runs++;
    seen.self = pthread_self();
    seen.lock = pthread_mutex_lock(&mutex);
    if (seen.lock == 0) {
        (void) pthread_mutex_unlock(&mutex);
    }

    switch (order) {
    case TAKE_ALL:
        while (is_more) {
            is_more = get_fault();
        }
        break;
    case TAKE_ONE:
        (void) get_fault();
        break;
    case TAKE_WRONG:
        // Nothing is stored there, and the fault stays.
        FACE_HMFM_Get_Fault_Status(NULL, &seen.wrong[0]);
        FACE_HMFM_Get_Fault_Status(
            (FACE_HMFM_FAULT_STATUS_TYPE *) (uintptr_t) NOWHERE,
            &seen.wrong[1]);
        (void) get_fault();
        break;
    case RAISE_AGAIN:
        FACE_HMFM_Raise_Application_Fault(FACE_HMFM_APPLICATION_ERROR, NULL, 0,
                                          &ret);
        check("SRQ_JET_HM_012: the fault handler goes on after its fault", 1,
              0);
        break;
    default:
        // It leaves the fault alone.
        break;
    }
}

/*
	Checks a fault: its kind and its thread. The health monitor has a
	message for each kind, with the 0 at its end.
*/
static void check_fault(const FACE_HMFM_FAULT_STATUS_TYPE *fault,
                        FACE_HMFM_FAULT_CODE_TYPE code, pthread_t thread,
                        const char *message)
{
    check("  its kind", (int64_t) fault->CODE, (int64_t) code);
    check("  its thread", pthread_equal(thread_of(fault), thread) != 0, true);
    check("  the length of its message", fault->LENGTH,
          (int64_t) strlen(message) + 1);
    check("  its message", has_message(fault, message, strlen(message) + 1U),
          true);
}

static void test_initialize(void)
{
    FACE_HMFM_RETURN_CODE_TYPE ret = FACE_HMFM_TIMED_OUT;

    FACE_HMFM_Initialize(&ret);
    check("FACE_HMFM_Initialize()", (int64_t) ret,
          (int64_t) FACE_HMFM_NO_ERROR);
}

// main() isn't the fault handler.
static void test_wrong_thread(void)
{
    FACE_HMFM_FAULT_STATUS_TYPE fault;
    FACE_HMFM_RETURN_CODE_TYPE ret = FACE_HMFM_TIMED_OUT;

    FACE_HMFM_Get_Fault_Status(&fault, &ret);
    check("FACE_HMFM_Get_Fault_Status() of another thread", (int64_t) ret,
          (int64_t) FACE_HMFM_INVALID_CONFIG);
    ret = FACE_HMFM_TIMED_OUT;
    FACE_HMFM_Get_Fault_Status(NULL, &ret);
    check("FACE_HMFM_Get_Fault_Status() without an address", (int64_t) ret,
          (int64_t) FACE_HMFM_INVALID_CONFIG);
}

static void check_report(const char *name, void *message, int32_t length,
                         FACE_HMFM_RETURN_CODE_TYPE want)
{
    FACE_HMFM_RETURN_CODE_TYPE ret = FACE_HMFM_TIMED_OUT;

    FACE_HMFM_Report_Application_Message(message, length, &ret);
    check(name, (int64_t) ret, (int64_t) want);
}

static void test_report(void)
{
    char text[MESSAGE_BYTES + 1];

    (void) memset(text, (int) 'm', sizeof(text));
    check_report("FACE_HMFM_Report_Application_Message()", text, MESSAGE_BYTES,
                 FACE_HMFM_NO_ERROR);
    check_report("  one byte", text, 1, FACE_HMFM_NO_ERROR);
    check_report("  no byte", NULL, 0, FACE_HMFM_NO_ERROR);
    check_report("  a message that is too long", text, MESSAGE_BYTES + 1,
                 FACE_HMFM_INVALID_PARAM);
    check_report("  a negative length", text, -1, FACE_HMFM_INVALID_PARAM);
    check_report("  a wrong address", NULL, 1, FACE_HMFM_INVALID_PARAM);
}

static void check_raise(const char *name, FACE_HMFM_FAULT_CODE_TYPE code,
                        void *message, int32_t length,
                        FACE_HMFM_RETURN_CODE_TYPE want)
{
    FACE_HMFM_RETURN_CODE_TYPE ret = FACE_HMFM_TIMED_OUT;

    FACE_HMFM_Raise_Application_Fault(code, message, length, &ret);
    check(name, (int64_t) ret, (int64_t) want);
}

// None of these raises a fault.
static void test_wrong_faults(void)
{
    static const FACE_HMFM_FAULT_CODE_TYPE codes[] = {
        FACE_HMFM_DEADLINE_MISSED, FACE_HMFM_NUMERIC_ERROR,
        FACE_HMFM_ILLEGAL_REQUEST, FACE_HMFM_STACK_OVERFLOW,
        FACE_HMFM_MEMORY_VIOLATION, FACE_HMFM_HARDWARE_FAULT,
        FACE_HMFM_POWER_FAIL
    };
    char text[MESSAGE_BYTES + 1];

    (void) memset(text, (int) 'f', sizeof(text));
    for (size_t i = 0U; i < (sizeof(codes) / sizeof(codes[0])); i++) {
        check_raise("FACE_HMFM_Raise_Application_Fault() with another kind",
                    codes[i], text, 1, FACE_HMFM_INVALID_PARAM);
    }
    check_raise("  a message that is too long", FACE_HMFM_APPLICATION_ERROR,
                text, MESSAGE_BYTES + 1, FACE_HMFM_INVALID_PARAM);
    check_raise("  a negative length", FACE_HMFM_APPLICATION_ERROR, text, -1,
                FACE_HMFM_INVALID_PARAM);
    check_raise("  a wrong address", FACE_HMFM_APPLICATION_ERROR, NULL, 1,
                FACE_HMFM_INVALID_PARAM);
}

// The stack report finds the function of the fault handler here.
static void check_create(const char *name, bool has_function,
                         uint32_t stack_size, FACE_HMFM_RETURN_CODE_TYPE want)
{
    FACE_HMFM_FAULT_HANDLER_ENTRY_TYPE function = NULL;
    FACE_HMFM_RETURN_CODE_TYPE ret = FACE_HMFM_TIMED_OUT;

    if (has_function) {
        function = handle_fault;
    }
    FACE_HMFM_Create_Fault_Handler(function, stack_size, &ret);
    check(name, (int64_t) ret, (int64_t) want);
}

// Each wrong call leaves the partition without a fault handler.
static void test_create(void)
{
    const struct sched_param param = { .sched_priority = LOW };
    RETURN_CODE_TYPE ret;

    check_create("FACE_HMFM_Create_Fault_Handler() without a function", false,
                 STACK_BYTES, FACE_HMFM_INVALID_CONFIG);
    check_create("  without a stack", true, 0U,
                 FACE_HMFM_INVALID_CONFIG);
    check_create("  with a stack that is too small", true,
                 SMALLEST_STACK - 1U, FACE_HMFM_INVALID_CONFIG);
    check_create("  with one that is too large", true, INT32_MAX,
                 FACE_HMFM_INVALID_CONFIG);
    check_create("  with the largest number", true, UINT32_MAX,
                 FACE_HMFM_INVALID_CONFIG);
    check_create("FACE_HMFM_Create_Fault_Handler()", true, STACK_BYTES,
                 FACE_HMFM_NO_ERROR);
    check_create("  a second time", true, STACK_BYTES,
                 FACE_HMFM_NO_ACTION);
    CREATE_ERROR_HANDLER((SYSTEM_ADDRESS_TYPE) handle_fault, STACK_BYTES, &ret);
    check("  nor one of ARINC 653", (int64_t) ret, (int64_t) NO_ACTION);

    forget(TAKE_ALL);
    check_raise("  it works at once", FACE_HMFM_APPLICATION_ERROR, NULL, 0,
                FACE_HMFM_NO_ERROR);
    check("  it has run", seen.runs, 1);
    check("  as a thread of its own",
          pthread_equal(seen.self, pthread_self()), 0);
    check("  nobody changes its priority",
          pthread_setschedparam(seen.self, SCHED_FIFO, &param), ESRCH);
    STOP((PROCESS_ID_TYPE) seen.self.__id + 1, &ret);
    check("  nobody stops it", (int64_t) ret, (int64_t) INVALID_PARAM);
    check_report("  a message is no fault", NULL, 0, FACE_HMFM_NO_ERROR);
    check("  it has not run", seen.runs, 1);
}

// Raises a fault with a message, and checks what the fault handler gets.
static void check_message(const char *name, int32_t length)
{
    char text[MESSAGE_BYTES];
    const FACE_HMFM_FAULT_STATUS_TYPE *fault = &seen.faults[0];

    for (int32_t i = 0; i < MESSAGE_BYTES; i++) {
        text[i] = (char) ('0' + (i % 64));
    }
    forget(TAKE_ALL);
    check_raise(name, FACE_HMFM_APPLICATION_ERROR, text, length,
                FACE_HMFM_NO_ERROR);
    check("  the fault handler has run", seen.runs, 1);
    check("  and has got one fault", seen.count, 1);
    check("  then there was none", (int64_t) seen.last,
          (int64_t) FACE_HMFM_NO_ACTION);
    check("  its kind", (int64_t) fault->CODE,
          (int64_t) FACE_HMFM_APPLICATION_ERROR);
    check("  its thread",
          pthread_equal(thread_of(fault), pthread_self()) != 0, true);
    check("  it has no address", fault->FAILED_ADDRESS == NULL, true);
    check("  the length of its message", fault->LENGTH, length);
    check("  its message", has_message(fault, text, (size_t) length), true);
}

static void test_raise(void)
{
    RETURN_CODE_TYPE ret;
    LOCK_LEVEL_TYPE level;

    check_message("FACE_HMFM_Raise_Application_Fault()", MESSAGE_BYTES);
    check_message("  one byte", 1);
    check_message("  no byte", 0);

    // The fault handler doesn't look at the first fault.
    forget(TAKE_NONE);
    check_raise("SRQ_JET_HM_005: a fault that the fault handler leaves alone",
                FACE_HMFM_APPLICATION_ERROR, NULL, 0, FACE_HMFM_NO_ERROR);
    check("  it has run", seen.runs, 1);
    check_message("  it is forgotten: only the next one is there", 2);

    forget(TAKE_WRONG);
    check_raise("FACE_HMFM_Get_Fault_Status() with wrong addresses",
                FACE_HMFM_APPLICATION_ERROR, NULL, 0, FACE_HMFM_NO_ERROR);
    check("  NULL", (int64_t) seen.wrong[0],
          (int64_t) FACE_HMFM_INVALID_CONFIG);
    check("  an address without memory", (int64_t) seen.wrong[1],
          (int64_t) FACE_HMFM_INVALID_CONFIG);
    check("  the fault is still there", seen.count, 1);

    forget(TAKE_ALL);
    LOCK_PREEMPTION(&level, &ret);
    check_raise("SRQ_JET_HM_006: a fault while the preemption is locked",
                FACE_HMFM_APPLICATION_ERROR, NULL, 0, FACE_HMFM_NO_ERROR);
    check("  the fault handler has run", seen.runs, 1);
    UNLOCK_PREEMPTION(&level, &ret);

    // The fault handler can't wait for a thread that it has interrupted.
    check("the fault handler takes a free mutex", seen.lock, 0);
    (void) pthread_mutex_lock(&mutex);
    check_raise("  one that main() has", FACE_HMFM_APPLICATION_ERROR, NULL, 0,
                FACE_HMFM_NO_ERROR);
    (void) pthread_mutex_unlock(&mutex);
    check("  it doesn't wait", seen.lock, EDEADLK);
}

// How often the fault handler has run when a fault of this thread is raised.
static volatile int32_t runs_then;

static void raise_fault(void)
{
    FACE_HMFM_RETURN_CODE_TYPE ret;

    FACE_HMFM_Raise_Application_Fault(FACE_HMFM_APPLICATION_ERROR, NULL, 0,
                                      &ret);
    runs_then = seen.runs;
}

// Shows that the partition still runs.
static void stay_alive(void)
{
    while (NOTES_P1->starts > 0U) {
        NOTES_P1->alive++;
        wait_for(MILLISECOND);
    }
}

static void write_nowhere(void)
{
    *(volatile uint32_t *) NOWHERE = 1U;
}

static void divide(void)
{
#if defined(__x86_64__)
    __asm__ volatile ("xorl %%ecx, %%ecx\n\tdivl %%ecx" : : :
                      "eax", "ecx", "edx", "cc");
#endif
}

// A thread: does one thing.
static void *run_job(void *arg)
{
    // MISRA C:2025 Rule 11.5 deviation: the argument is a pointer to void.
    const job_e *job = arg;

    switch (*job) {
    case RAISE_FAULT:
        raise_fault();
        break;
    case STAY_ALIVE:
        stay_alive();
        break;
    case WRITE_NOWHERE:
        write_nowhere();
        check("SRQ_JET_HM_001: a thread goes on after its mistake", 1, 0);
        break;
    case CALL_NOBODY:
        (void) pok_syscall0(UNKNOWN_CALL);
        check("SRQ_JET_HM_001: a thread goes on after its mistake", 1, 0);
        break;
    default:
        divide();
        check("SRQ_JET_HM_001: a thread goes on after its mistake", 1, 0);
        break;
    }
    return arg;
}

// Starts a thread with its own priority.
static pthread_t start_thread(job_e *job, int priority)
{
    const struct sched_param param = { .sched_priority = priority };
    pthread_attr_t attr;
    pthread_t thread = PTHREAD_NULL;

    (void) pthread_attr_init(&attr);
    (void) pthread_attr_setinheritsched(&attr, PTHREAD_EXPLICIT_SCHED);
    (void) pthread_attr_setschedpolicy(&attr, SCHED_FIFO);
    (void) pthread_attr_setschedparam(&attr, &param);
    check("  pthread_create()", pthread_create(&thread, &attr, run_job, job),
          0);
    return thread;
}

// Lets a thread make a mistake, and checks what the fault handler gets.
static const FACE_HMFM_FAULT_STATUS_TYPE *check_mistake(
    const char *name, job_e *job, FACE_HMFM_FAULT_CODE_TYPE code,
    const char *message)
{
    pthread_t thread;

    forget(TAKE_ALL);
    while (sem_trywait(&handled) == 0) {
        // The faults of the checks before.
    }
    thread = start_thread(job, LOW);
    check(name, sem_wait(&handled), 0);
    check("  the fault handler has run", seen.runs, 1);
    check("  and has got one fault", seen.count, 1);
    check_fault(&seen.faults[0], code, thread, message);
    return &seen.faults[0];
}

static void test_mistakes(void)
{
    static job_e raising = RAISE_FAULT;
    static job_e writing = WRITE_NOWHERE;
    static job_e calling = CALL_NOBODY;
    const FACE_HMFM_FAULT_STATUS_TYPE *fault;
    pthread_t thread;

    forget(TAKE_ALL);
    runs_then = 0;
    thread = start_thread(&raising, HIGHEST);
    check("SRQ_JET_HM_006: a fault of a thread with the highest priority",
          runs_then, 1);
    check("  its thread",
          pthread_equal(thread_of(&seen.faults[0]), thread) != 0, true);

    fault = check_mistake("SRQ_JET_HM_001: an address without memory",
                          &writing, FACE_HMFM_MEMORY_VIOLATION,
                          "Memory Violation");
    // It is the address of the instruction, not that of the memory.
    check("  its address",
          ((uintptr_t) fault->FAILED_ADDRESS > (uintptr_t) write_nowhere) &&
          ((uintptr_t) fault->FAILED_ADDRESS <
           ((uintptr_t) write_nowhere + CODE_BYTES)), true);
    (void) check_mistake("SRQ_JET_HM_001: a system call that doesn't exist",
                         &calling, FACE_HMFM_ILLEGAL_REQUEST,
                         "Illegal Request");
#if defined(__x86_64__)
    static job_e dividing = DIVIDE;

    (void) check_mistake("SRQ_JET_HM_001: a division by zero", &dividing,
                         FACE_HMFM_NUMERIC_ERROR, "Numeric Error");
#endif
}

// A process that never ends.
static void run_on(void)
{
    while (order == TAKE_ONE) {
        // The fault handler stops it.
    }
    check("SRQ_JET_HM_001: a process runs on after its deadline", 1, 0);
}

/*
	Two processes miss their deadlines. The fault handler gets one fault
	each time that it runs, so it has to run twice.
*/
static void test_deadlines(void)
{
    PROCESS_ATTRIBUTE_TYPE attributes = {
        .NAME = "SLOW 0",
        .ENTRY_POINT = (SYSTEM_ADDRESS_TYPE) run_on,
        .PERIOD = INFINITE_TIME_VALUE,
        .TIME_CAPACITY = CAPACITY,
        .STACK_SIZE = STACK_BYTES,
        .BASE_PRIORITY = LOW,
        .DEADLINE = SOFT
    };
    PROCESS_ID_TYPE ids[SLOW_PROCESSES] = { 0, 0 };
    RETURN_CODE_TYPE ret;

    for (int32_t i = 0; i < SLOW_PROCESSES; i++) {
        attributes.NAME[strlen("SLOW ")] = (char) ('0' + i);
        CREATE_PROCESS(&attributes, &ids[i], &ret);
        check("a process of ARINC 653", (int64_t) ret, (int64_t) NO_ERROR);
    }
    forget(TAKE_ONE);
    for (int32_t i = 0; i < SLOW_PROCESSES; i++) {
        START(ids[i], &ret);
        check("  START()", (int64_t) ret, (int64_t) NO_ERROR);
    }
    wait_for(LATER);
    check("SRQ_JET_HM_001: two processes have missed their deadlines",
          seen.count, SLOW_PROCESSES);
    check("  the fault handler has run for each one", seen.runs,
          SLOW_PROCESSES);
    for (int32_t i = 0; i < SLOW_PROCESSES; i++) {
        // pthread_self() of the process would give this ID.
        const pthread_t process = { .__id = (unsigned int) ids[i] - 1U };

        check_fault(&seen.faults[i], FACE_HMFM_DEADLINE_MISSED, process,
                    "Deadline Missed");
        check("  it has no address", seen.faults[i].FAILED_ADDRESS == NULL,
              true);
    }
}

int main(void)
{
    static job_e counting = STAY_ALIVE;
    PARTITION_STATUS_TYPE status;
    RETURN_CODE_TYPE ret;

    NOTES_P1->starts++;
    GET_PARTITION_STATUS(&status, &ret);
    if (NOTES_P1->starts == 1U) {
        check("P1 starts for the first time", (int64_t) status.START_CONDITION,
              (int64_t) NORMAL_START);
        test_initialize();
        test_wrong_thread();
        test_report();
        test_wrong_faults();
        (void) fflush(stdout);
        check_raise("SRQ_JET_HM_012: P1 goes on after a fault that it doesn't "
                    "handle", FACE_HMFM_APPLICATION_ERROR, NULL, 0,
                    FACE_HMFM_TIMED_OUT);
    }

    check("SRQ_JET_HM_004: a fault has started P1 again", NOTES_P1->starts, 2);
    check("SRQ_JET_HM_011: P1 knows the reason",
          (int64_t) status.START_CONDITION, (int64_t) HM_PARTITION_RESTART);
    (void) sem_init(&handled, 0, 0U);
    test_initialize();
    test_create();
    test_wrong_thread();
    forget(TAKE_ALL);
    test_wrong_faults();
    check("  none of them was raised", seen.runs, 0);
    test_raise();
    test_mistakes();
    test_deadlines();

    (void) start_thread(&counting, LOWEST);
    wait_for(LATER);
    check("a thread shows that P1 runs", NOTES_P1->alive > 0U, true);
    (void) printf("P1 DONE: %d failure(s)\n", (int) NOTES_P1->fails);
    (void) fflush(stdout);
    NOTES_P1->is_ending = 1U;
    order = RAISE_AGAIN;
    check_raise("SRQ_JET_HM_004: P1 goes on after a fault of its fault handler",
                FACE_HMFM_APPLICATION_ERROR, NULL, 0, FACE_HMFM_TIMED_OUT);
    return 0;
}
