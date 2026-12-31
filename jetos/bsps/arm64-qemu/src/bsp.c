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
 * Modified by Kirill Brazhnikov, 2026-11-02: MISRA C:2025: braces around
 * all if/else/loop bodies; essentially Boolean conditions; U suffixes for
 * unsigned constants; discarded results are cast to void; internal
 * linkage for file-local definitions; system registers and PSCI calls are
 * reached through small inline-assembly functions; the system time is
 * computed in an unsigned variable before it is converted; deviations are
 * documented where a guideline can't be followed.
 *
 * Modified by Kirill Brazhnikov, 2026-11-03: long lines are wrapped at 80
 * columns.
 *
 * Modified by Kirill Brazhnikov, 2026-11-05: the system time stops while
 * the GDB server holds the system (ja_system_time_stop() and
 * ja_system_time_resume()).
 *
 * Modified by Kirill Brazhnikov, 2026-11-08: the timer interrupt sets the
 * next compare value before the end of interrupt, and is ignored if the
 * timer condition doesn't hold, so that under the hypervisor (where the
 * guest's timer interrupt is mapped to the physical one) a tick is never
 * counted twice. Doxygen headers for the file and its functions.
 *
 * Modified by Kirill Brazhnikov, 2026-11-13: the macros and the declaration of
 * ja_boot_from_el2 are moved to boards/arm64-qemu/include/board/bsp.h.
 *
 * Modified by Kirill Brazhnikov, 2026-11-14: The function headers no longer
 * have a step for the declaration of a local variable; the @locals table
 * describes it, and an initialized one is set in a step.
 *
 * Modified by Kirill Brazhnikov, 2026-11-15: moved from
 * boards/arm64-qemu/bsp.c (the board support packages are in kernel/bsps).
 *
 * Modified by Kirill Brazhnikov, 2026-11-16: high and low level requirements of
 * the functions, traced to the system requirements (docs/SRQs), and the steps
 * of their design linked to the LLRs.
 *
 * Modified by Kirill Brazhnikov, 2026-11-17: low level requirements of one
 * behaviour each; code that compiles to nothing (assertions, (void) x;,
 * empty branches) is left out of the design; the high level requirements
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
 * Modified by Kirill Brazhnikov, 2026-12-12: ja_calendar_time() is renamed
 * ja_boot_calendar_time() and gives the calendar time at boot only: the kernel
 * adds the system time.
 *
 * Modified by Kirill Brazhnikov, 2026-12-24: the C17 spelling __asm__ of the
 * keyword asm.
 *
 * Modified by Kirill Brazhnikov, 2026-12-25: ja_bsp_init() is declared in
 * <asp/arch.h>.
 *
 * Modified by Kirill Brazhnikov, 2026-12-27: the virtual timer interrupts once,
 * at the time that ja_timer_set() is given, instead of at a fixed rate.
 *
 * Modified by Kirill Brazhnikov, 2026-12-31: timer_init() keeps user mode from
 * the timers, whatever the firmware has left in CNTKCTL_EL1: write_cntkctl().
 */

/**
 * @file
 * Board support for QEMU 'virt' (arm64): the GICv2 interrupt controller, the
 * EL1 virtual timer as the timer of the kernel, the PL031 RTC for the calendar
 * time and PSCI for reset.
 */

#include <libc.h>
#include <core/time.h>
#include <core/debug.h>
#include <asp/arch.h>
#include <asp/entries.h>
#include <asp/time.h>
#include <arch/ioports.h>
#include <bsp/bsp.h>

static uint64_t timer_freq;
static uint64_t timer_start;    /* counter value at boot */
static uint64_t timer_next;     /* counter value for the next interrupt */

static time_t base_calendar_time;

#ifdef POK_NEEDS_GDB
/*
 * The system time is stopped while the GDB server holds the system: it
 * stays at the counter value 'counter_stopped_at', and the time spent
 * stopped is added to 'timer_start' (and to 'timer_next') when the system
 * resumes.
 */
static pok_bool_t time_stopped = FALSE;
static uint64_t counter_stopped_at;
#endif /* POK_NEEDS_GDB */

/**
 * @funcname read_cntvct
 *
 * @description
 * Reads the virtual counter (CNTVCT_EL0), after an instruction barrier so
 * that the read isn't done early.
 *
 * @return The counter value.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{val, uint64_t, The value read}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_BSP_READ_CNTVCT_01}: @p read_cntvct() shall give the virtual
 *   counter of the processor, read after the instructions before it.
 *   @traced_from{SRQ_JET_TIME_001, SRQ_JET_BSP_003}
 *   @traces_to{LLRQ_BSP_READ_CNTVCT_01}
 *
 * @llr
 * - @llrid{LLRQ_BSP_READ_CNTVCT_01}: @p read_cntvct() shall execute the
 *   instruction @p isb and then return the value of CNTVCT_EL0.
 *   @traced_from{HLRQ_BSP_READ_CNTVCT_01}
 *
 * @design
 * 1. Execute the assembly code @p{isb; mrs %0, cntvct_el0}.
 *    @llrref{LLRQ_BSP_READ_CNTVCT_01}
 * 2. Return @p val. @llrref{LLRQ_BSP_READ_CNTVCT_01}
 *
 * @calls
 * None.
 */
/*
 * MISRA C:2025 Dir 1.2 and Dir 4.3 deviation (the functions below): system
 * registers and privileged instructions are reached with GNU inline assembly,
 * each isolated in a small function.
 */
static uint64_t read_cntvct(void)
{
    uint64_t val;
    __asm__ volatile("isb\n mrs %0, cntvct_el0" : "=r" (val) :: "memory");
    return val;
}

/**
 * @funcname read_cntfrq
 *
 * @description
 * Reads the frequency of the system counter (CNTFRQ_EL0).
 *
 * @return The counter frequency, in ticks per second.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{val, uint64_t, The value read}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_BSP_READ_CNTFRQ_01}: @p read_cntfrq() shall give the frequency
 *   of the system counter.
 *   @traced_from{SRQ_JET_TIME_001, SRQ_JET_BSP_003}
 *   @traces_to{LLRQ_BSP_READ_CNTFRQ_01}
 *
 * @llr
 * - @llrid{LLRQ_BSP_READ_CNTFRQ_01}: @p read_cntfrq() shall return the value of
 *   CNTFRQ_EL0.
 *   @traced_from{HLRQ_BSP_READ_CNTFRQ_01}
 *
 * @design
 * 1. Execute the assembly code @p{mrs %0, cntfrq_el0}.
 *    @llrref{LLRQ_BSP_READ_CNTFRQ_01}
 * 2. Return @p val. @llrref{LLRQ_BSP_READ_CNTFRQ_01}
 *
 * @calls
 * None.
 */
