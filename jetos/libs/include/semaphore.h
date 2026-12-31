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
 * Modified by Kirill Brazhnikov, 2026-12-31: sem_clockwait(), sem_destroy() and
 * sem_unlink().
 */

/*
	The <semaphore.h> header of libc: the semaphores of POSIX
	(jetos/libs/libc/docs, chapter "Semaphores"). They need a POSIX
	partition, as the threads of <pthread.h>.

	MISRA C:2025 Rule 5.10 and Rule 20.15 deviation (this header): this is
	the <semaphore.h> header of JetOS's own C library, so it declares and
	defines the standard names. Its include guard is a name reserved for the
	implementation, so that an application may use every other name.

	MISRA C:2025 Rule 21.10 deviation (this header): the standard requires
	it to define the struct timespec of <time.h>.
*/
#ifndef _LIBJET_SEMAPHORE_H
#define _LIBJET_SEMAPHORE_H

#include <fcntl.h>
#include <time.h>

/**
 * @typename sem_t
 *
 * @description
 * A POSIX semaphore.
 */
typedef struct {
    /** Whether it can be used: it is initialized, or open if it has a name. */
    unsigned int __state;
    unsigned int __value; /**< Its value. */
    unsigned int __waiting; /**< How many threads wait for it. */
} sem_t;

/**
 * @macroname SEM_FAILED
 *
 * @description
 * What sem_open() returns if it fails.
 */
#define SEM_FAILED ((sem_t *) NULL)

/** @prototypes */
int sem_clockwait(sem_t *sem, clockid_t clock_id,
                  const struct timespec *abstime);
int sem_close(sem_t *sem);
int sem_destroy(sem_t *sem);
int sem_getvalue(sem_t *sem, int *sval);
int sem_init(sem_t *sem, int pshared, unsigned int value);
sem_t *sem_open(const char *name, int oflag, ...);
int sem_post(sem_t *sem);
int sem_timedwait(sem_t *sem, const struct timespec *abstime);
int sem_trywait(sem_t *sem);
int sem_unlink(const char *name);
int sem_wait(sem_t *sem);
/** @endprototypes */

#endif /* _LIBJET_SEMAPHORE_H */
