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
	What the two partitions of the test share: P1 measures when its slots
	start, and P2 makes the load that P1 asks for.
*/

#ifndef TIMING_H
#define TIMING_H

#include <stdint.h>

// The major frame of config.xml, in ns: a slot of P1, a spare one, one of P2.
#define FRAME 80000000LL

// The sizes of the messages of the ports WORK and LOAD.
#define WORK_SIZE 4
#define LOAD_SIZE 8192

// How long a sample is valid, as in config.xml.
#define REFRESH 1000000000LL

/*
	What P2 does until the next message at the port WORK. It is the content
	of the message, as an int32_t.
*/
typedef enum {
    WORK_QUIET, // nothing
    WORK_MESSAGES, // writes messages of LOAD_SIZE bytes to its port LOAD
    WORK_CONSOLE, // writes long texts to the console
    WORK_REPORTS, // calls REPORT_APPLICATION_MESSAGE()
    WORK_KERNEL, // makes the kernel write messages with interrupts disabled
    WORK_END // ends the test: prints its last line
} work_e;

#endif // TIMING_H
