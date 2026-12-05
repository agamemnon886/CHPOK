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
 * hypervisor/arch/arm64/load.c (the code of the processor architecture is in
 * hypervisor/csps); system registers are accessed with read_sysreg(),
 * write_sysreg() and isb(), shared with the kernel; memcpy() and memset() of
 * the library shared with the kernel replace hv_memcpy() and hv_memset().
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
 * Virtual machines on arm64: their serial ports and stage-2 translation,
 * and loading them as QEMU's ELF loader does: the image at its
 * guest-physical addresses (hvconfig.py made it flat and checked it), the
 * VM's device tree (made by hvconfig.py) at the start of its RAM.
 *
 * A guest PL011 whose host port is a PL011 too (COM1, COM2) is passed
 * through: stage 2 maps it to the host's, at any address. Otherwise it is
 * emulated (vuart.c) and forwarded to the host port, a PCI 16550.
 */

#include <arch/internal.h>

/**
 * @funcname print_port_hint
 *
 * @description
 * Prints the QEMU option that makes a missing host port: COM1 and COM2 are the
 * PL011s (-serial), the others PCI 16550s (qemu.sh of hvconfig.py).
 *
 * @params
 * @table
 * @row{port, uint16_t, [in] The port number.}
 * @endtable
 *
 * @globals
 * None.
 *
 * @locals
 * None.
 *
 * @hlr
 * - @hlrid{HLRQ_LOAD_PRINT_PORT_HINT_01}: @p print_port_hint() shall print the
 *   option of QEMU that creates a missing serial port: a @p{-serial} option for
 *   COM1 and COM2, a PCI serial device in its slot for the others.
 *   @traced_from{SRQ_HV_ERR_004}
 *   @traces_to{LLRQ_LOAD_PRINT_PORT_HINT_01, LLRQ_LOAD_PRINT_PORT_HINT_02,
 *     LLRQ_LOAD_PRINT_PORT_HINT_03}
 *
 * @llr
 * - @llrid{LLRQ_LOAD_PRINT_PORT_HINT_01}: If @p port is @p{HV_PORT_COM1},
 *   @p print_port_hint() shall call @p hv_printf() once with
 *   @p{"[hv] (QEMU: a -serial option)\n"}.
 *   @traced_from{HLRQ_LOAD_PRINT_PORT_HINT_01}
 * - @llrid{LLRQ_LOAD_PRINT_PORT_HINT_02}: If @p port is @p{HV_PORT_COM2},
 *   @p print_port_hint() shall call @p hv_printf() once with
 *   @p{"[hv] (QEMU: a second -serial option)\n"}.
 *   @traced_from{HLRQ_LOAD_PRINT_PORT_HINT_01}
 * - @llrid{LLRQ_LOAD_PRINT_PORT_HINT_03}: If @p port is neither
 *   @p{HV_PORT_COM1} nor @p{HV_PORT_COM2}, @p print_port_hint() shall call
 *   @p hv_printf() once with @p{"[hv] (QEMU: -device pci-serial,addr=0x%%x)\n"}
 *   and @p{0x10} plus @p port minus @p{HV_PORT_COM3}.
 *   @traced_from{HLRQ_LOAD_PRINT_PORT_HINT_01}
 *
 * @design
 * 1. If @p port is equal to @p{HV_PORT_COM1}:
 *    @llrref{LLRQ_LOAD_PRINT_PORT_HINT_01}
 *    1. Call @p hv_printf() with the argument
 *       @p{"[hv] (QEMU: a -serial option)\n"}.
 * 2. Otherwise, if @p port is equal to @p{HV_PORT_COM2}:
 *    @llrref{LLRQ_LOAD_PRINT_PORT_HINT_02}
 *    1. Call @p hv_printf() with the argument
 *       @p{"[hv] (QEMU: a second -serial option)\n"}.
 * 3. Otherwise: @llrref{LLRQ_LOAD_PRINT_PORT_HINT_03}
 *    1. Call @p hv_printf() with the arguments
 *       @p{"[hv] (QEMU: -device pci-serial,addr=0x%%x)\n"} and
 *       @p{0x10U + ((uint32_t) port - HV_PORT_COM3)}.
 *
 * @calls
 * - hv_printf()
 */
