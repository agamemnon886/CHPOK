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
 *
 * Modified by Kirill Brazhnikov, 2027-01-02: fstat(), mkdir() and umask().
 */

/*
	The <sys/stat.h> header of libc: what stat() and fstat() tell about a
	file, the permissions of files, mkdir() and umask()
	(jetos/libs/libc/docs, chapter "Files").

	MISRA C:2025 Rule 5.10 and Rule 20.15 deviation (this header): this is
	the <sys/stat.h> header of JetOS's own C library, so it defines the
	standard names. Its include guard is a name reserved for the
	implementation, so that an application may use every other name.

	MISRA C:2025 Rule 21.10 deviation (this header): the standard wants the
	struct timespec of <time.h> here, and allows all of this header.
*/

#ifndef _LIBJET_SYS_STAT_H
#define _LIBJET_SYS_STAT_H

#include <posix_modes.h>
#include <sys/types.h>
#include <time.h>

/**
 * @name Tests of the type
 * Whether a file has a type: 1 if it has, and 0 if it has not.
 * @{
 */

/**
 * @macroname S_ISBLK
 *
 * @description
 * Whether a file is a block device.
 *
 * @params_macro
 * @row{m, @d{The mode of the file (st_mode).}}
 * @endtable
 */
#define S_ISBLK(m) (((m) & S_IFMT) == S_IFBLK)

/**
 * @macroname S_ISCHR
 *
 * @description
 * Whether a file is a character device.
 *
 * @params_macro
 * @row{m, @d{The mode of the file (st_mode).}}
 * @endtable
 */
#define S_ISCHR(m) (((m) & S_IFMT) == S_IFCHR)

/**
 * @macroname S_ISDIR
 *
 * @description
 * Whether a file is a directory.
 *
 * @params_macro
 * @row{m, @d{The mode of the file (st_mode).}}
 * @endtable
 */
#define S_ISDIR(m) (((m) & S_IFMT) == S_IFDIR)

/**
 * @macroname S_ISFIFO
 *
 * @description
 * Whether a file is a pipe or FIFO.
 *
 * @params_macro
 * @row{m, @d{The mode of the file (st_mode).}}
 * @endtable
 */
#define S_ISFIFO(m) (((m) & S_IFMT) == S_IFIFO)

/**
 * @macroname S_ISREG
 *
 * @description
 * Whether a file is a regular file.
 *
 * @params_macro
 * @row{m, @d{The mode of the file (st_mode).}}
 * @endtable
 */
#define S_ISREG(m) (((m) & S_IFMT) == S_IFREG)

/**
 * @macroname S_ISLNK
 *
 * @description
 * Whether a file is a symbolic link.
 *
 * @params_macro
 * @row{m, @d{The mode of the file (st_mode).}}
 * @endtable
 */
#define S_ISLNK(m) (((m) & S_IFMT) == S_IFLNK)

/**
 * @macroname S_ISSOCK
 *
 * @description
 * Whether a file is a socket.
 *
 * @params_macro
 * @row{m, @d{The mode of the file (st_mode).}}
 * @endtable
 */
#define S_ISSOCK(m) (((m) & S_IFMT) == S_IFSOCK)

/**
 * @macroname S_TYPEISMQ
 *
 * @description
 * Whether an object is a message queue: stat() knows none.
 *
 * @params_macro
 * @row{buf, @d{What stat() has told about it, not used.}}
 * @endtable
 */
#define S_TYPEISMQ(buf) (0)

/**
 * @macroname S_TYPEISSEM
 *
 * @description
 * Whether an object is a semaphore: stat() knows none.
 *
 * @params_macro
 * @row{buf, @d{What stat() has told about it, not used.}}
 * @endtable
 */
#define S_TYPEISSEM(buf) (0)

/**
 * @macroname S_TYPEISSHM
 *
 * @description
 * Whether an object is a shared memory object.
 *
 * @params_macro
 * @row{buf, @d{What stat() has told about it.}}
 * @endtable
 */
#define S_TYPEISSHM(buf) (((buf)->st_mode & S_IFMT) == __S_IFSHM)

/** @} */

/**
 * @name Times in seconds
 * The names that the times had in earlier editions of the standard.
 * @{
 */

/**
 * @macroname st_atime
 *
 * @description
 * The seconds of st_atim.
 */
#define st_atime st_atim.tv_sec

/**
 * @macroname st_ctime
 *
 * @description
 * The seconds of st_ctim.
 */
#define st_ctime st_ctim.tv_sec

/**
 * @macroname st_mtime
 *
 * @description
 * The seconds of st_mtim.
 */
#define st_mtime st_mtim.tv_sec

/** @} */

/**
 * @typename struct stat
 *
 * @description
 * What stat() and fstat() tell about a file.
 */
struct stat {
    dev_t st_dev; /**< The device: each volume is one. */
    ino_t st_ino; /**< The number of the file on the device. */
    mode_t st_mode; /**< Its type and its permissions. */
    nlink_t st_nlink; /**< The number of its names. */
    uid_t st_uid; /**< Its user: 0. */
    gid_t st_gid; /**< Its group: 0. */
    off_t st_size; /**< Its size, in bytes. */
    struct timespec st_atim; /**< When it was read last, 0 if not known. */
    struct timespec st_mtim; /**< When it was changed last, 0 if not known. */
    /** When its status was changed last, 0 if not known. */
    struct timespec st_ctim;
};

/** @prototypes */
int fstat(int fildes, struct stat *buf);
int mkdir(const char *path, mode_t mode);
int stat(const char *path, struct stat *buf);
mode_t umask(mode_t cmask);
/** @endprototypes */

#endif /* _LIBJET_SYS_STAT_H */
