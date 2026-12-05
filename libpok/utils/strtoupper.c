/*
 * Modified by Kirill Brazhnikov, 2026-10-31: built-in integer types (int,
 * unsigned, short, long, ...) are replaced with the fixed-width types
 * from <stdint.h>.
 *
 * Modified by Kirill Brazhnikov, 2026-11-03: MISRA C:2025: chr_toupper() is
 * internal to this file and works on characters; braces around the if
 * body; the loop condition is a comparison with '\0'.
 *
 * Modified by Kirill Brazhnikov, 2026-11-08: Doxygen headers for the file
 * and its functions.
 *
 * Modified by Kirill Brazhnikov, 2026-12-05: the Doxygen comments are written
 * with the commands of misc/docs/Doxyfile.common (README.md, "Commands"):
 * code as @p, the tables as @table and @row (@params_macro and @d for
 * macros), the trace lists as @traced_from and @traces_to, the names in
 * @funcname, @typename, @macroname and @calls without backticks.
 */

/**
 * @file
 * strtoupper(): converts a string to upper case in place.
 */
#include <utils.h>

/**
 * @funcname chr_toupper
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
 *
 * @llr
 *
 * @design
 * 1. Set @p upper to @p c.
 * 2. If @p c is greater than or equal to @p{'a'} and @p c is less than or equal
 *    to @p{'z'}:
 *    1. Set @p upper to @p{(c - 'a') + 'A'}.
 * 3. Return @p upper.
 *
 * @calls
 * None.
 */
static char chr_toupper(char c)
{
  char upper = c;

  if ((c >= 'a') && (c <= 'z')) {
    upper = (c - 'a') + 'A';
  }

  return upper;
}

/**
 * @funcname strtoupper
 *
 * @description
 * Converts a string to upper case in place.
 *
 * @params
 * @table
 * @row{s, char *, [in,out] The string.}
 * @endtable
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{i, int32_t, The index of the character}
 * @endtable
 *
 * @hlr
 *
 * @llr
 *
 * @design
 * 1. Set @p i to @p 0.
 * 2. While @p{s[i]} is not equal to @p{'\0'}:
 *    1. Call @p chr_toupper() with the argument @p{s[i]}, and store the result
 *       in @p{s[i]}.
 *    2. Increment @p i.
 *
 * @calls
 * - chr_toupper()
 */
void strtoupper(char* s)
{
  int32_t i = 0;
  while (s[i] != '\0') {
     s[i] = chr_toupper(s[i]);
     i++;
  }
}
