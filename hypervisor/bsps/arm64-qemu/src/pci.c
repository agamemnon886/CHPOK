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
 * hypervisor/arch/arm64/pci.c (the code of the board, its devices and the
 * virtual devices of the VMs is in hypervisor/bsps).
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
 * The PCI serial ports of the host: qemu.sh (hvconfig.py) puts COMn, for n =
 * 3 to 16, as a QEMU pci-serial device (a 16550, 1b36:0002) in slot
 * 0x10 + n - 3 of bus 0. Nothing assigns their BARs when QEMU loads the
 * hypervisor directly, so each one gets I/O space 0x1000 + 0x10 * (n - 3)
 * here, and its I/O decoding is turned on.
 */

#include <arch/internal.h>

/**
 * @funcname config_read
 *
 * @description
 * Reads a 32-bit register of the PCI configuration space of a device of bus 0
 * (ECAM).
 *
 * @params
 * @table
 * @row{ecam, uint64_t, [in] The physical address of the configuration space.}
 * @row{slot, uint32_t, [in] The device number.}
 * @row{reg, uint32_t, [in] The register offset.}
 * @endtable
 *
 * @return The register value.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{address, uint64_t, The register's physical address}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_PCI_CONFIG_READ_01}: @p config_read() shall read a 32-bit
 *   register of the PCI configuration space of a device of bus 0.
 *   @traced_from{SRQ_HV_CON_006}
 *   @traces_to{LLRQ_PCI_CONFIG_READ_01}
 *
 * @llr
 * - @llrid{LLRQ_PCI_CONFIG_READ_01}: @p config_read() shall return the 32-bit
 *   value at the address @p ecam plus @p slot shifted left by @p{SLOT_SHIFT}
 *   plus @p reg, read once.
 *   @traced_from{HLRQ_PCI_CONFIG_READ_01}
 *
 * @design
 * 1. Set @p address to @p{ecam + ((uint64_t) slot << SLOT_SHIFT) + reg}.
 *    @llrref{LLRQ_PCI_CONFIG_READ_01}
 * 2. Return the value at @p{(const volatile uint32_t *) (uintptr_t) address}.
 *    @llrref{LLRQ_PCI_CONFIG_READ_01}
 *
 * @calls
 * None.
 */
/*
 * MISRA C:2025 Rule 11.4 deviation (config_read(), config_write()): the
 * PCI configuration space is used by physical address (identity-mapped),
 * converted to pointers.
 */
static uint32_t config_read(uint64_t ecam, uint32_t slot, uint32_t reg)
{
    uint64_t address = ecam + ((uint64_t) slot << SLOT_SHIFT) + reg;

    return *(const volatile uint32_t *) (uintptr_t) address;
}

/**
 * @funcname config_write
 *
 * @description
 * Writes a 32-bit register of the PCI configuration space of a device of bus 0
 * (ECAM).
 *
 * @params
 * @table
 * @row{ecam, uint64_t, [in] The physical address of the configuration space.}
 * @row{slot, uint32_t, [in] The device number.}
 * @row{reg, uint32_t, [in] The register offset.}
 * @row{value, uint32_t, [in] The value.}
 * @endtable
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{address, uint64_t, The register's physical address}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_PCI_CONFIG_WRITE_01}: @p config_write() shall write a 32-bit
 *   register of the PCI configuration space of a device of bus 0.
 *   @traced_from{SRQ_HV_CON_006}
 *   @traces_to{LLRQ_PCI_CONFIG_WRITE_01}
 *
 * @llr
 * - @llrid{LLRQ_PCI_CONFIG_WRITE_01}: @p config_write() shall write the 32-bit
 *   value @p value once at the address @p ecam plus @p slot shifted left by
 *   @p{SLOT_SHIFT} plus @p reg.
 *   @traced_from{HLRQ_PCI_CONFIG_WRITE_01}
 *
 * @design
 * 1. Set @p address to @p{ecam + ((uint64_t) slot << SLOT_SHIFT) + reg}.
 *    @llrref{LLRQ_PCI_CONFIG_WRITE_01}
 * 2. Set @p{*(volatile uint32_t *) (uintptr_t) address} to @p value.
 *    @llrref{LLRQ_PCI_CONFIG_WRITE_01}
 *
 * @calls
 * None.
 */
static void config_write(uint64_t ecam, uint32_t slot, uint32_t reg,
                         uint32_t value)
{
    uint64_t address = ecam + ((uint64_t) slot << SLOT_SHIFT) + reg;

    *(volatile uint32_t *) (uintptr_t) address = value;
}

