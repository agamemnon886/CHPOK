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
 * Modified by Kirill Brazhnikov, 2026-12-12: DECIMAL_INTEGER_DIGITS,
 * __libc_decimal_assign() and __libc_decimal_round() are added for the
 * floating conversions of printf().
 *
 * Modified by Kirill Brazhnikov, 2026-12-16: decimal_rounding_e and the member
 * rounding of decimal_t and float_parts_t, with __libc_decimal_rounding(), for
 * the rounding of the conversions in the current rounding direction.
 *
 * Modified by Kirill Brazhnikov, 2026-12-27: the comments use the present names
 * of the libraries.
 */

/*
 * The decimal numbers of libc, for the exact conversion between
 * decimal digits and the floating types, by shifting a decimal number by
 * powers of 2 (strtod() and the like, printf() and the like), and the types
 * with which strtod(), strtof() and strtold() read a number and make a
 * floating value.
 *
 * MISRA C:2025 Rule 5.10 deviation (this header): the functions of the
 * conversion are called from several files of the C library, so they have
 * external linkage and names reserved for the implementation (__libc_), not
 * to take names of the application.
 */
#ifndef LIBJET_DECIMAL_H
#define LIBJET_DECIMAL_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

/**
 * @macroname DECIMAL_SHIFT_MAX
 *
 * @description
 * The largest number of bits by which a decimal number is shifted in one step:
 * 60, so that a digit shifted, with the carry, fits in 64 bits.
 */
#define DECIMAL_SHIFT_MAX 60U

/**
 * @macroname DECIMAL_SHIFT_DIGITS
 *
 * @description
 * The largest number of digits that a left shift of @p{DECIMAL_SHIFT_MAX}
 * bits adds before the digits of a decimal number: 19 (2 to the power 60 has
 * 19 digits); the digits of a decimal number have that many elements more
 * than it keeps.
 */
#define DECIMAL_SHIFT_DIGITS 19U

/**
 * @macroname DECIMAL_DIGITS_SHORT
 *
 * @description
 * The number of digits that the conversions to float and double keep: 800,
 * more than the 767 significant digits of the decimal numbers that a correct
 * rounding to a double compares with.
 */
#define DECIMAL_DIGITS_SHORT 800U

/**
 * @macroname DECIMAL_DIGITS_LONG
 *
 * @description
 * The number of digits that the conversions to long double keep: 11600, more
 * than the significant digits of the decimal numbers that a correct rounding
 * to the long double of x86_64 (11516) or arm64 (11564) compares with.
 */
#define DECIMAL_DIGITS_LONG 11600U

/**
 * @macroname DECIMAL_POINT_LIMIT
 *
 * @description
 * The bound of the position of the decimal point of a decimal number read from
 * a string: 1000000; a farther position, which gives an infinity or 0 in every
 * floating type, is taken as this bound.
 */
#define DECIMAL_POINT_LIMIT 1000000

/**
 * @macroname STRTOD_EXPONENT_LIMIT
 *
 * @description
 * The value at which the exponent of a number read from a string stops
 * growing: 10 to the power 15, more than the length of any string, so that an
 * exponent and the position of the point add up without overflow.
 */
#define STRTOD_EXPONENT_LIMIT INT64_C(1000000000000000)

/**
 * @macroname DECIMAL_INTEGER_DIGITS
 *
 * @description
 * The number of decimal digits of the greatest 128-bit integer: 39; the
 * significand of a floating value, which @p{__libc_decimal_assign()} makes a
 * decimal number of, has at most 113 bits.
 */
#define DECIMAL_INTEGER_DIGITS 39U

/**
 * @macroname DECIMAL_HALF_DIGIT
 *
 * @description
 * The digit that is half a unit of the digit before it: 5; the rounding to
 * nearest compares the first digit dropped with it.
 */
#define DECIMAL_HALF_DIGIT 5U

/**
 * @macroname DECIMAL_DIGIT_MAX
 *
 * @description
 * The greatest decimal digit: 9; a digit 9 that a rounding increases becomes
 * 0 and carries into the digit before it.
 */
#define DECIMAL_DIGIT_MAX 9U

/**
 * @macroname FLOAT_BYTES
 *
 * @description
 * The number of bytes of the largest floating type, long double: 16.
 */
#define FLOAT_BYTES 16U

/**
 * @typename decimal_rounding_e
 *
 * @description
 * The rules by which the conversions round the magnitude of a value that they
 * cannot make or write exactly: the current rounding direction of
 * @p{<fenv.h>}, as it applies to a value of its sign, which
 * __libc_decimal_rounding() gives.
 */
typedef enum {
    /** To the nearest, of two equally near to the one whose last digit is
     * even: @p{FE_TONEAREST} */
    ROUNDING_NEAREST,
    /** To the smaller magnitude: @p{FE_TOWARDZERO}, @p{FE_UPWARD} for a
     * negative value, @p{FE_DOWNWARD} for a positive one */
    ROUNDING_TOWARD_ZERO,
    /** To the greater magnitude: @p{FE_UPWARD} for a positive value,
     * @p{FE_DOWNWARD} for a negative one */
    ROUNDING_AWAY
} decimal_rounding_e;

