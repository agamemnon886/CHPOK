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
 * of the libraries.
 */

/*
 * MISRA C:2025 Rule 5.10 and Rule 20.15 deviation (this header): this is the
 * <string.h> header of JetOS's own C library (partitions are built
 * freestanding, without the system one), so it declares the standard names. Its
 * include guard is a name reserved for the implementation, so that an
 * application may use every other name.
 *
 * MISRA C:2025 Rule 20.15 deviation: __need_size_t and __need_NULL are the
 * names that <stddef.h> takes to define only size_t and NULL, so that
 * this header doesn't define the other names of <stddef.h>, which the
 * standard doesn't allow it to.
 */
#ifndef _LIBJET_STRING_H
#define _LIBJET_STRING_H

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

#endif /* _LIBJET_STRING_H */
