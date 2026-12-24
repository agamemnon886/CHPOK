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
 * hypervisor/arch/arm64/gic.c (the code of the board, its devices and the
 * virtual devices of the VMs is in hypervisor/bsps). GICD_IPRIORITYR() takes
 * the interrupt number (the definition shared with the kernel).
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
 * Modified by Kirill Brazhnikov, 2026-12-05: the Doxygen comments are written
 * with the commands of misc/docs/Doxyfile.common (README.md, "Commands"):
 * code as @p, the tables as @table and @row (@params_macro and @d for
 * macros), the trace lists as @traced_from and @traces_to, the names in
 * @funcname, @typename, @macroname and @calls without backticks.
 *
 * Modified by Kirill Brazhnikov, 2026-12-24: if and else instead of the
 * conditional operator.
 */

/**
 * @file
 * The host's GICv2 and its virtualization extensions.
 *
 * Each CPU takes its physical interrupts at EL2 (HCR_EL2.IMO). Two are
 * enabled: PPI 11 (interrupt 27), the virtual timer, which belongs to the
 * guest of the CPU, and PPI 9 (interrupt 25), the GIC's maintenance
 * interrupt. The CPU interface splits the end of interrupt (EOImode): the
 * hypervisor drops the priority of interrupt 27 but leaves it active, and
 * gives the tick to the guest in list register 0 with an end of interrupt
 * request. The guest's end of interrupt (through its GICC, mapped to the
 * GICV) raises the maintenance interrupt, and the hypervisor then
 * deactivates interrupt 27, which can come again (at once if the timer's
 * line is still high). While the guest has interrupt 27 disabled in its
 * distributor (vgicd.c), the tick stays pending (and the physical interrupt
 * active) until it enables it.
 *
 * The HW bit of the list registers would let the guest's end of interrupt
 * deactivate interrupt 27 itself, without the maintenance interrupt, but
 * QEMU (11.1) doesn't update the physical CPU interface then: a tick that is
 * pending when it is deactivated (the line still high, e.g. after GDB has
 * held the guest) never comes, and the guest's time stands still.
 */

#include <arch/internal.h>

static uint64_t gicd;
static uint64_t gicc;
static uint64_t gich;
static uint64_t gicv;
static uint32_t nb_lrs = 0U;
static uint32_t host_iidr;

/**
 * @funcname gic_read32
 *
 * @description
 * Reads a 32-bit GIC register.
 *
 * @params
 * @table
 * @row{base, uint64_t, [in] The physical address of the register block.}
 * @row{offset, uint32_t, [in] The register offset.}
 * @endtable
 *
 * @return The register value.
 *
 * @globals
 * None.
 *
 * @locals
 * None.
 *
 * @hlr
 * - @hlrid{HLRQ_GIC_GIC_READ32_01}: @p gic_read32() shall read a 32-bit
 *   register of the GIC.
 *   @traced_from{SRQ_HV_INT_008}
 *   @traces_to{LLRQ_GIC_GIC_READ32_01}
 *
 * @llr
 * - @llrid{LLRQ_GIC_GIC_READ32_01}: @p gic_read32() shall return the 32-bit
 *   value at the address @p base plus @p offset, read once.
 *   @traced_from{HLRQ_GIC_GIC_READ32_01}
 *
 * @design
 * 1. Return the value at
 *    @p{(const volatile uint32_t *) (uintptr_t) (base + offset)}.
 *    @llrref{LLRQ_GIC_GIC_READ32_01}
 *
 * @calls
 * None.
 */
/*
 * MISRA C:2025 Rule 11.4 deviation (the register accessors below): the
 * GIC's registers are used by physical address (identity-mapped),
 * converted to pointers.
 */
static uint32_t gic_read32(uint64_t base, uint32_t offset)
{
    return *(const volatile uint32_t *) (uintptr_t) (base + offset);
}

/**
 * @funcname gic_write32
 *
 * @description
 * Writes a 32-bit GIC register.
 *
 * @params
 * @table
 * @row{base, uint64_t, [in] The physical address of the register block.}
 * @row{offset, uint32_t, [in] The register offset.}
 * @row{value, uint32_t, [in] The value.}
 * @endtable
 *
 * @globals
 * None.
 *
 * @locals
 * None.
 *
 * @hlr
 * - @hlrid{HLRQ_GIC_GIC_WRITE32_01}: @p gic_write32() shall write a 32-bit
 *   register of the GIC.
 *   @traced_from{SRQ_HV_INT_008}
 *   @traces_to{LLRQ_GIC_GIC_WRITE32_01}
 *
 * @llr
 * - @llrid{LLRQ_GIC_GIC_WRITE32_01}: @p gic_write32() shall write the 32-bit
 *   value @p value once at the address @p base plus @p offset.
 *   @traced_from{HLRQ_GIC_GIC_WRITE32_01}
 *
 * @design
 * 1. Set @p{*(volatile uint32_t *) (uintptr_t) (base + offset)} to @p value.
 *    @llrref{LLRQ_GIC_GIC_WRITE32_01}
 *
 * @calls
 * None.
 */
static void gic_write32(uint64_t base, uint32_t offset, uint32_t value)
{
    *(volatile uint32_t *) (uintptr_t) (base + offset) = value;
}

/**
 * @funcname gic_write8
 *
 * @description
 * Writes a byte of a byte-accessible GIC register (a priority).
 *
 * @params
 * @table
 * @row{base, uint64_t, [in] The physical address of the register block.}
 * @row{offset, uint32_t, [in] The byte offset.}
 * @row{value, uint8_t, [in] The value.}
 * @endtable
 *
 * @globals
 * None.
 *
 * @locals
 * None.
 *
 * @hlr
 * - @hlrid{HLRQ_GIC_GIC_WRITE8_01}: @p gic_write8() shall write a byte of a
 *   byte-accessible register of the GIC.
 *   @traced_from{SRQ_HV_INT_008}
 *   @traces_to{LLRQ_GIC_GIC_WRITE8_01}
 *
 * @llr
 * - @llrid{LLRQ_GIC_GIC_WRITE8_01}: @p gic_write8() shall write the byte
 *   @p value once at the address @p base plus @p offset.
 *   @traced_from{HLRQ_GIC_GIC_WRITE8_01}
 *
 * @design
 * 1. Set @p{*(volatile uint8_t *) (uintptr_t) (base + offset)} to @p value.
 *    @llrref{LLRQ_GIC_GIC_WRITE8_01}
 *
 * @calls
 * None.
 */
