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
 * hypervisor/arch/arm64/entry.S (the code of the processor architecture is in
 * hypervisor/csps).
 *
 * Modified by Kirill Brazhnikov, 2026-12-13: each routine has a header with
 * its requirements and design, followed by its prototype for Doxygen
 * (__DOXYGEN__) and its code; the constants are macros of
 * <arch/internal.h>, <arch/config.h> and <cpu/sysreg.h>.
 *
 * Modified by Kirill Brazhnikov, 2026-12-25: the routines and the message in
 * the code have a type and a size, and each routine has its constants behind
 * it.
 *
 * Modified by Kirill Brazhnikov, 2026-12-26: a comment names the new place of
 * the settings of Doxygen.
 */

/*
 * The entry points of the hypervisor on arm64, in assembly.
 *
 * Boot CPU: QEMU's ELF loader (-kernel) starts CPU 0 at hv_entry, at the
 * highest exception level (EL2 with -machine virt,virtualization=on), with
 * the MMU off; the other CPUs are off until PSCI CPU_ON. hv_entry masks
 * the exceptions, sets the stack of CPU 0, clears the BSS, sets the EL2
 * exception vectors, and calls hv_main(), which turns the MMU on first.
 *
 * Other CPUs: hv_smp_start() starts them with PSCI CPU_ON at
 * hv_secondary_entry, with the CPU index as the context ID (x0). They turn
 * the MMU on with the boot CPU's tables (hv_el2_mmu, written before the
 * boot CPU's caches were on), then take their stack and call
 * hv_ap_main(index).
 *
 * Doxygen reads this file as C (misc/configs/docs/Doxyfile.common), with
 * __DOXYGEN__ defined: it finds the header of each routine before its
 * prototype, which stands there for its code.
 */

/**
 * @file
 * Entry points of the hypervisor on arm64.
 */

#include <cpu/sysreg.h>
#include <arch/internal.h>

#ifndef __DOXYGEN__
    .section .text.boot, "ax"
#endif

