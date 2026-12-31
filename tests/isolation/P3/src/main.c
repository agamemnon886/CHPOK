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
	Test of the isolation of the partitions, partition P3, only on x86_64:
	uses the I/O ports that config.xml gives it, and others. It can use its
	own ones, although P1 and P2 run in between, and each other one is an
	illegal request. The process USER uses one port each time that TEST
	starts it.
*/

/*
	MISRA C:2025 Rule 11.1 deviation (this file): ARINC 653 takes the
	function of a process as a SYSTEM_ADDRESS_TYPE.
*/

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <arinc653/types.h>
#include <arinc653/partition.h>
#include <arinc653/process.h>
#include <arinc653/error.h>
#include <arinc653/time.h>
#include "../../isolation.h"

#define STACK_BYTES 8192
#define TEST_PRIORITY 20
#define USER_PRIORITY 10

// How often P3 writes to the registers of the printer port.
#define ROUNDS 10U

// A port, or two that are next to each other, and whether P3 may use them.
typedef struct {
    uint16_t port;
    bool is_wide; // reads this port and the next one at once
    bool is_allowed;
} use_t;

/*
	The ports at both ends of each range of config.xml, those next to them,
	and some in the middle of the long one. Nothing is at most of these
	ports. The processor also checks the second port of a wide access.
*/
static const use_t uses[] = {
    { 0x376U, false, false }, { 0x377U, false, true },
    { 0x378U, false, true }, { 0x379U, false, false },
    { 0x37aU, false, true }, { 0x37bU, false, false },
    { 0x3d3U, false, false }, { 0x3d4U, false, true },
    { 0x3d5U, false, true }, { 0x3d6U, false, false },
    { 0xfffU, false, false }, { 0x1000U, false, true },
    { 0x1007U, false, true }, { 0x1008U, false, true },
    { 0x1234U, false, true }, { 0x13f8U, false, true },
    { 0x13faU, false, true }, { 0x13fbU, false, false },
    { 0x377U, true, true }, { 0x378U, true, false },
    { 0x379U, true, false }, { 0x37aU, true, false },
    { 0x3d3U, true, false }, { 0x3d4U, true, true },
    { 0x3d5U, true, false },
    // The first port of the computer, and the last one.
    { 0U, false, false }, { 0xffffU, false, false }
};

static PROCESS_ID_TYPE user_pid;

// The place in uses of what USER does, and how often it has got behind it.
static volatile size_t present;
static volatile int32_t survived;
// What it has read.
static volatile uint32_t found;

// The errors that the error handler has got, and the code of the last one.
static volatile int32_t errors;
static volatile int32_t error_code;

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

// Counts the errors and stops the process that has caused them.
static void error_handler(void)
{
    ERROR_STATUS_TYPE status;
    RETURN_CODE_TYPE ret;

    for (;;) {
        GET_ERROR_STATUS(&status, &ret);
        if (ret != NO_ERROR) {
            break;
        }
        errors++;
        error_code = (int32_t) status.ERROR_CODE;
        STOP(status.FAILED_PROCESS_ID, &ret);
    }
    STOP_SELF();
}

/*
	MISRA C:2025 Dir 1.2 and Dir 4.3 deviation (the functions below): the
	instructions for I/O ports are GNU inline assembly, each in a small
	function.
*/

static uint8_t read_port(uint16_t port)
{
    uint8_t value;

    __asm__ volatile ("inb %1, %0" : "=a" (value) : "Nd" (port));
    return value;
}

static uint16_t read_two_ports(uint16_t port)
{
    uint16_t value;

    __asm__ volatile ("inw %1, %0" : "=a" (value) : "Nd" (port));
    return value;
}

static void write_port(uint16_t port, uint8_t value)
{
    __asm__ volatile ("outb %0, %1" : : "a" (value), "Nd" (port));
}

static void user(void)
{
    if (uses[present].is_wide) {
        found = read_two_ports(uses[present].port);
    } else {
        found = read_port(uses[present].port);
    }
    survived++;
    STOP_SELF();
}

// Writes to two registers of the printer port and reads them again.
static void test_registers(void)
{
    uint32_t wrong = 0U;
    RETURN_CODE_TYPE ret;

    for (uint8_t i = 0U; i < ROUNDS; i++) {
        write_port(DATA_PORT, i);
        write_port(CONTROL_PORT, (uint8_t) (i + 1U));
        // P1 and P2 have their slots now.
        TIMED_WAIT(FRAME, &ret);
        if (read_port(DATA_PORT) != i) {
            wrong++;
        }
        if ((read_port(CONTROL_PORT) & CONTROL_LINES) != (i + 1U)) {
            wrong++;
        }
    }
    check("SRQ_JET_MEM_026: wrong values in the registers of P3", wrong, 0);
    check("  errors", errors, 0);
}

static void test(void)
{
    const size_t n = sizeof(uses) / sizeof(uses[0]);
    RETURN_CODE_TYPE ret;

    test_registers();

    for (size_t i = 0U; i < n; i++) {
        present = i;
        survived = 0;
        errors = 0;
        error_code = -1;
        START(user_pid, &ret);
        TIMED_WAIT(FRAME, &ret);
        if (uses[i].is_wide) {
            (void) printf("P3: the ports 0x%x and 0x%x\n",
                          (unsigned) uses[i].port,
                          (unsigned) uses[i].port + 1U);
        } else {
            (void) printf("P3: the port 0x%x\n", (unsigned) uses[i].port);
        }
        if (uses[i].is_allowed) {
            check("SRQ_JET_MEM_026: P3 may use it", survived, 1);
            check("  errors", errors, 0);
        } else {
            check("SRQ_JET_MEM_026: P3 may not use it", survived, 0);
            check("  errors", errors, 1);
            check("  an illegal request", error_code, ILLEGAL_REQUEST);
        }
    }
    (void) printf("P3 DONE: %d failure(s)\n", (int) fails);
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
    RETURN_CODE_TYPE ret;

    CREATE_ERROR_HANDLER((SYSTEM_ADDRESS_TYPE) error_handler, STACK_BYTES,
                         &ret);
    check("CREATE_ERROR_HANDLER()", ret, NO_ERROR);
    user_pid = create_process("USER", user, USER_PRIORITY);
    START(create_process("TEST", test, TEST_PRIORITY), &ret);
    check("START()", ret, NO_ERROR);
    SET_PARTITION_MODE(NORMAL, &ret);
    STOP_SELF();
}
