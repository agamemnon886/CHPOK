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
 * Modified by Kirill Brazhnikov, 2026-11-08: moved from hypervisor/src/vm.c
 * (the x86_64 part: nested paging and I/O permission map of a VM,
 * Multiboot loading); hv_arch_vm_init() is the per-VM set-up. Doxygen headers
 * for the file and its functions.
 *
 * Modified by Kirill Brazhnikov, 2026-11-14: the macros, types and external
 * declarations are in arch/internal.h, documented there.
 *
 * Modified by Kirill Brazhnikov, 2026-11-15: moved from
 * hypervisor/arch/x86_64/multiboot.c (the code of the processor architecture
 * is in hypervisor/csps); memcpy() and memset() of the library shared with the
 * kernel replace hv_memcpy() and hv_memset().
 *
 * Modified by Kirill Brazhnikov, 2026-11-16: high and low level requirements of
 * the functions, traced to the system requirements (docs/SRQs), and the steps
 * of their design linked to the LLRs.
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
 * Virtual machines on x86_64: their nested page tables and I/O permission
 * map, loading the image as QEMU's Multiboot loader does (a.out kludge
 * addresses from the Multiboot header, checked by hvconfig.py), and the
 * Multiboot information the guest gets in EBX.
 */

#include <arch/internal.h>

/*
 * MISRA C:2025 Rule 11.4 deviation (this file): the guest RAM and the
 * IOPMs are used by host-physical address (identity-mapped), converted
 * to and from pointers.
 */

/**
 * @funcname hv_arch_vm_init
 *
 * @description
 * Sets up the x86_64 part of a VM, once its RAM is placed: its nested page
 * tables and its I/O permission map.
 *
 * @params
 * @table
 * @row{vm, hv_vm_t *, [in,out] The VM.}
 * @endtable
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{iopms, static uint8_t[HV_MAX_VMS][SVM_IOPM_SIZE], The I/O permission
 *   maps of the VMs}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_MULTIBOOT_HV_ARCH_VM_INIT_01}: @p hv_arch_vm_init() shall set
 *   up the x86_64 part of a VM once its RAM is placed: its nested page tables
 *   and its I/O permission map.
 *   @traced_from{SRQ_HV_MEM_001, SRQ_HV_DEV_001}
 *   @traces_to{LLRQ_MULTIBOOT_HV_ARCH_VM_INIT_01}
 *
 * @llr
 * - @llrid{LLRQ_MULTIBOOT_HV_ARCH_VM_INIT_01}: @p hv_arch_vm_init() shall set
 *   @p npt_root of the VM to the result of @p npt_build() for its index, its
 *   RAM base and the memory size of its configuration, set @p iopm to the I/O
 *   permission map of its index and @p iopm_pa to the address of that map, and
 *   then call @p io_init_iopm() once with the VM.
 *   @traced_from{HLRQ_MULTIBOOT_HV_ARCH_VM_INIT_01}
 *
 * @design
 * 1. Call @p npt_build() with the arguments @p{vm->index}, @p{vm->ram_base} and
 *    @p{vm->config->memory_size}, and store the result in
 *    @p{vm->arch.npt_root}. @llrref{LLRQ_MULTIBOOT_HV_ARCH_VM_INIT_01}
 * 2. Set @p{vm->arch.iopm} to @p{iopms[vm->index]}.
 *    @llrref{LLRQ_MULTIBOOT_HV_ARCH_VM_INIT_01}
 * 3. Set @p{vm->arch.iopm_pa} to @p{(uint64_t) (uintptr_t) iopms[vm->index]}.
 *    @llrref{LLRQ_MULTIBOOT_HV_ARCH_VM_INIT_01}
 * 4. Call @p io_init_iopm() with the argument @p vm.
 *    @llrref{LLRQ_MULTIBOOT_HV_ARCH_VM_INIT_01}
 *
 * @calls
 * - npt_build()
 * - io_init_iopm()
 */
void hv_arch_vm_init(hv_vm_t *vm)
{
    static uint8_t iopms[HV_MAX_VMS][SVM_IOPM_SIZE] HV_ALIGNED(4096);

    vm->arch.npt_root = npt_build(vm->index, vm->ram_base,
                                  vm->config->memory_size);
    vm->arch.iopm = iopms[vm->index];
    vm->arch.iopm_pa = (uint64_t) (uintptr_t) iopms[vm->index];
    io_init_iopm(vm);
}

