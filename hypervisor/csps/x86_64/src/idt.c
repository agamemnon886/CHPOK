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
 * Modified by Kirill Brazhnikov, 2026-11-08: moved from hypervisor/src/ to
 * arch/x86_64/; the timer tick count is in the arch part of the CPU
 * structure. Doxygen headers for the file and its functions.
 *
 * Modified by Kirill Brazhnikov, 2026-11-14: the macros, types and external
 * declarations are in arch/internal.h, documented there.
 *
 * Modified by Kirill Brazhnikov, 2026-11-15: moved from
 * hypervisor/arch/x86_64/idt.c (the code of the processor architecture is in
 * hypervisor/csps).
 *
 * Modified by Kirill Brazhnikov, 2026-11-16: high and low level requirements of
 * the functions, traced to the system requirements (docs/SRQs), and the steps
 * of their design linked to the LLRs.
 *
 * Modified by Kirill Brazhnikov, 2026-11-17: the high level requirements
 * trace to the system requirements split into requirements of one "shall"
 * each.
 *
 * Modified by Kirill Brazhnikov, 2026-11-19: the requirements name their
 * parents after Traced From: (it was Traces to:), and each HLR lists its LLRs
 * after Traces To:; the identifiers of the HLRs and LLRs start with HLRQ_ and
 * LLRQ_.
 *
 * Modified by Kirill Brazhnikov, 2026-12-05: the Doxygen comments are written
 * with the commands of misc/docs/Doxyfile.common (README.md, "Commands"):
 * code as @p, the tables as @table and @row (@params_macro and @d for
 * macros), the trace lists as @traced_from and @traces_to, the names in
 * @funcname, @typename, @macroname and @calls without backticks.
 *
 * Modified by Kirill Brazhnikov, 2026-12-24: the C17 spelling __asm__ of the
 * keyword asm.
 */

/**
 * @file
 * Interrupt descriptor table of the hypervisor, shared by all physical CPUs,
 * and the C part of the interrupt handling (stubs in isr.S). The local APIC
 * timer counts ticks for the virtual PIT of the VM which runs on the CPU.
 * Exceptions in the hypervisor are fatal.
 */

#include <arch/internal.h>

static idt_gate_t idt[IDT_ENTRIES] HV_ALIGNED(16);

/**
 * @funcname hv_idt_init
 *
 * @description
 * Fills the IDT: every vector goes to its stub in isr.S, through a 64-bit
 * interrupt gate of ring 0. Called once by the boot CPU.
 *
 * @globals
 * @table
 * @row{hv_isr_stubs, const uint8_t[], The interrupt stubs (isr.S), 16 bytes
 *   each}
 * @row{idt, idt_gate_t[256], The interrupt descriptor table}
 * @endtable
 *
 * @locals
 * @table
 * @row{stubs, uintptr_t, The address of the first stub}
 * @row{vector, uint32_t, The vector}
 * @row{handler, uint64_t, The address of the vector's stub}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_IDT_HV_IDT_INIT_01}: @p hv_idt_init() shall make every
 *   interrupt and exception vector of the hypervisor enter its handler, with
 *   interrupts disabled, at privilege level 0.
 *   @traced_from{SRQ_HV_INT_011, SRQ_HV_INT_012}
 *   @traces_to{LLRQ_IDT_HV_IDT_INIT_01}
 *
 * @llr
 * - @llrid{LLRQ_IDT_HV_IDT_INIT_01}: For each vector below @p{IDT_ENTRIES},
 *   @p hv_idt_init() shall set, in the entry of @p idt for it, @p offset_low,
 *   @p offset_mid and @p offset_high to the bits 15 to 0, 31 to 16 and 63 to 32
 *   of the address of @p hv_isr_stubs plus the vector times @p{ISR_STUB_SIZE},
 *   @p selector to @p{GDT_CODE64}, @p type to @p{IDT_INTERRUPT_GATE}, and
 *   @p ist and @p reserved to 0.
 *   @traced_from{HLRQ_IDT_HV_IDT_INIT_01}
 *
 * @design
 * 1. Set @p stubs to @p{(uintptr_t) hv_isr_stubs}.
 *    @llrref{LLRQ_IDT_HV_IDT_INIT_01}
 * 2. Set @p vector to @p{0U}; then while @p vector is less than
 *    @p{IDT_ENTRIES}, repeat (after each pass: increment @p vector):
 *    @llrref{LLRQ_IDT_HV_IDT_INIT_01}
 *    1. Set @p handler to @p{stubs + ((uintptr_t) vector * ISR_STUB_SIZE)}.
 *    2. Set @p{idt[vector].offset_low} to @p{(uint16_t) handler}.
 *    3. Set @p{idt[vector].selector} to @p{(uint16_t) GDT_CODE64}.
 *    4. Set @p{idt[vector].ist} to @p{0U}.
 *    5. Set @p{idt[vector].type} to @p{(uint8_t) IDT_INTERRUPT_GATE}.
 *    6. Set @p{idt[vector].offset_mid} to @p{(uint16_t) (handler >> 16)}.
 *    7. Set @p{idt[vector].offset_high} to @p{(uint32_t) (handler >> 32)}.
 *    8. Set @p{idt[vector].reserved} to @p{0U}.
 *
 * @calls
 * None.
 */
