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
 * Modified by Kirill Brazhnikov, 2026-12-24: the include guard is a name
 * reserved for the implementation, _LIBJET_LIMITS_H, so that an application may
 * use every other name. TZNAME_MAX is defined, and so are the least values that
 * the standard allows for the limits of the profile: _POSIX_CLOCKRES_MIN,
 * _POSIX_SSIZE_MAX and _POSIX_TZNAME_MAX. SSIZE_MAX is LLONG_MAX, since ssize_t
 * is a signed long long. The values of the limits come from the macros of clang
 * now; a char is signed on both architectures (-fsigned-char).
 *
 * Modified by Kirill Brazhnikov, 2026-12-26: moved from
 * libpok/include/limits.h; the comments name the files by their new places; a
 * comment names the new place of the documents of the library.
 *
 * Modified by Kirill Brazhnikov, 2026-12-27: a message names the file that
 * has the options of the compiler now. The comments use the present names of
 * the libraries.
 *
 * Modified by Kirill Brazhnikov, 2026-12-30: PTHREAD_STACK_MIN and
 * _POSIX_THREAD_THREADS_MAX.
 *
 * Modified by Kirill Brazhnikov, 2026-12-31: SEM_VALUE_MAX,
 * _POSIX_SEM_NSEMS_MAX and _POSIX_SEM_VALUE_MAX; the limits of the signals.
 * DELAYTIMER_MAX, _POSIX_DELAYTIMER_MAX and _POSIX_TIMER_MAX.
 *
 * Modified by Kirill Brazhnikov, 2027-01-01: OPEN_MAX, PAGESIZE,
 * _POSIX_OPEN_MAX and _POSIX_PATH_MAX. HOST_NAME_MAX and _POSIX_HOST_NAME_MAX.
 * The limits of the values that each thread has for itself. MQ_PRIO_MAX,
 * _POSIX_MQ_OPEN_MAX and _POSIX_MQ_PRIO_MAX.
 *
 * Modified by Kirill Brazhnikov, 2027-01-02: NAME_MAX, PATH_MAX,
 * _POSIX_LINK_MAX and _POSIX_NAME_MAX. STREAM_MAX and _POSIX_STREAM_MAX.
 */

/*
 * The <limits.h> header of libc: the limits of the integer types and the limits
 * of the interfaces of the library (jetos/libs/libc/docs, chapter "Limits").
 * The code is built without the headers of the compiler and of the system
 * (-nostdinc).
 *
 * MISRA C:2025 Rule 5.10 and Rule 20.15 deviation (this header): this is the
 * <limits.h> header of JetOS's own C library, so it defines the standard
 * names; their values come from the macros that the compiler predefines for the
 * target (__CHAR_BIT__, __INT_MAX__, __CHAR_UNSIGNED__, ...). Its include guard
 * is a name reserved for the implementation, so that an application may use
 * every other name.
 */
#ifndef _LIBJET_LIMITS_H
#define _LIBJET_LIMITS_H

/**
 * @name Limits of the integer types
 * The widths and the smallest and largest values of the integer types, the
 * same on x86_64 and arm64; a char is signed.
 * @{
 */

/**
 * @macroname CHAR_BIT
 *
 * @description
 * The number of bits of a char, the smallest object: 8.
 */
#define CHAR_BIT __CHAR_BIT__

/**
 * @macroname SCHAR_MIN
 *
 * @description
 * The smallest value of a signed char: -128.
 */
#define SCHAR_MIN (-SCHAR_MAX - 1)

/**
 * @macroname SCHAR_MAX
 *
 * @description
 * The largest value of a signed char: 127.
 */
#define SCHAR_MAX __SCHAR_MAX__

/**
 * @macroname UCHAR_MAX
 *
 * @description
 * The largest value of an unsigned char: 255.
 */
#define UCHAR_MAX ((SCHAR_MAX * 2) + 1)

#ifdef __CHAR_UNSIGNED__
#error "A char is signed in JetOS (-fsigned-char in the top-level Makefile)"
#endif

/**
 * @macroname CHAR_MIN
 *
 * @description
 * The smallest value of a char, which is signed: -128.
 */
#define CHAR_MIN SCHAR_MIN

