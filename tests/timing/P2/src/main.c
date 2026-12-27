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
	Test of the start of the slots, partition P2: makes the load that P1
	asks for (timing.h). It works without a pause until its slot ends, in
	the middle of a call of the kernel if the load is one: the slot of P1
	has to start in time all the same.
*/

/*
	MISRA C:2025 Rule 11.1 deviation (this file): ARINC 653 takes the
	function of a process as a SYSTEM_ADDRESS_TYPE.
*/

#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <arinc653/types.h>
#include <arinc653/partition.h>
#include <arinc653/process.h>
#include <arinc653/error.h>
#include <arinc653/sampling.h>
#include <core/syscall.h>
#include "../../timing.h"

#define STACK_BYTES 8192
#define WORKER_PRIORITY 10

/*
	The console gets the text in lines of LINE_LENGTH characters, and
	LINES of them in one system call.
*/
#define LINE_LENGTH 64U
#define LINES 64U
#define TEXT_SIZE (LINE_LENGTH * LINES)

// No system call has this number.
#define NO_SYSCALL ((pok_syscall_id_e) 1000)

static SAMPLING_PORT_ID_TYPE work_port;
static SAMPLING_PORT_ID_TYPE load_port;

static uint32_t kernel_lines;
static int32_t fails;

static void check_service(const char *name, RETURN_CODE_TYPE ret)
{
    if (ret == NO_ERROR) {
        (void) printf("TEST P2: %s: PASS\n", name);
    } else {
        (void) printf("TEST P2: %s: FAIL (%d)\n", name, (int) ret);
        fails++;
    }
}

// What P1 wants now. Before its first message, there is nothing to do.
static work_e get_work(void)
{
    int32_t work = (int32_t) WORK_QUIET;
    MESSAGE_SIZE_TYPE length = 0;
    VALIDITY_TYPE validity = INVALID;
    RETURN_CODE_TYPE ret;

    READ_SAMPLING_MESSAGE(work_port, (MESSAGE_ADDR_TYPE) &work, &length,
                          &validity, &ret);
    if ((ret != NO_ERROR) || (length != WORK_SIZE)) {
        work = (int32_t) WORK_QUIET;
    }
    return (work_e) work;
}

// Numbered lines: "load 000001 ......", so that the console shows a loss.
static void write_text(void)
{
    static char text[TEXT_SIZE];
    static uint32_t number = 0U;

    for (size_t i = 0U; i < LINES; i++) {
        char *line = &text[i * LINE_LENGTH];
        size_t length;

        number++;
        length = (size_t) snprintf(line, LINE_LENGTH, "load %06u ",
                                   (unsigned) number);
        (void) memset(&line[length], '.', LINE_LENGTH - length);
        line[LINE_LENGTH - 1U] = '\n';
    }
    (void) fwrite(text, 1U, TEXT_SIZE, stdout);
    (void) fflush(stdout);
}

/*
	A system call that doesn't exist is an error of P2, for which the kernel
	writes the line "Tried to use syscall 1000" on the console, with
	interrupts disabled.
*/
static void make_kernel_write(void)
{
    (void) pok_syscall1(NO_SYSCALL, 0U);
    kernel_lines++;
}

// The error of make_kernel_write(): WORKER goes on after it.
static void error_handler(void)
{
    ERROR_STATUS_TYPE status;
    RETURN_CODE_TYPE ret;

    do {
        GET_ERROR_STATUS(&status, &ret);
        if ((ret == NO_ERROR) && (status.ERROR_CODE != ILLEGAL_REQUEST)) {
            fails++;
        }
    } while (ret == NO_ERROR);
    STOP_SELF();
}

/*
	After its wrong system calls, P2 says how many lines the kernel has
	written: console.py compares this with what the console shows. The text
	behind it is more than the output buffer of the kernel takes from P2. So
	P2 only goes on when the console has the lines of the kernel, and the
	kernel has had room to say how many characters are lost.
*/
static void end_kernel_lines(void)
{
    (void) printf("P2: the kernel has written %u lines\n",
                  (unsigned) kernel_lines);
    (void) fflush(stdout);
    write_text();
}

static void worker(void)
{
    static const char report[] =
        "a message for the health monitor, as long as most of them are";
    static APEX_BYTE message[LOAD_SIZE];
    RETURN_CODE_TYPE ret;
    work_e work = WORK_QUIET;

    while (work != WORK_END) {
        work_e before = work;

        work = get_work();
        if ((before == WORK_KERNEL) && (work != WORK_KERNEL)) {
            end_kernel_lines();
        }
        switch (work) {
            case WORK_MESSAGES:
                WRITE_SAMPLING_MESSAGE(load_port, message, LOAD_SIZE, &ret);
                break;
            case WORK_CONSOLE:
                write_text();
                break;
            case WORK_REPORTS:
                REPORT_APPLICATION_MESSAGE((const APEX_BYTE *) report,
                                           (MESSAGE_SIZE_TYPE) strlen(report),
                                           &ret);
                break;
            case WORK_KERNEL:
                make_kernel_write();
                break;
            case WORK_QUIET:
            case WORK_END:
            default:
                // Nothing to do.
                break;
        }
    }
    (void) printf("P2 DONE: %d failure(s)\n", (int) fails);
    (void) fflush(stdout);
    STOP_SELF();
}

void main(void)
{
    static const SAMPLING_PORT_NAME_TYPE work_name = "WORK";
    static const SAMPLING_PORT_NAME_TYPE load_name = "LOAD";
    // With a buffer of this size, a whole text is one system call.
    static char stdout_buffer[TEXT_SIZE];
    PROCESS_ID_TYPE pid = 0;
    RETURN_CODE_TYPE ret;
    PROCESS_ATTRIBUTE_TYPE attrs = {
        .NAME = "WORKER",
        .PERIOD = INFINITE_TIME_VALUE,
        .TIME_CAPACITY = INFINITE_TIME_VALUE,
        .STACK_SIZE = STACK_BYTES,
        .BASE_PRIORITY = WORKER_PRIORITY,
        .DEADLINE = SOFT,
        .ENTRY_POINT = (SYSTEM_ADDRESS_TYPE) worker,
    };

    (void) setvbuf(stdout, stdout_buffer, _IOFBF, sizeof(stdout_buffer));
    CREATE_SAMPLING_PORT(work_name, WORK_SIZE, DESTINATION, REFRESH,
                         &work_port, &ret);
    check_service("CREATE_SAMPLING_PORT(WORK)", ret);
    CREATE_SAMPLING_PORT(load_name, LOAD_SIZE, SOURCE, REFRESH, &load_port,
                         &ret);
    check_service("CREATE_SAMPLING_PORT(LOAD)", ret);
    CREATE_ERROR_HANDLER((SYSTEM_ADDRESS_TYPE) error_handler, STACK_BYTES,
                         &ret);
    check_service("CREATE_ERROR_HANDLER()", ret);
    CREATE_PROCESS(&attrs, &pid, &ret);
    check_service("CREATE_PROCESS()", ret);
    START(pid, &ret);
    check_service("START()", ret);
    (void) fflush(stdout);
    SET_PARTITION_MODE(NORMAL, &ret);
    STOP_SELF();
}
