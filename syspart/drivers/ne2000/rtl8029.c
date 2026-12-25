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
 * This file also incorporates work covered by POK License.
 * Copyright (c) 2007-2009 POK team
 *
 * Modified by Kirill Brazhnikov, 2026-10-31: built-in integer types (int,
 * unsigned, short, long, ...) are replaced with the fixed-width types
 * from <stdint.h>.
 *
 * Modified by Kirill Brazhnikov, 2026-11-08: Doxygen headers for the file
 * and its functions.
 *
 * Modified by Kirill Brazhnikov, 2026-11-14: the macros are in rtl8029.h; the
 * struct types are used by their typedef names.
 *
 * Modified by Kirill Brazhnikov, 2026-12-05: the Doxygen comments are written
 * with the commands of misc/docs/Doxyfile.common (README.md, "Commands"):
 * code as @p, the tables as @table and @row (@params_macro and @d for
 * macros), the trace lists as @traced_from and @traces_to, the names in
 * @funcname, @typename, @macroname and @calls without backticks.
 *
 * Modified by Kirill Brazhnikov, 2026-12-24: one space on each side of the
 * binary operators, also in the code that the comments quote; the bodies of if,
 * else and loops are in braces; if and else instead of the conditional
 * operator.
 *
 * Modified by Kirill Brazhnikov, 2026-12-25: inb(), inw() and inl(), which are
 * functions now, are among the calls of the functions that use them.
 */

/**
 * @file
 * The NE2000 (RTL8029) network driver of the old POK network interface
 * (SYS_NEEDS_DRIVER_NE2000): remote DMA to the card's memory, polling for
 * received packets, and the PCI probe. Page 0 is always assumed to be
 * selected, except during initialization and polling.
 */

#include "syspart_config.h"

#ifdef SYS_NEEDS_DRIVER_NE2000

#include "rtl8029.h"
//#include <middleware/port.h>
#include <pci.h>
#include <ioports.h>
#include <net/network.h>
#include <net/netdevices.h>

#include <net/ether.h>
#include <net/ip.h>
#include <net/udp.h>
#include <net/byteorder.h>

#include <mem.h>

/**
 * @funcname ne2000_write
 *
 * @description
 * Writes bytes into the card's memory by remote DMA.
 *
 * @params
 * @table
 * @row{dev, const ne2000_dev_t *, [in] The card.}
 * @row{buf, const void *, [in] The bytes.}
 * @row{count, uint16_t, [in] Their number.}
 * @row{offset, uint16_t, [in] The address in the card's memory.}
 * @endtable
 *
 * @return count.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{p, const char *, The byte written}
 * @row{ret, int32_t, The number of bytes}
 * @endtable
 *
 * @hlr
 *
 * @llr
 *
 * @design
 * 1. Set @p p to @p NULL.
 * 2. Set @p ret to @p count.
 * 3. Execute the assembly code
 *    @p{outb_inverse((inb(dev->addr + NE2000_CR) & ~(NE2000_CR_RD0 |}
 *    @p{NE2000_CR_RD1)) | NE2000_CR_RD2, dev->addr)}.
 * 4. Execute the assembly code
 *    @p{outb_inverse(offset, dev->addr + NE2000_RSAR0)}.
 * 5. Execute the assembly code
 *    @p{outb_inverse(offset >> 8, dev->addr + NE2000_RSAR1)}.
 * 6. Execute the assembly code
 *    @p{outb_inverse(count, dev->addr + NE2000_RBCR0)}.
 * 7. Execute the assembly code
 *    @p{outb_inverse(count >> 8, dev->addr + NE2000_RBCR1)}.
 * 8. Execute the assembly code
 *    @p{outb_inverse((inb(dev->addr + NE2000_CR) & ~(NE2000_CR_RD0 |}
 *    @p{NE2000_CR_RD2)) | NE2000_CR_RD1, dev->addr)}.
 * 9. Set @p p to @p buf; then while @p count is greater than @p 0, repeat
 *    (after each pass: decrement @p count. Increment @p p):
 *    1. Execute the assembly code
 *       @p{outb_inverse(*p, dev->addr + NE2000_DMA_PORT)}.
 * 10. Return @p{(ret)}.
 *
 * @calls
 * - inb()
 */
static int32_t ne2000_write(
        const ne2000_dev_t *dev,
        const void         *buf,
        uint16_t           count,
        uint16_t           offset)
{
    const char* p = NULL;
    int32_t ret = count;

    // Sets RD2 (abort/complete remote DMA)
    outb_inverse((inb(dev->addr + NE2000_CR) & ~(NE2000_CR_RD0 | NE2000_CR_RD1)) |
            NE2000_CR_RD2, dev->addr);

    /* These two registers set the start address of remote DMA. */
    outb_inverse(offset, dev->addr + NE2000_RSAR0);
    outb_inverse(offset >> 8, dev->addr + NE2000_RSAR1);

    /* These two registers set the data byte counts of remote DMA. */
    outb_inverse(count, dev->addr + NE2000_RBCR0);
    outb_inverse(count >> 8, dev->addr + NE2000_RBCR1);

    // Sets RD1 (remote write)
    outb_inverse((inb(dev->addr + NE2000_CR) & ~(NE2000_CR_RD0 | NE2000_CR_RD2)) |
            NE2000_CR_RD1, dev->addr);

    for (p = buf; count > 0; count--, p++) {
        outb_inverse(*p, dev->addr + NE2000_DMA_PORT);
    }

    return (ret);
}

