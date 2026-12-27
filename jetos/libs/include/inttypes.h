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
 * Modified by Kirill Brazhnikov, 2026-12-24: the include guard is a name
 * reserved for the implementation, _LIBJET_INTTYPES_H, so that an application
 * may use every other name.
 *
 * Modified by Kirill Brazhnikov, 2026-12-26: a comment names the new place of
 * the documents of the library.
 *
 * Modified by Kirill Brazhnikov, 2026-12-27: the comments use the present names
 * of the libraries.
 */

/*
 * The <inttypes.h> header of libc: the conversions of the integer types of
 * <stdint.h> for printf() and scanf(), and the functions of the greatest-width
 * integers (jetos/libs/libc/docs, chapter "Integer types"). The integer types
 * are the same on x86_64 and arm64: 8 and 16 bits are char and short, 32 bits
 * int, and 64 bits, the fast types of 16 bits or more, intmax_t and intptr_t
 * are long.
 *
 * MISRA C:2025 Rule 5.10 and Rule 20.15 deviation (this header): this is the
 * <inttypes.h> header of JetOS's own C library, so it defines and declares the
 * standard names (PRI*, SCN*, imaxdiv_t, imaxabs(), ...). Its include guard is
 * a name reserved for the implementation, so that an application may use every
 * other name.
 */
#ifndef _LIBJET_INTTYPES_H
#define _LIBJET_INTTYPES_H

#include <stdint.h>

/**
 * @typename imaxdiv_t
 *
 * @description
 * The quotient and the remainder of the division of two intmax_t values,
 * which imaxdiv() returns.
 */
typedef struct {
    intmax_t quot;  /**< The quotient, truncated toward zero */
    intmax_t rem;   /**< The remainder, which has the sign of the numerator */
} imaxdiv_t;

/**
 * @name Conversions of printf()
 * The length modifier and the conversion specifier of printf() for each
 * integer type of <stdint.h>, as strings: "%" PRId64, for example.
 * @{
 */

/**
 * @macroname PRId8
 *
 * @description
 * The conversion of printf() for an int8_t in decimal: "d".
 */
#define PRId8 "d"

/**
 * @macroname PRId16
 *
 * @description
 * The conversion of printf() for an int16_t in decimal: "d".
 */
#define PRId16 "d"

/**
 * @macroname PRId32
 *
 * @description
 * The conversion of printf() for an int32_t in decimal: "d".
 */
#define PRId32 "d"

/**
 * @macroname PRId64
 *
 * @description
 * The conversion of printf() for an int64_t in decimal: "ld".
 */
#define PRId64 "ld"

/**
 * @macroname PRIdLEAST8
 *
 * @description
 * The conversion of printf() for an int_least8_t in decimal: "d".
 */
#define PRIdLEAST8 "d"

/**
 * @macroname PRIdLEAST16
 *
 * @description
 * The conversion of printf() for an int_least16_t in decimal: "d".
 */
#define PRIdLEAST16 "d"

/**
 * @macroname PRIdLEAST32
 *
 * @description
 * The conversion of printf() for an int_least32_t in decimal: "d".
 */
#define PRIdLEAST32 "d"

/**
 * @macroname PRIdLEAST64
 *
 * @description
 * The conversion of printf() for an int_least64_t in decimal: "ld".
 */
#define PRIdLEAST64 "ld"

/**
 * @macroname PRIdFAST8
 *
 * @description
 * The conversion of printf() for an int_fast8_t in decimal: "d".
 */
#define PRIdFAST8 "d"

/**
 * @macroname PRIdFAST16
 *
 * @description
 * The conversion of printf() for an int_fast16_t in decimal: "ld".
 */
#define PRIdFAST16 "ld"

/**
 * @macroname PRIdFAST32
 *
 * @description
 * The conversion of printf() for an int_fast32_t in decimal: "ld".
 */
#define PRIdFAST32 "ld"