static uint64_t read_cntfrq(void)
{
    uint64_t val;
    __asm__ volatile("mrs %0, cntfrq_el0" : "=r" (val));
    return val;
}

/**
 * @funcname write_cntv_cval
 *
 * @description
 * Sets the compare value of the virtual timer (CNTV_CVAL_EL0): the timer
 * condition holds when the virtual counter reaches it.
 *
 * @params
 * @table
 * @row{val, uint64_t, [in] The counter value of the next timer interrupt.}
 * @endtable
 *
 * @globals
 * None.
 *
 * @locals
 * None.
 *
 * @hlr
 * - @hlrid{HLRQ_BSP_WRITE_CNTV_CVAL_01}: @p write_cntv_cval() shall set the
 *   counter value at which the virtual timer fires.
 *   @traced_from{SRQ_JET_TIME_004}
 *   @traces_to{LLRQ_BSP_WRITE_CNTV_CVAL_01}
 *
 * @llr
 * - @llrid{LLRQ_BSP_WRITE_CNTV_CVAL_01}: @p write_cntv_cval() shall write
 *   @p val to CNTV_CVAL_EL0.
 *   @traced_from{HLRQ_BSP_WRITE_CNTV_CVAL_01}
 *
 * @design
 * 1. Execute the assembly code @p{msr cntv_cval_el0, %0}.
 *    @llrref{LLRQ_BSP_WRITE_CNTV_CVAL_01}
 *
 * @calls
 * None.
 */
static void write_cntv_cval(uint64_t val)
{
    __asm__ volatile("msr cntv_cval_el0, %0" :: "r" (val));
}

/**
 * @funcname write_cntv_ctl
 *
 * @description
 * Writes the control register of the virtual timer (CNTV_CTL_EL0).
 *
 * @params
 * @table
 * @row{val, uint64_t, [in] The new value (ENABLE, IMASK bits).}
 * @endtable
 *
 * @globals
 * None.
 *
 * @locals
 * None.
 *
 * @hlr
 * - @hlrid{HLRQ_BSP_WRITE_CNTV_CTL_01}: @p write_cntv_ctl() shall set the
 *   control register of the virtual timer.
 *   @traced_from{SRQ_JET_TIME_004}
 *   @traces_to{LLRQ_BSP_WRITE_CNTV_CTL_01}
 *
 * @llr
 * - @llrid{LLRQ_BSP_WRITE_CNTV_CTL_01}: @p write_cntv_ctl() shall write @p val
 *   to CNTV_CTL_EL0.
 *   @traced_from{HLRQ_BSP_WRITE_CNTV_CTL_01}
 *
 * @design
 * 1. Execute the assembly code @p{msr cntv_ctl_el0, %0}.
 *    @llrref{LLRQ_BSP_WRITE_CNTV_CTL_01}
 *
 * @calls
 * None.
 */
static void write_cntv_ctl(uint64_t val)
{
    __asm__ volatile("msr cntv_ctl_el0, %0" :: "r" (val));
}

/**
 * @funcname write_cntkctl
 *
 * @description
 * Sets CNTKCTL_EL1: which registers of the timers and of their counters user
 * mode may use.
 *
 * @params
 * @table
 * @row{val, uint64_t, [in] The new value (0: none).}
 * @endtable
 *
 * @globals
 * None.
 *
 * @locals
 * None.
 *
 * @hlr
 * - @hlrid{HLRQ_BSP_WRITE_CNTKCTL_01}: @p write_cntkctl() shall set which
 *   registers of the timers user mode may use.
 *   @traced_from{SRQ_JET_INT_008}
 *   @traces_to{LLRQ_BSP_WRITE_CNTKCTL_01}
 *
 * @llr
 * - @llrid{LLRQ_BSP_WRITE_CNTKCTL_01}: @p write_cntkctl() shall write @p val to
 *   CNTKCTL_EL1.
 *   @traced_from{HLRQ_BSP_WRITE_CNTKCTL_01}
 *
 * @design
 * 1. Execute the assembly code @p{msr cntkctl_el1, %0}.
 *    @llrref{LLRQ_BSP_WRITE_CNTKCTL_01}
 *
 * @calls
 * None.
 */
static void write_cntkctl(uint64_t val)
{
    __asm__ volatile("msr cntkctl_el1, %0" :: "r" (val));
}

/**
 * @funcname read_cntv_ctl
 *
 * @description
 * Reads the control register of the virtual timer (CNTV_CTL_EL0), whose
 * ISTATUS bit tells whether the timer condition holds.
 *
 * @return The register value.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{val, uint64_t, The value read}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_BSP_READ_CNTV_CTL_01}: @p read_cntv_ctl() shall give the
 *   control register of the virtual timer, which tells whether it fired.
 *   @traced_from{SRQ_JET_TIME_004}
 *   @traces_to{LLRQ_BSP_READ_CNTV_CTL_01}
 *
 * @llr
 * - @llrid{LLRQ_BSP_READ_CNTV_CTL_01}: @p read_cntv_ctl() shall return the
 *   value of CNTV_CTL_EL0.
 *   @traced_from{HLRQ_BSP_READ_CNTV_CTL_01}
 *
 * @design
 * 1. Execute the assembly code @p{mrs %0, cntv_ctl_el0}.
 *    @llrref{LLRQ_BSP_READ_CNTV_CTL_01}
 * 2. Return @p val. @llrref{LLRQ_BSP_READ_CNTV_CTL_01}
 *
 * @calls
 * None.
 */
static uint64_t read_cntv_ctl(void)
{
    uint64_t val;
    __asm__ volatile("mrs %0, cntv_ctl_el0" : "=r" (val));
    return val;
}

/**
 * @funcname wait_for_interrupt
 *
 * @description
 * Waits for an interrupt (wfi), with the CPU idle.
 *
 * @globals
 * None.
 *
 * @locals
 * None.
 *
 * @hlr
 * - @hlrid{HLRQ_BSP_WAIT_FOR_INTERRUPT_01}: @p wait_for_interrupt() shall let
 *   the processor wait, idle, for an interrupt.
 *   @traced_from{SRQ_JET_BSP_003}
 *   @traces_to{LLRQ_BSP_WAIT_FOR_INTERRUPT_01}
 *
 * @llr
 * - @llrid{LLRQ_BSP_WAIT_FOR_INTERRUPT_01}: @p wait_for_interrupt() shall
 *   execute the instruction @p wfi once.
 *   @traced_from{HLRQ_BSP_WAIT_FOR_INTERRUPT_01}
 *
 * @design
 * 1. Execute the assembly code @p wfi. @llrref{LLRQ_BSP_WAIT_FOR_INTERRUPT_01}
 *
 * @calls
 * None.
 */
