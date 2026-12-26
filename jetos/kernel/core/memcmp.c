/*  
 *  Copyright (C) 2014 Maxim Malkov, ISPRAS <malkov@ispras.ru> 
 * Copyright (C) 2026 Kirill Brazhnikov <agamemnon886@gmail.com>
 *
 *  This program is free software: you can redistribute it and/or modify
 *  it under the terms of the GNU General Public License as published by
 *  the Free Software Foundation, either version 3 of the License, or
 *  (at your option) any later version.
 *
 *  This program is distributed in the hope that it will be useful,
 *  but WITHOUT ANY WARRANTY; without even the implied warranty of
 *  MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 *  GNU General Public License for more details.
 *
 *  You should have received a copy of the GNU General Public License
 *  along with this program.  If not, see <http://www.gnu.org/licenses/>.
 *
 * Modified by Kirill Brazhnikov, 2026-11-02: MISRA C:2025: braces around
 * all if/else/loop bodies; essentially Boolean conditions.
 *
 * Modified by Kirill Brazhnikov, 2026-11-03: MISRA C:2025: deviations are
 * documented where a guideline can't be followed.
 *
 * Modified by Kirill Brazhnikov, 2026-11-08: Doxygen headers for the file
 * and its functions.
 *
 * Modified by Kirill Brazhnikov, 2026-11-14: The function headers no longer
 * have a step for the declaration of a local variable; the @locals table
 * describes it, and an initialized one is set in a step.
 *
 * Modified by Kirill Brazhnikov, 2026-11-15: moved from kernel/libc/memcmp.c
 * (kernel/libc is split up: the routines only the kernel uses are in
 * kernel/core).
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
 * Modified by Kirill Brazhnikov, 2026-12-24: the local variable of memcmp() is
 * written with the keyword signed.
 */

/**
 * @file
 * memcmp() of the kernel's C library.
 */

#include <libc.h>

/**
 * @funcname memcmp
 *
 * @description
 * Compares two blocks of memory (C standard).
 *
 * @params
 * @table
 * @row{v1, const void *, [in] The first block.}
 * @row{v2, const void *, [in] The second block.}
 * @row{n, size_t, [in] The number of bytes.}
 * @endtable
 *
 * @return 0 if they are equal, otherwise the difference of the first bytes that
 *         differ.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{diff, signed int, The difference of the bytes}
 * @row{i, size_t, The index of the byte}
 * @row{s1, const unsigned char *, The first block, as bytes}
 * @row{s2, const unsigned char *, The second block, as bytes}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_MEMCMP_MEMCMP_01}: If the first @p n bytes of two blocks are
 *   equal, @p memcmp() shall return 0.
 *   @traced_from{SRQ_JET_LIB_001}
 *   @traces_to{LLRQ_MEMCMP_MEMCMP_02}
 * - @hlrid{HLRQ_MEMCMP_MEMCMP_02}: If the first @p n bytes of two blocks
 *   differ, @p memcmp() shall return the difference of the first two bytes that
 *   differ, taken as unsigned bytes.
 *   @traced_from{SRQ_JET_LIB_001}
 *   @traces_to{LLRQ_MEMCMP_MEMCMP_01}
 *
 * @llr
 * - @llrid{LLRQ_MEMCMP_MEMCMP_01}: If the first @p n bytes at @p v1 and @p v2,
 *   taken as unsigned bytes, differ at an index, @p memcmp() shall return the
 *   byte at @p v1 minus the byte at @p v2 at the first such index.
 *   @traced_from{HLRQ_MEMCMP_MEMCMP_02}
 * - @llrid{LLRQ_MEMCMP_MEMCMP_02}: If the first @p n bytes at @p v1 and @p v2
 *   are equal, @p memcmp() shall return 0.
 *   @traced_from{HLRQ_MEMCMP_MEMCMP_01}
 *
 * @design
 * 1. Set @p s1 to @p v1. @llrref{LLRQ_MEMCMP_MEMCMP_01},
 *    @llrref{LLRQ_MEMCMP_MEMCMP_02}
 * 2. Set @p s2 to @p v2. @llrref{LLRQ_MEMCMP_MEMCMP_01},
 *    @llrref{LLRQ_MEMCMP_MEMCMP_02}
 * 3. Set @p i to @p 0; then while @p i is less than @p n, repeat (after each
 *    pass: increment @p i): @llrref{LLRQ_MEMCMP_MEMCMP_01},
 *    @llrref{LLRQ_MEMCMP_MEMCMP_02}
 *    1. Set @p diff to @p{s1[i] - s2[i]}.
 *    2. If @p diff is not equal to @p 0: @llrref{LLRQ_MEMCMP_MEMCMP_01}
 *       1. Return @p diff.
 * 4. Return @p 0. @llrref{LLRQ_MEMCMP_MEMCMP_02}
 *
 * @calls
 * None.
 */
/*
 * MISRA C:2025 Rule 11.5 deviation (this file): the standard memcmp() takes
 * and returns pointers to void; the bytes are accessed through pointers to
 * unsigned char.
 */
int memcmp (const void* v1, const void* v2, size_t n)
{
   const unsigned char *s1 = v1;
   const unsigned char *s2 = v2;
   size_t  i;

   for (i = 0; i < n; i++) {
      signed int diff = s1[i] - s2[i];
      if (diff != 0) {
         return diff;
      }
   }
   return 0;
}
