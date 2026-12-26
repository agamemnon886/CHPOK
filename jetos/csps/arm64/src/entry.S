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
 * Modified by Kirill Brazhnikov, 2026-11-15: moved from
 * kernel/arch/arm64/entry.S (the CPU support packages are in kernel/csps).
 *
 * Modified by Kirill Brazhnikov, 2026-12-13: each routine has a header with
 * its requirements and design, followed by its prototype for Doxygen
 * (__DOXYGEN__) and its code; the constants are macros of arch/stack.h and
 * <cpu/sysreg.h>; CurrentEL is compared with CURRENTEL_EL2 as it is.
 *
 * Modified by Kirill Brazhnikov, 2026-12-25: the routines have a type and a
 * size, and each one has its constants behind it. The macros of the stack are
 * in <asp/stack.h>, the same for x86_64.
 *
 * Modified by Kirill Brazhnikov, 2026-12-26: a comment names the new place of
 * the settings of Doxygen.
 */

/*
 * The entry of the kernel on arm64, in assembly. QEMU loads the ELF image
 * and jumps to _core_entry at EL1 (or at EL2 when virtualization is
 * enabled) with the MMU off.
 *
 * Doxygen reads this file as C (misc/configs/docs/Doxyfile.common), with
 * __DOXYGEN__ defined: it finds the header of each routine before its
 * prototype, which stands there for its code.
 */

/**
 * @file
 * Entry of the kernel on arm64.
 */

#include <asp/stack.h>
#include <cpu/sysreg.h>

#ifndef __DOXYGEN__
    .section .text.boot, "ax"
#endif

/**
 * @funcname _core_entry
 *
 * @description
 * The entry of the kernel. Only the boot core runs the kernel: another
 * core waits for events forever. Entered at EL2, the boot core drops to
 * EL1: EL1 runs in AArch64 and may use the physical counter and timer,
 * the virtual counter has no offset, ja_boot_from_el2 records the drop,
 * and eret goes on at @p el1_entry() at EL1 with every exception masked.
 * Entered at EL1, it goes on at @p el1_entry() at once.
 *
 * @globals
 * @table
 * @row{ja_boot_from_el2, char, Set to 1 if the kernel was entered at EL2}
 * @endtable
 *
 * @locals
 * None.
 *
 * @hlr
 * - @hlrid{HLRQ_ENTRY_ARM64__CORE_ENTRY_01}: If the core that enters it is
 *   not the boot core (affinity level 0 of MPIDR_EL1 not 0),
 *   @p{_core_entry()} shall wait for events forever and never run the
 *   kernel.
 *   @traced_from{SRQ_JET_BOOT_001}
 *   @traces_to{LLRQ_ENTRY_ARM64__CORE_ENTRY_01}
 * - @hlrid{HLRQ_ENTRY_ARM64__CORE_ENTRY_02}: If the boot core enters it at
 *   EL1, @p{_core_entry()} shall go on at @p el1_entry().
 *   @traced_from{SRQ_JET_BOOT_001}
 *   @traces_to{LLRQ_ENTRY_ARM64__CORE_ENTRY_02}
 * - @hlrid{HLRQ_ENTRY_ARM64__CORE_ENTRY_03}: If the boot core enters it at
 *   EL2, @p{_core_entry()} shall set ja_boot_from_el2 to 1 and go on at
 *   @p el1_entry() at EL1, with every exception masked, EL1 in AArch64,
 *   the physical counter and timer available to EL1 and the virtual
 *   counter offset 0.
 *   @traced_from{SRQ_JET_BOOT_001}
 *   @traces_to{LLRQ_ENTRY_ARM64__CORE_ENTRY_03}
 *
 * @llr
 * - @llrid{LLRQ_ENTRY_ARM64__CORE_ENTRY_01}: If MPIDR_EL1 and
 *   @p{MPIDR_AFF0_MASK} is not 0, @p{_core_entry()} shall execute wfe in an
 *   endless loop.
 *   @traced_from{HLRQ_ENTRY_ARM64__CORE_ENTRY_01}
 * - @llrid{LLRQ_ENTRY_ARM64__CORE_ENTRY_02}: If MPIDR_EL1 and
 *   @p{MPIDR_AFF0_MASK} is 0 and CurrentEL is not @p{CURRENTEL_EL2},
 *   @p{_core_entry()} shall branch to @p el1_entry().
 *   @traced_from{HLRQ_ENTRY_ARM64__CORE_ENTRY_02}
 * - @llrid{LLRQ_ENTRY_ARM64__CORE_ENTRY_03}: If MPIDR_EL1 and
 *   @p{MPIDR_AFF0_MASK} is 0 and CurrentEL is @p{CURRENTEL_EL2},
 *   @p{_core_entry()} shall write @p{HCR_EL2_RW} to HCR_EL2,
 *   @p{CNTHCTL_EL2_EL1_TIMER} to CNTHCTL_EL2, 0 to CNTVOFF_EL2,
 *   @p{SPSR_EL1H_ALL_MASKED} to SPSR_EL2 and the address of
 *   @p el1_entry() to ELR_EL2, store the byte 1 at ja_boot_from_el2, and
 *   execute eret.
 *   @traced_from{HLRQ_ENTRY_ARM64__CORE_ENTRY_03}
 *
 * @design
 * 1. Read @p mpidr_el1 into @p{x0}.
 *    @llrref{LLRQ_ENTRY_ARM64__CORE_ENTRY_01},
 *    @llrref{LLRQ_ENTRY_ARM64__CORE_ENTRY_02},
 *    @llrref{LLRQ_ENTRY_ARM64__CORE_ENTRY_03}
 * 2. Set @p x0 to @p x0 and @p{MPIDR_AFF0_MASK}.
 *    @llrref{LLRQ_ENTRY_ARM64__CORE_ENTRY_01},
 *    @llrref{LLRQ_ENTRY_ARM64__CORE_ENTRY_02},
 *    @llrref{LLRQ_ENTRY_ARM64__CORE_ENTRY_03}
 * 3. If @p x0 is not 0: @llrref{LLRQ_ENTRY_ARM64__CORE_ENTRY_01}
 *    1. Repeat forever:
 *       1. Execute @p{wfe}.
 * 4. Read @p CurrentEL into @p{x0}.
 *    @llrref{LLRQ_ENTRY_ARM64__CORE_ENTRY_02},
 *    @llrref{LLRQ_ENTRY_ARM64__CORE_ENTRY_03}
 * 5. If @p x0 is not equal to @p{CURRENTEL_EL2}:
 *    @llrref{LLRQ_ENTRY_ARM64__CORE_ENTRY_02}
 *    1. Branch to @p el1_entry().
 * 6. Drop from EL2 to EL1: @llrref{LLRQ_ENTRY_ARM64__CORE_ENTRY_03}
 *    1. Set @p x0 to @p{HCR_EL2_RW}.
 *    2. Write @p x0 to @p{hcr_el2}.
 *    3. Set @p x0 to @p{CNTHCTL_EL2_EL1_TIMER}.
 *    4. Write @p x0 to @p{cnthctl_el2}.
 *    5. Write @p xzr to @p{cntvoff_el2}.
 *    6. Set @p x0 to @p{SPSR_EL1H_ALL_MASKED}.
 *    7. Write @p x0 to @p{spsr_el2}.
 *    8. Set @p x0 to the address of @p el1_entry().
 *    9. Write @p x0 to @p{elr_el2}.
 *    10. Set @p x0 to 1.
 *    11. Set @p x1 to the address of ja_boot_from_el2.
 *    12. Store the low byte of @p x0 at @p{x1}.
 *    13. Execute @p{eret}.
 *
 * @calls
 * - el1_entry()
 */
