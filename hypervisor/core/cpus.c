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
 * Modified by Kirill Brazhnikov, 2026-11-08: moved here from
 * hypervisor/src/main.c (now arch/x86_64/main.c), for both architectures:
 * the vCPUs given to the CPUs and the start of a CPU's vCPU. Doxygen headers
 * for the file and its functions.
 *
 * Modified by Kirill Brazhnikov, 2026-11-15: moved from hypervisor/src/cpus.c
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
 * The physical CPUs and their vCPUs: each vCPU of each VM, in configuration
 * order, gets its own CPU; vCPU 0 of a VM runs the guest, the others are
 * parked.
 */

#include <hv/hv.h>

hv_cpu_t hv_cpus[HV_MAX_CPUS];
uint32_t hv_nb_cpus = 0U;

/**
 * @funcname hv_cpus_needed
 *
 * @description
 * Returns the number of CPUs that the configuration needs: the total of the
 * vCPUs of all VMs.
 *
 * @return The number of CPUs needed.
 *
 * @globals
 * @table
 * @row{hv_nb_vms, const uint32_t, The number of VMs (generated configuration)}
 * @row{hv_vm_configs, const hv_vm_config_t[], The configuration of each VM}
 * @endtable
 *
 * @locals
 * @table
 * @row{total, uint32_t, The sum so far}
 * @row{i, uint32_t, The index of the VM}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_CPUS_HV_CPUS_NEEDED_01}: @p hv_cpus_needed() shall give the
 *   number of physical CPUs that the configuration needs: the number of vCPUs
 *   of all VMs.
 *   @traced_from{SRQ_HV_CPU_008}
 *   @traces_to{LLRQ_CPUS_HV_CPUS_NEEDED_01}
 *
 * @llr
 * - @llrid{LLRQ_CPUS_HV_CPUS_NEEDED_01}: @p hv_cpus_needed() shall return the
 *   sum of @p nb_cpus of the first @p hv_nb_vms elements of @p hv_vm_configs.
 *   @traced_from{HLRQ_CPUS_HV_CPUS_NEEDED_01}
 *
 * @design
 * 1. Set @p total to @p{0U}. @llrref{LLRQ_CPUS_HV_CPUS_NEEDED_01}
 * 2. Set @p i to @p{0U}; then while @p i is less than @p hv_nb_vms, repeat
 *    (after each pass: increment @p i): @llrref{LLRQ_CPUS_HV_CPUS_NEEDED_01}
 *    1. Add @p{hv_vm_configs[i].nb_cpus} to @p total.
 * 3. Return @p total. @llrref{LLRQ_CPUS_HV_CPUS_NEEDED_01}
 *
 * @calls
 * None.
 */
uint32_t hv_cpus_needed(void)
{
    uint32_t total = 0U;

    for (uint32_t i = 0U; i < hv_nb_vms; i++) {
        total += hv_vm_configs[i].nb_cpus;
    }
    return total;
}

