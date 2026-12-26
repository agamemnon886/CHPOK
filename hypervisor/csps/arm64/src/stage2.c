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
 * hypervisor/arch/arm64/stage2.c (the code of the processor architecture is in
 * hypervisor/csps); memset() of the library shared with the kernel replaces
 * hv_memset().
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
 * Modified by Kirill Brazhnikov, 2026-12-24: if and else instead of the
 * conditional operator.
 *
 * Modified by Kirill Brazhnikov, 2026-12-25: HV_TABLE_ENTRIES of <hv/hv.h> for
 * ENTRIES.
 */

/**
 * @file
 * Stage-2 translation of a VM: guest-physical addresses (32 bits, 4 KiB
 * granule, starting at level 1) to host-physical ones. The GIC CPU interface
 * (0x08010000-0x08011FFF) is the host's GICV, a PL011 passed through
 * (0x09000000, 0x09040000) is the host's PL011, and the VM's RAM
 * (0x40000000 on) is mapped in 2 MiB blocks. Nothing else is mapped: the
 * distributor, the emulated PL011s and the RTC exit to the hypervisor
 * (mmio.c), any other access stops the VM.
 */

#include <arch/internal.h>

/**
 * @funcname table_pa
 *
 * @description
 * Returns the physical address of a stage-2 table (identity-mapped).
 *
 * @params
 * @table
 * @row{table, const uint64_t *, [in] The table.}
 * @endtable
 *
 * @return Its physical address.
 *
 * @globals
 * None.
 *
 * @locals
 * None.
 *
 * @hlr
 * - @hlrid{HLRQ_STAGE2_TABLE_PA_01}: @p table_pa() shall give the physical
 *   address of a stage 2 table, which the hypervisor maps at the same address.
 *   @traced_from{SRQ_HV_MEM_001}
 *   @traces_to{LLRQ_STAGE2_TABLE_PA_01}
 *
 * @llr
 * - @llrid{LLRQ_STAGE2_TABLE_PA_01}: @p table_pa() shall return the address of
 *   the table.
 *   @traced_from{HLRQ_STAGE2_TABLE_PA_01}
 *
 * @design
 * 1. Return @p{(uint64_t) (uintptr_t) table}. @llrref{LLRQ_STAGE2_TABLE_PA_01}
 *
 * @calls
 * None.
 */
/*
 * MISRA C:2025 Rule 11.4 deviation (table_pa()): the tables are given to
 * the MMU by their physical addresses (identity-mapped), converted from
 * pointers.
 */
static uint64_t table_pa(const uint64_t *table)
{
    return (uint64_t) (uintptr_t) table;
}

/**
 * @funcname index_of
 *
 * @description
 * Returns the index of an address in a table of a level.
 *
 * @params
 * @table
 * @row{address, uint64_t, [in] The address.}
 * @row{shift, uint32_t, [in] The shift of the level.}
 * @endtable
 *
 * @return The index, 0-511.
 *
 * @globals
 * None.
 *
 * @locals
 * None.
 *
 * @hlr
 * - @hlrid{HLRQ_STAGE2_INDEX_OF_01}: @p index_of() shall give the index of an
 *   address in a table of a level.
 *   @traced_from{SRQ_HV_MEM_001}
 *   @traces_to{LLRQ_STAGE2_INDEX_OF_01}
 *
 * @llr
 * - @llrid{LLRQ_STAGE2_INDEX_OF_01}: @p index_of() shall return @p address
 *   shifted right by @p shift bits and masked with @p{HV_TABLE_ENTRIES} minus
 *   1.
 *   @traced_from{HLRQ_STAGE2_INDEX_OF_01}
 *
 * @design
 * 1. Return @p{(uint32_t) ((address >> shift) & (HV_TABLE_ENTRIES - 1U))}.
 *    @llrref{LLRQ_STAGE2_INDEX_OF_01}
 *
 * @calls
 * None.
 */
static uint32_t index_of(uint64_t address, uint32_t shift)
{
    return (uint32_t) ((address >> shift) & (HV_TABLE_ENTRIES - 1U));
}

