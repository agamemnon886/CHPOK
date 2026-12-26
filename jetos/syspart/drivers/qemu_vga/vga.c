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
 * Modified by Kirill Brazhnikov, 2026-11-04: MISRA C:2025: braces around
 * all if/else/loop bodies; discarded results are cast to void; functions
 * without parameters are declared with (void); file-local definitions
 * have internal linkage; essentially Boolean conditions; U suffixes for
 * unsigned constants; operands of mixed precedence are parenthesized;
 * deviations are documented where a guideline can't be followed; file-
 * local objects are static.
 *
 * Modified by Kirill Brazhnikov, 2026-11-08: Doxygen headers for the file
 * and its functions.
 *
 * Modified by Kirill Brazhnikov, 2026-11-14: the macros are in vbe.h; the
 * struct types are used by their typedef names.
 *
 * Modified by Kirill Brazhnikov, 2026-12-05: the Doxygen comments are written
 * with the commands of misc/docs/Doxyfile.common (README.md, "Commands"):
 * code as @p, the tables as @table and @row (@params_macro and @d for
 * macros), the trace lists as @traced_from and @traces_to, the names in
 * @funcname, @typename, @macroname and @calls without backticks.
 *
 * Modified by Kirill Brazhnikov, 2026-12-24: the variable initialized is
 * removed: it was written and never read. One space on each side of the binary
 * operators, also in the code that the comments quote.
 *
 * Modified by Kirill Brazhnikov, 2026-12-25: the card is the one of QEMU's pc
 * board (slot 2), and its ports are written with outw() and outb(). Another
 * device in the slot isn't used, and there is no frame buffer without the card.
 */

/**
 * @file
 * The QEMU standard VGA (Bochs VBE) driver: an 800x600 32-bit mode and a
 * double-buffered frame buffer.
 */

#include <pci.h>
#include <ioports.h>
#include <stdio.h>
#include <byteorder.h>

//TODO DELETE
#include "vbe.h"

#include <fb.h>
/*
 * MISRA C:2025 Rule 11.4 and Rule 11.6 deviation (this file): the device's
 * registers, ROM and frame buffer are at addresses that the PCI
 * configuration gives as integers.
 */

static pci_dev_t vga_dev;
static pok_bool_t vga_ready = FALSE;



/**
 * @funcname vbe_write
 *
 * @description
 * Writes a VBE register.
 *
 * @params
 * @table
 * @row{reg, uint16_t, [in] The register.}
 * @row{val, uint16_t, [in] The value.}
 * @endtable
 *
 * @globals
 * None.
 *
 * @locals
 * None.
 *
 * @hlr
 *
 * @llr
 *
 * @design
 * 1. Execute the assembly code @p{outw(VBE_DISPI_IOPORT_INDEX, reg)}.
 * 2. Execute the assembly code @p{outw(VBE_DISPI_IOPORT_DATA, val)}.
 *
 * @calls
 * None.
 */
static void vbe_write(uint16_t reg, uint16_t val)
{
    outw(VBE_DISPI_IOPORT_INDEX, reg);
    outw(VBE_DISPI_IOPORT_DATA, val);
}

