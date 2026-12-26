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
 * Modified by Kirill Brazhnikov, 2026-11-02: MISRA C:2025: the header
 * guard isn't a reserved identifier.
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
 *
 * Modified by Kirill Brazhnikov, 2026-12-06: pok_syscall_args_t, the
 * declaration of lja_do_syscall() and the macros lja_syscall0() to
 * lja_syscall5() are moved here from
 * libpok/arch/x86_64/include/arch/syscall.h and
 * libpok/arch/arm64/include/arch/syscall.h, which had the same code (the
 * POK team notice comes with them); the declarations of lja_syscall0() to
 * lja_syscall5() as functions, for an architecture without the macros, are
 * removed with LIBJET_ARCH_DECLARE_SYSCALL.
 *
 * Modified by Kirill Brazhnikov, 2026-12-12: the results of the kernel's
 * services are EOK and the error numbers of POSIX (<errno.h>) instead of the
 * POK_ERRNO_* codes, and their type is int32_t instead of pok_ret_e.
 *
 * Modified by Kirill Brazhnikov, 2026-12-26: moved from
 * libpok/include/asp/syscall.h; the comments name the files by their new
 * places.
 */

#ifndef LIBJET_ASP_SYSCALL_H
#define LIBJET_ASP_SYSCALL_H

#include <config.h>
#include <types.h>

#include <uapi/syscall_types.h>

/**
 * @typename pok_syscall_args_t
 *
 * @description
 * The arguments of a system call, passed to the kernel by address
 * (lja_do_syscall()). It must match the kernel's definition
 * (jetos/kernel/include/core/syscall.h).
 */
typedef struct
{
	 /**
	  * The number of arguments used (0 to 5).
	  */
	 uint32_t             nargs;
	 uintptr_t            arg1; /**< The first argument. */
	 uintptr_t            arg2; /**< The second argument. */
	 uintptr_t            arg3; /**< The third argument. */
	 uintptr_t            arg4; /**< The fourth argument. */
	 uintptr_t            arg5; /**< The fifth argument. */
} pok_syscall_args_t;

/*
 * To reduce the number of functions and improve code coverage, only one
 * function performs the syscall (lja_do_syscall(), in
 * jetos/libs/libcore/<arch>/syscall.c); the others are macros.
 */
/** @prototypes */
int32_t lja_do_syscall (pok_syscall_id_e syscall_id,
    pok_syscall_args_t* args);
/** @endprototypes */

/**
 * @macroname lja_syscall0
 *
 * @description
 * Makes the system call @p sid with 0 arguments: calls lja_do_syscall() with a
 * pok_syscall_args_t made of them (the unused ones 0). Evaluates to the result
 * of the call, EOK or an error number (int32_t).
 *
 * @params_macro
 * @row{sid, @d{The system call (pok_syscall_id_e).}}
 * @endtable
 */
#define lja_syscall0(sid) \
			 lja_do_syscall((sid), \
	     &((pok_syscall_args_t){0U,0U,0U,0U,0U,0U}))

/**
 * @macroname lja_syscall1
 *
 * @description
 * Makes the system call @p sid with 1 argument: calls lja_do_syscall() with a
 * pok_syscall_args_t made of them (the unused ones 0). Evaluates to the result
 * of the call, EOK or an error number (int32_t).
 *
 * @params_macro
 * @row{sid, @d{The system call (pok_syscall_id_e).}}
 * @row{arg1, @d{Its argument 1 (uintptr_t).}}
 * @endtable
 */
#define lja_syscall1(sid,arg1) \
			 lja_do_syscall((sid), \
	     &((pok_syscall_args_t){1U,(arg1),0U,0U,0U,0U}))

/**
 * @macroname lja_syscall2
 *
 * @description
 * Makes the system call @p sid with 2 arguments: calls lja_do_syscall() with a
 * pok_syscall_args_t made of them (the unused ones 0). Evaluates to the result
 * of the call, EOK or an error number (int32_t).
 *
 * @params_macro
 * @row{sid, @d{The system call (pok_syscall_id_e).}}
 * @row{arg1, @d{Its argument 1 (uintptr_t).}}
 * @row{arg2, @d{Its argument 2 (uintptr_t).}}
 * @endtable
 */
#define lja_syscall2(sid,arg1,arg2) \
			 lja_do_syscall((sid), \
	     &((pok_syscall_args_t){2U,(arg1),(arg2),0U,0U,0U}))

/**
 * @macroname lja_syscall3
 *
 * @description
 * Makes the system call @p sid with 3 arguments: calls lja_do_syscall() with a
 * pok_syscall_args_t made of them (the unused ones 0). Evaluates to the result
 * of the call, EOK or an error number (int32_t).
 *
 * @params_macro
 * @row{sid, @d{The system call (pok_syscall_id_e).}}
 * @row{arg1, @d{Its argument 1 (uintptr_t).}}
 * @row{arg2, @d{Its argument 2 (uintptr_t).}}
 * @row{arg3, @d{Its argument 3 (uintptr_t).}}
 * @endtable
 */
#define lja_syscall3(sid,arg1,arg2,arg3) \
			 lja_do_syscall((sid), \
	     &((pok_syscall_args_t){3U,(arg1),(arg2),(arg3),0U,0U}))

/**
 * @macroname lja_syscall4
 *
 * @description
 * Makes the system call @p sid with 4 arguments: calls lja_do_syscall() with a
 * pok_syscall_args_t made of them (the unused ones 0). Evaluates to the result
 * of the call, EOK or an error number (int32_t).
 *
 * @params_macro
 * @row{sid, @d{The system call (pok_syscall_id_e).}}
 * @row{arg1, @d{Its argument 1 (uintptr_t).}}
 * @row{arg2, @d{Its argument 2 (uintptr_t).}}
 * @row{arg3, @d{Its argument 3 (uintptr_t).}}
 * @row{arg4, @d{Its argument 4 (uintptr_t).}}
 * @endtable
 */
#define lja_syscall4(sid,arg1,arg2,arg3,arg4) \
			 lja_do_syscall((sid), \
	     &((pok_syscall_args_t){4U,(arg1),(arg2),(arg3),(arg4),0U}))

/**
 * @macroname lja_syscall5
 *
 * @description
 * Makes the system call @p sid with 5 arguments: calls lja_do_syscall() with a
 * pok_syscall_args_t made of them (the unused ones 0). Evaluates to the result
 * of the call, EOK or an error number (int32_t).
 *
 * @params_macro
 * @row{sid, @d{The system call (pok_syscall_id_e).}}
 * @row{arg1, @d{Its argument 1 (uintptr_t).}}
 * @row{arg2, @d{Its argument 2 (uintptr_t).}}
 * @row{arg3, @d{Its argument 3 (uintptr_t).}}
 * @row{arg4, @d{Its argument 4 (uintptr_t).}}
 * @row{arg5, @d{Its argument 5 (uintptr_t).}}
 * @endtable
 */
#define lja_syscall5(sid,arg1,arg2,arg3,arg4,arg5) \
			 lja_do_syscall((sid), \
	     &((pok_syscall_args_t){5U,(arg1),(arg2),(arg3),(arg4),(arg5)}))

#endif /* LIBJET_ASP_SYSCALL_H */
