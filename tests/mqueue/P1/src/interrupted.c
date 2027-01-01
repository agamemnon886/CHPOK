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
 */

// The checks of waits at a message queue that a signal interrupts.

/*
	MISRA C:2025 Rule 21.5 and Rule 21.10 deviation (this file): it tests
	what the signals of <signal.h> do, and the time limits of <time.h>.
*/

#include <signal.h>
#include <stddef.h>
#include <stdint.h>
#include <arinc653/types.h>
#include <arinc653/time.h>
#include <kernel_shared_data.h>
#include "queues.h"

// An address at which there is no code.
#define NOWHERE 0x10U
/*
	How many moments test_moments() tries, and how far they are apart, in
	nanoseconds: see tests/signals/P1/src/service.c.
*/
#define MOMENTS 256
#define MOMENT 853

static volatile int next_signo;

static void answer(int signo)
{
    const int next = next_signo;

    (void) signo;
    note("h");
    next_signo = 0;
    if (next != 0) {
        send_signal(next);
    }
}

// Sends a signal to A, which waits, and lets it run.
static void interrupt(int signo)
{
    send_signal(signo);
    settle();
}

static void test_receiving(void)
{
    worker_t *a = worker_of('A');

    start('A', LOW, "u0r");
    settle();
    interrupt(FAILS);
    check_log("SRQ_LIBC_SIGNAL_029: mq_receive() fails", "h Ar:EINTR");
    check("  mq_send()", send_text(COMMANDS, "left", 1U), 0);
    check_message("  A doesn't wait any more", COMMANDS, "left", 1U);
    start('A', LOW, "0r");
    settle();
    start('B', LOW, "0r");
    settle();
    interrupt(RESTARTS);
    check_log("SRQ_LIBC_SIGNAL_029: with SA_RESTART it goes on", "h");
    check("  mq_send()", send_text(COMMANDS, "ok", 1U), 0);
    settle();
    check_log("  with its place before B", "Ar=ok/1");
    check("  mq_send()", send_text(COMMANDS, "B's", 1U), 0);
    settle();
    check_log("  then B", "Br=B's/1");

    a->limit = in(SECOND);
    start('A', LOW, "0q");
    settle();
    interrupt(FAILS);
    check_log("SRQ_LIBC_SIGNAL_029: mq_timedreceive() fails", "h Aq:EINTR");
    a->limit = in(4 * MAJOR_FRAME);
    start('A', LOW, "0q");
    settle();
    interrupt(RESTARTS);
    check_log("  with SA_RESTART it goes on", "h");
    settle();
    settle();
    settle();
    check_log("SRQ_LIBC_SIGNAL_029: until the time that it had before",
              "Aq:ETIMEDOUT");

    // The function of a signal that lets it go on gets one that doesn't.
    next_signo = FAILS;
    start('A', LOW, "0r");
    settle();
    interrupt(RESTARTS);
    check_log("SRQ_LIBC_SIGNAL_029: two signals, one lets it fail",
              "h h Ar:EINTR");

    // A has the message when the signal comes.
    start('A', LOW, "0r");
    settle();
    check("  mq_send()", send_text(COMMANDS, "first", 1U), 0);
    interrupt(FAILS);
    check_log("SRQ_LIBC_MQ_015: first the message, then the signal",
              "h Ar=first/1");
}

static void test_sending(void)
{
    worker_t *a = worker_of('A');

    check("  mq_send()", send_text(SINGLE, "full", 1U), 0);
    start_send('A', LOW, "1s", "a", 2U);
    settle();
    interrupt(FAILS);
    check_log("SRQ_LIBC_SIGNAL_029: mq_send() fails", "h As:EINTR");
    check_message("  the message that is there", SINGLE, "full", 1U);
    check_count("  that of A doesn't come", SINGLE, 0);
    check("  mq_send()", send_text(SINGLE, "full", 1U), 0);
    start('A', LOW, "1s");
    settle();
    interrupt(RESTARTS);
    check_log("SRQ_LIBC_SIGNAL_029: with SA_RESTART it goes on", "h");
    check_message("  the message that is there", SINGLE, "full", 1U);
    check_message("  that of A", SINGLE, "a", 2U);
    settle();
    check_log("  A goes on", "As");

    check("  mq_send()", send_text(SINGLE, "full", 1U), 0);
    a->limit = in(SECOND);
    start('A', LOW, "1t");
    settle();
    interrupt(FAILS);
    check_log("SRQ_LIBC_SIGNAL_029: mq_timedsend() fails", "h At:EINTR");
    a->limit = in(4 * MAJOR_FRAME);
    start('A', LOW, "1t");
    settle();
    interrupt(RESTARTS);
    settle();
    settle();
    settle();
    check_log("  with SA_RESTART it goes on until the time", "h At:ETIMEDOUT");
}

/*
	As long as the library isn't where it should be, a function that waits
	for a signal tries again and again. The signal is then handled at the
	moment at which main() changes this: at each one, the function has to
	see that, also if it has looked for it just before, and is about to
	wait.
*/
static void test_moments(const char *name, const char *steps)
{
    const uintptr_t entry = kshd.signal_entry;
    const worker_t *a = worker_of('A');
    int32_t overlooked = 0;

    for (int64_t i = 0; i < MOMENTS; i++) {
        RETURN_CODE_TYPE ret;

        start('A', LOW, steps);
        settle();
        kshd.signal_entry = NOWHERE;
        send_signal(FAILS);
        TIMED_WAIT(MILLISECOND + (i * MOMENT), &ret);
        kshd.signal_entry = entry;
        settle();
        if (a->returns == 0) {
            overlooked++;
            // Another signal lets it go on.
            interrupt(FAILS);
        }
        empty_log();
    }
    check(name, overlooked, 0);
}

void test_signals(void)
{
    const struct sigaction fails_action = { .sa_handler = answer };
    const struct sigaction restarts_action = {
        .sa_handler = answer,
        .sa_flags = SA_RESTART
    };

    check("  sigaction()", sigaction(FAILS, &fails_action, NULL), 0);
    check("  sigaction(), SA_RESTART",
          sigaction(RESTARTS, &restarts_action, NULL), 0);
    test_receiving();
    test_moments("SRQ_LIBC_SIGNAL_029: mq_receive() overlooks no signal", "0r");
    test_sending();
    test_moments("SRQ_LIBC_SIGNAL_029: nor does mq_send()", "1s");
    check_message("  the message that is there", SINGLE, "full", 1U);
}
