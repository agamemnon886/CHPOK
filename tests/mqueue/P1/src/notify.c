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

// The checks of mq_notify().

/*
	MISRA C:2025 Rule 19.2 deviation (this file): the value of an event is a
	union in the standard.

	MISRA C:2025 Rule 21.5 and Rule 21.10 deviation (this file): a message
	queue and a timer send signals of <signal.h>.
*/

#include <errno.h>
#include <limits.h>
#include <mqueue.h>
#include <pthread.h>
#include <sched.h>
#include <signal.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <time.h>
#include <unistd.h>
#include <arinc653/types.h>
#include <arinc653/time.h>
#include "queues.h"

// The signals of two message queues, and that of a timer, which has the lowest
// number. All are realtime signals.
#define TIMER_SIGNAL SIGRTMIN
#define EVENTS_SIGNAL (SIGRTMIN + 1)
#define SINGLE_SIGNAL (SIGRTMIN + 2)
#define OTHER_SIGNAL (SIGRTMIN + 3)
#define VALUE 42
#define OTHER_VALUE 43
// A way of a notification, and a signal, that doesn't exist.
#define WRONG_WAY 99
#define WRONG_SIGNAL 64
#define STACK_BYTES 8192
#define STACK_ALIGNMENT 16
/*
	How many moments test_both() tries, and how far they are apart, in
	nanoseconds: see interrupted.c. Together, they are longer than what A
	needs.
*/
#define MOMENTS 256
#define MOMENT 853

// What the functions have seen.
static volatile int32_t calls;
static volatile int32_t sum;
static volatile int32_t priority;
static volatile int32_t received;
static volatile int last_code;
static volatile int last_value;
static pthread_t caller;
static struct sigevent next_event;
static bool is_repeated;

// Lets a message queue send a signal.
static int want_signal(int32_t queue, int signo, int value)
{
    const struct sigevent event = {
        .sigev_notify = SIGEV_SIGNAL,
        .sigev_signo = signo,
        .sigev_value.sival_int = value
    };

    return mq_notify(queues[queue], &event);
}

// Takes a signal that is pending, and returns its number, or -1.
static int take(int signo, siginfo_t *info)
{
    const sigset_t set = set_of(signo);
    const struct timespec at_once = { .tv_sec = 0, .tv_nsec = 0 };
    const int found = sigtimedwait(&set, info, &at_once);

    errno = 0;
    return found;
}

static void check_signal(const char *name, int signo, int value)
{
    siginfo_t info = { .si_code = UNCHANGED };

    check(name, take(signo, &info), signo);
    check("  si_signo", info.si_signo, signo);
    check("  si_code", info.si_code, SI_MESGQ);
    check("  si_value", info.si_value.sival_int, value);
}

static void check_no_signal(const char *name, int signo)
{
    siginfo_t info;

    check(name, take(signo, &info), -1);
}

static void test_signal(void)
{
    check("SRQ_LIBC_MQ_019: mq_notify()",
          want_signal(EVENTS, EVENTS_SIGNAL, VALUE), 0);
    check_error("SRQ_LIBC_MQ_025: it is registered already",
                want_signal(EVENTS, OTHER_SIGNAL, 0), EBUSY);
    check_no_signal("  no message, no signal", EVENTS_SIGNAL);
    check("  mq_send()", send_text(EVENTS, "one", 0U), 0);
    check_error("SRQ_LIBC_MQ_025: nobody has got the signal yet",
                want_signal(EVENTS, OTHER_SIGNAL, 0), EBUSY);
    check_error("SRQ_LIBC_MQ_024: it is no longer registered",
                mq_notify(queues[EVENTS], NULL), EINVAL);
    check_signal("SRQ_LIBC_MQ_021: a message comes", EVENTS_SIGNAL, VALUE);
    check_count("  the message is there", EVENTS, 1);
    check_message("  mq_receive()", EVENTS, "one", 0U);
    check("  mq_send()", send_text(EVENTS, "two", 0U), 0);
    check_no_signal("SRQ_LIBC_MQ_019: only once", EVENTS_SIGNAL);

    // The queue has a message now.
    check("SRQ_LIBC_MQ_019: mq_notify(), not empty",
          want_signal(EVENTS, EVENTS_SIGNAL, OTHER_VALUE), 0);
    check("  mq_send()", send_text(EVENTS, "three", 0U), 0);
    check_no_signal("SRQ_LIBC_MQ_019: the queue wasn't empty", EVENTS_SIGNAL);
    check_message("  mq_receive()", EVENTS, "two", 0U);
    check_message("  mq_receive()", EVENTS, "three", 0U);
    check("  mq_send()", send_text(EVENTS, "four", 0U), 0);
    check_signal("SRQ_LIBC_MQ_019: now it was", EVENTS_SIGNAL, OTHER_VALUE);
    check_message("  mq_receive()", EVENTS, "four", 0U);

    // The first queue of config.xml comes right after the timers.
    for (int value = VALUE; value <= OTHER_VALUE; value++) {
        check("SRQ_LIBC_MQ_025: mq_notify(), /commands",
              want_signal(COMMANDS, OTHER_SIGNAL, value), 0);
        check("  mq_send()", send_text(COMMANDS, "five", 0U), 0);
        check_signal("SRQ_LIBC_MQ_021: its signal", OTHER_SIGNAL, value);
        check_message("  mq_receive()", COMMANDS, "five", 0U);
    }
}

