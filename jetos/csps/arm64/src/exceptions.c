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
 * Modified by Kirill Brazhnikov, 2026-11-02: MISRA C:2025: braces around
 * all if/else/loop bodies; U suffixes for unsigned constants; discarded
 * results are cast to void; the exception class is converted to uint32_t
 * explicitly.
 *
 * Modified by Kirill Brazhnikov, 2026-11-03: MISRA C:2025: operands of
 * mixed precedence are parenthesized; deviations are documented where a
 * guideline can't be followed. Long lines are wrapped at 80 columns.
 *
 * Modified by Kirill Brazhnikov, 2026-11-05: breakpoint, step and
 * watchpoint exceptions are passed to the GDB server; the handlers give it
 * the registers of the interrupted code (global_thread_stack) and keep
 * debug exceptions masked where the exception frame is used.
 *
 * Modified by Kirill Brazhnikov, 2026-11-08: Doxygen headers for the file
 * and its functions.
 *
 * Modified by Kirill Brazhnikov, 2026-11-13: interrupt_frame is used by its
 * typedef name; the macros are moved to interrupt.h.
 *
 * Modified by Kirill Brazhnikov, 2026-11-14: the string literals of the Design
 * steps are wrapped at their spaces, each in one code span (they were cut
 * inside names).
 *
 * Modified by Kirill Brazhnikov, 2026-11-15: moved from
 * kernel/arch/arm64/exceptions.c (the CPU support packages are in
 * kernel/csps); sysreg.h is include/csps/arm64/cpu/sysreg.h, shared with the
 * hypervisor.
 *
 * Modified by Kirill Brazhnikov, 2026-11-16: high and low level requirements of
 * the functions, traced to the system requirements (docs/SRQs), and the steps
 * of their design linked to the LLRs.
 *
 * Modified by Kirill Brazhnikov, 2026-11-17: low level requirements of one
 * behaviour each; code that compiles to nothing (assertions, (void) x;,
 * empty branches) is left out of the design; the high level requirements
 * trace to the system requirements split into requirements of one "shall"
 * each.
 *
 * Modified by Kirill Brazhnikov, 2026-11-18: the design of dump_registers()
 * describes the two spaces between the registers of a line.
 *
 * Modified by Kirill Brazhnikov, 2026-11-19: the requirements name their
 * parents after Traced From: (it was Traces to:), and each HLR lists its LLRs
 * after Traces To:; the identifiers of the HLRs and LLRs start with HLRQ_ and
 * LLRQ_.
 *
 * Modified by Kirill Brazhnikov, 2026-12-02: each high level requirement
 * states one outcome that a caller sees, with every value that the function
 * returns and every error that it reports for it (yes and no answers have one
 * each); the outcomes that had no HLR have one now.
 *
 * Modified by Kirill Brazhnikov, 2026-12-05: the Doxygen comments are written
 * with the commands of misc/docs/Doxyfile.common (README.md, "Commands"):
 * code as @p, the tables as @table and @row (@params_macro and @d for
 * macros), the trace lists as @traced_from and @traces_to, the names in
 * @funcname, @typename, @macroname and @calls without backticks.
 *
 * Modified by Kirill Brazhnikov, 2026-12-13: dump_registers() writes the
 * number of a register with two digits (%02d): the printf() of the kernel
 * has no flag -, so "%-2d" was written as it is and every value after it was
 * taken from the wrong argument.
 *
 * Modified by Kirill Brazhnikov, 2026-12-27: an exception in the kernel is
 * reported on the console directly, after the text in the output buffer.
 *
 * Modified by Kirill Brazhnikov, 2026-12-31: an exception can be a signal for
 * the process (raise_signal()), and a process takes a signal on the way back to
 * user mode.
 */

/**
 * @file
 * C handlers for exceptions on arm64, called from vectors.S: synchronous
 * exceptions (syscalls, GDB traps, faults) and IRQs from the kernel and
 * user space, and unexpected exceptions.
 */

#include <libc.h>
#include <core/debug.h>
#include <core/error.h>
#include <core/sched.h>
#include <core/signal.h>
#include <bsp/bsp.h>
#include <asp/gdb.h>

#include "interrupt.h"
#include <cpu/sysreg.h>

/*
 * MISRA C:2025 Dir 1.2 deviation (this file): read_sysreg() is a GNU
 * statement expression, see sysreg.h.
 */

/**
 * @funcname dump_registers
 *
 * @description
 * Prints the registers of an exception frame.
 *
 * @params
 * @table
 * @row{frame, const interrupt_frame *, [in] The frame.}
 * @endtable
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{i, int32_t, The number of a register}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_EXCEPTIONS_DUMP_REGISTERS_01}: @p dump_registers() shall print
 *   the registers of an exception frame.
 *   @traced_from{SRQ_JET_INT_004}
 *   @traces_to{LLRQ_EXCEPTIONS_DUMP_REGISTERS_01,
 *     LLRQ_EXCEPTIONS_DUMP_REGISTERS_02, LLRQ_EXCEPTIONS_DUMP_REGISTERS_03}
 *
 * @llr
 * - @llrid{LLRQ_EXCEPTIONS_DUMP_REGISTERS_01}: For each even @p i from 0 to 28,
 *   @p dump_registers() shall call @p printf() once with a format made of
 *   @p{"x%02d = 0x%016lx"} twice, with two spaces between them and @p{"\n"}
 *   after them, and @p i, @p{x[i]} of @p frame, @p i plus 1 and @p{x[i + 1]} of
 *   @p frame.
 *   @traced_from{HLRQ_EXCEPTIONS_DUMP_REGISTERS_01}
 * - @llrid{LLRQ_EXCEPTIONS_DUMP_REGISTERS_02}: For @p i equal to 30,
 *   @p dump_registers() shall call @p printf() once with @p{"x30 = 0x%016lx\n"}
 *   and @p{x[30]} of @p frame.
 *   @traced_from{HLRQ_EXCEPTIONS_DUMP_REGISTERS_01}
 * - @llrid{LLRQ_EXCEPTIONS_DUMP_REGISTERS_03}: @p dump_registers() shall then
 *   call @p printf() once with
 *   @p{"sp_el0 = 0x%016lx elr = 0x%016lx spsr = 0x%%lx\n"} and @p sp_el0,
 *   @p elr and @p spsr of @p frame.
 *   @traced_from{HLRQ_EXCEPTIONS_DUMP_REGISTERS_01}
 *
 * @design
 * 1. Set @p i to @p 0; then while @p i is less than @p 31, repeat (after each
 *    pass: add @p 2 to @p i): @llrref{LLRQ_EXCEPTIONS_DUMP_REGISTERS_01},
 *    @llrref{LLRQ_EXCEPTIONS_DUMP_REGISTERS_02}
 *    1. If @p i is equal to @p 30: @llrref{LLRQ_EXCEPTIONS_DUMP_REGISTERS_02}
 *       1. Call @p printf() with the arguments @p{"x30 = 0x%016lx\n"} and
 *          @p{(unsigned long)frame->x[30]}.
 *    2. Otherwise: @llrref{LLRQ_EXCEPTIONS_DUMP_REGISTERS_01}
 *       1. Call @p printf() with a format made of @p{"x%02d = 0x%016lx"}, two
 *          spaces and @p{"x%02d = 0x%016lx\n"}, and @p i,
 *          @p{(unsigned long)frame->x[i]}, @p{i + 1} and
 *          @p{(unsigned long)frame->x[i + 1]}.
 * 2. Call @p printf() with the arguments
 *    @p{"sp_el0 = 0x%016lx elr = 0x%016lx spsr = 0x%%lx\n"},
 *    @p{(unsigned long)frame->sp_el0}, @p{(unsigned long)frame->elr} and
 *    @p{(unsigned long)frame->spsr}. @llrref{LLRQ_EXCEPTIONS_DUMP_REGISTERS_03}
 *
 * @calls
 * - printf()
 */
