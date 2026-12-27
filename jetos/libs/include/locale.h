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
 * reserved for the implementation, _LIBJET_LOCALE_H, so that an application may
 * use every other name.
 *
 * Modified by Kirill Brazhnikov, 2026-12-26: a comment names the new place of
 * the documents of the library.
 *
 * Modified by Kirill Brazhnikov, 2026-12-27: the comments use the present names
 * of the libraries.
 */

/*
 * The <locale.h> header of libc: the categories of a locale,
 * the numeric and monetary conventions of struct lconv, setlocale() and
 * localeconv() (jetos/libs/libc/docs, chapter "Locale"). The only locale is the
 * C locale, also named POSIX.
 *
 * MISRA C:2025 Rule 5.10 and Rule 20.15 deviation (this header): this is the
 * <locale.h> header of JetOS's own C library (partitions are built
 * freestanding, without the system one), so it declares the standard names and
 * defines the LC_ macros. Its include guard is a name reserved for the
 * implementation, so that an application may use every other name.
 *
 * MISRA C:2025 Rule 20.15 deviation: __need_NULL is the name that
 * <stddef.h> takes to define only NULL, so that this header doesn't define
 * the other names of <stddef.h>, which the standard doesn't allow it to.
 */
#ifndef _LIBJET_LOCALE_H
#define _LIBJET_LOCALE_H

#define __need_NULL
#include <stddef.h>

/**
 * @name Categories of a locale
 * The first argument of setlocale(): the parts of a locale that it selects
 * or queries, distinct values from 0 to 6.
 * @{
 */

/**
 * @macroname LC_CTYPE
 *
 * @description
 * The category of the classes and the case of the characters, 0.
 */
#define LC_CTYPE 0

/**
 * @macroname LC_NUMERIC
 *
 * @description
 * The category of the format of numbers other than amounts of money (the
 * radix character), 1.
 */
#define LC_NUMERIC 1

/**
 * @macroname LC_TIME
 *
 * @description
 * The category of the names and formats of dates and times, 2.
 */
#define LC_TIME 2

/**
 * @macroname LC_COLLATE
 *
 * @description
 * The category of the order of strings (strcoll(), strxfrm()), 3.
 */
#define LC_COLLATE 3

/**
 * @macroname LC_MONETARY
 *
 * @description
 * The category of the format of amounts of money, 4.
 */
#define LC_MONETARY 4

/**
 * @macroname LC_MESSAGES
 *
 * @description
 * The category of the language of messages and of the answers yes and no,
 * 5.
 */
#define LC_MESSAGES 5

/**
 * @macroname LC_ALL
 *
 * @description
 * All the categories of a locale together, 6.
 */
#define LC_ALL 6

/** @} */

/**
 * @typename struct lconv
 *
 * @description
 * The conventions of a locale for the format of numbers and amounts of
 * money, which localeconv() fills (the POSIX structure, which keeps its
 * tag). A string member is "" and a number member @p{CHAR_MAX} when the
 * locale doesn't give the value: in the C locale, all but decimal_point,
 * ".".
 */
struct lconv
{
    char *decimal_point; /**< The radix character of numbers. */
    char *thousands_sep; /**< The separator of groups of digits. */
    char *grouping; /**< The sizes of the groups of digits. */
    char *int_curr_symbol; /**< The international currency symbol. */
    char *currency_symbol; /**< The local currency symbol. */
    char *mon_decimal_point; /**< The radix character of money. */
    /** The separator of groups of digits of money. */
    char *mon_thousands_sep;
    char *mon_grouping; /**< The sizes of the groups of digits of money. */
    char *positive_sign; /**< The sign of an amount of 0 or more. */
    char *negative_sign; /**< The sign of an amount below 0. */
    /** The number of digits after the radix character, international. */
    char int_frac_digits;
    /** The number of digits after the radix character of money. */
    char frac_digits;
    /** 1 if the currency symbol precedes an amount of 0 or more, else 0. */
    char p_cs_precedes;
    /** How spaces separate the symbol, the sign and an amount of 0 or more. */
    char p_sep_by_space;
    /** 1 if the currency symbol precedes an amount below 0, else 0. */
    char n_cs_precedes;
    /** How spaces separate the symbol, the sign and an amount below 0. */
    char n_sep_by_space;
    /** Where the sign of an amount of 0 or more goes. */
    char p_sign_posn;
    char n_sign_posn; /**< Where the sign of an amount below 0 goes. */
    /** p_cs_precedes for the international currency symbol. */
    char int_p_cs_precedes;
    /** p_sep_by_space for the international currency symbol. */
    char int_p_sep_by_space;
    /** n_cs_precedes for the international currency symbol. */
    char int_n_cs_precedes;
    /** n_sep_by_space for the international currency symbol. */
    char int_n_sep_by_space;
    /** p_sign_posn for the international currency symbol. */
    char int_p_sign_posn;
    /** n_sign_posn for the international currency symbol. */
    char int_n_sign_posn;
};

/** @prototypes */
char *setlocale(int category, const char *locale);
struct lconv *localeconv(void);
/** @endprototypes */

#endif /* _LIBJET_LOCALE_H */
