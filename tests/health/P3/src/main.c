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
	Test of the health monitoring, partition P3: the kinds of the faults,
	and the actions of the module.

	The table in config.xml gives each mistake another kind than its own, so
	that the fault handler also sees those that a test can't cause, such as
	a failure of the power. The mistakes of the fault handler itself are
	errors of the module: it ignores a wrong system call, and a memory
	violation shuts it down. This is the end of the test, which
	tests/run_test.sh sees by the message of the kernel (last_message).

	Before that, P3 looks whether P1 and P2 have stopped.

	MISRA C:2025 Rule 11.1 and Rule 11.4 deviation (this file): ARINC 653
	takes the function of a process as an address, and the test uses a wrong
	one.

	MISRA C:2025 Rule 21.10 deviation (this file): the threads wait with a
	function of <time.h>.
*/

#include <errno.h>
#include <pthread.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <time.h>
#include <FACE/HMFM.h>
#include <arinc653/types.h>
#include <arinc653/process.h>
#include <core/syscall.h>
#include "../../health.h"

#define STACK_BYTES 8192U
// The smallest stack of a fault handler (PTHREAD_STACK_MIN).
#define SMALLEST_STACK 4096U
// main() has the priority 119.
#define LOW 100
// How long SLOW may run. LATER, each mistake is over.
#define CAPACITY (5 * MILLISECOND)
#define LATER (60 * MILLISECOND)
// How often P3 looks for the end of another partition.
#define LOOKS_MAX 200
/*
	Between the last line of P3 and the end of the module: with COVERAGE=1,
	the kernel prints its counters half a second after that line.
*/
#define FAREWELL 1

// What the fault handler does.
typedef enum {
    STOP_THREAD, // stops the thread that has made the mistake
    LET_THREAD, // lets it go on
    CALL_NOBODY, // makes a wrong system call itself
    WRITE_NOWHERE // writes to an address without memory itself
} order_e;

static volatile order_e order = LET_THREAD;
static FACE_HMFM_FAULT_STATUS_TYPE fault;
static volatile int32_t faults;
// What the wrong system call of the fault handler has returned.
static volatile int32_t result;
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

static void wait_for(time_t seconds, int64_t nanoseconds)
{
    const struct timespec interval = {
        .tv_sec = seconds,
        .tv_nsec = (long) nanoseconds
    };

    (void) nanosleep(&interval, NULL);
}

static void handle_fault(void)
{
    FACE_HMFM_RETURN_CODE_TYPE ret;
    RETURN_CODE_TYPE ret_stop;

    FACE_HMFM_Get_Fault_Status(&fault, &ret);
    if (ret == FACE_HMFM_NO_ERROR) {
        faults++;
    }
    switch (order) {
    case STOP_THREAD:
        // The processes of ARINC 653 count from 1.
        STOP((PROCESS_ID_TYPE) fault.FAILED_THREAD_ID + 1, &ret_stop);
        break;
    case CALL_NOBODY:
        result = pok_syscall0(UNKNOWN_CALL);
        break;
    case WRITE_NOWHERE:
        *(volatile uint32_t *) NOWHERE = 1U;
        break;
    default:
        // The thread goes on.
        break;
    }
}

static void raise_fault(void)
{
    FACE_HMFM_RETURN_CODE_TYPE ret = FACE_HMFM_TIMED_OUT;

    FACE_HMFM_Raise_Application_Fault(FACE_HMFM_APPLICATION_ERROR, NULL, 0,
                                      &ret);
    check("FACE_HMFM_Raise_Application_Fault()", (int64_t) ret,
          (int64_t) FACE_HMFM_NO_ERROR);
}

static void *write_nowhere(void *arg)
{
    *(volatile uint32_t *) NOWHERE = 1U;
    check("SRQ_JET_HM_001: the thread goes on after its mistake", 1, 0);
    return arg;
}

static void *call_nobody(void *arg)
{
    (void) pok_syscall0(UNKNOWN_CALL);
    check("SRQ_JET_HM_001: the thread goes on after its mistake", 1, 0);
    return arg;
}