static void dump_registers(const interrupt_frame* frame)
{
    for (int32_t i = 0; i < 31; i += 2) {
        if (i == 30) {
            (void) printf("x30 = 0x%016lx\n", (unsigned long)frame->x[30]);
        } else {
            (void) printf("x%02d = 0x%016lx  x%02d = 0x%016lx\n",
                i, (unsigned long)frame->x[i],
                i + 1, (unsigned long)frame->x[i + 1]);
        }
    }
    (void) printf("sp_el0 = 0x%016lx elr = 0x%016lx spsr = 0x%lx\n",
        (unsigned long)frame->sp_el0, (unsigned long)frame->elr,
        (unsigned long)frame->spsr);
}

/**
 * @funcname error_id_for
 *
 * @description
 * Maps the exception class of a synchronous exception to an ARINC 653 error.
 *
 * @params
 * @table
 * @row{ec, uint32_t, [in] The exception class (ESR_EL1.EC).}
 * @endtable
 *
 * @return The error.
 *
 * @globals
 * None.
 *
 * @locals
 * None.
 *
 * @hlr
 * - @hlrid{HLRQ_EXCEPTIONS_ERROR_ID_FOR_01}: If a synchronous exception is an
 *   instruction or data abort or a misalignment of the program counter or of
 *   the stack pointer, @p error_id_for() shall return
 *   @p{POK_ERROR_ID_MEMORY_VIOLATION}.
 *   @traced_from{SRQ_JET_INT_003, SRQ_JET_HM_001, SRQ_JET_MEM_013}
 *   @traces_to{LLRQ_EXCEPTIONS_ERROR_ID_FOR_01}
 * - @hlrid{HLRQ_EXCEPTIONS_ERROR_ID_FOR_02}: If a synchronous exception is a
 *   floating point exception, @p error_id_for() shall return
 *   @p{POK_ERROR_ID_NUMERIC_ERROR}.
 *   @traced_from{SRQ_JET_INT_003, SRQ_JET_HM_001}
 *   @traces_to{LLRQ_EXCEPTIONS_ERROR_ID_FOR_02}
 * - @hlrid{HLRQ_EXCEPTIONS_ERROR_ID_FOR_03}: If a synchronous exception is
 *   neither an abort, nor a misalignment, nor a floating point exception,
 *   @p error_id_for() shall return @p{POK_ERROR_ID_ILLEGAL_REQUEST}.
 *   @traced_from{SRQ_JET_INT_003, SRQ_JET_HM_001}
 *   @traces_to{LLRQ_EXCEPTIONS_ERROR_ID_FOR_03}
 *
 * @llr
 * - @llrid{LLRQ_EXCEPTIONS_ERROR_ID_FOR_01}: If @p ec is @p{EC_IABORT_LOWER},
 *   @p{EC_IABORT_CUR}, @p{EC_DABORT_LOWER}, @p{EC_DABORT_CUR}, @p{EC_PC_ALIGN}
 *   or @p{EC_SP_ALIGN}, @p error_id_for() shall return
 *   @p{POK_ERROR_ID_MEMORY_VIOLATION}.
 *   @traced_from{HLRQ_EXCEPTIONS_ERROR_ID_FOR_01}
 * - @llrid{LLRQ_EXCEPTIONS_ERROR_ID_FOR_02}: If @p ec is @p{EC_FP64},
 *   @p error_id_for() shall return @p{POK_ERROR_ID_NUMERIC_ERROR}.
 *   @traced_from{HLRQ_EXCEPTIONS_ERROR_ID_FOR_02}
 * - @llrid{LLRQ_EXCEPTIONS_ERROR_ID_FOR_03}: If @p ec is none of
 *   @p{EC_IABORT_LOWER}, @p{EC_IABORT_CUR}, @p{EC_DABORT_LOWER},
 *   @p{EC_DABORT_CUR}, @p{EC_PC_ALIGN}, @p{EC_SP_ALIGN} and @p{EC_FP64},
 *   @p error_id_for() shall return @p{POK_ERROR_ID_ILLEGAL_REQUEST}.
 *   @traced_from{HLRQ_EXCEPTIONS_ERROR_ID_FOR_03}
 *
 * @design
 * 1. Depending on @p{ec}: @llrref{LLRQ_EXCEPTIONS_ERROR_ID_FOR_01},
 *    @llrref{LLRQ_EXCEPTIONS_ERROR_ID_FOR_02},
 *    @llrref{LLRQ_EXCEPTIONS_ERROR_ID_FOR_03}
 *    1. Case @p{EC_IABORT_LOWER} or @p{EC_IABORT_CUR} or @p{EC_DABORT_LOWER} or
 *       @p{EC_DABORT_CUR} or @p{EC_PC_ALIGN} or @p{EC_SP_ALIGN}:
 *       @llrref{LLRQ_EXCEPTIONS_ERROR_ID_FOR_01}
 *       1. Return @p{POK_ERROR_ID_MEMORY_VIOLATION}.
 *    2. Case @p{EC_FP64}: @llrref{LLRQ_EXCEPTIONS_ERROR_ID_FOR_02}
 *       1. Return @p{POK_ERROR_ID_NUMERIC_ERROR}.
 *    3. Otherwise (default): @llrref{LLRQ_EXCEPTIONS_ERROR_ID_FOR_03}
 *       1. Return @p{POK_ERROR_ID_ILLEGAL_REQUEST}.
 *
 * @calls
 * None.
 */
static pok_error_id_t error_id_for(uint32_t ec)
{
    switch (ec) {
    case EC_IABORT_LOWER:
    case EC_IABORT_CUR:
    case EC_DABORT_LOWER:
    case EC_DABORT_CUR:
    case EC_PC_ALIGN:
    case EC_SP_ALIGN:
        return POK_ERROR_ID_MEMORY_VIOLATION;
    case EC_FP64:
        return POK_ERROR_ID_NUMERIC_ERROR;
    default:
        // EC_UNKNOWN (undefined instruction), EC_BRK64, ...
        return POK_ERROR_ID_ILLEGAL_REQUEST;
    }
}

