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
	memmove() of libc on x86_64, in assembly (AT&T syntax). The compiler
	also calls it for its own purposes, even in a freestanding environment.
	Its instructions are those of the memmove() of the kernel
	(jetos/csps/x86_64/src/memmove.S).

	The distance from the source to the destination, as an unsigned number,
	says which way to go. If it is less than the number of bytes, the
	destination begins in the source, and the copy has to go downwards. If
	not, the destination begins behind the source or before it (then the
	distance is a very large number), and the copy goes upwards. Each step
	loads all of its bytes before it stores them. What it overwrites of the
	source has been loaded already, by this step or by one before.

	The string instructions go upwards: every function starts with the
	direction flag clear. The ABI demands it, and the kernel starts each
	process with the flag clear. The way downwards is a loop, so that the
	flag never has to be set. The addresses may have any alignment.

	Doxygen reads this file as C (Doxyfile.libc_SRD and Doxyfile.libc_SDD in
	jetos/libs/libc/docs), with __DOXYGEN__ defined: it finds the header of
	the routine before its prototype, which stands there for its code.
*/

/**
 * @file
 * memmove() of libc on x86_64.
 */

#include <string.h>

/**
 * @funcname memmove
 *
 * @description
 * Copies an area of memory into another, which may overlap it, as if through a
 * temporary array (C standard). It is written in assembly. It goes downwards,
 * from the last byte to the first, if the destination begins in the source, and
 * upwards if not. It copies 8 bytes at a time, and then the bytes that are left
 * one at a time.
 *
 * @params
 * @table
 * @row{s1, void *, [out] The destination (in rdi).}
 * @row{s2, const void *, [in] The source, which may overlap s1 (in rsi).}
 * @row{n, size_t, [in] The number of bytes (in rdx).}
 * @endtable
 *
 * @return s1 (in rax).
 *
 * @globals
 * None.
 *
 * @locals
 * None.
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_MEMMOVE_X86_64_MEMMOVE_01}: @p memmove() shall copy the
 *   first @p n bytes at @p s2 to the first @p n bytes at @p s1 as if through a
 *   temporary array, so that the two areas may overlap, and return @p s1.
 *   @traced_from{SRQ_LIBC_STRING_005}
 *   @traces_to{LLRQ_LIBC_MEMMOVE_X86_64_MEMMOVE_01,
 *     LLRQ_LIBC_MEMMOVE_X86_64_MEMMOVE_02, LLRQ_LIBC_MEMMOVE_X86_64_MEMMOVE_03,
 *     LLRQ_LIBC_MEMMOVE_X86_64_MEMMOVE_04}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_MEMMOVE_X86_64_MEMMOVE_01}: If the address @p s1 minus the
 *   address @p s2, as an unsigned 64-bit number, is greater than or equal to
 *   @p n, @p memmove() shall copy @p n divided by @p{__LIBC_MEM_WORD} (rounded
 *   down) pieces of @p{__LIBC_MEM_WORD} bytes with @p{rep movsq} and then the
 *   remaining bytes with @p{rep movsb}, from the first byte on.
 *   @traced_from{HLRQ_LIBC_MEMMOVE_X86_64_MEMMOVE_01}
 * - @llrid{LLRQ_LIBC_MEMMOVE_X86_64_MEMMOVE_02}: If the address @p s1 minus the
 *   address @p s2, as an unsigned 64-bit number, is less than @p n,
 *   @p memmove() shall copy @p{__LIBC_MEM_WORD} bytes at a time, from the last
 *   ones back, while at least @p{__LIBC_MEM_WORD} bytes are left.
 *   @traced_from{HLRQ_LIBC_MEMMOVE_X86_64_MEMMOVE_01}
 * - @llrid{LLRQ_LIBC_MEMMOVE_X86_64_MEMMOVE_03}: If the address @p s1 minus the
 *   address @p s2, as an unsigned 64-bit number, is less than @p n and fewer
 *   than @p{__LIBC_MEM_WORD} bytes are left, @p memmove() shall copy these one
 *   at a time, from the last one back.
 *   @traced_from{HLRQ_LIBC_MEMMOVE_X86_64_MEMMOVE_01}
 * - @llrid{LLRQ_LIBC_MEMMOVE_X86_64_MEMMOVE_04}: @p memmove() shall return
 *   @p s1 in @p{rax}.
 *   @traced_from{HLRQ_LIBC_MEMMOVE_X86_64_MEMMOVE_01}
 *
 * @design
 * 1. Set @p{rax} to @p s1, which is in @p{rdi}: the value to return.
 *    @llrref{LLRQ_LIBC_MEMMOVE_X86_64_MEMMOVE_04}
 * 2. Set @p{rcx} to @p{rdi}. @llrref{LLRQ_LIBC_MEMMOVE_X86_64_MEMMOVE_01},
 *    @llrref{LLRQ_LIBC_MEMMOVE_X86_64_MEMMOVE_02},
 *    @llrref{LLRQ_LIBC_MEMMOVE_X86_64_MEMMOVE_03}
 * 3. Subtract @p{rsi}, which is @p s2, from @p{rcx}: the distance from the
 *    source to the destination. @llrref{LLRQ_LIBC_MEMMOVE_X86_64_MEMMOVE_01},
 *    @llrref{LLRQ_LIBC_MEMMOVE_X86_64_MEMMOVE_02},
 *    @llrref{LLRQ_LIBC_MEMMOVE_X86_64_MEMMOVE_03}
 * 4. If @p{rcx} is greater than or equal to @p{rdx} (unsigned), which is @p{n}:
 *    @llrref{LLRQ_LIBC_MEMMOVE_X86_64_MEMMOVE_01}
 *    1. Copy the whole pieces of @p{__LIBC_MEM_WORD} bytes upwards:
 *       1. Set @p{rcx} to @p{rdx}, the number of bytes.
 *       2. Shift @p{rcx} right by @p{__LIBC_MEM_WORD_SHIFT} bits: it is the
 *          number of pieces.
 *       3. Copy @p{rcx} pieces of 8 bytes from @p{rsi} to @p{rdi}
 *          (@p{rep movsq}). Both addresses are then behind the last piece.
 *    2. Copy the bytes that are left upwards:
 *       1. Set @p{rcx} to @p{rdx}.
 *       2. Keep only the bits @p{__LIBC_MEM_WORD - 1} of @p{rcx}: it is the
 *          number of these bytes, 0 to 7.
 *       3. Copy @p{rcx} bytes from @p{rsi} to @p{rdi} (@p{rep movsb}).
 *    3. Return.
 * 5. While @p{rdx}, the number of bytes that are left, is greater than or equal
 *    to @p{__LIBC_MEM_WORD}: @llrref{LLRQ_LIBC_MEMMOVE_X86_64_MEMMOVE_02}
 *    1. Load the last @p{__LIBC_MEM_WORD} of these bytes, at
 *       @p{rsi + rdx - __LIBC_MEM_WORD}, into @p{rcx}.
 *    2. Store @p{rcx} at @p{rdi + rdx - __LIBC_MEM_WORD}.
 *    3. Subtract @p{__LIBC_MEM_WORD} from @p{rdx}.
 * 6. While @p{rdx} is not equal to 0:
 *    @llrref{LLRQ_LIBC_MEMMOVE_X86_64_MEMMOVE_03}
 *    1. Load the last of these bytes, at @p{rsi + rdx - 1}, into @p{ecx}.
 *    2. Store it, @p{cl}, at @p{rdi + rdx - 1}.
 *    3. Subtract 1 from @p{rdx}.
 * 7. Return. @llrref{LLRQ_LIBC_MEMMOVE_X86_64_MEMMOVE_04}
 *
 * @calls
 * None.
 */
#ifdef __DOXYGEN__
void *memmove(void *s1, const void *s2, size_t n);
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
    shrq $__LIBC_MEM_WORD_SHIFT, %rcx
    rep movsq
    movq %rdx, %rcx
    andq $(__LIBC_MEM_WORD - 1), %rcx
    rep movsb
    ret
.Lmemmove_down:
    cmpq $__LIBC_MEM_WORD, %rdx
    jb .Lmemmove_down_bytes
    movq -__LIBC_MEM_WORD(%rsi, %rdx), %rcx
    movq %rcx, -__LIBC_MEM_WORD(%rdi, %rdx)
    subq $__LIBC_MEM_WORD, %rdx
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
