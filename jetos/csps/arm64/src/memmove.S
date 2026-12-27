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
	memmove() of the kernel on arm64, in assembly.

	The distance from the source to the destination, as an unsigned number,
	says which way to go. If it is less than the number of bytes, the
	destination begins in the source, and the copy has to go downwards. If
	not, the destination begins behind the source or before it (then the
	distance is a very large number), and the copy goes upwards. Each step
	loads all of its bytes before it stores them. What it overwrites of the
	source has been loaded already, by this step or by one before.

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
 * memmove() of the kernel on arm64.
 */

#include <common/string.h>

/**
 * @funcname memmove
 *
 * @description
 * Copies a block of memory that may overlap the destination (C standard). It is
 * written in assembly. It goes downwards, from the last byte to the first, if
 * the destination begins in the source, and upwards if not. It copies 16 bytes
 * at a time if both addresses can be multiples of 4 at the same time, and
 * single bytes before and after that. If not, it copies all bytes one at a
 * time.
 *
 * @params
 * @table
 * @row{dest, void *, [out] The destination, which may overlap the source (in
 *   x0).}
 * @row{src, const void *, [in] The source (in x1).}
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
 * - @hlrid{HLRQ_MEMMOVE_ARM64_MEMMOVE_01}: @p memmove() shall copy @p count
 *   bytes from a source block to a destination block that may overlap it, so
 *   that the destination gets the bytes that the source had, and give the
 *   destination.
 *   @traced_from{SRQ_JET_LIB_001}
 *   @traces_to{LLRQ_MEMMOVE_ARM64_MEMMOVE_01, LLRQ_MEMMOVE_ARM64_MEMMOVE_02,
 *     LLRQ_MEMMOVE_ARM64_MEMMOVE_03, LLRQ_MEMMOVE_ARM64_MEMMOVE_04,
 *     LLRQ_MEMMOVE_ARM64_MEMMOVE_05, LLRQ_MEMMOVE_ARM64_MEMMOVE_06,
 *     LLRQ_MEMMOVE_ARM64_MEMMOVE_07, LLRQ_MEMMOVE_ARM64_MEMMOVE_08,
 *     LLRQ_MEMMOVE_ARM64_MEMMOVE_09}
 *
 * @llr
 * - @llrid{LLRQ_MEMMOVE_ARM64_MEMMOVE_01}: If the address @p dest minus the
 *   address @p src, as an unsigned 64-bit number, is greater than or equal to
 *   @p count, and @p dest and @p src have different remainders when they are
 *   divided by @p{JET_MEM_ALIGN}, @p memmove() shall copy each of the @p count
 *   bytes with a load and a store of one byte, from the first byte on.
 *   @traced_from{HLRQ_MEMMOVE_ARM64_MEMMOVE_01}
 * - @llrid{LLRQ_MEMMOVE_ARM64_MEMMOVE_02}: If the address @p dest minus the
 *   address @p src, as an unsigned 64-bit number, is greater than or equal to
 *   @p count, and @p dest and @p src have the same remainder when they are
 *   divided by @p{JET_MEM_ALIGN}, @p memmove() shall copy single bytes, from
 *   the first one on, until the address of the next byte of the destination is
 *   a multiple of @p{JET_MEM_ALIGN} or all @p count bytes are copied.
 *   @traced_from{HLRQ_MEMMOVE_ARM64_MEMMOVE_01}
 * - @llrid{LLRQ_MEMMOVE_ARM64_MEMMOVE_03}: If the address @p dest minus the
 *   address @p src, as an unsigned 64-bit number, is greater than or equal to
 *   @p count, and @p dest and @p src have the same remainder when they are
 *   divided by @p{JET_MEM_ALIGN} and the address of the next byte of the
 *   destination is a multiple of @p{JET_MEM_ALIGN}, @p memmove() shall copy
 *   blocks of @p{JET_MEM_BLOCK} bytes, each with loads and then stores of pairs
 *   of 32-bit registers, while at least @p{JET_MEM_BLOCK} bytes are left.
 *   @traced_from{HLRQ_MEMMOVE_ARM64_MEMMOVE_01}
 * - @llrid{LLRQ_MEMMOVE_ARM64_MEMMOVE_04}: If the address @p dest minus the
 *   address @p src, as an unsigned 64-bit number, is greater than or equal to
 *   @p count, and @p dest and @p src have the same remainder when they are
 *   divided by @p{JET_MEM_ALIGN}, the address of the next byte of the
 *   destination is a multiple of @p{JET_MEM_ALIGN} and fewer than
 *   @p{JET_MEM_BLOCK} bytes are left, @p memmove() shall copy these one at a
 *   time, from the first one on.
 *   @traced_from{HLRQ_MEMMOVE_ARM64_MEMMOVE_01}
 * - @llrid{LLRQ_MEMMOVE_ARM64_MEMMOVE_05}: If the address @p dest minus the
 *   address @p src, as an unsigned 64-bit number, is less than @p count, and
 *   @p dest and @p src have different remainders when they are divided by
 *   @p{JET_MEM_ALIGN}, @p memmove() shall copy each of the @p count bytes with
 *   a load and a store of one byte, from the last byte back.
 *   @traced_from{HLRQ_MEMMOVE_ARM64_MEMMOVE_01}
 * - @llrid{LLRQ_MEMMOVE_ARM64_MEMMOVE_06}: If the address @p dest minus the
 *   address @p src, as an unsigned 64-bit number, is less than @p count, and
 *   @p dest and @p src have the same remainder when they are divided by
 *   @p{JET_MEM_ALIGN}, @p memmove() shall copy single bytes, from the last one
 *   back, until the end of what is left of the destination is a multiple of
 *   @p{JET_MEM_ALIGN} or all @p count bytes are copied.
 *   @traced_from{HLRQ_MEMMOVE_ARM64_MEMMOVE_01}
 * - @llrid{LLRQ_MEMMOVE_ARM64_MEMMOVE_07}: If the address @p dest minus the
 *   address @p src, as an unsigned 64-bit number, is less than @p count, and
 *   @p dest and @p src have the same remainder when they are divided by
 *   @p{JET_MEM_ALIGN} and the end of what is left of the destination is a
 *   multiple of @p{JET_MEM_ALIGN}, @p memmove() shall copy blocks of
 *   @p{JET_MEM_BLOCK} bytes, from the last one back, each with loads and then
 *   stores of pairs of 32-bit registers, while at least @p{JET_MEM_BLOCK} bytes
 *   are left.
 *   @traced_from{HLRQ_MEMMOVE_ARM64_MEMMOVE_01}
 * - @llrid{LLRQ_MEMMOVE_ARM64_MEMMOVE_08}: If the address @p dest minus the
 *   address @p src, as an unsigned 64-bit number, is less than @p count, and
 *   @p dest and @p src have the same remainder when they are divided by
 *   @p{JET_MEM_ALIGN}, the end of what is left of the destination is a multiple
 *   of @p{JET_MEM_ALIGN} and fewer than @p{JET_MEM_BLOCK} bytes are left,
 *   @p memmove() shall copy these one at a time, from the last one back.
 *   @traced_from{HLRQ_MEMMOVE_ARM64_MEMMOVE_01}
 * - @llrid{LLRQ_MEMMOVE_ARM64_MEMMOVE_09}: @p memmove() shall return @p dest in
 *   @p{x0}.
 *   @traced_from{HLRQ_MEMMOVE_ARM64_MEMMOVE_01}
 *
 * @design
 * 1. Set @p{x3} to @p dest, which is in @p{x0}: the address of the next byte of
 *    the destination. @p{x0} stays the value to return.
 *    @llrref{LLRQ_MEMMOVE_ARM64_MEMMOVE_01},
 *    @llrref{LLRQ_MEMMOVE_ARM64_MEMMOVE_02},
 *    @llrref{LLRQ_MEMMOVE_ARM64_MEMMOVE_03},
 *    @llrref{LLRQ_MEMMOVE_ARM64_MEMMOVE_04},
 *    @llrref{LLRQ_MEMMOVE_ARM64_MEMMOVE_09}
 * 2. Set @p{x4} to the exclusive or of @p{x0} and @p{x1}, which is @p{src}: the
 *    bits in which the addresses differ.
 *    @llrref{LLRQ_MEMMOVE_ARM64_MEMMOVE_01},
 *    @llrref{LLRQ_MEMMOVE_ARM64_MEMMOVE_02},
 *    @llrref{LLRQ_MEMMOVE_ARM64_MEMMOVE_03},
 *    @llrref{LLRQ_MEMMOVE_ARM64_MEMMOVE_04},
 *    @llrref{LLRQ_MEMMOVE_ARM64_MEMMOVE_05},
 *    @llrref{LLRQ_MEMMOVE_ARM64_MEMMOVE_06},
 *    @llrref{LLRQ_MEMMOVE_ARM64_MEMMOVE_07},
 *    @llrref{LLRQ_MEMMOVE_ARM64_MEMMOVE_08}
 * 3. Set @p{x5} to @p{x0} minus @p{x1}: the distance from the source to the
 *    destination. @llrref{LLRQ_MEMMOVE_ARM64_MEMMOVE_01},
 *    @llrref{LLRQ_MEMMOVE_ARM64_MEMMOVE_02},
 *    @llrref{LLRQ_MEMMOVE_ARM64_MEMMOVE_03},
 *    @llrref{LLRQ_MEMMOVE_ARM64_MEMMOVE_04},
 *    @llrref{LLRQ_MEMMOVE_ARM64_MEMMOVE_05},
 *    @llrref{LLRQ_MEMMOVE_ARM64_MEMMOVE_06},
 *    @llrref{LLRQ_MEMMOVE_ARM64_MEMMOVE_07},
 *    @llrref{LLRQ_MEMMOVE_ARM64_MEMMOVE_08}
 * 4. If @p{x5} is greater than or equal to @p{x2} (unsigned), which is
 *    @p{count}: @llrref{LLRQ_MEMMOVE_ARM64_MEMMOVE_01},
 *    @llrref{LLRQ_MEMMOVE_ARM64_MEMMOVE_02},
 *    @llrref{LLRQ_MEMMOVE_ARM64_MEMMOVE_03},
 *    @llrref{LLRQ_MEMMOVE_ARM64_MEMMOVE_04}
 *    1. If the bits @p{JET_MEM_ALIGN - 1} of @p{x4} are all 0, so that the two
 *       addresses are multiples of @p{JET_MEM_ALIGN} at the same time:
 *       @llrref{LLRQ_MEMMOVE_ARM64_MEMMOVE_02},
 *       @llrref{LLRQ_MEMMOVE_ARM64_MEMMOVE_03}
 *       1. While one of the bits @p{JET_MEM_ALIGN - 1} of @p{x3} is 1:
 *          @llrref{LLRQ_MEMMOVE_ARM64_MEMMOVE_02}
 *          1. If @p{x2} is equal to 0:
 *             1. Return.
 *          2. Load the byte at @p{x1} into @p{w4}, and add 1 to @p{x1}.
 *          3. Store it at @p{x3}, and add 1 to @p{x3}.
 *          4. Subtract 1 from @p{x2}.
 *       2. While @p{x2} is greater than or equal to @p{JET_MEM_BLOCK}:
 *          @llrref{LLRQ_MEMMOVE_ARM64_MEMMOVE_03}
 *          1. Load @p{w4} and @p{w5} from @p{x1}.
 *          2. Load @p{w6} and @p{w7} from @p{x1 + JET_MEM_WORD}.
 *          3. Store @p{w4} and @p{w5} at @p{x3}.
 *          4. Store @p{w6} and @p{w7} at @p{x3 + JET_MEM_WORD}.
 *          5. Add @p{JET_MEM_BLOCK} to @p{x1}.
 *          6. Add @p{JET_MEM_BLOCK} to @p{x3}.
 *          7. Subtract @p{JET_MEM_BLOCK} from @p{x2}.
 *    2. While @p{x2} is not equal to 0: @llrref{LLRQ_MEMMOVE_ARM64_MEMMOVE_01},
 *       @llrref{LLRQ_MEMMOVE_ARM64_MEMMOVE_04}
 *       1. Load the byte at @p{x1} into @p{w4}, and add 1 to @p{x1}.
 *       2. Store it at @p{x3}, and add 1 to @p{x3}.
 *       3. Subtract 1 from @p{x2}.
 *    3. Return. @llrref{LLRQ_MEMMOVE_ARM64_MEMMOVE_09}
 * 5. Otherwise: @llrref{LLRQ_MEMMOVE_ARM64_MEMMOVE_05},
 *    @llrref{LLRQ_MEMMOVE_ARM64_MEMMOVE_06},
 *    @llrref{LLRQ_MEMMOVE_ARM64_MEMMOVE_07},
 *    @llrref{LLRQ_MEMMOVE_ARM64_MEMMOVE_08}
 *    1. Add @p{x2} to @p{x1}: the address behind the source.
 *       @llrref{LLRQ_MEMMOVE_ARM64_MEMMOVE_05},
 *       @llrref{LLRQ_MEMMOVE_ARM64_MEMMOVE_06},
 *       @llrref{LLRQ_MEMMOVE_ARM64_MEMMOVE_07},
 *       @llrref{LLRQ_MEMMOVE_ARM64_MEMMOVE_08}
 *    2. Set @p{x3} to @p{x0} plus @p{x2}: the address behind the destination.
 *       @llrref{LLRQ_MEMMOVE_ARM64_MEMMOVE_05},
 *       @llrref{LLRQ_MEMMOVE_ARM64_MEMMOVE_06},
 *       @llrref{LLRQ_MEMMOVE_ARM64_MEMMOVE_07},
 *       @llrref{LLRQ_MEMMOVE_ARM64_MEMMOVE_08}
 *    3. If the bits @p{JET_MEM_ALIGN - 1} of @p{x4} are all 0, so that the two
 *       addresses are multiples of @p{JET_MEM_ALIGN} at the same time:
 *       @llrref{LLRQ_MEMMOVE_ARM64_MEMMOVE_06},
 *       @llrref{LLRQ_MEMMOVE_ARM64_MEMMOVE_07}
 *       1. While one of the bits @p{JET_MEM_ALIGN - 1} of @p{x3} is 1:
 *          @llrref{LLRQ_MEMMOVE_ARM64_MEMMOVE_06}
 *          1. If @p{x2} is equal to 0:
 *             1. Return.
 *          2. Subtract 1 from @p{x1}, and load the byte there into @p{w4}.
 *          3. Subtract 1 from @p{x3}, and store the byte there.
 *          4. Subtract 1 from @p{x2}.
 *       2. While @p{x2} is greater than or equal to @p{JET_MEM_BLOCK}:
 *          @llrref{LLRQ_MEMMOVE_ARM64_MEMMOVE_07}
 *          1. Subtract @p{JET_MEM_BLOCK} from @p{x1}.
 *          2. Subtract @p{JET_MEM_BLOCK} from @p{x3}.
 *          3. Load @p{w4} and @p{w5} from @p{x1}.
 *          4. Load @p{w6} and @p{w7} from @p{x1 + JET_MEM_WORD}.
 *          5. Store @p{w4} and @p{w5} at @p{x3}.
 *          6. Store @p{w6} and @p{w7} at @p{x3 + JET_MEM_WORD}.
 *          7. Subtract @p{JET_MEM_BLOCK} from @p{x2}.
 *    4. While @p{x2} is not equal to 0: @llrref{LLRQ_MEMMOVE_ARM64_MEMMOVE_05},
 *       @llrref{LLRQ_MEMMOVE_ARM64_MEMMOVE_08}
 *       1. Subtract 1 from @p{x1}, and load the byte there into @p{w4}.
 *       2. Subtract 1 from @p{x3}, and store the byte there.
 *       3. Subtract 1 from @p{x2}.
 * 6. Return. @llrref{LLRQ_MEMMOVE_ARM64_MEMMOVE_09}
 *
 * @calls
 * None.
 */