static void gic_write8(uint64_t base, uint32_t offset, uint8_t value)
{
    *(volatile uint8_t *) (uintptr_t) (base + offset) = value;
}

/**
 * @funcname gic_init
 *
 * @description
 * Sets up the distributor on the boot CPU, with the GIC's addresses from the
 * device tree: every shared interrupt disabled.
 *
 * @params
 * @table
 * @row{info, const hv_fdt_info_t *, [in] The device tree information (GIC
 *   register ranges).}
 * @endtable
 *
 * @globals
 * @table
 * @row{gicd, uint64_t, The distributor's address}
 * @row{gicc, uint64_t, The CPU interface's address}
 * @row{gich, uint64_t, The virtual interface control's address}
 * @row{gicv, uint64_t, The virtual CPU interface's address}
 * @row{host_iidr, uint32_t, The distributor's identification}
 * @row{nb_lrs, uint32_t, The number of list registers (0 before gic_init())}
 * @endtable
 *
 * @locals
 * @table
 * @row{words, uint32_t, The number of 32-interrupt enable registers}
 * @row{i, uint32_t, The index of an enable register}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_GIC_GIC_INIT_01}: @p gic_init() shall set up the distributor of
 *   the GIC at boot, with the addresses of the device tree, every shared
 *   interrupt disabled.
 *   @traced_from{SRQ_HV_INT_005}
 *   @traces_to{LLRQ_GIC_GIC_INIT_01, LLRQ_GIC_GIC_INIT_02,
 *     LLRQ_GIC_GIC_INIT_03}
 *
 * @llr
 * - @llrid{LLRQ_GIC_GIC_INIT_01}: @p gic_init() shall set @p gicd, @p gicc,
 *   @p gich and @p gicv to the addresses of the same names of @p info.
 *   @traced_from{HLRQ_GIC_GIC_INIT_01}
 * - @llrid{LLRQ_GIC_GIC_INIT_02}: @p gic_init() shall write to the distributor
 *   with @p gic_write32(), in this order: 0 to @p{GICD_CTLR}, @p{0xFFFFFFFF} to
 *   @p{GICD_ICENABLER(i)} for each @p i from 1 to the value of the bits
 *   @p{GICD_TYPER_LINES} of the register @p{GICD_TYPER} (@p gic_read32()), and
 *   @p{GICD_CTLR_ENABLE} to @p{GICD_CTLR}.
 *   @traced_from{HLRQ_GIC_GIC_INIT_01}
 * - @llrid{LLRQ_GIC_GIC_INIT_03}: @p gic_init() shall set @p host_iidr to the
 *   register @p{GICD_IIDR} of the distributor (@p gic_read32()), and @p nb_lrs
 *   to the value of the bits @p{GICH_VTR_LISTREGS} of the register @p{GICH_VTR}
 *   of the virtual interface plus 1.
 *   @traced_from{HLRQ_GIC_GIC_INIT_01}
 *
 * @design
 * 1. Set @p gicd to @p{info->gicd}. @llrref{LLRQ_GIC_GIC_INIT_01}
 * 2. Set @p gicc to @p{info->gicc}. @llrref{LLRQ_GIC_GIC_INIT_01}
 * 3. Set @p gich to @p{info->gich}. @llrref{LLRQ_GIC_GIC_INIT_01}
 * 4. Set @p gicv to @p{info->gicv}. @llrref{LLRQ_GIC_GIC_INIT_01}
 * 5. Call @p gic_write32() with the arguments @p gicd, @p{GICD_CTLR} and
 *    @p{0U}. @llrref{LLRQ_GIC_GIC_INIT_02}
 * 6. Set @p words to
 *    @p{(gic_read32(gicd, GICD_TYPER) & GICD_TYPER_LINES) + 1U}.
 *    @llrref{LLRQ_GIC_GIC_INIT_02}
 * 7. Set @p i to @p{1U}; then while @p i is less than @p words, repeat (after
 *    each pass: increment @p i): @llrref{LLRQ_GIC_GIC_INIT_02}
 *    1. Call @p gic_write32() with the arguments @p gicd, @p{GICD_ICENABLER(i)}
 *       and @p{0xFFFFFFFFU}.
 * 8. Call @p gic_write32() with the arguments @p gicd, @p{GICD_CTLR} and
 *    @p{GICD_CTLR_ENABLE}. @llrref{LLRQ_GIC_GIC_INIT_02}
 * 9. Call @p gic_read32() with the arguments @p gicd and @p{GICD_IIDR}, and
 *    store the result in @p host_iidr. @llrref{LLRQ_GIC_GIC_INIT_03}
 * 10. Set @p nb_lrs to
 *     @p{(gic_read32(gich, GICH_VTR) & GICH_VTR_LISTREGS) + 1U}.
 *     @llrref{LLRQ_GIC_GIC_INIT_03}
 *
 * @calls
 * - gic_write32()
 * - gic_read32()
 */
void gic_init(const hv_fdt_info_t *info)
{
    uint32_t words;

    gicd = info->gicd;
    gicc = info->gicc;
    gich = info->gich;
    gicv = info->gicv;

    gic_write32(gicd, GICD_CTLR, 0U);
    words = (gic_read32(gicd, GICD_TYPER) & GICD_TYPER_LINES) + 1U;
    for (uint32_t i = 1U; i < words; i++) {
        gic_write32(gicd, GICD_ICENABLER(i), 0xFFFFFFFFU);
    }
    gic_write32(gicd, GICD_CTLR, GICD_CTLR_ENABLE);
    host_iidr = gic_read32(gicd, GICD_IIDR);
    nb_lrs = (gic_read32(gich, GICH_VTR) & GICH_VTR_LISTREGS) + 1U;
}

