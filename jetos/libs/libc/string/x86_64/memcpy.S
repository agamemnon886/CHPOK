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
	memcpy() of libc on x86_64, in assembly (AT&T syntax). The compiler also
	calls it for its own purposes, even in a freestanding environment. Its
	instructions are those of the memcpy() of the kernel
	(jetos/csps/x86_64/src/memcpy.S).

	The string instructions go upwards: every function starts with the
	direction flag clear. The ABI demands it, and the kernel starts each
	process with the flag clear. The addresses may have any alignment.

	Doxygen reads this file as C (Doxyfile.libc_SRD and Doxyfile.libc_SDD in
	jetos/libs/libc/docs), with __DOXYGEN__ defined: it finds the header of
	the routine before its prototype, which stands there for its code.
*/

/**
 * @file
 * memcpy() of libc on x86_64.
 */

#include <string.h>

/**
 * @funcname memcpy
 *
 * @description
 * Copies an area of memory into another that doesn't overlap it (C standard).
 * It is written in assembly: it copies 8 bytes at a time, and then the last
 * bytes one at a time.
 *
 * @params
 * @table
 * @row{s1, void *, [out] The destination (in rdi).}
 * @row{s2, const void *, [in] The source, which doesn't overlap s1 (in rsi).}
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
 * - @hlrid{HLRQ_LIBC_MEMCPY_X86_64_MEMCPY_01}: @p memcpy() shall copy the first
 *   @p n bytes at @p s2 to the first @p n bytes at @p s1, and return @p s1.
 *   @traced_from{SRQ_LIBC_STRING_003}
 *   @traces_to{LLRQ_LIBC_MEMCPY_X86_64_MEMCPY_01}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_MEMCPY_X86_64_MEMCPY_01}: @p memcpy() shall copy @p n
 *   divided by @p{__LIBC_MEM_WORD} (rounded down) pieces of @p{__LIBC_MEM_WORD}
 *   bytes with @p{rep movsq} and then the remaining bytes, @p n modulo
 *   @p{__LIBC_MEM_WORD} of them, with @p{rep movsb}, from the first byte at
 *   @p s2 on, each to the same offset at @p s1, and return @p s1 in @p{rax}.
 *   @traced_from{HLRQ_LIBC_MEMCPY_X86_64_MEMCPY_01}
 *
 * @design
 * 1. Set @p{rax} to @p s1, which is in @p{rdi}: the value to return.
 *    @llrref{LLRQ_LIBC_MEMCPY_X86_64_MEMCPY_01}
 * 2. Copy the whole pieces of @p{__LIBC_MEM_WORD} bytes upwards:
 *    @llrref{LLRQ_LIBC_MEMCPY_X86_64_MEMCPY_01}
 *    1. Set @p{rcx} to @p{rdx}, the number of bytes.
 *    2. Shift @p{rcx} right by @p{__LIBC_MEM_WORD_SHIFT} bits: it is the number
 *       of pieces.
 *    3. Copy @p{rcx} pieces of 8 bytes from @p{rsi} to @p{rdi} (@p{rep movsq}).
 *       Both addresses are then behind the last piece.
 * 3. Copy the bytes that are left upwards:
 *    @llrref{LLRQ_LIBC_MEMCPY_X86_64_MEMCPY_01}
 *    1. Set @p{rcx} to @p{rdx}.
 *    2. Keep only the bits @p{__LIBC_MEM_WORD - 1} of @p{rcx}: it is the number
 *       of these bytes, 0 to 7.
 *    3. Copy @p{rcx} bytes from @p{rsi} to @p{rdi} (@p{rep movsb}).
 * 4. Return. @llrref{LLRQ_LIBC_MEMCPY_X86_64_MEMCPY_01}
 *
 * @calls
 * None.
 */
#ifdef __DOXYGEN__
void *memcpy(void *s1, const void *s2, size_t n);
#else
    .text
    .globl memcpy
    .type memcpy, @function
memcpy:
    movq %rdi, %rax
    movq %rdx, %rcx
    shrq $__LIBC_MEM_WORD_SHIFT, %rcx
    rep movsq
    movq %rdx, %rcx
    andq $(__LIBC_MEM_WORD - 1), %rcx
    rep movsb
    ret
    .size memcpy, . - memcpy
#endif
