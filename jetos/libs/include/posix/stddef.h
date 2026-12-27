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
 * Modified by Kirill Brazhnikov, 2026-12-27: the comments use the present names
 * of the libraries.
 */

/*
 * The <stddef.h> of C17 (XBD <stddef.h>) for the kernel, the hypervisor, the
 * libraries and the partitions: common types and macros.
 *
 * A header that may define only size_t or NULL (<string.h>, <time.h>, ...)
 * defines __need_size_t or __need_NULL, or both, before it includes this one,
 * which then defines only those. The header can be included again for the rest.
 */

/*
 * MISRA C:2025 Rule 5.10 and Rule 20.15 deviation (this header): this is the
 * <stddef.h> header of the standard library (the kernel, the hypervisor, the
 * libraries and the partitions are built freestanding, without the system one
 * and without the compiler's own), so it defines the standard names, and takes
 * __need_size_t and __need_NULL, names reserved for the implementation, and its
 * include guard is a name reserved for the implementation, so that an
 * application may use every other name.
 *
 * MISRA C:2025 Dir 1.2 deviation (this header): offsetof() is the compiler's
 * built-in one, since C has no other way to write it as a constant expression,
 * and the types are those that the compiler gives to the results of its
 * operators (__SIZE_TYPE__, ...).
 */
#if !defined(__need_size_t) && !defined(__need_NULL)
/* The whole header: the parts below too. */
#define __need_size_t
#define __need_NULL

#ifndef _JETOS_STDDEF_H
#define _JETOS_STDDEF_H

/**
 * @typename ptrdiff_t
 *
 * @description
 * The type of the difference of two pointers: a signed integer of 64 bits.
 */
typedef __PTRDIFF_TYPE__ ptrdiff_t;

/**
 * @typename wchar_t
 *
 * @description
 * The type of a wide character, a code of ISO 10646, and of the elements of a
 * wide string literal: an integer of 32 bits, signed on x86_64 and unsigned on
 * arm64.
 */
typedef __WCHAR_TYPE__ wchar_t;

/**
 * @typename max_align_t
 *
 * @description
 * A type with the greatest alignment that every object may have, 16 bytes: that
 * of a @p{long double}.
 */
typedef struct {
    long long __max_align_ll;	/**< The integer with the greatest alignment. */
    /** The floating-point number with the greatest alignment. */
    long double __max_align_ld;
} max_align_t;

/**
 * @macroname offsetof
 *
 * @description
 * The offset of a member from the start of its structure, in bytes: a constant
 * expression of type @p{size_t}.
 *
 * @params_macro
 * @row{type, @d{The type of the structure.}}
 * @row{member, @d{The member, which is not a bit-field.}}
 * @endtable
 */
#define offsetof(type, member) __builtin_offsetof(type, member)

#endif /* _JETOS_STDDEF_H */
#endif

#ifdef __need_size_t
#undef __need_size_t
#ifndef _JETOS_SIZE_T
#define _JETOS_SIZE_T
/**
 * @typename size_t
 *
 * @description
 * The type of the size of an object, the result of @p{sizeof}: an unsigned
 * integer of 64 bits.
 */
typedef __SIZE_TYPE__ size_t;
#endif /* _JETOS_SIZE_T */
#endif

#ifdef __need_NULL
#undef __need_NULL
#ifndef NULL
/**
 * @macroname NULL
 *
 * @description
 * The null pointer, which points to no object: 0 converted to a pointer to
 * @p{void}.
 */
#define NULL ((void *) 0)
#endif
#endif