/**
 * @funcname vga_init
 *
 * @description
 * Initializes the VGA: finds its PCI device, sets the 800x600 32-bit mode and
 * enables the display.
 *
 * @globals
 * @table
 * @row{vga_dev, pci_dev_t, The PCI device of the VGA}
 * @row{vga_ready, pok_bool_t, Whether the VGA was found and initialized}
 * @endtable
 *
 * @locals
 * None.
 *
 * @hlr
 *
 * @llr
 *
 * @design
 * 1. Call @p printf() with the argument @p{"qemu-vga: initializing\n"}.
 * 2. Call @p pci_get_dev_by_bdf() with the arguments @p{VGA_PCI_BUS},
 *    @p{VGA_PCI_DEV}, @p{VGA_PCI_FN} and the address of @p vga_dev.
 * 3. If @p vga_dev.vendor_id is not equal to @p{VGA_PCI_VENDOR_ID} or
 *    @p vga_dev.device_id is not equal to @p{VGA_PCI_DEVICE_ID}:
 *    1. Call @p printf() with the argument
 *       @p{"qemu-vga: have not found vga device\n"}.
 *    2. Return.
 * 4. If @p{vga_dev.resources[PCI_RESOURCE_BAR0].addr} is equal to @p{0U}:
 *    1. Call @p printf() with the argument @p{"qemu-vga: BAR0 not mapped\n"}.
 *    2. Return.
 * 5. If @p{vga_dev.resources[PCI_RESOURCE_ROM].addr} is equal to @p{0U}:
 *    1. Call @p printf() with the argument @p{"qemu-vga: ROM not mapped\n"}.
 *    2. Return.
 * 6. Call @p printf() with the arguments @p{"qemu-vga: bios[0] 0x%%x\n"} and
 *    @p{ioread8((uint8_t *)vga_dev.resources[PCI_RESOURCE_ROM].addr)}.
 * 7. Call @p printf() with the arguments @p{"qemu-vga: bios[1] 0x%%x\n"} and
 *    @p{ioread8((uint8_t *)vga_dev.resources[PCI_RESOURCE_ROM].addr + 1)}.
 * 8. Call @p vbe_write() with the arguments @p VBE_DISPI_INDEX_ENABLE and @p 0.
 * 9. Call @p vbe_write() with the arguments @p VBE_DISPI_INDEX_XRES and
 *    @p{SCREEN_WIDTH}.
 * 10. Call @p vbe_write() with the arguments @p VBE_DISPI_INDEX_YRES and
 *     @p{SCREEN_HEIGHT}.
 * 11. Call @p vbe_write() with the arguments @p VBE_DISPI_INDEX_BPP and
 *     @p{SCREEN_BPP}.
 * 12. Call @p vbe_write() with the arguments @p VBE_DISPI_INDEX_ENABLE and
 *     @p 1.
 * 13. Execute the assembly code @p{outb(VGA_ATTRIBUTE_PORT, VGA_PAS)}.
 * 14. Call @p vbe_write() with the arguments @p VBE_DISPI_INDEX_VIRT_WIDTH and
 *     @p{SCREEN_WIDTH}.
 * 15. Set @p vga_ready to @p{TRUE}.
 *
 * @calls
 * - printf()
 * - pci_get_dev_by_bdf()
 * - ioread8()
 * - vbe_write()
 */
void vga_init(void)
{
    (void) printf("qemu-vga: initializing\n");

    pci_get_dev_by_bdf(VGA_PCI_BUS, VGA_PCI_DEV, VGA_PCI_FN, &vga_dev);
    if ((vga_dev.vendor_id != VGA_PCI_VENDOR_ID)
        || (vga_dev.device_id != VGA_PCI_DEVICE_ID)) {
        (void) printf("qemu-vga: have not found vga device\n");
        return;
    }

    if (vga_dev.resources[PCI_RESOURCE_BAR0].addr == 0U) {
        (void) printf("qemu-vga: BAR0 not mapped\n");
        return;
    }

    if (vga_dev.resources[PCI_RESOURCE_ROM].addr == 0U) {
        (void) printf("qemu-vga: ROM not mapped\n");
        return;
    }

    (void) printf(
        "qemu-vga: bios[0] 0x%x\n",
            ioread8((uint8_t *)vga_dev.resources[PCI_RESOURCE_ROM].addr));
    (void) printf(
        "qemu-vga: bios[1] 0x%x\n",
            ioread8((uint8_t *)vga_dev.resources[PCI_RESOURCE_ROM].addr + 1));

    vbe_write(VBE_DISPI_INDEX_ENABLE, 0);
    vbe_write(VBE_DISPI_INDEX_XRES, SCREEN_WIDTH);
    vbe_write(VBE_DISPI_INDEX_YRES, SCREEN_HEIGHT);
    vbe_write(VBE_DISPI_INDEX_BPP, SCREEN_BPP);
    vbe_write(VBE_DISPI_INDEX_ENABLE, 1);

    outb(VGA_ATTRIBUTE_PORT, VGA_PAS);

    vbe_write(VBE_DISPI_INDEX_VIRT_WIDTH, SCREEN_WIDTH);

    vga_ready = TRUE;
}

/**
 * @funcname rgba_to_argb
 *
 * @description
 * Converts an RGBA color to ARGB.
 *
 * @params
 * @table
 * @row{rgba_color, uint32_t, [in] The RGBA color.}
 * @endtable
 *
 * @return The ARGB color.
 *
 * @globals
 * None.
 *
 * @locals
 * None.
 *
 * @hlr
 *
 * @llr
 *
 * @design
 * 1. Return @p{(rgba_color >> 8) | ((rgba_color & 0xffU) << 24)}.
 *
 * @calls
 * None.
 */
uint32_t rgba_to_argb(uint32_t rgba_color)
{
    return (rgba_color >> 8) | ((rgba_color & 0xffU) << 24);
}


static int32_t first = 1;
static int32_t fb_initialized = 0;

