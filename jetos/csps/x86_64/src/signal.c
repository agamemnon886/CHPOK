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
	The registers of a process that takes a signal, on x86_64
	(<asp/signal.h>).
*/

/**
 * @file
 * The registers of a process that takes a signal.
 */

#include <asp/signal.h>
#include <asp/gdb.h>

/**
 * @funcname ja_signal_stack
 *
 * @description
 * Gives the stack pointer of a process.
 *
 * @params
 * @table
 * @row{frame, const interrupt_frame *, [in] The registers of the process.}
 * @endtable
 *
 * @return The stack pointer.
 *
 * @globals
 * None.
 *
 * @locals
 * None.
 *
 * @hlr
 * - @hlrid{HLRQ_SIGNAL_X86_64_JA_SIGNAL_STACK_01}: @p ja_signal_stack() shall
 *   return the stack pointer of the process whose registers are at @p frame.
 *   @traced_from{SRQ_JET_SIG_001}
 *   @traces_to{LLRQ_SIGNAL_X86_64_JA_SIGNAL_STACK_01}
 *
 * @llr
 * - @llrid{LLRQ_SIGNAL_X86_64_JA_SIGNAL_STACK_01}: @p ja_signal_stack() shall
 *   return @p rsp of @p frame.
 *   @traced_from{HLRQ_SIGNAL_X86_64_JA_SIGNAL_STACK_01}
 *
 * @design
 * 1. Return @p{frame->rsp}. @llrref{LLRQ_SIGNAL_X86_64_JA_SIGNAL_STACK_01}
 *
 * @calls
 * None.
 */
uint64_t ja_signal_stack(const interrupt_frame* frame)
{
    return frame->rsp;
}

/**
 * @funcname ja_signal_save
 *
 * @description
 * Stores the registers of a process that a signal interrupts.
 *
 * @params
 * @table
 * @row{frame, const interrupt_frame *, [in] The registers of the process.}
 * @row{context, jet_signal_context_t *, [out] Where they are stored.}
 * @endtable
 *
 * @globals
 * None.
 *
 * @locals
 * None.
 *
 * @hlr
 * - @hlrid{HLRQ_SIGNAL_X86_64_JA_SIGNAL_SAVE_01}: @p ja_signal_save() shall
 *   store the program counter, the stack pointer, the flags and all general
 *   registers of the process at @p context.
 *   @traced_from{SRQ_JET_SIG_001, SRQ_JET_SIG_006}
 *   @traces_to{LLRQ_SIGNAL_X86_64_JA_SIGNAL_SAVE_01,
 *     LLRQ_SIGNAL_X86_64_JA_SIGNAL_SAVE_02}
 *
 * @llr
 * - @llrid{LLRQ_SIGNAL_X86_64_JA_SIGNAL_SAVE_01}: @p ja_signal_save() shall
 *   set, in @p context, @p pc to @p rip, @p sp to @p rsp and @p flags to
 *   @p rflags of @p frame.
 *   @traced_from{HLRQ_SIGNAL_X86_64_JA_SIGNAL_SAVE_01}
 * - @llrid{LLRQ_SIGNAL_X86_64_JA_SIGNAL_SAVE_02}: @p ja_signal_save() shall set
 *   the first 15 elements of @p registers of @p context to @p rax, @p rbx,
 *   @p rcx, @p rdx, @p rsi, @p rdi, @p rbp and @p r8 to @p r15 of @p frame, in
 *   this order.
 *   @traced_from{HLRQ_SIGNAL_X86_64_JA_SIGNAL_SAVE_01}
 *
 * @design
 * 1. Set @p{context->pc} to @p{frame->rip}.
 *    @llrref{LLRQ_SIGNAL_X86_64_JA_SIGNAL_SAVE_01}
 * 2. Set @p{context->sp} to @p{frame->rsp}.
 *    @llrref{LLRQ_SIGNAL_X86_64_JA_SIGNAL_SAVE_01}
 * 3. Set @p{context->flags} to @p{frame->rflags}.
 *    @llrref{LLRQ_SIGNAL_X86_64_JA_SIGNAL_SAVE_01}
 * 4. Set @p{context->registers[0]} to @p{frame->rax}.
 *    @llrref{LLRQ_SIGNAL_X86_64_JA_SIGNAL_SAVE_02}
 * 5. Set @p{context->registers[1]} to @p{frame->rbx}.
 *    @llrref{LLRQ_SIGNAL_X86_64_JA_SIGNAL_SAVE_02}
 * 6. Set @p{context->registers[2]} to @p{frame->rcx}.
 *    @llrref{LLRQ_SIGNAL_X86_64_JA_SIGNAL_SAVE_02}
 * 7. Set @p{context->registers[3]} to @p{frame->rdx}.
 *    @llrref{LLRQ_SIGNAL_X86_64_JA_SIGNAL_SAVE_02}
 * 8. Set @p{context->registers[4]} to @p{frame->rsi}.
 *    @llrref{LLRQ_SIGNAL_X86_64_JA_SIGNAL_SAVE_02}
 * 9. Set @p{context->registers[5]} to @p{frame->rdi}.
 *    @llrref{LLRQ_SIGNAL_X86_64_JA_SIGNAL_SAVE_02}
 * 10. Set @p{context->registers[6]} to @p{frame->rbp}.
 *     @llrref{LLRQ_SIGNAL_X86_64_JA_SIGNAL_SAVE_02}
 * 11. Set @p{context->registers[7]} to @p{frame->r8}.
 *     @llrref{LLRQ_SIGNAL_X86_64_JA_SIGNAL_SAVE_02}
 * 12. Set @p{context->registers[8]} to @p{frame->r9}.
 *     @llrref{LLRQ_SIGNAL_X86_64_JA_SIGNAL_SAVE_02}
 * 13. Set @p{context->registers[9]} to @p{frame->r10}.
 *     @llrref{LLRQ_SIGNAL_X86_64_JA_SIGNAL_SAVE_02}
 * 14. Set @p{context->registers[10]} to @p{frame->r11}.
 *     @llrref{LLRQ_SIGNAL_X86_64_JA_SIGNAL_SAVE_02}
 * 15. Set @p{context->registers[11]} to @p{frame->r12}.
 *     @llrref{LLRQ_SIGNAL_X86_64_JA_SIGNAL_SAVE_02}
 * 16. Set @p{context->registers[12]} to @p{frame->r13}.
 *     @llrref{LLRQ_SIGNAL_X86_64_JA_SIGNAL_SAVE_02}
 * 17. Set @p{context->registers[13]} to @p{frame->r14}.
 *     @llrref{LLRQ_SIGNAL_X86_64_JA_SIGNAL_SAVE_02}
 * 18. Set @p{context->registers[14]} to @p{frame->r15}.
 *     @llrref{LLRQ_SIGNAL_X86_64_JA_SIGNAL_SAVE_02}
 *
 * @calls
 * None.
 */
