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
 * Modified by Kirill Brazhnikov, 2026-12-31: such a partition has no time
 * slices. The restart, and the checks of the processor time after it.
 */

/*
	Test of the two environments, partition P2: an ARINC 653 partition
	(Environment="ARINC653" in config.xml, which is also the default). It
	creates the process FIRST and the error handler before NORMAL mode. In
	NORMAL mode, FIRST tries to create a process, ports and an error
	handler, and to configure the one that is there: all this has to be
	refused, while P1 may do it.

	The partition starts twice. The first time, FIRST only uses processor
	time and then restarts the partition: after that, the processor time of
	FIRST and that of the partition have to begin at 0 again.

	Then FIRST waits for the message of P1 that its main() returns. A thread
	of P1 that still runs after that writes a line with "FAIL": so FIRST
	waits a little longer before it ends the test.
*/

/*
	MISRA C:2025 Rule 11.1 deviation (this file): ARINC 653 takes the
	function of a process as a SYSTEM_ADDRESS_TYPE.

	MISRA C:2025 Rule 21.10 deviation (this file): it reads the clocks of
	<time.h>.
*/

#include <errno.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <time.h>
#include <arinc653/types.h>
#include <arinc653/partition.h>
#include <arinc653/process.h>
#include <arinc653/time.h>
#include <arinc653/queueing.h>
#include <arinc653/sampling.h>
#include <arinc653/error.h>
#include <core/syscall.h>
#include "../../threads.h"

#define STACK_BYTES 8192
#define FIRST_PRIORITY 20

// The largest message, and how many a queue holds, as in config.xml.
#define PORT_BYTES 8
#define PORT_MESSAGES 4
#define PORT_REFRESH (10 * SECOND)

// How much processor time FIRST uses before the partition restarts.
#define USED_TIME (20 * MILLISECOND)

// The port for the message of P1.
static QUEUING_PORT_ID_TYPE end_port;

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

// Returns the processor time of a process in nanoseconds, or -1.
static int64_t time_of(PROCESS_ID_TYPE pid)
{
    // The services of ARINC 653 count from 1, the kernel from 0.
    clockid_t its_clock = CLOCK_THREAD_CPUTIME_FIRST + (clockid_t) pid - 1;
    struct timespec now;
    int64_t result = -1;

    if (clock_gettime(its_clock, &now) == 0) {
        result = ((int64_t) now.tv_sec * SECOND) + now.tv_nsec;
    }
    return result;
}

static void error_handler(void)
{
    STOP_SELF();
}

// Creates an aperiodic process.
static PROCESS_ID_TYPE create(const char *name, void (*entry)(void),
                              RETURN_CODE_TYPE *ret)
{
    PROCESS_ID_TYPE pid = 0;
    PROCESS_ATTRIBUTE_TYPE attrs = {
        .PERIOD = INFINITE_TIME_VALUE,
        .TIME_CAPACITY = INFINITE_TIME_VALUE,
        .STACK_SIZE = STACK_BYTES,
        .BASE_PRIORITY = FIRST_PRIORITY,
        .DEADLINE = SOFT,
        .ENTRY_POINT = (SYSTEM_ADDRESS_TYPE) entry,
    };

    (void) strncpy(attrs.NAME, name, sizeof(attrs.NAME));
    CREATE_PROCESS(&attrs, &pid, ret);
    return pid;
}

// FIRST before the restart.
static void use_time(void)
{
    PROCESS_ID_TYPE pid = 0;
    RETURN_CODE_TYPE ret;

    GET_MY_ID(&pid, &ret);
    while (time_of(pid) < USED_TIME) {
        // Only the processor time counts.
    }
    // The kernel adds it up when the process stops running.
    TIMED_WAIT(MAJOR_FRAME, &ret);
    // This time isn't added up yet when the partition restarts.
    while (time_of(pid) < (2 * USED_TIME)) {
        // Only the processor time counts.
    }
    SET_PARTITION_MODE(WARM_START, &ret);
    check_ret("SET_PARTITION_MODE() doesn't return", ret, NO_ERROR);
}