#ifdef __DOXYGEN__
void _core_entry(void);
#else
    .globl _core_entry
    .type _core_entry, %function
_core_entry:
    mrs x0, mpidr_el1
    and x0, x0, #MPIDR_AFF0_MASK
    cbz x0, 1f
0:  wfe
    b 0b

1:  mrs x0, CurrentEL
    cmp x0, #CURRENTEL_EL2
    b.ne el1_entry

    mov x0, #HCR_EL2_RW
    msr hcr_el2, x0
    mov x0, #CNTHCTL_EL2_EL1_TIMER
    msr cnthctl_el2, x0
    msr cntvoff_el2, xzr
    mov x0, #SPSR_EL1H_ALL_MASKED
    msr spsr_el2, x0
    adr x0, el1_entry
    msr elr_el2, x0
    mov x0, #1
    ldr x1, =ja_boot_from_el2
    strb w0, [x1]
    eret
    .ltorg
    .size _core_entry, . - _core_entry
#endif

/**
 * @funcname el1_entry
 *
 * @description
 * The start of the kernel at EL1: sets the boot stack, lets EL0 and EL1
 * use floating point and SIMD without a trap (the kernel itself never uses
 * them, -mgeneral-regs-only), installs the exception vectors
 * (ja_exception_vectors, vectors.S), ends the frame chain, and calls
 * pok_arch_init() and jet_boot(). jet_boot() doesn't return; if it did,
 * the core would wait for interrupts forever.
 *
 * @globals
 * @table
 * @row{boot_stack, char[JA_BOOT_STACK_SIZE], The boot stack, which ends at
 *   boot_stack_top}
 * @endtable
 *
 * @locals
 * None.
 *
 * @hlr
 * - @hlrid{HLRQ_ENTRY_EL1_ENTRY_01}: When it is entered at EL1,
 *   @p el1_entry() shall call pok_arch_init() and then jet_boot(), with
 *   the stack pointer at the top of the boot stack, floating point and
 *   SIMD not trapped at EL0 and EL1, the exception vectors of the kernel
 *   installed, and x29 and x30 0.
 *   @traced_from{SRQ_JET_BOOT_002, SRQ_JET_THR_013}
 *   @traces_to{LLRQ_ENTRY_EL1_ENTRY_01}
 * - @hlrid{HLRQ_ENTRY_EL1_ENTRY_02}: If jet_boot() returns,
 *   @p el1_entry() shall wait for interrupts forever and never return.
 *   @traced_from{SRQ_JET_BOOT_007}
 *   @traces_to{LLRQ_ENTRY_EL1_ENTRY_02}
 *
 * @llr
 * - @llrid{LLRQ_ENTRY_EL1_ENTRY_01}: @p el1_entry() shall set sp to
 *   the address of boot_stack_top, write @p{CPACR_EL1_FPEN_ALL} to
 *   CPACR_EL1 and the address of ja_exception_vectors to VBAR_EL1, execute
 *   isb, set x29 and x30 to 0, and call pok_arch_init() and then
 *   jet_boot(), once each.
 *   @traced_from{HLRQ_ENTRY_EL1_ENTRY_01}
 * - @llrid{LLRQ_ENTRY_EL1_ENTRY_02}: After jet_boot() returns,
 *   @p el1_entry() shall execute wfi in an endless loop.
 *   @traced_from{HLRQ_ENTRY_EL1_ENTRY_02}
 *
 * @design
 * 1. Set @p x0 to the address of boot_stack_top.
 *    @llrref{LLRQ_ENTRY_EL1_ENTRY_01}
 * 2. Set @p sp to @p{x0}. @llrref{LLRQ_ENTRY_EL1_ENTRY_01}
 * 3. Set @p x0 to @p{CPACR_EL1_FPEN_ALL}.
 *    @llrref{LLRQ_ENTRY_EL1_ENTRY_01}
 * 4. Write @p x0 to @p{cpacr_el1}. @llrref{LLRQ_ENTRY_EL1_ENTRY_01}
 * 5. Set @p x0 to the address of ja_exception_vectors.
 *    @llrref{LLRQ_ENTRY_EL1_ENTRY_01}
 * 6. Write @p x0 to @p{vbar_el1}. @llrref{LLRQ_ENTRY_EL1_ENTRY_01}
 * 7. Execute @p{isb}. @llrref{LLRQ_ENTRY_EL1_ENTRY_01}
 * 8. Set @p x29 and @p x30 to 0, which ends the frame chain.
 *    @llrref{LLRQ_ENTRY_EL1_ENTRY_01}
 * 9. Call pok_arch_init(). @llrref{LLRQ_ENTRY_EL1_ENTRY_01}
 * 10. Call jet_boot(). @llrref{LLRQ_ENTRY_EL1_ENTRY_01}
 * 11. Repeat forever: @llrref{LLRQ_ENTRY_EL1_ENTRY_02}
 *     1. Execute @p{wfi}.
 *
 * @calls
 * - pok_arch_init()
 * - jet_boot()
 */
