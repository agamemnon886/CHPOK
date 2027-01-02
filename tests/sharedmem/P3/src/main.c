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
 *
 * Modified by Kirill Brazhnikov, 2027-01-02: jet_shm_look().
 */

/*
	Test of the shared memory objects of POSIX, partition P3: an ARINC 653
	partition, which has none, but sees the memory block with its service.

	The last line is "P3 DONE: <n> failure(s)" (see tests/README).

	MISRA C:2025 Rule 11.1 and Rule 11.3 deviation (this file): ARINC 653
	takes the function of a process as a SYSTEM_ADDRESS_TYPE, and gives the
	address of a memory block as that of bytes.
*/

#include <errno.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <arinc653/memblocks.h>
#include <arinc653/partition.h>
#include <arinc653/process.h>
#include <core/syscall.h>
#include "../../sharedmem.h"

// The place of the block Shared_RAM in config.xml.
#define SHARED_ID 0U
#define STACK_BYTES 8192
#define PRIORITY 50

static QUEUING_PORT_ID_TYPE from_p1;
static QUEUING_PORT_ID_TYPE to_p1;

static void run_checks(void)
{
    static const char block[MAX_NAME_LENGTH] = "Shared_RAM";
    MEMORY_BLOCK_NAME_TYPE name = "Shared_RAM";
    MEMORY_BLOCK_STATUS_TYPE status;
    jet_shm_status_t object;
    volatile uint32_t *numbers;
    RETURN_CODE_TYPE ret;

    await_message(from_p1);
    GET_MEMORY_BLOCK_STATUS(name, &status, &ret);
    check("GET_MEMORY_BLOCK_STATUS()", (int64_t) ret, (int64_t) NO_ERROR);
    numbers = (volatile uint32_t *) status.MEMORY_BLOCK_ADDR;
    check("SRQ_JET_MEM_007: P3 sees all of the block",
          (int64_t) status.MEMORY_BLOCK_SIZE, SHARED_BYTES);
    check("  with what P1 has written", numbers[0], NEW_NUMBER);
    numbers[2 * NUMBERS_PER_PAGE] = NUMBER_OF_P3;
    check("SRQ_JET_MEM_034: but no shared memory object",
          jet_shm_open(block, 0U, 0U, &object), ENOENT);
    check("  nor its status", jet_shm_get_status(block, &object), ENOENT);
    check("  nor that by its number", jet_shm_look(SHARED_ID, &object), ENOENT);
    check("SRQ_JET_MEM_034: it can't create one",
          jet_shm_open(block, JET_SHM_CREATE, JET_SHM_MODE_ALL, &object),
          EACCES);
    send_message(to_p1);
    (void) printf("P3 DONE: %d failure(s)\n", (int) fails);
    STOP_SELF();
}

int main(void)
{
    PROCESS_ATTRIBUTE_TYPE attributes = {
        .PERIOD = INFINITE_TIME_VALUE,
        .TIME_CAPACITY = INFINITE_TIME_VALUE,
        .ENTRY_POINT = (SYSTEM_ADDRESS_TYPE) run_checks,
        .STACK_SIZE = STACK_BYTES,
        .BASE_PRIORITY = PRIORITY,
        .DEADLINE = SOFT
    };
    PROCESS_ID_TYPE process = 0;
    RETURN_CODE_TYPE ret;

    from_p1 = create_port("FROM_P1", DESTINATION);
    to_p1 = create_port("TO_P1", SOURCE);
    (void) strncpy(attributes.NAME, "checks", sizeof(attributes.NAME));
    CREATE_PROCESS(&attributes, &process, &ret);
    check("CREATE_PROCESS()", (int64_t) ret, (int64_t) NO_ERROR);
    START(process, &ret);
    SET_PARTITION_MODE(NORMAL, &ret);
    return 0;
}
