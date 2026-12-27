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
	memmove() of the kernel on x86_64, in assembly (AT&T syntax).

	The distance from the source to the destination, as an unsigned number,
	says which way to go. If it is less than the number of bytes, the
	destination begins in the source, and the copy has to go downwards. If
	not, the destination begins behind the source or before it (then the
	distance is a very large number), and the copy goes upwards. Each step
	loads all of its bytes before it stores them. What it overwrites of the
	source has been loaded already, by this step or by one before.

	The string instructions go upwards: every function starts with the
	direction flag clear, which the ABI demands and which the entries of the
	kernel take care of. The way downwards is a loop, so that the flag never
	has to be set. The addresses may have any alignment.

	Doxygen reads this file as C (misc/configs/docs/Doxyfile.common), with
	__DOXYGEN__ defined: it finds the header of the routine before its
	prototype, which stands there for its code.
*/

/**
 * @file
 * memmove() of the kernel on x86_64.
 */

#include <common/string.h>

/**
 * @funcname memmove
 *
 * @description
 * Copies a block of memory that may overlap the destination (C standard). It is
 * written in assembly. It goes downwards, from the last byte to the first, if
 * the destination begins in the source, and upwards if not. It copies 8 bytes
 * at a time, and then the bytes that are left one at a time.
 *
 * @params
 * @table
 * @row{dest, void *, [out] The destination, which may overlap the source (in
 *   rdi).}
 * @row{src, const void *, [in] The source (in rsi).}
 * @row{count, size_t, [in] The number of bytes (in rdx).}
 * @endtable
 *
 * @return dest (in rax).
 *
 * @globals
 * None.
 *
 * @locals
 * None.
 *
 * @hlr
 * - @hlrid{HLRQ_MEMMOVE_X86_64_MEMMOVE_01}: @p memmove() shall copy @p count
 *   bytes from a source block to a destination block that may overlap it, so
 *   that the destination gets the bytes that the source had, and give the
 *   destination.
 *   @traced_from{SRQ_JET_LIB_001}
 *   @traces_to{LLRQ_MEMMOVE_X86_64_MEMMOVE_01, LLRQ_MEMMOVE_X86_64_MEMMOVE_02,
 *     LLRQ_MEMMOVE_X86_64_MEMMOVE_03, LLRQ_MEMMOVE_X86_64_MEMMOVE_04}
 *
 * @llr
 * - @llrid{LLRQ_MEMMOVE_X86_64_MEMMOVE_01}: If the address @p dest minus the
 *   address @p src, as an unsigned 64-bit number, is greater than or equal to
 *   @p count, @p memmove() shall copy @p count divided by @p{JET_MEM_WORD}
 *   (rounded down) pieces of @p{JET_MEM_WORD} bytes with @p{rep movsq} and then
 *   the remaining bytes with @p{rep movsb}, from the first byte on.
 *   @traced_from{HLRQ_MEMMOVE_X86_64_MEMMOVE_01}
 * - @llrid{LLRQ_MEMMOVE_X86_64_MEMMOVE_02}: If the address @p dest minus the
 *   address @p src, as an unsigned 64-bit number, is less than @p count,
 *   @p memmove() shall copy @p{JET_MEM_WORD} bytes at a time, from the last
 *   ones back, while at least @p{JET_MEM_WORD} bytes are left.
 *   @traced_from{HLRQ_MEMMOVE_X86_64_MEMMOVE_01}
 * - @llrid{LLRQ_MEMMOVE_X86_64_MEMMOVE_03}: If the address @p dest minus the
 *   address @p src, as an unsigned 64-bit number, is less than @p count and
 *   fewer than @p{JET_MEM_WORD} bytes are left, @p memmove() shall copy these
 *   one at a time, from the last one back.
 *   @traced_from{HLRQ_MEMMOVE_X86_64_MEMMOVE_01}
 * - @llrid{LLRQ_MEMMOVE_X86_64_MEMMOVE_04}: @p memmove() shall return @p dest
 *   in @p{rax}.
 *   @traced_from{HLRQ_MEMMOVE_X86_64_MEMMOVE_01}
 *
 * @design
 * 1. Set @p{rax} to @p dest, which is in @p{rdi}: the value to return.
 *    @llrref{LLRQ_MEMMOVE_X86_64_MEMMOVE_04}
 * 2. Set @p{rcx} to @p{rdi}. @llrref{LLRQ_MEMMOVE_X86_64_MEMMOVE_01},
 *    @llrref{LLRQ_MEMMOVE_X86_64_MEMMOVE_02},
 *    @llrref{LLRQ_MEMMOVE_X86_64_MEMMOVE_03}
 * 3. Subtract @p{rsi}, which is @p src, from @p{rcx}: the distance from the
 *    source to the destination. @llrref{LLRQ_MEMMOVE_X86_64_MEMMOVE_01},
 *    @llrref{LLRQ_MEMMOVE_X86_64_MEMMOVE_02},
 *    @llrref{LLRQ_MEMMOVE_X86_64_MEMMOVE_03}
 * 4. If @p{rcx} is greater than or equal to @p{rdx} (unsigned), which is
 *    @p{count}: @llrref{LLRQ_MEMMOVE_X86_64_MEMMOVE_01}
 *    1. Copy the whole pieces of @p{JET_MEM_WORD} bytes upwards:
 *       1. Set @p{rcx} to @p{rdx}, the number of bytes.
 *       2. Shift @p{rcx} right by @p{JET_MEM_WORD_SHIFT} bits: it is the number
 *          of pieces.
 *       3. Copy @p{rcx} pieces of 8 bytes from @p{rsi} to @p{rdi}
 *          (@p{rep movsq}). Both addresses are then behind the last piece.
 *    2. Copy the bytes that are left upwards:
 *       1. Set @p{rcx} to @p{rdx}.
 *       2. Keep only the bits @p{JET_MEM_WORD - 1} of @p{rcx}: it is the number
 *          of these bytes, 0 to 7.
 *       3. Copy @p{rcx} bytes from @p{rsi} to @p{rdi} (@p{rep movsb}).
 *    3. Return.
 * 5. While @p{rdx}, the number of bytes that are left, is greater than or equal
 *    to @p{JET_MEM_WORD}: @llrref{LLRQ_MEMMOVE_X86_64_MEMMOVE_02}
 *    1. Load the last @p{JET_MEM_WORD} of these bytes, at
 *       @p{rsi + rdx - JET_MEM_WORD}, into @p{rcx}.
 *    2. Store @p{rcx} at @p{rdi + rdx - JET_MEM_WORD}.
 *    3. Subtract @p{JET_MEM_WORD} from @p{rdx}.
 * 6. While @p{rdx} is not equal to 0: @llrref{LLRQ_MEMMOVE_X86_64_MEMMOVE_03}
 *    1. Load the last of these bytes, at @p{rsi + rdx - 1}, into @p{ecx}.
 *    2. Store it, @p{cl}, at @p{rdi + rdx - 1}.
 *    3. Subtract 1 from @p{rdx}.
 * 7. Return. @llrref{LLRQ_MEMMOVE_X86_64_MEMMOVE_04}
 *
 * @calls
 * None.
 */
