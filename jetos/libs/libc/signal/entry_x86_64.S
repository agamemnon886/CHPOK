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
 * x86_64, in assembly (AT&T syntax). The kernel has stored the general
 * registers of the thread; its floating-point registers are stored here.
 *
 * Doxygen reads this file as C (Doxyfile.libc_SRD and Doxyfile.libc_SDD in
 * jetos/libs/libc/docs), with __DOXYGEN__ defined: it finds the header of
 * each function before its prototype, which stands there for its code.
 */

/**
 * @file
 * Where the kernel enters libc for a signal, on x86_64.
 */

#include <arch/signal_entry.h>
#include <uapi/signal_types.h>

/**
 * @funcname __libc_signal_entry
 *
 * @description
 * Where the kernel enters the library in a thread that it interrupts for a
 * signal. The address of what the kernel has stored, a jet_signal_context_t, is
 * in rdi and in the stack pointer, which is a multiple of 16. This isn't a
 * call: nobody waits for the routine to return.
 *
 * The kernel has stored the general registers. The routine stores those of the
 * x87 and of SSE below them, calls the function that handles signals, and
 * restores them. A syscall restores the others, and the thread goes on. It only
 * comes back if the memory of the thread is destroyed: then the instruction ud2
 * ends it.
 *
 * @globals
 * None.
 *
 * @locals
 * None.
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_ENTRY_X86_64___LIBC_SIGNAL_ENTRY_01}: When the kernel
 *   enters it in a thread that a signal has interrupted,
 *   @p{__libc_signal_entry()} shall let @p{__libc_signal_dispatch()} handle the
 *   signals, with what the kernel has stored.
 *   @traced_from{SRQ_LIBC_SIGNAL_024}
 *   @traces_to{LLRQ_LIBC_ENTRY_X86_64___LIBC_SIGNAL_ENTRY_02}
 * - @hlrid{HLRQ_LIBC_ENTRY_X86_64___LIBC_SIGNAL_ENTRY_02}: After that,
 *   @p{__libc_signal_entry()} shall let the thread go on where it was
 *   interrupted, with the same general and floating-point registers.
 *   @traced_from{SRQ_LIBC_SIGNAL_036}
 *   @traces_to{LLRQ_LIBC_ENTRY_X86_64___LIBC_SIGNAL_ENTRY_01,
 *     LLRQ_LIBC_ENTRY_X86_64___LIBC_SIGNAL_ENTRY_03}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_ENTRY_X86_64___LIBC_SIGNAL_ENTRY_01}:
 *   @p{__libc_signal_entry()} shall store the floating-point registers and
 *   their status with @p fxsave64 on the stack, below the stored general
 *   registers, and load them again with @p fxrstor64 after the call of
 *   @p{__libc_signal_dispatch()}.
 *   @traced_from{HLRQ_LIBC_ENTRY_X86_64___LIBC_SIGNAL_ENTRY_02}
 * - @llrid{LLRQ_LIBC_ENTRY_X86_64___LIBC_SIGNAL_ENTRY_02}:
 *   @p{__libc_signal_entry()} shall call @p{__libc_signal_dispatch()} once with
 *   the address in rdi.
 *   @traced_from{HLRQ_LIBC_ENTRY_X86_64___LIBC_SIGNAL_ENTRY_01}
 * - @llrid{LLRQ_LIBC_ENTRY_X86_64___LIBC_SIGNAL_ENTRY_03}: Then
 *   @p{__libc_signal_entry()} shall make the syscall @p{JET_SIGNAL_RETURN_ID}
 *   with this address in rbx, and execute @p ud2 if it returns.
 *   @traced_from{HLRQ_LIBC_ENTRY_X86_64___LIBC_SIGNAL_ENTRY_02}
 *
 * @design
 * 1. Copy rdi, the address of what the kernel has stored, to rbx, which the
 *    function keeps. @llrref{LLRQ_LIBC_ENTRY_X86_64___LIBC_SIGNAL_ENTRY_02},
 *    @llrref{LLRQ_LIBC_ENTRY_X86_64___LIBC_SIGNAL_ENTRY_03}
 * 2. Set rbp to 0: a debugger finds no caller.
 *    @llrref{LLRQ_LIBC_ENTRY_X86_64___LIBC_SIGNAL_ENTRY_02}
 * 3. Subtract @p{__LIBC_FXSAVE_SIZE} from rsp.
 *    @llrref{LLRQ_LIBC_ENTRY_X86_64___LIBC_SIGNAL_ENTRY_01}
 * 4. Store the registers of the x87 and of SSE at rsp.
 *    @llrref{LLRQ_LIBC_ENTRY_X86_64___LIBC_SIGNAL_ENTRY_01}
 * 5. Call @p{__libc_signal_dispatch()} with the argument in rdi.
 *    @llrref{LLRQ_LIBC_ENTRY_X86_64___LIBC_SIGNAL_ENTRY_02}
 * 6. Load the registers of the x87 and of SSE from rsp.
 *    @llrref{LLRQ_LIBC_ENTRY_X86_64___LIBC_SIGNAL_ENTRY_01}
 * 7. Set eax to @p{JET_SIGNAL_RETURN_ID}.
 *    @llrref{LLRQ_LIBC_ENTRY_X86_64___LIBC_SIGNAL_ENTRY_03}
 * 8. Make the syscall, with the software interrupt @p{__LIBC_SYSCALL_VECTOR}.
 *    @llrref{LLRQ_LIBC_ENTRY_X86_64___LIBC_SIGNAL_ENTRY_03}
 * 9. Execute an invalid instruction.
 *    @llrref{LLRQ_LIBC_ENTRY_X86_64___LIBC_SIGNAL_ENTRY_03}
 *
 * @calls
 * - `__libc_signal_dispatch()`
 */
#ifdef __DOXYGEN__
void __libc_signal_entry(void);
#else
    .text
    .globl __libc_signal_entry
    .type __libc_signal_entry, @function
__libc_signal_entry:
    movq %rdi, %rbx
    xorl %ebp, %ebp
    subq $__LIBC_FXSAVE_SIZE, %rsp
    fxsave64 (%rsp)
    call __libc_signal_dispatch
    fxrstor64 (%rsp)
    movl $JET_SIGNAL_RETURN_ID, %eax
    int $__LIBC_SYSCALL_VECTOR
    ud2
    .size __libc_signal_entry, . - __libc_signal_entry
#endif