void ja_signal_save(const interrupt_frame* frame,
    jet_signal_context_t* context)
{
    context->pc = frame->rip;
    context->sp = frame->rsp;
    context->flags = frame->rflags;
    context->registers[0] = frame->rax;
    context->registers[1] = frame->rbx;
    context->registers[2] = frame->rcx;
    context->registers[3] = frame->rdx;
    context->registers[4] = frame->rsi;
    context->registers[5] = frame->rdi;
    context->registers[6] = frame->rbp;
    context->registers[7] = frame->r8;
    context->registers[8] = frame->r9;
    context->registers[9] = frame->r10;
    context->registers[10] = frame->r11;
    context->registers[11] = frame->r12;
    context->registers[12] = frame->r13;
    context->registers[13] = frame->r14;
    context->registers[14] = frame->r15;
}

/**
 * @funcname ja_signal_enter
 *
 * @description
 * Lets a process go on in the function of the library that handles signals. The
 * ABI wants the direction flag to be clear there.
 *
 * @params
 * @table
 * @row{frame, interrupt_frame *, [in,out] The registers of the process.}
 * @row{entry, uint64_t, [in] The address of the function.}
 * @row{context, uint64_t, [in] The address of the stored registers, a multiple
 *   of 16.}
 * @endtable
 *
 * @globals
 * None.
 *
 * @locals
 * None.
 *
 * @hlr
 * - @hlrid{HLRQ_SIGNAL_X86_64_JA_SIGNAL_ENTER_01}: @p ja_signal_enter() shall
 *   let the process go on at @p entry, as in a function that gets @p context as
 *   its first argument, with the stack pointer @p context.
 *   @traced_from{SRQ_JET_SIG_001}
 *   @traces_to{LLRQ_SIGNAL_X86_64_JA_SIGNAL_ENTER_01,
 *     LLRQ_SIGNAL_X86_64_JA_SIGNAL_ENTER_02}
 *
 * @llr
 * - @llrid{LLRQ_SIGNAL_X86_64_JA_SIGNAL_ENTER_01}: @p ja_signal_enter() shall
 *   set, in @p frame, @p rip to @p entry, and @p rsp and @p{rdi} to @p context.
 *   @traced_from{HLRQ_SIGNAL_X86_64_JA_SIGNAL_ENTER_01}
 * - @llrid{LLRQ_SIGNAL_X86_64_JA_SIGNAL_ENTER_02}: @p ja_signal_enter() shall
 *   clear the direction flag (@p{RFLAGS_DF}) in @p rflags of @p frame, and
 *   leave the other flags as they are.
 *   @traced_from{HLRQ_SIGNAL_X86_64_JA_SIGNAL_ENTER_01}
 *
 * @design
 * 1. Set @p{frame->rip} to @p entry.
 *    @llrref{LLRQ_SIGNAL_X86_64_JA_SIGNAL_ENTER_01}
 * 2. Set @p{frame->rsp} to @p context.
 *    @llrref{LLRQ_SIGNAL_X86_64_JA_SIGNAL_ENTER_01}
 * 3. Set @p{frame->rdi} to @p context.
 *    @llrref{LLRQ_SIGNAL_X86_64_JA_SIGNAL_ENTER_01}
 * 4. Clear the bit @p{RFLAGS_DF} in @p{frame->rflags}.
 *    @llrref{LLRQ_SIGNAL_X86_64_JA_SIGNAL_ENTER_02}
 *
 * @calls
 * None.
 */