/**
 * @funcname gic_list_registers
 *
 * @description
 * Returns the number of list registers of the virtual interface.
 *
 * @return The number of list registers.
 *
 * @globals
 * @table
 * @row{nb_lrs, uint32_t, The number of list registers (0 before gic_init())}
 * @endtable
 *
 * @locals
 * None.
 *
 * @hlr
 * - @hlrid{HLRQ_GIC_GIC_LIST_REGISTERS_01}: @p gic_list_registers() shall give
 *   the number of list registers of the virtual interface.
 *   @traced_from{SRQ_HV_BOOT_006}
 *   @traces_to{LLRQ_GIC_GIC_LIST_REGISTERS_01}
 *
 * @llr
 * - @llrid{LLRQ_GIC_GIC_LIST_REGISTERS_01}: @p gic_list_registers() shall
 *   return @p nb_lrs.
 *   @traced_from{HLRQ_GIC_GIC_LIST_REGISTERS_01}
 *
 * @design
 * 1. Return @p nb_lrs. @llrref{LLRQ_GIC_GIC_LIST_REGISTERS_01}
 *
 * @calls
 * None.
 */
uint32_t gic_list_registers(void)
{
    return nb_lrs;
}

/**
 * @funcname gic_gicv_base
 *
 * @description
 * Returns the physical address of the virtual CPU interface, which stage 2 maps
 * as the guests' GICC.
 *
 * @return The address of the GICV.
 *
 * @globals
 * @table
 * @row{gicv, uint64_t, The virtual CPU interface's address}
 * @endtable
 *
 * @locals
 * None.
 *
 * @hlr
 * - @hlrid{HLRQ_GIC_GIC_GICV_BASE_01}: @p gic_gicv_base() shall give the
 *   address of the virtual CPU interface, which the guests use as their CPU
 *   interface.
 *   @traced_from{SRQ_HV_INT_008, SRQ_HV_MEM_003}
 *   @traces_to{LLRQ_GIC_GIC_GICV_BASE_01}
 *
 * @llr
 * - @llrid{LLRQ_GIC_GIC_GICV_BASE_01}: @p gic_gicv_base() shall return @p gicv.
 *   @traced_from{HLRQ_GIC_GIC_GICV_BASE_01}
 *
 * @design
 * 1. Return @p gicv. @llrref{LLRQ_GIC_GIC_GICV_BASE_01}
 *
 * @calls
 * None.
 */
uint64_t gic_gicv_base(void)
{
    return gicv;
}

/**
 * @funcname gic_host_iidr
 *
 * @description
 * Returns the distributor's identification, which the guests' distributor reads
 * too.
 *
 * @return GICD_IIDR.
 *
 * @globals
 * @table
 * @row{host_iidr, uint32_t, The distributor's identification}
 * @endtable
 *
 * @locals
 * None.
 *
 * @hlr
 * - @hlrid{HLRQ_GIC_GIC_HOST_IIDR_01}: @p gic_host_iidr() shall give the
 *   identification of the distributor of the host, which the emulated
 *   distributors show.
 *   @traced_from{SRQ_HV_INT_003}
 *   @traces_to{LLRQ_GIC_GIC_HOST_IIDR_01}
 *
 * @llr
 * - @llrid{LLRQ_GIC_GIC_HOST_IIDR_01}: @p gic_host_iidr() shall return
 *   @p host_iidr.
 *   @traced_from{HLRQ_GIC_GIC_HOST_IIDR_01}
 *
 * @design
 * 1. Return @p host_iidr. @llrref{LLRQ_GIC_GIC_HOST_IIDR_01}
 *
 * @calls
 * None.
 */
uint32_t gic_host_iidr(void)
{
    return host_iidr;
}

/**
 * @funcname gic_init_cpu
 *
 * @description
 * Sets up this CPU's interface and banked distributor registers: only the
 * virtual timer's and the maintenance interrupts are enabled, end of interrupt
 * and deactivation are split, and the virtual interface is on.
 *
 * @globals
 * @table
 * @row{gicd, uint64_t, The distributor's address}
 * @row{gicc, uint64_t, The CPU interface's address}
 * @row{gich, uint64_t, The virtual interface control's address}
 * @endtable
 *
 * @locals
 * None.
 *
 * @hlr
 * - @hlrid{HLRQ_GIC_GIC_INIT_CPU_01}: @p gic_init_cpu() shall set up the CPU
 *   interface of the calling CPU so that it takes only the virtual timer and
 *   the maintenance interrupts, with end of interrupt and deactivation split.
 *   @traced_from{SRQ_HV_INT_005}
 *   @traces_to{LLRQ_GIC_GIC_INIT_CPU_01, LLRQ_GIC_GIC_INIT_CPU_02}
 * - @hlrid{HLRQ_GIC_GIC_INIT_CPU_02}: @p gic_init_cpu() shall enable the
 *   virtual interface for the guest, with its interrupt state reset.
 *   @traced_from{SRQ_HV_INT_008}
 *   @traces_to{LLRQ_GIC_GIC_INIT_CPU_03}
 *
 * @llr
 * - @llrid{LLRQ_GIC_GIC_INIT_CPU_01}: @p gic_init_cpu() shall write to the
 *   distributor, in this order: @p{0xFFFFFFFF} with @p gic_write32() to
 *   @p{GICD_ICENABLER(0)}, to @p{GICD_ICPENDR0} and to @p{GICD_ICACTIVER0},
 *   @p{HOST_PRIORITY} with @p gic_write8() to
 *   @p{GICD_IPRIORITYR(HV_IRQ_VTIMER)} and to
 *   @p{GICD_IPRIORITYR(IRQ_MAINTENANCE)}, and @p{HOST_IRQS} with
 *   @p gic_write32() to @p{GICD_ISENABLER0}.
 *   @traced_from{HLRQ_GIC_GIC_INIT_CPU_01}
 * - @llrid{LLRQ_GIC_GIC_INIT_CPU_02}: @p gic_init_cpu() shall then write to the
 *   CPU interface with @p gic_write32(), in this order: @p{0xFF} to
 *   @p{GICC_PMR}, 0 to @p{GICC_BPR} and
 *   @p{GICC_CTLR_ENABLE | GICC_CTLR_EOIMODE} to @p{GICC_CTLR}.
 *   @traced_from{HLRQ_GIC_GIC_INIT_CPU_01}
 * - @llrid{LLRQ_GIC_GIC_INIT_CPU_03}: @p gic_init_cpu() shall then call
 *   @p gic_vcpu_reset() once and write @p{GICH_HCR_EN} with @p gic_write32() to
 *   @p{GICH_HCR} of the virtual interface.
 *   @traced_from{HLRQ_GIC_GIC_INIT_CPU_02}
 *
 * @design
 * 1. Call @p gic_write32() with the arguments @p gicd, @p{GICD_ICENABLER(0U)}
 *    and @p{0xFFFFFFFFU}. @llrref{LLRQ_GIC_GIC_INIT_CPU_01}
 * 2. Call @p gic_write32() with the arguments @p gicd, @p{GICD_ICPENDR0} and
 *    @p{0xFFFFFFFFU}. @llrref{LLRQ_GIC_GIC_INIT_CPU_01}
 * 3. Call @p gic_write32() with the arguments @p gicd, @p{GICD_ICACTIVER0} and
 *    @p{0xFFFFFFFFU}. @llrref{LLRQ_GIC_GIC_INIT_CPU_01}
 * 4. Call @p gic_write8() with the arguments @p gicd,
 *    @p{GICD_IPRIORITYR(HV_IRQ_VTIMER)} and @p{HOST_PRIORITY}.
 *    @llrref{LLRQ_GIC_GIC_INIT_CPU_01}
 * 5. Call @p gic_write8() with the arguments @p gicd,
 *    @p{GICD_IPRIORITYR(IRQ_MAINTENANCE)} and @p{HOST_PRIORITY}.
 *    @llrref{LLRQ_GIC_GIC_INIT_CPU_01}
 * 6. Call @p gic_write32() with the arguments @p gicd, @p{GICD_ISENABLER0} and
 *    @p{HOST_IRQS}. @llrref{LLRQ_GIC_GIC_INIT_CPU_01}
 * 7. Call @p gic_write32() with the arguments @p gicc, @p{GICC_PMR} and
 *    @p{0xFFU}. @llrref{LLRQ_GIC_GIC_INIT_CPU_02}
 * 8. Call @p gic_write32() with the arguments @p gicc, @p{GICC_BPR} and @p{0U}.
 *    @llrref{LLRQ_GIC_GIC_INIT_CPU_02}
 * 9. Call @p gic_write32() with the arguments @p gicc, @p{GICC_CTLR} and
 *    @p{GICC_CTLR_ENABLE | GICC_CTLR_EOIMODE}.
 *    @llrref{LLRQ_GIC_GIC_INIT_CPU_02}
 * 10. Call @p gic_vcpu_reset(). @llrref{LLRQ_GIC_GIC_INIT_CPU_03}
 * 11. Call @p gic_write32() with the arguments @p gich, @p{GICH_HCR} and
 *     @p{GICH_HCR_EN}. @llrref{LLRQ_GIC_GIC_INIT_CPU_03}
 *
 * @calls
 * - gic_write32()
 * - gic_write8()
 * - gic_vcpu_reset()
 */