/**
 * @funcname ne2000_read_header
 *
 * @description
 * Reads the header of a received packet from the card's memory by remote DMA.
 *
 * @params
 * @table
 * @row{dev, const ne2000_dev_t *, [in] The card.}
 * @row{hdr, ne2000_header_t *, [out] Where the header is stored.}
 * @row{offset, uint16_t, [in] The address in the card's memory.}
 * @endtable
 *
 * @return The size of the header.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{count, int32_t, The size of the header}
 * @endtable
 *
 * @hlr
 *
 * @llr
 *
 * @design
 * 1. Set @p count to @p{sizeof(ne2000_header_t)}.
 * 2. Execute the assembly code
 *    @p{outb_inverse((inb((dev)->addr + NE2000_CR) & ~(NE2000_CR_RD0 |}
 *    @p{NE2000_CR_RD1)) | NE2000_CR_RD2, (dev)->addr)}.
 * 3. Execute the assembly code
 *    @p{outb_inverse(offset, dev->addr + NE2000_RSAR0)}.
 * 4. Execute the assembly code
 *    @p{outb_inverse(offset >> 8, dev->addr + NE2000_RSAR1)}.
 * 5. Execute the assembly code
 *    @p{outb_inverse(count, dev->addr + NE2000_RBCR0)}.
 * 6. Execute the assembly code
 *    @p{outb_inverse(count >> 8, dev->addr + NE2000_RBCR1)}.
 * 7. Execute the assembly code
 *    @p{outb_inverse((inb((dev)->addr + NE2000_CR) & ~(NE2000_CR_RD1 |}
 *    @p{NE2000_CR_RD2)) | NE2000_CR_RD0, (dev)->addr)}.
 * 8. Set @p{hdr->status} to @p{inb(dev->addr + NE2000_DMA_PORT)}.
 * 9. Set @p{hdr->next} to @p{inb(dev->addr + NE2000_DMA_PORT)}.
 * 10. Set @p{hdr->size} to @p{inb(dev->addr + NE2000_DMA_PORT)}.
 * 11. Set the bits @p{inb(dev->addr + NE2000_DMA_PORT) << 8} in @p{hdr->size}.
 * 12. Return @p count.
 *
 * @calls
 * - inb()
 */
static int32_t ne2000_read_header(
        const ne2000_dev_t *dev,
        ne2000_header_t    *hdr,
        uint16_t            offset)
{
    int32_t count = sizeof(ne2000_header_t);
    // Sets RD2 (abort/complete remote DMA)
    outb_inverse((inb((dev)->addr + NE2000_CR) & ~(NE2000_CR_RD0 | NE2000_CR_RD1)) |
            NE2000_CR_RD2, (dev)->addr);

    /* These two registers set the start address of remote DMA. */
    outb_inverse(offset, dev->addr + NE2000_RSAR0);
    outb_inverse(offset >> 8, dev->addr + NE2000_RSAR1);

    /* These two registers set the data byte counts of remote DMA. */
    outb_inverse(count, dev->addr + NE2000_RBCR0);
    outb_inverse(count >> 8, dev->addr + NE2000_RBCR1);

    // Sets RD0 (remote read)
    outb_inverse((inb((dev)->addr + NE2000_CR) & ~(NE2000_CR_RD1 | NE2000_CR_RD2)) |
            NE2000_CR_RD0, (dev)->addr);
    hdr->status = inb(dev->addr + NE2000_DMA_PORT);
    hdr->next = inb(dev->addr + NE2000_DMA_PORT);
    hdr->size = inb(dev->addr + NE2000_DMA_PORT);
    hdr->size |= inb(dev->addr + NE2000_DMA_PORT) << 8;

    return count;
}
/**
 * @funcname ne2000_read
 *
 * @description
 * Reads bytes from the card's memory by remote DMA.
 *
 * @params
 * @table
 * @row{dev, const ne2000_dev_t *, [in] The card.}
 * @row{buf, void *, [out] Where the bytes are stored.}
 * @row{count, uint16_t, [in] Their number.}
 * @row{offset, uint16_t, [in] The address in the card's memory.}
 * @endtable
 *
 * @return count.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{p, char *, The byte read}
 * @row{ret, int32_t, The number of bytes}
 * @endtable
 *
 * @hlr
 *
 * @llr
 *
 * @design
 * 1. Set @p p to @p NULL.
 * 2. Set @p ret to @p count.
 * 3. Execute the assembly code
 *    @p{outb_inverse((inb((dev)->addr + NE2000_CR) & ~(NE2000_CR_RD0 |}
 *    @p{NE2000_CR_RD1)) | NE2000_CR_RD2, (dev)->addr)}.
 * 4. Execute the assembly code
 *    @p{outb_inverse(offset, dev->addr + NE2000_RSAR0)}.
 * 5. Execute the assembly code
 *    @p{outb_inverse(offset >> 8, dev->addr + NE2000_RSAR1)}.
 * 6. Execute the assembly code
 *    @p{outb_inverse(count, dev->addr + NE2000_RBCR0)}.
 * 7. Execute the assembly code
 *    @p{outb_inverse(count >> 8, dev->addr + NE2000_RBCR1)}.
 * 8. Execute the assembly code
 *    @p{outb_inverse((inb((dev)->addr + NE2000_CR) & ~(NE2000_CR_RD1 |}
 *    @p{NE2000_CR_RD2)) | NE2000_CR_RD0, (dev)->addr)}.
 * 9. Set @p p to @p buf; then while @p count is greater than @p 0, repeat
 *    (after each pass: decrement @p count. Increment @p p):
 *    1. Set @p{*p} to @p{inb(dev->addr + NE2000_DMA_PORT)}.
 * 10. Return @p ret.
 *
 * @calls
 * - inb()
 */
