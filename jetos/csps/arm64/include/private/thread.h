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
 * Modified by Kirill Brazhnikov, 2026-11-02: MISRA C:2025: the header
 * guard isn't a reserved identifier.
 *
 * Modified by Kirill Brazhnikov, 2026-11-12: Doxygen comments for the file
 * and the fields of its type.
 *
 * Modified by Kirill Brazhnikov, 2026-11-13: struct jet_context is used as the
 * typedef jet_context_t (declared in asp/cswitch.h); ja_kernel_thread() is
 * declared here.
 *
 * Modified by Kirill Brazhnikov, 2026-11-14: the Doxygen comment of the file is
 * removed (header files are not documented).
 *
 * Modified by Kirill Brazhnikov, 2026-11-15: moved from
 * kernel/arch/arm64/thread.h (the CPU support packages are in kernel/csps);
 * the comments name the new paths.
 *
 * Modified by Kirill Brazhnikov, 2026-12-05: the function declarations are
 * hidden from Doxygen by the prototypes commands of
 * misc/docs/Doxyfile.common (README.md, "Commands").
 *
 * Modified by Kirill Brazhnikov, 2026-12-13: the places of the registers in
 * struct jet_context and its size are macros here, which cswitch.S includes;
 * the C declarations are left out for assembly (__ASSEMBLER__).
 *
 * Modified by Kirill Brazhnikov, 2026-12-25: ja_kernel_thread() is declared
 * in <asp/cswitch.h>.
 *
 * Modified by Kirill Brazhnikov, 2026-12-26: moved from
 * kernel/csps/arm64/thread.h; the comments name the files by their new places;
 * the package has documents of its own, so the definitions that x86_64 has
 * under the same names have a header in each package.
 */

#ifndef POK_ARM64_THREAD_H
#define POK_ARM64_THREAD_H

/**
 * @macroname JA_CONTEXT_PAIR
 *
 * @description
 * The size of a pair of 64-bit registers in a context, which one stp
 * stores and one ldp loads, in bytes: 16.
 */
#define JA_CONTEXT_PAIR 16

/**
 * @name Places of the registers in the context of a kernel thread on arm64
 * The offsets in bytes in struct jet_context at which
 * ja_context_switch() stores each pair of registers and context_restore()
 * loads it (cswitch.S), one pair after the other.
 * @{
 */

/**
 * @macroname JA_CONTEXT_X19
 *
 * @description
 * The place of x19 and x20, the first pair: 0.
 */
#define JA_CONTEXT_X19 0

/**
 * @macroname JA_CONTEXT_X21
 *
 * @description
 * The place of x21 and x22, the pair after x19 and x20 (the first pair,
 * @p{JA_CONTEXT_X19}, is at 0).
 */
#define JA_CONTEXT_X21 JA_CONTEXT_PAIR

/**
 * @macroname JA_CONTEXT_X23
 *
 * @description
 * The place of x23 and x24, the pair after x21 and x22.
 */
#define JA_CONTEXT_X23 (JA_CONTEXT_X21 + JA_CONTEXT_PAIR)

/**
 * @macroname JA_CONTEXT_X25
 *
 * @description
 * The place of x25 and x26, the pair after x23 and x24.
 */
#define JA_CONTEXT_X25 (JA_CONTEXT_X23 + JA_CONTEXT_PAIR)

/**
 * @macroname JA_CONTEXT_X27
 *
 * @description
 * The place of x27 and x28, the pair after x25 and x26.
 */
#define JA_CONTEXT_X27 (JA_CONTEXT_X25 + JA_CONTEXT_PAIR)

/**
 * @macroname JA_CONTEXT_FP
 *
 * @description
 * The place of the frame pointer x29 and the link register x30 (members
 * fp and lr), the pair after x27 and x28.
 */
#define JA_CONTEXT_FP (JA_CONTEXT_X27 + JA_CONTEXT_PAIR)

/**
 * @macroname JA_CONTEXT_DAIF
 *
 * @description
 * The place of the interrupt mask DAIF (member daif), followed by the
 * padding: the pair after x29 and x30.
 */
#define JA_CONTEXT_DAIF (JA_CONTEXT_FP + JA_CONTEXT_PAIR)

/** @} */

/**
 * @macroname JA_CONTEXT_SIZE
 *
 * @description
 * The size of the context of a kernel thread (jet_context_t) in bytes: 112,
 * the pair of DAIF and the padding after the place of DAIF.
 */
#define JA_CONTEXT_SIZE (JA_CONTEXT_DAIF + JA_CONTEXT_PAIR)

#ifndef __ASSEMBLER__

#include <types.h>
#include <asp/cswitch.h>

/**
 * @typename jet_context_t
 *
 * @description
 * The context of a kernel thread that isn't running, stored on its kernel
 * stack by ja_context_switch() (cswitch.S) and restored when the thread runs
 * again; pok_thread_t points to it (sp). Only the callee-saved registers
 * (AAPCS64) are stored, with the interrupt mask. cswitch.S uses the layout
 * (@p{JA_CONTEXT_X19} and the other places of the registers). The size is a
 * multiple of 16, so that the stack stays aligned.
 */
struct jet_context
{
  uint64_t x19_x28[10]; /**< x19 to x28 (callee-saved; x19 is the
                             function that a new thread runs, for
                             ja_kernel_thread). */
  uint64_t fp;    /**< x29, the frame pointer. */
  uint64_t lr;    /**< x30, where ja_context_switch() returns to. */
  uint64_t daif;  /**< The interrupt mask (DAIF). */
  uint64_t pad;   /**< Padding to a multiple of 16 bytes. */
};

#endif /* !__ASSEMBLER__ */

#endif /* !POK_ARM64_THREAD_H */
