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

// The threads and the helpers of the test of select().

/*
	MISRA C:2025 Rule 11.3 and Rule 11.5 deviation (this file): the standard
	wants an address of IPv4 as one of any family, and gives a thread its
	argument as a pointer to void.

	MISRA C:2025 Rule 21.5 and Rule 21.10 deviation (this file): the test
	uses the signals of <signal.h> and the times of <time.h>.
*/

#include <devctl.h>
#include <errno.h>
#include <limits.h>
#include <signal.h>
#include <stdio.h>
#include <string.h>
#include <time.h>
#include <netinet/in.h>
#include <sys/socket.h>
#include <arinc653/types.h>
#include <arinc653/process.h>
#include <arinc653/time.h>
#include "helpers.h"

// A thread needs more than 8 KiB with SANITIZE=1, for a signal during a wait.
#define STACK_BYTES 16384
#define CALLERS 2

int32_t fails;
caller_t callers[CALLERS];

void check(const char *name, int64_t got, int64_t want)
{
    if (got == want) {
        (void) printf("TEST %s: PASS\n", name);
    } else {
        (void) printf("TEST %s: FAIL (got %lld, want %lld)\n", name,
                      (long long) got, (long long) want);
        fails++;
    }
}

void check_error(const char *name, int64_t result, int error)
{
    const int found = errno;

    check(name, result, -1);
    check("  errno", found, error);
    errno = 0;
}

int64_t now(void)
{
    struct timespec value = { .tv_sec = 0, .tv_nsec = 0 };

    (void) clock_gettime(CLOCK_MONOTONIC, &value);
    return ((int64_t) value.tv_sec * SECOND) + value.tv_nsec;
}

void settle(void)
{
    RETURN_CODE_TYPE ret;

    TIMED_WAIT(MAJOR_FRAME, &ret);
}

void compute_until(int64_t moment)
{
    while (now() < moment) {
        // The others can't run.
    }
}

void wait_until(int64_t moment)
{
    const int64_t left = moment - now();
    RETURN_CODE_TYPE ret;

    if (left > 0) {
        TIMED_WAIT(left, &ret);
    }
}

void wait_for_window(void)
{
    int64_t last = now();
    int64_t next = last;

    // Only the end of a window makes such a gap.
    while ((next - last) < MILLISECOND) {
        last = next;
        next = now();
    }
}

fd_set set_of(int first, int second)
{
    fd_set set;

    FD_ZERO(&set);
    FD_SET(first, &set);
    FD_SET(second, &set);
    return set;
}

void check_set(const char *name, const fd_set *set, int first, int second)
{
    int32_t wrong = 0;

    for (int i = 0; i < FD_SETSIZE; i++) {
        int want = 0;

        if ((i == first) || (i == second)) {
            want = 1;
        }
        if (FD_ISSET(i, set) != want) {
            wrong++;
        }
    }
    check(name, wrong, 0);
}

int state_of(int fildes)
{
    fd_set read = set_of(fildes, NONE);
    fd_set write = set_of(fildes, NONE);
    struct timeval at_once = { .tv_sec = 0, .tv_usec = 0 };
    const int count = select(fildes + 1, &read, &write, NULL, &at_once);
    int state = FD_ISSET(fildes, &read) + (2 * FD_ISSET(fildes, &write));

    if (count < 0) {
        state = count;
    }

    return state;
}

void disconnect(int fildes)
{
    const struct sockaddr_in nobody = { .sin_family = AF_UNSPEC };

    check("  connect() without a peer",
          connect(fildes, (const struct sockaddr *) &nobody, sizeof(nobody)),
          0);
}

static struct sockaddr_in address_with(uint32_t address, uint32_t port)
{
    const struct sockaddr_in result = {
        .sin_family = (sa_family_t) AF_INET,
        .sin_port = htons((uint16_t) port),
        .sin_addr = { .s_addr = htonl(address) }
    };

    return result;
}

int open_socket(uint32_t port)
{
    const struct sockaddr_in own = address_with(INADDR_ANY, port);
    const int fildes = socket(AF_INET, SOCK_DGRAM, 0);

    if (port != 0U) {
        check("  bind()", bind(fildes, (const struct sockaddr *) &own,
                               sizeof(own)), 0);
    }

    return fildes;
}