static int32_t ne2000_read(
        const ne2000_dev_t *dev,
        void               *buf,
        uint16_t            count,
        uint16_t            offset)
{
    char* p = NULL;
    int32_t ret = count;

    // Sets RD2 (abort/complete remote DMA)
    outb_inverse((inb((dev)->addr + NE2000_CR) & ~(NE2000_CR_RD0 | NE2000_CR_RD1)) |
            NE2000_CR_RD2, (dev)->addr);

    /* These two registers set the start address of remote DMA. */
    outb_inverse(offset, dev->addr + NE2000_RSAR0);
    outb_inverse(offset >> 8, dev->addr + NE2000_RSAR1);

    /* These two registers set the data byte counts of remote DMA. */
    outb_inverse(count, dev->addr + NE2000_RBCR0);
    outb_inverse(count >> 8, dev->addr + NE2000_RBCR1);

    // Sets RD0 (remote read)
    outb_inverse((inb((dev)->addr + NE2000_CR) & ~(NE2000_CR_RD1 | NE2000_CR_RD2)) |
            NE2000_CR_RD0, (dev)->addr);

    for (p = buf; count > 0; count--, p++) {
        *p = inb(dev->addr + NE2000_DMA_PORT);
    }

    return ret;
}


/**
 * @funcname rtl8029_polling
 *
 * @description
 * Polls the card: watches for events, typically for receiving queued packets,
 * which go to the callback; then clears the interrupt flags.
 *
 * @params
 * @table
 * @row{netdev, pok_netdevice_t *, [in] The network device.}
 * @endtable
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{drv_info, ne2000_dev_t *, The card}
 * @row{end, uint8_t, The current page of the ring}
 * @row{ip_hdr, const ip_hdr_t *, Its IP header (for packets padded to the
 *   minimum size)}
 * @row{ne2000_hdr, ne2000_header_t, The header of the received packet}
 * @row{offset, uint16_t, The DMA offset}
 * @row{packet_len, uint32_t, The length of the packet}
 * @row{recv_packet, pok_packet_t, The received packet}
 * @row{start, uint8_t, The first page of the packet in the ring}
 * @row{state, uint8_t, The interrupt status}
 * @row{tmp, uint32_t, The boundary page}
 * @endtable
 *
 * @hlr
 *
 * @llr
 *
 * @design
 * 1. Execute the assembly code @p{NE2000_SELECT_PAGE(drv_info, 0)}.
 * 2. If @p{(state = inb(drv_info->addr + NE2000_ISR))} is equal to @p 0:
 *    1. Go to the label @p POLL_END.
 * 3. If @p{!state & NE2000_ISR_PRX} is true:
 *    1. Go to the label @p POLL_END.
 * 4. If @p{(inb(drv_info->addr + NE2000_RSR) & NE2000_RSR_PRX)} is equal to
 *    @p 0:
 *    1. Go to the label @p POLL_END.
 * 5. Set @p tmp to @p{inb(drv_info->addr + NE2000_BNRY)}.
 * 6. Set @p{start} to @p{tmp + 1}.
 * 7. Execute the assembly code @p{NE2000_SELECT_PAGE(drv_info, 1)}.
 * 8. Set @p end to @p{inb(drv_info->addr + NE2000_CURR)}.
 * 9. Execute the assembly code @p{NE2000_SELECT_PAGE(drv_info, 0)}.
 * 10. If @p{(end % NE2000_MEMSZ)} is equal to @p{(start % NE2000_MEMSZ)}:
 *     1. Go to the label @p POLL_END.
 * 11. Set @p offset to @p{start << 8}.
 * 12. Add @p{ne2000_read_header(drv_info, &ne2000_hdr, offset)} to @p offset.
 * 13. Call @p ne2000_read() with the arguments @p drv_info, the address of
 *     @p recv_packet, @p{ne2000_hdr.size - sizeof(ne2000_header_t)} and
 *     @p offset.
 * 14. Set @p packet_len to @p{ne2000_hdr.size - sizeof(ne2000_header_t)}.
 * 15. If @p ne2000_hdr.size is equal to @p{NE2000_ETH_DATA_MINLEN}:
 *     1. Set @p ip_hdr to
 *        @p{(const ip_hdr_t *) (sizeof(ether_hdr_t) + (const char}
 *        @p{*)&recv_packet)}.
 *     2. Set @p packet_len to
 *        @p{ntoh16(ip_hdr->length) + sizeof(ether_hdr_t)}.
 * 16. If @p ne2000_hdr.next is greater than @p{NE2000_MEMSZ}:
 *     1. Execute the assembly code @p{outb_inverse(NE2000_RXBUF - 1,
 *        drv_info->addr + NE2000_BNRY)}.
 * 17. Otherwise:
 *     1. Execute the assembly code @p{outb_inverse(ne2000_hdr.next - 1,
 *        drv_info->addr + NE2000_BNRY)}.
 * 18. Call the function @p{drv_info->packet_received_callback} with the
 *     arguments @p{(const char *)&recv_packet} and @p packet_len.
 * 19. Execute the assembly code
 *     @p{outb_inverse(NE2000_ISR_PRX, drv_info->addr + NE2000_ISR)}.
 * 20. Label @p{POLL_END}:
 * 21. If @p{state & NE2000_ISR_PTX} is true:
 *     1. Execute the assembly code
 *        @p{outb_inverse(NE2000_ISR_PTX, drv_info->addr + NE2000_ISR)}.
 * 22. If @p{state & NE2000_ISR_RXE} is true:
 *     1. Execute the assembly code
 *        @p{outb_inverse(NE2000_ISR_RXE, drv_info->addr + NE2000_ISR)}.
 * 23. If @p{state & NE2000_ISR_TXE} is true:
 *     1. Execute the assembly code
 *        @p{outb_inverse(NE2000_ISR_TXE, drv_info->addr + NE2000_ISR)}.
 * 24. If @p{state & NE2000_ISR_OVW} is true:
 *     1. Execute the assembly code
 *        @p{outb_inverse(NE2000_ISR_OVW, drv_info->addr + NE2000_ISR)}.
 * 25. If @p{state & NE2000_ISR_CNT} is true:
 *     1. Execute the assembly code
 *        @p{outb_inverse(NE2000_ISR_CNT, drv_info->addr + NE2000_ISR)}.
 * 26. If @p{state & NE2000_ISR_RST} is true:
 *     1. Execute the assembly code
 *        @p{outb_inverse(NE2000_ISR_RST, drv_info->addr + NE2000_ISR)}.
 *
 * @calls
 * - inb()
 * - ne2000_read_header()
 * - ne2000_read()
 * - ntoh16()
 * - @p{drv_info->packet_received_callback()} (indirect)
 */
