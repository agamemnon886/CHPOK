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
 * Modified by Kirill Brazhnikov, 2027-01-01: the error handler stores the error
 * in the last bytes of the memory of the partition.
 */

/*
	Test of the largest number of processes, partition P1. It creates 128
	processes, as many as a partition may have
	(SYSTEM_LIMIT_NUMBER_OF_PROCESSES): 127 workers and DRIVER. With the
	main process and the error handler, there are 130 threads.

	The kernel shares an area with the partition that has an element for
	each thread (jet_thread_shared_data_t). The code of the partition comes
	right behind it. The test uses two things of each element, while all
	processes are alive: errno, and the links of the queue of an event.

	  worker         stores its number in errno, waits for the event, and
	                 looks at errno again
	  DRIVER         has the lowest priority, so it runs when all workers
	                 wait. It sets the event, and all workers run before it
	                 goes on. Then it raises an error
	  error handler  stores 0 in its errno, which must not change that of
	                 DRIVER. It is created last, so it has the last element
	                 of the area. It stores the error in the last bytes of
	                 the memory of the partition: on the stack of main(),
	                 which doesn't run any more

	The error handler has a place of its own, which the configuration of the
	partition doesn't count. The test creates all processes before it, and
	then tries one more, which must not get that place.
*/

/*
	MISRA C:2025 Rule 11.1 deviation (this file): ARINC 653 takes the
	function of a process as a SYSTEM_ADDRESS_TYPE.

	MISRA C:2025 Rule 11.4 and Rule 11.6 deviation (this file): the end of
	the memory of the partition is a number, which becomes an address.
*/

#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <errno.h>
#include <arinc653/types.h>
#include <arinc653/partition.h>
#include <arinc653/process.h>
#include <arinc653/event.h>
#include <arinc653/error.h>

// A partition has 8 KB of memory for the stack of each thread.
#define STACK_BYTES 8192

// The memory of a partition has whole pages.
#define PAGE_BYTES 4096U

// The priority of DRIVER is the lower one: it runs only when no worker can.
#define WORKER_PRIORITY 20
#define DRIVER_PRIORITY 10

// All processes but DRIVER.
#define WORKERS (SYSTEM_LIMIT_NUMBER_OF_PROCESSES - 1)

static EVENT_ID_TYPE event;
static PROCESS_ID_TYPE worker_pid[WORKERS];

// How many workers have begun to wait, and how many have found their errno.
static volatile int32_t waiting;
static volatile int32_t correct;

// How many errors the error handler has got, and where it has stored them.
static volatile int32_t errors;
static ERROR_STATUS_TYPE *last_status;

static const APEX_BYTE message[] = "an error for the error handler";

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

static void worker(void)
{
    PROCESS_ID_TYPE me = 0;
    RETURN_CODE_TYPE ret;

    GET_MY_ID(&me, &ret);
    errno = me;
    waiting++;
    WAIT_EVENT(event, INFINITE_TIME_VALUE, &ret);
    if ((ret == NO_ERROR) && (errno == me)) {
        correct++;
    }
    STOP_SELF();
}

static void error_handler(void)
{
    RETURN_CODE_TYPE ret;

    errno = 0;
    for (;;) {
        GET_ERROR_STATUS(last_status, &ret);
        if (ret != NO_ERROR) {
            break;
        }
        errors++;
    }
    STOP_SELF();
}