/**
 * @funcname hv_entry
 *
 * @description
 * The entry of the hypervisor on the boot CPU: masks every exception and,
 * at EL2, sets the stack of CPU 0 (the first of hv_cpu_stacks), clears the
 * BSS (8-byte aligned, hv.lds), installs the EL2 exception vectors
 * (hv_el2_vectors), ends the frame chain and calls hv_main(), which
 * doesn't return; if it did, the CPU would be parked (@p hv_park()).
 * Entered at another level, it goes on at @p not_el2().
 *
 * @globals
 * @table
 * @row{hv_cpu_stacks, char[HV_CPU_STACK_SIZE * HV_MAX_CPUS], The stacks of
 *   the CPUs}
 * @endtable
 *
 * @locals
 * None.
 *
 * @hlr
 * - @hlrid{HLRQ_ENTRY_HV_ENTRY_01}: If it is entered at EL2,
 *   @p hv_entry() shall clear the BSS and call hv_main(), with every
 *   exception masked, the stack pointer at the top of the first stack of
 *   hv_cpu_stacks, the EL2 exception vectors installed, and x29 and x30 0.
 *   @traced_from{SRQ_HV_BOOT_001}
 *   @traces_to{LLRQ_ENTRY_HV_ENTRY_01, LLRQ_ENTRY_HV_ENTRY_02}
 * - @hlrid{HLRQ_ENTRY_HV_ENTRY_02}: If it is entered at another exception
 *   level, @p hv_entry() shall go on at @p not_el2() with every exception
 *   masked.
 *   @traced_from{SRQ_HV_BOOT_001}
 *   @traces_to{LLRQ_ENTRY_HV_ENTRY_01, LLRQ_ENTRY_HV_ENTRY_03}
 * - @hlrid{HLRQ_ENTRY_HV_ENTRY_03}: If hv_main() returns, @p hv_entry()
 *   shall park the CPU.
 *   @traced_from{SRQ_HV_CPU_007}
 *   @traces_to{LLRQ_ENTRY_HV_ENTRY_04}
 *
 * @llr
 * - @llrid{LLRQ_ENTRY_HV_ENTRY_01}: @p hv_entry() shall mask every
 *   exception with @p{msr daifset, #DAIFSET_ALL}.
 *   @traced_from{HLRQ_ENTRY_HV_ENTRY_01, HLRQ_ENTRY_HV_ENTRY_02}
 * - @llrid{LLRQ_ENTRY_HV_ENTRY_02}: If CurrentEL is @p{CURRENTEL_EL2},
 *   @p hv_entry() shall set sp to hv_cpu_stacks plus
 *   @p{HV_CPU_STACK_SIZE}, store 0 in each word of @p{HV_WORD_SIZE} bytes
 *   from __bss_start up to __bss_end, write the address of hv_el2_vectors
 *   to VBAR_EL2, execute isb, set x29 and x30 to 0 and call hv_main()
 *   once.
 *   @traced_from{HLRQ_ENTRY_HV_ENTRY_01}
 * - @llrid{LLRQ_ENTRY_HV_ENTRY_03}: If CurrentEL is not
 *   @p{CURRENTEL_EL2}, @p hv_entry() shall branch to @p not_el2().
 *   @traced_from{HLRQ_ENTRY_HV_ENTRY_02}
 * - @llrid{LLRQ_ENTRY_HV_ENTRY_04}: After hv_main() returns, @p hv_entry()
 *   shall branch to @p hv_park().
 *   @traced_from{HLRQ_ENTRY_HV_ENTRY_03}
 *
 * @design
 * 1. Mask every exception: @p{msr daifset, #DAIFSET_ALL}.
 *    @llrref{LLRQ_ENTRY_HV_ENTRY_01}
 * 2. Read @p CurrentEL into @p{x1}. @llrref{LLRQ_ENTRY_HV_ENTRY_02},
 *    @llrref{LLRQ_ENTRY_HV_ENTRY_03}
 * 3. If @p x1 is not equal to @p{CURRENTEL_EL2}:
 *    @llrref{LLRQ_ENTRY_HV_ENTRY_03}
 *    1. Branch to @p not_el2().
 * 4. Set @p sp to the address of hv_cpu_stacks plus
 *    @p{HV_CPU_STACK_SIZE}, the top of the stack of CPU 0.
 *    @llrref{LLRQ_ENTRY_HV_ENTRY_02}
 * 5. Clear the BSS: @llrref{LLRQ_ENTRY_HV_ENTRY_02}
 *    1. Set @p x1 to the address of @p{__bss_start}.
 *    2. Set @p x2 to the address of @p{__bss_end}.
 *    3. While @p x1 is less than @p{x2}:
 *       1. Store 0 at @p x1 and add @p{HV_WORD_SIZE} to @p{x1}.
 * 6. Write the address of hv_el2_vectors to @p{vbar_el2}.
 *    @llrref{LLRQ_ENTRY_HV_ENTRY_02}
 * 7. Execute @p{isb}. @llrref{LLRQ_ENTRY_HV_ENTRY_02}
 * 8. Set @p x29 and @p x30 to 0, which ends the frame chain.
 *    @llrref{LLRQ_ENTRY_HV_ENTRY_02}
 * 9. Call hv_main(). @llrref{LLRQ_ENTRY_HV_ENTRY_02}
 * 10. Branch to @p hv_park(). @llrref{LLRQ_ENTRY_HV_ENTRY_04}
 *
 * @calls
 * - not_el2()
 * - hv_main()
 * - hv_park()
 */
#ifdef __DOXYGEN__
void hv_entry(void);
#else
    .globl hv_entry
    .type hv_entry, %function
hv_entry:
    msr daifset, #DAIFSET_ALL
    mrs x1, CurrentEL
    cmp x1, #CURRENTEL_EL2
    b.ne not_el2

    ldr x1, =hv_cpu_stacks + HV_CPU_STACK_SIZE
    mov sp, x1

    ldr x1, =__bss_start
    ldr x2, =__bss_end
1:  cmp x1, x2
    b.hs 2f
    str xzr, [x1], #HV_WORD_SIZE
    b 1b

2:  ldr x1, =hv_el2_vectors
    msr vbar_el2, x1
    isb

    mov x29, #0
    mov x30, #0
    bl hv_main
    b hv_park
    .ltorg
    .size hv_entry, . - hv_entry
#endif