static void print_port_hint(uint16_t port)
{
    if (port == HV_PORT_COM1) {
        hv_printf("[hv] (QEMU: a -serial option)\n");
    } else if (port == HV_PORT_COM2) {
        hv_printf("[hv] (QEMU: a second -serial option)\n");
    } else {
        hv_printf("[hv] (QEMU: -device pci-serial,addr=0x%x)\n",
                  0x10U + ((uint32_t) port - HV_PORT_COM3));
    }
}

/**
 * @funcname setup_uart
 *
 * @description
 * Gives a guest UART its host port (or none); stops the hypervisor if the port
 * doesn't exist.
 *
 * @params
 * @table
 * @row{vm, const hv_vm_t *, [in] The VM.}
 * @row{uart, hv_vuart_t *, [out] The guest UART.}
 * @row{port, uint16_t, [in] The host port number, or HV_PORT_NONE.}
 * @endtable
 *
 * @globals
 * None.
 *
 * @locals
 * None.
 *
 * @hlr
 * - @hlrid{HLRQ_LOAD_SETUP_UART_01}: @p setup_uart() shall give a UART of a
 *   guest the serial port of the host that the configuration names, used
 *   directly if it is a PL011, and reset it.
 *   @traced_from{SRQ_HV_CON_004, SRQ_HV_CON_005}
 *   @traces_to{LLRQ_LOAD_SETUP_UART_02}
 * - @hlrid{HLRQ_LOAD_SETUP_UART_02}: @p setup_uart() shall stop the hypervisor,
 *   with a message and the QEMU option, if that port does not exist.
 *   @traced_from{SRQ_HV_ERR_004}
 *   @traces_to{LLRQ_LOAD_SETUP_UART_01}
 *
 * @llr
 * - @llrid{LLRQ_LOAD_SETUP_UART_01}: If @p port is not @p{HV_PORT_NONE} and
 *   @p hv_uart_present() returns false for it, @p setup_uart() shall call, in
 *   this order, @p hv_printf() with
 *   @p{"[hv] %%s: its serial port %%s doesn't exist\n"}, the name of the VM and
 *   the result of @p hv_port_name() for @p port, @p print_port_hint() with
 *   @p port, and @p hv_fatal() with
 *   @p{"a serial port of the configuration is missing"}.
 *   @traced_from{HLRQ_LOAD_SETUP_UART_02}
 * - @llrid{LLRQ_LOAD_SETUP_UART_02}: If @p port is @p{HV_PORT_NONE}, or
 *   @p hv_uart_present() returns true for it, @p setup_uart() shall set
 *   @p host_port of the UART to @p port and @p passthrough to the result of
 *   @p hv_uart_is_pl011() for @p port, and call @p vuart_reset() once with the
 *   UART.
 *   @traced_from{HLRQ_LOAD_SETUP_UART_01}
 *
 * @design
 * 1. If @p port is not equal to @p{HV_PORT_NONE} and @p{hv_uart_present(port)}
 *    is false: @llrref{LLRQ_LOAD_SETUP_UART_01}
 *    1. Call @p hv_printf() with the arguments
 *       @p{"[hv] %%s: its serial port %%s doesn't exist\n"},
 *       @p{vm->config->name} and @p{hv_port_name(port)}.
 *    2. Call @p print_port_hint() with the argument @p port.
 *    3. Call @p hv_fatal() with the argument
 *       @p{"a serial port of the configuration is missing"}.
 * 2. Set @p{uart->host_port} to @p port. @llrref{LLRQ_LOAD_SETUP_UART_02}
 * 3. Call @p hv_uart_is_pl011() with the argument @p port, and store the result
 *    in @p{uart->passthrough}. @llrref{LLRQ_LOAD_SETUP_UART_02}
 * 4. Call @p vuart_reset() with the argument @p uart.
 *    @llrref{LLRQ_LOAD_SETUP_UART_02}
 *
 * @calls
 * - hv_uart_present()
 * - hv_printf()
 * - hv_port_name()
 * - print_port_hint()
 * - hv_fatal()
 * - hv_uart_is_pl011()
 * - vuart_reset()
 */
