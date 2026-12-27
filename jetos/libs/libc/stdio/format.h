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
 * Modified by Kirill Brazhnikov, 2026-12-12: __libc_format_length(), which
 * sscanf() calls too, is declared.
 *
 * Modified by Kirill Brazhnikov, 2026-12-16: FORMAT_HEX_HALF_DIGIT, for the
 * rounding of the conversion %a in the current rounding direction.
 *
 * Modified by Kirill Brazhnikov, 2026-12-27: the comments use the present names
 * of the libraries.
 */

/*
 * The conversion engine of the functions of formatted output of libc (printf(),
 * snprintf(), sprintf() and their v forms): the conversion specifications, the
 * arguments that they convert and the state of a conversion.
 *
 * MISRA C:2025 Rule 5.10 deviation (this header): the functions of the
 * engine are called from several files of the C library, so they have
 * external linkage and names reserved for the implementation (__libc_), not
 * to take names of the application. Rule 17.1: __libc_format() takes the
 * arguments to convert as a va_list.
 */
#ifndef LIBJET_STDIO_FORMAT_H
#define LIBJET_STDIO_FORMAT_H

#include <limits.h>
#include <stdarg.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

/**
 * @name The flags of a conversion specification
 * The bits of @p{format_spec_t}'s member @p flags, one for each flag
 * character of the specification.
 * @{
 */

/**
 * @macroname FORMAT_FLAG_MINUS
 *
 * @description
 * The flag @p{-}: the result is left-justified in its field.
 */
#define FORMAT_FLAG_MINUS 0x01U

/**
 * @macroname FORMAT_FLAG_PLUS
 *
 * @description
 * The flag @p{+}: the result of a signed conversion always starts with a sign.
 */
#define FORMAT_FLAG_PLUS 0x02U

/**
 * @macroname FORMAT_FLAG_SPACE
 *
 * @description
 * The flag space: the result of a signed conversion that has no sign starts
 * with a space.
 */
#define FORMAT_FLAG_SPACE 0x04U

/**
 * @macroname FORMAT_FLAG_HASH
 *
 * @description
 * The flag @p{#}: the alternative form of the conversion.
 */
#define FORMAT_FLAG_HASH 0x08U

/**
 * @macroname FORMAT_FLAG_ZERO
 *
 * @description
 * The flag @p{0}: a numeric result is padded with zeros after its sign and
 * base, instead of spaces before them.
 */
#define FORMAT_FLAG_ZERO 0x10U

/**
 * @macroname FORMAT_FLAG_QUOTE
 *
 * @description
 * The flag @p{'}: the integer part of a decimal result is grouped by
 * thousands, with the grouping character of the locale; the C locale has
 * none, so the flag changes nothing.
 */
#define FORMAT_FLAG_QUOTE 0x20U

/** @} */

/**
 * @macroname FORMAT_NO_PRECISION
 *
 * @description
 * The precision of a conversion specification that has none, or whose
 * argument @p{*} is negative: -1.
 */
#define FORMAT_NO_PRECISION (-1)

/**
 * @macroname FORMAT_INTEGER_DIGITS
 *
 * @description
 * The number of characters that the digits of an integer conversion take at
 * most: 22, the octal digits of a 64-bit value.
 */
#define FORMAT_INTEGER_DIGITS 22U

/**
 * @macroname FORMAT_HEX_DIGITS
 *
 * @description
 * The number of hexadecimal digits that the fraction of a floating value takes
 * at most in the conversion @p{%%a}: 28, for the 112 bits after the first one
 * of a significand of 113 bits.
 */
#define FORMAT_HEX_DIGITS 28U

/**
 * @macroname FORMAT_HEX_HALF_DIGIT
 *
 * @description
 * The hexadecimal digit that is half a unit of the digit before it: 8; the
 * rounding of the conversion @p{%%a} to nearest compares the first digit
 * dropped with it.
 */
#define FORMAT_HEX_HALF_DIGIT 8U

/**
 * @macroname FORMAT_LOG10_2
 *
 * @description
 * The decimal logarithm of 2, rounded up, times @p{FORMAT_LOG_SCALE}: 30103;
 * with @p{FORMAT_LOG10_5}, it bounds the number of digits of a floating value.
 */
#define FORMAT_LOG10_2 30103U

/**
 * @macroname FORMAT_LOG10_5
 *
 * @description
 * The decimal logarithm of 5, rounded up, times @p{FORMAT_LOG_SCALE}: 69898.
 */
