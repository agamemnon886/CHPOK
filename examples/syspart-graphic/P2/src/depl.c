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
 */
#include <pci_config.h>

pci_dev_config_t pci_configs[] = {
    {
        .bus = 0,
        .dev = 1,
        .fn = 0,
        .resources = {
            [PCI_RESOURCE_BAR0] = {
                .addr = 0x21000000,
                .pci_addr = 0x81000000,
                .type = PCI_RESOURCE_TYPE_BAR_MEM
            },
            [PCI_RESOURCE_ROM] = {
                .addr = 0x20000000,
                .pci_addr = 0x80000000,
                .type = PCI_RESOURCE_TYPE_ROM
            }
        }
    },
    {
        .bus = 1,
        .dev = 0,
        .fn = 0,
        .resources = {
            [PCI_RESOURCE_BAR0] = {
                .addr = 0x20000000,
                .pci_addr = 0, //leave unmodified (as set by u-boot)
                .type = PCI_RESOURCE_TYPE_BAR_MEM
            },
            [PCI_RESOURCE_BAR2] = {
                .addr = 0x30000000,
                .pci_addr = 0, //leave unmodified (as set by u-boot)
                .type = PCI_RESOURCE_TYPE_BAR_MEM
            },
            [PCI_RESOURCE_ROM] = {
                .addr = 0x30020000,
                .pci_addr = 0x90020000,
                .type = PCI_RESOURCE_TYPE_ROM
            }
        }
    },
};
uint32_t pci_configs_nb = 2;
