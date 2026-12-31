/*
 * Institute for System Programming of the Russian Academy of Sciences
 * Copyright (C) 2016 ISPRAS
 * Copyright (C) 2026 Kirill Brazhnikov <agamemnon886@gmail.com>
 *
 * This program is free software; you can redistribute it and/or
 * modify it under the terms of the GNU General Public License
 * as published by the Free Software Foundation, Version 3.
 *
 * This program is distributed in the hope # that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.
 *
 * See the GNU General Public License version 3 for more details.
 *
 * Modified by Kirill Brazhnikov, 2026-10-31: ported from
 * boards/x86-qemu/include/board/bsp.h to x86_64 (64-bit).
 *
 * Modified by Kirill Brazhnikov, 2026-11-02: MISRA C:2025: the header
 * guard isn't a reserved identifier; U suffixes for unsigned constants.
 *
 * Modified by Kirill Brazhnikov, 2026-11-13: Doxygen comments for the file and
 * its macros.
 *
 * Modified by Kirill Brazhnikov, 2026-11-14: the macros and the type of
 * boards/x86_64-qemu/cons.c are moved here; BOARD_RAM_SIZE and
 * BOARD_PARTITION_PHYS_START are documented once, with their x86_64 definitions
 * (Doxygen merged the two); the Doxygen comment of the file is removed (header
 * files are not documented).
 *
 * Modified by Kirill Brazhnikov, 2026-11-15: moved from
 * boards/x86_64-qemu/include/board/bsp.h (the board support packages are in
 * kernel/bsps); the comments name the new paths. COM_LSR is unsigned.
 *
 * Modified by Kirill Brazhnikov, 2026-12-05: the Doxygen comments are written
 * with the commands of misc/docs/Doxyfile.common (README.md, "Commands"):
 * code as @p, the tables as @table and @row (@params_macro and @d for
 * macros), the trace lists as @traced_from and @traces_to, the names in
 * @funcname, @typename, @macroname and @calls without backticks.
 *
 * Modified by Kirill Brazhnikov, 2026-12-25: BOARD_RAM_BASE is defined, as on
 * arm64.
 *
 * Modified by Kirill Brazhnikov, 2026-12-26: moved from
 * kernel/bsps/x86_64-qemu/include/board/bsp.h; the comments name the files by
 * their new places; the package has documents of its own, so the definitions
 * that arm64-qemu has under the same names have a header in each package.
 *
 * Modified by Kirill Brazhnikov, 2026-12-27: COM_FIFO_SIZE.
 *
 * Modified by Kirill Brazhnikov, 2026-12-31: the I/O ports of the devices that
 * the kernel uses (BOARD_IO_PORTS_ARE_FREE()); PIC_MASTER_BASE, PIC_SLAVE_BASE
 * and PIT_BASE are moved here from pic.h and pit.h.
 */

#ifndef JET_X86_64_QEMU_BSP_H
#define JET_X86_64_QEMU_BSP_H

#include <stdint.h>
#include <arch/ioports.h>
/* System control port B, and the real-time clock. */
#include <dev/i8254.h>
#include <dev/mc146818.h>

/**
 * @macroname PIT_IRQ
 *
 * @description
 * The IRQ of the 8254 PIT (the timer of the kernel).
 */
#define PIT_IRQ 0U

/**
 * @macroname EXCEPTION_TIMER
 *
 * @description
 * The interrupt vector of the PIT (its IRQ after the 32 exception vectors,
 * as the PIC is programmed).
 */
#define EXCEPTION_TIMER (PIT_IRQ + 32U)

/**
 * @macroname BOARD_RAM_BASE
 *
 * @description
 * RAM, as given with '-m 1G': its start. The kernel is loaded at 1 MiB.
 */
#define BOARD_RAM_BASE 0x00000000ULL

/**
 * @macroname BOARD_RAM_SIZE
 *
 * @description
 * The size of the RAM, as given with '-m 1G' (1 GiB).
 */
#define BOARD_RAM_SIZE 0x40000000ULL

/**
 * @macroname BOARD_PARTITION_PHYS_START
 *
 * @description
 * Partitions' memory: its physical start address, 16 MiB into the RAM. Below
 * it: the kernel image (with partitions' ELFs embedded) and the kernel heap.
 */
#define BOARD_PARTITION_PHYS_START 0x1000000ULL

/**
 * @name Serial ports
 * The I/O port addresses of the 16550 UARTs.
 * @{
 */

/**
 * @macroname COM0
 *
 * @description
 * The first serial port (the PC's COM1, I/O port 0x3f8): the main
 * console.
 */
#define  COM0      0x3F8

/**
 * @macroname COM1
 *
 * @description
 * The second serial port (the PC's COM2, I/O port 0x2f8): the debug
 * stream (the GDB server).
 */
#define  COM1      0x2f8

/** @} */

