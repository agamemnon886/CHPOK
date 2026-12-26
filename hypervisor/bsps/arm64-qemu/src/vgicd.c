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
 * Modified by Kirill Brazhnikov, 2026-11-08: Doxygen headers for the file and
 * its functions.
 *
 * Modified by Kirill Brazhnikov, 2026-11-14: the macros, types and declarations
 * are in arch/internal.h, documented there.
 *
 * Modified by Kirill Brazhnikov, 2026-11-15: moved from
 * hypervisor/arch/arm64/vgicd.c (the code of the board, its devices and the
 * virtual devices of the VMs is in hypervisor/bsps); memset() of the library
 * shared with the kernel replaces hv_memset().
 *
 * Modified by Kirill Brazhnikov, 2026-11-16: high and low level requirements of
 * the functions, traced to the system requirements (docs/SRQs), and the steps
 * of their design linked to the LLRs.
 *
 * Modified by Kirill Brazhnikov, 2026-11-17: the low level requirements
 * name the register and range helpers that the functions call; the high
 * level requirements trace to the system requirements split into
 * requirements of one "shall" each.
 *
 * Modified by Kirill Brazhnikov, 2026-11-19: the requirements name their
 * parents after Traced From: (it was Traces to:), and each HLR lists its LLRs
 * after Traces To:; the identifiers of the HLRs and LLRs start with HLRQ_ and
 * LLRQ_.
 *
 * Modified by Kirill Brazhnikov, 2026-12-02: each high level requirement
 * states one outcome that a caller sees, with every value that the function
 * returns and every error that it reports for it (yes and no answers have one
 * each); the outcomes that had no HLR have one now.
 *
 * Modified by Kirill Brazhnikov, 2026-12-05: the Doxygen comments are written
 * with the commands of misc/docs/Doxyfile.common (README.md, "Commands"):
 * code as @p, the tables as @table and @row (@params_macro and @d for
 * macros), the trace lists as @traced_from and @traces_to, the names in
 * @funcname, @typename, @macroname and @calls without backticks.
 *
 * Modified by Kirill Brazhnikov, 2026-12-24: if and else instead of the
 * conditional operator; vgicd_access() names the size and the bytes of a
 * register (GICD_WORD_SIZE, GICD_BYTE_MASK).
 */

/**
 * @file
 * The GICv2 distributor of a VM (guest-physical 0x08000000), emulated: each
 * access exits (mmio.c). The VM has one CPU and interrupts 0-31 (TYPER:
 * ITLinesNumber 0, CPUNumber 0); of these only the virtual timer (27) ever
 * comes (gic.c).
 *
 * - CTLR: read/write (EnableGrp0).
 * - TYPER, IIDR: read only (IIDR: the host's).
 * - ISENABLER0, ICENABLER0: the PPIs' enables; SGIs are always enabled.
 * - IPRIORITYR0-7: byte or word accesses (bits 7:3 kept).
 * - ITARGETSR0-7: read only, CPU 0.
 * - ICFGR0: read only, SGIs edge-triggered. ICFGR1: stored.
 * - IGROUPR0, ISPENDR0, ICPENDR0, ISACTIVER0, ICACTIVER0, SGIR, CPENDSGIRn,
 *   SPENDSGIRn and the ID registers: read as 0, writes ignored.
 *
 * Any other register reads as 0 and ignores writes, and is reported.
 */

#include <arch/internal.h>

/**
 * @funcname vgicd_reset
 *
 * @description
 * Resets the distributor of a VM as at power-on: off, interrupts disabled,
 * priority 0.
 *
 * @params
 * @table
 * @row{gicd, hv_vgicd_t *, [out] The emulated distributor.}
 * @endtable
 *
 * @globals
 * None.
 *
 * @locals
 * None.
 *
 * @hlr
 * - @hlrid{HLRQ_VGICD_VGICD_RESET_01}: @p vgicd_reset() shall reset the
 *   emulated distributor of a VM as at power-on: off, interrupts disabled,
 *   priorities 0.
 *   @traced_from{SRQ_HV_INT_003, SRQ_HV_VM_004}
 *   @traces_to{LLRQ_VGICD_VGICD_RESET_01}
 *
 * @llr
 * - @llrid{LLRQ_VGICD_VGICD_RESET_01}: @p vgicd_reset() shall set every byte of
 *   the distributor @p gicd to 0 with @p memset().
 *   @traced_from{HLRQ_VGICD_VGICD_RESET_01}
 *
 * @design
 * 1. Call @p memset() with the arguments @p gicd, @p 0 and @p{sizeof(*gicd)}.
 *    @llrref{LLRQ_VGICD_VGICD_RESET_01}
 *
 * @calls
 * - memset()
 */
void vgicd_reset(hv_vgicd_t *gicd)
{
    (void) memset(gicd, 0, sizeof(*gicd));
}

/**
 * @funcname vgicd_timer_enabled
 *
 * @description
 * Tells whether the guest lets the timer interrupt through: its distributor is
 * on and interrupt 27 enabled.
 *
 * @params
 * @table
 * @row{gicd, const hv_vgicd_t *, [in] The emulated distributor.}
 * @endtable
 *
 * @return true if the timer interrupt may come.
 *
 * @globals
 * None.
 *
 * @locals
 * None.
 *
 * @hlr
 * - @hlrid{HLRQ_VGICD_VGICD_TIMER_ENABLED_01}: If the guest lets the interrupt
 *   of its timer through (its distributor on and interrupt 27 enabled),
 *   @p vgicd_timer_enabled() shall return true.
 *   @traced_from{SRQ_HV_INT_004, SRQ_HV_INT_009}
 *   @traces_to{LLRQ_VGICD_VGICD_TIMER_ENABLED_01}
 * - @hlrid{HLRQ_VGICD_VGICD_TIMER_ENABLED_02}: If the distributor of the guest
 *   is off or interrupt 27 is not enabled, @p vgicd_timer_enabled() shall
 *   return false.
 *   @traced_from{SRQ_HV_INT_004, SRQ_HV_INT_009}
 *   @traces_to{LLRQ_VGICD_VGICD_TIMER_ENABLED_02}
 *
 * @llr
 * - @llrid{LLRQ_VGICD_VGICD_TIMER_ENABLED_01}: If @p enabled of the distributor
 *   is true and bit @p{HV_IRQ_VTIMER} of @p enable is set,
 *   @p vgicd_timer_enabled() shall return true.
 *   @traced_from{HLRQ_VGICD_VGICD_TIMER_ENABLED_01}
 * - @llrid{LLRQ_VGICD_VGICD_TIMER_ENABLED_02}: If @p enabled of the distributor
 *   is false, or bit @p{HV_IRQ_VTIMER} of @p enable is not set,
 *   @p vgicd_timer_enabled() shall return false.
 *   @traced_from{HLRQ_VGICD_VGICD_TIMER_ENABLED_02}
 *
 * @design
 * 1. Return
 *    @p{gicd->enabled && ((gicd->enable & ((uint32_t) 1U << HV_IRQ_VTIMER)) !=}
 *    @p{0U)}. @llrref{LLRQ_VGICD_VGICD_TIMER_ENABLED_01},
 *    @llrref{LLRQ_VGICD_VGICD_TIMER_ENABLED_02}
 *
 * @calls
 * None.
 */
