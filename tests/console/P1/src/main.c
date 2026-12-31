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
	Test of the interrupts for the console, partition P1: writes a text when
	P2 asks for it, and then nothing until P2 has seen how it is sent.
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
#include <arinc653/sampling.h>
#include "../../console.h"

#define STACK_BYTES 8192
#define WRITER_PRIORITY 10

static SAMPLING_PORT_ID_TYPE step_port;
static int32_t fails;

static void check(const char *name, int32_t is_right, int64_t got)
{
    if (is_right != 0) {
        (void) printf("TEST P1: %s: PASS\n", name);
    } else {
        (void) printf("TEST P1: %s: FAIL (%lld)\n", name, (long long) got);
        fails++;
    }
}

static void check_service(const char *name, RETURN_CODE_TYPE ret)
{
    check(name, ret == NO_ERROR, (int64_t) ret);
}

// Before the first message of P2, there is nothing to do.
static step_e read_step(void)
{
    int32_t content = (int32_t) STEP_WAIT;
    MESSAGE_SIZE_TYPE length = 0;
    VALIDITY_TYPE validity = INVALID;
    RETURN_CODE_TYPE ret;

    READ_SAMPLING_MESSAGE(step_port, (MESSAGE_ADDR_TYPE) &content, &length,
                          &validity, &ret);
    if ((ret != NO_ERROR) || (length != STEP_SIZE)) {
        content = (int32_t) STEP_WAIT;
    }
    return (step_e) content;
}

// Numbered lines: "text 01 ......".
static void make_text(char text[])
{
    for (size_t i = 0U; i < LINES; i++) {
        char *line = &text[i * LINE_LENGTH];
        size_t length = (size_t) snprintf(line, LINE_LENGTH, "text %02u ",
                                          (unsigned) i + 1U);

        (void) memset(&line[length], '.', LINE_LENGTH - length);
        line[LINE_LENGTH - 1U] = '\n';
    }
}

static void writer(void)
{
    static char text[TEXT_SIZE];
    size_t written;
    int flushed;

    make_text(text);
    while (read_step() != STEP_WRITE) {
        // P2 waits until the console has sent everything else.
    }
    // One system call: the buffer of stdout has the size of the text.
    written = fwrite(text, 1U, TEXT_SIZE, stdout);
    flushed = fflush(stdout);
    while (read_step() != STEP_END) {
        // Whatever P1 writes now would send some of its text.
    }
    check("the text is written", (written == TEXT_SIZE) && (flushed == 0),
          (int64_t) written);
    (void) printf("P1 DONE: %d failure(s)\n", (int) fails);
    (void) fflush(stdout);
    STOP_SELF();
}

void main(void)
{
    static const SAMPLING_PORT_NAME_TYPE step_name = "STEP";
    static char stdout_buffer[TEXT_SIZE];
    PROCESS_ID_TYPE pid = 0;
    RETURN_CODE_TYPE ret;
    PROCESS_ATTRIBUTE_TYPE attrs = {
        .NAME = "WRITER",
        .PERIOD = INFINITE_TIME_VALUE,
        .TIME_CAPACITY = INFINITE_TIME_VALUE,
        .STACK_SIZE = STACK_BYTES,
        .BASE_PRIORITY = WRITER_PRIORITY,
        .DEADLINE = SOFT,
        .ENTRY_POINT = (SYSTEM_ADDRESS_TYPE) writer,
    };

    (void) setvbuf(stdout, stdout_buffer, _IOFBF, sizeof(stdout_buffer));
    CREATE_SAMPLING_PORT(step_name, STEP_SIZE, DESTINATION, REFRESH,
                         &step_port, &ret);
    check_service("CREATE_SAMPLING_PORT(STEP)", ret);
    CREATE_PROCESS(&attrs, &pid, &ret);
    check_service("CREATE_PROCESS()", ret);
    START(pid, &ret);
    check_service("START()", ret);
    (void) fflush(stdout);
    SET_PARTITION_MODE(NORMAL, &ret);
    STOP_SELF();
}
