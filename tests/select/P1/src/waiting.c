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
	The checks of threads that wait in select().

	MISRA C:2025 Rule 21.5 and Rule 21.10 deviation (this file): signals
	interrupt them, and the time limits are those of <time.h>.
*/

#include <errno.h>
#include <limits.h>
#include <signal.h>
#include <stddef.h>
#include <unistd.h>
#include <kernel_shared_data.h>
#include <arinc653/types.h>
#include <arinc653/process.h>
#include <arinc653/time.h>
#include "helpers.h"

// A time limit within the window of P1, one of several schedules, and when a
// signal comes before it.
#define SHORT_LIMIT (5 * MILLISECOND)
#define LONG_LIMIT (4 * MAJOR_FRAME)
#define SIGNAL_TIME (3 * MAJOR_FRAME)
/*
	How many moments the checks with signals try, and how far they are
	apart, in nanoseconds: see tests/signals/P1/src/service.c. For
	test_collision(), the first one is LEAD_TIME before the thread calls the
	function. Together, they are longer than what it needs until it waits.
*/
#define MOMENTS 256
#define MOMENT 853
#define LEAD_TIME (100 * MICROSECOND)
// The address of an entry of the library that doesn't exist.
#define NOWHERE 0x10U
// When it calls the function: early in a window of P1, or so late that the
// window ends while main() sends the signal. And how long a try needs then.
#define IN_WINDOW (2 * MILLISECOND)
#define AT_THE_END (P1_WINDOW - (140 * MICROSECOND))
#define TRY_TIME (3 * SHORT_LIMIT)

// The sockets with all ports of P1 but that of the group, and one without a
// port, which sends.
static int four;
static int pair;
static int single;
static int sender;

static volatile int32_t handled;

static void open_all(void)
{
    four = open_socket(PORT_FOUR);
    pair = open_socket(PORT_PAIR);
    single = open_socket(PORT_SINGLE);
    sender = open_socket(0U);
}

static void close_all(void)
{
    close_socket(four);
    close_socket(pair);
    close_socket(single);
    close_socket(sender);
}

static fd_set nothing(void)
{
    return set_of(NONE, NONE);
}

// Checks which descriptors are ready.
static void check_ready(const caller_t *caller, int reading, int writing)
{
    check_set("  ready for reading", &caller->read, reading, NONE);
    check_set("  ready for writing", &caller->write, writing, NONE);
    check_set("  no exceptional condition", &caller->error, NONE, NONE);
}

static void test_messages(void)
{
    caller_t *a = &callers[0];
    caller_t *b = &callers[1];

    start(a, HIGH, set_of(four, pair), nothing(), NO_LIMIT);
    check_waits("SRQ_LIBC_SELECT_008: a thread waits for two sockets", a);
    (void) send_to(sender, PORT_PAIR, "one");
    check_result("SRQ_LIBC_SELECT_008: a message for the second one", a, 1, 0);
    check_ready(a, pair, NONE);
    check_message("  recv() doesn't wait", pair, "one");

    // A message wakes all threads. Nobody takes it in select().
    start(a, HIGH, set_of(four, NONE), nothing(), NO_LIMIT);
    start(b, HIGH, set_of(four, pair), nothing(), LONG_LIMIT);
    (void) send_to(sender, PORT_FOUR, "two");
    check_result("SRQ_LIBC_SELECT_008: two threads wait for one message", a, 1,
                 0);
    check_ready(a, four, NONE);
    check_result("  the second one", b, 1, 0);
    check_ready(b, four, NONE);
    check_message("  the message", four, "two");

    // Only a message of the peer counts.
    connect_to(pair, ADDRESS_ONE, PORT_SINGLE);
    start(a, HIGH, set_of(pair, NONE), nothing(), NO_LIMIT);
    (void) send_to(four, PORT_PAIR, "no");
    check_waits("SRQ_LIBC_SELECT_009: a message, but not of the peer", a);
    (void) send_to(single, PORT_PAIR, "peer");
    check_result("  one of the peer", a, 1, 0);
    check_message("  the message", pair, "peer");
    disconnect(pair);
}

