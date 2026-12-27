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
	memset() of the kernel and of the hypervisor on x86_64, in assembly
	(AT&T syntax). The hypervisor has a link to this file
	(hypervisor/csps/x86_64/src).

	The string instructions go upwards: every function starts with the
	direction flag clear, which the ABI demands and which the entries of the
	kernel and of the hypervisor take care of. The address may have any
	alignment.

	Doxygen reads this file as C (misc/configs/docs/Doxyfile.common), with
	__DOXYGEN__ defined: it finds the header of the routine before its
	prototype, which stands there for its code.
*/

/**
 * @file
 * memset() of the kernel and of the hypervisor on x86_64.
 */

#include <common/string.h>

/**
 * @funcname memset
 *
 * @description
 * Sets a block of memory to a byte value (C standard). It is written in
 * assembly: it sets 8 bytes at a time, and then the last bytes one at a time.
 *
 * @params
 * @table
 * @row{dest, void *, [out] The memory (in rdi).}
 * @row{val, int, [in] The value, converted to unsigned char (in esi).}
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
 * - @hlrid{HLRQ_MEMSET_X86_64_MEMSET_01}: @p memset() shall set @p count bytes
 *   of a block of memory to a byte value, and give the block.
 *   @traced_from{SRQ_JET_LIB_001, SRQ_HV_LIB_001}
 *   @traces_to{LLRQ_MEMSET_X86_64_MEMSET_01}
 *
 * @llr
 * - @llrid{LLRQ_MEMSET_X86_64_MEMSET_01}: @p memset() shall store @p val
 *   converted to @p{unsigned char} in each of the @p count bytes at @p dest,
 *   from the first byte on: @p count divided by @p{JET_MEM_WORD} (rounded down)
 *   pieces of @p{JET_MEM_WORD} bytes with @p{rep stosq} and then the remaining
 *   bytes, @p count modulo @p{JET_MEM_WORD} of them, with @p{rep stosb}, and
 *   return @p dest in @p{rax}.
 *   @traced_from{HLRQ_MEMSET_X86_64_MEMSET_01}
 *
 * @design
 * 1. Set @p{r8} to @p dest, which is in @p{rdi}: the value to return.
 *    @llrref{LLRQ_MEMSET_X86_64_MEMSET_01}
 * 2. Set all bytes of @p{rax} to the value:
 *    @llrref{LLRQ_MEMSET_X86_64_MEMSET_01}
 *    1. Set @p{eax} to the lowest byte of @p val, @p{sil}, with zeros above it.
 *    2. Set @p{rcx} to @p{JET_MEM_BYTES}.
 *    3. Multiply @p{rax} by @p{rcx}.
 * 3. Set the whole pieces of @p{JET_MEM_WORD} bytes:
 *    @llrref{LLRQ_MEMSET_X86_64_MEMSET_01}
 *    1. Set @p{rcx} to @p{rdx}, the number of bytes.
 *    2. Shift @p{rcx} right by @p{JET_MEM_WORD_SHIFT} bits: it is the number of
 *       pieces.
 *    3. Store @p{rax} in @p{rcx} pieces of 8 bytes from @p{rdi} on
 *       (@p{rep stosq}). The address is then behind the last piece.
 * 4. Set the bytes that are left: @llrref{LLRQ_MEMSET_X86_64_MEMSET_01}
 *    1. Set @p{rcx} to @p{rdx}.
 *    2. Keep only the bits @p{JET_MEM_WORD - 1} of @p{rcx}: it is the number of
 *       these bytes, 0 to 7.
 *    3. Store @p{al} in @p{rcx} bytes from @p{rdi} on (@p{rep stosb}).
 * 5. Set @p{rax} to @p{r8}. @llrref{LLRQ_MEMSET_X86_64_MEMSET_01}
 * 6. Return. @llrref{LLRQ_MEMSET_X86_64_MEMSET_01}
 *
 * @calls
 * None.
 */
#ifdef __DOXYGEN__
void *memset(void *dest, int val, size_t count);
#else
    .text
    .globl memset
    .type memset, @function
memset:
    movq %rdi, %r8
    movzbl %sil, %eax
    movabsq $JET_MEM_BYTES, %rcx
    imulq %rcx, %rax
    movq %rdx, %rcx
    shrq $JET_MEM_WORD_SHIFT, %rcx
    rep stosq
    movq %rdx, %rcx
    andq $(JET_MEM_WORD - 1), %rcx
    rep stosb
    movq %r8, %rax
    ret
    .size memset, . - memset
#endif
