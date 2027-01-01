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
 * Modified by Kirill Brazhnikov, 2026-12-31: the policy of a thread, the length
 * of a time slice, what a thread waits for and owns, the named semaphores, and
 * the signals that a thread blocks, waits for and has handled. The timers, and
 * the pending signals, which were in signal.c.
 *
 * Modified by Kirill Brazhnikov, 2027-01-01: __libc_host_t, and the hosts of
 * the project. The values that each thread has for itself.
 */

/*
	What the configuration of a POSIX partition gives to libc: the build
	defines these objects in the deployment.c of the partition, from its
	config.xml (misc/templates/deployment_user.tpl). An ARINC 653 partition
	doesn't have them, so the linker reports them as undefined if it uses
	the threads of POSIX.

	MISRA C:2025 Rule 21.10 deviation (this header): the length of a time
	slice is a struct timespec of <time.h>, as sched_rr_get_interval() gives
	it.

	MISRA C:2025 Rule 21.5 deviation (this header): the signals of a thread
	have the types of <signal.h>.
*/

#ifndef LIBJET_POSIX_CONFIG_H
#define LIBJET_POSIX_CONFIG_H

#include <fenv.h>
#include <semaphore.h>
#include <signal.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <time.h>

/**
 * @typename __libc_start_fn_t
 *
 * @description
 * The function of a thread: its argument is the one that pthread_create() got,
 * and nobody reads what it returns.
 */
typedef void *(*__libc_start_fn_t)(void *arg);

/**
 * @typename __libc_thread_t
 *
 * @description
 * What libc keeps for a thread of a POSIX partition. The thread that creates it
 * fills it in before the new thread runs.
 */
typedef struct {
    __libc_start_fn_t start; /**< The function that the thread runs. */
    void *arg; /**< The argument of this function. */
    /** The floating-point environment with which the thread starts. */
    fenv_t environment;
    /** The priority of the thread, which its own threads can inherit. 0: no
     * thread. */
    uint8_t priority;
    uint8_t policy; /**< Its scheduling policy, which they can inherit, too. */
    /** How many threads the thread has created: for their names. */
    uint32_t created;
    /** What the thread waits for: the number of waiting threads that a mutex or
     * a semaphore has. NULL if it doesn't wait. */
    unsigned int *waits_for;
    /** Which wait it is: a thread that began to wait later has a greater
     * number. */
    uint64_t wait_number;
    /** The mutexes with a priority ceiling that the thread owns, the last one
     * first. NULL if it has none. */
    pthread_mutex_t *ceilings;
    sigset_t blocked; /**< The signals that it blocks. All, if it has ended. */
    sigset_t awaited; /**< The signals for one of which it waits. */
    /** Where the thread that sends such a signal stores it. */
    siginfo_t *received;
    bool is_interrupted; /**< Whether a signal has ended its last wait. */
    uint32_t handled; /**< How many signals functions have handled in it. */
    /** How many of these signals let a function that they interrupt fail: their
     * actions don't have the flag SA_RESTART. */
    uint32_t interruptions;
} __libc_thread_t;

/**
 * @typename __libc_named_semaphore_t
 *
 * @description
 * What libc keeps for a named semaphore.
 */
typedef struct {
    const char *name; /**< Its name, as in the configuration. */
    /** Whether the name exists: sem_open() creates it, sem_unlink() removes
     * it. */
    bool is_created;
    /** How many uses are open: sem_open() adds one, sem_close() removes one. */
    uint32_t opened;
    sem_t semaphore; /**< The semaphore. */
} __libc_named_semaphore_t;

/**
 * @typename __libc_timer_t
 *
 * @description
 * What libc keeps for a timer of a POSIX partition.
 */