static void first(void)
{
    APEX_BYTE message[END_BYTES];
    MESSAGE_SIZE_TYPE length = 0;
    QUEUING_PORT_ID_TYPE port = 0;
    SAMPLING_PORT_ID_TYPE sampling_port = 0;
    PROCESS_ID_TYPE pid;
    RETURN_CODE_TYPE ret;

    (void) create("OTHER", error_handler, &ret);
    check_ret("SRQ_JET_THR_001: CREATE_PROCESS() in NORMAL mode", ret,
              INVALID_MODE);
    GET_PROCESS_ID("OTHER", &pid, &ret);
    check_ret("GET_PROCESS_ID(): the process isn't there", ret,
              INVALID_CONFIG);
    CREATE_QUEUING_PORT("QOUT", PORT_BYTES, PORT_MESSAGES, SOURCE, FIFO,
                        &port, &ret);
    check_ret("SRQ_JET_IPC_017: CREATE_QUEUING_PORT() in NORMAL mode", ret,
              INVALID_MODE);
    CREATE_SAMPLING_PORT("SOUT", PORT_BYTES, SOURCE, PORT_REFRESH,
                         &sampling_port, &ret);
    check_ret("SRQ_JET_IPC_017: CREATE_SAMPLING_PORT() in NORMAL mode", ret,
              INVALID_MODE);
    CREATE_ERROR_HANDLER((SYSTEM_ADDRESS_TYPE) error_handler, STACK_BYTES,
                         &ret);
    check_ret("SRQ_JET_HM_006: CREATE_ERROR_HANDLER() in NORMAL mode", ret,
              INVALID_MODE);
    CONFIGURE_ERROR_HANDLER(PROCESSES_PAUSE, CORE_AFFINITY_NO_PREFERENCE,
                            &ret);
    check_ret("SRQ_JET_HM_006: CONFIGURE_ERROR_HANDLER() in NORMAL mode", ret,
              INVALID_MODE);

    // Such a partition has no time slices.
    GET_MY_ID(&pid, &ret);
    check("HLRQ_THREAD_JET_THREAD_SET_SCHEDPARAM_04: time slices",
          jet_thread_set_schedparam((pok_thread_id_t) pid - 1U,
                                    FIRST_PRIORITY, 1U), ENOTSUP);
    check("HLRQ_THREAD_JET_THREAD_SET_SCHEDPARAM_01: only the priority",
          jet_thread_set_schedparam((pok_thread_id_t) pid - 1U,
                                    FIRST_PRIORITY, 0U), EOK);
    check("HLRQ_THREAD_JET_THREAD_SET_SCHEDPRIO_06: time slices",
          jet_thread_set_schedprio((pok_thread_id_t) pid - 1U,
                                   FIRST_PRIORITY, 1U), ENOTSUP);
    check("HLRQ_THREAD_JET_THREAD_SET_SCHEDPRIO_03: the same priority",
          jet_thread_set_schedprio((pok_thread_id_t) pid - 1U,
                                   FIRST_PRIORITY, 0U), EOK);

    RECEIVE_QUEUING_MESSAGE(end_port, INFINITE_TIME_VALUE, message, &length,
                            &ret);
    check_ret("the message of P1 that its main() returns", ret, NO_ERROR);
    TIMED_WAIT(2 * END_FRAMES * MAJOR_FRAME, &ret);
    (void) printf("P2 DONE: %d failure(s)\n", (int) fails);
    STOP_SELF();
}

void main(void)
{
    PARTITION_STATUS_TYPE status;
    RETURN_CODE_TYPE ret;
    PROCESS_ID_TYPE pid;

    GET_PARTITION_STATUS(&status, &ret);
    if (status.START_CONDITION != PARTITION_RESTART) {
        START(create("FIRST", use_time, &ret), &ret);
        SET_PARTITION_MODE(NORMAL, &ret);
    }

    pid = create("FIRST", first, &ret);
    check_ret("CREATE_PROCESS() before NORMAL mode", ret, NO_ERROR);
    check("SRQ_JET_TIME_010: the processor time begins at 0 after a restart",
          time_of(pid), 0);
    check("SRQ_JET_TIME_012: that of the partition, too",
          (((int64_t) clock() * SECOND) / CLOCKS_PER_SEC) < USED_TIME, 1);
    START(pid, &ret);
    check_ret("START() before NORMAL mode", ret, NO_ERROR);
    CREATE_ERROR_HANDLER((SYSTEM_ADDRESS_TYPE) error_handler, STACK_BYTES,
                         &ret);
    check_ret("CREATE_ERROR_HANDLER() before NORMAL mode", ret, NO_ERROR);
    CREATE_QUEUING_PORT(END_IN, END_BYTES, END_MESSAGES, DESTINATION, FIFO,
                        &end_port, &ret);
    check_ret("CREATE_QUEUING_PORT() before NORMAL mode", ret, NO_ERROR);
    SET_PARTITION_MODE(NORMAL, &ret);
    check_ret("SET_PARTITION_MODE()", ret, NO_ERROR);
    STOP_SELF();
}
