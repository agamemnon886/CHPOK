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
 * Modified by Kirill Brazhnikov, 2026-11-02: MISRA C:2025: memset() takes an
 * int value, as in the C standard; the loop doesn't modify the parameter.
 * Modified by Kirill Brazhnikov, 2026-11-03: MISRA C:2025: deviations are
 * documented where a guideline can't be followed.
 * Modified by Kirill Brazhnikov, 2026-11-08: Doxygen headers for the file
 * and its functions.
 * Modified by Kirill Brazhnikov, 2026-11-15: moved from kernel/libc/memset.c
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
 * memset() of the library that the kernel and the hypervisor share (weak:
 * an architecture may have its own).
 */


#include <common/string.h>

/*
 * MISRA C:2025 Rule 11.5 deviation (this file): the standard memset() takes
 * and returns pointers to void; the bytes are accessed through pointers to
 * unsigned char.
 */

/**
 * @funcname memset
 *
 * @description
 * Sets a block of memory to a byte value (C standard).
 *
 * @params
 * @table
 * @row{dest, void *, [out] The memory.}
 * @row{val, int, [in] The value (converted to unsigned char).}
 * @row{count, size_t, [in] The number of bytes.}
 * @endtable
 *
 * @return dest.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{d, unsigned char *, The memory, as bytes}
 * @row{i, size_t, The index of the byte}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_MEMSET_MEMSET_01}: @p memset() shall set @p count bytes of a
 *   block of memory to a byte value, and give the block.
 *   @traced_from{SRQ_JET_LIB_001, SRQ_HV_LIB_001}
 *   @traces_to{LLRQ_MEMSET_MEMSET_01}
 *
 * @llr
 * - @llrid{LLRQ_MEMSET_MEMSET_01}: @p memset() shall store @p val converted to
 *   @p{unsigned char} in each of the @p count bytes at @p dest, from the first
 *   byte on, and return @p dest.
 *   @traced_from{HLRQ_MEMSET_MEMSET_01}
 *
 * @design
 * 1. Set @p d to @p{(unsigned char *) dest}. @llrref{LLRQ_MEMSET_MEMSET_01}
 * 2. Set @p i to @p{0U}; then while @p i is less than @p count, repeat (after
 *    each pass: increment @p i): @llrref{LLRQ_MEMSET_MEMSET_01}
 *    1. Set @p{d[i]} to @p{(unsigned char) val}.
 * 3. Return @p dest. @llrref{LLRQ_MEMSET_MEMSET_01}
 *
 * @calls
 * None.
 */
__attribute__ ((weak))
void* memset (void *dest, int val, size_t count)
{
  unsigned char *d = (unsigned char *) dest;

  for (size_t i = 0U; i < count; i++)
  {
    d[i] = (unsigned char) val;
  }

  return dest;
}

