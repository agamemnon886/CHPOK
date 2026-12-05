/*
 * Institute for System Programming of the Russian Academy of Sciences
 * Copyright (C) 2016 ISPRAS
 * Copyright (C) 2026 Kirill Brazhnikov <agamemnon886@gmail.com>
 *
 * This program is free software; you can redistribute it and/or
 * modify it under the terms of the GNU General Public License
 * as published by the Free Software Foundation, Version 3.
 *
 * This program is distributed in the hope # that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.
 *
 * See the GNU General Public License version 3 for more details.
 *
 * Modified by Kirill Brazhnikov, 2026-11-05: adapted from
 * kernel/arch/x86_64/gdb.c (ported from kernel/arch/x86/gdb.c, removed with
 * the 32-bit x86 port) for arm64: GDB's AArch64 registers, including the
 * FP/SIMD ones, are read and written one at a time; breakpoint (brk),
 * software step, hardware breakpoint and watchpoint exceptions are passed
 * to the GDB server; single-stepping and hardware breakpoints and
 * watchpoints use the debug registers, also in the kernel; IRQs are masked
 * for the stepped instruction, so that no other thread runs before the step
 * is done.
 *
 * Modified by Kirill Brazhnikov, 2026-11-08: Doxygen headers for the file
 * and its functions.
 *
 * Modified by Kirill Brazhnikov, 2026-11-13: the structures and enums are used
 * by their typedef names: interrupt_frame, ja_gdb_hw_type_t, jet_fp_store_t,
 * jet_gdb_stop_reason_t; the macros and the types are moved to
 * kernel/arch/arm64/include/arch/gdb.h (hw_slot_t, the same on x86_64:
 * kernel/include/asp/gdb.h); struct hw_slot is the typedef hw_slot_t and enum
 * gdb_step_state the typedef gdb_step_state_t; the exception classes of debug
 * exceptions are in interrupt.h.
 *
 * Modified by Kirill Brazhnikov, 2026-11-14: the enum types are named with _e:
 * gdb_step_state_e (was gdb_step_state_t), ja_gdb_hw_type_e (was
 * ja_gdb_hw_type_t), jet_gdb_stop_reason_e (was jet_gdb_stop_reason_t).
 *
 * Modified by Kirill Brazhnikov, 2026-11-15: moved from
 * kernel/arch/arm64/gdb.c (the CPU support packages are in kernel/csps); the
 * comments name the new paths; sysreg.h is include/csps/arm64/cpu/sysreg.h,
 * shared with the hypervisor.
 *
 * Modified by Kirill Brazhnikov, 2026-11-16: high and low level requirements of
 * the functions, traced to the system requirements (docs/SRQs), and the steps
 * of their design linked to the LLRs.
 *
 * Modified by Kirill Brazhnikov, 2026-11-17: low level requirements of one
 * behaviour each; code that compiles to nothing (assertions, (void) x;,
 * empty branches) is left out of the design; requirements with more than one
 * "shall" are split into requirements of one "shall" each, and the high level
 * requirements trace to the system requirements split in the same way.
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
 */

/**
 * @file
 * Architecture part of the GDB server (kernel/debug/gdbserver.c) on
 * arm64.
 *
 * Debug exceptions. PSTATE.D masks them at the current exception level
 * (those from EL0 are never masked). The kernel runs with them unmasked
 * (ja_gdb_init()), so that hardware breakpoints and watchpoints work in
 * the kernel code too, and with MDSCR_EL1.KDE set. They are masked
 *
 *  - by the processor, when it takes an exception: so the GDB server
 *    and the code which saves and restores the registers never meet a
 *    hardware breakpoint or a step;
 *  - explicitly, in the code which leaves an exception handler, so that
 *    no exception comes when the return state (ELR_EL1, SPSR_EL1) is
 *    loaded, see ja_gdb_exception_leave().
 *
 * Single step. The processor steps if MDSCR_EL1.SS is set and the saved
 * state (SPSR_EL1.SS) which an exception return loads is 1; the step
 * exception follows the stepped instruction. MDSCR_EL1.SS is global, so
 * it is set only for the return to the context which steps, and cleared
 * by the first exception after that ("the step window"). If that exception
 * isn't the step exception (the instruction was a system call, or an IRQ
 * has come), the step is finished on the return to the same context.
 */

#include <config.h>

#ifdef POK_NEEDS_GDB

#include <asp/gdb.h>
#include <asp/space.h>
#include <asp/uaccess.h>
#include <gdb.h>
#include <libc.h>

#include "interrupt.h"
#include "space.h"
#include <cpu/sysreg.h>

/*
 * MISRA C:2025 Dir 1.2 deviation (this file): read_sysreg() is a GNU
 * statement expression, see sysreg.h.
 *
 * MISRA C:2025 Dir 1.2 and Dir 4.3 deviation (the cpu_*() and hw_*_write()
 * functions): system registers, the debug registers and cache maintenance
 * are accessed with GNU inline assembly, each access isolated in a small
 * function.
 */

/* The breakpoint instruction: brk #0. */
const uint8_t ja_gdb_breakpoint_insn[JA_GDB_BREAKPOINT_SIZE] = {
    0x00U, 0x00U, 0x20U, 0xD4U
};

/**
 * @funcname cpu_debug_mask
 *
 * @description
 * Masks debug exceptions at EL1 (DAIF.D).
 *
 * @globals
 * None.
 *
 * @locals
 * None.
 *
 * @hlr
 * - @hlrid{HLRQ_GDB_CPU_DEBUG_MASK_01}: @p cpu_debug_mask() shall mask the
 *   debug exceptions at exception level 1.
 *   @traced_from{SRQ_JET_DBG_005, SRQ_JET_DBG_014}
 *   @traces_to{LLRQ_GDB_CPU_DEBUG_MASK_01}
 *
 * @llr
 * - @llrid{LLRQ_GDB_CPU_DEBUG_MASK_01}: @p cpu_debug_mask() shall execute the
 *   instruction @p{msr daifset, #8} once, which sets the D bit of DAIF.
 *   @traced_from{HLRQ_GDB_CPU_DEBUG_MASK_01}
 *
 * @design
 * 1. Execute the assembly code @p{msr daifset, #8}.
 *    @llrref{LLRQ_GDB_CPU_DEBUG_MASK_01}
 *
 * @calls
 * None.
 */
static void cpu_debug_mask(void)
{
    asm volatile ("msr daifset, #8" ::: "memory");
}

/**
 * @funcname cpu_debug_unmask
 *
 * @description
 * Unmasks debug exceptions at EL1 (DAIF.D).
 *
 * @globals
 * None.
 *
 * @locals
 * None.
 *
 * @hlr
 * - @hlrid{HLRQ_GDB_CPU_DEBUG_UNMASK_01}: @p cpu_debug_unmask() shall unmask
 *   the debug exceptions at exception level 1.
 *   @traced_from{SRQ_JET_DBG_005, SRQ_JET_DBG_014}
 *   @traces_to{LLRQ_GDB_CPU_DEBUG_UNMASK_01}
 *
 * @llr
 * - @llrid{LLRQ_GDB_CPU_DEBUG_UNMASK_01}: @p cpu_debug_unmask() shall execute
 *   the instruction @p{msr daifclr, #8} once, which clears the D bit of DAIF.
 *   @traced_from{HLRQ_GDB_CPU_DEBUG_UNMASK_01}
 *
 * @design
 * 1. Execute the assembly code @p{msr daifclr, #8}.
 *    @llrref{LLRQ_GDB_CPU_DEBUG_UNMASK_01}
 *
 * @calls
 * None.
 */
static void cpu_debug_unmask(void)
{
    asm volatile ("msr daifclr, #8" ::: "memory");
}

/**
 * @funcname cpu_debug_masked
 *
 * @description
 * Tells whether debug exceptions are masked at EL1.
 *
 * @return TRUE if they are.
 *
 * @globals
 * None.
 *
 * @locals
 * None.
 *
 * @hlr
 * - @hlrid{HLRQ_GDB_CPU_DEBUG_MASKED_01}: If the debug exceptions are masked,
 *   @p cpu_debug_masked() shall return true.
 *   @traced_from{SRQ_JET_DBG_005, SRQ_JET_DBG_014}
 *   @traces_to{LLRQ_GDB_CPU_DEBUG_MASKED_01}
 * - @hlrid{HLRQ_GDB_CPU_DEBUG_MASKED_02}: If the debug exceptions are not
 *   masked, @p cpu_debug_masked() shall return false.
 *   @traced_from{SRQ_JET_DBG_005, SRQ_JET_DBG_014}
 *   @traces_to{LLRQ_GDB_CPU_DEBUG_MASKED_02}
 *
 * @llr
 * - @llrid{LLRQ_GDB_CPU_DEBUG_MASKED_01}: If @p{DAIF_D} is set in DAIF
 *   (@p read_sysreg()), @p cpu_debug_masked() shall return true.
 *   @traced_from{HLRQ_GDB_CPU_DEBUG_MASKED_01}
 * - @llrid{LLRQ_GDB_CPU_DEBUG_MASKED_02}: If @p{DAIF_D} is not set in DAIF
 *   (@p read_sysreg()), @p cpu_debug_masked() shall return false.
 *   @traced_from{HLRQ_GDB_CPU_DEBUG_MASKED_02}
 *
 * @design
 * 1. Return @p{(read_sysreg(daif) & DAIF_D) != 0U}.
 *    @llrref{LLRQ_GDB_CPU_DEBUG_MASKED_01},
 *    @llrref{LLRQ_GDB_CPU_DEBUG_MASKED_02}
 *
 * @calls
 * None.
 */
static pok_bool_t cpu_debug_masked(void)
{
    return (read_sysreg(daif) & DAIF_D) != 0U;
}

/**
 * @funcname cpu_mdscr_set
 *
 * @description
 * Sets bits of MDSCR_EL1.
 *
 * @params
 * @table
 * @row{bits, uint64_t, [in] The bits.}
 * @endtable
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{mdscr, uint64_t, MDSCR_EL1}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_GDB_CPU_MDSCR_SET_01}: @p cpu_mdscr_set() shall set bits of the
 *   debug system control register.
 *   @traced_from{SRQ_JET_DBG_005, SRQ_JET_DBG_006}
 *   @traces_to{LLRQ_GDB_CPU_MDSCR_SET_01}
 *
 * @llr
 * - @llrid{LLRQ_GDB_CPU_MDSCR_SET_01}: @p cpu_mdscr_set() shall write the value
 *   of MDSCR_EL1 back with @p bits set (@p read_sysreg(), @p write_sysreg()).
 *   @traced_from{HLRQ_GDB_CPU_MDSCR_SET_01}
 *
 * @design
 * 1. Set @p mdscr to @p{read_sysreg(mdscr_el1)}.
 *    @llrref{LLRQ_GDB_CPU_MDSCR_SET_01}
 * 2. Use the macro @p write_sysreg() with the arguments @p mdscr_el1 and
 *    @p{mdscr | bits}. @llrref{LLRQ_GDB_CPU_MDSCR_SET_01}
 *
 * @calls
 * None.
 */
static void cpu_mdscr_set(uint64_t bits)
{
    uint64_t mdscr = read_sysreg(mdscr_el1);

    write_sysreg(mdscr_el1, mdscr | bits);
}

/**
 * @funcname cpu_mdscr_clear
 *
 * @description
 * Clears bits of MDSCR_EL1.
 *
 * @params
 * @table
 * @row{bits, uint64_t, [in] The bits.}
 * @endtable
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{mdscr, uint64_t, MDSCR_EL1}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_GDB_CPU_MDSCR_CLEAR_01}: @p cpu_mdscr_clear() shall clear bits
 *   of the debug system control register.
 *   @traced_from{SRQ_JET_DBG_005, SRQ_JET_DBG_006}
 *   @traces_to{LLRQ_GDB_CPU_MDSCR_CLEAR_01}
 *
 * @llr
 * - @llrid{LLRQ_GDB_CPU_MDSCR_CLEAR_01}: @p cpu_mdscr_clear() shall write the
 *   value of MDSCR_EL1 back with @p bits cleared (@p read_sysreg(),
 *   @p write_sysreg()).
 *   @traced_from{HLRQ_GDB_CPU_MDSCR_CLEAR_01}
 *
 * @design
 * 1. Set @p mdscr to @p{read_sysreg(mdscr_el1)}.
 *    @llrref{LLRQ_GDB_CPU_MDSCR_CLEAR_01}
 * 2. Use the macro @p write_sysreg() with the arguments @p mdscr_el1 and
 *    @p{mdscr & ~bits}. @llrref{LLRQ_GDB_CPU_MDSCR_CLEAR_01}
 *
 * @calls
 * None.
 */
static void cpu_mdscr_clear(uint64_t bits)
{
    uint64_t mdscr = read_sysreg(mdscr_el1);

    write_sysreg(mdscr_el1, mdscr & ~bits);
}

/**
 * @funcname cpu_os_lock_clear
 *
 * @description
 * Clears the OS lock, which is set at reset and blocks the debug exceptions.
 *
 * @globals
 * None.
 *
 * @locals
 * None.
 *
 * @hlr
 * - @hlrid{HLRQ_GDB_CPU_OS_LOCK_CLEAR_01}: @p cpu_os_lock_clear() shall clear
 *   the OS lock, which blocks the debug exceptions after reset.
 *   @traced_from{SRQ_JET_DBG_005}
 *   @traces_to{LLRQ_GDB_CPU_OS_LOCK_CLEAR_01}
 *
 * @llr
 * - @llrid{LLRQ_GDB_CPU_OS_LOCK_CLEAR_01}: @p cpu_os_lock_clear() shall execute
 *   the instruction @p{msr oslar_el1, xzr} once, which writes 0 to OSLAR_EL1.
 *   @traced_from{HLRQ_GDB_CPU_OS_LOCK_CLEAR_01}
 *
 * @design
 * 1. Execute the assembly code @p{msr oslar_el1, xzr}.
 *    @llrref{LLRQ_GDB_CPU_OS_LOCK_CLEAR_01}
 *
 * @calls
 * None.
 */
static void cpu_os_lock_clear(void)
{
    asm volatile ("msr oslar_el1, xzr" ::: "memory");
}

/**
 * @funcname cpu_dcache_clean
 *
 * @description
 * Cleans the data cache line of an address to the point of unification.
 *
 * @params
 * @table
 * @row{addr, uintptr_t, [in] The address.}
 * @endtable
 *
 * @globals
 * None.
 *
 * @locals
 * None.
 *
 * @hlr
 * - @hlrid{HLRQ_GDB_CPU_DCACHE_CLEAN_01}: @p cpu_dcache_clean() shall clean the
 *   data cache line of an address to the point of unification.
 *   @traced_from{SRQ_JET_DBG_004}
 *   @traces_to{LLRQ_GDB_CPU_DCACHE_CLEAN_01}
 *
 * @llr
 * - @llrid{LLRQ_GDB_CPU_DCACHE_CLEAN_01}: @p cpu_dcache_clean() shall execute
 *   the instruction @p{dc cvau} once with @p addr.
 *   @traced_from{HLRQ_GDB_CPU_DCACHE_CLEAN_01}
 *
 * @design
 * 1. Execute the assembly code @p{dc cvau, %0}.
 *    @llrref{LLRQ_GDB_CPU_DCACHE_CLEAN_01}
 *
 * @calls
 * None.
 */
static void cpu_dcache_clean(uintptr_t addr)
{
    asm volatile ("dc cvau, %0" : : "r" (addr) : "memory");
}

/**
 * @funcname cpu_icache_invalidate
 *
 * @description
 * Invalidates the instruction cache, after the data caches are clean.
 *
 * @globals
 * None.
 *
 * @locals
 * None.
 *
 * @hlr
 * - @hlrid{HLRQ_GDB_CPU_ICACHE_INVALIDATE_01}: @p cpu_icache_invalidate() shall
 *   invalidate the instruction cache once the data caches are clean.
 *   @traced_from{SRQ_JET_DBG_004}
 *   @traces_to{LLRQ_GDB_CPU_ICACHE_INVALIDATE_01}
 *
 * @llr
 * - @llrid{LLRQ_GDB_CPU_ICACHE_INVALIDATE_01}: @p cpu_icache_invalidate() shall
 *   execute, in this order, the instructions @p{dsb ish}, @p{ic iallu},
 *   @p{dsb ish} and @p isb.
 *   @traced_from{HLRQ_GDB_CPU_ICACHE_INVALIDATE_01}
 *
 * @design
 * 1. Execute the assembly code @p{dsb ish; ic iallu; dsb ish; isb}.
 *    @llrref{LLRQ_GDB_CPU_ICACHE_INVALIDATE_01}
 *
 * @calls
 * None.
 */
static void cpu_icache_invalidate(void)
{
    asm volatile ("dsb ish\n ic iallu\n dsb ish\n isb" ::: "memory");
}

/**
 * @funcname hw_breakpoint_write
 *
 * @description
 * Writes a breakpoint register pair DBGBVR<n>_EL1 and DBGBCR<n>_EL1 (the
 * control is disabled while the value changes).
 *
 * @params
 * @table
 * @row{n, uint32_t, [in] The register's number (0-5).}
 * @row{value, uint64_t, [in] The address.}
 * @row{control, uint64_t, [in] The control (0 to disable).}
 * @endtable
 *
 * @globals
 * None.
 *
 * @locals
 * None.
 *
 * @hlr
 * - @hlrid{HLRQ_GDB_HW_BREAKPOINT_WRITE_01}: @p hw_breakpoint_write() shall
 *   write one of the six pairs of breakpoint registers, with the control
 *   disabled while the address changes.
 *   @traced_from{SRQ_JET_DBG_005}
 *   @traces_to{LLRQ_GDB_HW_BREAKPOINT_WRITE_01,
 *     LLRQ_GDB_HW_BREAKPOINT_WRITE_02}
 *
 * @llr
 * - @llrid{LLRQ_GDB_HW_BREAKPOINT_WRITE_01}: If @p n is from 0 to 5,
 *   @p hw_breakpoint_write() shall write with @p write_sysreg(), in this order,
 *   0 to the breakpoint control register @p n (DBGBCR0_EL1 to DBGBCR5_EL1),
 *   @p value to the breakpoint value register @p n (DBGBVR0_EL1 to DBGBVR5_EL1)
 *   and @p control to the breakpoint control register @p n.
 *   @traced_from{HLRQ_GDB_HW_BREAKPOINT_WRITE_01}
 * - @llrid{LLRQ_GDB_HW_BREAKPOINT_WRITE_02}: If @p n is greater than 5,
 *   @p hw_breakpoint_write() shall write no register.
 *   @traced_from{HLRQ_GDB_HW_BREAKPOINT_WRITE_01}
 *
 * @design
 * 1. Depending on @p{n}: @llrref{LLRQ_GDB_HW_BREAKPOINT_WRITE_01},
 *    @llrref{LLRQ_GDB_HW_BREAKPOINT_WRITE_02}
 *    1. Case @p{0U}: @llrref{LLRQ_GDB_HW_BREAKPOINT_WRITE_01}
 *       1. Use the macro @p write_sysreg() with the arguments @p dbgbcr0_el1
 *          and @p{0U}.
 *       2. Use the macro @p write_sysreg() with the arguments @p dbgbvr0_el1
 *          and @p value.
 *       3. Use the macro @p write_sysreg() with the arguments @p dbgbcr0_el1
 *          and @p control.
 *       4. Leave the switch.
 *    2. Case @p{1U}: @llrref{LLRQ_GDB_HW_BREAKPOINT_WRITE_01}
 *       1. Use the macro @p write_sysreg() with the arguments @p dbgbcr1_el1
 *          and @p{0U}.
 *       2. Use the macro @p write_sysreg() with the arguments @p dbgbvr1_el1
 *          and @p value.
 *       3. Use the macro @p write_sysreg() with the arguments @p dbgbcr1_el1
 *          and @p control.
 *       4. Leave the switch.
 *    3. Case @p{2U}: @llrref{LLRQ_GDB_HW_BREAKPOINT_WRITE_01}
 *       1. Use the macro @p write_sysreg() with the arguments @p dbgbcr2_el1
 *          and @p{0U}.
 *       2. Use the macro @p write_sysreg() with the arguments @p dbgbvr2_el1
 *          and @p value.
 *       3. Use the macro @p write_sysreg() with the arguments @p dbgbcr2_el1
 *          and @p control.
 *       4. Leave the switch.
 *    4. Case @p{3U}: @llrref{LLRQ_GDB_HW_BREAKPOINT_WRITE_01}
 *       1. Use the macro @p write_sysreg() with the arguments @p dbgbcr3_el1
 *          and @p{0U}.
 *       2. Use the macro @p write_sysreg() with the arguments @p dbgbvr3_el1
 *          and @p value.
 *       3. Use the macro @p write_sysreg() with the arguments @p dbgbcr3_el1
 *          and @p control.
 *       4. Leave the switch.
 *    5. Case @p{4U}: @llrref{LLRQ_GDB_HW_BREAKPOINT_WRITE_01}
 *       1. Use the macro @p write_sysreg() with the arguments @p dbgbcr4_el1
 *          and @p{0U}.
 *       2. Use the macro @p write_sysreg() with the arguments @p dbgbvr4_el1
 *          and @p value.
 *       3. Use the macro @p write_sysreg() with the arguments @p dbgbcr4_el1
 *          and @p control.
 *       4. Leave the switch.
 *    6. Case @p{5U}: @llrref{LLRQ_GDB_HW_BREAKPOINT_WRITE_01}
 *       1. Use the macro @p write_sysreg() with the arguments @p dbgbcr5_el1
 *          and @p{0U}.
 *       2. Use the macro @p write_sysreg() with the arguments @p dbgbvr5_el1
 *          and @p value.
 *       3. Use the macro @p write_sysreg() with the arguments @p dbgbcr5_el1
 *          and @p control.
 *       4. Leave the switch.
 *    7. Otherwise (default): @llrref{LLRQ_GDB_HW_BREAKPOINT_WRITE_02}
 *       1. Leave the switch.
 *
 * @calls
 * None.
 */
static void hw_breakpoint_write(uint32_t n, uint64_t value, uint64_t control)
{
    switch (n)
    {
    case 0U:
        write_sysreg(dbgbcr0_el1, 0U);
        write_sysreg(dbgbvr0_el1, value);
        write_sysreg(dbgbcr0_el1, control);
        break;
    case 1U:
        write_sysreg(dbgbcr1_el1, 0U);
        write_sysreg(dbgbvr1_el1, value);
        write_sysreg(dbgbcr1_el1, control);
        break;
    case 2U:
        write_sysreg(dbgbcr2_el1, 0U);
        write_sysreg(dbgbvr2_el1, value);
        write_sysreg(dbgbcr2_el1, control);
        break;
    case 3U:
        write_sysreg(dbgbcr3_el1, 0U);
        write_sysreg(dbgbvr3_el1, value);
        write_sysreg(dbgbcr3_el1, control);
        break;
    case 4U:
        write_sysreg(dbgbcr4_el1, 0U);
        write_sysreg(dbgbvr4_el1, value);
        write_sysreg(dbgbcr4_el1, control);
        break;
    case 5U:
        write_sysreg(dbgbcr5_el1, 0U);
        write_sysreg(dbgbvr5_el1, value);
        write_sysreg(dbgbcr5_el1, control);
        break;
    default:
        // JA_GDB_HW_BREAKPOINTS is 6.
        break;
    }
}

/**
 * @funcname hw_watchpoint_write
 *
 * @description
 * Writes a watchpoint register pair DBGWVR<n>_EL1 and DBGWCR<n>_EL1 (the
 * control is disabled while the value changes).
 *
 * @params
 * @table
 * @row{n, uint32_t, [in] The register's number (0-3).}
 * @row{value, uint64_t, [in] The address.}
 * @row{control, uint64_t, [in] The control (0 to disable).}
 * @endtable
 *
 * @globals
 * None.
 *
 * @locals
 * None.
 *
 * @hlr
 * - @hlrid{HLRQ_GDB_HW_WATCHPOINT_WRITE_01}: @p hw_watchpoint_write() shall
 *   write one of the four pairs of watchpoint registers, with the control
 *   disabled while the address changes.
 *   @traced_from{SRQ_JET_DBG_005}
 *   @traces_to{LLRQ_GDB_HW_WATCHPOINT_WRITE_01,
 *     LLRQ_GDB_HW_WATCHPOINT_WRITE_02}
 *
 * @llr
 * - @llrid{LLRQ_GDB_HW_WATCHPOINT_WRITE_01}: If @p n is from 0 to 3,
 *   @p hw_watchpoint_write() shall write with @p write_sysreg(), in this order,
 *   0 to the watchpoint control register @p n (DBGWCR0_EL1 to DBGWCR3_EL1),
 *   @p value to the watchpoint value register @p n (DBGWVR0_EL1 to DBGWVR3_EL1)
 *   and @p control to the watchpoint control register @p n.
 *   @traced_from{HLRQ_GDB_HW_WATCHPOINT_WRITE_01}
 * - @llrid{LLRQ_GDB_HW_WATCHPOINT_WRITE_02}: If @p n is greater than 3,
 *   @p hw_watchpoint_write() shall write no register.
 *   @traced_from{HLRQ_GDB_HW_WATCHPOINT_WRITE_01}
 *
 * @design
 * 1. Depending on @p{n}: @llrref{LLRQ_GDB_HW_WATCHPOINT_WRITE_01},
 *    @llrref{LLRQ_GDB_HW_WATCHPOINT_WRITE_02}
 *    1. Case @p{0U}: @llrref{LLRQ_GDB_HW_WATCHPOINT_WRITE_01}
 *       1. Use the macro @p write_sysreg() with the arguments @p dbgwcr0_el1
 *          and @p{0U}.
 *       2. Use the macro @p write_sysreg() with the arguments @p dbgwvr0_el1
 *          and @p value.
 *       3. Use the macro @p write_sysreg() with the arguments @p dbgwcr0_el1
 *          and @p control.
 *       4. Leave the switch.
 *    2. Case @p{1U}: @llrref{LLRQ_GDB_HW_WATCHPOINT_WRITE_01}
 *       1. Use the macro @p write_sysreg() with the arguments @p dbgwcr1_el1
 *          and @p{0U}.
 *       2. Use the macro @p write_sysreg() with the arguments @p dbgwvr1_el1
 *          and @p value.
 *       3. Use the macro @p write_sysreg() with the arguments @p dbgwcr1_el1
 *          and @p control.
 *       4. Leave the switch.
 *    3. Case @p{2U}: @llrref{LLRQ_GDB_HW_WATCHPOINT_WRITE_01}
 *       1. Use the macro @p write_sysreg() with the arguments @p dbgwcr2_el1
 *          and @p{0U}.
 *       2. Use the macro @p write_sysreg() with the arguments @p dbgwvr2_el1
 *          and @p value.
 *       3. Use the macro @p write_sysreg() with the arguments @p dbgwcr2_el1
 *          and @p control.
 *       4. Leave the switch.
 *    4. Case @p{3U}: @llrref{LLRQ_GDB_HW_WATCHPOINT_WRITE_01}
 *       1. Use the macro @p write_sysreg() with the arguments @p dbgwcr3_el1
 *          and @p{0U}.
 *       2. Use the macro @p write_sysreg() with the arguments @p dbgwvr3_el1
 *          and @p value.
 *       3. Use the macro @p write_sysreg() with the arguments @p dbgwcr3_el1
 *          and @p control.
 *       4. Leave the switch.
 *    5. Otherwise (default): @llrref{LLRQ_GDB_HW_WATCHPOINT_WRITE_02}
 *       1. Leave the switch.
 *
 * @calls
 * None.
 */