/**
 * @macroname PRIdFAST64
 *
 * @description
 * The conversion of printf() for an int_fast64_t in decimal: "ld".
 */
#define PRIdFAST64 "ld"

/**
 * @macroname PRIdMAX
 *
 * @description
 * The conversion of printf() for an intmax_t in decimal: "ld".
 */
#define PRIdMAX "ld"

/**
 * @macroname PRIdPTR
 *
 * @description
 * The conversion of printf() for an intptr_t in decimal: "ld".
 */
#define PRIdPTR "ld"

/**
 * @macroname PRIi8
 *
 * @description
 * The conversion of printf() for an int8_t in decimal: "i".
 */
#define PRIi8 "i"

/**
 * @macroname PRIi16
 *
 * @description
 * The conversion of printf() for an int16_t in decimal: "i".
 */
#define PRIi16 "i"

/**
 * @macroname PRIi32
 *
 * @description
 * The conversion of printf() for an int32_t in decimal: "i".
 */
#define PRIi32 "i"

/**
 * @macroname PRIi64
 *
 * @description
 * The conversion of printf() for an int64_t in decimal: "li".
 */
#define PRIi64 "li"

/**
 * @macroname PRIiLEAST8
 *
 * @description
 * The conversion of printf() for an int_least8_t in decimal: "i".
 */
#define PRIiLEAST8 "i"

/**
 * @macroname PRIiLEAST16
 *
 * @description
 * The conversion of printf() for an int_least16_t in decimal: "i".
 */
#define PRIiLEAST16 "i"

/**
 * @macroname PRIiLEAST32
 *
 * @description
 * The conversion of printf() for an int_least32_t in decimal: "i".
 */
#define PRIiLEAST32 "i"

/**
 * @macroname PRIiLEAST64
 *
 * @description
 * The conversion of printf() for an int_least64_t in decimal: "li".
 */
#define PRIiLEAST64 "li"

/**
 * @macroname PRIiFAST8
 *
 * @description
 * The conversion of printf() for an int_fast8_t in decimal: "i".
 */
#define PRIiFAST8 "i"

/**
 * @macroname PRIiFAST16
 *
 * @description
 * The conversion of printf() for an int_fast16_t in decimal: "li".
 */
#define PRIiFAST16 "li"

/**
 * @macroname PRIiFAST32
 *
 * @description
 * The conversion of printf() for an int_fast32_t in decimal: "li".
 */
#define PRIiFAST32 "li"

/**
 * @macroname PRIiFAST64
 *
 * @description
 * The conversion of printf() for an int_fast64_t in decimal: "li".
 */
#define PRIiFAST64 "li"

/**
 * @macroname PRIiMAX
 *
 * @description
 * The conversion of printf() for an intmax_t in decimal: "li".
 */
#define PRIiMAX "li"

/**
 * @macroname PRIiPTR
 *
 * @description
 * The conversion of printf() for an intptr_t in decimal: "li".
 */
#define PRIiPTR "li"

/**
 * @macroname PRIo8
 *
 * @description
 * The conversion of printf() for a uint8_t in octal: "o".
 */
#define PRIo8 "o"

/**
 * @macroname PRIo16
 *
 * @description
 * The conversion of printf() for a uint16_t in octal: "o".
 */
#define PRIo16 "o"

/**
 * @macroname PRIo32
 *
 * @description
 * The conversion of printf() for a uint32_t in octal: "o".
 */
#define PRIo32 "o"

/**
 * @macroname PRIo64
 *
 * @description
 * The conversion of printf() for a uint64_t in octal: "lo".
 */
#define PRIo64 "lo"

/**
 * @macroname PRIoLEAST8
 *
 * @description
 * The conversion of printf() for a uint_least8_t in octal: "o".
 */
#define PRIoLEAST8 "o"

/**
 * @macroname PRIoLEAST16
 *
 * @description
 * The conversion of printf() for a uint_least16_t in octal: "o".
 */
