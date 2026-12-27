/*
 * Copyright (C) 2026 Kirill Brazhnikov <agamemnon886@gmail.com>
 *
 * Redistribution and use in source and binary forms, with or without
 * modification, are permitted provided that the following conditions
 * are met:
 *
 * 1. Redistributions of source code must retain the above copyright
 *    notice, this list of conditions and the following disclaimer.
 *
 * 2. Redistributions in binary form must reproduce the above copyright
 *    notice, this list of conditions and the following disclaimer in the
 *    documentation and/or other materials provided with the distribution.
 *
 * THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS
 * "AS IS" AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT
 * LIMITED TO, THE IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR
 * A PARTICULAR PURPOSE ARE DISCLAIMED. IN NO EVENT SHALL THE COPYRIGHT
 * HOLDER OR CONTRIBUTORS BE LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL,
 * SPECIAL, EXEMPLARY, OR CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT
 * LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES; LOSS OF USE,
 * DATA, OR PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY
 * THEORY OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT
 * (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE
 * OF THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
 */

/*
	memcpy() of the kernel and of the hypervisor on arm64, in assembly. The
	hypervisor has a link to this file (hypervisor/csps/arm64/src).

	Every access is aligned to its size. An unaligned one faults while the
	MMU is off, as at the start of the system, and in the memory of a
	device. If the two addresses can't be aligned at the same time, single
	bytes are copied. No floating-point register is used, because the kernel
	may not change those of the partitions.

	Doxygen reads this file as C (misc/configs/docs/Doxyfile.common), with
	__DOXYGEN__ defined: it finds the header of the routine before its
	prototype, which stands there for its code.
*/

/**
 * @file
 * memcpy() of the kernel and of the hypervisor on arm64.
 */

#include <common/string.h>