static void hw_watchpoint_write(uint32_t n, uint64_t value, uint64_t control)
{
    switch (n)
    {
    case 0U:
        write_sysreg(dbgwcr0_el1, 0U);
        write_sysreg(dbgwvr0_el1, value);
        write_sysreg(dbgwcr0_el1, control);
        break;
    case 1U:
        write_sysreg(dbgwcr1_el1, 0U);
        write_sysreg(dbgwvr1_el1, value);
        write_sysreg(dbgwcr1_el1, control);
        break;
    case 2U:
        write_sysreg(dbgwcr2_el1, 0U);
        write_sysreg(dbgwvr2_el1, value);
        write_sysreg(dbgwcr2_el1, control);
        break;
    case 3U:
        write_sysreg(dbgwcr3_el1, 0U);
        write_sysreg(dbgwvr3_el1, value);
        write_sysreg(dbgwcr3_el1, control);
        break;
    default:
        // JA_GDB_HW_WATCHPOINTS is 4.
        break;
    }
}

/**
 * @funcname put_le
 *
 * @description
 * Stores the low bytes of a value, little-endian.
 *
 * @params
 * @table
 * @row{value, uint64_t, [in] The value.}
 * @row{size, size_t, [in] The number of bytes.}
 * @row{out, uint8_t *, [out] Where they are stored.}
 * @endtable
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{i, size_t, The index of the byte}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_GDB_ARM64_PUT_LE_01}: @p put_le() shall store the low bytes of
 *   a value in little-endian order, the order of the registers in the protocol.
 *   @traced_from{SRQ_JET_DBG_004}
 *   @traces_to{LLRQ_GDB_ARM64_PUT_LE_01}
 *
 * @llr
 * - @llrid{LLRQ_GDB_ARM64_PUT_LE_01}: @p put_le() shall store the bits
 *   @p{8 * i + 7} to @p{8 * i} of @p value at @p{out[i]}, for each @p i less
 *   than @p size.
 *   @traced_from{HLRQ_GDB_ARM64_PUT_LE_01}
 *
 * @design
 * 1. Set @p i to @p{0U}; then while @p i is less than @p size, repeat (after
 *    each pass: increment @p i): @llrref{LLRQ_GDB_ARM64_PUT_LE_01}
 *    1. Set @p{out[i]} to @p{(uint8_t)(value >> (8U * i))}.
 *
 * @calls
 * None.
 */
static void put_le(uint64_t value, size_t size, uint8_t* out)
{
    for (size_t i = 0U; i < size; i++)
    {
        out[i] = (uint8_t)(value >> (8U * i));
    }
}

/**
 * @funcname get_le
 *
 * @description
 * Loads bytes at an offset as a little-endian value.
 *
 * @params
 * @table
 * @row{in, const uint8_t *, [in] The bytes.}
 * @row{offset, size_t, [in] The offset.}
 * @row{size, size_t, [in] The number of bytes.}
 * @endtable
 *
 * @return The value.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{i, size_t, The index of the byte}
 * @row{value, uint64_t, The value}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_GDB_ARM64_GET_LE_01}: @p get_le() shall give the value of bytes
 *   in little-endian order.
 *   @traced_from{SRQ_JET_DBG_004}
 *   @traces_to{LLRQ_GDB_ARM64_GET_LE_01}
 *
 * @llr
 * - @llrid{LLRQ_GDB_ARM64_GET_LE_01}: @p get_le() shall return the value whose
 *   bits @p{8 * i + 7} to @p{8 * i} are @p{in[offset + i]}, for each @p i less
 *   than @p size, and whose other bits are 0.
 *   @traced_from{HLRQ_GDB_ARM64_GET_LE_01}
 *
 * @design
 * 1. Set @p value to @p{0U}. @llrref{LLRQ_GDB_ARM64_GET_LE_01}
 * 2. Set @p i to @p{0U}; then while @p i is less than @p size, repeat (after
 *    each pass: increment @p i): @llrref{LLRQ_GDB_ARM64_GET_LE_01}
 *    1. Set the bits @p{(uint64_t)in[offset + i] << (8U * i)} in @p value.
 * 3. Return @p value. @llrref{LLRQ_GDB_ARM64_GET_LE_01}
 *
 * @calls
 * None.
 */
static uint64_t get_le(const uint8_t* in, size_t offset, size_t size)
{
    uint64_t value = 0U;

    for (size_t i = 0U; i < size; i++)
    {
        value |= (uint64_t)in[offset + i] << (8U * i);
    }

    return value;
}

/**
 * @funcname ja_gdb_register_size
 *
 * @description
 * Returns the size of a GDB register: 8 for x0-x30, sp and pc, 4 for cpsr, fpsr
 * and fpcr, 16 for v0-v31.
 *
 * @params
 * @table
 * @row{regno, uint32_t, [in] GDB's number of the register.}
 * @endtable
 *
 * @return The size, or 0 for no such register.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{size, size_t, The size}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_GDB_ARM64_JA_GDB_REGISTER_SIZE_01}: @p ja_gdb_register_size()
 *   shall give the size of each register that the debugger knows: 8 bytes for
 *   x0 to x30, SP and PC, 4 for CPSR, FPSR and FPCR, 16 for v0 to v31, and 0
 *   for no such register.
 *   @traced_from{SRQ_JET_DBG_004}
 *   @traces_to{LLRQ_GDB_ARM64_JA_GDB_REGISTER_SIZE_01,
 *     LLRQ_GDB_ARM64_JA_GDB_REGISTER_SIZE_02,
 *     LLRQ_GDB_ARM64_JA_GDB_REGISTER_SIZE_03,
 *     LLRQ_GDB_ARM64_JA_GDB_REGISTER_SIZE_04,
 *     LLRQ_GDB_ARM64_JA_GDB_REGISTER_SIZE_05}
 *
 * @llr
 * - @llrid{LLRQ_GDB_ARM64_JA_GDB_REGISTER_SIZE_01}: If @p regno is not greater
 *   than @p{REG_PC}, @p ja_gdb_register_size() shall return 8.
 *   @traced_from{HLRQ_GDB_ARM64_JA_GDB_REGISTER_SIZE_01}
 * - @llrid{LLRQ_GDB_ARM64_JA_GDB_REGISTER_SIZE_02}: If @p regno is
 *   @p{REG_CPSR}, @p ja_gdb_register_size() shall return 4.
 *   @traced_from{HLRQ_GDB_ARM64_JA_GDB_REGISTER_SIZE_01}
 * - @llrid{LLRQ_GDB_ARM64_JA_GDB_REGISTER_SIZE_03}: If @p regno is greater than
 *   @p{REG_PC}, is not @p{REG_CPSR} and is not greater than @p{REG_V31},
 *   @p ja_gdb_register_size() shall return 16.
 *   @traced_from{HLRQ_GDB_ARM64_JA_GDB_REGISTER_SIZE_01}
 * - @llrid{LLRQ_GDB_ARM64_JA_GDB_REGISTER_SIZE_04}: If @p regno is greater than
 *   @p{REG_V31} and is not greater than @p{REG_FPCR}, @p ja_gdb_register_size()
 *   shall return 4.
 *   @traced_from{HLRQ_GDB_ARM64_JA_GDB_REGISTER_SIZE_01}
 * - @llrid{LLRQ_GDB_ARM64_JA_GDB_REGISTER_SIZE_05}: If @p regno is greater than
 *   @p{REG_FPCR}, @p ja_gdb_register_size() shall return 0.
 *   @traced_from{HLRQ_GDB_ARM64_JA_GDB_REGISTER_SIZE_01}
 *
 * @design
 * 1. If @p regno is less than or equal to @p{REG_PC}:
 *    @llrref{LLRQ_GDB_ARM64_JA_GDB_REGISTER_SIZE_01}
 *    1. Set @p size to @p{8U}.
 * 2. Otherwise, if @p regno is equal to @p{REG_CPSR}:
 *    @llrref{LLRQ_GDB_ARM64_JA_GDB_REGISTER_SIZE_02}
 *    1. Set @p size to @p{4U}.
 * 3. Otherwise, if @p regno is less than or equal to @p{REG_V31}:
 *    @llrref{LLRQ_GDB_ARM64_JA_GDB_REGISTER_SIZE_03}
 *    1. Set @p size to @p{16U}.
 * 4. Otherwise, if @p regno is less than or equal to @p{REG_FPCR}:
 *    @llrref{LLRQ_GDB_ARM64_JA_GDB_REGISTER_SIZE_04}
 *    1. Set @p size to @p{4U}.
 * 5. Otherwise: @llrref{LLRQ_GDB_ARM64_JA_GDB_REGISTER_SIZE_05}
 *    1. Set @p size to @p{0U}.
 * 6. Return @p size. @llrref{LLRQ_GDB_ARM64_JA_GDB_REGISTER_SIZE_01},
 *    @llrref{LLRQ_GDB_ARM64_JA_GDB_REGISTER_SIZE_02},
 *    @llrref{LLRQ_GDB_ARM64_JA_GDB_REGISTER_SIZE_03},
 *    @llrref{LLRQ_GDB_ARM64_JA_GDB_REGISTER_SIZE_04},
 *    @llrref{LLRQ_GDB_ARM64_JA_GDB_REGISTER_SIZE_05}
 *
 * @calls
 * None.
 */
size_t ja_gdb_register_size(uint32_t regno)
{
    size_t size;

    if (regno <= REG_PC) {
        size = 8U;
    } else if (regno == REG_CPSR) {
        size = 4U;
    } else if (regno <= REG_V31) {
        size = 16U;
    } else if (regno <= REG_FPCR) {
        size = 4U;
    } else {
        size = 0U;
    }

    return size;
}

/**
 * @funcname ja_gdb_context_is_user
 *
 * @description
 * Tells whether a context runs at EL0 (SPSR_EL1.M is 0).
 *
 * @params
 * @table
 * @row{ctx, const interrupt_frame *, [in] The context.}
 * @endtable
 *
 * @return TRUE for user space.
 *
 * @globals
 * None.
 *
 * @locals
 * None.
 *
 * @hlr
 * - @hlrid{HLRQ_GDB_ARM64_JA_GDB_CONTEXT_IS_USER_01}: If a context runs at
 *   exception level 0, @p ja_gdb_context_is_user() shall return true.
 *   @traced_from{SRQ_JET_DBG_002}
 *   @traces_to{LLRQ_GDB_ARM64_JA_GDB_CONTEXT_IS_USER_01}
 * - @hlrid{HLRQ_GDB_ARM64_JA_GDB_CONTEXT_IS_USER_02}: If a context runs at an
 *   exception level above 0, @p ja_gdb_context_is_user() shall return false.
 *   @traced_from{SRQ_JET_DBG_002}
 *   @traces_to{LLRQ_GDB_ARM64_JA_GDB_CONTEXT_IS_USER_02}
 *
 * @llr
 * - @llrid{LLRQ_GDB_ARM64_JA_GDB_CONTEXT_IS_USER_01}: If the bits
 *   @p{SPSR_M_MASK} of @p spsr of @p ctx are 0, @p ja_gdb_context_is_user()
 *   shall return true.
 *   @traced_from{HLRQ_GDB_ARM64_JA_GDB_CONTEXT_IS_USER_01}
 * - @llrid{LLRQ_GDB_ARM64_JA_GDB_CONTEXT_IS_USER_02}: If the bits
 *   @p{SPSR_M_MASK} of @p spsr of @p ctx are not 0, @p ja_gdb_context_is_user()
 *   shall return false.
 *   @traced_from{HLRQ_GDB_ARM64_JA_GDB_CONTEXT_IS_USER_02}
 *
 * @design
 * 1. Return @p{(ctx->spsr & SPSR_M_MASK) == 0U}.
 *    @llrref{LLRQ_GDB_ARM64_JA_GDB_CONTEXT_IS_USER_01},
 *    @llrref{LLRQ_GDB_ARM64_JA_GDB_CONTEXT_IS_USER_02}
 *
 * @calls
 * None.
 */
pok_bool_t ja_gdb_context_is_user(const interrupt_frame* ctx)
{
    return (ctx->spsr & SPSR_M_MASK) == 0U;
}

/**
 * @funcname frame_register_get
 *
 * @description
 * Returns an integer register (up to cpsr) of an exception frame: sp is SP_EL0
 * for user code, the address after the frame for kernel code; the step bit of
 * cpsr is left out (the processor's, not the program's).
 *
 * @params
 * @table
 * @row{frame, const interrupt_frame *, [in] The frame.}
 * @row{regno, uint32_t, [in] GDB's number of the register.}
 * @endtable
 *
 * @return The value.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{value, uint64_t, The value}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_GDB_ARM64_FRAME_REGISTER_GET_01}: If @p regno is a general
 *   register (x0 to x30), @p frame_register_get() shall return its value in the
 *   exception frame.
 *   @traced_from{SRQ_JET_DBG_004}
 *   @traces_to{LLRQ_GDB_ARM64_FRAME_REGISTER_GET_01}
 * - @hlrid{HLRQ_GDB_ARM64_FRAME_REGISTER_GET_02}: If @p regno is SP and the
 *   frame is of user code, @p frame_register_get() shall return SP_EL0 of the
 *   frame.
 *   @traced_from{SRQ_JET_DBG_004}
 *   @traces_to{LLRQ_GDB_ARM64_FRAME_REGISTER_GET_02}
 * - @hlrid{HLRQ_GDB_ARM64_FRAME_REGISTER_GET_03}: If @p regno is SP and the
 *   frame is of kernel code, @p frame_register_get() shall return the address
 *   that follows the frame.
 *   @traced_from{SRQ_JET_DBG_004}
 *   @traces_to{LLRQ_GDB_ARM64_FRAME_REGISTER_GET_03}
 * - @hlrid{HLRQ_GDB_ARM64_FRAME_REGISTER_GET_04}: If @p regno is PC,
 *   @p frame_register_get() shall return the exception link register of the
 *   frame.
 *   @traced_from{SRQ_JET_DBG_004}
 *   @traces_to{LLRQ_GDB_ARM64_FRAME_REGISTER_GET_04}
 * - @hlrid{HLRQ_GDB_ARM64_FRAME_REGISTER_GET_05}: If @p regno is CPSR,
 *   @p frame_register_get() shall return the saved program status of the frame
 *   without its step bit.
 *   @traced_from{SRQ_JET_DBG_004}
 *   @traces_to{LLRQ_GDB_ARM64_FRAME_REGISTER_GET_05}
 *
 * @llr
 * - @llrid{LLRQ_GDB_ARM64_FRAME_REGISTER_GET_01}: If @p regno is less than 31,
 *   @p frame_register_get() shall return @p{x[regno]} of @p frame.
 *   @traced_from{HLRQ_GDB_ARM64_FRAME_REGISTER_GET_01}
 * - @llrid{LLRQ_GDB_ARM64_FRAME_REGISTER_GET_02}: If @p regno is @p{REG_SP} and
 *   @p ja_gdb_context_is_user() returns true for @p frame,
 *   @p frame_register_get() shall return @p sp_el0 of @p frame.
 *   @traced_from{HLRQ_GDB_ARM64_FRAME_REGISTER_GET_02}
 * - @llrid{LLRQ_GDB_ARM64_FRAME_REGISTER_GET_03}: If @p regno is @p{REG_SP} and
 *   @p ja_gdb_context_is_user() returns false for @p frame,
 *   @p frame_register_get() shall return the address that follows the frame
 *   (@p frame plus the size of the frame).
 *   @traced_from{HLRQ_GDB_ARM64_FRAME_REGISTER_GET_03}
 * - @llrid{LLRQ_GDB_ARM64_FRAME_REGISTER_GET_04}: If @p regno is @p{REG_PC},
 *   @p frame_register_get() shall return @p elr of @p frame.
 *   @traced_from{HLRQ_GDB_ARM64_FRAME_REGISTER_GET_04}
 * - @llrid{LLRQ_GDB_ARM64_FRAME_REGISTER_GET_05}: If @p regno is not less than
 *   31 and is neither @p{REG_SP} nor @p{REG_PC}, @p frame_register_get() shall
 *   return @p spsr of @p frame with @p{SPSR_SS} cleared.
 *   @traced_from{HLRQ_GDB_ARM64_FRAME_REGISTER_GET_05}
 *
 * @design
 * 1. If @p regno is less than @p{31U}:
 *    @llrref{LLRQ_GDB_ARM64_FRAME_REGISTER_GET_01}
 *    1. Set @p value to @p{frame->x[regno]}.
 * 2. Otherwise, if @p regno is equal to @p{REG_SP}:
 *    @llrref{LLRQ_GDB_ARM64_FRAME_REGISTER_GET_02},
 *    @llrref{LLRQ_GDB_ARM64_FRAME_REGISTER_GET_03}
 *    1. Set @p value to @p{ja_gdb_context_is_user(frame) ? frame->sp_el0 :}
 *       @p{((uint64_t)(uintptr_t)frame + sizeof(*frame))}.
 * 3. Otherwise, if @p regno is equal to @p{REG_PC}:
 *    @llrref{LLRQ_GDB_ARM64_FRAME_REGISTER_GET_04}
 *    1. Set @p value to @p{frame->elr}.
 * 4. Otherwise: @llrref{LLRQ_GDB_ARM64_FRAME_REGISTER_GET_05}
 *    1. Set @p value to @p{frame->spsr & ~SPSR_SS}.
 * 5. Return @p value. @llrref{LLRQ_GDB_ARM64_FRAME_REGISTER_GET_01},
 *    @llrref{LLRQ_GDB_ARM64_FRAME_REGISTER_GET_02},
 *    @llrref{LLRQ_GDB_ARM64_FRAME_REGISTER_GET_03},
 *    @llrref{LLRQ_GDB_ARM64_FRAME_REGISTER_GET_04},
 *    @llrref{LLRQ_GDB_ARM64_FRAME_REGISTER_GET_05}
 *
 * @calls
 * - ja_gdb_context_is_user()
 */
/*
 * Value of integer register 'regno' (up to cpsr) of the frame.
 *
 * MISRA C:2025 Rule 11.4 deviation: the stack pointer of kernel code is the
 * address after the frame, which the exception entry has put on its stack.
 */
static uint64_t frame_register_get(const interrupt_frame* frame,
    uint32_t regno)
{
    uint64_t value;

    if (regno < 31U) {
        value = frame->x[regno];
    } else if (regno == REG_SP) {
        value = ja_gdb_context_is_user(frame) ? frame->sp_el0
            : ((uint64_t)(uintptr_t)frame + sizeof(*frame));
    } else if (regno == REG_PC) {
        value = frame->elr;
    } else {
        // The step bit is the processor's, not the program's.
        value = frame->spsr & ~SPSR_SS;
    }

    return value;
}

/**
 * @funcname frame_register_set
 *
 * @description
 * Sets an integer register (up to cpsr) of an exception frame. Only the
 * condition flags of cpsr are changed, so GDB can't change the exception level
 * or unmask interrupts; the sp of kernel code and an unaligned pc can't be set.
 *
 * @params
 * @table
 * @row{frame, interrupt_frame *, [in,out] The frame.}
 * @row{regno, uint32_t, [in] GDB's number of the register.}
 * @row{value, uint64_t, [in] The value.}
 * @endtable
 *
 * @return FALSE if it can't be set.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{written, pok_bool_t, Whether it was set}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_GDB_ARM64_FRAME_REGISTER_SET_01}: If @p regno is a general
 *   register, SP of a frame of user code, PC with a value aligned on an
 *   instruction, or CPSR, @p frame_register_set() shall set the register in the
 *   exception frame (for CPSR only its condition flags) and return @p{TRUE}.
 *   @traced_from{SRQ_JET_DBG_004}
 *   @traces_to{LLRQ_GDB_ARM64_FRAME_REGISTER_SET_01,
 *     LLRQ_GDB_ARM64_FRAME_REGISTER_SET_02,
 *     LLRQ_GDB_ARM64_FRAME_REGISTER_SET_04,
 *     LLRQ_GDB_ARM64_FRAME_REGISTER_SET_06}
 * - @hlrid{HLRQ_GDB_ARM64_FRAME_REGISTER_SET_02}: If @p regno is SP of a frame
 *   of kernel code, or PC with a value not aligned on an instruction,
 *   @p frame_register_set() shall return @p{FALSE} without changing the frame.
 *   @traced_from{SRQ_JET_DBG_004}
 *   @traces_to{LLRQ_GDB_ARM64_FRAME_REGISTER_SET_03,
 *     LLRQ_GDB_ARM64_FRAME_REGISTER_SET_05}
 *
 * @llr
 * - @llrid{LLRQ_GDB_ARM64_FRAME_REGISTER_SET_01}: If @p regno is less than 31,
 *   @p frame_register_set() shall set @p{x[regno]} of @p frame to @p value and
 *   return @p{TRUE}.
 *   @traced_from{HLRQ_GDB_ARM64_FRAME_REGISTER_SET_01}
 * - @llrid{LLRQ_GDB_ARM64_FRAME_REGISTER_SET_02}: If @p regno is @p{REG_SP} and
 *   @p ja_gdb_context_is_user() returns true for @p frame,
 *   @p frame_register_set() shall set @p sp_el0 of @p frame to @p value and
 *   return @p{TRUE}.
 *   @traced_from{HLRQ_GDB_ARM64_FRAME_REGISTER_SET_01}
 * - @llrid{LLRQ_GDB_ARM64_FRAME_REGISTER_SET_03}: If @p regno is @p{REG_SP} and
 *   @p ja_gdb_context_is_user() returns false for @p frame,
 *   @p frame_register_set() shall return @p{FALSE} and leave @p frame as it is.
 *   @traced_from{HLRQ_GDB_ARM64_FRAME_REGISTER_SET_02}
 * - @llrid{LLRQ_GDB_ARM64_FRAME_REGISTER_SET_04}: If @p regno is @p{REG_PC} and
 *   @p value is a multiple of @p{JA_GDB_BREAKPOINT_SIZE},
 *   @p frame_register_set() shall set @p elr of @p frame to @p value and return
 *   @p{TRUE}.
 *   @traced_from{HLRQ_GDB_ARM64_FRAME_REGISTER_SET_01}
 * - @llrid{LLRQ_GDB_ARM64_FRAME_REGISTER_SET_05}: If @p regno is @p{REG_PC} and
 *   @p value is not a multiple of @p{JA_GDB_BREAKPOINT_SIZE},
 *   @p frame_register_set() shall return @p{FALSE} and leave @p frame as it is.
 *   @traced_from{HLRQ_GDB_ARM64_FRAME_REGISTER_SET_02}
 * - @llrid{LLRQ_GDB_ARM64_FRAME_REGISTER_SET_06}: If @p regno is not less than
 *   31 and is neither @p{REG_SP} nor @p{REG_PC}, @p frame_register_set() shall
 *   set the bits @p{SPSR_NZCV} of @p spsr of @p frame to those of @p value,
 *   leave its other bits as they are, and return @p{TRUE}.
 *   @traced_from{HLRQ_GDB_ARM64_FRAME_REGISTER_SET_01}
 *
 * @design
 * 1. Set @p written to @p{TRUE}. @llrref{LLRQ_GDB_ARM64_FRAME_REGISTER_SET_01},
 *    @llrref{LLRQ_GDB_ARM64_FRAME_REGISTER_SET_02},
 *    @llrref{LLRQ_GDB_ARM64_FRAME_REGISTER_SET_04},
 *    @llrref{LLRQ_GDB_ARM64_FRAME_REGISTER_SET_06}
 * 2. If @p regno is less than @p{31U}:
 *    @llrref{LLRQ_GDB_ARM64_FRAME_REGISTER_SET_01}
 *    1. Set @p{frame->x[regno]} to @p value.
 * 3. Otherwise, if @p regno is equal to @p{REG_SP}:
 *    @llrref{LLRQ_GDB_ARM64_FRAME_REGISTER_SET_02},
 *    @llrref{LLRQ_GDB_ARM64_FRAME_REGISTER_SET_03}
 *    1. If @p{ja_gdb_context_is_user(frame)} is true:
 *       @llrref{LLRQ_GDB_ARM64_FRAME_REGISTER_SET_02}
 *       1. Set @p{frame->sp_el0} to @p value.
 *    2. Otherwise: @llrref{LLRQ_GDB_ARM64_FRAME_REGISTER_SET_03}
 *       1. Set @p written to @p{FALSE}.
 * 4. Otherwise, if @p regno is equal to @p{REG_PC}:
 *    @llrref{LLRQ_GDB_ARM64_FRAME_REGISTER_SET_04},
 *    @llrref{LLRQ_GDB_ARM64_FRAME_REGISTER_SET_05}
 *    1. If @p{(value % JA_GDB_BREAKPOINT_SIZE)} is equal to @p{0U}:
 *       @llrref{LLRQ_GDB_ARM64_FRAME_REGISTER_SET_04}
 *       1. Set @p{frame->elr} to @p value.
 *    2. Otherwise: @llrref{LLRQ_GDB_ARM64_FRAME_REGISTER_SET_05}
 *       1. Set @p written to @p{FALSE}.
 * 5. Otherwise: @llrref{LLRQ_GDB_ARM64_FRAME_REGISTER_SET_06}
 *    1. Set @p{frame->spsr} to
 *       @p{(frame->spsr & ~SPSR_NZCV) | (value & SPSR_NZCV)}.
 * 6. Return @p written. @llrref{LLRQ_GDB_ARM64_FRAME_REGISTER_SET_01},
 *    @llrref{LLRQ_GDB_ARM64_FRAME_REGISTER_SET_02},
 *    @llrref{LLRQ_GDB_ARM64_FRAME_REGISTER_SET_03},
 *    @llrref{LLRQ_GDB_ARM64_FRAME_REGISTER_SET_04},
 *    @llrref{LLRQ_GDB_ARM64_FRAME_REGISTER_SET_05},
 *    @llrref{LLRQ_GDB_ARM64_FRAME_REGISTER_SET_06}
 *
 * @calls
 * - ja_gdb_context_is_user()
 */