/**
 * @funcname return_user
 *
 * @description
 * Called before returning to user space from any exception: lets the process
 * take a signal, and switches the FP registers. The core does the latter only
 * here, when returning to user space (the thread returned to may differ from
 * the interrupted one, e.g. after a partition switch on a timer tick).
 *
 * @params
 * @table
 * @row{frame, interrupt_frame *, [in,out] The registers of the process.}
 * @endtable
 *
 * @globals
 * None.
 *
 * @locals
 * None.
 *
 * @hlr
 * - @hlrid{HLRQ_EXCEPTIONS_RETURN_USER_01}: @p return_user() shall put the
 *   floating point state of the process that returns to user mode into the
 *   processor.
 *   @traced_from{SRQ_JET_SYS_007, SRQ_JET_THR_023, SRQ_JET_THR_024}
 *   @traces_to{LLRQ_EXCEPTIONS_RETURN_USER_01}
 * - @hlrid{HLRQ_EXCEPTIONS_RETURN_USER_02}: @p return_user() shall let the
 *   process that returns to user mode take a signal that its library has for
 *   it.
 *   @traced_from{SRQ_JET_SIG_001}
 *   @traces_to{LLRQ_EXCEPTIONS_RETURN_USER_02}
 *
 * @llr
 * - @llrid{LLRQ_EXCEPTIONS_RETURN_USER_01}: @p return_user() shall call
 *   @p pok_partition_return_user_fp() once.
 *   @traced_from{HLRQ_EXCEPTIONS_RETURN_USER_01}
 * - @llrid{LLRQ_EXCEPTIONS_RETURN_USER_02}: Before that, @p return_user() shall
 *   call @p jet_signal_check() once with @p frame.
 *   @traced_from{HLRQ_EXCEPTIONS_RETURN_USER_02}
 *
 * @design
 * 1. Call @p jet_signal_check() with the argument @p frame.
 *    @llrref{LLRQ_EXCEPTIONS_RETURN_USER_02}
 * 2. Call @p pok_partition_return_user_fp().
 *    @llrref{LLRQ_EXCEPTIONS_RETURN_USER_01}
 *
 * @calls
 * - jet_signal_check()
 * - pok_partition_return_user_fp()
 */
static void return_user(interrupt_frame* frame)
{
    // Perhaps in the function of the library that handles signals.
    jet_signal_check(frame);
    pok_partition_return_user_fp();
}

/**
 * @funcname raise_signal
 *
 * @description
 * Lets the library of the interrupted process handle an exception as a signal,
 * if it wants that.
 *
 * @params
 * @table
 * @row{frame, interrupt_frame *, [in,out] The registers of the process.}
 * @row{esr, uint64_t, [in] ESR_EL1.}
 * @row{ec, uint32_t, [in] The exception class in it.}
 * @endtable
 *
 * @return TRUE if the library handles it; FALSE if the health monitor has to do
 *         it.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{address, uint64_t, The address of the mistake}
 * @row{cause, jet_signal_cause_e, The mistake}
 * @row{is_signal, pok_bool_t, Whether the exception can be a signal}
 * @row{kind, const uint32_t, The kind of an abort}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_EXCEPTIONS_RAISE_SIGNAL_01}: If the exception stands for an
 *   instruction that is not valid, a wrong address of an instruction, or an
 *   access to memory that is not possible for its address, its alignment or its
 *   rights, and the library handles this mistake, @p raise_signal() shall let
 *   the process go on in the library and return @p{TRUE}.
 *   @traced_from{SRQ_JET_SIG_008}
 *   @traces_to{LLRQ_EXCEPTIONS_RAISE_SIGNAL_01,
 *     LLRQ_EXCEPTIONS_RAISE_SIGNAL_02, LLRQ_EXCEPTIONS_RAISE_SIGNAL_03,
 *     LLRQ_EXCEPTIONS_RAISE_SIGNAL_04}
 * - @hlrid{HLRQ_EXCEPTIONS_RAISE_SIGNAL_02}: If the library does not handle
 *   this mistake, @p raise_signal() shall return @p{FALSE}.
 *   @traced_from{SRQ_JET_SIG_008}
 *   @traces_to{LLRQ_EXCEPTIONS_RAISE_SIGNAL_01,
 *     LLRQ_EXCEPTIONS_RAISE_SIGNAL_02, LLRQ_EXCEPTIONS_RAISE_SIGNAL_03,
 *     LLRQ_EXCEPTIONS_RAISE_SIGNAL_04}
 * - @hlrid{HLRQ_EXCEPTIONS_RAISE_SIGNAL_03}: If it is another exception, or an
 *   access to memory for which the memory itself has failed, @p raise_signal()
 *   shall return @p{FALSE}.
 *   @traced_from{SRQ_JET_SIG_008}
 *   @traces_to{LLRQ_EXCEPTIONS_RAISE_SIGNAL_05}
 *
 * @llr
 * - @llrid{LLRQ_EXCEPTIONS_RAISE_SIGNAL_01}: If @p ec is @p{EC_UNKNOWN},
 *   @p raise_signal() shall return the result of @p jet_signal_fault() for
 *   @p frame, @p{JET_SIGNAL_CAUSE_INSTRUCTION} and @p elr of @p frame.
 *   @traced_from{HLRQ_EXCEPTIONS_RAISE_SIGNAL_01,
 *     HLRQ_EXCEPTIONS_RAISE_SIGNAL_02}
 * - @llrid{LLRQ_EXCEPTIONS_RAISE_SIGNAL_02}: If @p ec is @p{EC_PC_ALIGN},
 *   @p raise_signal() shall return the result of @p jet_signal_fault() for
 *   @p frame, @p{JET_SIGNAL_CAUSE_ALIGNMENT} and FAR_EL1.
 *   @traced_from{HLRQ_EXCEPTIONS_RAISE_SIGNAL_01,
 *     HLRQ_EXCEPTIONS_RAISE_SIGNAL_02}
 * - @llrid{LLRQ_EXCEPTIONS_RAISE_SIGNAL_03}: If @p ec is @p{EC_DABORT_LOWER} or
 *   @p{EC_IABORT_LOWER}, and the bits @p{ESR_FSC_MASK} of @p esr are not
 *   greater than @p{ESR_FSC_PERMISSION}, @p raise_signal() shall return the
 *   result of @p jet_signal_fault() for @p frame, @p{JET_SIGNAL_CAUSE_ADDRESS}
 *   and FAR_EL1.
 *   @traced_from{HLRQ_EXCEPTIONS_RAISE_SIGNAL_01,
 *     HLRQ_EXCEPTIONS_RAISE_SIGNAL_02}
 * - @llrid{LLRQ_EXCEPTIONS_RAISE_SIGNAL_04}: If @p ec is one of these two, and
 *   these bits are @p{ESR_FSC_ALIGNMENT}, @p raise_signal() shall return the
 *   result of @p jet_signal_fault() for @p frame,
 *   @p{JET_SIGNAL_CAUSE_ALIGNMENT} and FAR_EL1.
 *   @traced_from{HLRQ_EXCEPTIONS_RAISE_SIGNAL_01,
 *     HLRQ_EXCEPTIONS_RAISE_SIGNAL_02}
 * - @llrid{LLRQ_EXCEPTIONS_RAISE_SIGNAL_05}: If @p ec is none of these four, or
 *   it is an abort with other bits, @p raise_signal() shall return @p{FALSE}
 *   without calling @p jet_signal_fault().
 *   @traced_from{HLRQ_EXCEPTIONS_RAISE_SIGNAL_03}
 *
 * @design
 * 1. Set @p kind to @p{(uint32_t) esr & ESR_FSC_MASK}.
 *    @llrref{LLRQ_EXCEPTIONS_RAISE_SIGNAL_03},
 *    @llrref{LLRQ_EXCEPTIONS_RAISE_SIGNAL_04},
 *    @llrref{LLRQ_EXCEPTIONS_RAISE_SIGNAL_05}
 * 2. Set @p cause to @p{JET_SIGNAL_CAUSE_ALIGNMENT}.
 *    @llrref{LLRQ_EXCEPTIONS_RAISE_SIGNAL_02},
 *    @llrref{LLRQ_EXCEPTIONS_RAISE_SIGNAL_04}
 * 3. Set @p address to @p{read_sysreg(far_el1)}.
 *    @llrref{LLRQ_EXCEPTIONS_RAISE_SIGNAL_02},
 *    @llrref{LLRQ_EXCEPTIONS_RAISE_SIGNAL_03},
 *    @llrref{LLRQ_EXCEPTIONS_RAISE_SIGNAL_04}
 * 4. Set @p is_signal to @p{TRUE}. @llrref{LLRQ_EXCEPTIONS_RAISE_SIGNAL_01},
 *    @llrref{LLRQ_EXCEPTIONS_RAISE_SIGNAL_02},
 *    @llrref{LLRQ_EXCEPTIONS_RAISE_SIGNAL_03}
 * 5. Depending on @p ec: @llrref{LLRQ_EXCEPTIONS_RAISE_SIGNAL_01},
 *    @llrref{LLRQ_EXCEPTIONS_RAISE_SIGNAL_02},
 *    @llrref{LLRQ_EXCEPTIONS_RAISE_SIGNAL_03},
 *    @llrref{LLRQ_EXCEPTIONS_RAISE_SIGNAL_04},
 *    @llrref{LLRQ_EXCEPTIONS_RAISE_SIGNAL_05}
 *    1. Case @p{EC_UNKNOWN}: @llrref{LLRQ_EXCEPTIONS_RAISE_SIGNAL_01}
 *       1. Set @p cause to @p{JET_SIGNAL_CAUSE_INSTRUCTION}.
 *       2. Set @p address to @p{frame->elr}.
 *       3. Leave the switch.
 *    2. Case @p{EC_PC_ALIGN}: @llrref{LLRQ_EXCEPTIONS_RAISE_SIGNAL_02}
 *       1. Leave the switch.
 *    3. Cases @p{EC_DABORT_LOWER} and @p{EC_IABORT_LOWER}:
 *       @llrref{LLRQ_EXCEPTIONS_RAISE_SIGNAL_03},
 *       @llrref{LLRQ_EXCEPTIONS_RAISE_SIGNAL_04},
 *       @llrref{LLRQ_EXCEPTIONS_RAISE_SIGNAL_05}
 *       1. If @p kind is less than or equal to @p{ESR_FSC_PERMISSION}:
 *          @llrref{LLRQ_EXCEPTIONS_RAISE_SIGNAL_03}
 *          1. Set @p cause to @p{JET_SIGNAL_CAUSE_ADDRESS}.
 *       2. Otherwise: @llrref{LLRQ_EXCEPTIONS_RAISE_SIGNAL_04},
 *          @llrref{LLRQ_EXCEPTIONS_RAISE_SIGNAL_05}
 *          1. Set @p is_signal to @p{kind == ESR_FSC_ALIGNMENT}.
 *       3. Leave the switch.
 *    4. Otherwise (default): @llrref{LLRQ_EXCEPTIONS_RAISE_SIGNAL_05}
 *       1. Set @p is_signal to @p{FALSE}.
 *       2. Leave the switch.
 * 6. Return whether @p is_signal is true and
 *    @p{jet_signal_fault(frame, cause, address)} is true.
 *    @llrref{LLRQ_EXCEPTIONS_RAISE_SIGNAL_01},
 *    @llrref{LLRQ_EXCEPTIONS_RAISE_SIGNAL_02},
 *    @llrref{LLRQ_EXCEPTIONS_RAISE_SIGNAL_03},
 *    @llrref{LLRQ_EXCEPTIONS_RAISE_SIGNAL_04},
 *    @llrref{LLRQ_EXCEPTIONS_RAISE_SIGNAL_05}
 *
 * @calls
 * - jet_signal_fault()
 */