void rtl8029_polling(pok_netdevice_t * netdev)
{
    uint8_t state; // ISR state
    ne2000_header_t  ne2000_hdr;     // ne2000 packet header
    uint16_t         offset;         // dma offset
    uint8_t          start, end;     // pointers for the ring buffer
    pok_packet_t     recv_packet;

    ne2000_dev_t *drv_info = netdev->info;

    NE2000_SELECT_PAGE(drv_info, 0);

    // do we have an interrupt flag set?
    if ((state = inb(drv_info->addr + NE2000_ISR)) == 0) {
        goto POLL_END;
    }

    if (!state & NE2000_ISR_PRX) {
        goto POLL_END;
    }

    if ((inb(drv_info->addr + NE2000_RSR) & NE2000_RSR_PRX) == 0) {
        goto POLL_END;
    }

    /* This register is used to prevent overwrite of the receive buffer ring.
       It is typically used as a pointer indicating the last receive buffer
       page the host has read.*/
    uint32_t tmp = inb(drv_info->addr + NE2000_BNRY);
    start = tmp + 1;

    /* This register points to the page address of the first receive
       buffer page to be used for a packet reception. */
    NE2000_SELECT_PAGE(drv_info, 1);
    end = inb(drv_info->addr + NE2000_CURR);
    NE2000_SELECT_PAGE(drv_info, 0);

    if ((end % NE2000_MEMSZ) == (start % NE2000_MEMSZ)) {
        goto POLL_END;
    }

    /* et on decapsule! */

    offset = start << 8;
    offset += ne2000_read_header(drv_info, &ne2000_hdr, offset);

    ne2000_read(drv_info, &recv_packet,
            ne2000_hdr.size - sizeof(ne2000_header_t), offset);
    uint32_t packet_len = ne2000_hdr.size - sizeof(ne2000_header_t);

    if (ne2000_hdr.size == NE2000_ETH_DATA_MINLEN) {
        // NIC add trailing zeros to packets shorter than 64 bytes. They should be ignored
        const ip_hdr_t *ip_hdr = (const ip_hdr_t *)
            (sizeof(ether_hdr_t) + (const char *)&recv_packet);

        packet_len = ntoh16(ip_hdr->length) + sizeof(ether_hdr_t);
    }

    // update the BNRY register... almost forgot that
    if (ne2000_hdr.next > NE2000_MEMSZ) {
        outb_inverse(NE2000_RXBUF - 1, drv_info->addr + NE2000_BNRY);
    } else {
        outb_inverse(ne2000_hdr.next - 1, drv_info->addr + NE2000_BNRY);
    }

    //XXX callback should create copy of recv_packet
    drv_info->packet_received_callback((const char *)&recv_packet, packet_len);

    outb_inverse(NE2000_ISR_PRX, drv_info->addr + NE2000_ISR); // Clear PRX flag

POLL_END:
    //Clear flags
    if (state & NE2000_ISR_PTX) {
        outb_inverse(NE2000_ISR_PTX, drv_info->addr + NE2000_ISR);
    }
    if (state & NE2000_ISR_RXE) {
        outb_inverse(NE2000_ISR_RXE, drv_info->addr + NE2000_ISR);
    }
    if (state & NE2000_ISR_TXE) {
        outb_inverse(NE2000_ISR_TXE, drv_info->addr + NE2000_ISR);
    }
    if (state & NE2000_ISR_OVW) {
        outb_inverse(NE2000_ISR_OVW, drv_info->addr + NE2000_ISR);
    }
    if (state & NE2000_ISR_CNT) {
        outb_inverse(NE2000_ISR_CNT, drv_info->addr + NE2000_ISR);
    }
    if (state & NE2000_ISR_RST) {
        outb_inverse(NE2000_ISR_RST, drv_info->addr + NE2000_ISR);
    }
}