static void setup_uart(const hv_vm_t *vm, hv_vuart_t *uart, uint16_t port)
{
    if ((port != HV_PORT_NONE) && !hv_uart_present(port)) {
        hv_printf("[hv] %s: its serial port %s doesn't exist\n",
                  vm->config->name, hv_port_name(port));
        print_port_hint(port);
        hv_fatal("a serial port of the configuration is missing");
    }
    uart->host_port = port;
    uart->passthrough = hv_uart_is_pl011(port);
    vuart_reset(uart);
}

/**
 * @funcname hv_arch_vm_init
 *
 * @description
 * Sets up the arm64 part of a VM, once its RAM is placed: its serial ports and
 * its stage-2 tables.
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
 * None.
 *
 * @hlr
 * - @hlrid{HLRQ_LOAD_HV_ARCH_VM_INIT_01}: @p hv_arch_vm_init() shall set up the
 *   arm64 part of a VM once its RAM is placed: its two serial ports and its
 *   stage 2 tables.
 *   @traced_from{SRQ_HV_MEM_001, SRQ_HV_CON_004, SRQ_HV_CON_005}
 *   @traces_to{LLRQ_LOAD_HV_ARCH_VM_INIT_01}
 *
 * @llr
 * - @llrid{LLRQ_LOAD_HV_ARCH_VM_INIT_01}: @p hv_arch_vm_init() shall call
 *   @p setup_uart() with the VM, its UART 0 and the console port of its
 *   configuration, then with the VM, its UART 1 and the GDB port of its
 *   configuration, and then set @p vttbr of the VM to the result of
 *   @p stage2_build() for the VM and the result of @p gic_gicv_base().
 *   @traced_from{HLRQ_LOAD_HV_ARCH_VM_INIT_01}
 *
 * @design
 * 1. Call @p setup_uart() with the arguments @p vm, the address of
 *    @p{vm->arch.uart[0]} and @p{vm->config->console_port}.
 *    @llrref{LLRQ_LOAD_HV_ARCH_VM_INIT_01}
 * 2. Call @p setup_uart() with the arguments @p vm, the address of
 *    @p{vm->arch.uart[1]} and @p{vm->config->gdb_port}.
 *    @llrref{LLRQ_LOAD_HV_ARCH_VM_INIT_01}
 * 3. Call @p stage2_build() with the arguments @p vm and @p gic_gicv_base(),
 *    and store the result in @p{vm->arch.vttbr}.
 *    @llrref{LLRQ_LOAD_HV_ARCH_VM_INIT_01}
 *
 * @calls
 * - setup_uart()
 * - stage2_build()
 * - gic_gicv_base()
 */
void hv_arch_vm_init(hv_vm_t *vm)
{
    setup_uart(vm, &vm->arch.uart[0], vm->config->console_port);
    setup_uart(vm, &vm->arch.uart[1], vm->config->gdb_port);
    vm->arch.vttbr = stage2_build(vm, gic_gicv_base());
}

