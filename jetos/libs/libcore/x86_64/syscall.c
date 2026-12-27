/*
 *                               POK header
 * 
 * The following file is a part of the POK project. Any modification should
 * made according to the POK licence. You CANNOT use this file or a part of
 * this file is this part of a file for your own project
 *
 * For more information on the POK licence, please see our LICENCE FILE
 *
 * Please follow the coding guidelines described in doc/CODING_GUIDELINES
 *
 *                                      Copyright (c) 2007-2009 POK team 
 *
 * Created by julien on Thu Jan 15 23:34:13 2009 
 *
 * Copyright (C) 2026 Kirill Brazhnikov <agamemnon886@gmail.com>
 * Modified by Kirill Brazhnikov, 2026-10-31: ported from
 * libpok/arch/x86/syscall.c to x86_64 (64-bit).
 * Modified by Kirill Brazhnikov, 2026-11-02: MISRA C:2025: deviations are
 * documented where a guideline can't be followed.
 * Modified by Kirill Brazhnikov, 2026-11-08: Doxygen headers for the file
 * and its functions.
 * Modified by Kirill Brazhnikov, 2026-11-14: the enum types are named with _e:
 * pok_ret_e (was pok_ret_t), pok_syscall_id_e (was pok_syscall_id_t).
 * Modified by Kirill Brazhnikov, 2026-11-15: the comments name kernel/csps (it
 * was kernel/arch).
 * Modified by Kirill Brazhnikov, 2026-12-05: the Doxygen comments are written
 * with the commands of misc/docs/Doxyfile.common (README.md, "Commands"):
 * code as @p, the tables as @table and @row (@params_macro and @d for
 * macros), the trace lists as @traced_from and @traces_to, the names in
 * @funcname, @typename, @macroname and @calls without backticks.
 * Modified by Kirill Brazhnikov, 2026-12-06: pok_syscall_args_t and the
 * declaration of lja_do_syscall() come from <asp/syscall.h> (it was
 * <arch/syscall.h>, which is merged into it).
 * Modified by Kirill Brazhnikov, 2026-12-12: the results of the kernel's
 * services are EOK and the error numbers of POSIX (<errno.h>) instead of the
 * POK_ERRNO_* codes, and their type is int32_t instead of pok_ret_e. The
 * modifications are distributed under the POK licence (BSD-2-Clause, see
 * POK-LICENSE).
 *
 * Modified by Kirill Brazhnikov, 2026-12-24: the C17 spelling __asm__ of the
 * keyword asm.
 *
 * Copyright (C) 2026 Kirill Brazhnikov <agamemnon886@gmail.com>
 * Modified by Kirill Brazhnikov, 2026-12-26: moved from
 * libpok/arch/x86_64/syscall.c; the comments name the files by their new
 * places.
 * Modified by Kirill Brazhnikov, 2026-12-27: the comments use the present names
 * of the libraries.
 * The modifications are distributed under the POK licence
 * (BSD-2-Clause, see POK-LICENSE).
 */

/**
 * @file
 * Syscalls of libcore on x86_64.
 */

#include <asp/syscall.h>
#include <types.h>

/**
 * @funcname lja_do_syscall
 *
 * @description
 * Performs a syscall. The convention (see jetos/csps/x86_64/src/syscalls.c) is
 * int $0x80 with the syscall ID in %%rax and the address of the arguments in
 * %%rbx; the result is returned in %%rax, other registers are preserved.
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
 * @row{ret, uint64_t, The ID, then the result}
 * @endtable
 *
 * @hlr
 *
 * @llr
 *
 * @design
 * 1. Set @p ret to @p{(uint64_t)syscall_id}.
 * 2. Execute the assembly code @p{int $0x80}.
 * 3. Return @p{(int32_t)ret}.
 *
 * @calls
 * None.
 */
/*
 * MISRA C:2025 Dir 1.2 and Dir 4.3 deviation: the system call instruction
 * is GNU inline assembly, isolated in this function.
 */
int32_t lja_do_syscall (pok_syscall_id_e syscall_id, pok_syscall_args_t* args)
{
   uint64_t ret = (uint64_t)syscall_id;

   // The kernel reads arguments and may write to user memory.
   __asm__ volatile ( "int $0x80"
                      : "+a" (ret)
                      : "b" (args)
                      : "memory");
   return (int32_t)ret;
}