static void test_room(void)
{
    caller_t *a = &callers[0];

    connect_to(sender, ADDRESS_ONE, PORT_SINGLE);
    (void) send_peer(sender, "1");
    start(a, HIGH, nothing(), set_of(sender, NONE), NO_LIMIT);
    check_waits("SRQ_LIBC_SELECT_008: a thread waits for room", a);
    check_message("  a message is taken", single, "1");
    check_result("SRQ_LIBC_SELECT_010: there is room", a, 1, 0);
    check_ready(a, NONE, sender);

    // For a message or for room, whatever comes first.
    (void) send_peer(sender, "2");
    start(a, HIGH, set_of(four, NONE), set_of(sender, NONE), NO_LIMIT);
    check_waits("SRQ_LIBC_SELECT_008: for a message or for room", a);
    (void) send_to(pair, PORT_FOUR, "message");
    check_result("  a message comes", a, 1, 0);
    check_ready(a, four, NONE);
    check_message("  the message", four, "message");
    start(a, HIGH, set_of(four, NONE), set_of(sender, NONE), NO_LIMIT);
    check_message("  there is room", single, "2");
    check_result("  the thread goes on", a, 1, 0);
    check_ready(a, NONE, sender);

    // Both come before the thread can run.
    (void) send_peer(sender, "3");
    start(a, LOW, set_of(four, NONE), set_of(sender, NONE), NO_LIMIT);
    settle();
    check_waits("SRQ_LIBC_SELECT_008: a thread with a low priority", a);
    (void) send_to(pair, PORT_FOUR, "both");
    check_message("  there is room, too", single, "3");
    settle();
    check_result("SRQ_LIBC_SELECT_007: two are ready", a, 2, 0);
    check_ready(a, four, sender);
    check_message("  the message", four, "both");

    // Two ports are full, and the second one gets room.
    (void) send_peer(sender, "4");
    connect_to(four, ADDRESS_ONE, PORT_PAIR);
    (void) send_peer(four, "5");
    (void) send_peer(four, "6");
    start(a, HIGH, nothing(), set_of(four, sender), NO_LIMIT);
    check_waits("SRQ_LIBC_SELECT_008: two ports are full", a);
    check_message("  the second one has room", pair, "5");
    check_result("  the thread goes on", a, 1, 0);
    check_ready(a, NONE, four);
    check_message("  the other messages", pair, "6");
    check_message("  the last one", single, "4");
    disconnect(four);
    disconnect(sender);
}

static void check_time(const char *name, int64_t begin, int64_t end,
                       int64_t limit)
{
    check(name, end >= (begin + limit), true);
    check("  not much later", end < (begin + limit + MAJOR_FRAME), true);
}

static void test_limits(void)
{
    caller_t *a = &callers[0];
    struct timeval timeout = {
        .tv_sec = 0, .tv_usec = (suseconds_t) (SHORT_LIMIT / MICROSECOND)
    };
    fd_set read = set_of(four, pair);
    int64_t begin = now();

    check("SRQ_LIBC_SELECT_008: main() waits for 5 ms",
          select(FD_SETSIZE, &read, NULL, NULL, &timeout), 0);
    check_time("  so long", begin, now(), SHORT_LIMIT);
    check_set("  the set is empty", &read, NONE, NONE);
    check("  the time limit is as before", timeout.tv_usec,
          SHORT_LIMIT / MICROSECOND);
    begin = now();
    check("SRQ_LIBC_SELECT_008: without any descriptor",
          select(0, NULL, NULL, NULL, &timeout), 0);
    check_time("  it waits all the same", begin, now(), SHORT_LIMIT);

    begin = now();
    start(a, HIGH, set_of(four, NONE), nothing(), SECOND + LONG_LIMIT);
    compute_until(begin + SHORT_LIMIT);
    check_waits("SRQ_LIBC_SELECT_008: more than a second", a);
    while (now() < (begin + SECOND + LONG_LIMIT + MAJOR_FRAME)) {
        settle();
    }
    check_result("  the time comes", a, 0, 0);
    check_time("  not before", begin, a->end, SECOND + LONG_LIMIT);
    check_ready(a, NONE, NONE);

    // As long as no clock can count: this is no limit.
    start(a, HIGH, set_of(four, NONE), nothing(), LLONG_MAX);
    settle();
    check_waits("SRQ_LIBC_SELECT_008: for hundreds of years", a);
    (void) send_to(sender, PORT_FOUR, "1");
    check_result("  a message comes", a, 1, 0);
    check_message("  the message", four, "1");
}

/*
	The time limit of a thread ends its wait, but it can't run before a
	message comes: it finds the message.
*/
static void test_last_look(void)
{
    caller_t *a = &callers[0];

    settle();
    start(a, HIGH, set_of(four, NONE), nothing(), MILLISECOND);
    (void) pthread_setschedprio(a->id, LOW);
    compute_until(now() + (2 * MILLISECOND));
    check("  a message after the time", send_to(sender, PORT_FOUR, "late"), 4);
    settle();
    check_result("SRQ_LIBC_SELECT_007: the thread finds it", a, 1, 0);
    check_ready(a, four, NONE);
    check_message("  the message", four, "late");
}