/**
 * @funcname hv_assign_cpus
 *
 * @description
 * Gives the vCPUs of the VMs, in configuration order, to the CPUs: vCPU j of
 * a VM runs on the next free CPU. Called once by the boot CPU.
 *
 * @params
 * @table
 * @row{hw_ids, const uint32_t[HV_MAX_CPUS], [in] The hardware numbers of the
 *   CPUs (APIC IDs or MPIDRs), the boot CPU first.}
 * @endtable
 *
 * @globals
 * @table
 * @row{hv_cpus, hv_cpu_t[HV_MAX_CPUS], The CPUs}
 * @row{hv_nb_cpus, uint32_t, The number of CPUs used}
 * @row{hv_nb_vms, const uint32_t, The number of VMs}
 * @row{hv_vm_configs, const hv_vm_config_t[], The configuration of each VM}
 * @row{hv_vms, hv_vm_t[HV_MAX_VMS], The VMs}
 * @endtable
 *
 * @locals
 * @table
 * @row{index, uint32_t, The next CPU to give}
 * @row{i, uint32_t, The index of the VM}
 * @row{j, uint32_t, The index of the vCPU in the VM}
 * @row{cpu, hv_cpu_t *, The CPU being given}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_CPUS_HV_ASSIGN_CPUS_01}: @p hv_assign_cpus() shall give each
 *   vCPU a physical CPU of its own, in the order of the configuration.
 *   @traced_from{SRQ_HV_CPU_001, SRQ_HV_VM_010, SRQ_HV_CON_009}
 *   @traces_to{LLRQ_CPUS_HV_ASSIGN_CPUS_01, LLRQ_CPUS_HV_ASSIGN_CPUS_02,
 *     LLRQ_CPUS_HV_ASSIGN_CPUS_03}
 *
 * @llr
 * - @llrid{LLRQ_CPUS_HV_ASSIGN_CPUS_01}: @p hv_assign_cpus() shall set
 *   @p first_cpu of each of the first @p hv_nb_vms elements of @p hv_vms to the
 *   sum of @p nb_cpus of the elements of @p hv_vm_configs before it.
 *   @traced_from{HLRQ_CPUS_HV_ASSIGN_CPUS_01}
 * - @llrid{LLRQ_CPUS_HV_ASSIGN_CPUS_02}: For each @p i less than @p hv_nb_vms
 *   and each @p j less than @p nb_cpus of @p{hv_vm_configs[i]},
 *   @p hv_assign_cpus() shall set, in the element of @p hv_cpus whose index is
 *   @p first_cpu of @p{hv_vms[i]} plus @p j, @p index to that index, @p hw_id
 *   to the element of @p hw_ids of that index, @p vcpu.vm to the address of
 *   @p{hv_vms[i]} and @p vcpu.index to @p j.
 *   @traced_from{HLRQ_CPUS_HV_ASSIGN_CPUS_01}
 * - @llrid{LLRQ_CPUS_HV_ASSIGN_CPUS_03}: @p hv_assign_cpus() shall set
 *   @p hv_nb_cpus to the sum of @p nb_cpus of the first @p hv_nb_vms elements
 *   of @p hv_vm_configs.
 *   @traced_from{HLRQ_CPUS_HV_ASSIGN_CPUS_01}
 *
 * @design
 * 1. Set @p index to @p{0U}. @llrref{LLRQ_CPUS_HV_ASSIGN_CPUS_01},
 *    @llrref{LLRQ_CPUS_HV_ASSIGN_CPUS_02}, @llrref{LLRQ_CPUS_HV_ASSIGN_CPUS_03}
 * 2. Set @p i to @p{0U}; then while @p i is less than @p hv_nb_vms, repeat
 *    (after each pass: increment @p i): @llrref{LLRQ_CPUS_HV_ASSIGN_CPUS_01},
 *    @llrref{LLRQ_CPUS_HV_ASSIGN_CPUS_02}, @llrref{LLRQ_CPUS_HV_ASSIGN_CPUS_03}
 *    1. Set @p{hv_vms[i].first_cpu} to @p index.
 *       @llrref{LLRQ_CPUS_HV_ASSIGN_CPUS_01}
 *    2. Set @p j to @p{0U}; then while @p j is less than
 *       @p{hv_vm_configs[i].nb_cpus}, repeat (after each pass: increment @p j):
 *       @llrref{LLRQ_CPUS_HV_ASSIGN_CPUS_02}
 *       1. Set @p cpu to the address of @p{hv_cpus[index]}.
 *       2. Set @p{cpu->index} to @p index.
 *       3. Set @p{cpu->hw_id} to @p{hw_ids[index]}.
 *       4. Set @p{cpu->vcpu.vm} to the address of @p{hv_vms[i]}.
 *       5. Set @p{cpu->vcpu.index} to @p j.
 *       6. Increment @p index. @llrref{LLRQ_CPUS_HV_ASSIGN_CPUS_01},
 *          @llrref{LLRQ_CPUS_HV_ASSIGN_CPUS_02},
 *          @llrref{LLRQ_CPUS_HV_ASSIGN_CPUS_03}
 * 3. Set @p hv_nb_cpus to @p index. @llrref{LLRQ_CPUS_HV_ASSIGN_CPUS_03}
 *
 * @calls
 * None.
 */
void hv_assign_cpus(const uint32_t hw_ids[HV_MAX_CPUS])
{
    uint32_t index = 0U;

    for (uint32_t i = 0U; i < hv_nb_vms; i++) {
        hv_vms[i].first_cpu = index;
        // vCPU j of VM i runs on CPU index; the next VM takes the next CPUs.
        for (uint32_t j = 0U; j < hv_vm_configs[i].nb_cpus; j++) {
            hv_cpu_t *cpu = &hv_cpus[index];

            cpu->index = index;
            cpu->hw_id = hw_ids[index];
            cpu->vcpu.vm = &hv_vms[i];
            cpu->vcpu.index = j;
            index++;
        }
    }
    hv_nb_cpus = index;
}