void gic_init_cpu(void)
{
    gic_write32(gicd, GICD_ICENABLER(0U), 0xFFFFFFFFU);
    gic_write32(gicd, GICD_ICPENDR0, 0xFFFFFFFFU);
    gic_write32(gicd, GICD_ICACTIVER0, 0xFFFFFFFFU);
    gic_write8(gicd, GICD_IPRIORITYR(HV_IRQ_VTIMER), HOST_PRIORITY);
    gic_write8(gicd, GICD_IPRIORITYR(IRQ_MAINTENANCE), HOST_PRIORITY);
    gic_write32(gicd, GICD_ISENABLER0, HOST_IRQS);

    gic_write32(gicc, GICC_PMR, 0xFFU);
    gic_write32(gicc, GICC_BPR, 0U);
    gic_write32(gicc, GICC_CTLR, GICC_CTLR_ENABLE | GICC_CTLR_EOIMODE);
    gic_vcpu_reset();
    gic_write32(gich, GICH_HCR, GICH_HCR_EN);
}

/**
 * @funcname gic_cpu_off
 *
 * @description
 * Stops this CPU's interrupts (a stopped VM, a parked vCPU, a fatal error).
 *
 * @globals
 * @table
 * @row{gicc, uint64_t, The CPU interface's address}
 * @row{gicd, uint64_t, The distributor's address}
 * @row{gich, uint64_t, The virtual interface control's address}
 * @row{nb_lrs, uint32_t, The number of list registers (0 before gic_init())}
 * @endtable
 *
 * @locals
 * None.
 *
 * @hlr
 * - @hlrid{HLRQ_GIC_GIC_CPU_OFF_01}: @p gic_cpu_off() shall stop the interrupts
 *   of the calling CPU.
 *   @traced_from{SRQ_HV_CPU_007}
 *   @traces_to{LLRQ_GIC_GIC_CPU_OFF_01}
 *
 * @llr
 * - @llrid{LLRQ_GIC_GIC_CPU_OFF_01}: If and only if @p nb_lrs is not 0,
 *   @p gic_cpu_off() shall write with @p gic_write32(), in this order: 0 to
 *   @p{GICH_HCR} of the virtual interface, 0 to @p{GICC_CTLR} of the CPU
 *   interface and @p{HOST_IRQS} to @p{GICD_ICENABLER(0)} of the distributor.
 *   @traced_from{HLRQ_GIC_GIC_CPU_OFF_01}
 *
 * @design
 * 1. If @p nb_lrs is not equal to @p{0U}: @llrref{LLRQ_GIC_GIC_CPU_OFF_01}
 *    1. Call @p gic_write32() with the arguments @p gich, @p{GICH_HCR} and
 *       @p{0U}.
 *    2. Call @p gic_write32() with the arguments @p gicc, @p{GICC_CTLR} and
 *       @p{0U}.
 *    3. Call @p gic_write32() with the arguments @p gicd,
 *       @p{GICD_ICENABLER(0U)} and @p{HOST_IRQS}.
 *
 * @calls
 * - gic_write32()
 */
void gic_cpu_off(void)
{
    if (nb_lrs != 0U) {
        gic_write32(gich, GICH_HCR, 0U);
        gic_write32(gicc, GICC_CTLR, 0U);
        gic_write32(gicd, GICD_ICENABLER(0U), HOST_IRQS);
    }
}

