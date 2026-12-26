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
 *
 * Modified by Kirill Brazhnikov, 2026-12-06: put_le(), get_le(),
 * hw_slot_is(), hw_stop_reason(), pok_trap_addr() and trap_space(), which
 * had the same code in kernel/csps/x86_64/gdb.c and
 * kernel/csps/arm64/gdb.c, are moved to kernel/csps/common/gdb.c, built
 * for both architectures, and are no longer static (kernel/include/gdb.h
 * declares them); the identifiers of their requirements no longer name
 * the architecture.
 *
 * Modified by Kirill Brazhnikov, 2026-12-24: if and else instead of the
 * conditional operator.
 *
 * Modified by Kirill Brazhnikov, 2026-12-26: moved from
 * kernel/csps/common/gdb.c; the comments name the files by their new places.
 */

/**
 * @file
 * Helpers of the architecture parts of the GDB server that are the same on
 * x86_64 and arm64 (jetos/csps/x86_64/src/gdb.c, jetos/csps/arm64/src/gdb.c):
 * little-endian register bytes, the slots of the hardware breakpoints and
 * watchpoints, and the trap of a GDB request.
 */

#include <config.h>

#ifdef POK_NEEDS_GDB

#include <asp/gdb.h>
#include <asp/space.h>
#include <gdb.h>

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
 * - @hlrid{HLRQ_GDB_PUT_LE_01}: @p put_le() shall store the low bytes of
 *   a value in little-endian order, the order of the registers in the protocol.
 *   @traced_from{SRQ_JET_DBG_004}
 *   @traces_to{LLRQ_GDB_PUT_LE_01}
 *
 * @llr
 * - @llrid{LLRQ_GDB_PUT_LE_01}: @p put_le() shall store the bits
 *   @p{8 * i + 7} to @p{8 * i} of @p value at @p{out[i]}, for each @p i less
 *   than @p size.
 *   @traced_from{HLRQ_GDB_PUT_LE_01}
 *
 * @design
 * 1. Set @p i to @p{0U}; then while @p i is less than @p size, repeat (after
 *    each pass: increment @p i): @llrref{LLRQ_GDB_PUT_LE_01}
 *    1. Set @p{out[i]} to @p{(uint8_t)(value >> (8U * i))}.
 *
 * @calls
 * None.
 */
void put_le(uint64_t value, size_t size, uint8_t* out)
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
 * - @hlrid{HLRQ_GDB_GET_LE_01}: @p get_le() shall give the value of bytes
 *   in little-endian order.
 *   @traced_from{SRQ_JET_DBG_004}
 *   @traces_to{LLRQ_GDB_GET_LE_01}
 *
 * @llr
 * - @llrid{LLRQ_GDB_GET_LE_01}: @p get_le() shall return the value whose
 *   bits @p{8 * i + 7} to @p{8 * i} are @p{in[offset + i]}, for each @p i less
 *   than @p size, and whose other bits are 0.
 *   @traced_from{HLRQ_GDB_GET_LE_01}
 *
 * @design
 * 1. Set @p value to @p{0U}. @llrref{LLRQ_GDB_GET_LE_01}
 * 2. Set @p i to @p{0U}; then while @p i is less than @p size, repeat (after
 *    each pass: increment @p i): @llrref{LLRQ_GDB_GET_LE_01}
 *    1. Set the bits @p{(uint64_t)in[offset + i] << (8U * i)} in @p value.
 * 3. Return @p value. @llrref{LLRQ_GDB_GET_LE_01}
 *
 * @calls
 * None.
 */