/**
 * @funcname hv_cpu_main
 *
 * @description
 * Runs the vCPU of a CPU: vCPU 0 of a VM loads the VM and runs the guest,
 * the others are parked (JetOS uses one CPU). Called on every CPU after the
 * boot; doesn't return.
 *
 * @params
 * @table
 * @row{cpu, hv_cpu_t *, [in,out] The CPU.}
 * @endtable
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{vcpu, hv_vcpu_t *, The CPU's vCPU}
 * @row{vm, hv_vm_t *, The vCPU's VM}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_CPUS_HV_CPU_MAIN_01}: @p hv_cpu_main() shall run the guest of
 *   the first vCPU of a VM on its CPU and park the other vCPUs, and not return.
 *   @traced_from{SRQ_HV_CPU_003, SRQ_HV_CPU_009}
 *   @traces_to{LLRQ_CPUS_HV_CPU_MAIN_01, LLRQ_CPUS_HV_CPU_MAIN_02,
 *     LLRQ_CPUS_HV_CPU_MAIN_03}
 * - @hlrid{HLRQ_CPUS_HV_CPU_MAIN_02}: @p hv_cpu_main() shall load the VM and
 *   set the initial state of its first vCPU before the guest runs.
 *   @traced_from{SRQ_HV_VM_004}
 *   @traces_to{LLRQ_CPUS_HV_CPU_MAIN_02}
 * - @hlrid{HLRQ_CPUS_HV_CPU_MAIN_03}: @p hv_cpu_main() shall report the start
 *   of a VM and the parking of a vCPU.
 *   @traced_from{SRQ_HV_CON_003}
 *   @traces_to{LLRQ_CPUS_HV_CPU_MAIN_02, LLRQ_CPUS_HV_CPU_MAIN_03}
 *
 * @llr
 * - @llrid{LLRQ_CPUS_HV_CPU_MAIN_01}: @p hv_cpu_main() shall call
 *   @p hv_arch_cpu_enable() once with @p cpu, before any other call.
 *   @traced_from{HLRQ_CPUS_HV_CPU_MAIN_01}
 * - @llrid{LLRQ_CPUS_HV_CPU_MAIN_02}: If @p index of the vCPU of the CPU is 0,
 *   @p hv_cpu_main() shall then call, in this order, @p vm_load() with the VM
 *   of the vCPU, @p hv_arch_vcpu_init() with the vCPU, @p hv_printf() with
 *   @p{"[hv] %%s: starts on CPU %%u\n"}, the name of the VM and @p index of the
 *   CPU, and @p hv_arch_vcpu_run() with @p cpu.
 *   @traced_from{HLRQ_CPUS_HV_CPU_MAIN_01, HLRQ_CPUS_HV_CPU_MAIN_02,
 *     HLRQ_CPUS_HV_CPU_MAIN_03}
 * - @llrid{LLRQ_CPUS_HV_CPU_MAIN_03}: If @p index of the vCPU of the CPU is not
 *   0, @p hv_cpu_main() shall then call @p hv_printf() once with
 *   @p{"[hv] %%s: vCPU %%u parked on CPU %%u (the guest uses one CPU)\n"}, the
 *   name of the VM, @p index of the vCPU and @p index of the CPU, and then
 *   @p hv_halt_forever(), without calling @p vm_load().
 *   @traced_from{HLRQ_CPUS_HV_CPU_MAIN_01, HLRQ_CPUS_HV_CPU_MAIN_03}
 *
 * @design
 * 1. Set @p vcpu to the address of @p{cpu->vcpu}.
 *    @llrref{LLRQ_CPUS_HV_CPU_MAIN_02}, @llrref{LLRQ_CPUS_HV_CPU_MAIN_03}
 * 2. Set @p vm to @p{vcpu->vm}. @llrref{LLRQ_CPUS_HV_CPU_MAIN_02},
 *    @llrref{LLRQ_CPUS_HV_CPU_MAIN_03}
 * 3. Call @p hv_arch_cpu_enable() with the argument @p cpu.
 *    @llrref{LLRQ_CPUS_HV_CPU_MAIN_01}
 * 4. If @p{vcpu->index} is equal to @p{0U}: @llrref{LLRQ_CPUS_HV_CPU_MAIN_02}
 *    1. Call @p vm_load() with the argument @p vm.
 *    2. Call @p hv_arch_vcpu_init() with the argument @p vcpu.
 *    3. Call @p hv_printf() with the arguments
 *       @p{"[hv] %%s: starts on CPU %%u\n"}, @p{vm->config->name} and
 *       @p{cpu->index}.
 *    4. Call @p hv_arch_vcpu_run() with the argument @p cpu.
 * 5. Otherwise: @llrref{LLRQ_CPUS_HV_CPU_MAIN_03}
 *    1. Call @p hv_printf() with the arguments @p{"[hv] %%s: vCPU %%u parked on
 *       CPU %%u " "(the guest uses one CPU)\n"}, @p{vm->config->name},
 *       @p{vcpu->index} and @p{cpu->index}.
 *    2. Call @p hv_halt_forever().
 *
 * @calls
 * - hv_arch_cpu_enable()
 * - vm_load()
 * - hv_arch_vcpu_init()
 * - hv_printf()
 * - hv_arch_vcpu_run()
 * - hv_halt_forever()
 */
void hv_cpu_main(hv_cpu_t *cpu)
{
    hv_vcpu_t *vcpu = &cpu->vcpu;
    hv_vm_t *vm = vcpu->vm;

    hv_arch_cpu_enable(cpu);
    if (vcpu->index == 0U) {
        // The VM's first vCPU loads the VM and runs the guest.
        vm_load(vm);
        hv_arch_vcpu_init(vcpu);
        hv_printf("[hv] %s: starts on CPU %u\n", vm->config->name,
                  cpu->index);
        hv_arch_vcpu_run(cpu);
    } else {
        // JetOS uses one CPU: the VM's other vCPUs only keep their CPUs.
        hv_printf("[hv] %s: vCPU %u parked on CPU %u "
                  "(the guest uses one CPU)\n", vm->config->name,
                  vcpu->index, cpu->index);
        hv_halt_forever();
    }
}