/**
 * @funcname not_el2
 *
 * @description
 * The end of the start of a hypervisor entered below EL2, without
 * virtualization: writes not_el2_message to the data register of the
 * first PL011 (@p{HV_HOST_UART0}), which QEMU needs no setup for, one
 * byte after the other up to its null byte, and parks the CPU
 * (@p hv_park()).
 *
 * @globals
 * @table
 * @row{not_el2_message, const char[], The message, which asks for EL2}
 * @endtable
 *
 * @locals
 * None.
 *
 * @hlr
 * - @hlrid{HLRQ_ENTRY_NOT_EL2_01}: When it is entered, @p not_el2() shall
 *   write the message @p{"JetOS hypervisor: EL2 is needed (QEMU: -machine
 *   virt,virtualization=on)\r\n"} on the first serial port of the host and
 *   park the CPU.
 *   @traced_from{SRQ_HV_BOOT_001, SRQ_HV_BOOT_008}
 *   @traces_to{LLRQ_ENTRY_NOT_EL2_01}
 *
 * @llr
 * - @llrid{LLRQ_ENTRY_NOT_EL2_01}: @p not_el2() shall store each byte of
 *   not_el2_message before its null byte, in order, at @p{HV_HOST_UART0},
 *   and then branch to @p hv_park().
 *   @traced_from{HLRQ_ENTRY_NOT_EL2_01}
 *
 * @design
 * 1. Set @p x1 to the address of not_el2_message.
 *    @llrref{LLRQ_ENTRY_NOT_EL2_01}
 * 2. Set @p x2 to @p{HV_HOST_UART0}. @llrref{LLRQ_ENTRY_NOT_EL2_01}
 * 3. Repeat forever: @llrref{LLRQ_ENTRY_NOT_EL2_01}
 *    1. Load the byte at @p x1 into @p w3 and increment @p{x1}.
 *    2. If @p w3 is 0:
 *       1. Branch to @p hv_park().
 *    3. Store @p w3 at @p{x2}.
 *
 * @calls
 * - hv_park()
 */
#ifdef __DOXYGEN__
static void not_el2(void);
#else
    .type not_el2, %function
not_el2:
    adr x1, not_el2_message
    ldr x2, =HV_HOST_UART0
3:  ldrb w3, [x1], #1
    cbz w3, hv_park
    str w3, [x2]
    b 3b
    .ltorg
    .size not_el2, . - not_el2
#endif

/**
 * @funcname hv_park
 *
 * @description
 * Parks the CPU for good: waits for interrupts, which are masked, forever.
 *
 * @globals
 * None.
 *
 * @locals
 * None.
 *
 * @hlr
 * - @hlrid{HLRQ_ENTRY_HV_PARK_01}: When it is entered, @p hv_park() shall
 *   halt the CPU and never return.
 *   @traced_from{SRQ_HV_CPU_007}
 *   @traces_to{LLRQ_ENTRY_HV_PARK_01}
 *
 * @llr
 * - @llrid{LLRQ_ENTRY_HV_PARK_01}: @p hv_park() shall execute wfi in an
 *   endless loop.
 *   @traced_from{HLRQ_ENTRY_HV_PARK_01}
 *
 * @design
 * 1. Repeat forever: @llrref{LLRQ_ENTRY_HV_PARK_01}
 *    1. Execute @p{wfi}.
 *
 * @calls
 * None.
 */
#ifdef __DOXYGEN__
static void hv_park(void);
#else
    .type hv_park, %function
hv_park:
    wfi
    b hv_park
    .size hv_park, . - hv_park

/* The message of not_el2. */
    .type not_el2_message, %object
not_el2_message:
    .ascii "JetOS hypervisor: EL2 is needed "
    .asciz "(QEMU: -machine virt,virtualization=on)\r\n"
    .balign HV_INSN_SIZE
    .size not_el2_message, . - not_el2_message

    .text
#endif