/**
 * @funcname rtl8029_init
 *
 * @description
 * Initializes the card: its registers (receive ring, no interrupts: POK uses
 * polling) and its MAC address, read from its PROM (each byte is there twice).
 *
 * @params
 * @table
 * @row{pci_dev, pci_dev_t *, [in] The PCI device.}
 * @row{drv_info, ne2000_dev_t *, [in,out] The card.}
 * @endtable
 *
 * @return TRUE.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{buf, uint8_t[12], The PROM bytes}
 * @row{i, uint8_t, The index of a byte of the MAC address}
 * @endtable
 *
 * @hlr
 *
 * @llr
 *
 * @design
 * 1. Set @p{drv_info->addr} to @p pci_dev.
 * 2. Set @p i to @p 0.
 * 3. Execute the assembly code @p{NE2000_SELECT_PAGE(drv_info, 0)}.
 * 4. Execute the assembly code
 *    @p{outb_inverse(NE2000_CR_STP, drv_info->addr + NE2000_CR)}.
 * 5. Execute the assembly code
 *    @p{outb_inverse(0x00, drv_info->addr + NE2000_TCR)}.
 * 6. Execute the assembly code @p{outb_inverse(NE2000_RCR_AB | NE2000_RCR_AR,
 *    drv_info->addr + NE2000_RCR)}.
 * 7. Execute the assembly code
 *    @p{outb_inverse(NE2000_DCR_LS | NE2000_DCR_FT1, drv_info->addr +}
 *    @p{NE2000_DCR)}.
 * 8. Execute the assembly code
 *    @p{outb_inverse(NE2000_RXBUF, drv_info->addr + NE2000_PSTART)}.
 * 9. Execute the assembly code
 *    @p{outb_inverse(NE2000_MEMSZ, drv_info->addr + NE2000_PSTOP)}.
 * 10. Execute the assembly code
 *     @p{outb_inverse(NE2000_RXBUF, drv_info->addr + NE2000_BNRY)}.
 * 11. Execute the assembly code
 *     @p{outb_inverse(0, drv_info->addr + NE2000_RBCR0)}.
 * 12. Execute the assembly code
 *     @p{outb_inverse(0, drv_info->addr + NE2000_RBCR1)}.
 * 13. Execute the assembly code @p{NE2000_SELECT_PAGE(drv_info, 1)}.
 * 14. Execute the assembly code
 *     @p{outb_inverse(NE2000_RXBUF + 1, drv_info->addr + NE2000_CURR)}.
 * 15. Call @p ne2000_read() with the arguments @p drv_info, @p buf, @p{6 * 2}
 *     and @p 0.
 * 16. Set @p i to @p 0; then while @p i is less than @p 6, repeat (after each
 *     pass: increment @p i):
 *     1. Set @p{drv_info->mac[i]} to @p{buf[i * 2]}.
 * 17. Execute the assembly code
 *     @p{outb_inverse(drv_info->mac[0], drv_info->addr + NE2000_PAR0)}.
 * 18. Execute the assembly code
 *     @p{outb_inverse(drv_info->mac[1], drv_info->addr + NE2000_PAR1)}.
 * 19. Execute the assembly code
 *     @p{outb_inverse(drv_info->mac[2], drv_info->addr + NE2000_PAR2)}.
 * 20. Execute the assembly code
 *     @p{outb_inverse(drv_info->mac[3], drv_info->addr + NE2000_PAR3)}.
 * 21. Execute the assembly code
 *     @p{outb_inverse(drv_info->mac[4], drv_info->addr + NE2000_PAR4)}.
 * 22. Execute the assembly code
 *     @p{outb_inverse(drv_info->mac[5], drv_info->addr + NE2000_PAR5)}.
 * 23. Execute the assembly code @p{NE2000_SELECT_PAGE(drv_info, 0)}.
 * 24. Execute the assembly code
 *     @p{outb_inverse(NE2000_CR_STA, drv_info->addr + NE2000_CR)}.
 * 25. Execute the assembly code
 *     @p{outb_inverse(0xFF, drv_info->addr + NE2000_ISR)}.
 * 26. Execute the assembly code
 *     @p{outb_inverse(0x00, drv_info->addr + NE2000_IMR)}.
 * 27. Return @p{TRUE}.
 *
 * @calls
 * - ne2000_read()
 */
