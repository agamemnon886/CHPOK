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
	Test of the calendar time, partition P3: an ARINC 653 partition that may
	set it. Its own time, that of GET_TIME(), is another one: it goes on as
	before, and so do its waits.

	The last line is "P3 DONE: <n> failure(s)" (see tests/README).

	MISRA C:2025 Rule 11.1 deviation (this file): ARINC 653 takes the
	function of a process as a SYSTEM_ADDRESS_TYPE.

	MISRA C:2025 Rule 21.10 deviation (this file): it tests <time.h>.
*/

#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <time.h>
#include <arinc653/partition.h>
#include <arinc653/process.h>
#include "../../calendar.h"

#define STACK_BYTES 8192
#define PRIORITY 50
#define DAY (24 * HOUR)

static QUEUING_PORT_ID_TYPE from_p1;
static volatile SYSTEM_TIME_TYPE wait_began;
static volatile SYSTEM_TIME_TYPE wait_ended;

// Waits while the other process sets the clock.
static void wait_for_time(void)
{
    SYSTEM_TIME_TYPE now;
    RETURN_CODE_TYPE ret;

    GET_TIME(&now, &ret);
    wait_began = now;
    TIMED_WAIT(2 * MAJOR_FRAME, &ret);
    check("  TIMED_WAIT()", (int64_t) ret, (int64_t) NO_ERROR);
    GET_TIME(&now, &ret);
    wait_ended = now;
    STOP_SELF();
}

static void run_checks(void)
{
    PROCESS_ID_TYPE waiter;
    PROCESS_NAME_TYPE name = "waiter";
    SYSTEM_TIME_TYPE before;
    SYSTEM_TIME_TYPE after;
    RETURN_CODE_TYPE ret;
    int64_t offset_before;

    await_message(from_p1);
    GET_PROCESS_ID(name, &waiter, &ret);
    START(waiter, &ret);
    check("START()", (int64_t) ret, (int64_t) NO_ERROR);
    TIMED_WAIT(0, &ret);
    offset_before = offset();
    GET_TIME(&before, &ret);
    check("SRQ_JET_TIME_014: an ARINC 653 partition sets the clock",
          move_clock(DAY), 0);
    GET_TIME(&after, &ret);
    check_offset("  the clock has the new time", offset_before + DAY);
    check("SRQ_JET_TIME_001: GET_TIME() goes on as before",
          (after >= before) && (after < (before + TOLERANCE)), true);
    TIMED_WAIT(4 * MAJOR_FRAME, &ret);
    check("SRQ_JET_TIME_001: and so does TIMED_WAIT()",
          (wait_ended >= (wait_began + (2 * MAJOR_FRAME))) &&
          (wait_ended < (wait_began + (3 * MAJOR_FRAME))), true);
    (void) printf("P3 DONE: %d failure(s)\n", (int) fails);
    STOP_SELF();
}

static PROCESS_ID_TYPE create_process(const char *name, void (*entry)(void))
{
    PROCESS_ATTRIBUTE_TYPE attributes = {
        .PERIOD = INFINITE_TIME_VALUE,
        .TIME_CAPACITY = INFINITE_TIME_VALUE,
        .ENTRY_POINT = (SYSTEM_ADDRESS_TYPE) entry,
        .STACK_SIZE = STACK_BYTES,
        .BASE_PRIORITY = PRIORITY,
        .DEADLINE = SOFT
    };
    PROCESS_ID_TYPE process = 0;
    RETURN_CODE_TYPE ret;

    (void) strncpy(attributes.NAME, name, sizeof(attributes.NAME));
    CREATE_PROCESS(&attributes, &process, &ret);
    check("CREATE_PROCESS()", (int64_t) ret, (int64_t) NO_ERROR);
    return process;
}

int main(void)
{
    PROCESS_ID_TYPE process;
    RETURN_CODE_TYPE ret;

    from_p1 = create_port("FROM_P1", DESTINATION);
    process = create_process("checks", run_checks);
    (void) create_process("waiter", wait_for_time);
    START(process, &ret);
    SET_PARTITION_MODE(NORMAL, &ret);
    return 0;
}