static void wait_for_interrupt(void)
{
    __asm__ volatile("wfi");
}

/**
 * @funcname psci_call_smc
 *
 * @description
 * Calls a PSCI function through the secure monitor (smc). Used when the
 * kernel was entered at EL2.
 *
 * @params
 * @table
 * @row{fn, uint64_t, [in] The PSCI function ID.}
 * @endtable
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{x0, uint64_t, Register x0: the function ID, then its result}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_BSP_PSCI_CALL_SMC_01}: @p psci_call_smc() shall call a PSCI
 *   function through the secure monitor, for a kernel entered at exception
 *   level 2.
 *   @traced_from{SRQ_JET_BSP_003}
 *   @traces_to{LLRQ_BSP_PSCI_CALL_SMC_01}
 *
 * @llr
 * - @llrid{LLRQ_BSP_PSCI_CALL_SMC_01}: @p psci_call_smc() shall execute the
 *   instruction @p{smc #0} once with @p fn in the register x0.
 *   @traced_from{HLRQ_BSP_PSCI_CALL_SMC_01}
 *
 * @design
 * 1. Set @p x0 to @p fn. @llrref{LLRQ_BSP_PSCI_CALL_SMC_01}
 * 2. Execute the assembly code @p{smc #0}. @llrref{LLRQ_BSP_PSCI_CALL_SMC_01}
 *
 * @calls
 * None.
 */
static void psci_call_smc(uint64_t fn)
{
    register uint64_t x0 __asm__("x0") = fn;
    __asm__ volatile("smc #0" : "+r" (x0) :: "memory");
}

/**
 * @funcname psci_call_hvc
 *
 * @description
 * Calls a PSCI function through the hypervisor (hvc). Used when the kernel
 * was entered at EL1, under QEMU's firmware or a hypervisor.
 *
 * @params
 * @table
 * @row{fn, uint64_t, [in] The PSCI function ID.}
 * @endtable
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{x0, uint64_t, Register x0: the function ID, then its result}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_BSP_PSCI_CALL_HVC_01}: @p psci_call_hvc() shall call a PSCI
 *   function through the hypervisor, for a kernel entered at exception level 1.
 *   @traced_from{SRQ_JET_BSP_003}
 *   @traces_to{LLRQ_BSP_PSCI_CALL_HVC_01}
 *
 * @llr
 * - @llrid{LLRQ_BSP_PSCI_CALL_HVC_01}: @p psci_call_hvc() shall execute the
 *   instruction @p{hvc #0} once with @p fn in the register x0.
 *   @traced_from{HLRQ_BSP_PSCI_CALL_HVC_01}
 *
 * @design
 * 1. Set @p x0 to @p fn. @llrref{LLRQ_BSP_PSCI_CALL_HVC_01}
 * 2. Execute the assembly code @p{hvc #0}. @llrref{LLRQ_BSP_PSCI_CALL_HVC_01}
 *
 * @calls
 * None.
 */
static void psci_call_hvc(uint64_t fn)
{
    register uint64_t x0 __asm__("x0") = fn;
    __asm__ volatile("hvc #0" : "+r" (x0) :: "memory");
}

/**
 * @funcname gic_init
 *
 * @description
 * Initializes the GICv2: enables the virtual timer interrupt (PPI 27) in
 * the distributor and lets every priority through the CPU interface.
 *
 * @globals
 * None.
 *
 * @locals
 * None.
 *
 * @hlr
 * - @hlrid{HLRQ_BSP_GIC_INIT_01}: @p gic_init() shall set up the GICv2 so that
 *   it delivers the interrupt of the virtual timer and lets every priority
 *   through.
 *   @traced_from{SRQ_JET_BSP_003, SRQ_JET_INT_001, SRQ_JET_INT_006}
 *   @traces_to{LLRQ_BSP_GIC_INIT_01}
 *
 * @llr
 * - @llrid{LLRQ_BSP_GIC_INIT_01}: @p gic_init() shall write, in this order, 0
 *   to @p{BOARD_GICD_BASE + GICD_CTLR} with @p ja_mmio_write32(), @p{0xa0} to
 *   @p{BOARD_GICD_BASE + GICD_IPRIORITYR(BOARD_IRQ_VTIMER)} with
 *   @p ja_mmio_write8(), and then with @p ja_mmio_write32() the bit
 *   @p{BOARD_IRQ_VTIMER % 32} to
 *   @p{BOARD_GICD_BASE + GICD_ISENABLER(BOARD_IRQ_VTIMER / 32)}, 1 to
 *   @p{BOARD_GICD_BASE + GICD_CTLR}, @p{0xff} to @p{BOARD_GICC_BASE + GICC_PMR}
 *   and 1 to @p{BOARD_GICC_BASE + GICC_CTLR}.
 *   @traced_from{HLRQ_BSP_GIC_INIT_01}
 *
 * @design
 * 1. Call @p ja_mmio_write32() with the arguments
 *    @p{BOARD_GICD_BASE + GICD_CTLR} and @p 0. @llrref{LLRQ_BSP_GIC_INIT_01}
 * 2. Call @p ja_mmio_write8() with the arguments
 *    @p{BOARD_GICD_BASE + GICD_IPRIORITYR(BOARD_IRQ_VTIMER)} and @p{0xa0U}.
 *    @llrref{LLRQ_BSP_GIC_INIT_01}
 * 3. Call @p ja_mmio_write32() with the arguments
 *    @p{BOARD_GICD_BASE + GICD_ISENABLER(BOARD_IRQ_VTIMER / 32U)} and
 *    @p{(uint32_t) 1U << (BOARD_IRQ_VTIMER % 32U)}.
 *    @llrref{LLRQ_BSP_GIC_INIT_01}
 * 4. Call @p ja_mmio_write32() with the arguments
 *    @p{BOARD_GICD_BASE + GICD_CTLR} and @p 1. @llrref{LLRQ_BSP_GIC_INIT_01}
 * 5. Call @p ja_mmio_write32() with the arguments
 *    @p{BOARD_GICC_BASE + GICC_PMR} and @p{0xff}. @llrref{LLRQ_BSP_GIC_INIT_01}
 * 6. Call @p ja_mmio_write32() with the arguments
 *    @p{BOARD_GICC_BASE + GICC_CTLR} and @p 1. @llrref{LLRQ_BSP_GIC_INIT_01}
 *
 * @calls
 * - ja_mmio_write32()
 * - ja_mmio_write8()
 */