static pok_bool_t frame_register_set(interrupt_frame* frame, uint32_t regno,
    uint64_t value)
{
    pok_bool_t written = TRUE;

    if (regno < 31U)
    {
        frame->x[regno] = value;
    }
    else if (regno == REG_SP)
    {
        // The stack pointer of kernel code isn't in the frame.
        if (ja_gdb_context_is_user(frame)) {
            frame->sp_el0 = value;
        } else {
            written = FALSE;
        }
    }
    else if (regno == REG_PC)
    {
        // An unaligned PC would fault at once.
        if ((value % JA_GDB_BREAKPOINT_SIZE) == 0U) {
            frame->elr = value;
        } else {
            written = FALSE;
        }
    }
    else
    {
        frame->spsr = (frame->spsr & ~SPSR_NZCV) | (value & SPSR_NZCV);
    }

    return written;
}

/**
 * @funcname fp_register_get
 *
 * @description
 * Reads an FP/SIMD register (v0 and above) from an FP store.
 *
 * @params
 * @table
 * @row{fp, const jet_fp_store_t *, [in] The FP store.}
 * @row{regno, uint32_t, [in] GDB's number of the register.}
 * @row{value, uint8_t *, [out] Where the value is stored.}
 * @endtable
 *
 * @globals
 * None.
 *
 * @locals
 * None.
 *
 * @hlr
 * - @hlrid{HLRQ_GDB_ARM64_FP_REGISTER_GET_01}: @p fp_register_get() shall give
 *   a floating point register, from v0 on, from a store of the floating point
 *   state.
 *   @traced_from{SRQ_JET_DBG_004}
 *   @traces_to{LLRQ_GDB_ARM64_FP_REGISTER_GET_01,
 *     LLRQ_GDB_ARM64_FP_REGISTER_GET_02, LLRQ_GDB_ARM64_FP_REGISTER_GET_03}
 *
 * @llr
 * - @llrid{LLRQ_GDB_ARM64_FP_REGISTER_GET_01}: If @p regno is not greater than
 *   @p{REG_V31}, @p fp_register_get() shall store with @p put_le()
 *   @p{q[regno - REG_V0][0]} of @p fp as 8 bytes at @p value and
 *   @p{q[regno - REG_V0][1]} of @p fp as 8 bytes at @p{value + 8}.
 *   @traced_from{HLRQ_GDB_ARM64_FP_REGISTER_GET_01}
 * - @llrid{LLRQ_GDB_ARM64_FP_REGISTER_GET_02}: If @p regno is @p{REG_FPSR},
 *   @p fp_register_get() shall store with @p put_le() @p fpsr of @p fp as 4
 *   bytes at @p value.
 *   @traced_from{HLRQ_GDB_ARM64_FP_REGISTER_GET_01}
 * - @llrid{LLRQ_GDB_ARM64_FP_REGISTER_GET_03}: If @p regno is greater than
 *   @p{REG_V31} and is not @p{REG_FPSR}, @p fp_register_get() shall store with
 *   @p put_le() @p fpcr of @p fp as 4 bytes at @p value.
 *   @traced_from{HLRQ_GDB_ARM64_FP_REGISTER_GET_01}
 *
 * @design
 * 1. If @p regno is less than or equal to @p{REG_V31}:
 *    @llrref{LLRQ_GDB_ARM64_FP_REGISTER_GET_01}
 *    1. Call @p put_le() with the arguments @p{fp->q[regno - REG_V0][0]},
 *       @p{8U} and @p value.
 *    2. Call @p put_le() with the arguments @p{fp->q[regno - REG_V0][1]},
 *       @p{8U} and the address of @p{value[8]}.
 * 2. Otherwise, if @p regno is equal to @p{REG_FPSR}:
 *    @llrref{LLRQ_GDB_ARM64_FP_REGISTER_GET_02}
 *    1. Call @p put_le() with the arguments @p{fp->fpsr}, @p{4U} and @p value.
 * 3. Otherwise: @llrref{LLRQ_GDB_ARM64_FP_REGISTER_GET_03}
 *    1. Call @p put_le() with the arguments @p{fp->fpcr}, @p{4U} and @p value.
 *
 * @calls
 * - put_le()
 */
static void fp_register_get(const jet_fp_store_t* fp, uint32_t regno,
    uint8_t* value)
{
    if (regno <= REG_V31)
    {
        put_le(fp->q[regno - REG_V0][0], 8U, value);
        put_le(fp->q[regno - REG_V0][1], 8U, &value[8]);
    }
    else if (regno == REG_FPSR)
    {
        put_le(fp->fpsr, 4U, value);
    }
    else
    {
        put_le(fp->fpcr, 4U, value);
    }
}

/**
 * @funcname fp_register_set
 *
 * @description
 * Writes an FP/SIMD register (v0 and above) into an FP store; undefined bits of
 * fpsr and fpcr aren't written.
 *
 * @params
 * @table
 * @row{fp, jet_fp_store_t *, [out] The FP store.}
 * @row{regno, uint32_t, [in] GDB's number of the register.}
 * @row{value, const uint8_t *, [in] The value.}
 * @endtable
 *
 * @globals
 * None.
 *
 * @locals
 * None.
 *
 * @hlr
 * - @hlrid{HLRQ_GDB_ARM64_FP_REGISTER_SET_01}: @p fp_register_set() shall write
 *   a floating point register, from v0 on, into a store of the floating point
 *   state, without the undefined bits of FPSR and FPCR.
 *   @traced_from{SRQ_JET_DBG_004}
 *   @traces_to{LLRQ_GDB_ARM64_FP_REGISTER_SET_01,
 *     LLRQ_GDB_ARM64_FP_REGISTER_SET_02, LLRQ_GDB_ARM64_FP_REGISTER_SET_03}
 *
 * @llr
 * - @llrid{LLRQ_GDB_ARM64_FP_REGISTER_SET_01}: If @p regno is not greater than
 *   @p{REG_V31}, @p fp_register_set() shall set @p{q[regno - REG_V0][0]} of
 *   @p fp to the value of the 8 bytes at @p value and @p{q[regno - REG_V0][1]}
 *   of @p fp to the value of the 8 bytes at @p{value + 8} (@p get_le()).
 *   @traced_from{HLRQ_GDB_ARM64_FP_REGISTER_SET_01}
 * - @llrid{LLRQ_GDB_ARM64_FP_REGISTER_SET_02}: If @p regno is @p{REG_FPSR},
 *   @p fp_register_set() shall set @p fpsr of @p fp to the value of the 4 bytes
 *   at @p value (@p get_le()), ANDed with @p{FPSR_MASK}.
 *   @traced_from{HLRQ_GDB_ARM64_FP_REGISTER_SET_01}
 * - @llrid{LLRQ_GDB_ARM64_FP_REGISTER_SET_03}: If @p regno is greater than
 *   @p{REG_V31} and is not @p{REG_FPSR}, @p fp_register_set() shall set @p fpcr
 *   of @p fp to the value of the 4 bytes at @p value (@p get_le()), ANDed with
 *   @p{FPCR_MASK}.
 *   @traced_from{HLRQ_GDB_ARM64_FP_REGISTER_SET_01}
 *
 * @design
 * 1. If @p regno is less than or equal to @p{REG_V31}:
 *    @llrref{LLRQ_GDB_ARM64_FP_REGISTER_SET_01}
 *    1. Call @p get_le() with the arguments @p value, @p{0U} and @p{8U}, and
 *       store the result in @p{fp->q[regno - REG_V0][0]}.
 *    2. Call @p get_le() with the arguments @p value, @p{8U} and @p{8U}, and
 *       store the result in @p{fp->q[regno - REG_V0][1]}.
 * 2. Otherwise, if @p regno is equal to @p{REG_FPSR}:
 *    @llrref{LLRQ_GDB_ARM64_FP_REGISTER_SET_02}
 *    1. Set @p{fp->fpsr} to @p{get_le(value, 0U, 4U) & FPSR_MASK}.
 * 3. Otherwise: @llrref{LLRQ_GDB_ARM64_FP_REGISTER_SET_03}
 *    1. Set @p{fp->fpcr} to @p{get_le(value, 0U, 4U) & FPCR_MASK}.
 *
 * @calls
 * - get_le()
 */
static void fp_register_set(jet_fp_store_t* fp, uint32_t regno,
    const uint8_t* value)
{
    if (regno <= REG_V31)
    {
        fp->q[regno - REG_V0][0] = get_le(value, 0U, 8U);
        fp->q[regno - REG_V0][1] = get_le(value, 8U, 8U);
    }
    else if (regno == REG_FPSR)
    {
        fp->fpsr = get_le(value, 0U, 4U) & FPSR_MASK;
    }
    else
    {
        fp->fpcr = get_le(value, 0U, 4U) & FPCR_MASK;
    }
}

/**
 * @funcname ja_gdb_register_get
 *
 * @description
 * Reads a GDB register of a thread: from its exception frame (up to cpsr) or
 * its FP store.
 *
 * @params
 * @table
 * @row{ctx, const interrupt_frame *, [in] The thread's registers, or NULL.}
 * @row{fp, const jet_fp_store_t *, [in] The thread's FP store, or NULL.}
 * @row{regno, uint32_t, [in] GDB's number of the register.}
 * @row{value, uint8_t *, [out] Where the value is stored.}
 * @endtable
 *
 * @return TRUE if the register is available.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{available, pok_bool_t, Whether it is available}
 * @row{size, size_t, Its size}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_GDB_ARM64_JA_GDB_REGISTER_GET_01}: If @p regno is a register up
 *   to CPSR and the thread has an exception frame, or @p regno is a register of
 *   the floating point unit and the thread has a floating point store,
 *   @p ja_gdb_register_get() shall store the value of the register at @p value
 *   and return @p{TRUE}.
 *   @traced_from{SRQ_JET_DBG_004}
 *   @traces_to{LLRQ_GDB_ARM64_JA_GDB_REGISTER_GET_01,
 *     LLRQ_GDB_ARM64_JA_GDB_REGISTER_GET_03}
 * - @hlrid{HLRQ_GDB_ARM64_JA_GDB_REGISTER_GET_02}: If @p regno is a register up
 *   to CPSR and the thread has no exception frame, or @p regno is above CPSR
 *   and the thread has no floating point store or there is no such register,
 *   @p ja_gdb_register_get() shall return @p{FALSE} without storing a value.
 *   @traced_from{SRQ_JET_DBG_004}
 *   @traces_to{LLRQ_GDB_ARM64_JA_GDB_REGISTER_GET_02,
 *     LLRQ_GDB_ARM64_JA_GDB_REGISTER_GET_04}
 *
 * @llr
 * - @llrid{LLRQ_GDB_ARM64_JA_GDB_REGISTER_GET_01}: If @p regno is not greater
 *   than @p{REG_CPSR} and @p ctx is not NULL, @p ja_gdb_register_get() shall
 *   store at @p value with @p put_le() the result of @p frame_register_get()
 *   for @p ctx and @p regno, in the number of bytes that
 *   @p ja_gdb_register_size() gives for @p regno, and return @p{TRUE}.
 *   @traced_from{HLRQ_GDB_ARM64_JA_GDB_REGISTER_GET_01}
 * - @llrid{LLRQ_GDB_ARM64_JA_GDB_REGISTER_GET_02}: If @p regno is not greater
 *   than @p{REG_CPSR} and @p ctx is NULL, @p ja_gdb_register_get() shall return
 *   @p{FALSE} without writing at @p value.
 *   @traced_from{HLRQ_GDB_ARM64_JA_GDB_REGISTER_GET_02}
 * - @llrid{LLRQ_GDB_ARM64_JA_GDB_REGISTER_GET_03}: If @p regno is greater than
 *   @p{REG_CPSR}, @p fp is not NULL and the size that @p ja_gdb_register_size()
 *   gives for @p regno is not 0, @p ja_gdb_register_get() shall call
 *   @p fp_register_get() once with @p fp, @p regno and @p value, and return
 *   @p{TRUE}.
 *   @traced_from{HLRQ_GDB_ARM64_JA_GDB_REGISTER_GET_01}
 * - @llrid{LLRQ_GDB_ARM64_JA_GDB_REGISTER_GET_04}: If @p regno is greater than
 *   @p{REG_CPSR}, and @p fp is NULL or the size that @p ja_gdb_register_size()
 *   gives for @p regno is 0, @p ja_gdb_register_get() shall return @p{FALSE}
 *   without calling @p fp_register_get().
 *   @traced_from{HLRQ_GDB_ARM64_JA_GDB_REGISTER_GET_02}
 *
 * @design
 * 1. Set @p available to @p{FALSE}.
 *    @llrref{LLRQ_GDB_ARM64_JA_GDB_REGISTER_GET_02},
 *    @llrref{LLRQ_GDB_ARM64_JA_GDB_REGISTER_GET_04}
 * 2. Call @p ja_gdb_register_size() with the argument @p regno, and store the
 *    result in @p size. @llrref{LLRQ_GDB_ARM64_JA_GDB_REGISTER_GET_01},
 *    @llrref{LLRQ_GDB_ARM64_JA_GDB_REGISTER_GET_03},
 *    @llrref{LLRQ_GDB_ARM64_JA_GDB_REGISTER_GET_04}
 * 3. If @p regno is less than or equal to @p{REG_CPSR}:
 *    @llrref{LLRQ_GDB_ARM64_JA_GDB_REGISTER_GET_01},
 *    @llrref{LLRQ_GDB_ARM64_JA_GDB_REGISTER_GET_02}
 *    1. If @p ctx is not NULL:
 *       1. Call @p put_le() with the arguments
 *          @p{frame_register_get(ctx, regno)}, @p size and @p value.
 *          @llrref{LLRQ_GDB_ARM64_JA_GDB_REGISTER_GET_01}
 *       2. Set @p available to @p{TRUE}.
 *          @llrref{LLRQ_GDB_ARM64_JA_GDB_REGISTER_GET_01}
 * 4. Otherwise, if @p fp is not NULL and @p size is not equal to @p{0U}:
 *    @llrref{LLRQ_GDB_ARM64_JA_GDB_REGISTER_GET_03},
 *    @llrref{LLRQ_GDB_ARM64_JA_GDB_REGISTER_GET_04}
 *    1. Call @p fp_register_get() with the arguments @p fp, @p regno and
 *       @p value. @llrref{LLRQ_GDB_ARM64_JA_GDB_REGISTER_GET_03}
 *    2. Set @p available to @p{TRUE}.
 *       @llrref{LLRQ_GDB_ARM64_JA_GDB_REGISTER_GET_03}
 * 5. Return @p available. @llrref{LLRQ_GDB_ARM64_JA_GDB_REGISTER_GET_01},
 *    @llrref{LLRQ_GDB_ARM64_JA_GDB_REGISTER_GET_02},
 *    @llrref{LLRQ_GDB_ARM64_JA_GDB_REGISTER_GET_03},
 *    @llrref{LLRQ_GDB_ARM64_JA_GDB_REGISTER_GET_04}
 *
 * @calls
 * - ja_gdb_register_size()
 * - put_le()
 * - frame_register_get()
 * - fp_register_get()
 */
pok_bool_t ja_gdb_register_get(const interrupt_frame* ctx,
    const jet_fp_store_t* fp, uint32_t regno, uint8_t* value)
{
    pok_bool_t available = FALSE;
    size_t size = ja_gdb_register_size(regno);

    if (regno <= REG_CPSR)
    {
        if (ctx != NULL)
        {
            put_le(frame_register_get(ctx, regno), size, value);
            available = TRUE;
        }
    }
    else if ((fp != NULL) && (size != 0U))
    {
        fp_register_get(fp, regno, value);
        available = TRUE;
    }
    else
    {
        // No FP/SIMD registers, or no such register.
    }

    return available;
}

/**
 * @funcname ja_gdb_register_set
 *
 * @description
 * Writes a GDB register of a thread: into its exception frame (up to cpsr) or
 * its FP store.
 *
 * @params
 * @table
 * @row{ctx, interrupt_frame *, [in,out] The thread's registers, or NULL.}
 * @row{fp, jet_fp_store_t *, [out] The thread's FP store, or NULL.}
 * @row{regno, uint32_t, [in] GDB's number of the register.}
 * @row{value, const uint8_t *, [in] The value.}
 * @endtable
 *
 * @return TRUE if the register was written.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{size, size_t, Its size}
 * @row{written, pok_bool_t, Whether it was written}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_GDB_ARM64_JA_GDB_REGISTER_SET_01}: If @p regno is a register up
 *   to CPSR that can be set in the exception frame of the thread, or a register
 *   of the floating point unit and the thread has a floating point store,
 *   @p ja_gdb_register_set() shall write the value at @p value into the
 *   register and return @p{TRUE}.
 *   @traced_from{SRQ_JET_DBG_004}
 *   @traces_to{LLRQ_GDB_ARM64_JA_GDB_REGISTER_SET_01,
 *     LLRQ_GDB_ARM64_JA_GDB_REGISTER_SET_03}
 * - @hlrid{HLRQ_GDB_ARM64_JA_GDB_REGISTER_SET_02}: If @p regno is a register up
 *   to CPSR and the thread has no exception frame or the register cannot be set
 *   there, or @p regno is above CPSR and the thread has no floating point store
 *   or there is no such register, @p ja_gdb_register_set() shall return
 *   @p{FALSE}.
 *   @traced_from{SRQ_JET_DBG_004}
 *   @traces_to{LLRQ_GDB_ARM64_JA_GDB_REGISTER_SET_01,
 *     LLRQ_GDB_ARM64_JA_GDB_REGISTER_SET_02,
 *     LLRQ_GDB_ARM64_JA_GDB_REGISTER_SET_04}
 *
 * @llr
 * - @llrid{LLRQ_GDB_ARM64_JA_GDB_REGISTER_SET_01}: If @p regno is not greater
 *   than @p{REG_CPSR} and @p ctx is not NULL, @p ja_gdb_register_set() shall
 *   return the result of @p frame_register_set() for @p ctx, @p regno and the
 *   value of the bytes at @p value (@p get_le(), in the number of bytes that
 *   @p ja_gdb_register_size() gives for @p regno).
 *   @traced_from{HLRQ_GDB_ARM64_JA_GDB_REGISTER_SET_01,
 *     HLRQ_GDB_ARM64_JA_GDB_REGISTER_SET_02}
 * - @llrid{LLRQ_GDB_ARM64_JA_GDB_REGISTER_SET_02}: If @p regno is not greater
 *   than @p{REG_CPSR} and @p ctx is NULL, @p ja_gdb_register_set() shall return
 *   @p{FALSE} without calling @p frame_register_set().
 *   @traced_from{HLRQ_GDB_ARM64_JA_GDB_REGISTER_SET_02}
 * - @llrid{LLRQ_GDB_ARM64_JA_GDB_REGISTER_SET_03}: If @p regno is greater than
 *   @p{REG_CPSR}, @p fp is not NULL and the size that @p ja_gdb_register_size()
 *   gives for @p regno is not 0, @p ja_gdb_register_set() shall call
 *   @p fp_register_set() once with @p fp, @p regno and @p value, and return
 *   @p{TRUE}.
 *   @traced_from{HLRQ_GDB_ARM64_JA_GDB_REGISTER_SET_01}
 * - @llrid{LLRQ_GDB_ARM64_JA_GDB_REGISTER_SET_04}: If @p regno is greater than
 *   @p{REG_CPSR}, and @p fp is NULL or the size that @p ja_gdb_register_size()
 *   gives for @p regno is 0, @p ja_gdb_register_set() shall return @p{FALSE}
 *   without calling @p fp_register_set().
 *   @traced_from{HLRQ_GDB_ARM64_JA_GDB_REGISTER_SET_02}
 *
 * @design
 * 1. Set @p written to @p{FALSE}.
 *    @llrref{LLRQ_GDB_ARM64_JA_GDB_REGISTER_SET_02},
 *    @llrref{LLRQ_GDB_ARM64_JA_GDB_REGISTER_SET_04}
 * 2. Call @p ja_gdb_register_size() with the argument @p regno, and store the
 *    result in @p size. @llrref{LLRQ_GDB_ARM64_JA_GDB_REGISTER_SET_01},
 *    @llrref{LLRQ_GDB_ARM64_JA_GDB_REGISTER_SET_03},
 *    @llrref{LLRQ_GDB_ARM64_JA_GDB_REGISTER_SET_04}
 * 3. If @p regno is less than or equal to @p{REG_CPSR}:
 *    @llrref{LLRQ_GDB_ARM64_JA_GDB_REGISTER_SET_01},
 *    @llrref{LLRQ_GDB_ARM64_JA_GDB_REGISTER_SET_02}
 *    1. If @p ctx is not NULL:
 *       1. Call @p frame_register_set() with the arguments @p ctx, @p regno and
 *          @p{get_le(value, 0U, size)}, and store the result in @p written.
 *          @llrref{LLRQ_GDB_ARM64_JA_GDB_REGISTER_SET_01}
 * 4. Otherwise, if @p fp is not NULL and @p size is not equal to @p{0U}:
 *    @llrref{LLRQ_GDB_ARM64_JA_GDB_REGISTER_SET_03},
 *    @llrref{LLRQ_GDB_ARM64_JA_GDB_REGISTER_SET_04}
 *    1. Call @p fp_register_set() with the arguments @p fp, @p regno and
 *       @p value. @llrref{LLRQ_GDB_ARM64_JA_GDB_REGISTER_SET_03}
 *    2. Set @p written to @p{TRUE}.
 *       @llrref{LLRQ_GDB_ARM64_JA_GDB_REGISTER_SET_03}
 * 5. Return @p written. @llrref{LLRQ_GDB_ARM64_JA_GDB_REGISTER_SET_01},
 *    @llrref{LLRQ_GDB_ARM64_JA_GDB_REGISTER_SET_02},
 *    @llrref{LLRQ_GDB_ARM64_JA_GDB_REGISTER_SET_03},
 *    @llrref{LLRQ_GDB_ARM64_JA_GDB_REGISTER_SET_04}
 *
 * @calls
 * - ja_gdb_register_size()
 * - frame_register_set()
 * - get_le()
 * - fp_register_set()
 */
pok_bool_t ja_gdb_register_set(interrupt_frame* ctx,
    jet_fp_store_t* fp, uint32_t regno, const uint8_t* value)
{
    pok_bool_t written = FALSE;
    size_t size = ja_gdb_register_size(regno);

    if (regno <= REG_CPSR)
    {
        if (ctx != NULL) {
            written = frame_register_set(ctx, regno, get_le(value, 0U, size));
        }
    }
    else if ((fp != NULL) && (size != 0U))
    {
        fp_register_set(fp, regno, value);
        written = TRUE;
    }
    else
    {
        // No FP/SIMD registers, or no such register.
    }

    return written;
}

/**
 * @funcname ja_gdb_pc_get
 *
 * @description
 * Returns the PC (ELR_EL1) of a context.
 *
 * @params
 * @table
 * @row{ctx, const interrupt_frame *, [in] The context.}
 * @endtable
 *
 * @return The PC.
 *
 * @globals
 * None.
 *
 * @locals
 * None.
 *
 * @hlr
 * - @hlrid{HLRQ_GDB_ARM64_JA_GDB_PC_GET_01}: @p ja_gdb_pc_get() shall give the
 *   program counter of a context.
 *   @traced_from{SRQ_JET_DBG_006}
 *   @traces_to{LLRQ_GDB_ARM64_JA_GDB_PC_GET_01}
 *
 * @llr
 * - @llrid{LLRQ_GDB_ARM64_JA_GDB_PC_GET_01}: @p ja_gdb_pc_get() shall return
 *   @p elr of @p ctx.
 *   @traced_from{HLRQ_GDB_ARM64_JA_GDB_PC_GET_01}
 *
 * @design
 * 1. Return @p{ctx->elr}. @llrref{LLRQ_GDB_ARM64_JA_GDB_PC_GET_01}
 *
 * @calls
 * None.
 */
uintptr_t ja_gdb_pc_get(const interrupt_frame* ctx)
{
    return ctx->elr;
}

/**
 * @funcname ja_gdb_pc_set
 *
 * @description
 * Sets the PC (ELR_EL1) of a context.
 *
 * @params
 * @table
 * @row{ctx, interrupt_frame *, [out] The context.}
 * @row{pc, uintptr_t, [in] The PC.}
 * @endtable
 *
 * @globals
 * None.
 *
 * @locals
 * None.
 *
 * @hlr
 * - @hlrid{HLRQ_GDB_ARM64_JA_GDB_PC_SET_01}: @p ja_gdb_pc_set() shall set the
 *   program counter of a context.
 *   @traced_from{SRQ_JET_DBG_006}
 *   @traces_to{LLRQ_GDB_ARM64_JA_GDB_PC_SET_01}
 *
 * @llr
 * - @llrid{LLRQ_GDB_ARM64_JA_GDB_PC_SET_01}: @p ja_gdb_pc_set() shall set
 *   @p elr of @p ctx to @p pc.
 *   @traced_from{HLRQ_GDB_ARM64_JA_GDB_PC_SET_01}
 *
 * @design
 * 1. Set @p{ctx->elr} to @p pc. @llrref{LLRQ_GDB_ARM64_JA_GDB_PC_SET_01}
 *
 * @calls
 * None.
 */
void ja_gdb_pc_set(interrupt_frame* ctx, uintptr_t pc)
{
    ctx->elr = pc;
}

/**
 * @funcname ja_gdb_sync_icache
 *
 * @description
 * Makes code written by GDB visible to instruction fetch: cleans the data cache
 * lines of the code, then invalidates the instruction cache.
 *
 * @params
 * @table
 * @row{addr, void *, [in] The code.}
 * @row{size, size_t, [in] Its size.}
 * @endtable
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{ctr, uint64_t, CTR_EL0}
 * @row{end, uintptr_t, The end of the code}
 * @row{line, uintptr_t, The data cache line size}
 * @row{p, uintptr_t, The address of a line}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_GDB_ARM64_JA_GDB_SYNC_ICACHE_01}: @p ja_gdb_sync_icache() shall
 *   make code that the debugger wrote visible to the instruction fetch.
 *   @traced_from{SRQ_JET_DBG_004}
 *   @traces_to{LLRQ_GDB_ARM64_JA_GDB_SYNC_ICACHE_01}
 *
 * @llr
 * - @llrid{LLRQ_GDB_ARM64_JA_GDB_SYNC_ICACHE_01}: @p ja_gdb_sync_icache() shall
 *   call @p cpu_dcache_clean() with the address of each cache line from the
 *   line of @p addr up to, but not including, @p addr plus @p size, where the
 *   size of a line is 4 shifted left by the bits 19 to 16 of CTR_EL0, and then
 *   call @p cpu_icache_invalidate() once.
 *   @traced_from{HLRQ_GDB_ARM64_JA_GDB_SYNC_ICACHE_01}
 *
 * @design
 * 1. Set @p ctr to @p{read_sysreg(ctr_el0)}.
 *    @llrref{LLRQ_GDB_ARM64_JA_GDB_SYNC_ICACHE_01}
 * 2. Set @p line to @p{(uintptr_t)4U << ((ctr >> 16) & 0xFU)}.
 *    @llrref{LLRQ_GDB_ARM64_JA_GDB_SYNC_ICACHE_01}
 * 3. Set @p end to @p{(uintptr_t)addr + size}.
 *    @llrref{LLRQ_GDB_ARM64_JA_GDB_SYNC_ICACHE_01}
 * 4. Set @p p to @p{(uintptr_t)addr & ~(line - 1U)}; then while @p p is less
 *    than @p end, repeat (after each pass: add @p line to @p p):
 *    @llrref{LLRQ_GDB_ARM64_JA_GDB_SYNC_ICACHE_01}
 *    1. Call @p cpu_dcache_clean() with the argument @p p.
 * 5. Call @p cpu_icache_invalidate().
 *    @llrref{LLRQ_GDB_ARM64_JA_GDB_SYNC_ICACHE_01}
 *
 * @calls
 * - cpu_dcache_clean()
 * - cpu_icache_invalidate()
 */
