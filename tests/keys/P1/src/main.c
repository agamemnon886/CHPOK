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
	Test of the values that each thread has for itself, partition P1. It may
	create 3 keys (Keys in P1/config.xml):

	  FREED  has a destructor
	  PLAIN  has none
	  LAST   has a destructor, too

	The threads have a higher priority than main(), so each one runs as soon
	as main() has created it. The destructors count their calls, and note
	what they see. They can also set a value again.

	A check is named after the requirement that it verifies. The last line
	is "P1 DONE: <n> failure(s)" (see tests/README). After it, main()
	returns with a value: that ends the partition, not a thread, so no
	destructor may run.
*/

/*
	MISRA C:2025 Rule 11.1 deviation (this file): ARINC 653 takes the
	function of a process as a SYSTEM_ADDRESS_TYPE.

	MISRA C:2025 Rule 21.5 and Rule 21.10 deviation (this file): a timer has
	a struct sigevent of <signal.h>, and its time is one of <time.h>.
*/

#include <errno.h>
#include <limits.h>
#include <pthread.h>
#include <semaphore.h>
#include <signal.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <time.h>
#include <arinc653/types.h>
#include <arinc653/process.h>

#define KEYS 3
#define FREED 0
#define PLAIN 1
#define LAST 2
// A higher priority than that of main(), 119.
#define HIGH 130
#define STACK_BYTES 8192
#define MILLISECOND 1000000L
// The memory to which the values point.
#define ITEMS 8
// A destructor that sets its value again each time.
#define ALWAYS 1000

static pthread_key_t keys[KEYS];
static int32_t items[ITEMS];
static sem_t go_on;
static int32_t fails;

// What the destructors have seen.
static volatile int32_t calls[KEYS];
static void *volatile last_value[KEYS];
static pthread_t last_thread;
static void *volatile seen_freed;
static void *volatile seen_plain;
// How often the destructor of FREED sets its value again.
static volatile int32_t again;
// The key for which a destructor sets a value, and this value, or NULL.
static pthread_key_t other_key;
static void *volatile other_value;
static volatile bool is_over;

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

static void note_call(int32_t number, void *value)
{
    calls[number]++;
    last_value[number] = value;
    last_thread = pthread_self();
    if (is_over) {
        (void) printf("TEST a destructor after main(): FAIL\n");
    }
    if (other_value != NULL) {
        void *set = other_value;

        other_value = NULL;
        (void) pthread_setspecific(other_key, set);
    }
}

static void destroy_freed(void *value)
{
    seen_freed = pthread_getspecific(keys[FREED]);
    seen_plain = pthread_getspecific(keys[PLAIN]);
    note_call(FREED, value);
    if (again > 0) {
        again--;
        (void) pthread_setspecific(keys[FREED], value);
    }
}

static void destroy_last(void *value)
{
    note_call(LAST, value);
}

static void forget_calls(void)
{
    for (int32_t i = 0; i < KEYS; i++) {
        calls[i] = 0;
        last_value[i] = NULL;
    }
    seen_freed = &items[0];
    seen_plain = NULL;
    again = 0;
    other_value = NULL;
}

// Returns the attributes of a thread that runs at once. Each thread is created
// in the place that names its function: make stack-report reads it there.
static pthread_attr_t *at_once(void)
{
    static pthread_attr_t attr;
    const struct sched_param param = { .sched_priority = HIGH };

    (void) pthread_attr_init(&attr);
    (void) pthread_attr_setinheritsched(&attr, PTHREAD_EXPLICIT_SCHED);
    (void) pthread_attr_setschedparam(&attr, &param);
    return &attr;
}

static void check_created(int result)
{
    check("  pthread_create()", result, 0);
}

// No key is there yet: also the number that a key gets later isn't one.
static void test_no_keys(void)
{
    errno = 0;
    check("SRQ_LIBC_PTHREAD_058: pthread_getspecific() of 0",
          pthread_getspecific(0U) == NULL, true);
    check("SRQ_LIBC_PTHREAD_058: pthread_getspecific() of 1",
          pthread_getspecific(1U) == NULL, true);
    check("SRQ_LIBC_PTHREAD_058: pthread_setspecific() of 0",
          pthread_setspecific(0U, &items[0]), EINVAL);
    check("SRQ_LIBC_PTHREAD_058: pthread_setspecific() of 1",
          pthread_setspecific(1U, &items[0]), EINVAL);
}

