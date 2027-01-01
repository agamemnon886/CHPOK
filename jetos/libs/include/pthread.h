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
 * Modified by Kirill Brazhnikov, 2026-12-31: pthread_getschedparam(),
 * pthread_setschedparam() and pthread_setschedprio(). The mutexes.
 *
 * Modified by Kirill Brazhnikov, 2027-01-01: the condition variables, the
 * values that each thread has for itself, and the size of the stack of a
 * thread.
 */

/*
	The <pthread.h> header of libc: the threads of a POSIX partition
	(jetos/libs/libc/docs, chapter "Threads"). It has only what the profile
	provides.

	MISRA C:2025 Rule 5.10 and Rule 20.15 deviation (this header): this is
	the <pthread.h> header of JetOS's own C library, so it declares and
	defines the standard names. Its include guard and __PTHREAD_MUTEX_VALID
	are names reserved for the implementation, so that an application may
	use every other name.

	MISRA C:2025 Rule 21.10 deviation (this header): the standard requires
	it to make the names of <time.h> visible.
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
 * @name The protocols of a mutex
 * What pthread_mutexattr_setprotocol() takes: how a mutex changes the priority
 * of the thread that owns it.
 * @{
 */

/**
 * @macroname PTHREAD_PRIO_NONE
 *
 * @description
 * The mutex doesn't change the priority of its owner.
 */
#define PTHREAD_PRIO_NONE 0

/**
 * @macroname PTHREAD_PRIO_INHERIT
 *
 * @description
 * The owner of the mutex gets the priority of the threads that wait for it. The
 * library doesn't support it.
 */
#define PTHREAD_PRIO_INHERIT 1

/**
 * @macroname PTHREAD_PRIO_PROTECT
 *
 * @description
 * The owner of the mutex runs at least with the priority ceiling of the mutex.
 */
#define PTHREAD_PRIO_PROTECT 2

/** @} */

/**
 * @macroname __PTHREAD_MUTEX_VALID
 *
 * @description
 * The state of an initialized mutex: the letters "mutx" as a number, which an
 * object that nobody has initialized hardly ever has.
 */
#define __PTHREAD_MUTEX_VALID 0x6d757478U

/**
 * @macroname PTHREAD_MUTEX_INITIALIZER
 *
 * @description
 * The first value of an object of type pthread_mutex_t: a mutex with the
 * default attributes, which no thread owns.
 */
#define PTHREAD_MUTEX_INITIALIZER \
    { .__state = __PTHREAD_MUTEX_VALID, .__protocol = PTHREAD_PRIO_NONE }

/**
 * @macroname __PTHREAD_COND_VALID
 *
 * @description
 * The state of an initialized condition variable: the letters "cond" as a
 * number, which an object that nobody has initialized hardly ever has.
 */
#define __PTHREAD_COND_VALID 0x636f6e64U

/**
 * @macroname PTHREAD_COND_INITIALIZER
 *
 * @description
 * The first value of an object of type pthread_cond_t: a condition variable
 * with the default attributes, at which no thread waits.
 */
#define PTHREAD_COND_INITIALIZER \
    { .__state = __PTHREAD_COND_VALID, .__clock = CLOCK_REALTIME }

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
int pthread_attr_getstacksize(const pthread_attr_t *attr,
                              size_t *stacksize);
int pthread_attr_init(pthread_attr_t *attr);
int pthread_attr_setinheritsched(pthread_attr_t *attr, int inheritsched);
int pthread_attr_setschedparam(pthread_attr_t *attr,
                               const struct sched_param *param);
int pthread_attr_setschedpolicy(pthread_attr_t *attr, int policy);
int pthread_attr_setscope(pthread_attr_t *attr, int contentionscope);
int pthread_attr_setstack(pthread_attr_t *attr, void *stackaddr,
                          size_t stacksize);
int pthread_attr_setstacksize(pthread_attr_t *attr, size_t stacksize);
int pthread_cond_broadcast(pthread_cond_t *cond);
int pthread_cond_destroy(pthread_cond_t *cond);
int pthread_cond_init(pthread_cond_t *cond, const pthread_condattr_t *attr);
int pthread_cond_signal(pthread_cond_t *cond);
int pthread_cond_timedwait(pthread_cond_t *cond, pthread_mutex_t *mutex,
                           const struct timespec *abstime);
int pthread_cond_wait(pthread_cond_t *cond, pthread_mutex_t *mutex);
int pthread_condattr_destroy(pthread_condattr_t *attr);
int pthread_condattr_getclock(const pthread_condattr_t *attr,
                              clockid_t *clock_id);
int pthread_condattr_init(pthread_condattr_t *attr);
int pthread_condattr_setclock(pthread_condattr_t *attr, clockid_t clock_id);
int pthread_create(pthread_t *thread, const pthread_attr_t *attr,
                   void *(*start_routine)(void *), void *arg);
int pthread_equal(pthread_t t1, pthread_t t2);
int pthread_getcpuclockid(pthread_t thread_id, clockid_t *clock_id);
int pthread_getschedparam(pthread_t thread, int *policy,
                          struct sched_param *param);
void *pthread_getspecific(pthread_key_t key);
int pthread_key_create(pthread_key_t *key, void (*destructor)(void *value));
int pthread_mutex_getprioceiling(const pthread_mutex_t *mutex,
                                 int *prioceiling);
int pthread_mutex_init(pthread_mutex_t *mutex,
                       const pthread_mutexattr_t *attr);
int pthread_mutex_lock(pthread_mutex_t *mutex);
int pthread_mutex_setprioceiling(pthread_mutex_t *mutex, int prioceiling,
                                 int *old_ceiling);
int pthread_mutex_timedlock(pthread_mutex_t *mutex,
                            const struct timespec *abstime);
int pthread_mutex_trylock(pthread_mutex_t *mutex);
int pthread_mutex_unlock(pthread_mutex_t *mutex);
int pthread_mutexattr_destroy(pthread_mutexattr_t *attr);
int pthread_mutexattr_getprioceiling(const pthread_mutexattr_t *attr,
                                     int *prioceiling);
int pthread_mutexattr_getprotocol(const pthread_mutexattr_t *attr,
                                  int *protocol);
int pthread_mutexattr_init(pthread_mutexattr_t *attr);
int pthread_mutexattr_setprioceiling(pthread_mutexattr_t *attr,
                                     int prioceiling);
int pthread_mutexattr_setprotocol(pthread_mutexattr_t *attr, int protocol);
int pthread_once(pthread_once_t *once_control, void (*init_routine)(void));
pthread_t pthread_self(void);
int pthread_setschedparam(pthread_t thread, int policy,
                          const struct sched_param *param);
int pthread_setschedprio(pthread_t thread, int prio);
int pthread_setspecific(pthread_key_t key, const void *value);
/** @endprototypes */

#endif /* _LIBJET_PTHREAD_H */
