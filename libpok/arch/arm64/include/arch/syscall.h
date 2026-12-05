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
 * This file also incorporates work covered by POK License.
 * Copyright (c) 2007-2009 POK team
 *
 * Modified by Kirill Brazhnikov, 2026-10-31: adapted from
 * libpok/arch/x86/include/arch/syscall.h for arm64.
 *
 * Modified by Kirill Brazhnikov, 2026-11-02: MISRA C:2025: the header
 * guard isn't a reserved identifier; U suffixes for unsigned constants;
 * macro parameters are parenthesized.
 *
 * Modified by Kirill Brazhnikov, 2026-11-03: long lines are wrapped at 80
 * columns.
 *
 * Modified by Kirill Brazhnikov, 2026-11-13: the function declarations are
 * hidden from Doxygen (\cond): only the definitions of the functions are
 * documented.
 *
 * Modified by Kirill Brazhnikov, 2026-11-14: the enum types are named with _e:
 * pok_ret_e (was pok_ret_t), pok_syscall_id_e (was pok_syscall_id_t).
 *
 * Modified by Kirill Brazhnikov, 2026-12-05: the function declarations are
 * hidden from Doxygen by the prototypes commands of
 * misc/docs/Doxyfile.common (README.md, "Commands").
 */

#ifndef LIBPOK_ARM64_SYSCALL_H
#define LIBPOK_ARM64_SYSCALL_H

#include <uapi/syscall_types.h>
#include <types.h>

/* Documented with its x86_64 definition. */
#define LIBJET_ARCH_DECLARE_SYSCALL 1

/* Must match the kernel's definition (kernel/include/core/syscall.h). */
/* Documented with its x86_64 definition. */
typedef struct
{
	 /**
	  * arm64: The number of arguments used (0 to 5).
	  */
	 uint32_t             nargs;
	 uintptr_t            arg1; /**< arm64: The first argument. */
	 uintptr_t            arg2; /**< arm64: The second argument. */
	 uintptr_t            arg3; /**< arm64: The third argument. */
	 uintptr_t            arg4; /**< arm64: The fourth argument. */
	 uintptr_t            arg5; /**< arm64: The fifth argument. */
} pok_syscall_args_t;

/* As on x86, all syscalls go through a single function. */
/** @prototypes */
pok_ret_e lja_do_syscall (pok_syscall_id_e syscall_id,
    pok_syscall_args_t* args);
/** @endprototypes */

/* Documented with its x86_64 definition. */
#define lja_syscall0(sid) \
			 lja_do_syscall((sid), \
	     &((pok_syscall_args_t){0U,0U,0U,0U,0U,0U}))

/* Documented with its x86_64 definition. */
#define lja_syscall1(sid,arg1) \
			 lja_do_syscall((sid), \
	     &((pok_syscall_args_t){1U,(arg1),0U,0U,0U,0U}))

/* Documented with its x86_64 definition. */
#define lja_syscall2(sid,arg1,arg2) \
			 lja_do_syscall((sid), \
	     &((pok_syscall_args_t){2U,(arg1),(arg2),0U,0U,0U}))

/* Documented with its x86_64 definition. */
#define lja_syscall3(sid,arg1,arg2,arg3) \
			 lja_do_syscall((sid), \
	     &((pok_syscall_args_t){3U,(arg1),(arg2),(arg3),0U,0U}))

/* Documented with its x86_64 definition. */
#define lja_syscall4(sid,arg1,arg2,arg3,arg4) \
			 lja_do_syscall((sid), \
	     &((pok_syscall_args_t){4U,(arg1),(arg2),(arg3),(arg4),0U}))

/* Documented with its x86_64 definition. */
#define lja_syscall5(sid,arg1,arg2,arg3,arg4,arg5) \
			 lja_do_syscall((sid), \
	     &((pok_syscall_args_t){5U,(arg1),(arg2),(arg3),(arg4),(arg5)}))

#endif /* LIBPOK_ARM64_SYSCALL_H */