#ifdef __DOXYGEN__
void *memmove(void *dest, const void *src, size_t count);
#else
    .text
    .globl memmove
    .type memmove, @function
memmove:
    movq %rdi, %rax
    movq %rdi, %rcx
    subq %rsi, %rcx
    cmpq %rdx, %rcx
    jb .Lmemmove_down
    movq %rdx, %rcx
    shrq $JET_MEM_WORD_SHIFT, %rcx
    rep movsq
    movq %rdx, %rcx
    andq $(JET_MEM_WORD - 1), %rcx
    rep movsb
    ret
.Lmemmove_down:
    cmpq $JET_MEM_WORD, %rdx
    jb .Lmemmove_down_bytes
    movq -JET_MEM_WORD(%rsi, %rdx), %rcx
    movq %rcx, -JET_MEM_WORD(%rdi, %rdx)
    subq $JET_MEM_WORD, %rdx
    jmp .Lmemmove_down
.Lmemmove_down_bytes:
    testq %rdx, %rdx
    jz .Lmemmove_end
    movzbl -1(%rsi, %rdx), %ecx
    movb %cl, -1(%rdi, %rdx)
    subq $1, %rdx
    jmp .Lmemmove_down_bytes
.Lmemmove_end:
    ret
    .size memmove, . - memmove
#endif