/**
 * @funcname pci_find_serial_ports
 *
 * @description
 * Finds the PCI serial ports in the slots qemu.sh gives them (bus 0), gives
 * each one I/O space and records it as a host port.
 *
 * @params
 * @table
 * @row{ecam_base, uint64_t, [in] The physical address of the configuration
 *   space (0: no PCI).}
 * @row{ecam_size, uint64_t, [in] Its size.}
 * @endtable
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{port, uint32_t, The port number n of COMn}
 * @row{slot, uint32_t, The slot of COMn}
 * @row{id, uint32_t, The device and vendor ID in the slot}
 * @row{io, uint32_t, The I/O address given to the port}
 * @row{command, uint32_t, The command register}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_PCI_PCI_FIND_SERIAL_PORTS_01}: @p pci_find_serial_ports() shall
 *   find the serial ports COM3 to COM16 as PCI 16550 devices of bus 0 in slot
 *   @p{0x10} plus the port number minus 3, give each one I/O space and record
 *   it as a port of the host.
 *   @traced_from{SRQ_HV_CON_006}
 *   @traces_to{LLRQ_PCI_PCI_FIND_SERIAL_PORTS_01,
 *     LLRQ_PCI_PCI_FIND_SERIAL_PORTS_02, LLRQ_PCI_PCI_FIND_SERIAL_PORTS_03}
 *
 * @llr
 * - @llrid{LLRQ_PCI_PCI_FIND_SERIAL_PORTS_01}: If @p ecam_base is 0, or
 *   @p ecam_size is less than @p{SLOTS} shifted left by @p{SLOT_SHIFT},
 *   @p pci_find_serial_ports() shall return without reading or writing a
 *   register.
 *   @traced_from{HLRQ_PCI_PCI_FIND_SERIAL_PORTS_01}
 * - @llrid{LLRQ_PCI_PCI_FIND_SERIAL_PORTS_02}: If @p ecam_base is not 0 and
 *   @p ecam_size is not less than @p{SLOTS} shifted left by @p{SLOT_SHIFT},
 *   @p pci_find_serial_ports() shall read with @p config_read(), for each port
 *   from @p{FIRST_PORT} to @p{HV_NB_PORTS}, the register @p{PCI_ID} of the slot
 *   @p{FIRST_SLOT} plus the port minus @p{FIRST_PORT}.
 *   @traced_from{HLRQ_PCI_PCI_FIND_SERIAL_PORTS_01}
 * - @llrid{LLRQ_PCI_PCI_FIND_SERIAL_PORTS_03}: If and only if the ID read for a
 *   port is @p{PCI_DEVICE_SERIAL} shifted left by 16 plus
 *   @p{PCI_VENDOR_REDHAT}, @p pci_find_serial_ports() shall write to the slot
 *   with @p config_write() the I/O address @p{IO_BASE} plus @p{IO_STEP} times
 *   the port minus @p{FIRST_PORT} in @p{PCI_BAR0}, then the low 16 bits read
 *   from @p{PCI_COMMAND} with @p{PCI_COMMAND_IO} set in @p{PCI_COMMAND}, and
 *   call @p hv_uart_add() once with the port, @p{HV_HOST_PCI_IO} plus the I/O
 *   address and false.
 *   @traced_from{HLRQ_PCI_PCI_FIND_SERIAL_PORTS_01}
 *
 * @design
 * 1. If @p ecam_base is equal to @p{0U} or @p ecam_size is less than
 *    @p{((uint64_t) SLOTS << SLOT_SHIFT)}:
 *    @llrref{LLRQ_PCI_PCI_FIND_SERIAL_PORTS_01}
 *    1. Return.
 * 2. Set @p port to @p{FIRST_PORT}; then while @p port is less than or equal to
 *    @p{HV_NB_PORTS}, repeat (after each pass: increment @p port):
 *    @llrref{LLRQ_PCI_PCI_FIND_SERIAL_PORTS_02}
 *    1. Set @p slot to @p{FIRST_SLOT + (port - FIRST_PORT)}.
 *    2. Call @p config_read() with the arguments @p ecam_base, @p slot and
 *       @p{PCI_ID}, and store the result in @p id.
 *    3. If @p id is equal to
 *       @p{(((uint32_t) PCI_DEVICE_SERIAL << 16) | PCI_VENDOR_REDHAT)}:
 *       @llrref{LLRQ_PCI_PCI_FIND_SERIAL_PORTS_03}
 *       1. Set @p io to @p{IO_BASE + (IO_STEP * (port - FIRST_PORT))}.
 *       2. Call @p config_read() with the arguments @p ecam_base, @p slot and
 *          @p{PCI_COMMAND}, and store the result in @p command.
 *       3. Call @p config_write() with the arguments @p ecam_base, @p slot,
 *          @p{PCI_BAR0} and @p io.
 *       4. Call @p config_write() with the arguments @p ecam_base, @p slot,
 *          @p{PCI_COMMAND} and @p{(command & 0xFFFFU) | PCI_COMMAND_IO}.
 *       5. Call @p hv_uart_add() with the arguments @p{(uint16_t) port},
 *          @p{HV_HOST_PCI_IO + io} and @p false.
 *
 * @calls
 * - config_read()
 * - config_write()
 * - hv_uart_add()
 */
void pci_find_serial_ports(uint64_t ecam_base, uint64_t ecam_size)
{
    if ((ecam_base == 0U) || (ecam_size < ((uint64_t) SLOTS << SLOT_SHIFT))) {
        return;             // No PCI bus (or no room for bus 0)
    }
    for (uint32_t port = FIRST_PORT; port <= HV_NB_PORTS; port++) {
        uint32_t slot = FIRST_SLOT + (port - FIRST_PORT);
        uint32_t id = config_read(ecam_base, slot, PCI_ID);

        if (id == (((uint32_t) PCI_DEVICE_SERIAL << 16)
                   | PCI_VENDOR_REDHAT)) {
            uint32_t io = IO_BASE + (IO_STEP * (port - FIRST_PORT));
            uint32_t command = config_read(ecam_base, slot, PCI_COMMAND);

            config_write(ecam_base, slot, PCI_BAR0, io);
            config_write(ecam_base, slot, PCI_COMMAND,
                         (command & 0xFFFFU) | PCI_COMMAND_IO);
            hv_uart_add((uint16_t) port, HV_HOST_PCI_IO + io, false);
        }
    }
}