/**
 * @funcname zero_ram
 *
 * @description
 * Clears guest RAM at a host-physical address.
 *
 * @params
 * @table
 * @row{pa, uint64_t, [in] The host-physical address.}
 * @row{size, uint64_t, [in] The size, a multiple of 8.}
 * @endtable
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{p, volatile uint64_t *, The RAM}
 * @row{i, uint64_t, The index of the 64-bit word}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_MULTIBOOT_ZERO_RAM_01}: @p zero_ram() shall clear guest RAM at
 *   a host physical address.
 *   @traced_from{SRQ_HV_VM_004}
 *   @traces_to{LLRQ_MULTIBOOT_ZERO_RAM_01}
 *
 * @llr
 * - @llrid{LLRQ_MULTIBOOT_ZERO_RAM_01}: @p zero_ram() shall write 0 to each of
 *   the @p size divided by 8 64-bit words from the address @p pa.
 *   @traced_from{HLRQ_MULTIBOOT_ZERO_RAM_01}
 *
 * @design
 * 1. Set @p p to @p{(volatile uint64_t *) (uintptr_t) pa}.
 *    @llrref{LLRQ_MULTIBOOT_ZERO_RAM_01}
 * 2. Set @p i to @p{0U}; then while @p i is less than @p{(size / 8U)}, repeat
 *    (after each pass: increment @p i): @llrref{LLRQ_MULTIBOOT_ZERO_RAM_01}
 *    1. Set @p{p[i]} to @p{0U}.
 *
 * @calls
 * None.
 */
static void zero_ram(uint64_t pa, uint64_t size)
{
    volatile uint64_t *p = (volatile uint64_t *) (uintptr_t) pa;

    for (uint64_t i = 0U; i < (size / 8U); i++) {
        p[i] = 0U;
    }
}

/**
 * @funcname put32
 *
 * @description
 * Writes a 32-bit value to guest RAM at a host-physical address.
 *
 * @params
 * @table
 * @row{pa, uint64_t, [in] The host-physical address.}
 * @row{value, uint32_t, [in] The value.}
 * @endtable
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{p, volatile uint32_t *, The word}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_MULTIBOOT_PUT32_01}: @p put32() shall write a 32-bit value to
 *   guest RAM at a host physical address.
 *   @traced_from{SRQ_HV_VM_005}
 *   @traces_to{LLRQ_MULTIBOOT_PUT32_01}
 *
 * @llr
 * - @llrid{LLRQ_MULTIBOOT_PUT32_01}: @p put32() shall write the 32-bit value
 *   @p value once at the address @p pa.
 *   @traced_from{HLRQ_MULTIBOOT_PUT32_01}
 *
 * @design
 * 1. Set @p p to @p{(volatile uint32_t *) (uintptr_t) pa}.
 *    @llrref{LLRQ_MULTIBOOT_PUT32_01}
 * 2. Set @p{*p} to @p value. @llrref{LLRQ_MULTIBOOT_PUT32_01}
 *
 * @calls
 * None.
 */
static void put32(uint64_t pa, uint32_t value)
{
    volatile uint32_t *p = (volatile uint32_t *) (uintptr_t) pa;

    *p = value;
}

