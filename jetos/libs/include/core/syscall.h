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
 * Modified by Kirill Brazhnikov, 2026-12-05: the Doxygen comments are written
 * with the commands of misc/docs/Doxyfile.common (README.md, "Commands"):
 * code as @p, the tables as @table and @row (@params_macro and @d for
 * macros), the trace lists as @traced_from and @traces_to, the names in
 * @funcname, @typename, @macroname and @calls without backticks.
 *
 * Modified by Kirill Brazhnikov, 2026-12-06: it includes <uapi/jetos_errno.h>
 * for the POK_ERRNO_* codes instead of <errno.h>, which is now the <errno.h>
 * of POSIX.1-2024.
 *
 * Modified by Kirill Brazhnikov, 2026-12-12: it includes <errno.h>
 * (posix/include/errno.h), the error numbers of POSIX, instead of
 * <uapi/jetos_errno.h>, which is removed.
 *
 * Modified by Kirill Brazhnikov, 2026-12-27: the include guard uses the present
 * name of the libraries.
 */

#ifndef LIBJET_SYSCALL_H
#define LIBJET_SYSCALL_H

#include <config.h>

#include <core/dependencies.h>

#include <types.h>
#include <errno.h>

#include <uapi/syscall_types.h>


#include <asp/syscall.h>

/**
 * @macroname pok_syscall0
 *
 * @description
 * Makes a system call with 0 arguments: lja_syscall0() of the architecture.
 */
#define pok_syscall0 lja_syscall0

/**
 * @macroname pok_syscall1
 *
 * @description
 * Makes a system call with 1 argument: lja_syscall1() of the architecture.
 */
#define pok_syscall1 lja_syscall1

/**
 * @macroname pok_syscall2
 *
 * @description
 * Makes a system call with 2 arguments: lja_syscall2() of the architecture.
 */
#define pok_syscall2 lja_syscall2

/**
 * @macroname pok_syscall3
 *
 * @description
 * Makes a system call with 3 arguments: lja_syscall3() of the architecture.
 */
#define pok_syscall3 lja_syscall3

/**
 * @macroname pok_syscall4
 *
 * @description
 * Makes a system call with 4 arguments: lja_syscall4() of the architecture.
 */
#define pok_syscall4 lja_syscall4

/**
 * @macroname pok_syscall5
 *
 * @description
 * Makes a system call with 5 arguments: lja_syscall5() of the architecture.
 */
#define pok_syscall5 lja_syscall5

// This should come after pok_syscall* definitions
#include <uapi/syscall_map_arinc.h>

#endif /* LIBJET_SYSCALL_H */