/**
 * @funcname gic_vcpu_reset
 *
 * @description
 * Resets the guest's interrupt state as at power-on: empty list registers, no
 * active priorities, the virtual CPU interface off, and the physical timer and
 * maintenance interrupts neither pending nor active.
 *
 * @globals
 * @table
 * @row{gicd, uint64_t, The distributor's address}
 * @row{gich, uint64_t, The virtual interface control's address}
 * @row{nb_lrs, uint32_t, The number of list registers (0 before gic_init())}
 * @endtable
 *
 * @locals
 * @table
 * @row{i, uint32_t, The index of a list register}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_GIC_GIC_VCPU_RESET_01}: @p gic_vcpu_reset() shall reset the
 *   interrupt state of the guest as at power-on: no interrupt listed or active,
 *   the virtual CPU interface off, and the timer and maintenance interrupts
 *   neither pending nor active.
 *   @traced_from{SRQ_HV_INT_008, SRQ_HV_VM_004}
 *   @traces_to{LLRQ_GIC_GIC_VCPU_RESET_01, LLRQ_GIC_GIC_VCPU_RESET_02}
 *
 * @llr
 * - @llrid{LLRQ_GIC_GIC_VCPU_RESET_01}: @p gic_vcpu_reset() shall write 0 with
 *   @p gic_write32() to @p{GICH_LR(i)} of the virtual interface for each @p i
 *   below @p nb_lrs.
 *   @traced_from{HLRQ_GIC_GIC_VCPU_RESET_01}
 * - @llrid{LLRQ_GIC_GIC_VCPU_RESET_02}: @p gic_vcpu_reset() shall then write
 *   with @p gic_write32() 0 to @p{GICH_APR} and to @p{GICH_VMCR} of the virtual
 *   interface, and @p{HOST_IRQS} to @p{GICD_ICPENDR0} and to
 *   @p{GICD_ICACTIVER0} of the distributor.
 *   @traced_from{HLRQ_GIC_GIC_VCPU_RESET_01}
 *
 * @design
 * 1. Set @p i to @p{0U}; then while @p i is less than @p nb_lrs, repeat (after
 *    each pass: increment @p i): @llrref{LLRQ_GIC_GIC_VCPU_RESET_01}
 *    1. Call @p gic_write32() with the arguments @p gich, @p{GICH_LR(i)} and
 *       @p{0U}.
 * 2. Call @p gic_write32() with the arguments @p gich, @p{GICH_APR} and @p{0U}.
 *    @llrref{LLRQ_GIC_GIC_VCPU_RESET_02}
 * 3. Call @p gic_write32() with the arguments @p gich, @p{GICH_VMCR} and
 *    @p{0U}. @llrref{LLRQ_GIC_GIC_VCPU_RESET_02}
 * 4. Call @p gic_write32() with the arguments @p gicd, @p{GICD_ICPENDR0} and
 *    @p{HOST_IRQS}. @llrref{LLRQ_GIC_GIC_VCPU_RESET_02}
 * 5. Call @p gic_write32() with the arguments @p gicd, @p{GICD_ICACTIVER0} and
 *    @p{HOST_IRQS}. @llrref{LLRQ_GIC_GIC_VCPU_RESET_02}
 *
 * @calls
 * - gic_write32()
 */
void gic_vcpu_reset(void)
{
    for (uint32_t i = 0U; i < nb_lrs; i++) {
        gic_write32(gich, GICH_LR(i), 0U);
    }
    gic_write32(gich, GICH_APR, 0U);
    gic_write32(gich, GICH_VMCR, 0U);
    gic_write32(gicd, GICD_ICPENDR0, HOST_IRQS);
    gic_write32(gicd, GICD_ICACTIVER0, HOST_IRQS);
}

/**
 * @funcname gic_update
 *
 * @description
 * Gives the guest its pending timer tick if its distributor lets it have one,
 * or takes back a tick it hasn't taken yet if it has disabled the interrupt.
 * Called after each change of either.
 *
 * @params
 * @table
 * @row{vm, hv_vm_t *, [in,out] The VM of this CPU.}
 * @endtable
 *
 * @globals
 * @table
 * @row{gich, uint64_t, The virtual interface control's address}
 * @endtable
 *
 * @locals
 * @table
 * @row{lr, uint32_t, List register 0}
 * @row{enabled, bool, Whether the guest lets the timer interrupt through}
 * @row{priority, uint32_t, The guest's priority of the timer interrupt}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_GIC_GIC_UPDATE_01}: @p gic_update() shall give the guest its
 *   pending timer interrupt when its distributor lets it have one, with its
 *   priority, and take back an interrupt that it has not taken when it disables
 *   it.
 *   @traced_from{SRQ_HV_INT_004, SRQ_HV_INT_009}
 *   @traces_to{LLRQ_GIC_GIC_UPDATE_01, LLRQ_GIC_GIC_UPDATE_02,
 *     LLRQ_GIC_GIC_UPDATE_03}
 *
 * @llr
 * - @llrid{LLRQ_GIC_GIC_UPDATE_01}: If @p timer_pending of the VM is true,
 *   @p vgicd_timer_enabled() returns true for the distributor of the VM and the
 *   bits @p{GICH_LR_STATE} of the register @p{GICH_LR(0)} (@p gic_read32()) are
 *   0, @p gic_update() shall write (@p gic_write32()) to @p{GICH_LR(0)} the
 *   value @p{GICH_LR_PENDING | GICH_LR_EOI | HV_IRQ_VTIMER} with the result of
 *   @p vgicd_timer_priority() shifted right by 3 in the field at
 *   @p{GICH_LR_PRIORITY}, set @p timer_pending to false and increment
 *   @p timer_irqs of the VM.
 *   @traced_from{HLRQ_GIC_GIC_UPDATE_01}
 * - @llrid{LLRQ_GIC_GIC_UPDATE_02}: If @p vgicd_timer_enabled() returns false
 *   for the distributor of the VM and the bits @p{GICH_LR_STATE} of the
 *   register @p{GICH_LR(0)} are @p{GICH_LR_PENDING}, @p gic_update() shall
 *   write 0 to @p{GICH_LR(0)} with @p gic_write32() and set @p timer_pending of
 *   the VM to true.
 *   @traced_from{HLRQ_GIC_GIC_UPDATE_01}
 * - @llrid{LLRQ_GIC_GIC_UPDATE_03}: If @p vgicd_timer_enabled() returns true
 *   and @p timer_pending of the VM is false or the bits @p{GICH_LR_STATE} of
 *   @p{GICH_LR(0)} are not 0, or @p vgicd_timer_enabled() returns false and the
 *   bits @p{GICH_LR_STATE} of @p{GICH_LR(0)} are not @p{GICH_LR_PENDING},
 *   @p gic_update() shall leave @p{GICH_LR(0)}, @p timer_pending and
 *   @p timer_irqs as they are.
 *   @traced_from{HLRQ_GIC_GIC_UPDATE_01}
 *
 * @design
 * 1. Call @p gic_read32() with the arguments @p gich and @p{GICH_LR(0U)}, and
 *    store the result in @p lr. @llrref{LLRQ_GIC_GIC_UPDATE_01},
 *    @llrref{LLRQ_GIC_GIC_UPDATE_02}, @llrref{LLRQ_GIC_GIC_UPDATE_03}
 * 2. Call @p vgicd_timer_enabled() with the address of @p{vm->arch.gicd}, and
 *    store the result in @p enabled. @llrref{LLRQ_GIC_GIC_UPDATE_01},
 *    @llrref{LLRQ_GIC_GIC_UPDATE_02}, @llrref{LLRQ_GIC_GIC_UPDATE_03}
 * 3. If @p{vm->arch.timer_pending} is true and @p enabled is true and
 *    @p{(lr & GICH_LR_STATE)} is equal to @p{0U}:
 *    @llrref{LLRQ_GIC_GIC_UPDATE_01}, @llrref{LLRQ_GIC_GIC_UPDATE_03}
 *    1. Call @p vgicd_timer_priority() with the address of @p{vm->arch.gicd},
 *       and store the result in @p priority.
 *    2. Call @p gic_write32() with the arguments @p gich, @p{GICH_LR(0U)} and
 *       @p{GICH_LR_PENDING | GICH_LR_EOI | ((priority >> 3) <<
 *       GICH_LR_PRIORITY)} @p{| HV_IRQ_VTIMER}.
 *    3. Set @p{vm->arch.timer_pending} to @p false.
 *    4. Increment @p{vm->arch.timer_irqs}.
 * 4. Otherwise, if @p enabled is false and @p{(lr & GICH_LR_STATE)} is equal to
 *    @p{GICH_LR_PENDING}: @llrref{LLRQ_GIC_GIC_UPDATE_02},
 *    @llrref{LLRQ_GIC_GIC_UPDATE_03}
 *    1. Call @p gic_write32() with the arguments @p gich, @p{GICH_LR(0U)} and
 *       @p{0U}.
 *    2. Set @p{vm->arch.timer_pending} to @p true.
 *
 * @calls
 * - gic_read32()
 * - vgicd_timer_enabled()
 * - vgicd_timer_priority()
 * - gic_write32()
 */
