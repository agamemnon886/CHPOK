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
	Test of the level of an error, partition P1. System_HM_Table in
	config.xml says that these errors are errors of the module, and
	Module_HM_Table what the module does then:

	  an error of the application    it ignores it. Also one that the error
	                                 handler raises
	  a missed deadline              it starts all partitions again
	  a wrong request to a service   it shuts down

	The processor finds none of them: the application raises the first one,
	and the kernel finds the others while it works for the partition.

	The table of the partition itself would stop it after each of them, and
	the error handler, which the partition has, would get them. It gets only
	a memory violation, which is an error of the partition.

	The partition starts twice: the second time, the missed deadline has
	started the module again.

	MISRA C:2025 Rule 11.1 and Rule 11.4 deviation (this file): ARINC 653
	takes the function of a process as an address, and the test uses a wrong
	one.
*/

#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <arinc653/types.h>
#include <arinc653/error.h>
#include <arinc653/partition.h>
#include <arinc653/process.h>
#include <arinc653/time.h>
#include <core/syscall.h>
#include "../../levels.h"

#define STACK_BYTES 8192
// The priorities of the processes: DRIVER runs before the others.
#define HIGH 30
#define LOW 10
// How long SLOW may run.
#define CAPACITY (5 * MILLISECOND)
// Nothing is mapped at this address.
#define NOWHERE 0x10U

static PROCESS_ID_TYPE slow;
static PROCESS_ID_TYPE writer;
// What the error handler has got, and the result when it has raised an error.
static volatile int32_t errors;
static ERROR_STATUS_TYPE error;
static RETURN_CODE_TYPE raised = TIMED_OUT;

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

static void check_raise(const char *name)
{
    static const APEX_BYTE message[] = { 0x31U };
    RETURN_CODE_TYPE ret;

    RAISE_APPLICATION_ERROR(APPLICATION_ERROR, message, sizeof(message), &ret);
    check(name, (int64_t) ret, (int64_t) NO_ERROR);
}

static void error_handler(void)
{
    RETURN_CODE_TYPE ret;

    GET_ERROR_STATUS(&error, &ret);
    if (ret == NO_ERROR) {
        errors++;
    }
    RAISE_APPLICATION_ERROR(APPLICATION_ERROR, NULL, 0, &raised);
    STOP(writer, &ret);
    STOP_SELF();
}

static void write_nowhere(void)
{
    *(volatile uint32_t *) NOWHERE = 1U;
    check("SRQ_JET_HM_001: a process goes on after its mistake", 1, 0);
}

// Misses its deadline.
static void run_on(void)
{
    while (NOTES->is_ending == 0U) {
        // The module starts again.
    }
}

// The first time: until the module starts again.
static void drive_first(void)
{
    RETURN_CODE_TYPE ret;
    uint32_t alive;

    check_raise("SRQ_JET_HM_003: the module ignores an application error");
    check("  the error handler doesn't get it", errors, 0);

    START(writer, &ret);
    check("  START()", (int64_t) ret, (int64_t) NO_ERROR);
    TIMED_WAIT(LATER, &ret);
    check("SRQ_JET_HM_005: the error handler gets a memory violation", errors,
          1);
    check("  its code", (int64_t) error.ERROR_CODE,
          (int64_t) MEMORY_VIOLATION);
    check("SRQ_JET_HM_003: the module ignores an error of the error handler",
          (int64_t) raised, (int64_t) NO_ERROR);

    // P2 has made its error at once.
    alive = NOTES->alive;
    check("P2 has run", alive > 0U, 1);
    TIMED_WAIT(LATER, &ret);
    check("SRQ_JET_CFG_033: an error of the libraries of P2 stops only P2",
          (int64_t) NOTES->alive - (int64_t) alive, 0);

    (void) fflush(stdout);
    START(slow, &ret);
    TIMED_WAIT(LATER, &ret);
    check("SRQ_JET_HM_003: the module goes on after RESET", 1, 0);
}

// The second time: until the module shuts down.
static void drive_second(void)
{
    const pok_time_t no_time = 0;
    RETURN_CODE_TYPE ret;

    TIMED_WAIT(LATER, &ret);
    check("SRQ_JET_HM_003: P2 has started again, too", NOTES->alive > 0U, 1);
    (void) printf("P1 DONE: %d failure(s)\n", (int) fails);
    (void) fflush(stdout);
    TIMED_WAIT(FAREWELL, &ret);
    NOTES->is_ending = 1U;
    // The address of a critical section has to be one of the partition.
    (void) jet_msection_wait(NULL, &no_time);
    check("SRQ_JET_HM_003: the module goes on after SHUTDOWN", 1, 0);
}

static PROCESS_ID_TYPE create_process(PROCESS_NAME_TYPE name,
                                      void (*function)(void), int32_t priority,
                                      SYSTEM_TIME_TYPE capacity)
{
    PROCESS_ATTRIBUTE_TYPE attributes = {
        .ENTRY_POINT = (SYSTEM_ADDRESS_TYPE) function,
        .PERIOD = INFINITE_TIME_VALUE,
        .TIME_CAPACITY = capacity,
        .STACK_SIZE = STACK_BYTES,
        .BASE_PRIORITY = priority,
        .DEADLINE = HARD
    };
    PROCESS_ID_TYPE id = 0;
    RETURN_CODE_TYPE ret;

    for (size_t i = 0U; i < (size_t) MAX_NAME_LENGTH; i++) {
        attributes.NAME[i] = name[i];
    }
    CREATE_PROCESS(&attributes, &id, &ret);
    check("  CREATE_PROCESS()", (int64_t) ret, (int64_t) NO_ERROR);
    return id;
}

int main(void)
{
    static PROCESS_NAME_TYPE driver_name = "DRIVER";
    static PROCESS_NAME_TYPE slow_name = "SLOW";
    static PROCESS_NAME_TYPE writer_name = "WRITER";
    void (*drive)(void) = drive_first;
    PARTITION_STATUS_TYPE status;
    RETURN_CODE_TYPE ret;

    GET_PARTITION_STATUS(&status, &ret);
    if (status.START_CONDITION == NORMAL_START) {
        check_raise("SRQ_JET_HM_002: an application error before NORMAL");
    } else {
        check("SRQ_JET_HM_003: a missed deadline has started the module again",
              (int64_t) status.START_CONDITION, (int64_t) HM_MODULE_RESTART);
        check("  with a cold start", (int64_t) status.OPERATING_MODE,
              (int64_t) COLD_START);
        drive = drive_second;
    }

    CREATE_ERROR_HANDLER((SYSTEM_ADDRESS_TYPE) error_handler, STACK_BYTES,
                         &ret);
    check("  CREATE_ERROR_HANDLER()", (int64_t) ret, (int64_t) NO_ERROR);
    START(create_process(driver_name, drive, HIGH, INFINITE_TIME_VALUE), &ret);
    slow = create_process(slow_name, run_on, LOW, CAPACITY);
    writer = create_process(writer_name, write_nowhere, LOW,
                            INFINITE_TIME_VALUE);
    SET_PARTITION_MODE(NORMAL, &ret);
    check("P1 is in the mode NORMAL", 1, 0);
    return 0;
}