static void driver(void)
{
    EVENT_STATUS_TYPE event_status;
    PROCESS_STATUS_TYPE status;
    PROCESS_ID_TYPE me = 0;
    RETURN_CODE_TYPE ret;

    GET_MY_ID(&me, &ret);
    check_ret("GET_MY_ID()", ret, NO_ERROR);
    errno = me;
    check("all workers have started", waiting, WORKERS);
    GET_EVENT_STATUS(event, &event_status, &ret);
    check_ret("GET_EVENT_STATUS()", ret, NO_ERROR);
    check("all workers wait for the event", event_status.WAITING_PROCESSES,
          WORKERS);
    GET_PROCESS_STATUS(worker_pid[WORKERS - 1], &status, &ret);
    check_ret("GET_PROCESS_STATUS() of the last worker", ret, NO_ERROR);
    check("the last worker waits", (int64_t) status.PROCESS_STATE,
          (int64_t) WAITING);

    SET_EVENT(event, &ret);
    check_ret("SET_EVENT()", ret, NO_ERROR);
    check("all workers have run on, each with its errno", correct, WORKERS);
    GET_PROCESS_STATUS(worker_pid[WORKERS - 1], &status, &ret);
    check_ret("GET_PROCESS_STATUS() of the last worker", ret, NO_ERROR);
    check("the last worker has finished", (int64_t) status.PROCESS_STATE,
          (int64_t) DORMANT);

    RAISE_APPLICATION_ERROR(APPLICATION_ERROR, message,
                            (ERROR_MESSAGE_SIZE_TYPE) sizeof(message), &ret);
    check_ret("RAISE_APPLICATION_ERROR()", ret, NO_ERROR);
    check("the error handler has run, for one error", errors, 1);
    check("SRQ_JET_HM_007: the last bytes of the memory have the length",
          last_status->LENGTH, sizeof(message));
    check("  and the message",
          memcmp(last_status->MESSAGE, message, sizeof(message)), 0);
    check("DRIVER has its errno", errno, me);
    (void) printf("P1 DONE: %d failure(s)\n", (int) fails);
    STOP_SELF();
}

/*
	Creates a process and starts it.

	number     for its name
	returns    its identifier, or 0 if there is an error: ret has it
*/
static PROCESS_ID_TYPE create_process(int32_t number, void (*entry)(void),
                                      PRIORITY_TYPE priority,
                                      RETURN_CODE_TYPE *ret)
{
    PROCESS_ID_TYPE pid = 0;
    PROCESS_ATTRIBUTE_TYPE attrs = {
        .PERIOD = INFINITE_TIME_VALUE,
        .TIME_CAPACITY = INFINITE_TIME_VALUE,
        .STACK_SIZE = STACK_BYTES,
        .BASE_PRIORITY = priority,
        .DEADLINE = SOFT,
        .ENTRY_POINT = (SYSTEM_ADDRESS_TYPE) entry,
    };

    (void) snprintf(attrs.NAME, sizeof(attrs.NAME), "process %d",
                    (int) number);
    CREATE_PROCESS(&attrs, &pid, ret);
    if (*ret == NO_ERROR) {
        START(pid, ret);
    }
    return pid;
}

void main(void)
{
    static const EVENT_NAME_TYPE event_name = "EVENT";
    RETURN_CODE_TYPE ret;
    int32_t created = 0;
    int32_t i;
    uintptr_t end;

    // This stack is the last one in the memory of the partition.
    end = (((uintptr_t) &ret / PAGE_BYTES) + 1U) * PAGE_BYTES;
    last_status = (ERROR_STATUS_TYPE *) (end - sizeof(ERROR_STATUS_TYPE));

    CREATE_EVENT(event_name, &event, &ret);
    check_ret("CREATE_EVENT()", ret, NO_ERROR);
    for (i = 0; i < WORKERS; i++) {
        worker_pid[i] = create_process(i, worker, WORKER_PRIORITY, &ret);
        if (ret == NO_ERROR) {
            created++;
        }
    }
    check("all workers are created and started", created, WORKERS);
    (void) create_process(WORKERS, driver, DRIVER_PRIORITY, &ret);
    check_ret("CREATE_PROCESS() of DRIVER, the last process", ret, NO_ERROR);
    (void) create_process(WORKERS + 1, worker, WORKER_PRIORITY, &ret);
    check_ret("CREATE_PROCESS() of one process too many", ret, INVALID_CONFIG);
    CREATE_ERROR_HANDLER((SYSTEM_ADDRESS_TYPE) error_handler, STACK_BYTES,
                         &ret);
    check_ret("CREATE_ERROR_HANDLER() after all processes", ret, NO_ERROR);
    (void) create_process(WORKERS + 1, worker, WORKER_PRIORITY, &ret);
    check_ret("CREATE_PROCESS() of one process too many again", ret,
              INVALID_CONFIG);

    SET_PARTITION_MODE(NORMAL, &ret);
    check_ret("SET_PARTITION_MODE()", ret, NO_ERROR);
    STOP_SELF();
}
