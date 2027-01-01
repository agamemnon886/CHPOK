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
 * Modified by Kirill Brazhnikov, 2026-12-24: size_t is taken from <stddef.h> of
 * posix/include. clock_t is a long long, as time_t, and ssize_t a signed long
 * long (they were long).
 *
 * Modified by Kirill Brazhnikov, 2026-12-26: a comment names the new place of
 * the documents of the library.
 *
 * Modified by Kirill Brazhnikov, 2026-12-27: the comments use the present names
 * of the libraries.
 *
 * Modified by Kirill Brazhnikov, 2026-12-30: the types of threads: pthread_t,
 * pthread_attr_t and pthread_once_t.
 *
 * Modified by Kirill Brazhnikov, 2026-12-31: pid_t, uid_t, mode_t, and the
 * types of mutexes: pthread_mutex_t and pthread_mutexattr_t. timer_t.
 *
 * Modified by Kirill Brazhnikov, 2027-01-01: the types of files: dev_t, gid_t,
 * ino_t, nlink_t and off_t. pthread_cond_t, pthread_condattr_t and
 * pthread_key_t. suseconds_t.
 */

/*
 * The <sys/types.h> of POSIX.1-2024 (XBD <sys/types.h>) for the kernel, the
 * libraries and the partitions: the one definition of the types of the profile
 * that more than one header defines. The kernel, built with __JETOS_KERNEL__
 * defined, takes only time_t and clockid_t from it, through <uapi/time.h>, the
 * types of its clock services; libc takes all of them (jetos/libs/libc/docs,
 * chapter "Profile").
 */

/*
 * MISRA C:2025 Rule 5.10 and Rule 20.15 deviation (this header): this is the
 * <sys/types.h> header of the standard library (the kernel, the libraries and
 * the partitions are built freestanding, without the system one), so it
 * defines the standard names, and its include guard is a name reserved for
 * the implementation, so that an application may use every other name.
 *
 * MISRA C:2025 Rule 20.15 deviation: __need_size_t is the name that
 * <stddef.h> takes to define only size_t, so that this header doesn't
 * define the other names of <stddef.h>, which the standard doesn't allow it
 * to.
 */
#ifndef _JETOS_SYS_TYPES_H
#define _JETOS_SYS_TYPES_H

#if !defined(__JETOS_KERNEL__)
#define __need_size_t
#include <stddef.h>
#endif

/**
 * @typename time_t
 *
 * @description
 * A calendar time, in seconds since the Epoch (POSIX): a 64-bit signed
 * integer, a @p{long long}, which has at least 64 bits on every
 * architecture.
 */
typedef long long time_t;

/**
 * @typename clockid_t
 *
 * @description
 * The ID of a clock (POSIX): @p{CLOCK_REALTIME} or @p{CLOCK_MONOTONIC}.
 */
typedef int clockid_t;

#if !defined(__JETOS_KERNEL__)
/**
 * @typename clock_t
 *
 * @description
 * A processor time, in units of clock() (@p{CLOCKS_PER_SEC} a second): a
 * 64-bit signed integer, a @p{long long}, as time_t.
 */
typedef long long clock_t;

/**
 * @typename ssize_t
 *
 * @description
 * A number of bytes, or -1 for an error (POSIX): a 64-bit signed integer, a
 * @p{signed long long} (the standard defines its sign), whose largest value is
 * @p{SSIZE_MAX}. The conversion of printf() for it is @p{%%lld}: @p{%%zd} is
 * for the signed type of the size of @p{size_t}, @p{ptrdiff_t}.
 */
typedef signed long long ssize_t;

/**
 * @typename suseconds_t
 *
 * @description
 * A time in microseconds, or -1 (POSIX): a 64-bit signed integer, a
 * @p{signed long} (the standard defines its sign).
 */
typedef signed long suseconds_t;

/**
 * @typename pid_t
 *
 * @description
 * The ID of a POSIX process.
 */
typedef int pid_t;

/**
 * @typename uid_t
 *
 * @description
 * The ID of a user.
 */
