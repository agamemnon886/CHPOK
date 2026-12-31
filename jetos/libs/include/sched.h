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
 * Modified by Kirill Brazhnikov, 2026-12-31: the functions for the scheduling
 * of threads. SCHED_RR is supported.
 */

/*
	The <sched.h> header of libc: the scheduling of threads
	(jetos/libs/libc/docs, chapter "Threads").

	MISRA C:2025 Rule 5.10 and Rule 20.15 deviation (this header): this is the
	<sched.h> header of JetOS's own C library, so it defines the standard
	names. Its include guard is a name reserved for the implementation, so
	that an application may use every other name.

	MISRA C:2025 Rule 21.10 deviation (this header): one of its functions
	takes a struct timespec of <time.h>. The standard allows it to make the
	names of that header visible.
*/
#ifndef _LIBJET_SCHED_H
#define _LIBJET_SCHED_H

#include <sys/types.h>
#include <time.h>

/**
 * @name Scheduling policies
 * How the threads of one priority share the processor.
 * @{
 */

/**
 * @macroname SCHED_OTHER
 *
 * @description
 * Another policy, for threads that need no particular one. The standard leaves
 * it to the implementation: the library treats it as SCHED_FIFO.
 */
#define SCHED_OTHER 0

/**
 * @macroname SCHED_FIFO
 *
 * @description
 * First in, first out: a thread runs until it waits, or until one of a higher
 * priority can run.
 */
#define SCHED_FIFO 1

/**
 * @macroname SCHED_RR
 *
 * @description
 * Round robin: as SCHED_FIFO, but after a time slice, the thread lets the
 * others of its priority run (TimeSlice in config.xml).
 */
#define SCHED_RR 2

/** @} */

/**
 * @typename struct sched_param
 *
 * @description
 * The scheduling parameters of a thread (the POSIX structure, which keeps its
 * tag).
 */
struct sched_param
{
    /** The priority: a thread of a larger number runs first. */
    int sched_priority;
};

/** @prototypes */
int sched_get_priority_max(int policy);
int sched_get_priority_min(int policy);
int sched_rr_get_interval(pid_t pid, struct timespec *interval);
int sched_yield(void);
/** @endprototypes */

#endif /* _LIBJET_SCHED_H */
