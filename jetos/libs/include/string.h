/*
 * Institute for System Programming of the Russian Academy of Sciences
 * Copyright (C) 2016 ISPRAS
 * Copyright (C) 2026 Kirill Brazhnikov <agamemnon886@gmail.com>
 *
 * This program is free software; you can redistribute it and/or
 * modify it under the terms of the GNU General Public License
 * as published by the Free Software Foundation, Version 3.
 *
 * This program is distributed in the hope # that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.
 *
 * See the GNU General Public License version 3 for more details.
 *
 * Modified by Kirill Brazhnikov, 2026-11-02: MISRA C:2025: the header
 * guard isn't a reserved identifier; no restrict qualifiers; strtok() is
 * declared; deviations are documented where a guideline can't be
 * followed.
 *
 * Modified by Kirill Brazhnikov, 2026-11-13: the function declarations are
 * hidden from Doxygen (\cond): only the definitions of the functions are
 * documented.
 *
 * Modified by Kirill Brazhnikov, 2026-12-05: the function declarations are
 * hidden from Doxygen by the prototypes commands of
 * misc/docs/Doxyfile.common (README.md, "Commands").
 *
 * Modified by Kirill Brazhnikov, 2026-12-06: strncasecmp() is declared in
 * <strings.h>, its standard header, no longer here; strerror() and
 * strerror_r() are declared.
 *
 * Modified by Kirill Brazhnikov, 2026-12-07: memmem(), stpcpy(), stpncpy(),
 * strcoll(), strlcat(), strlcpy(), strnlen(), strtok_r() and strxfrm() are
 * declared; the functions are in the order of the standard, with the names
 * of its parameters; only size_t and NULL are taken from <stddef.h>.
 *
 * Modified by Kirill Brazhnikov, 2026-12-10: strdup() and strndup() are
 * declared.
 *
 * Modified by Kirill Brazhnikov, 2026-12-24: the include guard is a name
 * reserved for the implementation, _LIBJET_STRING_H, so that an application may
 * use every other name.
 *
 * Modified by Kirill Brazhnikov, 2026-12-27: the comments use the present names
 * of the libraries. memcpy(), memmove() and memset() are written in assembly,
 * for each architecture, and include this header for the new macros
 * __LIBC_MEM_*; its C declarations are left out there.
 */

/*
 * MISRA C:2025 Rule 5.10 and Rule 20.15 deviation (this header): this is the
 * <string.h> header of JetOS's own C library (partitions are built
 * freestanding, without the system one), so it declares the standard names. Its
 * include guard and its macros __LIBC_MEM_* are names reserved for the
 * implementation, so that an application may use every other name.
 *
 * MISRA C:2025 Rule 20.15 deviation: __need_size_t and __need_NULL are the
 * names that <stddef.h> takes to define only size_t and NULL, so that
 * this header doesn't define the other names of <stddef.h>, which the
 * standard doesn't allow it to.
 */
#ifndef _LIBJET_STRING_H
#define _LIBJET_STRING_H

/**
 * @name Steps of the memory functions
 * How memcpy(), memmove() and memset() go through the memory (memcpy.S,
 * memmove.S and memset.S of each architecture): in pieces of several bytes
 * where they can, and in single bytes at the ends.
 * @{
 */

/**
 * @macroname __LIBC_MEM_WORD
 *
 * @description
 * The size of a 64-bit register, in bytes: 8. x86_64 copies and sets the memory
 * in pieces of this size. On arm64, two 32-bit registers have this size, too,
 * and memset() sets blocks that begin at multiples of it.
 */
#define __LIBC_MEM_WORD 8U

/**
 * @macroname __LIBC_MEM_WORD_SHIFT
 *
 * @description
 * The number of bits by which x86_64 shifts a number of bytes to the right to
 * get the number of whole pieces of @p{__LIBC_MEM_WORD} bytes in it: 3, because
 * 8 is 2 to the power of 3.
 */
#define __LIBC_MEM_WORD_SHIFT 3U

/**
 * @macroname __LIBC_MEM_BLOCK
 *
 * @description
 * What one pass of a loop of arm64 copies or sets, in bytes: 16, which are four
 * 32-bit registers or two 64-bit ones.
 */
#define __LIBC_MEM_BLOCK 16U

/**
 * @macroname __LIBC_MEM_ALIGN
 *
 * @description
 * The size of a 32-bit register, in bytes: 4. arm64 copies blocks only from and
 * to multiples of it, so an unaligned address costs time.
 */
#define __LIBC_MEM_ALIGN 4U

/**
 * @macroname __LIBC_MEM_BYTES
 *
 * @description
 * A 64-bit number with the value 1 in each of its bytes. The product of it and
 * a byte has this byte eight times: memset() stores it.
 */
#define __LIBC_MEM_BYTES 0x0101010101010101UL

/** @} */

#ifndef __ASSEMBLER__

#define __need_size_t
#define __need_NULL
#include <stddef.h>

/** @prototypes */
void *memchr(const void *s, int c, size_t n);
int memcmp(const void *s1, const void *s2, size_t n);
void *memcpy(void *s1, const void *s2, size_t n);
void *memmem(const void *haystack, size_t haystacklen,
             const void *needle, size_t needlelen);
void *memmove(void *s1, const void *s2, size_t n);
void *memset(void *s, int c, size_t n);
char *stpcpy(char *s1, const char *s2);
char *stpncpy(char *s1, const char *s2, size_t n);
char *strcat(char *s1, const char *s2);
char *strchr(const char *s, int c);
int strcmp(const char *s1, const char *s2);
int strcoll(const char *s1, const char *s2);
char *strcpy(char *s1, const char *s2);
size_t strcspn(const char *s1, const char *s2);
char *strdup(const char *s);
char *strerror(int errnum);
int strerror_r(int errnum, char *strerrbuf, size_t buflen);
size_t strlcat(char *dst, const char *src, size_t dstsize);
size_t strlcpy(char *dst, const char *src, size_t dstsize);
size_t strlen(const char *s);
char *strncat(char *s1, const char *s2, size_t n);
int strncmp(const char *s1, const char *s2, size_t n);
char *strncpy(char *s1, const char *s2, size_t n);
char *strndup(const char *s, size_t size);
size_t strnlen(const char *s, size_t maxlen);
char *strpbrk(const char *s1, const char *s2);
char *strrchr(const char *s, int c);
size_t strspn(const char *s1, const char *s2);
char *strstr(const char *s1, const char *s2);
char *strtok(char *s, const char *sep);
char *strtok_r(char *s, const char *sep, char **state);
size_t strxfrm(char *s1, const char *s2, size_t n);
/** @endprototypes */

#endif /* !__ASSEMBLER__ */

#endif /* _LIBJET_STRING_H */