static pok_bool_t raise_signal(interrupt_frame* frame, uint64_t esr,
    uint32_t ec)
{
    const uint32_t kind = (uint32_t) esr & ESR_FSC_MASK;
    jet_signal_cause_e cause = JET_SIGNAL_CAUSE_ALIGNMENT;
    uint64_t address = read_sysreg(far_el1);
    pok_bool_t is_signal = TRUE;

    switch (ec) {
    case EC_UNKNOWN:
        cause = JET_SIGNAL_CAUSE_INSTRUCTION;
        address = frame->elr;
        break;
    case EC_PC_ALIGN:
        break;
    case EC_DABORT_LOWER:
    case EC_IABORT_LOWER:
        if (kind <= ESR_FSC_PERMISSION) {
            cause = JET_SIGNAL_CAUSE_ADDRESS;
        } else {
            // Otherwise the memory itself has failed.
            is_signal = (kind == ESR_FSC_ALIGNMENT);
        }
        break;
    default:
        is_signal = FALSE;
        break;
    }

    return is_signal && jet_signal_fault(frame, cause, address);
}

/**
 * @funcname ja_exception_sync_user
 *
 * @description
 * Handles a synchronous exception from user space: a GDB trap, a syscall (svc)
 * or a fault, which is a signal for the process or raised as a partition error.
 *
 * @params
 * @table
 * @row{frame, interrupt_frame *, [in,out] The exception frame.}
 * @endtable
 *
 * @globals
 * @table
 * @row{global_thread_stack, interrupt_frame *, The frame of the interrupted
 *   thread, for the GDB server}
 * @endtable
 *
 * @locals
 * @table
 * @row{ec, uint32_t, The exception class}
 * @row{esr, uint64_t, ESR_EL1}
 * @row{handled, pok_bool_t, Whether GDB handled it}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_EXCEPTIONS_JA_EXCEPTION_SYNC_USER_01}:
 *   @p ja_exception_sync_user() shall take a system call from the supervisor
 *   call instruction of user code.
 *   @traced_from{SRQ_JET_SYS_002}
 *   @traces_to{LLRQ_EXCEPTIONS_JA_EXCEPTION_SYNC_USER_04,
 *     LLRQ_EXCEPTIONS_JA_EXCEPTION_SYNC_USER_06}
 * - @hlrid{HLRQ_EXCEPTIONS_JA_EXCEPTION_SYNC_USER_02}:
 *   @p ja_exception_sync_user() shall handle another synchronous exception from
 *   user code that is neither a trap of the debugger nor a signal for the
 *   process as an error of the partition.
 *   @traced_from{SRQ_JET_INT_003}
 *   @traces_to{LLRQ_EXCEPTIONS_JA_EXCEPTION_SYNC_USER_05}
 * - @hlrid{HLRQ_EXCEPTIONS_JA_EXCEPTION_SYNC_USER_03}:
 *   @p ja_exception_sync_user() shall give the debugger the traps that are its
 *   own.
 *   @traced_from{SRQ_JET_DBG_014}
 *   @traces_to{LLRQ_EXCEPTIONS_JA_EXCEPTION_SYNC_USER_01,
 *     LLRQ_EXCEPTIONS_JA_EXCEPTION_SYNC_USER_02,
 *     LLRQ_EXCEPTIONS_JA_EXCEPTION_SYNC_USER_03}
 * - @hlrid{HLRQ_EXCEPTIONS_JA_EXCEPTION_SYNC_USER_04}:
 *   @p ja_exception_sync_user() shall not report an exception of a process as
 *   an error if its library handles it as a signal.
 *   @traced_from{SRQ_JET_SIG_008}
 *   @traces_to{LLRQ_EXCEPTIONS_JA_EXCEPTION_SYNC_USER_07}
 *
 * @llr
 * - @llrid{LLRQ_EXCEPTIONS_JA_EXCEPTION_SYNC_USER_01}:
 *   @p ja_exception_sync_user() shall set @p global_thread_stack to @p frame,
 *   call @p ja_gdb_exception_enter() with @p frame, and then @p ja_gdb_trap()
 *   with @p frame, the exception class (the bits 31 to 26 of ESR_EL1) and
 *   @p{TRUE}.
 *   @traced_from{HLRQ_EXCEPTIONS_JA_EXCEPTION_SYNC_USER_03}
 * - @llrid{LLRQ_EXCEPTIONS_JA_EXCEPTION_SYNC_USER_02}: If @p ja_gdb_trap()
 *   returns true, @p ja_exception_sync_user() shall call none of
 *   @p ja_gdb_exception_unmask(), @p process_syscall() and
 *   @p pok_raise_error().
 *   @traced_from{HLRQ_EXCEPTIONS_JA_EXCEPTION_SYNC_USER_03}
 * - @llrid{LLRQ_EXCEPTIONS_JA_EXCEPTION_SYNC_USER_03}: If @p ja_gdb_trap()
 *   returns false, @p ja_exception_sync_user() shall call
 *   @p ja_gdb_exception_unmask() once.
 *   @traced_from{HLRQ_EXCEPTIONS_JA_EXCEPTION_SYNC_USER_03}
 * - @llrid{LLRQ_EXCEPTIONS_JA_EXCEPTION_SYNC_USER_04}: If @p ja_gdb_trap()
 *   returns false and the exception class is @p{EC_SVC64},
 *   @p ja_exception_sync_user() shall call @p process_syscall() once with
 *   @p frame.
 *   @traced_from{HLRQ_EXCEPTIONS_JA_EXCEPTION_SYNC_USER_01}
 * - @llrid{LLRQ_EXCEPTIONS_JA_EXCEPTION_SYNC_USER_05}: If @p ja_gdb_trap()
 *   returns false and the exception class is not @p{EC_SVC64}, and
 *   @p raise_signal() returns false for @p frame, ESR_EL1 and the class,
 *   @p ja_exception_sync_user() shall call @p printf_debug() with @p{"[KERNEL]
 *   Exception in user space: ESR=0x%%lx FAR=0x%%lx ELR=0x%%lx\n"}, ESR_EL1,
 *   FAR_EL1 and @p elr of @p frame, and then @p pok_raise_error() once with the
 *   result of @p error_id_for() for the class, @p{TRUE} and @p elr of @p frame
 *   as the address.
 *   @traced_from{HLRQ_EXCEPTIONS_JA_EXCEPTION_SYNC_USER_02}
 * - @llrid{LLRQ_EXCEPTIONS_JA_EXCEPTION_SYNC_USER_06}:
 *   @p ja_exception_sync_user() shall end with the calls, in this order, of
 *   @p return_user() and of @p ja_gdb_exception_leave(), both with @p frame.
 *   @traced_from{HLRQ_EXCEPTIONS_JA_EXCEPTION_SYNC_USER_01}
 * - @llrid{LLRQ_EXCEPTIONS_JA_EXCEPTION_SYNC_USER_07}: If @p ja_gdb_trap()
 *   returns false, the exception class is not @p{EC_SVC64}, and
 *   @p raise_signal() returns true for @p frame, ESR_EL1 and the class,
 *   @p ja_exception_sync_user() shall not call @p pok_raise_error().
 *   @traced_from{HLRQ_EXCEPTIONS_JA_EXCEPTION_SYNC_USER_04}
 *
 * @design
 * 1. Set @p esr to @p{read_sysreg(esr_el1)}.
 *    @llrref{LLRQ_EXCEPTIONS_JA_EXCEPTION_SYNC_USER_01},
 *    @llrref{LLRQ_EXCEPTIONS_JA_EXCEPTION_SYNC_USER_05},
 *    @llrref{LLRQ_EXCEPTIONS_JA_EXCEPTION_SYNC_USER_07}
 * 2. Set @p ec to @p{(uint32_t) ((esr >> 26) & 0x3fU)}.
 *    @llrref{LLRQ_EXCEPTIONS_JA_EXCEPTION_SYNC_USER_01},
 *    @llrref{LLRQ_EXCEPTIONS_JA_EXCEPTION_SYNC_USER_04},
 *    @llrref{LLRQ_EXCEPTIONS_JA_EXCEPTION_SYNC_USER_05},
 *    @llrref{LLRQ_EXCEPTIONS_JA_EXCEPTION_SYNC_USER_07}
 * 3. Set @p handled to @p{FALSE}.
 *    @llrref{LLRQ_EXCEPTIONS_JA_EXCEPTION_SYNC_USER_02},
 *    @llrref{LLRQ_EXCEPTIONS_JA_EXCEPTION_SYNC_USER_03},
 *    @llrref{LLRQ_EXCEPTIONS_JA_EXCEPTION_SYNC_USER_04},
 *    @llrref{LLRQ_EXCEPTIONS_JA_EXCEPTION_SYNC_USER_05}
 * 4. Set @p global_thread_stack to @p frame.
 *    @llrref{LLRQ_EXCEPTIONS_JA_EXCEPTION_SYNC_USER_01}
 * 5. Call @p ja_gdb_exception_enter() with the argument @p frame.
 *    @llrref{LLRQ_EXCEPTIONS_JA_EXCEPTION_SYNC_USER_01}
 * 6. Call @p ja_gdb_trap() with the arguments @p frame, @p ec and @p{TRUE}, and
 *    store the result in @p handled.
 *    @llrref{LLRQ_EXCEPTIONS_JA_EXCEPTION_SYNC_USER_01}
 * 7. If @p handled is false:
 *    @llrref{LLRQ_EXCEPTIONS_JA_EXCEPTION_SYNC_USER_02},
 *    @llrref{LLRQ_EXCEPTIONS_JA_EXCEPTION_SYNC_USER_03}
 *    1. Call @p ja_gdb_exception_unmask().
 *       @llrref{LLRQ_EXCEPTIONS_JA_EXCEPTION_SYNC_USER_03}
 * 8. If @p handled is true: @llrref{LLRQ_EXCEPTIONS_JA_EXCEPTION_SYNC_USER_02}
 * 9. Otherwise, if @p ec is equal to @p{EC_SVC64}:
 *    @llrref{LLRQ_EXCEPTIONS_JA_EXCEPTION_SYNC_USER_04}
 *    1. Call @p process_syscall() with the argument @p frame.
 * 10. Otherwise, if @p{raise_signal(frame, esr, ec)} is true:
 *     @llrref{LLRQ_EXCEPTIONS_JA_EXCEPTION_SYNC_USER_05},
 *     @llrref{LLRQ_EXCEPTIONS_JA_EXCEPTION_SYNC_USER_07}
 * 11. Otherwise: @llrref{LLRQ_EXCEPTIONS_JA_EXCEPTION_SYNC_USER_05}
 *     1. Evaluate @p{printf_debug("[KERNEL] Exception in user space: ESR=0x%%lx
 *        FAR=0x%%lx ELR=0x%%lx\n", (unsigned long)esr, (unsigned
 *        long)read_sysreg(far_el1), (unsigned long)frame->elr)}.
 *     2. Call @p pok_raise_error() with the arguments @p{error_id_for(ec)},
 *        @p{TRUE} and @p{(void*)frame->elr}.
 * 12. Call @p return_user() with the argument @p frame.
 *     @llrref{LLRQ_EXCEPTIONS_JA_EXCEPTION_SYNC_USER_06}
 * 13. Call @p ja_gdb_exception_leave() with the argument @p frame.
 *     @llrref{LLRQ_EXCEPTIONS_JA_EXCEPTION_SYNC_USER_06}
 *
 * @calls
 * - ja_gdb_exception_enter()
 * - ja_gdb_trap()
 * - ja_gdb_exception_unmask()
 * - process_syscall()
 * - raise_signal()
 * - printf()
 * - pok_raise_error()
 * - error_id_for()
 * - return_user()
 * - ja_gdb_exception_leave()
 */