bool vgicd_timer_enabled(const hv_vgicd_t *gicd)
{
    return gicd->enabled
           && ((gicd->enable & ((uint32_t) 1U << HV_IRQ_VTIMER)) != 0U);
}

/**
 * @funcname vgicd_timer_priority
 *
 * @description
 * Returns the guest's priority of the timer interrupt.
 *
 * @params
 * @table
 * @row{gicd, const hv_vgicd_t *, [in] The emulated distributor.}
 * @endtable
 *
 * @return The priority of interrupt 27.
 *
 * @globals
 * None.
 *
 * @locals
 * None.
 *
 * @hlr
 * - @hlrid{HLRQ_VGICD_VGICD_TIMER_PRIORITY_01}: @p vgicd_timer_priority() shall
 *   give the priority that the guest gave the interrupt of its timer.
 *   @traced_from{SRQ_HV_INT_004}
 *   @traces_to{LLRQ_VGICD_VGICD_TIMER_PRIORITY_01}
 *
 * @llr
 * - @llrid{LLRQ_VGICD_VGICD_TIMER_PRIORITY_01}: @p vgicd_timer_priority() shall
 *   return the priority of @p{HV_IRQ_VTIMER}.
 *   @traced_from{HLRQ_VGICD_VGICD_TIMER_PRIORITY_01}
 *
 * @design
 * 1. Return @p{gicd->priority[HV_IRQ_VTIMER]}.
 *    @llrref{LLRQ_VGICD_VGICD_TIMER_PRIORITY_01}
 *
 * @calls
 * None.
 */
uint8_t vgicd_timer_priority(const hv_vgicd_t *gicd)
{
    return gicd->priority[HV_IRQ_VTIMER];
}

/**
 * @funcname in
 *
 * @description
 * Tells whether an offset is in a range.
 *
 * @params
 * @table
 * @row{offset, uint32_t, [in] The offset.}
 * @row{first, uint32_t, [in] The start of the range.}
 * @row{end, uint32_t, [in] The end of the range (excluded).}
 * @endtable
 *
 * @return true if first <= offset < end.
 *
 * @globals
 * None.
 *
 * @locals
 * None.
 *
 * @hlr
 * - @hlrid{HLRQ_VGICD_IN_01}: If @p offset is from @p first to below @p end,
 *   @p in() shall return true.
 *   @traced_from{SRQ_HV_INT_003}
 *   @traces_to{LLRQ_VGICD_IN_01}
 * - @hlrid{HLRQ_VGICD_IN_02}: If @p offset is below @p first or not below
 *   @p end, @p in() shall return false.
 *   @traced_from{SRQ_HV_INT_003}
 *   @traces_to{LLRQ_VGICD_IN_02}
 *
 * @llr
 * - @llrid{LLRQ_VGICD_IN_01}: If @p offset is @p first or more and is less than
 *   @p end, @p in() shall return true.
 *   @traced_from{HLRQ_VGICD_IN_01}
 * - @llrid{LLRQ_VGICD_IN_02}: If @p offset is less than @p first, or is @p end
 *   or more, @p in() shall return false.
 *   @traced_from{HLRQ_VGICD_IN_02}
 *
 * @design
 * 1. Return @p{(offset >= first) && (offset < end)}. @llrref{LLRQ_VGICD_IN_01},
 *    @llrref{LLRQ_VGICD_IN_02}
 *
 * @calls
 * None.
 */
static bool in(uint32_t offset, uint32_t first, uint32_t end)
{
    return (offset >= first) && (offset < end);
}

/**
 * @funcname priority_word
 *
 * @description
 * Returns a word of the priority registers: four priorities, little-endian.
 *
 * @params
 * @table
 * @row{gicd, const hv_vgicd_t *, [in] The emulated distributor.}
 * @row{first, uint32_t, [in] The first interrupt of the word.}
 * @endtable
 *
 * @return The word.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{value, uint32_t, The word}
 * @row{i, uint32_t, The byte of the word}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_VGICD_PRIORITY_WORD_01}: @p priority_word() shall give a word
 *   of the priority registers: four priorities, the first in the low byte.
 *   @traced_from{SRQ_HV_INT_003}
 *   @traces_to{LLRQ_VGICD_PRIORITY_WORD_01}
 *
 * @llr
 * - @llrid{LLRQ_VGICD_PRIORITY_WORD_01}: @p priority_word() shall return the
 *   32-bit value whose byte @p i, for @p i from 0 to 3, is
 *   @p{priority[first + i]} of the distributor, byte 0 being the low byte.
 *   @traced_from{HLRQ_VGICD_PRIORITY_WORD_01}
 *
 * @design
 * 1. Set @p value to @p{0U}. @llrref{LLRQ_VGICD_PRIORITY_WORD_01}
 * 2. Set @p i to @p{0U}; then while @p i is less than @p{4U}, repeat (after
 *    each pass: increment @p i): @llrref{LLRQ_VGICD_PRIORITY_WORD_01}
 *    1. Set the bits @p{(uint32_t) gicd->priority[first + i] << (8U * i)} in
 *       @p value.
 * 3. Return @p value. @llrref{LLRQ_VGICD_PRIORITY_WORD_01}
 *
 * @calls
 * None.
 */
static uint32_t priority_word(const hv_vgicd_t *gicd, uint32_t first)
{
    uint32_t value = 0U;

    for (uint32_t i = 0U; i < 4U; i++) {
        value |= (uint32_t) gicd->priority[first + i] << (8U * i);
    }
    return value;
}