/*
 * MISRA C:2025 Rule 11.4 deviation (the rest of this file): the guest RAM
 * is used by host-physical address (identity-mapped), converted to
 * pointers.
 */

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
 * - @hlrid{HLRQ_LOAD_ZERO_RAM_01}: @p zero_ram() shall clear guest RAM at a
 *   host physical address.
 *   @traced_from{SRQ_HV_VM_004}
 *   @traces_to{LLRQ_LOAD_ZERO_RAM_01}
 *
 * @llr
 * - @llrid{LLRQ_LOAD_ZERO_RAM_01}: @p zero_ram() shall write 0 to each of the
 *   @p size divided by 8 64-bit words from the address @p pa.
 *   @traced_from{HLRQ_LOAD_ZERO_RAM_01}
 *
 * @design
 * 1. Set @p p to @p{(volatile uint64_t *) (uintptr_t) pa}.
 *    @llrref{LLRQ_LOAD_ZERO_RAM_01}
 * 2. Set @p i to @p{0U}; then while @p i is less than @p{(size / 8U)}, repeat
 *    (after each pass: increment @p i): @llrref{LLRQ_LOAD_ZERO_RAM_01}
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
 * @funcname clean_caches
 *
 * @description
 * Writes the data cache back to memory over guest RAM and drops the instruction
 * cache, because the guest starts with its MMU (and its caches) off.
 *
 * @params
 * @table
 * @row{pa, uint64_t, [in] The host-physical address.}
 * @row{size, uint64_t, [in] The size.}
 * @endtable
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{line, uint64_t, The smallest data cache line size (CTR_EL0)}
 * @row{a, uint64_t, The address of a line}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LOAD_CLEAN_CACHES_01}: @p clean_caches() shall write the data
 *   cache back to memory over the RAM of a VM and drop the instruction cache.
 *   @traced_from{SRQ_HV_MEM_004}
 *   @traces_to{LLRQ_LOAD_CLEAN_CACHES_01, LLRQ_LOAD_CLEAN_CACHES_02}
 *
 * @llr
 * - @llrid{LLRQ_LOAD_CLEAN_CACHES_01}: For each address from @p pa rounded down
 *   to a multiple of the line size (4 shifted left by the field
 *   @p{CTR_DMINLINE_MASK} at @p{CTR_DMINLINE_SHIFT} of CTR_EL0) to below @p pa
 *   plus @p size, in steps of the line size, @p clean_caches() shall call
 *   @p arm64_dc_cvac() once.
 *   @traced_from{HLRQ_LOAD_CLEAN_CACHES_01}
 * - @llrid{LLRQ_LOAD_CLEAN_CACHES_02}: @p clean_caches() shall then call, in
 *   this order, @p arm64_dsb_ish(), @p arm64_ic_iallu(), @p arm64_dsb_ish() and
 *   @p isb().
 *   @traced_from{HLRQ_LOAD_CLEAN_CACHES_01}
 *
 * @design
 * 1. Set @p line to @p{4UL << ((read_sysreg(ctr_el0) >> CTR_DMINLINE_SHIFT) &}
 *    @p{CTR_DMINLINE_MASK)}. @llrref{LLRQ_LOAD_CLEAN_CACHES_01}
 * 2. Set @p a to @p{pa & ~(line - 1U)}; then while @p a is less than
 *    @p{(pa + size)}, repeat (after each pass: add @p line to @p a):
 *    @llrref{LLRQ_LOAD_CLEAN_CACHES_01}
 *    1. Call @p arm64_dc_cvac() with the argument @p a.
 * 3. Call @p arm64_dsb_ish(). @llrref{LLRQ_LOAD_CLEAN_CACHES_02}
 * 4. Call @p arm64_ic_iallu(). @llrref{LLRQ_LOAD_CLEAN_CACHES_02}
 * 5. Call @p arm64_dsb_ish(). @llrref{LLRQ_LOAD_CLEAN_CACHES_02}
 * 6. Call @p isb(). @llrref{LLRQ_LOAD_CLEAN_CACHES_02}
 *
 * @calls
 * - arm64_dc_cvac()
 * - arm64_dsb_ish()
 * - arm64_ic_iallu()
 * - isb()
 */
static void clean_caches(uint64_t pa, uint64_t size)
{
    uint64_t line = 4UL << ((read_sysreg(ctr_el0) >> CTR_DMINLINE_SHIFT)
                            & CTR_DMINLINE_MASK);

    for (uint64_t a = pa & ~(line - 1U); a < (pa + size); a += line) {
        arm64_dc_cvac(a);
    }
    arm64_dsb_ish();
    arm64_ic_iallu();
    arm64_dsb_ish();
    isb();
}

