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
	Test of the level of an error, partition P2. It reports an error as the
	libraries do if one of their checks fails (assert_os()). config.xml says
	nothing about such an error: it is one of the partition, which stops,
	and P1 looks whether the module goes on.

	When the module has started again, P2 only counts, until P1 shuts down
	the module. Then it must not run any more.
*/

#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <arinc653/types.h>
#include <arinc653/partition.h>
#include <arinc653/process.h>
#include <arinc653/time.h>
#include <core/syscall.h>
#include "../../levels.h"

#define STACK_BYTES 8192
#define PRIORITY 10
// How often P2 counts before it makes its error.
#define ROUNDS 5U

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

static void fail(void)
{
    static const char message[] = "P2: a check of a library has failed\n";
    RETURN_CODE_TYPE ret;

    while (NOTES->alive < ROUNDS) {
        NOTES->alive++;
        TIMED_WAIT(MILLISECOND, &ret);
    }
    (void) pok_error_raise_os_error(message, sizeof(message) - 1U);
    check("SRQ_JET_HM_004: P2 goes on after its error", 1, 0);
    while (NOTES->is_ending == 0U) {
        NOTES->alive++;
        TIMED_WAIT(MILLISECOND, &ret);
    }
}

static void count(void)
{
    RETURN_CODE_TYPE ret;

    (void) printf("P2 DONE: %d failure(s)\n", (int) fails);
    while (NOTES->is_ending == 0U) {
        NOTES->alive++;
        TIMED_WAIT(MILLISECOND, &ret);
    }
    TIMED_WAIT(LATER, &ret);
    check("SRQ_JET_HM_003: P2 goes on after SHUTDOWN", 1, 0);
}

int main(void)
{
    PROCESS_ATTRIBUTE_TYPE attributes = {
        .NAME = "P2",
        .ENTRY_POINT = (SYSTEM_ADDRESS_TYPE) fail,
        .PERIOD = INFINITE_TIME_VALUE,
        .TIME_CAPACITY = INFINITE_TIME_VALUE,
        .STACK_SIZE = STACK_BYTES,
        .BASE_PRIORITY = PRIORITY,
        .DEADLINE = SOFT
    };
    PARTITION_STATUS_TYPE status;
    PROCESS_ID_TYPE id = 0;
    RETURN_CODE_TYPE ret;

    GET_PARTITION_STATUS(&status, &ret);
    NOTES->alive = 0U;
    if (status.START_CONDITION != NORMAL_START) {
        check("SRQ_JET_HM_003: P2 has started again with the module",
              (int64_t) status.START_CONDITION, (int64_t) HM_MODULE_RESTART);
        attributes.ENTRY_POINT = (SYSTEM_ADDRESS_TYPE) count;
    }
    CREATE_PROCESS(&attributes, &id, &ret);
    check("  CREATE_PROCESS()", (int64_t) ret, (int64_t) NO_ERROR);
    START(id, &ret);
    SET_PARTITION_MODE(NORMAL, &ret);
    check("P2 is in the mode NORMAL", 1, 0);
    return 0;
}
