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
 * Modified by Kirill Brazhnikov, 2026-11-08: only the common part is left
 * (the RAM of the VMs); the loading of the image moved to the
 * architectures (arch/x86_64/multiboot.c), the names of the serial ports
 * too (hv_port_name()). Doxygen headers for the file and its functions.
 *
 * Modified by Kirill Brazhnikov, 2026-11-14: the macros, types and declarations
 * are in include/hv/hv.h, documented there.
 *
 * Modified by Kirill Brazhnikov, 2026-11-15: moved from hypervisor/src/vm.c
 * (the common code and its headers are in hypervisor/core).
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
 */

/**
 * @file
 * Virtual machines: their RAM, a contiguous host region after the
 * hypervisor, one VM after the other in configuration order. Each
 * architecture maps it to the guest (nested paging, stage 2) in
 * hv_arch_vm_init() and loads the image in vm_load().
 */

#include <hv/hv.h>

hv_vm_t hv_vms[HV_MAX_VMS];

/**
 * @funcname vm_print
 *
 * @description
 * Prints a message about a VM on the hypervisor console, prefixed with the
 * VM's name.
 *
 * @params
 * @table
 * @row{vm, const hv_vm_t *, [in] The VM.}
 * @row{message, const char *, [in] The message.}
 * @endtable
 *
 * @globals
 * None.
 *
 * @locals
 * None.
 *
 * @hlr
 * - @hlrid{HLRQ_VM_VM_PRINT_01}: @p vm_print() shall write a message about a VM
 *   to the console of the hypervisor, as one message, after the name of the VM.
 *   @traced_from{SRQ_HV_CON_003}
 *   @traces_to{LLRQ_VM_VM_PRINT_01}
 *
 * @llr
 * - @llrid{LLRQ_VM_VM_PRINT_01}: @p vm_print() shall call @p hv_printf() once
 *   with @p{"[hv] %%s: %%s\n"}, the name of the configuration of the VM and
 *   @p message.
 *   @traced_from{HLRQ_VM_VM_PRINT_01}
 *
 * @design
 * 1. Call @p hv_printf() with the arguments @p{"[hv] %%s: %%s\n"},
 *    @p{vm->config->name} and @p message. @llrref{LLRQ_VM_VM_PRINT_01}
 *
 * @calls
 * - hv_printf()
 */
void vm_print(const hv_vm_t *vm, const char *message)
{
    hv_printf("[hv] %s: %s\n", vm->config->name, message);
}

/**
 * @funcname align_up
 *
 * @description
 * Rounds a value up to a multiple of an alignment.
 *
 * @params
 * @table
 * @row{value, uint64_t, [in] The value.}
 * @row{alignment, uint64_t, [in] The alignment, a power of 2.}
 * @endtable
 *
 * @return value rounded up to a multiple of alignment.
 *
 * @globals
 * None.
 *
 * @locals
 * None.
 *
 * @hlr
 * - @hlrid{HLRQ_VM_ALIGN_UP_01}: @p align_up() shall give the smallest multiple
 *   of @p alignment that is not less than @p value, for an alignment that is a
 *   power of 2.
 *   @traced_from{SRQ_HV_VM_002}
 *   @traces_to{LLRQ_VM_ALIGN_UP_01}
 *
 * @llr
 * - @llrid{LLRQ_VM_ALIGN_UP_01}: @p align_up() shall return
 *   @p{(value + alignment - 1U) & ~(alignment - 1U)}.
 *   @traced_from{HLRQ_VM_ALIGN_UP_01}
 *
 * @design
 * 1. Return @p{(value + alignment - 1U) & ~(alignment - 1U)}.
 *    @llrref{LLRQ_VM_ALIGN_UP_01}
 *
 * @calls
 * None.
 */
static uint64_t align_up(uint64_t value, uint64_t alignment)
{
    return (value + alignment - 1U) & ~(alignment - 1U);
}