/**
 * @funcname vm_load
 *
 * @description
 * Loads a VM, at its first start and at each reset: clears its RAM, copies its
 * device tree and image, resets its devices. Runs on the VM's CPU.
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
 * @row{dtb_size, uint64_t, The size of the device tree}
 * @row{load, uint64_t, The guest-physical load address}
 * @row{load_end, uint64_t, The end of the loaded bytes}
 * @row{ram_end, uint64_t, The guest-physical end of the RAM}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LOAD_VM_LOAD_01}: @p vm_load() shall load a VM at its first
 *   start and at each reset: clear its RAM, copy its device tree to the start
 *   of the RAM and its image to its addresses, clean the caches, and reset its
 *   devices.
 *   @traced_from{SRQ_HV_VM_004, SRQ_HV_VM_006}
 *   @traces_to{LLRQ_LOAD_VM_LOAD_02}
 * - @hlrid{HLRQ_LOAD_VM_LOAD_02}: @p vm_load() shall stop, with a message, if
 *   the device tree or the image does not fit into the RAM of the VM or the
 *   entry is outside the image.
 *   @traced_from{SRQ_HV_ERR_003}
 *   @traces_to{LLRQ_LOAD_VM_LOAD_01}
 *
 * @llr
 * - @llrid{LLRQ_LOAD_VM_LOAD_01}: If @p boot_data of the configuration is NULL,
 *   or the size of the device tree (0 if @p boot_data_size is NULL) is more
 *   than @p{HV_GUEST_DTB_SPACE}, or the load address is less than
 *   @p{HV_GUEST_RAM} plus @p{HV_GUEST_DTB_SPACE}, or the load address plus the
 *   size of the image is more than @p bss_end, or @p bss_end is more than
 *   @p{HV_GUEST_RAM} plus @p memory_size, or @p entry is less than the load
 *   address, or @p entry is not less than the load address plus the size of the
 *   image, @p vm_load() shall call @p vm_print() with the VM and
 *   @p{"image doesn't fit into the VM's RAM"}, and then @p hv_fatal() with
 *   @p{"bad VM image"}.
 *   @traced_from{HLRQ_LOAD_VM_LOAD_02}
 * - @llrid{LLRQ_LOAD_VM_LOAD_02}: If @p boot_data of the configuration is not
 *   NULL, the size of the device tree (0 if @p boot_data_size is NULL) is not
 *   more than @p{HV_GUEST_DTB_SPACE}, the load address is not less than
 *   @p{HV_GUEST_RAM} plus @p{HV_GUEST_DTB_SPACE}, the load address plus the
 *   size of the image is not more than @p bss_end, @p bss_end is not more than
 *   @p{HV_GUEST_RAM} plus @p memory_size, and @p entry is from the load address
 *   to below the load address plus the size of the image, @p vm_load() shall,
 *   in this order, call @p zero_ram() with the RAM base of the VM and
 *   @p memory_size, copy with @p memcpy() the device tree to the RAM base and
 *   the image to the RAM base plus the load address minus @p{HV_GUEST_RAM},
 *   call @p clean_caches() with the RAM base and @p memory_size, call
 *   @p vgicd_reset() for the distributor of the VM and @p vuart_reset() for its
 *   UARTs 0 and 1, set @p timer_pending to false and @p timer_irqs to 0, and
 *   set every byte of @p mmio_logged of the VM to 0 with @p memset().
 *   @traced_from{HLRQ_LOAD_VM_LOAD_01}
 *
 * @design
 * 1. Set @p cfg to @p{vm->config}. @llrref{LLRQ_LOAD_VM_LOAD_01},
 *    @llrref{LLRQ_LOAD_VM_LOAD_02}
 * 2. Set @p image_size to the value at @p{cfg->image_size}.
 *    @llrref{LLRQ_LOAD_VM_LOAD_01}, @llrref{LLRQ_LOAD_VM_LOAD_02}
 * 3. Set @p dtb_size to the value at @p{cfg->boot_data_size} if
 *    @p{cfg->boot_data_size} is not NULL, otherwise @p{0U}.
 *    @llrref{LLRQ_LOAD_VM_LOAD_01}, @llrref{LLRQ_LOAD_VM_LOAD_02}
 * 4. Set @p{load} to @p{cfg->load_addr}. @llrref{LLRQ_LOAD_VM_LOAD_01},
 *    @llrref{LLRQ_LOAD_VM_LOAD_02}
 * 5. Set @p load_end to @p{load + image_size}. @llrref{LLRQ_LOAD_VM_LOAD_01},
 *    @llrref{LLRQ_LOAD_VM_LOAD_02}
 * 6. Set @p ram_end to @p{HV_GUEST_RAM + cfg->memory_size}.
 *    @llrref{LLRQ_LOAD_VM_LOAD_01}, @llrref{LLRQ_LOAD_VM_LOAD_02}
 * 7. If @p{cfg->boot_data} is NULL or @p dtb_size is greater than
 *    @p{HV_GUEST_DTB_SPACE} or @p{load} is less than
 *    @p{(HV_GUEST_RAM + HV_GUEST_DTB_SPACE)} or @p load_end is greater than
 *    @p{cfg->bss_end} or @p{cfg->bss_end} is greater than @p ram_end or
 *    @p{cfg->entry} is less than @p{load} or @p{cfg->entry} is greater than or
 *    equal to @p{load_end}: @llrref{LLRQ_LOAD_VM_LOAD_01}
 *    1. Call @p vm_print() with the arguments @p vm and
 *       @p{"image doesn't fit into the VM's RAM"}.
 *    2. Call @p hv_fatal() with the argument @p{"bad VM image"}.
 * 8. Call @p zero_ram() with the arguments @p{vm->ram_base} and
 *    @p{cfg->memory_size}. @llrref{LLRQ_LOAD_VM_LOAD_02}
 * 9. Call @p memcpy() with the arguments
 *    @p{(uint8_t *) (uintptr_t) vm->ram_base}, @p{cfg->boot_data} and
 *    @p{(size_t) dtb_size}. @llrref{LLRQ_LOAD_VM_LOAD_02}
 * 10. Call @p memcpy() with the arguments
 *     @p{(uint8_t *) (uintptr_t) (vm->ram_base + (load - HV_GUEST_RAM))},
 *     @p{cfg->image} and @p{(size_t) image_size}. @llrref{LLRQ_LOAD_VM_LOAD_02}
 * 11. Call @p clean_caches() with the arguments @p{vm->ram_base} and
 *     @p{cfg->memory_size}. @llrref{LLRQ_LOAD_VM_LOAD_02}
 * 12. Call @p vgicd_reset() with the address of @p{vm->arch.gicd}.
 *     @llrref{LLRQ_LOAD_VM_LOAD_02}
 * 13. Call @p vuart_reset() with the address of @p{vm->arch.uart[0]}.
 *     @llrref{LLRQ_LOAD_VM_LOAD_02}
 * 14. Call @p vuart_reset() with the address of @p{vm->arch.uart[1]}.
 *     @llrref{LLRQ_LOAD_VM_LOAD_02}
 * 15. Set @p{vm->arch.timer_pending} to @p false. @llrref{LLRQ_LOAD_VM_LOAD_02}
 * 16. Set @p{vm->arch.timer_irqs} to @p{0U}. @llrref{LLRQ_LOAD_VM_LOAD_02}
 * 17. Call @p memset() with the arguments @p{vm->arch.mmio_logged}, @p 0 and
 *     @p{sizeof(vm->arch.mmio_logged)}. @llrref{LLRQ_LOAD_VM_LOAD_02}
 *
 * @calls
 * - vm_print()
 * - hv_fatal()
 * - zero_ram()
 * - memcpy()
 * - clean_caches()
 * - vgicd_reset()
 * - vuart_reset()
 * - memset()
 */
