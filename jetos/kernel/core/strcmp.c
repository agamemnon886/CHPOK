/*
 *                               POK header
 * 
 * The following file is a part of the POK project. Any modification should
 * made according to the POK licence. You CANNOT use this file or a part of
 * this file is this part of a file for your own project
 *
 * For more information on the POK licence, please see our LICENCE FILE
 *
 * Please follow the coding guidelines described in doc/CODING_GUIDELINES
 *
 *                                      Copyright (c) 2007-2009 POK team 
 *
 * Created by julien on Thu Jan 15 23:34:13 2009 
 *
 * Copyright (C) 2026 Kirill Brazhnikov <agamemnon886@gmail.com>
 * Modified by Kirill Brazhnikov, 2026-11-02: MISRA C:2025: strcmp() and
 * strncmp() share one loop with a single exit and a size_t index.
 * Modified by Kirill Brazhnikov, 2026-11-08: Doxygen headers for the file
 * and its functions.
 * Modified by Kirill Brazhnikov, 2026-11-15: moved from kernel/libc/strcmp.c
 * (kernel/libc is split up: this file is in the library shared with the
 * hypervisor); moved from common/ to kernel/core, because only the kernel uses
 * it and it depends on the kernel's configuration.
 * Modified by Kirill Brazhnikov, 2026-11-16: high and low level requirements of
 * the functions, traced to the system requirements (docs/SRQs), and the steps
 * of their design linked to the LLRs.
 * Modified by Kirill Brazhnikov, 2026-11-17: low level requirements of one
 * behaviour each; code that compiles to nothing (assertions, (void) x;,
 * empty branches) is left out of the design.
 * Modified by Kirill Brazhnikov, 2026-11-19: the requirements name their
 * parents after Traced From: (it was Traces to:), and each HLR lists its LLRs
 * after Traces To:; the identifiers of the HLRs and LLRs start with HLRQ_ and
 * LLRQ_.
 * Modified by Kirill Brazhnikov, 2026-12-02: each high level requirement
 * states one outcome that a caller sees, with every value that the function
 * returns and every error that it reports for it (yes and no answers have one
 * each); the outcomes that had no HLR have one now.
 * Modified by Kirill Brazhnikov, 2026-12-05: the Doxygen comments are written
 * with the commands of misc/docs/Doxyfile.common (README.md, "Commands"):
 * code as @p, the tables as @table and @row (@params_macro and @d for
 * macros), the trace lists as @traced_from and @traces_to, the names in
 * @funcname, @typename, @macroname and @calls without backticks.
 * Modified by Kirill Brazhnikov, 2026-12-24: the type of compare() and that of
 * its local variable are written with the keyword signed.
 * The modifications are distributed under the POK licence
 * (BSD-2-Clause, see POK-LICENSE).
 */

/**
 * @file
 * strcmp() and strncmp() of the kernel's C library.
 */

#include <config.h>

#if defined (POK_NEEDS_DEBUG) || defined (POK_NEEDS_PORTS_QUEUEING) || defined (POK_NEEDS_PORTS_SAMPLING)

#include <libc.h>

