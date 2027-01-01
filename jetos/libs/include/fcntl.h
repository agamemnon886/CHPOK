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
 * Modified by Kirill Brazhnikov, 2027-01-01: O_RDONLY, O_RDWR, O_ACCMODE and
 * O_TRUNC. The modes of files. O_WRONLY and O_NONBLOCK.
 */

/*
	The <fcntl.h> header of libc: the flags of sem_open(), shm_open() and
	mq_open() (jetos/libs/libc/docs, chapters "Semaphores", "Files" and
	"Message queues"). The profile has no function that opens a file yet.

	MISRA C:2025 Rule 5.10 and Rule 20.15 deviation (this header): this is
	the <fcntl.h> header of JetOS's own C library, so it defines the
	standard names. Its include guard is a name reserved for the
	implementation, so that an application may use every other name.
*/
#ifndef _LIBJET_FCNTL_H
#define _LIBJET_FCNTL_H

#include <posix_modes.h>
#include <sys/types.h>

/**
 * @name Access modes
 * What a descriptor is for.
 * @{
 */

/**
 * @macroname O_RDONLY
 *
 * @description
 * Only for reading.
 */
#define O_RDONLY 0x0

/**
 * @macroname O_WRONLY
 *
 * @description
 * Only for writing.
 */
#define O_WRONLY 0x1

/**
 * @macroname O_RDWR
 *
 * @description
 * For reading and writing.
 */
#define O_RDWR 0x2

/**
 * @macroname O_ACCMODE
 *
 * @description
 * The bits of the flags that have the access mode.
 */
#define O_ACCMODE 0x3

/** @} */

/**
 * @name Flags for opening an object
 * What sem_open(), shm_open() and mq_open() do if the object doesn't exist, or
 * if it does.
 * @{
 */

/**
 * @macroname O_CREAT
 *
 * @description
 * An object that doesn't exist is created.
 */
#define O_CREAT 0x40

/**
 * @macroname O_EXCL
 *
 * @description
 * With O_CREAT: an object that exists is an error.
 */
#define O_EXCL 0x80

/**
 * @macroname O_TRUNC
 *
 * @description
 * An object that exists gets the size 0 (shm_open()).
 */
#define O_TRUNC 0x200

/** @} */

/**
 * @macroname O_NONBLOCK
 *
 * @description
 * A function doesn't wait, but fails with EAGAIN (mq_open()).
 */
#define O_NONBLOCK 0x800

#endif /* _LIBJET_FCNTL_H */