#define PRIoLEAST16 "o"

/**
 * @macroname PRIoLEAST32
 *
 * @description
 * The conversion of printf() for a uint_least32_t in octal: "o".
 */
#define PRIoLEAST32 "o"

/**
 * @macroname PRIoLEAST64
 *
 * @description
 * The conversion of printf() for a uint_least64_t in octal: "lo".
 */
#define PRIoLEAST64 "lo"

/**
 * @macroname PRIoFAST8
 *
 * @description
 * The conversion of printf() for a uint_fast8_t in octal: "o".
 */
#define PRIoFAST8 "o"

/**
 * @macroname PRIoFAST16
 *
 * @description
 * The conversion of printf() for a uint_fast16_t in octal: "lo".
 */
#define PRIoFAST16 "lo"

/**
 * @macroname PRIoFAST32
 *
 * @description
 * The conversion of printf() for a uint_fast32_t in octal: "lo".
 */
#define PRIoFAST32 "lo"

/**
 * @macroname PRIoFAST64
 *
 * @description
 * The conversion of printf() for a uint_fast64_t in octal: "lo".
 */
#define PRIoFAST64 "lo"

/**
 * @macroname PRIoMAX
 *
 * @description
 * The conversion of printf() for a uintmax_t in octal: "lo".
 */
#define PRIoMAX "lo"

/**
 * @macroname PRIoPTR
 *
 * @description
 * The conversion of printf() for a uintptr_t in octal: "lo".
 */
#define PRIoPTR "lo"

/**
 * @macroname PRIu8
 *
 * @description
 * The conversion of printf() for a uint8_t in decimal: "u".
 */
#define PRIu8 "u"

/**
 * @macroname PRIu16
 *
 * @description
 * The conversion of printf() for a uint16_t in decimal: "u".
 */
#define PRIu16 "u"

/**
 * @macroname PRIu32
 *
 * @description
 * The conversion of printf() for a uint32_t in decimal: "u".
 */
#define PRIu32 "u"

/**
 * @macroname PRIu64
 *
 * @description
 * The conversion of printf() for a uint64_t in decimal: "lu".
 */
#define PRIu64 "lu"

/**
 * @macroname PRIuLEAST8
 *
 * @description
 * The conversion of printf() for a uint_least8_t in decimal: "u".
 */
#define PRIuLEAST8 "u"

/**
 * @macroname PRIuLEAST16
 *
 * @description
 * The conversion of printf() for a uint_least16_t in decimal: "u".
 */
#define PRIuLEAST16 "u"

/**
 * @macroname PRIuLEAST32
 *
 * @description
 * The conversion of printf() for a uint_least32_t in decimal: "u".
 */
#define PRIuLEAST32 "u"

/**
 * @macroname PRIuLEAST64
 *
 * @description
 * The conversion of printf() for a uint_least64_t in decimal: "lu".
 */
#define PRIuLEAST64 "lu"

/**
 * @macroname PRIuFAST8
 *
 * @description
 * The conversion of printf() for a uint_fast8_t in decimal: "u".
 */
#define PRIuFAST8 "u"

/**
 * @macroname PRIuFAST16
 *
 * @description
 * The conversion of printf() for a uint_fast16_t in decimal: "lu".
 */
#define PRIuFAST16 "lu"

/**
 * @macroname PRIuFAST32
 *
 * @description
 * The conversion of printf() for a uint_fast32_t in decimal: "lu".
 */
#define PRIuFAST32 "lu"

/**
 * @macroname PRIuFAST64
 *
 * @description
 * The conversion of printf() for a uint_fast64_t in decimal: "lu".
 */
#define PRIuFAST64 "lu"

/**
 * @macroname PRIuMAX
 *
 * @description
 * The conversion of printf() for a uintmax_t in decimal: "lu".
 */
#define PRIuMAX "lu"

/**
 * @macroname PRIuPTR
 *
 * @description
 * The conversion of printf() for a uintptr_t in decimal: "lu".
 */
