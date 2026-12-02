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
 * Modified by Kirill Brazhnikov, 2026-11-07: the boot CPU checks the
 * CRC-32 of the hypervisor image first.
 *
 * Modified by Kirill Brazhnikov, 2026-11-08: moved from hypervisor/src/ to
 * arch/x86_64/; the vCPU assignment and hv_cpu_main() moved to
 * src/cpus.c, for both architectures. Doxygen headers for the file and its
 * functions.
 *
 * Modified by Kirill Brazhnikov, 2026-11-14: the macros, types and external
 * declarations are in arch/internal.h, documented there.
 *
 * Modified by Kirill Brazhnikov, 2026-11-15: moved from
 * hypervisor/arch/x86_64/main.c (the code of the processor architecture is in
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
 * Modified by Kirill Brazhnikov, 2026-11-18: find_cpus() stores at most
 * HV_MAX_CPUS IDs, so that it does not write past apic_ids when the boot CPU is
 * not among the IDs of the ACPI tables.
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
 */

/**
 * @file
 * Start-up of the x86_64 hypervisor: the boot CPU checks its image, the CPU
 * and the configuration, measures the timers, sets up the VMs and starts the
 * other CPUs; then every CPU runs its vCPU (or parks it).
 */

#include <arch/internal.h>

// Index + 1 of the CPU with each local APIC ID (0: none).
static uint8_t cpu_of_apic_id[APIC_IDS];

/**
 * @funcname `hv_halt_forever`
 *
 * @description
 * Halts this CPU for good, with interrupts disabled (a stopped or parked
 * vCPU, a fatal error).
 *
 * @globals
 * None.
 *
 * @locals
 * None.
 *
 * @hlr
 * - \hlrid{HLRQ_MAIN_X86_64_HV_HALT_FOREVER_01}: `hv_halt_forever()` shall halt
 *   the calling CPU for good, with interrupts disabled.
 *   <br>Traced From:
 *   - \srqref{SRQ_HV_CPU_007}
 *   - \srqref{SRQ_HV_ERR_003}
 *
 *   Traces To:
 *   - \llrref{LLRQ_MAIN_X86_64_HV_HALT_FOREVER_01}
 *
 * @llr
 * - \llrid{LLRQ_MAIN_X86_64_HV_HALT_FOREVER_01}: `hv_halt_forever()` shall call
 *   `x86_cli()` once and then `x86_hlt()` again and again, without returning.
 *   <br>Traced From:
 *   - \hlrref{HLRQ_MAIN_X86_64_HV_HALT_FOREVER_01}
 *
 * @design
 * 1. Call `x86_cli()`. \llrref{LLRQ_MAIN_X86_64_HV_HALT_FOREVER_01}
 * 2. While `true` is true: \llrref{LLRQ_MAIN_X86_64_HV_HALT_FOREVER_01}
 *    1. Call `x86_hlt()`.
 *
 * @calls
 * - `x86_cli()`
 * - `x86_hlt()`
 */
void hv_halt_forever(void)
{
    x86_cli();
    while (true) {
        x86_hlt();
    }
}

/**
 * @funcname `hv_arch_cpu_id`
 *
 * @description
 * Returns the hardware number of the calling CPU: its local APIC ID.
 *
 * @return The local APIC ID.
 *
 * @globals
 * None.
 *
 * @locals
 * None.
 *
 * @hlr
 * - \hlrid{HLRQ_MAIN_X86_64_HV_ARCH_CPU_ID_01}: `hv_arch_cpu_id()` shall give
 *   the hardware number of the calling CPU.
 *   <br>Traced From:
 *   - \srqref{SRQ_HV_CPU_001}
 *   - \srqref{SRQ_HV_ERR_003}
 *
 *   Traces To:
 *   - \llrref{LLRQ_MAIN_X86_64_HV_ARCH_CPU_ID_01}
 *
 * @llr
 * - \llrid{LLRQ_MAIN_X86_64_HV_ARCH_CPU_ID_01}: `hv_arch_cpu_id()` shall return
 *   `lapic_id()`.
 *   <br>Traced From:
 *   - \hlrref{HLRQ_MAIN_X86_64_HV_ARCH_CPU_ID_01}
 *
 * @design
 * 1. Call `lapic_id()`, and return its result.
 *    \llrref{LLRQ_MAIN_X86_64_HV_ARCH_CPU_ID_01}
 *
 * @calls
 * - `lapic_id()`
 */
uint32_t hv_arch_cpu_id(void)
{
    return lapic_id();
}

/**
 * @funcname `hv_this_cpu`
 *
 * @description
 * Returns the CPU structure of the calling CPU, found by its local APIC ID
 * (CPU 0 before the CPUs are known).
 *
 * @return The calling CPU's structure.
 *
 * @globals
 * | Name | Type | Description |
 * |------|------|-------------|
 * | `cpu_of_apic_id` | `uint8_t[256]` | Index + 1 of the CPU with each local APIC ID (0: none) |
 * | `hv_cpus` | `hv_cpu_t[HV_MAX_CPUS]` | The CPUs |
 *
 * @locals
 * | Name | Type | Description |
 * |------|------|-------------|
 * | `id` | `uint32_t` | The local APIC ID |
 * | `index` | `uint32_t` | The index of the CPU |
 *
 * @hlr
 * - \hlrid{HLRQ_MAIN_X86_64_HV_THIS_CPU_01}: `hv_this_cpu()` shall give the CPU
 *   structure of the calling CPU, the first one before the CPUs are known.
 *   <br>Traced From:
 *   - \srqref{SRQ_HV_CPU_001}
 *
 *   Traces To:
 *   - \llrref{LLRQ_MAIN_X86_64_HV_THIS_CPU_01}
 *   - \llrref{LLRQ_MAIN_X86_64_HV_THIS_CPU_02}
 *
 * @llr
 * - \llrid{LLRQ_MAIN_X86_64_HV_THIS_CPU_01}: If the result of `lapic_id()` is
 *   less than `APIC_IDS` and the element of `cpu_of_apic_id` for it is not 0,
 *   `hv_this_cpu()` shall return the address of the element of `hv_cpus` whose
 *   index is that element minus 1.
 *   <br>Traced From:
 *   - \hlrref{HLRQ_MAIN_X86_64_HV_THIS_CPU_01}
 * - \llrid{LLRQ_MAIN_X86_64_HV_THIS_CPU_02}: If the result of `lapic_id()` is
 *   `APIC_IDS` or more, or the element of `cpu_of_apic_id` for it is 0,
 *   `hv_this_cpu()` shall return the address of `hv_cpus[0]`.
 *   <br>Traced From:
 *   - \hlrref{HLRQ_MAIN_X86_64_HV_THIS_CPU_01}
 *
 * @design
 * 1. Call `lapic_id()`, and store the result in `id`.
 *    \llrref{LLRQ_MAIN_X86_64_HV_THIS_CPU_01},
 *    \llrref{LLRQ_MAIN_X86_64_HV_THIS_CPU_02}
 * 2. Set `index` to `0U`. \llrref{LLRQ_MAIN_X86_64_HV_THIS_CPU_02}
 * 3. If `id` is less than `APIC_IDS` and `cpu_of_apic_id[id]` is not equal to
 *    `0U`: \llrref{LLRQ_MAIN_X86_64_HV_THIS_CPU_01}
 *    1. Set `index` to `(uint32_t) cpu_of_apic_id[id] - 1U`.
 * 4. Return the address of `hv_cpus[index]`.
 *    \llrref{LLRQ_MAIN_X86_64_HV_THIS_CPU_01},
 *    \llrref{LLRQ_MAIN_X86_64_HV_THIS_CPU_02}
 *
 * @calls
 * - `lapic_id()`
 */
hv_cpu_t *hv_this_cpu(void)
{
    uint32_t id = lapic_id();
    uint32_t index = 0U;

    if ((id < APIC_IDS) && (cpu_of_apic_id[id] != 0U)) {
        index = (uint32_t) cpu_of_apic_id[id] - 1U;
    }
    return &hv_cpus[index];
}

/**
 * @funcname `read_mbi32`
 *
 * @description
 * Reads a 32-bit field of the Multiboot information that the boot loader
 * gives (identity-mapped).
 *
 * @params
 * | Name | Type | Description |
 * |------|------|-------------|
 * | `mbi` | `uint32_t` | [in] The physical address of the Multiboot information. |
 * | `offset` | `uint32_t` | [in] The field's offset. |
 *
 * @return The field.
 *
 * @globals
 * None.
 *
 * @locals
 * | Name | Type | Description |
 * |------|------|-------------|
 * | `p` | `const volatile uint32_t *` | The field |
 *
 * @hlr
 * - \hlrid{HLRQ_MAIN_READ_MBI32_01}: `read_mbi32()` shall read a 32-bit field
 *   of the Multiboot information that the boot loader gave.
 *   <br>Traced From:
 *   - \srqref{SRQ_HV_BOOT_004}
 *
 *   Traces To:
 *   - \llrref{LLRQ_MAIN_READ_MBI32_01}
 *
 * @llr
 * - \llrid{LLRQ_MAIN_READ_MBI32_01}: `read_mbi32()` shall return the 32-bit
 *   value at the address `mbi` plus `offset`, read once.
 *   <br>Traced From:
 *   - \hlrref{HLRQ_MAIN_READ_MBI32_01}
 *
 * @design
 * 1. Set `p` to `(const volatile uint32_t *) ((uintptr_t) mbi + offset)`.
 *    \llrref{LLRQ_MAIN_READ_MBI32_01}
 * 2. Return the value at `p`. \llrref{LLRQ_MAIN_READ_MBI32_01}
 *
 * @calls
 * None.
 */
/*
 * MISRA C:2025 Rule 11.4 deviation (read_mbi32()): the boot loader passes
 * the physical address of the Multiboot information, identity-mapped, as
 * an integer.
 */
static uint32_t read_mbi32(uint32_t mbi, uint32_t offset)
{
    const volatile uint32_t *p =
        (const volatile uint32_t *) ((uintptr_t) mbi + offset);

    return *p;
}

/**
 * @funcname `ram_end_of`
 *
 * @description
 * Returns the end of the RAM above 1 MiB, from the Multiboot information;
 * stops the hypervisor if the boot loader gave no memory size.
 *
 * @params
 * | Name | Type | Description |
 * |------|------|-------------|
 * | `mbi` | `uint32_t` | [in] The physical address of the Multiboot information (0: none). |
 *
 * @return The end of the RAM above 1 MiB.
 *
 * @globals
 * None.
 *
 * @locals
 * None.
 *
 * @hlr
 * - \hlrid{HLRQ_MAIN_RAM_END_OF_01}: If the boot loader gave the size of the
 *   memory in the Multiboot information, `ram_end_of()` shall return the end of
 *   the RAM above 1 MiB.
 *   <br>Traced From:
 *   - \srqref{SRQ_HV_BOOT_004}
 *
 *   Traces To:
 *   - \llrref{LLRQ_MAIN_RAM_END_OF_03}
 * - \hlrid{HLRQ_MAIN_RAM_END_OF_02}: If the boot loader gave no Multiboot
 *   information or no size of the memory, `ram_end_of()` shall stop the
 *   hypervisor with the message `the boot loader gave no memory size`.
 *   <br>Traced From:
 *   - \srqref{SRQ_HV_BOOT_004}
 *
 *   Traces To:
 *   - \llrref{LLRQ_MAIN_RAM_END_OF_01}
 *   - \llrref{LLRQ_MAIN_RAM_END_OF_02}
 *
 * @llr
 * - \llrid{LLRQ_MAIN_RAM_END_OF_01}: If `mbi` is 0, `ram_end_of()` shall call
 *   `hv_fatal()` with `"the boot loader gave no memory size"`, without reading
 *   the Multiboot information.
 *   <br>Traced From:
 *   - \hlrref{HLRQ_MAIN_RAM_END_OF_02}
 * - \llrid{LLRQ_MAIN_RAM_END_OF_02}: If `mbi` is not 0 and `MBI_FLAG_MEM` is
 *   not set in the field `MBI_FLAGS` (`read_mbi32()`), `ram_end_of()` shall
 *   call `hv_fatal()` with `"the boot loader gave no memory size"`.
 *   <br>Traced From:
 *   - \hlrref{HLRQ_MAIN_RAM_END_OF_02}
 * - \llrid{LLRQ_MAIN_RAM_END_OF_03}: If `mbi` is not 0 and `MBI_FLAG_MEM` is
 *   set in the field `MBI_FLAGS`, `ram_end_of()` shall return
 *   `MBI_UPPER_MEM_START` plus 1024 times the field `MBI_MEM_UPPER`.
 *   <br>Traced From:
 *   - \hlrref{HLRQ_MAIN_RAM_END_OF_01}
 *
 * @design
 * 1. If `mbi` is equal to `0U` or `(read_mbi32(mbi, MBI_FLAGS) & MBI_FLAG_MEM)`
 *    is equal to `0U`: \llrref{LLRQ_MAIN_RAM_END_OF_01},
 *    \llrref{LLRQ_MAIN_RAM_END_OF_02}
 *    1. Call `hv_fatal()` with the argument
 *       `"the boot loader gave no memory size"`.
 * 2. Return
 *    `MBI_UPPER_MEM_START + ((uint64_t) read_mbi32(mbi, MBI_MEM_UPPER) *`
 *    `1024U)`. \llrref{LLRQ_MAIN_RAM_END_OF_03}
 *
 * @calls
 * - `read_mbi32()`
 * - `hv_fatal()`
 */
static uint64_t ram_end_of(uint32_t mbi)
{
    if ((mbi == 0U) || ((read_mbi32(mbi, MBI_FLAGS) & MBI_FLAG_MEM) == 0U)) {
        hv_fatal("the boot loader gave no memory size");
    }
    // mem_upper: KiB of RAM from 1 MiB up to the first hole.
    return MBI_UPPER_MEM_START
           + ((uint64_t) read_mbi32(mbi, MBI_MEM_UPPER) * 1024U);
}

/**
 * @funcname `find_cpus`
 *
 * @description
 * Lists the local APIC IDs of the physical CPUs: the boot CPU first, then
 * the other enabled CPUs of the ACPI MADT.
 *
 * @params
 * | Name | Type | Description |
 * |------|------|-------------|
 * | `apic_ids` | `uint32_t[HV_MAX_CPUS]` | [out] Where the APIC IDs are stored. |
 *
 * @return The number of CPUs.
 *
 * @globals
 * None.
 *
 * @locals
 * | Name | Type | Description |
 * |------|------|-------------|
 * | `madt_ids` | `uint32_t[HV_MAX_CPUS]` | The APIC IDs of the MADT |
 * | `found` | `uint32_t` | The number of CPUs in the MADT |
 * | `bsp` | `uint32_t` | The boot CPU's APIC ID |
 * | `count` | `uint32_t` | The number of CPUs listed |
 * | `i` | `uint32_t` | The index in madt_ids |
 *
 * @hlr
 * - \hlrid{HLRQ_MAIN_X86_64_FIND_CPUS_01}: `find_cpus()` shall list the local
 *   APIC IDs of the physical CPUs, at most `HV_MAX_CPUS`: the boot CPU first,
 *   then the other enabled CPUs of the ACPI tables.
 *   <br>Traced From:
 *   - \srqref{SRQ_HV_CPU_002}
 *   - \srqref{SRQ_HV_BOOT_004}
 *
 *   Traces To:
 *   - \llrref{LLRQ_MAIN_X86_64_FIND_CPUS_01}
 *   - \llrref{LLRQ_MAIN_X86_64_FIND_CPUS_02}
 *   - \llrref{LLRQ_MAIN_X86_64_FIND_CPUS_03}
 *   - \llrref{LLRQ_MAIN_X86_64_FIND_CPUS_04}
 *
 * @llr
 * - \llrid{LLRQ_MAIN_X86_64_FIND_CPUS_01}: `find_cpus()` shall store the result
 *   of `lapic_id()` in `apic_ids[0]`.
 *   <br>Traced From:
 *   - \hlrref{HLRQ_MAIN_X86_64_FIND_CPUS_01}
 * - \llrid{LLRQ_MAIN_X86_64_FIND_CPUS_02}: If one of the IDs that
 *   `acpi_find_cpus()` gives, for at most `HV_MAX_CPUS` CPUs, is not the result
 *   of `lapic_id()`, is less than `APIC_IDS` and fewer than `HV_MAX_CPUS`
 *   elements of `apic_ids` are stored, `find_cpus()` shall store it in the next
 *   free element of `apic_ids`, in the order given.
 *   <br>Traced From:
 *   - \hlrref{HLRQ_MAIN_X86_64_FIND_CPUS_01}
 * - \llrid{LLRQ_MAIN_X86_64_FIND_CPUS_03}: If one of the IDs that
 *   `acpi_find_cpus()` gives is the result of `lapic_id()`, or is `APIC_IDS` or
 *   more, or `HV_MAX_CPUS` elements of `apic_ids` are stored, `find_cpus()`
 *   shall not store it.
 *   <br>Traced From:
 *   - \hlrref{HLRQ_MAIN_X86_64_FIND_CPUS_01}
 * - \llrid{LLRQ_MAIN_X86_64_FIND_CPUS_04}: `find_cpus()` shall return the
 *   number of elements of `apic_ids` that it stored.
 *   <br>Traced From:
 *   - \hlrref{HLRQ_MAIN_X86_64_FIND_CPUS_01}
 *
 * @design
 * 1. Call `acpi_find_cpus()` with the arguments `madt_ids` and `HV_MAX_CPUS`,
 *    and store the result in `found`. \llrref{LLRQ_MAIN_X86_64_FIND_CPUS_02},
 *    \llrref{LLRQ_MAIN_X86_64_FIND_CPUS_03}
 * 2. Call `lapic_id()`, and store the result in `bsp`.
 *    \llrref{LLRQ_MAIN_X86_64_FIND_CPUS_01},
 *    \llrref{LLRQ_MAIN_X86_64_FIND_CPUS_02},
 *    \llrref{LLRQ_MAIN_X86_64_FIND_CPUS_03}
 * 3. Set `count` to `1U`. \llrref{LLRQ_MAIN_X86_64_FIND_CPUS_04}
 * 4. Set `apic_ids[0]` to `bsp`. \llrref{LLRQ_MAIN_X86_64_FIND_CPUS_01}
 * 5. Set `i` to `0U`; then while `i` is less than `found` and `count` is less
 *    than `HV_MAX_CPUS`, repeat (after each pass: increment `i`):
 *    \llrref{LLRQ_MAIN_X86_64_FIND_CPUS_02},
 *    \llrref{LLRQ_MAIN_X86_64_FIND_CPUS_03}
 *    1. If `madt_ids[i]` is not equal to `bsp` and `madt_ids[i]` is less than
 *       `APIC_IDS`:
 *       1. Set `apic_ids[count]` to `madt_ids[i]`.
 *       2. Increment `count`.
 * 6. Return `count`. \llrref{LLRQ_MAIN_X86_64_FIND_CPUS_04}
 *
 * @calls
 * - `acpi_find_cpus()`
 * - `lapic_id()`
 */
static uint32_t find_cpus(uint32_t apic_ids[HV_MAX_CPUS])
{
    uint32_t madt_ids[HV_MAX_CPUS];
    uint32_t found = acpi_find_cpus(madt_ids, HV_MAX_CPUS);
    uint32_t bsp = lapic_id();
    uint32_t count = 1U;

    apic_ids[0] = bsp;
    // At most HV_MAX_CPUS IDs: the boot CPU may be missing from the list.
    for (uint32_t i = 0U; (i < found) && (count < HV_MAX_CPUS); i++) {
        // Skip the boot CPU (already first) and IDs beyond the xAPIC range.
        if ((madt_ids[i] != bsp) && (madt_ids[i] < APIC_IDS)) {
            apic_ids[count] = madt_ids[i];
            count++;
        }
    }
    return count;
}

/**
 * @funcname `hv_main`
 *
 * @description
 * Start-up on the boot CPU, called by entry.S with the address of the
 * Multiboot information: checks the image, the CPU and the configuration,
 * measures the timers, sets up the VMs, starts the other CPUs, then runs its
 * own vCPU. Doesn't return.
 *
 * @params
 * | Name | Type | Description |
 * |------|------|-------------|
 * | `mbi` | `uint32_t` | [in] The physical address of the Multiboot information. |
 *
 * @globals
 * | Name | Type | Description |
 * |------|------|-------------|
 * | `hv_console_port` | `const uint16_t` | The hypervisor console's port (generated configuration) |
 * | `hv_nb_vms` | `const uint32_t` | The number of VMs |
 * | `cpu_of_apic_id` | `uint8_t[256]` | Index + 1 of the CPU with each local APIC ID |
 * | `hv_nb_cpus` | `uint32_t` | The number of CPUs used |
 * | `hv_cpus` | `hv_cpu_t[HV_MAX_CPUS]` | The CPUs |
 *
 * @locals
 * | Name | Type | Description |
 * |------|------|-------------|
 * | `apic_ids` | `uint32_t[HV_MAX_CPUS]` | The APIC IDs of the CPUs |
 * | `needed` | `uint32_t` | The number of CPUs the VMs need |
 * | `ram_end` | `uint64_t` | The end of the RAM |
 * | `available` | `uint32_t` | The number of CPUs of the machine |
 * | `i` | `uint32_t` | The index of a CPU |
 *
 * @hlr
 * - \hlrid{HLRQ_MAIN_X86_64_HV_MAIN_01}: `hv_main()` shall start the hypervisor
 *   on the boot CPU: set up the console and report, check the image, set up its
 *   interrupts, check the processor, measure the timers, find the RAM and the
 *   CPUs, set up the VMs, start the other CPUs and run its own vCPU, in this
 *   order.
 *   <br>Traced From:
 *   - \srqref{SRQ_HV_BOOT_002}
 *   - \srqref{SRQ_HV_BOOT_005}
 *   - \srqref{SRQ_HV_BOOT_009}
 *   - \srqref{SRQ_HV_BOOT_006}
 *   - \srqref{SRQ_HV_BOOT_001}
 *
 *   Traces To:
 *   - \llrref{LLRQ_MAIN_X86_64_HV_MAIN_01}
 *   - \llrref{LLRQ_MAIN_X86_64_HV_MAIN_03}
 *   - \llrref{LLRQ_MAIN_X86_64_HV_MAIN_06}
 * - \hlrid{HLRQ_MAIN_X86_64_HV_MAIN_02}: `hv_main()` shall stop with a message
 *   if the processor has no SVM with nested paging.
 *   <br>Traced From:
 *   - \srqref{SRQ_HV_BOOT_008}
 *
 *   Traces To:
 *   - \llrref{LLRQ_MAIN_X86_64_HV_MAIN_02}
 * - \hlrid{HLRQ_MAIN_X86_64_HV_MAIN_03}: `hv_main()` shall stop with a message
 *   if the configuration needs no or too many CPUs, or more CPUs than the
 *   computer has.
 *   <br>Traced From:
 *   - \srqref{SRQ_HV_BOOT_004}
 *   - \srqref{SRQ_HV_CPU_008}
 *   - \srqref{SRQ_HV_CFG_003}
 *
 *   Traces To:
 *   - \llrref{LLRQ_MAIN_X86_64_HV_MAIN_04}
 *   - \llrref{LLRQ_MAIN_X86_64_HV_MAIN_05}
 *
 * @llr
 * - \llrid{LLRQ_MAIN_X86_64_HV_MAIN_01}: `hv_main()` shall, in this order, call
 *   `hv_console_init()` with `hv_console_port`, `hv_printf()` with `"\n[hv]
 *   JetOS hypervisor: %%u VM(s), %%u CPU(s)\n"`, `hv_nb_vms` and the result of
 *   `hv_cpus_needed()`, and then `hv_image_check()`, `lapic_init_base()`,
 *   `hv_idt_init()`, `hv_idt_load()`, `hv_legacy_pic_disable()` and
 *   `lapic_init_cpu()`.
 *   <br>Traced From:
 *   - \hlrref{HLRQ_MAIN_X86_64_HV_MAIN_01}
 * - \llrid{LLRQ_MAIN_X86_64_HV_MAIN_02}: If `svm_supported()` returns false,
 *   `hv_main()` shall call `hv_fatal()` with `"AMD SVM with nested paging is
 *   needed (QEMU: -cpu qemu64,+svm,+npt)"`.
 *   <br>Traced From:
 *   - \hlrref{HLRQ_MAIN_X86_64_HV_MAIN_02}
 * - \llrid{LLRQ_MAIN_X86_64_HV_MAIN_03}: If `svm_supported()` returns true,
 *   `hv_main()` shall, in this order, call `svm_init()` and `hv_timing_init()`,
 *   call `hv_printf()` with `"[hv] TSC %%lu kHz, local APIC timer %%lu kHz\n"`
 *   and the results of `hv_tsc_hz()` and `hv_lapic_hz()` divided by 1000, and
 *   call `hv_printf()` with `"[hv] %%lu MiB of RAM, %%u CPU(s)\n"`, the result
 *   of `ram_end_of()` for `mbi` shifted right by 20 and the result of
 *   `find_cpus()`.
 *   <br>Traced From:
 *   - \hlrref{HLRQ_MAIN_X86_64_HV_MAIN_01}
 * - \llrid{LLRQ_MAIN_X86_64_HV_MAIN_04}: If the result of `hv_cpus_needed()` is
 *   0 or more than `HV_MAX_CPUS`, `hv_main()` shall call `hv_fatal()` with
 *   `"bad number of CPUs in the configuration"`.
 *   <br>Traced From:
 *   - \hlrref{HLRQ_MAIN_X86_64_HV_MAIN_03}
 * - \llrid{LLRQ_MAIN_X86_64_HV_MAIN_05}: If the result of `hv_cpus_needed()` is
 *   from 1 to `HV_MAX_CPUS` and the result of `find_cpus()` is less than it,
 *   `hv_main()` shall call `hv_printf()` with `"[hv] the VMs need %%u CPUs
 *   (QEMU: -smp %%u)\n"` and the number needed twice, and then `hv_fatal()`
 *   with `"not enough CPUs"`.
 *   <br>Traced From:
 *   - \hlrref{HLRQ_MAIN_X86_64_HV_MAIN_03}
 * - \llrid{LLRQ_MAIN_X86_64_HV_MAIN_06}: If the result of `hv_cpus_needed()` is
 *   from 1 to `HV_MAX_CPUS` and is not more than the result of `find_cpus()`,
 *   `hv_main()` shall call `hv_assign_cpus()` with the IDs found, set the
 *   element of `cpu_of_apic_id` for the ID of each of the `hv_nb_cpus` CPUs to
 *   its index plus 1, and call, in this order, `hv_vms_init()` with 0 and the
 *   end of the RAM, `hv_smp_start()` with `hv_nb_cpus` and the IDs, and
 *   `hv_cpu_main()` with `hv_cpus[0]`.
 *   <br>Traced From:
 *   - \hlrref{HLRQ_MAIN_X86_64_HV_MAIN_01}
 *
 * @design
 * 1. Call `hv_cpus_needed()`, and store the result in `needed`.
 *    \llrref{LLRQ_MAIN_X86_64_HV_MAIN_01},
 *    \llrref{LLRQ_MAIN_X86_64_HV_MAIN_04},
 *    \llrref{LLRQ_MAIN_X86_64_HV_MAIN_05}, \llrref{LLRQ_MAIN_X86_64_HV_MAIN_06}
 * 2. Call `hv_console_init()` with the argument `hv_console_port`.
 *    \llrref{LLRQ_MAIN_X86_64_HV_MAIN_01}
 * 3. Call `hv_printf()` with the arguments
 *    `"\n[hv] JetOS hypervisor: %%u VM(s), %%u CPU(s)\n"`, `hv_nb_vms` and
 *    `needed`. \llrref{LLRQ_MAIN_X86_64_HV_MAIN_01}
 * 4. Call `hv_image_check()`. \llrref{LLRQ_MAIN_X86_64_HV_MAIN_01}
 * 5. Call `lapic_init_base()`. \llrref{LLRQ_MAIN_X86_64_HV_MAIN_01}
 * 6. Call `hv_idt_init()`. \llrref{LLRQ_MAIN_X86_64_HV_MAIN_01}
 * 7. Call `hv_idt_load()`. \llrref{LLRQ_MAIN_X86_64_HV_MAIN_01}
 * 8. Call `hv_legacy_pic_disable()`. \llrref{LLRQ_MAIN_X86_64_HV_MAIN_01}
 * 9. Call `lapic_init_cpu()`. \llrref{LLRQ_MAIN_X86_64_HV_MAIN_01}
 * 10. If `svm_supported()` is false: \llrref{LLRQ_MAIN_X86_64_HV_MAIN_02}
 *     1. Call `hv_fatal()` with the argument
 *        `"AMD SVM with nested paging is needed "`
 *        `"(QEMU: -cpu qemu64,+svm,+npt)"`.
 * 11. Call `svm_init()`. \llrref{LLRQ_MAIN_X86_64_HV_MAIN_03}
 * 12. Call `hv_timing_init()`. \llrref{LLRQ_MAIN_X86_64_HV_MAIN_03}
 * 13. Call `hv_printf()` with the arguments
 *     `"[hv] TSC %%lu kHz, local APIC timer %%lu kHz\n"`, `hv_tsc_hz() / 1000U`
 *     and `hv_lapic_hz() / 1000U`. \llrref{LLRQ_MAIN_X86_64_HV_MAIN_03}
 * 14. Call `ram_end_of()` with the argument `mbi`, and store the result in
 *     `ram_end`. \llrref{LLRQ_MAIN_X86_64_HV_MAIN_03}
 * 15. Call `find_cpus()` with the argument `apic_ids`, and store the result in
 *     `available`. \llrref{LLRQ_MAIN_X86_64_HV_MAIN_03}
 * 16. Call `hv_printf()` with the arguments
 *     `"[hv] %%lu MiB of RAM, %%u CPU(s)\n"`, `ram_end >> 20` and `available`.
 *     \llrref{LLRQ_MAIN_X86_64_HV_MAIN_03}
 * 17. If `needed` is equal to `0U` or `needed` is greater than `HV_MAX_CPUS`:
 *     \llrref{LLRQ_MAIN_X86_64_HV_MAIN_04}
 *     1. Call `hv_fatal()` with the argument
 *        `"bad number of CPUs in the configuration"`.
 * 18. If `available` is less than `needed`:
 *     \llrref{LLRQ_MAIN_X86_64_HV_MAIN_05}
 *     1. Call `hv_printf()` with the arguments
 *        `"[hv] the VMs need %%u CPUs (QEMU: -smp %%u)\n"`, `needed` and
 *        `needed`.
 *     2. Call `hv_fatal()` with the argument `"not enough CPUs"`.
 * 19. Call `hv_assign_cpus()` with the argument `apic_ids`.
 *     \llrref{LLRQ_MAIN_X86_64_HV_MAIN_06}
 * 20. Set `i` to `0U`; then while `i` is less than `hv_nb_cpus`, repeat (after
 *     each pass: increment `i`): \llrref{LLRQ_MAIN_X86_64_HV_MAIN_06}
 *     1. Set `cpu_of_apic_id[apic_ids[i]]` to `(uint8_t) (i + 1U)`.
 * 21. Call `hv_vms_init()` with the arguments `0U` and `ram_end`.
 *     \llrref{LLRQ_MAIN_X86_64_HV_MAIN_06}
 * 22. Call `hv_smp_start()` with the arguments `hv_nb_cpus` and `apic_ids`.
 *     \llrref{LLRQ_MAIN_X86_64_HV_MAIN_06}
 * 23. Call `hv_cpu_main()` with the address of `hv_cpus[0]`.
 *     \llrref{LLRQ_MAIN_X86_64_HV_MAIN_06}
 *
 * @calls
 * - `hv_cpus_needed()`
 * - `hv_console_init()`
 * - `hv_printf()`
 * - `hv_image_check()`
 * - `lapic_init_base()`
 * - `hv_idt_init()`
 * - `hv_idt_load()`
 * - `hv_legacy_pic_disable()`
 * - `lapic_init_cpu()`
 * - `svm_supported()`
 * - `hv_fatal()`
 * - `svm_init()`
 * - `hv_timing_init()`
 * - `hv_tsc_hz()`
 * - `hv_lapic_hz()`
 * - `ram_end_of()`
 * - `find_cpus()`
 * - `hv_assign_cpus()`
 * - `hv_vms_init()`
 * - `hv_smp_start()`
 * - `hv_cpu_main()`
 */
void hv_main(uint32_t mbi)
{
    uint32_t apic_ids[HV_MAX_CPUS];
    uint32_t needed = hv_cpus_needed();
    uint64_t ram_end;
    uint32_t available;

    hv_console_init(hv_console_port);
    hv_printf("\n[hv] JetOS hypervisor: %u VM(s), %u CPU(s)\n",
              hv_nb_vms, needed);

    // The image must be the one the build made (stops if not).
    hv_image_check();

    // Interrupts of this CPU: IDT, legacy PIC masked, local APIC.
    lapic_init_base();
    hv_idt_init();
    hv_idt_load();
    hv_legacy_pic_disable();
    lapic_init_cpu();

    // The CPU must have SVM with nested paging.
    if (!svm_supported()) {
        hv_fatal("AMD SVM with nested paging is needed "
                 "(QEMU: -cpu qemu64,+svm,+npt)");
    }
    svm_init();

    hv_timing_init();
    hv_printf("[hv] TSC %lu kHz, local APIC timer %lu kHz\n",
              hv_tsc_hz() / 1000U, hv_lapic_hz() / 1000U);

    // The machine must have the CPUs and the RAM the VMs need.
    ram_end = ram_end_of(mbi);
    available = find_cpus(apic_ids);
    hv_printf("[hv] %lu MiB of RAM, %u CPU(s)\n", ram_end >> 20,
              available);
    if ((needed == 0U) || (needed > HV_MAX_CPUS)) {
        hv_fatal("bad number of CPUs in the configuration");
    }
    if (available < needed) {
        hv_printf("[hv] the VMs need %u CPUs (QEMU: -smp %u)\n",
                  needed, needed);
        hv_fatal("not enough CPUs");
    }
    hv_assign_cpus(apic_ids);
    for (uint32_t i = 0U; i < hv_nb_cpus; i++) {
        cpu_of_apic_id[apic_ids[i]] = (uint8_t) (i + 1U);
    }
    hv_vms_init(0U, ram_end);

    // Start the other CPUs, then run the vCPU of this one.
    hv_smp_start(hv_nb_cpus, apic_ids);
    hv_cpu_main(&hv_cpus[0]);
}

/**
 * @funcname `hv_ap_main`
 *
 * @description
 * Start-up of the other CPUs, called by entry.S: loads the IDT, sets up the
 * local APIC, tells the boot CPU that it runs, then runs its vCPU. Doesn't
 * return.
 *
 * @params
 * | Name | Type | Description |
 * |------|------|-------------|
 * | `index` | `uint32_t` | [in] The index of the CPU. |
 *
 * @globals
 * | Name | Type | Description |
 * |------|------|-------------|
 * | `hv_cpus` | `hv_cpu_t[HV_MAX_CPUS]` | The CPUs |
 *
 * @locals
 * | Name | Type | Description |
 * |------|------|-------------|
 * | `cpu` | `hv_cpu_t *` | This CPU |
 *
 * @hlr
 * - \hlrid{HLRQ_MAIN_X86_64_HV_AP_MAIN_01}: `hv_ap_main()` shall start another
 *   CPU: its interrupts and local APIC, tell the boot CPU that it runs, and run
 *   its vCPU.
 *   <br>Traced From:
 *   - \srqref{SRQ_HV_CPU_002}
 *   - \srqref{SRQ_HV_CPU_003}
 *   - \srqref{SRQ_HV_CPU_009}
 *
 *   Traces To:
 *   - \llrref{LLRQ_MAIN_X86_64_HV_AP_MAIN_01}
 *
 * @llr
 * - \llrid{LLRQ_MAIN_X86_64_HV_AP_MAIN_01}: `hv_ap_main()` shall, in this
 *   order, call `hv_idt_load()`, `lapic_init_cpu()` and `x86_barrier()`, set
 *   `online` of `hv_cpus[index]` to 1 and call `hv_cpu_main()` with
 *   `hv_cpus[index]`.
 *   <br>Traced From:
 *   - \hlrref{HLRQ_MAIN_X86_64_HV_AP_MAIN_01}
 *
 * @design
 * 1. Set `cpu` to the address of `hv_cpus[index]`.
 *    \llrref{LLRQ_MAIN_X86_64_HV_AP_MAIN_01}
 * 2. Call `hv_idt_load()`. \llrref{LLRQ_MAIN_X86_64_HV_AP_MAIN_01}
 * 3. Call `lapic_init_cpu()`. \llrref{LLRQ_MAIN_X86_64_HV_AP_MAIN_01}
 * 4. Call `x86_barrier()`. \llrref{LLRQ_MAIN_X86_64_HV_AP_MAIN_01}
 * 5. Set `cpu->online` to `1U`. \llrref{LLRQ_MAIN_X86_64_HV_AP_MAIN_01}
 * 6. Call `hv_cpu_main()` with the argument `cpu`.
 *    \llrref{LLRQ_MAIN_X86_64_HV_AP_MAIN_01}
 *
 * @calls
 * - `hv_idt_load()`
 * - `lapic_init_cpu()`
 * - `x86_barrier()`
 * - `hv_cpu_main()`
 */
void hv_ap_main(uint32_t index)
{
    hv_cpu_t *cpu = &hv_cpus[index];

    hv_idt_load();
    lapic_init_cpu();
    // Tell the boot CPU (waiting in hv_smp_start()) that this one runs.
    x86_barrier();
    cpu->online = 1U;
    hv_cpu_main(cpu);
}
