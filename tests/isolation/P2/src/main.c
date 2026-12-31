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
	Test of the isolation of the partitions, partition P2: measures the
	longest time in which it doesn't have the processor, while P1 attacks.
	WITNESS reads the clock without a pause: when the other partitions run,
	a large step comes between two readings. It has to be as long as their
	slots, and no longer.
*/

/*
	MISRA C:2025 Rule 11.1 deviation (this file): ARINC 653 takes the
	function of a process as a SYSTEM_ADDRESS_TYPE.
*/

#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <arinc653/types.h>
#include <arinc653/partition.h>
#include <arinc653/process.h>
#include <arinc653/time.h>
#include <arinc653/sampling.h>
#include "../../isolation.h"

#define STACK_BYTES 8192
#define WITNESS_PRIORITY 10

// How exact the slots are, with SANITIZE=1 and COVERAGE=1 too.
#define TOLERANCE (1 * MS)

static SAMPLING_PORT_ID_TYPE end_port;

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

// Whether P1 has said that its attacks are over.
static bool has_ended(void)
{
    int32_t message = 0;
    MESSAGE_SIZE_TYPE length = 0;
    VALIDITY_TYPE validity = INVALID;
    RETURN_CODE_TYPE ret;

    READ_SAMPLING_MESSAGE(end_port, (MESSAGE_ADDR_TYPE) &message, &length,
                          &validity, &ret);
    return ret == NO_ERROR;
}

static void witness(void)
{
    SYSTEM_TIME_TYPE last = 0;
    SYSTEM_TIME_TYPE now = 0;
    SYSTEM_TIME_TYPE longest = 0;
    RETURN_CODE_TYPE ret;

    GET_TIME(&last, &ret);
    check("GET_TIME()", ret, NO_ERROR);
    while (!has_ended()) {
        GET_TIME(&now, &ret);
        if ((now - last) > longest) {
            longest = now - last;
        }
        last = now;
    }
    (void) printf("P2: the longest time without the processor: %lld us\n",
                  (long long) (longest / 1000));
    check("SRQ_JET_SCHED_003: P2 always has its slots",
          longest <= (OTHER_SLOTS + TOLERANCE), true);
    check("SRQ_JET_SCHED_002: P2 runs only in its slots",
          longest >= (OTHER_SLOTS - TOLERANCE), true);
    (void) printf("P2 DONE: %d failure(s)\n", (int) fails);
    STOP_SELF();
}

static PROCESS_ID_TYPE create_process(const char *name, void (*entry)(void),
                                      PRIORITY_TYPE priority)
{
    RETURN_CODE_TYPE ret;
    PROCESS_ID_TYPE pid = 0;
    PROCESS_ATTRIBUTE_TYPE attrs = {
        .PERIOD = INFINITE_TIME_VALUE,
        .TIME_CAPACITY = INFINITE_TIME_VALUE,
        .STACK_SIZE = STACK_BYTES,
        .BASE_PRIORITY = priority,
        .DEADLINE = SOFT,
        .ENTRY_POINT = (SYSTEM_ADDRESS_TYPE) entry,
    };

    (void) snprintf(attrs.NAME, sizeof(attrs.NAME), "%s", name);
    CREATE_PROCESS(&attrs, &pid, &ret);
    check("CREATE_PROCESS()", ret, NO_ERROR);
    return pid;
}

void main(void)
{
    static const SAMPLING_PORT_NAME_TYPE end_name = "END";
    RETURN_CODE_TYPE ret;

    CREATE_SAMPLING_PORT(end_name, END_SIZE, DESTINATION, END_REFRESH,
                         &end_port, &ret);
    check("CREATE_SAMPLING_PORT()", ret, NO_ERROR);
    START(create_process("WITNESS", witness, WITNESS_PRIORITY), &ret);
    check("START()", ret, NO_ERROR);
    SET_PARTITION_MODE(NORMAL, &ret);
    STOP_SELF();
}