static void test_waiting_thread(void)
{
    check("  mq_notify()", want_signal(EVENTS, EVENTS_SIGNAL, VALUE), 0);
    start('A', HIGH, "2r");
    check("  mq_send()", send_text(EVENTS, "for A", 0U), 0);
    check_log("SRQ_LIBC_MQ_020: A has waited for the message", "Ar=for A/0");
    check_no_signal("SRQ_LIBC_MQ_020: then there is no signal", EVENTS_SIGNAL);
    check_error("  it is still registered",
                want_signal(EVENTS, EVENTS_SIGNAL, VALUE), EBUSY);
    check("  mq_send()", send_text(EVENTS, "late", 0U), 0);
    check_signal("  nobody waits for the next one", EVENTS_SIGNAL, VALUE);
    check_message("  mq_receive()", EVENTS, "late", 0U);

    // The message of a thread that has waited to send it comes to the queue
    // when this is empty: it has only one place.
    check("  mq_send()", send_text(SINGLE, "first", 0U), 0);
    start_send('A', HIGH, "1s", "second", 0U);
    check("  mq_notify()", want_signal(SINGLE, SINGLE_SIGNAL, VALUE), 0);
    check_message("  mq_receive()", SINGLE, "first", 0U);
    check_log("  A goes on", "As");
    check_signal("SRQ_LIBC_MQ_019: its message comes to the empty queue",
                 SINGLE_SIGNAL, VALUE);
    check_message("  mq_receive()", SINGLE, "second", 0U);
}

static void test_removal(void)
{
    check_error("SRQ_LIBC_MQ_024: nobody is registered",
                mq_notify(queues[EVENTS], NULL), EINVAL);
    check("  mq_notify()", want_signal(EVENTS, EVENTS_SIGNAL, VALUE), 0);
    check("SRQ_LIBC_MQ_024: mq_notify() with NULL",
          mq_notify(queues[EVENTS], NULL), 0);
    check("  mq_send()", send_text(EVENTS, "one", 0U), 0);
    check_no_signal("SRQ_LIBC_MQ_024: no signal", EVENTS_SIGNAL);
    check_message("  mq_receive()", EVENTS, "one", 0U);
    check("SRQ_LIBC_MQ_024: another one",
          want_signal(EVENTS, OTHER_SIGNAL, OTHER_VALUE), 0);
    check("  mq_send()", send_text(EVENTS, "two", 0U), 0);
    check_signal("  its signal", OTHER_SIGNAL, OTHER_VALUE);
    check_message("  mq_receive()", EVENTS, "two", 0U);
}

