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
	Test of the signals of POSIX, partition P2: what they do by default to a
	partition without an error handler.

	The partition starts twice. The first time, main() sends SIGTERM to
	itself: this is an application error, for which config.xml has the
	action COLD_START. The second time, it sends SIGSTOP: the partition goes
	to the IDLE mode for good, and none of its threads runs again. One that
	still does writes a line with "FAIL", before P1 ends the test.

	MISRA C:2025 Rule 19.2 deviation (this file): the value of a signal is a
	union in the standard.

	MISRA C:2025 Rule 21.5 deviation (this file): it tests <signal.h>.
*/

#include <pthread.h>
#include <sched.h>
#include <signal.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <unistd.h>
#include <arinc653/types.h>
#include <arinc653/partition.h>
#include <arinc653/queueing.h>
#include <arinc653/time.h>

#define MILLISECOND 1000000LL
// The other thread runs when main() has long sent the signal.
#define LATER (100 * MILLISECOND)

// The port for the message to P1, as in config.xml.
#define END_BYTES 4
#define END_MESSAGES 1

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

static void *run_later(void *arg)
{
    RETURN_CODE_TYPE ret;

    TIMED_WAIT(LATER, &ret);
    check("SRQ_LIBC_SIGNAL_016: a thread runs after SIGSTOP", 1, 0);
    return arg;
}

// Tells P1 that this partition will stop.
static void send_end(void)
{
    static uint8_t message[END_BYTES];
    QUEUING_PORT_ID_TYPE port = 0;
    RETURN_CODE_TYPE ret;

    CREATE_QUEUING_PORT("END_OUT", END_BYTES, END_MESSAGES, SOURCE, FIFO, &port,
                        &ret);
    check("the port for the message to P1", (int64_t) ret, (int64_t) NO_ERROR);
    SEND_QUEUING_MESSAGE(port, message, END_BYTES, 0, &ret);
    check("  the message", (int64_t) ret, (int64_t) NO_ERROR);
}

int main(void)
{
    const union sigval value = { .sival_int = 0 };
    PARTITION_STATUS_TYPE status;
    RETURN_CODE_TYPE ret;
    pthread_t thread;

    GET_PARTITION_STATUS(&status, &ret);
    if (status.START_CONDITION == NORMAL_START) {
        // The Identifier is 0: the least one.
        check("SRQ_LIBC_UNISTD_005: getpid()", getpid(), 1);
        (void) sigqueue(getpid(), SIGTERM, value);
        check("SRQ_LIBC_SIGNAL_015: the partition goes on after SIGTERM", 1, 0);
    }

    check("SRQ_LIBC_SIGNAL_015: SIGTERM has started the partition again",
          (int64_t) status.START_CONDITION, (int64_t) HM_PARTITION_RESTART);
    check("  a thread that runs later",
          pthread_create(&thread, NULL, run_later, NULL), 0);
    send_end();
    (void) printf("P2 DONE: %d failure(s)\n", (int) fails);
    (void) fflush(stdout);
    (void) sigqueue(getpid(), SIGSTOP, value);
    check("SRQ_LIBC_SIGNAL_016: the partition goes on after SIGSTOP", 1, 0);
    return 0;
}
