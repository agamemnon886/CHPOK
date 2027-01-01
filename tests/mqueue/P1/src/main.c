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
 * Modified by Kirill Brazhnikov, 2027-01-01: test_close().
 */

/*
	Test of the message queues of POSIX, in a POSIX partition.

	main() has the priority 119. The threads A to D do what it tells them
	(queues.h), and write what they have done into a log. Those with a lower
	priority run when main() waits, those with a higher one at once. So the
	log shows which thread gets a message, and when.

	A check is named after the requirement that it verifies. The last line
	is "P1 DONE: <n> failure(s)" (see tests/README).
*/

#include <signal.h>
#include <stddef.h>
#include <stdio.h>
#include "queues.h"

/*
	MISRA C:2025 Rule 21.5 deviation: main() and its threads block all
	signals; only the checks of signals let them come.
*/
int main(void)
{
    sigset_t all;

    (void) sigfillset(&all);
    (void) pthread_sigmask(SIG_SETMASK, &all, NULL);
    create_workers();
    test_open();
    test_messages();
    test_waiting();
    test_signals();
    test_notify();
    test_close();
    test_descriptors();
    (void) printf("P1 DONE: %d failure(s)\n", (int) fails);
    return 0;
}