uint64_t get_le(const uint8_t* in, size_t offset, size_t size)
{
    uint64_t value = 0U;

    for (size_t i = 0U; i < size; i++)
    {
        value |= (uint64_t)in[offset + i] << (8U * i);
    }

    return value;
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
 * - @hlrid{HLRQ_GDB_HW_SLOT_IS_01}: If a slot is used for the hardware
 *   breakpoint or watchpoint of the type, address, length and space given,
 *   @p hw_slot_is() shall return true.
 *   @traced_from{SRQ_JET_DBG_005}
 *   @traces_to{LLRQ_GDB_HW_SLOT_IS_01}
 * - @hlrid{HLRQ_GDB_HW_SLOT_IS_02}: If a slot is free or used for another
 *   hardware breakpoint or watchpoint, @p hw_slot_is() shall return false.
 *   @traced_from{SRQ_JET_DBG_005}
 *   @traces_to{LLRQ_GDB_HW_SLOT_IS_02}
 *
 * @llr
 * - @llrid{LLRQ_GDB_HW_SLOT_IS_01}: If @p used of @p slot is true and its
 *   @p type, @p addr, @p len and @p space_id are equal to the arguments of the
 *   same names, @p hw_slot_is() shall return true.
 *   @traced_from{HLRQ_GDB_HW_SLOT_IS_01}
 * - @llrid{LLRQ_GDB_HW_SLOT_IS_02}: If @p used of @p slot is false, or
 *   its @p type, its @p addr, its @p len or its @p space_id differs from the
 *   argument of the same name, @p hw_slot_is() shall return false.
 *   @traced_from{HLRQ_GDB_HW_SLOT_IS_02}
 *
 * @design
 * 1. Return @p{slot->used && (slot->type == type) && (slot->addr == addr) &&
 *    (slot->len} @p{== len) && (slot->space_id == space_id)}.
 *    @llrref{LLRQ_GDB_HW_SLOT_IS_01},
 *    @llrref{LLRQ_GDB_HW_SLOT_IS_02}
 *
 * @calls
 * None.
 */
pok_bool_t hw_slot_is(const hw_slot_t* slot,
    ja_gdb_hw_type_e type, uintptr_t addr, size_t len,
    jet_space_id space_id)
{
    return slot->used && (slot->type == type) && (slot->addr == addr)
        && (slot->len == len) && (slot->space_id == space_id);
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
 * - @hlrid{HLRQ_GDB_HW_STOP_REASON_01}: If @p type is an instruction
 *   breakpoint, @p hw_stop_reason() shall return
 *   @p{JET_GDB_STOP_HW_BREAKPOINT}.
 *   @traced_from{SRQ_JET_DBG_014}
 *   @traces_to{LLRQ_GDB_HW_STOP_REASON_01}
 * - @hlrid{HLRQ_GDB_HW_STOP_REASON_02}: If @p type is a write watchpoint,
 *   @p hw_stop_reason() shall return @p{JET_GDB_STOP_WATCH}.
 *   @traced_from{SRQ_JET_DBG_014}
 *   @traces_to{LLRQ_GDB_HW_STOP_REASON_01}
 * - @hlrid{HLRQ_GDB_HW_STOP_REASON_03}: If @p type is a read watchpoint,
 *   @p hw_stop_reason() shall return @p{JET_GDB_STOP_RWATCH}.
 *   @traced_from{SRQ_JET_DBG_014}
 *   @traces_to{LLRQ_GDB_HW_STOP_REASON_01}
 * - @hlrid{HLRQ_GDB_HW_STOP_REASON_04}: If @p type is an access
 *   watchpoint, @p hw_stop_reason() shall return @p{JET_GDB_STOP_AWATCH}.
 *   @traced_from{SRQ_JET_DBG_014}
 *   @traces_to{LLRQ_GDB_HW_STOP_REASON_02}
 *
 * @llr
 * - @llrid{LLRQ_GDB_HW_STOP_REASON_01}: If @p type is @p{JA_GDB_HW_EXEC},
 *   @p{JA_GDB_HW_WRITE} or @p{JA_GDB_HW_READ}, @p hw_stop_reason() shall return
 *   @p{JET_GDB_STOP_HW_BREAKPOINT}, @p{JET_GDB_STOP_WATCH} or
 *   @p{JET_GDB_STOP_RWATCH}, in this order.
 *   @traced_from{HLRQ_GDB_HW_STOP_REASON_01,
 *     HLRQ_GDB_HW_STOP_REASON_02, HLRQ_GDB_HW_STOP_REASON_03}
 * - @llrid{LLRQ_GDB_HW_STOP_REASON_02}: If @p type is none of
 *   @p{JA_GDB_HW_EXEC}, @p{JA_GDB_HW_WRITE} and @p{JA_GDB_HW_READ},
 *   @p hw_stop_reason() shall return @p{JET_GDB_STOP_AWATCH}.
 *   @traced_from{HLRQ_GDB_HW_STOP_REASON_04}
 *
 * @design
 * 1. Depending on @p{type}: @llrref{LLRQ_GDB_HW_STOP_REASON_01},
 *    @llrref{LLRQ_GDB_HW_STOP_REASON_02}
 *    1. Case @p{JA_GDB_HW_EXEC}: @llrref{LLRQ_GDB_HW_STOP_REASON_01}
 *       1. Set @p reason to @p{JET_GDB_STOP_HW_BREAKPOINT}.
 *       2. Leave the switch.
 *    2. Case @p{JA_GDB_HW_WRITE}: @llrref{LLRQ_GDB_HW_STOP_REASON_01}
 *       1. Set @p reason to @p{JET_GDB_STOP_WATCH}.
 *       2. Leave the switch.
 *    3. Case @p{JA_GDB_HW_READ}: @llrref{LLRQ_GDB_HW_STOP_REASON_01}
 *       1. Set @p reason to @p{JET_GDB_STOP_RWATCH}.
 *       2. Leave the switch.
 *    4. Otherwise (default): @llrref{LLRQ_GDB_HW_STOP_REASON_02}
 *       1. Set @p reason to @p{JET_GDB_STOP_AWATCH}.
 *       2. Leave the switch.
 * 2. Return @p reason. @llrref{LLRQ_GDB_HW_STOP_REASON_01},
 *    @llrref{LLRQ_GDB_HW_STOP_REASON_02}
 *
 * @calls
 * None.
 */
jet_gdb_stop_reason_e hw_stop_reason(ja_gdb_hw_type_e type)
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
 * Returns the address of pok_trap() (the int3 on x86_64, the brk on arm64,
 * of a GDB request).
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
 * - @hlrid{HLRQ_GDB_POK_TRAP_ADDR_01}: @p pok_trap_addr() shall give the
 *   address of the trap by which the GDB partition asks to stop the module.
 *   @traced_from{SRQ_JET_DBG_006}
 *   @traces_to{LLRQ_GDB_POK_TRAP_ADDR_01}
 *
 * @llr
 * - @llrid{LLRQ_GDB_POK_TRAP_ADDR_01}: @p pok_trap_addr() shall return
 *   the address of @p pok_trap().
 *   @traced_from{HLRQ_GDB_POK_TRAP_ADDR_01}
 *
 * @design
 * 1. Return @p{(uintptr_t)&pok_trap}. @llrref{LLRQ_GDB_POK_TRAP_ADDR_01}
 *
 * @calls
 * None.
 */
/*
 * MISRA C:2025 Rule 11.1 deviation: the address of pok_trap() is compared
 * with the address of the breakpoint as an integer.
 */
uintptr_t pok_trap_addr(void)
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
 * - @hlrid{HLRQ_GDB_TRAP_SPACE_01}: @p trap_space() shall give the memory
 *   space of the code that trapped: the current space for user code and 0 for
 *   the kernel.
 *   @traced_from{SRQ_JET_DBG_014}
 *   @traces_to{LLRQ_GDB_TRAP_SPACE_01, LLRQ_GDB_TRAP_SPACE_02}
 *
 * @llr
 * - @llrid{LLRQ_GDB_TRAP_SPACE_01}: If @p from_user is true,
 *   @p trap_space() shall return the result of @p ja_space_get_current().
 *   @traced_from{HLRQ_GDB_TRAP_SPACE_01}
 * - @llrid{LLRQ_GDB_TRAP_SPACE_02}: If @p from_user is false,
 *   @p trap_space() shall return 0 without calling @p ja_space_get_current().
 *   @traced_from{HLRQ_GDB_TRAP_SPACE_01}
 *
 * @design
 * 1. If @p from_user is true: @llrref{LLRQ_GDB_TRAP_SPACE_01}
 *    1. Call @p ja_space_get_current(), and return its result.
 * 2. Otherwise: @llrref{LLRQ_GDB_TRAP_SPACE_02}
 *    1. Return @p{0U}.
 *
 * @calls
 * - ja_space_get_current()
 */
jet_space_id trap_space(pok_bool_t from_user)
{
    if (from_user) {
        return ja_space_get_current();
    } else {
        return 0U;
    }
}

#endif /* POK_NEEDS_GDB */