void hv_idt_init(void)
{
    /*
     * MISRA C:2025 Rule 11.4 deviation: the gates hold the addresses of
     * the stubs as integers.
     */
    uintptr_t stubs = (uintptr_t) hv_isr_stubs;

    for (uint32_t vector = 0U; vector < IDT_ENTRIES; vector++) {
        uint64_t handler = stubs + ((uintptr_t) vector * ISR_STUB_SIZE);

        // The handler address is split into three parts of the gate.
        idt[vector].offset_low = (uint16_t) handler;
        idt[vector].selector = (uint16_t) GDT_CODE64;
        idt[vector].ist = 0U;
        idt[vector].type = (uint8_t) IDT_INTERRUPT_GATE;
        idt[vector].offset_mid = (uint16_t) (handler >> 16);
        idt[vector].offset_high = (uint32_t) (handler >> 32);
        idt[vector].reserved = 0U;
    }
}

/**
 * @funcname hv_idt_load
 *
 * @description
 * Loads the IDT on this CPU.
 *
 * @globals
 * @table
 * @row{idt, idt_gate_t[256], The interrupt descriptor table}
 * @endtable
 *
 * @locals
 * @table
 * @row{desc, idt_descriptor_t, The operand of lidt: limit and base}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_IDT_HV_IDT_LOAD_01}: @p hv_idt_load() shall load the interrupt
 *   table on the calling CPU.
 *   @traced_from{SRQ_HV_INT_011, SRQ_HV_INT_012}
 *   @traces_to{LLRQ_IDT_HV_IDT_LOAD_01}
 *
 * @llr
 * - @llrid{LLRQ_IDT_HV_IDT_LOAD_01}: @p hv_idt_load() shall execute @p lidt
 *   once with a descriptor whose @p limit is the size of @p idt minus 1 and
 *   whose @p base is the address of @p idt.
 *   @traced_from{HLRQ_IDT_HV_IDT_LOAD_01}
 *
 * @design
 * 1. Set @p desc.limit to @p{(uint16_t) (sizeof(idt) - 1U)}.
 *    @llrref{LLRQ_IDT_HV_IDT_LOAD_01}
 * 2. Set @p desc.base to @p{(uint64_t) (uintptr_t) idt}.
 *    @llrref{LLRQ_IDT_HV_IDT_LOAD_01}
 * 3. Execute the assembly code @p{lidt %0}. @llrref{LLRQ_IDT_HV_IDT_LOAD_01}
 *
 * @calls
 * None.
 */
/*
 * MISRA C:2025 Dir 1.2 and Dir 4.3 deviation (hv_idt_load()): lidt is
 * GNU inline assembly; the packed descriptor is a GNU attribute (above).
 * MISRA C:2025 Rule 11.4 deviation: the descriptor holds the address of
 * the table.
 */
void hv_idt_load(void)
{
    idt_descriptor_t desc;

    desc.limit = (uint16_t) (sizeof(idt) - 1U);
    desc.base = (uint64_t) (uintptr_t) idt;
    __asm__ volatile ("lidt %0" : : "m" (desc));
}

