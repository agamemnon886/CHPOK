/*
 *                               POK header
 * 
 * The following file is a part of the POK project. Any modification should
 * made according to the POK licence. You CANNOT use this file or a part of
 * this file is this part of a file for your own project
 *
 * For more information on the POK licence, please see our LICENCE FILE
 *
 * Please follow the coding guidelines described in doc/CODING_GUIDELINES
 *
 *                                      Copyright (c) 2007-2009 POK team 
 *
 * Created by julien on Thu Jan 15 23:34:13 2009 
 *
 * Copyright (C) 2026 Kirill Brazhnikov <agamemnon886@gmail.com>
 * Modified by Kirill Brazhnikov, 2026-10-31: ported from
 * kernel/arch/x86/thread.h to x86_64 (64-bit).
 * Modified by Kirill Brazhnikov, 2026-11-02: MISRA C:2025: the header
 * guard isn't a reserved identifier.
 * Modified by Kirill Brazhnikov, 2026-11-12: Doxygen headers for the file
 * and its types.
 * Modified by Kirill Brazhnikov, 2026-11-13: struct jet_context is used as the
 * typedef jet_context_t (declared in asp/cswitch.h); ja_kernel_thread() is
 * declared here; the header of struct jet_context names no group.
 * Modified by Kirill Brazhnikov, 2026-11-14: the Doxygen comment of the file is
 * removed (header files are not documented).
 * Modified by Kirill Brazhnikov, 2026-11-15: moved from
 * kernel/arch/x86_64/thread.h (the CPU support packages are in kernel/csps);
 * the comments name the new paths.
 * Modified by Kirill Brazhnikov, 2026-12-05: the Doxygen comments are written
 * with the commands of misc/docs/Doxyfile.common (README.md, "Commands"):
 * code as @p, the tables as @table and @row (@params_macro and @d for
 * macros), the trace lists as @traced_from and @traces_to, the names in
 * @funcname, @typename, @macroname and @calls without backticks; the
 * function declarations of a header are hidden by the prototypes commands.
 * Modified by Kirill Brazhnikov, 2026-12-13: the constants of cswitch.S are
 * macros here (JA_CONTEXT_SIZE, the flags register of a process, the size of
 * a return address), which cswitch.S includes; the C declarations are left
 * out for assembly (__ASSEMBLER__).
 * Modified by Kirill Brazhnikov, 2026-12-25: ja_kernel_thread() is declared
 * in <asp/cswitch.h>.
 * Modified by Kirill Brazhnikov, 2026-12-26: moved from
 * kernel/csps/x86_64/thread.h; the comments name the files by their new places.
 * The modifications are distributed under the POK licence
 * (BSD-2-Clause, see POK-LICENSE).
 */

#ifndef POK_X86_64_THREAD_H
#define POK_X86_64_THREAD_H

#include <cpu/regs.h>

/**
 * @macroname JA_CONTEXT_SIZE
 *
 * @description
 * The size of the context of a kernel thread (jet_context_t) in bytes: 64
 * on x86_64, its 8 registers of 8 bytes, and 112 on arm64
 * (jetos/csps/arm64/include/private/thread.h). ja_context_restart_and_save()
 * (cswitch.S) stores the address of a context of this size below a new stack.
 */
#define JA_CONTEXT_SIZE 64

/**
 * @macroname JA_RETURN_ADDRESS_SIZE
 *
 * @description
 * The size of a return address on the stack in bytes, 8: a function is
 * entered with the stack pointer 8 bytes below a multiple of 16, as if
 * called (System V ABI), which ja_x86_64_user_jump() (cswitch.S) gives to
 * the entry of a process.
 */
#define JA_RETURN_ADDRESS_SIZE 8

/**
 * @name The flags register of a process
 * The bits of RFLAGS that a process has when it enters user space
 * (ja_x86_64_user_jump(), cswitch.S).
 * @{
 */

/**
 * @macroname JA_RFLAGS_FIXED
 *
 * @description
 * Bit 1 of RFLAGS, which is always set.
 */
#define JA_RFLAGS_FIXED X86_U(0x00000002)

/**
 * @macroname JA_RFLAGS_IF
 *
 * @description
 * The interrupt flag of RFLAGS: interrupts are enabled.
 */
#define JA_RFLAGS_IF X86_U(0x00000200)

/**
 * @macroname JA_RFLAGS_IOPL3
 *
 * @description
 * The I/O privilege level 3 in RFLAGS: as on 32-bit x86, partitions may
 * use I/O ports.
 */
#define JA_RFLAGS_IOPL3 X86_U(0x00003000)

/**
 * @macroname JA_USER_RFLAGS
 *
 * @description
 * The flags register of a process when it enters user space: bit 1,
 * interrupts enabled and I/O privilege level 3.
 */
#define JA_USER_RFLAGS (JA_RFLAGS_FIXED | JA_RFLAGS_IF | JA_RFLAGS_IOPL3)

/** @} */

#ifndef __ASSEMBLER__

#include <types.h>
#include <asp/cswitch.h>

/**
 * @typename jet_context_t
 *
 * @description
 * The context of a kernel thread that isn't running, stored on its kernel
 * stack by ja_context_switch() (cswitch.S) and restored when the thread
 * runs again; pok_thread_t points to it (sp). Only the callee-saved
 * registers are stored, with the flags register (whose interrupt flag is
 * part of the context) and the address the thread returns to. The layout
 * corresponds to the order in which cswitch.S stores the registers:
 * jetos/csps/x86_64/include/private/thread.h defines it for x86_64 (64 bytes)
 * and jetos/csps/arm64/include/private/thread.h for arm64 (112 bytes, a
 * multiple of 16).
 */
struct jet_context
{
  uint64_t r15;    /**< x86_64: r15 (callee-saved). */
  uint64_t r14;    /**< x86_64: r14 (callee-saved). */
  uint64_t r13;    /**< x86_64: r13 (callee-saved). */
  uint64_t r12;    /**< x86_64: r12 (callee-saved). */
  uint64_t rbx;    /**< x86_64: rbx (callee-saved; the function that a new
                        thread runs, for ja_kernel_thread). */

  uint64_t rflags; /**< x86_64: the flags register (interrupt flag). */

  uint64_t rbp;    /**< x86_64: rbp, the frame pointer (callee-saved). */
  uint64_t ret;    /**< x86_64: the return address, where the thread
                        continues. */
};

#endif /* !__ASSEMBLER__ */

#endif /* !POK_X86_64_THREAD_H */