void ja_exception_sync_user(interrupt_frame* frame)
{
    uint64_t esr = read_sysreg(esr_el1);
    uint32_t ec = (uint32_t) ((esr >> 26) & 0x3fU);
    pok_bool_t handled = FALSE;

#ifdef POK_NEEDS_GDB
    // Registers of the interrupted thread, for the GDB server.
    global_thread_stack = frame;
    ja_gdb_exception_enter(frame);
    handled = ja_gdb_trap(frame, ec, TRUE);
    if (!handled) {
        ja_gdb_exception_unmask();
    }
#endif /* POK_NEEDS_GDB */

    if (handled)
    {
        // The GDB server has handled a breakpoint, a step or a watchpoint.
    }
    else if (ec == EC_SVC64)
    {
        process_syscall(frame);
    }
    else if (raise_signal(frame, esr, ec))
    {
        // The library handles the mistake as a signal.
    }
    else {
        printf_debug("[KERNEL] Exception in user space: ESR=0x%lx FAR=0x%lx ELR=0x%lx\n",
            (unsigned long)esr, (unsigned long)read_sysreg(far_el1),
            (unsigned long)frame->elr);

        /* MISRA C:2025 Rule 11.6 deviation: the faulting instruction address is
         * reported as a pointer. */
        pok_raise_error(error_id_for(ec), TRUE, (void*)frame->elr);
    }

    return_user(frame);

#ifdef POK_NEEDS_GDB
    ja_gdb_exception_leave(frame);
#endif /* POK_NEEDS_GDB */
}