/**
 * @funcname read_word
 *
 * @description
 * Reads a 32-bit register of the emulated distributor.
 *
 * @params
 * @table
 * @row{gicd, const hv_vgicd_t *, [in] The emulated distributor.}
 * @row{offset, uint32_t, [in] The register offset.}
 * @row{value, uint32_t *, [out] Where the value is stored.}
 * @endtable
 *
 * @return false if the register isn't emulated (it reads as 0).
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{known, bool, Whether the register is emulated}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_VGICD_READ_WORD_01}: If @p offset is a register of the emulated
 *   distributor that holds a value (the control, the type, the identification,
 *   the enables, the priorities, the targets or the configuration),
 *   @p read_word() shall store its value at @p value and return true.
 *   @traced_from{SRQ_HV_INT_003}
 *   @traces_to{LLRQ_VGICD_READ_WORD_01, LLRQ_VGICD_READ_WORD_02,
 *     LLRQ_VGICD_READ_WORD_03, LLRQ_VGICD_READ_WORD_04,
 *     LLRQ_VGICD_READ_WORD_05, LLRQ_VGICD_READ_WORD_06,
 *     LLRQ_VGICD_READ_WORD_07, LLRQ_VGICD_READ_WORD_08,
 *     LLRQ_VGICD_READ_WORD_10, LLRQ_VGICD_READ_WORD_12}
 * - @hlrid{HLRQ_VGICD_READ_WORD_02}: If @p offset is a register of the emulated
 *   distributor that reads as zero (the groups, the pending and active bits,
 *   the pending software interrupts), @p read_word() shall store 0 at @p value
 *   and return true.
 *   @traced_from{SRQ_HV_INT_003}
 *   @traces_to{LLRQ_VGICD_READ_WORD_09, LLRQ_VGICD_READ_WORD_10}
 * - @hlrid{HLRQ_VGICD_READ_WORD_03}: If @p offset is not a register of the
 *   emulated distributor, @p read_word() shall store 0 at @p value and return
 *   false.
 *   @traced_from{SRQ_HV_INT_003}
 *   @traces_to{LLRQ_VGICD_READ_WORD_09, LLRQ_VGICD_READ_WORD_11}
 *
 * @llr
 * - @llrid{LLRQ_VGICD_READ_WORD_01}: If @p offset is @p{GICD_CTLR} and
 *   @p enabled of the distributor is true, @p read_word() shall store
 *   @p{GICD_CTLR_ENABLE} at @p value.
 *   @traced_from{HLRQ_VGICD_READ_WORD_01}
 * - @llrid{LLRQ_VGICD_READ_WORD_02}: If @p offset is @p{GICD_TYPER},
 *   @p read_word() shall store 0 at @p value.
 *   @traced_from{HLRQ_VGICD_READ_WORD_01}
 * - @llrid{LLRQ_VGICD_READ_WORD_03}: If @p offset is @p{GICD_IIDR},
 *   @p read_word() shall store the result of @p gic_host_iidr() at @p value.
 *   @traced_from{HLRQ_VGICD_READ_WORD_01}
 * - @llrid{LLRQ_VGICD_READ_WORD_04}: If @p offset is @p{GICD_ISENABLER0} or
 *   @p{GICD_ICENABLER0}, @p read_word() shall store @p enable of the
 *   distributor with the bits @p{SGIS} set at @p value.
 *   @traced_from{HLRQ_VGICD_READ_WORD_01}
 * - @llrid{LLRQ_VGICD_READ_WORD_05}: If @p offset is from @p{GICD_IPRIORITYR0}
 *   to below @p{GICD_IPRIORITYR_END} (@p in()), @p read_word() shall store the
 *   result of @p priority_word() for the distributor and @p offset minus
 *   @p{GICD_IPRIORITYR0} at @p value.
 *   @traced_from{HLRQ_VGICD_READ_WORD_01}
 * - @llrid{LLRQ_VGICD_READ_WORD_06}: If @p offset is from @p{GICD_ITARGETSR0}
 *   to below @p{GICD_ITARGETSR_END}, @p read_word() shall store
 *   @p{TARGETS_CPU0} at @p value.
 *   @traced_from{HLRQ_VGICD_READ_WORD_01}
 * - @llrid{LLRQ_VGICD_READ_WORD_07}: If @p offset is @p{GICD_ICFGR0},
 *   @p read_word() shall store @p{ICFGR0_SGIS} at @p value.
 *   @traced_from{HLRQ_VGICD_READ_WORD_01}
 * - @llrid{LLRQ_VGICD_READ_WORD_08}: If @p offset is @p{GICD_ICFGR1},
 *   @p read_word() shall store @p config_ppi of the distributor at @p value.
 *   @traced_from{HLRQ_VGICD_READ_WORD_01}
 * - @llrid{LLRQ_VGICD_READ_WORD_09}: If @p offset is none of @p{GICD_CTLR},
 *   @p{GICD_TYPER}, @p{GICD_IIDR}, @p{GICD_ISENABLER0}, @p{GICD_ICENABLER0},
 *   @p{GICD_ICFGR0} and @p{GICD_ICFGR1}, and is neither from
 *   @p{GICD_IPRIORITYR0} to below @p{GICD_IPRIORITYR_END} nor from
 *   @p{GICD_ITARGETSR0} to below @p{GICD_ITARGETSR_END}, @p read_word() shall
 *   store 0 at @p value.
 *   @traced_from{HLRQ_VGICD_READ_WORD_02, HLRQ_VGICD_READ_WORD_03}
 * - @llrid{LLRQ_VGICD_READ_WORD_10}: If @p offset is @p{GICD_CTLR},
 *   @p{GICD_TYPER}, @p{GICD_IIDR}, @p{GICD_ISENABLER0}, @p{GICD_ICENABLER0},
 *   @p{GICD_ICFGR0}, @p{GICD_ICFGR1}, @p{GICD_IGROUPR0}, @p{GICD_ISPENDR0},
 *   @p{GICD_ICPENDR0}, @p{GICD_ISACTIVER0} or @p{GICD_ICACTIVER0}, or is from
 *   @p{GICD_IPRIORITYR0} to below @p{GICD_IPRIORITYR_END}, from
 *   @p{GICD_ITARGETSR0} to below @p{GICD_ITARGETSR_END}, from
 *   @p{GICD_SGI_PEND_FIRST} to below @p{GICD_SGI_PEND_END} or from
 *   @p{GICD_ID_FIRST} to below @p{GICD_ID_END}, @p read_word() shall return
 *   true.
 *   @traced_from{HLRQ_VGICD_READ_WORD_01, HLRQ_VGICD_READ_WORD_02}
 * - @llrid{LLRQ_VGICD_READ_WORD_11}: If @p offset is none of @p{GICD_CTLR},
 *   @p{GICD_TYPER}, @p{GICD_IIDR}, @p{GICD_ISENABLER0}, @p{GICD_ICENABLER0},
 *   @p{GICD_ICFGR0}, @p{GICD_ICFGR1}, @p{GICD_IGROUPR0}, @p{GICD_ISPENDR0},
 *   @p{GICD_ICPENDR0}, @p{GICD_ISACTIVER0} and @p{GICD_ICACTIVER0}, and is in
 *   none of the ranges from @p{GICD_IPRIORITYR0} to below
 *   @p{GICD_IPRIORITYR_END}, from @p{GICD_ITARGETSR0} to below
 *   @p{GICD_ITARGETSR_END}, from @p{GICD_SGI_PEND_FIRST} to below
 *   @p{GICD_SGI_PEND_END} and from @p{GICD_ID_FIRST} to below @p{GICD_ID_END},
 *   @p read_word() shall return false.
 *   @traced_from{HLRQ_VGICD_READ_WORD_03}
 * - @llrid{LLRQ_VGICD_READ_WORD_12}: If @p offset is @p{GICD_CTLR} and
 *   @p enabled of the distributor is false, @p read_word() shall store 0 at
 *   @p value.
 *   @traced_from{HLRQ_VGICD_READ_WORD_01}
 *
 * @design
 * 1. Set @p known to @p true. @llrref{LLRQ_VGICD_READ_WORD_10}
 * 2. If @p offset is equal to @p{GICD_CTLR}: @llrref{LLRQ_VGICD_READ_WORD_01},
 *    @llrref{LLRQ_VGICD_READ_WORD_12}
 *    1. If @p{gicd->enabled} is true: @llrref{LLRQ_VGICD_READ_WORD_01}
 *       1. Set @p{*value} to @p{GICD_CTLR_ENABLE}.
 *    2. Otherwise: @llrref{LLRQ_VGICD_READ_WORD_12}
 *       1. Set @p{*value} to @p{0U}.
 * 3. Otherwise, if @p offset is equal to @p{GICD_TYPER}:
 *    @llrref{LLRQ_VGICD_READ_WORD_02}
 *    1. Set @p{*value} to @p{0U}.
 * 4. Otherwise, if @p offset is equal to @p{GICD_IIDR}:
 *    @llrref{LLRQ_VGICD_READ_WORD_03}
 *    1. Call @p gic_host_iidr(), and store the result in @p{*value}.
 * 5. Otherwise, if @p offset is equal to @p{GICD_ISENABLER0} or @p offset is
 *    equal to @p{GICD_ICENABLER0}: @llrref{LLRQ_VGICD_READ_WORD_04}
 *    1. Set @p{*value} to @p{gicd->enable | SGIS}.
 * 6. Otherwise, if @p{in(offset, GICD_IPRIORITYR0, GICD_IPRIORITYR_END)} is
 *    true: @llrref{LLRQ_VGICD_READ_WORD_05}
 *    1. Call @p priority_word() with the arguments @p gicd and
 *       @p{offset - GICD_IPRIORITYR0}, and store the result in @p{*value}.
 * 7. Otherwise, if @p{in(offset, GICD_ITARGETSR0, GICD_ITARGETSR_END)} is true:
 *    @llrref{LLRQ_VGICD_READ_WORD_06}
 *    1. Set @p{*value} to @p{TARGETS_CPU0}.
 * 8. Otherwise, if @p offset is equal to @p{GICD_ICFGR0}:
 *    @llrref{LLRQ_VGICD_READ_WORD_07}
 *    1. Set @p{*value} to @p{ICFGR0_SGIS}.
 * 9. Otherwise, if @p offset is equal to @p{GICD_ICFGR1}:
 *    @llrref{LLRQ_VGICD_READ_WORD_08}
 *    1. Set @p{*value} to @p{gicd->config_ppi}.
 * 10. Otherwise: @llrref{LLRQ_VGICD_READ_WORD_09},
 *     @llrref{LLRQ_VGICD_READ_WORD_10}, @llrref{LLRQ_VGICD_READ_WORD_11}
 *     1. Set @p{*value} to @p{0U}. @llrref{LLRQ_VGICD_READ_WORD_09}
 *     2. Set @p known to @p{(offset == GICD_IGROUPR0) || (offset ==
 *        GICD_ISPENDR0) || (offset ==}
 *        @p{GICD_ICPENDR0) || (offset == GICD_ISACTIVER0) || (offset ==}
 *        @p{GICD_ICACTIVER0) || in(offset, GICD_SGI_PEND_FIRST,}
 *        @p{GICD_SGI_PEND_END) || in(offset, GICD_ID_FIRST, GICD_ID_END)}.
 *        @llrref{LLRQ_VGICD_READ_WORD_10}, @llrref{LLRQ_VGICD_READ_WORD_11}
 * 11. Return @p known. @llrref{LLRQ_VGICD_READ_WORD_10},
 *     @llrref{LLRQ_VGICD_READ_WORD_11}
 *
 * @calls
 * - gic_host_iidr()
 * - in()
 * - priority_word()
 */