/**
 * @macroname CHAR_MAX
 *
 * @description
 * The largest value of a char, which is signed: 127.
 */
#define CHAR_MAX SCHAR_MAX

/**
 * @macroname MB_LEN_MAX
 *
 * @description
 * The largest number of bytes of a character in any locale of the library:
 * 1 (the C locale has only single-byte characters).
 */
#define MB_LEN_MAX 1

/**
 * @macroname SHRT_MIN
 *
 * @description
 * The smallest value of a short: -32768.
 */
#define SHRT_MIN (-SHRT_MAX - 1)

/**
 * @macroname SHRT_MAX
 *
 * @description
 * The largest value of a short: 32767.
 */
#define SHRT_MAX __SHRT_MAX__

/**
 * @macroname USHRT_MAX
 *
 * @description
 * The largest value of an unsigned short: 65535.
 */
#define USHRT_MAX ((SHRT_MAX * 2) + 1)

/**
 * @macroname INT_MIN
 *
 * @description
 * The smallest value of an int: -2147483648.
 */
#define INT_MIN (-INT_MAX - 1)

/**
 * @macroname INT_MAX
 *
 * @description
 * The largest value of an int: 2147483647.
 */
#define INT_MAX __INT_MAX__

/**
 * @macroname UINT_MAX
 *
 * @description
 * The largest value of an unsigned int: 4294967295.
 */
#define UINT_MAX ((INT_MAX * 2U) + 1U)

/**
 * @macroname LONG_MIN
 *
 * @description
 * The smallest value of a long, 64 bits wide: -9223372036854775808.
 */
#define LONG_MIN (-LONG_MAX - 1L)

/**
 * @macroname LONG_MAX
 *
 * @description
 * The largest value of a long: 9223372036854775807.
 */
#define LONG_MAX __LONG_MAX__

/**
 * @macroname ULONG_MAX
 *
 * @description
 * The largest value of an unsigned long: 18446744073709551615.
 */
#define ULONG_MAX ((LONG_MAX * 2UL) + 1UL)

/**
 * @macroname LLONG_MIN
 *
 * @description
 * The smallest value of a long long: -9223372036854775808.
 */
#define LLONG_MIN (-LLONG_MAX - 1LL)

/**
 * @macroname LLONG_MAX
 *
 * @description
 * The largest value of a long long: 9223372036854775807.
 */
#define LLONG_MAX __LONG_LONG_MAX__

/**
 * @macroname ULLONG_MAX
 *
 * @description
 * The largest value of an unsigned long long: 18446744073709551615.
 */
#define ULLONG_MAX ((LLONG_MAX * 2ULL) + 1ULL)

/** @} */

/**
 * @name Limits of the interfaces
 * The limits of the interfaces of the library that the profile defines.
 * @{
 */

/**
 * @macroname DELAYTIMER_MAX
 *
 * @description
 * The most overruns that timer_getoverrun() counts: 2,147,483,647.
 */
#define DELAYTIMER_MAX INT_MAX

/**
 * @macroname HOST_NAME_MAX
 *
 * @description
 * The length of the longest name of a host, without the 0 at its end: 255.
 */
#define HOST_NAME_MAX _POSIX_HOST_NAME_MAX

/**
 * @macroname MQ_PRIO_MAX
 *
 * @description
 * The priorities of the messages of a message queue are less than this number:
 * 32, the least value that the standard allows.
 */
#define MQ_PRIO_MAX _POSIX_MQ_PRIO_MAX

/**
 * @macroname NAME_MAX
 *
 * @description
 * The most bytes of the name of a file, without the 0 at its end: 63.
 */
#define NAME_MAX 63

/**
 * @macroname NL_ARGMAX
 *
 * @description
 * The largest number of a numbered argument (%%n$) of the functions of
 * formatted input and output.
 */
#define NL_ARGMAX 32

/**
 * @macroname NSIG_MAX
 *
 * @description
 * The numbers of all signals are less than this one, 64: a @p{sigset_t} has as
 * many bits.
 */
#define NSIG_MAX 64

/**
 * @macroname OPEN_MAX
 *
 * @description
 * How many descriptors a partition can have: 32, with 0, 1 and 2, which are
 * those of the standard streams.
 */