// A process that never ends.
static void run_on(void)
{
    while (order == STOP_THREAD) {
        // The fault handler stops it.
    }
}

// Checks that there was one fault, and its kind.
static void check_kind(const char *name, FACE_HMFM_FAULT_CODE_TYPE code)
{
    check("  the fault handler has got one fault", faults, 1);
    check(name, (int64_t) fault.CODE, (int64_t) code);
    faults = 0;
}

static void test_kinds(void)
{
    PROCESS_ATTRIBUTE_TYPE attributes = {
        .NAME = "SLOW",
        .ENTRY_POINT = (SYSTEM_ADDRESS_TYPE) run_on,
        .PERIOD = INFINITE_TIME_VALUE,
        .TIME_CAPACITY = CAPACITY,
        .STACK_SIZE = STACK_BYTES,
        .BASE_PRIORITY = LOW,
        .DEADLINE = HARD
    };
    PROCESS_ID_TYPE slow = 0;
    RETURN_CODE_TYPE ret;
    pthread_t thread;

    order = LET_THREAD;
    raise_fault();
    check_kind("FACE_HMFM_NUMERIC_ERROR", FACE_HMFM_NUMERIC_ERROR);

    order = STOP_THREAD;
    check("  pthread_create()",
          pthread_create(&thread, NULL, write_nowhere, NULL), 0);
    wait_for(0, LATER);
    check_kind("FACE_HMFM_STACK_OVERFLOW", FACE_HMFM_STACK_OVERFLOW);
    check("  pthread_create()",
          pthread_create(&thread, NULL, call_nobody, NULL), 0);
    wait_for(0, LATER);
    check_kind("FACE_HMFM_HARDWARE_FAULT", FACE_HMFM_HARDWARE_FAULT);
    CREATE_PROCESS(&attributes, &slow, &ret);
    check("  CREATE_PROCESS()", (int64_t) ret, (int64_t) NO_ERROR);
    START(slow, &ret);
    wait_for(0, LATER);
    check_kind("FACE_HMFM_POWER_FAIL", FACE_HMFM_POWER_FAIL);
}

// A wrong system call of the fault handler: the module ignores it.
static void test_ignore(void)
{
    order = CALL_NOBODY;
    result = EOK;
    raise_fault();
    check("SRQ_JET_HM_003: IGNORE: the fault handler goes on", result, EINVAL);
    faults = 0;
}

/*
	Waits until another partition is about to stop. Then its thread, which
	has counted, doesn't any more.
*/
static void check_idle(const char *name, const volatile notes_t *notes)
{
    int32_t looks = 0;
    uint32_t alive;

    while ((notes->is_ending == 0U) && (looks < LOOKS_MAX)) {
        wait_for(0, LATER);
        looks++;
    }
    check("another partition comes to its end", notes->is_ending, 1);
    wait_for(0, LATER);
    alive = notes->alive;
    wait_for(0, LATER);
    check(name, (int64_t) notes->alive - (int64_t) alive, 0);
}

int main(void)
{
    FACE_HMFM_RETURN_CODE_TYPE ret = FACE_HMFM_TIMED_OUT;

    FACE_HMFM_Create_Fault_Handler(handle_fault, SMALLEST_STACK, &ret);
    check("FACE_HMFM_Create_Fault_Handler() with a small stack", (int64_t) ret,
          (int64_t) FACE_HMFM_NO_ERROR);
    test_kinds();
    test_ignore();
    check_idle("SRQ_JET_HM_004: P1 has stopped", NOTES_P1);
    check("  it has started twice", NOTES_P1->starts, 2);
    check_idle("SRQ_JET_HM_004: P2 has stopped", NOTES_P2);
    check("  it has started four times", NOTES_P2->starts, 4);

    (void) printf("P3 DONE: %d failure(s)\n", (int) fails);
    (void) fflush(stdout);
    wait_for(FAREWELL, 0);
    order = WRITE_NOWHERE;
    raise_fault();
    check("SRQ_JET_HM_003: the module goes on after SHUTDOWN", 1, 0);
    return 0;
}
