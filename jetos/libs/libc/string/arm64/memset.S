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
	memset() of libc on arm64, in assembly. The compiler also calls it for
	its own purposes, even in a freestanding environment. Its instructions
	are those of the memset() of the kernel (jetos/csps/arm64/src/memset.S).

	Every access is aligned to its size. An unaligned one faults in the
	memory of a device, which a partition can have as a memory block.

	Doxygen reads this file as C (Doxyfile.libc_SRD and Doxyfile.libc_SDD in
	jetos/libs/libc/docs), with __DOXYGEN__ defined: it finds the header of
	the routine before its prototype, which stands there for its code.
*/

/**
 * @file
 * memset() of libc on arm64.
 */

#include <string.h>

/**
 * @funcname memset
 *
 * @description
 * Sets the bytes of an area of memory to a value (C standard). It is written in
 * assembly: it sets 16 bytes at a time from the first multiple of 8 on, and
 * single bytes before and after that.
 *
 * @params
 * @table
 * @row{s, void *, [out] The memory (in x0).}
 * @row{c, int, [in] The value, converted to unsigned char (in w1).}
 * @row{n, size_t, [in] The number of bytes (in x2).}
 * @endtable
 *
 * @return s (in x0).
 *
 * @globals
 * None.
 *
 * @locals
 * None.
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_MEMSET_ARM64_MEMSET_01}: @p memset() shall store @p c
 *   converted to @p{unsigned char} in each of the first @p n bytes at @p s, and
 *   return @p s.
 *   @traced_from{SRQ_LIBC_STRING_006}
 *   @traces_to{LLRQ_LIBC_MEMSET_ARM64_MEMSET_01,
 *     LLRQ_LIBC_MEMSET_ARM64_MEMSET_02, LLRQ_LIBC_MEMSET_ARM64_MEMSET_03,
 *     LLRQ_LIBC_MEMSET_ARM64_MEMSET_04}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_MEMSET_ARM64_MEMSET_01}: @p memset() shall store @p c
 *   converted to @p{unsigned char} in single bytes, from the first one at @p s
 *   on, until the address of the next byte is a multiple of @p{__LIBC_MEM_WORD}
 *   or all @p n bytes are set.
 *   @traced_from{HLRQ_LIBC_MEMSET_ARM64_MEMSET_01}
 * - @llrid{LLRQ_LIBC_MEMSET_ARM64_MEMSET_02}: If the address of the next byte
 *   is a multiple of @p{__LIBC_MEM_WORD}, @p memset() shall store @p c
 *   converted to @p{unsigned char} in each byte of blocks of
 *   @p{__LIBC_MEM_BLOCK} bytes, each with one store of a pair of 64-bit
 *   registers, while at least @p{__LIBC_MEM_BLOCK} bytes are left.
 *   @traced_from{HLRQ_LIBC_MEMSET_ARM64_MEMSET_01}
 * - @llrid{LLRQ_LIBC_MEMSET_ARM64_MEMSET_03}: If the address of the next byte
 *   is a multiple of @p{__LIBC_MEM_WORD} and fewer than @p{__LIBC_MEM_BLOCK}
 *   bytes are left, @p memset() shall store @p c converted to @p{unsigned char}
 *   in these one at a time, from the first one on.
 *   @traced_from{HLRQ_LIBC_MEMSET_ARM64_MEMSET_01}
 * - @llrid{LLRQ_LIBC_MEMSET_ARM64_MEMSET_04}: @p memset() shall return @p s in
 *   @p{x0}.
 *   @traced_from{HLRQ_LIBC_MEMSET_ARM64_MEMSET_01}
 *
 * @design
 * 1. Set @p{x3} to @p s, which is in @p{x0}: the address of the next byte.
 *    @p{x0} stays the value to return.
 *    @llrref{LLRQ_LIBC_MEMSET_ARM64_MEMSET_01},
 *    @llrref{LLRQ_LIBC_MEMSET_ARM64_MEMSET_02},
 *    @llrref{LLRQ_LIBC_MEMSET_ARM64_MEMSET_03},
 *    @llrref{LLRQ_LIBC_MEMSET_ARM64_MEMSET_04}
 * 2. Set all bytes of @p{x1} to the value:
 *    @llrref{LLRQ_LIBC_MEMSET_ARM64_MEMSET_01},
 *    @llrref{LLRQ_LIBC_MEMSET_ARM64_MEMSET_02},
 *    @llrref{LLRQ_LIBC_MEMSET_ARM64_MEMSET_03}
 *    1. Keep only the lowest byte of @p{w1}, which is @p c (@p{uxtb}).
 *    2. Set @p{x4} to @p{__LIBC_MEM_BYTES}.
 *    3. Multiply @p{x1} by @p{x4}.
 * 3. While one of the bits @p{__LIBC_MEM_WORD - 1} of @p{x3} is 1:
 *    @llrref{LLRQ_LIBC_MEMSET_ARM64_MEMSET_01}
 *    1. If @p{x2}, which is @p n, is equal to 0:
 *       1. Return.
 *    2. Store the lowest byte of @p{w1} at @p{x3}, and add 1 to @p{x3}.
 *    3. Subtract 1 from @p{x2}.
 * 4. While @p{x2} is greater than or equal to @p{__LIBC_MEM_BLOCK}:
 *    @llrref{LLRQ_LIBC_MEMSET_ARM64_MEMSET_02}
 *    1. Store @p{x1} twice at @p{x3}, and add @p{__LIBC_MEM_BLOCK} to @p{x3}.
 *    2. Subtract @p{__LIBC_MEM_BLOCK} from @p{x2}.
 * 5. While @p{x2} is not equal to 0: @llrref{LLRQ_LIBC_MEMSET_ARM64_MEMSET_03}
 *    1. Store the lowest byte of @p{w1} at @p{x3}, and add 1 to @p{x3}.
 *    2. Subtract 1 from @p{x2}.
 * 6. Return. @llrref{LLRQ_LIBC_MEMSET_ARM64_MEMSET_04}
 *
 * @calls
 * None.
 */
#ifdef __DOXYGEN__
void *memset(void *s, int c, size_t n);
#else
    .text
    .globl memset
    .type memset, %function
memset:
    mov x3, x0
    uxtb w1, w1
    mov x4, #__LIBC_MEM_BYTES
    mul x1, x1, x4
.Lmemset_align:
    tst x3, #(__LIBC_MEM_WORD - 1)
    b.eq .Lmemset_blocks
    cbz x2, .Lmemset_end
    strb w1, [x3], #1
    sub x2, x2, #1
    b .Lmemset_align
.Lmemset_blocks:
    cmp x2, #__LIBC_MEM_BLOCK
    b.lo .Lmemset_bytes
    stp x1, x1, [x3], #__LIBC_MEM_BLOCK
    sub x2, x2, #__LIBC_MEM_BLOCK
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
