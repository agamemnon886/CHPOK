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
 * Modified by Kirill Brazhnikov, 2026-11-02: MISRA C:2025: an include
 * guard is added; U suffixes for unsigned constants; the class bits are
 * unsigned.
 *
 * Modified by Kirill Brazhnikov, 2026-11-13: the macro GET_CTYPE_CLASS is moved
 * here from libpok/libc/ctype/ctype_internal.c.
 *
 * Modified by Kirill Brazhnikov, 2026-12-05: the Doxygen comments are written
 * with the commands of misc/docs/Doxyfile.common (README.md, "Commands"):
 * code as @p, the tables as @table and @row (@params_macro and @d for
 * macros), the trace lists as @traced_from and @traces_to, the names in
 * @funcname, @typename, @macroname and @calls without backticks.
 *
 * Modified by Kirill Brazhnikov, 2026-12-07: the pointers to the tables and
 * GET_CTYPE_CLASS are removed (the functions read the tables of the C locale,
 * the only one, directly); CTYPE_ARG_MIN and CTYPE_ARG_MAX give the range of
 * the arguments that the tables have an entry for.
 *
 * Modified by Kirill Brazhnikov, 2026-12-26: the kinds of characters have names
 * (CTC_...), which the table of the classes is written with.
 */


#ifndef LIBJET_CTYPE_INTERNAL_H
#define LIBJET_CTYPE_INTERNAL_H

/* Way for storing information about characters classification. */

/**
 * @macroname CTYPE_TABLE_SIZE
 *
 * @description
 * According to C99, only ints transformed into 'unsigned char' or EOF should be
 * classified.
 *
 * 256(unsigned char) + 1(EOF) = 257(total).
 */
#define CTYPE_TABLE_SIZE 257

/**
 * @macroname CTYPE_ARG_MIN
 *
 * @description
 * The smallest argument of the functions of @p{<ctype.h>} that the tables
 * have an entry for: @p{EOF} (-1), whose entry is the first of each table.
 */
#define CTYPE_ARG_MIN (-1)

/**
 * @macroname CTYPE_ARG_MAX
 *
 * @description
 * The largest argument of the functions of @p{<ctype.h>} that the tables
 * have an entry for: 255, the largest value of an @p{unsigned char}.
 */
#define CTYPE_ARG_MAX 255

/* 
 * In total, there are 12 character classes:
 * 
 * 1)  upper
 * 2)  lower
 * 3)  alpha
 * 4)  digit
 * 5)  xdigit
 * 6)  space
 * 7)  print
 * 8)  graph
 * 9)  blank
 * 10) cntrl
 * 11) punct
 * 12) alnum
 * 
 * Using bit-per class doesn't fit into byte(8 bit) of information about
 * single character.
 * 
 * We use "packaging" for reduce number of bits:
 * 
 * 0. Assumption (does not directly follow from C99):
 *   "digit" cannot be "cntrl".
 * 
 * 1. According to C99, "alnum" can be neither "space" nor "punct".
 * 
 * 2. According to C99, "blank" is subclass of "space", so "alnum" cannot
 * be "blank".
 * 
 * 3. According to C99, "alpha" cannot be "cntrl".
 * 
 * 4. According to C99, "alnum" is combination of "alpha" and "digit". As
 * "alpha" cannot be "cntrl" (p.3), "digit" cannot be "cntrl" (p. 0), then
 * "alnum" cannot be "cntrl".
 * 
 * 5. According to C99, "alnum" includes "upper", "lower", "alpha", "digit".
 *
 * So 9 classes noted above may be encoded into 5 bits:
 *  - bit_alnum
 *  - bit_upper_or_space (depended from bit_alnum)
 *  - bit_lower_or_punct (depended from bit_alnum)
 *  - bit_alpha_or_blank (depended from bit_alnum)
 *  - bit_digit_or_control (depended from bit_alnum)
 * 
 * Using some other assumptions about digit, xdigit and alpha,
 * number of bits may be reduced futher.
 */

/**
 * @name Character class bits
 * The bits of the classification of a character (@p{__libc_ctype_class_C}):
 * the 12 classes of C99 packed into 8 bits, as explained in the comment above.
 * @{
 */

/**
 * @macroname CTB_ALNUM
 *
 * @description
 * The class bit "alnum".
 */
#define CTB_ALNUM 1U

/**
 * @macroname CTB_UPPER_OR_SPACE
 *
 * @description
 * The class bit "upper" with CTB_ALNUM, "space" without it.
 */
#define CTB_UPPER_OR_SPACE 2U