static void gic_init(void)
{
    ja_mmio_write32(BOARD_GICD_BASE + GICD_CTLR, 0);
    ja_mmio_write8(BOARD_GICD_BASE + GICD_IPRIORITYR(BOARD_IRQ_VTIMER), 0xa0U);
    ja_mmio_write32(BOARD_GICD_BASE + GICD_ISENABLER(BOARD_IRQ_VTIMER / 32U),
        (uint32_t) 1U << (BOARD_IRQ_VTIMER % 32U));
    ja_mmio_write32(BOARD_GICD_BASE + GICD_CTLR, 1);

    ja_mmio_write32(BOARD_GICC_BASE + GICC_PMR, 0xff);
    ja_mmio_write32(BOARD_GICC_BASE + GICC_CTLR, 1);
}

/**
 * @funcname timer_clear
 *
 * @description
 * Lets the virtual timer not interrupt until it is set again. This lowers the
 * timer's interrupt line, which must be done before the end of interrupt: under
 * a hypervisor the end of interrupt also ends the physical interrupt, which
 * would come again at once if the line were still high.
 *
 * @globals
 * @table
 * @row{timer_next, uint64_t, The counter value of the next interrupt}
 * @endtable
 *
 * @locals
 * None.
 *
 * @hlr
 * - @hlrid{HLRQ_BSP_TIMER_CLEAR_01}: @p timer_clear() shall lower the interrupt
 *   line of the timer and let no interrupt come until the timer is set again.
 *   @traced_from{SRQ_JET_TIME_004}
 *   @traces_to{LLRQ_BSP_TIMER_CLEAR_01}
 *
 * @llr
 * - @llrid{LLRQ_BSP_TIMER_CLEAR_01}: @p timer_clear() shall set @p timer_next
 *   to @p{TIMER_NEVER} and call @p write_cntv_cval() once with it.
 *   @traced_from{HLRQ_BSP_TIMER_CLEAR_01}
 *
 * @design
 * 1. Set @p timer_next to @p{TIMER_NEVER}. @llrref{LLRQ_BSP_TIMER_CLEAR_01}
 * 2. Call @p write_cntv_cval() with the argument @p timer_next.
 *    @llrref{LLRQ_BSP_TIMER_CLEAR_01}
 *
 * @calls
 * - write_cntv_cval()
 */
static void timer_clear(void)
{
    timer_next = TIMER_NEVER;
    write_cntv_cval(timer_next);
}

/**
 * @funcname timer_init
 *
 * @description
 * Starts the virtual timer, without an interrupt so far (ja_timer_set() sets
 * its time), and takes the boot time from the virtual counter. Keeps user mode
 * from the timers: the processor doesn't say what CNTKCTL_EL1 is after a reset.
 *
 * @globals
 * @table
 * @row{timer_freq, uint64_t, The counter frequency, in ticks per second}
 * @row{timer_start, uint64_t, The counter value at boot}
 * @endtable
 *
 * @locals
 * None.
 *
 * @hlr
 * - @hlrid{HLRQ_BSP_TIMER_INIT_01}: @p timer_init() shall start the system time
 *   at boot, and the virtual timer without an interrupt so far.
 *   @traced_from{SRQ_JET_TIME_004, SRQ_JET_BSP_003}
 *   @traces_to{LLRQ_BSP_TIMER_INIT_01}
 * - @hlrid{HLRQ_BSP_TIMER_INIT_02}: @p timer_init() shall make an access of
 *   user mode to a register of the timers or of their counters an exception.
 *   @traced_from{SRQ_JET_INT_008}
 *   @traces_to{LLRQ_BSP_TIMER_INIT_02}
 *
 * @llr
 * - @llrid{LLRQ_BSP_TIMER_INIT_01}: @p timer_init() shall set @p timer_freq to
 *   the result of @p read_cntfrq() and @p timer_start to the result of
 *   @p read_cntvct(), and then call @p timer_clear() and @p write_cntv_ctl()
 *   with @p{CNTV_CTL_ENABLE}.
 *   @traced_from{HLRQ_BSP_TIMER_INIT_01}
 * - @llrid{LLRQ_BSP_TIMER_INIT_02}: @p timer_init() shall call
 *   @p write_cntkctl() once with 0.
 *   @traced_from{HLRQ_BSP_TIMER_INIT_02}
 *
 * @design
 * 1. Call @p read_cntfrq(), and store the result in @p timer_freq.
 *    @llrref{LLRQ_BSP_TIMER_INIT_01}
 * 2. Call @p read_cntvct(), and store the result in @p timer_start.
 *    @llrref{LLRQ_BSP_TIMER_INIT_01}
 * 3. Call @p write_cntkctl() with the argument @p{0U}.
 *    @llrref{LLRQ_BSP_TIMER_INIT_02}
 * 4. Call @p timer_clear(). @llrref{LLRQ_BSP_TIMER_INIT_01}
 * 5. Call @p write_cntv_ctl() with the argument @p{CNTV_CTL_ENABLE}.
 *    @llrref{LLRQ_BSP_TIMER_INIT_01}
 *
 * @calls
 * - read_cntfrq()
 * - read_cntvct()
 * - write_cntkctl()
 * - timer_clear()
 * - write_cntv_ctl()
 */
static void timer_init(void)
{
    timer_freq = read_cntfrq();
    timer_start = read_cntvct();

    // User mode can use neither the timers nor their counters.
    write_cntkctl(0U);
    timer_clear();
    write_cntv_ctl(CNTV_CTL_ENABLE);
}

/**
 * @funcname ja_bsp_init
 *
 * @description
 * Initializes the board when the kernel starts: the consoles, the calendar
 * time from the RTC, the interrupt controller and the timer.
 *
 * @globals
 * @table
 * @row{base_calendar_time, time_t, The calendar time at boot (PL031)}
 * @endtable
 *
 * @locals
 * None.
 *
 * @hlr
 * - @hlrid{HLRQ_BSP_ARM64_JA_BSP_INIT_01}: @p ja_bsp_init() shall initialize
 *   the board when the kernel starts: the consoles, the calendar time from the
 *   real-time clock, the interrupt controller and the timer.
 *   @traced_from{SRQ_JET_BOOT_002, SRQ_JET_BOOT_003, SRQ_JET_BSP_003,
 *     SRQ_JET_BSP_005}
 *   @traces_to{LLRQ_BSP_ARM64_JA_BSP_INIT_01}
 * - @hlrid{HLRQ_BSP_ARM64_JA_BSP_INIT_02}: @p ja_bsp_init() shall take the
 *   calendar time at the start from the PL031 real-time clock.
 *   @traced_from{SRQ_JET_TIME_006}
 *   @traces_to{LLRQ_BSP_ARM64_JA_BSP_INIT_02}
 *
 * @llr
 * - @llrid{LLRQ_BSP_ARM64_JA_BSP_INIT_01}: @p ja_bsp_init() shall call, in this
 *   order, @p jet_console_init_all(), @p gic_init() and @p timer_init().
 *   @traced_from{HLRQ_BSP_ARM64_JA_BSP_INIT_01}
 * - @llrid{LLRQ_BSP_ARM64_JA_BSP_INIT_02}: @p ja_bsp_init() shall set
 *   @p base_calendar_time to the value read with @p ja_mmio_read32() from
 *   @p{BOARD_RTC_BASE + RTC_DR}, after @p jet_console_init_all() and before
 *   @p gic_init().
 *   @traced_from{HLRQ_BSP_ARM64_JA_BSP_INIT_02}
 *
 * @design
 * 1. Call @p jet_console_init_all(). @llrref{LLRQ_BSP_ARM64_JA_BSP_INIT_01}
 * 2. Set @p base_calendar_time to
 *    @p{(time_t)ja_mmio_read32(BOARD_RTC_BASE + RTC_DR)}.
 *    @llrref{LLRQ_BSP_ARM64_JA_BSP_INIT_02}
 * 3. Call @p gic_init(). @llrref{LLRQ_BSP_ARM64_JA_BSP_INIT_01}
 * 4. Call @p timer_init(). @llrref{LLRQ_BSP_ARM64_JA_BSP_INIT_01}
 *
 * @calls
 * - jet_console_init_all()
 * - ja_mmio_read32()
 * - gic_init()
 * - timer_init()
 */
