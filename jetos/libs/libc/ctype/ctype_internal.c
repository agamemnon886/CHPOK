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
 * Modified by Kirill Brazhnikov, 2026-11-02: MISRA C:2025: braces around
 * all if/else/loop bodies; internal linkage for file-local definitions;
 * the classification functions return 1 or 0.
 *
 * Modified by Kirill Brazhnikov, 2026-11-03: MISRA C:2025: #include
 * directives come before the code; deviations are documented where a
 * guideline can't be followed. Long lines are wrapped at 80 columns.
 *
 * Modified by Kirill Brazhnikov, 2026-11-08: Doxygen headers for the file
 * and its functions.
 *
 * Modified by Kirill Brazhnikov, 2026-11-13: the macro GET_CTYPE_CLASS is moved
 * to ctype_internal.h.
 *
 * Modified by Kirill Brazhnikov, 2026-12-05: the Doxygen comments are written
 * with the commands of misc/docs/Doxyfile.common (README.md, "Commands"):
 * code as @p, the tables as @table and @row (@params_macro and @d for
 * macros), the trace lists as @traced_from and @traces_to, the names in
 * @funcname, @typename, @macroname and @calls without backticks.
 *
 * Modified by Kirill Brazhnikov, 2026-12-07: the functions read the tables
 * of the C locale directly (__libc_ctype_*, no longer through the pointers
 * ctype_table_*), and only for the arguments from -1 (EOF) to 255: for any
 * other value the classification functions return 0, and tolower() and
 * toupper() return the argument, instead of reading outside the tables.
 * The functions have requirements and design links.
 *
 * Modified by Kirill Brazhnikov, 2026-12-10: the steps of the design use
 * the phrases of README.md ("is greater than or equal to", "is less than
 * or equal to", "and return its result").
 *
 * Modified by Kirill Brazhnikov, 2026-12-27: the comments use the present names
 * of the libraries.
 */

/**
 * @file
 * <ctype.h> of libc: the character classes and case conversions, from
 * the tables of the C locale, the only locale (ctype_tables_c.c).
 */

#include <ctype.h>
#include <stdint.h>
#include "ctype_internal.h"
#include "ctype_tables_c.h"

/**
 * @funcname class_is
 *
 * @description
 * Tells whether the bits that a mask selects in the class of a character are
 * equal to a value: the work of the classification functions. The table of the
 * classes has an entry for each argument from -1 (@p{EOF}) to 255, @p{EOF}
 * first; any other argument is in no class.
 *
 * @params
 * @table
 * @row{c, int, [in] The character: an @p{unsigned char} value or @p{EOF}, or
 *   any other value.}
 * @row{mask, uint8_t, [in] The bits of the class to compare.}
 * @row{value, uint8_t, [in] The value that they must have.}
 * @endtable
 *
 * @return 1 if they have it, 0 if they don't or if c is outside
 * -1 to 255.
 *
 * @globals
 * @table
 * @row{__libc_ctype_class_C, const uint8_t[CTYPE_TABLE_SIZE], The classes of
 *   each character of the C locale, @p{EOF} first}
 * @endtable
 *
 * @locals
 * @table
 * @row{result, int, The value to return}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_CTYPE_INTERNAL_CLASS_IS_01}: If @p c is from -1 to 255 and
 *   the bits that @p mask selects in the class of @p c are equal to @p value,
 *   @p class_is() shall return @p 1.
 *   @traced_from{SRQ_LIBC_CTYPE_015}
 *   @traces_to{LLRQ_LIBC_CTYPE_INTERNAL_CLASS_IS_01}
 * - @hlrid{HLRQ_LIBC_CTYPE_INTERNAL_CLASS_IS_02}: If @p c is from -1 to 255 and
 *   the bits that @p mask selects in the class of @p c differ from @p value,
 *   @p class_is() shall return @p 0.
 *   @traced_from{SRQ_LIBC_CTYPE_015}
 *   @traces_to{LLRQ_LIBC_CTYPE_INTERNAL_CLASS_IS_02}
 * - @hlrid{HLRQ_LIBC_CTYPE_INTERNAL_CLASS_IS_03}: If @p c is less than -1 or
 *   greater than 255, @p class_is() shall return @p 0.
 *   @traced_from{SRQ_LIBC_CTYPE_015}
 *   @traces_to{LLRQ_LIBC_CTYPE_INTERNAL_CLASS_IS_03}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_CTYPE_INTERNAL_CLASS_IS_01}: If @p c is not less than
 *   @p{CTYPE_ARG_MIN} and is not greater than @p{CTYPE_ARG_MAX}, and
 *   @p{__libc_ctype_class_C[c + 1] & mask} is equal to @p value, @p class_is()
 *   shall return @p 1.
 *   @traced_from{HLRQ_LIBC_CTYPE_INTERNAL_CLASS_IS_01}
 * - @llrid{LLRQ_LIBC_CTYPE_INTERNAL_CLASS_IS_02}: If @p c is not less than
 *   @p{CTYPE_ARG_MIN} and is not greater than @p{CTYPE_ARG_MAX}, and
 *   @p{__libc_ctype_class_C[c + 1] & mask} is not equal to @p value,
 *   @p class_is() shall return @p 0.
 *   @traced_from{HLRQ_LIBC_CTYPE_INTERNAL_CLASS_IS_02}
 * - @llrid{LLRQ_LIBC_CTYPE_INTERNAL_CLASS_IS_03}: If @p c is less than
 *   @p{CTYPE_ARG_MIN} or greater than @p{CTYPE_ARG_MAX}, @p class_is() shall
 *   return @p 0.
 *   @traced_from{HLRQ_LIBC_CTYPE_INTERNAL_CLASS_IS_03}
 *
 * @design
 * 1. Set @p result to @p 0. @llrref{LLRQ_LIBC_CTYPE_INTERNAL_CLASS_IS_02},
 *    @llrref{LLRQ_LIBC_CTYPE_INTERNAL_CLASS_IS_03}
 * 2. If @p c is greater than or equal to @p{CTYPE_ARG_MIN} and @p c is less
 *    than or equal to @p{CTYPE_ARG_MAX}:
 *    @llrref{LLRQ_LIBC_CTYPE_INTERNAL_CLASS_IS_01},
 *    @llrref{LLRQ_LIBC_CTYPE_INTERNAL_CLASS_IS_02}
 *    1. If @p{__libc_ctype_class_C[c + 1] & mask} is equal to @p value:
 *       @llrref{LLRQ_LIBC_CTYPE_INTERNAL_CLASS_IS_01}
 *       1. Set @p result to @p 1.
 * 3. Return @p result. @llrref{LLRQ_LIBC_CTYPE_INTERNAL_CLASS_IS_01},
 *    @llrref{LLRQ_LIBC_CTYPE_INTERNAL_CLASS_IS_02},
 *    @llrref{LLRQ_LIBC_CTYPE_INTERNAL_CLASS_IS_03}
 *
 * @calls
 * None.
 */
static int class_is(int c, uint8_t mask, uint8_t value)
{
    int result = 0;

    if ((c >= CTYPE_ARG_MIN) && (c <= CTYPE_ARG_MAX))
    {
        if ((__libc_ctype_class_C[c + 1] & mask) == value)
        {
            result = 1;
        }
    }
    return result;
}

/**
 * @funcname isalnum
 *
 * @description
 * Tells whether a character is a letter or a decimal digit (C standard).
 *
 * @params
 * @table
 * @row{c, int, [in] The character: an @p{unsigned char} value or @p{EOF} (any
 *   other value is in no class).}
 * @endtable
 *
 * @return 1 if it is, 0 if it is not.
 *
 * @globals
 * None.
 *
 * @locals
 * None.
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_CTYPE_INTERNAL_ISALNUM_01}: If @p c is one of the values
 *   @p{0x30} to @p{0x39}, @p{0x41} to @p{0x5a} and @p{0x61} to @p{0x7a} (the
 *   characters @p{'0'} to @p{'9'}, @p{'A'} to @p{'Z'} and @p{'a'} to @p{'z'}),
 *   @p isalnum() shall return @p 1.
 *   @traced_from{SRQ_LIBC_CTYPE_001, SRQ_LIBC_CTYPE_015}
 *   @traces_to{LLRQ_LIBC_CTYPE_INTERNAL_ISALNUM_01}
 * - @hlrid{HLRQ_LIBC_CTYPE_INTERNAL_ISALNUM_02}: If @p c is none of the values
 *   @p{0x30} to @p{0x39}, @p{0x41} to @p{0x5a} and @p{0x61} to @p{0x7a}
 *   (@p{EOF}, the values from 128 to 255 and the values outside -1 to 255
 *   included), @p isalnum() shall return @p 0.
 *   @traced_from{SRQ_LIBC_CTYPE_001, SRQ_LIBC_CTYPE_015}
 *   @traces_to{LLRQ_LIBC_CTYPE_INTERNAL_ISALNUM_01}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_CTYPE_INTERNAL_ISALNUM_01}: @p isalnum() shall return the
 *   result of one call of @p class_is() with @p c, @p{CTB_ALNUM} and
 *   @p{CTB_ALNUM}.
 *   @traced_from{HLRQ_LIBC_CTYPE_INTERNAL_ISALNUM_01,
 *     HLRQ_LIBC_CTYPE_INTERNAL_ISALNUM_02}
 *
 * @design
 * 1. Call @p class_is() with the arguments @p c, @p{CTB_ALNUM} and
 *    @p{CTB_ALNUM}, and return its result.
 *    @llrref{LLRQ_LIBC_CTYPE_INTERNAL_ISALNUM_01}
 *
 * @calls
 * - class_is()
 */
int isalnum(int c)
{
    return class_is(c, CTB_ALNUM, CTB_ALNUM);
}

/**
 * @funcname isalpha
 *
 * @description
 * Tells whether a character is a letter (C standard).
 *
 * @params
 * @table
 * @row{c, int, [in] The character: an @p{unsigned char} value or @p{EOF} (any
 *   other value is in no class).}
 * @endtable
 *
 * @return 1 if it is, 0 if it is not.
 *
 * @globals
 * None.
 *
 * @locals
 * None.
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_CTYPE_INTERNAL_ISALPHA_01}: If @p c is one of the values
 *   @p{0x41} to @p{0x5a} and @p{0x61} to @p{0x7a} (the letters @p{'A'} to
 *   @p{'Z'} and @p{'a'} to @p{'z'}), @p isalpha() shall return @p 1.
 *   @traced_from{SRQ_LIBC_CTYPE_002, SRQ_LIBC_CTYPE_015}
 *   @traces_to{LLRQ_LIBC_CTYPE_INTERNAL_ISALPHA_01}
 * - @hlrid{HLRQ_LIBC_CTYPE_INTERNAL_ISALPHA_02}: If @p c is none of the values
 *   @p{0x41} to @p{0x5a} and @p{0x61} to @p{0x7a} (@p{EOF}, the values from 128
 *   to 255 and the values outside -1 to 255 included), @p isalpha() shall
 *   return @p 0.
 *   @traced_from{SRQ_LIBC_CTYPE_002, SRQ_LIBC_CTYPE_015}
 *   @traces_to{LLRQ_LIBC_CTYPE_INTERNAL_ISALPHA_01}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_CTYPE_INTERNAL_ISALPHA_01}: @p isalpha() shall return the
 *   result of one call of @p class_is() with @p c,
 *   @p{CTB_ALNUM | CTB_ALPHA_OR_BLANK} and @p{CTB_ALNUM | CTB_ALPHA_OR_BLANK}.
 *   @traced_from{HLRQ_LIBC_CTYPE_INTERNAL_ISALPHA_01,
 *     HLRQ_LIBC_CTYPE_INTERNAL_ISALPHA_02}
 *
 * @design
 * 1. Call @p class_is() with the arguments @p c,
 *    @p{CTB_ALNUM | CTB_ALPHA_OR_BLANK} and @p{CTB_ALNUM | CTB_ALPHA_OR_BLANK},
 *    and return its result. @llrref{LLRQ_LIBC_CTYPE_INTERNAL_ISALPHA_01}
 *
 * @calls
 * - class_is()
 */
int isalpha(int c)
{
    return class_is(c, CTB_ALNUM | CTB_ALPHA_OR_BLANK,
                    CTB_ALNUM | CTB_ALPHA_OR_BLANK);
}

/**
 * @funcname isblank
 *
 * @description
 * Tells whether a character is blank: a space or a horizontal tab (C standard).
 *
 * @params
 * @table
 * @row{c, int, [in] The character: an @p{unsigned char} value or @p{EOF} (any
 *   other value is in no class).}
 * @endtable
 *
 * @return 1 if it is, 0 if it is not.
 *
 * @globals
 * None.
 *
 * @locals
 * None.
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_CTYPE_INTERNAL_ISBLANK_01}: If @p c is one of the values
 *   @p{0x09} and @p{0x20} (the horizontal tab and the space), @p isblank()
 *   shall return @p 1.
 *   @traced_from{SRQ_LIBC_CTYPE_003, SRQ_LIBC_CTYPE_015}
 *   @traces_to{LLRQ_LIBC_CTYPE_INTERNAL_ISBLANK_01}
 * - @hlrid{HLRQ_LIBC_CTYPE_INTERNAL_ISBLANK_02}: If @p c is none of the values
 *   @p{0x09} and @p{0x20} (@p{EOF}, the values from 128 to 255 and the values
 *   outside -1 to 255 included), @p isblank() shall return @p 0.
 *   @traced_from{SRQ_LIBC_CTYPE_003, SRQ_LIBC_CTYPE_015}
 *   @traces_to{LLRQ_LIBC_CTYPE_INTERNAL_ISBLANK_01}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_CTYPE_INTERNAL_ISBLANK_01}: @p isblank() shall return the
 *   result of one call of @p class_is() with @p c,
 *   @p{CTB_ALNUM | CTB_ALPHA_OR_BLANK} and @p{CTB_ALPHA_OR_BLANK}.
 *   @traced_from{HLRQ_LIBC_CTYPE_INTERNAL_ISBLANK_01,
 *     HLRQ_LIBC_CTYPE_INTERNAL_ISBLANK_02}
 *
 * @design
 * 1. Call @p class_is() with the arguments @p c,
 *    @p{CTB_ALNUM | CTB_ALPHA_OR_BLANK} and @p{CTB_ALPHA_OR_BLANK}, and return
 *    its result. @llrref{LLRQ_LIBC_CTYPE_INTERNAL_ISBLANK_01}
 *
 * @calls
 * - class_is()
 */
int isblank(int c)
{
    return class_is(c, CTB_ALNUM | CTB_ALPHA_OR_BLANK, CTB_ALPHA_OR_BLANK);
}

/**
 * @funcname iscntrl
 *
 * @description
 * Tells whether a character is a control character (C standard).
 *
 * @params
 * @table
 * @row{c, int, [in] The character: an @p{unsigned char} value or @p{EOF} (any
 *   other value is in no class).}
 * @endtable
 *
 * @return 1 if it is, 0 if it is not.
 *
 * @globals
 * None.
 *
 * @locals
 * None.
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_CTYPE_INTERNAL_ISCNTRL_01}: If @p c is one of the values
 *   @p{0x00} to @p{0x1f} and @p{0x7f} (the control characters, DEL included),
 *   @p iscntrl() shall return @p 1.
 *   @traced_from{SRQ_LIBC_CTYPE_004, SRQ_LIBC_CTYPE_015}
 *   @traces_to{LLRQ_LIBC_CTYPE_INTERNAL_ISCNTRL_01}
 * - @hlrid{HLRQ_LIBC_CTYPE_INTERNAL_ISCNTRL_02}: If @p c is none of the values
 *   @p{0x00} to @p{0x1f} and @p{0x7f} (@p{EOF}, the values from 128 to 255 and
 *   the values outside -1 to 255 included), @p iscntrl() shall return @p 0.
 *   @traced_from{SRQ_LIBC_CTYPE_004, SRQ_LIBC_CTYPE_015}
 *   @traces_to{LLRQ_LIBC_CTYPE_INTERNAL_ISCNTRL_01}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_CTYPE_INTERNAL_ISCNTRL_01}: @p iscntrl() shall return the
 *   result of one call of @p class_is() with @p c,
 *   @p{CTB_ALNUM | CTB_DIGIT_OR_CNTRL} and @p{CTB_DIGIT_OR_CNTRL}.
 *   @traced_from{HLRQ_LIBC_CTYPE_INTERNAL_ISCNTRL_01,
 *     HLRQ_LIBC_CTYPE_INTERNAL_ISCNTRL_02}
 *
 * @design
 * 1. Call @p class_is() with the arguments @p c,
 *    @p{CTB_ALNUM | CTB_DIGIT_OR_CNTRL} and @p{CTB_DIGIT_OR_CNTRL}, and return
 *    its result. @llrref{LLRQ_LIBC_CTYPE_INTERNAL_ISCNTRL_01}
 *
 * @calls
 * - class_is()
 */
int iscntrl(int c)
{
    return class_is(c, CTB_ALNUM | CTB_DIGIT_OR_CNTRL, CTB_DIGIT_OR_CNTRL);
}

/**
 * @funcname isdigit
 *
 * @description
 * Tells whether a character is a decimal digit (C standard).
 *
 * @params
 * @table
 * @row{c, int, [in] The character: an @p{unsigned char} value or @p{EOF} (any
 *   other value is in no class).}
 * @endtable
 *
 * @return 1 if it is, 0 if it is not.
 *
 * @globals
 * None.
 *
 * @locals
 * None.
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_CTYPE_INTERNAL_ISDIGIT_01}: If @p c is one of the values
 *   @p{0x30} to @p{0x39} (the digits @p{'0'} to @p{'9'}), @p isdigit() shall
 *   return @p 1.
 *   @traced_from{SRQ_LIBC_CTYPE_005, SRQ_LIBC_CTYPE_015}
 *   @traces_to{LLRQ_LIBC_CTYPE_INTERNAL_ISDIGIT_01}
 * - @hlrid{HLRQ_LIBC_CTYPE_INTERNAL_ISDIGIT_02}: If @p c is none of the values
 *   @p{0x30} to @p{0x39} (@p{EOF}, the values from 128 to 255 and the values
 *   outside -1 to 255 included), @p isdigit() shall return @p 0.
 *   @traced_from{SRQ_LIBC_CTYPE_005, SRQ_LIBC_CTYPE_015}
 *   @traces_to{LLRQ_LIBC_CTYPE_INTERNAL_ISDIGIT_01}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_CTYPE_INTERNAL_ISDIGIT_01}: @p isdigit() shall return the
 *   result of one call of @p class_is() with @p c,
 *   @p{CTB_ALNUM | CTB_DIGIT_OR_CNTRL} and @p{CTB_ALNUM | CTB_DIGIT_OR_CNTRL}.
 *   @traced_from{HLRQ_LIBC_CTYPE_INTERNAL_ISDIGIT_01,
 *     HLRQ_LIBC_CTYPE_INTERNAL_ISDIGIT_02}
 *
 * @design
 * 1. Call @p class_is() with the arguments @p c,
 *    @p{CTB_ALNUM | CTB_DIGIT_OR_CNTRL} and @p{CTB_ALNUM | CTB_DIGIT_OR_CNTRL},
 *    and return its result. @llrref{LLRQ_LIBC_CTYPE_INTERNAL_ISDIGIT_01}
 *
 * @calls
 * - class_is()
 */
int isdigit(int c)
{
    return class_is(c, CTB_ALNUM | CTB_DIGIT_OR_CNTRL,
                    CTB_ALNUM | CTB_DIGIT_OR_CNTRL);
}

/**
 * @funcname isgraph
 *
 * @description
 * Tells whether a character is printable, other than the space (C standard).
 *
 * @params
 * @table
 * @row{c, int, [in] The character: an @p{unsigned char} value or @p{EOF} (any
 *   other value is in no class).}
 * @endtable
 *
 * @return 1 if it is, 0 if it is not.
 *
 * @globals
 * None.
 *
 * @locals
 * None.
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_CTYPE_INTERNAL_ISGRAPH_01}: If @p c is one of the values
 *   @p{0x21} to @p{0x7e} (the characters @p{'!'} to @p{'~'}), @p isgraph()
 *   shall return @p 1.
 *   @traced_from{SRQ_LIBC_CTYPE_006, SRQ_LIBC_CTYPE_015}
 *   @traces_to{LLRQ_LIBC_CTYPE_INTERNAL_ISGRAPH_01}
 * - @hlrid{HLRQ_LIBC_CTYPE_INTERNAL_ISGRAPH_02}: If @p c is none of the values
 *   @p{0x21} to @p{0x7e} (@p{EOF}, the values from 128 to 255 and the values
 *   outside -1 to 255 included), @p isgraph() shall return @p 0.
 *   @traced_from{SRQ_LIBC_CTYPE_006, SRQ_LIBC_CTYPE_015}
 *   @traces_to{LLRQ_LIBC_CTYPE_INTERNAL_ISGRAPH_01}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_CTYPE_INTERNAL_ISGRAPH_01}: @p isgraph() shall return the
 *   result of one call of @p class_is() with @p c, @p{CTB_GRAPH} and
 *   @p{CTB_GRAPH}.
 *   @traced_from{HLRQ_LIBC_CTYPE_INTERNAL_ISGRAPH_01,
 *     HLRQ_LIBC_CTYPE_INTERNAL_ISGRAPH_02}
 *
 * @design
 * 1. Call @p class_is() with the arguments @p c, @p{CTB_GRAPH} and
 *    @p{CTB_GRAPH}, and return its result.
 *    @llrref{LLRQ_LIBC_CTYPE_INTERNAL_ISGRAPH_01}
 *
 * @calls
 * - class_is()
 */
int isgraph(int c)
{
    return class_is(c, CTB_GRAPH, CTB_GRAPH);
}

/**
 * @funcname islower
 *
 * @description
 * Tells whether a character is a lowercase letter (C standard).
 *
 * @params
 * @table
 * @row{c, int, [in] The character: an @p{unsigned char} value or @p{EOF} (any
 *   other value is in no class).}
 * @endtable
 *
 * @return 1 if it is, 0 if it is not.
 *
 * @globals
 * None.
 *
 * @locals
 * None.
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_CTYPE_INTERNAL_ISLOWER_01}: If @p c is one of the values
 *   @p{0x61} to @p{0x7a} (the letters @p{'a'} to @p{'z'}), @p islower() shall
 *   return @p 1.
 *   @traced_from{SRQ_LIBC_CTYPE_007, SRQ_LIBC_CTYPE_015}
 *   @traces_to{LLRQ_LIBC_CTYPE_INTERNAL_ISLOWER_01}
 * - @hlrid{HLRQ_LIBC_CTYPE_INTERNAL_ISLOWER_02}: If @p c is none of the values
 *   @p{0x61} to @p{0x7a} (@p{EOF}, the values from 128 to 255 and the values
 *   outside -1 to 255 included), @p islower() shall return @p 0.
 *   @traced_from{SRQ_LIBC_CTYPE_007, SRQ_LIBC_CTYPE_015}
 *   @traces_to{LLRQ_LIBC_CTYPE_INTERNAL_ISLOWER_01}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_CTYPE_INTERNAL_ISLOWER_01}: @p islower() shall return the
 *   result of one call of @p class_is() with @p c,
 *   @p{CTB_ALNUM | CTB_LOWER_OR_PUNCT} and @p{CTB_ALNUM | CTB_LOWER_OR_PUNCT}.
 *   @traced_from{HLRQ_LIBC_CTYPE_INTERNAL_ISLOWER_01,
 *     HLRQ_LIBC_CTYPE_INTERNAL_ISLOWER_02}
 *
 * @design
 * 1. Call @p class_is() with the arguments @p c,
 *    @p{CTB_ALNUM | CTB_LOWER_OR_PUNCT} and @p{CTB_ALNUM | CTB_LOWER_OR_PUNCT},
 *    and return its result. @llrref{LLRQ_LIBC_CTYPE_INTERNAL_ISLOWER_01}
 *
 * @calls
 * - class_is()
 */
int islower(int c)
{
    return class_is(c, CTB_ALNUM | CTB_LOWER_OR_PUNCT,
                    CTB_ALNUM | CTB_LOWER_OR_PUNCT);
}

/**
 * @funcname isprint
 *
 * @description
 * Tells whether a character is printable, the space included (C standard).
 *
 * @params
 * @table
 * @row{c, int, [in] The character: an @p{unsigned char} value or @p{EOF} (any
 *   other value is in no class).}
 * @endtable
 *
 * @return 1 if it is, 0 if it is not.
 *
 * @globals
 * None.
 *
 * @locals
 * None.
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_CTYPE_INTERNAL_ISPRINT_01}: If @p c is one of the values
 *   @p{0x20} to @p{0x7e} (the space and the characters @p{'!'} to @p{'~'}),
 *   @p isprint() shall return @p 1.
 *   @traced_from{SRQ_LIBC_CTYPE_008, SRQ_LIBC_CTYPE_015}
 *   @traces_to{LLRQ_LIBC_CTYPE_INTERNAL_ISPRINT_01}
 * - @hlrid{HLRQ_LIBC_CTYPE_INTERNAL_ISPRINT_02}: If @p c is none of the values
 *   @p{0x20} to @p{0x7e} (@p{EOF}, the values from 128 to 255 and the values
 *   outside -1 to 255 included), @p isprint() shall return @p 0.
 *   @traced_from{SRQ_LIBC_CTYPE_008, SRQ_LIBC_CTYPE_015}
 *   @traces_to{LLRQ_LIBC_CTYPE_INTERNAL_ISPRINT_01}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_CTYPE_INTERNAL_ISPRINT_01}: @p isprint() shall return the
 *   result of one call of @p class_is() with @p c, @p{CTB_PRINT} and
 *   @p{CTB_PRINT}.
 *   @traced_from{HLRQ_LIBC_CTYPE_INTERNAL_ISPRINT_01,
 *     HLRQ_LIBC_CTYPE_INTERNAL_ISPRINT_02}
 *
 * @design
 * 1. Call @p class_is() with the arguments @p c, @p{CTB_PRINT} and
 *    @p{CTB_PRINT}, and return its result.
 *    @llrref{LLRQ_LIBC_CTYPE_INTERNAL_ISPRINT_01}
 *
 * @calls
 * - class_is()
 */
int isprint(int c)
{
    return class_is(c, CTB_PRINT, CTB_PRINT);
}

/**
 * @funcname ispunct
 *
 * @description
 * Tells whether a character is a punctuation character: printable, and neither
 * a space nor a letter nor a digit (C standard).
 *
 * @params
 * @table
 * @row{c, int, [in] The character: an @p{unsigned char} value or @p{EOF} (any
 *   other value is in no class).}
 * @endtable
 *
 * @return 1 if it is, 0 if it is not.
 *
 * @globals
 * None.
 *
 * @locals
 * None.
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_CTYPE_INTERNAL_ISPUNCT_01}: If @p c is one of the values
 *   @p{0x21} to @p{0x2f}, @p{0x3a} to @p{0x40}, @p{0x5b} to @p{0x60} and
 *   @p{0x7b} to @p{0x7e} (the printable characters other than the space, the
 *   letters and the digits), @p ispunct() shall return @p 1.
 *   @traced_from{SRQ_LIBC_CTYPE_009, SRQ_LIBC_CTYPE_015}
 *   @traces_to{LLRQ_LIBC_CTYPE_INTERNAL_ISPUNCT_01}
 * - @hlrid{HLRQ_LIBC_CTYPE_INTERNAL_ISPUNCT_02}: If @p c is none of the values
 *   @p{0x21} to @p{0x2f}, @p{0x3a} to @p{0x40}, @p{0x5b} to @p{0x60} and
 *   @p{0x7b} to @p{0x7e} (@p{EOF}, the values from 128 to 255 and the values
 *   outside -1 to 255 included), @p ispunct() shall return @p 0.
 *   @traced_from{SRQ_LIBC_CTYPE_009, SRQ_LIBC_CTYPE_015}
 *   @traces_to{LLRQ_LIBC_CTYPE_INTERNAL_ISPUNCT_01}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_CTYPE_INTERNAL_ISPUNCT_01}: @p ispunct() shall return the
 *   result of one call of @p class_is() with @p c,
 *   @p{CTB_ALNUM | CTB_LOWER_OR_PUNCT} and @p{CTB_LOWER_OR_PUNCT}.
 *   @traced_from{HLRQ_LIBC_CTYPE_INTERNAL_ISPUNCT_01,
 *     HLRQ_LIBC_CTYPE_INTERNAL_ISPUNCT_02}
 *
 * @design
 * 1. Call @p class_is() with the arguments @p c,
 *    @p{CTB_ALNUM | CTB_LOWER_OR_PUNCT} and @p{CTB_LOWER_OR_PUNCT}, and return
 *    its result. @llrref{LLRQ_LIBC_CTYPE_INTERNAL_ISPUNCT_01}
 *
 * @calls
 * - class_is()
 */
int ispunct(int c)
{
    return class_is(c, CTB_ALNUM | CTB_LOWER_OR_PUNCT, CTB_LOWER_OR_PUNCT);
}

/**
 * @funcname isspace
 *
 * @description
 * Tells whether a character is a white-space character (C standard).
 *
 * @params
 * @table
 * @row{c, int, [in] The character: an @p{unsigned char} value or @p{EOF} (any
 *   other value is in no class).}
 * @endtable
 *
 * @return 1 if it is, 0 if it is not.
 *
 * @globals
 * None.
 *
 * @locals
 * None.
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_CTYPE_INTERNAL_ISSPACE_01}: If @p c is one of the values
 *   @p{0x09} to @p{0x0d} and @p{0x20} (the horizontal tab, the newline, the
 *   vertical tab, the form feed, the carriage return and the space),
 *   @p isspace() shall return @p 1.
 *   @traced_from{SRQ_LIBC_CTYPE_010, SRQ_LIBC_CTYPE_015}
 *   @traces_to{LLRQ_LIBC_CTYPE_INTERNAL_ISSPACE_01}
 * - @hlrid{HLRQ_LIBC_CTYPE_INTERNAL_ISSPACE_02}: If @p c is none of the values
 *   @p{0x09} to @p{0x0d} and @p{0x20} (@p{EOF}, the values from 128 to 255 and
 *   the values outside -1 to 255 included), @p isspace() shall return @p 0.
 *   @traced_from{SRQ_LIBC_CTYPE_010, SRQ_LIBC_CTYPE_015}
 *   @traces_to{LLRQ_LIBC_CTYPE_INTERNAL_ISSPACE_01}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_CTYPE_INTERNAL_ISSPACE_01}: @p isspace() shall return the
 *   result of one call of @p class_is() with @p c,
 *   @p{CTB_ALNUM | CTB_UPPER_OR_SPACE} and @p{CTB_UPPER_OR_SPACE}.
 *   @traced_from{HLRQ_LIBC_CTYPE_INTERNAL_ISSPACE_01,
 *     HLRQ_LIBC_CTYPE_INTERNAL_ISSPACE_02}
 *
 * @design
 * 1. Call @p class_is() with the arguments @p c,
 *    @p{CTB_ALNUM | CTB_UPPER_OR_SPACE} and @p{CTB_UPPER_OR_SPACE}, and return
 *    its result. @llrref{LLRQ_LIBC_CTYPE_INTERNAL_ISSPACE_01}
 *
 * @calls
 * - class_is()
 */
int isspace(int c)
{
    return class_is(c, CTB_ALNUM | CTB_UPPER_OR_SPACE, CTB_UPPER_OR_SPACE);
}

/**
 * @funcname isupper
 *
 * @description
 * Tells whether a character is an uppercase letter (C standard).
 *
 * @params
 * @table
 * @row{c, int, [in] The character: an @p{unsigned char} value or @p{EOF} (any
 *   other value is in no class).}
 * @endtable
 *
 * @return 1 if it is, 0 if it is not.
 *
 * @globals
 * None.
 *
 * @locals
 * None.
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_CTYPE_INTERNAL_ISUPPER_01}: If @p c is one of the values
 *   @p{0x41} to @p{0x5a} (the letters @p{'A'} to @p{'Z'}), @p isupper() shall
 *   return @p 1.
 *   @traced_from{SRQ_LIBC_CTYPE_011, SRQ_LIBC_CTYPE_015}
 *   @traces_to{LLRQ_LIBC_CTYPE_INTERNAL_ISUPPER_01}
 * - @hlrid{HLRQ_LIBC_CTYPE_INTERNAL_ISUPPER_02}: If @p c is none of the values
 *   @p{0x41} to @p{0x5a} (@p{EOF}, the values from 128 to 255 and the values
 *   outside -1 to 255 included), @p isupper() shall return @p 0.
 *   @traced_from{SRQ_LIBC_CTYPE_011, SRQ_LIBC_CTYPE_015}
 *   @traces_to{LLRQ_LIBC_CTYPE_INTERNAL_ISUPPER_01}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_CTYPE_INTERNAL_ISUPPER_01}: @p isupper() shall return the
 *   result of one call of @p class_is() with @p c,
 *   @p{CTB_ALNUM | CTB_UPPER_OR_SPACE} and @p{CTB_ALNUM | CTB_UPPER_OR_SPACE}.
 *   @traced_from{HLRQ_LIBC_CTYPE_INTERNAL_ISUPPER_01,
 *     HLRQ_LIBC_CTYPE_INTERNAL_ISUPPER_02}
 *
 * @design
 * 1. Call @p class_is() with the arguments @p c,
 *    @p{CTB_ALNUM | CTB_UPPER_OR_SPACE} and @p{CTB_ALNUM | CTB_UPPER_OR_SPACE},
 *    and return its result. @llrref{LLRQ_LIBC_CTYPE_INTERNAL_ISUPPER_01}
 *
 * @calls
 * - class_is()
 */
int isupper(int c)
{
    return class_is(c, CTB_ALNUM | CTB_UPPER_OR_SPACE,
                    CTB_ALNUM | CTB_UPPER_OR_SPACE);
}

/**
 * @funcname isxdigit
 *
 * @description
 * Tells whether a character is a hexadecimal digit (C standard).
 *
 * @params
 * @table
 * @row{c, int, [in] The character: an @p{unsigned char} value or @p{EOF} (any
 *   other value is in no class).}
 * @endtable
 *
 * @return 1 if it is, 0 if it is not.
 *
 * @globals
 * None.
 *
 * @locals
 * None.
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_CTYPE_INTERNAL_ISXDIGIT_01}: If @p c is one of the values
 *   @p{0x30} to @p{0x39}, @p{0x41} to @p{0x46} and @p{0x61} to @p{0x66} (the
 *   characters @p{'0'} to @p{'9'}, @p{'A'} to @p{'F'} and @p{'a'} to @p{'f'}),
 *   @p isxdigit() shall return @p 1.
 *   @traced_from{SRQ_LIBC_CTYPE_012, SRQ_LIBC_CTYPE_015}
 *   @traces_to{LLRQ_LIBC_CTYPE_INTERNAL_ISXDIGIT_01}
 * - @hlrid{HLRQ_LIBC_CTYPE_INTERNAL_ISXDIGIT_02}: If @p c is none of the values
 *   @p{0x30} to @p{0x39}, @p{0x41} to @p{0x46} and @p{0x61} to @p{0x66}
 *   (@p{EOF}, the values from 128 to 255 and the values outside -1 to 255
 *   included), @p isxdigit() shall return @p 0.
 *   @traced_from{SRQ_LIBC_CTYPE_012, SRQ_LIBC_CTYPE_015}
 *   @traces_to{LLRQ_LIBC_CTYPE_INTERNAL_ISXDIGIT_01}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_CTYPE_INTERNAL_ISXDIGIT_01}: @p isxdigit() shall return
 *   the result of one call of @p class_is() with @p c, @p{CTB_XDIGIT} and
 *   @p{CTB_XDIGIT}.
 *   @traced_from{HLRQ_LIBC_CTYPE_INTERNAL_ISXDIGIT_01,
 *     HLRQ_LIBC_CTYPE_INTERNAL_ISXDIGIT_02}
 *
 * @design
 * 1. Call @p class_is() with the arguments @p c, @p{CTB_XDIGIT} and
 *    @p{CTB_XDIGIT}, and return its result.
 *    @llrref{LLRQ_LIBC_CTYPE_INTERNAL_ISXDIGIT_01}
 *
 * @calls
 * - class_is()
 */
int isxdigit(int c)
{
    return class_is(c, CTB_XDIGIT, CTB_XDIGIT);
}

/**
 * @funcname tolower
 *
 * @description
 * Converts a character to lower case (C standard): an uppercase letter to the
 * corresponding lowercase letter; any other value is returned as it is.
 *
 * @params
 * @table
 * @row{c, int, [in] The character: an @p{unsigned char} value or @p{EOF} (any
 *   other value is returned as it is).}
 * @endtable
 *
 * @return The lowercase letter, or c.
 *
 * @globals
 * @table
 * @row{__libc_ctype_lower_C, const int[CTYPE_TABLE_SIZE], The lower case of
 *   each character of the C locale, @p{EOF} first}
 * @endtable
 *
 * @locals
 * @table
 * @row{result, int, The value to return}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_CTYPE_INTERNAL_TOLOWER_01}: If @p c is one of the values
 *   @p{0x41} to @p{0x5a} (the uppercase letters @p{'A'} to @p{'Z'}),
 *   @p tolower() shall return @p c plus 32, the corresponding lowercase letter.
 *   @traced_from{SRQ_LIBC_CTYPE_013, SRQ_LIBC_CTYPE_015}
 *   @traces_to{LLRQ_LIBC_CTYPE_INTERNAL_TOLOWER_01}
 * - @hlrid{HLRQ_LIBC_CTYPE_INTERNAL_TOLOWER_02}: If @p c is none of the values
 *   @p{0x41} to @p{0x5a} (@p{EOF}, the values from 128 to 255 and the values
 *   outside -1 to 255 included), @p tolower() shall return @p c.
 *   @traced_from{SRQ_LIBC_CTYPE_013, SRQ_LIBC_CTYPE_015}
 *   @traces_to{LLRQ_LIBC_CTYPE_INTERNAL_TOLOWER_01,
 *     LLRQ_LIBC_CTYPE_INTERNAL_TOLOWER_02}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_CTYPE_INTERNAL_TOLOWER_01}: If @p c is not less than
 *   @p{CTYPE_ARG_MIN} and is not greater than @p{CTYPE_ARG_MAX}, @p tolower()
 *   shall return @p{__libc_ctype_lower_C[c + 1]}.
 *   @traced_from{HLRQ_LIBC_CTYPE_INTERNAL_TOLOWER_01,
 *     HLRQ_LIBC_CTYPE_INTERNAL_TOLOWER_02}
 * - @llrid{LLRQ_LIBC_CTYPE_INTERNAL_TOLOWER_02}: If @p c is less than
 *   @p{CTYPE_ARG_MIN} or greater than @p{CTYPE_ARG_MAX}, @p tolower() shall
 *   return @p c.
 *   @traced_from{HLRQ_LIBC_CTYPE_INTERNAL_TOLOWER_02}
 *
 * @design
 * 1. Set @p result to @p c. @llrref{LLRQ_LIBC_CTYPE_INTERNAL_TOLOWER_02}
 * 2. If @p c is greater than or equal to @p{CTYPE_ARG_MIN} and @p c is less
 *    than or equal to @p{CTYPE_ARG_MAX}:
 *    @llrref{LLRQ_LIBC_CTYPE_INTERNAL_TOLOWER_01}
 *    1. Set @p result to @p{__libc_ctype_lower_C[c + 1]}.
 * 3. Return @p result. @llrref{LLRQ_LIBC_CTYPE_INTERNAL_TOLOWER_01},
 *    @llrref{LLRQ_LIBC_CTYPE_INTERNAL_TOLOWER_02}
 *
 * @calls
 * None.
 */
int tolower(int c)
{
    int result = c;

    if ((c >= CTYPE_ARG_MIN) && (c <= CTYPE_ARG_MAX))
    {
        result = __libc_ctype_lower_C[c + 1];
    }
    return result;
}

/**
 * @funcname toupper
 *
 * @description
 * Converts a character to upper case (C standard): an lowercase letter to the
 * corresponding uppercase letter; any other value is returned as it is.
 *
 * @params
 * @table
 * @row{c, int, [in] The character: an @p{unsigned char} value or @p{EOF} (any
 *   other value is returned as it is).}
 * @endtable
 *
 * @return The uppercase letter, or c.
 *
 * @globals
 * @table
 * @row{__libc_ctype_upper_C, const int[CTYPE_TABLE_SIZE], The upper case of
 *   each character of the C locale, @p{EOF} first}
 * @endtable
 *
 * @locals
 * @table
 * @row{result, int, The value to return}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_CTYPE_INTERNAL_TOUPPER_01}: If @p c is one of the values
 *   @p{0x61} to @p{0x7a} (the lowercase letters @p{'a'} to @p{'z'}),
 *   @p toupper() shall return @p c minus 32, the corresponding uppercase
 *   letter.
 *   @traced_from{SRQ_LIBC_CTYPE_014, SRQ_LIBC_CTYPE_015}
 *   @traces_to{LLRQ_LIBC_CTYPE_INTERNAL_TOUPPER_01}
 * - @hlrid{HLRQ_LIBC_CTYPE_INTERNAL_TOUPPER_02}: If @p c is none of the values
 *   @p{0x61} to @p{0x7a} (@p{EOF}, the values from 128 to 255 and the values
 *   outside -1 to 255 included), @p toupper() shall return @p c.
 *   @traced_from{SRQ_LIBC_CTYPE_014, SRQ_LIBC_CTYPE_015}
 *   @traces_to{LLRQ_LIBC_CTYPE_INTERNAL_TOUPPER_01,
 *     LLRQ_LIBC_CTYPE_INTERNAL_TOUPPER_02}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_CTYPE_INTERNAL_TOUPPER_01}: If @p c is not less than
 *   @p{CTYPE_ARG_MIN} and is not greater than @p{CTYPE_ARG_MAX}, @p toupper()
 *   shall return @p{__libc_ctype_upper_C[c + 1]}.
 *   @traced_from{HLRQ_LIBC_CTYPE_INTERNAL_TOUPPER_01,
 *     HLRQ_LIBC_CTYPE_INTERNAL_TOUPPER_02}
 * - @llrid{LLRQ_LIBC_CTYPE_INTERNAL_TOUPPER_02}: If @p c is less than
 *   @p{CTYPE_ARG_MIN} or greater than @p{CTYPE_ARG_MAX}, @p toupper() shall
 *   return @p c.
 *   @traced_from{HLRQ_LIBC_CTYPE_INTERNAL_TOUPPER_02}
 *
 * @design
 * 1. Set @p result to @p c. @llrref{LLRQ_LIBC_CTYPE_INTERNAL_TOUPPER_02}
 * 2. If @p c is greater than or equal to @p{CTYPE_ARG_MIN} and @p c is less
 *    than or equal to @p{CTYPE_ARG_MAX}:
 *    @llrref{LLRQ_LIBC_CTYPE_INTERNAL_TOUPPER_01}
 *    1. Set @p result to @p{__libc_ctype_upper_C[c + 1]}.
 * 3. Return @p result. @llrref{LLRQ_LIBC_CTYPE_INTERNAL_TOUPPER_01},
 *    @llrref{LLRQ_LIBC_CTYPE_INTERNAL_TOUPPER_02}
 *
 * @calls
 * None.
 */
int toupper(int c)
{
    int result = c;

    if ((c >= CTYPE_ARG_MIN) && (c <= CTYPE_ARG_MAX))
    {
        result = __libc_ctype_upper_C[c + 1];
    }
    return result;
}