static int32_t rtl8029_init (pci_dev_t *pci_dev, ne2000_dev_t *drv_info)
{
    // dev.pci.vendorid = 0x10ec;
    // dev.pci.deviceid = 0x8029;
    // dev.pci.io_range = 0x10;

    drv_info->addr = pci_dev->ioaddr;

    uint8_t i = 0;
    uint8_t buf[6 * 2]; // used for MAC address

    NE2000_SELECT_PAGE(drv_info, 0);

    /* This bit is the STOP command. When it is set, no packets will be
       received or transmitted. POWER UP=1. */
    outb_inverse(NE2000_CR_STP, drv_info->addr + NE2000_CR);

    // Sets several options... Read the datasheet!
    outb_inverse(0x00, drv_info->addr + NE2000_TCR);
    outb_inverse(NE2000_RCR_AB | NE2000_RCR_AR, drv_info->addr + NE2000_RCR);
    outb_inverse(NE2000_DCR_LS | NE2000_DCR_FT1, drv_info->addr + NE2000_DCR);

    /* The Page Start register sets the start page address
       of the receive buffer ring. */
    outb_inverse(NE2000_RXBUF, drv_info->addr + NE2000_PSTART);
    /* The Page Stop register sets the stop page address
       of the receive buffer ring. */
    outb_inverse(NE2000_MEMSZ, drv_info->addr + NE2000_PSTOP);
    /* This register is used to prevent overwrite of the receive buffer ring.
       It is typically used as a pointer indicating the last receive buffer
       page the host has read. */
    outb_inverse(NE2000_RXBUF, drv_info->addr + NE2000_BNRY);

    /* These two registers set the data byte counts of remote DMA. */
    outb_inverse(0, drv_info->addr + NE2000_RBCR0);
    outb_inverse(0, drv_info->addr + NE2000_RBCR1);

    NE2000_SELECT_PAGE(drv_info, 1);

    /* This register points to the page address of the first receive buffer
       page to be used for a packet reception. */
    outb_inverse(NE2000_RXBUF + 1, drv_info->addr + NE2000_CURR);

    // Init mac address
    /* Here's something I do not understand... Section 6.2.2 of the datasheet
       says bytes 00H-05H of the PROM corresponds to the Ethernet ID. But it
       looks like each byte of the MAC address is written twice...
       Therefore I read 2 * sizeof(mac) and select one of the two bytes
       corresponding to the MAC... Weird... Really... */
    ne2000_read(drv_info, buf, 6 * 2, 0);
    for (i = 0; i < 6; i++) {
        drv_info->mac[i] = buf[i * 2];
    }

    /* These registers contain my Ethernet node address and are used to compare
       the destination address of incoming packets for acceptation or rejection.*/
    outb_inverse(drv_info->mac[0], drv_info->addr + NE2000_PAR0);
    outb_inverse(drv_info->mac[1], drv_info->addr + NE2000_PAR1);
    outb_inverse(drv_info->mac[2], drv_info->addr + NE2000_PAR2);
    outb_inverse(drv_info->mac[3], drv_info->addr + NE2000_PAR3);
    outb_inverse(drv_info->mac[4], drv_info->addr + NE2000_PAR4);
    outb_inverse(drv_info->mac[5], drv_info->addr + NE2000_PAR5);

    NE2000_SELECT_PAGE(drv_info, 0);

    // Start command
    outb_inverse(NE2000_CR_STA, drv_info->addr + NE2000_CR);

    // Reactivating interrupts
    /* ISR register must be cleared after power up. */
    outb_inverse(0xFF, drv_info->addr + NE2000_ISR);
    /* All bits correspond to the bits in the ISR register. POWER UP=all 0s.
       Setting individual bits will enable the corresponding interrupts. */
    /* Since POK use polling, ALL interrupts are disabled */
    outb_inverse(0x00, drv_info->addr + NE2000_IMR);

    return TRUE;
}