void connect_to(int fildes, uint32_t address, uint32_t port)
{
    const struct sockaddr_in peer = address_with(address, port);

    check("  connect()", connect(fildes, (const struct sockaddr *) &peer,
                                 sizeof(peer)), 0);
}

void close_socket(int fildes)
{
    check("  close it", posix_devctl(fildes, SOCKCLOSE, NULL, 0U, NULL), 0);
}

ssize_t send_to(int fildes, uint32_t port, const char *text)
{
    const struct sockaddr_in to = address_with(ADDRESS_ONE, port);

    return sendto(fildes, text, strlen(text), 0, (const struct sockaddr *) &to,
                  sizeof(to));
}

ssize_t send_peer(int fildes, const char *text)
{
    return send(fildes, text, strlen(text), 0);
}

void check_message(const char *name, int fildes, const char *text)
{
    char data[MESSAGE_BYTES + 1U] = "";

    check(name, recv(fildes, data, MESSAGE_BYTES, 0), (int64_t) strlen(text));
    check("  its text", strcmp(data, text), 0);
}

// Calls the function each time when main() lets the thread go on.
static void *call_function(void *arg)
{
    caller_t *me = arg;
    RETURN_CODE_TYPE ret;

    for (;;) {
        struct timeval *timeout = NULL;
        char data[MESSAGE_BYTES];
        sigset_t pending;

        SUSPEND_SELF(INFINITE_TIME_VALUE, &ret);
        if (me->has_signals) {
            sigset_t both;

            (void) sigemptyset(&both);
            (void) sigaddset(&both, FAILS);
            (void) sigaddset(&both, RESTARTS);
            (void) pthread_sigmask(SIG_UNBLOCK, &both, NULL);
        }
        if (me->has_timeout) {
            timeout = &me->timeout;
        }
        wait_until(me->moment);
        errno = 0;
        switch (me->function) {
        case CALL_RECV:
            me->result = (int) recv(me->fildes, data, sizeof(data), 0);
            break;
        case CALL_SEND:
            me->result = (int) send(me->fildes, "", 0U, 0);
            break;
        default:
            me->result = select(FD_SETSIZE, &me->read, &me->write, &me->error,
                                timeout);
            break;
        }
        me->error_number = errno;
        (void) sigpending(&pending);
        me->is_pending = sigismember(&pending, FAILS) == 1;
        me->end = now();
        me->returns++;
    }
    return NULL;
}

void create_callers(void)
{
    const struct sched_param param = { .sched_priority = LOW };
    pthread_attr_t attr;
    int32_t created = 0;

    (void) pthread_attr_init(&attr);
    (void) pthread_attr_setinheritsched(&attr, PTHREAD_EXPLICIT_SCHED);
    (void) pthread_attr_setschedparam(&attr, &param);
    (void) pthread_attr_setstacksize(&attr, STACK_BYTES);
    for (int32_t i = 0; i < CALLERS; i++) {
        if (pthread_create(&callers[i].id, &attr, call_function,
                           &callers[i]) == 0) {
            created++;
        }
    }
    check("the threads", created, CALLERS);
    settle();
}

void start(caller_t *caller, int priority, fd_set read, fd_set write,
           int64_t timeout)
{
    // The services of ARINC 653 count the threads from 1. Only a test may look
    // into a pthread_t.
    const PROCESS_ID_TYPE process = (PROCESS_ID_TYPE) caller->id.__id + 1;
    RETURN_CODE_TYPE ret;

    caller->read = read;
    caller->write = write;
    caller->error = read;
    caller->has_timeout = timeout != NO_LIMIT;
    if (caller->has_timeout) {
        caller->timeout.tv_sec = timeout / SECOND;
        caller->timeout.tv_usec = (suseconds_t) ((timeout % SECOND) /
                                                 MICROSECOND);
    }
    caller->result = UNCHANGED;
    caller->returns = 0;
    if (pthread_setschedprio(caller->id, priority) != 0) {
        check("pthread_setschedprio() of a thread", 1, 0);
    }
    RESUME(process, &ret);
    if (ret != NO_ERROR) {
        check("RESUME() of a thread", (int64_t) ret, (int64_t) NO_ERROR);
    }
}

void check_waits(const char *name, const caller_t *caller)
{
    check(name, caller->returns, 0);
}

void check_result(const char *name, const caller_t *caller, int result,
                  int error)
{
    check(name, caller->returns, 1);
    check("  the result", caller->result, result);
    check("  the error", caller->error_number, error);
}
