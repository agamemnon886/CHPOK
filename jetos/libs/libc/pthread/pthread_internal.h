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
 *
 * Modified by Kirill Brazhnikov, 2026-12-31: what the functions for the
 * scheduling share, how threads wait, and the result of a function with errno.
 * A signal can interrupt a thread, also one that waits.
 * PTHREAD_PRIORITY_SERVICE.
 *
 * Modified by Kirill Brazhnikov, 2027-01-01: __libc_wait_begin() and
 * __libc_wait_end(). PTHREAD_CONDATTR_VALID, __libc_mutex_release() and
 * __libc_values_end().
 */

/*
	What the files of libc for threads share, and the entry of a POSIX
	partition.

	MISRA C:2025 Rule 20.15 deviation (this header): the names that begin
	with two underscores are reserved for the implementation, which this is.
*/

#ifndef LIBJET_PTHREAD_INTERNAL_H
#define LIBJET_PTHREAD_INTERNAL_H

#include <errno.h>
#include <sched.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <time.h>
#include <core/syscall.h>
#include <kernel_shared_data.h>
#include <msection.h>
#include "../time/time_internal.h"

/**
 * @name The priorities of threads
 * The numbers that the scheduling parameters of a thread may have.
 * @{
 */

/**
 * @macroname PTHREAD_PRIORITY_MIN
 *
 * @description
 * The lowest priority of a thread, that of the kernel for a process.
 */
#define PTHREAD_PRIORITY_MIN 1

/**
 * @macroname PTHREAD_PRIORITY_MAX
 *
 * @description
 * The highest priority of a thread. The highest one of the kernel, 239, is
 * kept for the library itself.
 */
#define PTHREAD_PRIORITY_MAX 238

/**
 * @macroname PTHREAD_PRIORITY_SERVICE
 *
 * @description
 * The priority of the thread of the library itself, which waits for the timers.
 */
#define PTHREAD_PRIORITY_SERVICE (PTHREAD_PRIORITY_MAX + 1)

/**
 * @macroname PTHREAD_PRIORITY_MAIN
 *
 * @description
 * The priority of the thread that runs main(), 119: in the middle, so that
 * there are as many priorities above it as below it.
 */
#define PTHREAD_PRIORITY_MAIN \
    ((PTHREAD_PRIORITY_MIN + PTHREAD_PRIORITY_MAX) / 2)

/** @} */

/**
 * @name The stacks of threads
 * Their sizes, in bytes.
 * @{
 */

/**
 * @macroname PTHREAD_STACK_DEFAULT
 *
 * @description
 * The size of the stack of a thread to which pthread_attr_setstack() has given
 * none: 8 KiB, for which the configuration of a partition has the memory
 * (STACK_SIZE in misc/scripts/generate/config_data.py).
 */
#define PTHREAD_STACK_DEFAULT 8192U

/**
 * @macroname PTHREAD_STACK_MAX
 *
 * @description
 * The largest size of a stack: 1 GiB, the most memory that a partition can
 * have.
 */
#define PTHREAD_STACK_MAX 0x40000000U

/**
 * @macroname PTHREAD_STACK_ALIGN
 *
 * @description
 * The address and the size of a stack are multiples of this number, which the
 * ABI requires of the stack pointer on x86_64 and on arm64.
 */
#define PTHREAD_STACK_ALIGN 16U

/** @} */

/**
 * @macroname PTHREAD_ATTR_VALID
 *
 * @description
 * The state of an object of type pthread_attr_t between pthread_attr_init() and
 * pthread_attr_destroy(): the letters "attr" as a number, which an object that
 * nobody has initialized hardly ever has.
 */
#define PTHREAD_ATTR_VALID 0x61747472U

/**
 * @macroname PTHREAD_MUTEXATTR_VALID
 *
 * @description
 * The state of an object of type pthread_mutexattr_t between
 * pthread_mutexattr_init() and pthread_mutexattr_destroy(): the letters "matr"
 * as a number, which an object that nobody has initialized hardly ever has.
 */
#define PTHREAD_MUTEXATTR_VALID 0x6d617472U

/**
 * @macroname PTHREAD_CONDATTR_VALID
 *
 * @description
 * The state of an object of type pthread_condattr_t between
 * pthread_condattr_init() and pthread_condattr_destroy(): the letters "catr" as
 * a number, which an object that nobody has initialized hardly ever has.
 */
#define PTHREAD_CONDATTR_VALID 0x63617472U

/**
 * @macroname PTHREAD_ID_NONE
 *
 * @description
 * The ID of no thread: it is that of the main process of the partition, which
 * runs no thread.
 */
#define PTHREAD_ID_NONE 0U

/**
 * @name The states of an object of type pthread_once_t
 * After its first value, PTHREAD_ONCE_INIT.
 * @{
 */

/**
 * @macroname PTHREAD_ONCE_RUNNING
 *
 * @description
 * A thread has called the function, which hasn't returned yet.
 */
#define PTHREAD_ONCE_RUNNING 1

/**
 * @macroname PTHREAD_ONCE_DONE
 *
 * @description
 * The function has returned.
 */
#define PTHREAD_ONCE_DONE 2

/** @} */

/**
 * @macroname PTHREAD_DECIMAL_BASE
 *
 * @description
 * The base of the numbers in the names of threads, and in the message of a
 * signal that ends the partition.
 */
#define PTHREAD_DECIMAL_BASE 10U

/**
 * @macroname PTHREAD_FAILED
 *
 * @description
 * What a function that reports its error in errno returns after one.
 */
#define PTHREAD_FAILED (-1)