static void test_events(void)
{
    pthread_attr_t attr;
    struct sigevent event = { .sigev_notify = SIGEV_NONE };

    check("SRQ_LIBC_MQ_023: SIGEV_NONE", mq_notify(queues[EVENTS], &event), 0);
    check_error("  it is registered", mq_notify(queues[EVENTS], &event), EBUSY);
    check("  mq_send()", send_text(EVENTS, "one", 0U), 0);
    check_error("SRQ_LIBC_MQ_023: after the message it isn't any more",
                mq_notify(queues[EVENTS], NULL), EINVAL);
    check_message("  mq_receive()", EVENTS, "one", 0U);

    event.sigev_notify = WRONG_WAY;
    check_error("SRQ_LIBC_MQ_019: a way that doesn't exist",
                mq_notify(queues[EVENTS], &event), EINVAL);
    event.sigev_notify = SIGEV_SIGNAL;
    event.sigev_signo = 0;
    check_error("SRQ_LIBC_MQ_021: no signal", mq_notify(queues[EVENTS], &event),
                EINVAL);
    event.sigev_signo = WRONG_SIGNAL;
    check_error("SRQ_LIBC_MQ_021: a signal that doesn't exist",
                mq_notify(queues[EVENTS], &event), EINVAL);
    event.sigev_notify = SIGEV_THREAD;
    check_error("SRQ_LIBC_MQ_022: no function",
                mq_notify(queues[EVENTS], &event), EINVAL);
    (void) pthread_attr_init(&attr);
    (void) pthread_attr_destroy(&attr);
    event.sigev_notify_attributes = &attr;
    check_error("SRQ_LIBC_MQ_022: attributes that nobody has initialized",
                mq_notify(queues[EVENTS], &event), EINVAL);
    check_error("  nobody is registered", mq_notify(queues[EVENTS], NULL),
                EINVAL);
}

/*
	The signals of message queues and timers always find a place, and each
	queue only waits for its own.
*/
static void test_places(void)
{
    struct sigevent event = {
        .sigev_notify = SIGEV_SIGNAL,
        .sigev_signo = TIMER_SIGNAL,
        .sigev_value.sival_int = VALUE
    };
    const struct itimerspec soon = { .it_value = { 0, 1 } };
    const union sigval value = { .sival_int = VALUE };
    siginfo_t info;
    int32_t sent = 0;
    timer_t timer = UNCHANGED;

    while (sigqueue(getpid(), OTHER_SIGNAL, value) == 0) {
        sent++;
    }
    check_error("  sigqueue(), no place is left", -1, EAGAIN);
    check("  as many signals as SIGQUEUE_MAX", sent, SIGQUEUE_MAX);
    check("  timer_create()", timer_create(CLOCK_MONOTONIC, &event, &timer), 0);
    check("  timer_settime()", timer_settime(timer, 0, &soon, NULL), 0);
    check("  mq_notify()", want_signal(EVENTS, EVENTS_SIGNAL, VALUE), 0);
    check("  mq_notify()", want_signal(SINGLE, SINGLE_SIGNAL, OTHER_VALUE), 0);
    check("  mq_send()", send_text(EVENTS, "one", 0U), 0);
    check("  mq_send()", send_text(SINGLE, "two", 0U), 0);
    settle();
    check("  the signal of the timer", take(TIMER_SIGNAL, &info), TIMER_SIGNAL);
    check("  si_code", info.si_code, SI_TIMER);
    check_error("SRQ_LIBC_MQ_025: that of /events is still pending",
                want_signal(EVENTS, EVENTS_SIGNAL, VALUE), EBUSY);
    check_signal("SRQ_LIBC_MQ_021: the signal of /single", SINGLE_SIGNAL,
                 OTHER_VALUE);
    check_error("SRQ_LIBC_MQ_025: that of /events still is",
                want_signal(EVENTS, EVENTS_SIGNAL, VALUE), EBUSY);
    check("SRQ_LIBC_MQ_025: /single can have another one",
          want_signal(SINGLE, SINGLE_SIGNAL, VALUE), 0);
    check_signal("SRQ_LIBC_MQ_021: the signal of /events", EVENTS_SIGNAL,
                 VALUE);
    check("  the timer is as before", timer_settime(timer, 0, &soon, NULL), 0);
    settle();
    check("  its next signal", take(TIMER_SIGNAL, &info), TIMER_SIGNAL);
    for (int32_t i = 0; i < sent; i++) {
        (void) take(OTHER_SIGNAL, &info);
    }
    check("  a place for sigqueue()",
          sigqueue(getpid(), OTHER_SIGNAL, value), 0);
    check("  the last signal", take(OTHER_SIGNAL, &info), OTHER_SIGNAL);
    check("  mq_notify() with NULL", mq_notify(queues[SINGLE], NULL), 0);
    check("  timer_delete()", timer_delete(timer), 0);
    check_message("  mq_receive()", EVENTS, "one", 0U);
    check_message("  mq_receive()", SINGLE, "two", 0U);
}