static void test_create(void)
{
    pthread_key_t more = 0U;

    check("SRQ_LIBC_PTHREAD_057: pthread_key_create()",
          pthread_key_create(&keys[FREED], destroy_freed), 0);
    check("  the value is NULL, not the one that was refused",
          pthread_getspecific(keys[FREED]) == NULL, true);
    check("  another key, without a destructor",
          pthread_key_create(&keys[PLAIN], NULL), 0);
    check("  and one more", pthread_key_create(&keys[LAST], destroy_last), 0);
    check("  they are different ones", (keys[FREED] != keys[PLAIN]) &&
          (keys[FREED] != keys[LAST]) && (keys[PLAIN] != keys[LAST]), true);
    check("  none of them is 0", (keys[FREED] != 0U) && (keys[PLAIN] != 0U) &&
          (keys[LAST] != 0U), true);
    check("SRQ_LIBC_PTHREAD_060: more keys than Keys in config.xml",
          pthread_key_create(&more, NULL), EAGAIN);
    check("  nothing is stored", (int64_t) more, 0);
    check("SRQ_LIBC_PTHREAD_058: the number after the last key",
          pthread_setspecific(keys[LAST] + 1U, &items[0]), EINVAL);
    check("  pthread_getspecific()",
          pthread_getspecific(keys[LAST] + 1U) == NULL, true);
    check("SRQ_LIBC_PTHREAD_018: errno is as before", errno, 0);
}

// Returns whether the calling thread has these values.
static bool has(const void *freed, const void *plain, const void *last)
{
    return (pthread_getspecific(keys[FREED]) == freed) &&
           (pthread_getspecific(keys[PLAIN]) == plain) &&
           (pthread_getspecific(keys[LAST]) == last);
}

static void set(const void *freed, const void *plain, const void *last)
{
    int32_t failed = 0;

    failed += pthread_setspecific(keys[FREED], freed);
    failed += pthread_setspecific(keys[PLAIN], plain);
    failed += pthread_setspecific(keys[LAST], last);
    if (failed != 0) {
        check("  pthread_setspecific()", failed, 0);
    }
}

// Sets values of its own, and lets the others run before it looks at them.
static void *use_values(void *arg)
{
    // MISRA C:2025 Rule 11.5 deviation: the argument of a thread is a void *.
    int32_t *item = arg;

    check("SRQ_LIBC_PTHREAD_057: a new thread has no values",
          has(NULL, NULL, NULL), true);
    set(item, &item[1], NULL);
    (void) sem_wait(&go_on);
    check("SRQ_LIBC_PTHREAD_058: a thread has its own values",
          has(item, &item[1], NULL), true);
    set(NULL, NULL, NULL);
    check("SRQ_LIBC_PTHREAD_058: also NULL", has(NULL, NULL, NULL), true);
    return NULL;
}

static void test_own_values(void)
{
    pthread_t thread;

    (void) sem_init(&go_on, 0, 0U);
    set(&items[0], &items[1], &items[2]);
    check("SRQ_LIBC_PTHREAD_058: main() has its values",
          has(&items[0], &items[1], &items[2]), true);
    check_created(pthread_create(&thread, at_once(), use_values, &items[3]));
    check_created(pthread_create(&thread, at_once(), use_values, &items[5]));
    check("SRQ_LIBC_PTHREAD_058: the others haven't changed them",
          has(&items[0], &items[1], &items[2]), true);
    (void) sem_post(&go_on);
    (void) sem_post(&go_on);
    check("SRQ_LIBC_PTHREAD_059: no destructor gets NULL",
          calls[FREED] + calls[LAST], 0);
    check("  main() still has its values",
          has(&items[0], &items[1], &items[2]), true);
}

static void *set_freed(void *arg)
{
    set(arg, NULL, NULL);
    return NULL;
}

static void *set_last(void *arg)
{
    set(NULL, NULL, arg);
    return NULL;
}

static void *set_all(void *arg)
{
    // MISRA C:2025 Rule 11.5 deviation: the argument of a thread is a void *.
    int32_t *item = arg;

    set(item, &item[1], &item[2]);
    return NULL;
}

