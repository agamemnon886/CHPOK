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
 * Where the kernel enters the library in a thread that a signal interrupts, on
 * arm64, in assembly. The kernel has stored the general registers of the
 * thread; its floating-point registers are stored here.
 *
 * Doxygen reads this file as C (Doxyfile.libc_SRD and Doxyfile.libc_SDD in
 * jetos/libs/libc/docs), with __DOXYGEN__ defined: it finds the header of
 * each function before its prototype, which stands there for its code.
 */

/**
 * @file
 * Where the kernel enters libc for a signal, on arm64.
 */

#include <arch/signal_entry.h>
#include <uapi/signal_types.h>

/**
 * @funcname __libc_signal_entry
 *
 * @description
 * Where the kernel enters the library in a thread that it interrupts for a
 * signal. The address of what the kernel has stored, a jet_signal_context_t, is
 * in x0 and in the stack pointer, which is a multiple of 16. This isn't a call:
 * nobody waits for the routine to return.
 *
 * The kernel has stored the general registers. The routine stores the
 * floating-point ones below them, calls the function that handles signals, and
 * restores them. A syscall restores the others, and the thread goes on. It only
 * comes back if the memory of the thread is destroyed: then the instruction udf
 * ends it.
 *
 * @globals
 * None.
 *
 * @locals
 * None.
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_ENTRY_ARM64___LIBC_SIGNAL_ENTRY_01}: When the kernel
 *   enters it in a thread that a signal has interrupted,
 *   @p{__libc_signal_entry()} shall let @p{__libc_signal_dispatch()} handle the
 *   signals, with what the kernel has stored.
 *   @traced_from{SRQ_LIBC_SIGNAL_024}
 *   @traces_to{LLRQ_LIBC_ENTRY_ARM64___LIBC_SIGNAL_ENTRY_02}
 * - @hlrid{HLRQ_LIBC_ENTRY_ARM64___LIBC_SIGNAL_ENTRY_02}: After that,
 *   @p{__libc_signal_entry()} shall let the thread go on where it was
 *   interrupted, with the same general and floating-point registers.
 *   @traced_from{SRQ_LIBC_SIGNAL_036}
 *   @traces_to{LLRQ_LIBC_ENTRY_ARM64___LIBC_SIGNAL_ENTRY_01,
 *     LLRQ_LIBC_ENTRY_ARM64___LIBC_SIGNAL_ENTRY_03}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_ENTRY_ARM64___LIBC_SIGNAL_ENTRY_01}:
 *   @p{__libc_signal_entry()} shall store FPSR, FPCR and q0 to q31 on the
 *   stack, below the stored general registers, and load them again after the
 *   call of @p{__libc_signal_dispatch()}.
 *   @traced_from{HLRQ_LIBC_ENTRY_ARM64___LIBC_SIGNAL_ENTRY_02}
 * - @llrid{LLRQ_LIBC_ENTRY_ARM64___LIBC_SIGNAL_ENTRY_02}:
 *   @p{__libc_signal_entry()} shall call @p{__libc_signal_dispatch()} once with
 *   the address in x0.
 *   @traced_from{HLRQ_LIBC_ENTRY_ARM64___LIBC_SIGNAL_ENTRY_01}
 * - @llrid{LLRQ_LIBC_ENTRY_ARM64___LIBC_SIGNAL_ENTRY_03}: Then
 *   @p{__libc_signal_entry()} shall make the syscall @p{JET_SIGNAL_RETURN_ID}
 *   with this address in x1, and execute @p udf if it returns.
 *   @traced_from{HLRQ_LIBC_ENTRY_ARM64___LIBC_SIGNAL_ENTRY_02}
 *
 * @design
 * 1. Copy x0, the address of what the kernel has stored, to x19, which the
 *    function keeps. @llrref{LLRQ_LIBC_ENTRY_ARM64___LIBC_SIGNAL_ENTRY_02},
 *    @llrref{LLRQ_LIBC_ENTRY_ARM64___LIBC_SIGNAL_ENTRY_03}
 * 2. Set x29 to 0: a debugger finds no caller.
 *    @llrref{LLRQ_LIBC_ENTRY_ARM64___LIBC_SIGNAL_ENTRY_02}
 * 3. Set x30 to 0. @llrref{LLRQ_LIBC_ENTRY_ARM64___LIBC_SIGNAL_ENTRY_02}
 * 4. Subtract @p{__LIBC_FP_SIZE} from sp.
 *    @llrref{LLRQ_LIBC_ENTRY_ARM64___LIBC_SIGNAL_ENTRY_01}
 * 5. Store q0 to q31, two at a time, at their places @p{__LIBC_FP_PLACE(n)}
 *    above sp. @llrref{LLRQ_LIBC_ENTRY_ARM64___LIBC_SIGNAL_ENTRY_01}
 * 6. Copy FPSR to x1. @llrref{LLRQ_LIBC_ENTRY_ARM64___LIBC_SIGNAL_ENTRY_01}
 * 7. Copy FPCR to x2. @llrref{LLRQ_LIBC_ENTRY_ARM64___LIBC_SIGNAL_ENTRY_01}
 * 8. Store x1 and x2 at sp.
 *    @llrref{LLRQ_LIBC_ENTRY_ARM64___LIBC_SIGNAL_ENTRY_01}
 * 9. Call @p{__libc_signal_dispatch()} with the argument in x0.
 *    @llrref{LLRQ_LIBC_ENTRY_ARM64___LIBC_SIGNAL_ENTRY_02}
 * 10. Load x1 and x2 from sp.
 *     @llrref{LLRQ_LIBC_ENTRY_ARM64___LIBC_SIGNAL_ENTRY_01}
 * 11. Copy x1 to FPSR. @llrref{LLRQ_LIBC_ENTRY_ARM64___LIBC_SIGNAL_ENTRY_01}
 * 12. Copy x2 to FPCR. @llrref{LLRQ_LIBC_ENTRY_ARM64___LIBC_SIGNAL_ENTRY_01}
 * 13. Load q0 to q31, two at a time, from their places.
 *     @llrref{LLRQ_LIBC_ENTRY_ARM64___LIBC_SIGNAL_ENTRY_01}
 * 14. Set x0 to @p{JET_SIGNAL_RETURN_ID}.
 *     @llrref{LLRQ_LIBC_ENTRY_ARM64___LIBC_SIGNAL_ENTRY_03}
 * 15. Copy x19 to x1. @llrref{LLRQ_LIBC_ENTRY_ARM64___LIBC_SIGNAL_ENTRY_03}
 * 16. Make the syscall, with the instruction @p{svc}.
 *     @llrref{LLRQ_LIBC_ENTRY_ARM64___LIBC_SIGNAL_ENTRY_03}
 * 17. Execute an invalid instruction.
 *     @llrref{LLRQ_LIBC_ENTRY_ARM64___LIBC_SIGNAL_ENTRY_03}
 *
 * @calls
 * - `__libc_signal_dispatch()`
 */