/*
	The function that handles the signal. MISRA C:2025 Rule 8.13 deviation:
	its type is that of sa_sigaction.
*/
static void handle(int signo, siginfo_t *info, void *context)
{
    (void) signo;
    (void) context;
    calls++;
    last_code = info->si_code;
    last_value = info->si_value.sival_int;
}

// main() itself handles the signal before the functions return.
static void test_handler(void)
{
    const sigset_t set = set_of(EVENTS_SIGNAL);
    const struct sigaction action = {
        .sa_sigaction = handle,
        .sa_flags = SA_SIGINFO
    };

    calls = 0;
    check("  sigaction()", sigaction(EVENTS_SIGNAL, &action, NULL), 0);
    (void) pthread_sigmask(SIG_UNBLOCK, &set, NULL);
    check("  mq_notify()", want_signal(EVENTS, EVENTS_SIGNAL, VALUE), 0);
    check("  mq_send()", send_text(EVENTS, "one", 0U), 0);
    check("SRQ_LIBC_MQ_021: the signal is handled before mq_send() returns",
          calls, 1);
    check("  si_code", last_code, SI_MESGQ);
    check("  si_value", last_value, VALUE);
    check_message("  mq_receive()", EVENTS, "one", 0U);

    check("  mq_send()", send_text(SINGLE, "first", 0U), 0);
    start_send('A', HIGH, "1s", "second", 0U);
    check("  mq_notify()", want_signal(SINGLE, EVENTS_SIGNAL, OTHER_VALUE), 0);
    check_message("  mq_receive()", SINGLE, "first", 0U);
    check("SRQ_LIBC_MQ_021: and before mq_receive() returns", calls, 2);
    check("  si_value", last_value, OTHER_VALUE);
    check_log("  A goes on", "As");
    check_message("  mq_receive()", SINGLE, "second", 0U);
    (void) pthread_sigmask(SIG_BLOCK, &set, NULL);
}

/*
	The function that a thread calls. It can register the partition again,
	and then it receives all messages.
*/
static void note_call(union sigval value)
{
    struct sched_param param = { .sched_priority = UNCHANGED };
    char message[COMMANDS_SIZE];
    struct mq_attr attr = { .mq_curmsgs = 0 };
    int policy;

    calls++;
    sum += value.sival_int;
    caller = pthread_self();
    (void) pthread_getschedparam(caller, &policy, &param);
    priority = param.sched_priority;
    if (is_repeated) {
        (void) mq_notify(queues[EVENTS], &next_event);
    }
    (void) mq_getattr(queues[EVENTS], &attr);
    while (attr.mq_curmsgs > 0) {
        (void) mq_receive(queues[EVENTS], message, sizeof(message), NULL);
        received++;
        (void) mq_getattr(queues[EVENTS], &attr);
    }
}

