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
 * Modified by Kirill Brazhnikov, 2026-11-02: MISRA C:2025: rewritten
 * without arithmetic on two characters: both characters are converted to
 * upper case and compared as unsigned char (the result is unchanged for
 * ASCII text); a single loop exit.
 *
 * Modified by Kirill Brazhnikov, 2026-11-03: long lines are wrapped at 80
 * columns.
 *
 * Modified by Kirill Brazhnikov, 2026-11-08: Doxygen headers for the file
 * and its functions.
 *
 * Modified by Kirill Brazhnikov, 2026-11-15: moved from
 * kernel/libc/strncasecmp.c (kernel/libc is split up: the routines only the
 * kernel uses are in kernel/core).
 *
 * Modified by Kirill Brazhnikov, 2026-11-16: high and low level requirements of
 * the functions, traced to the system requirements (docs/SRQs), and the steps
 * of their design linked to the LLRs.
 *
 * Modified by Kirill Brazhnikov, 2026-11-17: low level requirements of one
 * behaviour each; code that compiles to nothing (assertions, (void) x;,
 * empty branches) is left out of the design.
 *
 * Modified by Kirill Brazhnikov, 2026-11-19: the requirements name their
 * parents after Traced From: (it was Traces to:), and each HLR lists its LLRs
 * after Traces To:; the identifiers of the HLRs and LLRs start with HLRQ_ and
 * LLRQ_.
 *
 * Modified by Kirill Brazhnikov, 2026-12-02: each high level requirement
 * states one outcome that a caller sees, with every value that the function
 * returns and every error that it reports for it (yes and no answers have one
 * each); the outcomes that had no HLR have one now.
 *
 * Modified by Kirill Brazhnikov, 2026-12-05: the Doxygen comments are written
 * with the commands of misc/docs/Doxyfile.common (README.md, "Commands"):
 * code as @p, the tables as @table and @row (@params_macro and @d for
 * macros), the trace lists as @traced_from and @traces_to, the names in
 * @funcname, @typename, @macroname and @calls without backticks.
 *
 * Modified by Kirill Brazhnikov, 2026-12-24: the local variable of
 * strncasecmp() is written with the keyword signed; if and else instead of the
 * conditional operator.
 */

/**
 * @file
 * strncasecmp() of the kernel's C library (used to compare ARINC 653
 * names).
 */

#include <config.h>

#if defined (POK_NEEDS_DEBUG) || defined (POK_NEEDS_PORTS_QUEUEING) || defined (POK_NEEDS_PORTS_SAMPLING)

#include <libc.h>

/**
 * @funcname to_upper
 *
 * @description
 * Converts an ASCII letter to upper case.
 *
 * @params
 * @table
 * @row{c, char, [in] The character.}
 * @endtable
 *
 * @return The upper case letter, or c if it isn't a lower case letter.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{upper, char, The result}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_STRNCASECMP_TO_UPPER_01}: If @p c is an ASCII lower case
 *   letter, @p to_upper() shall return its upper case.
 *   @traced_from{SRQ_JET_CFG_004, SRQ_JET_LIB_001}
 *   @traces_to{LLRQ_STRNCASECMP_TO_UPPER_01}
 * - @hlrid{HLRQ_STRNCASECMP_TO_UPPER_02}: If @p c is not an ASCII lower case
 *   letter, @p to_upper() shall return it unchanged.
 *   @traced_from{SRQ_JET_CFG_004, SRQ_JET_LIB_001}
 *   @traces_to{LLRQ_STRNCASECMP_TO_UPPER_02}
 *
 * @llr
 * - @llrid{LLRQ_STRNCASECMP_TO_UPPER_01}: If @p c is from @p{'a'} to @p{'z'},
 *   @p to_upper() shall return @p{(c - 'a') + 'A'}.
 *   @traced_from{HLRQ_STRNCASECMP_TO_UPPER_01}
 * - @llrid{LLRQ_STRNCASECMP_TO_UPPER_02}: If @p c is less than @p{'a'} or
 *   greater than @p{'z'}, @p to_upper() shall return @p c.
 *   @traced_from{HLRQ_STRNCASECMP_TO_UPPER_02}
 *
 * @design
 * 1. Set @p upper to @p c. @llrref{LLRQ_STRNCASECMP_TO_UPPER_02}
 * 2. If @p c is greater than or equal to @p{'a'} and @p c is less than or equal
 *    to @p{'z'}: @llrref{LLRQ_STRNCASECMP_TO_UPPER_01}
 *    1. Set @p upper to @p{(c - 'a') + 'A'}.
 * 3. Return @p upper. @llrref{LLRQ_STRNCASECMP_TO_UPPER_01},
 *    @llrref{LLRQ_STRNCASECMP_TO_UPPER_02}
 *
 * @calls
 * None.
 */
