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
 * Modified by Kirill Brazhnikov, 2026-10-31: ported from
 * kernel/arch/x86/include/arch/interrupt_frame.h to x86_64 (64-bit).
 *
 * Modified by Kirill Brazhnikov, 2026-11-02: MISRA C:2025: the header
 * guard isn't a reserved identifier.
 *
 * Modified by Kirill Brazhnikov, 2026-11-13: struct jet_interrupt_context is
 * defined here without a typedef: its typedef, interrupt_frame, is declared in
 * asp/cswitch.h (included here), which the rest of the kernel uses by pointer;
 * Doxygen comments for the file and its types (with their members).
 *
 * Modified by Kirill Brazhnikov, 2026-11-14: the Doxygen comment of the file is
 * removed (header files are not documented).
 *
 * Modified by Kirill Brazhnikov, 2026-11-15: moved from
 * kernel/arch/x86_64/include/arch/interrupt_frame.h (the CPU support packages
 * are in kernel/csps); the comments name the new paths.
 *
 * Modified by Kirill Brazhnikov, 2026-12-05: the Doxygen comments are written
 * with the commands of misc/docs/Doxyfile.common (README.md, "Commands"):
 * code as @p, the tables as @table and @row (@params_macro and @d for
 * macros), the trace lists as @traced_from and @traces_to, the names in
 * @funcname, @typename, @macroname and @calls without backticks.
 *
 * Modified by Kirill Brazhnikov, 2026-12-26: moved from
 * kernel/csps/x86_64/include/arch/interrupt_frame.h; the comments name the
 * files by their new places; the package has documents of its own, so the
 * definitions that arm64 has under the same names have a header in each
 * package.
 */

#ifndef JA_X86_64_INTERRUPT_FRAME
#define JA_X86_64_INTERRUPT_FRAME

#include <stdint.h>
#include <asp/cswitch.h>

/*
 * Registers saved on interrupt entry (see interrupt_entries.S).
 *
 * The order is the reverse of the push order.
 */
/**
 * @typename interrupt_frame
 *
 * @description
 * The registers saved on an interrupt or exception (an interrupt frame), on the
 * kernel stack: the general registers pushed by interrupt_common, the vector
 * and error code pushed by the per-vector stub, and what the processor pushes
 * (always, in 64-bit mode).
 */
struct jet_interrupt_context
{
  /* Pushed by interrupt_common. */
  uint64_t r15; /**< r15, pushed by interrupt_common. */
  uint64_t r14; /**< r14, pushed by interrupt_common. */
  uint64_t r13; /**< r13, pushed by interrupt_common. */
  uint64_t r12; /**< r12, pushed by interrupt_common. */
  uint64_t r11; /**< r11, pushed by interrupt_common. */
  uint64_t r10; /**< r10, pushed by interrupt_common. */
  uint64_t r9; /**< r9, pushed by interrupt_common. */
  uint64_t r8; /**< r8, pushed by interrupt_common. */
  uint64_t rbp; /**< rbp, pushed by interrupt_common. */
  uint64_t rdi; /**< rdi, pushed by interrupt_common. */
  uint64_t rsi; /**< rsi, pushed by interrupt_common. */
  uint64_t rdx; /**< rdx, pushed by interrupt_common. */
  uint64_t rcx; /**< rcx, pushed by interrupt_common. */
  uint64_t rbx; /**< rbx, pushed by interrupt_common. */
  uint64_t rax; /**< rax, pushed by interrupt_common. */

  /* Pushed by the per-vector stub. */
  uint64_t vector; /**< The vector, pushed by the per-vector stub. */
  uint64_t error; /**< The error code or 0, pushed by the stub. */

  /* Pushed by the processor (always, in 64-bit mode). */
  uint64_t rip; /**< rip, pushed by the processor. */
  uint64_t cs; /**< cs, pushed by the processor. */
  uint64_t rflags; /**< rflags, pushed by the processor. */
  uint64_t rsp; /**< rsp, pushed by the processor. */
  uint64_t ss; /**< ss, pushed by the processor. */
};

#endif /* JA_X86_64_INTERRUPT_FRAME */