/**
 * @funcname uwrm_scm_get_direct_fb
 *
 * @description
 * Gives out the frame buffer (once): its front and back surfaces, size and
 * format.
 *
 * @params
 * @table
 * @row{fb, uwrm_scm_direct_fb_t *, [out] Where the frame buffer is described.}
 * @endtable
 *
 * @return UWRM_OK, or UWRM_ERROR if it was given out already or @p vga_init()
 * hasn't initialized the VGA.
 *
 * @globals
 * @table
 * @row{vga_ready, pok_bool_t, Whether the VGA was found and initialized}
 * @row{fb_initialized, int32_t, Whether the frame buffer was given out}
 * @row{vga_dev, pci_dev_t, The PCI device of the VGA}
 * @endtable
 *
 * @locals
 * None.
 *
 * @hlr
 *
 * @llr
 *
 * @design
 * 1. If @p vga_ready is false or @p fb_initialized is not equal to @p 0:
 *    1. Return @p{UWRM_ERROR}.
 * 2. Set @p fb_initialized to @p 1.
 * 3. Set @p{fb->hfb} to @p{DEFAULT_FB_DESCRIPTOR}.
 * 4. Set @p{fb->back_surface} to
 *    @p{(uint32_t *)vga_dev.resources[PCI_RESOURCE_BAR0].addr +}
 *    @p{(SCREEN_WIDTH * SCREEN_HEIGHT)}.
 * 5. Set @p{fb->front_surface} to
 *    @p{(void *) vga_dev.resources[PCI_RESOURCE_BAR0].addr}.
 * 6. Set @p{fb->width} to @p{SCREEN_WIDTH}.
 * 7. Set @p{fb->height} to @p{SCREEN_HEIGHT}.
 * 8. Set @p{fb->format} to @p{UWRM_FORMAT_ARGB8888}.
 * 9. Return @p{UWRM_OK}.
 *
 * @calls
 * None.
 */
int32_t uwrm_scm_get_direct_fb(uwrm_scm_direct_fb_t * fb)
{
    if ((!vga_ready) || (fb_initialized != 0)) {
        return UWRM_ERROR;
    }
    fb_initialized = 1;
    fb->hfb = DEFAULT_FB_DESCRIPTOR;
    fb->back_surface =
        (uint32_t *)vga_dev.resources[PCI_RESOURCE_BAR0].addr
            + (SCREEN_WIDTH * SCREEN_HEIGHT);
    fb->front_surface = (void *) vga_dev.resources[PCI_RESOURCE_BAR0].addr;
    fb->width = SCREEN_WIDTH;
    fb->height = SCREEN_HEIGHT;
    fb->format = UWRM_FORMAT_ARGB8888;

    return UWRM_OK;
}

/**
 * @funcname uwrm_scm_fb_swap
 *
 * @description
 * Swaps the front and back surfaces of the frame buffer and shows the new front
 * one.
 *
 * @params
 * @table
 * @row{fb, uwrm_scm_direct_fb_t *, [in,out] The frame buffer.}
 * @endtable
 *
 * @return UWRM_OK, or UWRM_ERROR for another frame buffer.
 *
 * @globals
 * @table
 * @row{first, int32_t, Whether the front surface is the first half of the frame
 *   buffer}
 * @endtable
 *
 * @locals
 * @table
 * @row{tmp, void *, The front surface}
 * @endtable
 *
 * @hlr
 *
 * @llr
 *
 * @design
 * 1. If @p{fb->hfb} is not equal to @p{DEFAULT_FB_DESCRIPTOR}:
 *    1. Return @p{UWRM_ERROR}.
 * 2. Set @p tmp to @p{fb->front_surface}.
 * 3. Set @p{fb->front_surface} to @p{fb->back_surface}.
 * 4. Set @p{fb->back_surface} to @p tmp.
 * 5. Call @p vbe_write() with the arguments @p VBE_DISPI_INDEX_Y_OFFSET and
 *    @p{SCREEN_HEIGHT * first}.
 * 6. Set @p first to @p{1 - first}.
 * 7. Return @p{UWRM_OK}.
 *
 * @calls
 * - vbe_write()
 */
int32_t uwrm_scm_fb_swap(uwrm_scm_direct_fb_t *fb)
{
    if (fb->hfb != DEFAULT_FB_DESCRIPTOR) {
        return UWRM_ERROR;
    }

    void *tmp = fb->front_surface;
    fb->front_surface = fb->back_surface;
    fb->back_surface = tmp;

    vbe_write(VBE_DISPI_INDEX_Y_OFFSET, SCREEN_HEIGHT * first);

    first = 1 - first;

    return UWRM_OK;
}