/*
	Makes the result of a function of an error number, or of 0 if there is
	no error: stores the number in errno, and returns PTHREAD_FAILED or 0.
*/
static inline int __libc_result(int error)
{
    int result = 0;

    if (error != 0) {
        errno = error;
        result = PTHREAD_FAILED;
    }

    return result;
}

// Whether the library has a scheduling policy.
static inline bool __libc_is_policy(int policy)
{
    return (policy == SCHED_FIFO) || (policy == SCHED_RR) ||
           (policy == SCHED_OTHER);
}

// Whether a thread can have a priority.
static inline bool __libc_is_priority(int priority)
{
    return (priority >= PTHREAD_PRIORITY_MIN) &&
           (priority <= PTHREAD_PRIORITY_MAX);
}

// Whether a time limit is one: NULL, or a time whose nanoseconds are right.
static inline bool __libc_is_limit(const struct timespec *limit)
{
    return (limit == NULL) ||
           ((limit->tv_nsec >= 0) && (limit->tv_nsec < TIME_NSECS_PER_SEC));
}

/*
	Lets signals interrupt the calling thread from now on, if it isn't in a
	critical section. One that has come before interrupts it here.
*/
static inline void __libc_signals_on(void)
{
    jet_thread_shared_data_t *self = &kshd.tshd[kshd.current_thread_id];

    self->signals_on = 1U;
    if (self->signal_request != 0U) {
        (void) jet_resched();
    }
}

/*
	The critical section of what libc keeps for the threads (their policies,
	their priorities, what they wait for) and of all objects for which
	threads wait. One for all of them: each stay in it is short, and a
	thread that waits can only be in one.
*/
extern msection_t __libc_thread_section;

/** @prototypes */
// Reads the scheduling policy and the priority of a thread.
void __libc_thread_get_sched(uint32_t id, int *policy, int *priority);

/*
	The highest priority ceiling of the mutexes that a thread owns, 0 if
	none has one. In __libc_thread_section.
*/
int __libc_thread_ceiling(uint32_t id);

/*
	Gives a thread the priority that it has to run with: the higher one of
	its own and of the ceilings of its mutexes. In __libc_thread_section.
*/
void __libc_thread_update_priority(uint32_t id);

/*
	Whether a thread waits for an object, which may contain anything. Only
	the address of waiting counts. In __libc_thread_section.
*/
bool __libc_is_waited_for(const unsigned int *waiting);

/*
	Whether the waiting thread a gets an object before the thread b: the one
	with the higher priority, and then the one that has waited longer. In
	__libc_thread_section.
*/
bool __libc_is_before(uint32_t a, uint32_t b);

/*
	Makes a time limit of an interval: the time of CLOCK_MONOTONIC after it.
	Returns limit, or NULL if interval is NULL or too long for a time.
*/
const struct timespec *__libc_limit_after(const struct timespec *interval,
                                          struct timespec *limit);

/*
	Lets the calling thread wait until another one wakes it for the same
	object, or until a time of the clock clk_id, CLOCK_REALTIME or
	CLOCK_MONOTONIC (NULL: without a limit). waiting: the number of waiting
	threads that the object has. place: the place of the thread among them,
	0 for a new wait. Returns 0, ETIMEDOUT, EINTR if a signal has come,
	EINVAL if it is another clock, or EDEADLK if the thread may not wait. In
	__libc_thread_section, which the thread leaves while it waits.

	After EINTR, the caller leaves the section, where the function that
	handles the signal runs. Then it may wait again with the same place.
*/
int __libc_wait(unsigned int *waiting, clockid_t clk_id,
                const struct timespec *limit, uint64_t *place);

/*
	The two parts of __libc_wait(), for a wait with another system call in
	between. __libc_wait_begin() returns false if a signal has come already:
	then the thread doesn't wait. __libc_wait_end() gets the result of the
	system call and returns that of the wait. In __libc_thread_section.
*/
bool __libc_wait_begin(unsigned int *waiting, uint64_t *place);
int __libc_wait_end(unsigned int *waiting, int32_t error);

/*
	Ends the wait of a thread, if it waits, since a signal has come for it.
	In __libc_thread_section.
*/
void __libc_interrupt(uint32_t id);

/*
	Wakes a thread that waits for an object. Returns whether it was woken:
	not if its time limit has already ended the wait. In
	__libc_thread_section.
*/
bool __libc_wake(unsigned int *waiting, uint32_t id);

/*
	Wakes the thread that is the first one to get an object: the one with
	the highest priority, and of several that which has waited the longest.
	Returns its ID, or PTHREAD_ID_NONE if none waits. In
	__libc_thread_section.
*/
uint32_t __libc_wake_first(unsigned int *waiting);

/*
	Unlocks a mutex, which gets the first waiting thread as its owner.
	Returns 0, EINVAL if it isn't a mutex, or EPERM if the calling thread
	doesn't own it. In __libc_thread_section.
*/
int __libc_mutex_release(pthread_mutex_t *mutex);

/*
	Gives the values that the calling thread has for the keys to their
	destructors, as at the end of a thread. After that, it has none.
*/
void __libc_values_end(void);

/*
	The entry of a POSIX partition (the file entry in its directory of the
	build names it to the linker).
*/
void __libc_posix_start(void);

/*
	The main() of the application, which may also be defined without
	parameters.

	MISRA C:2025 Rule 8.3 and Rule 8.5 deviation: C has these two forms of
	main(). The entry of an ARINC 653 partition declares the other one
	(<init_arinc.h>).
*/
int main(int argc, char *argv[]);
/** @endprototypes */

#endif /* LIBJET_PTHREAD_INTERNAL_H */