void ja_signal_enter(interrupt_frame* frame, uint64_t entry, uint64_t context)
{
    frame->rip = entry;
    frame->rsp = context;
    frame->rdi = context;
    // A function is entered with the direction flag clear.
    frame->rflags &= ~(uint64_t) RFLAGS_DF;
}

/**
 * @funcname ja_signal_restore
 *
 * @description
 * Gives a process the registers of a context. Of the flags, it only gets those
 * that the instructions of a process change: the others say with which rights
 * it runs.
 *
 * @params
 * @table
 * @row{frame, interrupt_frame *, [in,out] The registers of the process.}
 * @row{context, const jet_signal_context_t *, [in] The registers.}
 * @endtable
 *
 * @globals
 * None.
 *
 * @locals
 * None.
 *
 * @hlr
 * - @hlrid{HLRQ_SIGNAL_X86_64_JA_SIGNAL_RESTORE_01}: @p ja_signal_restore()
 *   shall give the process the program counter, the stack pointer and all
 *   general registers at @p context.
 *   @traced_from{SRQ_JET_SIG_006}
 *   @traces_to{LLRQ_SIGNAL_X86_64_JA_SIGNAL_RESTORE_01,
 *     LLRQ_SIGNAL_X86_64_JA_SIGNAL_RESTORE_02}
 * - @hlrid{HLRQ_SIGNAL_X86_64_JA_SIGNAL_RESTORE_02}: @p ja_signal_restore()
 *   shall give the process the flags CF, PF, AF, ZF, SF, DF and OF at
 *   @p context, and leave its other flags as they are.
 *   @traced_from{SRQ_JET_SIG_006, SRQ_JET_SIG_007}
 *   @traces_to{LLRQ_SIGNAL_X86_64_JA_SIGNAL_RESTORE_03}
 *
 * @llr
 * - @llrid{LLRQ_SIGNAL_X86_64_JA_SIGNAL_RESTORE_01}: @p ja_signal_restore()
 *   shall set, in @p frame, @p rip to @p pc and @p rsp to @p sp of @p context.
 *   @traced_from{HLRQ_SIGNAL_X86_64_JA_SIGNAL_RESTORE_01}
 * - @llrid{LLRQ_SIGNAL_X86_64_JA_SIGNAL_RESTORE_02}: @p ja_signal_restore()
 *   shall set @p rax, @p rbx, @p rcx, @p rdx, @p rsi, @p rdi, @p rbp and @p r8
 *   to @p r15 of @p frame to the first 15 elements of @p registers of
 *   @p context, in this order.
 *   @traced_from{HLRQ_SIGNAL_X86_64_JA_SIGNAL_RESTORE_01}
 * - @llrid{LLRQ_SIGNAL_X86_64_JA_SIGNAL_RESTORE_03}: @p ja_signal_restore()
 *   shall set the bits @p{RFLAGS_USER} of @p rflags of @p frame to those of
 *   @p flags of @p context, and leave its other bits as they are.
 *   @traced_from{HLRQ_SIGNAL_X86_64_JA_SIGNAL_RESTORE_02}
 *
 * @design
 * 1. Set @p{frame->rip} to @p{context->pc}.
 *    @llrref{LLRQ_SIGNAL_X86_64_JA_SIGNAL_RESTORE_01}
 * 2. Set @p{frame->rsp} to @p{context->sp}.
 *    @llrref{LLRQ_SIGNAL_X86_64_JA_SIGNAL_RESTORE_01}
 * 3. Set @p{frame->rflags} to @p{(frame->rflags & ~(uint64_t) RFLAGS_USER) |
 *    (context->flags & (uint64_t) RFLAGS_USER)}.
 *    @llrref{LLRQ_SIGNAL_X86_64_JA_SIGNAL_RESTORE_03}
 * 4. Set @p{frame->rax} to @p{context->registers[0]}.
 *    @llrref{LLRQ_SIGNAL_X86_64_JA_SIGNAL_RESTORE_02}
 * 5. Set @p{frame->rbx} to @p{context->registers[1]}.
 *    @llrref{LLRQ_SIGNAL_X86_64_JA_SIGNAL_RESTORE_02}
 * 6. Set @p{frame->rcx} to @p{context->registers[2]}.
 *    @llrref{LLRQ_SIGNAL_X86_64_JA_SIGNAL_RESTORE_02}
 * 7. Set @p{frame->rdx} to @p{context->registers[3]}.
 *    @llrref{LLRQ_SIGNAL_X86_64_JA_SIGNAL_RESTORE_02}
 * 8. Set @p{frame->rsi} to @p{context->registers[4]}.
 *    @llrref{LLRQ_SIGNAL_X86_64_JA_SIGNAL_RESTORE_02}
 * 9. Set @p{frame->rdi} to @p{context->registers[5]}.
 *    @llrref{LLRQ_SIGNAL_X86_64_JA_SIGNAL_RESTORE_02}
 * 10. Set @p{frame->rbp} to @p{context->registers[6]}.
 *     @llrref{LLRQ_SIGNAL_X86_64_JA_SIGNAL_RESTORE_02}
 * 11. Set @p{frame->r8} to @p{context->registers[7]}.
 *     @llrref{LLRQ_SIGNAL_X86_64_JA_SIGNAL_RESTORE_02}
 * 12. Set @p{frame->r9} to @p{context->registers[8]}.
 *     @llrref{LLRQ_SIGNAL_X86_64_JA_SIGNAL_RESTORE_02}
 * 13. Set @p{frame->r10} to @p{context->registers[9]}.
 *     @llrref{LLRQ_SIGNAL_X86_64_JA_SIGNAL_RESTORE_02}
 * 14. Set @p{frame->r11} to @p{context->registers[10]}.
 *     @llrref{LLRQ_SIGNAL_X86_64_JA_SIGNAL_RESTORE_02}
 * 15. Set @p{frame->r12} to @p{context->registers[11]}.
 *     @llrref{LLRQ_SIGNAL_X86_64_JA_SIGNAL_RESTORE_02}
 * 16. Set @p{frame->r13} to @p{context->registers[12]}.
 *     @llrref{LLRQ_SIGNAL_X86_64_JA_SIGNAL_RESTORE_02}
 * 17. Set @p{frame->r14} to @p{context->registers[13]}.
 *     @llrref{LLRQ_SIGNAL_X86_64_JA_SIGNAL_RESTORE_02}
 * 18. Set @p{frame->r15} to @p{context->registers[14]}.
 *     @llrref{LLRQ_SIGNAL_X86_64_JA_SIGNAL_RESTORE_02}
 *
 * @calls
 * None.
 */
void ja_signal_restore(interrupt_frame* frame,
    const jet_signal_context_t* context)
{
    frame->rip = context->pc;
    frame->rsp = context->sp;
    frame->rflags = (frame->rflags & ~(uint64_t) RFLAGS_USER)
        | (context->flags & (uint64_t) RFLAGS_USER);
    frame->rax = context->registers[0];
    frame->rbx = context->registers[1];
    frame->rcx = context->registers[2];
    frame->rdx = context->registers[3];
    frame->rsi = context->registers[4];
    frame->rdi = context->registers[5];
    frame->rbp = context->registers[6];
    frame->r8 = context->registers[7];
    frame->r9 = context->registers[8];
    frame->r10 = context->registers[9];
    frame->r11 = context->registers[10];
    frame->r12 = context->registers[11];
    frame->r13 = context->registers[12];
    frame->r14 = context->registers[13];
    frame->r15 = context->registers[14];
}