static void test_destructors(void)
{
    pthread_t thread;

    forget_calls();
    check_created(pthread_create(&thread, at_once(), set_all, &items[3]));
    check("SRQ_LIBC_PTHREAD_059: each destructor is called once",
          (calls[FREED] == 1) && (calls[LAST] == 1), true);
    check("  with the value", (last_value[FREED] == &items[3]) &&
          (last_value[LAST] == &items[5]), true);
    check("  in the thread that ends", pthread_equal(thread, last_thread) != 0,
          true);
    check("SRQ_LIBC_PTHREAD_059: the value is NULL then", seen_freed == NULL,
          true);
    check("  but not the one of a key without a destructor",
          seen_plain == &items[4], true);

    forget_calls();
    again = 2;
    check_created(pthread_create(&thread, at_once(), set_freed, &items[3]));
    check("SRQ_LIBC_PTHREAD_059: a destructor that sets its value again",
          calls[FREED], 3);
    forget_calls();
    again = ALWAYS;
    check_created(pthread_create(&thread, at_once(), set_freed, &items[3]));
    check("SRQ_LIBC_PTHREAD_059: one that always does",
          calls[FREED], PTHREAD_DESTRUCTOR_ITERATIONS);
    check("SRQ_LIBC_LIMITS_009: PTHREAD_DESTRUCTOR_ITERATIONS",
          PTHREAD_DESTRUCTOR_ITERATIONS, 4);

    // A destructor can also set the value of another key.
    forget_calls();
    other_key = keys[LAST];
    other_value = &items[6];
    check_created(pthread_create(&thread, at_once(), set_freed, &items[3]));
    check("SRQ_LIBC_PTHREAD_059: one that sets the value of a later key",
          calls[LAST], 1);
    check("  with this value", last_value[LAST] == &items[6], true);
    forget_calls();
    other_key = keys[FREED];
    other_value = &items[7];
    check_created(pthread_create(&thread, at_once(), set_last, &items[3]));
    check("SRQ_LIBC_PTHREAD_059: and that of an earlier key",
          calls[FREED], 1);
    check("  with this value", last_value[FREED] == &items[7], true);
    check("  main() still has its values",
          has(&items[0], &items[1], &items[2]), true);
}

static volatile bool has_own;

static void process(void)
{
    has_own = has(NULL, NULL, NULL);
    set(&items[3], &items[4], &items[5]);
    has_own = has_own && has(&items[3], &items[4], &items[5]);
    STOP_SELF();
}

// A process of ARINC 653 has values, too, but it isn't a thread of POSIX.
static void test_process(void)
{
    PROCESS_ATTRIBUTE_TYPE attributes = {
        .NAME = "PROCESS",
        .ENTRY_POINT = (SYSTEM_ADDRESS_TYPE) process,
        .STACK_SIZE = STACK_BYTES,
        .BASE_PRIORITY = HIGH,
        .PERIOD = INFINITE_TIME_VALUE,
        .TIME_CAPACITY = INFINITE_TIME_VALUE,
        .DEADLINE = SOFT
    };
    PROCESS_ID_TYPE id = 0;
    RETURN_CODE_TYPE ret;

    forget_calls();
    CREATE_PROCESS(&attributes, &id, &ret);
    START(id, &ret);
    check("  START()", (int64_t) ret, (int64_t) NO_ERROR);
    check("SRQ_LIBC_PTHREAD_058: a process of ARINC 653", has_own, true);
    check("  its end calls no destructor", calls[FREED] + calls[LAST], 0);
}

static volatile int32_t expirations;
static volatile int32_t new_ones;

// The function of the timer: each call is one of a new thread.
static void expire(union sigval value)
{
    expirations++;
    if (has(NULL, NULL, NULL)) {
        new_ones++;
    }
    set(value.sival_ptr, value.sival_ptr, NULL);
}

static void test_timer(void)
{
    const struct itimerspec times = {
        .it_interval = { .tv_sec = 0, .tv_nsec = MILLISECOND },
        .it_value = { .tv_sec = 0, .tv_nsec = MILLISECOND }
    };
    const struct itimerspec never = {
        .it_value = { .tv_sec = 0, .tv_nsec = 0 }
    };
    const struct timespec interval = { .tv_sec = 0, .tv_nsec = MILLISECOND };
    struct sigevent event = {
        .sigev_notify = SIGEV_THREAD,
        .sigev_value.sival_ptr = &items[3],
        .sigev_notify_function = expire
    };
    timer_t timer = 0;

    forget_calls();
    check("  timer_create()", timer_create(CLOCK_MONOTONIC, &event, &timer),
          0);
    check("  timer_settime()", timer_settime(timer, 0, &times, NULL), 0);
    while (expirations < 3) {
        (void) nanosleep(&interval, NULL);
    }
    check("  timer_settime()", timer_settime(timer, 0, &never, NULL), 0);
    (void) nanosleep(&interval, NULL);
    check("SRQ_LIBC_TIMER_006: each call begins without values",
          new_ones == expirations, true);
    check("SRQ_LIBC_PTHREAD_059: and ends with the destructor",
          calls[FREED] == expirations, true);
    check("  with the value", last_value[FREED] == &items[3], true);
}

int main(void)
{
    test_no_keys();
    test_create();
    test_own_values();
    test_destructors();
    test_process();
    test_timer();
    check("  main() still has its values",
          has(&items[0], &items[1], &items[2]), true);
    is_over = true;
    (void) printf("P1 DONE: %d failure(s)\n", (int) fails);
    return 0;
}
