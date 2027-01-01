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

/*
	Test of the values that each thread has for itself, partition P2. Its
	configuration has no Keys, so it can create none, and its threads have
	no values.

	The last line is "P2 DONE: <n> failure(s)" (see tests/README).
*/

#include <errno.h>
#include <pthread.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <time.h>

/*
	MISRA C:2025 Rule 21.10 deviation (this file): it waits for a time of
	<time.h>.
*/

#define MILLISECOND 1000000L

static int32_t item;
static volatile int32_t runs;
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

static void destroy(void *value)
{
    (void) printf("TEST a destructor: FAIL (%d)\n", (int) (value != NULL));
}

static void *run(void *arg)
{
    (void) pthread_setspecific(1U, &item);
    runs++;
    return arg;
}

int main(void)
{
    const struct timespec interval = {
        .tv_sec = 0,
        .tv_nsec = 50L * MILLISECOND
    };
    pthread_key_t key = 0U;
    pthread_t thread;

    check("SRQ_LIBC_PTHREAD_060: pthread_key_create() without Keys",
          pthread_key_create(&key, destroy), EAGAIN);
    check("  nothing is stored", (int64_t) key, 0);
    check("SRQ_LIBC_PTHREAD_058: pthread_setspecific()",
          pthread_setspecific(1U, &item), EINVAL);
    check("SRQ_LIBC_PTHREAD_058: pthread_getspecific()",
          pthread_getspecific(1U) == NULL, 1);
    check("a thread", pthread_create(&thread, NULL, run, NULL), 0);
    (void) nanosleep(&interval, NULL);
    check("  it has run", runs, 1);
    check("  pthread_getspecific()", pthread_getspecific(1U) == NULL, 1);
    (void) printf("P2 DONE: %d failure(s)\n", (int) fails);
    return 0;
}
