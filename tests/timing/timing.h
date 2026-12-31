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
 * Modified by Kirill Brazhnikov, 2026-12-31: the port DOING, write_work() and
 * read_work().
 */

/*
	What the two partitions of the test share: P1 measures when its slots
	start, and P2 makes the load that P1 asks for.
*/

#ifndef TIMING_H
#define TIMING_H

#include <stdint.h>
#include <arinc653/types.h>
#include <arinc653/sampling.h>

// The major frame of config.xml, in ns: a slot of P1, a spare one, one of P2.
#define FRAME 80000000LL

// The sizes of the messages of the ports WORK and DOING, and of LOAD.
#define WORK_SIZE 4
#define LOAD_SIZE 8192

// How long a sample is valid, as in config.xml.
#define REFRESH 1000000000LL

/*
	What P2 does until the next message at the port WORK. It is the content
	of the message, as an int32_t. P2 sends it back at the port DOING when it
	begins with it: until then, it may still wait for the console.
*/
typedef enum {
    WORK_QUIET, // nothing
    WORK_MESSAGES, // writes messages of LOAD_SIZE bytes to its port LOAD
    WORK_CONSOLE, // writes long texts to the console
    WORK_REPORTS, // calls REPORT_APPLICATION_MESSAGE()
    WORK_KERNEL, // makes the kernel write messages with interrupts disabled
    WORK_END // ends the test: prints its last line
} work_e;

// Writes to the port WORK or DOING.
static inline void write_work(SAMPLING_PORT_ID_TYPE port, work_e work)
{
    int32_t content = (int32_t) work;
    RETURN_CODE_TYPE ret;

    WRITE_SAMPLING_MESSAGE(port, (MESSAGE_ADDR_TYPE) &content, WORK_SIZE,
                           &ret);
}

// Reads from the port WORK or DOING. Before the first message, P2 does nothing.
static inline work_e read_work(SAMPLING_PORT_ID_TYPE port)
{
    int32_t content = (int32_t) WORK_QUIET;
    MESSAGE_SIZE_TYPE length = 0;
    VALIDITY_TYPE validity = INVALID;
    RETURN_CODE_TYPE ret;

    READ_SAMPLING_MESSAGE(port, (MESSAGE_ADDR_TYPE) &content, &length,
                          &validity, &ret);
    if ((ret != NO_ERROR) || (length != WORK_SIZE)) {
        content = (int32_t) WORK_QUIET;
    }
    return (work_e) content;
}

#endif // TIMING_H