/**
 * @funcname send_frame_gather
 *
 * @description
 * Sends a frame (one buffer only: real gathering isn't supported) by writing it
 * into the card's memory and starting the transmission; the callback is called
 * at once.
 *
 * @params
 * @table
 * @row{netdev, pok_netdevice_t *, [in] The network device.}
 * @row{sg_list, const pok_network_sg_list_t *, [in] The buffers.}
 * @row{sg_list_len, size_t, [in] Their number (1).}
 * @row{callback, pok_network_buffer_callback_t, [in] Called when the buffer can
 *   be reused.}
 * @row{callback_arg, void *, [in] Its argument.}
 * @endtable
 *
 * @return TRUE, or FALSE for more than one buffer.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{buf, char *, The frame}
 * @row{buf_len, size_t, Its length}
 * @row{drv_info, ne2000_dev_t *, The card}
 * @row{state, uint8_t, The interrupt status}
 * @endtable
 *
 * @hlr
 *
 * @llr
 *
 * @design
 * 1. If @p sg_list_len is not equal to @p 1:
 *    1. Call @p printf() with the argument
 *       @p{"In ne2000 driver real gathering is not supported yet"}.
 *    2. Return @p{FALSE}.
 * 2. Call @p ne2000_write() with the arguments @p drv_info, @p buf, @p buf_len
 *    and @p{NE2000_TXBUF * 256}.
 * 3. Repeat the following while @p{(state & NE2000_ISR_RDC)} is not equal to
 *    @p{NE2000_ISR_RDC} (at least once):
 *    1. Set @p state to @p{inb(drv_info->addr + NE2000_ISR)}.
 * 4. Execute the assembly code
 *    @p{outb_inverse(NE2000_TXBUF, drv_info->addr + NE2000_TPSR)}.
 * 5. Execute the assembly code
 *    @p{outb_inverse(buf_len, drv_info->addr + NE2000_TBCR0)}.
 * 6. Execute the assembly code
 *    @p{outb_inverse(buf_len >> 8, drv_info->addr + NE2000_TBCR1)}.
 * 7. Execute the assembly code
 *    @p{outb_inverse(inb(drv_info->addr + NE2000_CR) | NE2000_CR_TXP,}
 *    @p{drv_info->addr + NE2000_CR)}.
 * 8. Execute the assembly code
 *    @p{outb_inverse(NE2000_ISR_RDC, drv_info->addr + NE2000_ISR)}.
 * 9. Return @p{TRUE}.
 *
 * @calls
 * - printf()
 * - ne2000_write()
 * - inb()
 */
static pok_bool_t send_frame_gather(
        pok_netdevice_t *netdev,
        const pok_network_sg_list_t *sg_list,
        size_t sg_list_len,
        pok_network_buffer_callback_t callback,
        void *callback_arg)
{
    if (sg_list_len != 1) {
        printf("In ne2000 driver real gathering is not supported yet");
        return FALSE;
    }

    ne2000_dev_t *drv_info = netdev->info;

    char *buf = sg_list[0].buffer;
    size_t buf_len = sg_list[0].size;

    uint8_t state; // ISR state

    ne2000_write(drv_info, buf, buf_len, NE2000_TXBUF * 256);

    do {
        state = inb(drv_info->addr + NE2000_ISR);
    } while ((state & NE2000_ISR_RDC) != NE2000_ISR_RDC);

    /* This register sets the start page address of
       the packet to the transmitted. */
    outb_inverse(NE2000_TXBUF, drv_info->addr + NE2000_TPSR); //?

    /* These two registers set the byte counts of
       the packet to be transmitted. */
    outb_inverse(buf_len, drv_info->addr + NE2000_TBCR0);
    outb_inverse(buf_len >> 8, drv_info->addr + NE2000_TBCR1);

    /* This bit must be set to transmit a packet. */
    outb_inverse(inb(drv_info->addr + NE2000_CR) | NE2000_CR_TXP,
            drv_info->addr + NE2000_CR);

    outb_inverse(NE2000_ISR_RDC, drv_info->addr + NE2000_ISR); // Clear RDC bit

    //XXX: Currently ne2000 driver ignores reclaim_*
    callback(callback_arg);

    return TRUE;
}


/**
 * @funcname set_packet_received_callback
 *
 * @description
 * Sets the function called for each received packet.
 *
 * @params
 * @table
 * @row{netdev, pok_netdevice_t *, [in] The network device.}
 * @row{f, void (*)(const char *\, size_t), [in] The function.}
 * @endtable
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{drv_info, ne2000_dev_t *, The card}
 * @endtable
 *
 * @hlr
 *
 * @llr
 *
 * @design
 * 1. Set @p{drv_info->packet_received_callback} to @p f.
 *
 * @calls
 * None.
 */
static void set_packet_received_callback(
        pok_netdevice_t *netdev,
        void (*f)(const char *, size_t))
{
    ne2000_dev_t *drv_info = netdev->info;
    drv_info->packet_received_callback = f;
}