static bool read_word(const hv_vgicd_t *gicd, uint32_t offset,
                      uint32_t *value)
{
    bool known = true;

    if (offset == GICD_CTLR) {
        if (gicd->enabled) {
            *value = GICD_CTLR_ENABLE;
        } else {
            *value = 0U;
        }
    } else if (offset == GICD_TYPER) {
        *value = 0U;
    } else if (offset == GICD_IIDR) {
        *value = gic_host_iidr();
    } else if ((offset == GICD_ISENABLER0) || (offset == GICD_ICENABLER0)) {
        *value = gicd->enable | SGIS;
    } else if (in(offset, GICD_IPRIORITYR0, GICD_IPRIORITYR_END)) {
        *value = priority_word(gicd, offset - GICD_IPRIORITYR0);
    } else if (in(offset, GICD_ITARGETSR0, GICD_ITARGETSR_END)) {
        *value = TARGETS_CPU0;
    } else if (offset == GICD_ICFGR0) {
        *value = ICFGR0_SGIS;
    } else if (offset == GICD_ICFGR1) {
        *value = gicd->config_ppi;
    } else {
        *value = 0U;
        known = (offset == GICD_IGROUPR0) || (offset == GICD_ISPENDR0)
                || (offset == GICD_ICPENDR0) || (offset == GICD_ISACTIVER0)
                || (offset == GICD_ICACTIVER0)
                || in(offset, GICD_SGI_PEND_FIRST, GICD_SGI_PEND_END)
                || in(offset, GICD_ID_FIRST, GICD_ID_END);
    }
    return known;
}