/**
 * @funcname hv_vms_init
 *
 * @description
 * Sets up the VMs of the configuration: their RAM, after the hypervisor in
 * configuration order, and what the architecture needs for each one. Stops
 * the hypervisor if the configuration doesn't fit.
 *
 * @params
 * @table
 * @row{ram_start, uint64_t, [in] The start of the host RAM.}
 * @row{ram_end, uint64_t, [in] The end of the host RAM.}
 * @endtable
 *
 * @globals
 * @table
 * @row{__hv_end, uint8_t[], The end of the hypervisor image (hv.lds)}
 * @row{hv_nb_vms, const uint32_t, The number of VMs}
 * @row{hv_vm_configs, const hv_vm_config_t[], The configuration of each VM}
 * @row{hv_vms, hv_vm_t[HV_MAX_VMS], The VMs}
 * @endtable
 *
 * @locals
 * @table
 * @row{base, uint64_t, The start of the VMs' RAM (the end of the hypervisor,
 *   aligned to a large page)}
 * @row{next, uint64_t, The start of the next VM's RAM}
 * @row{i, uint32_t, The index of the VM}
 * @row{size, uint64_t, The RAM size of a VM}
 * @row{needed, uint64_t, The RAM needed, in MiB}
 * @row{cfg, const hv_vm_config_t *, The configuration of a VM}
 * @row{vm, hv_vm_t *, The VM being set up}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_VM_HV_VMS_INIT_01}: @p hv_vms_init() shall set up every VM of
 *   the configuration, in the order of the configuration, with the part that
 *   its architecture needs.
 *   @traced_from{SRQ_HV_VM_001, SRQ_HV_CFG_001, SRQ_HV_CFG_006}
 *   @traces_to{LLRQ_VM_HV_VMS_INIT_06}
 * - @hlrid{HLRQ_VM_HV_VMS_INIT_02}: @p hv_vms_init() shall give each VM a
 *   region of RAM of the size of its configuration, the regions following each
 *   other in the order of the configuration from the end of the hypervisor
 *   image, rounded up to a large page, so that no region overlaps the
 *   hypervisor or another region.
 *   @traced_from{SRQ_HV_VM_002}
 *   @traces_to{LLRQ_VM_HV_VMS_INIT_05}
 * - @hlrid{HLRQ_VM_HV_VMS_INIT_03}: @p hv_vms_init() shall stop the hypervisor
 *   with a message, before it sets up any VM, if the configuration has too many
 *   VMs, a memory size that is zero, too large or not a multiple of a large
 *   page, or VMs that do not fit into the RAM of the host.
 *   @traced_from{SRQ_HV_VM_003, SRQ_HV_CFG_002}
 *   @traces_to{LLRQ_VM_HV_VMS_INIT_01, LLRQ_VM_HV_VMS_INIT_02,
 *     LLRQ_VM_HV_VMS_INIT_03, LLRQ_VM_HV_VMS_INIT_04}
 * - @hlrid{HLRQ_VM_HV_VMS_INIT_04}: @p hv_vms_init() shall report each VM on
 *   the console: its name, memory size, address, CPUs, console port and GDB
 *   port.
 *   @traced_from{SRQ_HV_BOOT_006}
 *   @traces_to{LLRQ_VM_HV_VMS_INIT_07}
 *
 * @llr
 * - @llrid{LLRQ_VM_HV_VMS_INIT_01}: If @p hv_nb_vms is greater than
 *   @p{HV_MAX_VMS}, @p hv_vms_init() shall call @p hv_fatal() with
 *   @p{"too many VMs in the configuration"}.
 *   @traced_from{HLRQ_VM_HV_VMS_INIT_03}
 * - @llrid{LLRQ_VM_HV_VMS_INIT_02}: If @p memory_size of one of the first
 *   @p hv_nb_vms elements of @p hv_vm_configs is 0, is greater than
 *   @p{HV_VM_MAX_MEMORY} or is not a multiple of @p{HV_LARGE_PAGE_SIZE},
 *   @p hv_vms_init() shall call @p hv_fatal() with
 *   @p{"bad VM memory size in the configuration"}.
 *   @traced_from{HLRQ_VM_HV_VMS_INIT_03}
 * - @llrid{LLRQ_VM_HV_VMS_INIT_03}: If the start of the RAM of the VMs (the
 *   result of @p align_up() for the address @p{__hv_end} and
 *   @p{HV_LARGE_PAGE_SIZE}) plus the sum of @p memory_size of the first
 *   @p hv_nb_vms elements of @p hv_vm_configs is greater than @p ram_end,
 *   @p hv_vms_init() shall call @p hv_printf() once with
 *   @p{"[hv] the VMs need %%lu MiB of RAM (QEMU: -m %%lu)\n"}, that end minus
 *   @p ram_start, shifted right by 20 bits, and the same number plus 16, and
 *   then @p hv_fatal() with @p{"not enough RAM"}.
 *   @traced_from{HLRQ_VM_HV_VMS_INIT_03}
 * - @llrid{LLRQ_VM_HV_VMS_INIT_04}: @p hv_vms_init() shall make the checks of
 *   the number of VMs, of every memory size and of the end of the RAM of the
 *   VMs before it writes an element of @p hv_vms or calls @p hv_arch_vm_init().
 *   @traced_from{HLRQ_VM_HV_VMS_INIT_03}
 * - @llrid{LLRQ_VM_HV_VMS_INIT_05}: @p hv_vms_init() shall set @p ram_base of
 *   @p{hv_vms[i]}, for each @p i less than @p hv_nb_vms, to the start of the
 *   RAM of the VMs (the result of @p align_up() for the address @p{__hv_end}
 *   and @p{HV_LARGE_PAGE_SIZE}) plus the sum of @p memory_size of the elements
 *   of @p hv_vm_configs before @p i.
 *   @traced_from{HLRQ_VM_HV_VMS_INIT_02}
 * - @llrid{LLRQ_VM_HV_VMS_INIT_06}: For each @p i less than @p hv_nb_vms, in
 *   order, @p hv_vms_init() shall set @p config of @p{hv_vms[i]} to the address
 *   of @p{hv_vm_configs[i]} and its @p index to @p i, and then call
 *   @p hv_arch_vm_init() once with the address of @p{hv_vms[i]}.
 *   @traced_from{HLRQ_VM_HV_VMS_INIT_01}
 * - @llrid{LLRQ_VM_HV_VMS_INIT_07}: After @p hv_arch_vm_init() for a VM,
 *   @p hv_vms_init() shall call @p hv_printf() once with @p{"[hv] %%s: %%lu MiB
 *   at 0x%%lx, %%u CPU(s) from CPU %%u, console %%s, GDB %%s\n"}, @p name and
 *   @p memory_size shifted right by 20 bits of its configuration, @p ram_base
 *   of the VM, @p nb_cpus of its configuration, @p first_cpu of the VM, and the
 *   results of @p hv_port_name() for @p console_port and @p gdb_port of its
 *   configuration.
 *   @traced_from{HLRQ_VM_HV_VMS_INIT_04}
 *
 * @design
 * 1. Call @p align_up() with the arguments @p{(uint64_t) (uintptr_t) __hv_end}
 *    and @p{HV_LARGE_PAGE_SIZE}, and store the result in @p base.
 *    @llrref{LLRQ_VM_HV_VMS_INIT_03}, @llrref{LLRQ_VM_HV_VMS_INIT_05}
 * 2. Set @p{next} to @p base. @llrref{LLRQ_VM_HV_VMS_INIT_03},
 *    @llrref{LLRQ_VM_HV_VMS_INIT_04}
 * 3. If @p hv_nb_vms is greater than @p{HV_MAX_VMS}:
 *    @llrref{LLRQ_VM_HV_VMS_INIT_01}, @llrref{LLRQ_VM_HV_VMS_INIT_04}
 *    1. Call @p hv_fatal() with the argument
 *       @p{"too many VMs in the configuration"}.
 * 4. Set @p i to @p{0U}; then while @p i is less than @p hv_nb_vms, repeat
 *    (after each pass: increment @p i): @llrref{LLRQ_VM_HV_VMS_INIT_02},
 *    @llrref{LLRQ_VM_HV_VMS_INIT_03}, @llrref{LLRQ_VM_HV_VMS_INIT_04}
 *    1. Set @p size to @p{hv_vm_configs[i].memory_size}.
 *    2. If @p size is equal to @p{0U} or @p size is greater than
 *       @p{HV_VM_MAX_MEMORY} or @p{(size % HV_LARGE_PAGE_SIZE)} is not equal to
 *       @p{0U}: @llrref{LLRQ_VM_HV_VMS_INIT_02}
 *       1. Call @p hv_fatal() with the argument
 *          @p{"bad VM memory size in the configuration"}.
 *    3. Add @p size to @p{next}.
 * 5. If @p{next} is greater than @p{ram_end}: @llrref{LLRQ_VM_HV_VMS_INIT_03},
 *    @llrref{LLRQ_VM_HV_VMS_INIT_04}
 *    1. Set @p needed to @p{(next - ram_start) >> 20}.
 *    2. Call @p hv_printf() with the arguments
 *       @p{"[hv] the VMs need %%lu MiB of RAM (QEMU: -m %%lu)\n"}, @p needed
 *       and @p{needed + 16U}.
 *    3. Call @p hv_fatal() with the argument @p{"not enough RAM"}.
 * 6. Set @p{next} to @p base. @llrref{LLRQ_VM_HV_VMS_INIT_05}
 * 7. Set @p i to @p{0U}; then while @p i is less than @p hv_nb_vms, repeat
 *    (after each pass: increment @p i): @llrref{LLRQ_VM_HV_VMS_INIT_05},
 *    @llrref{LLRQ_VM_HV_VMS_INIT_06}, @llrref{LLRQ_VM_HV_VMS_INIT_07}
 *    1. Set @p cfg to the address of @p{hv_vm_configs[i]}.
 *       @llrref{LLRQ_VM_HV_VMS_INIT_05}, @llrref{LLRQ_VM_HV_VMS_INIT_06},
 *       @llrref{LLRQ_VM_HV_VMS_INIT_07}
 *    2. Set @p vm to the address of @p{hv_vms[i]}.
 *       @llrref{LLRQ_VM_HV_VMS_INIT_05}, @llrref{LLRQ_VM_HV_VMS_INIT_06},
 *       @llrref{LLRQ_VM_HV_VMS_INIT_07}
 *    3. Set @p{vm->config} to @p cfg. @llrref{LLRQ_VM_HV_VMS_INIT_06}
 *    4. Set @p{vm->index} to @p i. @llrref{LLRQ_VM_HV_VMS_INIT_06}
 *    5. Set @p{vm->ram_base} to @p{next}. @llrref{LLRQ_VM_HV_VMS_INIT_05}
 *    6. Add @p{cfg->memory_size} to @p{next}. @llrref{LLRQ_VM_HV_VMS_INIT_05}
 *    7. Call @p hv_arch_vm_init() with the argument @p vm.
 *       @llrref{LLRQ_VM_HV_VMS_INIT_06}
 *    8. Call @p hv_printf() with the arguments
 *       @p{"[hv] %%s: %%lu MiB at 0x%%lx, %%u CPU(s) from CPU %%u, "}
 *       @p{"console %%s, GDB %%s\n"}, @p{cfg->name},
 *       @p{cfg->memory_size >> 20}, @p{vm->ram_base}, @p{cfg->nb_cpus},
 *       @p{vm->first_cpu}, @p{hv_port_name(cfg->console_port)} and
 *       @p{hv_port_name(cfg->gdb_port)}. @llrref{LLRQ_VM_HV_VMS_INIT_07}
 *
 * @calls
 * - align_up()
 * - hv_fatal()
 * - hv_printf()
 * - hv_arch_vm_init()
 * - hv_port_name()
 */
