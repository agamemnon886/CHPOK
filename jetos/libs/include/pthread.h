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
 * Modified by Kirill Brazhnikov, 2026-12-31: pthread_getschedparam(),
 * pthread_setschedparam() and pthread_setschedprio().
 */

/*
	The <pthread.h> header of libc: the threads of a POSIX partition
	(jetos/libs/libc/docs, chapter "Threads"). It has only what the profile
	provides.

	MISRA C:2025 Rule 5.10 and Rule 20.15 deviation (this header): this is the
	<pthread.h> header of JetOS's own C library, so it declares and defines the
	standard names. Its include guard is a name reserved for the
	implementation, so that an application may use every other name.

	MISRA C:2025 Rule 21.10 deviation (this header): the standard requires it
	to make the names of <time.h> visible.
*/
#ifndef _LIBJET_PTHREAD_H
#define _LIBJET_PTHREAD_H

#include <sched.h>
#include <sys/types.h>
#include <time.h>

/**
 * @name Values of the attributes of a thread
 * What pthread_attr_setinheritsched() and pthread_attr_setscope() take.
 * @{
 */

/**
 * @macroname PTHREAD_INHERIT_SCHED
 *
 * @description
 * A new thread has the priority and the policy of the thread that creates it.
 */
#define PTHREAD_INHERIT_SCHED 0

/**
 * @macroname PTHREAD_EXPLICIT_SCHED
 *
 * @description
 * A new thread has the priority and the policy of its attributes.
 */
#define PTHREAD_EXPLICIT_SCHED 1

/**
 * @macroname PTHREAD_SCOPE_SYSTEM
 *
 * @description
 * A thread competes for the processor with all threads of the system. The
 * library doesn't support it: each partition has its own time.
 */
#define PTHREAD_SCOPE_SYSTEM 0

/**
 * @macroname PTHREAD_SCOPE_PROCESS
 *
 * @description
 * A thread competes for the processor with the threads of its partition.
 */
#define PTHREAD_SCOPE_PROCESS 1

/** @} */

/**
 * @macroname PTHREAD_NULL
 *
 * @description
 * The ID of no thread.
 */
#define PTHREAD_NULL ((const pthread_t) { .__id = 0U })

/**
 * @macroname PTHREAD_ONCE_INIT
 *
 * @description
 * The first value of an object of type pthread_once_t: the function that
 * pthread_once() calls for it hasn't been called yet.
 */
#define PTHREAD_ONCE_INIT 0

/** @prototypes */
int pthread_attr_destroy(pthread_attr_t *attr);
int pthread_attr_getinheritsched(const pthread_attr_t *attr,
                                 int *inheritsched);
int pthread_attr_getschedparam(const pthread_attr_t *attr,
                               struct sched_param *param);
int pthread_attr_getschedpolicy(const pthread_attr_t *attr, int *policy);
int pthread_attr_getscope(const pthread_attr_t *attr, int *contentionscope);
int pthread_attr_getstack(const pthread_attr_t *attr, void **stackaddr,
                          size_t *stacksize);
int pthread_attr_init(pthread_attr_t *attr);
int pthread_attr_setinheritsched(pthread_attr_t *attr, int inheritsched);
int pthread_attr_setschedparam(pthread_attr_t *attr,
                               const struct sched_param *param);
int pthread_attr_setschedpolicy(pthread_attr_t *attr, int policy);
int pthread_attr_setscope(pthread_attr_t *attr, int contentionscope);
int pthread_attr_setstack(pthread_attr_t *attr, void *stackaddr,
                          size_t stacksize);
int pthread_create(pthread_t *thread, const pthread_attr_t *attr,
                   void *(*start_routine)(void *), void *arg);
int pthread_equal(pthread_t t1, pthread_t t2);
int pthread_getcpuclockid(pthread_t thread_id, clockid_t *clock_id);
int pthread_getschedparam(pthread_t thread, int *policy,
                          struct sched_param *param);
int pthread_once(pthread_once_t *once_control, void (*init_routine)(void));
pthread_t pthread_self(void);
int pthread_setschedparam(pthread_t thread, int policy,
                          const struct sched_param *param);
int pthread_setschedprio(pthread_t thread, int prio);
/** @endprototypes */

#endif /* _LIBJET_PTHREAD_H */