/**
 * @funcname map_device
 *
 * @description
 * Maps a 4 KiB guest-physical page to a host-physical device page (device
 * memory, not executable).
 *
 * @params
 * @table
 * @row{t, stage2_tables_t *, [in] The VM's tables.}
 * @row{ipa, uint64_t, [in] The guest-physical page.}
 * @row{pa, uint64_t, [in] The host-physical page.}
 * @endtable
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{l3, uint64_t *, The level 3 table of the page: the GIC's or the UARTs'}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_STAGE2_MAP_DEVICE_01}: @p map_device() shall map a 4 KiB guest
 *   physical page to a device page of the host, as device memory, not
 *   executable.
 *   @traced_from{SRQ_HV_MEM_003}
 *   @traces_to{LLRQ_STAGE2_MAP_DEVICE_01, LLRQ_STAGE2_MAP_DEVICE_02}
 *
 * @llr
 * - @llrid{LLRQ_STAGE2_MAP_DEVICE_01}: If @p index_of() gives the same level 2
 *   index for @p ipa as for @p{HV_GUEST_GICD}, @p map_device() shall set the
 *   entry of the table @p l3_gic at the level 3 index of @p ipa (@p index_of())
 *   to @p pa with @p{S2_DEVICE}.
 *   @traced_from{HLRQ_STAGE2_MAP_DEVICE_01}
 * - @llrid{LLRQ_STAGE2_MAP_DEVICE_02}: If @p index_of() gives another level 2
 *   index for @p ipa than for @p{HV_GUEST_GICD}, @p map_device() shall set the
 *   entry of the table @p l3_uart at the level 3 index of @p ipa (@p
 *   index_of()) to @p pa with @p{S2_DEVICE}.
 *   @traced_from{HLRQ_STAGE2_MAP_DEVICE_01}
 *
 * @design
 * 1. If @p{index_of(ipa, L2_SHIFT)} is equal to @p{index_of(HV_GUEST_GICD,
 *    L2_SHIFT)}: @llrref{LLRQ_STAGE2_MAP_DEVICE_01}
 *    1. Set @p l3 to @p{t->l3_gic}.
 * 2. Otherwise: @llrref{LLRQ_STAGE2_MAP_DEVICE_02}
 *    1. Set @p l3 to @p{t->l3_uart}.
 * 3. Set @p{l3[index_of(ipa, L3_SHIFT)]} to @p{pa | S2_DEVICE}.
 *    @llrref{LLRQ_STAGE2_MAP_DEVICE_01}, @llrref{LLRQ_STAGE2_MAP_DEVICE_02}
 *
 * @calls
 * - index_of()
 */
static void map_device(stage2_tables_t *t, uint64_t ipa, uint64_t pa)
{
    uint64_t *l3;

    if (index_of(ipa, L2_SHIFT) == index_of(HV_GUEST_GICD, L2_SHIFT)) {
        l3 = t->l3_gic;
    } else {
        l3 = t->l3_uart;
    }

    l3[index_of(ipa, L3_SHIFT)] = pa | S2_DEVICE;
}