/**
 * @funcname send_frame
 *
 * @description
 * Sends a frame from one buffer.
 *
 * @params
 * @table
 * @row{netdev, pok_netdevice_t *, [in] The network device.}
 * @row{buffer, char *, [in] The frame.}
 * @row{size, size_t, [in] Its size.}
 * @row{callback, pok_network_buffer_callback_t, [in] Called when the buffer can
 *   be reused.}
 * @row{callback_arg, void *, [in] Its argument.}
 * @endtable
 *
 * @return The result of send_frame_gather().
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
 * 1. Do nothing.
 *
 * @calls
 * None.
 */
static pok_bool_t send_frame(
        pok_netdevice_t *netdev,
        char *buffer,
        size_t size,
        pok_network_buffer_callback_t callback,
        void *callback_arg)
{
    pok_network_sg_list_t sg_list[1] = {{.buffer = buffer, .size = size}};
    return send_frame_gather(netdev, sg_list, 1, callback, callback_arg);
}

/**
 * @funcname reclaim_send_buffers
 *
 * @description
 * Reclaims the sent buffers: nothing to do (the callback was called when
 * sending).
 *
 * @params
 * @table
 * @row{netdev, pok_netdevice_t *, [in] The network device (not used).}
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
 * 1. Do nothing.
 *
 * @calls
 * None.
 */
static void reclaim_send_buffers(pok_netdevice_t *netdev)
{
    (void) netdev;
}

/**
 * @funcname reclaim_receive_buffers
 *
 * @description
 * Handles the received packets: polls the card.
 *
 * @params
 * @table
 * @row{netdev, pok_netdevice_t *, [in] The network device.}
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
 * 1. Do nothing.
 *
 * @calls
 * None.
 */
static void reclaim_receive_buffers(pok_netdevice_t *netdev)
{
    rtl8029_polling(netdev);
}

/**
 * @funcname flush_send
 *
 * @description
 * Flushes the sent frames: nothing to do.
 *
 * @params
 * @table
 * @row{netdev, pok_netdevice_t *, [in] The network device (not used).}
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
 * 1. Do nothing.
 *
 * @calls
 * None.
 */
static void flush_send(pok_netdevice_t *netdev)
{
}

static const pok_network_driver_ops_t driver_ops = {
    .send_frame = send_frame,
    .send_frame_gather = send_frame_gather,
    .set_packet_received_callback = set_packet_received_callback,
    .reclaim_send_buffers = reclaim_send_buffers,
    .reclaim_receive_buffers = reclaim_receive_buffers,
    .flush_send = flush_send,
};

/**
 * @funcname probe_device
 *
 * @description
 * Probes a card found on PCI: initializes it and registers it as a network
 * device named @p{ne2000-net<n>}.
 *
 * @params
 * @table
 * @row{pci_dev, pci_dev_t *, [in] The PCI device.}
 * @endtable
 *
 * @return TRUE.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{dev_count, static int32_t, The number of cards registered}
 * @row{drv_info, ne2000_dev_t *, The card}
 * @row{name, char *, The name of the network device}
 * @endtable
 *
 * @hlr
 *
 * @llr
 *
 * @design
 * 1. Call @p smalloc() with the argument @p{sizeof(*drv_info)}, and store the
 *    result in @p drv_info.
 * 2. Call @p rtl8029_init() with the arguments @p pci_dev and @p drv_info.
 * 3. Call @p smalloc() with the argument @p{DEV_NAME_MAXLEN}, and store the
 *    result in @p name.
 * 4. Call @p snprintf() with the arguments @p name, @p 30,
 *    @p{DEV_NAME_PREFIX"%%d"} and @p dev_count.
 * 5. Add @p 1 to @p dev_count.
 * 6. Return @p{TRUE}.
 *
 * @calls
 * - smalloc()
 * - rtl8029_init()
 * - snprintf()
 */
static pok_bool_t probe_device(pci_dev_t *pci_dev)
{
    static int32_t dev_count = 0;
    ne2000_dev_t *drv_info = smalloc(sizeof(*drv_info));
    rtl8029_init(pci_dev, drv_info);

    /* Register netdevice */
    pok_netdevice_t *netdevice = smalloc(sizeof(*netdevice));
    netdevice->ops = &driver_ops,
    netdevice->mac = drv_info->mac,
    netdevice->info = drv_info;
    char *name = smalloc(DEV_NAME_MAXLEN);
    snprintf(name, 30, DEV_NAME_PREFIX"%d", dev_count);
    register_netdevice(name, netdevice);
    dev_count += 1;

    return TRUE;
}


const struct pci_dev_id ne2000_pci_tbl[] = {
    { 0x10ec, 0x8029},
    //Here may be others cards from ne2000 family
};

struct pci_driver ne2000_pci_driver = {
    .name = DRV_NAME,
    .probe = probe_device,
    .id_table = ne2000_pci_tbl
};

/**
 * @funcname ne2000_net_init
 *
 * @description
 * Registers the NE2000 PCI driver.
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
 * 1. Do nothing.
 *
 * @calls
 * None.
 */
void ne2000_net_init()
{
    register_pci_driver(&ne2000_pci_driver);
}

#endif

