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
 * Modified by Kirill Brazhnikov, 2026-10-31: ported from
 * kernel/arch/x86/include/arch/stack.h to x86_64 (64-bit).
 *
 * Modified by Kirill Brazhnikov, 2026-11-02: MISRA C:2025: the header
 * guard isn't a reserved identifier.
 *
 * Modified by Kirill Brazhnikov, 2026-11-13: Doxygen comments for the file and
 * its types.
 *
 * Modified by Kirill Brazhnikov, 2026-11-14: the Doxygen comment of the file is
 * removed (header files are not documented).
 *
 * Modified by Kirill Brazhnikov, 2026-11-15: moved from
 * kernel/arch/x86_64/include/arch/stack.h (the CPU support packages are in
 * kernel/csps); the comments name the new paths.
 *
 * Modified by Kirill Brazhnikov, 2026-12-05: the Doxygen comments are written
 * with the commands of misc/docs/Doxyfile.common (README.md, "Commands"):
 * code as @p, the tables as @table and @row (@params_macro and @d for
 * macros), the trace lists as @traced_from and @traces_to, the names in
 * @funcname, @typename, @macroname and @calls without backticks.
 *
 * Modified by Kirill Brazhnikov, 2026-12-13: the size of the boot stack and
 * the alignment of a stack, which entry.S uses (the header is read by
 * assembly code; the type is left out there, __ASSEMBLER__).
 */

/* Stack for the (kernel) thread. */

#ifndef JET_X86_64_STACK_H
#define JET_X86_64_STACK_H

/**
 * @macroname JA_BOOT_STACK_SIZE
 *
 * @description
 * The size of the stack on which the kernel starts (boot_stack of entry.S),
 * in bytes: 16 KiB, on x86_64 and on arm64
 * (kernel/csps/arm64/include/arch/stack.h).
 */
#define JA_BOOT_STACK_SIZE 0x4000

/**
 * @macroname JA_STACK_ALIGN
 *
 * @description
 * The alignment of a stack, in bytes: 16, which the ABI requires on x86_64
 * and on arm64 (kernel/csps/arm64/include/arch/stack.h).
 */
#define JA_STACK_ALIGN 16

#ifndef __ASSEMBLER__

#include <stdint.h>

/*
 * Any stack returned by pok_stack_alloc() is 16-byte aligned (as
 * required by the System V ABI) and has two zeroed words *above* it.
 *
 * So, whenever %rbp register points to the beginning of the stack,
 * it is treated as the last stack frame.
 */
/**
 * @typename jet_stack_t
 *
 * @description
 * The address of a kernel stack. Any stack returned by pok_stack_alloc() is
 * 16-byte aligned (as required by the ABI) and ends a frame chain: on x86_64 it
 * has two zeroed words *above* it, so that %%rbp pointing to its beginning is
 * treated as the last stack frame; on arm64
 * (kernel/csps/arm64/include/arch/stack.h, the same type) it has a zeroed frame
 * record (fp, lr) above it.
 */
typedef uintptr_t jet_stack_t;

#endif /* !__ASSEMBLER__ */

#endif /* JET_X86_64_STACK_H */
