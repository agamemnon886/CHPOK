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
 * Modified by Kirill Brazhnikov, 2026-12-31: the functions that handle signals.
 */

/*
	Test of the signals of POSIX, partition P1: the functions. Here are the
	checks of the sets and of the waits for a signal; handlers.c has those
	of sigaction(), interrupted.c what a signal does to a wait, faults.c the
	mistakes that become signals, and service.c the part of the kernel.

	main() has the priority 119 and blocks all signals, and so do the
	threads A to E that it creates. They do what it tells them (signals.h),
	and write what they have done into a log. Those with a lower priority
	run when main() waits, those with a higher one at once. So the log shows
	which thread gets a signal, and when. The process P is one of ARINC 653:
	it can use the functions, but no signal goes to it.

	The error handler stops a thread that a signal wants to end, with the
	whole partition. So the test can try all these signals. What happens
	without an error handler is the test of P2.

	A check is named after the requirement that it verifies. The last line
	is "P1 DONE: <n> failure(s)" (see tests/README).

	MISRA C:2025 Rule 21.5 deviation (this file): it tests <signal.h>.
*/

#include <pthread.h>
#include <signal.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <arinc653/queueing.h>
#include "signals.h"

// P2 has long finished then: it has stopped, or has written a line with "FAIL".
#define END (20 * MAJOR_FRAME)
// The port for the message of P2, as in config.xml.
#define END_BYTES 4
#define END_MESSAGES 4

static QUEUING_PORT_ID_TYPE end_port;

static void create_port(void)
{
    RETURN_CODE_TYPE ret;

    CREATE_QUEUING_PORT("END_IN", END_BYTES, END_MESSAGES, DESTINATION, FIFO,
                        &end_port, &ret);
    check("the port for the message of P2", (int64_t) ret, (int64_t) NO_ERROR);
}

// P2 sends a message each time before it wants to stop.
static void check_end(void)
{
    uint8_t message[END_BYTES];
    MESSAGE_SIZE_TYPE length;
    int32_t messages = 0;
    RETURN_CODE_TYPE ret;

    RECEIVE_QUEUING_MESSAGE(end_port, 0, message, &length, &ret);
    while (ret == NO_ERROR) {
        messages++;
        RECEIVE_QUEUING_MESSAGE(end_port, 0, message, &length, &ret);
    }
    check("SRQ_LIBC_SIGNAL_016: P2 has stopped once, and for good", messages,
          1);
}

int main(void)
{
    create_port();
    test_sets();
    test_masks();
    create_workers();
    test_pending();
    test_waiting();
    test_actions();
    test_handlers();
    test_interrupted();
    test_faults();
    test_service();
    while (now() < END) {
        settle();
    }
    check_end();
    (void) printf("P1 DONE: %d failure(s)\n", (int) fails);
    return 0;
}
