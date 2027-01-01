/*
 * Institute for System Programming of the Russian Academy of Sciences
 * Copyright (C) 2016 ISPRAS
 * Copyright (C) 2026-2027 Kirill Brazhnikov <agamemnon886@gmail.com>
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
 * This file also incorporates work covered by POK License.
 * Copyright (c) 2007-2009 POK team
 *
 * Modified by Kirill Brazhnikov, 2026-10-31: syscall arguments are
 * uintptr_t (64-bit support).
 *
 * Modified by Kirill Brazhnikov, 2026-11-02: MISRA C:2025: the header
 * guard isn't a reserved identifier.
 *
 * Modified by Kirill Brazhnikov, 2026-11-03: MISRA C:2025: deviations are
 * documented where a guideline can't be followed; the core headers that
 * declare the syscall implementations are included, so that the generated
 * syscall map doesn't declare them again (Rule 8.5).
 *
 * Modified by Kirill Brazhnikov, 2026-11-11: the Doxygen comments that don't
 * document a function definition are plain comments, so that only the function
 * headers are in the function documentation.
 *
 * Modified by Kirill Brazhnikov, 2026-11-13: the function declarations are
 * hidden from Doxygen (\cond): only the definitions of the functions are
 * documented; Doxygen comments for the file and its types (with their members).
 *
 * Modified by Kirill Brazhnikov, 2026-11-14: the macro SYSCALL_ENTRY of
 * kernel/core/syscall.c is moved here; the enum types are named with _e:
 * pok_ret_e (was pok_ret_t), pok_syscall_id_e (was pok_syscall_id_t); the
 * Doxygen comment of the file is removed (header files are not documented).
 *
 * Modified by Kirill Brazhnikov, 2026-12-05: the Doxygen comments are written
 * with the commands of misc/docs/Doxyfile.common (README.md, "Commands"):
 * code as @p, the tables as @table and @row (@params_macro and @d for
 * macros), the trace lists as @traced_from and @traces_to, the names in
 * @funcname, @typename, @macroname and @calls without backticks; the
 * function declarations of a header are hidden by the prototypes commands.
 *
 * Modified by Kirill Brazhnikov, 2026-12-06: the comments name libpok's
 * asp/syscall.h (it was arch/syscall.h, which is merged into it).
 *
 * Modified by Kirill Brazhnikov, 2026-12-07: it includes <uapi/jetos_errno.h>
 * (the POK_ERRNO_* codes) instead of <errno.h>, which is removed: the only
 * errno.h of JetOS is the <errno.h> of libpok's C library.
 *
 * Modified by Kirill Brazhnikov, 2026-12-12: it includes <errno.h>
 * (posix/include/errno.h) instead of <uapi/jetos_errno.h>, which is removed:
 * the results of the kernel's services are EOK and the error numbers of POSIX
 * (<errno.h>) instead of the POK_ERRNO_* codes, and their type is int32_t
 * instead of pok_ret_e.
 *
 * Modified by Kirill Brazhnikov, 2026-12-26: moved from
 * kernel/include/core/syscall.h; the comments name the files by their new
 * places; the wrappers of the syscalls aren't generated any more (comments).
 *
 * Modified by Kirill Brazhnikov, 2026-12-27: the comments use the present names
 * of the libraries. It includes <cons.h>, for the wrapper of the console write
 * system call.
 *
 * Modified by Kirill Brazhnikov, 2026-12-31: it includes <core/time.h>, for the
 * wrapper of a syscall.
 *
 * Modified by Kirill Brazhnikov, 2027-01-01: it includes <core/shm.h>, for the
 * wrappers of the system calls.
 */

#ifndef POK_SYSCALL_H
#define POK_SYSCALL_H

#include <config.h>

#include <types.h>
#include <errno.h>
#include <common.h>

#include <uapi/syscall_types.h>

/* The syscall implementations called by <uapi/syscall_map_arinc.h>. */
#include <core/thread.h>
#include <core/time.h>
#include <core/sched_arinc.h>
#include <core/partition_arinc.h>
#include <core/error_arinc.h>
#include <core/port.h>
#include <core/memblocks.h>
#include <core/shm.h>
#include <cons.h>

/*
 * Arguments are pointer-sized: user code passes pointers through them.
 *
 * Must match the definition in jetos/libs/include/asp/syscall.h.
 */
/**
 * @typename pok_syscall_args_t
 *
 * @description
 * The arguments of a syscall. Arguments are pointer-sized: user code passes
 * pointers through them. Must match the definition in
 * jetos/libs/include/asp/syscall.h.
 */
typedef struct
{
   uint32_t             nargs; /**< The number of arguments. */
   uintptr_t            arg1; /**< The first argument. */
   uintptr_t            arg2; /**< The second argument. */
   uintptr_t            arg3; /**< The third argument. */
   uintptr_t            arg4; /**< The fourth argument. */
   uintptr_t            arg5; /**< The fifth argument. */
} pok_syscall_args_t;

/**
 * @typename pok_syscall_info_t
 *
 * @description
 * Where a syscall comes from: the partition, the thread and the base address of
 * the partition.
 */
typedef struct
{
   pok_partition_id_t   partition; /**< The partition. */
   uint32_t             thread; /**< The thread. */
   uint32_t             base_addr; /**< The base address of the partition. */
}pok_syscall_info_t;

/*
 * MISRA C:2025 Rule 20.1 deviation: the header uses the types
 * 'pok_syscall_args_t' and 'pok_syscall_info_t' defined above.
 */
#include <uapi/syscall_map_arinc.h>


/*
 *  Function that performs the syscall. It is called by the 
 *  architecture interruption handler.
 *
 *  @param syscall_id
 *  This param correspond to the syscal which should be performed.
 *  The list of available syscalls is available in
 *  the definition of the pok_syscall_id_e type
 *
 *  @param args
 *  Arguments of the syscall. It corresponds to data useful
 *  to perform the syscall.
 *
 *  @param infos
 *  Informations about the syscall: which partition/thread
 *  initiates the syscall, etc ...
 *
 *  @return
 *  Returns an error code, which is defined in <errno.h>
 */

/** @prototypes */
int32_t	pok_core_syscall (const pok_syscall_id_e     syscall_id,
                              const pok_syscall_args_t*  args,
                              const pok_syscall_info_t*  infos);

/*
 * Initiate syscalls.
 * This part is defined in low-level layers, each architecture/bsp
 * initiate the syscall in a different way.
 */
int32_t pok_syscall_init(void);

/** @endprototypes */

/**
 * @macroname SYSCALL_ENTRY
 *
 * @description
 * A case of the dispatcher of pok_core_syscall_internal(): for the syscall id,
 * it calls its wrapper pok_syscall_wrapper_<id>() with the arguments args
 * (through unprotected_syscall()) and returns its result.
 *
 * @params_macro
 * @row{id, @d{The syscall ID (an enumerator of pok_syscall_id_e).}}
 * @endtable
 */
/*
 * MISRA C:2025 Rule 20.10 deviation: ## makes the name of the wrapper of the
 * syscall. Rule 20.12: id is used with ## and as an operand, which is
 * compliant because the arguments are enumerators of pok_syscall_id_e, not
 * macros (cppcheck's MISRA addon can't see that and reports the macro).
 */
#define SYSCALL_ENTRY(id) case (id): \
    return unprotected_syscall(pok_syscall_wrapper_ ## id, args); break;

#endif /* POK_SYSCALL_H */