/**
 * @funcname memcpy
 *
 * @description
 * Copies a block of memory; the blocks must not overlap (C standard). It is
 * written in assembly: it copies 16 bytes at a time if both addresses can be
 * multiples of 4 at the same time, and single bytes before and after that. If
 * not, it copies all bytes one at a time.
 *
 * @params
 * @table
 * @row{to, void *, [out] The destination (in x0).}
 * @row{from, const void *, [in] The source (in x1).}
 * @row{n, size_t, [in] The number of bytes (in x2).}
 * @endtable
 *
 * @return to (in x0).
 *
 * @globals
 * None.
 *
 * @locals
 * None.
 *
 * @hlr
 * - @hlrid{HLRQ_MEMCPY_ARM64_MEMCPY_01}: @p memcpy() shall copy @p n bytes from
 *   one block of memory to another that does not overlap it, and give the
 *   destination.
 *   @traced_from{SRQ_JET_LIB_001, SRQ_HV_LIB_001}
 *   @traces_to{LLRQ_MEMCPY_ARM64_MEMCPY_01, LLRQ_MEMCPY_ARM64_MEMCPY_02,
 *     LLRQ_MEMCPY_ARM64_MEMCPY_03, LLRQ_MEMCPY_ARM64_MEMCPY_04,
 *     LLRQ_MEMCPY_ARM64_MEMCPY_05}
 *
 * @llr
 * - @llrid{LLRQ_MEMCPY_ARM64_MEMCPY_01}: If @p to and @p from have different
 *   remainders when they are divided by @p{JET_MEM_ALIGN}, @p memcpy() shall
 *   copy each of the @p n bytes with a load and a store of one byte, from the
 *   first byte on.
 *   @traced_from{HLRQ_MEMCPY_ARM64_MEMCPY_01}
 * - @llrid{LLRQ_MEMCPY_ARM64_MEMCPY_02}: If @p to and @p from have the same
 *   remainder when they are divided by @p{JET_MEM_ALIGN}, @p memcpy() shall
 *   copy single bytes, from the first one on, until the address of the next
 *   byte of the destination is a multiple of @p{JET_MEM_ALIGN} or all @p n
 *   bytes are copied.
 *   @traced_from{HLRQ_MEMCPY_ARM64_MEMCPY_01}
 * - @llrid{LLRQ_MEMCPY_ARM64_MEMCPY_03}: If @p to and @p from have the same
 *   remainder when they are divided by @p{JET_MEM_ALIGN} and the address of the
 *   next byte of the destination is a multiple of @p{JET_MEM_ALIGN},
 *   @p memcpy() shall copy blocks of @p{JET_MEM_BLOCK} bytes, each with loads
 *   and then stores of pairs of 32-bit registers, while at least
 *   @p{JET_MEM_BLOCK} bytes are left.
 *   @traced_from{HLRQ_MEMCPY_ARM64_MEMCPY_01}
 * - @llrid{LLRQ_MEMCPY_ARM64_MEMCPY_04}: If @p to and @p from have the same
 *   remainder when they are divided by @p{JET_MEM_ALIGN}, the address of the
 *   next byte of the destination is a multiple of @p{JET_MEM_ALIGN} and fewer
 *   than @p{JET_MEM_BLOCK} bytes are left, @p memcpy() shall copy these one at
 *   a time, from the first one on.
 *   @traced_from{HLRQ_MEMCPY_ARM64_MEMCPY_01}
 * - @llrid{LLRQ_MEMCPY_ARM64_MEMCPY_05}: @p memcpy() shall return @p to in
 *   @p{x0}.
 *   @traced_from{HLRQ_MEMCPY_ARM64_MEMCPY_01}
 *
 * @design
 * 1. Set @p{x3} to @p to, which is in @p{x0}: the address of the next byte of
 *    the destination. @p{x0} stays the value to return.
 *    @llrref{LLRQ_MEMCPY_ARM64_MEMCPY_01},
 *    @llrref{LLRQ_MEMCPY_ARM64_MEMCPY_02},
 *    @llrref{LLRQ_MEMCPY_ARM64_MEMCPY_03},
 *    @llrref{LLRQ_MEMCPY_ARM64_MEMCPY_04}, @llrref{LLRQ_MEMCPY_ARM64_MEMCPY_05}
 * 2. Set @p{x4} to the exclusive or of @p{x0} and @p{x1}, which is @p{from}:
 *    the bits in which the addresses differ.
 *    @llrref{LLRQ_MEMCPY_ARM64_MEMCPY_01},
 *    @llrref{LLRQ_MEMCPY_ARM64_MEMCPY_02},
 *    @llrref{LLRQ_MEMCPY_ARM64_MEMCPY_03}, @llrref{LLRQ_MEMCPY_ARM64_MEMCPY_04}
 * 3. If the bits @p{JET_MEM_ALIGN - 1} of @p{x4} are all 0, so that the two
 *    addresses are multiples of @p{JET_MEM_ALIGN} at the same time:
 *    @llrref{LLRQ_MEMCPY_ARM64_MEMCPY_02}, @llrref{LLRQ_MEMCPY_ARM64_MEMCPY_03}
 *    1. While one of the bits @p{JET_MEM_ALIGN - 1} of @p{x3} is 1:
 *       @llrref{LLRQ_MEMCPY_ARM64_MEMCPY_02}
 *       1. If @p{x2} is equal to 0:
 *          1. Return.
 *       2. Load the byte at @p{x1} into @p{w4}, and add 1 to @p{x1}.
 *       3. Store it at @p{x3}, and add 1 to @p{x3}.
 *       4. Subtract 1 from @p{x2}.
 *    2. While @p{x2} is greater than or equal to @p{JET_MEM_BLOCK}:
 *       @llrref{LLRQ_MEMCPY_ARM64_MEMCPY_03}
 *       1. Load @p{w4} and @p{w5} from @p{x1}.
 *       2. Load @p{w6} and @p{w7} from @p{x1 + JET_MEM_WORD}.
 *       3. Store @p{w4} and @p{w5} at @p{x3}.
 *       4. Store @p{w6} and @p{w7} at @p{x3 + JET_MEM_WORD}.
 *       5. Add @p{JET_MEM_BLOCK} to @p{x1}.
 *       6. Add @p{JET_MEM_BLOCK} to @p{x3}.
 *       7. Subtract @p{JET_MEM_BLOCK} from @p{x2}.
 * 4. While @p{x2} is not equal to 0: @llrref{LLRQ_MEMCPY_ARM64_MEMCPY_01},
 *    @llrref{LLRQ_MEMCPY_ARM64_MEMCPY_04}
 *    1. Load the byte at @p{x1} into @p{w4}, and add 1 to @p{x1}.
 *    2. Store it at @p{x3}, and add 1 to @p{x3}.
 *    3. Subtract 1 from @p{x2}.
 * 5. Return. @llrref{LLRQ_MEMCPY_ARM64_MEMCPY_05}
 *
 * @calls
 * None.
 */
#ifdef __DOXYGEN__
void *memcpy(void *to, const void *from, size_t n);
#else
    .text
    .globl memcpy
    .type memcpy, %function
memcpy:
    mov x3, x0
    eor x4, x0, x1
    tst x4, #(JET_MEM_ALIGN - 1)
    b.ne .Lmemcpy_up_bytes
.Lmemcpy_up_align:
    tst x3, #(JET_MEM_ALIGN - 1)
    b.eq .Lmemcpy_up_blocks
    cbz x2, .Lmemcpy_end
    ldrb w4, [x1], #1
    strb w4, [x3], #1
    sub x2, x2, #1
    b .Lmemcpy_up_align
.Lmemcpy_up_blocks:
    cmp x2, #JET_MEM_BLOCK
    b.lo .Lmemcpy_up_bytes
    ldp w4, w5, [x1]
    ldp w6, w7, [x1, #JET_MEM_WORD]
    stp w4, w5, [x3]
    stp w6, w7, [x3, #JET_MEM_WORD]
    add x1, x1, #JET_MEM_BLOCK
    add x3, x3, #JET_MEM_BLOCK
    sub x2, x2, #JET_MEM_BLOCK
    b .Lmemcpy_up_blocks
.Lmemcpy_up_bytes:
    cbz x2, .Lmemcpy_end
    ldrb w4, [x1], #1
    strb w4, [x3], #1
    sub x2, x2, #1
    b .Lmemcpy_up_bytes
.Lmemcpy_end:
    ret
    .size memcpy, . - memcpy
#endif
