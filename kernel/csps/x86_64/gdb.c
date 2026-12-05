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
 * Modified by Kirill Brazhnikov, 2026-11-04: ported from
 * kernel/arch/x86/gdb.c (removed with the 32-bit x86 port) to x86_64:
 * GDB's amd64 registers, including x87 and SSE ones from the FXSAVE area,
 * are read and written one at a time; breakpoint and debug exceptions
 * are passed to the GDB server (as kernel/arch/x86/interrupt.c did);
 * single-stepping and hardware breakpoints and watchpoints use the trap
 * flag and the debug registers; interrupts stay disabled for the stepped
 * instruction, so that no other thread runs before the step is done.
 *
 * Modified by Kirill Brazhnikov, 2026-11-08: Doxygen headers for the file
 * and its functions.
 *
 * Modified by Kirill Brazhnikov, 2026-11-13: the structures and enums are used
 * by their typedef names: interrupt_frame, ja_gdb_hw_type_t, jet_fp_store_t,
 * jet_gdb_stop_reason_t; the macros and the type are moved to
 * kernel/arch/x86_64/include/arch/gdb.h (hw_slot_t, the same on arm64:
 * kernel/include/asp/gdb.h); struct hw_slot is the typedef hw_slot_t.
 *
 * Modified by Kirill Brazhnikov, 2026-11-14: the enum types are named with _e:
 * ja_gdb_hw_type_e (was ja_gdb_hw_type_t), jet_gdb_stop_reason_e (was
 * jet_gdb_stop_reason_t).
 *
 * Modified by Kirill Brazhnikov, 2026-11-15: moved from
 * kernel/arch/x86_64/gdb.c (the CPU support packages are in kernel/csps); the
 * comments name the new paths.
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
 * Architecture part of the GDB server (kernel/debug/gdbserver.c) on x86_64:
 * GDB's registers (the interrupt frame and the FXSAVE area), single steps
 * (the trap flag), hardware breakpoints and watchpoints (the debug
 * registers) and the int3 and debug exceptions.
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

/*
 * MISRA C:2025 Dir 1.2 and Dir 4.3 deviation (the cpu_*() functions):
 * the debug registers are accessed with GNU inline assembly, each access
 * isolated in a small function.
 */

/* The breakpoint instruction: int3. */
const uint8_t ja_gdb_breakpoint_insn[JA_GDB_BREAKPOINT_SIZE] = { 0xCCU };

/**
 * @funcname cpu_read_dr6
 *
 * @description
 * Reads DR6, the debug status register.
 *
 * @return DR6.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{value, uint64_t, DR6}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_GDB_CPU_READ_DR6_01}: @p cpu_read_dr6() shall give the debug
 *   status register.
 *   @traced_from{SRQ_JET_DBG_014}
 *   @traces_to{LLRQ_GDB_CPU_READ_DR6_01}
 *
 * @llr
 * - @llrid{LLRQ_GDB_CPU_READ_DR6_01}: @p cpu_read_dr6() shall return the value
 *   of DR6.
 *   @traced_from{HLRQ_GDB_CPU_READ_DR6_01}
 *
 * @design
 * 1. Execute the assembly code @p{mov %%%dr6, %0}.
 *    @llrref{LLRQ_GDB_CPU_READ_DR6_01}
 * 2. Return @p value. @llrref{LLRQ_GDB_CPU_READ_DR6_01}
 *
 * @calls
 * None.
 */
static uint64_t cpu_read_dr6(void)
{
    uint64_t value;

    asm volatile ("mov %%dr6, %0" : "=r" (value));
    return value;
}

/**
 * @funcname cpu_write_dr6
 *
 * @description
 * Writes DR6, the debug status register.
 *
 * @params
 * @table
 * @row{value, uint64_t, [in] The value.}
 * @endtable
 *
 * @globals
 * None.
 *
 * @locals
 * None.
 *
 * @hlr
 * - @hlrid{HLRQ_GDB_CPU_WRITE_DR6_01}: @p cpu_write_dr6() shall set the debug
 *   status register.
 *   @traced_from{SRQ_JET_DBG_014}
 *   @traces_to{LLRQ_GDB_CPU_WRITE_DR6_01}
 *
 * @llr
 * - @llrid{LLRQ_GDB_CPU_WRITE_DR6_01}: @p cpu_write_dr6() shall write @p value
 *   to DR6.
 *   @traced_from{HLRQ_GDB_CPU_WRITE_DR6_01}
 *
 * @design
 * 1. Execute the assembly code @p{mov %0, %%%dr6}.
 *    @llrref{LLRQ_GDB_CPU_WRITE_DR6_01}
 *
 * @calls
 * None.
 */
static void cpu_write_dr6(uint64_t value)
{
    asm volatile ("mov %0, %%dr6" : : "r" (value));
}

/**
 * @funcname cpu_write_dr7
 *
 * @description
 * Writes DR7, the debug control register.
 *
 * @params
 * @table
 * @row{value, uint64_t, [in] The value.}
 * @endtable
 *
 * @globals
 * None.
 *
 * @locals
 * None.
 *
 * @hlr
 * - @hlrid{HLRQ_GDB_CPU_WRITE_DR7_01}: @p cpu_write_dr7() shall set the debug
 *   control register.
 *   @traced_from{SRQ_JET_DBG_005}
 *   @traces_to{LLRQ_GDB_CPU_WRITE_DR7_01}
 *
 * @llr
 * - @llrid{LLRQ_GDB_CPU_WRITE_DR7_01}: @p cpu_write_dr7() shall write @p value
 *   to DR7.
 *   @traced_from{HLRQ_GDB_CPU_WRITE_DR7_01}
 *
 * @design
 * 1. Execute the assembly code @p{mov %0, %%%dr7}.
 *    @llrref{LLRQ_GDB_CPU_WRITE_DR7_01}
 *
 * @calls
 * None.
 */
static void cpu_write_dr7(uint64_t value)
{
    asm volatile ("mov %0, %%dr7" : : "r" (value));
}

/**
 * @funcname cpu_write_dr_addr
 *
 * @description
 * Writes a debug address register DR0-DR3.
 *
 * @params
 * @table
 * @row{index, uint32_t, [in] The register's number (0-3).}
 * @row{value, uint64_t, [in] The address.}
 * @endtable
 *
 * @globals
 * None.
 *
 * @locals
 * None.
 *
 * @hlr
 * - @hlrid{HLRQ_GDB_CPU_WRITE_DR_ADDR_01}: @p cpu_write_dr_addr() shall set one
 *   of the four debug address registers.
 *   @traced_from{SRQ_JET_DBG_005}
 *   @traces_to{LLRQ_GDB_CPU_WRITE_DR_ADDR_01, LLRQ_GDB_CPU_WRITE_DR_ADDR_02}
 *
 * @llr
 * - @llrid{LLRQ_GDB_CPU_WRITE_DR_ADDR_01}: If @p index is 0, 1, 2 or 3,
 *   @p cpu_write_dr_addr() shall write @p value to DR0, DR1, DR2 or DR3, in
 *   this order.
 *   @traced_from{HLRQ_GDB_CPU_WRITE_DR_ADDR_01}
 * - @llrid{LLRQ_GDB_CPU_WRITE_DR_ADDR_02}: If @p index is greater than 3,
 *   @p cpu_write_dr_addr() shall write no register.
 *   @traced_from{HLRQ_GDB_CPU_WRITE_DR_ADDR_01}
 *
 * @design
 * 1. Depending on @p{index}: @llrref{LLRQ_GDB_CPU_WRITE_DR_ADDR_01},
 *    @llrref{LLRQ_GDB_CPU_WRITE_DR_ADDR_02}
 *    1. Case @p{0U}: @llrref{LLRQ_GDB_CPU_WRITE_DR_ADDR_01}
 *       1. Execute the assembly code @p{mov %0, %%%dr0}.
 *       2. Leave the switch.
 *    2. Case @p{1U}: @llrref{LLRQ_GDB_CPU_WRITE_DR_ADDR_01}
 *       1. Execute the assembly code @p{mov %0, %%%dr1}.
 *       2. Leave the switch.
 *    3. Case @p{2U}: @llrref{LLRQ_GDB_CPU_WRITE_DR_ADDR_01}
 *       1. Execute the assembly code @p{mov %0, %%%dr2}.
 *       2. Leave the switch.
 *    4. Case @p{3U}: @llrref{LLRQ_GDB_CPU_WRITE_DR_ADDR_01}
 *       1. Execute the assembly code @p{mov %0, %%%dr3}.
 *       2. Leave the switch.
 *    5. Otherwise (default): @llrref{LLRQ_GDB_CPU_WRITE_DR_ADDR_02}
 *       1. Leave the switch.
 *
 * @calls
 * None.
 */