/**
 * @name Other devices of the kernel
 * The I/O ports of the interrupt controllers, of the timer and of the keyboard
 * controller. Those of the system control port B and of the real-time clock are
 * in <dev/i8254.h> and <dev/mc146818.h>.
 * @{
 */

/**
 * @macroname PIC_MASTER_BASE
 *
 * @description
 * The command port of the master 8259 PIC (IRQs 0 to 7); its data port is the
 * next one.
 */
#define PIC_MASTER_BASE 0x20

/**
 * @macroname PIC_SLAVE_BASE
 *
 * @description
 * The command port of the slave 8259 PIC (IRQs 8 to 15); its data port is the
 * next one.
 */
#define PIC_SLAVE_BASE 0xa0

/**
 * @macroname PIT_BASE
 *
 * @description
 * The port of channel 0 of the 8254 PIT; channel 2 is at PIT_BASE + 2 and the
 * mode/command register at PIT_BASE + 3.
 */
#define PIT_BASE 0x40

/**
 * @macroname BOARD_RESET_PORT
 *
 * @description
 * The port of the status and of the commands of the keyboard controller, with
 * which ja_cpu_reset() resets the module.
 */
#define BOARD_RESET_PORT 0x64U

/** @} */

/**
 * @name Numbers of I/O ports
 * How many ports the devices of the kernel have.
 * @{
 */

/**
 * @macroname PIC_PORTS
 *
 * @description
 * The number of ports of an 8259 PIC.
 */
#define PIC_PORTS 2U

/**
 * @macroname PIT_PORTS
 *
 * @description
 * The number of ports of the 8254 PIT.
 */
#define PIT_PORTS 4U

/**
 * @macroname RTC_PORTS
 *
 * @description
 * The number of ports of the real-time clock.
 */
#define RTC_PORTS 2U

/**
 * @macroname COM_PORTS
 *
 * @description
 * The number of ports of a 16550 UART.
 */
#define COM_PORTS 8U

/** @} */

/**
 * @macroname BOARD_IO_PORTS_ARE_FREE
 *
 * @description
 * Whether the kernel uses none of the I/O ports of a range, so that a partition
 * may have them.
 *
 * @params_macro
 * @row{first, @d{The first port of the range.}}
 * @row{last, @d{Its last port.}}
 * @endtable
 */
#define BOARD_IO_PORTS_ARE_FREE(first, last) \
    (JA_IO_RANGES_ARE_APART(first, last, (uint32_t)PIC_MASTER_BASE, \
        PIC_PORTS) \
     && JA_IO_RANGES_ARE_APART(first, last, (uint32_t)PIC_SLAVE_BASE, \
        PIC_PORTS) \
     && JA_IO_RANGES_ARE_APART(first, last, (uint32_t)PIT_BASE, PIT_PORTS) \
     && JA_IO_RANGES_ARE_APART(first, last, PORT_B, 1U) \
     && JA_IO_RANGES_ARE_APART(first, last, BOARD_RESET_PORT, 1U) \
     && JA_IO_RANGES_ARE_APART(first, last, RTC_PORT_INDEX, RTC_PORTS) \
     && JA_IO_RANGES_ARE_APART(first, last, (uint32_t)COM0, COM_PORTS) \
     && JA_IO_RANGES_ARE_APART(first, last, (uint32_t)COM1, COM_PORTS))

/**
 * @typename s_cons_t
 *
 * @description
 * The cursor of the VGA text screen (80 x 25 characters) on which the
 * main console's output is copied: its position and the attribute (colors)
 * of the next characters.
 */
typedef struct
{
  int32_t row; /**< The row of the cursor (0 to 24). */
  int32_t col; /**< The column of the cursor (0 to 79). */
  char cur_attr; /**< The attribute of the characters written next. */
} s_cons_t;

/**
 * @name 16550 UART registers
 * The offsets of the registers of a 16550 UART (from its I/O port address)
 * and the bits of its line status register that the console uses.
 * @{
 */

/**
 * @macroname COM_FIFO_SIZE
 *
 * @description
 * How many bytes the transmit FIFO of a 16550 has: when its transmit holding
 * register is empty, it takes so many at once.
 */
#define COM_FIFO_SIZE	16U

/**
 * @macroname COM_LSR
 *
 * @description
 * In: Line Status Register (COM_LSR_DATA, COM_LSR_RFE).
 */
#define COM_LSR		5U

/**
 * @macroname COM_RX
 *
 * @description
 * In: Receive buffer (DLAB=0).
 */
#define COM_RX		0

/**
 * @macroname COM_LSR_DATA
 *
 * @description
 * COM_LSR: Data available.
 */
#define   COM_LSR_DATA	0x01

/**
 * @macroname COM_LSR_RFE
 *
 * @description
 * COM_LSR: Error in Received FIFO.
 */
#define   COM_LSR_RFE	0x80

/** @} */

#endif /* JET_X86_64_QEMU_BSP_H */
