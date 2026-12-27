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
 *
 * Modified by Kirill Brazhnikov, 2026-12-24: the prototype of longjmp() has no
 * _Noreturn.
 *
 * Modified by Kirill Brazhnikov, 2026-12-25: it includes <setjmp.h>, which has
 * the macros that are the same on both architectures.
 *
 * Modified by Kirill Brazhnikov, 2026-12-26: moved from
 * libpok/libc/setjmp/x86_64.S; the comments name the files by their new places;
 * a comment names the new place of the documents of the library.
 *
 * Modified by Kirill Brazhnikov, 2026-12-27: the comments use the present names
 * of the libraries.
 */

/*
 * setjmp() and longjmp() of libc on x86_64, in assembly (AT&T syntax): they
 * work on the registers that a C function would change itself. The places of
 * the registers in a jump buffer are the macros __JB_* of <arch/setjmp.h>
 * (jetos/libs/include/x86_64), which <setjmp.h> includes.
 *
 * Doxygen reads this file as C (Doxyfile.libc_SRD and Doxyfile.libc_SDD in
 * jetos/libs/libc/docs), with __DOXYGEN__ defined: it finds the header of
 * each function before its prototype, which stands there for its code.
 */

/**
 * @file
 * setjmp() and longjmp() of libc on x86_64.
 */

#include <setjmp.h>

/**
 * @funcname setjmp
 *
 * @description
 * Saves the environment of its caller in @p env, for a later call of
 * @p longjmp(): the registers that a function must preserve (@p rbx,
 * @p rbp and @p r12 to @p r15), the stack pointer of the caller and the
 * address that @p setjmp() returns to. Called directly, it returns 0;
 * @p longjmp() makes it return again, with a value other than 0. It is
 * written in assembly.
 *
 * @params
 * @table
 * @row{env, jmp_buf, [out] The jump buffer that receives the environment}
 * @endtable
 *
 * @return 0 when called directly; when @p longjmp() restores @p env, the
 * value that it passes, never 0.
 *
 * @globals
 * None.
 *
 * @locals
 * None.
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_X86_64_SETJMP_01}: When it is called, @p setjmp()
 *   shall store the environment of its caller in @p env (the registers
 *   @p rbx, @p rbp, @p r12, @p r13, @p r14 and @p r15, the stack pointer
 *   of the caller and the address that @p setjmp() returns to) and return
 *   0.
 *   @traced_from{SRQ_LIBC_SETJMP_001}
 *   @traces_to{LLRQ_LIBC_X86_64_SETJMP_01}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_X86_64_SETJMP_01}: @p setjmp() shall store @p rbx,
 *   @p rbp, @p r12, @p r13, @p r14 and @p r15 at the offsets @p{__JB_RBX},
 *   @p{__JB_RBP}, @p{__JB_R12}, @p{__JB_R13}, @p{__JB_R14} and @p{__JB_R15} of
 *   @p env, @p rsp plus @p{__JB_SLOT} (the stack pointer of its caller) at
 *   the offset @p{__JB_RSP}, and the return address at the top of the stack
 *   at the offset @p{__JB_RIP}, and return 0 in @p eax.
 *   @traced_from{HLRQ_LIBC_X86_64_SETJMP_01}
 *
 * @design
 * 1. Store the environment of the caller in @p env, whose address is in
 *    @p{rdi}: @llrref{LLRQ_LIBC_X86_64_SETJMP_01}
 *    1. Store @p rbx at the offset @p{__JB_RBX} of @p env.
 *    2. Store @p rbp at the offset @p{__JB_RBP} of @p env.
 *    3. Store @p r12 at the offset @p{__JB_R12} of @p env.
 *    4. Store @p r13 at the offset @p{__JB_R13} of @p env.
 *    5. Store @p r14 at the offset @p{__JB_R14} of @p env.
 *    6. Store @p r15 at the offset @p{__JB_R15} of @p env.
 *    7. Set @p rdx to @p rsp plus @p{__JB_SLOT}, the stack pointer of the
 *       caller after the return.
 *    8. Store @p rdx at the offset @p{__JB_RSP} of @p env.
 *    9. Load the return address, at the top of the stack, into @p rdx.
 *    10. Store @p rdx at the offset @p{__JB_RIP} of @p env.
 * 2. Set @p eax to 0. @llrref{LLRQ_LIBC_X86_64_SETJMP_01}
 * 3. Return. @llrref{LLRQ_LIBC_X86_64_SETJMP_01}
 *
 * @calls
 * None.
 */
#ifdef __DOXYGEN__
int setjmp(jmp_buf env);
#else
    .text
    .globl setjmp
    .type setjmp, @function
setjmp:
    movq %rbx, __JB_RBX(%rdi)
    movq %rbp, __JB_RBP(%rdi)
    movq %r12, __JB_R12(%rdi)
    movq %r13, __JB_R13(%rdi)
    movq %r14, __JB_R14(%rdi)
    movq %r15, __JB_R15(%rdi)
    leaq __JB_SLOT(%rsp), %rdx
    movq %rdx, __JB_RSP(%rdi)
    movq (%rsp), %rdx
    movq %rdx, __JB_RIP(%rdi)
    xorl %eax, %eax
    ret
    .size setjmp, . - setjmp
#endif

