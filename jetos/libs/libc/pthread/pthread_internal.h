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
 *
 * Modified by Kirill Brazhnikov, 2026-12-31: what the functions for the
 * scheduling share.
 */

/*
	What the files of libc for threads share, and the entry of a POSIX
	partition.

	MISRA C:2025 Rule 20.15 deviation (this header): the names that begin with
	two underscores are reserved for the implementation, which this is.
*/

#ifndef LIBJET_PTHREAD_INTERNAL_H
#define LIBJET_PTHREAD_INTERNAL_H

#include <sched.h>
#include <stdbool.h>
#include <stdint.h>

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
 * The base of the numbers in the names of threads.
 */
#define PTHREAD_DECIMAL_BASE 10U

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

/** @prototypes */
// Reads the scheduling policy and the priority of a thread.
void __libc_thread_get_sched(uint32_t id, int *policy, int *priority);

/*
	The entry of a POSIX partition (the file entry in its directory of the build
	names it to the linker).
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