void ja_bsp_init (void)
{
    jet_console_init_all();

    base_calendar_time = (time_t)ja_mmio_read32(BOARD_RTC_BASE + RTC_DR);

    gic_init();
    timer_init();
}

/**
 * @funcname ja_timer_set
 *
 * @description
 * Lets the virtual timer interrupt once, at a system time, or at once if it has
 * passed. Called with interrupts disabled.
 *
 * @params
 * @table
 * @row{time, pok_time_t, [in] The system time.}
 * @endtable
 *
 * @globals
 * @table
 * @row{timer_freq, uint64_t, The counter frequency, in ticks per second}
 * @row{timer_next, uint64_t, The counter value of the next interrupt}
 * @row{timer_start, uint64_t, The counter value at boot}
 * @endtable
 *
 * @locals
 * @table
 * @row{ns, uint64_t, The system time, unsigned}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_BSP_JA_TIMER_SET_01}: @p ja_timer_set() shall let the timer
 *   interrupt when the system time @p time comes, not before it, or at once if
 *   it has come already.
 *   @traced_from{SRQ_JET_TIME_004, SRQ_JET_BSP_003}
 *   @traces_to{LLRQ_BSP_JA_TIMER_SET_01}
 *
 * @llr
 * - @llrid{LLRQ_BSP_JA_TIMER_SET_01}: @p ja_timer_set() shall set
 *   @p timer_next to @p timer_start plus @p time times @p timer_freq divided by
 *   @p{JET_NS_PER_SEC}, rounded up and computed for the whole seconds and for
 *   the rest of @p time separately, and call @p write_cntv_cval() once with it.
 *   @traced_from{HLRQ_BSP_JA_TIMER_SET_01}
 *
 * @design
 * 1. Set @p ns to @p{(uint64_t) time}. @llrref{LLRQ_BSP_JA_TIMER_SET_01}
 * 2. Set @p timer_next to
 *    @p{timer_start + ((ns / JET_NS_PER_SEC) * timer_freq) + ((((ns %
 *    JET_NS_PER_SEC) * timer_freq) + (JET_NS_PER_SEC - 1U)) / JET_NS_PER_SEC)}.
 *    @llrref{LLRQ_BSP_JA_TIMER_SET_01}
 * 3. Call @p write_cntv_cval() with the argument @p timer_next.
 *    @llrref{LLRQ_BSP_JA_TIMER_SET_01}
 *
 * @calls
 * - write_cntv_cval()
 */
void ja_timer_set(pok_time_t time)
{
    uint64_t ns = (uint64_t) time;

    // Rounded up: the interrupt doesn't come before the time. Split to avoid
    // overflow, as in ja_system_time().
    timer_next = timer_start + ((ns / JET_NS_PER_SEC) * timer_freq)
        + ((((ns % JET_NS_PER_SEC) * timer_freq) + (JET_NS_PER_SEC - 1U))
           / JET_NS_PER_SEC);
    write_cntv_cval(timer_next);
}

