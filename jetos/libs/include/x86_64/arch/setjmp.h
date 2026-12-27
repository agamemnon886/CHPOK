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
 * Modified by Kirill Brazhnikov, 2026-12-24: the include guard is a name
 * reserved for the implementation, _LIBJET_ARCH_SETJMP_H, so that an
 * application may use every other name.
 *
 * Modified by Kirill Brazhnikov, 2026-12-25: jmp_buf, __JB_SLOT and
 * __JB_VAL_FOR_ZERO, the same on arm64, are moved to <setjmp.h>.
 *
 * Modified by Kirill Brazhnikov, 2026-12-26: moved from
 * libpok/arch/x86_64/include/arch/setjmp.h; the comments name the files by
 * their new places.
 *
 * Modified by Kirill Brazhnikov, 2026-12-27: the comments use the present names
 * of the libraries.
 */

/*
 * The jump buffer of setjmp() and longjmp() on x86_64, for <setjmp.h>, the only
 * one that includes this header: the places of the registers in it, which
 * jetos/libs/libc/setjmp/x86_64.S stores and loads, and its size.
 *
 * MISRA C:2025 Rule 5.10 and Rule 20.15 deviation (this header): it is part of
 * the <setjmp.h> header of JetOS's own C library; its macros and its include
 * guard have names reserved for the implementation, so that an application may
 * use every other name.
 */
#ifndef _LIBJET_ARCH_SETJMP_H
#define _LIBJET_ARCH_SETJMP_H

/**
 * @name Places of the registers in a jump buffer on x86_64
 * The offsets in bytes in a jmp_buf at which setjmp() stores each register
 * and longjmp() loads it (jetos/libs/libc/setjmp/x86_64.S), one slot after the
 * other.
 * @{
 */

/**
 * @macroname __JB_RBX
 *
 * @description
 * The place of rbx, the first slot: 0.
 */
#define __JB_RBX 0

/**
 * @macroname __JB_RBP
 *
 * @description
 * The place of rbp, the slot after rbx (the first slot, @p{__JB_RBX}, is at
 * 0).
 */
#define __JB_RBP __JB_SLOT

/**
 * @macroname __JB_R12
 *
 * @description
 * The place of r12, the slot after rbp.
 */
#define __JB_R12 (__JB_RBP + __JB_SLOT)

/**
 * @macroname __JB_R13
 *
 * @description
 * The place of r13, the slot after r12.
 */
#define __JB_R13 (__JB_R12 + __JB_SLOT)

/**
 * @macroname __JB_R14
 *
 * @description
 * The place of r14, the slot after r13.
 */
#define __JB_R14 (__JB_R13 + __JB_SLOT)

/**
 * @macroname __JB_R15
 *
 * @description
 * The place of r15, the slot after r14.
 */
#define __JB_R15 (__JB_R14 + __JB_SLOT)

/**
 * @macroname __JB_RSP
 *
 * @description
 * The place of the stack pointer of the caller of setjmp(), as it is after
 * the return, the slot after r15.
 */
#define __JB_RSP (__JB_R15 + __JB_SLOT)

/**
 * @macroname __JB_RIP
 *
 * @description
 * The place of the address that setjmp() returns to, the last slot, after
 * the stack pointer.
 */
#define __JB_RIP (__JB_RSP + __JB_SLOT)

/** @} */

/**
 * @macroname __JMP_BUF_SLOTS
 *
 * @description
 * The number of slots of a jump buffer, one after the last place: 8 on
 * x86_64 (rbx, rbp, r12 to r15, the stack pointer and the return address),
 * 21 on arm64 (x19 to x30, the stack pointer and d8 to d15,
 * jetos/libs/include/arm64/arch/setjmp.h).
 */
#define __JMP_BUF_SLOTS ((__JB_RIP + __JB_SLOT) / __JB_SLOT)

#endif /* _LIBJET_ARCH_SETJMP_H */
