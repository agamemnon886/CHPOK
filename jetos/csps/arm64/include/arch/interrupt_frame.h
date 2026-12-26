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
 * Modified by Kirill Brazhnikov, 2026-11-13: struct jet_interrupt_context is
 * defined here without a typedef: its typedef, interrupt_frame, is declared in
 * asp/cswitch.h (included here), which the rest of the kernel uses by pointer;
 * Doxygen comments for the file and the members of its types; the types and
 * macros defined in the same way for x86_64 are documented with their x86_64
 * definitions.
 *
 * Modified by Kirill Brazhnikov, 2026-11-14: the Doxygen comment of the file is
 * removed (header files are not documented).
 *
 * Modified by Kirill Brazhnikov, 2026-11-15: moved from
 * kernel/arch/arm64/include/arch/interrupt_frame.h (the CPU support packages
 * are in kernel/csps); the comments name the new paths.
 *
 * Modified by Kirill Brazhnikov, 2026-12-13: the layout of the frame is
 * described by macros here, which vectors.S includes; the C declarations
 * are left out for assembly (__ASSEMBLER__).
 *
 * Modified by Kirill Brazhnikov, 2026-12-26: moved from
 * kernel/csps/arm64/include/arch/interrupt_frame.h; the comments name the files
 * by their new places; the package has documents of its own, so the definitions
 * that x86_64 has under the same names have a header in each package.
 */

#ifndef JA_ARM64_INTERRUPT_FRAME
#define JA_ARM64_INTERRUPT_FRAME

/**
 * @name The layout of an interrupt frame on arm64
 * The offsets in bytes in struct jet_interrupt_context, which the entries
 * of vectors.S fill and restore: register xn at n times
 * @p{JA_FRAME_REG_SIZE}, then SP_EL0, ELR_EL1 and SPSR_EL1.
 * @{
 */

/**
 * @macroname JA_FRAME_REG_SIZE
 *
 * @description
 * The size of a register in the frame, in bytes: 8.
 */
#define JA_FRAME_REG_SIZE 8

/**
 * @macroname JA_FRAME_X30
 *
 * @description
 * The place of x30, followed by SP_EL0: register 30.
 */
#define JA_FRAME_X30 (30 * JA_FRAME_REG_SIZE)

/**
 * @macroname JA_FRAME_ELR
 *
 * @description
 * The place of ELR_EL1, followed by SPSR_EL1: after x30 and SP_EL0.
 */
#define JA_FRAME_ELR (JA_FRAME_X30 + JA_FRAME_REG_SIZE + JA_FRAME_REG_SIZE)

/**
 * @macroname JA_FRAME_SIZE
 *
 * @description
 * The size of the frame, in bytes: 272, a multiple of 16, so that the
 * stack stays aligned; after ELR_EL1 and SPSR_EL1.
 */
#define JA_FRAME_SIZE (JA_FRAME_ELR + JA_FRAME_REG_SIZE + JA_FRAME_REG_SIZE)

/** @} */

#ifndef __ASSEMBLER__

#include <stdint.h>
#include <asp/cswitch.h>

/**
 * @typename interrupt_frame
 *
 * @description
 * The registers saved on an interrupt or exception (an interrupt frame), on the
 * kernel stack, by the entries of vectors.S: x0 to x30, the user stack pointer,
 * the return address and the saved state. The macros of its layout
 * (@p{JA_FRAME_X30}, @p{JA_FRAME_ELR} and @p{JA_FRAME_SIZE}) have to
 * correspond to it. The size is a multiple of 16, so that the stack stays
 * aligned.
 */
struct jet_interrupt_context
{
  uint64_t x[31]; /**< x0 - x30. */
  uint64_t sp_el0; /**< The user stack pointer. */
  uint64_t elr; /**< The return address. */
  uint64_t spsr; /**< The saved processor state. */
};

#endif /* !__ASSEMBLER__ */

#endif /* JA_ARM64_INTERRUPT_FRAME */