#define OPEN_MAX 32

/**
 * @macroname PAGESIZE
 *
 * @description
 * The size of a page of the memory, in bytes: the offset of mmap() is a
 * multiple of it.
 */
#define PAGESIZE 4096

/**
 * @macroname PATH_MAX
 *
 * @description
 * The most bytes of a path, with the 0 at its end: 1024.
 */
#define PATH_MAX 1024

/**
 * @macroname PTHREAD_DESTRUCTOR_ITERATIONS
 *
 * @description
 * How often a thread that ends calls the destructors of its values, as long as
 * they set new ones: 4, the least value that the standard allows.
 */
#define PTHREAD_DESTRUCTOR_ITERATIONS _POSIX_THREAD_DESTRUCTOR_ITERATIONS

/**
 * @macroname PTHREAD_STACK_MIN
 *
 * @description
 * The least size of the stack of a thread, in bytes. A thread that calls
 * printf() needs nearly as much (make stack-report).
 */
#define PTHREAD_STACK_MIN 4096

/**
 * @macroname RTSIG_MAX
 *
 * @description
 * The number of realtime signals: 32, from @p{SIGRTMIN} to @p{SIGRTMAX}.
 */
#define RTSIG_MAX 32

/**
 * @macroname SEM_VALUE_MAX
 *
 * @description
 * The largest value of a semaphore: sem_getvalue() gives it as an @p{int}.
 */
#define SEM_VALUE_MAX INT_MAX

/**
 * @macroname SIGQUEUE_MAX
 *
 * @description
 * How many signals of sigqueue() can wait in a partition until a thread takes
 * them: 32, the least value that the standard allows.
 */
#define SIGQUEUE_MAX _POSIX_SIGQUEUE_MAX

/**
 * @macroname SSIZE_MAX
 *
 * @description
 * The largest value of an @p{ssize_t}, a @p{signed long long}.
 */
#define SSIZE_MAX LLONG_MAX

/**
 * @macroname STREAM_MAX
 *
 * @description
 * How many streams a partition can have open at the same time: 16, with stdin,
 * stdout and stderr (@p{FOPEN_MAX} of @p{<stdio.h>}).
 */
#define STREAM_MAX 16

/**
 * @macroname TZNAME_MAX
 *
 * @description
 * The largest number of bytes of the name of a time zone: 6, the least
 * value that the standard allows (the library knows only "UTC").
 */
#define TZNAME_MAX _POSIX_TZNAME_MAX

/** @} */

/**
 * @name Minimum values
 * The least values that the standard allows for the limits of the
 * interfaces of the profile, the same on every implementation.
 * @{
 */

/**
 * @macroname _POSIX_CLOCKRES_MIN
 *
 * @description
 * The largest resolution that the standard allows for @p{CLOCK_REALTIME}
 * and @p{CLOCK_MONOTONIC}: 20,000,000 nanoseconds (clock_getres() gives
 * 1).
 */
#define _POSIX_CLOCKRES_MIN 20000000

/**
 * @macroname _POSIX_DELAYTIMER_MAX
 *
 * @description
 * The least value that the standard allows for @p{DELAYTIMER_MAX}: 32.
 */
#define _POSIX_DELAYTIMER_MAX 32

/**
 * @macroname _POSIX_HOST_NAME_MAX
 *
 * @description
 * The least value that the standard allows for @p{HOST_NAME_MAX}: 255.
 */
#define _POSIX_HOST_NAME_MAX 255

/**
 * @macroname _POSIX_LINK_MAX
 *
 * @description
 * How many names of a file an application of the standard can rely on: 8. Here,
 * a file can have as many as its volume has room for, so LINK_MAX, the number
 * of the implementation, is not defined.
 */
#define _POSIX_LINK_MAX 8

/**
 * @macroname _POSIX_MQ_OPEN_MAX
 *
 * @description
 * How many descriptors of message queues an application of the standard can
 * rely on: 8. Here, they are some of the @p{OPEN_MAX} descriptors of a
 * partition, as those of its sockets and shared memory objects, so MQ_OPEN_MAX,
 * the number of the implementation, is not defined.
 */