/**
 * @funcname put_mmap_entry
 *
 * @description
 * Writes one RAM entry of the Multiboot memory map.
 *
 * @params
 * @table
 * @row{pa, uint64_t, [in] The host-physical address of the entry.}
 * @row{base, uint64_t, [in] The guest-physical start of the RAM.}
 * @row{length, uint64_t, [in] The length of the RAM.}
 * @endtable
 *
 * @globals
 * None.
 *
 * @locals
 * None.
 *
 * @hlr
 * - @hlrid{HLRQ_MULTIBOOT_PUT_MMAP_ENTRY_01}: @p put_mmap_entry() shall write a
 *   RAM entry of the Multiboot memory map.
 *   @traced_from{SRQ_HV_VM_005}
 *   @traces_to{LLRQ_MULTIBOOT_PUT_MMAP_ENTRY_01}
 *
 * @llr
 * - @llrid{LLRQ_MULTIBOOT_PUT_MMAP_ENTRY_01}: @p put_mmap_entry() shall write
 *   with @p put32(), at @p pa and every 4 bytes after it, in this order:
 *   @p{MMAP_ENTRY_SIZE} minus 4, the low and the high 32 bits of @p base, the
 *   low and the high 32 bits of @p length, and @p{MMAP_RAM}.
 *   @traced_from{HLRQ_MULTIBOOT_PUT_MMAP_ENTRY_01}
 *
 * @design
 * 1. Call @p put32() with the arguments @p pa and @p{MMAP_ENTRY_SIZE - 4U}.
 *    @llrref{LLRQ_MULTIBOOT_PUT_MMAP_ENTRY_01}
 * 2. Call @p put32() with the arguments @p{pa + 4U} and @p{(uint32_t) base}.
 *    @llrref{LLRQ_MULTIBOOT_PUT_MMAP_ENTRY_01}
 * 3. Call @p put32() with the arguments @p{pa + 8U} and
 *    @p{(uint32_t) (base >> 32)}. @llrref{LLRQ_MULTIBOOT_PUT_MMAP_ENTRY_01}
 * 4. Call @p put32() with the arguments @p{pa + 12U} and @p{(uint32_t) length}.
 *    @llrref{LLRQ_MULTIBOOT_PUT_MMAP_ENTRY_01}
 * 5. Call @p put32() with the arguments @p{pa + 16U} and
 *    @p{(uint32_t) (length >> 32)}. @llrref{LLRQ_MULTIBOOT_PUT_MMAP_ENTRY_01}
 * 6. Call @p put32() with the arguments @p{pa + 20U} and @p{MMAP_RAM}.
 *    @llrref{LLRQ_MULTIBOOT_PUT_MMAP_ENTRY_01}
 *
 * @calls
 * - put32()
 */
static void put_mmap_entry(uint64_t pa, uint64_t base, uint64_t length)
{
    put32(pa, MMAP_ENTRY_SIZE - 4U);    // Size of the rest of the entry
    put32(pa + 4U, (uint32_t) base);
    put32(pa + 8U, (uint32_t) (base >> 32));
    put32(pa + 12U, (uint32_t) length);
    put32(pa + 16U, (uint32_t) (length >> 32));
    put32(pa + 20U, MMAP_RAM);
}