void gic_update(hv_vm_t *vm)
{
    uint32_t lr = gic_read32(gich, GICH_LR(0U));
    bool enabled = vgicd_timer_enabled(&vm->arch.gicd);

    if (vm->arch.timer_pending && enabled && ((lr & GICH_LR_STATE) == 0U)) {
        uint32_t priority = vgicd_timer_priority(&vm->arch.gicd);

        gic_write32(gich, GICH_LR(0U), GICH_LR_PENDING | GICH_LR_EOI
                | ((priority >> 3) << GICH_LR_PRIORITY) | HV_IRQ_VTIMER);
        vm->arch.timer_pending = false;
        vm->arch.timer_irqs++;
    } else if (!enabled && ((lr & GICH_LR_STATE) == GICH_LR_PENDING)) {
        // Not taken: pending again until the guest enables it.
        gic_write32(gich, GICH_LR(0U), 0U);
        vm->arch.timer_pending = true;
    } else {
        // Nothing changes.
    }
}

/**
 * @funcname maintenance
 *
 * @description
 * Handles the maintenance interrupt: if the guest has ended its timer interrupt
 * (list register 0 empty, with its end of interrupt request), clears the list
 * register and deactivates the physical timer interrupt, which can then come
 * again.
 *
 * @params
 * @table
 * @row{vm, hv_vm_t *, [in,out] The VM of this CPU.}
 * @row{iar, uint32_t, [in] The maintenance interrupt's acknowledge value.}
 * @endtable
 *
 * @globals
 * @table
 * @row{gich, uint64_t, The virtual interface control's address}
 * @row{gicc, uint64_t, The CPU interface's address}
 * @endtable
 *
 * @locals
 * None.
 *
 * @hlr
 * - @hlrid{HLRQ_GIC_MAINTENANCE_01}: @p maintenance() shall end the timer
 *   interrupt of the host when the guest has ended it, so that each tick is
 *   delivered once.
 *   @traced_from{SRQ_HV_INT_010}
 *   @traces_to{LLRQ_GIC_MAINTENANCE_01, LLRQ_GIC_MAINTENANCE_02}
 *
 * @llr
 * - @llrid{LLRQ_GIC_MAINTENANCE_01}: If and only if bit 0 of the register
 *   @p{GICH_EISR0} (@p gic_read32()) is set, @p maintenance() shall write with
 *   @p gic_write32() 0 to @p{GICH_LR(0)} and @p{HV_IRQ_VTIMER} to @p{GICC_DIR}.
 *   @traced_from{HLRQ_GIC_MAINTENANCE_01}
 * - @llrid{LLRQ_GIC_MAINTENANCE_02}: @p maintenance() shall then write @p iar
 *   to @p{GICC_DIR} and call @p gic_update() once with @p vm.
 *   @traced_from{HLRQ_GIC_MAINTENANCE_01}
 *
 * @design
 * 1. If @p{(gic_read32(gich, GICH_EISR0) & 1U)} is not equal to @p{0U}:
 *    @llrref{LLRQ_GIC_MAINTENANCE_01}
 *    1. Call @p gic_write32() with the arguments @p gich, @p{GICH_LR(0U)} and
 *       @p{0U}.
 *    2. Call @p gic_write32() with the arguments @p gicc, @p{GICC_DIR} and
 *       @p{HV_IRQ_VTIMER}.
 * 2. Call @p gic_write32() with the arguments @p gicc, @p{GICC_DIR} and @p iar.
 *    @llrref{LLRQ_GIC_MAINTENANCE_02}
 * 3. Call @p gic_update() with the argument @p vm.
 *    @llrref{LLRQ_GIC_MAINTENANCE_02}
 *
 * @calls
 * - gic_read32()
 * - gic_write32()
 * - gic_update()
 */