/**
 * @funcname ja_exception_sync_kernel
 *
 * @description
 * Handles a synchronous exception in the kernel: a GDB trap returns, anything
 * else is reported and fatal.
 *
 * @params
 * @table
 * @row{frame, interrupt_frame *, [in,out] The exception frame.}
 * @endtable
 *
 * @globals
 * @table
 * @row{global_thread_stack, interrupt_frame *, The frame of the interrupted
 *   code, for the GDB server}
 * @endtable
 *
 * @locals
 * @table
 * @row{ec, uint32_t, The exception class}
 * @row{esr, uint64_t, ESR_EL1}
 * @row{previous_frame, interrupt_frame *, The frame before}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_EXCEPTIONS_JA_EXCEPTION_SYNC_KERNEL_01}:
 *   @p ja_exception_sync_kernel() shall report a synchronous exception in the
 *   kernel that is not a trap of the debugger, with the registers, and stop the
 *   kernel.
 *   @traced_from{SRQ_JET_INT_004, SRQ_JET_CONS_015}
 *   @traces_to{LLRQ_EXCEPTIONS_JA_EXCEPTION_SYNC_KERNEL_03}
 * - @hlrid{HLRQ_EXCEPTIONS_JA_EXCEPTION_SYNC_KERNEL_02}:
 *   @p ja_exception_sync_kernel() shall give the debugger the traps in the
 *   kernel that are its own, and go on after them.
 *   @traced_from{SRQ_JET_DBG_014}
 *   @traces_to{LLRQ_EXCEPTIONS_JA_EXCEPTION_SYNC_KERNEL_01,
 *     LLRQ_EXCEPTIONS_JA_EXCEPTION_SYNC_KERNEL_02}
 *
 * @llr
 * - @llrid{LLRQ_EXCEPTIONS_JA_EXCEPTION_SYNC_KERNEL_01}:
 *   @p ja_exception_sync_kernel() shall set @p global_thread_stack to @p frame,
 *   call @p ja_gdb_exception_enter() with @p frame, and then @p ja_gdb_trap()
 *   with @p frame, the exception class (the bits 31 to 26 of ESR_EL1) and
 *   @p{FALSE}.
 *   @traced_from{HLRQ_EXCEPTIONS_JA_EXCEPTION_SYNC_KERNEL_02}
 * - @llrid{LLRQ_EXCEPTIONS_JA_EXCEPTION_SYNC_KERNEL_02}: If @p ja_gdb_trap()
 *   returns true, @p ja_exception_sync_kernel() shall set
 *   @p global_thread_stack back to its value at entry, call
 *   @p ja_gdb_exception_leave() with @p frame and return, without calling
 *   @p pok_fatal().
 *   @traced_from{HLRQ_EXCEPTIONS_JA_EXCEPTION_SYNC_KERNEL_02}
 * - @llrid{LLRQ_EXCEPTIONS_JA_EXCEPTION_SYNC_KERNEL_03}: If @p ja_gdb_trap()
 *   returns false, @p ja_exception_sync_kernel() shall call, in this order,
 *   @p ja_gdb_exception_unmask(), @p jet_console_set_direct() with @p{TRUE},
 *   @p printf() with
 *   @p{"[KERNEL] Exception in kernel: ESR=0x%%lx FAR=0x%%lx ELR=0x%%lx\n"},
 *   ESR_EL1, FAR_EL1 and @p elr of @p frame, @p dump_registers() with @p frame,
 *   @p pok_raise_error() with the result of @p error_id_for() for the class,
 *   @p{FALSE} and @p elr of @p frame as the address, and @p pok_fatal() with
 *   @p{"Unrecoverable exception in kernel"}.
 *   @traced_from{HLRQ_EXCEPTIONS_JA_EXCEPTION_SYNC_KERNEL_01}
 *
 * @design
 * 1. Set @p esr to @p{read_sysreg(esr_el1)}.
 *    @llrref{LLRQ_EXCEPTIONS_JA_EXCEPTION_SYNC_KERNEL_01},
 *    @llrref{LLRQ_EXCEPTIONS_JA_EXCEPTION_SYNC_KERNEL_03}
 * 2. Set @p ec to @p{(uint32_t) ((esr >> 26) & 0x3fU)}.
 *    @llrref{LLRQ_EXCEPTIONS_JA_EXCEPTION_SYNC_KERNEL_01},
 *    @llrref{LLRQ_EXCEPTIONS_JA_EXCEPTION_SYNC_KERNEL_03}
 * 3. Set @p previous_frame to @p global_thread_stack.
 *    @llrref{LLRQ_EXCEPTIONS_JA_EXCEPTION_SYNC_KERNEL_02}
 * 4. Set @p global_thread_stack to @p frame.
 *    @llrref{LLRQ_EXCEPTIONS_JA_EXCEPTION_SYNC_KERNEL_01}
 * 5. Call @p ja_gdb_exception_enter() with the argument @p frame.
 *    @llrref{LLRQ_EXCEPTIONS_JA_EXCEPTION_SYNC_KERNEL_01}
 * 6. If @p{ja_gdb_trap(frame, ec, FALSE)} is true:
 *    @llrref{LLRQ_EXCEPTIONS_JA_EXCEPTION_SYNC_KERNEL_01},
 *    @llrref{LLRQ_EXCEPTIONS_JA_EXCEPTION_SYNC_KERNEL_02}
 *    1. Set @p global_thread_stack to @p previous_frame.
 *       @llrref{LLRQ_EXCEPTIONS_JA_EXCEPTION_SYNC_KERNEL_02}
 *    2. Call @p ja_gdb_exception_leave() with the argument @p frame.
 *       @llrref{LLRQ_EXCEPTIONS_JA_EXCEPTION_SYNC_KERNEL_02}
 *    3. Return. @llrref{LLRQ_EXCEPTIONS_JA_EXCEPTION_SYNC_KERNEL_02}
 * 7. Call @p ja_gdb_exception_unmask().
 *    @llrref{LLRQ_EXCEPTIONS_JA_EXCEPTION_SYNC_KERNEL_03}
 * 8. Call @p jet_console_set_direct() with the argument @p{TRUE}.
 *    @llrref{LLRQ_EXCEPTIONS_JA_EXCEPTION_SYNC_KERNEL_03}
 * 9. Call @p printf() with the arguments
 *    @p{"[KERNEL] Exception in kernel: ESR=0x%%lx FAR=0x%%lx ELR=0x%%lx\n"},
 *    @p{(unsigned long)esr}, @p{(unsigned long)read_sysreg(far_el1)} and
 *    @p{(unsigned long)frame->elr}.
 *    @llrref{LLRQ_EXCEPTIONS_JA_EXCEPTION_SYNC_KERNEL_03}
 * 10. Call @p dump_registers() with the argument @p frame.
 *     @llrref{LLRQ_EXCEPTIONS_JA_EXCEPTION_SYNC_KERNEL_03}
 * 11. Call @p pok_raise_error() with the arguments @p{error_id_for(ec)},
 *     @p{FALSE} and @p{(void*)frame->elr}.
 *     @llrref{LLRQ_EXCEPTIONS_JA_EXCEPTION_SYNC_KERNEL_03}
 * 12. Call @p pok_fatal() with the argument
 *     @p{"Unrecoverable exception in kernel"}.
 *     @llrref{LLRQ_EXCEPTIONS_JA_EXCEPTION_SYNC_KERNEL_03}
 *
 * @calls
 * - ja_gdb_exception_enter()
 * - ja_gdb_trap()
 * - ja_gdb_exception_leave()
 * - ja_gdb_exception_unmask()
 * - jet_console_set_direct()
 * - printf()
 * - dump_registers()
 * - pok_raise_error()
 * - error_id_for()
 * - pok_fatal()
 */
