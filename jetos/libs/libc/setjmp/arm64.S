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
 * libpok/libc/setjmp/arm64.S; the comments name the files by their new places;
 * a comment names the new place of the documents of the library.
 *
 * Modified by Kirill Brazhnikov, 2026-12-27: the comments use the present names
 * of the libraries.
 */

/*
 * setjmp() and longjmp() of libc on arm64, in assembly (the
 * A64 syntax of GNU as): they work on the registers that a C function would
 * change itself. The places of the registers in a jump buffer are the
 * macros __JB_* of <arch/setjmp.h> (jetos/libs/include/arm64), which
 * <setjmp.h> includes.
 *
 * Doxygen reads this file as C (Doxyfile.libc_SRD and Doxyfile.libc_SDD in
 * jetos/libs/libc/docs), with __DOXYGEN__ defined: it finds the header of
 * each function before its prototype, which stands there for its code.
 */

/**
 * @file
 * setjmp() and longjmp() of libc on arm64.
 */

#include <setjmp.h>

/**
 * @funcname setjmp
 *
 * @description
 * Saves the environment of its caller in @p env, for a later call of
 * @p longjmp(): the registers that a function must preserve (@p x19 to
 * @p x28, the frame pointer @p x29, @p d8 to @p d15), the link register
 * @p x30, the address that @p setjmp() returns to, and the stack pointer.
 * Called directly, it returns 0; @p longjmp() makes it return again, with
 * a value other than 0. It is written in assembly.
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
 * - @hlrid{HLRQ_LIBC_ARM64_SETJMP_01}: When it is called, @p setjmp()
 *   shall store the environment of its caller in @p env (the registers
 *   @p x19 to @p x30, @p d8 to @p d15 and the stack pointer, with the
 *   address that @p setjmp() returns to in @p x30) and return 0.
 *   @traced_from{SRQ_LIBC_SETJMP_001}
 *   @traces_to{LLRQ_LIBC_ARM64_SETJMP_01}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_ARM64_SETJMP_01}: @p setjmp() shall store the pairs
 *   @p x19 and @p x20, @p x21 and @p x22, @p x23 and @p x24, @p x25 and
 *   @p x26, @p x27 and @p x28, and @p x29 and @p x30 at the offsets
 *   @p{__JB_X19}, @p{__JB_X21}, @p{__JB_X23}, @p{__JB_X25}, @p{__JB_X27}
 *   and @p{__JB_X29} of @p env, @p sp at the offset @p{__JB_SP}, the pairs
 *   @p d8 and @p d9, @p d10 and @p d11, @p d12 and @p d13, and @p d14 and
 *   @p d15 at the offsets @p{__JB_D8}, @p{__JB_D10}, @p{__JB_D12} and
 *   @p{__JB_D14}, and return 0 in @p w0.
 *   @traced_from{HLRQ_LIBC_ARM64_SETJMP_01}
 *
 * @design
 * 1. Store the environment of the caller in @p env, whose address is in
 *    @p{x0}: @llrref{LLRQ_LIBC_ARM64_SETJMP_01}
 *    1. Store @p x19 and @p x20 at the offset @p{__JB_X19} of @p env.
 *    2. Store @p x21 and @p x22 at the offset @p{__JB_X21} of @p env.
 *    3. Store @p x23 and @p x24 at the offset @p{__JB_X23} of @p env.
 *    4. Store @p x25 and @p x26 at the offset @p{__JB_X25} of @p env.
 *    5. Store @p x27 and @p x28 at the offset @p{__JB_X27} of @p env.
 *    6. Store @p x29 and @p x30 at the offset @p{__JB_X29} of @p env.
 *    7. Set @p x2 to @p sp.
 *    8. Store @p x2 at the offset @p{__JB_SP} of @p env.
 *    9. Store @p d8 and @p d9 at the offset @p{__JB_D8} of @p env.
 *    10. Store @p d10 and @p d11 at the offset @p{__JB_D10} of @p env.
 *    11. Store @p d12 and @p d13 at the offset @p{__JB_D12} of @p env.
 *    12. Store @p d14 and @p d15 at the offset @p{__JB_D14} of @p env.
 * 2. Set @p w0 to 0. @llrref{LLRQ_LIBC_ARM64_SETJMP_01}
 * 3. Return. @llrref{LLRQ_LIBC_ARM64_SETJMP_01}
 *
 * @calls
 * None.
 */
#ifdef __DOXYGEN__
int setjmp(jmp_buf env);
#else
    .text
    .balign __JB_INSN
    .globl setjmp
    .type setjmp, %function
