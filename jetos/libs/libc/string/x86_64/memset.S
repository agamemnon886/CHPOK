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
	memset() of libc on x86_64, in assembly (AT&T syntax). The compiler also
	calls it for its own purposes, even in a freestanding environment. Its
	instructions are those of the memset() of the kernel
	(jetos/csps/x86_64/src/memset.S).

	The string instructions go upwards: every function starts with the
	direction flag clear. The ABI demands it, and the kernel starts each
	process with the flag clear. The address may have any alignment.

	Doxygen reads this file as C (Doxyfile.libc_SRD and Doxyfile.libc_SDD in
	jetos/libs/libc/docs), with __DOXYGEN__ defined: it finds the header of
	the routine before its prototype, which stands there for its code.
*/

/**
 * @file
 * memset() of libc on x86_64.
 */

#include <string.h>

/**
 * @funcname memset
 *
 * @description
 * Sets the bytes of an area of memory to a value (C standard). It is written in
 * assembly: it sets 8 bytes at a time, and then the last bytes one at a time.
 *
 * @params
 * @table
 * @row{s, void *, [out] The memory (in rdi).}
 * @row{c, int, [in] The value, converted to unsigned char (in esi).}
 * @row{n, size_t, [in] The number of bytes (in rdx).}
 * @endtable
 *
 * @return s (in rax).
 *
 * @globals
 * None.
 *
 * @locals
 * None.
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_MEMSET_X86_64_MEMSET_01}: @p memset() shall store @p c
 *   converted to @p{unsigned char} in each of the first @p n bytes at @p s, and
 *   return @p s.
 *   @traced_from{SRQ_LIBC_STRING_006}
 *   @traces_to{LLRQ_LIBC_MEMSET_X86_64_MEMSET_01}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_MEMSET_X86_64_MEMSET_01}: @p memset() shall store @p c
 *   converted to @p{unsigned char} in each of the @p n bytes at @p s, from the
 *   first byte on: @p n divided by @p{__LIBC_MEM_WORD} (rounded down) pieces of
 *   @p{__LIBC_MEM_WORD} bytes with @p{rep stosq} and then the remaining bytes,
 *   @p n modulo @p{__LIBC_MEM_WORD} of them, with @p{rep stosb}, and return
 *   @p s in @p{rax}.
 *   @traced_from{HLRQ_LIBC_MEMSET_X86_64_MEMSET_01}
 *
 * @design
 * 1. Set @p{r8} to @p s, which is in @p{rdi}: the value to return.
 *    @llrref{LLRQ_LIBC_MEMSET_X86_64_MEMSET_01}
 * 2. Set all bytes of @p{rax} to the value:
 *    @llrref{LLRQ_LIBC_MEMSET_X86_64_MEMSET_01}
 *    1. Set @p{eax} to the lowest byte of @p c, @p{sil}, with zeros above it.
 *    2. Set @p{rcx} to @p{__LIBC_MEM_BYTES}.
 *    3. Multiply @p{rax} by @p{rcx}.
 * 3. Set the whole pieces of @p{__LIBC_MEM_WORD} bytes:
 *    @llrref{LLRQ_LIBC_MEMSET_X86_64_MEMSET_01}
 *    1. Set @p{rcx} to @p{rdx}, the number of bytes.
 *    2. Shift @p{rcx} right by @p{__LIBC_MEM_WORD_SHIFT} bits: it is the number
 *       of pieces.
 *    3. Store @p{rax} in @p{rcx} pieces of 8 bytes from @p{rdi} on
 *       (@p{rep stosq}). The address is then behind the last piece.
 * 4. Set the bytes that are left: @llrref{LLRQ_LIBC_MEMSET_X86_64_MEMSET_01}
 *    1. Set @p{rcx} to @p{rdx}.
 *    2. Keep only the bits @p{__LIBC_MEM_WORD - 1} of @p{rcx}: it is the number
 *       of these bytes, 0 to 7.
 *    3. Store @p{al} in @p{rcx} bytes from @p{rdi} on (@p{rep stosb}).
 * 5. Set @p{rax} to @p{r8}. @llrref{LLRQ_LIBC_MEMSET_X86_64_MEMSET_01}
 * 6. Return. @llrref{LLRQ_LIBC_MEMSET_X86_64_MEMSET_01}
 *
 * @calls
 * None.
 */
#ifdef __DOXYGEN__
void *memset(void *s, int c, size_t n);
#else
    .text
    .globl memset
    .type memset, @function
memset:
    movq %rdi, %r8
    movzbl %sil, %eax
    movabsq $__LIBC_MEM_BYTES, %rcx
    imulq %rcx, %rax
    movq %rdx, %rcx
    shrq $__LIBC_MEM_WORD_SHIFT, %rcx
    rep stosq
    movq %rdx, %rcx
    andq $(__LIBC_MEM_WORD - 1), %rcx
    rep stosb
    movq %r8, %rax
    ret
    .size memset, . - memset
#endif
