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
	memset() of the kernel and of the hypervisor on arm64, in assembly. The
	hypervisor has a link to this file (hypervisor/csps/arm64/src).

	Every access is aligned to its size. An unaligned one faults while the
	MMU is off, as at the start of the system, and in the memory of a
	device. No floating-point register is used, because the kernel may not
	change those of the partitions.

	Doxygen reads this file as C (misc/configs/docs/Doxyfile.common), with
	__DOXYGEN__ defined: it finds the header of the routine before its
	prototype, which stands there for its code.
*/

/**
 * @file
 * memset() of the kernel and of the hypervisor on arm64.
 */

#include <common/string.h>

/**
 * @funcname memset
 *
 * @description
 * Sets a block of memory to a byte value (C standard). It is written in
 * assembly: it sets 16 bytes at a time from the first multiple of 8 on, and
 * single bytes before and after that.
 *
 * @params
 * @table
 * @row{dest, void *, [out] The memory (in x0).}
 * @row{val, int, [in] The value, converted to unsigned char (in w1).}
 * @row{count, size_t, [in] The number of bytes (in x2).}
 * @endtable
 *
 * @return dest (in x0).
 *
 * @globals
 * None.
 *
 * @locals
 * None.
 *
 * @hlr
 * - @hlrid{HLRQ_MEMSET_ARM64_MEMSET_01}: @p memset() shall set @p count bytes
 *   of a block of memory to a byte value, and give the block.
 *   @traced_from{SRQ_JET_LIB_001, SRQ_HV_LIB_001}
 *   @traces_to{LLRQ_MEMSET_ARM64_MEMSET_01, LLRQ_MEMSET_ARM64_MEMSET_02,
 *     LLRQ_MEMSET_ARM64_MEMSET_03, LLRQ_MEMSET_ARM64_MEMSET_04}
 *
 * @llr
 * - @llrid{LLRQ_MEMSET_ARM64_MEMSET_01}: @p memset() shall store @p val
 *   converted to @p{unsigned char} in single bytes, from the first one at
 *   @p dest on, until the address of the next byte is a multiple of
 *   @p{JET_MEM_WORD} or all @p count bytes are set.
 *   @traced_from{HLRQ_MEMSET_ARM64_MEMSET_01}
 * - @llrid{LLRQ_MEMSET_ARM64_MEMSET_02}: If the address of the next byte is a
 *   multiple of @p{JET_MEM_WORD}, @p memset() shall store @p val converted to
 *   @p{unsigned char} in each byte of blocks of @p{JET_MEM_BLOCK} bytes, each
 *   with one store of a pair of 64-bit registers, while at least
 *   @p{JET_MEM_BLOCK} bytes are left.
 *   @traced_from{HLRQ_MEMSET_ARM64_MEMSET_01}
 * - @llrid{LLRQ_MEMSET_ARM64_MEMSET_03}: If the address of the next byte is a
 *   multiple of @p{JET_MEM_WORD} and fewer than @p{JET_MEM_BLOCK} bytes are
 *   left, @p memset() shall store @p val converted to @p{unsigned char} in
 *   these one at a time, from the first one on.
 *   @traced_from{HLRQ_MEMSET_ARM64_MEMSET_01}
 * - @llrid{LLRQ_MEMSET_ARM64_MEMSET_04}: @p memset() shall return @p dest in
 *   @p{x0}.
 *   @traced_from{HLRQ_MEMSET_ARM64_MEMSET_01}
 *
 * @design
 * 1. Set @p{x3} to @p dest, which is in @p{x0}: the address of the next byte.
 *    @p{x0} stays the value to return. @llrref{LLRQ_MEMSET_ARM64_MEMSET_01},
 *    @llrref{LLRQ_MEMSET_ARM64_MEMSET_02},
 *    @llrref{LLRQ_MEMSET_ARM64_MEMSET_03}, @llrref{LLRQ_MEMSET_ARM64_MEMSET_04}
 * 2. Set all bytes of @p{x1} to the value:
 *    @llrref{LLRQ_MEMSET_ARM64_MEMSET_01},
 *    @llrref{LLRQ_MEMSET_ARM64_MEMSET_02}, @llrref{LLRQ_MEMSET_ARM64_MEMSET_03}
 *    1. Keep only the lowest byte of @p{w1}, which is @p val (@p{uxtb}).
 *    2. Set @p{x4} to @p{JET_MEM_BYTES}.
 *    3. Multiply @p{x1} by @p{x4}.
 * 3. While one of the bits @p{JET_MEM_WORD - 1} of @p{x3} is 1:
 *    @llrref{LLRQ_MEMSET_ARM64_MEMSET_01}
 *    1. If @p{x2}, which is @p count, is equal to 0:
 *       1. Return.
 *    2. Store the lowest byte of @p{w1} at @p{x3}, and add 1 to @p{x3}.
 *    3. Subtract 1 from @p{x2}.
 * 4. While @p{x2} is greater than or equal to @p{JET_MEM_BLOCK}:
 *    @llrref{LLRQ_MEMSET_ARM64_MEMSET_02}
 *    1. Store @p{x1} twice at @p{x3}, and add @p{JET_MEM_BLOCK} to @p{x3}.
 *    2. Subtract @p{JET_MEM_BLOCK} from @p{x2}.
 * 5. While @p{x2} is not equal to 0: @llrref{LLRQ_MEMSET_ARM64_MEMSET_03}
 *    1. Store the lowest byte of @p{w1} at @p{x3}, and add 1 to @p{x3}.
 *    2. Subtract 1 from @p{x2}.
 * 6. Return. @llrref{LLRQ_MEMSET_ARM64_MEMSET_04}
 *
 * @calls
 * None.
 */
#ifdef __DOXYGEN__
void *memset(void *dest, int val, size_t count);
#else
    .text
    .globl memset
    .type memset, %function
memset:
    mov x3, x0
    uxtb w1, w1
    mov x4, #JET_MEM_BYTES
    mul x1, x1, x4
.Lmemset_align:
    tst x3, #(JET_MEM_WORD - 1)
    b.eq .Lmemset_blocks
    cbz x2, .Lmemset_end
    strb w1, [x3], #1
    sub x2, x2, #1
    b .Lmemset_align
.Lmemset_blocks:
    cmp x2, #JET_MEM_BLOCK
    b.lo .Lmemset_bytes
    stp x1, x1, [x3], #JET_MEM_BLOCK
    sub x2, x2, #JET_MEM_BLOCK
    b .Lmemset_blocks
.Lmemset_bytes:
    cbz x2, .Lmemset_end
    strb w1, [x3], #1
    sub x2, x2, #1
    b .Lmemset_bytes
.Lmemset_end:
    ret
    .size memset, . - memset
#endif