/*
 * MISRA C:2025 Rule 11.4 and Rule 11.6 deviation: the cache lines of the
 * code at the address are found by integer arithmetic on the address.
 */
void ja_gdb_sync_icache(void* addr, size_t size)
{
    // CTR_EL0.DminLine: log2 of the data cache line size in words.
    uint64_t ctr = read_sysreg(ctr_el0);
    uintptr_t line = (uintptr_t)4U << ((ctr >> 16) & 0xFU);
    uintptr_t end = (uintptr_t)addr + size;

    for (uintptr_t p = (uintptr_t)addr & ~(line - 1U); p < end; p += line)
    {
        cpu_dcache_clean(p);
    }
    cpu_icache_invalidate();
}

static gdb_step_state_e step_state = STEP_NONE;
static const interrupt_frame* step_frame = NULL;
/* Bits of SPSR_EL1 changed for the stepped instruction, and their values. */
static uint64_t step_changed = 0U;
static uint64_t step_saved = 0U;

/**
 * @funcname ja_gdb_single_step
 *
 * @description
 * Asks for or cancels a single step of a context (see the description at the
 * beginning of the file): the step starts when the exception handler returns to
 * it.
 *
 * @params
 * @table
 * @row{ctx, interrupt_frame *, [in,out] The context.}
 * @row{enable, pok_bool_t, [in] TRUE to step, FALSE to cancel.}
 * @endtable
 *
 * @globals
 * @table
 * @row{step_frame, const interrupt_frame *, The context that steps}
 * @row{step_state, gdb_step_state_e, The state of the single step}
 * @endtable
 *
 * @locals
 * None.
 *
 * @hlr
 * - @hlrid{HLRQ_GDB_ARM64_JA_GDB_SINGLE_STEP_01}: @p ja_gdb_single_step() shall
 *   ask for, or cancel, a single step of a context, which starts when the
 *   exception handler returns to it.
 *   @traced_from{SRQ_JET_DBG_006}
 *   @traces_to{LLRQ_GDB_ARM64_JA_GDB_SINGLE_STEP_01,
 *     LLRQ_GDB_ARM64_JA_GDB_SINGLE_STEP_02,
 *     LLRQ_GDB_ARM64_JA_GDB_SINGLE_STEP_03}
 *
 * @llr
 * - @llrid{LLRQ_GDB_ARM64_JA_GDB_SINGLE_STEP_01}: If @p enable is true,
 *   @p ja_gdb_single_step() shall set @p{SPSR_SS} in @p spsr of @p ctx, and set
 *   @p step_state to @p{STEP_REQUESTED} and @p step_frame to @p ctx.
 *   @traced_from{HLRQ_GDB_ARM64_JA_GDB_SINGLE_STEP_01}
 * - @llrid{LLRQ_GDB_ARM64_JA_GDB_SINGLE_STEP_02}: If @p enable is false,
 *   @p ja_gdb_single_step() shall clear @p{SPSR_SS} in @p spsr of @p ctx.
 *   @traced_from{HLRQ_GDB_ARM64_JA_GDB_SINGLE_STEP_01}
 * - @llrid{LLRQ_GDB_ARM64_JA_GDB_SINGLE_STEP_03}: If @p enable is false,
 *   @p ja_gdb_single_step() shall set @p step_state to @p{STEP_NONE} if and
 *   only if @p step_frame is @p ctx.
 *   @traced_from{HLRQ_GDB_ARM64_JA_GDB_SINGLE_STEP_01}
 *
 * @design
 * 1. If @p enable is true: @llrref{LLRQ_GDB_ARM64_JA_GDB_SINGLE_STEP_01}
 *    1. Set the bits @p{SPSR_SS} in @p{ctx->spsr}.
 *    2. Set @p step_state to @p{STEP_REQUESTED}.
 *    3. Set @p step_frame to @p ctx.
 * 2. Otherwise: @llrref{LLRQ_GDB_ARM64_JA_GDB_SINGLE_STEP_02},
 *    @llrref{LLRQ_GDB_ARM64_JA_GDB_SINGLE_STEP_03}
 *    1. Keep only the bits @p{~SPSR_SS} of @p{ctx->spsr}.
 *       @llrref{LLRQ_GDB_ARM64_JA_GDB_SINGLE_STEP_02}
 *    2. If @p step_frame is equal to @p{ctx}:
 *       @llrref{LLRQ_GDB_ARM64_JA_GDB_SINGLE_STEP_03}
 *       1. Set @p step_state to @p{STEP_NONE}.
 *
 * @calls
 * None.
 */
void ja_gdb_single_step(interrupt_frame* ctx,
    pok_bool_t enable)
{
    if (enable)
    {
        ctx->spsr |= SPSR_SS;
        step_state = STEP_REQUESTED;
        step_frame = ctx;
    }
    else
    {
        ctx->spsr &= ~SPSR_SS;
        if (step_frame == ctx) {
            step_state = STEP_NONE;
        }
    }
}

/**
 * @funcname insn_changes_mask
 *
 * @description
 * Tells whether the instruction at the PC of a kernel context changes the
 * interrupt mask or waits for an interrupt (wfi, wfe, msr daif*, eret). If it
 * can't be read, assume it does.
 *
 * @params
 * @table
 * @row{ctx, const interrupt_frame *, [in] The context.}
 * @endtable
 *
 * @return TRUE if it does.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{changes, pok_bool_t, Whether it does}
 * @row{code, const uint8_t *, The code, at its kernel address}
 * @row{insn, uint32_t, The instruction}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_GDB_INSN_CHANGES_MASK_01}: If the instruction at the program
 *   counter of a kernel context cannot be read, or changes the interrupt mask,
 *   returns from an exception or waits for an interrupt or an event,
 *   @p insn_changes_mask() shall return @p{TRUE}.
 *   @traced_from{SRQ_JET_DBG_006}
 *   @traces_to{LLRQ_GDB_INSN_CHANGES_MASK_01, LLRQ_GDB_INSN_CHANGES_MASK_02}
 * - @hlrid{HLRQ_GDB_INSN_CHANGES_MASK_02}: If the instruction at the program
 *   counter of a kernel context can be read and does none of these,
 *   @p insn_changes_mask() shall return @p{FALSE}.
 *   @traced_from{SRQ_JET_DBG_006}
 *   @traces_to{LLRQ_GDB_INSN_CHANGES_MASK_03}
 *
 * @llr
 * - @llrid{LLRQ_GDB_INSN_CHANGES_MASK_01}: If @p ja_addr_to_gdb_ro() returns
 *   NULL for @p elr of @p ctx, 4 and the space 0, @p insn_changes_mask() shall
 *   return @p{TRUE}.
 *   @traced_from{HLRQ_GDB_INSN_CHANGES_MASK_01}
 * - @llrid{LLRQ_GDB_INSN_CHANGES_MASK_02}: If @p ja_addr_to_gdb_ro() returns an
 *   address and the instruction there (the value of its 4 bytes, @p get_le())
 *   is @p{INSN_WFI}, @p{INSN_WFE} or @p{INSN_ERET}, or its bits
 *   @p{INSN_MSR_DAIFIMM_MASK} are @p{INSN_MSR_DAIFIMM}, or its bits
 *   @p{INSN_MSR_DAIF_MASK} are @p{INSN_MSR_DAIF}, @p insn_changes_mask() shall
 *   return @p{TRUE}.
 *   @traced_from{HLRQ_GDB_INSN_CHANGES_MASK_01}
 * - @llrid{LLRQ_GDB_INSN_CHANGES_MASK_03}: If @p ja_addr_to_gdb_ro() returns an
 *   address and the instruction there is none of @p{INSN_WFI}, @p{INSN_WFE} and
 *   @p{INSN_ERET}, its bits @p{INSN_MSR_DAIFIMM_MASK} are not
 *   @p{INSN_MSR_DAIFIMM} and its bits @p{INSN_MSR_DAIF_MASK} are not
 *   @p{INSN_MSR_DAIF}, @p insn_changes_mask() shall return @p{FALSE}.
 *   @traced_from{HLRQ_GDB_INSN_CHANGES_MASK_02}
 *
 * @design
 * 1. Call @p ja_addr_to_gdb_ro() with the arguments @p{ctx->elr}, @p{4U} and
 *    @p{0U}, and store the result in @p code.
 *    @llrref{LLRQ_GDB_INSN_CHANGES_MASK_01},
 *    @llrref{LLRQ_GDB_INSN_CHANGES_MASK_02},
 *    @llrref{LLRQ_GDB_INSN_CHANGES_MASK_03}
 * 2. Set @p changes to @p{TRUE}. @llrref{LLRQ_GDB_INSN_CHANGES_MASK_01}
 * 3. If @p code is not NULL: @llrref{LLRQ_GDB_INSN_CHANGES_MASK_02},
 *    @llrref{LLRQ_GDB_INSN_CHANGES_MASK_03}
 *    1. Set @p insn to @p{(uint32_t)get_le(code, 0U, 4U)}.
 *    2. Set @p changes to
 *       @p{(insn == INSN_WFI) || (insn == INSN_WFE) || (insn == INSN_ERET) ||}
 *       @p{((insn & INSN_MSR_DAIFIMM_MASK) == INSN_MSR_DAIFIMM) || ((insn &}
 *       @p{INSN_MSR_DAIF_MASK) == INSN_MSR_DAIF)}.
 * 4. Return @p changes. @llrref{LLRQ_GDB_INSN_CHANGES_MASK_01},
 *    @llrref{LLRQ_GDB_INSN_CHANGES_MASK_02},
 *    @llrref{LLRQ_GDB_INSN_CHANGES_MASK_03}
 *
 * @calls
 * - ja_addr_to_gdb_ro()
 * - get_le()
 */
/*
 * Whether the instruction at the PC of kernel context 'ctx' changes the
 * interrupt mask or waits for an interrupt (wfi, wfe, msr daif*, eret). If
 * it can't be read, assume it does.
 *
 * MISRA C:2025 Rule 11.5 deviation: ja_addr_to_gdb_ro() returns the
 * kernel address of the code as a pointer to void.
 */
static pok_bool_t insn_changes_mask(const interrupt_frame* ctx)
{
    const uint8_t* code = ja_addr_to_gdb_ro(ctx->elr, 4U, 0U);
    pok_bool_t changes = TRUE;

    if (code != NULL)
    {
        uint32_t insn = (uint32_t)get_le(code, 0U, 4U);

        changes = (insn == INSN_WFI) || (insn == INSN_WFE)
            || (insn == INSN_ERET)
            || ((insn & INSN_MSR_DAIFIMM_MASK) == INSN_MSR_DAIFIMM)
            || ((insn & INSN_MSR_DAIF_MASK) == INSN_MSR_DAIF);
    }

    return changes;
}

/**
 * @funcname step_window_open
 *
 * @description
 * Starts the step window for the return to a context: IRQs are masked for the
 * stepped instruction (unless it changes the mask itself), and in the kernel
 * debug exceptions are enabled.
 *
 * @params
 * @table
 * @row{frame, interrupt_frame *, [in,out] The context.}
 * @row{first, pok_bool_t, [in] Whether the instruction is to be executed (it
 *   isn't if it has been executed, and the step is pending).}
 * @endtable
 *
 * @globals
 * @table
 * @row{step_changed, uint64_t, The SPSR_EL1 bits changed for the stepped
 *   instruction}
 * @row{step_saved, uint64_t, Their values before}
 * @row{step_state, gdb_step_state_e, The state of the single step}
 * @endtable
 *
 * @locals
 * @table
 * @row{clear, uint64_t, The SPSR_EL1 bits to clear}
 * @row{set, uint64_t, The SPSR_EL1 bits to set}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_GDB_STEP_WINDOW_OPEN_01}: @p step_window_open() shall prepare
 *   the return to a context that steps: interrupts masked for the stepped
 *   instruction unless it changes the mask itself, and debug exceptions
 *   unmasked in the kernel.
 *   @traced_from{SRQ_JET_DBG_006}
 *   @traces_to{LLRQ_GDB_STEP_WINDOW_OPEN_01, LLRQ_GDB_STEP_WINDOW_OPEN_02,
 *     LLRQ_GDB_STEP_WINDOW_OPEN_03, LLRQ_GDB_STEP_WINDOW_OPEN_04,
 *     LLRQ_GDB_STEP_WINDOW_OPEN_05, LLRQ_GDB_STEP_WINDOW_OPEN_06,
 *     LLRQ_GDB_STEP_WINDOW_OPEN_07}
 *
 * @llr
 * - @llrid{LLRQ_GDB_STEP_WINDOW_OPEN_01}: If @p ja_gdb_context_is_user()
 *   returns true for @p frame, @p step_window_open() shall set @p{SPSR_I} in
 *   @p spsr of @p frame and leave @p{SPSR_D} as it is.
 *   @traced_from{HLRQ_GDB_STEP_WINDOW_OPEN_01}
 * - @llrid{LLRQ_GDB_STEP_WINDOW_OPEN_02}: If @p ja_gdb_context_is_user()
 *   returns false and @p insn_changes_mask() returns false for @p frame,
 *   @p step_window_open() shall set @p{SPSR_I} and clear @p{SPSR_D} in @p spsr
 *   of @p frame.
 *   @traced_from{HLRQ_GDB_STEP_WINDOW_OPEN_01}
 * - @llrid{LLRQ_GDB_STEP_WINDOW_OPEN_03}: If @p ja_gdb_context_is_user()
 *   returns false and @p insn_changes_mask() returns true for @p frame,
 *   @p step_window_open() shall clear @p{SPSR_D} in @p spsr of @p frame and
 *   leave @p{SPSR_I} as it is.
 *   @traced_from{HLRQ_GDB_STEP_WINDOW_OPEN_01}
 * - @llrid{LLRQ_GDB_STEP_WINDOW_OPEN_04}: @p step_window_open() shall set
 *   @p step_changed to the bits of @p spsr of @p frame whose value this
 *   changes, and @p step_saved to the values that these bits had before.
 *   @traced_from{HLRQ_GDB_STEP_WINDOW_OPEN_01}
 * - @llrid{LLRQ_GDB_STEP_WINDOW_OPEN_05}: If @p first is true,
 *   @p step_window_open() shall set @p{SPSR_SS} in @p spsr of @p frame.
 *   @traced_from{HLRQ_GDB_STEP_WINDOW_OPEN_01}
 * - @llrid{LLRQ_GDB_STEP_WINDOW_OPEN_06}: If @p first is false,
 *   @p step_window_open() shall clear @p{SPSR_SS} in @p spsr of @p frame.
 *   @traced_from{HLRQ_GDB_STEP_WINDOW_OPEN_01}
 * - @llrid{LLRQ_GDB_STEP_WINDOW_OPEN_07}: @p step_window_open() shall then call
 *   @p cpu_mdscr_set() once with @p{MDSCR_SS} and set @p step_state to
 *   @p{STEP_RUNNING}.
 *   @traced_from{HLRQ_GDB_STEP_WINDOW_OPEN_01}
 *
 * @design
 * 1. Set @p set to @p{0U}. @llrref{LLRQ_GDB_STEP_WINDOW_OPEN_01},
 *    @llrref{LLRQ_GDB_STEP_WINDOW_OPEN_02},
 *    @llrref{LLRQ_GDB_STEP_WINDOW_OPEN_03}
 * 2. Set @p clear to @p{0U}. @llrref{LLRQ_GDB_STEP_WINDOW_OPEN_01},
 *    @llrref{LLRQ_GDB_STEP_WINDOW_OPEN_02},
 *    @llrref{LLRQ_GDB_STEP_WINDOW_OPEN_03}
 * 3. If @p{ja_gdb_context_is_user(frame)} is true:
 *    @llrref{LLRQ_GDB_STEP_WINDOW_OPEN_01}
 *    1. Set @p set to @p{SPSR_I}.
 * 4. Otherwise: @llrref{LLRQ_GDB_STEP_WINDOW_OPEN_02},
 *    @llrref{LLRQ_GDB_STEP_WINDOW_OPEN_03}
 *    1. Set @p clear to @p{SPSR_D}.
 *    2. If @p{insn_changes_mask(frame)} is false:
 *       1. Set @p set to @p{SPSR_I}. @llrref{LLRQ_GDB_STEP_WINDOW_OPEN_02}
 * 5. Set @p step_changed to @p{(set & ~frame->spsr) | (clear & frame->spsr)}.
 *    @llrref{LLRQ_GDB_STEP_WINDOW_OPEN_04}
 * 6. Set @p step_saved to @p{frame->spsr & step_changed}.
 *    @llrref{LLRQ_GDB_STEP_WINDOW_OPEN_04}
 * 7. Set @p{frame->spsr} to @p{(frame->spsr | set) & ~clear}.
 *    @llrref{LLRQ_GDB_STEP_WINDOW_OPEN_01},
 *    @llrref{LLRQ_GDB_STEP_WINDOW_OPEN_02},
 *    @llrref{LLRQ_GDB_STEP_WINDOW_OPEN_03}
 * 8. If @p first is true: @llrref{LLRQ_GDB_STEP_WINDOW_OPEN_05}
 *    1. Set the bits @p{SPSR_SS} in @p{frame->spsr}.
 * 9. Otherwise: @llrref{LLRQ_GDB_STEP_WINDOW_OPEN_06}
 *    1. Keep only the bits @p{~SPSR_SS} of @p{frame->spsr}.
 * 10. Call @p cpu_mdscr_set() with the argument @p{MDSCR_SS}.
 *     @llrref{LLRQ_GDB_STEP_WINDOW_OPEN_07}
 * 11. Set @p step_state to @p{STEP_RUNNING}.
 *     @llrref{LLRQ_GDB_STEP_WINDOW_OPEN_07}
 *
 * @calls
 * - ja_gdb_context_is_user()
 * - insn_changes_mask()
 * - cpu_mdscr_set()
 */
static void step_window_open(interrupt_frame* frame, pok_bool_t first)
{
    uint64_t set = 0U;
    uint64_t clear = 0U;

    if (ja_gdb_context_is_user(frame))
    {
        set = SPSR_I;
    }
    else
    {
        clear = SPSR_D;
        if (!insn_changes_mask(frame)) {
            set = SPSR_I;
        }
    }

    step_changed = (set & ~frame->spsr) | (clear & frame->spsr);
    step_saved = frame->spsr & step_changed;
    frame->spsr = (frame->spsr | set) & ~clear;

    if (first) {
        frame->spsr |= SPSR_SS;
    } else {
        frame->spsr &= ~SPSR_SS;
    }

    cpu_mdscr_set(MDSCR_SS);
    step_state = STEP_RUNNING;
}

/**
 * @funcname ja_gdb_exception_enter
 *
 * @description
 * Called at the start of every exception handler: the first exception after the
 * return to the stepped context ends the step window (the SPSR bits changed for
 * the step are put back).
 *
 * @params
 * @table
 * @row{frame, interrupt_frame *, [in,out] The exception frame.}
 * @endtable
 *
 * @globals
 * @table
 * @row{step_changed, uint64_t, The SPSR_EL1 bits changed for the stepped
 *   instruction}
 * @row{step_frame, const interrupt_frame *, The context that steps}
 * @row{step_saved, uint64_t, Their values before}
 * @row{step_state, gdb_step_state_e, The state of the single step}
 * @endtable
 *
 * @locals
 * None.
 *
 * @hlr
 * - @hlrid{HLRQ_GDB_JA_GDB_EXCEPTION_ENTER_01}: @p ja_gdb_exception_enter()
 *   shall end the window of a step at the first exception after the return to
 *   the stepped context, restoring the bits changed for the step.
 *   @traced_from{SRQ_JET_DBG_006}
 *   @traces_to{LLRQ_GDB_JA_GDB_EXCEPTION_ENTER_01}
 *
 * @llr
 * - @llrid{LLRQ_GDB_JA_GDB_EXCEPTION_ENTER_01}: If and only if @p step_state is
 *   @p{STEP_RUNNING}, @p ja_gdb_exception_enter() shall call
 *   @p cpu_mdscr_clear() once with @p{MDSCR_SS}, set the bits @p step_changed
 *   of @p spsr of @p frame back to @p step_saved, and set @p step_state to
 *   @p{STEP_RETURNING} and @p step_frame to @p frame.
 *   @traced_from{HLRQ_GDB_JA_GDB_EXCEPTION_ENTER_01}
 *
 * @design
 * 1. If @p step_state is equal to @p{STEP_RUNNING}:
 *    @llrref{LLRQ_GDB_JA_GDB_EXCEPTION_ENTER_01}
 *    1. Call @p cpu_mdscr_clear() with the argument @p{MDSCR_SS}.
 *    2. Set @p{frame->spsr} to @p{(frame->spsr & ~step_changed) | step_saved}.
 *    3. Set @p step_state to @p{STEP_RETURNING}.
 *    4. Set @p step_frame to @p frame.
 *
 * @calls
 * - cpu_mdscr_clear()
 */
void ja_gdb_exception_enter(interrupt_frame* frame)
{
    if (step_state == STEP_RUNNING)
    {
        // The first exception after the return to the stepped context.
        cpu_mdscr_clear(MDSCR_SS);
        frame->spsr = (frame->spsr & ~step_changed) | step_saved;
        step_state = STEP_RETURNING;
        step_frame = frame;
    }
}

/**
 * @funcname ja_gdb_user_jump
 *
 * @description
 * Called when a thread (re)starts in user space: a step that it had begun won't
 * end.
 *
 * @params
 * @table
 * @row{stack_kernel, jet_stack_t, [in] The thread's kernel stack.}
 * @endtable
 *
 * @globals
 * @table
 * @row{step_frame, const interrupt_frame *, The context that steps}
 * @row{step_state, gdb_step_state_e, The state of the single step}
 * @endtable
 *
 * @locals
 * None.
 *
 * @hlr
 * - @hlrid{HLRQ_GDB_JA_GDB_USER_JUMP_01}: @p ja_gdb_user_jump() shall cancel a
 *   step that a thread had begun when the thread starts again in user mode.
 *   @traced_from{SRQ_JET_DBG_006}
 *   @traces_to{LLRQ_GDB_JA_GDB_USER_JUMP_01}
 *
 * @llr
 * - @llrid{LLRQ_GDB_JA_GDB_USER_JUMP_01}: If and only if @p step_state is
 *   @p{STEP_RETURNING} and @p step_frame is the frame at the top of the stack
 *   (@p stack_kernel minus the size of @p interrupt_frame),
 *   @p ja_gdb_user_jump() shall set @p step_state to @p{STEP_NONE}.
 *   @traced_from{HLRQ_GDB_JA_GDB_USER_JUMP_01}
 *
 * @design
 * 1. If @p step_state is equal to @p{STEP_RETURNING} and
 *    @p{(uintptr_t)step_frame} is equal to
 *    @p{(stack_kernel - sizeof(interrupt_frame))}:
 *    @llrref{LLRQ_GDB_JA_GDB_USER_JUMP_01}
 *    1. Set @p step_state to @p{STEP_NONE}.
 *
 * @calls
 * None.
 */
/*
 * MISRA C:2025 Rule 11.4 deviation: the frame of a thread's exceptions from
 * user space is at the top of its kernel stack, given as an address.
 */
void ja_gdb_user_jump(jet_stack_t stack_kernel)
{
    // The thread (re)starts: the step it had begun won't end.
    if ((step_state == STEP_RETURNING)
        && ((uintptr_t)step_frame
            == (stack_kernel - sizeof(interrupt_frame))))
    {
        step_state = STEP_NONE;
    }
}

/**
 * @funcname ja_gdb_exception_unmask
 *
 * @description
 * Unmasks debug exceptions in an exception handler that isn't GDB's.
 *
 * @globals
 * None.
 *
 * @locals
 * None.
 *
 * @hlr
 * - @hlrid{HLRQ_GDB_JA_GDB_EXCEPTION_UNMASK_01}: @p ja_gdb_exception_unmask()
 *   shall unmask the debug exceptions in an exception handler that is not the
 *   debugger's.
 *   @traced_from{SRQ_JET_DBG_014}
 *   @traces_to{LLRQ_GDB_JA_GDB_EXCEPTION_UNMASK_01}
 *
 * @llr
 * - @llrid{LLRQ_GDB_JA_GDB_EXCEPTION_UNMASK_01}: @p ja_gdb_exception_unmask()
 *   shall call @p cpu_debug_unmask() once.
 *   @traced_from{HLRQ_GDB_JA_GDB_EXCEPTION_UNMASK_01}
 *
 * @design
 * 1. Call @p cpu_debug_unmask(). @llrref{LLRQ_GDB_JA_GDB_EXCEPTION_UNMASK_01}
 *
 * @calls
 * - cpu_debug_unmask()
 */
void ja_gdb_exception_unmask(void)
{
    cpu_debug_unmask();
}