/**
 * @funcname compare
 *
 * @description
 * Compares two strings, up to a number of characters.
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
 * @row{done, bool, Whether the comparison is over}
 * @row{i, size_t, The index of the character}
 * @row{result, signed int, The result}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_STRCMP_COMPARE_01}: If the strings @p s1 and @p s2 have the
 *   same characters up to their end or up to @p size characters, @p compare()
 *   shall return 0.
 *   @traced_from{SRQ_JET_LIB_001}
 *   @traces_to{LLRQ_STRCMP_COMPARE_03}
 * - @hlrid{HLRQ_STRCMP_COMPARE_02}: If, at the first of the first @p size
 *   characters at which @p s1 and @p s2 differ, the character of @p s1 is less,
 *   @p compare() shall return -1.
 *   @traced_from{SRQ_JET_LIB_001}
 *   @traces_to{LLRQ_STRCMP_COMPARE_01}
 * - @hlrid{HLRQ_STRCMP_COMPARE_03}: If, at the first of the first @p size
 *   characters at which @p s1 and @p s2 differ, the character of @p s1 is
 *   greater, @p compare() shall return 1.
 *   @traced_from{SRQ_JET_LIB_001}
 *   @traces_to{LLRQ_STRCMP_COMPARE_02}
 *
 * @llr
 * - @llrid{LLRQ_STRCMP_COMPARE_01}: If, at the first index less than @p size at
 *   which the characters of @p s1 and @p s2 differ or are both @p{'\0'}, they
 *   differ and the one of @p s1 is less, @p compare() shall return -1.
 *   @traced_from{HLRQ_STRCMP_COMPARE_02}
 * - @llrid{LLRQ_STRCMP_COMPARE_02}: If, at the first index less than @p size at
 *   which the characters of @p s1 and @p s2 differ or are both @p{'\0'}, they
 *   differ and the one of @p s1 is greater, @p compare() shall return 1.
 *   @traced_from{HLRQ_STRCMP_COMPARE_03}
 * - @llrid{LLRQ_STRCMP_COMPARE_03}: If, at the first index less than @p size at
 *   which the characters of @p s1 and @p s2 differ or are both @p{'\0'}, they
 *   are both @p{'\0'}, or there is no such index less than @p size,
 *   @p compare() shall return 0.
 *   @traced_from{HLRQ_STRCMP_COMPARE_01}
 *
 * @design
 * 1. Set @p i to @p{0U}. @llrref{LLRQ_STRCMP_COMPARE_01},
 *    @llrref{LLRQ_STRCMP_COMPARE_02}, @llrref{LLRQ_STRCMP_COMPARE_03}
 * 2. Set @p result to @p 0. @llrref{LLRQ_STRCMP_COMPARE_01},
 *    @llrref{LLRQ_STRCMP_COMPARE_02}, @llrref{LLRQ_STRCMP_COMPARE_03}
 * 3. Set @p done to @p false. @llrref{LLRQ_STRCMP_COMPARE_01},
 *    @llrref{LLRQ_STRCMP_COMPARE_02}, @llrref{LLRQ_STRCMP_COMPARE_03}
 * 4. While @p done is false and @p i is less than @p{size}:
 *    @llrref{LLRQ_STRCMP_COMPARE_01}, @llrref{LLRQ_STRCMP_COMPARE_02},
 *    @llrref{LLRQ_STRCMP_COMPARE_03}
 *    1. If @p{s1[i]} is equal to @p{'\0'} and @p{s2[i]} is equal to @p{'\0'}:
 *       @llrref{LLRQ_STRCMP_COMPARE_03}
 *       1. Set @p done to @p true.
 *    2. Otherwise, if @p{s1[i]} is less than @p{s2[i]}:
 *       @llrref{LLRQ_STRCMP_COMPARE_01}
 *       1. Set @p result to @p -1.
 *       2. Set @p done to @p true.
 *    3. Otherwise, if @p{s1[i]} is greater than @p{s2[i]}:
 *       @llrref{LLRQ_STRCMP_COMPARE_02}
 *       1. Set @p result to @p 1.
 *       2. Set @p done to @p true.
 *    4. Otherwise:
 *       1. Increment @p i.
 * 5. Return @p result. @llrref{LLRQ_STRCMP_COMPARE_01},
 *    @llrref{LLRQ_STRCMP_COMPARE_02}, @llrref{LLRQ_STRCMP_COMPARE_03}
 *
 * @calls
 * None.
 */
static signed int compare(const char *s1, const char *s2, size_t size)
{
   size_t i = 0U;
   signed int result = 0;
   bool done = false;

   while ((!done) && (i < size))
   {
      if ((s1[i] == '\0') && (s2[i] == '\0'))
      {
         done = true;
      }
      else if (s1[i] < s2[i])
      {
         result = -1;
         done = true;
      }
      else if (s1[i] > s2[i])
      {
         result = 1;
         done = true;
      }
      else
      {
         i++;
      }
   }
   return result;
}