/**
 * @funcname write_mbi
 *
 * @description
 * Writes the Multiboot information of a VM at HV_GUEST_MBI in its RAM: the
 * memory sizes, the memory map and the boot loader's name.
 *
 * @params
 * @table
 * @row{vm, const hv_vm_t *, [in] The VM.}
 * @endtable
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{loader_name, static const char[17], The boot loader's name}
 * @row{mbi, uint64_t, The host-physical address of the information}
 * @row{size, uint64_t, The VM's RAM size}
 * @row{name, uint8_t *, Where the boot loader's name goes}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_MULTIBOOT_WRITE_MBI_01}: @p write_mbi() shall write the
 *   Multiboot information of a VM at its address in the VM's RAM: the memory
 *   sizes, a memory map and the name of the boot loader.
 *   @traced_from{SRQ_HV_VM_005}
 *   @traces_to{LLRQ_MULTIBOOT_WRITE_MBI_01, LLRQ_MULTIBOOT_WRITE_MBI_02}
 *
 * @llr
 * - @llrid{LLRQ_MULTIBOOT_WRITE_MBI_01}: @p write_mbi() shall write with
 *   @p put32(), in the Multiboot information at @p{HV_GUEST_MBI} in the RAM of
 *   the VM: @p{MBI_FLAG_MEM | MBI_FLAG_MMAP | MBI_FLAG_LOADER} in
 *   @p{MBI_FLAGS}, @p{LOW_MEMORY_END} divided by 1024 in @p{MBI_MEM_LOWER}, the
 *   memory size of the configuration minus @p{HIGH_MEMORY_START}, divided by
 *   1024, in @p{MBI_MEM_UPPER}, 2 times @p{MMAP_ENTRY_SIZE} in
 *   @p{MBI_MMAP_LENGTH}, @p{HV_GUEST_MBI} plus @p{MBI_MMAP_OFFSET} in
 *   @p{MBI_MMAP_ADDR}, and @p{HV_GUEST_MBI} plus @p{MBI_NAME_OFFSET} in
 *   @p{MBI_LOADER_NAME}.
 *   @traced_from{HLRQ_MULTIBOOT_WRITE_MBI_01}
 * - @llrid{LLRQ_MULTIBOOT_WRITE_MBI_02}: @p write_mbi() shall write with
 *   @p put_mmap_entry(), at @p{MBI_MMAP_OFFSET} of the information, an entry of
 *   @p{LOW_MEMORY_END} bytes from 0, and after it an entry from
 *   @p{HIGH_MEMORY_START} of the memory size minus @p{HIGH_MEMORY_START} bytes,
 *   and copy @p{"JetOS hypervisor"} with its 0 byte to @p{MBI_NAME_OFFSET} of
 *   the information with @p memcpy().
 *   @traced_from{HLRQ_MULTIBOOT_WRITE_MBI_01}
 *
 * @design
 * 1. Set @p mbi to @p{vm->ram_base + HV_GUEST_MBI}.
 *    @llrref{LLRQ_MULTIBOOT_WRITE_MBI_01}, @llrref{LLRQ_MULTIBOOT_WRITE_MBI_02}
 * 2. Set @p size to @p{vm->config->memory_size}.
 *    @llrref{LLRQ_MULTIBOOT_WRITE_MBI_01}, @llrref{LLRQ_MULTIBOOT_WRITE_MBI_02}
 * 3. Set @p name to @p{(uint8_t *) (uintptr_t) (mbi + MBI_NAME_OFFSET)}.
 *    @llrref{LLRQ_MULTIBOOT_WRITE_MBI_02}
 * 4. Call @p put32() with the arguments @p{mbi + MBI_FLAGS} and
 *    @p{MBI_FLAG_MEM | MBI_FLAG_MMAP | MBI_FLAG_LOADER}.
 *    @llrref{LLRQ_MULTIBOOT_WRITE_MBI_01}
 * 5. Call @p put32() with the arguments @p{mbi + MBI_MEM_LOWER} and
 *    @p{LOW_MEMORY_END / 1024U}. @llrref{LLRQ_MULTIBOOT_WRITE_MBI_01}
 * 6. Call @p put32() with the arguments @p{mbi + MBI_MEM_UPPER} and
 *    @p{(uint32_t) ((size - HIGH_MEMORY_START) / 1024U)}.
 *    @llrref{LLRQ_MULTIBOOT_WRITE_MBI_01}
 * 7. Call @p put32() with the arguments @p{mbi + MBI_MMAP_LENGTH} and
 *    @p{2U * MMAP_ENTRY_SIZE}. @llrref{LLRQ_MULTIBOOT_WRITE_MBI_01}
 * 8. Call @p put32() with the arguments @p{mbi + MBI_MMAP_ADDR} and
 *    @p{HV_GUEST_MBI + MBI_MMAP_OFFSET}. @llrref{LLRQ_MULTIBOOT_WRITE_MBI_01}
 * 9. Call @p put32() with the arguments @p{mbi + MBI_LOADER_NAME} and
 *    @p{HV_GUEST_MBI + MBI_NAME_OFFSET}. @llrref{LLRQ_MULTIBOOT_WRITE_MBI_01}
 * 10. Call @p put_mmap_entry() with the arguments @p{mbi + MBI_MMAP_OFFSET},
 *     @p{0U} and @p{LOW_MEMORY_END}. @llrref{LLRQ_MULTIBOOT_WRITE_MBI_02}
 * 11. Call @p put_mmap_entry() with the arguments
 *     @p{mbi + MBI_MMAP_OFFSET + MMAP_ENTRY_SIZE}, @p{HIGH_MEMORY_START} and
 *     @p{size - HIGH_MEMORY_START}. @llrref{LLRQ_MULTIBOOT_WRITE_MBI_02}
 * 12. Call @p memcpy() with the arguments @p name, @p loader_name and
 *     @p{sizeof(loader_name)}. @llrref{LLRQ_MULTIBOOT_WRITE_MBI_02}
 *
 * @calls
 * - put32()
 * - put_mmap_entry()
 * - memcpy()
 */