static void maintenance(hv_vm_t *vm, uint32_t iar)
{
    if ((gic_read32(gich, GICH_EISR0) & 1U) != 0U) {
        gic_write32(gich, GICH_LR(0U), 0U);
        gic_write32(gicc, GICC_DIR, HV_IRQ_VTIMER);
    }
    gic_write32(gicc, GICC_DIR, iar);
    gic_update(vm);
}

/**
 * @funcname gic_handle_irq
 *
 * @description
 * Handles a physical interrupt taken while the guest of this CPU ran: the timer
 * tick goes to the guest, the maintenance interrupt ends it, anything else is
 * unexpected.
 *
 * @params
 * @table
 * @row{cpu, hv_cpu_t *, [in,out] This CPU.}
 * @endtable
 *
 * @globals
 * @table
 * @row{gicc, uint64_t, The CPU interface's address}
 * @endtable
 *
 * @locals
 * @table
 * @row{iar, uint32_t, The interrupt acknowledge value}
 * @row{irq, uint32_t, The interrupt ID}
 * @row{bit, uint32_t, The PPI's bit in irqs_logged, or 0}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_GIC_GIC_HANDLE_IRQ_01}: @p gic_handle_irq() shall give the tick
 *   of the virtual timer to the guest and handle the maintenance interrupt.
 *   @traced_from{SRQ_HV_INT_004, SRQ_HV_INT_010, SRQ_HV_TMR_007}
 *   @traces_to{LLRQ_GIC_GIC_HANDLE_IRQ_02, LLRQ_GIC_GIC_HANDLE_IRQ_03,
 *     LLRQ_GIC_GIC_HANDLE_IRQ_04}
 * - @hlrid{HLRQ_GIC_GIC_HANDLE_IRQ_02}: @p gic_handle_irq() shall ignore a
 *   spurious interrupt and report any other one, a banked one once, and go on.
 *   @traced_from{SRQ_HV_INT_011}
 *   @traces_to{LLRQ_GIC_GIC_HANDLE_IRQ_01, LLRQ_GIC_GIC_HANDLE_IRQ_02,
 *     LLRQ_GIC_GIC_HANDLE_IRQ_05, LLRQ_GIC_GIC_HANDLE_IRQ_06,
 *     LLRQ_GIC_GIC_HANDLE_IRQ_07, LLRQ_GIC_GIC_HANDLE_IRQ_08}
 *
 * @llr
 * - @llrid{LLRQ_GIC_GIC_HANDLE_IRQ_01}: If the ID (the bits @p{GICC_IAR_ID} of
 *   the register @p{GICC_IAR}, read once with @p gic_read32()) is
 *   @p{GIC_SPURIOUS} or more, @p gic_handle_irq() shall return without writing
 *   a register.
 *   @traced_from{HLRQ_GIC_GIC_HANDLE_IRQ_02}
 * - @llrid{LLRQ_GIC_GIC_HANDLE_IRQ_02}: If the ID is less than
 *   @p{GIC_SPURIOUS}, @p gic_handle_irq() shall write the value read from
 *   @p{GICC_IAR} to @p{GICC_EOIR} with @p gic_write32().
 *   @traced_from{HLRQ_GIC_GIC_HANDLE_IRQ_01, HLRQ_GIC_GIC_HANDLE_IRQ_02}
 * - @llrid{LLRQ_GIC_GIC_HANDLE_IRQ_03}: If the ID is @p{HV_IRQ_VTIMER},
 *   @p gic_handle_irq() shall set @p timer_pending of the VM of the CPU to true
 *   and call @p gic_update() once with that VM.
 *   @traced_from{HLRQ_GIC_GIC_HANDLE_IRQ_01}
 * - @llrid{LLRQ_GIC_GIC_HANDLE_IRQ_04}: If the ID is @p{IRQ_MAINTENANCE},
 *   @p gic_handle_irq() shall call @p maintenance() once with the VM of the CPU
 *   and the value read from @p{GICC_IAR}.
 *   @traced_from{HLRQ_GIC_GIC_HANDLE_IRQ_01}
 * - @llrid{LLRQ_GIC_GIC_HANDLE_IRQ_05}: If the ID is less than @p{GIC_SPURIOUS}
 *   and is neither @p{HV_IRQ_VTIMER} nor @p{IRQ_MAINTENANCE},
 *   @p gic_handle_irq() shall write the value read from @p{GICC_IAR} to
 *   @p{GICC_DIR}.
 *   @traced_from{HLRQ_GIC_GIC_HANDLE_IRQ_02}
 * - @llrid{LLRQ_GIC_GIC_HANDLE_IRQ_06}: If the ID is neither @p{HV_IRQ_VTIMER}
 *   nor @p{IRQ_MAINTENANCE}, is less than @p{PPIS} and its bit is not set in
 *   @p irqs_logged of the CPU, @p gic_handle_irq() shall set that bit and call
 *   @p hv_printf() once with @p{"[hv] CPU %%u: unexpected interrupt %%u\n"},
 *   the index of the CPU and the ID.
 *   @traced_from{HLRQ_GIC_GIC_HANDLE_IRQ_02}
 * - @llrid{LLRQ_GIC_GIC_HANDLE_IRQ_07}: If the ID is neither @p{HV_IRQ_VTIMER}
 *   nor @p{IRQ_MAINTENANCE}, is @p{PPIS} or more and is less than
 *   @p{GIC_SPURIOUS}, @p gic_handle_irq() shall call @p hv_printf() once with
 *   @p{"[hv] CPU %%u: unexpected interrupt %%u\n"}, the index of the CPU and
 *   the ID.
 *   @traced_from{HLRQ_GIC_GIC_HANDLE_IRQ_02}
 * - @llrid{LLRQ_GIC_GIC_HANDLE_IRQ_08}: If the ID is neither @p{HV_IRQ_VTIMER}
 *   nor @p{IRQ_MAINTENANCE}, is less than @p{PPIS} and its bit is set in
 *   @p irqs_logged of the CPU, @p gic_handle_irq() shall leave @p irqs_logged
 *   as it is and not call @p hv_printf().
 *   @traced_from{HLRQ_GIC_GIC_HANDLE_IRQ_02}
 *
 * @design
 * 1. Call @p gic_read32() with the arguments @p gicc and @p{GICC_IAR}, and
 *    store the result in @p iar. @llrref{LLRQ_GIC_GIC_HANDLE_IRQ_01},
 *    @llrref{LLRQ_GIC_GIC_HANDLE_IRQ_02}, @llrref{LLRQ_GIC_GIC_HANDLE_IRQ_03},
 *    @llrref{LLRQ_GIC_GIC_HANDLE_IRQ_04}, @llrref{LLRQ_GIC_GIC_HANDLE_IRQ_05},
 *    @llrref{LLRQ_GIC_GIC_HANDLE_IRQ_06}, @llrref{LLRQ_GIC_GIC_HANDLE_IRQ_07},
 *    @llrref{LLRQ_GIC_GIC_HANDLE_IRQ_08}
 * 2. Set @p irq to @p{iar & GICC_IAR_ID}. @llrref{LLRQ_GIC_GIC_HANDLE_IRQ_01},
 *    @llrref{LLRQ_GIC_GIC_HANDLE_IRQ_02}, @llrref{LLRQ_GIC_GIC_HANDLE_IRQ_03},
 *    @llrref{LLRQ_GIC_GIC_HANDLE_IRQ_04}, @llrref{LLRQ_GIC_GIC_HANDLE_IRQ_05},
 *    @llrref{LLRQ_GIC_GIC_HANDLE_IRQ_06}, @llrref{LLRQ_GIC_GIC_HANDLE_IRQ_07},
 *    @llrref{LLRQ_GIC_GIC_HANDLE_IRQ_08}
 * 3. If @p irq is greater than or equal to @p{GIC_SPURIOUS}:
 *    @llrref{LLRQ_GIC_GIC_HANDLE_IRQ_01}
 *    1. Return.
 * 4. Call @p gic_write32() with the arguments @p gicc, @p{GICC_EOIR} and
 *    @p iar. @llrref{LLRQ_GIC_GIC_HANDLE_IRQ_02}
 * 5. If @p irq is equal to @p{HV_IRQ_VTIMER}:
 *    @llrref{LLRQ_GIC_GIC_HANDLE_IRQ_03}
 *    1. Set @p{cpu->vcpu.vm->arch.timer_pending} to @p true.
 *    2. Call @p gic_update() with the argument @p{cpu->vcpu.vm}.
 * 6. Otherwise, if @p irq is equal to @p{IRQ_MAINTENANCE}:
 *    @llrref{LLRQ_GIC_GIC_HANDLE_IRQ_04}
 *    1. Call @p maintenance() with the arguments @p{cpu->vcpu.vm} and @p iar.
 * 7. Otherwise: @llrref{LLRQ_GIC_GIC_HANDLE_IRQ_05},
 *    @llrref{LLRQ_GIC_GIC_HANDLE_IRQ_06}, @llrref{LLRQ_GIC_GIC_HANDLE_IRQ_07},
 *    @llrref{LLRQ_GIC_GIC_HANDLE_IRQ_08}
 *    1. Call @p gic_write32() with the arguments @p gicc, @p{GICC_DIR} and
 *       @p iar. @llrref{LLRQ_GIC_GIC_HANDLE_IRQ_05}
 *    2. If @p irq is less than @p{PPIS}: @llrref{LLRQ_GIC_GIC_HANDLE_IRQ_06},
 *       @llrref{LLRQ_GIC_GIC_HANDLE_IRQ_08}
 *       1. Set @p bit to @p{(uint32_t) 1U << irq}.
 *    3. Otherwise: @llrref{LLRQ_GIC_GIC_HANDLE_IRQ_07}
 *       1. Set @p bit to @p{0U}.
 *    4. If @p bit is not equal to @p{0U} and @p{(cpu->arch.irqs_logged & bit)}
 *       is equal to @p{0U}: @llrref{LLRQ_GIC_GIC_HANDLE_IRQ_06},
 *       @llrref{LLRQ_GIC_GIC_HANDLE_IRQ_08}
 *       1. Set the bits @p bit in @p{cpu->arch.irqs_logged}.
 *       2. Call @p hv_printf() with the arguments
 *          @p{"[hv] CPU %%u: unexpected interrupt %%u\n"}, @p{cpu->index} and
 *          @p irq.
 *    5. Otherwise, if @p irq is greater than or equal to @p{PPIS}:
 *       @llrref{LLRQ_GIC_GIC_HANDLE_IRQ_07},
 *       @llrref{LLRQ_GIC_GIC_HANDLE_IRQ_08}
 *       1. Call @p hv_printf() with the arguments
 *          @p{"[hv] CPU %%u: unexpected interrupt %%u\n"}, @p{cpu->index} and
 *          @p irq.
 *
 * @calls
 * - gic_read32()
 * - gic_write32()
 * - gic_update()
 * - maintenance()
 * - hv_printf()
 */