setjmp:
    stp x19, x20, [x0, #__JB_X19]
    stp x21, x22, [x0, #__JB_X21]
    stp x23, x24, [x0, #__JB_X23]
    stp x25, x26, [x0, #__JB_X25]
    stp x27, x28, [x0, #__JB_X27]
    stp x29, x30, [x0, #__JB_X29]
    mov x2, sp
    str x2, [x0, #__JB_SP]
    stp d8, d9, [x0, #__JB_D8]
    stp d10, d11, [x0, #__JB_D10]
    stp d12, d13, [x0, #__JB_D12]
    stp d14, d15, [x0, #__JB_D14]
    mov w0, wzr
    ret
    .size setjmp, . - setjmp
#endif

/**
 * @funcname longjmp
 *
 * @description
 * Restores the environment that @p setjmp() stored in @p env and goes on
 * there: that call of @p setjmp() returns again, with the value @p val, or
 * 1 if @p val is 0. The registers that a function must preserve, the link
 * register and the stack pointer get the values stored in @p env, and
 * @p longjmp() returns to the address in the link register, the one that
 * @p setjmp() returned to; it never returns to its caller. It is written in
 * assembly.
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
 * - @hlrid{HLRQ_LIBC_ARM64_LONGJMP_01}: If @p val is not 0, @p longjmp()
 *   shall make the call of @p setjmp() that stored @p env return again,
 *   with the value @p val, and with the registers @p x19 to @p x30, @p d8
 *   to @p d15 and the stack pointer stored in @p env.
 *   @traced_from{SRQ_LIBC_SETJMP_002}
 *   @traces_to{LLRQ_LIBC_ARM64_LONGJMP_01, LLRQ_LIBC_ARM64_LONGJMP_02}
 * - @hlrid{HLRQ_LIBC_ARM64_LONGJMP_02}: If @p val is 0, @p longjmp() shall
 *   make the call of @p setjmp() that stored @p env return again, with the
 *   value 1, and with the registers @p x19 to @p x30, @p d8 to @p d15 and
 *   the stack pointer stored in @p env.
 *   @traced_from{SRQ_LIBC_SETJMP_002}
 *   @traces_to{LLRQ_LIBC_ARM64_LONGJMP_01, LLRQ_LIBC_ARM64_LONGJMP_03}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_ARM64_LONGJMP_01}: @p longjmp() shall load the pairs
 *   @p x19 and @p x20, @p x21 and @p x22, @p x23 and @p x24, @p x25 and
 *   @p x26, @p x27 and @p x28, and @p x29 and @p x30 from the offsets
 *   @p{__JB_X19}, @p{__JB_X21}, @p{__JB_X23}, @p{__JB_X25}, @p{__JB_X27}
 *   and @p{__JB_X29} of @p env, @p sp from the offset @p{__JB_SP}, the
 *   pairs @p d8 and @p d9, @p d10 and @p d11, @p d12 and @p d13, and @p d14
 *   and @p d15 from the offsets @p{__JB_D8}, @p{__JB_D10}, @p{__JB_D12} and
 *   @p{__JB_D14}, and return to the address loaded into @p x30.
 *   @traced_from{HLRQ_LIBC_ARM64_LONGJMP_01, HLRQ_LIBC_ARM64_LONGJMP_02}
 * - @llrid{LLRQ_LIBC_ARM64_LONGJMP_02}: If @p val is not 0, @p longjmp()
 *   shall set @p w0 to @p val before the return.
 *   @traced_from{HLRQ_LIBC_ARM64_LONGJMP_01}
 * - @llrid{LLRQ_LIBC_ARM64_LONGJMP_03}: If @p val is 0, @p longjmp() shall
 *   set @p w0 to @p{__JB_VAL_FOR_ZERO} before the return.
 *   @traced_from{HLRQ_LIBC_ARM64_LONGJMP_02}
 *
 * @design
 * 1. Restore the registers from @p env, whose address is in @p{x0}:
 *    @llrref{LLRQ_LIBC_ARM64_LONGJMP_01}
 *    1. Load @p x19 and @p x20 from the offset @p{__JB_X19} of @p env.
 *    2. Load @p x21 and @p x22 from the offset @p{__JB_X21} of @p env.
 *    3. Load @p x23 and @p x24 from the offset @p{__JB_X23} of @p env.
 *    4. Load @p x25 and @p x26 from the offset @p{__JB_X25} of @p env.
 *    5. Load @p x27 and @p x28 from the offset @p{__JB_X27} of @p env.
 *    6. Load @p x29 and @p x30 from the offset @p{__JB_X29} of @p env.
 *    7. Load @p x2 from the offset @p{__JB_SP} of @p env.
 *    8. Set @p sp to @p x2.
 *    9. Load @p d8 and @p d9 from the offset @p{__JB_D8} of @p env.
 *    10. Load @p d10 and @p d11 from the offset @p{__JB_D10} of @p env.
 *    11. Load @p d12 and @p d13 from the offset @p{__JB_D12} of @p env.
 *    12. Load @p d14 and @p d15 from the offset @p{__JB_D14} of @p env.
 * 2. Set @p w0 to @p val, which is in @p{w1}.
 *    @llrref{LLRQ_LIBC_ARM64_LONGJMP_02},
 *    @llrref{LLRQ_LIBC_ARM64_LONGJMP_03}
 * 3. If @p w0 is 0: @llrref{LLRQ_LIBC_ARM64_LONGJMP_03}
 *    1. Set @p w0 to @p{__JB_VAL_FOR_ZERO}.
 * 4. Return to the address in @p x30.
 *    @llrref{LLRQ_LIBC_ARM64_LONGJMP_01}
 *
 * @calls
 * None.
 */
#ifdef __DOXYGEN__
void longjmp(jmp_buf env, int val);
#else
    .text
    .balign __JB_INSN
    .globl longjmp
    .type longjmp, %function
longjmp:
    ldp x19, x20, [x0, #__JB_X19]
    ldp x21, x22, [x0, #__JB_X21]
    ldp x23, x24, [x0, #__JB_X23]
    ldp x25, x26, [x0, #__JB_X25]
    ldp x27, x28, [x0, #__JB_X27]
    ldp x29, x30, [x0, #__JB_X29]
    ldr x2, [x0, #__JB_SP]
    mov sp, x2
    ldp d8, d9, [x0, #__JB_D8]
    ldp d10, d11, [x0, #__JB_D10]
    ldp d12, d13, [x0, #__JB_D12]
    ldp d14, d15, [x0, #__JB_D14]
    mov w0, w1
    cbnz w0, .Llongjmp_return
    mov w0, #__JB_VAL_FOR_ZERO
.Llongjmp_return:
    ret
    .size longjmp, . - longjmp
#endif