static void write_mbi(const hv_vm_t *vm)
{
    static const char loader_name[] = "JetOS hypervisor";
    uint64_t mbi = vm->ram_base + HV_GUEST_MBI;
    uint64_t size = vm->config->memory_size;
    uint8_t *name = (uint8_t *) (uintptr_t) (mbi + MBI_NAME_OFFSET);

    // Fields given: memory sizes (KiB), memory map, boot loader name.
    put32(mbi + MBI_FLAGS, MBI_FLAG_MEM | MBI_FLAG_MMAP | MBI_FLAG_LOADER);
    put32(mbi + MBI_MEM_LOWER, LOW_MEMORY_END / 1024U);
    put32(mbi + MBI_MEM_UPPER, (uint32_t) ((size - HIGH_MEMORY_START)
                                           / 1024U));
    put32(mbi + MBI_MMAP_LENGTH, 2U * MMAP_ENTRY_SIZE);
    put32(mbi + MBI_MMAP_ADDR, HV_GUEST_MBI + MBI_MMAP_OFFSET);
    put32(mbi + MBI_LOADER_NAME, HV_GUEST_MBI + MBI_NAME_OFFSET);
    // RAM below 640 KiB and from 1 MiB to the end of the VM's RAM.
    put_mmap_entry(mbi + MBI_MMAP_OFFSET, 0U, LOW_MEMORY_END);
    put_mmap_entry(mbi + MBI_MMAP_OFFSET + MMAP_ENTRY_SIZE,
                   HIGH_MEMORY_START, size - HIGH_MEMORY_START);
    (void) memcpy(name, loader_name, sizeof(loader_name));
}

