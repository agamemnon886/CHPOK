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
	Test of the clocks and timers of POSIX, partition P2: its config.xml has
	<Timers Count="0"/>, so it can use alarm(), but no other timer.

	The partition starts twice: SIGALRM ends it, as no function handles the
	signal. This is an application error, for which config.xml has the
	action COLD_START.

	MISRA C:2025 Rule 21.5 and Rule 21.10 deviation (this file): it tests
	alarm() and timer_create().
*/

#include <errno.h>
#include <signal.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <time.h>
#include <unistd.h>
#include <arinc653/partition.h>
#include <arinc653/types.h>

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

int main(void)
{
    PARTITION_STATUS_TYPE status;
    RETURN_CODE_TYPE ret;
    timer_t timer = 0;

    GET_PARTITION_STATUS(&status, &ret);
    if (status.START_CONDITION == NORMAL_START) {
        check("SRQ_LIBC_TIMER_004: no timer without a place for it",
              timer_create(CLOCK_MONOTONIC, NULL, &timer), -1);
        check("  errno", errno, EAGAIN);
        check("SRQ_LIBC_TIMER_015: alarm() works all the same", alarm(1U), 0);
        (void) pause();
        check("SRQ_LIBC_TIMER_015: the partition goes on after SIGALRM", 1, 0);
    }

    check("SRQ_LIBC_TIMER_015: SIGALRM has started the partition again",
          (int64_t) status.START_CONDITION, (int64_t) HM_PARTITION_RESTART);
    check("SRQ_LIBC_TIMER_018: then no alarm is left", alarm(0U), 0);
    (void) printf("P2 DONE: %d failure(s)\n", (int) fails);
    return 0;
}