#define FORMAT_LOG10_5 69898U

/**
 * @macroname FORMAT_LOG_SCALE
 *
 * @description
 * The scale of @p{FORMAT_LOG10_2} and @p{FORMAT_LOG10_5}: 100000.
 */
#define FORMAT_LOG_SCALE 100000U

/**
 * @typename format_emit_fn_t
 *
 * @description
 * The function that writes a byte of the output of a conversion: to a stream
 * (printf()) or to an array (snprintf()). It takes the byte and the data of
 * the output, and returns nothing.
 */
typedef void (*format_emit_fn_t)(char c, void *data);

/**
 * @typename format_length_e
 *
 * @description
 * The length modifier of a conversion specification.
 */
typedef enum {
    FORMAT_LENGTH_NONE,  /**< None */
    FORMAT_LENGTH_HH,    /**< @p hh: signed char or unsigned char */
    FORMAT_LENGTH_H,     /**< @p h: short or unsigned short */
    FORMAT_LENGTH_L,     /**< @p l: long, wint_t or wchar_t */
    FORMAT_LENGTH_LL,    /**< @p ll: long long */
    FORMAT_LENGTH_J,     /**< @p j: intmax_t or uintmax_t */
    FORMAT_LENGTH_Z,     /**< @p z: size_t */
    FORMAT_LENGTH_T,     /**< @p t: ptrdiff_t */
    FORMAT_LENGTH_BIG_L  /**< @p L: long double */
} format_length_e;

/**
 * @typename format_arg_e
 *
 * @description
 * The type of an argument that a conversion specification takes, as
 * va_arg() reads it; on both targets, size_t and ptrdiff_t have the size of
 * long, so that size_t is the unsigned type of ptrdiff_t, and the length
 * modifiers @p z and @p t take the same types.
 */
typedef enum {
    FORMAT_ARG_NONE,     /**< No argument: an invalid specification */
    FORMAT_ARG_INT,      /**< int */
    FORMAT_ARG_UINT,     /**< unsigned int */
    FORMAT_ARG_LONG,     /**< long */
    FORMAT_ARG_ULONG,    /**< unsigned long */
    FORMAT_ARG_LLONG,    /**< long long */
    FORMAT_ARG_ULLONG,   /**< unsigned long long */
    FORMAT_ARG_INTMAX,   /**< intmax_t */
    FORMAT_ARG_UINTMAX,  /**< uintmax_t */
    FORMAT_ARG_PTRDIFF,  /**< ptrdiff_t */
    FORMAT_ARG_SIZE,     /**< size_t */
    FORMAT_ARG_DOUBLE,   /**< double */
    FORMAT_ARG_LDOUBLE,  /**< long double */
    FORMAT_ARG_WINT,     /**< wint_t */
    FORMAT_ARG_STRING,   /**< Pointer to char */
    FORMAT_ARG_WSTRING,  /**< Pointer to wchar_t */
    FORMAT_ARG_POINTER,  /**< Pointer to void */
    FORMAT_ARG_PSCHAR,   /**< Pointer to signed char */
    FORMAT_ARG_PSHORT,   /**< Pointer to short */
    FORMAT_ARG_PINT,     /**< Pointer to int */
    FORMAT_ARG_PLONG,    /**< Pointer to long */
    FORMAT_ARG_PLLONG,   /**< Pointer to long long */
    FORMAT_ARG_PINTMAX,  /**< Pointer to intmax_t */
    FORMAT_ARG_PPTRDIFF  /**< Pointer to ptrdiff_t */
} format_arg_e;

/*
 * MISRA C:2025 Rule 19.2 deviation: an argument of any of the types that
 * format_arg_e names is kept in this union, read through the member that it
 * was written to; a numbered format keeps each of its arguments in one.
 */

/**
 * @typename format_arg_t
 *
 * @description
 * An argument of a conversion, in the member of its type: @p i for the signed
 * integers and wint_t, @p u for the unsigned ones, @p d, @p ld, the pointers
 * in theirs.
 */
typedef union {
    intmax_t i;              /**< A signed integer or a wint_t */
    uintmax_t u;             /**< An unsigned integer */
    double d;                /**< A double */
    long double ld;          /**< A long double */
    const char *s;           /**< A string */
    const wchar_t *ws;       /**< A wide string */
    void *p;                 /**< A pointer to void */
    signed char *n_hh;       /**< The object of a conversion @p{%%hhn} */
    short *n_h;              /**< The object of a conversion @p{%%hn} */
    int *n;                  /**< The object of a conversion @p{%%n} */
    long *n_l;               /**< The object of a conversion @p{%%ln} */
    long long *n_ll;         /**< The object of a conversion @p{%%lln} */
    intmax_t *n_j;           /**< The object of a conversion @p{%%jn} */
    ptrdiff_t *n_t;          /**< That of @p{%%zn} and @p{%%tn} */
} format_arg_t;