/**
 * @funcname ja_bsp_process_irq
 *
 * @description
 * The handler of the IRQ exception: acknowledges the interrupt at the GIC,
 * gives that of the virtual timer to the kernel and reports any other one.
 *
 * @params
 * @table
 * @row{frame, interrupt_frame *, [in] The interrupted context (not used).}
 * @endtable
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{iar, uint32_t, The interrupt acknowledge register value}
 * @row{irq, uint32_t, The interrupt ID}
 * @row{tick, pok_bool_t, Whether the timer condition holds}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_BSP_JA_BSP_PROCESS_IRQ_01}: @p ja_bsp_process_irq() shall
 *   acknowledge an interrupt at the GIC, ignore a spurious one, and report one
 *   that is not of the virtual timer.
 *   @traced_from{SRQ_JET_INT_001, SRQ_JET_INT_006, SRQ_JET_INT_005}
 *   @traces_to{LLRQ_BSP_JA_BSP_PROCESS_IRQ_01, LLRQ_BSP_JA_BSP_PROCESS_IRQ_03,
 *     LLRQ_BSP_JA_BSP_PROCESS_IRQ_04}
 * - @hlrid{HLRQ_BSP_JA_BSP_PROCESS_IRQ_02}: @p ja_bsp_process_irq() shall let
 *   the kernel see each interrupt of the timer once, after the line of the
 *   timer is low.
 *   @traced_from{SRQ_JET_TIME_004}
 *   @traces_to{LLRQ_BSP_JA_BSP_PROCESS_IRQ_02}
 *
 * @llr
 * - @llrid{LLRQ_BSP_JA_BSP_PROCESS_IRQ_01}: If the interrupt ID (the low 10
 *   bits of the value read with @p ja_mmio_read32() from
 *   @p{BOARD_GICC_BASE + GICC_IAR}) is @p{GIC_SPURIOUS} or more,
 *   @p ja_bsp_process_irq() shall return without writing
 *   @p{BOARD_GICC_BASE + GICC_EOIR}.
 *   @traced_from{HLRQ_BSP_JA_BSP_PROCESS_IRQ_01}
 * - @llrid{LLRQ_BSP_JA_BSP_PROCESS_IRQ_02}: If the interrupt ID is
 *   @p{BOARD_IRQ_VTIMER} and @p{CNTV_CTL_ISTATUS} is set in the result of
 *   @p read_cntv_ctl(), @p ja_bsp_process_irq() shall call @p timer_clear(),
 *   then write the value read from @p{GICC_IAR} to
 *   @p{BOARD_GICC_BASE + GICC_EOIR} with @p ja_mmio_write32(), and then call
 *   @p jet_on_tick().
 *   @traced_from{HLRQ_BSP_JA_BSP_PROCESS_IRQ_02}
 * - @llrid{LLRQ_BSP_JA_BSP_PROCESS_IRQ_03}: If the interrupt ID is
 *   @p{BOARD_IRQ_VTIMER} and @p{CNTV_CTL_ISTATUS} is not set in the result of
 *   @p read_cntv_ctl(), @p ja_bsp_process_irq() shall write the value read from
 *   @p{GICC_IAR} to @p{BOARD_GICC_BASE + GICC_EOIR} with @p ja_mmio_write32(),
 *   without calling @p timer_clear() or @p jet_on_tick().
 *   @traced_from{HLRQ_BSP_JA_BSP_PROCESS_IRQ_01}
 * - @llrid{LLRQ_BSP_JA_BSP_PROCESS_IRQ_04}: If the interrupt ID is less than
 *   @p{GIC_SPURIOUS} and is not @p{BOARD_IRQ_VTIMER}, @p ja_bsp_process_irq()
 *   shall write the value read from @p{GICC_IAR} to
 *   @p{BOARD_GICC_BASE + GICC_EOIR} with @p ja_mmio_write32(), and then call
 *   @p printf() once with @p{"Unexpected IRQ %%u\n"} and the interrupt ID.
 *   @traced_from{HLRQ_BSP_JA_BSP_PROCESS_IRQ_01}
 *
 * @design
 * 1. Call @p ja_mmio_read32() with the argument @p{BOARD_GICC_BASE + GICC_IAR},
 *    and store the result in @p iar. @llrref{LLRQ_BSP_JA_BSP_PROCESS_IRQ_01},
 *    @llrref{LLRQ_BSP_JA_BSP_PROCESS_IRQ_02},
 *    @llrref{LLRQ_BSP_JA_BSP_PROCESS_IRQ_03},
 *    @llrref{LLRQ_BSP_JA_BSP_PROCESS_IRQ_04}
 * 2. Set @p irq to @p{iar & 0x3ffU}. @llrref{LLRQ_BSP_JA_BSP_PROCESS_IRQ_01},
 *    @llrref{LLRQ_BSP_JA_BSP_PROCESS_IRQ_02},
 *    @llrref{LLRQ_BSP_JA_BSP_PROCESS_IRQ_03},
 *    @llrref{LLRQ_BSP_JA_BSP_PROCESS_IRQ_04}
 * 3. If @p irq is greater than or equal to @p{GIC_SPURIOUS}:
 *    @llrref{LLRQ_BSP_JA_BSP_PROCESS_IRQ_01}
 *    1. Return.
 * 4. If @p irq is equal to @p{BOARD_IRQ_VTIMER}:
 *    @llrref{LLRQ_BSP_JA_BSP_PROCESS_IRQ_02},
 *    @llrref{LLRQ_BSP_JA_BSP_PROCESS_IRQ_03}
 *    1. Set @p tick to @p{(read_cntv_ctl() & CNTV_CTL_ISTATUS) != 0U}.
 *    2. If @p tick is true: @llrref{LLRQ_BSP_JA_BSP_PROCESS_IRQ_02},
 *       @llrref{LLRQ_BSP_JA_BSP_PROCESS_IRQ_03}
 *       1. Call @p timer_clear(). @llrref{LLRQ_BSP_JA_BSP_PROCESS_IRQ_02}
 *    3. Call @p ja_mmio_write32() with the arguments
 *       @p{BOARD_GICC_BASE + GICC_EOIR} and @p iar.
 *    4. If @p tick is true: @llrref{LLRQ_BSP_JA_BSP_PROCESS_IRQ_02},
 *       @llrref{LLRQ_BSP_JA_BSP_PROCESS_IRQ_03}
 *       1. Call @p jet_on_tick(). @llrref{LLRQ_BSP_JA_BSP_PROCESS_IRQ_02}
 * 5. Otherwise: @llrref{LLRQ_BSP_JA_BSP_PROCESS_IRQ_04}
 *    1. Call @p ja_mmio_write32() with the arguments
 *       @p{BOARD_GICC_BASE + GICC_EOIR} and @p iar.
 *    2. Call @p printf() with the arguments @p{"Unexpected IRQ %%u\n"} and
 *       @p{(unsigned)irq}.
 *
 * @calls
 * - ja_mmio_read32()
 * - read_cntv_ctl()
 * - timer_clear()
 * - ja_mmio_write32()
 * - jet_on_tick()
 * - printf()
 */
void ja_bsp_process_irq(interrupt_frame* frame)
{
    (void) frame;

    uint32_t iar = ja_mmio_read32(BOARD_GICC_BASE + GICC_IAR);
    uint32_t irq = iar & 0x3ffU;

    if (irq >= GIC_SPURIOUS) {
        return;
    }

    if (irq == BOARD_IRQ_VTIMER) {
        /*
         * A tick only if the timer condition holds: an interrupt for a
         * compare value that was already moved on is spurious.
         */
        pok_bool_t tick = (read_cntv_ctl() & CNTV_CTL_ISTATUS) != 0U;

        if (tick) {
            timer_clear();
        }
        // End of interrupt before jet_on_tick(), which may switch context.
        ja_mmio_write32(BOARD_GICC_BASE + GICC_EOIR, iar);
        if (tick) {
            jet_on_tick();
        }
    } else {
        ja_mmio_write32(BOARD_GICC_BASE + GICC_EOIR, iar);
        (void) printf("Unexpected IRQ %u\n", (unsigned)irq);
    }
}

