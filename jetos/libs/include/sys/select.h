/*
 * Copyright (C) 2027 Kirill Brazhnikov <agamemnon886@gmail.com>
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
	The <sys/select.h> header of libc: a wait until one of several sockets
	is ready (jetos/libs/libc/docs, chapter "Waiting for sockets"). Of the
	standard, pselect() is missing: no FACE profile for safety has it.

	MISRA C:2025 Rule 5.10 and Rule 20.15 deviation (this header): this is
	the <sys/select.h> header of JetOS's own C library, so it defines the
	standard names. Its include guard is a name reserved for the
	implementation, so that an application may use every other name.

	MISRA C:2025 Rule 21.5 and Rule 21.10 deviation (this header): the
	standard wants the type sigset_t of <signal.h> and the struct timespec
	of <time.h> here, and allows all of these headers.
*/

#ifndef _LIBJET_SYS_SELECT_H
#define _LIBJET_SYS_SELECT_H

#include <signal.h>
#include <sys/types.h>
#include <time.h>

/**
 * @macroname FD_SETSIZE
 *
 * @description
 * How many descriptors a set can have: as many as a partition (OPEN_MAX).
 */
#define FD_SETSIZE 32

/**
 * @typename fd_set
 *
 * @description
 * A set of descriptors.
 */
typedef struct {
    unsigned int __bits; /**< A bit for each descriptor, from 0 to 31. */
} fd_set;

/**
 * @typename struct timeval
 *
 * @description
 * A time in seconds and microseconds.
 */
struct timeval {
    time_t tv_sec; /**< The seconds. */
    suseconds_t tv_usec; /**< The microseconds, from 0 to 999999. */
};

/** @prototypes */
void FD_CLR(int fd, fd_set *fdset);
int FD_ISSET(int fd, const fd_set *fdset);
void FD_SET(int fd, fd_set *fdset);
void FD_ZERO(fd_set *fdset);
int select(int nfds, fd_set *readfds, fd_set *writefds, fd_set *errorfds,
           struct timeval *timeout);
/** @endprototypes */

#endif /* _LIBJET_SYS_SELECT_H */
