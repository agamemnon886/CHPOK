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
 */

// The numbers of __libc_signal_entry() of libc on arm64, for assembly code.

#ifndef LIBJET_ARM64_SIGNAL_ENTRY_H
#define LIBJET_ARM64_SIGNAL_ENTRY_H

/**
 * @macroname __LIBC_FP_REGISTER
 *
 * @description
 * The size of a floating-point register: 128 bits.
 */
#define __LIBC_FP_REGISTER 16

/**
 * @macroname __LIBC_FP_PLACE
 *
 * @description
 * The place of a floating-point register on the stack: behind FPSR and FPCR,
 * which need as much as one register.
 *
 * @params_macro
 * @row{n, @d{The number of the register, 0 to 31.}}
 * @endtable
 */
#define __LIBC_FP_PLACE(n) (((n) + 1) * __LIBC_FP_REGISTER)

/**
 * @macroname __LIBC_FP_SIZE
 *
 * @description
 * The size of all that __libc_signal_entry() stores: FPSR, FPCR and the 32
 * registers. A multiple of 16, as the stack pointer has to be.
 */
#define __LIBC_FP_SIZE __LIBC_FP_PLACE(32)

#endif /* LIBJET_ARM64_SIGNAL_ENTRY_H */