/**
 * @funcname stage2_build
 *
 * @description
 * Builds the stage-2 tables of a VM, once its RAM is placed and its UARTs are
 * set up.
 *
 * @params
 * @table
 * @row{vm, const hv_vm_t *, [in] The VM.}
 * @row{gicv, uint64_t, [in] The physical address of the host's virtual CPU
 *   interface.}
 * @endtable
 *
 * @return The VM's VTTBR_EL2: the tables and the VMID (VM index + 1).
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{tables, static stage2_tables_t[HV_MAX_VMS], The tables of the VMs}
 * @row{t, stage2_tables_t *, The tables of this VM}
 * @row{blocks, uint64_t, The number of 2 MiB blocks of RAM}
 * @row{uarts, const uint64_t[2], The guest-physical pages of the two PL011s}
 * @row{offset, uint64_t, The offset of a GICC page}
 * @row{uart, const hv_vuart_t *, A guest UART}
 * @row{i, uint64_t, The index of a UART (uint32_t) or of a RAM block
 *   (uint64_t)}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_STAGE2_STAGE2_BUILD_01}: @p stage2_build() shall build the
 *   stage 2 tables of a VM: its RAM at guest physical address @p{0x40000000}
 *   with 2 MiB blocks of its host RAM, and the device pages that it uses
 *   directly, and nothing else.
 *   @traced_from{SRQ_HV_MEM_001, SRQ_HV_MEM_006, SRQ_HV_VM_002, SRQ_HV_VM_009}
 *   @traces_to{LLRQ_STAGE2_STAGE2_BUILD_01, LLRQ_STAGE2_STAGE2_BUILD_04,
 *     LLRQ_STAGE2_STAGE2_BUILD_05}
 * - @hlrid{HLRQ_STAGE2_STAGE2_BUILD_02}: @p stage2_build() shall map the
 *   virtual CPU interface of the GIC as the guest's CPU interface, and the
 *   PL011s that are passed through.
 *   @traced_from{SRQ_HV_MEM_003, SRQ_HV_INT_008}
 *   @traces_to{LLRQ_STAGE2_STAGE2_BUILD_02, LLRQ_STAGE2_STAGE2_BUILD_03}
 *
 * @llr
 * - @llrid{LLRQ_STAGE2_STAGE2_BUILD_01}: @p stage2_build() shall set every byte
 *   of the tables of the VM, by its index, to 0 with @p memset(), and then set,
 *   with @p{DESC_TABLE}, the level 1 entry of @p{HV_GUEST_GICD} to the address
 *   of @p l2_devices, the level 1 entry of @p{HV_GUEST_RAM} to the address of
 *   @p l2_ram, the entry of @p l2_devices for @p{HV_GUEST_GICD} to the address
 *   of @p l3_gic, and the entry of @p l2_devices for @p{HV_GUEST_UART0} to the
 *   address of @p l3_uart (@p index_of(), @p table_pa()).
 *   @traced_from{HLRQ_STAGE2_STAGE2_BUILD_01}
 * - @llrid{LLRQ_STAGE2_STAGE2_BUILD_02}: For each offset below
 *   @p{HV_GUEST_GICC_SIZE}, in steps of @p{HV_PAGE_SIZE}, @p stage2_build()
 *   shall call @p map_device() once with the tables, @p{HV_GUEST_GICC} plus the
 *   offset and @p gicv plus the offset.
 *   @traced_from{HLRQ_STAGE2_STAGE2_BUILD_02}
 * - @llrid{LLRQ_STAGE2_STAGE2_BUILD_03}: If and only if @p passthrough of UART
 *   0 or 1 of the VM is true, @p stage2_build() shall call @p map_device() once
 *   for that UART with the tables, @p{HV_GUEST_UART0} for UART 0 or
 *   @p{HV_GUEST_UART1} for UART 1, and the result of @p hv_uart_base() for the
 *   host port of the UART.
 *   @traced_from{HLRQ_STAGE2_STAGE2_BUILD_02}
 * - @llrid{LLRQ_STAGE2_STAGE2_BUILD_04}: For each @p i that is less than the
 *   memory size of the configuration shifted right by @p{L2_SHIFT} and less
 *   than @p{HV_TABLE_ENTRIES}, @p stage2_build() shall set entry @p i of
 *   @p l2_ram to the RAM base of the VM plus @p i shifted left by @p{L2_SHIFT},
 *   with @p{S2_RAM}.
 *   @traced_from{HLRQ_STAGE2_STAGE2_BUILD_01}
 * - @llrid{LLRQ_STAGE2_STAGE2_BUILD_05}: @p stage2_build() shall then call
 *   @p arm64_dsb_ish() and return the index of the VM plus 1, shifted left by
 *   @p{VTTBR_VMID_SHIFT}, with the address of the level 1 table (@p
 *   table_pa()).
 *   @traced_from{HLRQ_STAGE2_STAGE2_BUILD_01}
 *
 * @design
 * 1. Set @p t to the address of @p{tables[vm->index]}.
 *    @llrref{LLRQ_STAGE2_STAGE2_BUILD_01},
 *    @llrref{LLRQ_STAGE2_STAGE2_BUILD_02},
 *    @llrref{LLRQ_STAGE2_STAGE2_BUILD_03},
 *    @llrref{LLRQ_STAGE2_STAGE2_BUILD_04}, @llrref{LLRQ_STAGE2_STAGE2_BUILD_05}
 * 2. Set @p blocks to @p{vm->config->memory_size >> L2_SHIFT}.
 *    @llrref{LLRQ_STAGE2_STAGE2_BUILD_04}
 * 3. Set @p uarts to @p{{ HV_GUEST_UART0, HV_GUEST_UART1 }}.
 *    @llrref{LLRQ_STAGE2_STAGE2_BUILD_03}
 * 4. Call @p memset() with the arguments @p t, @p 0 and @p{sizeof(*t)}.
 *    @llrref{LLRQ_STAGE2_STAGE2_BUILD_01}
 * 5. Set @p{t->l1[index_of(HV_GUEST_GICD, L1_SHIFT)]} to
 *    @p{table_pa(t->l2_devices) | DESC_TABLE}.
 *    @llrref{LLRQ_STAGE2_STAGE2_BUILD_01}
 * 6. Set @p{t->l1[index_of(HV_GUEST_RAM, L1_SHIFT)]} to
 *    @p{table_pa(t->l2_ram) | DESC_TABLE}. @llrref{LLRQ_STAGE2_STAGE2_BUILD_01}
 * 7. Set @p{t->l2_devices[index_of(HV_GUEST_GICD, L2_SHIFT)]} to
 *    @p{table_pa(t->l3_gic) | DESC_TABLE}. @llrref{LLRQ_STAGE2_STAGE2_BUILD_01}
 * 8. Set @p{t->l2_devices[index_of(HV_GUEST_UART0, L2_SHIFT)]} to
 *    @p{table_pa(t->l3_uart) | DESC_TABLE}.
 *    @llrref{LLRQ_STAGE2_STAGE2_BUILD_01}
 * 9. Set @p offset to @p{0U}; then while @p offset is less than
 *    @p{HV_GUEST_GICC_SIZE}, repeat (after each pass: add @p{HV_PAGE_SIZE} to
 *    @p offset): @llrref{LLRQ_STAGE2_STAGE2_BUILD_02}
 *    1. Call @p map_device() with the arguments @p t,
 *       @p{HV_GUEST_GICC + offset} and @p{gicv + offset}.
 * 10. Set @p i to @p{0U}; then while @p i is less than @p{2U}, repeat (after
 *     each pass: increment @p i): @llrref{LLRQ_STAGE2_STAGE2_BUILD_03}
 *     1. Set @p uart to the address of @p{vm->arch.uart[i]}.
 *     2. If @p{uart->passthrough} is true:
 *        1. Call @p map_device() with the arguments @p t, @p{uarts[i]} and
 *           @p{hv_uart_base(uart->host_port)}.
 * 11. Set @p i to @p{0U}; then while @p i is less than @p blocks and @p i is
 *     less than @p{HV_TABLE_ENTRIES}, repeat (after each pass: increment @p i):
 *     @llrref{LLRQ_STAGE2_STAGE2_BUILD_04}
 *     1. Set @p{t->l2_ram[i]} to @p{(vm->ram_base + (i << L2_SHIFT)) | S2_RAM}.
 * 12. Call @p arm64_dsb_ish(). @llrref{LLRQ_STAGE2_STAGE2_BUILD_05}
 * 13. Return
 *     @p{((uint64_t) (vm->index + 1U) << VTTBR_VMID_SHIFT) | table_pa(t->l1)}.
 *     @llrref{LLRQ_STAGE2_STAGE2_BUILD_05}
 *
 * @calls
 * - memset()
 * - index_of()
 * - table_pa()
 * - map_device()
 * - hv_uart_base()
 * - arm64_dsb_ish()
 */