static char to_upper(char c)
{
    char upper = c;

    if ((c >= 'a') && (c <= 'z')) {
        upper = (c - 'a') + 'A';
    }
    return upper;
}

/**
 * @funcname strncasecmp
 *
 * @description
 * Compares two strings without regard to case, up to a number of characters
 * (POSIX).
 *
 * @params
 * @table
 * @row{s1, const char *, [in] The first string.}
 * @row{s2, const char *, [in] The second string.}
 * @row{size, size_t, [in] The maximum number of characters.}
 * @endtable
 *
 * @return 0 if they are equal, -1 if s1 comes first, 1 otherwise.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{c1, uint8_t, The character of s1, in upper case}
 * @row{c2, uint8_t, The character of s2, in upper case}
 * @row{done, bool, Whether the comparison is over}
 * @row{i, size_t, The index of the character}
 * @row{result, signed int, The result}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_STRNCASECMP_STRNCASECMP_01}: If two strings, without regard to
 *   the case of ASCII letters, have the same characters up to their end or up
 *   to @p size characters, @p strncasecmp() shall return 0.
 *   @traced_from{SRQ_JET_CFG_004, SRQ_JET_LIB_001}
 *   @traces_to{LLRQ_STRNCASECMP_STRNCASECMP_03}
 * - @hlrid{HLRQ_STRNCASECMP_STRNCASECMP_02}: If, without regard to the case of
 *   ASCII letters, the character of @p s1 is less at the first of the first
 *   @p size characters at which two strings differ, @p strncasecmp() shall
 *   return -1.
 *   @traced_from{SRQ_JET_CFG_004, SRQ_JET_LIB_001}
 *   @traces_to{LLRQ_STRNCASECMP_STRNCASECMP_01}
 * - @hlrid{HLRQ_STRNCASECMP_STRNCASECMP_03}: If, without regard to the case of
 *   ASCII letters, the character of @p s1 is greater at the first of the first
 *   @p size characters at which two strings differ, @p strncasecmp() shall
 *   return 1.
 *   @traced_from{SRQ_JET_CFG_004, SRQ_JET_LIB_001}
 *   @traces_to{LLRQ_STRNCASECMP_STRNCASECMP_02}
 *
 * @llr
 * - @llrid{LLRQ_STRNCASECMP_STRNCASECMP_01}: If, at the first index less than
 *   @p size at which the results of @p to_upper() for the characters of @p s1
 *   and @p s2, taken as unsigned bytes, differ, the one of @p s1 is less, and
 *   these results are equal and not 0 at every index before it,
 *   @p strncasecmp() shall return -1.
 *   @traced_from{HLRQ_STRNCASECMP_STRNCASECMP_02}
 * - @llrid{LLRQ_STRNCASECMP_STRNCASECMP_02}: If, at the first index less than
 *   @p size at which these results differ, the one of @p s1 is greater, and
 *   they are equal and not 0 at every index before it, @p strncasecmp() shall
 *   return 1.
 *   @traced_from{HLRQ_STRNCASECMP_STRNCASECMP_03}
 * - @llrid{LLRQ_STRNCASECMP_STRNCASECMP_03}: If these results are equal at
 *   every index less than @p size, or are equal and 0 at an index before the
 *   first index at which they differ, @p strncasecmp() shall return 0.
 *   @traced_from{HLRQ_STRNCASECMP_STRNCASECMP_01}
 *
 * @design
 * 1. Set @p result to @p 0. @llrref{LLRQ_STRNCASECMP_STRNCASECMP_01},
 *    @llrref{LLRQ_STRNCASECMP_STRNCASECMP_02},
 *    @llrref{LLRQ_STRNCASECMP_STRNCASECMP_03}
 * 2. Set @p i to @p{0U}. @llrref{LLRQ_STRNCASECMP_STRNCASECMP_01},
 *    @llrref{LLRQ_STRNCASECMP_STRNCASECMP_02},
 *    @llrref{LLRQ_STRNCASECMP_STRNCASECMP_03}
 * 3. Set @p done to @p false. @llrref{LLRQ_STRNCASECMP_STRNCASECMP_01},
 *    @llrref{LLRQ_STRNCASECMP_STRNCASECMP_02},
 *    @llrref{LLRQ_STRNCASECMP_STRNCASECMP_03}
 * 4. While @p done is false and @p i is less than @p{size}:
 *    @llrref{LLRQ_STRNCASECMP_STRNCASECMP_01},
 *    @llrref{LLRQ_STRNCASECMP_STRNCASECMP_02},
 *    @llrref{LLRQ_STRNCASECMP_STRNCASECMP_03}
 *    1. Set @p c1 to @p{(uint8_t) to_upper(s1[i])}.
 *    2. Set @p c2 to @p{(uint8_t) to_upper(s2[i])}.
 *    3. If @p c1 is not equal to @p{c2}:
 *       @llrref{LLRQ_STRNCASECMP_STRNCASECMP_01},
 *       @llrref{LLRQ_STRNCASECMP_STRNCASECMP_02}
 *       1. If @p c1 is less than @p c2:
 *          1. Set @p result to @p -1.
 *       2. Otherwise:
 *          1. Set @p result to @p 1.
 *       3. Set @p done to @p true.
 *    4. Otherwise, if @p c1 is equal to @p{0U}:
 *       @llrref{LLRQ_STRNCASECMP_STRNCASECMP_03}
 *       1. Set @p done to @p true.
 *    5. Otherwise: @llrref{LLRQ_STRNCASECMP_STRNCASECMP_01},
 *       @llrref{LLRQ_STRNCASECMP_STRNCASECMP_02},
 *       @llrref{LLRQ_STRNCASECMP_STRNCASECMP_03}
 *       1. Increment @p i.
 * 5. Return @p result. @llrref{LLRQ_STRNCASECMP_STRNCASECMP_01},
 *    @llrref{LLRQ_STRNCASECMP_STRNCASECMP_02},
 *    @llrref{LLRQ_STRNCASECMP_STRNCASECMP_03}
 *
 * @calls
 * - to_upper()
 */
/*
 * MISRA C:2025 Dir 1.2 deviation: __attribute__((weak)) is a GNU extension;
 * it lets a board or a configuration provide its own implementation.
 */
__attribute__ ((weak))
int strncasecmp(const char *s1, const char *s2, size_t size)
{
    signed int result = 0;
    size_t i = 0U;
    bool done = false;

    while ((!done) && (i < size)) {
        uint8_t c1 = (uint8_t) to_upper(s1[i]);
        uint8_t c2 = (uint8_t) to_upper(s2[i]);

        if (c1 != c2) {
            if (c1 < c2) {
                result = -1;
            } else {
                result = 1;
            }
            done = true;
        } else if (c1 == 0U) {
            done = true; // Both strings end here.
        } else {
            i++;
        }
    }
    return result;
}
#endif