/**
 * @funcname ja_gdb_exception_leave
 *
 * @description
 * Called when an exception handler returns: masks debug exceptions, and opens
 * the step window if the return is to the context that steps (otherwise clears
 * a stale step bit).
 *
 * @params
 * @table
 * @row{frame, interrupt_frame *, [in,out] The exception frame.}
 * @endtable
 *
 * @globals
 * @table
 * @row{step_frame, const interrupt_frame *, The context that steps}
 * @row{step_state, gdb_step_state_e, The state of the single step}
 * @endtable
 *
 * @locals
 * None.
 *
 * @hlr
 * - @hlrid{HLRQ_GDB_JA_GDB_EXCEPTION_LEAVE_01}: @p ja_gdb_exception_leave()
 *   shall mask the debug exceptions when an exception handler returns, and open
 *   the window of a step if the return is to the stepped context.
 *   @traced_from{SRQ_JET_DBG_006}
 *   @traces_to{LLRQ_GDB_JA_GDB_EXCEPTION_LEAVE_01,
 *     LLRQ_GDB_JA_GDB_EXCEPTION_LEAVE_02, LLRQ_GDB_JA_GDB_EXCEPTION_LEAVE_03}
 *
 * @llr
 * - @llrid{LLRQ_GDB_JA_GDB_EXCEPTION_LEAVE_01}: @p ja_gdb_exception_leave()
 *   shall call @p cpu_debug_mask() once, before anything else.
 *   @traced_from{HLRQ_GDB_JA_GDB_EXCEPTION_LEAVE_01}
 * - @llrid{LLRQ_GDB_JA_GDB_EXCEPTION_LEAVE_02}: If @p step_state is
 *   @p{STEP_REQUESTED} or @p{STEP_RETURNING}, and @p frame is @p step_frame,
 *   @p ja_gdb_exception_leave() shall call @p step_window_open() once with
 *   @p frame and whether @p step_state is @p{STEP_REQUESTED}.
 *   @traced_from{HLRQ_GDB_JA_GDB_EXCEPTION_LEAVE_01}
 * - @llrid{LLRQ_GDB_JA_GDB_EXCEPTION_LEAVE_03}: If @p step_state is neither
 *   @p{STEP_REQUESTED} nor @p{STEP_RETURNING}, or @p frame is not
 *   @p step_frame, @p ja_gdb_exception_leave() shall clear @p{SPSR_SS} in
 *   @p spsr of @p frame, without calling @p step_window_open().
 *   @traced_from{HLRQ_GDB_JA_GDB_EXCEPTION_LEAVE_01}
 *
 * @design
 * 1. Call @p cpu_debug_mask(). @llrref{LLRQ_GDB_JA_GDB_EXCEPTION_LEAVE_01}
 * 2. If (@p step_state is equal to @p{STEP_REQUESTED} or @p step_state is equal
 *    to @p{STEP_RETURNING}) and @p frame is equal to @p{step_frame}:
 *    @llrref{LLRQ_GDB_JA_GDB_EXCEPTION_LEAVE_02}
 *    1. Call @p step_window_open() with the arguments @p frame and
 *       @p{step_state == STEP_REQUESTED}.
 * 3. Otherwise: @llrref{LLRQ_GDB_JA_GDB_EXCEPTION_LEAVE_03}
 *    1. Keep only the bits @p{~SPSR_SS} of @p{frame->spsr}.
 *
 * @calls
 * - cpu_debug_mask()
 * - step_window_open()
 */
void ja_gdb_exception_leave(interrupt_frame* frame)
{
    cpu_debug_mask();

    if (((step_state == STEP_REQUESTED) || (step_state == STEP_RETURNING))
        && (frame == step_frame))
    {
        step_window_open(frame, step_state == STEP_REQUESTED);
    }
    else
    {
        // A stale bit would make the context step when another one does.
        frame->spsr &= ~SPSR_SS;
    }
}

static hw_slot_t hw_breakpoints[JA_GDB_HW_BREAKPOINTS];
static hw_slot_t hw_watchpoints[JA_GDB_HW_WATCHPOINTS];
/* Numbers of the breakpoint and watchpoint registers of the processor. */
static uint32_t hw_breakpoints_n = 0U;
static uint32_t hw_watchpoints_n = 0U;

/**
 * @funcname ja_gdb_init
 *
 * @description
 * Initializes debugging at boot: the number of breakpoint and watchpoint
 * registers, no step and no breakpoint or watchpoint (the debug registers are
 * UNKNOWN after reset), kernel debug enabled, the OS lock cleared and debug
 * exceptions unmasked.
 *
 * @globals
 * @table
 * @row{hw_breakpoints_n, uint32_t, The number of breakpoint registers used}
 * @row{hw_watchpoints_n, uint32_t, The number of watchpoint registers used}
 * @endtable
 *
 * @locals
 * @table
 * @row{breakpoints, uint32_t, The number of breakpoint registers}
 * @row{dfr0, uint64_t, ID_AA64DFR0_EL1}
 * @row{i, uint32_t, The number of a register}
 * @row{watchpoints, uint32_t, The number of watchpoint registers}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_GDB_JA_GDB_INIT_01}: @p ja_gdb_init() shall initialize the
 *   debug support at boot: the number of breakpoint and watchpoint registers,
 *   none of them set, debug exceptions enabled in the kernel and unmasked.
 *   @traced_from{SRQ_JET_DBG_005, SRQ_JET_BOOT_002}
 *   @traces_to{LLRQ_GDB_JA_GDB_INIT_01, LLRQ_GDB_JA_GDB_INIT_02,
 *     LLRQ_GDB_JA_GDB_INIT_03, LLRQ_GDB_JA_GDB_INIT_04}
 *
 * @llr
 * - @llrid{LLRQ_GDB_JA_GDB_INIT_01}: @p ja_gdb_init() shall set
 *   @p hw_breakpoints_n to the bits 15 to 12 of ID_AA64DFR0_EL1 plus 1 if that
 *   number is less than @p{JA_GDB_HW_BREAKPOINTS}, and to
 *   @p{JA_GDB_HW_BREAKPOINTS} if it is not.
 *   @traced_from{HLRQ_GDB_JA_GDB_INIT_01}
 * - @llrid{LLRQ_GDB_JA_GDB_INIT_02}: @p ja_gdb_init() shall set
 *   @p hw_watchpoints_n to the bits 23 to 20 of ID_AA64DFR0_EL1 plus 1 if that
 *   number is less than @p{JA_GDB_HW_WATCHPOINTS}, and to
 *   @p{JA_GDB_HW_WATCHPOINTS} if it is not.
 *   @traced_from{HLRQ_GDB_JA_GDB_INIT_01}
 * - @llrid{LLRQ_GDB_JA_GDB_INIT_03}: @p ja_gdb_init() shall then write
 *   @p{MDSCR_KDE} to MDSCR_EL1 (@p write_sysreg()), call
 *   @p hw_breakpoint_write() with @p i, 0 and 0 for each @p i less than
 *   @p hw_breakpoints_n, and call @p hw_watchpoint_write() with @p i, 0 and 0
 *   for each @p i less than @p hw_watchpoints_n.
 *   @traced_from{HLRQ_GDB_JA_GDB_INIT_01}
 * - @llrid{LLRQ_GDB_JA_GDB_INIT_04}: @p ja_gdb_init() shall then call, in this
 *   order, @p cpu_os_lock_clear(), @p isb() and @p cpu_debug_unmask().
 *   @traced_from{HLRQ_GDB_JA_GDB_INIT_01}
 *
 * @design
 * 1. Set @p dfr0 to @p{read_sysreg(id_aa64dfr0_el1)}.
 *    @llrref{LLRQ_GDB_JA_GDB_INIT_01}, @llrref{LLRQ_GDB_JA_GDB_INIT_02}
 * 2. Set @p breakpoints to @p{(uint32_t)((dfr0 >> 12) & 0xFU) + 1U}.
 *    @llrref{LLRQ_GDB_JA_GDB_INIT_01}
 * 3. Set @p watchpoints to @p{(uint32_t)((dfr0 >> 20) & 0xFU) + 1U}.
 *    @llrref{LLRQ_GDB_JA_GDB_INIT_02}
 * 4. Set @p hw_breakpoints_n to @p breakpoints if @p breakpoints is less than
 *    @p{JA_GDB_HW_BREAKPOINTS}, otherwise @p{JA_GDB_HW_BREAKPOINTS}.
 *    @llrref{LLRQ_GDB_JA_GDB_INIT_01}
 * 5. Set @p hw_watchpoints_n to @p watchpoints if @p watchpoints is less than
 *    @p{JA_GDB_HW_WATCHPOINTS}, otherwise @p{JA_GDB_HW_WATCHPOINTS}.
 *    @llrref{LLRQ_GDB_JA_GDB_INIT_02}
 * 6. Use the macro @p write_sysreg() with the arguments @p mdscr_el1 and
 *    @p{MDSCR_KDE}. @llrref{LLRQ_GDB_JA_GDB_INIT_03}
 * 7. Set @p i to @p{0U}; then while @p i is less than @p hw_breakpoints_n,
 *    repeat (after each pass: increment @p i): @llrref{LLRQ_GDB_JA_GDB_INIT_03}
 *    1. Call @p hw_breakpoint_write() with the arguments @p i, @p{0U} and
 *       @p{0U}.
 * 8. Set @p i to @p{0U}; then while @p i is less than @p hw_watchpoints_n,
 *    repeat (after each pass: increment @p i): @llrref{LLRQ_GDB_JA_GDB_INIT_03}
 *    1. Call @p hw_watchpoint_write() with the arguments @p i, @p{0U} and
 *       @p{0U}.
 * 9. Call @p cpu_os_lock_clear(). @llrref{LLRQ_GDB_JA_GDB_INIT_04}
 * 10. Call @p isb(). @llrref{LLRQ_GDB_JA_GDB_INIT_04}
 * 11. Call @p cpu_debug_unmask(). @llrref{LLRQ_GDB_JA_GDB_INIT_04}
 *
 * @calls
 * - hw_breakpoint_write()
 * - hw_watchpoint_write()
 * - cpu_os_lock_clear()
 * - isb()
 * - cpu_debug_unmask()
 */
void ja_gdb_init(void)
{
    uint64_t dfr0 = read_sysreg(id_aa64dfr0_el1);
    uint32_t breakpoints = (uint32_t)((dfr0 >> 12) & 0xFU) + 1U;
    uint32_t watchpoints = (uint32_t)((dfr0 >> 20) & 0xFU) + 1U;

    hw_breakpoints_n = (breakpoints < JA_GDB_HW_BREAKPOINTS)
        ? breakpoints : JA_GDB_HW_BREAKPOINTS;
    hw_watchpoints_n = (watchpoints < JA_GDB_HW_WATCHPOINTS)
        ? watchpoints : JA_GDB_HW_WATCHPOINTS;

    /*
     * The debug registers are UNKNOWN after reset: no step, no hardware
     * breakpoint or watchpoint until GDB inserts one.
     */
    write_sysreg(mdscr_el1, MDSCR_KDE);
    for (uint32_t i = 0U; i < hw_breakpoints_n; i++)
    {
        hw_breakpoint_write(i, 0U, 0U);
    }
    for (uint32_t i = 0U; i < hw_watchpoints_n; i++)
    {
        hw_watchpoint_write(i, 0U, 0U);
    }
    cpu_os_lock_clear();
    isb();
    cpu_debug_unmask();
}

/**
 * @funcname hw_slots_of
 *
 * @description
 * Returns the slots of a type: the breakpoints or the watchpoints.
 *
 * @params
 * @table
 * @row{type, ja_gdb_hw_type_e, [in] The type.}
 * @row{count, uint32_t *, [out] Where their number is stored.}
 * @endtable
 *
 * @return The slots.
 *
 * @globals
 * @table
 * @row{hw_breakpoints, hw_slot_t[6], The hardware breakpoints}
 * @row{hw_breakpoints_n, uint32_t, The number of breakpoint registers used}
 * @row{hw_watchpoints, hw_slot_t[4], The hardware watchpoints}
 * @row{hw_watchpoints_n, uint32_t, The number of watchpoint registers used}
 * @endtable
 *
 * @locals
 * @table
 * @row{slots, hw_slot_t *, The slots}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_GDB_HW_SLOTS_OF_01}: If @p type is an instruction breakpoint,
 *   @p hw_slots_of() shall return the slots of the hardware breakpoints and
 *   store their number at @p count.
 *   @traced_from{SRQ_JET_DBG_005}
 *   @traces_to{LLRQ_GDB_HW_SLOTS_OF_01}
 * - @hlrid{HLRQ_GDB_HW_SLOTS_OF_02}: If @p type is a watchpoint,
 *   @p hw_slots_of() shall return the slots of the watchpoints and store their
 *   number at @p count.
 *   @traced_from{SRQ_JET_DBG_005}
 *   @traces_to{LLRQ_GDB_HW_SLOTS_OF_02}
 *
 * @llr
 * - @llrid{LLRQ_GDB_HW_SLOTS_OF_01}: If @p type is @p{JA_GDB_HW_EXEC},
 *   @p hw_slots_of() shall return @p hw_breakpoints and store
 *   @p hw_breakpoints_n at @p count.
 *   @traced_from{HLRQ_GDB_HW_SLOTS_OF_01}
 * - @llrid{LLRQ_GDB_HW_SLOTS_OF_02}: If @p type is not @p{JA_GDB_HW_EXEC},
 *   @p hw_slots_of() shall return @p hw_watchpoints and store
 *   @p hw_watchpoints_n at @p count.
 *   @traced_from{HLRQ_GDB_HW_SLOTS_OF_02}
 *
 * @design
 * 1. If @p type is equal to @p{JA_GDB_HW_EXEC}:
 *    @llrref{LLRQ_GDB_HW_SLOTS_OF_01}
 *    1. Set @p slots to @p hw_breakpoints.
 *    2. Set @p{*count} to @p hw_breakpoints_n.
 * 2. Otherwise: @llrref{LLRQ_GDB_HW_SLOTS_OF_02}
 *    1. Set @p slots to @p hw_watchpoints.
 *    2. Set @p{*count} to @p hw_watchpoints_n.
 * 3. Return @p slots. @llrref{LLRQ_GDB_HW_SLOTS_OF_01},
 *    @llrref{LLRQ_GDB_HW_SLOTS_OF_02}
 *
 * @calls
 * None.
 */
static hw_slot_t* hw_slots_of(ja_gdb_hw_type_e type, uint32_t* count)
{
    hw_slot_t* slots;

    if (type == JA_GDB_HW_EXEC)
    {
        slots = hw_breakpoints;
        *count = hw_breakpoints_n;
    }
    else
    {
        slots = hw_watchpoints;
        *count = hw_watchpoints_n;
    }

    return slots;
}

/**
 * @funcname hw_area_supported
 *
 * @description
 * Tells whether the debug registers can watch an area: an aligned 4 bytes for
 * an instruction breakpoint, an aligned 1, 2, 4 or 8 bytes for a watchpoint.
 *
 * @params
 * @table
 * @row{type, ja_gdb_hw_type_e, [in] The type.}
 * @row{addr, uintptr_t, [in] The address.}
 * @row{len, size_t, [in] The length.}
 * @endtable
 *
 * @return TRUE if supported.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{supported, pok_bool_t, Whether it is supported}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_GDB_ARM64_HW_AREA_SUPPORTED_01}: If the area is 4 bytes aligned
 *   on 4 for an instruction breakpoint, or 1, 2, 4 or 8 bytes aligned on their
 *   size for a watchpoint, @p hw_area_supported() shall return true.
 *   @traced_from{SRQ_JET_DBG_005}
 *   @traces_to{LLRQ_GDB_ARM64_HW_AREA_SUPPORTED_01,
 *     LLRQ_GDB_ARM64_HW_AREA_SUPPORTED_03}
 * - @hlrid{HLRQ_GDB_ARM64_HW_AREA_SUPPORTED_02}: If the area is not 4 bytes
 *   aligned on 4 for an instruction breakpoint, or is not 1, 2, 4 or 8 bytes
 *   aligned on its size for a watchpoint, @p hw_area_supported() shall return
 *   false.
 *   @traced_from{SRQ_JET_DBG_005}
 *   @traces_to{LLRQ_GDB_ARM64_HW_AREA_SUPPORTED_02,
 *     LLRQ_GDB_ARM64_HW_AREA_SUPPORTED_04}
 *
 * @llr
 * - @llrid{LLRQ_GDB_ARM64_HW_AREA_SUPPORTED_01}: If @p type is
 *   @p{JA_GDB_HW_EXEC}, @p len is @p{JA_GDB_BREAKPOINT_SIZE} and @p addr is a
 *   multiple of @p{JA_GDB_BREAKPOINT_SIZE}, @p hw_area_supported() shall return
 *   true.
 *   @traced_from{HLRQ_GDB_ARM64_HW_AREA_SUPPORTED_01}
 * - @llrid{LLRQ_GDB_ARM64_HW_AREA_SUPPORTED_02}: If @p type is
 *   @p{JA_GDB_HW_EXEC}, and @p len is not @p{JA_GDB_BREAKPOINT_SIZE} or @p addr
 *   is not a multiple of @p{JA_GDB_BREAKPOINT_SIZE}, @p hw_area_supported()
 *   shall return false.
 *   @traced_from{HLRQ_GDB_ARM64_HW_AREA_SUPPORTED_02}
 * - @llrid{LLRQ_GDB_ARM64_HW_AREA_SUPPORTED_03}: If @p type is not
 *   @p{JA_GDB_HW_EXEC}, @p len is 1, 2, 4 or 8, and @p addr is a multiple of
 *   @p len, @p hw_area_supported() shall return true.
 *   @traced_from{HLRQ_GDB_ARM64_HW_AREA_SUPPORTED_01}
 * - @llrid{LLRQ_GDB_ARM64_HW_AREA_SUPPORTED_04}: If @p type is not
 *   @p{JA_GDB_HW_EXEC}, and @p len is none of 1, 2, 4 and 8 or @p addr is not a
 *   multiple of @p len, @p hw_area_supported() shall return false.
 *   @traced_from{HLRQ_GDB_ARM64_HW_AREA_SUPPORTED_02}
 *
 * @design
 * 1. If @p type is equal to @p{JA_GDB_HW_EXEC}:
 *    @llrref{LLRQ_GDB_ARM64_HW_AREA_SUPPORTED_01},
 *    @llrref{LLRQ_GDB_ARM64_HW_AREA_SUPPORTED_02}
 *    1. Set @p{supported} to
 *       @p{(len == JA_GDB_BREAKPOINT_SIZE) && ((addr % JA_GDB_BREAKPOINT_SIZE)}
 *       @p{== 0U)}.
 * 2. Otherwise: @llrref{LLRQ_GDB_ARM64_HW_AREA_SUPPORTED_03},
 *    @llrref{LLRQ_GDB_ARM64_HW_AREA_SUPPORTED_04}
 *    1. Set @p{supported} to @p{((len == 1U) || (len == 2U) || (len == 4U) ||
 *       (len == 8U)) && ((addr} @p{% len) == 0U)}.
 * 3. Return @p{supported}. @llrref{LLRQ_GDB_ARM64_HW_AREA_SUPPORTED_01},
 *    @llrref{LLRQ_GDB_ARM64_HW_AREA_SUPPORTED_02},
 *    @llrref{LLRQ_GDB_ARM64_HW_AREA_SUPPORTED_03},
 *    @llrref{LLRQ_GDB_ARM64_HW_AREA_SUPPORTED_04}
 *
 * @calls
 * None.
 */
static pok_bool_t hw_area_supported(ja_gdb_hw_type_e type,
    uintptr_t addr, size_t len)
{
    pok_bool_t supported;

    if (type == JA_GDB_HW_EXEC) {
        // GDB's breakpoint kind on arm64 is 4 (the size of brk).
        supported = (len == JA_GDB_BREAKPOINT_SIZE)
            && ((addr % JA_GDB_BREAKPOINT_SIZE) == 0U);
    } else {
        supported = ((len == 1U) || (len == 2U) || (len == 4U)
            || (len == 8U)) && ((addr % len) == 0U);
    }

    return supported;
}

/**
 * @funcname hw_slot_is
 *
 * @description
 * Tells whether a slot holds a hardware breakpoint or watchpoint.
 *
 * @params
 * @table
 * @row{slot, const hw_slot_t *, [in] The slot.}
 * @row{type, ja_gdb_hw_type_e, [in] The type.}
 * @row{addr, uintptr_t, [in] The address.}
 * @row{len, size_t, [in] The length.}
 * @row{space_id, jet_space_id, [in] The space.}
 * @endtable
 *
 * @return TRUE if it does.
 *
 * @globals
 * None.
 *
 * @locals
 * None.
 *
 * @hlr
 * - @hlrid{HLRQ_GDB_ARM64_HW_SLOT_IS_01}: If a slot is used for the hardware
 *   breakpoint or watchpoint of the type, address, length and space given,
 *   @p hw_slot_is() shall return true.
 *   @traced_from{SRQ_JET_DBG_005}
 *   @traces_to{LLRQ_GDB_ARM64_HW_SLOT_IS_01}
 * - @hlrid{HLRQ_GDB_ARM64_HW_SLOT_IS_02}: If a slot is free or used for another
 *   hardware breakpoint or watchpoint, @p hw_slot_is() shall return false.
 *   @traced_from{SRQ_JET_DBG_005}
 *   @traces_to{LLRQ_GDB_ARM64_HW_SLOT_IS_02}
 *
 * @llr
 * - @llrid{LLRQ_GDB_ARM64_HW_SLOT_IS_01}: If @p used of @p slot is true and its
 *   @p type, @p addr, @p len and @p space_id are equal to the arguments of the
 *   same names, @p hw_slot_is() shall return true.
 *   @traced_from{HLRQ_GDB_ARM64_HW_SLOT_IS_01}
 * - @llrid{LLRQ_GDB_ARM64_HW_SLOT_IS_02}: If @p used of @p slot is false, or
 *   its @p type, its @p addr, its @p len or its @p space_id differs from the
 *   argument of the same name, @p hw_slot_is() shall return false.
 *   @traced_from{HLRQ_GDB_ARM64_HW_SLOT_IS_02}
 *
 * @design
 * 1. Return @p{slot->used && (slot->type == type) && (slot->addr == addr) &&
 *    (slot->len} @p{== len) && (slot->space_id == space_id)}.
 *    @llrref{LLRQ_GDB_ARM64_HW_SLOT_IS_01},
 *    @llrref{LLRQ_GDB_ARM64_HW_SLOT_IS_02}
 *
 * @calls
 * None.
 */
static pok_bool_t hw_slot_is(const hw_slot_t* slot,
    ja_gdb_hw_type_e type, uintptr_t addr, size_t len,
    jet_space_id space_id)
{
    return slot->used && (slot->type == type) && (slot->addr == addr)
        && (slot->len == len) && (slot->space_id == space_id);
}

/**
 * @funcname ja_gdb_hw_insert
 *
 * @description
 * Inserts a hardware breakpoint or watchpoint into a free slot (written to the
 * debug registers when the system resumes); an existing one is kept.
 *
 * @params
 * @table
 * @row{type, ja_gdb_hw_type_e, [in] The type.}
 * @row{addr, uintptr_t, [in] The address.}
 * @row{len, size_t, [in] The length.}
 * @row{space_id, jet_space_id, [in] The space.}
 * @endtable
 *
 * @return TRUE if it is in place.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{count, uint32_t, The number of slots}
 * @row{i, uint32_t, The index of a slot}
 * @row{inserted, pok_bool_t, Whether it is in place}
 * @row{slots, hw_slot_t *, The slots of the type}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_GDB_ARM64_JA_GDB_HW_INSERT_01}: If the debug registers support
 *   the area of a hardware breakpoint or watchpoint, and it is in place or a
 *   slot of its kind is free, @p ja_gdb_hw_insert() shall keep it or put it
 *   into the first free slot, and return @p{TRUE}.
 *   @traced_from{SRQ_JET_DBG_005}
 *   @traces_to{LLRQ_GDB_ARM64_JA_GDB_HW_INSERT_02,
 *     LLRQ_GDB_ARM64_JA_GDB_HW_INSERT_03}
 * - @hlrid{HLRQ_GDB_ARM64_JA_GDB_HW_INSERT_02}: If the debug registers do not
 *   support the area, or the breakpoint or watchpoint is not in place and no
 *   slot of its kind is free, @p ja_gdb_hw_insert() shall return @p{FALSE}
 *   without changing the slots.
 *   @traced_from{SRQ_JET_DBG_005}
 *   @traces_to{LLRQ_GDB_ARM64_JA_GDB_HW_INSERT_01,
 *     LLRQ_GDB_ARM64_JA_GDB_HW_INSERT_04}
 *
 * @llr
 * - @llrid{LLRQ_GDB_ARM64_JA_GDB_HW_INSERT_01}: If @p hw_area_supported()
 *   returns false for @p type, @p addr and @p len, @p ja_gdb_hw_insert() shall
 *   return @p{FALSE} and leave the slots as they are.
 *   @traced_from{HLRQ_GDB_ARM64_JA_GDB_HW_INSERT_02}
 * - @llrid{LLRQ_GDB_ARM64_JA_GDB_HW_INSERT_02}: If @p hw_area_supported()
 *   returns true and @p hw_slot_is() returns true for one of the slots that
 *   @p hw_slots_of() gives for @p type and @p type, @p addr, @p len and
 *   @p space_id, @p ja_gdb_hw_insert() shall return @p{TRUE} and leave the
 *   slots as they are.
 *   @traced_from{HLRQ_GDB_ARM64_JA_GDB_HW_INSERT_01}
 * - @llrid{LLRQ_GDB_ARM64_JA_GDB_HW_INSERT_03}: If @p hw_area_supported()
 *   returns true, @p hw_slot_is() returns false for every slot that
 *   @p hw_slots_of() gives for @p type, and @p used of one of these slots is
 *   false, @p ja_gdb_hw_insert() shall set, in the first such slot, @p used to
 *   @p{TRUE} and @p type, @p addr, @p len and @p space_id to the arguments of
 *   the same names, and return @p{TRUE}.
 *   @traced_from{HLRQ_GDB_ARM64_JA_GDB_HW_INSERT_01}
 * - @llrid{LLRQ_GDB_ARM64_JA_GDB_HW_INSERT_04}: If @p hw_area_supported()
 *   returns true, @p hw_slot_is() returns false for every slot that
 *   @p hw_slots_of() gives for @p type, and @p used of every one of these slots
 *   is true, @p ja_gdb_hw_insert() shall return @p{FALSE} and leave the slots
 *   as they are.
 *   @traced_from{HLRQ_GDB_ARM64_JA_GDB_HW_INSERT_02}
 *
 * @design
 * 1. Set @p inserted to @p{FALSE}. @llrref{LLRQ_GDB_ARM64_JA_GDB_HW_INSERT_01},
 *    @llrref{LLRQ_GDB_ARM64_JA_GDB_HW_INSERT_02},
 *    @llrref{LLRQ_GDB_ARM64_JA_GDB_HW_INSERT_03},
 *    @llrref{LLRQ_GDB_ARM64_JA_GDB_HW_INSERT_04}
 * 2. Call @p hw_slots_of() with the arguments @p type and the address of
 *    @p count, and store the result in @p slots.
 *    @llrref{LLRQ_GDB_ARM64_JA_GDB_HW_INSERT_02},
 *    @llrref{LLRQ_GDB_ARM64_JA_GDB_HW_INSERT_03},
 *    @llrref{LLRQ_GDB_ARM64_JA_GDB_HW_INSERT_04}
 * 3. If @p{hw_area_supported(type, addr, len)} is true:
 *    @llrref{LLRQ_GDB_ARM64_JA_GDB_HW_INSERT_01},
 *    @llrref{LLRQ_GDB_ARM64_JA_GDB_HW_INSERT_02},
 *    @llrref{LLRQ_GDB_ARM64_JA_GDB_HW_INSERT_03},
 *    @llrref{LLRQ_GDB_ARM64_JA_GDB_HW_INSERT_04}
 *    1. Set @p i to @p{0U}; then while @p i is less than @p count, repeat
 *       (after each pass: increment @p i):
 *       @llrref{LLRQ_GDB_ARM64_JA_GDB_HW_INSERT_02},
 *       @llrref{LLRQ_GDB_ARM64_JA_GDB_HW_INSERT_03},
 *       @llrref{LLRQ_GDB_ARM64_JA_GDB_HW_INSERT_04}
 *       1. If @p{hw_slot_is(&slots[i], type, addr, len, space_id)} is true:
 *          @llrref{LLRQ_GDB_ARM64_JA_GDB_HW_INSERT_02}
 *          1. Set @p inserted to @p{TRUE}.
 *    2. Set @p i to @p{0U}; then while @p i is less than @p count and
 *       @p inserted is false, repeat (after each pass: increment @p i):
 *       @llrref{LLRQ_GDB_ARM64_JA_GDB_HW_INSERT_03},
 *       @llrref{LLRQ_GDB_ARM64_JA_GDB_HW_INSERT_04}
 *       1. If @p{slots[i].used} is false:
 *          1. Set @p{slots[i].used} to @p{TRUE}.
 *             @llrref{LLRQ_GDB_ARM64_JA_GDB_HW_INSERT_03}
 *          2. Set @p{slots[i].type} to @p type.
 *             @llrref{LLRQ_GDB_ARM64_JA_GDB_HW_INSERT_03}
 *          3. Set @p{slots[i].addr} to @p addr.
 *             @llrref{LLRQ_GDB_ARM64_JA_GDB_HW_INSERT_03}
 *          4. Set @p{slots[i].len} to @p len.
 *             @llrref{LLRQ_GDB_ARM64_JA_GDB_HW_INSERT_03}
 *          5. Set @p{slots[i].space_id} to @p space_id.
 *             @llrref{LLRQ_GDB_ARM64_JA_GDB_HW_INSERT_03}
 *          6. Set @p inserted to @p{TRUE}.
 *             @llrref{LLRQ_GDB_ARM64_JA_GDB_HW_INSERT_03}
 * 4. Return @p inserted. @llrref{LLRQ_GDB_ARM64_JA_GDB_HW_INSERT_01},
 *    @llrref{LLRQ_GDB_ARM64_JA_GDB_HW_INSERT_02},
 *    @llrref{LLRQ_GDB_ARM64_JA_GDB_HW_INSERT_03},
 *    @llrref{LLRQ_GDB_ARM64_JA_GDB_HW_INSERT_04}
 *
 * @calls
 * - hw_slots_of()
 * - hw_area_supported()
 * - hw_slot_is()
 */