/**
 * @funcname write_word
 *
 * @description
 * Writes a 32-bit register of the emulated distributor.
 *
 * @params
 * @table
 * @row{gicd, hv_vgicd_t *, [in,out] The emulated distributor.}
 * @row{offset, uint32_t, [in] The register offset.}
 * @row{value, uint32_t, [in] The value.}
 * @endtable
 *
 * @return false if the register isn't emulated (the write is ignored).
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{known, bool, Whether the register is emulated}
 * @row{i, uint32_t, The byte of a priority word}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_VGICD_WRITE_WORD_01}: If @p offset is a register of the
 *   emulated distributor that can be written (the control, the enables, the
 *   priorities, the configuration of the private interrupts), @p write_word()
 *   shall write it and return true.
 *   @traced_from{SRQ_HV_INT_003}
 *   @traces_to{LLRQ_VGICD_WRITE_WORD_01, LLRQ_VGICD_WRITE_WORD_02,
 *     LLRQ_VGICD_WRITE_WORD_03, LLRQ_VGICD_WRITE_WORD_04,
 *     LLRQ_VGICD_WRITE_WORD_05, LLRQ_VGICD_WRITE_WORD_07}
 * - @hlrid{HLRQ_VGICD_WRITE_WORD_02}: If @p offset is a register of the
 *   emulated distributor that ignores writes, @p write_word() shall leave the
 *   distributor as it is and return true.
 *   @traced_from{SRQ_HV_INT_003}
 *   @traces_to{LLRQ_VGICD_WRITE_WORD_06, LLRQ_VGICD_WRITE_WORD_07}
 * - @hlrid{HLRQ_VGICD_WRITE_WORD_03}: If @p offset is not a register of the
 *   emulated distributor, @p write_word() shall leave the distributor as it is
 *   and return false.
 *   @traced_from{SRQ_HV_INT_003}
 *   @traces_to{LLRQ_VGICD_WRITE_WORD_06, LLRQ_VGICD_WRITE_WORD_08}
 *
 * @llr
 * - @llrid{LLRQ_VGICD_WRITE_WORD_01}: If @p offset is @p{GICD_CTLR},
 *   @p write_word() shall set @p enabled of the distributor to true if bit 0 of
 *   @p value is set, and to false if it is not.
 *   @traced_from{HLRQ_VGICD_WRITE_WORD_01}
 * - @llrid{LLRQ_VGICD_WRITE_WORD_02}: If @p offset is @p{GICD_ISENABLER0},
 *   @p write_word() shall set in @p enable of the distributor the bits of
 *   @p value that are not in @p{SGIS}.
 *   @traced_from{HLRQ_VGICD_WRITE_WORD_01}
 * - @llrid{LLRQ_VGICD_WRITE_WORD_03}: If @p offset is @p{GICD_ICENABLER0},
 *   @p write_word() shall clear in @p enable of the distributor the bits of
 *   @p value that are not in @p{SGIS}.
 *   @traced_from{HLRQ_VGICD_WRITE_WORD_01}
 * - @llrid{LLRQ_VGICD_WRITE_WORD_04}: If @p offset is from @p{GICD_IPRIORITYR0}
 *   to below @p{GICD_IPRIORITYR_END} (@p in()), @p write_word() shall set
 *   @p{priority[(offset - GICD_IPRIORITYR0) + i]} of the distributor, for @p i
 *   from 0 to 3, to the bits @p{PRIORITY_BITS} of byte @p i of @p value.
 *   @traced_from{HLRQ_VGICD_WRITE_WORD_01}
 * - @llrid{LLRQ_VGICD_WRITE_WORD_05}: If @p offset is @p{GICD_ICFGR1},
 *   @p write_word() shall set @p config_ppi of the distributor to @p value.
 *   @traced_from{HLRQ_VGICD_WRITE_WORD_01}
 * - @llrid{LLRQ_VGICD_WRITE_WORD_06}: If @p offset is none of @p{GICD_CTLR},
 *   @p{GICD_ISENABLER0}, @p{GICD_ICENABLER0} and @p{GICD_ICFGR1}, and is not
 *   from @p{GICD_IPRIORITYR0} to below @p{GICD_IPRIORITYR_END}, @p write_word()
 *   shall leave the distributor as it is.
 *   @traced_from{HLRQ_VGICD_WRITE_WORD_02, HLRQ_VGICD_WRITE_WORD_03}
 * - @llrid{LLRQ_VGICD_WRITE_WORD_07}: If @p offset is @p{GICD_CTLR},
 *   @p{GICD_ISENABLER0}, @p{GICD_ICENABLER0}, @p{GICD_ICFGR1}, @p{GICD_TYPER},
 *   @p{GICD_IIDR}, @p{GICD_ICFGR0}, @p{GICD_IGROUPR0}, @p{GICD_ISPENDR0},
 *   @p{GICD_ICPENDR0}, @p{GICD_ISACTIVER0}, @p{GICD_ICACTIVER0} or
 *   @p{GICD_SGIR}, or is from @p{GICD_IPRIORITYR0} to below
 *   @p{GICD_IPRIORITYR_END}, from @p{GICD_ITARGETSR0} to below
 *   @p{GICD_ITARGETSR_END} or from @p{GICD_SGI_PEND_FIRST} to below
 *   @p{GICD_SGI_PEND_END}, @p write_word() shall return true.
 *   @traced_from{HLRQ_VGICD_WRITE_WORD_01, HLRQ_VGICD_WRITE_WORD_02}
 * - @llrid{LLRQ_VGICD_WRITE_WORD_08}: If @p offset is none of @p{GICD_CTLR},
 *   @p{GICD_ISENABLER0}, @p{GICD_ICENABLER0}, @p{GICD_ICFGR1}, @p{GICD_TYPER},
 *   @p{GICD_IIDR}, @p{GICD_ICFGR0}, @p{GICD_IGROUPR0}, @p{GICD_ISPENDR0},
 *   @p{GICD_ICPENDR0}, @p{GICD_ISACTIVER0}, @p{GICD_ICACTIVER0} and
 *   @p{GICD_SGIR}, and is in none of the ranges from @p{GICD_IPRIORITYR0} to
 *   below @p{GICD_IPRIORITYR_END}, from @p{GICD_ITARGETSR0} to below
 *   @p{GICD_ITARGETSR_END} and from @p{GICD_SGI_PEND_FIRST} to below
 *   @p{GICD_SGI_PEND_END}, @p write_word() shall return false.
 *   @traced_from{HLRQ_VGICD_WRITE_WORD_03}
 *
 * @design
 * 1. Set @p known to @p true. @llrref{LLRQ_VGICD_WRITE_WORD_07}
 * 2. If @p offset is equal to @p{GICD_CTLR}: @llrref{LLRQ_VGICD_WRITE_WORD_01}
 *    1. Set @p{gicd->enabled} to @p{(value & 1U) != 0U}.
 * 3. Otherwise, if @p offset is equal to @p{GICD_ISENABLER0}:
 *    @llrref{LLRQ_VGICD_WRITE_WORD_02}
 *    1. Set the bits @p{value & ~SGIS} in @p{gicd->enable}.
 * 4. Otherwise, if @p offset is equal to @p{GICD_ICENABLER0}:
 *    @llrref{LLRQ_VGICD_WRITE_WORD_03}
 *    1. Keep only the bits @p{~(value & ~SGIS)} of @p{gicd->enable}.
 * 5. Otherwise, if @p{in(offset, GICD_IPRIORITYR0, GICD_IPRIORITYR_END)} is
 *    true: @llrref{LLRQ_VGICD_WRITE_WORD_04}
 *    1. Set @p i to @p{0U}; then while @p i is less than @p{4U}, repeat (after
 *       each pass: increment @p i):
 *       1. Set @p{gicd->priority[(offset - GICD_IPRIORITYR0) + i]} to
 *          @p{(uint8_t) ((value >> (8U * i)) & PRIORITY_BITS)}.
 * 6. Otherwise, if @p offset is equal to @p{GICD_ICFGR1}:
 *    @llrref{LLRQ_VGICD_WRITE_WORD_05}
 *    1. Set @p{gicd->config_ppi} to @p value.
 * 7. Otherwise: @llrref{LLRQ_VGICD_WRITE_WORD_06},
 *    @llrref{LLRQ_VGICD_WRITE_WORD_07}, @llrref{LLRQ_VGICD_WRITE_WORD_08}
 *    1. Set @p known to
 *       @p{(offset == GICD_TYPER) || (offset == GICD_IIDR) || in(offset,}
 *       @p{GICD_ITARGETSR0, GICD_ITARGETSR_END) || (offset == GICD_ICFGR0) ||}
 *       @p{(offset == GICD_IGROUPR0) || (offset == GICD_ISPENDR0) || (offset
 *       ==} @p{GICD_ICPENDR0) || (offset == GICD_ISACTIVER0) || (offset ==}
 *       @p{GICD_ICACTIVER0) || (offset == GICD_SGIR) || in(offset,}
 *       @p{GICD_SGI_PEND_FIRST, GICD_SGI_PEND_END)}.
 *       @llrref{LLRQ_VGICD_WRITE_WORD_07}, @llrref{LLRQ_VGICD_WRITE_WORD_08}
 * 8. Return @p known. @llrref{LLRQ_VGICD_WRITE_WORD_07},
 *    @llrref{LLRQ_VGICD_WRITE_WORD_08}
 *
 * @calls
 * - in()
 */
