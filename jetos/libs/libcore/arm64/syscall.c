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
 * Modified by Kirill Brazhnikov, 2026-11-02: MISRA C:2025: deviations are
 * documented where a guideline can't be followed.
 *
 * Modified by Kirill Brazhnikov, 2026-11-03: MISRA C:2025: deviations are
 * documented where a guideline can't be followed.
 *
 * Modified by Kirill Brazhnikov, 2026-11-08: Doxygen headers for the file
 * and its functions.
 *
 * Modified by Kirill Brazhnikov, 2026-11-14: the enum types are named with _e:
 * pok_ret_e (was pok_ret_t), pok_syscall_id_e (was pok_syscall_id_t).
 *
 * Modified by Kirill Brazhnikov, 2026-11-15: the comments name kernel/csps (it
 * was kernel/arch).
 *
 * Modified by Kirill Brazhnikov, 2026-12-05: the Doxygen comments are written
 * with the commands of misc/docs/Doxyfile.common (README.md, "Commands"):
 * code as @p, the tables as @table and @row (@params_macro and @d for
 * macros), the trace lists as @traced_from and @traces_to, the names in
 * @funcname, @typename, @macroname and @calls without backticks.
 *
 * Modified by Kirill Brazhnikov, 2026-12-06: pok_syscall_args_t and the
 * declaration of lja_do_syscall() come from <asp/syscall.h> (it was
 * <arch/syscall.h>, which is merged into it).
 *
 * Modified by Kirill Brazhnikov, 2026-12-12: the results of the kernel's
 * services are EOK and the error numbers of POSIX (<errno.h>) instead of the
 * POK_ERRNO_* codes, and their type is int32_t instead of pok_ret_e.
 *
 * Modified by Kirill Brazhnikov, 2026-12-24: the C17 spelling __asm__ of the
 * keyword asm.
 *
 * Modified by Kirill Brazhnikov, 2026-12-26: moved from
 * libpok/arch/arm64/syscall.c; the comments name the files by their new places.
 *
 * Modified by Kirill Brazhnikov, 2026-12-27: the comments use the present names
 * of the libraries.
 */

/**
 * @file
 * Syscalls of libcore on arm64.
 */

#include <asp/syscall.h>
#include <types.h>

/**
 * @funcname lja_do_syscall
 *
 * @description
 * Performs a syscall. The convention (see jetos/csps/arm64/src/syscalls.c) is
 * svc \#0 with the syscall ID in x0 and the address of the arguments in x1; the
 * result is returned in x0, other registers are preserved.
 *
 * @params
 * @table
 * @row{syscall_id, pok_syscall_id_e, [in] The syscall ID.}
 * @row{args, pok_syscall_args_t *, [in] The arguments.}
 * @endtable
 *
 * @return The result.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{x0, uint64_t, Register x0: the ID, then the result}
 * @row{x1, uint64_t, Register x1: the address of the arguments}
 * @endtable
 *
 * @hlr
 *
 * @llr
 *
 * @design
 * 1. Set @p x0 to @p{(uint64_t)syscall_id}.
 * 2. Set @p x1 to @p{(uint64_t)(uintptr_t)args}.
 * 3. Execute the assembly code @p{svc #0}.
 * 4. Return @p{(int32_t)x0}.
 *
 * @calls
 * None.
 */
/*
 * MISRA C:2025 Dir 1.2 and Dir 4.3 deviation: the system call instruction
 * is GNU inline assembly, isolated in this function. Rule 11.4: the address
 * of the arguments is passed in a register, as an integer.
 */
int32_t lja_do_syscall (pok_syscall_id_e syscall_id, pok_syscall_args_t* args)
{
   register uint64_t x0 __asm__("x0") = (uint64_t)syscall_id;
   register uint64_t x1 __asm__("x1") = (uint64_t)(uintptr_t)args;

   // The kernel reads arguments and may write to user memory.
   __asm__ volatile ("svc #0"
                     : "+r" (x0)
                     : "r" (x1)
                     : "memory");

   return (int32_t)x0;
}