uint64_t stage2_build(const hv_vm_t *vm, uint64_t gicv)
{
    static stage2_tables_t tables[HV_MAX_VMS] HV_ALIGNED(4096);
    stage2_tables_t *t = &tables[vm->index];
    uint64_t blocks = vm->config->memory_size >> L2_SHIFT;
    const uint64_t uarts[2] = { HV_GUEST_UART0, HV_GUEST_UART1 };

    (void) memset(t, 0, sizeof(*t));
    t->l1[index_of(HV_GUEST_GICD, L1_SHIFT)] = table_pa(t->l2_devices)
                                               | DESC_TABLE;
    t->l1[index_of(HV_GUEST_RAM, L1_SHIFT)] = table_pa(t->l2_ram)
                                              | DESC_TABLE;
    t->l2_devices[index_of(HV_GUEST_GICD, L2_SHIFT)] = table_pa(t->l3_gic)
                                                       | DESC_TABLE;
    t->l2_devices[index_of(HV_GUEST_UART0, L2_SHIFT)] =
        table_pa(t->l3_uart) | DESC_TABLE;

    // The guest's GIC CPU interface is the host's virtual CPU interface.
    for (uint64_t offset = 0U; offset < HV_GUEST_GICC_SIZE;
         offset += HV_PAGE_SIZE) {
        map_device(t, HV_GUEST_GICC + offset, gicv + offset);
    }
    for (uint32_t i = 0U; i < 2U; i++) {
        const hv_vuart_t *uart = &vm->arch.uart[i];

        if (uart->passthrough) {
            map_device(t, uarts[i], hv_uart_base(uart->host_port));
        }
    }
    for (uint64_t i = 0U; (i < blocks) && (i < HV_TABLE_ENTRIES); i++) {
        t->l2_ram[i] = (vm->ram_base + (i << L2_SHIFT)) | S2_RAM;
    }
    arm64_dsb_ish();
    return ((uint64_t) (vm->index + 1U) << VTTBR_VMID_SHIFT)
           | table_pa(t->l1);
}
