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
	Test of the clocks and timers of POSIX, partition P3: its config.xml has
	no element <Timers>. It has no timers, but can sleep.

	MISRA C:2025 Rule 21.10 deviation (this file): it tests timer_create()
	and nanosleep().
*/

#include <errno.h>
#include <pthread.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <time.h>
#include <kernel_shared_data.h>

#define MILLISECOND 1000000
#define SECOND 1000000000LL
// The main process, the thread that runs main(), the one of <Threads>, and the
// error handler.
#define PROCESSES 4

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

static int64_t now(void)
{
    struct timespec value = { .tv_sec = 0, .tv_nsec = 0 };

    (void) clock_gettime(CLOCK_MONOTONIC, &value);
    return ((int64_t) value.tv_sec * SECOND) + value.tv_nsec;
}

static void *do_nothing(void *arg)
{
    return arg;
}

int main(void)
{
    const struct timespec interval = { .tv_sec = 0, .tv_nsec = MILLISECOND };
    const int64_t begin = now();
    timer_t timer = 0;
    pthread_t thread;

    check("SRQ_LIBC_TIMER_016: libc has no thread of its own",
          (int64_t) kshd.max_n_threads, PROCESSES);
    check("  the thread of <Threads>",
          pthread_create(&thread, NULL, do_nothing, NULL), 0);
    check("  no other one", pthread_create(&thread, NULL, do_nothing, NULL),
          EAGAIN);
    check("SRQ_LIBC_TIMER_004: there is no timer",
          timer_create(CLOCK_MONOTONIC, NULL, &timer), -1);
    check("  errno", errno, EAGAIN);
    check("  the ID 0", timer_delete(0), -1);
    check("  errno", errno, EINVAL);
    check("SRQ_LIBC_TIMER_001: nanosleep()", nanosleep(&interval, NULL), 0);
    check("  it lasts long enough", (now() - begin) >= MILLISECOND, 1);
    (void) printf("P3 DONE: %d failure(s)\n", (int) fails);
    return 0;
}
