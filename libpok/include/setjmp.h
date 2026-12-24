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
 */

/*
 * The <setjmp.h> header of libpok's C library: the type jmp_buf, which each
 * architecture defines in its <arch/setjmp.h> (libpok/arch/x86_64/include
 * and libpok/arch/arm64/include), and setjmp() and longjmp()
 * (docs/SRQs/libc, chapter "Non-local jumps"). setjmp() is a function, not
 * a macro. The signal masks of XSH sigsetjmp() and siglongjmp() are not in
 * the profile: a partition has no signals.
 *
 * MISRA C:2025 Rule 5.10 and Rule 20.15 deviation (this header): this is the
 * <setjmp.h> header of libpok's own C library (partitions are built
 * freestanding, without the system one), so it declares the standard names. Its
 * include guard is a name reserved for the implementation, so that an
 * application may use every other name.
 */
#ifndef _LIBJET_SETJMP_H
#define _LIBJET_SETJMP_H

#include <arch/setjmp.h>

/** @prototypes */
int setjmp(jmp_buf env);
void longjmp(jmp_buf env, int val); /* never returns */
/** @endprototypes */

#endif /* _LIBJET_SETJMP_H */