/**
 * @funcname ja_system_time
 *
 * @description
 * Returns the system time: the time since boot, from the virtual counter.
 * While the GDB server holds the system, the time stays where it stopped.
 *
 * @return The time since boot, in nanoseconds.
 *
 * @globals
 * @table
 * @row{counter_stopped_at, uint64_t, The counter when the system stopped}
 * @row{time_stopped, pok_bool_t, TRUE while the GDB server holds the system}
 * @row{timer_freq, uint64_t, The counter frequency, in ticks per second}
 * @row{timer_start, uint64_t, The counter at boot (moved by stopped time)}
 * @endtable
 *
 * @locals
 * @table
 * @row{now, uint64_t, The current counter value}
 * @row{ticks, uint64_t, The counter ticks since boot}
 * @row{ns, uint64_t, The time since boot, in nanoseconds}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_BSP_JA_SYSTEM_TIME_01}: @p ja_system_time() shall give the
 *   system time in nanoseconds since the start, from the virtual counter.
 *   @traced_from{SRQ_JET_TIME_001}
 *   @traces_to{LLRQ_BSP_JA_SYSTEM_TIME_01}
 * - @hlrid{HLRQ_BSP_JA_SYSTEM_TIME_02}: @p ja_system_time() shall keep the
 *   system time where it stopped while the debugger holds the module.
 *   @traced_from{SRQ_JET_DBG_013}
 *   @traces_to{LLRQ_BSP_JA_SYSTEM_TIME_02}
 *
 * @llr
 * - @llrid{LLRQ_BSP_JA_SYSTEM_TIME_01}: If @p time_stopped is false,
 *   @p ja_system_time() shall return the nanoseconds of the result of
 *   @p read_cntvct() minus @p{timer_start}: these ticks divided by
 *   @p timer_freq, times 1000000000, plus the remainder of that division times
 *   1000000000 divided by @p timer_freq.
 *   @traced_from{HLRQ_BSP_JA_SYSTEM_TIME_01}
 * - @llrid{LLRQ_BSP_JA_SYSTEM_TIME_02}: If @p time_stopped is true,
 *   @p ja_system_time() shall return the nanoseconds, computed in the same way,
 *   of @p counter_stopped_at minus @p timer_start.
 *   @traced_from{HLRQ_BSP_JA_SYSTEM_TIME_02}
 *
 * @design
 * 1. Call @p read_cntvct(), and store the result in @p now.
 *    @llrref{LLRQ_BSP_JA_SYSTEM_TIME_01}, @llrref{LLRQ_BSP_JA_SYSTEM_TIME_02}
 * 2. If @p time_stopped is true: @llrref{LLRQ_BSP_JA_SYSTEM_TIME_01},
 *    @llrref{LLRQ_BSP_JA_SYSTEM_TIME_02}
 *    1. Set @p now to @p counter_stopped_at.
 *       @llrref{LLRQ_BSP_JA_SYSTEM_TIME_02}
 * 3. Set @p ticks to @p{now - timer_start}.
 *    @llrref{LLRQ_BSP_JA_SYSTEM_TIME_01}, @llrref{LLRQ_BSP_JA_SYSTEM_TIME_02}
 * 4. Set @p ns to
 *    @p{((ticks / timer_freq) * 1000000000ULL) + (((ticks % timer_freq) *}
 *    @p{1000000000ULL) / timer_freq)}. @llrref{LLRQ_BSP_JA_SYSTEM_TIME_01},
 *    @llrref{LLRQ_BSP_JA_SYSTEM_TIME_02}
 * 5. Return @p{(pok_time_t) ns}. @llrref{LLRQ_BSP_JA_SYSTEM_TIME_01},
 *    @llrref{LLRQ_BSP_JA_SYSTEM_TIME_02}
 *
 * @calls
 * - read_cntvct()
 */
pok_time_t ja_system_time(void)
{
    uint64_t now = read_cntvct();
#ifdef POK_NEEDS_GDB
    if (time_stopped) {
        now = counter_stopped_at;
    }
#endif /* POK_NEEDS_GDB */
    uint64_t ticks = now - timer_start;

    // Split to avoid overflow: (ticks % freq) * 1e9 < freq * 1e9.
    uint64_t ns = ((ticks / timer_freq) * 1000000000ULL)
        + (((ticks % timer_freq) * 1000000000ULL) / timer_freq);

    return (pok_time_t) ns;
}

/**
 * @funcname ja_boot_calendar_time
 *
 * @description
 * Returns the calendar time at boot: the time of the PL031 RTC, read by
 * ja_bsp_init().
 *
 * @return The calendar time at boot, in seconds since the Epoch.
 *
 * @globals
 * @table
 * @row{base_calendar_time, time_t, The calendar time at boot (PL031)}
 * @endtable
 *
 * @locals
 * None.
 *
 * @hlr
 * - @hlrid{HLRQ_BSP_JA_BOOT_CALENDAR_TIME_01}: @p ja_boot_calendar_time()
 *   shall give the calendar time at boot, in seconds since the Epoch: the time
 *   of the real-time clock at the start of the module.
 *   @traced_from{SRQ_JET_TIME_006}
 *   @traces_to{LLRQ_BSP_JA_BOOT_CALENDAR_TIME_01}
 *
 * @llr
 * - @llrid{LLRQ_BSP_JA_BOOT_CALENDAR_TIME_01}: @p ja_boot_calendar_time() shall
 *   return @p{base_calendar_time}.
 *   @traced_from{HLRQ_BSP_JA_BOOT_CALENDAR_TIME_01}
 *
 * @design
 * 1. Return @p{base_calendar_time}. @llrref{LLRQ_BSP_JA_BOOT_CALENDAR_TIME_01}
 *
 * @calls
 * None.
 */
time_t ja_boot_calendar_time(void)
{
   return base_calendar_time;
}

#ifdef POK_NEEDS_GDB
/**
 * @funcname ja_system_time_stop
 *
 * @description
 * Stops the system time while the GDB server holds the system.
 *
 * @globals
 * @table
 * @row{counter_stopped_at, uint64_t, The counter when the system stopped}
 * @row{time_stopped, pok_bool_t, TRUE while the GDB server holds the system}
 * @row{timer_freq, uint64_t, The counter frequency (0 before the timer starts)}
 * @endtable
 *
 * @locals
 * None.
 *
 * @hlr
 * - @hlrid{HLRQ_BSP_JA_SYSTEM_TIME_STOP_01}: @p ja_system_time_stop() shall
 *   stop the system time while the debugger holds the module.
 *   @traced_from{SRQ_JET_DBG_013}
 *   @traces_to{LLRQ_BSP_JA_SYSTEM_TIME_STOP_01}
 *
 * @llr
 * - @llrid{LLRQ_BSP_JA_SYSTEM_TIME_STOP_01}: If and only if @p timer_freq is
 *   not 0 and @p time_stopped is false, @p ja_system_time_stop() shall set
 *   @p counter_stopped_at to the result of @p read_cntvct() and @p time_stopped
 *   to @p{TRUE}.
 *   @traced_from{HLRQ_BSP_JA_SYSTEM_TIME_STOP_01}
 *
 * @design
 * 1. If @p timer_freq is not equal to @p{0U} and @p time_stopped is false:
 *    @llrref{LLRQ_BSP_JA_SYSTEM_TIME_STOP_01}
 *    1. Call @p read_cntvct(), and store the result in @p counter_stopped_at.
 *    2. Set @p time_stopped to @p{TRUE}.
 *
 * @calls
 * - read_cntvct()
 */
void ja_system_time_stop(void)
{
    if ((timer_freq != 0U) && !time_stopped)
    {
        counter_stopped_at = read_cntvct();
        time_stopped = TRUE;
    }
}

