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
	What the files of the test of timers share.

	MISRA C:2025 Rule 21.5 and Rule 21.10 deviation (this header): the test
	is that of the timers of <time.h>, which send signals.
*/

#ifndef TIMERS_H
#define TIMERS_H

#include <signal.h>
#include <stdbool.h>
#include <stdint.h>
#include <time.h>

#define MICROSECOND 1000LL
#define MILLISECOND (1000 * MICROSECOND)
#define SECOND (1000 * MILLISECOND)
// The schedule, as in config.xml: the window of P1, and all.
#define P1_WINDOW (40 * MILLISECOND)
#define MAJOR_FRAME (50 * MILLISECOND)
// How many timers and threads P1 can create, as in P1/config.xml.
#define TIMERS 4
#define THREADS 6
// By how much a thread may notice a time too late.
#define TOLERANCE MILLISECOND
// What an output of a function has before the call.
#define UNCHANGED (-7)
// The value of the timers of the test.
#define VALUE 4711

extern int32_t fails;

// Checks a number, and prints the result.
void check(const char *name, int64_t got, int64_t want);

// Checks that a function has returned -1 with an error in errno.
void check_error(const char *name, int result, int error);

// Checks that a time isn't before another one, and at most TOLERANCE after it.
void check_time(const char *name, int64_t got, int64_t want);

// Returns the time of CLOCK_MONOTONIC in nanoseconds.
int64_t now(void);

// Returns the time of a clock in nanoseconds.
int64_t time_of(clockid_t clock_id);

// Converts a time, and a time back into nanoseconds.
struct timespec spec_of(int64_t nanoseconds);
int64_t nanoseconds_of(const struct timespec *value);

// Waits until a time window of P1 begins.
void wait_for_window(void);

// Computes until a time of CLOCK_MONOTONIC, without a call of the library that
// waits.
void compute_until(int64_t end);

// Returns the set of one signal.
sigset_t set_of(int signo);

// Creates a timer of CLOCK_MONOTONIC that sends a signal with VALUE.
timer_t create_timer(int signo);

// Sets the times of a timer in nanoseconds. Returns the error number, or 0.
int set_timer(timer_t timer, int flags, int64_t first, int64_t period);

// Reads the times of a timer in nanoseconds.
int64_t left_of(timer_t timer);
int64_t period_of(timer_t timer);

// Waits for a signal, at most for some time. Returns its number, or 0.
int await(int signo, int64_t timeout, siginfo_t *info);

// The checks of nanosleep() and clock_nanosleep().
void test_sleep(void);

// The checks of timer_create() and timer_delete().
void test_create(void);

// The checks of timer_settime() and timer_gettime().
void test_times(void);

// The checks of the signals of timers and of their overruns.
void test_signals(void);

// The checks of timers whose functions a thread calls.
void test_threads(void);

// The checks of alarm().
void test_alarm(void);

#endif // TIMERS_H
