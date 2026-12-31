/*
 * Copyright (C) 2026-2027 Kirill Brazhnikov <agamemnon886@gmail.com>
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
	What the partitions of the test of the calendar time share: the times,
	and the helpers.

	MISRA C:2025 Rule 21.6 and Rule 21.10 deviation (this header): the test
	is that of the clocks of <time.h>, and prints its results.

	MISRA C:2025 Rule 8.9 deviation (this header): each partition has its
	own number of failures, which main() prints at the end.
*/

#ifndef CALENDAR_H
#define CALENDAR_H

#include <errno.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <time.h>
#include <arinc653/queueing.h>
#include <arinc653/time.h>
#include <arinc653/types.h>

#define MILLISECOND 1000000LL
#define SECOND (1000 * MILLISECOND)
#define HOUR (3600 * SECOND)
// The schedule, as in config.xml.
#define MAJOR_FRAME (50 * MILLISECOND)
// By how much a thread may notice a time too late.
#define TOLERANCE MILLISECOND
// The messages between the partitions, as in config.xml.
#define MESSAGE_BYTES 4
#define MESSAGES 4

static int32_t fails;

// Checks a number, and prints the result.
static inline void check(const char *name, int64_t got, int64_t want)
{
    if (got == want) {
        (void) printf("TEST %s: PASS\n", name);
    } else {
        (void) printf("TEST %s: FAIL (got %lld, want %lld)\n", name,
                      (long long) got, (long long) want);
        fails++;
    }
}

// Checks that a time isn't before another one, and at most TOLERANCE after it.
static inline void check_time(const char *name, int64_t got, int64_t want)
{
    check(name, (got >= want) && (got < (want + TOLERANCE)), true);
    if ((got < want) || (got >= (want + TOLERANCE))) {
        (void) printf("     got %lld, want %lld\n", (long long) got,
                      (long long) want);
    }
}

// Returns the time of a clock in nanoseconds.
static inline int64_t time_of(clockid_t clock_id)
{
    struct timespec value = { .tv_sec = 0, .tv_nsec = 0 };

    (void) clock_gettime(clock_id, &value);
    return ((int64_t) value.tv_sec * SECOND) + value.tv_nsec;
}

static inline struct timespec spec_of(int64_t nanoseconds)
{
    const struct timespec value = {
        .tv_sec = nanoseconds / SECOND,
        .tv_nsec = (long) (nanoseconds % SECOND)
    };

    return value;
}

// Sets a clock. Returns the error number, or 0.
static inline int set_clock(clockid_t clock_id, int64_t seconds,
                            long nanoseconds)
{
    const struct timespec value = {
        .tv_sec = seconds,
        .tv_nsec = nanoseconds
    };
    int error = 0;

    if (clock_settime(clock_id, &value) != 0) {
        error = errno;
        errno = 0;
    }

    return error;
}

// Moves the calendar time by some nanoseconds. Returns the error number, or 0.
static inline int move_clock(int64_t difference)
{
    const int64_t value = time_of(CLOCK_REALTIME) + difference;

    return set_clock(CLOCK_REALTIME, value / SECOND, (long) (value % SECOND));
}

// By how much the calendar time differs from the time of CLOCK_MONOTONIC.
static inline int64_t offset(void)
{
    const int64_t monotonic = time_of(CLOCK_MONOTONIC);

    return time_of(CLOCK_REALTIME) - monotonic;
}

/*
	Lets the calling thread wait until a time of CLOCK_REALTIME that comes
	only because another partition sets this clock. Nothing else happens in
	the partition meanwhile.
*/
static inline void wait_for_change(const char *name, int64_t limit)
{
    const struct timespec until = spec_of(limit);
    const int64_t begin = time_of(CLOCK_MONOTONIC);

    check(name, clock_nanosleep(CLOCK_REALTIME, TIMER_ABSTIME, &until, NULL),
          0);
    check("  it goes on in its next window",
          time_of(CLOCK_MONOTONIC) < (begin + (2 * MAJOR_FRAME)), true);
}

/*
	Checks this difference. It may be a bit smaller than expected, because
	some time passes until move_clock() sets the clock.
*/
static inline void check_offset(const char *name, int64_t want)
{
    const int64_t got = offset();

    check(name, (got > (want - TOLERANCE)) && (got < (want + TOLERANCE)), true);
}

static inline QUEUING_PORT_ID_TYPE create_port(const char *name,
                                               PORT_DIRECTION_TYPE direction)
{
    QUEUING_PORT_NAME_TYPE port_name = "";
    QUEUING_PORT_ID_TYPE port = 0;
    RETURN_CODE_TYPE ret;

    (void) snprintf(port_name, sizeof(port_name), "%s", name);
    CREATE_QUEUING_PORT(port_name, MESSAGE_BYTES, MESSAGES, direction, FIFO,
                        &port, &ret);
    check("CREATE_QUEUING_PORT()", (int64_t) ret, (int64_t) NO_ERROR);
    return port;
}

// Tells another partition that it can go on.
static inline void send_message(QUEUING_PORT_ID_TYPE port)
{
    static uint8_t message[MESSAGE_BYTES];
    RETURN_CODE_TYPE ret;

    SEND_QUEUING_MESSAGE(port, message, MESSAGE_BYTES, 0, &ret);
    check("SEND_QUEUING_MESSAGE()", (int64_t) ret, (int64_t) NO_ERROR);
}

// Waits until another partition does that.
static inline void await_message(QUEUING_PORT_ID_TYPE port)
{
    uint8_t message[MESSAGE_BYTES];
    MESSAGE_SIZE_TYPE length;
    RETURN_CODE_TYPE ret;

    RECEIVE_QUEUING_MESSAGE(port, INFINITE_TIME_VALUE, message, &length, &ret);
    check("RECEIVE_QUEUING_MESSAGE()", (int64_t) ret, (int64_t) NO_ERROR);
}

#endif // CALENDAR_H