pok_bool_t ja_gdb_hw_insert(ja_gdb_hw_type_e type, uintptr_t addr,
    size_t len, jet_space_id space_id)
{
    pok_bool_t inserted = FALSE;
    uint32_t count;
    hw_slot_t* slots = hw_slots_of(type, &count);

    if (hw_area_supported(type, addr, len))
    {
        for (uint32_t i = 0U; i < count; i++)
        {
            if (hw_slot_is(&slots[i], type, addr, len, space_id)) {
                inserted = TRUE; // Already there.
            }
        }

        for (uint32_t i = 0U; (i < count) && !inserted; i++)
        {
            if (!slots[i].used)
            {
                slots[i].used = TRUE;
                slots[i].type = type;
                slots[i].addr = addr;
                slots[i].len = len;
                slots[i].space_id = space_id;
                inserted = TRUE;
            }
        }
    }

    return inserted;
}

/**
 * @funcname ja_gdb_hw_remove
 *
 * @description
 * Removes a hardware breakpoint or watchpoint.
 *
 * @params
 * @table
 * @row{type, ja_gdb_hw_type_e, [in] The type.}
 * @row{addr, uintptr_t, [in] The address.}
 * @row{len, size_t, [in] The length.}
 * @row{space_id, jet_space_id, [in] The space.}
 * @endtable
 *
 * @return TRUE if there was one.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{count, uint32_t, The number of slots}
 * @row{i, uint32_t, The index of a slot}
 * @row{removed, pok_bool_t, Whether it was removed}
 * @row{slots, hw_slot_t *, The slots of the type}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_GDB_ARM64_JA_GDB_HW_REMOVE_01}: If the hardware breakpoint or
 *   watchpoint is in place, @p ja_gdb_hw_remove() shall remove it and return
 *   @p{TRUE}.
 *   @traced_from{SRQ_JET_DBG_005}
 *   @traces_to{LLRQ_GDB_ARM64_JA_GDB_HW_REMOVE_01,
 *     LLRQ_GDB_ARM64_JA_GDB_HW_REMOVE_02}
 * - @hlrid{HLRQ_GDB_ARM64_JA_GDB_HW_REMOVE_02}: If the hardware breakpoint or
 *   watchpoint is not in place, @p ja_gdb_hw_remove() shall return @p{FALSE}
 *   without changing the slots.
 *   @traced_from{SRQ_JET_DBG_005}
 *   @traces_to{LLRQ_GDB_ARM64_JA_GDB_HW_REMOVE_03}
 *
 * @llr
 * - @llrid{LLRQ_GDB_ARM64_JA_GDB_HW_REMOVE_01}: For each of the slots that
 *   @p hw_slots_of() gives for @p type for which @p hw_slot_is() returns true
 *   with @p type, @p addr, @p len and @p space_id, @p ja_gdb_hw_remove() shall
 *   set @p used to @p{FALSE}.
 *   @traced_from{HLRQ_GDB_ARM64_JA_GDB_HW_REMOVE_01}
 * - @llrid{LLRQ_GDB_ARM64_JA_GDB_HW_REMOVE_02}: If @p hw_slot_is() returns true
 *   for at least one of the slots that @p hw_slots_of() gives for @p type,
 *   @p ja_gdb_hw_remove() shall return @p{TRUE}.
 *   @traced_from{HLRQ_GDB_ARM64_JA_GDB_HW_REMOVE_01}
 * - @llrid{LLRQ_GDB_ARM64_JA_GDB_HW_REMOVE_03}: If @p hw_slot_is() returns
 *   false for every slot that @p hw_slots_of() gives for @p type,
 *   @p ja_gdb_hw_remove() shall return @p{FALSE} and leave the slots as they
 *   are.
 *   @traced_from{HLRQ_GDB_ARM64_JA_GDB_HW_REMOVE_02}
 *
 * @design
 * 1. Set @p removed to @p{FALSE}. @llrref{LLRQ_GDB_ARM64_JA_GDB_HW_REMOVE_02},
 *    @llrref{LLRQ_GDB_ARM64_JA_GDB_HW_REMOVE_03}
 * 2. Call @p hw_slots_of() with the arguments @p type and the address of
 *    @p count, and store the result in @p slots.
 *    @llrref{LLRQ_GDB_ARM64_JA_GDB_HW_REMOVE_01},
 *    @llrref{LLRQ_GDB_ARM64_JA_GDB_HW_REMOVE_02},
 *    @llrref{LLRQ_GDB_ARM64_JA_GDB_HW_REMOVE_03}
 * 3. Set @p i to @p{0U}; then while @p i is less than @p count, repeat (after
 *    each pass: increment @p i): @llrref{LLRQ_GDB_ARM64_JA_GDB_HW_REMOVE_01},
 *    @llrref{LLRQ_GDB_ARM64_JA_GDB_HW_REMOVE_02},
 *    @llrref{LLRQ_GDB_ARM64_JA_GDB_HW_REMOVE_03}
 *    1. If @p{hw_slot_is(&slots[i], type, addr, len, space_id)} is true:
 *       @llrref{LLRQ_GDB_ARM64_JA_GDB_HW_REMOVE_01},
 *       @llrref{LLRQ_GDB_ARM64_JA_GDB_HW_REMOVE_02}
 *       1. Set @p{slots[i].used} to @p{FALSE}.
 *       2. Set @p removed to @p{TRUE}.
 * 4. Return @p removed. @llrref{LLRQ_GDB_ARM64_JA_GDB_HW_REMOVE_02},
 *    @llrref{LLRQ_GDB_ARM64_JA_GDB_HW_REMOVE_03}
 *
 * @calls
 * - hw_slots_of()
 * - hw_slot_is()
 */
pok_bool_t ja_gdb_hw_remove(ja_gdb_hw_type_e type, uintptr_t addr,
    size_t len, jet_space_id space_id)
{
    pok_bool_t removed = FALSE;
    uint32_t count;
    hw_slot_t* slots = hw_slots_of(type, &count);

    for (uint32_t i = 0U; i < count; i++)
    {
        if (hw_slot_is(&slots[i], type, addr, len, space_id))
        {
            slots[i].used = FALSE;
            removed = TRUE;
        }
    }

    return removed;
}

/**
 * @funcname ja_gdb_hw_remove_all
 *
 * @description
 * Removes every hardware breakpoint and watchpoint.
 *
 * @globals
 * @table
 * @row{hw_breakpoints, hw_slot_t[6], The hardware breakpoints}
 * @row{hw_watchpoints, hw_slot_t[4], The hardware watchpoints}
 * @endtable
 *
 * @locals
 * @table
 * @row{i, uint32_t, The index of a slot}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_GDB_ARM64_JA_GDB_HW_REMOVE_ALL_01}: @p ja_gdb_hw_remove_all()
 *   shall remove every hardware breakpoint and watchpoint.
 *   @traced_from{SRQ_JET_DBG_015}
 *   @traces_to{LLRQ_GDB_ARM64_JA_GDB_HW_REMOVE_ALL_01}
 *
 * @llr
 * - @llrid{LLRQ_GDB_ARM64_JA_GDB_HW_REMOVE_ALL_01}: @p ja_gdb_hw_remove_all()
 *   shall set @p used of each of the @p{JA_GDB_HW_BREAKPOINTS} elements of
 *   @p hw_breakpoints and of each of the @p{JA_GDB_HW_WATCHPOINTS} elements of
 *   @p hw_watchpoints to @p{FALSE}.
 *   @traced_from{HLRQ_GDB_ARM64_JA_GDB_HW_REMOVE_ALL_01}
 *
 * @design
 * 1. Set @p i to @p{0U}; then while @p i is less than
 *    @p{JA_GDB_HW_BREAKPOINTS}, repeat (after each pass: increment @p i):
 *    @llrref{LLRQ_GDB_ARM64_JA_GDB_HW_REMOVE_ALL_01}
 *    1. Set @p{hw_breakpoints[i].used} to @p{FALSE}.
 * 2. Set @p i to @p{0U}; then while @p i is less than
 *    @p{JA_GDB_HW_WATCHPOINTS}, repeat (after each pass: increment @p i):
 *    @llrref{LLRQ_GDB_ARM64_JA_GDB_HW_REMOVE_ALL_01}
 *    1. Set @p{hw_watchpoints[i].used} to @p{FALSE}.
 *
 * @calls
 * None.
 */
void ja_gdb_hw_remove_all(void)
{
    for (uint32_t i = 0U; i < JA_GDB_HW_BREAKPOINTS; i++)
    {
        hw_breakpoints[i].used = FALSE;
    }

    for (uint32_t i = 0U; i < JA_GDB_HW_WATCHPOINTS; i++)
    {
        hw_watchpoints[i].used = FALSE;
    }
}

/**
 * @funcname hw_slot_enabled
 *
 * @description
 * Tells whether a slot is enabled for the kernel and a space.
 *
 * @params
 * @table
 * @row{slot, const hw_slot_t *, [in] The slot.}
 * @row{space_id, jet_space_id, [in] The space.}
 * @endtable
 *
 * @return TRUE if it is.
 *
 * @globals
 * None.
 *
 * @locals
 * None.
 *
 * @hlr
 * - @hlrid{HLRQ_GDB_HW_SLOT_ENABLED_01}: If a slot is used for the kernel or
 *   for the space given, @p hw_slot_enabled() shall return true.
 *   @traced_from{SRQ_JET_DBG_005}
 *   @traces_to{LLRQ_GDB_HW_SLOT_ENABLED_01}
 * - @hlrid{HLRQ_GDB_HW_SLOT_ENABLED_02}: If a slot is free or used for another
 *   space, @p hw_slot_enabled() shall return false.
 *   @traced_from{SRQ_JET_DBG_005}
 *   @traces_to{LLRQ_GDB_HW_SLOT_ENABLED_02}
 *
 * @llr
 * - @llrid{LLRQ_GDB_HW_SLOT_ENABLED_01}: If @p used of @p slot is true and its
 *   @p space_id is 0 or is equal to @p space_id, @p hw_slot_enabled() shall
 *   return true.
 *   @traced_from{HLRQ_GDB_HW_SLOT_ENABLED_01}
 * - @llrid{LLRQ_GDB_HW_SLOT_ENABLED_02}: If @p used of @p slot is false, or its
 *   @p space_id is neither 0 nor equal to @p space_id, @p hw_slot_enabled()
 *   shall return false.
 *   @traced_from{HLRQ_GDB_HW_SLOT_ENABLED_02}
 *
 * @design
 * 1. Return @p{slot->used && ((slot->space_id == 0U) || (slot->space_id ==
 *    space_id))}. @llrref{LLRQ_GDB_HW_SLOT_ENABLED_01},
 *    @llrref{LLRQ_GDB_HW_SLOT_ENABLED_02}
 *
 * @calls
 * None.
 */
static pok_bool_t hw_slot_enabled(const hw_slot_t* slot,
    jet_space_id space_id)
{
    return slot->used
        && ((slot->space_id == 0U) || (slot->space_id == space_id));
}

/**
 * @funcname hw_breakpoint_control
 *
 * @description
 * Returns the DBGBCR value of a breakpoint: enabled, at EL1 or EL0, all 4
 * bytes.
 *
 * @params
 * @table
 * @row{slot, const hw_slot_t *, [in] The slot.}
 * @endtable
 *
 * @return The value.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{pmc, uint64_t, The exception level}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_GDB_HW_BREAKPOINT_CONTROL_01}: If the breakpoint of a slot is
 *   of the kernel, @p hw_breakpoint_control() shall return the control value of
 *   an enabled breakpoint at exception level 1 on its 4 bytes
 *   (@p{BCR_E | BCR_PMC_EL1 | BCR_BAS_ALL}).
 *   @traced_from{SRQ_JET_DBG_005}
 *   @traces_to{LLRQ_GDB_HW_BREAKPOINT_CONTROL_01}
 * - @hlrid{HLRQ_GDB_HW_BREAKPOINT_CONTROL_02}: If the breakpoint of a slot is
 *   of a space, @p hw_breakpoint_control() shall return the control value of an
 *   enabled breakpoint at exception level 0 on its 4 bytes
 *   (@p{BCR_E | BCR_PMC_EL0 | BCR_BAS_ALL}).
 *   @traced_from{SRQ_JET_DBG_005}
 *   @traces_to{LLRQ_GDB_HW_BREAKPOINT_CONTROL_02}
 *
 * @llr
 * - @llrid{LLRQ_GDB_HW_BREAKPOINT_CONTROL_01}: If @p space_id of @p slot is 0,
 *   @p hw_breakpoint_control() shall return
 *   @p{BCR_E | BCR_PMC_EL1 | BCR_BAS_ALL}.
 *   @traced_from{HLRQ_GDB_HW_BREAKPOINT_CONTROL_01}
 * - @llrid{LLRQ_GDB_HW_BREAKPOINT_CONTROL_02}: If @p space_id of @p slot is not
 *   0, @p hw_breakpoint_control() shall return
 *   @p{BCR_E | BCR_PMC_EL0 | BCR_BAS_ALL}.
 *   @traced_from{HLRQ_GDB_HW_BREAKPOINT_CONTROL_02}
 *
 * @design
 * 1. Set @p pmc to @p{BCR_PMC_EL1} if @p{slot->space_id} is equal to @p{0U},
 *    otherwise @p{BCR_PMC_EL0}. @llrref{LLRQ_GDB_HW_BREAKPOINT_CONTROL_01},
 *    @llrref{LLRQ_GDB_HW_BREAKPOINT_CONTROL_02}
 * 2. Return @p{BCR_E | pmc | BCR_BAS_ALL}.
 *    @llrref{LLRQ_GDB_HW_BREAKPOINT_CONTROL_01},
 *    @llrref{LLRQ_GDB_HW_BREAKPOINT_CONTROL_02}
 *
 * @calls
 * None.
 */
static uint64_t hw_breakpoint_control(const hw_slot_t* slot)
{
    uint64_t pmc = (slot->space_id == 0U) ? BCR_PMC_EL1 : BCR_PMC_EL0;

    return BCR_E | pmc | BCR_BAS_ALL;
}

/**
 * @funcname hw_watchpoint_control
 *
 * @description
 * Returns the DBGWCR value of a watchpoint: enabled, at EL1 or EL0, loads
 * and/or stores, the bytes of the double word.
 *
 * @params
 * @table
 * @row{slot, const hw_slot_t *, [in] The slot.}
 * @endtable
 *
 * @return The value.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{bytes, uint64_t, The bytes watched}
 * @row{lsc, uint64_t, Loads and/or stores}
 * @row{pac, uint64_t, The exception level}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_GDB_HW_WATCHPOINT_CONTROL_01}: @p hw_watchpoint_control() shall
 *   give the control value of a watchpoint: enabled, at exception level 1 or 0,
 *   for stores, loads or both, on its bytes of the double word.
 *   @traced_from{SRQ_JET_DBG_005}
 *   @traces_to{LLRQ_GDB_HW_WATCHPOINT_CONTROL_01,
 *     LLRQ_GDB_HW_WATCHPOINT_CONTROL_02, LLRQ_GDB_HW_WATCHPOINT_CONTROL_03,
 *     LLRQ_GDB_HW_WATCHPOINT_CONTROL_04}
 *
 * @llr
 * - @llrid{LLRQ_GDB_HW_WATCHPOINT_CONTROL_01}: @p hw_watchpoint_control() shall
 *   return @p{WCR_E} with the privilege field, the access field and, at
 *   @p{WCR_BAS_SHIFT}, the byte mask: as many 1 bits as @p len of @p slot,
 *   shifted left by the low 3 bits of its @p addr.
 *   @traced_from{HLRQ_GDB_HW_WATCHPOINT_CONTROL_01}
 * - @llrid{LLRQ_GDB_HW_WATCHPOINT_CONTROL_02}: @p hw_watchpoint_control() shall
 *   take as the privilege field @p{WCR_PAC_EL1} if @p space_id of @p slot is 0,
 *   and @p{WCR_PAC_EL0} if it is not.
 *   @traced_from{HLRQ_GDB_HW_WATCHPOINT_CONTROL_01}
 * - @llrid{LLRQ_GDB_HW_WATCHPOINT_CONTROL_03}: If @p type of @p slot is
 *   @p{JA_GDB_HW_WRITE} or @p{JA_GDB_HW_READ}, @p hw_watchpoint_control() shall
 *   take @p{WCR_LSC_STORE} or @p{WCR_LSC_LOAD}, in this order, as the access
 *   field.
 *   @traced_from{HLRQ_GDB_HW_WATCHPOINT_CONTROL_01}
 * - @llrid{LLRQ_GDB_HW_WATCHPOINT_CONTROL_04}: If @p type of @p slot is neither
 *   @p{JA_GDB_HW_WRITE} nor @p{JA_GDB_HW_READ}, @p hw_watchpoint_control()
 *   shall take @p{WCR_LSC_STORE | WCR_LSC_LOAD} as the access field.
 *   @traced_from{HLRQ_GDB_HW_WATCHPOINT_CONTROL_01}
 *
 * @design
 * 1. Set @p pac to @p{WCR_PAC_EL1} if @p{slot->space_id} is equal to @p{0U},
 *    otherwise @p{WCR_PAC_EL0}. @llrref{LLRQ_GDB_HW_WATCHPOINT_CONTROL_02}
 * 2. Set @p bytes to @p{((uint64_t)1U << slot->len) - 1U}.
 *    @llrref{LLRQ_GDB_HW_WATCHPOINT_CONTROL_01}
 * 3. Depending on @p{slot->type}: @llrref{LLRQ_GDB_HW_WATCHPOINT_CONTROL_03},
 *    @llrref{LLRQ_GDB_HW_WATCHPOINT_CONTROL_04}
 *    1. Case @p{JA_GDB_HW_WRITE}: @llrref{LLRQ_GDB_HW_WATCHPOINT_CONTROL_03}
 *       1. Set @p lsc to @p{WCR_LSC_STORE}.
 *       2. Leave the switch.
 *    2. Case @p{JA_GDB_HW_READ}: @llrref{LLRQ_GDB_HW_WATCHPOINT_CONTROL_03}
 *       1. Set @p lsc to @p{WCR_LSC_LOAD}.
 *       2. Leave the switch.
 *    3. Otherwise (default): @llrref{LLRQ_GDB_HW_WATCHPOINT_CONTROL_04}
 *       1. Set @p lsc to @p{WCR_LSC_STORE | WCR_LSC_LOAD}.
 *       2. Leave the switch.
 * 4. Return
 *    @p{WCR_E | pac | lsc | ((bytes << (slot->addr & 7U)) << WCR_BAS_SHIFT)}.
 *    @llrref{LLRQ_GDB_HW_WATCHPOINT_CONTROL_01},
 *    @llrref{LLRQ_GDB_HW_WATCHPOINT_CONTROL_02},
 *    @llrref{LLRQ_GDB_HW_WATCHPOINT_CONTROL_03},
 *    @llrref{LLRQ_GDB_HW_WATCHPOINT_CONTROL_04}
 *
 * @calls
 * None.
 */
static uint64_t hw_watchpoint_control(const hw_slot_t* slot)
{
    uint64_t pac = (slot->space_id == 0U) ? WCR_PAC_EL1 : WCR_PAC_EL0;
    uint64_t bytes = ((uint64_t)1U << slot->len) - 1U;
    uint64_t lsc;

    switch (slot->type)
    {
    case JA_GDB_HW_WRITE: lsc = WCR_LSC_STORE; break;
    case JA_GDB_HW_READ:  lsc = WCR_LSC_LOAD; break;
    default:              lsc = WCR_LSC_STORE | WCR_LSC_LOAD; break;
    }

    // The register holds a double word; the bytes in it are selected.
    return WCR_E | pac | lsc
        | ((bytes << (slot->addr & 7U)) << WCR_BAS_SHIFT);
}

/**
 * @funcname hw_any_used
 *
 * @description
 * Tells whether any hardware breakpoint or watchpoint is set.
 *
 * @return TRUE if one is.
 *
 * @globals
 * @table
 * @row{hw_breakpoints, hw_slot_t[6], The hardware breakpoints}
 * @row{hw_breakpoints_n, uint32_t, The number of breakpoint registers used}
 * @row{hw_watchpoints, hw_slot_t[4], The hardware watchpoints}
 * @row{hw_watchpoints_n, uint32_t, The number of watchpoint registers used}
 * @endtable
 *
 * @locals
 * @table
 * @row{any, pok_bool_t, Whether one is}
 * @row{i, uint32_t, The index of a slot}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_GDB_HW_ANY_USED_01}: If a hardware breakpoint or watchpoint is
 *   set, @p hw_any_used() shall return true.
 *   @traced_from{SRQ_JET_DBG_005}
 *   @traces_to{LLRQ_GDB_HW_ANY_USED_01}
 * - @hlrid{HLRQ_GDB_HW_ANY_USED_02}: If no hardware breakpoint or watchpoint is
 *   set, @p hw_any_used() shall return @p{FALSE}.
 *   @traced_from{SRQ_JET_DBG_005}
 *   @traces_to{LLRQ_GDB_HW_ANY_USED_02}
 *
 * @llr
 * - @llrid{LLRQ_GDB_HW_ANY_USED_01}: If @p used is true for one of the first
 *   @p hw_breakpoints_n elements of @p hw_breakpoints or for one of the first
 *   @p hw_watchpoints_n elements of @p hw_watchpoints, @p hw_any_used() shall
 *   return true.
 *   @traced_from{HLRQ_GDB_HW_ANY_USED_01}
 * - @llrid{LLRQ_GDB_HW_ANY_USED_02}: If @p used is false for all of the first
 *   @p hw_breakpoints_n elements of @p hw_breakpoints and all of the first
 *   @p hw_watchpoints_n elements of @p hw_watchpoints, @p hw_any_used() shall
 *   return @p{FALSE}.
 *   @traced_from{HLRQ_GDB_HW_ANY_USED_02}
 *
 * @design
 * 1. Set @p any to @p{FALSE}. @llrref{LLRQ_GDB_HW_ANY_USED_01},
 *    @llrref{LLRQ_GDB_HW_ANY_USED_02}
 * 2. Set @p i to @p{0U}; then while @p i is less than @p hw_breakpoints_n,
 *    repeat (after each pass: increment @p i):
 *    @llrref{LLRQ_GDB_HW_ANY_USED_01}, @llrref{LLRQ_GDB_HW_ANY_USED_02}
 *    1. Set @p any to @p{any || hw_breakpoints[i].used}.
 * 3. Set @p i to @p{0U}; then while @p i is less than @p hw_watchpoints_n,
 *    repeat (after each pass: increment @p i):
 *    @llrref{LLRQ_GDB_HW_ANY_USED_01}, @llrref{LLRQ_GDB_HW_ANY_USED_02}
 *    1. Set @p any to @p{any || hw_watchpoints[i].used}.
 * 4. Return @p any. @llrref{LLRQ_GDB_HW_ANY_USED_01},
 *    @llrref{LLRQ_GDB_HW_ANY_USED_02}
 *
 * @calls
 * None.
 */
static pok_bool_t hw_any_used(void)
{
    pok_bool_t any = FALSE;

    for (uint32_t i = 0U; i < hw_breakpoints_n; i++)
    {
        any = any || hw_breakpoints[i].used;
    }

    for (uint32_t i = 0U; i < hw_watchpoints_n; i++)
    {
        any = any || hw_watchpoints[i].used;
    }

    return any;
}