/**
 * @funcname strcmp
 *
 * @description
 * Compares two strings (C standard).
 *
 * @params
 * @table
 * @row{s1, const char *, [in] The first string.}
 * @row{s2, const char *, [in] The second string.}
 * @endtable
 *
 * @return 0 if they are equal, -1 if s1 comes first, 1 otherwise.
 *
 * @globals
 * None.
 *
 * @locals
 * None.
 *
 * @hlr
 * - @hlrid{HLRQ_STRCMP_STRCMP_01}: If the strings @p s1 and @p s2 have the same
 *   characters up to their end, @p strcmp() shall return 0.
 *   @traced_from{SRQ_JET_LIB_001}
 *   @traces_to{LLRQ_STRCMP_STRCMP_01}
 * - @hlrid{HLRQ_STRCMP_STRCMP_02}: If, at the first character at which @p s1
 *   and @p s2 differ, the character of @p s1 is less, @p strcmp() shall return
 *   -1.
 *   @traced_from{SRQ_JET_LIB_001}
 *   @traces_to{LLRQ_STRCMP_STRCMP_01}
 * - @hlrid{HLRQ_STRCMP_STRCMP_03}: If, at the first character at which @p s1
 *   and @p s2 differ, the character of @p s1 is greater, @p strcmp() shall
 *   return 1.
 *   @traced_from{SRQ_JET_LIB_001}
 *   @traces_to{LLRQ_STRCMP_STRCMP_01}
 *
 * @llr
 * - @llrid{LLRQ_STRCMP_STRCMP_01}: @p strcmp() shall return the result of
 *   @p compare() with the size @p SIZE_MAX.
 *   @traced_from{HLRQ_STRCMP_STRCMP_01, HLRQ_STRCMP_STRCMP_02,
 *     HLRQ_STRCMP_STRCMP_03}
 *
 * @design
 * 1. Call @p compare() with the arguments @p s1, @p s2 and @p SIZE_MAX, and
 *    return its result. @llrref{LLRQ_STRCMP_STRCMP_01}
 *
 * @calls
 * - compare()
 */
/*
 * MISRA C:2025 Dir 1.2 deviation: __attribute__((weak)) is a GNU extension;
 * it lets a board or a configuration provide its own implementation.
 */
__attribute__ ((weak))
int strcmp (const char *s1,
            const char *s2)
{
   return compare(s1, s2, SIZE_MAX);
}

/**
 * @funcname strncmp
 *
 * @description
 * Compares two strings, up to a number of characters (C standard).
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
 * None.
 *
 * @hlr
 * - @hlrid{HLRQ_STRCMP_STRNCMP_01}: If the strings @p s1 and @p s2 have the
 *   same characters up to their end or up to @p size characters, @p strncmp()
 *   shall return 0.
 *   @traced_from{SRQ_JET_LIB_001}
 *   @traces_to{LLRQ_STRCMP_STRNCMP_01}
 * - @hlrid{HLRQ_STRCMP_STRNCMP_02}: If, at the first of the first @p size
 *   characters at which @p s1 and @p s2 differ, the character of @p s1 is less,
 *   @p strncmp() shall return -1.
 *   @traced_from{SRQ_JET_LIB_001}
 *   @traces_to{LLRQ_STRCMP_STRNCMP_01}
 * - @hlrid{HLRQ_STRCMP_STRNCMP_03}: If, at the first of the first @p size
 *   characters at which @p s1 and @p s2 differ, the character of @p s1 is
 *   greater, @p strncmp() shall return 1.
 *   @traced_from{SRQ_JET_LIB_001}
 *   @traces_to{LLRQ_STRCMP_STRNCMP_01}
 *
 * @llr
 * - @llrid{LLRQ_STRCMP_STRNCMP_01}: @p strncmp() shall return the result of
 *   @p compare() with @p size.
 *   @traced_from{HLRQ_STRCMP_STRNCMP_01, HLRQ_STRCMP_STRNCMP_02,
 *     HLRQ_STRCMP_STRNCMP_03}
 *
 * @design
 * 1. Call @p compare() with the arguments @p s1, @p s2 and @p size, and return
 *    its result. @llrref{LLRQ_STRCMP_STRNCMP_01}
 *
 * @calls
 * - compare()
 */
__attribute__ ((weak))
int strncmp (const char *s1,
             const char *s2,
             size_t size)
{
   return compare(s1, s2, size);
}

#endif