/**
 * @funcname ja_system_time_resume
 *
 * @description
 * Resumes the system time when the GDB server lets the system go on: the
 * time spent stopped doesn't count, and an interrupt of the timer that came
 * meanwhile is no longer due.
 *
 * @globals
 * @table
 * @row{counter_stopped_at, uint64_t, The counter when the system stopped}
 * @row{time_stopped, pok_bool_t, TRUE while the GDB server holds the system}
 * @row{timer_next, uint64_t, The counter value of the next interrupt}
 * @row{timer_start, uint64_t, The counter at boot (moved by stopped time)}
 * @endtable
 *
 * @locals
 * @table
 * @row{stopped, uint64_t, The counter ticks spent stopped}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_BSP_JA_SYSTEM_TIME_RESUME_01}: @p ja_system_time_resume() shall
 *   resume the system time when the debugger lets the module go on, without
 *   counting the time stopped, an interrupt of the timer that came meanwhile
 *   being no longer due.
 *   @traced_from{SRQ_JET_DBG_013}
 *   @traces_to{LLRQ_BSP_JA_SYSTEM_TIME_RESUME_01,
 *     LLRQ_BSP_JA_SYSTEM_TIME_RESUME_02}
 *
 * @llr
 * - @llrid{LLRQ_BSP_JA_SYSTEM_TIME_RESUME_01}: If and only if @p time_stopped
 *   is true, @p ja_system_time_resume() shall add the result of
 *   @p read_cntvct() minus @p counter_stopped_at to @p timer_start, and set
 *   @p time_stopped to @p{FALSE}.
 *   @traced_from{HLRQ_BSP_JA_SYSTEM_TIME_RESUME_01}
 * - @llrid{LLRQ_BSP_JA_SYSTEM_TIME_RESUME_02}: If and only if @p time_stopped
 *   is true and @p timer_next is not @p{TIMER_NEVER},
 *   @p ja_system_time_resume() shall add the same value to @p timer_next and
 *   call @p write_cntv_cval() once with the new @p timer_next.
 *   @traced_from{HLRQ_BSP_JA_SYSTEM_TIME_RESUME_01}
 *
 * @design
 * 1. If @p time_stopped is true: @llrref{LLRQ_BSP_JA_SYSTEM_TIME_RESUME_01},
 *    @llrref{LLRQ_BSP_JA_SYSTEM_TIME_RESUME_02}
 *    1. Set @p stopped to @p{read_cntvct() - counter_stopped_at}.
 *    2. Add @p stopped to @p timer_start.
 *       @llrref{LLRQ_BSP_JA_SYSTEM_TIME_RESUME_01}
 *    3. If @p timer_next is not equal to @p{TIMER_NEVER}:
 *       @llrref{LLRQ_BSP_JA_SYSTEM_TIME_RESUME_02}
 *       1. Add @p stopped to @p timer_next.
 *       2. Call @p write_cntv_cval() with the argument @p timer_next.
 *    4. Set @p time_stopped to @p{FALSE}.
 *       @llrref{LLRQ_BSP_JA_SYSTEM_TIME_RESUME_01}
 *
 * @calls
 * - read_cntvct()
 * - write_cntv_cval()
 */
void ja_system_time_resume(void)
{
    if (time_stopped)
    {
        uint64_t stopped = read_cntvct() - counter_stopped_at;

        timer_start += stopped;
        if (timer_next != TIMER_NEVER)
        {
            // An interrupt which has come meanwhile is no longer due.
            timer_next += stopped;
            write_cntv_cval(timer_next);
        }
        time_stopped = FALSE;
    }
}
#endif /* POK_NEEDS_GDB */

/**
 * @funcname ja_bsp_reset
 *
 * @description
 * Resets the board through PSCI SYSTEM_RESET: with smc if the kernel was
 * entered at EL2, with hvc otherwise. If PSCI isn't available, waits for
 * interrupts forever.
 *
 * @globals
 * @table
 * @row{ja_boot_from_el2, char, Non-zero if the kernel was entered at EL2}
 * @endtable
 *
 * @locals
 * None.
 *
 * @hlr
 * - @hlrid{HLRQ_BSP_JA_BSP_RESET_01}: @p ja_bsp_reset() shall reset the module
 *   through PSCI, and wait for interrupts for ever if that does not reset it.
 *   @traced_from{SRQ_JET_BSP_003}
 *   @traces_to{LLRQ_BSP_JA_BSP_RESET_01, LLRQ_BSP_JA_BSP_RESET_02,
 *     LLRQ_BSP_JA_BSP_RESET_03}
 *
 * @llr
 * - @llrid{LLRQ_BSP_JA_BSP_RESET_01}: If @p ja_boot_from_el2 is not @p{'\0'},
 *   @p ja_bsp_reset() shall call @p psci_call_smc() once with
 *   @p{PSCI_SYSTEM_RESET}.
 *   @traced_from{HLRQ_BSP_JA_BSP_RESET_01}
 * - @llrid{LLRQ_BSP_JA_BSP_RESET_02}: If @p ja_boot_from_el2 is @p{'\0'},
 *   @p ja_bsp_reset() shall call @p psci_call_hvc() once with
 *   @p{PSCI_SYSTEM_RESET}.
 *   @traced_from{HLRQ_BSP_JA_BSP_RESET_01}
 * - @llrid{LLRQ_BSP_JA_BSP_RESET_03}: @p ja_bsp_reset() shall then call
 *   @p wait_for_interrupt() again and again, without returning.
 *   @traced_from{HLRQ_BSP_JA_BSP_RESET_01}
 *
 * @design
 * 1. If @p ja_boot_from_el2 is not equal to @p{'\0'}:
 *    @llrref{LLRQ_BSP_JA_BSP_RESET_01}
 *    1. Call @p psci_call_smc() with the argument @p{PSCI_SYSTEM_RESET}.
 * 2. Otherwise: @llrref{LLRQ_BSP_JA_BSP_RESET_02}
 *    1. Call @p psci_call_hvc() with the argument @p{PSCI_SYSTEM_RESET}.
 * 3. While @p true is true: @llrref{LLRQ_BSP_JA_BSP_RESET_03}
 *    1. Call @p wait_for_interrupt().
 *
 * @calls
 * - psci_call_smc()
 * - psci_call_hvc()
 * - wait_for_interrupt()
 */
void ja_bsp_reset(void)
{
    if (ja_boot_from_el2 != '\0') {
        psci_call_smc(PSCI_SYSTEM_RESET);
    } else {
        psci_call_hvc(PSCI_SYSTEM_RESET);
    }

    // PSCI isn't available.
    while (true) {
        wait_for_interrupt();
    }
}