/**
 * @typename format_spec_t
 *
 * @description
 * A conversion specification: after @p{%} or @p{%%n$}, its flags, its field
 * width, its precision (either may be @p{*} or @p{*m$}, an argument), its
 * length modifier and its conversion character.
 */
typedef struct {
    uint32_t position;        /**< The n of @p{%%n$}, or 0 */
    uint32_t flags;           /**< The flags, @p{FORMAT_FLAG_MINUS} ... */
    int32_t width;            /**< The field width, 0 without one */
    int32_t precision;        /**< The precision, or -1 */
    bool width_star;          /**< Whether the width is an argument */
    uint32_t width_arg;       /**< The m of @p{*m$} for the width, or 0 */
    bool precision_star;      /**< Whether the precision is an argument */
    uint32_t precision_arg;   /**< The m of @p{.*m$}, or 0 */
    format_length_e length;   /**< The length modifier */
    char conversion;          /**< The conversion character */
} format_spec_t;

/**
 * @typename format_scan_t
 *
 * @description
 * What a format says of its arguments: whether its conversion specifications
 * number them, and the type of each numbered one.
 */
typedef struct {
    bool numbered;                 /**< Whether it has %%n$ specifications */
    bool unnumbered;               /**< Whether it has % specifications */
    uint32_t count;                /**< The greatest argument number */
    format_arg_e types[NL_ARGMAX]; /**< The type of each numbered argument */
} format_scan_t;

/**
 * @typename format_state_t
 *
 * @description
 * The state of a conversion: where its output goes, the number of bytes
 * written, the error that stops it and where its arguments come from.
 */
typedef struct {
    format_emit_fn_t emit;      /**< The function that writes a byte */
    void *data;                 /**< The data of the output */
    size_t count;               /**< The bytes written, at most INT_MAX */
    int32_t error;              /**< 0, or the error number that stopped it */
    va_list *ap;                /**< The arguments of an unnumbered format */
    const format_arg_t *args;   /**< Those of a numbered one, or NULL */
} format_state_t;

/**
 * @typename format_class_e
 *
 * @description
 * The class of a floating value.
 */
typedef enum {
    FORMAT_CLASS_ZERO,      /**< 0 */
    FORMAT_CLASS_FINITE,    /**< A finite value that is not 0 */
    FORMAT_CLASS_INFINITY,  /**< An infinity */
    FORMAT_CLASS_NAN        /**< A NaN */
} format_class_e;

/**
 * @typename format_float_t
 *
 * @description
 * A floating value to convert: its sign, its class, and, for a finite value,
 * its significand, an integer of up to 113 bits, times 2 to the power exp.
 */
typedef struct {
    bool negative;           /**< Whether its sign bit is set */
    format_class_e class;    /**< Its class */
    uint64_t hi;             /**< Bits 64 to 127 of the significand */
    uint64_t lo;             /**< Bits 0 to 63 of the significand */
    int32_t exp;             /**< The power of 2 of the significand */
} format_float_t;

/**
 * @typename format_string_t
 *
 * @description
 * The output of snprintf() and sprintf(): an array of characters, the bytes
 * written to it and the number of them that it holds, without the null byte.
 */
typedef struct {
    char *str;      /**< The array */
    size_t pos;     /**< The number of bytes written, kept or not */
    size_t max;     /**< The number of bytes it keeps */
} format_string_t;

/** @prototypes */
int __libc_format(format_emit_fn_t emit, void *data, const char *format,
                  va_list ap);
bool __libc_format_begin(format_state_t *st, const format_spec_t *spec,
                         const char *prefix, size_t body, bool zeros,
                         size_t *after);
const char *__libc_format_sign(const format_spec_t *spec, bool negative);
format_length_e __libc_format_length(const char *format, size_t *index);
void __libc_format_put(format_state_t *st, char c);
void __libc_format_repeat(format_state_t *st, char c, size_t count);
void __libc_format_float(format_state_t *st, const format_spec_t *spec,
                         const format_arg_t *arg);
/** @endprototypes */

#endif /* LIBJET_STDIO_FORMAT_H */
