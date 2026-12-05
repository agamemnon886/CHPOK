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

#ifndef LIBJET_ASP_SYSCALL_H
#define LIBJET_ASP_SYSCALL_H

#include <config.h>

#include <uapi/syscall_types.h>

#include <arch/syscall.h>

#ifndef LIBJET_ARCH_DECLARE_SYSCALL

/* 
 * Call syscall with given id and number of arguments.
 * 
 * If arch defines macro 'LIBJET_ARCH_DECLARE_SYSCALL', it should provide
 * definitions with same usage.
 */
/** @prototypes */
pok_ret_e lja_syscall0  (pok_syscall_id_e syscall_id);

pok_ret_e lja_syscall1  (pok_syscall_id_e syscall_id,
        uint32_t arg1);

pok_ret_e lja_syscall2  (pok_syscall_id_e syscall_id,
        uint32_t         arg1,
        uint32_t         arg2);

pok_ret_e lja_syscall3 (pok_syscall_id_e  syscall_id,
        uint32_t          arg1,
        uint32_t          arg2,
        uint32_t          arg3);

pok_ret_e lja_syscall4 (pok_syscall_id_e  syscall_id,
        uint32_t          arg1,
        uint32_t          arg2,
        uint32_t          arg3,
        uint32_t          arg4);

pok_ret_e lja_syscall5 (pok_syscall_id_e  syscall_id,
        uint32_t arg1,
        uint32_t arg2,
        uint32_t arg3,
        uint32_t arg4,
        uint32_t arg5);
/** @endprototypes */

#endif /* LIBJET_ARCH_DECLARE_SYSCALL */

#endif /* LIBJET_ASP_SYSCALL_H */
