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
 * guard isn't a reserved identifier; deviations are documented where a
 * guideline can't be followed.
 *
 * Modified by Kirill Brazhnikov, 2026-11-13: the function declarations are
 * hidden from Doxygen (\cond): only the definitions of the functions are
 * documented.
 *
 * Modified by Kirill Brazhnikov, 2026-12-05: the Doxygen comments are written
 * with the commands of misc/docs/Doxyfile.common (README.md, "Commands"):
 * code as @p, the tables as @table and @row (@params_macro and @d for
 * macros), the trace lists as @traced_from and @traces_to, the names in
 * @funcname, @typename, @macroname and @calls without backticks; the
 * function declarations of a header are hidden by the prototypes commands.
 *
 * Modified by Kirill Brazhnikov, 2026-12-10: div_t, ldiv_t, lldiv_t,
 * EXIT_FAILURE, EXIT_SUCCESS and MB_CUR_MAX are defined, and abs(), labs(),
 * llabs(), div(), ldiv(), lldiv(), atoi(), atol(), atoll(), strtol(),
 * strtoll(), strtoul(), strtoull(), bsearch(), qsort() and qsort_r()
 * declared; <stdint.h>, whose names the standard doesn't allow here, is no
 * longer included. The functions of the allocation of memory are declared.
 *
 * Modified by Kirill Brazhnikov, 2026-12-11: atof(), strtod(), strtof() and
 * strtold() are declared.
 *
 * Modified by Kirill Brazhnikov, 2026-12-13: abort() is declared _Noreturn.
 *
 * Modified by Kirill Brazhnikov, 2026-12-24: the include guard is a name
 * reserved for the implementation, _LIBJET_STDLIB_H, so that an application may
 * use every other name; abort() is declared without _Noreturn, a promise that
 * nothing would check.
 *
 * Modified by Kirill Brazhnikov, 2026-12-27: the comments use the present names
 * of the libraries. rand_r() is declared, unless the application asks for the
 * edition of 2024 of POSIX.1, which has removed it; the constants of the
 * generator of rand() and rand_r() are macros.
 */

/*
 * MISRA C:2025 Rule 5.10 and Rule 20.15 deviation (this header): this is the
 * <stdlib.h> header of JetOS's own C library (partitions are built
 * freestanding, without the system one), so it declares and defines the
 * standard names. Its include guard and the macros __LIBC_RAND_*, which only the
 * library uses, are names reserved for the implementation, so that an
 * application may use every other name.
 *
 * MISRA C:2025 Rule 21.9 deviation (this header): it declares bsearch() and
 * qsort(), which the standard requires of the library.
 */
#ifndef _LIBJET_STDLIB_H
#define _LIBJET_STDLIB_H

#include <stddef.h>

/**
 * @typename div_t
 *
 * @description
 * The quotient and the remainder of the division of two int values, which
 * div() returns.
 */
typedef struct {
    int quot;   /**< The quotient, truncated toward zero */
    int rem;    /**< The remainder, which has the sign of the numerator */
} div_t;

/**
 * @typename ldiv_t
 *
 * @description
 * The quotient and the remainder of the division of two long values, which
 * ldiv() returns.
 */
typedef struct {
    long quot;  /**< The quotient, truncated toward zero */
    long rem;   /**< The remainder, which has the sign of the numerator */
} ldiv_t;

/**
 * @typename lldiv_t
 *
 * @description
 * The quotient and the remainder of the division of two long long values,
 * which lldiv() returns.
 */
typedef struct {
    long long quot; /**< The quotient, truncated toward zero */
    long long rem;  /**< The remainder, which has the sign of the numerator */
} lldiv_t;

/**
 * @macroname EXIT_FAILURE
 *
 * @description
 * The status of a program that ends unsuccessfully: 1.
 */
#define EXIT_FAILURE 1

/**
 * @macroname EXIT_SUCCESS
 *
 * @description
 * The status of a program that ends successfully: 0.
 */