#ifdef __DOXYGEN__
void *memmove(void *dest, const void *src, size_t count);
#else
    .text
    .globl memmove
    .type memmove, %function
memmove:
    mov x3, x0
    eor x4, x0, x1
    sub x5, x0, x1
    cmp x5, x2
    b.lo .Lmemmove_down
    tst x4, #(JET_MEM_ALIGN - 1)
    b.ne .Lmemmove_up_bytes
.Lmemmove_up_align:
    tst x3, #(JET_MEM_ALIGN - 1)
    b.eq .Lmemmove_up_blocks
    cbz x2, .Lmemmove_end
    ldrb w4, [x1], #1
    strb w4, [x3], #1
    sub x2, x2, #1
    b .Lmemmove_up_align
.Lmemmove_up_blocks:
    cmp x2, #JET_MEM_BLOCK
    b.lo .Lmemmove_up_bytes
    ldp w4, w5, [x1]
    ldp w6, w7, [x1, #JET_MEM_WORD]
    stp w4, w5, [x3]
    stp w6, w7, [x3, #JET_MEM_WORD]
    add x1, x1, #JET_MEM_BLOCK
    add x3, x3, #JET_MEM_BLOCK
    sub x2, x2, #JET_MEM_BLOCK
    b .Lmemmove_up_blocks
.Lmemmove_up_bytes:
    cbz x2, .Lmemmove_end
    ldrb w4, [x1], #1
    strb w4, [x3], #1
    sub x2, x2, #1
    b .Lmemmove_up_bytes
.Lmemmove_down:
    add x1, x1, x2
    add x3, x0, x2
    tst x4, #(JET_MEM_ALIGN - 1)
    b.ne .Lmemmove_down_bytes
.Lmemmove_down_align:
    tst x3, #(JET_MEM_ALIGN - 1)
    b.eq .Lmemmove_down_blocks
    cbz x2, .Lmemmove_end
    ldrb w4, [x1, #-1]!
    strb w4, [x3, #-1]!
    sub x2, x2, #1
    b .Lmemmove_down_align
.Lmemmove_down_blocks:
    cmp x2, #JET_MEM_BLOCK
    b.lo .Lmemmove_down_bytes
    sub x1, x1, #JET_MEM_BLOCK
    sub x3, x3, #JET_MEM_BLOCK
    ldp w4, w5, [x1]
    ldp w6, w7, [x1, #JET_MEM_WORD]
    stp w4, w5, [x3]
    stp w6, w7, [x3, #JET_MEM_WORD]
    sub x2, x2, #JET_MEM_BLOCK
    b .Lmemmove_down_blocks
.Lmemmove_down_bytes:
    cbz x2, .Lmemmove_end
    ldrb w4, [x1, #-1]!
    strb w4, [x3, #-1]!
    sub x2, x2, #1
    b .Lmemmove_down_bytes
.Lmemmove_end:
    ret
    .size memmove, . - memmove
#endif