/**
 * @funcname longjmp
 *
 * @description
 * Restores the environment that @p setjmp() stored in @p env and goes on
 * there: that call of @p setjmp() returns again, with the value @p val, or
 * 1 if @p val is 0. The registers that a function must preserve and the
 * stack pointer get the values stored in @p env, and @p longjmp() jumps to
 * the address that @p setjmp() returned to; it never returns to its
 * caller. It is written in assembly.
 *
 * @params
 * @table
 * @row{env, jmp_buf, [in] The jump buffer that @p setjmp() filled}
 * @row{val, int, [in] The value for @p setjmp() to return, 1 if it is 0}
 * @endtable
 *
 * @globals
 * None.
 *
 * @locals
 * None.
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_X86_64_LONGJMP_01}: If @p val is not 0, @p longjmp()
 *   shall make the call of @p setjmp() that stored @p env return again,
 *   with the value @p val, and with the registers @p rbx, @p rbp, @p r12,
 *   @p r13, @p r14 and @p r15 and the stack pointer stored in @p env.
 *   @traced_from{SRQ_LIBC_SETJMP_002}
 *   @traces_to{LLRQ_LIBC_X86_64_LONGJMP_01, LLRQ_LIBC_X86_64_LONGJMP_02}
 * - @hlrid{HLRQ_LIBC_X86_64_LONGJMP_02}: If @p val is 0, @p longjmp()
 *   shall make the call of @p setjmp() that stored @p env return again,
 *   with the value 1, and with the registers @p rbx, @p rbp, @p r12,
 *   @p r13, @p r14 and @p r15 and the stack pointer stored in @p env.
 *   @traced_from{SRQ_LIBC_SETJMP_002}
 *   @traces_to{LLRQ_LIBC_X86_64_LONGJMP_01, LLRQ_LIBC_X86_64_LONGJMP_03}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_X86_64_LONGJMP_01}: @p longjmp() shall load @p rbx,
 *   @p rbp, @p r12, @p r13, @p r14, @p r15 and @p rsp from the offsets
 *   @p{__JB_RBX}, @p{__JB_RBP}, @p{__JB_R12}, @p{__JB_R13}, @p{__JB_R14},
 *   @p{__JB_R15} and @p{__JB_RSP} of @p env, and jump to the address stored at
 *   the offset @p{__JB_RIP} of @p env.
 *   @traced_from{HLRQ_LIBC_X86_64_LONGJMP_01, HLRQ_LIBC_X86_64_LONGJMP_02}
 * - @llrid{LLRQ_LIBC_X86_64_LONGJMP_02}: If @p val is not 0, @p longjmp()
 *   shall set @p eax to @p val before the jump.
 *   @traced_from{HLRQ_LIBC_X86_64_LONGJMP_01}
 * - @llrid{LLRQ_LIBC_X86_64_LONGJMP_03}: If @p val is 0, @p longjmp()
 *   shall set @p eax to @p{__JB_VAL_FOR_ZERO} before the jump.
 *   @traced_from{HLRQ_LIBC_X86_64_LONGJMP_02}
 *
 * @design
 * 1. Restore the registers from @p env, whose address is in @p{rdi}:
 *    @llrref{LLRQ_LIBC_X86_64_LONGJMP_01}
 *    1. Load @p rbx from the offset @p{__JB_RBX} of @p env.
 *    2. Load @p rbp from the offset @p{__JB_RBP} of @p env.
 *    3. Load @p r12 from the offset @p{__JB_R12} of @p env.
 *    4. Load @p r13 from the offset @p{__JB_R13} of @p env.
 *    5. Load @p r14 from the offset @p{__JB_R14} of @p env.
 *    6. Load @p r15 from the offset @p{__JB_R15} of @p env.
 *    7. Load @p rsp from the offset @p{__JB_RSP} of @p env.
 * 2. Set @p eax to @p val, which is in @p{esi}.
 *    @llrref{LLRQ_LIBC_X86_64_LONGJMP_02},
 *    @llrref{LLRQ_LIBC_X86_64_LONGJMP_03}
 * 3. If @p eax is 0: @llrref{LLRQ_LIBC_X86_64_LONGJMP_03}
 *    1. Set @p eax to @p{__JB_VAL_FOR_ZERO}.
 * 4. Jump to the address stored at the offset @p{__JB_RIP} of @p env.
 *    @llrref{LLRQ_LIBC_X86_64_LONGJMP_01}
 *
 * @calls
 * None.
 */
#ifdef __DOXYGEN__
void longjmp(jmp_buf env, int val);
#else
    .text
    .globl longjmp
    .type longjmp, @function
longjmp:
    movq __JB_RBX(%rdi), %rbx
    movq __JB_RBP(%rdi), %rbp
    movq __JB_R12(%rdi), %r12
    movq __JB_R13(%rdi), %r13
    movq __JB_R14(%rdi), %r14
    movq __JB_R15(%rdi), %r15
    movq __JB_RSP(%rdi), %rsp
    movl %esi, %eax
    testl %eax, %eax
    jnz .Llongjmp_jump
    movl $__JB_VAL_FOR_ZERO, %eax
.Llongjmp_jump:
    jmpq *__JB_RIP(%rdi)
    .size longjmp, . - longjmp
#endif
