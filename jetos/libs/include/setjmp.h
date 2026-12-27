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
 * reserved for the implementation, _LIBJET_SETJMP_H, so that an application may
 * use every other name; longjmp() is declared without _Noreturn, a promise that
 * nothing would check.
 *
 * Modified by Kirill Brazhnikov, 2026-12-25: jmp_buf, __JB_SLOT and
 * __JB_VAL_FOR_ZERO are moved here from the <arch/setjmp.h> of x86_64 and that
 * of arm64, which defined them in the same way.
 *
 * Modified by Kirill Brazhnikov, 2026-12-26: moved from
 * libpok/include/setjmp.h; the comments name the files by their new places; a
 * comment names the new place of the documents of the library.
 *
 * Modified by Kirill Brazhnikov, 2026-12-27: the comments use the present names
 * of the libraries.
 */

/*
 * The <setjmp.h> header of libc: the type jmp_buf, and setjmp()
 * and longjmp() (jetos/libs/libc/docs, chapter "Non-local jumps"). setjmp() is
 * a function, not a macro. The signal masks of XSH sigsetjmp() and siglongjmp()
 * are not in the profile: a partition has no signals.
 *
 * The registers that a jump buffer holds, their places in it and its size
 * differ on x86_64 and arm64: each architecture defines them in its
 * <arch/setjmp.h> (jetos/libs/include/x86_64 and jetos/libs/include/arm64).
 * setjmp() and longjmp(), in assembly (jetos/libs/libc/setjmp), include this
 * header for the macros; its C declarations are left out there (__ASSEMBLER__).
 *
 * MISRA C:2025 Rule 5.10 and Rule 20.15 deviation (this header): this is the
 * <setjmp.h> header of JetOS's own C library (partitions are built
 * freestanding, without the system one), so it declares the standard names. Its
 * macros have names reserved for the implementation, so that they take no name
 * of the application. Its include guard is a name reserved for the
 * implementation, so that an application may use every other name.
 */
#ifndef _LIBJET_SETJMP_H
#define _LIBJET_SETJMP_H

#include <arch/setjmp.h>

/**
 * @macroname __JB_SLOT
 *
 * @description
 * The size of a slot of a jump buffer, in bytes: 8, a 64-bit register. On
 * x86_64 it is also the size of the return address on the stack.
 */
#define __JB_SLOT 8

/**
 * @macroname __JB_VAL_FOR_ZERO
 *
 * @description
 * The value that setjmp() returns when longjmp() is given 0, which it may
 * not return again: 1.
 */
#define __JB_VAL_FOR_ZERO 1

#ifndef __ASSEMBLER__

/**
 * @typename jmp_buf
 *
 * @description
 * The jump buffer of setjmp() and longjmp(): the environment of the caller
 * of setjmp(), the registers that a function must preserve, its stack
 * pointer and the address it goes on at, which longjmp() restores. An
 * array of @p{__JMP_BUF_SLOTS} unsigned 64-bit integers, one for each
 * register, at the places @p{__JB_RBX} to @p{__JB_RIP} on x86_64 and
 * @p{__JB_X19} to @p{__JB_D14} on arm64.
 */
typedef __UINT64_TYPE__ jmp_buf[__JMP_BUF_SLOTS];

/** @prototypes */
int setjmp(jmp_buf env);
void longjmp(jmp_buf env, int val); /* never returns */
/** @endprototypes */

#endif /* !__ASSEMBLER__ */

#endif /* _LIBJET_SETJMP_H */
