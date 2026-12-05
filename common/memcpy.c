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
 * Modified by Kirill Brazhnikov, 2026-11-02: MISRA C:2025: U suffixes for
 * unsigned constants; the i386 assembly version is removed; the copy loop
 * uses an index.
 * Modified by Kirill Brazhnikov, 2026-11-03: MISRA C:2025: deviations are
 * documented where a guideline can't be followed.
 * Modified by Kirill Brazhnikov, 2026-11-08: Doxygen headers for the file
 * and its functions.
 * Modified by Kirill Brazhnikov, 2026-11-15: moved from kernel/libc/memcpy.c
 * (kernel/libc is split up: this file is in the library shared with the
 * hypervisor); it is shared with the hypervisor, and declared in
 * include/common/string.h.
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
 * memcpy() of the library that the kernel and the hypervisor share.
 */


#include <common/string.h>

/*
 * MISRA C:2025 Rule 11.5 deviation (this file): the standard memcpy() takes
 * and returns pointers to void; the bytes are accessed through pointers to
 * unsigned char.
 */

/**
 * @funcname memcpy
 *
 * @description
 * Copies a block of memory; the blocks must not overlap (C standard).
 *
 * @params
 * @table
 * @row{to, void *, [out] The destination.}
 * @row{from, const void *, [in] The source.}
 * @row{n, size_t, [in] The number of bytes.}
 * @endtable
 *
 * @return to.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{cfrom, const char *, The source, as bytes}
 * @row{cto, char *, The destination, as bytes}
 * @row{i, size_t, The index of the byte}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_MEMCPY_MEMCPY_01}: @p memcpy() shall copy @p n bytes from one
 *   block of memory to another that does not overlap it, and give the
 *   destination.
 *   @traced_from{SRQ_JET_LIB_001, SRQ_HV_LIB_001}
 *   @traces_to{LLRQ_MEMCPY_MEMCPY_01}
 *
 * @llr
 * - @llrid{LLRQ_MEMCPY_MEMCPY_01}: @p memcpy() shall copy each of the @p n
 *   bytes at @p from to the byte of the same index at @p to, from the first
 *   byte on, and return @p to.
 *   @traced_from{HLRQ_MEMCPY_MEMCPY_01}
 *
 * @design
 * 1. Set @p cto to @p{(char *)to}. @llrref{LLRQ_MEMCPY_MEMCPY_01}
 * 2. Set @p cfrom to @p{(const char *)from}. @llrref{LLRQ_MEMCPY_MEMCPY_01}
 * 3. Set @p i to @p{0U}; then while @p i is less than @p n, repeat (after each
 *    pass: increment @p i): @llrref{LLRQ_MEMCPY_MEMCPY_01}
 *    1. Set @p{cto[i]} to @p{cfrom[i]}.
 * 4. Return @p{(to)}. @llrref{LLRQ_MEMCPY_MEMCPY_01}
 *
 * @calls
 * None.
 */
void* memcpy (void*        to,
              const void*  from,
              size_t       n)
{
  char *cto = (char *)to;
  const char *cfrom = (const char *)from;

  for (size_t i = 0U; i < n; i++)
  {
       cto[i] = cfrom[i];
  }
  return (to);
}
