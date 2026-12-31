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

// The checks of alarm().

/*
	MISRA C:2025 Rule 21.5 and Rule 21.10 deviation (this file): alarm()
	sends a signal after a time.
*/

#include <signal.h>
#include <stddef.h>
#include <stdint.h>
#include <time.h>
#include <unistd.h>
#include "timers.h"

void test_alarm(void)
{
    const struct timespec interval = spec_of(300 * MILLISECOND);
    timer_t timers[TIMERS];
    siginfo_t info;
    int64_t begin;

    // alarm() has a timer of its own.
    for (uint32_t i = 0U; i < (uint32_t) TIMERS; i++) {
        timers[i] = create_timer(SIGUSR1);
    }
    wait_for_window();
    begin = now();
    check("SRQ_LIBC_TIMER_018: no alarm before", alarm(1U), 0);
    check("  the signal", await(SIGALRM, 2 * SECOND, &info), SIGALRM);
    check_time("SRQ_LIBC_TIMER_015: after a second", now(), begin + SECOND);
    check("  si_code", info.si_code, SI_ALARM);
    check("  si_value", info.si_value.sival_int, 0);
    check("  only once", await(SIGALRM, 2 * SECOND, NULL), 0);
    check("  then there is no alarm", alarm(5U), 0);
    check("SRQ_LIBC_TIMER_018: the seconds of the last one", alarm(3U), 5);
    (void) nanosleep(&interval, NULL);
    check("SRQ_LIBC_TIMER_018: 2.7 s are 3", alarm(1U), 3);
    check("SRQ_LIBC_TIMER_015: 0 cancels it", alarm(0U), 1);
    check("  there is none any more", alarm(0U), 0);
    check("  no signal", await(SIGALRM, 2 * SECOND, NULL), 0);
    check("  the most seconds", alarm(UINT32_MAX), 0);
    check("  all of them are left", alarm(0U), UINT32_MAX);
    for (uint32_t i = 0U; i < (uint32_t) TIMERS; i++) {
        check("  timer_delete()", timer_delete(timers[i]), 0);
    }
}
