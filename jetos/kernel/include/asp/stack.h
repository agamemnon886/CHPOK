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
 * Modified by Kirill Brazhnikov, 2026-11-02: MISRA C:2025: the header
 * guard isn't a reserved identifier.
 *
 * Modified by Kirill Brazhnikov, 2026-11-11: the Doxygen comments that don't
 * document a function definition are plain comments, so that only the function
 * headers are in the function documentation.
 *
 * Modified by Kirill Brazhnikov, 2026-11-13: the function declarations are
 * hidden from Doxygen (\cond): only the definitions of the functions are
 * documented.
 *
 * Modified by Kirill Brazhnikov, 2026-12-05: the function declarations are
 * hidden from Doxygen by the prototypes commands of
 * misc/docs/Doxyfile.common (README.md, "Commands").
 *
 * Modified by Kirill Brazhnikov, 2026-12-25: jet_stack_t, the size of the boot
 * stack and the alignment of a stack are moved here from
 * kernel/csps/x86_64/include/arch/stack.h and
 * kernel/csps/arm64/include/arch/stack.h, which had the same code. entry.S
 * reads the header too: the C declarations are left out for assembly
 * (__ASSEMBLER__).
 *
 * Modified by Kirill Brazhnikov, 2026-12-27: JA_STACK_MEMORY().
 */

/* The stacks of the kernel, the same on x86_64 and arm64. */

#ifndef JET_ASP_STACK_H
#define JET_ASP_STACK_H

/**
 * @macroname JA_BOOT_STACK_SIZE
 *
 * @description
 * The size of the stack on which the kernel starts (boot_stack of entry.S),
 * in bytes: 16 KiB.
 */
#define JA_BOOT_STACK_SIZE 0x4000

/**
 * @macroname JA_STACK_ALIGN
 *
 * @description
 * The alignment of a stack, in bytes: 16, which the ABI requires on x86_64
 * and on arm64.
 */
#define JA_STACK_ALIGN 16

#ifndef __ASSEMBLER__

#include <stdint.h>
#include <common.h>

/**
 * @macroname JA_STACK_MEMORY
 *
 * @description
 * What pok_stack_alloc() takes from the kernel heap for a stack, in bytes.
 *
 * @params_macro
 * @row{stack_size, @d{The size of the stack.}}
 * @endtable
 */
#define JA_STACK_MEMORY(stack_size) JET_ROUND_UP(stack_size, JA_STACK_ALIGN)

/**
 * @typename jet_stack_t
 *
 * @description
 * The address of a kernel stack. Any stack returned by pok_stack_alloc() is
 * 16-byte aligned (as required by the ABI) and ends a frame chain: on x86_64 it
 * has two zeroed words *above* it, so that %%rbp pointing to its beginning is
 * treated as the last stack frame; on arm64 it has a zeroed frame record
 * (fp, lr) above it.
 */
typedef uintptr_t jet_stack_t;

/*
 * Alloc (kernel) stack of specified size.
 *
 * Return pointer to the head of the stack, that is when stack is assumed
 * to be empty.
 *
 * May be called only during OS initialization.
 */
/** @prototypes */
jet_stack_t pok_stack_alloc(uint32_t stack_size);
/** @endprototypes */

#endif /* !__ASSEMBLER__ */

#endif /* JET_ASP_STACK_H */