/**
 * @funcname hv_secondary_entry
 *
 * @description
 * The entry of another CPU, which PSCI CPU_ON starts with its index in the
 * CPU table in x0 (hv_smp_start()): masks every exception, turns the MMU
 * on with the tables of the boot CPU (hv_el2_mmu, @p hv_mmu_enable()),
 * sets its stack (the stack of its index in hv_cpu_stacks), installs the
 * EL2 exception vectors, ends the frame chain and calls hv_ap_main() with
 * its index. hv_ap_main() doesn't return; if it did, the CPU would be
 * parked (@p hv_park()).
 *
 * @params
 * @table
 * @row{index, uint64_t, [in] The index of the CPU in the CPU table (in x0,
 *   the context ID of CPU_ON)}
 * @endtable
 *
 * @globals
 * @table
 * @row{hv_el2_mmu, hv_mmu_regs_t, The translation registers of EL2}
 * @row{hv_cpu_stacks, char[HV_CPU_STACK_SIZE * HV_MAX_CPUS], The stacks of
 *   the CPUs}
 * @endtable
 *
 * @locals
 * None.
 *
 * @hlr
 * - @hlrid{HLRQ_ENTRY_HV_SECONDARY_ENTRY_01}: When PSCI CPU_ON starts a CPU
 *   at it, @p hv_secondary_entry() shall call hv_ap_main() with @p index,
 *   with every exception masked, the MMU on with the translation of the
 *   boot CPU, the stack pointer at the top of stack @p index of
 *   hv_cpu_stacks, the EL2 exception vectors installed, and x29 and x30 0.
 *   @traced_from{SRQ_HV_CPU_002, SRQ_HV_MEM_005}
 *   @traces_to{LLRQ_ENTRY_HV_SECONDARY_ENTRY_01}
 * - @hlrid{HLRQ_ENTRY_HV_SECONDARY_ENTRY_02}: If hv_ap_main() returns,
 *   @p hv_secondary_entry() shall park the CPU.
 *   @traced_from{SRQ_HV_CPU_007}
 *   @traces_to{LLRQ_ENTRY_HV_SECONDARY_ENTRY_02}
 *
 * @llr
 * - @llrid{LLRQ_ENTRY_HV_SECONDARY_ENTRY_01}: @p hv_secondary_entry()
 *   shall mask every exception with @p{msr daifset, #DAIFSET_ALL}, call
 *   @p hv_mmu_enable() once with the address of hv_el2_mmu, set sp to
 *   hv_cpu_stacks plus @p{HV_CPU_STACK_SIZE} plus @p index times
 *   @p{HV_CPU_STACK_SIZE}, write the address of hv_el2_vectors to VBAR_EL2,
 *   execute isb, set x29 and x30 to 0 and call hv_ap_main() once with
 *   @p index.
 *   @traced_from{HLRQ_ENTRY_HV_SECONDARY_ENTRY_01}
 * - @llrid{LLRQ_ENTRY_HV_SECONDARY_ENTRY_02}: After hv_ap_main() returns,
 *   @p hv_secondary_entry() shall branch to @p hv_park().
 *   @traced_from{HLRQ_ENTRY_HV_SECONDARY_ENTRY_02}
 *
 * @design
 * 1. Mask every exception: @p{msr daifset, #DAIFSET_ALL}.
 *    @llrref{LLRQ_ENTRY_HV_SECONDARY_ENTRY_01}
 * 2. Set @p x19 to @p index (@p{x0}), which the calls preserve.
 *    @llrref{LLRQ_ENTRY_HV_SECONDARY_ENTRY_01}
 * 3. Set @p x0 to the address of hv_el2_mmu.
 *    @llrref{LLRQ_ENTRY_HV_SECONDARY_ENTRY_01}
 * 4. Call @p hv_mmu_enable(). @llrref{LLRQ_ENTRY_HV_SECONDARY_ENTRY_01}
 * 5. Set the stack of the CPU: @llrref{LLRQ_ENTRY_HV_SECONDARY_ENTRY_01}
 *    1. Set @p x1 to the address of hv_cpu_stacks plus
 *       @p{HV_CPU_STACK_SIZE}.
 *    2. Set @p x2 to @p{HV_CPU_STACK_SIZE}.
 *    3. Set @p x1 to @p x19 times @p x2 plus @p x1 (@p{madd}).
 *    4. Set @p sp to @p{x1}.
 * 6. Write the address of hv_el2_vectors to @p{vbar_el2}.
 *    @llrref{LLRQ_ENTRY_HV_SECONDARY_ENTRY_01}
 * 7. Execute @p{isb}. @llrref{LLRQ_ENTRY_HV_SECONDARY_ENTRY_01}
 * 8. Set @p x29 and @p x30 to 0. @llrref{LLRQ_ENTRY_HV_SECONDARY_ENTRY_01}
 * 9. Set @p x0 to @p{x19}. @llrref{LLRQ_ENTRY_HV_SECONDARY_ENTRY_01}
 * 10. Call hv_ap_main(). @llrref{LLRQ_ENTRY_HV_SECONDARY_ENTRY_01}
 * 11. Branch to @p hv_park(). @llrref{LLRQ_ENTRY_HV_SECONDARY_ENTRY_02}
 *
 * @calls
 * - hv_mmu_enable()
 * - hv_ap_main()
 * - hv_park()
 */
#ifdef __DOXYGEN__
void hv_secondary_entry(uint64_t index);
#else
    .globl hv_secondary_entry
    .type hv_secondary_entry, %function
hv_secondary_entry:
    msr daifset, #DAIFSET_ALL
    mov x19, x0
    ldr x0, =hv_el2_mmu
    bl hv_mmu_enable

    ldr x1, =hv_cpu_stacks + HV_CPU_STACK_SIZE
    mov x2, #HV_CPU_STACK_SIZE
    madd x1, x19, x2, x1
    mov sp, x1

    ldr x1, =hv_el2_vectors
    msr vbar_el2, x1
    isb

    mov x29, #0
    mov x30, #0
    mov x0, x19
    bl hv_ap_main
    b hv_park
    .ltorg
    .size hv_secondary_entry, . - hv_secondary_entry