#define PRIuPTR "lu"

/**
 * @macroname PRIx8
 *
 * @description
 * The conversion of printf() for a uint8_t in hexadecimal, with lowercase
 * letters: "x".
 */
#define PRIx8 "x"

/**
 * @macroname PRIx16
 *
 * @description
 * The conversion of printf() for a uint16_t in hexadecimal, with
 * lowercase letters: "x".
 */
#define PRIx16 "x"

/**
 * @macroname PRIx32
 *
 * @description
 * The conversion of printf() for a uint32_t in hexadecimal, with
 * lowercase letters: "x".
 */
#define PRIx32 "x"

/**
 * @macroname PRIx64
 *
 * @description
 * The conversion of printf() for a uint64_t in hexadecimal, with
 * lowercase letters: "lx".
 */
#define PRIx64 "lx"

/**
 * @macroname PRIxLEAST8
 *
 * @description
 * The conversion of printf() for a uint_least8_t in hexadecimal, with
 * lowercase letters: "x".
 */
#define PRIxLEAST8 "x"

/**
 * @macroname PRIxLEAST16
 *
 * @description
 * The conversion of printf() for a uint_least16_t in hexadecimal, with
 * lowercase letters: "x".
 */
#define PRIxLEAST16 "x"

/**
 * @macroname PRIxLEAST32
 *
 * @description
 * The conversion of printf() for a uint_least32_t in hexadecimal, with
 * lowercase letters: "x".
 */
#define PRIxLEAST32 "x"

/**
 * @macroname PRIxLEAST64
 *
 * @description
 * The conversion of printf() for a uint_least64_t in hexadecimal, with
 * lowercase letters: "lx".
 */
#define PRIxLEAST64 "lx"

/**
 * @macroname PRIxFAST8
 *
 * @description
 * The conversion of printf() for a uint_fast8_t in hexadecimal, with
 * lowercase letters: "x".
 */
#define PRIxFAST8 "x"

/**
 * @macroname PRIxFAST16
 *
 * @description
 * The conversion of printf() for a uint_fast16_t in hexadecimal, with
 * lowercase letters: "lx".
 */
#define PRIxFAST16 "lx"

/**
 * @macroname PRIxFAST32
 *
 * @description
 * The conversion of printf() for a uint_fast32_t in hexadecimal, with
 * lowercase letters: "lx".
 */
#define PRIxFAST32 "lx"

/**
 * @macroname PRIxFAST64
 *
 * @description
 * The conversion of printf() for a uint_fast64_t in hexadecimal, with
 * lowercase letters: "lx".
 */
#define PRIxFAST64 "lx"

/**
 * @macroname PRIxMAX
 *
 * @description
 * The conversion of printf() for a uintmax_t in hexadecimal, with
 * lowercase letters: "lx".
 */
#define PRIxMAX "lx"

/**
 * @macroname PRIxPTR
 *
 * @description
 * The conversion of printf() for a uintptr_t in hexadecimal, with
 * lowercase letters: "lx".
 */
#define PRIxPTR "lx"

/**
 * @macroname PRIX8
 *
 * @description
 * The conversion of printf() for a uint8_t in hexadecimal, with uppercase
 * letters: "X".
 */
#define PRIX8 "X"

/**
 * @macroname PRIX16
 *
 * @description
 * The conversion of printf() for a uint16_t in hexadecimal, with
 * uppercase letters: "X".
 */
#define PRIX16 "X"

/**
 * @macroname PRIX32
 *
 * @description
 * The conversion of printf() for a uint32_t in hexadecimal, with
 * uppercase letters: "X".
 */
#define PRIX32 "X"

/**
 * @macroname PRIX64
 *
 * @description
 * The conversion of printf() for a uint64_t in hexadecimal, with
 * uppercase letters: "lX".
 */
#define PRIX64 "lX"

