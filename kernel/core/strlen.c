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
 * Modified by Kirill Brazhnikov, 2026-11-02: MISRA C:2025: strlen() and
 * strnlen() return size_t, as in the C standard; strncpy() fills the rest of
 * the n bytes with null characters, as in the C standard (it wrote one null
 * character only).
 * Modified by Kirill Brazhnikov, 2026-11-08: Doxygen headers for the file
 * and its functions.
 * Modified by Kirill Brazhnikov, 2026-11-15: moved from kernel/libc/strlen.c
 * (kernel/libc is split up: this file is in the library shared with the
 * hypervisor); moved from common/ to kernel/core, because only the kernel uses
 * it and it depends on the kernel's configuration.
 * Modified by Kirill Brazhnikov, 2026-11-16: high and low level requirements of
 * the functions, traced to the system requirements (docs/SRQs), and the steps
 * of their design linked to the LLRs.
 * Modified by Kirill Brazhnikov, 2026-11-19: the requirements name their
 * parents after Traced From: (it was Traces to:), and each HLR lists its LLRs
 * after Traces To:; the identifiers of the HLRs and LLRs start with HLRQ_ and
 * LLRQ_.
 * Modified by Kirill Brazhnikov, 2026-12-05: the Doxygen comments are written
 * with the commands of misc/docs/Doxyfile.common (README.md, "Commands"):
 * code as @p, the tables as @table and @row (@params_macro and @d for
 * macros), the trace lists as @traced_from and @traces_to, the names in
 * @funcname, @typename, @macroname and @calls without backticks.
 * The modifications are distributed under the POK licence
 * (BSD-2-Clause, see POK-LICENSE).
 */

/**
 * @file
 * strlen(), strnlen() and strncpy() of the kernel's C library.
 */

#include <config.h>
#include <libc.h>

#ifdef POK_NEEDS_DEBUG

/**
 * @funcname strlen
 *
 * @description
 * Returns the length of a string (C standard).
 *
 * @params
 * @table
 * @row{str, const char *, [in] The string.}
 * @endtable
 *
 * @return The number of characters before the NUL.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{i, size_t, The index of the character}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_STRLEN_STRLEN_01}: @p strlen() shall give the number of
 *   characters of a string before its NUL.
 *   @traced_from{SRQ_JET_LIB_001}
 *   @traces_to{LLRQ_STRLEN_STRLEN_01}
 *
 * @llr
 * - @llrid{LLRQ_STRLEN_STRLEN_01}: @p strlen() shall count the characters from
 *   the first one until the first @p{'\0'} and return the count.
 *   @traced_from{HLRQ_STRLEN_STRLEN_01}
 *
 * @design
 * 1. Set @p i to @p{0U}. @llrref{LLRQ_STRLEN_STRLEN_01}
 * 2. While @p{str[i]} is not equal to @p{'\0'}: @llrref{LLRQ_STRLEN_STRLEN_01}
 *    1. Increment @p i.
 * 3. Return @p i. @llrref{LLRQ_STRLEN_STRLEN_01}
 *
 * @calls
 * None.
 */
size_t strlen (const char* str)
{
   size_t i = 0U;

   while (str[i] != '\0')
   {
      i++;
   }

   return i;
}

// TODO: move into own file?

/**
 * @funcname strnlen
 *
 * @description
 * Returns the length of a string, at most a maximum (POSIX).
 *
 * @params
 * @table
 * @row{str, const char *, [in] The string.}
 * @row{n, size_t, [in] The maximum.}
 * @endtable
 *
 * @return The number of characters before the NUL, or n.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{i, size_t, The index of the character}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_STRLEN_STRNLEN_01}: @p strnlen() shall give the number of
 *   characters of a string before its NUL, at most a maximum @p n.
 *   @traced_from{SRQ_JET_LIB_001}
 *   @traces_to{LLRQ_STRLEN_STRNLEN_01}
 *
 * @llr
 * - @llrid{LLRQ_STRLEN_STRNLEN_01}: @p strnlen() shall count the characters
 *   until the first @p{'\0'} or until the count reaches @p n, and return the
 *   count.
 *   @traced_from{HLRQ_STRLEN_STRNLEN_01}
 *
 * @design
 * 1. Set @p i to @p{0U}. @llrref{LLRQ_STRLEN_STRNLEN_01}
 * 2. While @p i is less than @p n and @p{str[i]} is not equal to @p{'\0'}:
 *    @llrref{LLRQ_STRLEN_STRNLEN_01}
 *    1. Increment @p i.
 * 3. Return @p i. @llrref{LLRQ_STRLEN_STRNLEN_01}
 *
 * @calls
 * None.
 */
size_t strnlen (const char* str, size_t n)
{
   size_t i = 0U;

   while ((i < n) && (str[i] != '\0'))
   {
      i++;
   }

   return i;
}

// TODO: move into own file?

/**
 * @funcname strncpy
 *
 * @description
 * Copies a string into a buffer of n bytes, filling the rest with NUL
 * characters (C standard).
 *
 * @params
 * @table
 * @row{dest, char *, [out] The buffer.}
 * @row{src, const char *, [in] The string.}
 * @row{n, size_t, [in] The size of the buffer.}
 * @endtable
 *
 * @return dest.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{i, size_t, The index of the character}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_STRLEN_STRNCPY_01}: @p strncpy() shall copy a string into a
 *   buffer of @p n bytes, without its NUL if it does not fit, fill the rest of
 *   the buffer with NUL characters, and give the buffer.
 *   @traced_from{SRQ_JET_LIB_001}
 *   @traces_to{LLRQ_STRLEN_STRNCPY_01}
 *
 * @llr
 * - @llrid{LLRQ_STRLEN_STRNCPY_01}: @p strncpy() shall copy the characters of
 *   @p src until its @p{'\0'} or @p n characters, then write @p{'\0'} to the
 *   remaining bytes of the @p n, and return @p dest.
 *   @traced_from{HLRQ_STRLEN_STRNCPY_01}
 *
 * @design
 * 1. Set @p i to @p{0U}. @llrref{LLRQ_STRLEN_STRNCPY_01}
 * 2. While @p i is less than @p n and @p{src[i]} is not equal to @p{'\0'}:
 *    @llrref{LLRQ_STRLEN_STRNCPY_01}
 *    1. Set @p{dest[i]} to @p{src[i]}.
 *    2. Increment @p i.
 * 3. While @p i is less than @p{n}: @llrref{LLRQ_STRLEN_STRNCPY_01}
 *    1. Set @p{dest[i]} to @p{'\0'}.
 *    2. Increment @p i.
 * 4. Return @p dest. @llrref{LLRQ_STRLEN_STRNCPY_01}
 *
 * @calls
 * None.
 */
char* strncpy(char* dest, const char* src, size_t n)
{
   size_t i = 0U;

   while ((i < n) && (src[i] != '\0')) {
      dest[i] = src[i];
      i++;
   }

   // The rest of the n bytes are filled with null characters.
   while (i < n) {
      dest[i] = '\0';
      i++;
   }

   return dest;
}

#endif