#endif

/**
 * @funcname hv_mmu_enable
 *
 * @description
 * Turns the MMU of EL2 on: loads MAIR_EL2, TCR_EL2 and TTBR0_EL2 from
 * @p regs (hv_mmu_regs_t), invalidates the TLB of EL2, then writes
 * SCTLR_EL2 (MMU and caches on). It uses no stack and no memory but
 * @p regs.
 *
 * @params
 * @table
 * @row{regs, const hv_mmu_regs_t *, [in] The values of the translation
 *   registers (in x0)}
 * @endtable
 *
 * @globals
 * None.
 *
 * @locals
 * None.
 *
 * @hlr
 * - @hlrid{HLRQ_ENTRY_HV_MMU_ENABLE_01}: @p hv_mmu_enable() shall give
 *   MAIR_EL2, TCR_EL2, TTBR0_EL2 and SCTLR_EL2 the values in @p regs, with
 *   no stale entry of the TLB of EL2 left.
 *   @traced_from{SRQ_HV_MEM_005}
 *   @traces_to{LLRQ_ENTRY_HV_MMU_ENABLE_01}
 *
 * @llr
 * - @llrid{LLRQ_ENTRY_HV_MMU_ENABLE_01}: @p hv_mmu_enable() shall load mair
 *   and tcr from @p{HV_MMU_MAIR} of @p regs into MAIR_EL2 and TCR_EL2, and
 *   ttbr0 and sctlr from @p{HV_MMU_TTBR0}, write ttbr0 to TTBR0_EL2,
 *   execute isb, tlbi alle2, dsb nsh and isb, write sctlr to SCTLR_EL2,
 *   execute isb and return.
 *   @traced_from{HLRQ_ENTRY_HV_MMU_ENABLE_01}
 *
 * @design
 * 1. Load @p x1 and @p x2 from @p{HV_MMU_MAIR} of @p regs (@p{x0}).
 *    @llrref{LLRQ_ENTRY_HV_MMU_ENABLE_01}
 * 2. Write @p x1 to @p{mair_el2}. @llrref{LLRQ_ENTRY_HV_MMU_ENABLE_01}
 * 3. Write @p x2 to @p{tcr_el2}. @llrref{LLRQ_ENTRY_HV_MMU_ENABLE_01}
 * 4. Load @p x1 and @p x2 from @p{HV_MMU_TTBR0} of @p{regs}.
 *    @llrref{LLRQ_ENTRY_HV_MMU_ENABLE_01}
 * 5. Write @p x1 to @p{ttbr0_el2}. @llrref{LLRQ_ENTRY_HV_MMU_ENABLE_01}
 * 6. Execute @p{isb}. @llrref{LLRQ_ENTRY_HV_MMU_ENABLE_01}
 * 7. Invalidate the TLB of EL2 (@p{tlbi alle2}).
 *    @llrref{LLRQ_ENTRY_HV_MMU_ENABLE_01}
 * 8. Execute @p{dsb nsh}. @llrref{LLRQ_ENTRY_HV_MMU_ENABLE_01}
 * 9. Execute @p{isb}. @llrref{LLRQ_ENTRY_HV_MMU_ENABLE_01}
 * 10. Write @p x2 to @p{sctlr_el2}. @llrref{LLRQ_ENTRY_HV_MMU_ENABLE_01}
 * 11. Execute @p{isb}. @llrref{LLRQ_ENTRY_HV_MMU_ENABLE_01}
 * 12. Return. @llrref{LLRQ_ENTRY_HV_MMU_ENABLE_01}
 *
 * @calls
 * None.
 */
#ifdef __DOXYGEN__
void hv_mmu_enable(const hv_mmu_regs_t *regs);
#else
    .globl hv_mmu_enable
    .type hv_mmu_enable, %function
hv_mmu_enable:
    ldp x1, x2, [x0, #HV_MMU_MAIR]
    msr mair_el2, x1
    msr tcr_el2, x2
    ldp x1, x2, [x0, #HV_MMU_TTBR0]
    msr ttbr0_el2, x1
    isb
    tlbi alle2
    dsb nsh
    isb
    msr sctlr_el2, x2
    isb
    ret
    .size hv_mmu_enable, . - hv_mmu_enable

/* The stacks of the CPUs, one of HV_CPU_STACK_SIZE bytes for each. */
    .section .bss
    .balign HV_STACK_ALIGN
    .globl hv_cpu_stacks
hv_cpu_stacks:
    .space HV_CPU_STACK_SIZE * HV_MAX_CPUS
#endif