/**
 * @macroname PRIXLEAST8
 *
 * @description
 * The conversion of printf() for a uint_least8_t in hexadecimal, with
 * uppercase letters: "X".
 */
#define PRIXLEAST8 "X"

/**
 * @macroname PRIXLEAST16
 *
 * @description
 * The conversion of printf() for a uint_least16_t in hexadecimal, with
 * uppercase letters: "X".
 */
#define PRIXLEAST16 "X"

/**
 * @macroname PRIXLEAST32
 *
 * @description
 * The conversion of printf() for a uint_least32_t in hexadecimal, with
 * uppercase letters: "X".
 */
#define PRIXLEAST32 "X"

/**
 * @macroname PRIXLEAST64
 *
 * @description
 * The conversion of printf() for a uint_least64_t in hexadecimal, with
 * uppercase letters: "lX".
 */
#define PRIXLEAST64 "lX"

/**
 * @macroname PRIXFAST8
 *
 * @description
 * The conversion of printf() for a uint_fast8_t in hexadecimal, with
 * uppercase letters: "X".
 */
#define PRIXFAST8 "X"

/**
 * @macroname PRIXFAST16
 *
 * @description
 * The conversion of printf() for a uint_fast16_t in hexadecimal, with
 * uppercase letters: "lX".
 */
#define PRIXFAST16 "lX"

/**
 * @macroname PRIXFAST32
 *
 * @description
 * The conversion of printf() for a uint_fast32_t in hexadecimal, with
 * uppercase letters: "lX".
 */
#define PRIXFAST32 "lX"

/**
 * @macroname PRIXFAST64
 *
 * @description
 * The conversion of printf() for a uint_fast64_t in hexadecimal, with
 * uppercase letters: "lX".
 */
#define PRIXFAST64 "lX"

/**
 * @macroname PRIXMAX
 *
 * @description
 * The conversion of printf() for a uintmax_t in hexadecimal, with
 * uppercase letters: "lX".
 */
#define PRIXMAX "lX"

/**
 * @macroname PRIXPTR
 *
 * @description
 * The conversion of printf() for a uintptr_t in hexadecimal, with
 * uppercase letters: "lX".
 */
#define PRIXPTR "lX"

/** @} */

/**
 * @name Conversions of scanf()
 * The length modifier and the conversion specifier of scanf() for each
 * integer type of <stdint.h>, as strings: "%" SCNd64, for example.
 * @{
 */

/**
 * @macroname SCNd8
 *
 * @description
 * The conversion of scanf() for an int8_t in decimal: "hhd".
 */
#define SCNd8 "hhd"

/**
 * @macroname SCNd16
 *
 * @description
 * The conversion of scanf() for an int16_t in decimal: "hd".
 */
#define SCNd16 "hd"

/**
 * @macroname SCNd32
 *
 * @description
 * The conversion of scanf() for an int32_t in decimal: "d".
 */
#define SCNd32 "d"

/**
 * @macroname SCNd64
 *
 * @description
 * The conversion of scanf() for an int64_t in decimal: "ld".
 */
#define SCNd64 "ld"

/**
 * @macroname SCNdLEAST8
 *
 * @description
 * The conversion of scanf() for an int_least8_t in decimal: "hhd".
 */
#define SCNdLEAST8 "hhd"

/**
 * @macroname SCNdLEAST16
 *
 * @description
 * The conversion of scanf() for an int_least16_t in decimal: "hd".
 */
#define SCNdLEAST16 "hd"

/**
 * @macroname SCNdLEAST32
 *
 * @description
 * The conversion of scanf() for an int_least32_t in decimal: "d".
 */
#define SCNdLEAST32 "d"

/**
 * @macroname SCNdLEAST64
 *
 * @description
 * The conversion of scanf() for an int_least64_t in decimal: "ld".
 */
#define SCNdLEAST64 "ld"

/**
 * @macroname SCNdFAST8
 *
 * @description
 * The conversion of scanf() for an int_fast8_t in decimal: "hhd".
 */
