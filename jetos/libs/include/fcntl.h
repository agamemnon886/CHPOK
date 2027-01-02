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
 *
 * Modified by Kirill Brazhnikov, 2027-01-02: open() and creat(), with all flags
 * of the standard, and the constants of lseek().
 */

/*
	The <fcntl.h> header of libc: open() and creat() (jetos/libs/libc/docs,
	chapter "Files"), and their flags, some of which are also for
	sem_open(), shm_open() and mq_open() (chapters "Semaphores" and "Message
	queues").

	MISRA C:2025 Rule 5.10 and Rule 20.15 deviation (this header): this is
	the <fcntl.h> header of JetOS's own C library, so it defines the
	standard names. Its include guard is a name reserved for the
	implementation, so that an application may use every other name.
*/
#ifndef _LIBJET_FCNTL_H
#define _LIBJET_FCNTL_H

#include <posix_modes.h>
#include <posix_seek.h>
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
 * @macroname O_SEARCH
 *
 * @description
 * Only to look for names in a directory, for which the permission to search in
 * it is needed.
 */
#define O_SEARCH 0x3

/**
 * @macroname O_EXEC
 *
 * @description
 * Only to execute a file: the same as @p{O_SEARCH}.
 */
#define O_EXEC O_SEARCH

/**
 * @macroname O_ACCMODE
 *
 * @description
 * The bits of the flags that have the access mode.
 */
#define O_ACCMODE 0x3

/** @} */

/**
 * @name Flags for opening
 * What open(), sem_open(), shm_open() and mq_open() do with the file or the
 * object.
 * @{
 */

/**
 * @macroname O_CREAT
 *
 * @description
 * A file or an object that doesn't exist is created.
 */
#define O_CREAT 0x40

/**
 * @macroname O_EXCL
 *
 * @description
 * With O_CREAT: a file or an object that exists is an error.
 */
#define O_EXCL 0x80

/**
 * @macroname O_TRUNC
 *
 * @description
 * A file or an object that exists gets the size 0 (open() and shm_open()).
 */
#define O_TRUNC 0x200

/**
 * @macroname O_DIRECTORY
 *
 * @description
 * A file that isn't a directory is an error (open()).
 */
#define O_DIRECTORY 0x10000

/**
 * @macroname O_NOCTTY
 *
 * @description
 * A terminal doesn't become that of the process: nothing for open(), since a
 * partition has no terminal.
 */
#define O_NOCTTY 0x100

/**
 * @macroname O_NOFOLLOW
 *
 * @description
 * A symbolic link is an error: nothing for open(), since a volume has no
 * symbolic links.
 */
#define O_NOFOLLOW 0x20000

/**
 * @macroname O_CLOEXEC
 *
 * @description
 * The descriptor is closed when the process executes another program: nothing
 * for open(), since a partition has only one.
 */
#define O_CLOEXEC 0x80000

/**
 * @macroname O_CLOFORK
 *
 * @description
 * A child process doesn't get the descriptor: nothing for open(), since a
 * partition has no child processes.
 */
#define O_CLOFORK 0x100000

/**
 * @macroname O_TTY_INIT
 *
 * @description
 * A terminal gets its initial state: nothing for open().
 */
#define O_TTY_INIT 0x0

/** @} */

/**
 * @name Flags for what is open
 * How the functions that read and write treat a file or an object.
 * @{
 */

/**
 * @macroname O_APPEND
 *
 * @description
 * write() always writes at the end of the file.
 */
#define O_APPEND 0x400

/**
 * @macroname O_NONBLOCK
 *
 * @description
 * A function doesn't wait, but fails with EAGAIN (mq_open()). It is nothing for
 * open(), since no function waits for a file.
 */
#define O_NONBLOCK 0x800

/**
 * @macroname O_DSYNC
 *
 * @description
 * write() returns when the data are where they stay: nothing for open(), since
 * that is always so for a volume in RAM.
 */
#define O_DSYNC 0x1000

/**
 * @macroname O_RSYNC
 *
 * @description
 * read() returns when the data that it has read are where they stay: nothing
 * for open(), as @p{O_DSYNC}.
 */
#define O_RSYNC 0x2000

/**
 * @macroname O_SYNC
 *
 * @description
 * write() returns when the data and the status of the file are where they stay:
 * nothing for open(), as @p{O_DSYNC}.
 */
#define O_SYNC 0x4000

/** @} */

/** @prototypes */
int creat(const char *path, mode_t mode);
int open(const char *path, int oflag, ...);
/** @endprototypes */

#endif /* _LIBJET_FCNTL_H */
