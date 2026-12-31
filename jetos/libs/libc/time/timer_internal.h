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

// What the files of the timers of libc share.

/*
	MISRA C:2025 Rule 21.10 deviation (this header): it is a part of the
	library that provides <time.h>.
*/
#ifndef LIBC_TIMER_INTERNAL_H
#define LIBC_TIMER_INTERNAL_H

#include <limits.h>
#include <stdint.h>
#include <time.h>
#include <posix_config.h>

/**
 * @name The ID of a timer
 * An ID is the number of times that the timer was created, times
 * TIMER_ID_STEP, plus the index of the timer in posix_config_timers.
 * @{
 */

/**
 * @macroname TIMER_ID_STEP
 *
 * @description
 * More than the largest index of a timer, which is 256 (MAX_OBJECTS in
 * misc/scripts/generate/config_data.py).
 */
#define TIMER_ID_STEP 1024

/**
 * @macroname TIMER_USES_MAX
 *
 * @description
 * The most times that an ID counts, so that it is an int. Then it begins with 1
 * again.
 */
#define TIMER_USES_MAX ((unsigned int) (INT_MAX / TIMER_ID_STEP))

/** @} */

/**
 * @macroname TIMER_PERIOD_MIN
 *
 * @description
 * The shortest period of a timer: 100,000 nanoseconds. A shorter one is rounded
 * up, or the thread that waits for the timers would leave no processor time for
 * the others.
 */
#define TIMER_PERIOD_MIN 100000

/** @prototypes */
/*
	Starts the thread of the library that waits for the timers. Before
	NORMAL mode.
*/
void __libc_timer_start(void);

/*
	Sets when a timer expires, a time of CLOCK_MONOTONIC in nanoseconds (0:
	never), and its period (0: it has none), which is rounded up to
	TIMER_PERIOD_MIN. In __libc_thread_section.
*/
void __libc_timer_arm(__libc_timer_t *timer, int64_t expiry, int64_t period);

/*
	How many nanoseconds are left until a timer expires: 0 if it is
	disarmed, else at least 1. In __libc_thread_section.
*/
int64_t __libc_timer_left(const __libc_timer_t *timer);

/*
	The timer with an ID, or NULL if there is none. In
	__libc_thread_section.
*/
__libc_timer_t *__libc_timer_find(timer_t timerid);
/** @endprototypes */

#endif /* LIBC_TIMER_INTERNAL_H */
