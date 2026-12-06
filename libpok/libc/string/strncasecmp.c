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
 * all if/else/loop bodies; essentially Boolean conditions.
 *
 * Modified by Kirill Brazhnikov, 2026-11-03: MISRA C:2025: operands of
 * mixed precedence are parenthesized.
 *
 * Modified by Kirill Brazhnikov, 2026-11-08: Doxygen headers for the file
 * and its functions.
 *
 * Modified by Kirill Brazhnikov, 2026-11-14: The function headers no longer
 * have a step for the declaration of a local variable; the @locals table
 * describes it, and an initialized one is set in a step.
 *
 * Modified by Kirill Brazhnikov, 2026-12-05: the Doxygen comments are written
 * with the commands of misc/docs/Doxyfile.common (README.md, "Commands"):
 * code as @p, the tables as @table and @row (@params_macro and @d for
 * macros), the trace lists as @traced_from and @traces_to, the names in
 * @funcname, @typename, @macroname and @calls without backticks.
 *
 * Modified by Kirill Brazhnikov, 2026-12-06: strncasecmp() is no longer under
 * POK_CONFIG_NEEDS_FUNC_STRNCASECMP: the C library always has it. It
 * includes <strings.h>, which declares it, instead of <string.h>.
 */

/**
 * @file
 * strncasecmp() of libpok (weak: may be replaced).
 */
 
#include <core/dependencies.h>
#include <strings.h>

#include <ctype.h>

/**
 * @funcname strncasecmp
 *
 * @description
 * Compares two strings without regard to case, up to n characters (POSIX).
 *
 * @params
 * @table
 * @row{s1, const char *, [in] The first string.}
 * @row{s2, const char *, [in] The second string.}
 * @row{n, size_t, [in] The maximum number of characters.}
 * @endtable
 *
 * @return 0 if they are equal, otherwise the difference of the first characters
 *         that differ, in lower case (as POSIX.1-2008 requires).
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{diff, int, The difference of the characters}
 * @row{i, unsigned int, The index of the character}
 * @endtable
 *
 * @hlr
 *
 * @llr
 *
 * @design
 * 1. Set @p i to @p 0; then while @p i is less than @p n, repeat (after each
 *    pass: increment @p i):
 *    1. If @p{s1[i]} is equal to @p{'\0'} and @p{s2[i]} is equal to @p{'\0'}:
 *       1. Return @p 0.
 *    2. Set @p diff to @p{tolower(s1[i]) - tolower(s2[i])}.
 *    3. If @p diff is not equal to @p 0:
 *       1. Return @p diff.
 * 2. Return @p 0.
 *
 * @calls
 * - tolower()
 */
__attribute__ ((weak))
int strncasecmp(const char *s1, const char *s2, size_t n)
{
  unsigned int i;
  for (i = 0; i < n; i++)
  { 
      if ((s1[i] == '\0') && (s2[i] == '\0')) {
          return 0;
      }
      
      int diff = tolower(s1[i]) - tolower(s2[i]); // As POSIX.1-2008 requires.
      
      if(diff != 0) {
        return diff;
      }
  }
  return 0;
}