static bool write_word(hv_vgicd_t *gicd, uint32_t offset, uint32_t value)
{
    bool known = true;

    if (offset == GICD_CTLR) {
        gicd->enabled = (value & 1U) != 0U;
    } else if (offset == GICD_ISENABLER0) {
        gicd->enable |= value & ~SGIS;
    } else if (offset == GICD_ICENABLER0) {
        gicd->enable &= ~(value & ~SGIS);
    } else if (in(offset, GICD_IPRIORITYR0, GICD_IPRIORITYR_END)) {
        for (uint32_t i = 0U; i < 4U; i++) {
            gicd->priority[(offset - GICD_IPRIORITYR0) + i] =
                (uint8_t) ((value >> (8U * i)) & PRIORITY_BITS);
        }
    } else if (offset == GICD_ICFGR1) {
        gicd->config_ppi = value;
    } else {
        // Read-only, or read as 0 and writes ignored.
        known = (offset == GICD_TYPER) || (offset == GICD_IIDR)
                || in(offset, GICD_ITARGETSR0, GICD_ITARGETSR_END)
                || (offset == GICD_ICFGR0) || (offset == GICD_IGROUPR0)
                || (offset == GICD_ISPENDR0) || (offset == GICD_ICPENDR0)
                || (offset == GICD_ISACTIVER0)
                || (offset == GICD_ICACTIVER0) || (offset == GICD_SGIR)
                || in(offset, GICD_SGI_PEND_FIRST, GICD_SGI_PEND_END);
    }
    return known;
}