// Another thread closes a socket or gives it another peer during the wait.
static void test_changes(void)
{
    caller_t *a = &callers[0];

    start(a, HIGH, set_of(four, pair), nothing(), NO_LIMIT);
    close_socket(single);
    check_waits("SRQ_LIBC_SELECT_014: another socket is closed", a);
    close_socket(pair);
    check_result("SRQ_LIBC_SELECT_014: one of the two is closed", a, -1, EBADF);
    check_set("  the set is as before", &a->read, four, pair);
    pair = open_socket(PORT_PAIR);
    single = open_socket(PORT_SINGLE);

    connect_to(sender, ADDRESS_ONE, PORT_SINGLE);
    (void) send_peer(sender, "1");
    start(a, HIGH, nothing(), set_of(sender, NONE), NO_LIMIT);
    connect_to(sender, ADDRESS_ONE, PORT_SINGLE);
    check_waits("SRQ_LIBC_SELECT_014: the same peer again", a);
    connect_to(sender, ADDRESS_ONE, PORT_PAIR);
    check_result("SRQ_LIBC_SELECT_014: another peer with room", a, 1, 0);
    check_ready(a, NONE, sender);
    connect_to(sender, ADDRESS_ONE, PORT_SINGLE);
    start(a, HIGH, nothing(), set_of(sender, NONE), NO_LIMIT);
    check_waits("  the first one is still full", a);
    disconnect(sender);
    check_result("SRQ_LIBC_SELECT_014: no peer any more", a, 1, 0);
    check_message("  the message", single, "1");
}

// A thread that locks the preemption may not wait, but look.
static void test_locked(void)
{
    struct timeval timeout = {
        .tv_sec = 0, .tv_usec = (suseconds_t) (SHORT_LIMIT / MICROSECOND)
    };
    fd_set read = set_of(four, NONE);
    LOCK_LEVEL_TYPE level;
    RETURN_CODE_TYPE ret;

    LOCK_PREEMPTION(&level, &ret);
    check("  LOCK_PREEMPTION()", (int64_t) ret, (int64_t) NO_ERROR);
    check_error("SRQ_LIBC_SELECT_008: the thread may not wait",
                select(FD_SETSIZE, &read, NULL, NULL, &timeout), EDEADLK);
    check_set("  the set is as before", &read, four, NONE);
    check("  but look", state_of(four), WRITABLE);
    (void) send_to(sender, PORT_FOUR, "1");
    check("  and find a message",
          select(FD_SETSIZE, &read, NULL, NULL, &timeout), 1);
    UNLOCK_PREEMPTION(&level, &ret);
    check_message("  the message", four, "1");
}

static void handle(int signo)
{
    (void) signo;
    handled++;
}

// MISRA C:2025 Rule 19.2 deviation: the value of a signal is a union.
static void send_signal(int signo)
{
    const union sigval value = { .sival_int = 0 };

    if (sigqueue(getpid(), signo, value) != 0) {
        check("sigqueue()", 1, 0);
    }
}

static void test_signals(void)
{
    struct sigaction action = { .sa_handler = handle, .sa_flags = 0 };
    caller_t *a = &callers[0];
    int64_t begin;

    (void) sigemptyset(&action.sa_mask);
    (void) sigaction(FAILS, &action, NULL);
    action.sa_flags = SA_RESTART;
    (void) sigaction(RESTARTS, &action, NULL);
    a->has_signals = true;
    start(a, HIGH, set_of(four, NONE), nothing(), NO_LIMIT);
    send_signal(FAILS);
    check_result("SRQ_LIBC_SIGNAL_029: a signal ends select()", a, -1, EINTR);
    check("  the function that handles it has run", handled, 1);
    check_set("  the set is as before", &a->read, four, NONE);

    // Without any descriptor, only a signal can end it.
    start(a, HIGH, nothing(), nothing(), NO_LIMIT);
    settle();
    check_waits("SRQ_LIBC_SELECT_008: no descriptor and no limit", a);
    send_signal(FAILS);
    check_result("  a signal comes", a, -1, EINTR);

    begin = now();
    start(a, HIGH, set_of(four, NONE), nothing(), LONG_LIMIT);
    while (now() < (begin + SIGNAL_TIME)) {
        settle();
    }
    send_signal(RESTARTS);
    check("  the function that handles it has run", handled, 3);
    check_waits("SRQ_LIBC_SIGNAL_029: with SA_RESTART, select() goes on", a);
    while (now() < (begin + LONG_LIMIT + MAJOR_FRAME)) {
        settle();
    }
    check_result("  until its time limit", a, 0, 0);
    check_time("  the same as before", begin, a->end, LONG_LIMIT);
    start(a, HIGH, set_of(four, NONE), nothing(), NO_LIMIT);
    send_signal(RESTARTS);
    check_waits("  or until a message", a);
    (void) send_to(sender, PORT_FOUR, "1");
    check_result("  it comes", a, 1, 0);
    check_message("  the message", four, "1");
}

