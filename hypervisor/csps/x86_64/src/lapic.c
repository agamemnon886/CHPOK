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
 * arch/x86_64/. Doxygen headers for the file and its functions.
 *
 * Modified by Kirill Brazhnikov, 2026-11-14: the macros, types and external
 * declarations are in arch/internal.h, documented there.
 *
 * Modified by Kirill Brazhnikov, 2026-11-15: moved from
 * hypervisor/arch/x86_64/lapic.c (the code of the processor architecture is in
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
 * Modified by Kirill Brazhnikov, 2026-12-27: lapic_timer_once().
 */

/**
 * @file
 * Local APIC of the physical CPUs (xAPIC, memory-mapped): the timer that
 * drives the guests' virtual PIT, end of interrupt, and the INIT/SIPI
 * messages that start the other CPUs. The guests have no access to it.
 */

#include <arch/internal.h>

// Physical (= virtual) address of the local APIC registers.
static uintptr_t lapic_base = 0xFEE00000UL;

/**
 * @funcname lapic_read
 *
 * @description
 * Reads a local APIC register.
 *
 * @params
 * @table
 * @row{reg, uint32_t, [in] The register offset.}
 * @endtable
 *
 * @return The register value.
 *
 * @globals
 * @table
 * @row{lapic_base, uintptr_t, The address of the local APIC registers}
 * @endtable
 *
 * @locals
 * @table
 * @row{p, const volatile uint32_t *, The register}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LAPIC_LAPIC_READ_01}: @p lapic_read() shall give a register of
 *   the local APIC.
 *   @traced_from{SRQ_HV_INT_005}
 *   @traces_to{LLRQ_LAPIC_LAPIC_READ_01}
 *
 * @llr
 * - @llrid{LLRQ_LAPIC_LAPIC_READ_01}: @p lapic_read() shall return the 32-bit
 *   value at the address @p lapic_base plus @p reg, read once.
 *   @traced_from{HLRQ_LAPIC_LAPIC_READ_01}
 *
 * @design
 * 1. Set @p p to @p{(const volatile uint32_t *) (lapic_base + reg)}.
 *    @llrref{LLRQ_LAPIC_LAPIC_READ_01}
 * 2. Return the value at @p p. @llrref{LLRQ_LAPIC_LAPIC_READ_01}
 *
 * @calls
 * None.
 */
/*
 * MISRA C:2025 Rule 11.4 deviation (lapic_read(), lapic_write()): the
 * registers are at a fixed physical address, identity-mapped (uncached)
 * by entry.S, which has to be converted to a pointer.
 */
static uint32_t lapic_read(uint32_t reg)
{
    const volatile uint32_t *p =
        (const volatile uint32_t *) (lapic_base + reg);

    return *p;
}

/**
 * @funcname lapic_write
 *
 * @description
 * Writes a local APIC register.
 *
 * @params
 * @table
 * @row{reg, uint32_t, [in] The register offset.}
 * @row{value, uint32_t, [in] The value.}
 * @endtable
 *
 * @globals
 * @table
 * @row{lapic_base, uintptr_t, The address of the local APIC registers}
 * @endtable
 *
 * @locals
 * @table
 * @row{p, volatile uint32_t *, The register}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LAPIC_LAPIC_WRITE_01}: @p lapic_write() shall write a register
 *   of the local APIC.
 *   @traced_from{SRQ_HV_INT_005}
 *   @traces_to{LLRQ_LAPIC_LAPIC_WRITE_01}
 *
 * @llr
 * - @llrid{LLRQ_LAPIC_LAPIC_WRITE_01}: @p lapic_write() shall write the 32-bit
 *   value @p value once at the address @p lapic_base plus @p reg.
 *   @traced_from{HLRQ_LAPIC_LAPIC_WRITE_01}
 *
 * @design
 * 1. Set @p p to @p{(volatile uint32_t *) (lapic_base + reg)}.
 *    @llrref{LLRQ_LAPIC_LAPIC_WRITE_01}
 * 2. Set @p{*p} to @p value. @llrref{LLRQ_LAPIC_LAPIC_WRITE_01}
 *
 * @calls
 * None.
 */
static void lapic_write(uint32_t reg, uint32_t value)
{
    volatile uint32_t *p = (volatile uint32_t *) (lapic_base + reg);

    *p = value;
}

/**
 * @funcname lapic_init_base
 *
 * @description
 * Takes the address of the local APIC registers from the IA32_APIC_BASE
 * MSR. Called once at boot.
 *
 * @globals
 * @table
 * @row{lapic_base, uintptr_t, The address of the local APIC registers}
 * @endtable
 *
 * @locals
 * None.
 *
 * @hlr
 * - @hlrid{HLRQ_LAPIC_LAPIC_INIT_BASE_01}: @p lapic_init_base() shall find the
 *   registers of the local APIC at boot.
 *   @traced_from{SRQ_HV_INT_005}
 *   @traces_to{LLRQ_LAPIC_LAPIC_INIT_BASE_01}
 *
 * @llr
 * - @llrid{LLRQ_LAPIC_LAPIC_INIT_BASE_01}: @p lapic_init_base() shall set
 *   @p lapic_base to the bits @p{APIC_BASE_ADDR_MASK} of the result of
 *   @p x86_rdmsr() for @p{MSR_APIC_BASE}.
 *   @traced_from{HLRQ_LAPIC_LAPIC_INIT_BASE_01}
 *
 * @design
 * 1. Set @p lapic_base to
 *    @p{(uintptr_t) (x86_rdmsr(MSR_APIC_BASE) & APIC_BASE_ADDR_MASK)}.
 *    @llrref{LLRQ_LAPIC_LAPIC_INIT_BASE_01}
 *
 * @calls
 * - x86_rdmsr()
 */
void lapic_init_base(void)
{
    lapic_base = (uintptr_t) (x86_rdmsr(MSR_APIC_BASE)
                              & APIC_BASE_ADDR_MASK);
}

/**
 * @funcname lapic_init_cpu
 *
 * @description
 * Sets up the local APIC of this CPU: software-enabled with the spurious
 * vector, LINT0 masked (the legacy PIC isn't used), LINT1 the NMI, errors
 * masked, the timer stopped and divided by 16.
 *
 * @globals
 * None.
 *
 * @locals
 * None.
 *
 * @hlr
 * - @hlrid{HLRQ_LAPIC_LAPIC_INIT_CPU_01}: @p lapic_init_cpu() shall set up the
 *   local APIC of the calling CPU: enabled with the spurious vector, the legacy
 *   controller's line masked, the NMI line as NMI, errors masked, and the timer
 *   stopped and divided by 16.
 *   @traced_from{SRQ_HV_INT_005}
 *   @traces_to{LLRQ_LAPIC_LAPIC_INIT_CPU_01}
 *
 * @llr
 * - @llrid{LLRQ_LAPIC_LAPIC_INIT_CPU_01}: @p lapic_init_cpu() shall write with
 *   @p lapic_write(), in this order, @p{LAPIC_SVR_ENABLE | HV_VECTOR_SPURIOUS}
 *   to @p{LAPIC_SVR}, @p{LAPIC_LVT_MASKED} to @p{LAPIC_LVT_LINT0},
 *   @p{LAPIC_LVT_NMI} to @p{LAPIC_LVT_LINT1}, @p{LAPIC_LVT_MASKED} to
 *   @p{LAPIC_LVT_ERROR} and @p{LAPIC_TIMER_DIVIDE_16} to
 *   @p{LAPIC_TIMER_DIVIDE}, and then call @p lapic_timer_stop() once.
 *   @traced_from{HLRQ_LAPIC_LAPIC_INIT_CPU_01}
 *
 * @design
 * 1. Call @p lapic_write() with the arguments @p{LAPIC_SVR} and
 *    @p{LAPIC_SVR_ENABLE | HV_VECTOR_SPURIOUS}.
 *    @llrref{LLRQ_LAPIC_LAPIC_INIT_CPU_01}
 * 2. Call @p lapic_write() with the arguments @p{LAPIC_LVT_LINT0} and
 *    @p{LAPIC_LVT_MASKED}. @llrref{LLRQ_LAPIC_LAPIC_INIT_CPU_01}
 * 3. Call @p lapic_write() with the arguments @p{LAPIC_LVT_LINT1} and
 *    @p{LAPIC_LVT_NMI}. @llrref{LLRQ_LAPIC_LAPIC_INIT_CPU_01}
 * 4. Call @p lapic_write() with the arguments @p{LAPIC_LVT_ERROR} and
 *    @p{LAPIC_LVT_MASKED}. @llrref{LLRQ_LAPIC_LAPIC_INIT_CPU_01}
 * 5. Call @p lapic_write() with the arguments @p{LAPIC_TIMER_DIVIDE} and
 *    @p{LAPIC_TIMER_DIVIDE_16}. @llrref{LLRQ_LAPIC_LAPIC_INIT_CPU_01}
 * 6. Call @p lapic_timer_stop(). @llrref{LLRQ_LAPIC_LAPIC_INIT_CPU_01}
 *
 * @calls
 * - lapic_write()
 * - lapic_timer_stop()
 */
void lapic_init_cpu(void)
{
    // Software-enable the local APIC; spurious interrupts are ignored.
    lapic_write(LAPIC_SVR, LAPIC_SVR_ENABLE | HV_VECTOR_SPURIOUS);
    // The legacy PIC is masked; LINT0 is not used, LINT1 is the NMI.
    lapic_write(LAPIC_LVT_LINT0, LAPIC_LVT_MASKED);
    lapic_write(LAPIC_LVT_LINT1, LAPIC_LVT_NMI);
    lapic_write(LAPIC_LVT_ERROR, LAPIC_LVT_MASKED);
    lapic_write(LAPIC_TIMER_DIVIDE, LAPIC_TIMER_DIVIDE_16);
    lapic_timer_stop();
}

/**
 * @funcname lapic_id
 *
 * @description
 * Returns the local APIC ID of this CPU.
 *
 * @return The APIC ID.
 *
 * @globals
 * None.
 *
 * @locals
 * None.
 *
 * @hlr
 * - @hlrid{HLRQ_LAPIC_LAPIC_ID_01}: @p lapic_id() shall give the local APIC ID
 *   of the calling CPU.
 *   @traced_from{SRQ_HV_CPU_001}
 *   @traces_to{LLRQ_LAPIC_LAPIC_ID_01}
 *
 * @llr
 * - @llrid{LLRQ_LAPIC_LAPIC_ID_01}: @p lapic_id() shall return the result of
 *   @p lapic_read() for @p{LAPIC_ID}, shifted right by 24.
 *   @traced_from{HLRQ_LAPIC_LAPIC_ID_01}
 *
 * @design
 * 1. Return @p{lapic_read(LAPIC_ID) >> 24}. @llrref{LLRQ_LAPIC_LAPIC_ID_01}
 *
 * @calls
 * - lapic_read()
 */
uint32_t lapic_id(void)
{
    return lapic_read(LAPIC_ID) >> 24;
}

/**
 * @funcname lapic_eoi
 *
 * @description
 * Signals the end of the current interrupt to the local APIC.
 *
 * @globals
 * None.
 *
 * @locals
 * None.
 *
 * @hlr
 * - @hlrid{HLRQ_LAPIC_LAPIC_EOI_01}: @p lapic_eoi() shall signal the end of the
 *   current interrupt to the local APIC.
 *   @traced_from{SRQ_HV_INT_005}
 *   @traces_to{LLRQ_LAPIC_LAPIC_EOI_01}
 *
 * @llr
 * - @llrid{LLRQ_LAPIC_LAPIC_EOI_01}: @p lapic_eoi() shall call @p lapic_write()
 *   once with @p{LAPIC_EOI} and 0.
 *   @traced_from{HLRQ_LAPIC_LAPIC_EOI_01}
 *
 * @design
 * 1. Call @p lapic_write() with the arguments @p{LAPIC_EOI} and @p{0U}.
 *    @llrref{LLRQ_LAPIC_LAPIC_EOI_01}
 *
 * @calls
 * - lapic_write()
 */
void lapic_eoi(void)
{
    lapic_write(LAPIC_EOI, 0U);
}

/**
 * @funcname lapic_timer_periodic
 *
 * @description
 * Starts the local APIC timer in periodic mode: an interrupt (the timer
 * vector) every count ticks of the bus clock divided by 16.
 *
 * @params
 * @table
 * @row{count, uint32_t, [in] The period, in timer ticks.}
 * @endtable
 *
 * @globals
 * None.
 *
 * @locals
 * None.
 *
 * @hlr
 * - @hlrid{HLRQ_LAPIC_LAPIC_TIMER_PERIODIC_01}: @p lapic_timer_periodic() shall
 *   start the local APIC timer in periodic mode, with an interrupt every count
 *   ticks of the divided bus clock.
 *   @traced_from{SRQ_HV_TMR_006}
 *   @traces_to{LLRQ_LAPIC_LAPIC_TIMER_PERIODIC_01}
 *
 * @llr
 * - @llrid{LLRQ_LAPIC_LAPIC_TIMER_PERIODIC_01}: @p lapic_timer_periodic() shall
 *   write with @p lapic_write(), in this order,
 *   @p{LAPIC_TIMER_PERIODIC | HV_VECTOR_TIMER} to @p{LAPIC_LVT_TIMER} and
 *   @p count to @p{LAPIC_TIMER_INIT}.
 *   @traced_from{HLRQ_LAPIC_LAPIC_TIMER_PERIODIC_01}
 *
 * @design
 * 1. Call @p lapic_write() with the arguments @p{LAPIC_LVT_TIMER} and
 *    @p{LAPIC_TIMER_PERIODIC | HV_VECTOR_TIMER}.
 *    @llrref{LLRQ_LAPIC_LAPIC_TIMER_PERIODIC_01}
 * 2. Call @p lapic_write() with the arguments @p{LAPIC_TIMER_INIT} and
 *    @p count. @llrref{LLRQ_LAPIC_LAPIC_TIMER_PERIODIC_01}
 *
 * @calls
 * - lapic_write()
 */
void lapic_timer_periodic(uint32_t count)
{
    lapic_write(LAPIC_LVT_TIMER, LAPIC_TIMER_PERIODIC | HV_VECTOR_TIMER);
    lapic_write(LAPIC_TIMER_INIT, count);
}

/**
 * @funcname lapic_timer_once
 *
 * @description
 * Starts the local APIC timer: one HV_VECTOR_TIMER interrupt when it has
 * counted down from count, for a guest whose virtual PIT interrupts once.
 *
 * @params
 * @table
 * @row{count, uint32_t, [in] The initial count.}
 * @endtable
 *
 * @globals
 * None.
 *
 * @locals
 * None.
 *
 * @hlr
 * - @hlrid{HLRQ_LAPIC_LAPIC_TIMER_ONCE_01}: @p lapic_timer_once() shall start
 *   the local APIC timer counting down once, with an interrupt of the vector
 *   @p{HV_VECTOR_TIMER} at the end.
 *   @traced_from{SRQ_HV_TMR_006}
 *   @traces_to{LLRQ_LAPIC_LAPIC_TIMER_ONCE_01}
 *
 * @llr
 * - @llrid{LLRQ_LAPIC_LAPIC_TIMER_ONCE_01}: @p lapic_timer_once() shall write
 *   with @p lapic_write(), in this order, @p{HV_VECTOR_TIMER} to
 *   @p{LAPIC_LVT_TIMER} and @p count to @p{LAPIC_TIMER_INIT}.
 *   @traced_from{HLRQ_LAPIC_LAPIC_TIMER_ONCE_01}
 *
 * @design
 * 1. Call @p lapic_write() with the arguments @p{LAPIC_LVT_TIMER} and
 *    @p{HV_VECTOR_TIMER}. @llrref{LLRQ_LAPIC_LAPIC_TIMER_ONCE_01}
 * 2. Call @p lapic_write() with the arguments @p{LAPIC_TIMER_INIT} and
 *    @p count. @llrref{LLRQ_LAPIC_LAPIC_TIMER_ONCE_01}
 *
 * @calls
 * - lapic_write()
 */
void lapic_timer_once(uint32_t count)
{
    lapic_write(LAPIC_LVT_TIMER, HV_VECTOR_TIMER);
    lapic_write(LAPIC_TIMER_INIT, count);
}

/**
 * @funcname lapic_timer_oneshot
 *
 * @description
 * Starts the local APIC timer counting down once from count, without an
 * interrupt (used to calibrate it).
 *
 * @params
 * @table
 * @row{count, uint32_t, [in] The initial count.}
 * @endtable
 *
 * @globals
 * None.
 *
 * @locals
 * None.
 *
 * @hlr
 * - @hlrid{HLRQ_LAPIC_LAPIC_TIMER_ONESHOT_01}: @p lapic_timer_oneshot() shall
 *   start the local APIC timer counting down once, without an interrupt, to
 *   measure it.
 *   @traced_from{SRQ_HV_TMR_005}
 *   @traces_to{LLRQ_LAPIC_LAPIC_TIMER_ONESHOT_01}
 *
 * @llr
 * - @llrid{LLRQ_LAPIC_LAPIC_TIMER_ONESHOT_01}: @p lapic_timer_oneshot() shall
 *   write with @p lapic_write(), in this order,
 *   @p{LAPIC_LVT_MASKED | HV_VECTOR_TIMER} to @p{LAPIC_LVT_TIMER} and @p count
 *   to @p{LAPIC_TIMER_INIT}.
 *   @traced_from{HLRQ_LAPIC_LAPIC_TIMER_ONESHOT_01}
 *
 * @design
 * 1. Call @p lapic_write() with the arguments @p{LAPIC_LVT_TIMER} and
 *    @p{LAPIC_LVT_MASKED | HV_VECTOR_TIMER}.
 *    @llrref{LLRQ_LAPIC_LAPIC_TIMER_ONESHOT_01}
 * 2. Call @p lapic_write() with the arguments @p{LAPIC_TIMER_INIT} and
 *    @p count. @llrref{LLRQ_LAPIC_LAPIC_TIMER_ONESHOT_01}
 *
 * @calls
 * - lapic_write()
 */
void lapic_timer_oneshot(uint32_t count)
{
    lapic_write(LAPIC_LVT_TIMER, LAPIC_LVT_MASKED | HV_VECTOR_TIMER);
    lapic_write(LAPIC_TIMER_INIT, count);
}

/**
 * @funcname lapic_timer_stop
 *
 * @description
 * Stops the local APIC timer of this CPU.
 *
 * @globals
 * None.
 *
 * @locals
 * None.
 *
 * @hlr
 * - @hlrid{HLRQ_LAPIC_LAPIC_TIMER_STOP_01}: @p lapic_timer_stop() shall stop
 *   the local APIC timer of the calling CPU.
 *   @traced_from{SRQ_HV_TMR_006, SRQ_HV_CPU_007}
 *   @traces_to{LLRQ_LAPIC_LAPIC_TIMER_STOP_01}
 *
 * @llr
 * - @llrid{LLRQ_LAPIC_LAPIC_TIMER_STOP_01}: @p lapic_timer_stop() shall write
 *   with @p lapic_write(), in this order,
 *   @p{LAPIC_LVT_MASKED | HV_VECTOR_TIMER} to @p{LAPIC_LVT_TIMER} and 0 to
 *   @p{LAPIC_TIMER_INIT}.
 *   @traced_from{HLRQ_LAPIC_LAPIC_TIMER_STOP_01}
 *
 * @design
 * 1. Call @p lapic_write() with the arguments @p{LAPIC_LVT_TIMER} and
 *    @p{LAPIC_LVT_MASKED | HV_VECTOR_TIMER}.
 *    @llrref{LLRQ_LAPIC_LAPIC_TIMER_STOP_01}
 * 2. Call @p lapic_write() with the arguments @p{LAPIC_TIMER_INIT} and @p{0U}.
 *    @llrref{LLRQ_LAPIC_LAPIC_TIMER_STOP_01}
 *
 * @calls
 * - lapic_write()
 */
void lapic_timer_stop(void)
{
    lapic_write(LAPIC_LVT_TIMER, LAPIC_LVT_MASKED | HV_VECTOR_TIMER);
    lapic_write(LAPIC_TIMER_INIT, 0U);
}

/**
 * @funcname lapic_timer_current
 *
 * @description
 * Returns the current count of the local APIC timer of this CPU.
 *
 * @return The current count.
 *
 * @globals
 * None.
 *
 * @locals
 * None.
 *
 * @hlr
 * - @hlrid{HLRQ_LAPIC_LAPIC_TIMER_CURRENT_01}: @p lapic_timer_current() shall
 *   give the current count of the local APIC timer.
 *   @traced_from{SRQ_HV_TMR_005}
 *   @traces_to{LLRQ_LAPIC_LAPIC_TIMER_CURRENT_01}
 *
 * @llr
 * - @llrid{LLRQ_LAPIC_LAPIC_TIMER_CURRENT_01}: @p lapic_timer_current() shall
 *   return the result of @p lapic_read() for @p{LAPIC_TIMER_CURRENT}.
 *   @traced_from{HLRQ_LAPIC_LAPIC_TIMER_CURRENT_01}
 *
 * @design
 * 1. Call @p lapic_read() with the argument @p{LAPIC_TIMER_CURRENT}, and return
 *    its result. @llrref{LLRQ_LAPIC_LAPIC_TIMER_CURRENT_01}
 *
 * @calls
 * - lapic_read()
 */
uint32_t lapic_timer_current(void)
{
    return lapic_read(LAPIC_TIMER_CURRENT);
}

/**
 * @funcname lapic_send_ipi
 *
 * @description
 * Sends an interprocessor interrupt to a CPU and waits until it is
 * delivered.
 *
 * @params
 * @table
 * @row{apic_id, uint32_t, [in] The destination's local APIC ID.}
 * @row{command, uint32_t, [in] The low word of the ICR: delivery mode, level,
 *   vector.}
 * @endtable
 *
 * @globals
 * None.
 *
 * @locals
 * None.
 *
 * @hlr
 * - @hlrid{HLRQ_LAPIC_LAPIC_SEND_IPI_01}: @p lapic_send_ipi() shall send an
 *   interprocessor interrupt to a CPU and wait until it is delivered.
 *   @traced_from{SRQ_HV_CPU_002}
 *   @traces_to{LLRQ_LAPIC_LAPIC_SEND_IPI_01, LLRQ_LAPIC_LAPIC_SEND_IPI_02}
 *
 * @llr
 * - @llrid{LLRQ_LAPIC_LAPIC_SEND_IPI_01}: @p lapic_send_ipi() shall write with
 *   @p lapic_write(), in this order, @p apic_id shifted left by 24 to
 *   @p{LAPIC_ICR_HIGH} and @p command to @p{LAPIC_ICR_LOW}.
 *   @traced_from{HLRQ_LAPIC_LAPIC_SEND_IPI_01}
 * - @llrid{LLRQ_LAPIC_LAPIC_SEND_IPI_02}: @p lapic_send_ipi() shall then call
 *   @p x86_pause() while @p{LAPIC_ICR_PENDING} is set in the result of
 *   @p lapic_read() for @p{LAPIC_ICR_LOW}.
 *   @traced_from{HLRQ_LAPIC_LAPIC_SEND_IPI_01}
 *
 * @design
 * 1. Call @p lapic_write() with the arguments @p{LAPIC_ICR_HIGH} and
 *    @p{apic_id << 24}. @llrref{LLRQ_LAPIC_LAPIC_SEND_IPI_01}
 * 2. Call @p lapic_write() with the arguments @p{LAPIC_ICR_LOW} and @p command.
 *    @llrref{LLRQ_LAPIC_LAPIC_SEND_IPI_01}
 * 3. While @p{(lapic_read(LAPIC_ICR_LOW) & LAPIC_ICR_PENDING)} is not equal to
 *    @p{0U}: @llrref{LLRQ_LAPIC_LAPIC_SEND_IPI_02}
 *    1. Call @p x86_pause().
 *
 * @calls
 * - lapic_write()
 * - lapic_read()
 * - x86_pause()
 */
static void lapic_send_ipi(uint32_t apic_id, uint32_t command)
{
    // The destination goes first: writing the low word sends the IPI.
    lapic_write(LAPIC_ICR_HIGH, apic_id << 24);
    lapic_write(LAPIC_ICR_LOW, command);
    while ((lapic_read(LAPIC_ICR_LOW) & LAPIC_ICR_PENDING) != 0U) {
        x86_pause();
    }
}

/**
 * @funcname lapic_send_init
 *
 * @description
 * Sends INIT to a CPU, to start the INIT-SIPI-SIPI sequence.
 *
 * @params
 * @table
 * @row{apic_id, uint32_t, [in] The CPU's local APIC ID.}
 * @endtable
 *
 * @globals
 * None.
 *
 * @locals
 * None.
 *
 * @hlr
 * - @hlrid{HLRQ_LAPIC_LAPIC_SEND_INIT_01}: @p lapic_send_init() shall send INIT
 *   to a CPU to start it.
 *   @traced_from{SRQ_HV_CPU_002}
 *   @traces_to{LLRQ_LAPIC_LAPIC_SEND_INIT_01}
 *
 * @llr
 * - @llrid{LLRQ_LAPIC_LAPIC_SEND_INIT_01}: @p lapic_send_init() shall call
 *   @p lapic_send_ipi() once with @p apic_id and @p{LAPIC_ICR_INIT}.
 *   @traced_from{HLRQ_LAPIC_LAPIC_SEND_INIT_01}
 *
 * @design
 * 1. Call @p lapic_send_ipi() with the arguments @p apic_id and
 *    @p{LAPIC_ICR_INIT}. @llrref{LLRQ_LAPIC_LAPIC_SEND_INIT_01}
 *
 * @calls
 * - lapic_send_ipi()
 */
void lapic_send_init(uint32_t apic_id)
{
    lapic_send_ipi(apic_id, LAPIC_ICR_INIT);
}

/**
 * @funcname lapic_send_sipi
 *
 * @description
 * Sends a start-up IPI to a CPU: it starts in real mode at vector * 4 KiB.
 *
 * @params
 * @table
 * @row{apic_id, uint32_t, [in] The CPU's local APIC ID.}
 * @row{vector, uint8_t, [in] The start page (address / 4 KiB).}
 * @endtable
 *
 * @globals
 * None.
 *
 * @locals
 * None.
 *
 * @hlr
 * - @hlrid{HLRQ_LAPIC_LAPIC_SEND_SIPI_01}: @p lapic_send_sipi() shall send a
 *   start-up interrupt to a CPU, which starts at the vector times 4 KiB.
 *   @traced_from{SRQ_HV_CPU_002}
 *   @traces_to{LLRQ_LAPIC_LAPIC_SEND_SIPI_01}
 *
 * @llr
 * - @llrid{LLRQ_LAPIC_LAPIC_SEND_SIPI_01}: @p lapic_send_sipi() shall call
 *   @p lapic_send_ipi() once with @p apic_id and
 *   @p{LAPIC_ICR_STARTUP | vector}.
 *   @traced_from{HLRQ_LAPIC_LAPIC_SEND_SIPI_01}
 *
 * @design
 * 1. Call @p lapic_send_ipi() with the arguments @p apic_id and
 *    @p{LAPIC_ICR_STARTUP | (uint32_t) vector}.
 *    @llrref{LLRQ_LAPIC_LAPIC_SEND_SIPI_01}
 *
 * @calls
 * - lapic_send_ipi()
 */
void lapic_send_sipi(uint32_t apic_id, uint8_t vector)
{
    lapic_send_ipi(apic_id, LAPIC_ICR_STARTUP | (uint32_t) vector);
}