typedef unsigned int uid_t;

/**
 * @typename mode_t
 *
 * @description
 * The permissions of a POSIX object.
 */
typedef unsigned int mode_t;

/**
 * @typename gid_t
 *
 * @description
 * The ID of a group of users.
 */
typedef unsigned int gid_t;

/**
 * @typename dev_t
 *
 * @description
 * The ID of a device that contains files.
 */
typedef unsigned int dev_t;

/**
 * @typename ino_t
 *
 * @description
 * The number of a file on its device.
 */
typedef unsigned long long ino_t;

/**
 * @typename nlink_t
 *
 * @description
 * A number of names of a file.
 */
typedef unsigned int nlink_t;

/**
 * @typename off_t
 *
 * @description
 * A size of a file, or a place in it, in bytes.
 */
typedef long long off_t;

/**
 * @typename timer_t
 *
 * @description
 * The ID of a POSIX timer.
 */
typedef int timer_t;

/**
 * @typename pthread_t
 *
 * @description
 * The ID of a POSIX thread.
 */
typedef struct {
    /** The number that the kernel gives to the process of the thread in the
     * partition. 0: the ID of no thread (@p{PTHREAD_NULL}). */
    unsigned int __id;
} pthread_t;

/**
 * @typename pthread_once_t
 *
 * @description
 * What pthread_once() needs to call a function only once (POSIX): first
 * @p{PTHREAD_ONCE_INIT}, then the state of the call.
 */
typedef int pthread_once_t;

/**
 * @typename pthread_attr_t
 *
 * @description
 * The attributes of a thread to be created (POSIX). The functions of
 * @p{<pthread.h>} read and write them. The names of the members are reserved
 * for the library.
 */
typedef struct {
    unsigned int __state; /**< Whether pthread_attr_init() has filled it. */
    int __inheritsched; /**< Where the priority and the policy come from. */
    int __policy; /**< The scheduling policy. */
    int __priority; /**< The priority. */
    int __scope; /**< With which threads the thread competes. */
    void *__stackaddr; /**< The lowest address of the stack, or NULL. */
    size_t __stacksize; /**< The size of the stack, in bytes. */
} pthread_attr_t;

/**
 * @typename pthread_mutexattr_t
 *
 * @description
 * The attributes of a POSIX mutex.
 */
typedef struct {
    /** Whether pthread_mutexattr_init() has filled it. */
    unsigned int __state;
    int __protocol; /**< Whether a mutex has a priority ceiling. */
    int __prioceiling; /**< The priority ceiling. */
} pthread_mutexattr_t;

/**
 * @typename pthread_mutex_t
 *
 * @description
 * A POSIX mutex.
 */
typedef struct __libc_mutex {
    unsigned int __state; /**< Whether it is initialized. */
    unsigned int __owner; /**< The ID of the thread that owns it, or 0. */
    unsigned int __waiting; /**< How many threads wait for it. */
    int __protocol; /**< Whether it has a priority ceiling. */
    int __prioceiling; /**< The priority ceiling. */
    /** The next one of the mutexes with a ceiling that its owner has. */
    struct __libc_mutex *__next;
} pthread_mutex_t;

/**
 * @typename pthread_condattr_t
 *
 * @description
 * The attributes of a POSIX condition variable.
 */
typedef struct {
    unsigned int __state; /**< Whether pthread_condattr_init() has filled it. */
    clockid_t __clock; /**< The clock of the time limits. */
} pthread_condattr_t;

/**
 * @typename pthread_cond_t
 *
 * @description
 * A POSIX condition variable.
 */
typedef struct {
    unsigned int __state; /**< Whether it is initialized. */
    unsigned int __waiting; /**< How many threads wait at it. */
    clockid_t __clock; /**< The clock of the time limits. */
} pthread_cond_t;

/**
 * @typename pthread_key_t
 *
 * @description
 * A key, for which each thread has a value of its own (POSIX). 0 is no key.
 */
typedef unsigned int pthread_key_t;
#endif

#endif /* _JETOS_SYS_TYPES_H */
