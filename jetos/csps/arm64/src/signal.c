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
	The registers of a process that takes a signal, on arm64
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
 * - @hlrid{HLRQ_SIGNAL_ARM64_JA_SIGNAL_STACK_01}: @p ja_signal_stack() shall
 *   return the stack pointer of the process whose registers are at @p frame.
 *   @traced_from{SRQ_JET_SIG_001}
 *   @traces_to{LLRQ_SIGNAL_ARM64_JA_SIGNAL_STACK_01}
 *
 * @llr
 * - @llrid{LLRQ_SIGNAL_ARM64_JA_SIGNAL_STACK_01}: @p ja_signal_stack() shall
 *   return @p sp_el0 of @p frame.
 *   @traced_from{HLRQ_SIGNAL_ARM64_JA_SIGNAL_STACK_01}
 *
 * @design
 * 1. Return @p{frame->sp_el0}. @llrref{LLRQ_SIGNAL_ARM64_JA_SIGNAL_STACK_01}
 *
 * @calls
 * None.
 */
uint64_t ja_signal_stack(const interrupt_frame* frame)
{
    return frame->sp_el0;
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
 * @table
 * @row{i, uint32_t, The number of a register}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_SIGNAL_ARM64_JA_SIGNAL_SAVE_01}: @p ja_signal_save() shall
 *   store the program counter, the stack pointer, the flags and all general
 *   registers of the process at @p context.
 *   @traced_from{SRQ_JET_SIG_001, SRQ_JET_SIG_006}
 *   @traces_to{LLRQ_SIGNAL_ARM64_JA_SIGNAL_SAVE_01,
 *     LLRQ_SIGNAL_ARM64_JA_SIGNAL_SAVE_02}
 *
 * @llr
 * - @llrid{LLRQ_SIGNAL_ARM64_JA_SIGNAL_SAVE_01}: @p ja_signal_save() shall set,
 *   in @p context, @p pc to @p elr, @p sp to @p sp_el0 and @p flags to @p spsr
 *   of @p frame.
 *   @traced_from{HLRQ_SIGNAL_ARM64_JA_SIGNAL_SAVE_01}
 * - @llrid{LLRQ_SIGNAL_ARM64_JA_SIGNAL_SAVE_02}: @p ja_signal_save() shall set
 *   the 31 elements of @p registers of @p context to those of @p x of @p frame.
 *   @traced_from{HLRQ_SIGNAL_ARM64_JA_SIGNAL_SAVE_01}
 *
 * @design
 * 1. Set @p{context->pc} to @p{frame->elr}.
 *    @llrref{LLRQ_SIGNAL_ARM64_JA_SIGNAL_SAVE_01}
 * 2. Set @p{context->sp} to @p{frame->sp_el0}.
 *    @llrref{LLRQ_SIGNAL_ARM64_JA_SIGNAL_SAVE_01}
 * 3. Set @p{context->flags} to @p{frame->spsr}.
 *    @llrref{LLRQ_SIGNAL_ARM64_JA_SIGNAL_SAVE_01}
 * 4. Set @p i to @p{0U}; then while @p i is less than @p{JET_SIGNAL_REGISTERS},
 *    repeat (after each pass: increment @p i):
 *    @llrref{LLRQ_SIGNAL_ARM64_JA_SIGNAL_SAVE_02}
 *    1. Set @p{context->registers[i]} to @p{frame->x[i]}.
 *
 * @calls
 * None.
 */
void ja_signal_save(const interrupt_frame* frame,
    jet_signal_context_t* context)
{
    context->pc = frame->elr;
    context->sp = frame->sp_el0;
    context->flags = frame->spsr;
    for(uint32_t i = 0U; i < JET_SIGNAL_REGISTERS; i++) {
        context->registers[i] = frame->x[i];
    }
}

/**
 * @funcname ja_signal_enter
 *
 * @description
 * Lets a process go on in the function of the library that handles signals.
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
 * - @hlrid{HLRQ_SIGNAL_ARM64_JA_SIGNAL_ENTER_01}: @p ja_signal_enter() shall
 *   let the process go on at @p entry, as in a function that gets @p context as
 *   its first argument, with the stack pointer @p context.
 *   @traced_from{SRQ_JET_SIG_001}
 *   @traces_to{LLRQ_SIGNAL_ARM64_JA_SIGNAL_ENTER_01}
 *
 * @llr
 * - @llrid{LLRQ_SIGNAL_ARM64_JA_SIGNAL_ENTER_01}: @p ja_signal_enter() shall
 *   set, in @p frame, @p elr to @p entry, and @p sp_el0 and @p{x[0]} to
 *   @p context.
 *   @traced_from{HLRQ_SIGNAL_ARM64_JA_SIGNAL_ENTER_01}
 *
 * @design
 * 1. Set @p{frame->elr} to @p entry.
 *    @llrref{LLRQ_SIGNAL_ARM64_JA_SIGNAL_ENTER_01}
 * 2. Set @p{frame->sp_el0} to @p context.
 *    @llrref{LLRQ_SIGNAL_ARM64_JA_SIGNAL_ENTER_01}
 * 3. Set @p{frame->x[0]} to @p context.
 *    @llrref{LLRQ_SIGNAL_ARM64_JA_SIGNAL_ENTER_01}
 *
 * @calls
 * None.
 */