void ja_exception_sync_kernel(interrupt_frame* frame)
{
    uint64_t esr = read_sysreg(esr_el1);
    uint32_t ec = (uint32_t) ((esr >> 26) & 0x3fU);

#ifdef POK_NEEDS_GDB
    // Registers of the interrupted code, for the GDB server.
    interrupt_frame* previous_frame = global_thread_stack;
    global_thread_stack = frame;
    ja_gdb_exception_enter(frame);

    if (ja_gdb_trap(frame, ec, FALSE))
    {
        // Back in the kernel code which was interrupted, and to its frame.
        global_thread_stack = previous_frame;
        ja_gdb_exception_leave(frame);
        return;
    }

    ja_gdb_exception_unmask();
#endif /* POK_NEEDS_GDB */

    // The kernel stops: no timer interrupt empties the output buffer.
    jet_console_set_direct(TRUE);
    (void) printf(
        "[KERNEL] Exception in kernel: ESR=0x%lx FAR=0x%lx ELR=0x%lx\n",
        (unsigned long)esr, (unsigned long)read_sysreg(far_el1),
        (unsigned long)frame->elr);
    dump_registers(frame);

    /* MISRA C:2025 Rule 11.6 deviation: the faulting instruction address is
     * reported as a pointer. */
    pok_raise_error(error_id_for(ec), FALSE, (void*)frame->elr);

    // Returning would re-execute the faulting instruction.
    pok_fatal("Unrecoverable exception in kernel");
}

/**
 * @funcname ja_exception_irq_kernel
 *
 * @description
 * Handles an IRQ that interrupted the kernel (the board's IRQ handler).
 *
 * @params
 * @table
 * @row{frame, interrupt_frame *, [in,out] The exception frame.}
 * @endtable
 *
 * @globals
 * @table
 * @row{global_thread_stack, interrupt_frame *, The frame of the interrupted
 *   code, for the GDB server}
 * @endtable
 *
 * @locals
 * @table
 * @row{previous_frame, interrupt_frame *, The frame before}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_EXCEPTIONS_JA_EXCEPTION_IRQ_KERNEL_01}:
 *   @p ja_exception_irq_kernel() shall handle an interrupt that interrupted the
 *   kernel by the board's handler.
 *   @traced_from{SRQ_JET_INT_001}
 *   @traces_to{LLRQ_EXCEPTIONS_JA_EXCEPTION_IRQ_KERNEL_01}
 *
 * @llr
 * - @llrid{LLRQ_EXCEPTIONS_JA_EXCEPTION_IRQ_KERNEL_01}:
 *   @p ja_exception_irq_kernel() shall set @p global_thread_stack to @p frame,
 *   call, in this order, @p ja_gdb_exception_enter() with @p frame,
 *   @p ja_gdb_exception_unmask() and @p ja_bsp_process_irq() with @p frame,
 *   then set @p global_thread_stack back to its value at entry and call
 *   @p ja_gdb_exception_leave() with @p frame.
 *   @traced_from{HLRQ_EXCEPTIONS_JA_EXCEPTION_IRQ_KERNEL_01}
 *
 * @design
 * 1. Set @p previous_frame to @p global_thread_stack.
 *    @llrref{LLRQ_EXCEPTIONS_JA_EXCEPTION_IRQ_KERNEL_01}
 * 2. Set @p global_thread_stack to @p frame.
 *    @llrref{LLRQ_EXCEPTIONS_JA_EXCEPTION_IRQ_KERNEL_01}
 * 3. Call @p ja_gdb_exception_enter() with the argument @p frame.
 *    @llrref{LLRQ_EXCEPTIONS_JA_EXCEPTION_IRQ_KERNEL_01}
 * 4. Call @p ja_gdb_exception_unmask().
 *    @llrref{LLRQ_EXCEPTIONS_JA_EXCEPTION_IRQ_KERNEL_01}
 * 5. Call @p ja_bsp_process_irq() with the argument @p frame.
 *    @llrref{LLRQ_EXCEPTIONS_JA_EXCEPTION_IRQ_KERNEL_01}
 * 6. Set @p global_thread_stack to @p previous_frame.
 *    @llrref{LLRQ_EXCEPTIONS_JA_EXCEPTION_IRQ_KERNEL_01}
 * 7. Call @p ja_gdb_exception_leave() with the argument @p frame.
 *    @llrref{LLRQ_EXCEPTIONS_JA_EXCEPTION_IRQ_KERNEL_01}
 *
 * @calls
 * - ja_gdb_exception_enter()
 * - ja_gdb_exception_unmask()
 * - ja_bsp_process_irq()
 * - ja_gdb_exception_leave()
 */
void ja_exception_irq_kernel(interrupt_frame* frame)
{
#ifdef POK_NEEDS_GDB
    // Registers of the interrupted code, for the GDB server.
    interrupt_frame* previous_frame = global_thread_stack;
    global_thread_stack = frame;
    ja_gdb_exception_enter(frame);
    ja_gdb_exception_unmask();
#endif /* POK_NEEDS_GDB */

    ja_bsp_process_irq(frame);

#ifdef POK_NEEDS_GDB
    // Back in the kernel code which was interrupted, and to its frame.
    global_thread_stack = previous_frame;
    ja_gdb_exception_leave(frame);
#endif /* POK_NEEDS_GDB */
}

