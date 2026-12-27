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
 * Modified by Kirill Brazhnikov, 2026-12-24: size_t is taken from <stddef.h> of
 * posix/include. clock_t is a long long, as time_t, and ssize_t a signed long
 * long (they were long).
 *
 * Modified by Kirill Brazhnikov, 2026-12-26: a comment names the new place of
 * the documents of the library.
 *
 * Modified by Kirill Brazhnikov, 2026-12-27: the comments use the present names
 * of the libraries.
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
#endif

#endif /* _JETOS_SYS_TYPES_H */