#define SCNdFAST8 "hhd"

/**
 * @macroname SCNdFAST16
 *
 * @description
 * The conversion of scanf() for an int_fast16_t in decimal: "ld".
 */
#define SCNdFAST16 "ld"

/**
 * @macroname SCNdFAST32
 *
 * @description
 * The conversion of scanf() for an int_fast32_t in decimal: "ld".
 */
#define SCNdFAST32 "ld"

/**
 * @macroname SCNdFAST64
 *
 * @description
 * The conversion of scanf() for an int_fast64_t in decimal: "ld".
 */
#define SCNdFAST64 "ld"

/**
 * @macroname SCNdMAX
 *
 * @description
 * The conversion of scanf() for an intmax_t in decimal: "ld".
 */
#define SCNdMAX "ld"

/**
 * @macroname SCNdPTR
 *
 * @description
 * The conversion of scanf() for an intptr_t in decimal: "ld".
 */
#define SCNdPTR "ld"

/**
 * @macroname SCNi8
 *
 * @description
 * The conversion of scanf() for an int8_t in decimal: "hhi".
 */
#define SCNi8 "hhi"

/**
 * @macroname SCNi16
 *
 * @description
 * The conversion of scanf() for an int16_t in decimal: "hi".
 */
#define SCNi16 "hi"

/**
 * @macroname SCNi32
 *
 * @description
 * The conversion of scanf() for an int32_t in decimal: "i".
 */
#define SCNi32 "i"

/**
 * @macroname SCNi64
 *
 * @description
 * The conversion of scanf() for an int64_t in decimal: "li".
 */
#define SCNi64 "li"

/**
 * @macroname SCNiLEAST8
 *
 * @description
 * The conversion of scanf() for an int_least8_t in decimal: "hhi".
 */
#define SCNiLEAST8 "hhi"

/**
 * @macroname SCNiLEAST16
 *
 * @description
 * The conversion of scanf() for an int_least16_t in decimal: "hi".
 */
#define SCNiLEAST16 "hi"

/**
 * @macroname SCNiLEAST32
 *
 * @description
 * The conversion of scanf() for an int_least32_t in decimal: "i".
 */
#define SCNiLEAST32 "i"

/**
 * @macroname SCNiLEAST64
 *
 * @description
 * The conversion of scanf() for an int_least64_t in decimal: "li".
 */
#define SCNiLEAST64 "li"

/**
 * @macroname SCNiFAST8
 *
 * @description
 * The conversion of scanf() for an int_fast8_t in decimal: "hhi".
 */
#define SCNiFAST8 "hhi"

/**
 * @macroname SCNiFAST16
 *
 * @description
 * The conversion of scanf() for an int_fast16_t in decimal: "li".
 */
#define SCNiFAST16 "li"

/**
 * @macroname SCNiFAST32
 *
 * @description
 * The conversion of scanf() for an int_fast32_t in decimal: "li".
 */
#define SCNiFAST32 "li"

/**
 * @macroname SCNiFAST64
 *
 * @description
 * The conversion of scanf() for an int_fast64_t in decimal: "li".
 */
#define SCNiFAST64 "li"

/**
 * @macroname SCNiMAX
 *
 * @description
 * The conversion of scanf() for an intmax_t in decimal: "li".
 */
#define SCNiMAX "li"

/**
 * @macroname SCNiPTR
 *
 * @description
 * The conversion of scanf() for an intptr_t in decimal: "li".
 */
#define SCNiPTR "li"

/**
 * @macroname SCNo8
 *
 * @description
 * The conversion of scanf() for a uint8_t in octal: "hho".
 */
#define SCNo8 "hho"

/**
 * @macroname SCNo16
 *
 * @description
 * The conversion of scanf() for a uint16_t in octal: "ho".
 */
#define SCNo16 "ho"