/*
 * MISRA C:2025 Rule 11.4 deviation (hv_vms_init()): the end of the
 * hypervisor is a linker address, converted to a host-physical address
 * (identity-mapped).
 */
void hv_vms_init(uint64_t ram_start, uint64_t ram_end)
{
    uint64_t base = align_up((uint64_t) (uintptr_t) __hv_end,
                             HV_LARGE_PAGE_SIZE);
    uint64_t next = base;

    // First check that the configuration fits, then set the VMs up.
    if (hv_nb_vms > HV_MAX_VMS) {
        hv_fatal("too many VMs in the configuration");
    }
    for (uint32_t i = 0U; i < hv_nb_vms; i++) {
        uint64_t size = hv_vm_configs[i].memory_size;

        if ((size == 0U) || (size > HV_VM_MAX_MEMORY)
            || ((size % HV_LARGE_PAGE_SIZE) != 0U)) {
            hv_fatal("bad VM memory size in the configuration");
        }
        next += size;
    }
    if (next > ram_end) {
        uint64_t needed = (next - ram_start) >> 20;

        hv_printf("[hv] the VMs need %lu MiB of RAM (QEMU: -m %lu)\n",
                  needed, needed + 16U);
        hv_fatal("not enough RAM");
    }

    // The VMs' RAM follows the hypervisor, in configuration order.
    next = base;
    for (uint32_t i = 0U; i < hv_nb_vms; i++) {
        const hv_vm_config_t *cfg = &hv_vm_configs[i];
        hv_vm_t *vm = &hv_vms[i];

        vm->config = cfg;
        vm->index = i;
        vm->ram_base = next;
        next += cfg->memory_size;
        hv_arch_vm_init(vm);

        hv_printf("[hv] %s: %lu MiB at 0x%lx, %u CPU(s) from CPU %u, "
                  "console %s, GDB %s\n", cfg->name,
                  cfg->memory_size >> 20, vm->ram_base, cfg->nb_cpus,
                  vm->first_cpu, hv_port_name(cfg->console_port),
                  hv_port_name(cfg->gdb_port));
    }
}
