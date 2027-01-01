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
	The <devctl.h> header of libc: posix_devctl(), which FACE restricts to
	sockets (jetos/libs/libc/docs, chapter "Network").

	MISRA C:2025 Rule 5.10 and Rule 20.15 deviation (this header): this is
	the <devctl.h> header of JetOS's own C library, so it defines the
	standard names. Its include guard is a name reserved for the
	implementation, so that an application may use every other name.
*/
#ifndef _LIBJET_DEVCTL_H
#define _LIBJET_DEVCTL_H

#define __need_size_t
#include <stddef.h>

/*
 * The standard doesn't have this name. An application that asks for its edition
 * of 2024 may use it for something else.
 */
#if !(defined(_POSIX_C_SOURCE) && (_POSIX_C_SOURCE >= 202405L)) && \
    !(defined(_XOPEN_SOURCE) && (_XOPEN_SOURCE >= 800))
/**
 * @macroname SOCKCLOSE
 *
 * @description
 * The command of posix_devctl() that closes a socket (FACE).
 */
#define SOCKCLOSE 0x5301
#endif

/** @prototypes */

// Gives a command to a socket: FIONBIO or SOCKCLOSE. Returns an error number.
int posix_devctl(int fildes, int dcmd, void *dev_data_ptr, size_t nbyte,
                 int *dev_info_ptr);

/** @endprototypes */

#endif /* _LIBJET_DEVCTL_H */