/**
 * @macroname SCNo32
 *
 * @description
 * The conversion of scanf() for a uint32_t in octal: "o".
 */
#define SCNo32 "o"

/**
 * @macroname SCNo64
 *
 * @description
 * The conversion of scanf() for a uint64_t in octal: "lo".
 */
#define SCNo64 "lo"

/**
 * @macroname SCNoLEAST8
 *
 * @description
 * The conversion of scanf() for a uint_least8_t in octal: "hho".
 */
#define SCNoLEAST8 "hho"

/**
 * @macroname SCNoLEAST16
 *
 * @description
 * The conversion of scanf() for a uint_least16_t in octal: "ho".
 */
#define SCNoLEAST16 "ho"

/**
 * @macroname SCNoLEAST32
 *
 * @description
 * The conversion of scanf() for a uint_least32_t in octal: "o".
 */
#define SCNoLEAST32 "o"

/**
 * @macroname SCNoLEAST64
 *
 * @description
 * The conversion of scanf() for a uint_least64_t in octal: "lo".
 */
#define SCNoLEAST64 "lo"

/**
 * @macroname SCNoFAST8
 *
 * @description
 * The conversion of scanf() for a uint_fast8_t in octal: "hho".
 */
#define SCNoFAST8 "hho"

/**
 * @macroname SCNoFAST16
 *
 * @description
 * The conversion of scanf() for a uint_fast16_t in octal: "lo".
 */
#define SCNoFAST16 "lo"

/**
 * @macroname SCNoFAST32
 *
 * @description
 * The conversion of scanf() for a uint_fast32_t in octal: "lo".
 */
#define SCNoFAST32 "lo"

/**
 * @macroname SCNoFAST64
 *
 * @description
 * The conversion of scanf() for a uint_fast64_t in octal: "lo".
 */
#define SCNoFAST64 "lo"

/**
 * @macroname SCNoMAX
 *
 * @description
 * The conversion of scanf() for a uintmax_t in octal: "lo".
 */
#define SCNoMAX "lo"

/**
 * @macroname SCNoPTR
 *
 * @description
 * The conversion of scanf() for a uintptr_t in octal: "lo".
 */
#define SCNoPTR "lo"

/**
 * @macroname SCNu8
 *
 * @description
 * The conversion of scanf() for a uint8_t in decimal: "hhu".
 */
#define SCNu8 "hhu"

/**
 * @macroname SCNu16
 *
 * @description
 * The conversion of scanf() for a uint16_t in decimal: "hu".
 */
#define SCNu16 "hu"

/**
 * @macroname SCNu32
 *
 * @description
 * The conversion of scanf() for a uint32_t in decimal: "u".
 */
#define SCNu32 "u"

/**
 * @macroname SCNu64
 *
 * @description
 * The conversion of scanf() for a uint64_t in decimal: "lu".
 */
#define SCNu64 "lu"

/**
 * @macroname SCNuLEAST8
 *
 * @description
 * The conversion of scanf() for a uint_least8_t in decimal: "hhu".
 */
#define SCNuLEAST8 "hhu"

/**
 * @macroname SCNuLEAST16
 *
 * @description
 * The conversion of scanf() for a uint_least16_t in decimal: "hu".
 */
#define SCNuLEAST16 "hu"

/**
 * @macroname SCNuLEAST32
 *
 * @description
 * The conversion of scanf() for a uint_least32_t in decimal: "u".
 */
#define SCNuLEAST32 "u"

/**
 * @macroname SCNuLEAST64
 *
 * @description
 * The conversion of scanf() for a uint_least64_t in decimal: "lu".
 */
#define SCNuLEAST64 "lu"

/**
 * @macroname SCNuFAST8
 *
 * @description
 * The conversion of scanf() for a uint_fast8_t in decimal: "hhu".
 */
#define SCNuFAST8 "hhu"

/**
 * @macroname SCNuFAST16
 *
 * @description
 * The conversion of scanf() for a uint_fast16_t in decimal: "lu".
 */
