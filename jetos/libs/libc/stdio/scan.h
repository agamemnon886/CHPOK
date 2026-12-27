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
 * The conversion engine of the functions of formatted input of libc (sscanf()
 * and vsscanf()): the conversion specifications, the arguments that receive the
 * results and the state of a conversion.
 *
 * MISRA C:2025 Rule 5.10 deviation (this header): the functions of the
 * engine are called from several files of the C library, so they have
 * external linkage and names reserved for the implementation (__libc_), not
 * to take names of the application. Rule 17.1: __libc_scan() takes the
 * arguments as a va_list, which the state of a conversion points to. Rule
 * 19.2: the state of a conversion and __libc_scan_float_value() take
 * arguments of the union scan_arg_t (see its own deviation).
 */
#ifndef LIBJET_STDIO_SCAN_H
#define LIBJET_STDIO_SCAN_H

#include <limits.h>
#include <stdarg.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include "format.h"

/**
 * @macroname SCAN_NO_WIDTH
 *
 * @description
 * The field width of a conversion specification that has none: no limit,
 * @p{SIZE_MAX}.
 */
#define SCAN_NO_WIDTH SIZE_MAX

/**
 * @macroname SCAN_FLOAT_COPY
 *
 * @description
 * The number of bytes of the copy of a floating number that its field width
 * cuts, on the stack: 64; a longer one is copied into memory from malloc().
 */
#define SCAN_FLOAT_COPY 64U

/**
 * @macroname SCAN_SET_BYTES
 *
 * @description
 * The number of bytes of the bitmap of a scanset, one bit for each of the 256
 * bytes: 32.
 */
#define SCAN_SET_BYTES 32U

/**
 * @typename scan_arg_e
 *
 * @description
 * The type of the argument that a conversion specification of sscanf()
 * takes, a pointer to the object that receives the result: the object's type
 * for the integers and floating values, as the length modifier gives it; on
 * both targets, size_t and ptrdiff_t have the size of long.
 */
typedef enum {
    SCAN_ARG_NONE,     /**< No argument: suppressed, or invalid */
    SCAN_ARG_SCHAR,    /**< Pointer to signed char */
    SCAN_ARG_SHORT,    /**< Pointer to short */
    SCAN_ARG_INT,      /**< Pointer to int */
    SCAN_ARG_LONG,     /**< Pointer to long */
    SCAN_ARG_LLONG,    /**< Pointer to long long */
    SCAN_ARG_INTMAX,   /**< Pointer to intmax_t */
    SCAN_ARG_PTRDIFF,  /**< Pointer to ptrdiff_t */
    SCAN_ARG_UCHAR,    /**< Pointer to unsigned char */
    SCAN_ARG_USHORT,   /**< Pointer to unsigned short */
    SCAN_ARG_UINT,     /**< Pointer to unsigned int */
    SCAN_ARG_ULONG,    /**< Pointer to unsigned long */
    SCAN_ARG_ULLONG,   /**< Pointer to unsigned long long */
    SCAN_ARG_UINTMAX,  /**< Pointer to uintmax_t */
    SCAN_ARG_SIZE,     /**< Pointer to size_t */
    SCAN_ARG_FLOAT,    /**< Pointer to float */
    SCAN_ARG_DOUBLE,   /**< Pointer to double */
    SCAN_ARG_LDOUBLE,  /**< Pointer to long double */
    SCAN_ARG_CHARS,    /**< Pointer to char: an array */
    SCAN_ARG_WCHARS,   /**< Pointer to wchar_t: an array */
    SCAN_ARG_PCHARS,   /**< Pointer to pointer to char (@p m) */
    SCAN_ARG_PWCHARS,  /**< Pointer to pointer to wchar_t (@p m) */
    SCAN_ARG_POINTER   /**< Pointer to pointer to void (@p{%p}) */
} scan_arg_e;

/*
 * MISRA C:2025 Rule 19.2 deviation: an argument of any of the types that
 * scan_arg_e names is kept in this union, read through the member that it
 * was written to; a numbered format keeps each of its arguments in one.
 */

/**
 * @typename scan_arg_t
 *
 * @description
 * An argument of a conversion of sscanf(), a pointer, in the member of its
 * type.
 */