typedef struct {
    bool is_used; /**< Whether timer_create() has created it. */
    /** How often it was created: a part of its ID, so that the ID of a deleted
     * timer isn't that of a new one. */
    unsigned int uses;
    clockid_t clock_id; /**< Its clock. */
    int notify; /**< What it does when it expires: SIGEV_SIGNAL, ... */
    siginfo_t info; /**< The signal that it sends. */
    /** When it expires, in nanoseconds of CLOCK_MONOTONIC. 0: never, it is
     * disarmed. */
    int64_t expiry;
    int64_t period; /**< Its period in nanoseconds, or 0. */
    bool is_pending; /**< Whether its signal is pending. */
    int overruns; /**< How often it has expired since it sent this signal. */
    int delivered; /**< The overruns of the last signal that a thread got. */
    __libc_notify_fn_t function; /**< The function for SIGEV_THREAD. */
    /** The ID of the thread that calls it, which stays with the timer. 0: it
     * never had one. */
    uint32_t thread;
    const void *stack; /**< The stack of this thread, or NULL. */
    size_t stack_size; /**< The size of this stack. */
    unsigned int waiting; /**< Whether the thread waits for a call: 1 or 0. */
    unsigned int calls; /**< How many calls it still has to make. */
} __libc_timer_t;

/**
 * @typename __libc_destructor_fn_t
 *
 * @description
 * The destructor of a key: a function that gets the value of a thread that
 * ends, and returns nothing.
 */
typedef void (*__libc_destructor_fn_t)(void *value);

/**
 * @typename __libc_host_t
 *
 * @description
 * A host: a partition or a multicast group, for getaddrinfo() and
 * getnameinfo().
 */
typedef struct {
    const char *name; /**< Its name. */
    uint32_t address; /**< Its address, in the byte order of the processor. */
} __libc_host_t;

/*
	One for each process of the partition: the kernel gives the processes
	their IDs from 0 on, and the ID is the index.

	MISRA C:2025 Rule 8.11 deviation: how many there are depends on the
	configuration of the partition.
*/
extern __libc_thread_t posix_config_threads[];

// How many bytes the stack of the thread that runs main() has (MainStack).
extern const uint32_t posix_config_main_stack;

// How long a time slice of a thread with the policy SCHED_RR is (TimeSlice).
extern const struct timespec posix_config_time_slice;

/*
	The semaphores that the partition may open (Named_Semaphores), and how
	many there are. Without any, the array has one element all the same.

	MISRA C:2025 Rule 8.11 deviation: how many there are depends on the
	configuration of the partition.
*/
extern __libc_named_semaphore_t posix_config_semaphores[];
extern const uint32_t posix_config_semaphores_n;

/*
	The timers of the partition (Timers), and how many there are, with the
	one for alarm(). Without the element Timers in config.xml, there are
	none: then the number is 0, the array has one element all the same, and
	posix_config_alarm, the index of the timer for alarm(), isn't defined.
	So the linker reports a partition that calls alarm(), which has no error
	to return.

	MISRA C:2025 Rule 8.11 deviation: how many there are depends on the
	configuration of the partition.
*/
extern __libc_timer_t posix_config_timers[];
extern const uint32_t posix_config_timers_n;
extern const uint32_t posix_config_alarm;

/*
	Room for the pending signals: SIGQUEUE_MAX of sigqueue(), and one of
	each timer.

	MISRA C:2025 Rule 8.11 deviation: how many timers there are depends on
	the configuration of the partition.
*/
extern siginfo_t posix_config_signals[];

/*
	The hosts of the project (Hosts), and how many there are. Without any,
	the array has one element all the same.

	MISRA C:2025 Rule 8.11 deviation: how many there are depends on the
	configuration of the project.
*/
extern const __libc_host_t posix_config_hosts[];
extern const uint32_t posix_config_hosts_n;

/*
	The name of the host that the partition is, or that of the partition if
	it is none, and its address, in the byte order of the processor, or 0.

	MISRA C:2025 Rule 8.11 deviation: the length of the name depends on the
	configuration of the project.
*/
extern const char posix_config_host_name[];
extern const uint32_t posix_config_address;

/*
	The destructors of the keys for which each thread has a value of its own
	(NULL: the key has none), and how many keys there can be (Keys). Without
	any, the array has one element all the same.

	MISRA C:2025 Rule 8.11 deviation: how many there are depends on the
	configuration of the partition.
*/
extern __libc_destructor_fn_t posix_config_destructors[];
extern const uint32_t posix_config_keys_n;

/*
	The values: first those of the process with the ID 0, one for each key,
	then those of the next one, and so on.

	MISRA C:2025 Rule 8.11 deviation: how many there are depends on the
	configuration of the partition.
*/
extern void *posix_config_values[];

#endif /* LIBJET_POSIX_CONFIG_H */