#define SCNuFAST16 "lu"

/**
 * @macroname SCNuFAST32
 *
 * @description
 * The conversion of scanf() for a uint_fast32_t in decimal: "lu".
 */
#define SCNuFAST32 "lu"

/**
 * @macroname SCNuFAST64
 *
 * @description
 * The conversion of scanf() for a uint_fast64_t in decimal: "lu".
 */
#define SCNuFAST64 "lu"

/**
 * @macroname SCNuMAX
 *
 * @description
 * The conversion of scanf() for a uintmax_t in decimal: "lu".
 */
#define SCNuMAX "lu"

/**
 * @macroname SCNuPTR
 *
 * @description
 * The conversion of scanf() for a uintptr_t in decimal: "lu".
 */
#define SCNuPTR "lu"

/**
 * @macroname SCNx8
 *
 * @description
 * The conversion of scanf() for a uint8_t in hexadecimal: "hhx".
 */
#define SCNx8 "hhx"

/**
 * @macroname SCNx16
 *
 * @description
 * The conversion of scanf() for a uint16_t in hexadecimal: "hx".
 */
#define SCNx16 "hx"

/**
 * @macroname SCNx32
 *
 * @description
 * The conversion of scanf() for a uint32_t in hexadecimal: "x".
 */
#define SCNx32 "x"

/**
 * @macroname SCNx64
 *
 * @description
 * The conversion of scanf() for a uint64_t in hexadecimal: "lx".
 */
#define SCNx64 "lx"

/**
 * @macroname SCNxLEAST8
 *
 * @description
 * The conversion of scanf() for a uint_least8_t in hexadecimal: "hhx".
 */
#define SCNxLEAST8 "hhx"

/**
 * @macroname SCNxLEAST16
 *
 * @description
 * The conversion of scanf() for a uint_least16_t in hexadecimal: "hx".
 */
#define SCNxLEAST16 "hx"

/**
 * @macroname SCNxLEAST32
 *
 * @description
 * The conversion of scanf() for a uint_least32_t in hexadecimal: "x".
 */
#define SCNxLEAST32 "x"

/**
 * @macroname SCNxLEAST64
 *
 * @description
 * The conversion of scanf() for a uint_least64_t in hexadecimal: "lx".
 */
#define SCNxLEAST64 "lx"

/**
 * @macroname SCNxFAST8
 *
 * @description
 * The conversion of scanf() for a uint_fast8_t in hexadecimal: "hhx".
 */
#define SCNxFAST8 "hhx"

/**
 * @macroname SCNxFAST16
 *
 * @description
 * The conversion of scanf() for a uint_fast16_t in hexadecimal: "lx".
 */
#define SCNxFAST16 "lx"

/**
 * @macroname SCNxFAST32
 *
 * @description
 * The conversion of scanf() for a uint_fast32_t in hexadecimal: "lx".
 */
#define SCNxFAST32 "lx"

/**
 * @macroname SCNxFAST64
 *
 * @description
 * The conversion of scanf() for a uint_fast64_t in hexadecimal: "lx".
 */
#define SCNxFAST64 "lx"

/**
 * @macroname SCNxMAX
 *
 * @description
 * The conversion of scanf() for a uintmax_t in hexadecimal: "lx".
 */
#define SCNxMAX "lx"

/**
 * @macroname SCNxPTR
 *
 * @description
 * The conversion of scanf() for a uintptr_t in hexadecimal: "lx".
 */
#define SCNxPTR "lx"

/** @} */

/** @prototypes */
intmax_t imaxabs(intmax_t j);
imaxdiv_t imaxdiv(intmax_t numer, intmax_t denom);
intmax_t strtoimax(const char *nptr, char **endptr, int base);
uintmax_t strtoumax(const char *nptr, char **endptr, int base);
/** @endprototypes */

#endif /* _LIBJET_INTTYPES_H */
