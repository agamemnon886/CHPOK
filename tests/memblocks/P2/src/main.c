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
 * Modified by Kirill Brazhnikov, 2026-12-27: the name of P1's block has 30
 * characters.
 */

/*
 * Test of memory blocks, partition P2: it may only read the shared RAM and the
 * device. It checks that the RAM is the one that P1 has written to, that it
 * reads the same device, that a write to either is a memory violation of the
 * process, and that it doesn't get the block that only P1 may access.
 *
 * MISRA C:2025 Rule 11.1, Rule 11.4 and Rule 11.5 deviation (this file): ARINC
 * 653 takes the function of a process as a SYSTEM_ADDRESS_TYPE. The address of
 * a block is compared with that of the configuration as a number, and the
 * block, which is aligned to a page, is read as 32-bit words.
 *
 * The last line is "P2 DONE: <n> failure(s)" (see tests/README).
 */
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <arinc653/types.h>
#include <arinc653/partition.h>
#include <arinc653/process.h>
#include <arinc653/time.h>
#include <arinc653/error.h>
#include <arinc653/memblocks.h>
#include "../../blocks.h"

#define MS 1000000LL /* SYSTEM_TIME_TYPE is in ns */
#define STACK_BYTES 8192

/* The most waits of 1 ms for P1 to write its pattern. */
#define MAX_WAITS 1000

static volatile uint32_t *ram;
static volatile uint32_t *regs;
static PROCESS_ID_TYPE ram_pid;
static PROCESS_ID_TYPE device_pid;

/* The process of the last memory violation, their number, and whether a write
 * was carried out. */
static volatile PROCESS_ID_TYPE failed_pid;
static volatile int32_t violations;
static volatile int32_t written;

static int32_t fails;

static void check(const char *name, int64_t got, int64_t want)
{
    if (got == want) {
        (void) printf("TEST P2 %s: PASS\n", name);
    } else {
        (void) printf("TEST P2 %s: FAIL (got 0x%llx, want 0x%llx)\n", name,
                      (unsigned long long) got, (unsigned long long) want);
        fails++;
    }
}

/* Checks what the kernel says about a block, and returns its address. */
static void *check_status(const MEMORY_BLOCK_NAME_TYPE name, uintptr_t address,
                          uint32_t size, MEMORY_BLOCK_MODE_TYPE mode)
{
    MEMORY_BLOCK_STATUS_TYPE status = { NULL, MB_READ, 0 };
    RETURN_CODE_TYPE ret;

    (void) printf("P2 block %s\n", name);
    GET_MEMORY_BLOCK_STATUS(name, &status, &ret);
    check("SRQ_JET_MEM_005: GET_MEMORY_BLOCK_STATUS()", ret, NO_ERROR);
    check("SRQ_JET_MEM_004: the address of the block",
          (int64_t) (uintptr_t) status.MEMORY_BLOCK_ADDR, (int64_t) address);
    check("SRQ_JET_MEM_004: its size", status.MEMORY_BLOCK_SIZE, size);
    check("SRQ_JET_MEM_004: its access", status.MEMORY_BLOCK_MODE, mode);
    return status.MEMORY_BLOCK_ADDR;
}

/* Creates a process; returns its ID. */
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

/* Counts the memory violations and stops the processes that caused them. */
static void error_handler(void)
{
    ERROR_STATUS_TYPE status;
    RETURN_CODE_TYPE ret;

    for (;;) {
        GET_ERROR_STATUS(&status, &ret);
        if (ret != NO_ERROR) {
            break;
        }
        check("the error is a memory violation", status.ERROR_CODE,
              MEMORY_VIOLATION);
        failed_pid = status.FAILED_PROCESS_ID;
        violations++;
        STOP(status.FAILED_PROCESS_ID, &ret);
        check("STOP() of the process", ret, NO_ERROR);
    }
    STOP_SELF();
}

/* The processes that write to a block that the partition may only read. */
static void write_ram(void)
{
    ram[0] = 0U;
    written++;
    STOP_SELF();
}

static void write_device(void)
{
    regs[DEVICE_ID] = 0U;
    written++;
    STOP_SELF();
}

/* Starts a process that writes, and checks that it was stopped. */
static void check_violation(const char *name, PROCESS_ID_TYPE pid)
{
    RETURN_CODE_TYPE ret;
    int32_t before = violations;

    (void) printf("P2 writes to the %s\n", name);
    START(pid, &ret);
    check("START()", ret, NO_ERROR);
    TIMED_WAIT(MS, &ret);
    check("SRQ_JET_MEM_004: a write is a memory violation",
          violations - before, 1);
    check("  of the process that writes", failed_pid, pid);
    check("  and is not carried out", written, 0);
}

static void test_process(void)
{
    static const MEMORY_BLOCK_NAME_TYPE shared_name = "Shared_RAM";
    static const MEMORY_BLOCK_NAME_TYPE device_name = "Device";
    MEMORY_BLOCK_NAME_TYPE p1_name;
    MEMORY_BLOCK_STATUS_TYPE status;
    RETURN_CODE_TYPE ret;
    uint32_t other = 0U;

    ram = (volatile uint32_t *) check_status(shared_name, RAM_ADDRESS,
                                             RAM_SIZE, MB_READ);
    regs = (volatile uint32_t *) check_status(device_name, DEVICE_ADDRESS,
                                              DEVICE_SIZE, MB_READ);
    (void) memcpy(p1_name, P1_RAM_NAME, sizeof(p1_name));
    GET_MEMORY_BLOCK_STATUS(p1_name, &status, &ret);
    check("SRQ_JET_MEM_005: a block that only P1 may access", ret,
          INVALID_CONFIG);

    for (int32_t i = 0; (i < MAX_WAITS) && (ram[RAM_WORDS - 1U] != RAM_READY);
         i++) {
        TIMED_WAIT(MS, &ret);
    }
    check("SRQ_JET_MEM_014: P1 has written to the shared RAM",
          ram[RAM_WORDS - 1U], RAM_READY);
    for (uint32_t i = 0U; i < (RAM_WORDS - 1U); i++) {
        if (ram[i] != PATTERN(i)) {
            other++;
        }
    }
    check("SRQ_JET_MEM_014: words that are not those of P1", other, 0);
    check("SRQ_JET_MEM_021: the identification of the device",
          regs[DEVICE_ID] & DEVICE_ID_MASK, DEVICE_ID_VALUE);

    check_violation("shared RAM", ram_pid);
    check("  the RAM is as it was", ram[0], PATTERN(0U));
    check_violation("device", device_pid);

    (void) printf("P2 DONE: %d failure(s)\n", (int) fails);
    STOP_SELF();
}

void main(void)
{
    RETURN_CODE_TYPE ret;

    CREATE_ERROR_HANDLER((SYSTEM_ADDRESS_TYPE) error_handler, STACK_BYTES,
                         &ret);
    check("CREATE_ERROR_HANDLER()", ret, NO_ERROR);
    ram_pid = create_process("WRITE_RAM", write_ram, 20);
    device_pid = create_process("WRITE_DEVICE", write_device, 20);
    START(create_process("TEST", test_process, 10), &ret);
    check("START()", ret, NO_ERROR);
    SET_PARTITION_MODE(NORMAL, &ret);
    /* Reached only if the partition could not go to NORMAL mode. */
    check("SET_PARTITION_MODE(NORMAL)", ret, NO_ERROR);
    STOP_SELF();
}