/**
 * @funcname read_cr2
 *
 * @description
 * Reads CR2, the address of the last page fault.
 *
 * @return The value of CR2.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{value, uint64_t, The value read}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_IDT_READ_CR2_01}: @p read_cr2() shall give the address of the
 *   last page fault.
 *   @traced_from{SRQ_HV_ERR_003}
 *   @traces_to{LLRQ_IDT_READ_CR2_01}
 *
 * @llr
 * - @llrid{LLRQ_IDT_READ_CR2_01}: @p read_cr2() shall return the value of CR2.
 *   @traced_from{HLRQ_IDT_READ_CR2_01}
 *
 * @design
 * 1. Execute the assembly code @p{mov %%%cr2, %0}.
 *    @llrref{LLRQ_IDT_READ_CR2_01}
 * 2. Return @p value. @llrref{LLRQ_IDT_READ_CR2_01}
 *
 * @calls
 * None.
 */
static uint64_t read_cr2(void)
{
    uint64_t value;

    __asm__ volatile ("mov %%cr2, %0" : "=r" (value));
    return value;
}

/**
 * @funcname hv_interrupt
 *
 * @description
 * Handles an interrupt or exception of the hypervisor, called by isr.S with
 * the saved registers: counts timer ticks, ignores spurious interrupts, and
 * stops on exceptions.
 *
 * @params
 * @table
 * @row{frame, hv_int_frame_t *, [in] The saved registers, the vector and the
 *   CPU's interrupt frame.}
 * @endtable
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{vector, uint64_t, The vector}
 * @row{cpu, hv_cpu_t *, This CPU}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_IDT_HV_INTERRUPT_01}: @p hv_interrupt() shall count the ticks
 *   of the local APIC timer, ignore a spurious interrupt and the interrupts of
 *   the legacy controllers, report any other interrupt and go on.
 *   @traced_from{SRQ_HV_INT_005, SRQ_HV_INT_011}
 *   @traces_to{LLRQ_IDT_HV_INTERRUPT_01, LLRQ_IDT_HV_INTERRUPT_02,
 *     LLRQ_IDT_HV_INTERRUPT_04}
 * - @hlrid{HLRQ_IDT_HV_INTERRUPT_02}: @p hv_interrupt() shall report an
 *   exception of the hypervisor itself, with its registers, as a fatal error.
 *   @traced_from{SRQ_HV_ERR_003}
 *   @traces_to{LLRQ_IDT_HV_INTERRUPT_03}
 *
 * @llr
 * - @llrid{LLRQ_IDT_HV_INTERRUPT_01}: If the vector of the frame is
 *   @p{HV_VECTOR_TIMER}, @p hv_interrupt() shall increment @p timer_ticks of
 *   the CPU that @p hv_this_cpu() returns and call @p lapic_eoi() once.
 *   @traced_from{HLRQ_IDT_HV_INTERRUPT_01}
 * - @llrid{LLRQ_IDT_HV_INTERRUPT_02}: If the vector of the frame is
 *   @p{HV_VECTOR_SPURIOUS}, or is from @p{LEGACY_PIC_FIRST} to
 *   @p{LEGACY_PIC_LAST}, @p hv_interrupt() shall return without calling
 *   @p hv_printf() or @p lapic_eoi().
 *   @traced_from{HLRQ_IDT_HV_INTERRUPT_01}
 * - @llrid{LLRQ_IDT_HV_INTERRUPT_03}: If the vector of the frame is less than
 *   @p{EXCEPTION_VECTORS} and is neither @p{HV_VECTOR_TIMER} nor
 *   @p{HV_VECTOR_SPURIOUS} nor from @p{LEGACY_PIC_FIRST} to
 *   @p{LEGACY_PIC_LAST}, @p hv_interrupt() shall call @p hv_printf() with
 *   @p{"[hv] exception %%lu, error code 0x%%lx, at RIP 0x%%lx, RSP 0x%%lx, CR2
 *   0x%%lx\n"}, the vector, @p error_code, @p rip and @p rsp of the frame and
 *   the result of @p read_cr2(), and then @p hv_fatal() with
 *   @p{"exception in the hypervisor"}.
 *   @traced_from{HLRQ_IDT_HV_INTERRUPT_02}
 * - @llrid{LLRQ_IDT_HV_INTERRUPT_04}: If the vector of the frame is
 *   @p{EXCEPTION_VECTORS} or more and is neither @p{HV_VECTOR_TIMER} nor
 *   @p{HV_VECTOR_SPURIOUS} nor from @p{LEGACY_PIC_FIRST} to
 *   @p{LEGACY_PIC_LAST}, @p hv_interrupt() shall call @p hv_printf() with
 *   @p{"[hv] unexpected interrupt %%lu\n"} and the vector, and then
 *   @p lapic_eoi() once.
 *   @traced_from{HLRQ_IDT_HV_INTERRUPT_01}
 *
 * @design
 * 1. Set @p vector to @p{frame->vector}. @llrref{LLRQ_IDT_HV_INTERRUPT_01},
 *    @llrref{LLRQ_IDT_HV_INTERRUPT_02}, @llrref{LLRQ_IDT_HV_INTERRUPT_03},
 *    @llrref{LLRQ_IDT_HV_INTERRUPT_04}
 * 2. If @p vector is equal to @p{HV_VECTOR_TIMER}:
 *    @llrref{LLRQ_IDT_HV_INTERRUPT_01}
 *    1. Call @p hv_this_cpu(), and store the result in @p cpu.
 *    2. Increment @p{cpu->arch.timer_ticks}.
 *    3. Call @p lapic_eoi().
 * 3. Otherwise, if @p vector is equal to @p{HV_VECTOR_SPURIOUS}:
 *    @llrref{LLRQ_IDT_HV_INTERRUPT_02}
 * 4. Otherwise, if @p vector is greater than or equal to @p{LEGACY_PIC_FIRST}
 *    and @p vector is less than or equal to @p{LEGACY_PIC_LAST}:
 *    @llrref{LLRQ_IDT_HV_INTERRUPT_02}
 * 5. Otherwise, if @p vector is less than @p{EXCEPTION_VECTORS}:
 *    @llrref{LLRQ_IDT_HV_INTERRUPT_03}
 *    1. Call @p hv_printf() with the arguments
 *       @p{"[hv] exception %%lu, error code 0x%%lx, at RIP 0x%%lx, "}
 *       @p{"RSP 0x%%lx, CR2 0x%%lx\n"}, @p vector, @p{frame->error_code},
 *       @p{frame->rip}, @p{frame->rsp} and @p read_cr2().
 *    2. Call @p hv_fatal() with the argument @p{"exception in the hypervisor"}.
 * 6. Otherwise: @llrref{LLRQ_IDT_HV_INTERRUPT_04}
 *    1. Call @p hv_printf() with the arguments
 *       @p{"[hv] unexpected interrupt %%lu\n"} and @p vector.
 *    2. Call @p lapic_eoi().
 *
 * @calls
 * - hv_this_cpu()
 * - lapic_eoi()
 * - hv_printf()
 * - read_cr2()
 * - hv_fatal()
 */
void hv_interrupt(hv_int_frame_t *frame)
{
    uint64_t vector = frame->vector;

    if (vector == HV_VECTOR_TIMER) {
        // A tick of this CPU's VM's virtual PIT, used by svm.c.
        hv_cpu_t *cpu = hv_this_cpu();

        cpu->arch.timer_ticks++;
        lapic_eoi();
    } else if (vector == HV_VECTOR_SPURIOUS) {
        // No end of interrupt for spurious interrupts.
    } else if ((vector >= LEGACY_PIC_FIRST) && (vector <= LEGACY_PIC_LAST)) {
        // Spurious interrupt of the masked legacy PIC.
    } else if (vector < EXCEPTION_VECTORS) {
        hv_printf("[hv] exception %lu, error code 0x%lx, at RIP 0x%lx, "
                  "RSP 0x%lx, CR2 0x%lx\n", vector, frame->error_code,
                  frame->rip, frame->rsp, read_cr2());
        hv_fatal("exception in the hypervisor");
    } else {
        hv_printf("[hv] unexpected interrupt %lu\n", vector);
        lapic_eoi();
    }
}