static void cpu_write_dr_addr(uint32_t index, uint64_t value)
{
    switch (index)
    {
    case 0U:
        asm volatile ("mov %0, %%dr0" : : "r" (value));
        break;
    case 1U:
        asm volatile ("mov %0, %%dr1" : : "r" (value));
        break;
    case 2U:
        asm volatile ("mov %0, %%dr2" : : "r" (value));
        break;
    case 3U:
        asm volatile ("mov %0, %%dr3" : : "r" (value));
        break;
    default:
        // There are only 4 address registers.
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
 * - @hlrid{HLRQ_GDB_X86_64_PUT_LE_01}: @p put_le() shall store the low bytes of
 *   a value in little-endian order, the order of the registers in the protocol.
 *   @traced_from{SRQ_JET_DBG_004}
 *   @traces_to{LLRQ_GDB_X86_64_PUT_LE_01}
 *
 * @llr
 * - @llrid{LLRQ_GDB_X86_64_PUT_LE_01}: @p put_le() shall store the bits
 *   @p{8 * i + 7} to @p{8 * i} of @p value at @p{out[i]}, for each @p i less
 *   than @p size.
 *   @traced_from{HLRQ_GDB_X86_64_PUT_LE_01}
 *
 * @design
 * 1. Set @p i to @p{0U}; then while @p i is less than @p size, repeat (after
 *    each pass: increment @p i): @llrref{LLRQ_GDB_X86_64_PUT_LE_01}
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
 * - @hlrid{HLRQ_GDB_X86_64_GET_LE_01}: @p get_le() shall give the value of
 *   bytes in little-endian order.
 *   @traced_from{SRQ_JET_DBG_004}
 *   @traces_to{LLRQ_GDB_X86_64_GET_LE_01}
 *
 * @llr
 * - @llrid{LLRQ_GDB_X86_64_GET_LE_01}: @p get_le() shall return the value whose
 *   bits @p{8 * i + 7} to @p{8 * i} are @p{in[offset + i]}, for each @p i less
 *   than @p size, and whose other bits are 0.
 *   @traced_from{HLRQ_GDB_X86_64_GET_LE_01}
 *
 * @design
 * 1. Set @p value to @p{0U}. @llrref{LLRQ_GDB_X86_64_GET_LE_01}
 * 2. Set @p i to @p{0U}; then while @p i is less than @p size, repeat (after
 *    each pass: increment @p i): @llrref{LLRQ_GDB_X86_64_GET_LE_01}
 *    1. Set the bits @p{(uint64_t)in[offset + i] << (8U * i)} in @p value.
 * 3. Return @p value. @llrref{LLRQ_GDB_X86_64_GET_LE_01}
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
 * Returns the size of a GDB register: 8 for the integer registers and rip, 4
 * for eflags, the segment and x87 control registers and mxcsr, 10 for st0-st7,
 * 16 for xmm0-xmm15.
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
 * - @hlrid{HLRQ_GDB_X86_64_JA_GDB_REGISTER_SIZE_01}: If @p regno is an integer
 *   register or RIP, @p ja_gdb_register_size() shall return 8.
 *   @traced_from{SRQ_JET_DBG_004}
 *   @traces_to{LLRQ_GDB_X86_64_JA_GDB_REGISTER_SIZE_01}
 * - @hlrid{HLRQ_GDB_X86_64_JA_GDB_REGISTER_SIZE_02}: If @p regno is EFLAGS, a
 *   segment register, an x87 control register or MXCSR,
 *   @p ja_gdb_register_size() shall return 4.
 *   @traced_from{SRQ_JET_DBG_004}
 *   @traces_to{LLRQ_GDB_X86_64_JA_GDB_REGISTER_SIZE_02,
 *     LLRQ_GDB_X86_64_JA_GDB_REGISTER_SIZE_04,
 *     LLRQ_GDB_X86_64_JA_GDB_REGISTER_SIZE_06}
 * - @hlrid{HLRQ_GDB_X86_64_JA_GDB_REGISTER_SIZE_03}: If @p regno is one of ST0
 *   to ST7, @p ja_gdb_register_size() shall return 10.
 *   @traced_from{SRQ_JET_DBG_004}
 *   @traces_to{LLRQ_GDB_X86_64_JA_GDB_REGISTER_SIZE_03}
 * - @hlrid{HLRQ_GDB_X86_64_JA_GDB_REGISTER_SIZE_04}: If @p regno is one of XMM0
 *   to XMM15, @p ja_gdb_register_size() shall return 16.
 *   @traced_from{SRQ_JET_DBG_004}
 *   @traces_to{LLRQ_GDB_X86_64_JA_GDB_REGISTER_SIZE_05}
 * - @hlrid{HLRQ_GDB_X86_64_JA_GDB_REGISTER_SIZE_05}: If @p regno is no register
 *   that the debugger knows, @p ja_gdb_register_size() shall return 0.
 *   @traced_from{SRQ_JET_DBG_004}
 *   @traces_to{LLRQ_GDB_X86_64_JA_GDB_REGISTER_SIZE_07}
 *
 * @llr
 * - @llrid{LLRQ_GDB_X86_64_JA_GDB_REGISTER_SIZE_01}: If @p regno is not greater
 *   than @p{REG_RIP}, @p ja_gdb_register_size() shall return 8.
 *   @traced_from{HLRQ_GDB_X86_64_JA_GDB_REGISTER_SIZE_01}
 * - @llrid{LLRQ_GDB_X86_64_JA_GDB_REGISTER_SIZE_02}: If @p regno is greater
 *   than @p{REG_RIP} and less than @p{REG_ST0}, @p ja_gdb_register_size() shall
 *   return 4.
 *   @traced_from{HLRQ_GDB_X86_64_JA_GDB_REGISTER_SIZE_02}
 * - @llrid{LLRQ_GDB_X86_64_JA_GDB_REGISTER_SIZE_03}: If @p regno is not less
 *   than @p{REG_ST0} and is less than @p{REG_FCTRL}, @p ja_gdb_register_size()
 *   shall return @p{ST_SIZE}.
 *   @traced_from{HLRQ_GDB_X86_64_JA_GDB_REGISTER_SIZE_03}
 * - @llrid{LLRQ_GDB_X86_64_JA_GDB_REGISTER_SIZE_04}: If @p regno is not less
 *   than @p{REG_FCTRL} and is less than @p{REG_XMM0}, @p ja_gdb_register_size()
 *   shall return 4.
 *   @traced_from{HLRQ_GDB_X86_64_JA_GDB_REGISTER_SIZE_02}
 * - @llrid{LLRQ_GDB_X86_64_JA_GDB_REGISTER_SIZE_05}: If @p regno is not less
 *   than @p{REG_XMM0} and is less than @p{REG_MXCSR}, @p ja_gdb_register_size()
 *   shall return 16.
 *   @traced_from{HLRQ_GDB_X86_64_JA_GDB_REGISTER_SIZE_04}
 * - @llrid{LLRQ_GDB_X86_64_JA_GDB_REGISTER_SIZE_06}: If @p regno is
 *   @p{REG_MXCSR}, @p ja_gdb_register_size() shall return 4.
 *   @traced_from{HLRQ_GDB_X86_64_JA_GDB_REGISTER_SIZE_02}
 * - @llrid{LLRQ_GDB_X86_64_JA_GDB_REGISTER_SIZE_07}: If @p regno is greater
 *   than @p{REG_MXCSR}, @p ja_gdb_register_size() shall return 0.
 *   @traced_from{HLRQ_GDB_X86_64_JA_GDB_REGISTER_SIZE_05}
 *
 * @design
 * 1. If @p regno is less than or equal to @p{REG_RIP}:
 *    @llrref{LLRQ_GDB_X86_64_JA_GDB_REGISTER_SIZE_01}
 *    1. Set @p size to @p{8U}.
 * 2. Otherwise, if @p regno is less than @p{REG_ST0}:
 *    @llrref{LLRQ_GDB_X86_64_JA_GDB_REGISTER_SIZE_02}
 *    1. Set @p size to @p{4U}.
 * 3. Otherwise, if @p regno is less than @p{REG_FCTRL}:
 *    @llrref{LLRQ_GDB_X86_64_JA_GDB_REGISTER_SIZE_03}
 *    1. Set @p size to @p{ST_SIZE}.
 * 4. Otherwise, if @p regno is less than @p{REG_XMM0}:
 *    @llrref{LLRQ_GDB_X86_64_JA_GDB_REGISTER_SIZE_04}
 *    1. Set @p size to @p{4U}.
 * 5. Otherwise, if @p regno is less than @p{REG_MXCSR}:
 *    @llrref{LLRQ_GDB_X86_64_JA_GDB_REGISTER_SIZE_05}
 *    1. Set @p size to @p{16U}.
 * 6. Otherwise, if @p regno is equal to @p{REG_MXCSR}:
 *    @llrref{LLRQ_GDB_X86_64_JA_GDB_REGISTER_SIZE_06}
 *    1. Set @p size to @p{4U}.
 * 7. Otherwise: @llrref{LLRQ_GDB_X86_64_JA_GDB_REGISTER_SIZE_07}
 *    1. Set @p size to @p{0U}.
 * 8. Return @p size. @llrref{LLRQ_GDB_X86_64_JA_GDB_REGISTER_SIZE_01},
 *    @llrref{LLRQ_GDB_X86_64_JA_GDB_REGISTER_SIZE_02},
 *    @llrref{LLRQ_GDB_X86_64_JA_GDB_REGISTER_SIZE_03},
 *    @llrref{LLRQ_GDB_X86_64_JA_GDB_REGISTER_SIZE_04},
 *    @llrref{LLRQ_GDB_X86_64_JA_GDB_REGISTER_SIZE_05},
 *    @llrref{LLRQ_GDB_X86_64_JA_GDB_REGISTER_SIZE_06},
 *    @llrref{LLRQ_GDB_X86_64_JA_GDB_REGISTER_SIZE_07}
 *
 * @calls
 * None.
 */
size_t ja_gdb_register_size(uint32_t regno)
{
    size_t size;

    if (regno <= REG_RIP) {
        size = 8U;
    } else if (regno < REG_ST0) {
        size = 4U;
    } else if (regno < REG_FCTRL) {
        size = ST_SIZE;
    } else if (regno < REG_XMM0) {
        size = 4U;
    } else if (regno < REG_MXCSR) {
        size = 16U;
    } else if (regno == REG_MXCSR) {
        size = 4U;
    } else {
        size = 0U;
    }

    return size;
}

/**
 * @funcname frame_register_get
 *
 * @description
 * Returns an integer register (up to ss) of an interrupt frame.
 *
 * @params
 * @table
 * @row{frame, const interrupt_frame *, [in] The frame.}
 * @row{regno, uint32_t, [in] GDB's number of the register.}
 * @endtable
 *
 * @return The value (0 for no such register).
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
 * - @hlrid{HLRQ_GDB_X86_64_FRAME_REGISTER_GET_01}: If @p regno is an integer
 *   register up to SS, @p frame_register_get() shall return its value in the
 *   interrupt frame.
 *   @traced_from{SRQ_JET_DBG_004}
 *   @traces_to{LLRQ_GDB_X86_64_FRAME_REGISTER_GET_01}
 * - @hlrid{HLRQ_GDB_X86_64_FRAME_REGISTER_GET_02}: If @p regno is above SS,
 *   @p frame_register_get() shall return 0.
 *   @traced_from{SRQ_JET_DBG_004}
 *   @traces_to{LLRQ_GDB_X86_64_FRAME_REGISTER_GET_02}
 *
 * @llr
 * - @llrid{LLRQ_GDB_X86_64_FRAME_REGISTER_GET_01}: If @p regno is from 0 to 19,
 *   @p frame_register_get() shall return @p rax, @p rbx, @p rcx, @p rdx,
 *   @p rsi, @p rdi, @p rbp, @p rsp, @p r8, @p r9, @p r10, @p r11, @p r12,
 *   @p r13, @p r14, @p r15, @p rip, @p rflags, @p cs or @p ss of @p frame, in
 *   this order.
 *   @traced_from{HLRQ_GDB_X86_64_FRAME_REGISTER_GET_01}
 * - @llrid{LLRQ_GDB_X86_64_FRAME_REGISTER_GET_02}: If @p regno is greater than
 *   19, @p frame_register_get() shall return 0.
 *   @traced_from{HLRQ_GDB_X86_64_FRAME_REGISTER_GET_02}
 *
 * @design
 * 1. Depending on @p{regno}: @llrref{LLRQ_GDB_X86_64_FRAME_REGISTER_GET_01},
 *    @llrref{LLRQ_GDB_X86_64_FRAME_REGISTER_GET_02}
 *    1. Case @p{0U}: @llrref{LLRQ_GDB_X86_64_FRAME_REGISTER_GET_01}
 *       1. Set @p value to @p{frame->rax}.
 *       2. Leave the switch.
 *    2. Case @p{1U}: @llrref{LLRQ_GDB_X86_64_FRAME_REGISTER_GET_01}
 *       1. Set @p value to @p{frame->rbx}.
 *       2. Leave the switch.
 *    3. Case @p{2U}: @llrref{LLRQ_GDB_X86_64_FRAME_REGISTER_GET_01}
 *       1. Set @p value to @p{frame->rcx}.
 *       2. Leave the switch.
 *    4. Case @p{3U}: @llrref{LLRQ_GDB_X86_64_FRAME_REGISTER_GET_01}
 *       1. Set @p value to @p{frame->rdx}.
 *       2. Leave the switch.
 *    5. Case @p{4U}: @llrref{LLRQ_GDB_X86_64_FRAME_REGISTER_GET_01}
 *       1. Set @p value to @p{frame->rsi}.
 *       2. Leave the switch.
 *    6. Case @p{5U}: @llrref{LLRQ_GDB_X86_64_FRAME_REGISTER_GET_01}
 *       1. Set @p value to @p{frame->rdi}.
 *       2. Leave the switch.
 *    7. Case @p{6U}: @llrref{LLRQ_GDB_X86_64_FRAME_REGISTER_GET_01}
 *       1. Set @p value to @p{frame->rbp}.
 *       2. Leave the switch.
 *    8. Case @p{7U}: @llrref{LLRQ_GDB_X86_64_FRAME_REGISTER_GET_01}
 *       1. Set @p value to @p{frame->rsp}.
 *       2. Leave the switch.
 *    9. Case @p{8U}: @llrref{LLRQ_GDB_X86_64_FRAME_REGISTER_GET_01}
 *       1. Set @p value to @p{frame->r8}.
 *       2. Leave the switch.
 *    10. Case @p{9U}: @llrref{LLRQ_GDB_X86_64_FRAME_REGISTER_GET_01}
 *        1. Set @p value to @p{frame->r9}.
 *        2. Leave the switch.
 *    11. Case @p{10U}: @llrref{LLRQ_GDB_X86_64_FRAME_REGISTER_GET_01}
 *        1. Set @p value to @p{frame->r10}.
 *        2. Leave the switch.
 *    12. Case @p{11U}: @llrref{LLRQ_GDB_X86_64_FRAME_REGISTER_GET_01}
 *        1. Set @p value to @p{frame->r11}.
 *        2. Leave the switch.
 *    13. Case @p{12U}: @llrref{LLRQ_GDB_X86_64_FRAME_REGISTER_GET_01}
 *        1. Set @p value to @p{frame->r12}.
 *        2. Leave the switch.
 *    14. Case @p{13U}: @llrref{LLRQ_GDB_X86_64_FRAME_REGISTER_GET_01}
 *        1. Set @p value to @p{frame->r13}.
 *        2. Leave the switch.
 *    15. Case @p{14U}: @llrref{LLRQ_GDB_X86_64_FRAME_REGISTER_GET_01}
 *        1. Set @p value to @p{frame->r14}.
 *        2. Leave the switch.
 *    16. Case @p{15U}: @llrref{LLRQ_GDB_X86_64_FRAME_REGISTER_GET_01}
 *        1. Set @p value to @p{frame->r15}.
 *        2. Leave the switch.
 *    17. Case @p{16U}: @llrref{LLRQ_GDB_X86_64_FRAME_REGISTER_GET_01}
 *        1. Set @p value to @p{frame->rip}.
 *        2. Leave the switch.
 *    18. Case @p{17U}: @llrref{LLRQ_GDB_X86_64_FRAME_REGISTER_GET_01}
 *        1. Set @p value to @p{frame->rflags}.
 *        2. Leave the switch.
 *    19. Case @p{18U}: @llrref{LLRQ_GDB_X86_64_FRAME_REGISTER_GET_01}
 *        1. Set @p value to @p{frame->cs}.
 *        2. Leave the switch.
 *    20. Case @p{19U}: @llrref{LLRQ_GDB_X86_64_FRAME_REGISTER_GET_01}
 *        1. Set @p value to @p{frame->ss}.
 *        2. Leave the switch.
 *    21. Otherwise (default): @llrref{LLRQ_GDB_X86_64_FRAME_REGISTER_GET_02}
 *        1. Set @p value to @p{0U}.
 *        2. Leave the switch.
 * 2. Return @p value. @llrref{LLRQ_GDB_X86_64_FRAME_REGISTER_GET_01},
 *    @llrref{LLRQ_GDB_X86_64_FRAME_REGISTER_GET_02}
 *
 * @calls
 * None.
 */
static uint64_t frame_register_get(const interrupt_frame* frame,
    uint32_t regno)
{
    uint64_t value;

    switch (regno)
    {
    case 0U:  value = frame->rax; break;
    case 1U:  value = frame->rbx; break;
    case 2U:  value = frame->rcx; break;
    case 3U:  value = frame->rdx; break;
    case 4U:  value = frame->rsi; break;
    case 5U:  value = frame->rdi; break;
    case 6U:  value = frame->rbp; break;
    case 7U:  value = frame->rsp; break;
    case 8U:  value = frame->r8; break;
    case 9U:  value = frame->r9; break;
    case 10U: value = frame->r10; break;
    case 11U: value = frame->r11; break;
    case 12U: value = frame->r12; break;
    case 13U: value = frame->r13; break;
    case 14U: value = frame->r14; break;
    case 15U: value = frame->r15; break;
    case 16U: value = frame->rip; break;
    case 17U: value = frame->rflags; break;
    case 18U: value = frame->cs; break;
    case 19U: value = frame->ss; break;
    default:  value = 0U; break;
    }

    return value;
}

/**
 * @funcname frame_register_set
 *
 * @description
 * Sets an integer register (up to eflags) of an interrupt frame. Only the
 * status flags of eflags are changed; segment registers never are.
 *
 * @params
 * @table
 * @row{frame, interrupt_frame *, [out] The frame.}
 * @row{regno, uint32_t, [in] GDB's number of the register.}
 * @row{value, uint64_t, [in] The value.}
 * @endtable
 *
 * @globals
 * None.
 *
 * @locals
 * None.
 *
 * @hlr
 * - @hlrid{HLRQ_GDB_X86_64_FRAME_REGISTER_SET_01}: @p frame_register_set()
 *   shall set an integer register, up to EFLAGS, in an interrupt frame,
 *   changing only the flags that the debugger may change and never a segment
 *   register.
 *   @traced_from{SRQ_JET_DBG_004}
 *   @traces_to{LLRQ_GDB_X86_64_FRAME_REGISTER_SET_01,
 *     LLRQ_GDB_X86_64_FRAME_REGISTER_SET_02,
 *     LLRQ_GDB_X86_64_FRAME_REGISTER_SET_03}
 *
 * @llr
 * - @llrid{LLRQ_GDB_X86_64_FRAME_REGISTER_SET_01}: If @p regno is from 0 to 16,
 *   @p frame_register_set() shall set @p rax, @p rbx, @p rcx, @p rdx, @p rsi,
 *   @p rdi, @p rbp, @p rsp, @p r8, @p r9, @p r10, @p r11, @p r12, @p r13,
 *   @p r14, @p r15 or @p rip of @p frame, in this order, to @p value.
 *   @traced_from{HLRQ_GDB_X86_64_FRAME_REGISTER_SET_01}
 * - @llrid{LLRQ_GDB_X86_64_FRAME_REGISTER_SET_02}: If @p regno is 17,
 *   @p frame_register_set() shall set the bits @p{RFLAGS_GDB_WRITABLE} of
 *   @p rflags of @p frame to those of @p value, and leave its other bits as
 *   they are.
 *   @traced_from{HLRQ_GDB_X86_64_FRAME_REGISTER_SET_01}
 * - @llrid{LLRQ_GDB_X86_64_FRAME_REGISTER_SET_03}: If @p regno is greater than
 *   17, @p frame_register_set() shall leave @p frame as it is.
 *   @traced_from{HLRQ_GDB_X86_64_FRAME_REGISTER_SET_01}
 *
 * @design
 * 1. Depending on @p{regno}: @llrref{LLRQ_GDB_X86_64_FRAME_REGISTER_SET_01},
 *    @llrref{LLRQ_GDB_X86_64_FRAME_REGISTER_SET_02},
 *    @llrref{LLRQ_GDB_X86_64_FRAME_REGISTER_SET_03}
 *    1. Case @p{0U}: @llrref{LLRQ_GDB_X86_64_FRAME_REGISTER_SET_01}
 *       1. Set @p{frame->rax} to @p value.
 *       2. Leave the switch.
 *    2. Case @p{1U}: @llrref{LLRQ_GDB_X86_64_FRAME_REGISTER_SET_01}
 *       1. Set @p{frame->rbx} to @p value.
 *       2. Leave the switch.
 *    3. Case @p{2U}: @llrref{LLRQ_GDB_X86_64_FRAME_REGISTER_SET_01}
 *       1. Set @p{frame->rcx} to @p value.
 *       2. Leave the switch.
 *    4. Case @p{3U}: @llrref{LLRQ_GDB_X86_64_FRAME_REGISTER_SET_01}
 *       1. Set @p{frame->rdx} to @p value.
 *       2. Leave the switch.
 *    5. Case @p{4U}: @llrref{LLRQ_GDB_X86_64_FRAME_REGISTER_SET_01}
 *       1. Set @p{frame->rsi} to @p value.
 *       2. Leave the switch.
 *    6. Case @p{5U}: @llrref{LLRQ_GDB_X86_64_FRAME_REGISTER_SET_01}
 *       1. Set @p{frame->rdi} to @p value.
 *       2. Leave the switch.
 *    7. Case @p{6U}: @llrref{LLRQ_GDB_X86_64_FRAME_REGISTER_SET_01}
 *       1. Set @p{frame->rbp} to @p value.
 *       2. Leave the switch.
 *    8. Case @p{7U}: @llrref{LLRQ_GDB_X86_64_FRAME_REGISTER_SET_01}
 *       1. Set @p{frame->rsp} to @p value.
 *       2. Leave the switch.
 *    9. Case @p{8U}: @llrref{LLRQ_GDB_X86_64_FRAME_REGISTER_SET_01}
 *       1. Set @p{frame->r8} to @p value.
 *       2. Leave the switch.
 *    10. Case @p{9U}: @llrref{LLRQ_GDB_X86_64_FRAME_REGISTER_SET_01}
 *        1. Set @p{frame->r9} to @p value.
 *        2. Leave the switch.
 *    11. Case @p{10U}: @llrref{LLRQ_GDB_X86_64_FRAME_REGISTER_SET_01}
 *        1. Set @p{frame->r10} to @p value.
 *        2. Leave the switch.
 *    12. Case @p{11U}: @llrref{LLRQ_GDB_X86_64_FRAME_REGISTER_SET_01}
 *        1. Set @p{frame->r11} to @p value.
 *        2. Leave the switch.
 *    13. Case @p{12U}: @llrref{LLRQ_GDB_X86_64_FRAME_REGISTER_SET_01}
 *        1. Set @p{frame->r12} to @p value.
 *        2. Leave the switch.
 *    14. Case @p{13U}: @llrref{LLRQ_GDB_X86_64_FRAME_REGISTER_SET_01}
 *        1. Set @p{frame->r13} to @p value.
 *        2. Leave the switch.
 *    15. Case @p{14U}: @llrref{LLRQ_GDB_X86_64_FRAME_REGISTER_SET_01}
 *        1. Set @p{frame->r14} to @p value.
 *        2. Leave the switch.
 *    16. Case @p{15U}: @llrref{LLRQ_GDB_X86_64_FRAME_REGISTER_SET_01}
 *        1. Set @p{frame->r15} to @p value.
 *        2. Leave the switch.
 *    17. Case @p{16U}: @llrref{LLRQ_GDB_X86_64_FRAME_REGISTER_SET_01}
 *        1. Set @p{frame->rip} to @p value.
 *        2. Leave the switch.
 *    18. Case @p{17U}: @llrref{LLRQ_GDB_X86_64_FRAME_REGISTER_SET_02}
 *        1. Set @p{frame->rflags} to
 *           @p{(frame->rflags & ~(uint64_t)RFLAGS_GDB_WRITABLE) | (value &}
 *           @p{RFLAGS_GDB_WRITABLE)}.
 *        2. Leave the switch.
 *    19. Otherwise (default): @llrref{LLRQ_GDB_X86_64_FRAME_REGISTER_SET_03}
 *        1. Leave the switch.
 *
 * @calls
 * None.
 */
static void frame_register_set(interrupt_frame* frame, uint32_t regno,
    uint64_t value)
{
    switch (regno)
    {
    case 0U:  frame->rax = value; break;
    case 1U:  frame->rbx = value; break;
    case 2U:  frame->rcx = value; break;
    case 3U:  frame->rdx = value; break;
    case 4U:  frame->rsi = value; break;
    case 5U:  frame->rdi = value; break;
    case 6U:  frame->rbp = value; break;
    case 7U:  frame->rsp = value; break;
    case 8U:  frame->r8 = value; break;
    case 9U:  frame->r9 = value; break;
    case 10U: frame->r10 = value; break;
    case 11U: frame->r11 = value; break;
    case 12U: frame->r12 = value; break;
    case 13U: frame->r13 = value; break;
    case 14U: frame->r14 = value; break;
    case 15U: frame->r15 = value; break;
    case 16U: frame->rip = value; break;
    case 17U:
        frame->rflags = (frame->rflags & ~(uint64_t)RFLAGS_GDB_WRITABLE)
            | (value & RFLAGS_GDB_WRITABLE);
        break;
    default:
        // Segment registers define the privilege level: never changed.
        break;
    }
}

/**
 * @funcname fp_tag
 *
 * @description
 * Returns the x87 tag of a register st<st> from its value in the FXSAVE area:
 * valid, zero or special.
 *
 * @params
 * @table
 * @row{fx, const uint8_t *, [in] The FXSAVE area.}
 * @row{st, uint32_t, [in] The register's number on the stack.}
 * @endtable
 *
 * @return The tag.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{exponent, uint32_t, Its exponent}
 * @row{fraction_zero, pok_bool_t, Whether its fraction is zero}
 * @row{i, uint32_t, The index of a byte of the fraction}
 * @row{integer, pok_bool_t, Its integer bit}
 * @row{offset, uint32_t, The register's offset in the area}
 * @row{tag, uint32_t, The tag}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_GDB_FP_TAG_01}: If an x87 register in the save area holds a
 *   normal number (an exponent neither 0 nor all ones, with the integer bit
 *   set), @p fp_tag() shall return @p{FP_TAG_VALID}.
 *   @traced_from{SRQ_JET_DBG_004}
 *   @traces_to{LLRQ_GDB_FP_TAG_04, LLRQ_GDB_FP_TAG_06}
 * - @hlrid{HLRQ_GDB_FP_TAG_02}: If an x87 register in the save area holds zero
 *   (exponent, fraction and integer bit 0), @p fp_tag() shall return
 *   @p{FP_TAG_ZERO}.
 *   @traced_from{SRQ_JET_DBG_004}
 *   @traces_to{LLRQ_GDB_FP_TAG_02, LLRQ_GDB_FP_TAG_06}
 * - @hlrid{HLRQ_GDB_FP_TAG_03}: If an x87 register in the save area holds a
 *   special value (an exponent of all ones, a denormal with an exponent of 0,
 *   or an integer bit of 0 with another exponent), @p fp_tag() shall return
 *   @p{FP_TAG_SPECIAL}.
 *   @traced_from{SRQ_JET_DBG_004}
 *   @traces_to{LLRQ_GDB_FP_TAG_01, LLRQ_GDB_FP_TAG_03, LLRQ_GDB_FP_TAG_05,
 *     LLRQ_GDB_FP_TAG_06}
 *
 * @llr
 * - @llrid{LLRQ_GDB_FP_TAG_01}: If the exponent of the register @p st (the low
 *   15 bits of the bytes 8 and 9 of the 10 bytes at @p{FX_ST0 + st * FX_STRIDE}
 *   of @p fx) is @p{0x7FFF}, @p fp_tag() shall return @p{FP_TAG_SPECIAL}.
 *   @traced_from{HLRQ_GDB_FP_TAG_03}
 * - @llrid{LLRQ_GDB_FP_TAG_02}: If the exponent of the register is 0, its
 *   fraction is 0 and its integer bit (bit 7 of byte 7) is 0, @p fp_tag() shall
 *   return @p{FP_TAG_ZERO}.
 *   @traced_from{HLRQ_GDB_FP_TAG_02}
 * - @llrid{LLRQ_GDB_FP_TAG_03}: If the exponent of the register is 0, and its
 *   fraction is not 0 or its integer bit is 1, @p fp_tag() shall return
 *   @p{FP_TAG_SPECIAL}.
 *   @traced_from{HLRQ_GDB_FP_TAG_03}
 * - @llrid{LLRQ_GDB_FP_TAG_04}: If the exponent of the register is neither 0
 *   nor @p{0x7FFF} and its integer bit is 1, @p fp_tag() shall return
 *   @p{FP_TAG_VALID}.
 *   @traced_from{HLRQ_GDB_FP_TAG_01}
 * - @llrid{LLRQ_GDB_FP_TAG_05}: If the exponent of the register is neither 0
 *   nor @p{0x7FFF} and its integer bit is 0, @p fp_tag() shall return
 *   @p{FP_TAG_SPECIAL}.
 *   @traced_from{HLRQ_GDB_FP_TAG_03}
 * - @llrid{LLRQ_GDB_FP_TAG_06}: @p fp_tag() shall take the fraction of the
 *   register as 0 if and only if the low 7 bits of its byte 7 and all its bytes
 *   0 to 6 are 0.
 *   @traced_from{HLRQ_GDB_FP_TAG_01, HLRQ_GDB_FP_TAG_02, HLRQ_GDB_FP_TAG_03}
 *
 * @design
 * 1. Set @p offset to @p{FX_ST0 + (st * FX_STRIDE)}.
 *    @llrref{LLRQ_GDB_FP_TAG_01}, @llrref{LLRQ_GDB_FP_TAG_02},
 *    @llrref{LLRQ_GDB_FP_TAG_03}, @llrref{LLRQ_GDB_FP_TAG_04},
 *    @llrref{LLRQ_GDB_FP_TAG_05}
 * 2. Set @p exponent to @p{(((uint32_t)fx[offset + 9U] & 0x7FU) << 8) |
 *    (uint32_t)fx[offset + 8U]}. @llrref{LLRQ_GDB_FP_TAG_01},
 *    @llrref{LLRQ_GDB_FP_TAG_02}, @llrref{LLRQ_GDB_FP_TAG_03},
 *    @llrref{LLRQ_GDB_FP_TAG_04}, @llrref{LLRQ_GDB_FP_TAG_05}
 * 3. Set @p integer to @p{((uint32_t)fx[offset + 7U] & 0x80U) != 0U}.
 *    @llrref{LLRQ_GDB_FP_TAG_02}, @llrref{LLRQ_GDB_FP_TAG_03},
 *    @llrref{LLRQ_GDB_FP_TAG_04}, @llrref{LLRQ_GDB_FP_TAG_05}
 * 4. Set @p fraction_zero to @p{((uint32_t)fx[offset + 7U] & 0x7FU) == 0U}.
 *    @llrref{LLRQ_GDB_FP_TAG_06}
 * 5. Set @p i to @p{0U}; then while @p i is less than @p{7U}, repeat (after
 *    each pass: increment @p i): @llrref{LLRQ_GDB_FP_TAG_06}
 *    1. If @p{fx[offset + i]} is not equal to @p{0U}:
 *       1. Set @p fraction_zero to @p{FALSE}.
 * 6. If @p exponent is equal to @p{0x7FFFU}: @llrref{LLRQ_GDB_FP_TAG_01}
 *    1. Set @p tag to @p{FP_TAG_SPECIAL}.
 * 7. Otherwise, if @p exponent is equal to @p{0U}: @llrref{LLRQ_GDB_FP_TAG_02},
 *    @llrref{LLRQ_GDB_FP_TAG_03}
 *    1. Set @p tag to @p{FP_TAG_ZERO} if (@p fraction_zero is true and
 *       @p integer is false), otherwise @p{FP_TAG_SPECIAL}.
 * 8. Otherwise: @llrref{LLRQ_GDB_FP_TAG_04}, @llrref{LLRQ_GDB_FP_TAG_05}
 *    1. Set @p tag to @p{FP_TAG_VALID} if @p integer is true, otherwise
 *       @p{FP_TAG_SPECIAL}.
 * 9. Return @p tag. @llrref{LLRQ_GDB_FP_TAG_01}, @llrref{LLRQ_GDB_FP_TAG_02},
 *    @llrref{LLRQ_GDB_FP_TAG_03}, @llrref{LLRQ_GDB_FP_TAG_04},
 *    @llrref{LLRQ_GDB_FP_TAG_05}
 *
 * @calls
 * None.
 */
static uint32_t fp_tag(const uint8_t* fx, uint32_t st)
{
    uint32_t offset = FX_ST0 + (st * FX_STRIDE);
    uint32_t exponent = (((uint32_t)fx[offset + 9U] & 0x7FU) << 8)
        | (uint32_t)fx[offset + 8U];
    pok_bool_t integer = ((uint32_t)fx[offset + 7U] & 0x80U) != 0U;
    pok_bool_t fraction_zero = ((uint32_t)fx[offset + 7U] & 0x7FU) == 0U;
    uint32_t tag;

    for (uint32_t i = 0U; i < 7U; i++)
    {
        if (fx[offset + i] != 0U) {
            fraction_zero = FALSE;
        }
    }

    if (exponent == 0x7FFFU) {
        tag = FP_TAG_SPECIAL;
    } else if (exponent == 0U) {
        tag = (fraction_zero && !integer) ? FP_TAG_ZERO : FP_TAG_SPECIAL;
    } else {
        tag = integer ? FP_TAG_VALID : FP_TAG_SPECIAL;
    }

    return tag;
}

/**
 * @funcname fp_full_tag
 *
 * @description
 * Returns the full x87 tag word from the abridged one in the FXSAVE area (as
 * GDB does for its native targets). Tags are indexed by physical register; st0
 * is physical register TOP.
 *
 * @params
 * @table
 * @row{fx, const uint8_t *, [in] The FXSAVE area.}
 * @endtable
 *
 * @return The full tag word.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{abridged, uint32_t, The abridged tag}
 * @row{full, uint32_t, The full tag word}
 * @row{phys, uint32_t, The physical register}
 * @row{tag, uint32_t, Its tag}
 * @row{top, uint32_t, TOP of the status word}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_GDB_FP_FULL_TAG_01}: @p fp_full_tag() shall give the full x87
 *   tag word from the abridged one of the save area, as the debugger expects
 *   it.
 *   @traced_from{SRQ_JET_DBG_004}
 *   @traces_to{LLRQ_GDB_FP_FULL_TAG_01, LLRQ_GDB_FP_FULL_TAG_02}
 *
 * @llr
 * - @llrid{LLRQ_GDB_FP_FULL_TAG_01}: For each physical register @p phys from 0
 *   to 7 whose bit is set in the abridged tag @p{fx[FX_FTW]}, @p fp_full_tag()
 *   shall put in the bits @p{2 * phys + 1} and @p{2 * phys} of the result the
 *   result of @p fp_tag() for @p fx and the stack register
 *   @p{(phys + 8 - top) % 8}, where @p top is the bits 5 to 3 of
 *   @p{fx[FX_FSW + 1]}.
 *   @traced_from{HLRQ_GDB_FP_FULL_TAG_01}
 * - @llrid{LLRQ_GDB_FP_FULL_TAG_02}: For each physical register @p phys from 0
 *   to 7 whose bit is not set in the abridged tag @p{fx[FX_FTW]},
 *   @p fp_full_tag() shall put @p{FP_TAG_EMPTY} in the bits @p{2 * phys + 1}
 *   and @p{2 * phys} of the result, without calling @p fp_tag().
 *   @traced_from{HLRQ_GDB_FP_FULL_TAG_01}
 *
 * @design
 * 1. Set @p top to @p{((uint32_t)fx[FX_FSW + 1U] >> 3) & 7U}.
 *    @llrref{LLRQ_GDB_FP_FULL_TAG_01}
 * 2. Set @p abridged to @p{fx[FX_FTW]}. @llrref{LLRQ_GDB_FP_FULL_TAG_01},
 *    @llrref{LLRQ_GDB_FP_FULL_TAG_02}
 * 3. Set @p full to @p{0U}. @llrref{LLRQ_GDB_FP_FULL_TAG_01},
 *    @llrref{LLRQ_GDB_FP_FULL_TAG_02}
 * 4. Set @p phys to @p{0U}; then while @p phys is less than @p{8U}, repeat
 *    (after each pass: increment @p phys): @llrref{LLRQ_GDB_FP_FULL_TAG_01},
 *    @llrref{LLRQ_GDB_FP_FULL_TAG_02}
 *    1. Set @p tag to @p{FP_TAG_EMPTY}. @llrref{LLRQ_GDB_FP_FULL_TAG_02}
 *    2. If @p{(abridged & (1U << phys))} is not equal to @p{0U}:
 *       @llrref{LLRQ_GDB_FP_FULL_TAG_01}
 *       1. Call @p fp_tag() with the arguments @p fx and
 *          @p{(phys + 8U - top) % 8U}, and store the result in @p tag.
 *    3. Set the bits @p{tag << (2U * phys)} in @p full.
 *       @llrref{LLRQ_GDB_FP_FULL_TAG_01}, @llrref{LLRQ_GDB_FP_FULL_TAG_02}
 * 5. Return @p full. @llrref{LLRQ_GDB_FP_FULL_TAG_01},
 *    @llrref{LLRQ_GDB_FP_FULL_TAG_02}
 *
 * @calls
 * - fp_tag()
 */
static uint32_t fp_full_tag(const uint8_t* fx)
{
    uint32_t top = ((uint32_t)fx[FX_FSW + 1U] >> 3) & 7U;
    uint32_t abridged = fx[FX_FTW];
    uint32_t full = 0U;

    for (uint32_t phys = 0U; phys < 8U; phys++)
    {
        uint32_t tag = FP_TAG_EMPTY;

        if ((abridged & (1U << phys)) != 0U) {
            tag = fp_tag(fx, (phys + 8U - top) % 8U);
        }
        full |= tag << (2U * phys);
    }

    return full;
}

/**
 * @funcname fp_abridged_tag
 *
 * @description
 * Returns the abridged tag (1 bit per physical register, set if it isn't empty)
 * of a full tag word.
 *
 * @params
 * @table
 * @row{full, uint32_t, [in] The full tag word.}
 * @endtable
 *
 * @return The abridged tag.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{abridged, uint32_t, The abridged tag}
 * @row{phys, uint32_t, The physical register}
 * @row{tag, uint32_t, Its tag}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_GDB_FP_ABRIDGED_TAG_01}: @p fp_abridged_tag() shall give the
 *   abridged tag of a full x87 tag word: one bit per physical register, set if
 *   it is not empty.
 *   @traced_from{SRQ_JET_DBG_004}
 *   @traces_to{LLRQ_GDB_FP_ABRIDGED_TAG_01}
 *
 * @llr
 * - @llrid{LLRQ_GDB_FP_ABRIDGED_TAG_01}: @p fp_abridged_tag() shall return the
 *   byte whose bit @p phys, for each @p phys from 0 to 7, is 1 if the bits
 *   @p{2 * phys + 1} and @p{2 * phys} of @p full are not @p{FP_TAG_EMPTY}, and
 *   0 if they are.
 *   @traced_from{HLRQ_GDB_FP_ABRIDGED_TAG_01}
 *
 * @design
 * 1. Set @p abridged to @p{0U}. @llrref{LLRQ_GDB_FP_ABRIDGED_TAG_01}
 * 2. Set @p phys to @p{0U}; then while @p phys is less than @p{8U}, repeat
 *    (after each pass: increment @p phys): @llrref{LLRQ_GDB_FP_ABRIDGED_TAG_01}
 *    1. Set @p tag to @p{full >> (2U * phys)}.
 *    2. If @p{(tag & 3U)} is not equal to @p{FP_TAG_EMPTY}:
 *       1. Set the bits @p{1U << phys} in @p abridged.
 * 3. Return @p{(uint8_t)abridged}. @llrref{LLRQ_GDB_FP_ABRIDGED_TAG_01}
 *
 * @calls
 * None.
 */
static uint8_t fp_abridged_tag(uint32_t full)
{
    uint32_t abridged = 0U;

    for (uint32_t phys = 0U; phys < 8U; phys++)
    {
        uint32_t tag = full >> (2U * phys);

        if ((tag & 3U) != FP_TAG_EMPTY) {
            abridged |= 1U << phys;
        }
    }

    return (uint8_t)abridged;
}

/**
 * @funcname copy_bytes
 *
 * @description
 * Copies bytes between offsets of two buffers.
 *
 * @params
 * @table
 * @row{to, uint8_t *, [out] The destination.}
 * @row{to_offset, size_t, [in] The offset in it.}
 * @row{from, const uint8_t *, [in] The source.}
 * @row{from_offset, size_t, [in] The offset in it.}
 * @row{size, size_t, [in] The number of bytes.}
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
 * - @hlrid{HLRQ_GDB_COPY_BYTES_01}: @p copy_bytes() shall copy bytes between
 *   offsets of two buffers.
 *   @traced_from{SRQ_JET_DBG_004}
 *   @traces_to{LLRQ_GDB_COPY_BYTES_01}
 *
 * @llr
 * - @llrid{LLRQ_GDB_COPY_BYTES_01}: @p copy_bytes() shall copy @p size bytes
 *   from @p from at the offset @p from_offset to @p to at the offset
 *   @p to_offset, from the first byte on.
 *   @traced_from{HLRQ_GDB_COPY_BYTES_01}
 *
 * @design
 * 1. Set @p i to @p{0U}; then while @p i is less than @p size, repeat (after
 *    each pass: increment @p i): @llrref{LLRQ_GDB_COPY_BYTES_01}
 *    1. Set @p{to[to_offset + i]} to @p{from[from_offset + i]}.
 *
 * @calls
 * None.
 */
static void copy_bytes(uint8_t* to, size_t to_offset, const uint8_t* from,
    size_t from_offset, size_t size)
{
    for (size_t i = 0U; i < size; i++)
    {
        to[to_offset + i] = from[from_offset + i];
    }
}

/**
 * @funcname fp_register_get
 *
 * @description
 * Reads a floating point register (st0 and above) from an FP store.
 *
 * @params
 * @table
 * @row{fp, const jet_fp_store_t *, [in] The FP store (FXSAVE area).}
 * @row{regno, uint32_t, [in] GDB's number of the register.}
 * @row{value, uint8_t *, [out] Where the value is stored.}
 * @endtable
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{fx, const uint8_t *, The FXSAVE area}
 * @row{v, uint64_t, The value of a control register}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_GDB_X86_64_FP_REGISTER_GET_01}: @p fp_register_get() shall give
 *   a floating point register, from ST0 on, from a store of the floating point
 *   state.
 *   @traced_from{SRQ_JET_DBG_004}
 *   @traces_to{LLRQ_GDB_X86_64_FP_REGISTER_GET_01,
 *     LLRQ_GDB_X86_64_FP_REGISTER_GET_02, LLRQ_GDB_X86_64_FP_REGISTER_GET_03,
 *     LLRQ_GDB_X86_64_FP_REGISTER_GET_04, LLRQ_GDB_X86_64_FP_REGISTER_GET_05,
 *     LLRQ_GDB_X86_64_FP_REGISTER_GET_06}
 *
 * @llr
 * - @llrid{LLRQ_GDB_X86_64_FP_REGISTER_GET_01}: If @p regno is less than
 *   @p{REG_FCTRL}, @p fp_register_get() shall call @p copy_bytes() once to copy
 *   @p{ST_SIZE} bytes from @p data of @p fp at the offset
 *   @p{FX_ST0 + (regno - REG_ST0) * FX_STRIDE} to @p value.
 *   @traced_from{HLRQ_GDB_X86_64_FP_REGISTER_GET_01}
 * - @llrid{LLRQ_GDB_X86_64_FP_REGISTER_GET_02}: If @p regno is not less than
 *   @p{REG_XMM0} and is less than @p{REG_MXCSR}, @p fp_register_get() shall
 *   call @p copy_bytes() once to copy @p{FX_STRIDE} bytes from @p data of @p fp
 *   at the offset @p{FX_XMM0 + (regno - REG_XMM0) * FX_STRIDE} to @p value.
 *   @traced_from{HLRQ_GDB_X86_64_FP_REGISTER_GET_01}
 * - @llrid{LLRQ_GDB_X86_64_FP_REGISTER_GET_03}: If @p regno is @p{REG_FCTRL},
 *   @p{REG_FSTAT}, @p{REG_FISEG}, @p{REG_FIOFF}, @p{REG_FOSEG} or
 *   @p{REG_FOOFF}, @p fp_register_get() shall store at @p value with
 *   @p put_le(), as 4 bytes, the result of @p get_le() for the 2 bytes at
 *   @p{FX_FCW}, the 2 bytes at @p{FX_FSW}, the 4 bytes at @p{FX_FIP + 4}, the 4
 *   bytes at @p{FX_FIP}, the 4 bytes at @p{FX_FDP + 4} or the 4 bytes at
 *   @p{FX_FDP} of @p data of @p fp, in this order.
 *   @traced_from{HLRQ_GDB_X86_64_FP_REGISTER_GET_01}
 * - @llrid{LLRQ_GDB_X86_64_FP_REGISTER_GET_04}: If @p regno is @p{REG_FTAG},
 *   @p fp_register_get() shall store at @p value with @p put_le(), as 4 bytes,
 *   the result of @p fp_full_tag() for @p data of @p fp.
 *   @traced_from{HLRQ_GDB_X86_64_FP_REGISTER_GET_01}
 * - @llrid{LLRQ_GDB_X86_64_FP_REGISTER_GET_05}: If @p regno is @p{REG_FOP},
 *   @p fp_register_get() shall store at @p value with @p put_le(), as 4 bytes,
 *   the low 11 bits of the result of @p get_le() for the 2 bytes at @p{FX_FOP}
 *   of @p data of @p fp.
 *   @traced_from{HLRQ_GDB_X86_64_FP_REGISTER_GET_01}
 * - @llrid{LLRQ_GDB_X86_64_FP_REGISTER_GET_06}: If @p regno is not less than
 *   @p{REG_FCTRL}, is not from @p{REG_XMM0} to below @p{REG_MXCSR}, and is none
 *   of @p{REG_FCTRL}, @p{REG_FSTAT}, @p{REG_FTAG}, @p{REG_FISEG},
 *   @p{REG_FIOFF}, @p{REG_FOSEG}, @p{REG_FOOFF} and @p{REG_FOP},
 *   @p fp_register_get() shall store at @p value with @p put_le(), as 4 bytes,
 *   the result of @p get_le() for the 4 bytes at @p{FX_MXCSR} of @p data of
 *   @p fp.
 *   @traced_from{HLRQ_GDB_X86_64_FP_REGISTER_GET_01}
 *
 * @design
 * 1. Set @p fx to @p{fp->data}. @llrref{LLRQ_GDB_X86_64_FP_REGISTER_GET_01},
 *    @llrref{LLRQ_GDB_X86_64_FP_REGISTER_GET_02},
 *    @llrref{LLRQ_GDB_X86_64_FP_REGISTER_GET_03},
 *    @llrref{LLRQ_GDB_X86_64_FP_REGISTER_GET_04},
 *    @llrref{LLRQ_GDB_X86_64_FP_REGISTER_GET_05},
 *    @llrref{LLRQ_GDB_X86_64_FP_REGISTER_GET_06}
 * 2. If @p regno is less than @p{REG_FCTRL}:
 *    @llrref{LLRQ_GDB_X86_64_FP_REGISTER_GET_01}
 *    1. Call @p copy_bytes() with the arguments @p value, @p{0U}, @p fx,
 *       @p{FX_ST0 + ((regno - REG_ST0) * FX_STRIDE)} and @p{ST_SIZE}.
 * 3. Otherwise, if @p regno is greater than or equal to @p{REG_XMM0} and
 *    @p regno is less than @p{REG_MXCSR}:
 *    @llrref{LLRQ_GDB_X86_64_FP_REGISTER_GET_02}
 *    1. Call @p copy_bytes() with the arguments @p value, @p{0U}, @p fx,
 *       @p{FX_XMM0 + ((regno - REG_XMM0) * FX_STRIDE)} and @p{FX_STRIDE}.
 * 4. Otherwise: @llrref{LLRQ_GDB_X86_64_FP_REGISTER_GET_03},
 *    @llrref{LLRQ_GDB_X86_64_FP_REGISTER_GET_04},
 *    @llrref{LLRQ_GDB_X86_64_FP_REGISTER_GET_05},
 *    @llrref{LLRQ_GDB_X86_64_FP_REGISTER_GET_06}
 *    1. Depending on @p{regno}:
 *       1. Case @p{REG_FCTRL}:
 *          1. Call @p get_le() with the arguments @p fx, @p{FX_FCW} and @p{2U},
 *             and store the result in @p v.
 *          2. Leave the switch.
 *       2. Case @p{REG_FSTAT}:
 *          1. Call @p get_le() with the arguments @p fx, @p{FX_FSW} and @p{2U},
 *             and store the result in @p v.
 *          2. Leave the switch.
 *       3. Case @p{REG_FTAG}:
 *          1. Call @p fp_full_tag() with the argument @p fx, and store the
 *             result in @p v.
 *          2. Leave the switch.
 *       4. Case @p{REG_FISEG}:
 *          1. Call @p get_le() with the arguments @p fx, @p{FX_FIP + 4U} and
 *             @p{4U}, and store the result in @p v.
 *          2. Leave the switch.
 *       5. Case @p{REG_FIOFF}:
 *          1. Call @p get_le() with the arguments @p fx, @p{FX_FIP} and @p{4U},
 *             and store the result in @p v.
 *          2. Leave the switch.
 *       6. Case @p{REG_FOSEG}:
 *          1. Call @p get_le() with the arguments @p fx, @p{FX_FDP + 4U} and
 *             @p{4U}, and store the result in @p v.
 *          2. Leave the switch.
 *       7. Case @p{REG_FOOFF}:
 *          1. Call @p get_le() with the arguments @p fx, @p{FX_FDP} and @p{4U},
 *             and store the result in @p v.
 *          2. Leave the switch.
 *       8. Case @p{REG_FOP}:
 *          1. Set @p v to @p{get_le(fx, FX_FOP, 2U) & 0x7FFU}.
 *          2. Leave the switch.
 *       9. Otherwise (default):
 *          1. Call @p get_le() with the arguments @p fx, @p{FX_MXCSR} and
 *             @p{4U}, and store the result in @p v.
 *          2. Leave the switch.
 *    2. Call @p put_le() with the arguments @p v, @p{4U} and @p value.
 *
 * @calls
 * - copy_bytes()
 * - get_le()
 * - fp_full_tag()
 * - put_le()
 */
static void fp_register_get(const jet_fp_store_t* fp, uint32_t regno,
    uint8_t* value)
{
    const uint8_t* fx = fp->data;

    if (regno < REG_FCTRL)
    {
        copy_bytes(value, 0U, fx, FX_ST0 + ((regno - REG_ST0) * FX_STRIDE),
            ST_SIZE);
    }
    else if ((regno >= REG_XMM0) && (regno < REG_MXCSR))
    {
        copy_bytes(value, 0U, fx, FX_XMM0 + ((regno - REG_XMM0) * FX_STRIDE),
            FX_STRIDE);
    }
    else
    {
        uint64_t v;

        switch (regno)
        {
        case REG_FCTRL: v = get_le(fx, FX_FCW, 2U); break;
        case REG_FSTAT: v = get_le(fx, FX_FSW, 2U); break;
        case REG_FTAG:  v = fp_full_tag(fx); break;
        case REG_FISEG: v = get_le(fx, FX_FIP + 4U, 4U); break;
        case REG_FIOFF: v = get_le(fx, FX_FIP, 4U); break;
        case REG_FOSEG: v = get_le(fx, FX_FDP + 4U, 4U); break;
        case REG_FOOFF: v = get_le(fx, FX_FDP, 4U); break;
        case REG_FOP:   v = get_le(fx, FX_FOP, 2U) & 0x7FFU; break;
        default:        v = get_le(fx, FX_MXCSR, 4U); break;
        }

        put_le(v, 4U, value);
    }
}

/**
 * @funcname fp_register_set
 *
 * @description
 * Writes a floating point register (st0 and above) into an FP store; reserved
 * MXCSR bits are cleared (fxrstor would fault).
 *
 * @params
 * @table
 * @row{fp, jet_fp_store_t *, [in] The FP store (FXSAVE area).}
 * @row{regno, uint32_t, [in] GDB's number of the register.}
 * @row{value, const uint8_t *, [in] The value.}
 * @endtable
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{fx, uint8_t *, The FXSAVE area}
 * @row{mask, uint64_t, The MXCSR bits that may be set}
 * @row{v, uint64_t, The value of a control register}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_GDB_X86_64_FP_REGISTER_SET_01}: @p fp_register_set() shall
 *   write a floating point register, from ST0 on, into a store of the floating
 *   point state, clearing the reserved bits of MXCSR.
 *   @traced_from{SRQ_JET_DBG_004}
 *   @traces_to{LLRQ_GDB_X86_64_FP_REGISTER_SET_01,
 *     LLRQ_GDB_X86_64_FP_REGISTER_SET_02, LLRQ_GDB_X86_64_FP_REGISTER_SET_03,
 *     LLRQ_GDB_X86_64_FP_REGISTER_SET_04, LLRQ_GDB_X86_64_FP_REGISTER_SET_05,
 *     LLRQ_GDB_X86_64_FP_REGISTER_SET_06, LLRQ_GDB_X86_64_FP_REGISTER_SET_07}
 *
 * @llr
 * - @llrid{LLRQ_GDB_X86_64_FP_REGISTER_SET_01}: If @p regno is less than
 *   @p{REG_FCTRL}, @p fp_register_set() shall call @p copy_bytes() once to copy
 *   @p{ST_SIZE} bytes from @p value to @p data of @p fp at the offset
 *   @p{FX_ST0 + (regno - REG_ST0) * FX_STRIDE}.
 *   @traced_from{HLRQ_GDB_X86_64_FP_REGISTER_SET_01}
 * - @llrid{LLRQ_GDB_X86_64_FP_REGISTER_SET_02}: If @p regno is not less than
 *   @p{REG_XMM0} and is less than @p{REG_MXCSR}, @p fp_register_set() shall
 *   call @p copy_bytes() once to copy @p{FX_STRIDE} bytes from @p value to
 *   @p data of @p fp at the offset
 *   @p{FX_XMM0 + (regno - REG_XMM0) * FX_STRIDE}.
 *   @traced_from{HLRQ_GDB_X86_64_FP_REGISTER_SET_01}
 * - @llrid{LLRQ_GDB_X86_64_FP_REGISTER_SET_03}: If @p regno is @p{REG_FCTRL},
 *   @p{REG_FSTAT}, @p{REG_FISEG}, @p{REG_FIOFF}, @p{REG_FOSEG} or
 *   @p{REG_FOOFF}, @p fp_register_set() shall store with @p put_le() the value
 *   of the 4 bytes at @p value (@p get_le()) as 2 bytes at @p{FX_FCW}, 2 bytes
 *   at @p{FX_FSW}, 4 bytes at @p{FX_FIP + 4}, 4 bytes at @p{FX_FIP}, 4 bytes at
 *   @p{FX_FDP + 4} or 4 bytes at @p{FX_FDP} of @p data of @p fp, in this order.
 *   @traced_from{HLRQ_GDB_X86_64_FP_REGISTER_SET_01}
 * - @llrid{LLRQ_GDB_X86_64_FP_REGISTER_SET_04}: If @p regno is @p{REG_FTAG},
 *   @p fp_register_set() shall set the byte at @p{FX_FTW} of @p data of @p fp
 *   to the result of @p fp_abridged_tag() for the low 16 bits of the value of
 *   the 4 bytes at @p value.
 *   @traced_from{HLRQ_GDB_X86_64_FP_REGISTER_SET_01}
 * - @llrid{LLRQ_GDB_X86_64_FP_REGISTER_SET_05}: If @p regno is @p{REG_FOP},
 *   @p fp_register_set() shall store with @p put_le() the low 11 bits of the
 *   value of the 4 bytes at @p value as 2 bytes at @p{FX_FOP} of @p data of
 *   @p fp.
 *   @traced_from{HLRQ_GDB_X86_64_FP_REGISTER_SET_01}
 * - @llrid{LLRQ_GDB_X86_64_FP_REGISTER_SET_06}: If @p regno is not less than
 *   @p{REG_FCTRL}, is not from @p{REG_XMM0} to below @p{REG_MXCSR}, and is none
 *   of @p{REG_FCTRL}, @p{REG_FSTAT}, @p{REG_FTAG}, @p{REG_FISEG},
 *   @p{REG_FIOFF}, @p{REG_FOSEG}, @p{REG_FOOFF} and @p{REG_FOP}, and the 4
 *   bytes at @p{FX_MXCSR_MASK} of @p data of @p fp are not 0,
 *   @p fp_register_set() shall store with @p put_le() the value of the 4 bytes
 *   at @p value, ANDed with the value of those 4 bytes, as 4 bytes at
 *   @p{FX_MXCSR}.
 *   @traced_from{HLRQ_GDB_X86_64_FP_REGISTER_SET_01}
 * - @llrid{LLRQ_GDB_X86_64_FP_REGISTER_SET_07}: If @p regno is not less than
 *   @p{REG_FCTRL}, is not from @p{REG_XMM0} to below @p{REG_MXCSR}, and is none
 *   of @p{REG_FCTRL}, @p{REG_FSTAT}, @p{REG_FTAG}, @p{REG_FISEG},
 *   @p{REG_FIOFF}, @p{REG_FOSEG}, @p{REG_FOOFF} and @p{REG_FOP}, and the 4
 *   bytes at @p{FX_MXCSR_MASK} of @p data of @p fp are 0, @p fp_register_set()
 *   shall store with @p put_le() the value of the 4 bytes at @p value, ANDed
 *   with @p{MXCSR_MASK_DEFAULT}, as 4 bytes at @p{FX_MXCSR}.
 *   @traced_from{HLRQ_GDB_X86_64_FP_REGISTER_SET_01}
 *
 * @design
 * 1. Set @p fx to @p{fp->data}. @llrref{LLRQ_GDB_X86_64_FP_REGISTER_SET_01},
 *    @llrref{LLRQ_GDB_X86_64_FP_REGISTER_SET_02},
 *    @llrref{LLRQ_GDB_X86_64_FP_REGISTER_SET_03},
 *    @llrref{LLRQ_GDB_X86_64_FP_REGISTER_SET_04},
 *    @llrref{LLRQ_GDB_X86_64_FP_REGISTER_SET_05},
 *    @llrref{LLRQ_GDB_X86_64_FP_REGISTER_SET_06},
 *    @llrref{LLRQ_GDB_X86_64_FP_REGISTER_SET_07}
 * 2. If @p regno is less than @p{REG_FCTRL}:
 *    @llrref{LLRQ_GDB_X86_64_FP_REGISTER_SET_01}
 *    1. Call @p copy_bytes() with the arguments @p fx,
 *       @p{FX_ST0 + ((regno - REG_ST0) * FX_STRIDE)}, @p value, @p{0U} and
 *       @p{ST_SIZE}.
 * 3. Otherwise, if @p regno is greater than or equal to @p{REG_XMM0} and
 *    @p regno is less than @p{REG_MXCSR}:
 *    @llrref{LLRQ_GDB_X86_64_FP_REGISTER_SET_02}
 *    1. Call @p copy_bytes() with the arguments @p fx,
 *       @p{FX_XMM0 + ((regno - REG_XMM0) * FX_STRIDE)}, @p value, @p{0U} and
 *       @p{FX_STRIDE}.
 * 4. Otherwise: @llrref{LLRQ_GDB_X86_64_FP_REGISTER_SET_03},
 *    @llrref{LLRQ_GDB_X86_64_FP_REGISTER_SET_04},
 *    @llrref{LLRQ_GDB_X86_64_FP_REGISTER_SET_05},
 *    @llrref{LLRQ_GDB_X86_64_FP_REGISTER_SET_06},
 *    @llrref{LLRQ_GDB_X86_64_FP_REGISTER_SET_07}
 *    1. Call @p get_le() with the arguments @p value, @p{0U} and @p{4U}, and
 *       store the result in @p v.
 *    2. Depending on @p{regno}:
 *       1. Case @p{REG_FCTRL}:
 *          1. Call @p put_le() with the arguments @p v, @p{2U} and the address
 *             of @p{fx[FX_FCW]}.
 *          2. Leave the switch.
 *       2. Case @p{REG_FSTAT}:
 *          1. Call @p put_le() with the arguments @p v, @p{2U} and the address
 *             of @p{fx[FX_FSW]}.
 *          2. Leave the switch.
 *       3. Case @p{REG_FTAG}:
 *          1. Call @p fp_abridged_tag() with the argument
 *             @p{(uint32_t)(v & 0xFFFFU)}, and store the result in
 *             @p{fx[FX_FTW]}.
 *          2. Leave the switch.
 *       4. Case @p{REG_FISEG}:
 *          1. Call @p put_le() with the arguments @p v, @p{4U} and the address
 *             of @p{fx[FX_FIP + 4U]}.
 *          2. Leave the switch.
 *       5. Case @p{REG_FIOFF}:
 *          1. Call @p put_le() with the arguments @p v, @p{4U} and the address
 *             of @p{fx[FX_FIP]}.
 *          2. Leave the switch.
 *       6. Case @p{REG_FOSEG}:
 *          1. Call @p put_le() with the arguments @p v, @p{4U} and the address
 *             of @p{fx[FX_FDP + 4U]}.
 *          2. Leave the switch.
 *       7. Case @p{REG_FOOFF}:
 *          1. Call @p put_le() with the arguments @p v, @p{4U} and the address
 *             of @p{fx[FX_FDP]}.
 *          2. Leave the switch.
 *       8. Case @p{REG_FOP}:
 *          1. Call @p put_le() with the arguments @p{v & 0x7FFU}, @p{2U} and
 *             the address of @p{fx[FX_FOP]}.
 *          2. Leave the switch.
 *       9. Otherwise (default):
 *          1. Call @p get_le() with the arguments @p fx, @p{FX_MXCSR_MASK} and
 *             @p{4U}, and store the result in @p mask.
 *          2. If @p mask is equal to @p{0U}:
 *             1. Set @p mask to @p{MXCSR_MASK_DEFAULT}.
 *          3. Call @p put_le() with the arguments @p{v & mask}, @p{4U} and the
 *             address of @p{fx[FX_MXCSR]}.
 *          4. Leave the switch.
 *
 * @calls
 * - copy_bytes()
 * - get_le()
 * - put_le()
 * - fp_abridged_tag()
 */
static void fp_register_set(jet_fp_store_t* fp, uint32_t regno,
    const uint8_t* value)
{
    uint8_t* fx = fp->data;

    if (regno < REG_FCTRL)
    {
        copy_bytes(fx, FX_ST0 + ((regno - REG_ST0) * FX_STRIDE), value, 0U,
            ST_SIZE);
    }
    else if ((regno >= REG_XMM0) && (regno < REG_MXCSR))
    {
        copy_bytes(fx, FX_XMM0 + ((regno - REG_XMM0) * FX_STRIDE), value, 0U,
            FX_STRIDE);
    }
    else
    {
        uint64_t v = get_le(value, 0U, 4U);
        uint64_t mask;

        switch (regno)
        {
        case REG_FCTRL: put_le(v, 2U, &fx[FX_FCW]); break;
        case REG_FSTAT: put_le(v, 2U, &fx[FX_FSW]); break;
        case REG_FTAG:
            fx[FX_FTW] = fp_abridged_tag((uint32_t)(v & 0xFFFFU));
            break;
        case REG_FISEG: put_le(v, 4U, &fx[FX_FIP + 4U]); break;
        case REG_FIOFF: put_le(v, 4U, &fx[FX_FIP]); break;
        case REG_FOSEG: put_le(v, 4U, &fx[FX_FDP + 4U]); break;
        case REG_FOOFF: put_le(v, 4U, &fx[FX_FDP]); break;
        case REG_FOP:   put_le(v & 0x7FFU, 2U, &fx[FX_FOP]); break;
        default:
            // Reserved MXCSR bits would make fxrstor fault.
            mask = get_le(fx, FX_MXCSR_MASK, 4U);
            if (mask == 0U) {
                mask = MXCSR_MASK_DEFAULT;
            }
            put_le(v & mask, 4U, &fx[FX_MXCSR]);
            break;
        }
    }
}

/**
 * @funcname ja_gdb_register_get
 *
 * @description
 * Reads a GDB register of a thread: from its interrupt frame (up to ss) or its
 * FP store; ds, es, fs and gs aren't saved.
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
 * - @hlrid{HLRQ_GDB_X86_64_JA_GDB_REGISTER_GET_01}: If @p regno is a register
 *   up to SS and the thread has an interrupt frame, or @p regno is a register
 *   of the floating point unit and the thread has a floating point store,
 *   @p ja_gdb_register_get() shall store the value of the register at @p value
 *   and return @p{TRUE}.
 *   @traced_from{SRQ_JET_DBG_004}
 *   @traces_to{LLRQ_GDB_X86_64_JA_GDB_REGISTER_GET_01,
 *     LLRQ_GDB_X86_64_JA_GDB_REGISTER_GET_04}
 * - @hlrid{HLRQ_GDB_X86_64_JA_GDB_REGISTER_GET_02}: If @p regno is a register
 *   up to SS and the thread has no interrupt frame, is DS, ES, FS or GS (which
 *   are not saved), or is a register of the floating point unit and the thread
 *   has no floating point store or there is no such register,
 *   @p ja_gdb_register_get() shall return @p{FALSE} without storing a value.
 *   @traced_from{SRQ_JET_DBG_004}
 *   @traces_to{LLRQ_GDB_X86_64_JA_GDB_REGISTER_GET_02,
 *     LLRQ_GDB_X86_64_JA_GDB_REGISTER_GET_03,
 *     LLRQ_GDB_X86_64_JA_GDB_REGISTER_GET_05}
 *
 * @llr
 * - @llrid{LLRQ_GDB_X86_64_JA_GDB_REGISTER_GET_01}: If @p regno is not greater
 *   than @p{REG_SS} and @p ctx is not NULL, @p ja_gdb_register_get() shall
 *   store at @p value with @p put_le() the result of @p frame_register_get()
 *   for @p ctx and @p regno, in the number of bytes that
 *   @p ja_gdb_register_size() gives for @p regno, and return @p{TRUE}.
 *   @traced_from{HLRQ_GDB_X86_64_JA_GDB_REGISTER_GET_01}
 * - @llrid{LLRQ_GDB_X86_64_JA_GDB_REGISTER_GET_02}: If @p regno is not greater
 *   than @p{REG_SS} and @p ctx is NULL, @p ja_gdb_register_get() shall return
 *   @p{FALSE} without writing at @p value.
 *   @traced_from{HLRQ_GDB_X86_64_JA_GDB_REGISTER_GET_02}
 * - @llrid{LLRQ_GDB_X86_64_JA_GDB_REGISTER_GET_03}: If @p regno is greater than
 *   @p{REG_SS} and less than @p{REG_ST0}, @p ja_gdb_register_get() shall return
 *   @p{FALSE} without writing at @p value.
 *   @traced_from{HLRQ_GDB_X86_64_JA_GDB_REGISTER_GET_02}
 * - @llrid{LLRQ_GDB_X86_64_JA_GDB_REGISTER_GET_04}: If @p regno is not less
 *   than @p{REG_ST0}, @p fp is not NULL and the size that
 *   @p ja_gdb_register_size() gives for @p regno is not 0,
 *   @p ja_gdb_register_get() shall call @p fp_register_get() once with @p fp,
 *   @p regno and @p value, and return @p{TRUE}.
 *   @traced_from{HLRQ_GDB_X86_64_JA_GDB_REGISTER_GET_01}
 * - @llrid{LLRQ_GDB_X86_64_JA_GDB_REGISTER_GET_05}: If @p regno is not less
 *   than @p{REG_ST0}, and @p fp is NULL or the size that
 *   @p ja_gdb_register_size() gives for @p regno is 0, @p ja_gdb_register_get()
 *   shall return @p{FALSE} without calling @p fp_register_get().
 *   @traced_from{HLRQ_GDB_X86_64_JA_GDB_REGISTER_GET_02}
 *
 * @design
 * 1. Set @p available to @p{FALSE}.
 *    @llrref{LLRQ_GDB_X86_64_JA_GDB_REGISTER_GET_02},
 *    @llrref{LLRQ_GDB_X86_64_JA_GDB_REGISTER_GET_03},
 *    @llrref{LLRQ_GDB_X86_64_JA_GDB_REGISTER_GET_05}
 * 2. Call @p ja_gdb_register_size() with the argument @p regno, and store the
 *    result in @p size. @llrref{LLRQ_GDB_X86_64_JA_GDB_REGISTER_GET_01},
 *    @llrref{LLRQ_GDB_X86_64_JA_GDB_REGISTER_GET_04},
 *    @llrref{LLRQ_GDB_X86_64_JA_GDB_REGISTER_GET_05}
 * 3. If @p regno is less than or equal to @p{REG_SS}:
 *    @llrref{LLRQ_GDB_X86_64_JA_GDB_REGISTER_GET_01},
 *    @llrref{LLRQ_GDB_X86_64_JA_GDB_REGISTER_GET_02}
 *    1. If @p ctx is not NULL:
 *       1. Call @p put_le() with the arguments
 *          @p{frame_register_get(ctx, regno)}, @p size and @p value.
 *          @llrref{LLRQ_GDB_X86_64_JA_GDB_REGISTER_GET_01}
 *       2. Set @p available to @p{TRUE}.
 *          @llrref{LLRQ_GDB_X86_64_JA_GDB_REGISTER_GET_01}
 * 4. Otherwise, if @p regno is less than @p{REG_ST0}:
 *    @llrref{LLRQ_GDB_X86_64_JA_GDB_REGISTER_GET_03}
 * 5. Otherwise, if @p fp is not NULL and @p size is not equal to @p{0U}:
 *    @llrref{LLRQ_GDB_X86_64_JA_GDB_REGISTER_GET_04},
 *    @llrref{LLRQ_GDB_X86_64_JA_GDB_REGISTER_GET_05}
 *    1. Call @p fp_register_get() with the arguments @p fp, @p regno and
 *       @p value. @llrref{LLRQ_GDB_X86_64_JA_GDB_REGISTER_GET_04}
 *    2. Set @p available to @p{TRUE}.
 *       @llrref{LLRQ_GDB_X86_64_JA_GDB_REGISTER_GET_04}
 * 6. Return @p available. @llrref{LLRQ_GDB_X86_64_JA_GDB_REGISTER_GET_01},
 *    @llrref{LLRQ_GDB_X86_64_JA_GDB_REGISTER_GET_02},
 *    @llrref{LLRQ_GDB_X86_64_JA_GDB_REGISTER_GET_03},
 *    @llrref{LLRQ_GDB_X86_64_JA_GDB_REGISTER_GET_04},
 *    @llrref{LLRQ_GDB_X86_64_JA_GDB_REGISTER_GET_05}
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

    if (regno <= REG_SS)
    {
        if (ctx != NULL)
        {
            put_le(frame_register_get(ctx, regno), size, value);
            available = TRUE;
        }
    }
    else if (regno < REG_ST0)
    {
        // ds, es, fs and gs aren't saved on entry to the kernel.
    }
    else if ((fp != NULL) && (size != 0U))
    {
        fp_register_get(fp, regno, value);
        available = TRUE;
    }
    else
    {
        // No floating point registers, or no such register.
    }

    return available;
}

/**
 * @funcname ja_gdb_register_set
 *
 * @description
 * Writes a GDB register of a thread: into its interrupt frame (up to eflags) or
 * its FP store; segment registers are never changed.
 *
 * @params
 * @table
 * @row{ctx, interrupt_frame *, [out] The thread's registers, or NULL.}
 * @row{fp, jet_fp_store_t *, [in] The thread's FP store, or NULL.}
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
 * - @hlrid{HLRQ_GDB_X86_64_JA_GDB_REGISTER_SET_01}: If @p regno is a register
 *   up to EFLAGS and the thread has an interrupt frame, or a register of the
 *   floating point unit and the thread has a floating point store,
 *   @p ja_gdb_register_set() shall write the value at @p value into the
 *   register and return @p{TRUE}.
 *   @traced_from{SRQ_JET_DBG_004}
 *   @traces_to{LLRQ_GDB_X86_64_JA_GDB_REGISTER_SET_01,
 *     LLRQ_GDB_X86_64_JA_GDB_REGISTER_SET_04}
 * - @hlrid{HLRQ_GDB_X86_64_JA_GDB_REGISTER_SET_02}: If @p regno is a register
 *   up to EFLAGS and the thread has no interrupt frame, is a segment register,
 *   or is a register of the floating point unit and the thread has no floating
 *   point store or there is no such register, @p ja_gdb_register_set() shall
 *   return @p{FALSE} without writing a register.
 *   @traced_from{SRQ_JET_DBG_004}
 *   @traces_to{LLRQ_GDB_X86_64_JA_GDB_REGISTER_SET_02,
 *     LLRQ_GDB_X86_64_JA_GDB_REGISTER_SET_03,
 *     LLRQ_GDB_X86_64_JA_GDB_REGISTER_SET_05}
 *
 * @llr
 * - @llrid{LLRQ_GDB_X86_64_JA_GDB_REGISTER_SET_01}: If @p regno is not greater
 *   than @p{REG_EFLAGS} and @p ctx is not NULL, @p ja_gdb_register_set() shall
 *   call @p frame_register_set() once with @p ctx, @p regno and the value of
 *   the bytes at @p value (@p get_le(), in the number of bytes that
 *   @p ja_gdb_register_size() gives for @p regno), and return @p{TRUE}.
 *   @traced_from{HLRQ_GDB_X86_64_JA_GDB_REGISTER_SET_01}
 * - @llrid{LLRQ_GDB_X86_64_JA_GDB_REGISTER_SET_02}: If @p regno is not greater
 *   than @p{REG_EFLAGS} and @p ctx is NULL, @p ja_gdb_register_set() shall
 *   return @p{FALSE} without calling @p frame_register_set().
 *   @traced_from{HLRQ_GDB_X86_64_JA_GDB_REGISTER_SET_02}
 * - @llrid{LLRQ_GDB_X86_64_JA_GDB_REGISTER_SET_03}: If @p regno is greater than
 *   @p{REG_EFLAGS} and less than @p{REG_ST0}, @p ja_gdb_register_set() shall
 *   return @p{FALSE} without writing a register.
 *   @traced_from{HLRQ_GDB_X86_64_JA_GDB_REGISTER_SET_02}
 * - @llrid{LLRQ_GDB_X86_64_JA_GDB_REGISTER_SET_04}: If @p regno is not less
 *   than @p{REG_ST0}, @p fp is not NULL and the size that
 *   @p ja_gdb_register_size() gives for @p regno is not 0,
 *   @p ja_gdb_register_set() shall call @p fp_register_set() once with @p fp,
 *   @p regno and @p value, and return @p{TRUE}.
 *   @traced_from{HLRQ_GDB_X86_64_JA_GDB_REGISTER_SET_01}
 * - @llrid{LLRQ_GDB_X86_64_JA_GDB_REGISTER_SET_05}: If @p regno is not less
 *   than @p{REG_ST0}, and @p fp is NULL or the size that
 *   @p ja_gdb_register_size() gives for @p regno is 0, @p ja_gdb_register_set()
 *   shall return @p{FALSE} without calling @p fp_register_set().
 *   @traced_from{HLRQ_GDB_X86_64_JA_GDB_REGISTER_SET_02}
 *
 * @design
 * 1. Set @p written to @p{FALSE}.
 *    @llrref{LLRQ_GDB_X86_64_JA_GDB_REGISTER_SET_02},
 *    @llrref{LLRQ_GDB_X86_64_JA_GDB_REGISTER_SET_03},
 *    @llrref{LLRQ_GDB_X86_64_JA_GDB_REGISTER_SET_05}
 * 2. Call @p ja_gdb_register_size() with the argument @p regno, and store the
 *    result in @p size. @llrref{LLRQ_GDB_X86_64_JA_GDB_REGISTER_SET_01},
 *    @llrref{LLRQ_GDB_X86_64_JA_GDB_REGISTER_SET_04},
 *    @llrref{LLRQ_GDB_X86_64_JA_GDB_REGISTER_SET_05}
 * 3. If @p regno is less than or equal to @p{REG_EFLAGS}:
 *    @llrref{LLRQ_GDB_X86_64_JA_GDB_REGISTER_SET_01},
 *    @llrref{LLRQ_GDB_X86_64_JA_GDB_REGISTER_SET_02}
 *    1. If @p ctx is not NULL:
 *       1. Call @p frame_register_set() with the arguments @p ctx, @p regno and
 *          @p{get_le(value, 0U, size)}.
 *          @llrref{LLRQ_GDB_X86_64_JA_GDB_REGISTER_SET_01}
 *       2. Set @p written to @p{TRUE}.
 *          @llrref{LLRQ_GDB_X86_64_JA_GDB_REGISTER_SET_01}
 * 4. Otherwise, if @p regno is less than @p{REG_ST0}:
 *    @llrref{LLRQ_GDB_X86_64_JA_GDB_REGISTER_SET_03}
 * 5. Otherwise, if @p fp is not NULL and @p size is not equal to @p{0U}:
 *    @llrref{LLRQ_GDB_X86_64_JA_GDB_REGISTER_SET_04},
 *    @llrref{LLRQ_GDB_X86_64_JA_GDB_REGISTER_SET_05}
 *    1. Call @p fp_register_set() with the arguments @p fp, @p regno and
 *       @p value. @llrref{LLRQ_GDB_X86_64_JA_GDB_REGISTER_SET_04}
 *    2. Set @p written to @p{TRUE}.
 *       @llrref{LLRQ_GDB_X86_64_JA_GDB_REGISTER_SET_04}
 * 6. Return @p written. @llrref{LLRQ_GDB_X86_64_JA_GDB_REGISTER_SET_01},
 *    @llrref{LLRQ_GDB_X86_64_JA_GDB_REGISTER_SET_02},
 *    @llrref{LLRQ_GDB_X86_64_JA_GDB_REGISTER_SET_03},
 *    @llrref{LLRQ_GDB_X86_64_JA_GDB_REGISTER_SET_04},
 *    @llrref{LLRQ_GDB_X86_64_JA_GDB_REGISTER_SET_05}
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

    if (regno <= REG_EFLAGS)
    {
        if (ctx != NULL)
        {
            frame_register_set(ctx, regno, get_le(value, 0U, size));
            written = TRUE;
        }
    }
    else if (regno < REG_ST0)
    {
        // Segment registers define the privilege level: never changed.
    }
    else if ((fp != NULL) && (size != 0U))
    {
        fp_register_set(fp, regno, value);
        written = TRUE;
    }
    else
    {
        // No floating point registers, or no such register.
    }

    return written;
}

/**
 * @funcname ja_gdb_pc_get
 *
 * @description
 * Returns the PC (rip) of a context.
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
 * - @hlrid{HLRQ_GDB_X86_64_JA_GDB_PC_GET_01}: @p ja_gdb_pc_get() shall give the
 *   program counter of a context.
 *   @traced_from{SRQ_JET_DBG_006}
 *   @traces_to{LLRQ_GDB_X86_64_JA_GDB_PC_GET_01}
 *
 * @llr
 * - @llrid{LLRQ_GDB_X86_64_JA_GDB_PC_GET_01}: @p ja_gdb_pc_get() shall return
 *   @p rip of @p ctx.
 *   @traced_from{HLRQ_GDB_X86_64_JA_GDB_PC_GET_01}
 *
 * @design
 * 1. Return @p{ctx->rip}. @llrref{LLRQ_GDB_X86_64_JA_GDB_PC_GET_01}
 *
 * @calls
 * None.
 */
uintptr_t ja_gdb_pc_get(const interrupt_frame* ctx)
{
    return ctx->rip;
}

/**
 * @funcname ja_gdb_pc_set
 *
 * @description
 * Sets the PC (rip) of a context.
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
 * - @hlrid{HLRQ_GDB_X86_64_JA_GDB_PC_SET_01}: @p ja_gdb_pc_set() shall set the
 *   program counter of a context.
 *   @traced_from{SRQ_JET_DBG_006}
 *   @traces_to{LLRQ_GDB_X86_64_JA_GDB_PC_SET_01}
 *
 * @llr
 * - @llrid{LLRQ_GDB_X86_64_JA_GDB_PC_SET_01}: @p ja_gdb_pc_set() shall set
 *   @p rip of @p ctx to @p pc.
 *   @traced_from{HLRQ_GDB_X86_64_JA_GDB_PC_SET_01}
 *
 * @design
 * 1. Set @p{ctx->rip} to @p pc. @llrref{LLRQ_GDB_X86_64_JA_GDB_PC_SET_01}
 *
 * @calls
 * None.
 */
void ja_gdb_pc_set(interrupt_frame* ctx, uintptr_t pc)
{
    ctx->rip = pc;
}

/*
 * Whether interrupts have been disabled for a single step of kernel code
 * (they are enabled again when the step is done).
 */
static pok_bool_t step_enable_interrupts = FALSE;

/**
 * @funcname insn_changes_if
 *
 * @description
 * Tells whether the instruction at the PC of a context may change the interrupt
 * flag itself: cli, sti, popf or iret, maybe after a REX or operand-size
 * prefix. If it can't be read, assume it may.
 *
 * @params
 * @table
 * @row{ctx, const interrupt_frame *, [in] The context.}
 * @endtable
 *
 * @return TRUE if it may.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{changes, pok_bool_t, Whether it may}
 * @row{code, const uint8_t *, The code, at its kernel address}
 * @row{opcode, uint32_t, The opcode}
 * @row{space_id, jet_space_id, The space of the code}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_GDB_INSN_CHANGES_IF_01}: If the instruction at the program
 *   counter of a context cannot be read, or is @p cli, @p sti, @p popf or
 *   @p iret, with or without a prefix, @p insn_changes_if() shall return
 *   @p{TRUE}.
 *   @traced_from{SRQ_JET_DBG_006}
 *   @traces_to{LLRQ_GDB_INSN_CHANGES_IF_01, LLRQ_GDB_INSN_CHANGES_IF_02,
 *     LLRQ_GDB_INSN_CHANGES_IF_03, LLRQ_GDB_INSN_CHANGES_IF_04,
 *     LLRQ_GDB_INSN_CHANGES_IF_05}
 * - @hlrid{HLRQ_GDB_INSN_CHANGES_IF_02}: If the instruction at the program
 *   counter of a context can be read and is none of these, @p insn_changes_if()
 *   shall return @p{FALSE}.
 *   @traced_from{SRQ_JET_DBG_006}
 *   @traces_to{LLRQ_GDB_INSN_CHANGES_IF_01, LLRQ_GDB_INSN_CHANGES_IF_03,
 *     LLRQ_GDB_INSN_CHANGES_IF_04, LLRQ_GDB_INSN_CHANGES_IF_06}
 *
 * @llr
 * - @llrid{LLRQ_GDB_INSN_CHANGES_IF_01}: @p insn_changes_if() shall call
 *   @p ja_addr_to_gdb_ro() once with @p rip of @p ctx, 2 and the space: the
 *   result of @p ja_space_get_current() if @p ja_gdb_context_is_user() returns
 *   true for @p ctx, and 0 if it returns false.
 *   @traced_from{HLRQ_GDB_INSN_CHANGES_IF_01, HLRQ_GDB_INSN_CHANGES_IF_02}
 * - @llrid{LLRQ_GDB_INSN_CHANGES_IF_02}: If @p ja_addr_to_gdb_ro() returns
 *   NULL, @p insn_changes_if() shall return @p{TRUE}.
 *   @traced_from{HLRQ_GDB_INSN_CHANGES_IF_01}
 * - @llrid{LLRQ_GDB_INSN_CHANGES_IF_03}: If @p ja_addr_to_gdb_ro() returns an
 *   address and the first byte there is from @p{0x40} to @p{0x4F} or is
 *   @p{0x66}, @p insn_changes_if() shall take the second byte there as the
 *   opcode.
 *   @traced_from{HLRQ_GDB_INSN_CHANGES_IF_01, HLRQ_GDB_INSN_CHANGES_IF_02}
 * - @llrid{LLRQ_GDB_INSN_CHANGES_IF_04}: If @p ja_addr_to_gdb_ro() returns an
 *   address and the first byte there is less than @p{0x40}, or is greater than
 *   @p{0x4F} and is not @p{0x66}, @p insn_changes_if() shall take the first
 *   byte there as the opcode.
 *   @traced_from{HLRQ_GDB_INSN_CHANGES_IF_01, HLRQ_GDB_INSN_CHANGES_IF_02}
 * - @llrid{LLRQ_GDB_INSN_CHANGES_IF_05}: If the opcode is @p{0xFA}, @p{0xFB},
 *   @p{0x9D} or @p{0xCF}, @p insn_changes_if() shall return @p{TRUE}.
 *   @traced_from{HLRQ_GDB_INSN_CHANGES_IF_01}
 * - @llrid{LLRQ_GDB_INSN_CHANGES_IF_06}: If the opcode is none of @p{0xFA},
 *   @p{0xFB}, @p{0x9D} and @p{0xCF}, @p insn_changes_if() shall return
 *   @p{FALSE}.
 *   @traced_from{HLRQ_GDB_INSN_CHANGES_IF_02}
 *
 * @design
 * 1. Set @p space_id to @p ja_space_get_current() if
 *    @p{ja_gdb_context_is_user(ctx)} is true, otherwise @p{0U}.
 *    @llrref{LLRQ_GDB_INSN_CHANGES_IF_01}
 * 2. Call @p ja_addr_to_gdb_ro() with the arguments @p{ctx->rip}, @p{2U} and
 *    @p space_id, and store the result in @p code.
 *    @llrref{LLRQ_GDB_INSN_CHANGES_IF_01}
 * 3. Set @p changes to @p{TRUE}. @llrref{LLRQ_GDB_INSN_CHANGES_IF_02}
 * 4. If @p code is not NULL: @llrref{LLRQ_GDB_INSN_CHANGES_IF_03},
 *    @llrref{LLRQ_GDB_INSN_CHANGES_IF_04},
 *    @llrref{LLRQ_GDB_INSN_CHANGES_IF_05}, @llrref{LLRQ_GDB_INSN_CHANGES_IF_06}
 *    1. Set @p opcode to @p{code[0]}. @llrref{LLRQ_GDB_INSN_CHANGES_IF_03},
 *       @llrref{LLRQ_GDB_INSN_CHANGES_IF_04}
 *    2. If (@p opcode is greater than or equal to @p{0x40U} and @p opcode is
 *       less than or equal to @p{0x4FU}) or @p opcode is equal to @p{0x66U}:
 *       @llrref{LLRQ_GDB_INSN_CHANGES_IF_03},
 *       @llrref{LLRQ_GDB_INSN_CHANGES_IF_04}
 *       1. Set @p opcode to @p{code[1]}. @llrref{LLRQ_GDB_INSN_CHANGES_IF_03}
 *    3. Set @p changes to
 *       @p{(opcode == 0xFAU) || (opcode == 0xFBU) || (opcode == 0x9DU) ||}
 *       @p{(opcode == 0xCFU)}. @llrref{LLRQ_GDB_INSN_CHANGES_IF_05},
 *       @llrref{LLRQ_GDB_INSN_CHANGES_IF_06}
 * 5. Return @p changes. @llrref{LLRQ_GDB_INSN_CHANGES_IF_02},
 *    @llrref{LLRQ_GDB_INSN_CHANGES_IF_05}, @llrref{LLRQ_GDB_INSN_CHANGES_IF_06}
 *
 * @calls
 * - ja_gdb_context_is_user()
 * - ja_space_get_current()
 * - ja_addr_to_gdb_ro()
 */
/*
 * Whether the instruction at the PC of 'ctx' may change the interrupt flag
 * itself: cli, sti, popf or iret, maybe after a REX or operand-size
 * prefix. If it can't be read, assume it may.
 *
 * MISRA C:2025 Rule 11.5 deviation: ja_addr_to_gdb_ro() returns the
 * kernel address of the code as a pointer to void.
 */
static pok_bool_t insn_changes_if(const interrupt_frame* ctx)
{
    jet_space_id space_id = ja_gdb_context_is_user(ctx)
        ? ja_space_get_current() : 0U;
    const uint8_t* code = ja_addr_to_gdb_ro(ctx->rip, 2U, space_id);
    pok_bool_t changes = TRUE;

    if (code != NULL)
    {
        uint32_t opcode = code[0];

        if (((opcode >= 0x40U) && (opcode <= 0x4FU)) || (opcode == 0x66U)) {
            opcode = code[1];
        }
        changes = (opcode == 0xFAU) || (opcode == 0xFBU) || (opcode == 0x9DU)
            || (opcode == 0xCFU);
    }

    return changes;
}

/**
 * @funcname ja_gdb_single_step
 *
 * @description
 * Sets or clears the single step (trap flag) of a context. GDB steps one thread
 * and expects no other to run meanwhile: interrupts are disabled for the step
 * (unless the instruction changes the flag itself), so it is done before the
 * scheduler may switch.
 *
 * @params
 * @table
 * @row{ctx, interrupt_frame *, [in,out] The context.}
 * @row{enable, pok_bool_t, [in] TRUE to step, FALSE to stop stepping.}
 * @endtable
 *
 * @globals
 * @table
 * @row{step_enable_interrupts, pok_bool_t, Whether interrupts were disabled for
 *   a step of kernel code}
 * @endtable
 *
 * @locals
 * None.
 *
 * @hlr
 * - @hlrid{HLRQ_GDB_X86_64_JA_GDB_SINGLE_STEP_01}: @p ja_gdb_single_step()
 *   shall make a context run one instruction and stop, with interrupts disabled
 *   for the step so that no other thread runs, unless the instruction changes
 *   the interrupt flag itself.
 *   @traced_from{SRQ_JET_DBG_006}
 *   @traces_to{LLRQ_GDB_X86_64_JA_GDB_SINGLE_STEP_01,
 *     LLRQ_GDB_X86_64_JA_GDB_SINGLE_STEP_02,
 *     LLRQ_GDB_X86_64_JA_GDB_SINGLE_STEP_03,
 *     LLRQ_GDB_X86_64_JA_GDB_SINGLE_STEP_04}
 *
 * @llr
 * - @llrid{LLRQ_GDB_X86_64_JA_GDB_SINGLE_STEP_01}: If @p enable is true,
 *   @p ja_gdb_single_step() shall set @p{RFLAGS_TF} in @p rflags of @p ctx.
 *   @traced_from{HLRQ_GDB_X86_64_JA_GDB_SINGLE_STEP_01}
 * - @llrid{LLRQ_GDB_X86_64_JA_GDB_SINGLE_STEP_02}: If @p enable is true,
 *   @p{RFLAGS_IF} is set in @p rflags of @p ctx and @p insn_changes_if()
 *   returns false for @p ctx, @p ja_gdb_single_step() shall clear @p{RFLAGS_IF}
 *   in @p rflags of @p ctx, and set @p step_enable_interrupts to true if
 *   @p ja_gdb_context_is_user() returns false for @p ctx, and to false if it
 *   returns true.
 *   @traced_from{HLRQ_GDB_X86_64_JA_GDB_SINGLE_STEP_01}
 * - @llrid{LLRQ_GDB_X86_64_JA_GDB_SINGLE_STEP_03}: If @p enable is true, and
 *   @p{RFLAGS_IF} is not set in @p rflags of @p ctx or @p insn_changes_if()
 *   returns true for @p ctx, @p ja_gdb_single_step() shall leave @p{RFLAGS_IF}
 *   as it is and set @p step_enable_interrupts to @p{FALSE}.
 *   @traced_from{HLRQ_GDB_X86_64_JA_GDB_SINGLE_STEP_01}
 * - @llrid{LLRQ_GDB_X86_64_JA_GDB_SINGLE_STEP_04}: If @p enable is false,
 *   @p ja_gdb_single_step() shall clear @p{RFLAGS_TF} in @p rflags of @p ctx
 *   and leave @p step_enable_interrupts as it is.
 *   @traced_from{HLRQ_GDB_X86_64_JA_GDB_SINGLE_STEP_01}
 *
 * @design
 * 1. If @p enable is true: @llrref{LLRQ_GDB_X86_64_JA_GDB_SINGLE_STEP_01},
 *    @llrref{LLRQ_GDB_X86_64_JA_GDB_SINGLE_STEP_02},
 *    @llrref{LLRQ_GDB_X86_64_JA_GDB_SINGLE_STEP_03}
 *    1. Set the bits @p{RFLAGS_TF} in @p{ctx->rflags}.
 *       @llrref{LLRQ_GDB_X86_64_JA_GDB_SINGLE_STEP_01}
 *    2. Set @p step_enable_interrupts to @p{FALSE}.
 *       @llrref{LLRQ_GDB_X86_64_JA_GDB_SINGLE_STEP_02},
 *       @llrref{LLRQ_GDB_X86_64_JA_GDB_SINGLE_STEP_03}
 *    3. If @p{(ctx->rflags & RFLAGS_IF)} is not equal to @p{0U} and
 *       @p{insn_changes_if(ctx)} is false:
 *       @llrref{LLRQ_GDB_X86_64_JA_GDB_SINGLE_STEP_02},
 *       @llrref{LLRQ_GDB_X86_64_JA_GDB_SINGLE_STEP_03}
 *       1. Keep only the bits @p{~(uint64_t)RFLAGS_IF} of @p{ctx->rflags}.
 *          @llrref{LLRQ_GDB_X86_64_JA_GDB_SINGLE_STEP_02}
 *       2. Set @p step_enable_interrupts to @p{!ja_gdb_context_is_user(ctx)}.
 *          @llrref{LLRQ_GDB_X86_64_JA_GDB_SINGLE_STEP_02}
 * 2. Otherwise: @llrref{LLRQ_GDB_X86_64_JA_GDB_SINGLE_STEP_04}
 *    1. Keep only the bits @p{~(uint64_t)RFLAGS_TF} of @p{ctx->rflags}.
 *
 * @calls
 * - insn_changes_if()
 * - ja_gdb_context_is_user()
 */
void ja_gdb_single_step(interrupt_frame* ctx,
    pok_bool_t enable)
{
    if (enable)
    {
        ctx->rflags |= RFLAGS_TF;

        /*
         * GDB steps one thread and expects no other to run meanwhile:
         * with interrupts disabled (the timer interrupt is pending after a
         * stop), the step is done before the scheduler may switch.
         */
        step_enable_interrupts = FALSE;
        if (((ctx->rflags & RFLAGS_IF) != 0U) && !insn_changes_if(ctx))
        {
            ctx->rflags &= ~(uint64_t)RFLAGS_IF;
            step_enable_interrupts = !ja_gdb_context_is_user(ctx);
        }
    }
    else
    {
        ctx->rflags &= ~(uint64_t)RFLAGS_TF;
    }
}

/**
 * @funcname ja_gdb_context_is_user
 *
 * @description
 * Tells whether a context runs in user space (CPL 3).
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
 * - @hlrid{HLRQ_GDB_X86_64_JA_GDB_CONTEXT_IS_USER_01}: If a context runs in
 *   user mode (privilege level 3), @p ja_gdb_context_is_user() shall return
 *   true.
 *   @traced_from{SRQ_JET_DBG_002}
 *   @traces_to{LLRQ_GDB_X86_64_JA_GDB_CONTEXT_IS_USER_01}
 * - @hlrid{HLRQ_GDB_X86_64_JA_GDB_CONTEXT_IS_USER_02}: If a context runs in
 *   kernel mode, @p ja_gdb_context_is_user() shall return false.
 *   @traced_from{SRQ_JET_DBG_002}
 *   @traces_to{LLRQ_GDB_X86_64_JA_GDB_CONTEXT_IS_USER_02}
 *
 * @llr
 * - @llrid{LLRQ_GDB_X86_64_JA_GDB_CONTEXT_IS_USER_01}: If the low 2 bits of
 *   @p cs of @p ctx are 3, @p ja_gdb_context_is_user() shall return true.
 *   @traced_from{HLRQ_GDB_X86_64_JA_GDB_CONTEXT_IS_USER_01}
 * - @llrid{LLRQ_GDB_X86_64_JA_GDB_CONTEXT_IS_USER_02}: If the low 2 bits of
 *   @p cs of @p ctx are not 3, @p ja_gdb_context_is_user() shall return false.
 *   @traced_from{HLRQ_GDB_X86_64_JA_GDB_CONTEXT_IS_USER_02}
 *
 * @design
 * 1. Return @p{(ctx->cs & 3U) == 3U}.
 *    @llrref{LLRQ_GDB_X86_64_JA_GDB_CONTEXT_IS_USER_01},
 *    @llrref{LLRQ_GDB_X86_64_JA_GDB_CONTEXT_IS_USER_02}
 *
 * @calls
 * None.
 */
pok_bool_t ja_gdb_context_is_user(const interrupt_frame* ctx)
{
    return (ctx->cs & 3U) == 3U;
}

/**
 * @funcname ja_gdb_sync_icache
 *
 * @description
 * Makes code written by GDB visible to instruction fetch: nothing to do on x86
 * (instruction fetch sees stores, and iretq serializes the processor).
 *
 * @params
 * @table
 * @row{addr, void *, [in] The code (not used).}
 * @row{size, size_t, [in] Its size (not used).}
 * @endtable
 *
 * @globals
 * None.
 *
 * @locals
 * None.
 *
 * @hlr
 * - @hlrid{HLRQ_GDB_X86_64_JA_GDB_SYNC_ICACHE_01}: @p ja_gdb_sync_icache()
 *   shall make code that the debugger wrote visible to the instruction fetch,
 *   which needs nothing on x86_64.
 *   @traced_from{SRQ_JET_DBG_004}
 *   @traces_to{LLRQ_GDB_X86_64_JA_GDB_SYNC_ICACHE_01}
 *
 * @llr
 * - @llrid{LLRQ_GDB_X86_64_JA_GDB_SYNC_ICACHE_01}: @p ja_gdb_sync_icache()
 *   shall return without reading or writing memory.
 *   @traced_from{HLRQ_GDB_X86_64_JA_GDB_SYNC_ICACHE_01}
 *
 * @design
 * 1. Do nothing. @llrref{LLRQ_GDB_X86_64_JA_GDB_SYNC_ICACHE_01}
 *
 * @calls
 * None.
 */
void ja_gdb_sync_icache(void* addr, size_t size)
{
    /*
     * Instruction fetch sees stores on x86, and the return from the
     * exception (iretq) serializes the processor.
     */
    (void) addr;
    (void) size;
}

static hw_slot_t hw_slots[JA_GDB_HW_SLOTS];

/**
 * @funcname hw_area_supported
 *
 * @description
 * Tells whether the debug registers can watch an area: 1 byte for an
 * instruction breakpoint, an aligned 1, 2, 4 or 8 bytes for a watchpoint.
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
 * - @hlrid{HLRQ_GDB_X86_64_HW_AREA_SUPPORTED_01}: If the area is 1 byte for an
 *   instruction breakpoint, or 1, 2, 4 or 8 bytes aligned on their size for a
 *   watchpoint, @p hw_area_supported() shall return true.
 *   @traced_from{SRQ_JET_DBG_005}
 *   @traces_to{LLRQ_GDB_X86_64_HW_AREA_SUPPORTED_01,
 *     LLRQ_GDB_X86_64_HW_AREA_SUPPORTED_03}
 * - @hlrid{HLRQ_GDB_X86_64_HW_AREA_SUPPORTED_02}: If the area is not 1 byte for
 *   an instruction breakpoint, or is not 1, 2, 4 or 8 bytes aligned on its size
 *   for a watchpoint, @p hw_area_supported() shall return false.
 *   @traced_from{SRQ_JET_DBG_005}
 *   @traces_to{LLRQ_GDB_X86_64_HW_AREA_SUPPORTED_02,
 *     LLRQ_GDB_X86_64_HW_AREA_SUPPORTED_04}
 *
 * @llr
 * - @llrid{LLRQ_GDB_X86_64_HW_AREA_SUPPORTED_01}: If @p type is
 *   @p{JA_GDB_HW_EXEC} and @p len is 1, @p hw_area_supported() shall return
 *   true.
 *   @traced_from{HLRQ_GDB_X86_64_HW_AREA_SUPPORTED_01}
 * - @llrid{LLRQ_GDB_X86_64_HW_AREA_SUPPORTED_02}: If @p type is
 *   @p{JA_GDB_HW_EXEC} and @p len is not 1, @p hw_area_supported() shall return
 *   false.
 *   @traced_from{HLRQ_GDB_X86_64_HW_AREA_SUPPORTED_02}
 * - @llrid{LLRQ_GDB_X86_64_HW_AREA_SUPPORTED_03}: If @p type is not
 *   @p{JA_GDB_HW_EXEC}, @p len is 1, 2, 4 or 8, and @p addr is a multiple of
 *   @p len, @p hw_area_supported() shall return true.
 *   @traced_from{HLRQ_GDB_X86_64_HW_AREA_SUPPORTED_01}
 * - @llrid{LLRQ_GDB_X86_64_HW_AREA_SUPPORTED_04}: If @p type is not
 *   @p{JA_GDB_HW_EXEC}, and @p len is none of 1, 2, 4 and 8 or @p addr is not a
 *   multiple of @p len, @p hw_area_supported() shall return false.
 *   @traced_from{HLRQ_GDB_X86_64_HW_AREA_SUPPORTED_02}
 *
 * @design
 * 1. If @p type is equal to @p{JA_GDB_HW_EXEC}:
 *    @llrref{LLRQ_GDB_X86_64_HW_AREA_SUPPORTED_01},
 *    @llrref{LLRQ_GDB_X86_64_HW_AREA_SUPPORTED_02}
 *    1. Set @p{supported} to @p{(len == 1U)}.
 * 2. Otherwise: @llrref{LLRQ_GDB_X86_64_HW_AREA_SUPPORTED_03},
 *    @llrref{LLRQ_GDB_X86_64_HW_AREA_SUPPORTED_04}
 *    1. Set @p{supported} to @p{((len == 1U) || (len == 2U) || (len == 4U) ||
 *       (len == 8U)) && ((addr} @p{% len) == 0U)}.
 * 3. Return @p{supported}. @llrref{LLRQ_GDB_X86_64_HW_AREA_SUPPORTED_01},
 *    @llrref{LLRQ_GDB_X86_64_HW_AREA_SUPPORTED_02},
 *    @llrref{LLRQ_GDB_X86_64_HW_AREA_SUPPORTED_03},
 *    @llrref{LLRQ_GDB_X86_64_HW_AREA_SUPPORTED_04}
 *
 * @calls
 * None.
 */
static pok_bool_t hw_area_supported(ja_gdb_hw_type_e type,
    uintptr_t addr, size_t len)
{
    pok_bool_t supported;

    if (type == JA_GDB_HW_EXEC) {
        // GDB's breakpoint kind on x86 is 1 (the size of int3).
        supported = (len == 1U);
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
 * - @hlrid{HLRQ_GDB_X86_64_HW_SLOT_IS_01}: If a slot is used for the hardware
 *   breakpoint or watchpoint of the type, address, length and space given,
 *   @p hw_slot_is() shall return true.
 *   @traced_from{SRQ_JET_DBG_005}
 *   @traces_to{LLRQ_GDB_X86_64_HW_SLOT_IS_01}
 * - @hlrid{HLRQ_GDB_X86_64_HW_SLOT_IS_02}: If a slot is free or used for
 *   another hardware breakpoint or watchpoint, @p hw_slot_is() shall return
 *   false.
 *   @traced_from{SRQ_JET_DBG_005}
 *   @traces_to{LLRQ_GDB_X86_64_HW_SLOT_IS_02}
 *
 * @llr
 * - @llrid{LLRQ_GDB_X86_64_HW_SLOT_IS_01}: If @p used of @p slot is true and
 *   its @p type, @p addr, @p len and @p space_id are equal to the arguments of
 *   the same names, @p hw_slot_is() shall return true.
 *   @traced_from{HLRQ_GDB_X86_64_HW_SLOT_IS_01}
 * - @llrid{LLRQ_GDB_X86_64_HW_SLOT_IS_02}: If @p used of @p slot is false, or
 *   its @p type, its @p addr, its @p len or its @p space_id differs from the
 *   argument of the same name, @p hw_slot_is() shall return false.
 *   @traced_from{HLRQ_GDB_X86_64_HW_SLOT_IS_02}
 *
 * @design
 * 1. Return @p{slot->used && (slot->type == type) && (slot->addr == addr) &&
 *    (slot->len} @p{== len) && (slot->space_id == space_id)}.
 *    @llrref{LLRQ_GDB_X86_64_HW_SLOT_IS_01},
 *    @llrref{LLRQ_GDB_X86_64_HW_SLOT_IS_02}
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
 * @table
 * @row{hw_slots, hw_slot_t[4], The hardware breakpoints and watchpoints}
 * @endtable
 *
 * @locals
 * @table
 * @row{i, uint32_t, The index of a slot}
 * @row{inserted, pok_bool_t, Whether it is in place}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_GDB_X86_64_JA_GDB_HW_INSERT_01}: If the debug registers support
 *   the area of a hardware breakpoint or watchpoint, and it is in place or a
 *   slot is free, @p ja_gdb_hw_insert() shall keep it or put it into the first
 *   free slot, and return @p{TRUE}.
 *   @traced_from{SRQ_JET_DBG_005}
 *   @traces_to{LLRQ_GDB_X86_64_JA_GDB_HW_INSERT_02,
 *     LLRQ_GDB_X86_64_JA_GDB_HW_INSERT_03}
 * - @hlrid{HLRQ_GDB_X86_64_JA_GDB_HW_INSERT_02}: If the debug registers do not
 *   support the area, or the breakpoint or watchpoint is not in place and no
 *   slot is free, @p ja_gdb_hw_insert() shall return @p{FALSE} without changing
 *   the slots.
 *   @traced_from{SRQ_JET_DBG_005}
 *   @traces_to{LLRQ_GDB_X86_64_JA_GDB_HW_INSERT_01,
 *     LLRQ_GDB_X86_64_JA_GDB_HW_INSERT_04}
 *
 * @llr
 * - @llrid{LLRQ_GDB_X86_64_JA_GDB_HW_INSERT_01}: If @p hw_area_supported()
 *   returns false for @p type, @p addr and @p len, @p ja_gdb_hw_insert() shall
 *   return @p{FALSE} and leave @p hw_slots as it is.
 *   @traced_from{HLRQ_GDB_X86_64_JA_GDB_HW_INSERT_02}
 * - @llrid{LLRQ_GDB_X86_64_JA_GDB_HW_INSERT_02}: If @p hw_area_supported()
 *   returns true and @p hw_slot_is() returns true for one of the
 *   @p{JA_GDB_HW_SLOTS} elements of @p hw_slots and @p type, @p addr, @p len
 *   and @p space_id, @p ja_gdb_hw_insert() shall return @p{TRUE} and leave
 *   @p hw_slots as it is.
 *   @traced_from{HLRQ_GDB_X86_64_JA_GDB_HW_INSERT_01}
 * - @llrid{LLRQ_GDB_X86_64_JA_GDB_HW_INSERT_03}: If @p hw_area_supported()
 *   returns true, @p hw_slot_is() returns false for every element of
 *   @p hw_slots, and @p used of an element is false, @p ja_gdb_hw_insert()
 *   shall set, in the first such element, @p used to @p{TRUE} and @p type,
 *   @p addr, @p len and @p space_id to the arguments of the same names, and
 *   return @p{TRUE}.
 *   @traced_from{HLRQ_GDB_X86_64_JA_GDB_HW_INSERT_01}
 * - @llrid{LLRQ_GDB_X86_64_JA_GDB_HW_INSERT_04}: If @p hw_area_supported()
 *   returns true, @p hw_slot_is() returns false for every element of
 *   @p hw_slots, and @p used of every element is true, @p ja_gdb_hw_insert()
 *   shall return @p{FALSE} and leave @p hw_slots as it is.
 *   @traced_from{HLRQ_GDB_X86_64_JA_GDB_HW_INSERT_02}
 *
 * @design
 * 1. Set @p inserted to @p{FALSE}.
 *    @llrref{LLRQ_GDB_X86_64_JA_GDB_HW_INSERT_01},
 *    @llrref{LLRQ_GDB_X86_64_JA_GDB_HW_INSERT_02},
 *    @llrref{LLRQ_GDB_X86_64_JA_GDB_HW_INSERT_03},
 *    @llrref{LLRQ_GDB_X86_64_JA_GDB_HW_INSERT_04}
 * 2. If @p{hw_area_supported(type, addr, len)} is true:
 *    @llrref{LLRQ_GDB_X86_64_JA_GDB_HW_INSERT_01},
 *    @llrref{LLRQ_GDB_X86_64_JA_GDB_HW_INSERT_02},
 *    @llrref{LLRQ_GDB_X86_64_JA_GDB_HW_INSERT_03},
 *    @llrref{LLRQ_GDB_X86_64_JA_GDB_HW_INSERT_04}
 *    1. Set @p i to @p{0U}; then while @p i is less than @p{JA_GDB_HW_SLOTS},
 *       repeat (after each pass: increment @p i):
 *       @llrref{LLRQ_GDB_X86_64_JA_GDB_HW_INSERT_02},
 *       @llrref{LLRQ_GDB_X86_64_JA_GDB_HW_INSERT_03},
 *       @llrref{LLRQ_GDB_X86_64_JA_GDB_HW_INSERT_04}
 *       1. If @p{hw_slot_is(&hw_slots[i], type, addr, len, space_id)} is true:
 *          @llrref{LLRQ_GDB_X86_64_JA_GDB_HW_INSERT_02}
 *          1. Set @p inserted to @p{TRUE}.
 *    2. Set @p i to @p{0U}; then while @p i is less than @p{JA_GDB_HW_SLOTS}
 *       and @p inserted is false, repeat (after each pass: increment @p i):
 *       @llrref{LLRQ_GDB_X86_64_JA_GDB_HW_INSERT_03},
 *       @llrref{LLRQ_GDB_X86_64_JA_GDB_HW_INSERT_04}
 *       1. If @p{hw_slots[i].used} is false:
 *          1. Set @p{hw_slots[i].used} to @p{TRUE}.
 *             @llrref{LLRQ_GDB_X86_64_JA_GDB_HW_INSERT_03}
 *          2. Set @p{hw_slots[i].type} to @p type.
 *             @llrref{LLRQ_GDB_X86_64_JA_GDB_HW_INSERT_03}
 *          3. Set @p{hw_slots[i].addr} to @p addr.
 *             @llrref{LLRQ_GDB_X86_64_JA_GDB_HW_INSERT_03}
 *          4. Set @p{hw_slots[i].len} to @p len.
 *             @llrref{LLRQ_GDB_X86_64_JA_GDB_HW_INSERT_03}
 *          5. Set @p{hw_slots[i].space_id} to @p space_id.
 *             @llrref{LLRQ_GDB_X86_64_JA_GDB_HW_INSERT_03}
 *          6. Set @p inserted to @p{TRUE}.
 *             @llrref{LLRQ_GDB_X86_64_JA_GDB_HW_INSERT_03}
 * 3. Return @p inserted. @llrref{LLRQ_GDB_X86_64_JA_GDB_HW_INSERT_01},
 *    @llrref{LLRQ_GDB_X86_64_JA_GDB_HW_INSERT_02},
 *    @llrref{LLRQ_GDB_X86_64_JA_GDB_HW_INSERT_03},
 *    @llrref{LLRQ_GDB_X86_64_JA_GDB_HW_INSERT_04}
 *
 * @calls
 * - hw_area_supported()
 * - hw_slot_is()
 */
pok_bool_t ja_gdb_hw_insert(ja_gdb_hw_type_e type, uintptr_t addr,
    size_t len, jet_space_id space_id)
{
    pok_bool_t inserted = FALSE;

    if (hw_area_supported(type, addr, len))
    {
        for (uint32_t i = 0U; i < JA_GDB_HW_SLOTS; i++)
        {
            if (hw_slot_is(&hw_slots[i], type, addr, len, space_id)) {
                inserted = TRUE; // Already there.
            }
        }

        for (uint32_t i = 0U; (i < JA_GDB_HW_SLOTS) && !inserted; i++)
        {
            if (!hw_slots[i].used)
            {
                hw_slots[i].used = TRUE;
                hw_slots[i].type = type;
                hw_slots[i].addr = addr;
                hw_slots[i].len = len;
                hw_slots[i].space_id = space_id;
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
 * @table
 * @row{hw_slots, hw_slot_t[4], The hardware breakpoints and watchpoints}
 * @endtable
 *
 * @locals
 * @table
 * @row{i, uint32_t, The index of a slot}
 * @row{removed, pok_bool_t, Whether it was removed}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_GDB_X86_64_JA_GDB_HW_REMOVE_01}: If the hardware breakpoint or
 *   watchpoint is in place, @p ja_gdb_hw_remove() shall remove it and return
 *   @p{TRUE}.
 *   @traced_from{SRQ_JET_DBG_005}
 *   @traces_to{LLRQ_GDB_X86_64_JA_GDB_HW_REMOVE_01,
 *     LLRQ_GDB_X86_64_JA_GDB_HW_REMOVE_02}
 * - @hlrid{HLRQ_GDB_X86_64_JA_GDB_HW_REMOVE_02}: If the hardware breakpoint or
 *   watchpoint is not in place, @p ja_gdb_hw_remove() shall return @p{FALSE}
 *   without changing the slots.
 *   @traced_from{SRQ_JET_DBG_005}
 *   @traces_to{LLRQ_GDB_X86_64_JA_GDB_HW_REMOVE_03}
 *
 * @llr
 * - @llrid{LLRQ_GDB_X86_64_JA_GDB_HW_REMOVE_01}: For each of the
 *   @p{JA_GDB_HW_SLOTS} elements of @p hw_slots for which @p hw_slot_is()
 *   returns true with @p type, @p addr, @p len and @p space_id,
 *   @p ja_gdb_hw_remove() shall set @p used to @p{FALSE}.
 *   @traced_from{HLRQ_GDB_X86_64_JA_GDB_HW_REMOVE_01}
 * - @llrid{LLRQ_GDB_X86_64_JA_GDB_HW_REMOVE_02}: If @p hw_slot_is() returns
 *   true for at least one element of @p hw_slots, @p ja_gdb_hw_remove() shall
 *   return @p{TRUE}.
 *   @traced_from{HLRQ_GDB_X86_64_JA_GDB_HW_REMOVE_01}
 * - @llrid{LLRQ_GDB_X86_64_JA_GDB_HW_REMOVE_03}: If @p hw_slot_is() returns
 *   false for every element of @p hw_slots, @p ja_gdb_hw_remove() shall return
 *   @p{FALSE} and leave @p hw_slots as it is.
 *   @traced_from{HLRQ_GDB_X86_64_JA_GDB_HW_REMOVE_02}
 *
 * @design
 * 1. Set @p removed to @p{FALSE}. @llrref{LLRQ_GDB_X86_64_JA_GDB_HW_REMOVE_02},
 *    @llrref{LLRQ_GDB_X86_64_JA_GDB_HW_REMOVE_03}
 * 2. Set @p i to @p{0U}; then while @p i is less than @p{JA_GDB_HW_SLOTS},
 *    repeat (after each pass: increment @p i):
 *    @llrref{LLRQ_GDB_X86_64_JA_GDB_HW_REMOVE_01},
 *    @llrref{LLRQ_GDB_X86_64_JA_GDB_HW_REMOVE_02},
 *    @llrref{LLRQ_GDB_X86_64_JA_GDB_HW_REMOVE_03}
 *    1. If @p{hw_slot_is(&hw_slots[i], type, addr, len, space_id)} is true:
 *       @llrref{LLRQ_GDB_X86_64_JA_GDB_HW_REMOVE_01},
 *       @llrref{LLRQ_GDB_X86_64_JA_GDB_HW_REMOVE_02}
 *       1. Set @p{hw_slots[i].used} to @p{FALSE}.
 *       2. Set @p removed to @p{TRUE}.
 * 3. Return @p removed. @llrref{LLRQ_GDB_X86_64_JA_GDB_HW_REMOVE_02},
 *    @llrref{LLRQ_GDB_X86_64_JA_GDB_HW_REMOVE_03}
 *
 * @calls
 * - hw_slot_is()
 */
pok_bool_t ja_gdb_hw_remove(ja_gdb_hw_type_e type, uintptr_t addr,
    size_t len, jet_space_id space_id)
{
    pok_bool_t removed = FALSE;

    for (uint32_t i = 0U; i < JA_GDB_HW_SLOTS; i++)
    {
        if (hw_slot_is(&hw_slots[i], type, addr, len, space_id))
        {
            hw_slots[i].used = FALSE;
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
 * @row{hw_slots, hw_slot_t[4], The hardware breakpoints and watchpoints}
 * @endtable
 *
 * @locals
 * @table
 * @row{i, uint32_t, The index of a slot}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_GDB_X86_64_JA_GDB_HW_REMOVE_ALL_01}: @p ja_gdb_hw_remove_all()
 *   shall remove every hardware breakpoint and watchpoint.
 *   @traced_from{SRQ_JET_DBG_015}
 *   @traces_to{LLRQ_GDB_X86_64_JA_GDB_HW_REMOVE_ALL_01}
 *
 * @llr
 * - @llrid{LLRQ_GDB_X86_64_JA_GDB_HW_REMOVE_ALL_01}: @p ja_gdb_hw_remove_all()
 *   shall set @p used of each of the @p{JA_GDB_HW_SLOTS} elements of
 *   @p hw_slots to @p{FALSE}.
 *   @traced_from{HLRQ_GDB_X86_64_JA_GDB_HW_REMOVE_ALL_01}
 *
 * @design
 * 1. Set @p i to @p{0U}; then while @p i is less than @p{JA_GDB_HW_SLOTS},
 *    repeat (after each pass: increment @p i):
 *    @llrref{LLRQ_GDB_X86_64_JA_GDB_HW_REMOVE_ALL_01}
 *    1. Set @p{hw_slots[i].used} to @p{FALSE}.
 *
 * @calls
 * None.
 */
void ja_gdb_hw_remove_all(void)
{
    for (uint32_t i = 0U; i < JA_GDB_HW_SLOTS; i++)
    {
        hw_slots[i].used = FALSE;
    }
}

/**
 * @funcname ja_gdb_hw_enter
 *
 * @description
 * Disables the debug registers while the GDB server runs (it mustn't hit them).
 *
 * @globals
 * None.
 *
 * @locals
 * None.
 *
 * @hlr
 * - @hlrid{HLRQ_GDB_X86_64_JA_GDB_HW_ENTER_01}: @p ja_gdb_hw_enter() shall
 *   disable the debug registers while the GDB server runs.
 *   @traced_from{SRQ_JET_DBG_005}
 *   @traces_to{LLRQ_GDB_X86_64_JA_GDB_HW_ENTER_01}
 *
 * @llr
 * - @llrid{LLRQ_GDB_X86_64_JA_GDB_HW_ENTER_01}: @p ja_gdb_hw_enter() shall call
 *   @p cpu_write_dr7() once with 0.
 *   @traced_from{HLRQ_GDB_X86_64_JA_GDB_HW_ENTER_01}
 *
 * @design
 * 1. Call @p cpu_write_dr7() with the argument @p{0U}.
 *    @llrref{LLRQ_GDB_X86_64_JA_GDB_HW_ENTER_01}
 *
 * @calls
 * - cpu_write_dr7()
 */
void ja_gdb_hw_enter(void)
{
    // The GDB server itself mustn't hit them.
    cpu_write_dr7(0U);
}

/**
 * @funcname hw_dr7_bits
 *
 * @description
 * Returns the DR7 bits of a slot: its enable bit and its R/W and LEN fields
 * (reads are watched with writes: x86 can't watch reads only).
 *
 * @params
 * @table
 * @row{slot, const hw_slot_t *, [in] The slot.}
 * @row{index, uint32_t, [in] The slot's debug address register.}
 * @endtable
 *
 * @return The bits.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{enable, uint64_t, The enable bit}
 * @row{enable_shift, uint32_t, The position of the enable bit}
 * @row{len, uint64_t, The LEN field}
 * @row{len_shift, uint32_t, The position of the LEN field}
 * @row{rw, uint64_t, The R/W field}
 * @row{rw_shift, uint32_t, The position of the R/W field}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_GDB_HW_DR7_BITS_01}: @p hw_dr7_bits() shall give the bits of
 *   the debug control register for a slot: its enable bit and its access and
 *   length fields, a read watchpoint being watched with writes.
 *   @traced_from{SRQ_JET_DBG_005}
 *   @traces_to{LLRQ_GDB_HW_DR7_BITS_01, LLRQ_GDB_HW_DR7_BITS_02,
 *     LLRQ_GDB_HW_DR7_BITS_03, LLRQ_GDB_HW_DR7_BITS_04,
 *     LLRQ_GDB_HW_DR7_BITS_05}
 *
 * @llr
 * - @llrid{LLRQ_GDB_HW_DR7_BITS_01}: If @p type of @p slot is
 *   @p{JA_GDB_HW_EXEC} or @p{JA_GDB_HW_WRITE}, @p hw_dr7_bits() shall take 0 or
 *   1, in this order, as the R/W field.
 *   @traced_from{HLRQ_GDB_HW_DR7_BITS_01}
 * - @llrid{LLRQ_GDB_HW_DR7_BITS_02}: If @p type of @p slot is neither
 *   @p{JA_GDB_HW_EXEC} nor @p{JA_GDB_HW_WRITE}, @p hw_dr7_bits() shall take 3
 *   as the R/W field.
 *   @traced_from{HLRQ_GDB_HW_DR7_BITS_01}
 * - @llrid{LLRQ_GDB_HW_DR7_BITS_03}: If @p len of @p slot is 2, 4 or 8,
 *   @p hw_dr7_bits() shall take 1, 3 or 2, in this order, as the LEN field.
 *   @traced_from{HLRQ_GDB_HW_DR7_BITS_01}
 * - @llrid{LLRQ_GDB_HW_DR7_BITS_04}: If @p len of @p slot is none of 2, 4 and
 *   8, @p hw_dr7_bits() shall take 0 as the LEN field.
 *   @traced_from{HLRQ_GDB_HW_DR7_BITS_01}
 * - @llrid{LLRQ_GDB_HW_DR7_BITS_05}: @p hw_dr7_bits() shall return the value
 *   with the bit @p{2 * index} set, the R/W field at the bits from
 *   @p{16 + 4 * index} and the LEN field at the bits from @p{18 + 4 * index}.
 *   @traced_from{HLRQ_GDB_HW_DR7_BITS_01}
 *
 * @design
 * 1. Depending on @p{slot->type}: @llrref{LLRQ_GDB_HW_DR7_BITS_01},
 *    @llrref{LLRQ_GDB_HW_DR7_BITS_02}
 *    1. Case @p{JA_GDB_HW_EXEC}: @llrref{LLRQ_GDB_HW_DR7_BITS_01}
 *       1. Set @p rw to @p{0U}.
 *       2. Leave the switch.
 *    2. Case @p{JA_GDB_HW_WRITE}: @llrref{LLRQ_GDB_HW_DR7_BITS_01}
 *       1. Set @p rw to @p{1U}.
 *       2. Leave the switch.
 *    3. Otherwise (default): @llrref{LLRQ_GDB_HW_DR7_BITS_02}
 *       1. Set @p rw to @p{3U}.
 *       2. Leave the switch.
 * 2. Depending on @p{slot->len}: @llrref{LLRQ_GDB_HW_DR7_BITS_03},
 *    @llrref{LLRQ_GDB_HW_DR7_BITS_04}
 *    1. Case @p{2U}: @llrref{LLRQ_GDB_HW_DR7_BITS_03}
 *       1. Set @p len to @p{1U}.
 *       2. Leave the switch.
 *    2. Case @p{4U}: @llrref{LLRQ_GDB_HW_DR7_BITS_03}
 *       1. Set @p len to @p{3U}.
 *       2. Leave the switch.
 *    3. Case @p{8U}: @llrref{LLRQ_GDB_HW_DR7_BITS_03}
 *       1. Set @p len to @p{2U}.
 *       2. Leave the switch.
 *    4. Otherwise (default): @llrref{LLRQ_GDB_HW_DR7_BITS_04}
 *       1. Set @p len to @p{0U}.
 *       2. Leave the switch.
 * 3. Set @p enable_shift to @p{2U * index}. @llrref{LLRQ_GDB_HW_DR7_BITS_05}
 * 4. Set @p rw_shift to @p{16U + (4U * index)}.
 *    @llrref{LLRQ_GDB_HW_DR7_BITS_05}
 * 5. Set @p len_shift to @p{18U + (4U * index)}.
 *    @llrref{LLRQ_GDB_HW_DR7_BITS_05}
 * 6. Set @p enable to @p{(uint64_t)1U << enable_shift}.
 *    @llrref{LLRQ_GDB_HW_DR7_BITS_05}
 * 7. Return @p{enable | (rw << rw_shift) | (len << len_shift)}.
 *    @llrref{LLRQ_GDB_HW_DR7_BITS_05}
 *
 * @calls
 * None.
 */
static uint64_t hw_dr7_bits(const hw_slot_t* slot, uint32_t index)
{
    uint64_t rw;
    uint64_t len;

    switch (slot->type)
    {
    case JA_GDB_HW_EXEC:  rw = 0U; break;
    case JA_GDB_HW_WRITE: rw = 1U; break;
    // x86 can't watch reads only: reads are watched with writes.
    default:              rw = 3U; break;
    }

    switch (slot->len)
    {
    case 2U: len = 1U; break;
    case 4U: len = 3U; break;
    case 8U: len = 2U; break;
    default: len = 0U; break;
    }

    uint32_t enable_shift = 2U * index;
    uint32_t rw_shift = 16U + (4U * index);
    uint32_t len_shift = 18U + (4U * index);
    uint64_t enable = (uint64_t)1U << enable_shift;

    return enable | (rw << rw_shift) | (len << len_shift);
}

/**
 * @funcname ja_gdb_hw_leave
 *
 * @description
 * Writes the hardware breakpoints and watchpoints into the debug registers when
 * the system resumes.
 *
 * @globals
 * @table
 * @row{hw_slots, hw_slot_t[4], The hardware breakpoints and watchpoints}
 * @endtable
 *
 * @locals
 * @table
 * @row{dr7, uint64_t, DR7}
 * @row{i, uint32_t, The index of a slot}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_GDB_X86_64_JA_GDB_HW_LEAVE_01}: @p ja_gdb_hw_leave() shall
 *   write the hardware breakpoints and watchpoints into the debug registers
 *   when the module resumes.
 *   @traced_from{SRQ_JET_DBG_005}
 *   @traces_to{LLRQ_GDB_X86_64_JA_GDB_HW_LEAVE_01,
 *     LLRQ_GDB_X86_64_JA_GDB_HW_LEAVE_02, LLRQ_GDB_X86_64_JA_GDB_HW_LEAVE_03}
 *
 * @llr
 * - @llrid{LLRQ_GDB_X86_64_JA_GDB_HW_LEAVE_01}: For each element @p i of
 *   @p hw_slots whose @p used is true, @p ja_gdb_hw_leave() shall call
 *   @p cpu_write_dr_addr() with @p i and its @p addr, and add the result of
 *   @p hw_dr7_bits() for the element and @p i to the value for DR7, which is 0
 *   at first.
 *   @traced_from{HLRQ_GDB_X86_64_JA_GDB_HW_LEAVE_01}
 * - @llrid{LLRQ_GDB_X86_64_JA_GDB_HW_LEAVE_02}: If the value for DR7 is then
 *   not 0, @p ja_gdb_hw_leave() shall call @p cpu_write_dr7() once with that
 *   value with @p{DR7_LE} set.
 *   @traced_from{HLRQ_GDB_X86_64_JA_GDB_HW_LEAVE_01}
 * - @llrid{LLRQ_GDB_X86_64_JA_GDB_HW_LEAVE_03}: If the value for DR7 is then 0,
 *   @p ja_gdb_hw_leave() shall call @p cpu_write_dr7() once with 0.
 *   @traced_from{HLRQ_GDB_X86_64_JA_GDB_HW_LEAVE_01}
 *
 * @design
 * 1. Set @p dr7 to @p{0U}. @llrref{LLRQ_GDB_X86_64_JA_GDB_HW_LEAVE_01},
 *    @llrref{LLRQ_GDB_X86_64_JA_GDB_HW_LEAVE_02},
 *    @llrref{LLRQ_GDB_X86_64_JA_GDB_HW_LEAVE_03}
 * 2. Set @p i to @p{0U}; then while @p i is less than @p{JA_GDB_HW_SLOTS},
 *    repeat (after each pass: increment @p i):
 *    @llrref{LLRQ_GDB_X86_64_JA_GDB_HW_LEAVE_01}
 *    1. If @p{hw_slots[i].used} is true:
 *       1. Call @p cpu_write_dr_addr() with the arguments @p i and
 *          @p{hw_slots[i].addr}.
 *       2. Set the bits @p{hw_dr7_bits(&hw_slots[i], i)} in @p dr7.
 * 3. If @p dr7 is not equal to @p{0U}:
 *    @llrref{LLRQ_GDB_X86_64_JA_GDB_HW_LEAVE_02},
 *    @llrref{LLRQ_GDB_X86_64_JA_GDB_HW_LEAVE_03}
 *    1. Set the bits @p{DR7_LE} in @p dr7.
 *       @llrref{LLRQ_GDB_X86_64_JA_GDB_HW_LEAVE_02}
 * 4. Call @p cpu_write_dr7() with the argument @p dr7.
 *    @llrref{LLRQ_GDB_X86_64_JA_GDB_HW_LEAVE_02},
 *    @llrref{LLRQ_GDB_X86_64_JA_GDB_HW_LEAVE_03}
 *
 * @calls
 * - cpu_write_dr_addr()
 * - hw_dr7_bits()
 * - cpu_write_dr7()
 */
void ja_gdb_hw_leave(void)
{
    uint64_t dr7 = 0U;

    for (uint32_t i = 0U; i < JA_GDB_HW_SLOTS; i++)
    {
        if (hw_slots[i].used)
        {
            cpu_write_dr_addr(i, hw_slots[i].addr);
            dr7 |= hw_dr7_bits(&hw_slots[i], i);
        }
    }

    if (dr7 != 0U) {
        dr7 |= DR7_LE;
    }

    cpu_write_dr7(dr7);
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
 * - @hlrid{HLRQ_GDB_X86_64_HW_STOP_REASON_01}: If @p type is an instruction
 *   breakpoint, @p hw_stop_reason() shall return
 *   @p{JET_GDB_STOP_HW_BREAKPOINT}.
 *   @traced_from{SRQ_JET_DBG_014}
 *   @traces_to{LLRQ_GDB_X86_64_HW_STOP_REASON_01}
 * - @hlrid{HLRQ_GDB_X86_64_HW_STOP_REASON_02}: If @p type is a write
 *   watchpoint, @p hw_stop_reason() shall return @p{JET_GDB_STOP_WATCH}.
 *   @traced_from{SRQ_JET_DBG_014}
 *   @traces_to{LLRQ_GDB_X86_64_HW_STOP_REASON_01}
 * - @hlrid{HLRQ_GDB_X86_64_HW_STOP_REASON_03}: If @p type is a read watchpoint,
 *   @p hw_stop_reason() shall return @p{JET_GDB_STOP_RWATCH}.
 *   @traced_from{SRQ_JET_DBG_014}
 *   @traces_to{LLRQ_GDB_X86_64_HW_STOP_REASON_01}
 * - @hlrid{HLRQ_GDB_X86_64_HW_STOP_REASON_04}: If @p type is an access
 *   watchpoint, @p hw_stop_reason() shall return @p{JET_GDB_STOP_AWATCH}.
 *   @traced_from{SRQ_JET_DBG_014}
 *   @traces_to{LLRQ_GDB_X86_64_HW_STOP_REASON_02}
 *
 * @llr
 * - @llrid{LLRQ_GDB_X86_64_HW_STOP_REASON_01}: If @p type is
 *   @p{JA_GDB_HW_EXEC}, @p{JA_GDB_HW_WRITE} or @p{JA_GDB_HW_READ},
 *   @p hw_stop_reason() shall return @p{JET_GDB_STOP_HW_BREAKPOINT},
 *   @p{JET_GDB_STOP_WATCH} or @p{JET_GDB_STOP_RWATCH}, in this order.
 *   @traced_from{HLRQ_GDB_X86_64_HW_STOP_REASON_01,
 *     HLRQ_GDB_X86_64_HW_STOP_REASON_02, HLRQ_GDB_X86_64_HW_STOP_REASON_03}
 * - @llrid{LLRQ_GDB_X86_64_HW_STOP_REASON_02}: If @p type is none of
 *   @p{JA_GDB_HW_EXEC}, @p{JA_GDB_HW_WRITE} and @p{JA_GDB_HW_READ},
 *   @p hw_stop_reason() shall return @p{JET_GDB_STOP_AWATCH}.
 *   @traced_from{HLRQ_GDB_X86_64_HW_STOP_REASON_04}
 *
 * @design
 * 1. Depending on @p{type}: @llrref{LLRQ_GDB_X86_64_HW_STOP_REASON_01},
 *    @llrref{LLRQ_GDB_X86_64_HW_STOP_REASON_02}
 *    1. Case @p{JA_GDB_HW_EXEC}: @llrref{LLRQ_GDB_X86_64_HW_STOP_REASON_01}
 *       1. Set @p reason to @p{JET_GDB_STOP_HW_BREAKPOINT}.
 *       2. Leave the switch.
 *    2. Case @p{JA_GDB_HW_WRITE}: @llrref{LLRQ_GDB_X86_64_HW_STOP_REASON_01}
 *       1. Set @p reason to @p{JET_GDB_STOP_WATCH}.
 *       2. Leave the switch.
 *    3. Case @p{JA_GDB_HW_READ}: @llrref{LLRQ_GDB_X86_64_HW_STOP_REASON_01}
 *       1. Set @p reason to @p{JET_GDB_STOP_RWATCH}.
 *       2. Leave the switch.
 *    4. Otherwise (default): @llrref{LLRQ_GDB_X86_64_HW_STOP_REASON_02}
 *       1. Set @p reason to @p{JET_GDB_STOP_AWATCH}.
 *       2. Leave the switch.
 * 2. Return @p reason. @llrref{LLRQ_GDB_X86_64_HW_STOP_REASON_01},
 *    @llrref{LLRQ_GDB_X86_64_HW_STOP_REASON_02}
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
 * Returns the address of pok_trap() (the int3 of a GDB request).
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
 * - @hlrid{HLRQ_GDB_X86_64_POK_TRAP_ADDR_01}: @p pok_trap_addr() shall give the
 *   address of the trap by which the GDB partition asks to stop the module.
 *   @traced_from{SRQ_JET_DBG_006}
 *   @traces_to{LLRQ_GDB_X86_64_POK_TRAP_ADDR_01}
 *
 * @llr
 * - @llrid{LLRQ_GDB_X86_64_POK_TRAP_ADDR_01}: @p pok_trap_addr() shall return
 *   the address of @p pok_trap().
 *   @traced_from{HLRQ_GDB_X86_64_POK_TRAP_ADDR_01}
 *
 * @design
 * 1. Return @p{(uintptr_t)&pok_trap}. @llrref{LLRQ_GDB_X86_64_POK_TRAP_ADDR_01}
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
 * - @hlrid{HLRQ_GDB_X86_64_TRAP_SPACE_01}: @p trap_space() shall give the
 *   memory space of the code that trapped: the current space for user code and
 *   0 for the kernel.
 *   @traced_from{SRQ_JET_DBG_014}
 *   @traces_to{LLRQ_GDB_X86_64_TRAP_SPACE_01, LLRQ_GDB_X86_64_TRAP_SPACE_02}
 *
 * @llr
 * - @llrid{LLRQ_GDB_X86_64_TRAP_SPACE_01}: If @p from_user is true,
 *   @p trap_space() shall return the result of @p ja_space_get_current().
 *   @traced_from{HLRQ_GDB_X86_64_TRAP_SPACE_01}
 * - @llrid{LLRQ_GDB_X86_64_TRAP_SPACE_02}: If @p from_user is false,
 *   @p trap_space() shall return 0 without calling @p ja_space_get_current().
 *   @traced_from{HLRQ_GDB_X86_64_TRAP_SPACE_01}
 *
 * @design
 * 1. Return @p ja_space_get_current() if @p from_user is true, otherwise
 *    @p{0U}. @llrref{LLRQ_GDB_X86_64_TRAP_SPACE_01},
 *    @llrref{LLRQ_GDB_X86_64_TRAP_SPACE_02}
 *
 * @calls
 * - ja_space_get_current()
 */
static jet_space_id trap_space(pok_bool_t from_user)
{
    return from_user ? ja_space_get_current() : 0U;
}

/**
 * @funcname breakpoint_trap
 *
 * @description
 * Handles the breakpoint exception (int3; rip is after the instruction): a
 * request of the GDB partition (pok_trap()), a GDB breakpoint (the PC is put
 * back at it) or another int3.
 *
 * @params
 * @table
 * @row{frame, interrupt_frame *, [in,out] The interrupt frame.}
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
 * @row{pc, uintptr_t, The address of the int3}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_GDB_X86_64_BREAKPOINT_TRAP_01}: @p breakpoint_trap() shall
 *   handle the breakpoint exception: a request of the GDB partition, a software
 *   breakpoint of the debugger (the program counter going back to it), or
 *   another breakpoint instruction, and tell whether the debugger handled it.
 *   @traced_from{SRQ_JET_DBG_014, SRQ_JET_DBG_006}
 *   @traces_to{LLRQ_GDB_X86_64_BREAKPOINT_TRAP_01,
 *     LLRQ_GDB_X86_64_BREAKPOINT_TRAP_02, LLRQ_GDB_X86_64_BREAKPOINT_TRAP_03,
 *     LLRQ_GDB_X86_64_BREAKPOINT_TRAP_04}
 *
 * @llr
 * - @llrid{LLRQ_GDB_X86_64_BREAKPOINT_TRAP_01}: If @p from_user is false and
 *   the address of the trap (@p rip of @p frame minus
 *   @p{JA_GDB_BREAKPOINT_SIZE}) is the result of @p pok_trap_addr(),
 *   @p breakpoint_trap() shall return the result of @p jet_gdb_trap() for
 *   @p frame, @p{JET_GDB_STOP_REQUEST} and the address of the trap.
 *   @traced_from{HLRQ_GDB_X86_64_BREAKPOINT_TRAP_01}
 * - @llrid{LLRQ_GDB_X86_64_BREAKPOINT_TRAP_02}: If @p from_user is true or the
 *   address of the trap is not the result of @p pok_trap_addr(), and
 *   @p jet_gdb_is_breakpoint() returns true for the result of @p trap_space()
 *   for @p from_user and the address of the trap, @p breakpoint_trap() shall
 *   set @p rip of @p frame to the address of the trap and return the result of
 *   @p jet_gdb_trap() for @p frame, @p{JET_GDB_STOP_SW_BREAKPOINT} and the
 *   address of the trap.
 *   @traced_from{HLRQ_GDB_X86_64_BREAKPOINT_TRAP_01}
 * - @llrid{LLRQ_GDB_X86_64_BREAKPOINT_TRAP_03}: If and only if that
 *   @p jet_gdb_trap() for @p{JET_GDB_STOP_SW_BREAKPOINT} returns false,
 *   @p breakpoint_trap() shall set @p rip of @p frame back to the address of
 *   the trap plus @p{JA_GDB_BREAKPOINT_SIZE}.
 *   @traced_from{HLRQ_GDB_X86_64_BREAKPOINT_TRAP_01}
 * - @llrid{LLRQ_GDB_X86_64_BREAKPOINT_TRAP_04}: If @p from_user is true or the
 *   address of the trap is not the result of @p pok_trap_addr(), and
 *   @p jet_gdb_is_breakpoint() returns false for the result of @p trap_space()
 *   for @p from_user and the address of the trap, @p breakpoint_trap() shall
 *   return the result of @p jet_gdb_trap() for @p frame, @p{JET_GDB_STOP_TRAP}
 *   and the address of the trap, leaving @p rip of @p frame as it is.
 *   @traced_from{HLRQ_GDB_X86_64_BREAKPOINT_TRAP_01}
 *
 * @design
 * 1. Set @p pc to @p{frame->rip - JA_GDB_BREAKPOINT_SIZE}.
 *    @llrref{LLRQ_GDB_X86_64_BREAKPOINT_TRAP_01},
 *    @llrref{LLRQ_GDB_X86_64_BREAKPOINT_TRAP_02},
 *    @llrref{LLRQ_GDB_X86_64_BREAKPOINT_TRAP_03},
 *    @llrref{LLRQ_GDB_X86_64_BREAKPOINT_TRAP_04}
 * 2. If @p from_user is false and @p pc is equal to @p pok_trap_addr():
 *    @llrref{LLRQ_GDB_X86_64_BREAKPOINT_TRAP_01}
 *    1. Call @p jet_gdb_trap() with the arguments @p frame,
 *       @p{JET_GDB_STOP_REQUEST} and @p pc, and store the result in @p handled.
 * 3. Otherwise, if @p{jet_gdb_is_breakpoint(trap_space(from_user), pc)} is
 *    true: @llrref{LLRQ_GDB_X86_64_BREAKPOINT_TRAP_02},
 *    @llrref{LLRQ_GDB_X86_64_BREAKPOINT_TRAP_03}
 *    1. Set @p{frame->rip} to @p pc.
 *    2. Call @p jet_gdb_trap() with the arguments @p frame,
 *       @p{JET_GDB_STOP_SW_BREAKPOINT} and @p pc, and store the result in
 *       @p handled.
 *    3. If @p handled is false: @llrref{LLRQ_GDB_X86_64_BREAKPOINT_TRAP_03}
 *       1. Set @p{frame->rip} to @p{pc + JA_GDB_BREAKPOINT_SIZE}.
 * 4. Otherwise: @llrref{LLRQ_GDB_X86_64_BREAKPOINT_TRAP_04}
 *    1. Call @p jet_gdb_trap() with the arguments @p frame,
 *       @p{JET_GDB_STOP_TRAP} and @p pc, and store the result in @p handled.
 * 5. Return @p handled. @llrref{LLRQ_GDB_X86_64_BREAKPOINT_TRAP_01},
 *    @llrref{LLRQ_GDB_X86_64_BREAKPOINT_TRAP_02},
 *    @llrref{LLRQ_GDB_X86_64_BREAKPOINT_TRAP_04}
 *
 * @calls
 * - pok_trap_addr()
 * - jet_gdb_trap()
 * - jet_gdb_is_breakpoint()
 * - trap_space()
 */
static pok_bool_t breakpoint_trap(interrupt_frame* frame,
    pok_bool_t from_user)
{
    uintptr_t pc = frame->rip - JA_GDB_BREAKPOINT_SIZE;
    pok_bool_t handled;

    if (!from_user && (pc == pok_trap_addr()))
    {
        handled = jet_gdb_trap(frame, JET_GDB_STOP_REQUEST, pc);
    }
    else if (jet_gdb_is_breakpoint(trap_space(from_user), pc))
    {
        // GDB expects the PC at the breakpoint it has inserted.
        frame->rip = pc;
        handled = jet_gdb_trap(frame, JET_GDB_STOP_SW_BREAKPOINT, pc);
        if (!handled) {
            frame->rip = pc + JA_GDB_BREAKPOINT_SIZE;
        }
    }
    else
    {
        handled = jet_gdb_trap(frame, JET_GDB_STOP_TRAP, pc);
    }

    return handled;
}

/**
 * @funcname debug_trap
 *
 * @description
 * Handles the debug exception: a hit of a debug register (in the space of its
 * slot, else it goes on) or the end of a single step, when interrupts are
 * enabled again as before the step (always for user code).
 *
 * @params
 * @table
 * @row{frame, interrupt_frame *, [in,out] The interrupt frame.}
 * @row{from_user, pok_bool_t, [in] Whether it came from user space.}
 * @endtable
 *
 * @return TRUE if GDB handled it.
 *
 * @globals
 * @table
 * @row{hw_slots, hw_slot_t[4], The hardware breakpoints and watchpoints}
 * @row{step_enable_interrupts, pok_bool_t, Whether interrupts were disabled for
 *   a step of kernel code}
 * @endtable
 *
 * @locals
 * @table
 * @row{dr6, uint64_t, DR6}
 * @row{handled, pok_bool_t, Whether GDB handled it}
 * @row{hit, pok_bool_t, Whether a debug register hit}
 * @row{i, uint32_t, The index of a slot}
 * @row{slot, const hw_slot_t *, The slot}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_GDB_DEBUG_TRAP_01}: @p debug_trap() shall handle the debug
 *   exception: a hit of a hardware breakpoint or watchpoint in its space, which
 *   stops the module (another space goes on), or the end of a single step,
 *   which restores the interrupt flag; and tell whether the debugger handled
 *   it.
 *   @traced_from{SRQ_JET_DBG_014, SRQ_JET_DBG_006}
 *   @traces_to{LLRQ_GDB_DEBUG_TRAP_01, LLRQ_GDB_DEBUG_TRAP_02,
 *     LLRQ_GDB_DEBUG_TRAP_03, LLRQ_GDB_DEBUG_TRAP_04, LLRQ_GDB_DEBUG_TRAP_05,
 *     LLRQ_GDB_DEBUG_TRAP_06, LLRQ_GDB_DEBUG_TRAP_07, LLRQ_GDB_DEBUG_TRAP_08}
 *
 * @llr
 * - @llrid{LLRQ_GDB_DEBUG_TRAP_01}: @p debug_trap() shall call
 *   @p cpu_read_dr6() once and then @p cpu_write_dr6() once with @p{DR6_CLEAR}.
 *   @traced_from{HLRQ_GDB_DEBUG_TRAP_01}
 * - @llrid{LLRQ_GDB_DEBUG_TRAP_02}: For the first element @p i of @p hw_slots
 *   whose bit @p i is set in the value of DR6, whose @p used is true, and whose
 *   @p space_id is 0, or is the result of @p trap_space() while @p from_user is
 *   true, @p debug_trap() shall return the result of @p jet_gdb_trap() for
 *   @p frame, the result of @p hw_stop_reason() for its @p type and its
 *   @p addr, without looking at the elements after it.
 *   @traced_from{HLRQ_GDB_DEBUG_TRAP_01}
 * - @llrid{LLRQ_GDB_DEBUG_TRAP_03}: For an element @p i of @p hw_slots whose
 *   bit @p i is set in the value of DR6 and whose @p used is true, while its
 *   @p space_id is not 0, and @p from_user is false or its @p space_id is not
 *   the result of @p trap_space(), @p debug_trap() shall take @p{TRUE} as the
 *   result and go on with the next element.
 *   @traced_from{HLRQ_GDB_DEBUG_TRAP_01}
 * - @llrid{LLRQ_GDB_DEBUG_TRAP_04}: If and only if @p type of an element whose
 *   bit is set in the value of DR6 and whose @p used is true is
 *   @p{JA_GDB_HW_EXEC}, @p debug_trap() shall set @p{RFLAGS_RF} in @p rflags of
 *   @p frame.
 *   @traced_from{HLRQ_GDB_DEBUG_TRAP_01}
 * - @llrid{LLRQ_GDB_DEBUG_TRAP_05}: For an element @p i of @p hw_slots whose
 *   bit @p i is not set in the value of DR6 or whose @p used is false,
 *   @p debug_trap() shall leave the result and @p frame as they are.
 *   @traced_from{HLRQ_GDB_DEBUG_TRAP_01}
 * - @llrid{LLRQ_GDB_DEBUG_TRAP_06}: If no element gave a call of
 *   @p jet_gdb_trap() and @p{DR6_BS} is set in the value of DR6,
 *   @p debug_trap() shall clear @p{RFLAGS_TF} in @p rflags of @p frame, set
 *   @p step_enable_interrupts to @p{FALSE}, and return the result of
 *   @p jet_gdb_trap() for @p frame, @p{JET_GDB_STOP_STEP} and @p rip of
 *   @p frame.
 *   @traced_from{HLRQ_GDB_DEBUG_TRAP_01}
 * - @llrid{LLRQ_GDB_DEBUG_TRAP_07}: In that case, if and only if @p from_user
 *   is true or @p step_enable_interrupts is true, @p debug_trap() shall set
 *   @p{RFLAGS_IF} in @p rflags of @p frame before it sets
 *   @p step_enable_interrupts to @p{FALSE}.
 *   @traced_from{HLRQ_GDB_DEBUG_TRAP_01}
 * - @llrid{LLRQ_GDB_DEBUG_TRAP_08}: If no element gave a call of
 *   @p jet_gdb_trap() and @p{DR6_BS} is not set in the value of DR6,
 *   @p debug_trap() shall return the result taken so far (@p{FALSE} if no used
 *   element had its bit set in the value of DR6), leaving
 *   @p step_enable_interrupts as it is.
 *   @traced_from{HLRQ_GDB_DEBUG_TRAP_01}
 *
 * @design
 * 1. Call @p cpu_read_dr6(), and store the result in @p dr6.
 *    @llrref{LLRQ_GDB_DEBUG_TRAP_01}
 * 2. Set @p handled to @p{FALSE}. @llrref{LLRQ_GDB_DEBUG_TRAP_08}
 * 3. Set @p hit to @p{FALSE}. @llrref{LLRQ_GDB_DEBUG_TRAP_02},
 *    @llrref{LLRQ_GDB_DEBUG_TRAP_06}
 * 4. Call @p cpu_write_dr6() with the argument @p{DR6_CLEAR}.
 *    @llrref{LLRQ_GDB_DEBUG_TRAP_01}
 * 5. Set @p i to @p{0U}; then while @p i is less than @p{JA_GDB_HW_SLOTS} and
 *    @p hit is false, repeat (after each pass: increment @p i):
 *    @llrref{LLRQ_GDB_DEBUG_TRAP_02}, @llrref{LLRQ_GDB_DEBUG_TRAP_03},
 *    @llrref{LLRQ_GDB_DEBUG_TRAP_04}, @llrref{LLRQ_GDB_DEBUG_TRAP_05}
 *    1. Set @p slot to the address of @p{hw_slots[i]}.
 *    2. If @p{(dr6 & ((uint64_t)1U << i))} is not equal to @p{0U} and
 *       @p{slot->used} is true:
 *       1. If @p{slot->type} is equal to @p{JA_GDB_HW_EXEC}:
 *          @llrref{LLRQ_GDB_DEBUG_TRAP_04}
 *          1. Set the bits @p{RFLAGS_RF} in @p{frame->rflags}.
 *       2. If @p{slot->space_id} is equal to @p{0U} or (@p from_user is true
 *          and @p{slot->space_id} is equal to @p{trap_space(from_user)}):
 *          @llrref{LLRQ_GDB_DEBUG_TRAP_02}
 *          1. Set @p hit to @p{TRUE}.
 *          2. Call @p jet_gdb_trap() with the arguments @p frame,
 *             @p{hw_stop_reason(slot->type)} and @p{slot->addr}, and store the
 *             result in @p handled.
 *       3. Otherwise: @llrref{LLRQ_GDB_DEBUG_TRAP_03}
 *          1. Set @p handled to @p{TRUE}.
 * 6. If @p hit is false and @p{(dr6 & DR6_BS)} is not equal to @p{0U}:
 *    @llrref{LLRQ_GDB_DEBUG_TRAP_06}, @llrref{LLRQ_GDB_DEBUG_TRAP_07},
 *    @llrref{LLRQ_GDB_DEBUG_TRAP_08}
 *    1. Keep only the bits @p{~(uint64_t)RFLAGS_TF} of @p{frame->rflags}.
 *       @llrref{LLRQ_GDB_DEBUG_TRAP_06}
 *    2. If @p from_user is true or @p step_enable_interrupts is true:
 *       @llrref{LLRQ_GDB_DEBUG_TRAP_07}
 *       1. Set the bits @p{RFLAGS_IF} in @p{frame->rflags}.
 *    3. Set @p step_enable_interrupts to @p{FALSE}.
 *       @llrref{LLRQ_GDB_DEBUG_TRAP_06}
 *    4. Call @p jet_gdb_trap() with the arguments @p frame,
 *       @p{JET_GDB_STOP_STEP} and @p{frame->rip}, and store the result in
 *       @p handled. @llrref{LLRQ_GDB_DEBUG_TRAP_06}
 * 7. Return @p handled. @llrref{LLRQ_GDB_DEBUG_TRAP_02},
 *    @llrref{LLRQ_GDB_DEBUG_TRAP_03}, @llrref{LLRQ_GDB_DEBUG_TRAP_06},
 *    @llrref{LLRQ_GDB_DEBUG_TRAP_08}
 *
 * @calls
 * - cpu_read_dr6()
 * - cpu_write_dr6()
 * - trap_space()
 * - jet_gdb_trap()
 * - hw_stop_reason()
 */
static pok_bool_t debug_trap(interrupt_frame* frame, pok_bool_t from_user)
{
    uint64_t dr6 = cpu_read_dr6();
    pok_bool_t handled = FALSE;
    pok_bool_t hit = FALSE;

    cpu_write_dr6(DR6_CLEAR);

    for (uint32_t i = 0U; (i < JA_GDB_HW_SLOTS) && !hit; i++)
    {
        const hw_slot_t* slot = &hw_slots[i];

        if (((dr6 & ((uint64_t)1U << i)) != 0U) && slot->used)
        {
            if (slot->type == JA_GDB_HW_EXEC) {
                // An instruction breakpoint is a fault: let it run.
                frame->rflags |= RFLAGS_RF;
            }

            // All partitions use the same virtual addresses.
            if ((slot->space_id == 0U)
                || (from_user && (slot->space_id == trap_space(from_user))))
            {
                hit = TRUE;
                handled = jet_gdb_trap(frame, hw_stop_reason(slot->type),
                    slot->addr);
            }
            else
            {
                handled = TRUE; // Another partition: go on.
            }
        }
    }

    if (!hit && ((dr6 & DR6_BS) != 0U))
    {
        frame->rflags &= ~(uint64_t)RFLAGS_TF;

        /*
         * Enable interrupts again after a step (ja_gdb_single_step()):
         * user code always runs with them enabled (a step which GDB has
         * given up may end later, in another stop), kernel code as before
         * the step.
         */
        if (from_user || step_enable_interrupts) {
            frame->rflags |= RFLAGS_IF;
        }
        step_enable_interrupts = FALSE;

        handled = jet_gdb_trap(frame, JET_GDB_STOP_STEP, frame->rip);
    }

    return handled;
}

/**
 * @funcname ja_gdb_trap
 *
 * @description
 * Handles a GDB exception (from ja_interrupt_handler()): the breakpoint or the
 * debug exception.
 *
 * @params
 * @table
 * @row{frame, interrupt_frame *, [in,out] The interrupt frame.}
 * @row{vector, uint32_t, [in] The vector.}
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
 * - @hlrid{HLRQ_GDB_X86_64_JA_GDB_TRAP_01}: @p ja_gdb_trap() shall handle an
 *   exception of the debugger and tell whether it did.
 *   @traced_from{SRQ_JET_DBG_014, SRQ_JET_DBG_006}
 *   @traces_to{LLRQ_GDB_X86_64_JA_GDB_TRAP_01, LLRQ_GDB_X86_64_JA_GDB_TRAP_02}
 *
 * @llr
 * - @llrid{LLRQ_GDB_X86_64_JA_GDB_TRAP_01}: If @p vector is
 *   @p{EXCEPTION_BREAKPOINT}, @p ja_gdb_trap() shall return the result of
 *   @p breakpoint_trap() for @p frame and @p from_user.
 *   @traced_from{HLRQ_GDB_X86_64_JA_GDB_TRAP_01}
 * - @llrid{LLRQ_GDB_X86_64_JA_GDB_TRAP_02}: If @p vector is not
 *   @p{EXCEPTION_BREAKPOINT}, @p ja_gdb_trap() shall return the result of
 *   @p debug_trap() for @p frame and @p from_user.
 *   @traced_from{HLRQ_GDB_X86_64_JA_GDB_TRAP_01}
 *
 * @design
 * 1. If @p vector is equal to @p{EXCEPTION_BREAKPOINT}:
 *    @llrref{LLRQ_GDB_X86_64_JA_GDB_TRAP_01}
 *    1. Call @p breakpoint_trap() with the arguments @p frame and @p from_user,
 *       and store the result in @p handled.
 * 2. Otherwise: @llrref{LLRQ_GDB_X86_64_JA_GDB_TRAP_02}
 *    1. Call @p debug_trap() with the arguments @p frame and @p from_user, and
 *       store the result in @p handled.
 * 3. Return @p handled. @llrref{LLRQ_GDB_X86_64_JA_GDB_TRAP_01},
 *    @llrref{LLRQ_GDB_X86_64_JA_GDB_TRAP_02}
 *
 * @calls
 * - breakpoint_trap()
 * - debug_trap()
 */
pok_bool_t ja_gdb_trap(interrupt_frame* frame, uint32_t vector,
    pok_bool_t from_user)
{
    pok_bool_t handled;

    if (vector == EXCEPTION_BREAKPOINT) {
        handled = breakpoint_trap(frame, from_user);
    } else {
        handled = debug_trap(frame, from_user);
    }

    return handled;
}

#endif /* POK_NEEDS_GDB */
