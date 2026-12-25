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
 * Modified by Kirill Brazhnikov, 2026-10-31: built-in integer types (int,
 * unsigned, short, long, ...) are replaced with the fixed-width types
 * from <stdint.h>.
 *
 * Modified by Kirill Brazhnikov, 2026-11-14: the struct types are used by their
 * typedef names.
 *
 * Modified by Kirill Brazhnikov, 2026-12-24: one space on each side of the
 * binary operators.
 *
 * Modified by Kirill Brazhnikov, 2026-12-25: the graphics card of QEMU's pc
 * board, in slot 2, and the addresses of its memory blocks; the card of the
 * P3041 board is removed.
 */
#include <pci_config.h>

/* The graphics card (qemu-system-x86_64 -vga std): its picture memory and its
 * ROM get PCI addresses, and are the memory blocks VGA_memory and VGA_ROM of
 * config.xml at the same addresses. */
pci_dev_config_t pci_configs[] = {
    {
        .bus = 0,
        .dev = 2,
        .fn = 0,
        .resources = {
            [PCI_RESOURCE_BAR0] = {
                .addr = 0x81000000U,
                .pci_addr = 0x81000000U,
                .type = PCI_RESOURCE_TYPE_BAR_MEM
            },
            [PCI_RESOURCE_ROM] = {
                .addr = 0x80000000U,
                .pci_addr = 0x80000000U,
                .type = PCI_RESOURCE_TYPE_ROM
            }
        }
    },
};
uint32_t pci_configs_nb = 1;
