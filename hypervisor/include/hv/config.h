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
 * Modified by Kirill Brazhnikov, 2026-11-08: the CPU limit and the serial
 * ports come from the architecture (<arch/config.h>); boot_data is what
 * the loader puts at the start of the guest RAM besides the image (the
 * device tree on arm64).
 *
 * Modified by Kirill Brazhnikov, 2026-11-14: the types and macros are
 * documented.
 *
 * Modified by Kirill Brazhnikov, 2026-11-15: moved from
 * hypervisor/include/hv/config.h (the common code and its headers are in
 * hypervisor/core).
 *
 * Modified by Kirill Brazhnikov, 2026-12-05: the Doxygen comments are written
 * with the commands of misc/docs/Doxyfile.common (README.md, "Commands"):
 * code as @p, the tables as @table and @row (@params_macro and @d for
 * macros), the trace lists as @traced_from and @traces_to, the names in
 * @funcname, @typename, @macroname and @calls without backticks.
 *
 * Modified by Kirill Brazhnikov, 2026-12-26: moved from
 * hypervisor/core/include/hv/config.h; the comments name the files by their new
 * places.
 */

/*
 * Configuration of the virtual machines, generated from the XML file by
 * hvconfig.py (hv_config.c, from hypervisor/scripts/hv_config.c.tpl).
 */

#ifndef HV_CONFIG_H
#define HV_CONFIG_H

#include <stdint.h>
#include <stddef.h>

#include <arch/config.h>

/**
 * @macroname HV_MAX_VMS
 *
 * @description
 * The size of the VM table (hvconfig.py checks it too, and HV_MAX_CPUS).
 */
#define HV_MAX_VMS      8U

/**
 * @macroname HV_PORT_NONE
 *
 * @description
 * The serial ports, HV_PORT_COM1 and up, are defined by @p{<arch/config.h>};
 * HV_PORT_NONE is no port.
 */
#define HV_PORT_NONE    0U

/**
 * @typename hv_vm_config_t
 *
 * @description
 * The configuration of a virtual machine, from the XML file of the hypervisor.
 */
typedef struct {
    const char *name; /**< The name of the VM. */
    uint64_t memory_size; /**< Guest RAM, bytes (multiple of 2 MiB). */
    uint32_t nb_cpus; /**< The number of its CPUs. */
    uint16_t console_port; /**< Host port for the guest's console. */
    uint16_t gdb_port; /**< Host port for the guest's GDB port, or none. */
    const uint8_t *image; /**< Loadable bytes of the image. */
    const uint64_t *image_size; /**< Their size (defined in hv_images.S). */
    uint32_t load_addr; /**< Guest-physical address of image[0]. */
    uint32_t bss_end; /**< End of the zeroed area after the image. */
    uint32_t entry; /**< Entry point (Multiboot: 32-bit). */
    const uint8_t *boot_data; /**< Copied to the start of the RAM, or NULL. */
    const uint64_t *boot_data_size; /**< The size of the boot data. */
} hv_vm_config_t;

extern const hv_vm_config_t hv_vm_configs[];
extern const uint32_t hv_nb_vms;
extern const uint16_t hv_console_port;

#endif // HV_CONFIG_H
