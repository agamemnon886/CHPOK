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
	What the two partitions of the test share: P2 tells P1 at the port STEP
	when it has to write its text.
*/

#ifndef CONSOLE_H
#define CONSOLE_H

#include <stdint.h>

// The size of the messages of the port STEP, as in config.xml.
#define STEP_SIZE 4

// How long a sample is valid, as in config.xml.
#define REFRESH 1000000000LL

// What P1 has to do: the content of the last message, as an int32_t.
typedef enum {
    STEP_WAIT, // nothing yet
    STEP_WRITE, // write its text, and then nothing more
    STEP_END // end the test: print its last lines
} step_e;

/*
	The text of P1: numbered lines, fewer characters than the output buffer
	of the kernel takes from one partition (CONS_SHARE_SIZE, 2048). So P1
	doesn't wait, and only the timer sends the text on.
*/
#define LINE_LENGTH 64U
#define LINES 30U
#define TEXT_SIZE (LINE_LENGTH * LINES)

#endif // CONSOLE_H