#ifdef __DOXYGEN__
static void el1_entry(void);
#else
    .type el1_entry, %function
el1_entry:
    ldr x0, =boot_stack_top
    mov sp, x0

    mov x0, #CPACR_EL1_FPEN_ALL
    msr cpacr_el1, x0

    ldr x0, =ja_exception_vectors
    msr vbar_el1, x0
    isb

    mov x29, #0
    mov x30, #0

    bl pok_arch_init
    bl jet_boot
2:  wfi
    b 2b
    .ltorg
    .size el1_entry, . - el1_entry

/* Whether the kernel was entered at EL2 (bsp.c reads it), 0 or 1. */
    .section .data
    .globl ja_boot_from_el2
ja_boot_from_el2:
    .byte 0

/* The boot stack. */
    .section .bss
    .balign JA_STACK_ALIGN
boot_stack:
    .space JA_BOOT_STACK_SIZE
boot_stack_top:

    .text
#endif

/**
 * @funcname pok_trap
 *
 * @description
 * Stops the kernel at a breakpoint, for the GDB server: executes brk,
 * whose exception the GDB server takes as a stop at the address of this
 * routine (pok_trap_addr()), and returns when the debugger resumes.
 *
 * @globals
 * None.
 *
 * @locals
 * None.
 *
 * @hlr
 * - @hlrid{HLRQ_ENTRY_ARM64_POK_TRAP_01}: @p pok_trap() shall raise a
 *   breakpoint exception at its own address and return when the exception
 *   handler returns past it.
 *   @traced_from{SRQ_JET_DBG_006}
 *   @traces_to{LLRQ_ENTRY_ARM64_POK_TRAP_01}
 *
 * @llr
 * - @llrid{LLRQ_ENTRY_ARM64_POK_TRAP_01}: @p pok_trap() shall execute
 *   @p{brk #0} once and return.
 *   @traced_from{HLRQ_ENTRY_ARM64_POK_TRAP_01}
 *
 * @design
 * 1. Execute @p{brk #0}. @llrref{LLRQ_ENTRY_ARM64_POK_TRAP_01}
 * 2. Return. @llrref{LLRQ_ENTRY_ARM64_POK_TRAP_01}
 *
 * @calls
 * None.
 */
#ifdef __DOXYGEN__
void pok_trap(void);
#else
    .globl pok_trap
    .type pok_trap, %function
pok_trap:
    brk #0
    ret
    .size pok_trap, . - pok_trap
#endif