#ifdef __DOXYGEN__
void __libc_signal_entry(void);
#else
    .text
    .globl __libc_signal_entry
    .type __libc_signal_entry, %function
__libc_signal_entry:
    mov x19, x0
    mov x29, #0
    mov x30, #0
    sub sp, sp, #__LIBC_FP_SIZE
    stp q0, q1, [sp, #__LIBC_FP_PLACE(0)]
    stp q2, q3, [sp, #__LIBC_FP_PLACE(2)]
    stp q4, q5, [sp, #__LIBC_FP_PLACE(4)]
    stp q6, q7, [sp, #__LIBC_FP_PLACE(6)]
    stp q8, q9, [sp, #__LIBC_FP_PLACE(8)]
    stp q10, q11, [sp, #__LIBC_FP_PLACE(10)]
    stp q12, q13, [sp, #__LIBC_FP_PLACE(12)]
    stp q14, q15, [sp, #__LIBC_FP_PLACE(14)]
    stp q16, q17, [sp, #__LIBC_FP_PLACE(16)]
    stp q18, q19, [sp, #__LIBC_FP_PLACE(18)]
    stp q20, q21, [sp, #__LIBC_FP_PLACE(20)]
    stp q22, q23, [sp, #__LIBC_FP_PLACE(22)]
    stp q24, q25, [sp, #__LIBC_FP_PLACE(24)]
    stp q26, q27, [sp, #__LIBC_FP_PLACE(26)]
    stp q28, q29, [sp, #__LIBC_FP_PLACE(28)]
    stp q30, q31, [sp, #__LIBC_FP_PLACE(30)]
    mrs x1, fpsr
    mrs x2, fpcr
    stp x1, x2, [sp]
    bl __libc_signal_dispatch
    ldp x1, x2, [sp]
    msr fpsr, x1
    msr fpcr, x2
    ldp q0, q1, [sp, #__LIBC_FP_PLACE(0)]
    ldp q2, q3, [sp, #__LIBC_FP_PLACE(2)]
    ldp q4, q5, [sp, #__LIBC_FP_PLACE(4)]
    ldp q6, q7, [sp, #__LIBC_FP_PLACE(6)]
    ldp q8, q9, [sp, #__LIBC_FP_PLACE(8)]
    ldp q10, q11, [sp, #__LIBC_FP_PLACE(10)]
    ldp q12, q13, [sp, #__LIBC_FP_PLACE(12)]
    ldp q14, q15, [sp, #__LIBC_FP_PLACE(14)]
    ldp q16, q17, [sp, #__LIBC_FP_PLACE(16)]
    ldp q18, q19, [sp, #__LIBC_FP_PLACE(18)]
    ldp q20, q21, [sp, #__LIBC_FP_PLACE(20)]
    ldp q22, q23, [sp, #__LIBC_FP_PLACE(22)]
    ldp q24, q25, [sp, #__LIBC_FP_PLACE(24)]
    ldp q26, q27, [sp, #__LIBC_FP_PLACE(26)]
    ldp q28, q29, [sp, #__LIBC_FP_PLACE(28)]
    ldp q30, q31, [sp, #__LIBC_FP_PLACE(30)]
    mov x0, #JET_SIGNAL_RETURN_ID
    mov x1, x19
    svc #0
    udf #0
    .size __libc_signal_entry, . - __libc_signal_entry
#endif