/**
 * @funcname ja_gdb_hw_program
 *
 * @description
 * Writes the debug registers for a space: the breakpoints and watchpoints of
 * the kernel and of that space only; nothing is done if none is used or
 * enabled.
 *
 * @params
 * @table
 * @row{space_id, jet_space_id, [in] The space.}
 * @endtable
 *
 * @globals
 * @table
 * @row{hw_breakpoints, hw_slot_t[6], The hardware breakpoints}
 * @row{hw_breakpoints_n, uint32_t, The number of breakpoint registers used}
 * @row{hw_watchpoints, hw_slot_t[4], The hardware watchpoints}
 * @row{hw_watchpoints_n, uint32_t, The number of watchpoint registers used}
 * @endtable
 *
 * @locals
 * @table
 * @row{enabled, pok_bool_t, Whether some register is enabled now}
 * @row{hw_enabled, static pok_bool_t, Whether some debug register is enabled}
 * @row{i, uint32_t, The index of a slot}
 * @row{on, pok_bool_t, Whether it is enabled}
 * @row{slot, const hw_slot_t *, The slot}
 * @row{was_masked, pok_bool_t, Whether debug exceptions were masked}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_GDB_JA_GDB_HW_PROGRAM_01}: @p ja_gdb_hw_program() shall put
 *   into the debug registers the breakpoints and watchpoints of the kernel and
 *   of a space only, and enable the debug exceptions only if one is in effect.
 *   @traced_from{SRQ_JET_DBG_005}
 *   @traces_to{LLRQ_GDB_JA_GDB_HW_PROGRAM_01, LLRQ_GDB_JA_GDB_HW_PROGRAM_02,
 *     LLRQ_GDB_JA_GDB_HW_PROGRAM_03, LLRQ_GDB_JA_GDB_HW_PROGRAM_04,
 *     LLRQ_GDB_JA_GDB_HW_PROGRAM_05, LLRQ_GDB_JA_GDB_HW_PROGRAM_06}
 *
 * @llr
 * - @llrid{LLRQ_GDB_JA_GDB_HW_PROGRAM_01}: If @p hw_enabled is false and
 *   @p hw_any_used() returns false, @p ja_gdb_hw_program() shall return without
 *   writing a register.
 *   @traced_from{HLRQ_GDB_JA_GDB_HW_PROGRAM_01}
 * - @llrid{LLRQ_GDB_JA_GDB_HW_PROGRAM_02}: If @p hw_enabled is true or
 *   @p hw_any_used() returns true, @p ja_gdb_hw_program() shall call
 *   @p cpu_debug_mask() and then @p hw_breakpoint_write() with @p i, @p addr of
 *   @p{hw_breakpoints[i]} and its control for each @p i less than
 *   @p hw_breakpoints_n, and @p hw_watchpoint_write() with @p i, @p addr of
 *   @p{hw_watchpoints[i]} with its low 3 bits cleared and its control for each
 *   @p i less than @p hw_watchpoints_n.
 *   @traced_from{HLRQ_GDB_JA_GDB_HW_PROGRAM_01}
 * - @llrid{LLRQ_GDB_JA_GDB_HW_PROGRAM_03}: @p ja_gdb_hw_program() shall take as
 *   the control of a slot the result of @p hw_breakpoint_control() or
 *   @p hw_watchpoint_control() for the slot if @p hw_slot_enabled() returns
 *   true for the slot and @p space_id, and 0 if it returns false.
 *   @traced_from{HLRQ_GDB_JA_GDB_HW_PROGRAM_01}
 * - @llrid{LLRQ_GDB_JA_GDB_HW_PROGRAM_04}: If @p hw_slot_enabled() returned
 *   true for at least one slot, @p ja_gdb_hw_program() shall then call
 *   @p cpu_mdscr_set() once with @p{MDSCR_MDE}, call @p isb() and set
 *   @p hw_enabled to true.
 *   @traced_from{HLRQ_GDB_JA_GDB_HW_PROGRAM_01}
 * - @llrid{LLRQ_GDB_JA_GDB_HW_PROGRAM_05}: If @p hw_slot_enabled() returned
 *   false for every slot, @p ja_gdb_hw_program() shall then call
 *   @p cpu_mdscr_clear() once with @p{MDSCR_MDE}, call @p isb() and set
 *   @p hw_enabled to false.
 *   @traced_from{HLRQ_GDB_JA_GDB_HW_PROGRAM_01}
 * - @llrid{LLRQ_GDB_JA_GDB_HW_PROGRAM_06}: If and only if @p cpu_debug_masked()
 *   returned false before the call of @p cpu_debug_mask(),
 *   @p ja_gdb_hw_program() shall call @p cpu_debug_unmask() at the end.
 *   @traced_from{HLRQ_GDB_JA_GDB_HW_PROGRAM_01}
 *
 * @design
 * 1. If @p hw_enabled is true or @p hw_any_used() is true:
 *    @llrref{LLRQ_GDB_JA_GDB_HW_PROGRAM_01},
 *    @llrref{LLRQ_GDB_JA_GDB_HW_PROGRAM_02},
 *    @llrref{LLRQ_GDB_JA_GDB_HW_PROGRAM_03},
 *    @llrref{LLRQ_GDB_JA_GDB_HW_PROGRAM_04},
 *    @llrref{LLRQ_GDB_JA_GDB_HW_PROGRAM_05},
 *    @llrref{LLRQ_GDB_JA_GDB_HW_PROGRAM_06}
 *    1. Call @p cpu_debug_masked(), and store the result in @p was_masked.
 *       @llrref{LLRQ_GDB_JA_GDB_HW_PROGRAM_06}
 *    2. Set @p enabled to @p{FALSE}. @llrref{LLRQ_GDB_JA_GDB_HW_PROGRAM_04},
 *       @llrref{LLRQ_GDB_JA_GDB_HW_PROGRAM_05}
 *    3. Call @p cpu_debug_mask(). @llrref{LLRQ_GDB_JA_GDB_HW_PROGRAM_02}
 *    4. Set @p i to @p{0U}; then while @p i is less than @p hw_breakpoints_n,
 *       repeat (after each pass: increment @p i):
 *       @llrref{LLRQ_GDB_JA_GDB_HW_PROGRAM_02},
 *       @llrref{LLRQ_GDB_JA_GDB_HW_PROGRAM_03},
 *       @llrref{LLRQ_GDB_JA_GDB_HW_PROGRAM_04},
 *       @llrref{LLRQ_GDB_JA_GDB_HW_PROGRAM_05}
 *       1. Set @p slot to the address of @p{hw_breakpoints[i]}.
 *       2. Call @p hw_slot_enabled() with the arguments @p slot and
 *          @p space_id, and store the result in @p on.
 *       3. Call @p hw_breakpoint_write() with the arguments @p i,
 *          @p{slot->addr} and @p{hw_breakpoint_control(slot)} if @p on is true,
 *          otherwise @p{0U}.
 *       4. Set @p enabled to @p{enabled || on}.
 *    5. Set @p i to @p{0U}; then while @p i is less than @p hw_watchpoints_n,
 *       repeat (after each pass: increment @p i):
 *       @llrref{LLRQ_GDB_JA_GDB_HW_PROGRAM_02},
 *       @llrref{LLRQ_GDB_JA_GDB_HW_PROGRAM_03},
 *       @llrref{LLRQ_GDB_JA_GDB_HW_PROGRAM_04},
 *       @llrref{LLRQ_GDB_JA_GDB_HW_PROGRAM_05}
 *       1. Set @p slot to the address of @p{hw_watchpoints[i]}.
 *       2. Call @p hw_slot_enabled() with the arguments @p slot and
 *          @p space_id, and store the result in @p on.
 *       3. Call @p hw_watchpoint_write() with the arguments @p i,
 *          @p{slot->addr & ~(uint64_t)7U} and @p{hw_watchpoint_control(slot)}
 *          if @p on is true, otherwise @p{0U}.
 *       4. Set @p enabled to @p{enabled || on}.
 *    6. If @p enabled is true: @llrref{LLRQ_GDB_JA_GDB_HW_PROGRAM_04}
 *       1. Call @p cpu_mdscr_set() with the argument @p{MDSCR_MDE}.
 *    7. Otherwise: @llrref{LLRQ_GDB_JA_GDB_HW_PROGRAM_05}
 *       1. Call @p cpu_mdscr_clear() with the argument @p{MDSCR_MDE}.
 *    8. Call @p isb(). @llrref{LLRQ_GDB_JA_GDB_HW_PROGRAM_04},
 *       @llrref{LLRQ_GDB_JA_GDB_HW_PROGRAM_05}
 *    9. Set @p hw_enabled to @p enabled.
 *       @llrref{LLRQ_GDB_JA_GDB_HW_PROGRAM_04},
 *       @llrref{LLRQ_GDB_JA_GDB_HW_PROGRAM_05}
 *    10. If @p was_masked is false: @llrref{LLRQ_GDB_JA_GDB_HW_PROGRAM_06}
 *        1. Call @p cpu_debug_unmask().
 *
 * @calls
 * - hw_any_used()
 * - cpu_debug_masked()
 * - cpu_debug_mask()
 * - hw_slot_enabled()
 * - hw_breakpoint_write()
 * - hw_breakpoint_control()
 * - hw_watchpoint_write()
 * - hw_watchpoint_control()
 * - cpu_mdscr_set()
 * - cpu_mdscr_clear()
 * - isb()
 * - cpu_debug_unmask()
 */
void ja_gdb_hw_program(jet_space_id space_id)
{
    // Whether some debug register is enabled.
    static pok_bool_t hw_enabled = FALSE;

    if (hw_enabled || hw_any_used())
    {
        pok_bool_t was_masked = cpu_debug_masked();
        pok_bool_t enabled = FALSE;

        cpu_debug_mask();

        for (uint32_t i = 0U; i < hw_breakpoints_n; i++)
        {
            const hw_slot_t* slot = &hw_breakpoints[i];
            pok_bool_t on = hw_slot_enabled(slot, space_id);

            hw_breakpoint_write(i, slot->addr,
                on ? hw_breakpoint_control(slot) : 0U);
            enabled = enabled || on;
        }

        for (uint32_t i = 0U; i < hw_watchpoints_n; i++)
        {
            const hw_slot_t* slot = &hw_watchpoints[i];
            pok_bool_t on = hw_slot_enabled(slot, space_id);

            hw_watchpoint_write(i, slot->addr & ~(uint64_t)7U,
                on ? hw_watchpoint_control(slot) : 0U);
            enabled = enabled || on;
        }

        if (enabled) {
            cpu_mdscr_set(MDSCR_MDE);
        } else {
            cpu_mdscr_clear(MDSCR_MDE);
        }
        isb();
        hw_enabled = enabled;

        if (!was_masked) {
            cpu_debug_unmask();
        }
    }
}

/**
 * @funcname ja_gdb_hw_enter
 *
 * @description
 * Called when the GDB server starts: nothing to do, it runs with debug
 * exceptions masked.
 *
 * @globals
 * None.
 *
 * @locals
 * None.
 *
 * @hlr
 * - @hlrid{HLRQ_GDB_ARM64_JA_GDB_HW_ENTER_01}: @p ja_gdb_hw_enter() shall leave
 *   the debug registers as they are when the GDB server runs, which it does
 *   with debug exceptions masked.
 *   @traced_from{SRQ_JET_DBG_005}
 *   @traces_to{LLRQ_GDB_ARM64_JA_GDB_HW_ENTER_01}
 *
 * @llr
 * - @llrid{LLRQ_GDB_ARM64_JA_GDB_HW_ENTER_01}: @p ja_gdb_hw_enter() shall
 *   return without reading or writing a register.
 *   @traced_from{HLRQ_GDB_ARM64_JA_GDB_HW_ENTER_01}
 *
 * @design
 * 1. Do nothing. @llrref{LLRQ_GDB_ARM64_JA_GDB_HW_ENTER_01}
 *
 * @calls
 * None.
 */
void ja_gdb_hw_enter(void)
{
    // The GDB server runs with debug exceptions masked.
}

/**
 * @funcname ja_gdb_hw_leave
 *
 * @description
 * Writes the debug registers for the current space when the system resumes.
 *
 * @globals
 * None.
 *
 * @locals
 * None.
 *
 * @hlr
 * - @hlrid{HLRQ_GDB_ARM64_JA_GDB_HW_LEAVE_01}: @p ja_gdb_hw_leave() shall put
 *   the breakpoints and watchpoints of the current space into the debug
 *   registers when the module resumes.
 *   @traced_from{SRQ_JET_DBG_005}
 *   @traces_to{LLRQ_GDB_ARM64_JA_GDB_HW_LEAVE_01}
 *
 * @llr
 * - @llrid{LLRQ_GDB_ARM64_JA_GDB_HW_LEAVE_01}: @p ja_gdb_hw_leave() shall call
 *   @p ja_gdb_hw_program() once with the result of @p ja_space_get_current().
 *   @traced_from{HLRQ_GDB_ARM64_JA_GDB_HW_LEAVE_01}
 *
 * @design
 * 1. Call @p ja_gdb_hw_program() with the argument @p ja_space_get_current().
 *    @llrref{LLRQ_GDB_ARM64_JA_GDB_HW_LEAVE_01}
 *
 * @calls
 * - ja_gdb_hw_program()
 * - ja_space_get_current()
 */
void ja_gdb_hw_leave(void)
{
    ja_gdb_hw_program(ja_space_get_current());
}

/**
 * @funcname hw_stop_reason
 *
 * @description
 * Returns the stop reason of a hardware breakpoint or watchpoint type.
 *
 * @params
 * @table
 * @row{type, ja_gdb_hw_type_e, [in] The type.}
 * @endtable
 *
 * @return The stop reason.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{reason, jet_gdb_stop_reason_e, The stop reason}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_GDB_ARM64_HW_STOP_REASON_01}: If @p type is an instruction
 *   breakpoint, @p hw_stop_reason() shall return
 *   @p{JET_GDB_STOP_HW_BREAKPOINT}.
 *   @traced_from{SRQ_JET_DBG_014}
 *   @traces_to{LLRQ_GDB_ARM64_HW_STOP_REASON_01}
 * - @hlrid{HLRQ_GDB_ARM64_HW_STOP_REASON_02}: If @p type is a write watchpoint,
 *   @p hw_stop_reason() shall return @p{JET_GDB_STOP_WATCH}.
 *   @traced_from{SRQ_JET_DBG_014}
 *   @traces_to{LLRQ_GDB_ARM64_HW_STOP_REASON_01}
 * - @hlrid{HLRQ_GDB_ARM64_HW_STOP_REASON_03}: If @p type is a read watchpoint,
 *   @p hw_stop_reason() shall return @p{JET_GDB_STOP_RWATCH}.
 *   @traced_from{SRQ_JET_DBG_014}
 *   @traces_to{LLRQ_GDB_ARM64_HW_STOP_REASON_01}
 * - @hlrid{HLRQ_GDB_ARM64_HW_STOP_REASON_04}: If @p type is an access
 *   watchpoint, @p hw_stop_reason() shall return @p{JET_GDB_STOP_AWATCH}.
 *   @traced_from{SRQ_JET_DBG_014}
 *   @traces_to{LLRQ_GDB_ARM64_HW_STOP_REASON_02}
 *
 * @llr
 * - @llrid{LLRQ_GDB_ARM64_HW_STOP_REASON_01}: If @p type is @p{JA_GDB_HW_EXEC},
 *   @p{JA_GDB_HW_WRITE} or @p{JA_GDB_HW_READ}, @p hw_stop_reason() shall return
 *   @p{JET_GDB_STOP_HW_BREAKPOINT}, @p{JET_GDB_STOP_WATCH} or
 *   @p{JET_GDB_STOP_RWATCH}, in this order.
 *   @traced_from{HLRQ_GDB_ARM64_HW_STOP_REASON_01,
 *     HLRQ_GDB_ARM64_HW_STOP_REASON_02, HLRQ_GDB_ARM64_HW_STOP_REASON_03}
 * - @llrid{LLRQ_GDB_ARM64_HW_STOP_REASON_02}: If @p type is none of
 *   @p{JA_GDB_HW_EXEC}, @p{JA_GDB_HW_WRITE} and @p{JA_GDB_HW_READ},
 *   @p hw_stop_reason() shall return @p{JET_GDB_STOP_AWATCH}.
 *   @traced_from{HLRQ_GDB_ARM64_HW_STOP_REASON_04}
 *
 * @design
 * 1. Depending on @p{type}: @llrref{LLRQ_GDB_ARM64_HW_STOP_REASON_01},
 *    @llrref{LLRQ_GDB_ARM64_HW_STOP_REASON_02}
 *    1. Case @p{JA_GDB_HW_EXEC}: @llrref{LLRQ_GDB_ARM64_HW_STOP_REASON_01}
 *       1. Set @p reason to @p{JET_GDB_STOP_HW_BREAKPOINT}.
 *       2. Leave the switch.
 *    2. Case @p{JA_GDB_HW_WRITE}: @llrref{LLRQ_GDB_ARM64_HW_STOP_REASON_01}
 *       1. Set @p reason to @p{JET_GDB_STOP_WATCH}.
 *       2. Leave the switch.
 *    3. Case @p{JA_GDB_HW_READ}: @llrref{LLRQ_GDB_ARM64_HW_STOP_REASON_01}
 *       1. Set @p reason to @p{JET_GDB_STOP_RWATCH}.
 *       2. Leave the switch.
 *    4. Otherwise (default): @llrref{LLRQ_GDB_ARM64_HW_STOP_REASON_02}
 *       1. Set @p reason to @p{JET_GDB_STOP_AWATCH}.
 *       2. Leave the switch.
 * 2. Return @p reason. @llrref{LLRQ_GDB_ARM64_HW_STOP_REASON_01},
 *    @llrref{LLRQ_GDB_ARM64_HW_STOP_REASON_02}
 *
 * @calls
 * None.
 */
static jet_gdb_stop_reason_e hw_stop_reason(ja_gdb_hw_type_e type)
{
    jet_gdb_stop_reason_e reason;

    switch (type)
    {
    case JA_GDB_HW_EXEC:  reason = JET_GDB_STOP_HW_BREAKPOINT; break;
    case JA_GDB_HW_WRITE: reason = JET_GDB_STOP_WATCH; break;
    case JA_GDB_HW_READ:  reason = JET_GDB_STOP_RWATCH; break;
    default:              reason = JET_GDB_STOP_AWATCH; break;
    }

    return reason;
}

/**
 * @funcname pok_trap_addr
 *
 * @description
 * Returns the address of pok_trap() (the brk of a GDB request).
 *
 * @return The address.
 *
 * @globals
 * None.
 *
 * @locals
 * None.
 *
 * @hlr
 * - @hlrid{HLRQ_GDB_ARM64_POK_TRAP_ADDR_01}: @p pok_trap_addr() shall give the
 *   address of the trap by which the GDB partition asks to stop the module.
 *   @traced_from{SRQ_JET_DBG_006}
 *   @traces_to{LLRQ_GDB_ARM64_POK_TRAP_ADDR_01}
 *
 * @llr
 * - @llrid{LLRQ_GDB_ARM64_POK_TRAP_ADDR_01}: @p pok_trap_addr() shall return
 *   the address of @p pok_trap().
 *   @traced_from{HLRQ_GDB_ARM64_POK_TRAP_ADDR_01}
 *
 * @design
 * 1. Return @p{(uintptr_t)&pok_trap}. @llrref{LLRQ_GDB_ARM64_POK_TRAP_ADDR_01}
 *
 * @calls
 * None.
 */
/*
 * MISRA C:2025 Rule 11.1 deviation: the address of pok_trap() is compared
 * with the address of the breakpoint as an integer.
 */
static uintptr_t pok_trap_addr(void)
{
    return (uintptr_t)&pok_trap;
}

/**
 * @funcname trap_space
 *
 * @description
 * Returns the space of the code that trapped.
 *
 * @params
 * @table
 * @row{from_user, pok_bool_t, [in] Whether it was user code.}
 * @endtable
 *
 * @return The current space, or 0 for the kernel.
 *
 * @globals
 * None.
 *
 * @locals
 * None.
 *
 * @hlr
 * - @hlrid{HLRQ_GDB_ARM64_TRAP_SPACE_01}: @p trap_space() shall give the memory
 *   space of the code that trapped: the current space for user code and 0 for
 *   the kernel.
 *   @traced_from{SRQ_JET_DBG_014}
 *   @traces_to{LLRQ_GDB_ARM64_TRAP_SPACE_01, LLRQ_GDB_ARM64_TRAP_SPACE_02}
 *
 * @llr
 * - @llrid{LLRQ_GDB_ARM64_TRAP_SPACE_01}: If @p from_user is true,
 *   @p trap_space() shall return the result of @p ja_space_get_current().
 *   @traced_from{HLRQ_GDB_ARM64_TRAP_SPACE_01}
 * - @llrid{LLRQ_GDB_ARM64_TRAP_SPACE_02}: If @p from_user is false,
 *   @p trap_space() shall return 0 without calling @p ja_space_get_current().
 *   @traced_from{HLRQ_GDB_ARM64_TRAP_SPACE_01}
 *
 * @design
 * 1. Return @p ja_space_get_current() if @p from_user is true, otherwise
 *    @p{0U}. @llrref{LLRQ_GDB_ARM64_TRAP_SPACE_01},
 *    @llrref{LLRQ_GDB_ARM64_TRAP_SPACE_02}
 *
 * @calls
 * - ja_space_get_current()
 */
static jet_space_id trap_space(pok_bool_t from_user)
{
    return from_user ? ja_space_get_current() : 0U;
}

/**
 * @funcname brk_trap
 *
 * @description
 * Handles the breakpoint instruction (ELR is at it): a request of the GDB
 * partition (pok_trap()), a GDB breakpoint, or the program's own breakpoint
 * (GDB goes on after it, as on x86).
 *
 * @params
 * @table
 * @row{frame, interrupt_frame *, [in,out] The exception frame.}
 * @row{from_user, pok_bool_t, [in] Whether it came from user space.}
 * @endtable
 *
 * @return TRUE if GDB handled it.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{handled, pok_bool_t, Whether GDB handled it}
 * @row{pc, uintptr_t, The address of the brk}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_GDB_BRK_TRAP_01}: @p brk_trap() shall handle the breakpoint
 *   instruction: a request of the GDB partition, a software breakpoint of the
 *   debugger, or a breakpoint of the program itself (the debugger going on
 *   after it); and tell whether the debugger handled it.
 *   @traced_from{SRQ_JET_DBG_014, SRQ_JET_DBG_006}
 *   @traces_to{LLRQ_GDB_BRK_TRAP_01, LLRQ_GDB_BRK_TRAP_02,
 *     LLRQ_GDB_BRK_TRAP_03, LLRQ_GDB_BRK_TRAP_04}
 *
 * @llr
 * - @llrid{LLRQ_GDB_BRK_TRAP_01}: If @p from_user is false and the address of
 *   the trap (@p elr of @p frame) is the result of @p pok_trap_addr(),
 *   @p brk_trap() shall add @p{JA_GDB_BREAKPOINT_SIZE} to @p elr of @p frame
 *   and return the result of @p jet_gdb_trap() for @p frame,
 *   @p{JET_GDB_STOP_REQUEST} and the address of the trap.
 *   @traced_from{HLRQ_GDB_BRK_TRAP_01}
 * - @llrid{LLRQ_GDB_BRK_TRAP_02}: If @p from_user is true or the address of the
 *   trap is not the result of @p pok_trap_addr(), and
 *   @p jet_gdb_is_breakpoint() returns true for the result of @p trap_space()
 *   for @p from_user and the address of the trap, @p brk_trap() shall return
 *   the result of @p jet_gdb_trap() for @p frame,
 *   @p{JET_GDB_STOP_SW_BREAKPOINT} and the address of the trap, leaving @p elr
 *   of @p frame as it is.
 *   @traced_from{HLRQ_GDB_BRK_TRAP_01}
 * - @llrid{LLRQ_GDB_BRK_TRAP_03}: If @p from_user is true or the address of the
 *   trap is not the result of @p pok_trap_addr(), and
 *   @p jet_gdb_is_breakpoint() returns false for the result of @p trap_space()
 *   for @p from_user and the address of the trap, @p brk_trap() shall add
 *   @p{JA_GDB_BREAKPOINT_SIZE} to @p elr of @p frame and return the result of
 *   @p jet_gdb_trap() for @p frame, @p{JET_GDB_STOP_TRAP} and the address of
 *   the trap.
 *   @traced_from{HLRQ_GDB_BRK_TRAP_01}
 * - @llrid{LLRQ_GDB_BRK_TRAP_04}: If and only if that @p jet_gdb_trap() for
 *   @p{JET_GDB_STOP_TRAP} returns false, @p brk_trap() shall set @p elr of
 *   @p frame back to the address of the trap.
 *   @traced_from{HLRQ_GDB_BRK_TRAP_01}
 *
 * @design
 * 1. Set @p pc to @p{frame->elr}. @llrref{LLRQ_GDB_BRK_TRAP_01},
 *    @llrref{LLRQ_GDB_BRK_TRAP_02}, @llrref{LLRQ_GDB_BRK_TRAP_03},
 *    @llrref{LLRQ_GDB_BRK_TRAP_04}
 * 2. If @p from_user is false and @p pc is equal to @p pok_trap_addr():
 *    @llrref{LLRQ_GDB_BRK_TRAP_01}
 *    1. Set @p{frame->elr} to @p{pc + JA_GDB_BREAKPOINT_SIZE}.
 *    2. Call @p jet_gdb_trap() with the arguments @p frame,
 *       @p{JET_GDB_STOP_REQUEST} and @p pc, and store the result in @p handled.
 * 3. Otherwise, if @p{jet_gdb_is_breakpoint(trap_space(from_user), pc)} is
 *    true: @llrref{LLRQ_GDB_BRK_TRAP_02}
 *    1. Call @p jet_gdb_trap() with the arguments @p frame,
 *       @p{JET_GDB_STOP_SW_BREAKPOINT} and @p pc, and store the result in
 *       @p handled.
 * 4. Otherwise: @llrref{LLRQ_GDB_BRK_TRAP_03}, @llrref{LLRQ_GDB_BRK_TRAP_04}
 *    1. Set @p{frame->elr} to @p{pc + JA_GDB_BREAKPOINT_SIZE}.
 *    2. Call @p jet_gdb_trap() with the arguments @p frame,
 *       @p{JET_GDB_STOP_TRAP} and @p pc, and store the result in @p handled.
 *    3. If @p handled is false: @llrref{LLRQ_GDB_BRK_TRAP_04}
 *       1. Set @p{frame->elr} to @p pc.
 * 5. Return @p handled. @llrref{LLRQ_GDB_BRK_TRAP_01},
 *    @llrref{LLRQ_GDB_BRK_TRAP_02}, @llrref{LLRQ_GDB_BRK_TRAP_03}
 *
 * @calls
 * - pok_trap_addr()
 * - jet_gdb_trap()
 * - jet_gdb_is_breakpoint()
 * - trap_space()
 */
static pok_bool_t brk_trap(interrupt_frame* frame, pok_bool_t from_user)
{
    uintptr_t pc = frame->elr;
    pok_bool_t handled;

    if (!from_user && (pc == pok_trap_addr()))
    {
        // Go on after the instruction.
        frame->elr = pc + JA_GDB_BREAKPOINT_SIZE;
        handled = jet_gdb_trap(frame, JET_GDB_STOP_REQUEST, pc);
    }
    else if (jet_gdb_is_breakpoint(trap_space(from_user), pc))
    {
        // GDB expects the PC at the breakpoint it has inserted.
        handled = jet_gdb_trap(frame, JET_GDB_STOP_SW_BREAKPOINT, pc);
    }
    else
    {
        // The program's own breakpoint: GDB can go on after it, as on x86.
        frame->elr = pc + JA_GDB_BREAKPOINT_SIZE;
        handled = jet_gdb_trap(frame, JET_GDB_STOP_TRAP, pc);
        if (!handled) {
            frame->elr = pc;
        }
    }

    return handled;
}