/**
 * @funcname vgicd_access
 *
 * @description
 * Performs an access of the guest to its distributor (an MMIO exit), and gives
 * or takes back the timer interrupt if the access changed whether it may come.
 *
 * @params
 * @table
 * @row{vm, hv_vm_t *, [in,out] The VM.}
 * @row{offset, uint32_t, [in] The offset in the distributor.}
 * @row{size, uint32_t, [in] The access size: 4, or 1 in the byte-accessible
 *   registers (IPRIORITYR, ITARGETSR, CPENDSGIR, SPENDSGIR).}
 * @row{write, bool, [in] true for a write.}
 * @row{value, uint64_t *, [out] The value written, or where the value read is
 *   stored.}
 * @endtable
 *
 * @return false if the access isn't emulated (a read gives 0).
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{gicd, hv_vgicd_t *, The emulated distributor}
 * @row{word_offset, uint32_t, The offset of the register's word}
 * @row{shift, uint32_t, The position of a byte in the word}
 * @row{word, uint32_t, The register's word}
 * @row{bytes, bool, Whether the register can be accessed by byte}
 * @row{known, bool, Whether the access is emulated}
 * @row{read, uint32_t, The value read}
 * @row{mask, uint32_t, The bits of the byte written}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_VGICD_VGICD_ACCESS_01}: @p vgicd_access() shall perform an
 *   access of a guest to its distributor, of 4 bytes or of 1 byte to the byte
 *   registers, and give or take back the interrupt of the timer if it changed
 *   whether it may come.
 *   @traced_from{SRQ_HV_INT_003, SRQ_HV_DEV_004}
 *   @traces_to{LLRQ_VGICD_VGICD_ACCESS_02, LLRQ_VGICD_VGICD_ACCESS_03,
 *     LLRQ_VGICD_VGICD_ACCESS_04, LLRQ_VGICD_VGICD_ACCESS_05,
 *     LLRQ_VGICD_VGICD_ACCESS_06}
 * - @hlrid{HLRQ_VGICD_VGICD_ACCESS_02}: If the access is of 4 bytes aligned on
 *   4, or of 1 byte to a byte register, and its register is emulated,
 *   @p vgicd_access() shall return true.
 *   @traced_from{SRQ_HV_INT_003, SRQ_HV_DEV_004}
 *   @traces_to{LLRQ_VGICD_VGICD_ACCESS_02, LLRQ_VGICD_VGICD_ACCESS_03,
 *     LLRQ_VGICD_VGICD_ACCESS_04, LLRQ_VGICD_VGICD_ACCESS_05}
 * - @hlrid{HLRQ_VGICD_VGICD_ACCESS_03}: If the access is of another size or
 *   alignment, or its register is not emulated, @p vgicd_access() shall return
 *   false, a read giving 0.
 *   @traced_from{SRQ_HV_INT_003, SRQ_HV_DEV_004}
 *   @traces_to{LLRQ_VGICD_VGICD_ACCESS_01, LLRQ_VGICD_VGICD_ACCESS_02,
 *     LLRQ_VGICD_VGICD_ACCESS_03, LLRQ_VGICD_VGICD_ACCESS_04,
 *     LLRQ_VGICD_VGICD_ACCESS_05}
 *
 * @llr
 * - @llrid{LLRQ_VGICD_VGICD_ACCESS_01}: If @p size is @p{GICD_WORD_SIZE} and
 *   @p offset is not a multiple of 4, or @p size is 1 and @p offset with its
 *   low 2 bits cleared is in none of the ranges from @p{GICD_IPRIORITYR0} to
 *   below @p{GICD_IPRIORITYR_END} (@p in()), from @p{GICD_ITARGETSR0} to below
 *   @p{GICD_ITARGETSR_END} and from @p{GICD_SGI_PEND_FIRST} to below
 *   @p{GICD_SGI_PEND_END}, or @p size is neither @p{GICD_WORD_SIZE} nor 1,
 *   @p vgicd_access() shall store 0 at @p value and return false, without
 *   calling @p read_word(), @p write_word() or @p gic_update().
 *   @traced_from{HLRQ_VGICD_VGICD_ACCESS_03}
 * - @llrid{LLRQ_VGICD_VGICD_ACCESS_02}: If @p size is @p{GICD_WORD_SIZE},
 *   @p offset is a multiple of 4 and @p write is false, @p vgicd_access() shall
 *   store at @p value the word that @p read_word() gives for the distributor of
 *   the VM and @p offset, and return the result of @p read_word().
 *   @traced_from{HLRQ_VGICD_VGICD_ACCESS_01, HLRQ_VGICD_VGICD_ACCESS_02,
 *     HLRQ_VGICD_VGICD_ACCESS_03}
 * - @llrid{LLRQ_VGICD_VGICD_ACCESS_03}: If @p size is 1, @p offset with its low
 *   2 bits cleared is from @p{GICD_IPRIORITYR0} to below
 *   @p{GICD_IPRIORITYR_END}, from @p{GICD_ITARGETSR0} to below
 *   @p{GICD_ITARGETSR_END} or from @p{GICD_SGI_PEND_FIRST} to below
 *   @p{GICD_SGI_PEND_END}, and @p write is false, @p vgicd_access() shall store
 *   at @p value the byte @p{offset & 3} of the word that @p read_word() gives
 *   for the distributor of the VM and @p offset with its low 2 bits cleared,
 *   and return the result of @p read_word().
 *   @traced_from{HLRQ_VGICD_VGICD_ACCESS_01, HLRQ_VGICD_VGICD_ACCESS_02,
 *     HLRQ_VGICD_VGICD_ACCESS_03}
 * - @llrid{LLRQ_VGICD_VGICD_ACCESS_04}: If @p size is @p{GICD_WORD_SIZE},
 *   @p offset is a multiple of 4 and @p write is true, @p vgicd_access() shall
 *   call @p write_word() once with the distributor of the VM, @p offset and the
 *   low 32 bits of the value at @p value, and return its result.
 *   @traced_from{HLRQ_VGICD_VGICD_ACCESS_01, HLRQ_VGICD_VGICD_ACCESS_02,
 *     HLRQ_VGICD_VGICD_ACCESS_03}
 * - @llrid{LLRQ_VGICD_VGICD_ACCESS_05}: If @p size is 1, @p offset with its low
 *   2 bits cleared is from @p{GICD_IPRIORITYR0} to below
 *   @p{GICD_IPRIORITYR_END}, from @p{GICD_ITARGETSR0} to below
 *   @p{GICD_ITARGETSR_END} or from @p{GICD_SGI_PEND_FIRST} to below
 *   @p{GICD_SGI_PEND_END}, and @p write is true, @p vgicd_access() shall call
 *   @p write_word() once with the distributor of the VM, @p offset with its low
 *   2 bits cleared, and the word that @p read_word() gives for it with its byte
 *   @p{offset & 3} replaced by the low 8 bits of the value at @p value, and
 *   return its result.
 *   @traced_from{HLRQ_VGICD_VGICD_ACCESS_01, HLRQ_VGICD_VGICD_ACCESS_02,
 *     HLRQ_VGICD_VGICD_ACCESS_03}
 * - @llrid{LLRQ_VGICD_VGICD_ACCESS_06}: If and only if @p write is true, and
 *   @p size is @p{GICD_WORD_SIZE} and @p offset is a multiple of 4, or @p size
 *   is 1 and @p offset with its low 2 bits cleared is from @p{GICD_IPRIORITYR0}
 *   to below @p{GICD_IPRIORITYR_END}, from @p{GICD_ITARGETSR0} to below
 *   @p{GICD_ITARGETSR_END} or from @p{GICD_SGI_PEND_FIRST} to below
 *   @p{GICD_SGI_PEND_END}, @p vgicd_access() shall call @p gic_update() once
 *   with @p vm, after @p write_word().
 *   @traced_from{HLRQ_VGICD_VGICD_ACCESS_01}
 *
 * @design
 * 1. Set @p gicd to the address of @p{vm->arch.gicd}.
 *    @llrref{LLRQ_VGICD_VGICD_ACCESS_02}, @llrref{LLRQ_VGICD_VGICD_ACCESS_03},
 *    @llrref{LLRQ_VGICD_VGICD_ACCESS_04}, @llrref{LLRQ_VGICD_VGICD_ACCESS_05}
 * 2. Set @p word_offset to @p{offset & ~3U}.
 *    @llrref{LLRQ_VGICD_VGICD_ACCESS_01}, @llrref{LLRQ_VGICD_VGICD_ACCESS_02},
 *    @llrref{LLRQ_VGICD_VGICD_ACCESS_03}, @llrref{LLRQ_VGICD_VGICD_ACCESS_04},
 *    @llrref{LLRQ_VGICD_VGICD_ACCESS_05}
 * 3. Set @p shift to @p{8U * (offset & 3U)}.
 *    @llrref{LLRQ_VGICD_VGICD_ACCESS_01}, @llrref{LLRQ_VGICD_VGICD_ACCESS_03},
 *    @llrref{LLRQ_VGICD_VGICD_ACCESS_05}
 * 4. Set @p word to @p{0U}. @llrref{LLRQ_VGICD_VGICD_ACCESS_02},
 *    @llrref{LLRQ_VGICD_VGICD_ACCESS_03}, @llrref{LLRQ_VGICD_VGICD_ACCESS_05}
 * 5. Set @p bytes to
 *    @p{in(word_offset, GICD_IPRIORITYR0, GICD_IPRIORITYR_END) ||}
 *    @p{in(word_offset, GICD_ITARGETSR0, GICD_ITARGETSR_END) ||
 *    in(word_offset,} @p{GICD_SGI_PEND_FIRST, GICD_SGI_PEND_END)}.
 *    @llrref{LLRQ_VGICD_VGICD_ACCESS_01}, @llrref{LLRQ_VGICD_VGICD_ACCESS_03},
 *    @llrref{LLRQ_VGICD_VGICD_ACCESS_05}, @llrref{LLRQ_VGICD_VGICD_ACCESS_06}
 * 6. If not ((@p size is equal to @p{GICD_WORD_SIZE} and @p shift is equal to
 *    @p{0U})) and not ((@p size is equal to @p{1U} and @p bytes is true)):
 *    @llrref{LLRQ_VGICD_VGICD_ACCESS_01}
 *    1. Set @p{*value} to @p{0U}.
 *    2. Return @p false.
 * 7. Call @p read_word() with the arguments @p gicd, @p word_offset and the
 *    address of @p word, and store the result in @p known.
 *    @llrref{LLRQ_VGICD_VGICD_ACCESS_02}, @llrref{LLRQ_VGICD_VGICD_ACCESS_03},
 *    @llrref{LLRQ_VGICD_VGICD_ACCESS_04}, @llrref{LLRQ_VGICD_VGICD_ACCESS_05}
 * 8. If @p write is false: @llrref{LLRQ_VGICD_VGICD_ACCESS_02},
 *    @llrref{LLRQ_VGICD_VGICD_ACCESS_03}
 *    1. If @p size is equal to @p{GICD_WORD_SIZE}:
 *       @llrref{LLRQ_VGICD_VGICD_ACCESS_02}
 *       1. Set @p read to @p word.
 *    2. Otherwise: @llrref{LLRQ_VGICD_VGICD_ACCESS_03}
 *       1. Set @p read to @p{(word >> shift) & GICD_BYTE_MASK}.
 *    3. Set @p{*value} to @p read.
 * 9. Otherwise, if @p size is equal to @p{GICD_WORD_SIZE}:
 *    @llrref{LLRQ_VGICD_VGICD_ACCESS_04}
 *    1. Call @p write_word() with the arguments @p gicd, @p word_offset and
 *       @p{(uint32_t) *value}, and store the result in @p known.
 * 10. Otherwise: @llrref{LLRQ_VGICD_VGICD_ACCESS_05}
 *     1. Set @p mask to @p{GICD_BYTE_MASK << shift}.
 *     2. Set @p word to
 *        @p{(word & ~mask) | (((uint32_t) *value << shift) & mask)}.
 *     3. Call @p write_word() with the arguments @p gicd, @p word_offset and
 *        @p word, and store the result in @p known.
 * 11. If @p write is true: @llrref{LLRQ_VGICD_VGICD_ACCESS_06}
 *     1. Call @p gic_update() with the argument @p vm.
 * 12. Return @p known. @llrref{LLRQ_VGICD_VGICD_ACCESS_02},
 *     @llrref{LLRQ_VGICD_VGICD_ACCESS_03}, @llrref{LLRQ_VGICD_VGICD_ACCESS_04},
 *     @llrref{LLRQ_VGICD_VGICD_ACCESS_05}
 *
 * @calls
 * - in()
 * - read_word()
 * - write_word()
 * - gic_update()
 */