#define _POSIX_MQ_OPEN_MAX 8

/**
 * @macroname _POSIX_MQ_PRIO_MAX
 *
 * @description
 * The least value that the standard allows for @p{MQ_PRIO_MAX}: 32.
 */
#define _POSIX_MQ_PRIO_MAX 32

/**
 * @macroname _POSIX_NAME_MAX
 *
 * @description
 * The least value that the standard allows for @p{NAME_MAX}: 14.
 */
#define _POSIX_NAME_MAX 14

/**
 * @macroname _POSIX_OPEN_MAX
 *
 * @description
 * The least value that the standard allows for @p{OPEN_MAX}: 20.
 */
#define _POSIX_OPEN_MAX 20

/**
 * @macroname _POSIX_PATH_MAX
 *
 * @description
 * The least value that the standard allows for @p{PATH_MAX}, and for the length
 * of the name of a shared memory object with the 0 at its end: 256.
 */
#define _POSIX_PATH_MAX 256

/**
 * @macroname _POSIX_RTSIG_MAX
 *
 * @description
 * The least value that the standard allows for @p{RTSIG_MAX}: 8.
 */
#define _POSIX_RTSIG_MAX 8

/**
 * @macroname _POSIX_SEM_NSEMS_MAX
 *
 * @description
 * How many semaphores an application of the standard can rely on: 256. A POSIX
 * partition can have as many as its memory holds, so SEM_NSEMS_MAX, the number
 * of the implementation, is not defined.
 */
#define _POSIX_SEM_NSEMS_MAX 256

/**
 * @macroname _POSIX_SEM_VALUE_MAX
 *
 * @description
 * The least value that the standard allows for @p{SEM_VALUE_MAX}: 32,767.
 */
#define _POSIX_SEM_VALUE_MAX 32767

/**
 * @macroname _POSIX_SIGQUEUE_MAX
 *
 * @description
 * The least value that the standard allows for @p{SIGQUEUE_MAX}: 32.
 */
#define _POSIX_SIGQUEUE_MAX 32

/**
 * @macroname _POSIX_SSIZE_MAX
 *
 * @description
 * The least value that the standard allows for @p{SSIZE_MAX}: 32,767.
 */
#define _POSIX_SSIZE_MAX 32767

/**
 * @macroname _POSIX_STREAM_MAX
 *
 * @description
 * The least value that the standard allows for @p{STREAM_MAX}: 8.
 */
#define _POSIX_STREAM_MAX 8

/**
 * @macroname _POSIX_THREAD_DESTRUCTOR_ITERATIONS
 *
 * @description
 * The least value that the standard allows for
 * @p{PTHREAD_DESTRUCTOR_ITERATIONS}: 4.
 */
#define _POSIX_THREAD_DESTRUCTOR_ITERATIONS 4

/**
 * @macroname _POSIX_THREAD_KEYS_MAX
 *
 * @description
 * How many keys an application of the standard can rely on: 128. A POSIX
 * partition can create as many as its configuration says (Keys in config.xml),
 * so PTHREAD_KEYS_MAX, the number of the implementation, is not defined.
 */
#define _POSIX_THREAD_KEYS_MAX 128

/**
 * @macroname _POSIX_THREAD_THREADS_MAX
 *
 * @description
 * How many threads an application of the standard can rely on: 64. A POSIX
 * partition can create as many as its configuration says (Threads in
 * config.xml), so PTHREAD_THREADS_MAX, the number of the implementation, is
 * not defined.
 */
#define _POSIX_THREAD_THREADS_MAX 64

/**
 * @macroname _POSIX_TIMER_MAX
 *
 * @description
 * How many timers an application of the standard can rely on: 32. A POSIX
 * partition can create as many as its configuration says (Timers in
 * config.xml), so TIMER_MAX, the number of the implementation, is not defined.
 */
#define _POSIX_TIMER_MAX 32

/**
 * @macroname _POSIX_TZNAME_MAX
 *
 * @description
 * The least value that the standard allows for @p{TZNAME_MAX}: 6 bytes.
 */
#define _POSIX_TZNAME_MAX 6

/** @} */

#endif /* _LIBJET_LIMITS_H */