/*
	As long as the library isn't where it should be, a function that waits
	for a socket tries again and again. The signal is then handled at the
	moment at which main() changes this: at each one, the function has to
	see that, also if it has looked for it just before, and is about to
	wait.
*/
static void test_moments(const char *name, call_e function, int fildes)
{
    const uintptr_t entry = kshd.signal_entry;
    caller_t *a = &callers[0];
    int32_t overlooked = 0;

    a->function = function;
    a->fildes = fildes;
    for (int64_t i = 0; i < MOMENTS; i++) {
        RETURN_CODE_TYPE ret;

        start(a, LOW, nothing(), nothing(), NO_LIMIT);
        settle();
        kshd.signal_entry = NOWHERE;
        send_signal(FAILS);
        TIMED_WAIT(MILLISECOND + (i * MOMENT), &ret);
        kshd.signal_entry = entry;
        settle();
        if (a->returns == 0) {
            overlooked++;
            // Another signal lets it go on.
            send_signal(FAILS);
            settle();
        }
    }
    a->function = CALL_SELECT;
    check(name, overlooked, 0);
}

/*
	A thread calls select() or recv() while main() sends a signal: at
	another moment of this each time. It interrupts main(), and finds the
	critical section of the library taken. If the function has begun before
	the signal comes, it has to fail. Otherwise it waits until its time
	limit, or for a message.
*/
static void test_collision(const char *name, call_e function, int64_t moment)
{
    caller_t *a = &callers[0];
    int64_t window;
    int32_t ended = 0;
    int32_t others = 0;
    int32_t wrong = 0;

    handled = 0;
    a->function = function;
    a->fildes = four;
    wait_for_window();
    window = now();
    for (int64_t i = 0; i < MOMENTS; i++) {
        const int64_t when = window + moment - LEAD_TIME + (i * MOMENT);

        a->moment = window + moment;
        start(a, HIGH, set_of(four, NONE), nothing(), SHORT_LIMIT);
        compute_until(when);
        send_signal(FAILS);
        wait_until(window + moment + TRY_TIME);
        window += MAJOR_FRAME;
        if (a->returns == 0) {
            // recv() has no time limit.
            (void) send_to(sender, PORT_FOUR, "");
        }
        if ((a->returns != 1) || a->is_pending) {
            wrong++;
        } else if ((a->result == -1) && (a->error_number == EINTR)) {
            ended++;
        } else if (a->result == 0) {
            others++;
        } else {
            wrong++;
        }
    }
    a->function = CALL_SELECT;
    a->moment = 0;
    // If the last signal has come after the end of the function, the thread
    // handles it now.
    start(a, HIGH, nothing(), nothing(), 0);
    check(name, wrong, 0);
    check("  each one is handled", handled, MOMENTS);
    check("  sometimes it ends the function", ended > 0, true);
    check("  sometimes it doesn't", others > 0, true);
}

void test_waiting(void)
{
    open_all();
    test_messages();
    test_room();
    test_limits();
    test_last_look();
    test_changes();
    test_locked();
    test_signals();
    test_moments("SRQ_LIBC_SIGNAL_029: select() overlooks no signal",
                 CALL_SELECT, four);
    test_moments("SRQ_LIBC_NET_018: nor does recv()", CALL_RECV, four);
    connect_to(sender, ADDRESS_ONE, PORT_SINGLE);
    (void) send_peer(sender, "1");
    test_moments("SRQ_LIBC_NET_017: nor does send()", CALL_SEND, sender);
    check_message("  the message that is there", single, "1");
    disconnect(sender);
    test_collision("SRQ_LIBC_SIGNAL_029: a signal while select() begins",
                   CALL_SELECT, IN_WINDOW);
    test_collision("SRQ_LIBC_NET_018: a signal while recv() begins",
                   CALL_RECV, IN_WINDOW);
    test_collision("SRQ_LIBC_SIGNAL_029: a signal at the end of a window",
                   CALL_SELECT, AT_THE_END);
    close_all();
}