void vm_load(hv_vm_t *vm)
{
    const hv_vm_config_t *cfg = vm->config;
    uint64_t image_size = *cfg->image_size;
    uint64_t dtb_size = (cfg->boot_data_size != NULL) ? *cfg->boot_data_size
                                                      : 0U;
    uint64_t load = cfg->load_addr;
    uint64_t load_end = load + image_size;
    uint64_t ram_end = HV_GUEST_RAM + cfg->memory_size;

    // hvconfig.py checks this too; the RAM is never written outside.
    if ((cfg->boot_data == NULL) || (dtb_size > HV_GUEST_DTB_SPACE)
        || (load < (HV_GUEST_RAM + HV_GUEST_DTB_SPACE))
        || (load_end > cfg->bss_end) || (cfg->bss_end > ram_end)
        || (cfg->entry < load) || (cfg->entry >= load_end)) {
        vm_print(vm, "image doesn't fit into the VM's RAM");
        hv_fatal("bad VM image");
    }

    // Cleared RAM, then the device tree and the image (its BSS stays 0).
    zero_ram(vm->ram_base, cfg->memory_size);
    (void) memcpy((uint8_t *) (uintptr_t) vm->ram_base, cfg->boot_data,
                  (size_t) dtb_size);
    (void) memcpy(
        (uint8_t *) (uintptr_t) (vm->ram_base + (load - HV_GUEST_RAM)),
        cfg->image, (size_t) image_size);
    clean_caches(vm->ram_base, cfg->memory_size);

    // Devices as after power-on; unhandled registers are reported again.
    vgicd_reset(&vm->arch.gicd);
    vuart_reset(&vm->arch.uart[0]);
    vuart_reset(&vm->arch.uart[1]);
    vm->arch.timer_pending = false;
    vm->arch.timer_irqs = 0U;
    (void) memset(vm->arch.mmio_logged, 0, sizeof(vm->arch.mmio_logged));
}