typedef union {
    signed char *hh;               /**< Pointer to signed char */
    short *h;                      /**< Pointer to short */
    int *i;                        /**< Pointer to int */
    long *l;                       /**< Pointer to long */
    long long *ll;                 /**< Pointer to long long */
    intmax_t *j;                   /**< Pointer to intmax_t */
    ptrdiff_t *t;                  /**< Pointer to ptrdiff_t */
    unsigned char *uhh;            /**< Pointer to unsigned char */
    unsigned short *uh;            /**< Pointer to unsigned short */
    unsigned int *u;               /**< Pointer to unsigned int */
    unsigned long *ul;             /**< Pointer to unsigned long */
    unsigned long long *ull;       /**< Pointer to unsigned long long */
    uintmax_t *uj;                 /**< Pointer to uintmax_t */
    size_t *z;                     /**< Pointer to size_t */
    float *f;                      /**< Pointer to float */
    double *d;                     /**< Pointer to double */
    long double *ld;               /**< Pointer to long double */
    char *s;                       /**< An array of char */
    wchar_t *ws;                   /**< An array of wchar_t */
    char **ps;                     /**< Pointer to pointer to char */
    wchar_t **pws;                 /**< Pointer to pointer to wchar_t */
    void **p;                      /**< Pointer to pointer to void */
} scan_arg_t;

/**
 * @typename scan_spec_t
 *
 * @description
 * A conversion specification of sscanf(): after @p{%} or @p{%%n$}, whether
 * it suppresses the assignment (@p{*}), its field width, whether it
 * allocates the array (@p m), its length modifier, its conversion character
 * and, for @p{[}, where its scanlist is in the format.
 */
typedef struct {
    uint32_t position;        /**< The n of @p{%%n$}, or 0 */
    bool suppress;            /**< Whether it has @p{*} */
    size_t width;             /**< The field width, or @p{SCAN_NO_WIDTH} */
    bool alloc;               /**< Whether it has @p m */
    format_length_e length;   /**< The length modifier */
    char conversion;          /**< The conversion character */
    size_t set_start;         /**< The index of the scanlist in the format */
    size_t set_end;           /**< The index of its closing @p{]} */
} scan_spec_t;

/**
 * @typename scan_scan_t
 *
 * @description
 * What a format of sscanf() says of its arguments: whether its conversion
 * specifications number them, and the type of each numbered one.
 */
typedef struct {
    bool numbered;                 /**< Whether it has %%n$ specifications */
    bool unnumbered;               /**< Whether it has % ones with arguments */
    uint32_t count;                /**< The greatest argument number */
    scan_arg_e types[NL_ARGMAX];   /**< The type of each numbered argument */
} scan_scan_t;

/**
 * @typename scan_state_t
 *
 * @description
 * The state of a conversion of sscanf(): the input, the bytes read, the
 * results, the failure that ends it and where its arguments come from.
 */
typedef struct {
    const char *input;          /**< The input string */
    size_t pos;                 /**< The bytes read */
    size_t assigned;            /**< The input items assigned */
    bool converted;             /**< Whether a conversion has completed */
    bool ended;                 /**< Whether a failure ended the conversion */
    bool matching;              /**< Whether it was a matching failure */
    int32_t error;              /**< 0, or the error number of the failure */
    va_list *ap;                /**< The arguments of an unnumbered format */
    const scan_arg_t *args;     /**< Those of a numbered one, or NULL */
} scan_state_t;

/**
 * @typename scan_number_t
 *
 * @description
 * An integer read by sscanf(): its magnitude, its sign, and whether its
 * magnitude is greater than @p{UINTMAX_MAX}.
 */
typedef struct {
    uintmax_t magnitude;       /**< Its magnitude, at most UINTMAX_MAX */
    bool negative;             /**< Whether a minus sign comes before it */
    bool overflow;             /**< Whether the magnitude was too great */
} scan_number_t;

/** @prototypes */
int __libc_scan(const char *input, const char *format, va_list ap);
size_t __libc_scan_integer(const char *s, size_t width, uint32_t base,
                           scan_number_t *number, bool *valid);
size_t __libc_scan_float(const char *s, size_t width, bool *valid);
bool __libc_scan_float_value(const char *s, size_t len, size_t width,
                             const scan_spec_t *spec, const scan_arg_t *arg);
/** @endprototypes */

#endif /* LIBJET_STDIO_SCAN_H */