void gic_handle_irq(hv_cpu_t *cpu)
{
    uint32_t iar = gic_read32(gicc, GICC_IAR);
    uint32_t irq = iar & GICC_IAR_ID;

    if (irq >= GIC_SPURIOUS) {
        return;
    }
    // Priority drop only: deactivation is separate (EOImode).
    gic_write32(gicc, GICC_EOIR, iar);
    if (irq == HV_IRQ_VTIMER) {
        // Stays active until the guest's end of interrupt (maintenance()).
        cpu->vcpu.vm->arch.timer_pending = true;
        gic_update(cpu->vcpu.vm);
    } else if (irq == IRQ_MAINTENANCE) {
        maintenance(cpu->vcpu.vm, iar);
    } else {
        uint32_t bit;

        gic_write32(gicc, GICC_DIR, iar);
        if (irq < PPIS) {
            bit = (uint32_t) 1U << irq;
        } else {
            bit = 0U;
        }

        if ((bit != 0U) && ((cpu->arch.irqs_logged & bit) == 0U)) {
            cpu->arch.irqs_logged |= bit;
            hv_printf("[hv] CPU %u: unexpected interrupt %u\n", cpu->index,
                      irq);
        } else if (irq >= PPIS) {
            hv_printf("[hv] CPU %u: unexpected interrupt %u\n", cpu->index,
                      irq);
        } else {
            // Reported before.
        }
    }
}
