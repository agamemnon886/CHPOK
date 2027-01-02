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
 * Modified by Kirill Brazhnikov, 2026-12-26: a comment names the new place of
 * the documents of the library.
 *
 * Modified by Kirill Brazhnikov, 2026-12-27: the comments use the present names
 * of the libraries.
 *
 * Modified by Kirill Brazhnikov, 2026-12-31: _POSIX_REALTIME_SIGNALS,
 * _POSIX_SEMAPHORES, _POSIX_THREAD_PRIO_PROTECT,
 * _POSIX_THREAD_PRIORITY_SCHEDULING, getpid() and pause(). alarm().
 * _POSIX_TIMERS.
 *
 * Modified by Kirill Brazhnikov, 2027-01-01: ftruncate(), and the descriptors
 * of the standard streams. gethostname(). _POSIX_CLOCK_SELECTION,
 * _POSIX_THREAD_ATTR_STACKADDR and _POSIX_THREAD_ATTR_STACKSIZE.
 * _POSIX_MESSAGE_PASSING.
 *
 * Modified by Kirill Brazhnikov, 2027-01-02: the functions for files, with
 * their constants. _POSIX_FSYNC and _POSIX_NO_TRUNC.
 */

/*
 * The <unistd.h> header of libc: the macros that tell which
 * version of POSIX.1 the library follows and that it provides a subprofile
 * of it, the types of the header, getpid() (jetos/libs/libc/docs, chapter
 * "Profile"), pause() (chapter "Signals") and the functions for files (chapter
 * "Files"). The other functions of the standard's <unistd.h> need services of
 * an operating system (processes, users, ...) that the profile doesn't provide.
 *
 * MISRA C:2025 Rule 5.10 and Rule 20.15 deviation (this header): this is
 * the <unistd.h> header of JetOS's own C library (partitions are built
 * freestanding, without the system one), so it defines the standard names,
 * and its include guard is a name reserved for the implementation, so that
 * an application may use every other name.
 */
#ifndef _LIBJET_UNISTD_H
#define _LIBJET_UNISTD_H

#include <posix_seek.h>
#include <stddef.h>
#include <stdint.h>
#include <sys/types.h>

/**
 * @macroname _POSIX_VERSION
 *
 * @description
 * The version of POSIX.1 that the library follows: 202405L, POSIX.1-2024.
 */
#define _POSIX_VERSION 202405L

/**
 * @macroname _POSIX_SUBPROFILE
 *
 * @description
 * Defined, as 1: the library provides only a subprofile of POSIX.1-2024,
 * the interfaces that need no service of the operating system beyond the
 * syscalls of JetOS.
 */
#define _POSIX_SUBPROFILE 1

/**
 * @macroname _POSIX_CLOCK_SELECTION
 *
 * @description
 * The functions that wait for a time of a clock that the application selects
 * are provided: 202405L.
 */
#define _POSIX_CLOCK_SELECTION 202405L

/**
 * @macroname _POSIX_FSYNC
 *
 * @description
 * The option for fsync() is provided: 202405L.
 */
#define _POSIX_FSYNC 202405L

/**
 * @macroname _POSIX_MESSAGE_PASSING
 *
 * @description
 * Message queues are provided: 202405L.
 */
#define _POSIX_MESSAGE_PASSING 202405L

/**
 * @macroname _POSIX_MONOTONIC_CLOCK
 *
 * @description
 * The monotonic clock (@p{CLOCK_MONOTONIC}) is provided: 202405L.
 */
#define _POSIX_MONOTONIC_CLOCK 202405L

/**
 * @macroname _POSIX_NO_TRUNC
 *
 * @description
 * A name of a file with more than @p{NAME_MAX} bytes is an error, it isn't made
 * shorter: 1.
 */
#define _POSIX_NO_TRUNC 1

/**
 * @macroname _POSIX_REALTIME_SIGNALS
 *
 * @description
 * The realtime signals are provided: 202405L.
 */
#define _POSIX_REALTIME_SIGNALS 202405L

/**
 * @macroname _POSIX_SEMAPHORES
 *
 * @description
 * Semaphores are provided: 202405L.
 */
#define _POSIX_SEMAPHORES 202405L

/**
 * @macroname _POSIX_THREAD_ATTR_STACKADDR
 *
 * @description
 * The option for the address of the stack of a thread is provided: 202405L.
 */
#define _POSIX_THREAD_ATTR_STACKADDR 202405L

/**
 * @macroname _POSIX_THREAD_ATTR_STACKSIZE
 *
 * @description
 * The option for the size of the stack of a thread is provided: 202405L.
 */
#define _POSIX_THREAD_ATTR_STACKSIZE 202405L

/**
 * @macroname _POSIX_THREAD_PRIO_PROTECT
 *
 * @description
 * The option for mutexes with a priority ceiling is provided: 202405L.
 */
#define _POSIX_THREAD_PRIO_PROTECT 202405L

/**
 * @macroname _POSIX_THREAD_PRIORITY_SCHEDULING
 *
 * @description
 * The option for the scheduling of threads is provided: 202405L.
 */
#define _POSIX_THREAD_PRIORITY_SCHEDULING 202405L

/**
 * @macroname _POSIX_TIMERS
 *
 * @description
 * The clocks and the timers are provided: 202405L.
 */
#define _POSIX_TIMERS 202405L

/**
 * @name Descriptors of the standard streams
 * They are open from the start. All of them are the console.
 * @{
 */

/**
 * @macroname STDIN_FILENO
 *
 * @description
 * The descriptor of the standard input.
 */
#define STDIN_FILENO 0

/**
 * @macroname STDOUT_FILENO
 *
 * @description
 * The descriptor of the standard output.
 */
#define STDOUT_FILENO 1

/**
 * @macroname STDERR_FILENO
 *
 * @description
 * The descriptor of the standard error output.
 */
#define STDERR_FILENO 2

/** @} */

/**
 * @name What access() looks for
 * The bits of its second argument.
 * @{
 */

/**
 * @macroname F_OK
 *
 * @description
 * Whether the file exists.
 */
#define F_OK 0

/**
 * @macroname X_OK
 *
 * @description
 * Whether the partition may execute the file, or search in the directory.
 */
#define X_OK 1

/**
 * @macroname W_OK
 *
 * @description
 * Whether the partition may write to the file.
 */
#define W_OK 2

/**
 * @macroname R_OK
 *
 * @description
 * Whether the partition may read the file.
 */
#define R_OK 4

/** @} */

/**
 * @name Holes in a file
 * What lseek() looks for. A file on a volume has only one hole, which begins at
 * its end.
 * @{
 */

/**
 * @macroname SEEK_DATA
 *
 * @description
 * The next byte that is not in a hole.
 */
#define SEEK_DATA 3

/**
 * @macroname SEEK_HOLE
 *
 * @description
 * The next hole.
 */
#define SEEK_HOLE 4

/** @} */

/** @prototypes */
int access(const char *path, int amode);
unsigned int alarm(unsigned int seconds);
int chdir(const char *path);
int close(int fildes);
int fsync(int fildes);
int ftruncate(int fildes, off_t length);
char *getcwd(char *buf, size_t size);
int gethostname(char *name, size_t namelen);
pid_t getpid(void);
int link(const char *path1, const char *path2);
off_t lseek(int fildes, off_t offset, int whence);
int pause(void);
ssize_t read(int fildes, void *buf, size_t nbyte);
int rmdir(const char *path);
int unlink(const char *path);
ssize_t write(int fildes, const void *buf, size_t nbyte);
/** @endprototypes */

#endif /* _LIBJET_UNISTD_H */