/**
 * @typename decimal_t
 *
 * @description
 * A decimal number: 0.d[0]d[1]...d[nd - 1] times 10 to the power dp, its
 * digits as values 0 to 9, the first not 0 and the last not 0, at most size of
 * them; trunc tells that nonzero digits after the last one were dropped, which
 * makes the value a little greater, for the rounding, and rounding how it is
 * rounded to fewer digits. A number without digits is 0, with dp 0. The
 * digits have size + @p{DECIMAL_SHIFT_DIGITS} elements.
 */
typedef struct {
    uint8_t *d;     /**< The digits, the most significant first */
    size_t size;    /**< The number of digits that the number keeps */
    size_t nd;      /**< The number of digits */
    int32_t dp;     /**< The position of the decimal point */
    bool trunc;     /**< Whether nonzero digits were dropped after them */
    /** The rule by which it is rounded to fewer digits */
    decimal_rounding_e rounding;
} decimal_t;

/**
 * @typename float_format_t
 *
 * @description
 * The binary format of a floating type, in its bits from bit 0 of its first
 * byte: the fraction field, then the biased exponent, then the sign. The
 * significand has frac_bits + 1 bits; the fraction field holds the bits after
 * the first one, or all of them for the long double of x86_64, whose first bit
 * is explicit. The value of a field e from 1 to exp_ones - 1 is the
 * significand, read as 1.f, times 2 to the power e + bias.
 */
typedef struct {
    uint32_t frac_bits;  /**< The bits of the significand after its first */
    uint32_t field_bits; /**< The bits of the fraction field */
    uint32_t exp_bits;   /**< The bits of the exponent field */
    uint32_t exp_ones;   /**< The exponent field of an infinity or a NaN */
    int32_t bias;        /**< The exponent of 1 minus the exponent bias */
    int32_t max_dp;      /**< Decimal points above it: an infinity */
    int32_t min_dp;      /**< Decimal points below it: 0 */
} float_format_t;

/**
 * @typename float_parts_t
 *
 * @description
 * A floating value being made: its significand, up to 128 bits, its exponent
 * field and its sign, whether it overflowed or underflowed, and the rule by
 * which it is rounded.
 */
typedef struct {
    uint64_t hi;         /**< Bits 64 to 127 of the significand */
    uint64_t lo;         /**< Bits 0 to 63 of the significand */
    uint32_t biased;     /**< The exponent field */
    bool negative;       /**< Whether the sign bit is set */
    bool range;          /**< Whether it overflowed or underflowed */
    /** The rule by which its significand is rounded */
    decimal_rounding_e rounding;
} float_parts_t;

/*
 * MISRA C:2025 Rule 19.2 deviation: the conversions make a floating value
 * from its bytes, through this union; memcpy() between a floating object and
 * bytes would break Rule 21.15.
 */

/**
 * @typename float_bytes_t
 *
 * @description
 * A value of a floating type and its bytes, through which the conversions make
 * the value from its bits; both targets are little-endian.
 */
typedef union {
    float f;                     /**< The value as a float */
    double d;                    /**< The value as a double */
    long double ld;              /**< The value as a long double */
    uint8_t bytes[FLOAT_BYTES];  /**< Its bytes, the lowest bits first */
} float_bytes_t;

/**
 * @typename number_form_e
 *
 * @description
 * The forms of the number at the start of a string that strtod() and the like
 * read.
 */
typedef enum {
    NUMBER_NONE,     /**< No number */
    NUMBER_DECIMAL,  /**< A decimal number */
    NUMBER_HEX,      /**< A hexadecimal number, after its 0x or 0X */
    NUMBER_INFINITY, /**< INF or INFINITY, in any case */
    NUMBER_NAN       /**< NAN, maybe with a sequence in parentheses */
} number_form_e;

/**
 * @typename number_subject_t
 *
 * @description
 * The number at the start of a string: its form, its sign, where its digits
 * start and the byte after it.
 */
typedef struct {
    number_form_e form;  /**< Its form */
    bool negative;       /**< Whether a minus sign comes before it */
    const char *digits;  /**< Its first digit or point, or its first letter */
    const char *end;     /**< The byte after it, or the string without one */
} number_subject_t;

/**
 * @typename hex_number_t
 *
 * @description
 * A hexadecimal number read from a string: its first 125 to 128 significant
 * bits as an integer, times 2 to the power exp, and whether nonzero bits came
 * after them.
 */
typedef struct {
    uint64_t hi;     /**< Bits 64 to 127 of the integer */
    uint64_t lo;     /**< Bits 0 to 63 of the integer */
    bool sticky;     /**< Whether nonzero bits were dropped after them */
    int64_t exp;     /**< The power of 2 of the integer */
} hex_number_t;

/** @prototypes */
void __libc_decimal_trim(decimal_t *a);
void __libc_decimal_shift(decimal_t *a, int32_t k);
void __libc_decimal_rounded_integer(const decimal_t *a, uint64_t *hi,
                                    uint64_t *lo);
void __libc_decimal_assign(decimal_t *a, uint64_t hi, uint64_t lo);
void __libc_decimal_round(decimal_t *a, int64_t nd);
decimal_rounding_e __libc_decimal_rounding(bool negative);
/** @endprototypes */

#endif /* LIBJET_DECIMAL_H */
