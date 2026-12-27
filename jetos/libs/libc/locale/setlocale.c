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
 * setlocale() of libc: the only locale is the C locale, also
 * named POSIX, which a partition has from its start (there is no
 * environment from which a locale could be named).
 */

/**
 * @file
 * setlocale() of libc.
 */

#include <locale.h>
#include <stdbool.h>
#include <string.h>

/**
 * @funcname setlocale
 *
 * @description
 * Selects or queries the locale of the category of the program that
 * @p category names. The only locale is the C locale, which is always
 * selected: a query and a selection of the C locale (by the name @p{"C"},
 * @p{"POSIX"} or @p{""}, which names the locale of the environment, the C
 * locale for a partition) return its name, @p{"C"}, and any other name or
 * category is refused with NULL, without a change. No error number is
 * stored.
 *
 * @params
 * @table
 * @row{category, int, [in] The category: @p{LC_ALL}, @p{LC_COLLATE},
 *   @p{LC_CTYPE}, @p{LC_MESSAGES}, @p{LC_MONETARY}, @p{LC_NUMERIC} or
 *   @p{LC_TIME}}
 * @row{locale, const char *, [in] The name of the locale to select, or NULL
 *   to query the current one}
 * @endtable
 *
 * @return The name of the locale of the category, @p{"C"}, or NULL if the
 * category or the name is not known.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{name, static char[2], The name of the C locale, @p{"C"}}
 * @row{result, char *, The value to return}
 * @row{known, bool, Whether @p category is one of the categories}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_SETLOCALE_SETLOCALE_01}: If @p category is one of
 *   @p{LC_ALL}, @p{LC_COLLATE}, @p{LC_CTYPE}, @p{LC_MESSAGES},
 *   @p{LC_MONETARY}, @p{LC_NUMERIC} and @p{LC_TIME} and @p locale is NULL,
 *   @p setlocale() shall return the string @p{"C"}, the name of the current
 *   locale of the category.
 *   @traced_from{SRQ_LIBC_LOCALE_001, SRQ_LIBC_LOCALE_003}
 *   @traces_to{LLRQ_LIBC_SETLOCALE_SETLOCALE_02}
 * - @hlrid{HLRQ_LIBC_SETLOCALE_SETLOCALE_02}: If @p category is one of
 *   @p{LC_ALL}, @p{LC_COLLATE}, @p{LC_CTYPE}, @p{LC_MESSAGES},
 *   @p{LC_MONETARY}, @p{LC_NUMERIC} and @p{LC_TIME} and @p locale is the
 *   string @p{"C"}, @p{"POSIX"} or @p{""}, @p setlocale() shall return the
 *   string @p{"C"}, the name of the C locale, which stays the locale of the
 *   category.
 *   @traced_from{SRQ_LIBC_LOCALE_001, SRQ_LIBC_LOCALE_003}
 *   @traces_to{LLRQ_LIBC_SETLOCALE_SETLOCALE_03}
 * - @hlrid{HLRQ_LIBC_SETLOCALE_SETLOCALE_03}: If @p category is none of
 *   @p{LC_ALL}, @p{LC_COLLATE}, @p{LC_CTYPE}, @p{LC_MESSAGES},
 *   @p{LC_MONETARY}, @p{LC_NUMERIC} and @p{LC_TIME}, @p setlocale() shall
 *   return NULL and leave the locale as it is.
 *   @traced_from{SRQ_LIBC_LOCALE_001}
 *   @traces_to{LLRQ_LIBC_SETLOCALE_SETLOCALE_01}
 * - @hlrid{HLRQ_LIBC_SETLOCALE_SETLOCALE_04}: If @p category is one of
 *   @p{LC_ALL}, @p{LC_COLLATE}, @p{LC_CTYPE}, @p{LC_MESSAGES},
 *   @p{LC_MONETARY}, @p{LC_NUMERIC} and @p{LC_TIME} and @p locale is a
 *   string other than @p{"C"}, @p{"POSIX"} and @p{""}, @p setlocale() shall
 *   return NULL and leave the C locale as the locale of the category.
 *   @traced_from{SRQ_LIBC_LOCALE_001, SRQ_LIBC_LOCALE_003}
 *   @traces_to{LLRQ_LIBC_SETLOCALE_SETLOCALE_04}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_SETLOCALE_SETLOCALE_01}: If @p category is none of
 *   @p{LC_ALL}, @p{LC_COLLATE}, @p{LC_CTYPE}, @p{LC_MESSAGES},
 *   @p{LC_MONETARY}, @p{LC_NUMERIC} and @p{LC_TIME}, @p setlocale() shall
 *   return NULL.
 *   @traced_from{HLRQ_LIBC_SETLOCALE_SETLOCALE_03}
 * - @llrid{LLRQ_LIBC_SETLOCALE_SETLOCALE_02}: If @p category is one of
 *   @p{LC_ALL}, @p{LC_COLLATE}, @p{LC_CTYPE}, @p{LC_MESSAGES},
 *   @p{LC_MONETARY}, @p{LC_NUMERIC} and @p{LC_TIME} and @p locale is NULL,
 *   @p setlocale() shall return the address of @p name, which holds
 *   @p{"C"}.
 *   @traced_from{HLRQ_LIBC_SETLOCALE_SETLOCALE_01}
 * - @llrid{LLRQ_LIBC_SETLOCALE_SETLOCALE_03}: If @p category is one of
 *   @p{LC_ALL}, @p{LC_COLLATE}, @p{LC_CTYPE}, @p{LC_MESSAGES},
 *   @p{LC_MONETARY}, @p{LC_NUMERIC} and @p{LC_TIME}, @p locale is not NULL
 *   and @p strcmp() finds the string at @p locale equal to @p{"C"}, or
 *   equal to @p{"POSIX"}, or its first character is @p{'\0'},
 *   @p setlocale() shall return the address of @p name, which holds
 *   @p{"C"}.
 *   @traced_from{HLRQ_LIBC_SETLOCALE_SETLOCALE_02}
 * - @llrid{LLRQ_LIBC_SETLOCALE_SETLOCALE_04}: If @p category is one of
 *   @p{LC_ALL}, @p{LC_COLLATE}, @p{LC_CTYPE}, @p{LC_MESSAGES},
 *   @p{LC_MONETARY}, @p{LC_NUMERIC} and @p{LC_TIME}, @p locale is not NULL,
 *   @p strcmp() finds the string at @p locale equal neither to @p{"C"} nor
 *   to @p{"POSIX"}, and its first character is not @p{'\0'},
 *   @p setlocale() shall return NULL.
 *   @traced_from{HLRQ_LIBC_SETLOCALE_SETLOCALE_04}
 *
 * @design
 * 1. Depending on @p category:
 *    @llrref{LLRQ_LIBC_SETLOCALE_SETLOCALE_01},
 *    @llrref{LLRQ_LIBC_SETLOCALE_SETLOCALE_02},
 *    @llrref{LLRQ_LIBC_SETLOCALE_SETLOCALE_03},
 *    @llrref{LLRQ_LIBC_SETLOCALE_SETLOCALE_04}
 *    1. Case @p{LC_ALL}, @p{LC_COLLATE}, @p{LC_CTYPE}, @p{LC_MESSAGES},
 *       @p{LC_MONETARY}, @p{LC_NUMERIC} or @p{LC_TIME}:
 *       @llrref{LLRQ_LIBC_SETLOCALE_SETLOCALE_02},
 *       @llrref{LLRQ_LIBC_SETLOCALE_SETLOCALE_03},
 *       @llrref{LLRQ_LIBC_SETLOCALE_SETLOCALE_04}
 *       1. Set @p known to true.
 *       2. Leave the switch.
 *    2. Otherwise (default): @llrref{LLRQ_LIBC_SETLOCALE_SETLOCALE_01}
 *       1. Set @p known to false.
 *       2. Leave the switch.
 * 2. If @p known is false: @llrref{LLRQ_LIBC_SETLOCALE_SETLOCALE_01}
 *    1. Set @p result to NULL.
 * 3. Otherwise, if @p locale is NULL:
 *    @llrref{LLRQ_LIBC_SETLOCALE_SETLOCALE_02}
 *    1. Set @p result to @p name.
 * 4. Otherwise, if @p strcmp() with the arguments @p locale and @p{"C"}
 *    returns 0, or @p strcmp() with the arguments @p locale and
 *    @p{"POSIX"} returns 0, or @p{locale[0]} is equal to @p{'\0'}:
 *    @llrref{LLRQ_LIBC_SETLOCALE_SETLOCALE_03}
 *    1. Set @p result to @p name.
 * 5. Otherwise: @llrref{LLRQ_LIBC_SETLOCALE_SETLOCALE_04}
 *    1. Set @p result to NULL.
 * 6. Return @p result. @llrref{LLRQ_LIBC_SETLOCALE_SETLOCALE_01},
 *    @llrref{LLRQ_LIBC_SETLOCALE_SETLOCALE_02},
 *    @llrref{LLRQ_LIBC_SETLOCALE_SETLOCALE_03},
 *    @llrref{LLRQ_LIBC_SETLOCALE_SETLOCALE_04}
 *
 * @calls
 * - strcmp()
 */
char *setlocale(int category, const char *locale)
{
    static char name[] = "C";
    char *result;
    bool known;

    switch (category) {
        case LC_ALL:
        case LC_COLLATE:
        case LC_CTYPE:
        case LC_MESSAGES:
        case LC_MONETARY:
        case LC_NUMERIC:
        case LC_TIME:
            known = true;
            break;
        default:
            known = false;
            break;
    }
    if (!known) {
        result = NULL;
    } else if (locale == NULL) {
        result = name;
    } else if ((strcmp(locale, "C") == 0) || (strcmp(locale, "POSIX") == 0)
               || (locale[0] == '\0')) {
        result = name;
    } else {
        result = NULL;
    }
    return result;
}
