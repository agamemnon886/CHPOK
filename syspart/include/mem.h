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
 * Modified by Kirill Brazhnikov, 2026-11-04: MISRA C:2025: the header
 * guard isn't a reserved identifier; U suffixes for unsigned constants;
 * deviations are documented where a guideline can't be followed.
 *
 * Modified by Kirill Brazhnikov, 2026-11-08: Doxygen headers for the file
 * and its functions.
 *
 * Modified by Kirill Brazhnikov, 2026-11-14: the Doxygen comment of the file is
 * removed (header files are not documented); the Doxygen headers of the static
 * inline functions are plain comments (they are not documented).
 *
 * Modified by Kirill Brazhnikov, 2026-12-05: the Doxygen comments are written
 * with the commands of misc/docs/Doxyfile.common (README.md, "Commands"):
 * code as @p, the tables as @table and @row (@params_macro and @d for
 * macros), the trace lists as @traced_from and @traces_to, the names in
 * @funcname, @typename, @macroname and @calls without backticks.
 *
 * Modified by Kirill Brazhnikov, 2026-12-13: pok_phys_to_virt() converts the
 * result of the syscall to uintptr_t before the pointer (-Werror: a cast to a
 * pointer from an integer of another size); the comments of both functions
 * say that the kernel returns the address as an int32_t.
 *
 * Modified by Kirill Brazhnikov, 2026-12-24: one space on each side of the
 * binary operators.
 */

#ifndef POK_SYSNET_MEM_H
#define POK_SYSNET_MEM_H

#include <core/syscall.h>

/**
 * @macroname ALIGN_UP
 *
 * @description
 * @p addr rounded up to a multiple of @p size.
 *
 * @params_macro
 * @row{addr, @d{The value.}}
 * @row{size, @d{The alignment, a power of 2.}}
 * @endtable
 */
#define ALIGN_UP(addr,size) (((addr) + ((size) - 1U)) & (~((size) - 1U)))

/*
 * Returns the physical address of an address of the partition (a syscall).
 * The kernel returns the result of a syscall as an int32_t, so the address
 * is right only below 2 GiB.
 */
/*
 * MISRA C:2025 Rule 11.6 deviation: addresses are passed to and returned by
 * the kernel as integers (syscall arguments).
 */
static inline uintptr_t pok_virt_to_phys(void * virt) {
   return pok_syscall1(POK_SYSCALL_MEM_VIRT_TO_PHYS, (uintptr_t) virt);
}

/*
 * Returns the address in the partition of a physical address (a syscall).
 * The kernel returns the result of a syscall as an int32_t, so the address
 * is right only below 2 GiB (as every address of the partitions is now).
 * MISRA C:2025 Rule 11.6 deviation: the kernel returns the address as an
 * integer.
 */
static inline void* pok_phys_to_virt(uintptr_t phys) {
   return (void *) (uintptr_t) pok_syscall1(POK_SYSCALL_MEM_PHYS_TO_VIRT,
                                            phys);
}

#endif

