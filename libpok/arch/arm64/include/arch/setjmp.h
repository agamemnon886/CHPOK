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
 */

/*
 * The jump buffer of setjmp() and longjmp() on arm64, for <setjmp.h>: the
 * places of the registers in it, which libpok/libc/setjmp/arm64.S stores
 * and loads in pairs, and the type jmp_buf. The macros can be included in
 * assembly; the type is left out there (__ASSEMBLER__).
 *
 * MISRA C:2025 Rule 5.10 and Rule 20.15 deviation (this header): it is part of
 * the <setjmp.h> header of libpok's own C library, so it defines the standard
 * name jmp_buf; its macros have names reserved to the implementation, so that
 * they take no name of the application. Its include guard is a name reserved
 * for the implementation, so that an application may use every other name.
 */
#ifndef _LIBJET_ARCH_SETJMP_H
#define _LIBJET_ARCH_SETJMP_H

/*
 * The size of a slot of a jump buffer, in bytes.
 *
 * Documented with its x86_64 definition:
 * libpok/arch/x86_64/include/arch/setjmp.h.
 */
#define __JB_SLOT 8

/**
 * @macroname __JB_PAIR
 *
 * @description
 * The size of a pair of slots, which one stp stores and one ldp loads, in
 * bytes.
 */
#define __JB_PAIR (__JB_SLOT + __JB_SLOT)

/**
 * @name Places of the registers in a jump buffer on arm64
 * The offsets in bytes in a jmp_buf at which setjmp() stores each pair of
 * registers and longjmp() loads it (libpok/libc/setjmp/arm64.S), one after
 * the other: the registers that a function must preserve, x19 to x28, the
 * frame pointer x29 and the link register x30, the stack pointer, and d8 to
 * d15, the lower halves of v8 to v15, which a function must preserve too.
 * @{
 */

/**
 * @macroname __JB_X19
 *
 * @description
 * The place of x19 and x20, the first pair: 0.
 */
#define __JB_X19 0

/**
 * @macroname __JB_X21
 *
 * @description
 * The place of x21 and x22, the pair after x19 and x20 (the first pair,
 * @p{__JB_X19}, is at 0).
 */
#define __JB_X21 __JB_PAIR

/**
 * @macroname __JB_X23
 *
 * @description
 * The place of x23 and x24, the pair after x21 and x22.
 */
#define __JB_X23 (__JB_X21 + __JB_PAIR)

/**
 * @macroname __JB_X25
 *
 * @description
 * The place of x25 and x26, the pair after x23 and x24.
 */
#define __JB_X25 (__JB_X23 + __JB_PAIR)

/**
 * @macroname __JB_X27
 *
 * @description
 * The place of x27 and x28, the pair after x25 and x26.
 */
#define __JB_X27 (__JB_X25 + __JB_PAIR)

/**
 * @macroname __JB_X29
 *
 * @description
 * The place of the frame pointer x29 and the link register x30, the
 * address that setjmp() returns to, the pair after x27 and x28.
 */
#define __JB_X29 (__JB_X27 + __JB_PAIR)

/**
 * @macroname __JB_SP
 *
 * @description
 * The place of the stack pointer, the slot after x29 and x30.
 */
#define __JB_SP (__JB_X29 + __JB_PAIR)

/**
 * @macroname __JB_D8
 *
 * @description
 * The place of d8 and d9, the pair after the stack pointer.
 */
#define __JB_D8 (__JB_SP + __JB_SLOT)

/**
 * @macroname __JB_D10
 *
 * @description
 * The place of d10 and d11, the pair after d8 and d9.
 */
#define __JB_D10 (__JB_D8 + __JB_PAIR)

/**
 * @macroname __JB_D12
 *
 * @description
 * The place of d12 and d13, the pair after d10 and d11.
 */
#define __JB_D12 (__JB_D10 + __JB_PAIR)

/**
 * @macroname __JB_D14
 *
 * @description
 * The place of d14 and d15, the last pair, after d12 and d13.
 */
#define __JB_D14 (__JB_D12 + __JB_PAIR)

/** @} */

/*
 * The number of slots of a jump buffer, one after the last place: 21.
 *
 * Documented with its x86_64 definition:
 * libpok/arch/x86_64/include/arch/setjmp.h.
 */
#define __JMP_BUF_SLOTS ((__JB_D14 + __JB_PAIR) / __JB_SLOT)

/*
 * The value that setjmp() returns when longjmp() is given 0.
 *
 * Documented with its x86_64 definition:
 * libpok/arch/x86_64/include/arch/setjmp.h.
 */
#define __JB_VAL_FOR_ZERO 1

/**
 * @macroname __JB_INSN
 *
 * @description
 * The alignment of the code of setjmp() and longjmp(), in bytes: 4, the
 * size of an A64 instruction.
 */
#define __JB_INSN 4

#ifndef __ASSEMBLER__
/*
 * The jump buffer of setjmp() and longjmp().
 *
 * Documented with its x86_64 definition
 * (libpok/arch/x86_64/include/arch/setjmp.h): the types defined for each
 * architecture have one header.
 */
typedef __UINT64_TYPE__ jmp_buf[__JMP_BUF_SLOTS];
#endif

#endif /* _LIBJET_ARCH_SETJMP_H */