/**
 * @funcname ja_exception_irq_user
 *
 * @description
 * Handles an IRQ that interrupted user space (the board's IRQ handler), then
 * prepares the return to user space.
 *
 * @params
 * @table
 * @row{frame, interrupt_frame *, [in,out] The exception frame.}
 * @endtable
 *
 * @globals
 * @table
 * @row{global_thread_stack, interrupt_frame *, The frame of the interrupted
 *   thread, for the GDB server}
 * @endtable
 *
 * @locals
 * None.
 *
 * @hlr
 * - @hlrid{HLRQ_EXCEPTIONS_JA_EXCEPTION_IRQ_USER_01}:
 *   @p ja_exception_irq_user() shall handle an interrupt that interrupted user
 *   code by the board's handler, and prepare the return to user mode.
 *   @traced_from{SRQ_JET_INT_001, SRQ_JET_SYS_007}
 *   @traces_to{LLRQ_EXCEPTIONS_JA_EXCEPTION_IRQ_USER_01}
 *
 * @llr
 * - @llrid{LLRQ_EXCEPTIONS_JA_EXCEPTION_IRQ_USER_01}:
 *   @p ja_exception_irq_user() shall set @p global_thread_stack to @p frame and
 *   call, in this order, @p ja_gdb_exception_enter() with @p frame,
 *   @p ja_gdb_exception_unmask(), @p ja_bsp_process_irq() with @p frame, and
 *   @p return_user() and @p ja_gdb_exception_leave(), both with @p frame.
 *   @traced_from{HLRQ_EXCEPTIONS_JA_EXCEPTION_IRQ_USER_01}
 *
 * @design
 * 1. Set @p global_thread_stack to @p frame.
 *    @llrref{LLRQ_EXCEPTIONS_JA_EXCEPTION_IRQ_USER_01}
 * 2. Call @p ja_gdb_exception_enter() with the argument @p frame.
 *    @llrref{LLRQ_EXCEPTIONS_JA_EXCEPTION_IRQ_USER_01}
 * 3. Call @p ja_gdb_exception_unmask().
 *    @llrref{LLRQ_EXCEPTIONS_JA_EXCEPTION_IRQ_USER_01}
 * 4. Call @p ja_bsp_process_irq() with the argument @p frame.
 *    @llrref{LLRQ_EXCEPTIONS_JA_EXCEPTION_IRQ_USER_01}
 * 5. Call @p return_user() with the argument @p frame.
 *    @llrref{LLRQ_EXCEPTIONS_JA_EXCEPTION_IRQ_USER_01}
 * 6. Call @p ja_gdb_exception_leave() with the argument @p frame.
 *    @llrref{LLRQ_EXCEPTIONS_JA_EXCEPTION_IRQ_USER_01}
 *
 * @calls
 * - ja_gdb_exception_enter()
 * - ja_gdb_exception_unmask()
 * - ja_bsp_process_irq()
 * - return_user()
 * - ja_gdb_exception_leave()
 */
void ja_exception_irq_user(interrupt_frame* frame)
{
#ifdef POK_NEEDS_GDB
    // Registers of the interrupted thread, for the GDB server.
    global_thread_stack = frame;
    ja_gdb_exception_enter(frame);
    ja_gdb_exception_unmask();
#endif /* POK_NEEDS_GDB */

    ja_bsp_process_irq(frame);
    return_user(frame);

#ifdef POK_NEEDS_GDB
    ja_gdb_exception_leave(frame);
#endif /* POK_NEEDS_GDB */
}

/**
 * @funcname ja_exception_unexpected
 *
 * @description
 * Reports an unexpected exception (an exception with SP_EL0 in the kernel, FIQ,
 * SError, AArch32) and stops the kernel.
 *
 * @params
 * @table
 * @row{frame, interrupt_frame *, [in] The exception frame.}
 * @row{kind, int32_t, [in] The kind of exception (from vectors.S).}
 * @endtable
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{names, static const char *const[6], The names of the kinds}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_EXCEPTIONS_JA_EXCEPTION_UNEXPECTED_01}:
 *   @p ja_exception_unexpected() shall report an unexpected exception (one with
 *   SP_EL0 in the kernel, an FIQ, a system error, or one from 32-bit code),
 *   with the registers, and stop the kernel.
 *   @traced_from{SRQ_JET_INT_004, SRQ_JET_CONS_015}
 *   @traces_to{LLRQ_EXCEPTIONS_JA_EXCEPTION_UNEXPECTED_01}
 *
 * @llr
 * - @llrid{LLRQ_EXCEPTIONS_JA_EXCEPTION_UNEXPECTED_01}:
 *   @p ja_exception_unexpected() shall call, in this order,
 *   @p jet_console_set_direct() with @p{TRUE}, @p printf() with
 *   @p{"[KERNEL] Unexpected %%s: ESR=0x%%lx FAR=0x%%lx\n"}, the name
 *   @p{names[kind]}, ESR_EL1 and FAR_EL1, @p dump_registers() with @p frame,
 *   and @p pok_fatal() with @p{"Unexpected exception"}; the names are
 *   @p{"exception with SP_EL0 in kernel"} for 0, @p{"FIQ in kernel"} for 1,
 *   @p{"SError in kernel"} for 2, @p{"FIQ in user space"} for 3,
 *   @p{"SError in user space"} for 4 and
 *   @p{"exception from AArch32 user space"} for 5.
 *   @traced_from{HLRQ_EXCEPTIONS_JA_EXCEPTION_UNEXPECTED_01}
 *
 * @design
 * 1. Call @p jet_console_set_direct() with the argument @p{TRUE}.
 *    @llrref{LLRQ_EXCEPTIONS_JA_EXCEPTION_UNEXPECTED_01}
 * 2. Call @p printf() with the arguments
 *    @p{"[KERNEL] Unexpected %%s: ESR=0x%%lx FAR=0x%%lx\n"}, @p{names[kind]},
 *    @p{(unsigned long)read_sysreg(esr_el1)} and
 *    @p{(unsigned long)read_sysreg(far_el1)}.
 *    @llrref{LLRQ_EXCEPTIONS_JA_EXCEPTION_UNEXPECTED_01}
 * 3. Call @p dump_registers() with the argument @p frame.
 *    @llrref{LLRQ_EXCEPTIONS_JA_EXCEPTION_UNEXPECTED_01}
 * 4. Call @p pok_fatal() with the argument @p{"Unexpected exception"}.
 *    @llrref{LLRQ_EXCEPTIONS_JA_EXCEPTION_UNEXPECTED_01}
 *
 * @calls
 * - jet_console_set_direct()
 * - printf()
 * - dump_registers()
 * - pok_fatal()
 */
void ja_exception_unexpected(interrupt_frame* frame, int32_t kind)
{
    static const char* const names[] = {
        "exception with SP_EL0 in kernel",
        "FIQ in kernel",
        "SError in kernel",
        "FIQ in user space",
        "SError in user space",
        "exception from AArch32 user space",
    };

    // The kernel stops: no timer interrupt empties the output buffer.
    jet_console_set_direct(TRUE);
    (void) printf("[KERNEL] Unexpected %s: ESR=0x%lx FAR=0x%lx\n", names[kind],
        (unsigned long)read_sysreg(esr_el1), (unsigned long)read_sysreg(far_el1));
    dump_registers(frame);
    pok_fatal("Unexpected exception");
}