static void test_function(void)
{
    static uint8_t stack[STACK_BYTES]
        __attribute__((aligned(STACK_ALIGNMENT)));
    const struct sched_param param = { .sched_priority = LOW };
    pthread_attr_t attr;
    pthread_t first;

    (void) pthread_attr_init(&attr);
    (void) pthread_attr_setinheritsched(&attr, PTHREAD_EXPLICIT_SCHED);
    (void) pthread_attr_setschedparam(&attr, &param);
    next_event = (struct sigevent) {
        .sigev_notify = SIGEV_THREAD,
        .sigev_value.sival_int = VALUE,
        .sigev_notify_function = note_call,
        .sigev_notify_attributes = &attr
    };
    calls = 0;
    check("SRQ_LIBC_MQ_022: mq_notify(), SIGEV_THREAD",
          mq_notify(queues[EVENTS], &next_event), 0);
    settle();
    check("  no message, no call", calls, 0);
    check("  mq_send()", send_text(EVENTS, "one", 0U), 0);
    check("  the thread can't run yet", calls, 0);
    check_error("SRQ_LIBC_MQ_025: the call hasn't begun yet",
                mq_notify(queues[EVENTS], &next_event), EBUSY);
    check_error("SRQ_LIBC_MQ_024: but it isn't registered any more",
                mq_notify(queues[EVENTS], NULL), EINVAL);
    settle();
    check("SRQ_LIBC_MQ_022: a thread calls the function", calls, 1);
    check("  with the value", sum, VALUE);
    check("  another thread than main()", pthread_equal(caller, pthread_self()),
          0);
    check("SRQ_LIBC_MQ_022: with the priority of the attributes", priority,
          LOW);
    check("  which has received the message", received, 1);
    first = caller;

    // The function registers the partition itself from now on.
    is_repeated = true;
    check("  mq_notify()", mq_notify(queues[EVENTS], &next_event), 0);
    check("  mq_send()", send_text(EVENTS, "two", 0U), 0);
    check("  mq_send()", send_text(EVENTS, "three", 0U), 0);
    settle();
    check("SRQ_LIBC_MQ_019: one call for two messages", calls, 2);
    check("SRQ_LIBC_MQ_022: again with the priority of the attributes",
          priority, LOW);
    check("  it has received both", received, 3);
    is_repeated = false;
    check("  mq_send()", send_text(EVENTS, "four", 0U), 0);
    settle();
    check("SRQ_LIBC_MQ_022: the function has registered it again", calls, 3);
    check("  the same thread", pthread_equal(caller, first) != 0, true);

    // Without attributes, it gets the priority of main().
    next_event.sigev_notify_attributes = NULL;
    check("SRQ_LIBC_MQ_022: without attributes",
          mq_notify(queues[EVENTS], &next_event), 0);
    check("  mq_send()", send_text(EVENTS, "five", 0U), 0);
    settle();
    check("  the function is called", calls, 4);
    check("  with the priority of main()", priority > MIDDLE, true);

    // The thread of a queue can't get another stack.
    (void) pthread_attr_setstack(&attr, stack, sizeof(stack));
    next_event.sigev_notify_attributes = &attr;
    check_error("SRQ_LIBC_MQ_022: another stack",
                mq_notify(queues[EVENTS], &next_event), EAGAIN);
    (void) pthread_attr_init(&attr);
    (void) pthread_attr_setstacksize(&attr, STACK_BYTES / 2);
    check_error("SRQ_LIBC_MQ_022: another size of the stack",
                mq_notify(queues[EVENTS], &next_event), EAGAIN);
    check_error("  nobody is registered", mq_notify(queues[EVENTS], NULL),
                EINVAL);

    // The next queue gets a thread of its own, with this stack.
    (void) pthread_attr_setstack(&attr, stack, sizeof(stack));
    check("SRQ_LIBC_MQ_022: another queue, with a stack",
          mq_notify(queues[SINGLE], &next_event), 0);
    check("  mq_send()", send_text(SINGLE, "six", 0U), 0);
    settle();
    check("  the function is called", calls, 5);
    check("  another thread", pthread_equal(caller, first), 0);
    check_message("  mq_receive()", SINGLE, "six", 0U);

    // config.xml has no place for a third thread.
    next_event.sigev_notify_attributes = NULL;
    check_error("SRQ_LIBC_MQ_022: no thread is left",
                mq_notify(queues[DEEP], &next_event), EAGAIN);
    check("  a signal is still possible",
          want_signal(DEEP, EVENTS_SIGNAL, VALUE), 0);
    check("  mq_send()", send_text(DEEP, "7", 0U), 0);
    check_signal("  it comes", EVENTS_SIGNAL, VALUE);
    check_message("  mq_receive()", DEEP, "7", 0U);
}

/*
	main() and A register the partition at the same time. A needs some time
	to give the thread of the queue its attributes, and main() comes at
	another moment of it each time. Only one of them may succeed.
*/
static void test_both(void)
{
    worker_t *a = worker_of('A');
    int32_t first = 0;
    int32_t second = 0;
    int32_t wrong = 0;

    a->event = next_event;
    for (int64_t i = 0; i < MOMENTS; i++) {
        RETURN_CODE_TYPE ret;
        int result;

        a->result = UNCHANGED;
        start('A', LOW, "2m");
        TIMED_WAIT(i * MOMENT, &ret);
        result = want_signal(EVENTS, EVENTS_SIGNAL, VALUE);
        settle();
        if ((result == 0) && (a->result == -1)) {
            first++;
        } else if ((result == -1) && (a->result == 0)) {
            second++;
        } else {
            wrong++;
        }
        (void) mq_notify(queues[EVENTS], NULL);
    }
    errno = 0;
    check("SRQ_LIBC_MQ_025: only one of two threads registers the partition",
          wrong, 0);
    check("  sometimes main()", first > 0, true);
    check("  sometimes A", second > 0, true);
}

void test_notify(void)
{
    test_signal();
    test_waiting_thread();
    test_removal();
    test_events();
    test_places();
    test_handler();
    test_function();
    test_both();
}