void ja_signal_enter(interrupt_frame* frame, uint64_t entry, uint64_t context)
{
    frame->elr = entry;
    frame->sp_el0 = context;
    frame->x[0] = context;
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
 * @table
 * @row{i, uint32_t, The number of a register}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_SIGNAL_ARM64_JA_SIGNAL_RESTORE_01}: @p ja_signal_restore()
 *   shall give the process the program counter, the stack pointer and all
 *   general registers at @p context.
 *   @traced_from{SRQ_JET_SIG_006}
 *   @traces_to{LLRQ_SIGNAL_ARM64_JA_SIGNAL_RESTORE_01,
 *     LLRQ_SIGNAL_ARM64_JA_SIGNAL_RESTORE_02}
 * - @hlrid{HLRQ_SIGNAL_ARM64_JA_SIGNAL_RESTORE_02}: @p ja_signal_restore()
 *   shall give the process the flags N, Z, C and V at @p context, and leave its
 *   other flags as they are.
 *   @traced_from{SRQ_JET_SIG_006, SRQ_JET_SIG_007}
 *   @traces_to{LLRQ_SIGNAL_ARM64_JA_SIGNAL_RESTORE_03}
 *
 * @llr
 * - @llrid{LLRQ_SIGNAL_ARM64_JA_SIGNAL_RESTORE_01}: @p ja_signal_restore()
 *   shall set, in @p frame, @p elr to @p pc and @p sp_el0 to @p sp of
 *   @p context.
 *   @traced_from{HLRQ_SIGNAL_ARM64_JA_SIGNAL_RESTORE_01}
 * - @llrid{LLRQ_SIGNAL_ARM64_JA_SIGNAL_RESTORE_02}: @p ja_signal_restore()
 *   shall set the 31 elements of @p x of @p frame to those of @p registers of
 *   @p context.
 *   @traced_from{HLRQ_SIGNAL_ARM64_JA_SIGNAL_RESTORE_01}
 * - @llrid{LLRQ_SIGNAL_ARM64_JA_SIGNAL_RESTORE_03}: @p ja_signal_restore()
 *   shall set the bits @p{SPSR_NZCV} of @p spsr of @p frame to those of
 *   @p flags of @p context, and leave its other bits as they are.
 *   @traced_from{HLRQ_SIGNAL_ARM64_JA_SIGNAL_RESTORE_02}
 *
 * @design
 * 1. Set @p{frame->elr} to @p{context->pc}.
 *    @llrref{LLRQ_SIGNAL_ARM64_JA_SIGNAL_RESTORE_01}
 * 2. Set @p{frame->sp_el0} to @p{context->sp}.
 *    @llrref{LLRQ_SIGNAL_ARM64_JA_SIGNAL_RESTORE_01}
 * 3. Set @p{frame->spsr} to @p{(frame->spsr & ~(uint64_t) SPSR_NZCV) |
 *    (context->flags & (uint64_t) SPSR_NZCV)}.
 *    @llrref{LLRQ_SIGNAL_ARM64_JA_SIGNAL_RESTORE_03}
 * 4. Set @p i to @p{0U}; then while @p i is less than @p{JET_SIGNAL_REGISTERS},
 *    repeat (after each pass: increment @p i):
 *    @llrref{LLRQ_SIGNAL_ARM64_JA_SIGNAL_RESTORE_02}
 *    1. Set @p{frame->x[i]} to @p{context->registers[i]}.
 *
 * @calls
 * None.
 */
void ja_signal_restore(interrupt_frame* frame,
    const jet_signal_context_t* context)
{
    frame->elr = context->pc;
    frame->sp_el0 = context->sp;
    frame->spsr = (frame->spsr & ~(uint64_t) SPSR_NZCV)
        | (context->flags & (uint64_t) SPSR_NZCV);
    for(uint32_t i = 0U; i < JET_SIGNAL_REGISTERS; i++) {
        frame->x[i] = context->registers[i];
    }
}
