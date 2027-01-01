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
	Test of the health monitoring, partition P2, a partition of ARINC 653:
	the actions after an error that it doesn't handle itself.

	The partition starts four times. Each time but the last one, a mistake
	starts it again, as the table in config.xml says:

	  1  a wrong system call before the mode NORMAL, where the error handler
	     doesn't run yet. The action is WARM_START, but a partition that
	     hasn't completed a cold start gets a cold one
	  2  the same in the mode NORMAL, without an error handler: a warm start
	  3  a missed deadline, also without one: a cold start
	  4  a fault of the application, which the table ignores, and a missed
	     deadline, which the error handler gets. Then a memory violation:
	     the partition stops for good. P3 looks whether it has

	The partition also uses the functions of FACE: it may create a fault
	handler only before the mode NORMAL.

	MISRA C:2025 Rule 11.1 and Rule 11.4 deviation (this file): ARINC 653
	takes the function of a process as an address, and the test uses a wrong
	one.
*/

#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <FACE/HMFM.h>
#include <arinc653/types.h>
#include <arinc653/error.h>
#include <arinc653/partition.h>
#include <arinc653/process.h>
#include <arinc653/time.h>
#include <core/syscall.h>
#include "../../health.h"

#define STACK_BYTES 8192U
// The priorities of the processes: DRIVER runs before the others.
#define HIGH 30
#define LOW 10
#define LOWEST 5
// How long SLOW may run. LATER, it has missed its deadline.
#define CAPACITY (5 * MILLISECOND)
#define LATER (60 * MILLISECOND)

static PROCESS_ID_TYPE slow;
// What the fault handler has got, and how often.
static FACE_HMFM_FAULT_STATUS_TYPE fault;
static volatile int32_t faults;

static void check(const char *name, int64_t got, int64_t want)
{
    if (got == want) {
        (void) printf("TEST %s: PASS\n", name);
    } else {
        (void) printf("TEST %s: FAIL (got %lld, want %lld)\n", name,
                      (long long) got, (long long) want);
        NOTES_P2->fails++;
    }
}

// Without an error handler, a wrong system call starts the partition again.
static void call_nobody(const char *name)
{
    (void) pok_syscall0(UNKNOWN_CALL);
    check(name, 1, 0);
}

static void handle_fault(void)
{
    FACE_HMFM_RETURN_CODE_TYPE ret;
    RETURN_CODE_TYPE ret_stop;

    FACE_HMFM_Get_Fault_Status(&fault, &ret);
    if (ret == FACE_HMFM_NO_ERROR) {
        faults++;
        STOP(slow, &ret_stop);
    }
}

static void check_create(const char *name, FACE_HMFM_RETURN_CODE_TYPE want)
{
    FACE_HMFM_RETURN_CODE_TYPE ret = FACE_HMFM_TIMED_OUT;

    FACE_HMFM_Create_Fault_Handler(handle_fault, STACK_BYTES, &ret);
    check(name, (int64_t) ret, (int64_t) want);
}

// A process that never ends.
static void run_on(void)
{
    while (NOTES_P2->starts > 0U) {
        // The fault handler or the health monitor stops it.
    }
}

// Shows that the partition still runs.
static void stay_alive(void)
{
    RETURN_CODE_TYPE ret;

    while (NOTES_P2->starts > 0U) {
        NOTES_P2->alive++;
        TIMED_WAIT(MILLISECOND, &ret);
    }
}

static void miss_deadline(void)
{
    RETURN_CODE_TYPE ret;

    START(slow, &ret);
    check("  START()", (int64_t) ret, (int64_t) NO_ERROR);
    TIMED_WAIT(LATER, &ret);
}

static void drive_second(void)
{
    check_create("FACE_HMFM_Create_Fault_Handler() in the mode NORMAL",
                 FACE_HMFM_INVALID_MODE);
    (void) fflush(stdout);
    call_nobody("SRQ_JET_HM_004: P2 goes on after a warm start");
}

static void drive_third(void)
{
    miss_deadline();
    check("SRQ_JET_HM_004: P2 goes on after a cold start", 1, 0);
}