/**
 * @macroname CTB_LOWER_OR_PUNCT
 *
 * @description
 * The class bit "lower" with CTB_ALNUM, "punct" without it.
 */
#define CTB_LOWER_OR_PUNCT 4U

/**
 * @macroname CTB_ALPHA_OR_BLANK
 *
 * @description
 * The class bit "alpha" with CTB_ALNUM, "blank" without it.
 */
#define CTB_ALPHA_OR_BLANK 8U

/**
 * @macroname CTB_DIGIT_OR_CNTRL
 *
 * @description
 * The class bit "digit" with CTB_ALNUM, "cntrl" without it.
 */
#define CTB_DIGIT_OR_CNTRL 16U

/**
 * @macroname CTB_PRINT
 *
 * @description
 * The class bit "print".
 */
#define CTB_PRINT 32U

/**
 * @macroname CTB_GRAPH
 *
 * @description
 * The class bit "graph".
 */
#define CTB_GRAPH 64U

/**
 * @macroname CTB_XDIGIT
 *
 * @description
 * The class bit "xdigit".
 */
#define CTB_XDIGIT 128U

/** @} */

/**
 * @name Kinds of characters
 * The classes that a character of the C locale has, as the bits above: the
 * table of the classes (@p{__libc_ctype_class_C}) is written with these names.
 * @{
 */

/**
 * @macroname CTC_NONE
 *
 * @description
 * A character in no class: every value from 128 to 255, and @p{EOF}.
 */
#define CTC_NONE 0U

/**
 * @macroname CTC_CNTRL
 *
 * @description
 * A control character that is no white space: "cntrl".
 */
#define CTC_CNTRL CTB_DIGIT_OR_CNTRL

/**
 * @macroname CTC_CNTRL_SPACE
 *
 * @description
 * A control character that is white space, but no blank (new line, vertical
 * tab, form feed, carriage return): "cntrl" and "space".
 */
#define CTC_CNTRL_SPACE (CTC_CNTRL | CTB_UPPER_OR_SPACE)

/**
 * @macroname CTC_TAB
 *
 * @description
 * The horizontal tab: "cntrl", "space" and "blank".
 */
#define CTC_TAB (CTC_CNTRL_SPACE | CTB_ALPHA_OR_BLANK)

/**
 * @macroname CTC_SPACE
 *
 * @description
 * The space: "print", "space" and "blank".
 */
#define CTC_SPACE (CTB_PRINT | CTB_UPPER_OR_SPACE | CTB_ALPHA_OR_BLANK)

/**
 * @macroname CTC_PUNCT
 *
 * @description
 * A punctuation character: "print", "graph" and "punct".
 */
#define CTC_PUNCT (CTB_PRINT | CTB_GRAPH | CTB_LOWER_OR_PUNCT)

/**
 * @macroname CTC_DIGIT
 *
 * @description
 * A decimal digit: "print", "graph", "alnum", "digit" and "xdigit".
 */
#define CTC_DIGIT (CTB_PRINT | CTB_GRAPH | CTB_ALNUM | CTB_DIGIT_OR_CNTRL | \
                   CTB_XDIGIT)

/**
 * @macroname CTC_UPPER
 *
 * @description
 * An upper-case letter that is no hexadecimal digit (G to Z): "print", "graph",
 * "alnum", "alpha" and "upper".
 */
#define CTC_UPPER (CTB_PRINT | CTB_GRAPH | CTB_ALNUM | CTB_ALPHA_OR_BLANK | \
                   CTB_UPPER_OR_SPACE)

/**
 * @macroname CTC_UPPER_HEX
 *
 * @description
 * An upper-case letter that is a hexadecimal digit (A to F): the classes of
 * @p{CTC_UPPER} and "xdigit".
 */
#define CTC_UPPER_HEX (CTC_UPPER | CTB_XDIGIT)

/**
 * @macroname CTC_LOWER
 *
 * @description
 * A lower-case letter that is no hexadecimal digit (g to z): "print", "graph",
 * "alnum", "alpha" and "lower".
 */
#define CTC_LOWER (CTB_PRINT | CTB_GRAPH | CTB_ALNUM | CTB_ALPHA_OR_BLANK | \
                   CTB_LOWER_OR_PUNCT)

/**
 * @macroname CTC_LOWER_HEX
 *
 * @description
 * A lower-case letter that is a hexadecimal digit (a to f): the classes of
 * @p{CTC_LOWER} and "xdigit".
 */
#define CTC_LOWER_HEX (CTC_LOWER | CTB_XDIGIT)

/** @} */

#endif /* LIBJET_CTYPE_INTERNAL_H */
