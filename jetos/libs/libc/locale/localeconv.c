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
 * localeconv() of libc: the conventions of the C locale, the
 * only locale, for the format of numbers and amounts of money.
 */

/**
 * @file
 * localeconv() of libc.
 */

#include <limits.h>
#include <locale.h>

/**
 * @funcname localeconv
 *
 * @description
 * Returns the address of a @p{struct lconv} of the library that holds the
 * conventions of the current locale, the C locale, for the format of
 * numbers and amounts of money: the radix character is ".", and the C
 * locale gives no other value, so the other strings are "" and the numbers
 * @p{CHAR_MAX}. The structure has these values from the start (the only
 * locale never changes), and the caller doesn't modify it or its strings.
 *
 * @return The address of the structure, which holds the conventions of the C
 * locale.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{point, static char[2], The radix character of the C locale, "."}
 * @row{empty, static char[1], The empty string of the values that the C
 *   locale doesn't give}
 * @row{conv, static struct lconv, The conventions of the C locale, which
 *   the function returns}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_LOCALECONV_LOCALECONV_01}: @p localeconv() shall return
 *   the address of a @p{struct lconv} whose member @p decimal_point is the
 *   string @p{"."}, whose members @p thousands_sep, @p grouping,
 *   @p int_curr_symbol, @p currency_symbol, @p mon_decimal_point,
 *   @p mon_thousands_sep, @p mon_grouping, @p positive_sign and
 *   @p negative_sign are the string @p{""}, and whose other members, of type
 *   @p char, are @p{CHAR_MAX}.
 *   @traced_from{SRQ_LIBC_LOCALE_002, SRQ_LIBC_LOCALE_003}
 *   @traces_to{LLRQ_LIBC_LOCALECONV_LOCALECONV_01}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_LOCALECONV_LOCALECONV_01}: @p localeconv() shall
 *   return the address of @p conv, whose member @p decimal_point is
 *   @p point, which holds @p{"."}, whose members @p thousands_sep,
 *   @p grouping, @p int_curr_symbol, @p currency_symbol,
 *   @p mon_decimal_point, @p mon_thousands_sep, @p mon_grouping,
 *   @p positive_sign and @p negative_sign are @p empty, which holds
 *   @p{""}, and whose 14 members of type @p char are @p{CHAR_MAX}.
 *   @traced_from{HLRQ_LIBC_LOCALECONV_LOCALECONV_01}
 *
 * @design
 * 1. Return @p{&conv}. @llrref{LLRQ_LIBC_LOCALECONV_LOCALECONV_01}
 *
 * @calls
 * None.
 */
struct lconv *localeconv(void)
{
    static char point[] = ".";
    static char empty[] = "";
    static struct lconv conv = {
        .decimal_point = point,
        .thousands_sep = empty,
        .grouping = empty,
        .int_curr_symbol = empty,
        .currency_symbol = empty,
        .mon_decimal_point = empty,
        .mon_thousands_sep = empty,
        .mon_grouping = empty,
        .positive_sign = empty,
        .negative_sign = empty,
        .int_frac_digits = CHAR_MAX,
        .frac_digits = CHAR_MAX,
        .p_cs_precedes = CHAR_MAX,
        .p_sep_by_space = CHAR_MAX,
        .n_cs_precedes = CHAR_MAX,
        .n_sep_by_space = CHAR_MAX,
        .p_sign_posn = CHAR_MAX,
        .n_sign_posn = CHAR_MAX,
        .int_p_cs_precedes = CHAR_MAX,
        .int_p_sep_by_space = CHAR_MAX,
        .int_n_cs_precedes = CHAR_MAX,
        .int_n_sep_by_space = CHAR_MAX,
        .int_p_sign_posn = CHAR_MAX,
        .int_n_sign_posn = CHAR_MAX
    };

    return &conv;
}