static void drive_fourth(void)
{
    FACE_HMFM_RETURN_CODE_TYPE ret = FACE_HMFM_TIMED_OUT;

    check_create("FACE_HMFM_Create_Fault_Handler() in the mode NORMAL again",
                 FACE_HMFM_NO_ACTION);
    FACE_HMFM_Raise_Application_Fault(FACE_HMFM_APPLICATION_ERROR, NULL, 0,
                                      &ret);
    check("SRQ_JET_HM_004: IGNORE: the partition goes on", (int64_t) ret,
          (int64_t) FACE_HMFM_NO_ERROR);
    check("  the fault handler doesn't get the fault", faults, 0);

    miss_deadline();
    check("SRQ_JET_HM_001: a process has missed its deadline", faults, 1);
    check("  a kind that FACE doesn't have", (int64_t) fault.CODE,
          (int64_t) FACE_HMFM_ILLEGAL_REQUEST);

    check("a process shows that P2 runs", NOTES_P2->alive > 0U, 1);
    (void) printf("P2 DONE: %d failure(s)\n", (int) NOTES_P2->fails);
    (void) fflush(stdout);
    NOTES_P2->is_ending = 1U;
    *(volatile uint32_t *) NOWHERE = 1U;
    check("SRQ_JET_HM_004: P2 goes on after IDLE", 1, 0);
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

// Starts the processes: DRIVER does what function says.
static void enter_normal(void (*function)(void))
{
    static PROCESS_NAME_TYPE driver_name = "DRIVER";
    static PROCESS_NAME_TYPE slow_name = "SLOW";
    static PROCESS_NAME_TYPE alive_name = "ALIVE";
    RETURN_CODE_TYPE ret;

    START(create_process(driver_name, function, HIGH, INFINITE_TIME_VALUE),
          &ret);
    slow = create_process(slow_name, run_on, LOW, CAPACITY);
    START(create_process(alive_name, stay_alive, LOWEST, INFINITE_TIME_VALUE),
          &ret);
    SET_PARTITION_MODE(NORMAL, &ret);
    check("P2 is in the mode NORMAL", 1, 0);
}

int main(void)
{
    PARTITION_STATUS_TYPE status;
    RETURN_CODE_TYPE ret;

    NOTES_P2->starts++;
    GET_PARTITION_STATUS(&status, &ret);
    switch (NOTES_P2->starts) {
    case 1U:
        check("P2 starts for the first time", (int64_t) status.START_CONDITION,
              (int64_t) NORMAL_START);
        CREATE_ERROR_HANDLER((SYSTEM_ADDRESS_TYPE) handle_fault, STACK_BYTES,
                             &ret);
        check("an error handler of ARINC 653", (int64_t) ret,
              (int64_t) NO_ERROR);
        check_create("  then there is none of FACE", FACE_HMFM_NO_ACTION);
        check_create("  and never will be", FACE_HMFM_NO_ACTION);
        (void) fflush(stdout);
        call_nobody("SRQ_JET_HM_012: P2 goes on after a mistake in its start");
        break;
    case 2U:
        check("SRQ_JET_HM_004: WARM_START in a cold start is a cold one",
              (int64_t) status.OPERATING_MODE, (int64_t) COLD_START);
        check("SRQ_JET_HM_011: P2 knows the reason",
              (int64_t) status.START_CONDITION, (int64_t) HM_PARTITION_RESTART);
        enter_normal(drive_second);
        break;
    case 3U:
        check("SRQ_JET_HM_004: WARM_START", (int64_t) status.OPERATING_MODE,
              (int64_t) WARM_START);
        check("SRQ_JET_HM_011: P2 knows the reason",
              (int64_t) status.START_CONDITION, (int64_t) HM_PARTITION_RESTART);
        enter_normal(drive_third);
        break;
    case 4U:
        check("SRQ_JET_HM_004: COLD_START", (int64_t) status.OPERATING_MODE,
              (int64_t) COLD_START);
        check("SRQ_JET_HM_011: P2 knows the reason",
              (int64_t) status.START_CONDITION, (int64_t) HM_PARTITION_RESTART);
        check_create("FACE_HMFM_Create_Fault_Handler() before the mode NORMAL",
                     FACE_HMFM_NO_ERROR);
        enter_normal(drive_fourth);
        break;
    default:
        check("P2 starts four times", NOTES_P2->starts, 4);
        break;
    }
    return 0;
}