/**
 * @funcname step_trap
 *
 * @description
 * Handles the software step exception: the step is done.
 *
 * @params
 * @table
 * @row{frame, interrupt_frame *, [in,out] The exception frame.}
 * @endtable
 *
 * @return TRUE if GDB handled it.
 *
 * @globals
 * @table
 * @row{step_state, gdb_step_state_e, The state of the single step}
 * @endtable
 *
 * @locals
 * None.
 *
 * @hlr
 * - @hlrid{HLRQ_GDB_STEP_TRAP_01}: @p step_trap() shall end a single step at
 *   its exception and stop the module.
 *   @traced_from{SRQ_JET_DBG_006}
 *   @traces_to{LLRQ_GDB_STEP_TRAP_01}
 *
 * @llr
 * - @llrid{LLRQ_GDB_STEP_TRAP_01}: @p step_trap() shall set @p step_state to
 *   @p{STEP_NONE}, clear @p{SPSR_SS} in @p spsr of @p frame, and return the
 *   result of @p jet_gdb_trap() for @p frame, @p{JET_GDB_STOP_STEP} and @p elr
 *   of @p frame.
 *   @traced_from{HLRQ_GDB_STEP_TRAP_01}
 *
 * @design
 * 1. Set @p step_state to @p{STEP_NONE}. @llrref{LLRQ_GDB_STEP_TRAP_01}
 * 2. Keep only the bits @p{~SPSR_SS} of @p{frame->spsr}.
 *    @llrref{LLRQ_GDB_STEP_TRAP_01}
 * 3. Call @p jet_gdb_trap() with the arguments @p frame, @p{JET_GDB_STOP_STEP}
 *    and @p{frame->elr}, and return its result. @llrref{LLRQ_GDB_STEP_TRAP_01}
 *
 * @calls
 * - jet_gdb_trap()
 */
static pok_bool_t step_trap(interrupt_frame* frame)
{
    step_state = STEP_NONE;
    frame->spsr &= ~SPSR_SS;

    return jet_gdb_trap(frame, JET_GDB_STOP_STEP, frame->elr);
}

/**
 * @funcname breakpoint_trap
 *
 * @description
 * Handles a hardware breakpoint (the exception comes before the instruction):
 * one of the kernel or of the partition that trapped.
 *
 * @params
 * @table
 * @row{frame, interrupt_frame *, [in,out] The exception frame.}
 * @row{from_user, pok_bool_t, [in] Whether it came from user space.}
 * @endtable
 *
 * @return TRUE if GDB handled it.
 *
 * @globals
 * @table
 * @row{hw_breakpoints, hw_slot_t[6], The hardware breakpoints}
 * @row{hw_breakpoints_n, uint32_t, The number of breakpoint registers used}
 * @endtable
 *
 * @locals
 * @table
 * @row{handled, pok_bool_t, Whether GDB handled it}
 * @row{i, uint32_t, The index of a slot}
 * @row{slot, const hw_slot_t *, The slot}
 * @row{space_id, jet_space_id, The space of the code}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_GDB_ARM64_BREAKPOINT_TRAP_01}: @p breakpoint_trap() shall stop
 *   the module at a hardware breakpoint of the kernel or of the partition that
 *   trapped.
 *   @traced_from{SRQ_JET_DBG_014}
 *   @traces_to{LLRQ_GDB_ARM64_BREAKPOINT_TRAP_01,
 *     LLRQ_GDB_ARM64_BREAKPOINT_TRAP_02}
 * - @hlrid{HLRQ_GDB_ARM64_BREAKPOINT_TRAP_02}: If a hardware breakpoint of the
 *   kernel or of the partition that trapped is at the address of the trap and
 *   the debugger handles a stop there, @p breakpoint_trap() shall return
 *   @p{TRUE}.
 *   @traced_from{SRQ_JET_DBG_014}
 *   @traces_to{LLRQ_GDB_ARM64_BREAKPOINT_TRAP_01}
 * - @hlrid{HLRQ_GDB_ARM64_BREAKPOINT_TRAP_03}: If no hardware breakpoint of the
 *   kernel or of the partition that trapped is at the address of the trap, or
 *   the debugger handles none of the stops, @p breakpoint_trap() shall return
 *   @p{FALSE}.
 *   @traced_from{SRQ_JET_DBG_014}
 *   @traces_to{LLRQ_GDB_ARM64_BREAKPOINT_TRAP_01,
 *     LLRQ_GDB_ARM64_BREAKPOINT_TRAP_02}
 *
 * @llr
 * - @llrid{LLRQ_GDB_ARM64_BREAKPOINT_TRAP_01}: @p breakpoint_trap() shall call
 *   @p jet_gdb_trap() with @p frame, @p{JET_GDB_STOP_HW_BREAKPOINT} and @p addr
 *   for the elements of @p hw_breakpoints (the first @p hw_breakpoints_n, in
 *   their order) whose @p used is true, whose @p space_id is the result of
 *   @p trap_space() for @p from_user and whose @p addr is @p elr of @p frame,
 *   until a call returns true, and return the result of the last call.
 *   @traced_from{HLRQ_GDB_ARM64_BREAKPOINT_TRAP_01,
 *     HLRQ_GDB_ARM64_BREAKPOINT_TRAP_02, HLRQ_GDB_ARM64_BREAKPOINT_TRAP_03}
 * - @llrid{LLRQ_GDB_ARM64_BREAKPOINT_TRAP_02}: If every one of the first
 *   @p hw_breakpoints_n elements of @p hw_breakpoints has @p used false, or a
 *   @p space_id other than the result of @p trap_space(), or an @p addr other
 *   than @p elr of @p frame, @p breakpoint_trap() shall return @p{FALSE}
 *   without calling @p jet_gdb_trap().
 *   @traced_from{HLRQ_GDB_ARM64_BREAKPOINT_TRAP_01,
 *     HLRQ_GDB_ARM64_BREAKPOINT_TRAP_03}
 *
 * @design
 * 1. Call @p trap_space() with the argument @p from_user, and store the result
 *    in @p space_id. @llrref{LLRQ_GDB_ARM64_BREAKPOINT_TRAP_01},
 *    @llrref{LLRQ_GDB_ARM64_BREAKPOINT_TRAP_02}
 * 2. Set @p handled to @p{FALSE}. @llrref{LLRQ_GDB_ARM64_BREAKPOINT_TRAP_01},
 *    @llrref{LLRQ_GDB_ARM64_BREAKPOINT_TRAP_02}
 * 3. Set @p i to @p{0U}; then while @p i is less than @p hw_breakpoints_n and
 *    @p handled is false, repeat (after each pass: increment @p i):
 *    @llrref{LLRQ_GDB_ARM64_BREAKPOINT_TRAP_01},
 *    @llrref{LLRQ_GDB_ARM64_BREAKPOINT_TRAP_02}
 *    1. Set @p slot to the address of @p{hw_breakpoints[i]}.
 *    2. If @p{slot->used} is true and @p{slot->space_id} is equal to
 *       @p space_id and @p{slot->addr} is equal to @p{frame->elr}:
 *       @llrref{LLRQ_GDB_ARM64_BREAKPOINT_TRAP_01}
 *       1. Call @p jet_gdb_trap() with the arguments @p frame,
 *          @p{JET_GDB_STOP_HW_BREAKPOINT} and @p{slot->addr}, and store the
 *          result in @p handled.
 * 4. Return @p handled. @llrref{LLRQ_GDB_ARM64_BREAKPOINT_TRAP_01},
 *    @llrref{LLRQ_GDB_ARM64_BREAKPOINT_TRAP_02}
 *
 * @calls
 * - trap_space()
 * - jet_gdb_trap()
 */
static pok_bool_t breakpoint_trap(interrupt_frame* frame,
    pok_bool_t from_user)
{
    jet_space_id space_id = trap_space(from_user);
    pok_bool_t handled = FALSE;

    for (uint32_t i = 0U; (i < hw_breakpoints_n) && !handled; i++)
    {
        const hw_slot_t* slot = &hw_breakpoints[i];

        // A breakpoint of this context: of the kernel or of the partition.
        if (slot->used && (slot->space_id == space_id)
            && (slot->addr == frame->elr))
        {
            handled = jet_gdb_trap(frame, JET_GDB_STOP_HW_BREAKPOINT,
                slot->addr);
        }
    }

    return handled;
}

/**
 * @funcname distance
 *
 * @description
 * Returns the distance of an address from an area (0 if inside).
 *
 * @params
 * @table
 * @row{addr, uint64_t, [in] The address.}
 * @row{start, uint64_t, [in] The start of the area.}
 * @row{len, uint64_t, [in] Its length.}
 * @endtable
 *
 * @return The distance.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{result, uint64_t, The distance}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_GDB_DISTANCE_01}: If an address is inside an area,
 *   @p distance() shall return 0.
 *   @traced_from{SRQ_JET_DBG_014}
 *   @traces_to{LLRQ_GDB_DISTANCE_03}
 * - @hlrid{HLRQ_GDB_DISTANCE_02}: If an address is outside an area,
 *   @p distance() shall return its distance from the nearest byte of the area.
 *   @traced_from{SRQ_JET_DBG_014}
 *   @traces_to{LLRQ_GDB_DISTANCE_01, LLRQ_GDB_DISTANCE_02}
 *
 * @llr
 * - @llrid{LLRQ_GDB_DISTANCE_01}: If @p addr is less than @p{start},
 *   @p distance() shall return @p{start} minus @p addr.
 *   @traced_from{HLRQ_GDB_DISTANCE_02}
 * - @llrid{LLRQ_GDB_DISTANCE_02}: If @p addr is not less than @p{start} plus
 *   @p len, @p distance() shall return @p addr minus @p{start} minus @p len
 *   plus 1.
 *   @traced_from{HLRQ_GDB_DISTANCE_02}
 * - @llrid{LLRQ_GDB_DISTANCE_03}: If @p addr is not less than @p{start} and is
 *   less than @p{start} plus @p len, @p distance() shall return 0.
 *   @traced_from{HLRQ_GDB_DISTANCE_01}
 *
 * @design
 * 1. Set @p result to @p{0U}. @llrref{LLRQ_GDB_DISTANCE_03}
 * 2. If @p addr is less than @p{start}: @llrref{LLRQ_GDB_DISTANCE_01}
 *    1. Set @p result to @p{start - addr}.
 * 3. Otherwise, if @p addr is greater than or equal to @p{(start + len)}:
 *    @llrref{LLRQ_GDB_DISTANCE_02}, @llrref{LLRQ_GDB_DISTANCE_03}
 *    1. Set @p result to @p{addr - (start + len) + 1U}.
 *       @llrref{LLRQ_GDB_DISTANCE_02}
 * 4. Return @p result. @llrref{LLRQ_GDB_DISTANCE_01},
 *    @llrref{LLRQ_GDB_DISTANCE_02}, @llrref{LLRQ_GDB_DISTANCE_03}
 *
 * @calls
 * None.
 */
static uint64_t distance(uint64_t addr, uint64_t start, uint64_t len)
{
    uint64_t result = 0U;

    if (addr < start) {
        result = start - addr;
    } else if (addr >= (start + len)) {
        result = addr - (start + len) + 1U;
    } else {
        // Inside.
    }

    return result;
}

/**
 * @funcname watchpoint_trap
 *
 * @description
 * Handles a hardware watchpoint: the exception comes before the access, and the
 * processor doesn't tell which watchpoint has matched: it's the one which is
 * the closest to the address of the access.
 *
 * @params
 * @table
 * @row{frame, interrupt_frame *, [in,out] The exception frame.}
 * @row{from_user, pok_bool_t, [in] Whether it came from user space.}
 * @endtable
 *
 * @return TRUE if GDB handled it.
 *
 * @globals
 * @table
 * @row{hw_watchpoints, hw_slot_t[4], The hardware watchpoints}
 * @row{hw_watchpoints_n, uint32_t, The number of watchpoint registers used}
 * @endtable
 *
 * @locals
 * @table
 * @row{d, uint64_t, The slot's distance}
 * @row{fault_addr, uint64_t, The address of the access}
 * @row{found, const hw_slot_t *, The closest watchpoint}
 * @row{found_distance, uint64_t, Its distance}
 * @row{handled, pok_bool_t, Whether GDB handled it}
 * @row{i, uint32_t, The index of a slot}
 * @row{slot, const hw_slot_t *, The slot}
 * @row{space_id, jet_space_id, The space of the code}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_GDB_WATCHPOINT_TRAP_01}: @p watchpoint_trap() shall stop the
 *   module at a hardware watchpoint of the kernel or of the partition that
 *   trapped: the one closest to the address of the fault, as the processor does
 *   not tell which one matched.
 *   @traced_from{SRQ_JET_DBG_014}
 *   @traces_to{LLRQ_GDB_WATCHPOINT_TRAP_01, LLRQ_GDB_WATCHPOINT_TRAP_02}
 * - @hlrid{HLRQ_GDB_WATCHPOINT_TRAP_02}: If a hardware watchpoint of the kernel
 *   or of the partition that trapped is set and the debugger handles the stop
 *   at the one closest to the address of the fault, @p watchpoint_trap() shall
 *   return @p{TRUE}.
 *   @traced_from{SRQ_JET_DBG_014}
 *   @traces_to{LLRQ_GDB_WATCHPOINT_TRAP_01}
 * - @hlrid{HLRQ_GDB_WATCHPOINT_TRAP_03}: If no hardware watchpoint of the
 *   kernel or of the partition that trapped is set, or the debugger does not
 *   handle the stop, @p watchpoint_trap() shall return @p{FALSE}.
 *   @traced_from{SRQ_JET_DBG_014}
 *   @traces_to{LLRQ_GDB_WATCHPOINT_TRAP_01, LLRQ_GDB_WATCHPOINT_TRAP_02}
 *
 * @llr
 * - @llrid{LLRQ_GDB_WATCHPOINT_TRAP_01}: Among the first @p hw_watchpoints_n
 *   elements of @p hw_watchpoints whose @p used is true and whose @p space_id
 *   is the result of @p trap_space() for @p from_user, @p watchpoint_trap()
 *   shall take the one for which the result of @p distance() for FAR_EL1, its
 *   @p addr and its @p len is the smallest (the first one of them if several
 *   have that distance), and return the result of @p jet_gdb_trap() for
 *   @p frame, the result of @p hw_stop_reason() for its @p type and its
 *   @p addr.
 *   @traced_from{HLRQ_GDB_WATCHPOINT_TRAP_01, HLRQ_GDB_WATCHPOINT_TRAP_02,
 *     HLRQ_GDB_WATCHPOINT_TRAP_03}
 * - @llrid{LLRQ_GDB_WATCHPOINT_TRAP_02}: If every one of the first
 *   @p hw_watchpoints_n elements of @p hw_watchpoints has @p used false or a
 *   @p space_id other than the result of @p trap_space(), @p watchpoint_trap()
 *   shall return @p{FALSE} without calling @p jet_gdb_trap().
 *   @traced_from{HLRQ_GDB_WATCHPOINT_TRAP_01, HLRQ_GDB_WATCHPOINT_TRAP_03}
 *
 * @design
 * 1. Call @p trap_space() with the argument @p from_user, and store the result
 *    in @p space_id. @llrref{LLRQ_GDB_WATCHPOINT_TRAP_01},
 *    @llrref{LLRQ_GDB_WATCHPOINT_TRAP_02}
 * 2. Set @p fault_addr to @p{read_sysreg(far_el1)}.
 *    @llrref{LLRQ_GDB_WATCHPOINT_TRAP_01}, @llrref{LLRQ_GDB_WATCHPOINT_TRAP_02}
 * 3. Set @p found to @p NULL. @llrref{LLRQ_GDB_WATCHPOINT_TRAP_01},
 *    @llrref{LLRQ_GDB_WATCHPOINT_TRAP_02}
 * 4. Set @p found_distance to @p{0U}. @llrref{LLRQ_GDB_WATCHPOINT_TRAP_01},
 *    @llrref{LLRQ_GDB_WATCHPOINT_TRAP_02}
 * 5. Set @p handled to @p{FALSE}. @llrref{LLRQ_GDB_WATCHPOINT_TRAP_01},
 *    @llrref{LLRQ_GDB_WATCHPOINT_TRAP_02}
 * 6. Set @p i to @p{0U}; then while @p i is less than @p hw_watchpoints_n,
 *    repeat (after each pass: increment @p i):
 *    @llrref{LLRQ_GDB_WATCHPOINT_TRAP_01}, @llrref{LLRQ_GDB_WATCHPOINT_TRAP_02}
 *    1. Set @p slot to the address of @p{hw_watchpoints[i]}.
 *    2. If @p{slot->used} is true and @p{slot->space_id} is equal to
 *       @p{space_id}: @llrref{LLRQ_GDB_WATCHPOINT_TRAP_01}
 *       1. Call @p distance() with the arguments @p fault_addr, @p{slot->addr}
 *          and @p{slot->len}, and store the result in @p d.
 *       2. If @p found is NULL or @p d is less than @p{found_distance}:
 *          1. Set @p found to @p slot.
 *          2. Set @p found_distance to @p d.
 * 7. If @p found is not NULL: @llrref{LLRQ_GDB_WATCHPOINT_TRAP_01},
 *    @llrref{LLRQ_GDB_WATCHPOINT_TRAP_02}
 *    1. Call @p jet_gdb_trap() with the arguments @p frame,
 *       @p{hw_stop_reason(found->type)} and @p{found->addr}, and store the
 *       result in @p handled. @llrref{LLRQ_GDB_WATCHPOINT_TRAP_01}
 * 8. Return @p handled. @llrref{LLRQ_GDB_WATCHPOINT_TRAP_01},
 *    @llrref{LLRQ_GDB_WATCHPOINT_TRAP_02}
 *
 * @calls
 * - trap_space()
 * - distance()
 * - jet_gdb_trap()
 * - hw_stop_reason()
 */
static pok_bool_t watchpoint_trap(interrupt_frame* frame,
    pok_bool_t from_user)
{
    jet_space_id space_id = trap_space(from_user);
    uint64_t fault_addr = read_sysreg(far_el1);
    const hw_slot_t* found = NULL;
    uint64_t found_distance = 0U;
    pok_bool_t handled = FALSE;

    for (uint32_t i = 0U; i < hw_watchpoints_n; i++)
    {
        const hw_slot_t* slot = &hw_watchpoints[i];

        // A watchpoint of this context: of the kernel or of the partition.
        if (slot->used && (slot->space_id == space_id))
        {
            uint64_t d = distance(fault_addr, slot->addr, slot->len);

            if ((found == NULL) || (d < found_distance))
            {
                found = slot;
                found_distance = d;
            }
        }
    }

    if (found != NULL)
    {
        handled = jet_gdb_trap(frame, hw_stop_reason(found->type),
            found->addr);
    }

    return handled;
}

/**
 * @funcname ja_gdb_trap
 *
 * @description
 * Handles a debug exception (from the exception handlers): brk, a software
 * step, a hardware breakpoint or a watchpoint.
 *
 * @params
 * @table
 * @row{frame, interrupt_frame *, [in,out] The exception frame.}
 * @row{ec, uint32_t, [in] The exception class.}
 * @row{from_user, pok_bool_t, [in] Whether it came from user space.}
 * @endtable
 *
 * @return TRUE if GDB handled it.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{handled, pok_bool_t, Whether GDB handled it}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_GDB_ARM64_JA_GDB_TRAP_01}: If a debug exception is a breakpoint
 *   instruction, a software step, a hardware breakpoint or a watchpoint,
 *   @p ja_gdb_trap() shall handle it as such for the debugger.
 *   @traced_from{SRQ_JET_DBG_014, SRQ_JET_DBG_006}
 *   @traces_to{LLRQ_GDB_ARM64_JA_GDB_TRAP_01, LLRQ_GDB_ARM64_JA_GDB_TRAP_02,
 *     LLRQ_GDB_ARM64_JA_GDB_TRAP_03, LLRQ_GDB_ARM64_JA_GDB_TRAP_04}
 * - @hlrid{HLRQ_GDB_ARM64_JA_GDB_TRAP_02}: If the debugger handles the debug
 *   exception, @p ja_gdb_trap() shall return @p{TRUE}.
 *   @traced_from{SRQ_JET_DBG_014, SRQ_JET_DBG_006}
 *   @traces_to{LLRQ_GDB_ARM64_JA_GDB_TRAP_01, LLRQ_GDB_ARM64_JA_GDB_TRAP_02,
 *     LLRQ_GDB_ARM64_JA_GDB_TRAP_03, LLRQ_GDB_ARM64_JA_GDB_TRAP_04}
 * - @hlrid{HLRQ_GDB_ARM64_JA_GDB_TRAP_03}: If the debug exception is of another
 *   kind, or the debugger does not handle it, @p ja_gdb_trap() shall return
 *   @p{FALSE}.
 *   @traced_from{SRQ_JET_DBG_014, SRQ_JET_DBG_006}
 *   @traces_to{LLRQ_GDB_ARM64_JA_GDB_TRAP_01, LLRQ_GDB_ARM64_JA_GDB_TRAP_02,
 *     LLRQ_GDB_ARM64_JA_GDB_TRAP_03, LLRQ_GDB_ARM64_JA_GDB_TRAP_04,
 *     LLRQ_GDB_ARM64_JA_GDB_TRAP_05}
 *
 * @llr
 * - @llrid{LLRQ_GDB_ARM64_JA_GDB_TRAP_01}: If @p ec is @p{EC_BRK64},
 *   @p ja_gdb_trap() shall return the result of @p brk_trap() for @p frame and
 *   @p from_user.
 *   @traced_from{HLRQ_GDB_ARM64_JA_GDB_TRAP_01, HLRQ_GDB_ARM64_JA_GDB_TRAP_02,
 *     HLRQ_GDB_ARM64_JA_GDB_TRAP_03}
 * - @llrid{LLRQ_GDB_ARM64_JA_GDB_TRAP_02}: If @p ec is @p{EC_STEP_LOWER} or
 *   @p{EC_STEP_CUR}, @p ja_gdb_trap() shall return the result of @p step_trap()
 *   for @p frame.
 *   @traced_from{HLRQ_GDB_ARM64_JA_GDB_TRAP_01, HLRQ_GDB_ARM64_JA_GDB_TRAP_02,
 *     HLRQ_GDB_ARM64_JA_GDB_TRAP_03}
 * - @llrid{LLRQ_GDB_ARM64_JA_GDB_TRAP_03}: If @p ec is @p{EC_BREAKPOINT_LOWER}
 *   or @p{EC_BREAKPOINT_CUR}, @p ja_gdb_trap() shall return the result of
 *   @p breakpoint_trap() for @p frame and @p from_user.
 *   @traced_from{HLRQ_GDB_ARM64_JA_GDB_TRAP_01, HLRQ_GDB_ARM64_JA_GDB_TRAP_02,
 *     HLRQ_GDB_ARM64_JA_GDB_TRAP_03}
 * - @llrid{LLRQ_GDB_ARM64_JA_GDB_TRAP_04}: If @p ec is @p{EC_WATCHPOINT_LOWER}
 *   or @p{EC_WATCHPOINT_CUR}, @p ja_gdb_trap() shall return the result of
 *   @p watchpoint_trap() for @p frame and @p from_user.
 *   @traced_from{HLRQ_GDB_ARM64_JA_GDB_TRAP_01, HLRQ_GDB_ARM64_JA_GDB_TRAP_02,
 *     HLRQ_GDB_ARM64_JA_GDB_TRAP_03}
 * - @llrid{LLRQ_GDB_ARM64_JA_GDB_TRAP_05}: If @p ec is none of @p{EC_BRK64},
 *   @p{EC_STEP_LOWER}, @p{EC_STEP_CUR}, @p{EC_BREAKPOINT_LOWER},
 *   @p{EC_BREAKPOINT_CUR}, @p{EC_WATCHPOINT_LOWER} and @p{EC_WATCHPOINT_CUR},
 *   @p ja_gdb_trap() shall return @p{FALSE} without calling a trap function.
 *   @traced_from{HLRQ_GDB_ARM64_JA_GDB_TRAP_03}
 *
 * @design
 * 1. Depending on @p{ec}: @llrref{LLRQ_GDB_ARM64_JA_GDB_TRAP_01},
 *    @llrref{LLRQ_GDB_ARM64_JA_GDB_TRAP_02},
 *    @llrref{LLRQ_GDB_ARM64_JA_GDB_TRAP_03},
 *    @llrref{LLRQ_GDB_ARM64_JA_GDB_TRAP_04},
 *    @llrref{LLRQ_GDB_ARM64_JA_GDB_TRAP_05}
 *    1. Case @p{EC_BRK64}: @llrref{LLRQ_GDB_ARM64_JA_GDB_TRAP_01}
 *       1. Call @p brk_trap() with the arguments @p frame and @p from_user, and
 *          store the result in @p handled.
 *       2. Leave the switch.
 *    2. Case @p{EC_STEP_LOWER} or @p{EC_STEP_CUR}:
 *       @llrref{LLRQ_GDB_ARM64_JA_GDB_TRAP_02}
 *       1. Call @p step_trap() with the argument @p frame, and store the result
 *          in @p handled.
 *       2. Leave the switch.
 *    3. Case @p{EC_BREAKPOINT_LOWER} or @p{EC_BREAKPOINT_CUR}:
 *       @llrref{LLRQ_GDB_ARM64_JA_GDB_TRAP_03}
 *       1. Call @p breakpoint_trap() with the arguments @p frame and
 *          @p from_user, and store the result in @p handled.
 *       2. Leave the switch.
 *    4. Case @p{EC_WATCHPOINT_LOWER} or @p{EC_WATCHPOINT_CUR}:
 *       @llrref{LLRQ_GDB_ARM64_JA_GDB_TRAP_04}
 *       1. Call @p watchpoint_trap() with the arguments @p frame and
 *          @p from_user, and store the result in @p handled.
 *       2. Leave the switch.
 *    5. Otherwise (default): @llrref{LLRQ_GDB_ARM64_JA_GDB_TRAP_05}
 *       1. Set @p handled to @p{FALSE}.
 *       2. Leave the switch.
 * 2. Return @p handled. @llrref{LLRQ_GDB_ARM64_JA_GDB_TRAP_01},
 *    @llrref{LLRQ_GDB_ARM64_JA_GDB_TRAP_02},
 *    @llrref{LLRQ_GDB_ARM64_JA_GDB_TRAP_03},
 *    @llrref{LLRQ_GDB_ARM64_JA_GDB_TRAP_04},
 *    @llrref{LLRQ_GDB_ARM64_JA_GDB_TRAP_05}
 *
 * @calls
 * - brk_trap()
 * - step_trap()
 * - breakpoint_trap()
 * - watchpoint_trap()
 */
pok_bool_t ja_gdb_trap(interrupt_frame* frame, uint32_t ec,
    pok_bool_t from_user)
{
    pok_bool_t handled;

    switch (ec)
    {
    case EC_BRK64:
        handled = brk_trap(frame, from_user);
        break;
    case EC_STEP_LOWER:
    case EC_STEP_CUR:
        handled = step_trap(frame);
        break;
    case EC_BREAKPOINT_LOWER:
    case EC_BREAKPOINT_CUR:
        handled = breakpoint_trap(frame, from_user);
        break;
    case EC_WATCHPOINT_LOWER:
    case EC_WATCHPOINT_CUR:
        handled = watchpoint_trap(frame, from_user);
        break;
    default:
        handled = FALSE;
        break;
    }

    return handled;
}

#endif /* POK_NEEDS_GDB */