/**
 * @funcname vm_load
 *
 * @description
 * Loads a VM, at its first start and at each reset: clears its RAM, copies
 * its image, writes the Multiboot information and resets its devices.
 *
 * @params
 * @table
 * @row{vm, hv_vm_t *, [in,out] The VM.}
 * @endtable
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{cfg, const hv_vm_config_t *, The VM's configuration}
 * @row{image_size, uint64_t, The size of the image}
 * @row{load, uint64_t, The guest-physical load address}
 * @row{load_end, uint64_t, The end of the loaded bytes}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_MULTIBOOT_VM_LOAD_01}: @p vm_load() shall load a VM at its
 *   first start and at each reset: clear its RAM, copy its image, write the
 *   Multiboot information and reset its devices.
 *   @traced_from{SRQ_HV_VM_004, SRQ_HV_VM_005}
 *   @traces_to{LLRQ_MULTIBOOT_VM_LOAD_02}
 * - @hlrid{HLRQ_MULTIBOOT_VM_LOAD_02}: @p vm_load() shall stop, with a message,
 *   if the image does not fit into the RAM of the VM or its entry is outside
 *   it.
 *   @traced_from{SRQ_HV_ERR_003}
 *   @traces_to{LLRQ_MULTIBOOT_VM_LOAD_01}
 *
 * @llr
 * - @llrid{LLRQ_MULTIBOOT_VM_LOAD_01}: If the load address of the configuration
 *   is less than @p{HIGH_MEMORY_START}, or the load address plus the size of
 *   the image is more than @p bss_end, or @p bss_end is more than
 *   @p memory_size, or @p entry is less than the load address, or @p entry is
 *   not less than the load address plus the size of the image, @p vm_load()
 *   shall call @p vm_print() with the VM and
 *   @p{"image doesn't fit into the VM's RAM"}, and then @p hv_fatal() with
 *   @p{"bad VM image"}.
 *   @traced_from{HLRQ_MULTIBOOT_VM_LOAD_02}
 * - @llrid{LLRQ_MULTIBOOT_VM_LOAD_02}: If the load address of the configuration
 *   is @p{HIGH_MEMORY_START} or more, the load address plus the size of the
 *   image is not more than @p bss_end, @p bss_end is not more than
 *   @p memory_size, and @p entry is from the load address to below the load
 *   address plus the size of the image, @p vm_load() shall, in this order, call
 *   @p zero_ram() with the RAM base of the VM and @p memory_size, copy the
 *   image to the RAM base plus the load address with @p memcpy(), call
 *   @p write_mbi(), @p vpic_reset() for the PIC of the VM and @p vpit_reset()
 *   for its PIT, and set every byte of @p io_logged of the VM to 0 with
 *   @p memset().
 *   @traced_from{HLRQ_MULTIBOOT_VM_LOAD_01}
 *
 * @design
 * 1. Set @p cfg to @p{vm->config}. @llrref{LLRQ_MULTIBOOT_VM_LOAD_01},
 *    @llrref{LLRQ_MULTIBOOT_VM_LOAD_02}
 * 2. Set @p image_size to the value at @p{cfg->image_size}.
 *    @llrref{LLRQ_MULTIBOOT_VM_LOAD_01}, @llrref{LLRQ_MULTIBOOT_VM_LOAD_02}
 * 3. Set @p{load} to @p{cfg->load_addr}. @llrref{LLRQ_MULTIBOOT_VM_LOAD_01},
 *    @llrref{LLRQ_MULTIBOOT_VM_LOAD_02}
 * 4. Set @p load_end to @p{load + image_size}.
 *    @llrref{LLRQ_MULTIBOOT_VM_LOAD_01}, @llrref{LLRQ_MULTIBOOT_VM_LOAD_02}
 * 5. If @p{load} is less than @p{HIGH_MEMORY_START} or @p load_end is greater
 *    than @p{cfg->bss_end} or @p{cfg->bss_end} is greater than
 *    @p{cfg->memory_size} or @p{cfg->entry} is less than @p{load} or
 *    @p{cfg->entry} is greater than or equal to @p{load_end}:
 *    @llrref{LLRQ_MULTIBOOT_VM_LOAD_01}
 *    1. Call @p vm_print() with the arguments @p vm and
 *       @p{"image doesn't fit into the VM's RAM"}.
 *    2. Call @p hv_fatal() with the argument @p{"bad VM image"}.
 * 6. Call @p zero_ram() with the arguments @p{vm->ram_base} and
 *    @p{cfg->memory_size}. @llrref{LLRQ_MULTIBOOT_VM_LOAD_02}
 * 7. Call @p memcpy() with the arguments
 *    @p{(uint8_t *) (uintptr_t) (vm->ram_base + load)}, @p{cfg->image} and
 *    @p{(size_t) image_size}. @llrref{LLRQ_MULTIBOOT_VM_LOAD_02}
 * 8. Call @p write_mbi() with the argument @p vm.
 *    @llrref{LLRQ_MULTIBOOT_VM_LOAD_02}
 * 9. Call @p vpic_reset() with the address of @p{vm->arch.pic}.
 *    @llrref{LLRQ_MULTIBOOT_VM_LOAD_02}
 * 10. Call @p vpit_reset() with the address of @p{vm->arch.pit}.
 *     @llrref{LLRQ_MULTIBOOT_VM_LOAD_02}
 * 11. Call @p memset() with the arguments @p{vm->arch.io_logged}, @p 0 and
 *     @p{sizeof(vm->arch.io_logged)}. @llrref{LLRQ_MULTIBOOT_VM_LOAD_02}
 *
 * @calls
 * - vm_print()
 * - hv_fatal()
 * - zero_ram()
 * - memcpy()
 * - write_mbi()
 * - vpic_reset()
 * - vpit_reset()
 * - memset()
 */
void vm_load(hv_vm_t *vm)
{
    const hv_vm_config_t *cfg = vm->config;
    uint64_t image_size = *cfg->image_size;
    uint64_t load = cfg->load_addr;
    uint64_t load_end = load + image_size;

    // hvconfig.py checks this too; the RAM is never written outside.
    if ((load < HIGH_MEMORY_START) || (load_end > cfg->bss_end)
        || (cfg->bss_end > cfg->memory_size) || (cfg->entry < load)
        || (cfg->entry >= load_end)) {
        vm_print(vm, "image doesn't fit into the VM's RAM");
        hv_fatal("bad VM image");
    }

    // Cleared RAM, then the loaded bytes (the BSS after them stays 0).
    zero_ram(vm->ram_base, cfg->memory_size);
    (void) memcpy((uint8_t *) (uintptr_t) (vm->ram_base + load), cfg->image,
                  (size_t) image_size);
    write_mbi(vm);

    // Devices as after power-on; unhandled ports are reported again.
    vpic_reset(&vm->arch.pic);
    vpit_reset(&vm->arch.pit);
    (void) memset(vm->arch.io_logged, 0, sizeof(vm->arch.io_logged));
}