bool vgicd_access(hv_vm_t *vm, uint32_t offset, uint32_t size, bool write,
                  uint64_t *value)
{
    hv_vgicd_t *gicd = &vm->arch.gicd;
    uint32_t word_offset = offset & ~3U;
    uint32_t shift = 8U * (offset & 3U);
    uint32_t word = 0U;
    bool bytes = in(word_offset, GICD_IPRIORITYR0, GICD_IPRIORITYR_END)
                 || in(word_offset, GICD_ITARGETSR0, GICD_ITARGETSR_END)
                 || in(word_offset, GICD_SGI_PEND_FIRST, GICD_SGI_PEND_END);
    bool known;

    if (!((size == GICD_WORD_SIZE) && (shift == 0U))
        && !((size == 1U) && bytes)) {
        *value = 0U;
        return false;
    }
    known = read_word(gicd, word_offset, &word);
    if (!write) {
        uint32_t read;

        if (size == GICD_WORD_SIZE) {
            read = word;
        } else {
            read = (word >> shift) & GICD_BYTE_MASK;
        }
        *value = read;
    } else if (size == GICD_WORD_SIZE) {
        known = write_word(gicd, word_offset, (uint32_t) *value);
    } else {
        // A byte: the other bytes of the word are written as they are.
        uint32_t mask = GICD_BYTE_MASK << shift;

        word = (word & ~mask) | (((uint32_t) *value << shift) & mask);
        known = write_word(gicd, word_offset, word);
    }
    if (write) {
        gic_update(vm);
    }
    return known;
}