#define EXIT_SUCCESS 0

/**
 * @macroname MB_CUR_MAX
 *
 * @description
 * The largest number of bytes of a character in the current locale, a
 * size_t: 1, the C locale having only single-byte characters.
 */
#define MB_CUR_MAX ((size_t) 1U)

/**
 * @macroname RAND_MAX
 *
 * @description
 * The largest value that rand() returns.
 */
#define RAND_MAX 32767

/**
 * @name The generator of rand() and rand_r()
 * The linear congruential generator of the example of the C standard: the next
 * state is the state times the multiplier plus the increment, and the number is
 * the new state divided by the divisor, modulo the count of the numbers. The
 * macros are for the library only; their names are reserved.
 * @{
 */

/**
 * @macroname __LIBC_RAND_MULTIPLIER
 *
 * @description
 * The multiplier of the generator: 1103515245. With this one and the odd
 * increment, the state takes every value of its type before one comes again.
 */
#define __LIBC_RAND_MULTIPLIER 1103515245U

/**
 * @macroname __LIBC_RAND_INCREMENT
 *
 * @description
 * What the generator adds to the product: 12345, an odd number.
 */
#define __LIBC_RAND_INCREMENT 12345U

/**
 * @macroname __LIBC_RAND_DIVISOR
 *
 * @description
 * The divisor that leaves the 16 low bits of the state out of the number:
 * 65536. These bits come again after a short time, the lowest one after two
 * numbers.
 */
#define __LIBC_RAND_DIVISOR 65536U

/**
 * @macroname __LIBC_RAND_NUMBERS
 *
 * @description
 * The count of the different numbers, from 0 to @p{RAND_MAX}.
 */
#define __LIBC_RAND_NUMBERS ((unsigned int) RAND_MAX + 1U)

/** @} */

/** @prototypes */
void abort(void); /* never returns */
int abs(int i);
void *aligned_alloc(size_t alignment, size_t size);
double atof(const char *str);
int atoi(const char *str);
long atol(const char *nptr);
long long atoll(const char *nptr);
void *bsearch(const void *key, const void *base, size_t nel, size_t width,
              int (*compar)(const void *x, const void *y));
void *calloc(size_t nelem, size_t elsize);
div_t div(int numer, int denom);
void free(void *ptr);
long labs(long i);
ldiv_t ldiv(long numer, long denom);
long long llabs(long long i);
lldiv_t lldiv(long long numer, long long denom);
void *malloc(size_t size);
void qsort(void *base, size_t nel, size_t width,
           int (*compar)(const void *x, const void *y));
void qsort_r(void *base, size_t nel, size_t width,
             int (*compar)(const void *x, const void *y, void *z),
             void *arg);
int rand(void);
void *realloc(void *ptr, size_t size);
void *reallocarray(void *ptr, size_t nelem, size_t elsize);
void srand(unsigned int seed);
double strtod(const char *nptr, char **endptr);
float strtof(const char *nptr, char **endptr);
long strtol(const char *nptr, char **endptr, int base);
long double strtold(const char *nptr, char **endptr);
long long strtoll(const char *nptr, char **endptr, int base);
unsigned long strtoul(const char *str, char **endptr, int base);
unsigned long long strtoull(const char *str, char **endptr, int base);
/** @endprototypes */

/*
 * POSIX.1-2008 has rand_r() and POSIX.1-2024 has removed it: an application
 * that asks for the edition of 2024 (_POSIX_C_SOURCE from 202405L or
 * _XOPEN_SOURCE from 800 on) may use the name for something else.
 */
#if !(defined(_POSIX_C_SOURCE) && (_POSIX_C_SOURCE >= 202405L)) && \
    !(defined(_XOPEN_SOURCE) && (_XOPEN_SOURCE >= 800))
/** @prototypes */
int rand_r(unsigned int *seed);
/** @endprototypes */
#endif

#endif /* _LIBJET_STDLIB_H */
