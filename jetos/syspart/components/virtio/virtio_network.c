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
 * all if/else/loop bodies; discarded results are cast to void;
 * essentially Boolean conditions; U suffixes for unsigned constants; a
 * dead store to desc->flags is removed.
 *
 * Modified by Kirill Brazhnikov, 2026-11-07: lock_preemption() and
 * unlock_preemption() lose their unused parameter.
 *
 * Modified by Kirill Brazhnikov, 2026-11-08: send_frame() returns ret_t
 * codes (it returned FALSE, which is EOK, on errors); it needs 2 free TX
 * descriptors, not 1; it rejects frames longer than the send buffer and
 * checks the buffer's address before taking descriptors. Doxygen headers for
 * the file and its functions.
 *
 * Modified by Kirill Brazhnikov, 2026-11-14: the enum types are named with _e:
 * ret_e (was ret_t).
 *
 * Modified by Kirill Brazhnikov, 2026-12-05: the Doxygen comments are written
 * with the commands of misc/docs/Doxyfile.common (README.md, "Commands"):
 * code as @p, the tables as @table and @row (@params_macro and @d for
 * macros), the trace lists as @traced_from and @traces_to, the names in
 * @funcname, @typename, @macroname and @calls without backticks.
 *
 * Modified by Kirill Brazhnikov, 2026-12-12: the functions of the components
 * return int32_t, EOK or an error number of <errno.h>, instead of ret_e, whose
 * constants EOK, EINVAL and EAGAIN were also the names of the error numbers.
 *
 * Modified by Kirill Brazhnikov, 2026-12-24: one space on each side of the
 * binary operators, also in the code that the comments quote.
 *
 * Modified by Kirill Brazhnikov, 2026-12-25: inb(), inw() and inl(), which are
 * functions now, are among the calls of the functions that use them;
 * read_mac_address() adds an unsigned index to the address (MISRA C:2025
 * Rule 10.4).
 *
 * Modified by Kirill Brazhnikov, 2026-12-26: the header of the component is
 * VIRTIO_NET_DEV.h (it was VIRTIO_NET_DEV_gen.h).
 */

/**
 * @file
 * The VIRTIO_NET_DEV component: the driver of a legacy virtio network
 * device on PCI (one receive and one transmit virtqueue), which sends the
 * frames of its in port and passes the received frames to its out port.
 */

#include <string.h>
#include <stdio.h>
#include <pci.h>
#include <ioports.h>

#include <mem.h>
#include <smalloc.h>

#include "virtio_config.h"
#include "virtio_ids.h"
#include "virtio_pci.h"
#include "virtio_ring.h"
#include "virtio_virtqueue.h"
#include "virtio_net.h"
#include "virtio_network_device.h"

#include "VIRTIO_NET_DEV.h"

#include <arinc653/process.h>

static void reclaim_send_buffers(virtio_network_device_t *info);

/**
 * @funcname lock_preemption
 *
 * @description
 * Locks preemption of the partition (LOCK_PREEMPTION); an error is printed.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{LOCK_LEVEL, LOCK_LEVEL_TYPE, The lock level (not used)}
 * @row{ret_code, RETURN_CODE_TYPE, The result of the ARINC 653 service}
 * @endtable
 *
 * @hlr
 *
 * @llr
 *
 * @design
 * 1. Call @p LOCK_PREEMPTION() with the arguments the address of @p LOCK_LEVEL
 *    and the address of @p ret_code.
 * 2. If @p ret_code is not equal to @p{NO_ERROR}:
 *    1. Evaluate @p{PRINTF("error in LOCK_PREEMPTION %%d\n", ret_code)}.
 *
 * @calls
 * - LOCK_PREEMPTION()
 * - printf()
 */
static void lock_preemption(void)
{
    LOCK_LEVEL_TYPE LOCK_LEVEL;
    RETURN_CODE_TYPE ret_code;
    LOCK_PREEMPTION(&LOCK_LEVEL, &ret_code);
    if (ret_code != NO_ERROR) {
        PRINTF("error in LOCK_PREEMPTION %d\n", ret_code);
    }
}


/**
 * @funcname unlock_preemption
 *
 * @description
 * Unlocks preemption of the partition (UNLOCK_PREEMPTION); an error is printed.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{LOCK_LEVEL, LOCK_LEVEL_TYPE, The lock level (not used)}
 * @row{ret_code, RETURN_CODE_TYPE, The result of the ARINC 653 service}
 * @endtable
 *
 * @hlr
 *
 * @llr
 *
 * @design
 * 1. Call @p UNLOCK_PREEMPTION() with the arguments the address of
 *    @p LOCK_LEVEL and the address of @p ret_code.
 * 2. If @p ret_code is not equal to @p{NO_ERROR}:
 *    1. Evaluate @p{PRINTF("error in UNLOCK_PREEMPTION %%d\n", ret_code)}.
 *
 * @calls
 * - UNLOCK_PREEMPTION()
 * - printf()
 */
static void unlock_preemption(void)
{
    LOCK_LEVEL_TYPE LOCK_LEVEL;
    RETURN_CODE_TYPE ret_code;
    UNLOCK_PREEMPTION(&LOCK_LEVEL, &ret_code);
    if (ret_code != NO_ERROR) {
        PRINTF("error in UNLOCK_PREEMPTION %d\n", ret_code);
    }

}

/**
 * @funcname setup_virtqueue
 *
 * @description
 * Sets up a virtqueue of the device: selects it, reads its size, allocates its
 * rings and gives the device their physical page number.
 *
 * @params
 * @table
 * @row{dev, virtio_network_device_t *, [in] The device.}
 * @row{index, int16_t, [in] The virtqueue's number.}
 * @row{vq, virtio_virtqueue_t *, [out] The virtqueue.}
 * @endtable
 *
 * @return TRUE on success, FALSE for a wrong size or address.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{mem, void *, Its ring memory}
 * @row{phys_addr, uintptr_t, The physical address of the memory}
 * @row{queue_size, uint16_t, The size of the virtqueue}
 * @endtable
 *
 * @hlr
 *
 * @llr
 *
 * @design
 * 1. Execute the assembly code
 *    @p{outw(dev->pci_device.resources[PCI_RESOURCE_BAR0].addr +}
 *    @p{VIRTIO_PCI_QUEUE_SEL, index)}.
 * 2. Set @p queue_size to
 *    @p{inw(dev->pci_device.resources[PCI_RESOURCE_BAR0].addr +}
 *    @p{VIRTIO_PCI_QUEUE_NUM)}.
 * 3. If @p queue_size is less than @p{1U}:
 *    1. Evaluate @p{PRINTF("wrong queue size\n")}.
 *    2. Return @p{FALSE}.
 * 4. Call @p virtio_virtqueue_setup() with the arguments @p vq, @p queue_size
 *    and @p{VIRTIO_PCI_VRING_ALIGN}, and store the result in @p mem.
 * 5. Call @p pok_virt_to_phys() with the argument @p mem, and store the result
 *    in @p phys_addr.
 * 6. If @p phys_addr is equal to @p{0U}:
 *    1. Call @p printf() with the arguments
 *       @p{"%%s: kernel says that virtual address is wrong\n"} and
 *       @p{__func__}.
 *    2. Return @p{FALSE}.
 * 7. Execute the assembly code
 *    @p{outl(dev->pci_device.resources[PCI_RESOURCE_BAR0].addr +}
 *    @p{VIRTIO_PCI_QUEUE_PFN, phys_addr / VIRTIO_PCI_VRING_ALIGN)}.
 * 8. Return @p{TRUE}.
 *
 * @calls
 * - inw()
 * - printf()
 * - virtio_virtqueue_setup()
 * - pok_virt_to_phys()
 */
static pok_bool_t setup_virtqueue(
        virtio_network_device_t *dev, 
        int16_t index, 
        virtio_virtqueue_t *vq)
{
    // queue selector
    outw(dev->pci_device.resources[PCI_RESOURCE_BAR0].addr + VIRTIO_PCI_QUEUE_SEL, index);

    // get queue size

    uint16_t queue_size = inw(dev->pci_device.resources[PCI_RESOURCE_BAR0].addr + VIRTIO_PCI_QUEUE_NUM);
    if (queue_size < 1U) {
        PRINTF("wrong queue size\n");
        return FALSE;
    }

    // allocate memory and fill in vq fields
    void *mem = virtio_virtqueue_setup(vq, queue_size, VIRTIO_PCI_VRING_ALIGN);

    // give device queue's physical address
    uintptr_t phys_addr = pok_virt_to_phys(mem);

    if (phys_addr == 0U) {
        (void) printf(
            "%s: kernel says that virtual address is wrong\n", __func__);
        return FALSE;
    }

    outl(dev->pci_device.resources[PCI_RESOURCE_BAR0].addr + VIRTIO_PCI_QUEUE_PFN, phys_addr / VIRTIO_PCI_VRING_ALIGN);
    return TRUE;

}

/**
 * @funcname set_status_bit
 *
 * @description
 * Sets a bit of the device status register.
 *
 * @params
 * @table
 * @row{pcidev, pci_dev_t *, [in] The PCI device.}
 * @row{bit, uint8_t, [in] The bit.}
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
 * 1. Set the bits
 *    @p{inb(pcidev->resources[PCI_RESOURCE_BAR0].addr + VIRTIO_PCI_STATUS)} in
 *    @p bit.
 * 2. Execute the assembly code
 *    @p{outb(pcidev->resources[PCI_RESOURCE_BAR0].addr + VIRTIO_PCI_STATUS,}
 *    @p{bit)}.
 *
 * @calls
 * - inb()
 */
static void set_status_bit(pci_dev_t *pcidev, uint8_t bit)
{
    bit |= inb(pcidev->resources[PCI_RESOURCE_BAR0].addr + VIRTIO_PCI_STATUS);
    outb(pcidev->resources[PCI_RESOURCE_BAR0].addr + VIRTIO_PCI_STATUS, bit);
}

/**
 * @funcname read_mac_address
 *
 * @description
 * Reads the MAC address of the device from its configuration space.
 *
 * @params
 * @table
 * @row{dev, virtio_network_device_t *, [in] The device.}
 * @endtable
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{i, int32_t, The index of a byte}
 * @row{mac, uint8_t *, The MAC address}
 * @endtable
 *
 * @hlr
 *
 * @llr
 *
 * @design
 * 1. Set @p mac to @p{dev->mac}.
 * 2. Set @p i to @p 0; then while @p i is less than @p{ETH_ALEN}, repeat (after
 *    each pass: increment @p i):
 *    1. Set @p{mac[i]} to
 *       @p{inb(dev->pci_device.resources[PCI_RESOURCE_BAR0].addr +}
 *       @p{VIRTIO_PCI_CONFIG_OFF(FALSE) + (uint32_t) i)}.
 *
 * @calls
 * - inb()
 */
static void read_mac_address(virtio_network_device_t *dev)
{
    uint8_t *mac = dev->mac;

    int32_t i;
    for (i = 0; i < ETH_ALEN; i++) {
        mac[i] = inb(dev->pci_device.resources[PCI_RESOURCE_BAR0].addr +
                     VIRTIO_PCI_CONFIG_OFF(FALSE) + (uint32_t) i);
    }
}

/**
 * @funcname use_receive_buffer
 *
 * @description
 * Puts a receive buffer into the available ring of the receive virtqueue (the
 * device writes it).
 *
 * @params
 * @table
 * @row{dev, virtio_network_device_t *, [in,out] The device.}
 * @row{buf, receive_buffer_t *, [in] The buffer.}
 * @endtable
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{avail, int32_t, The position in the available ring}
 * @row{desc, vring_desc_t *, The descriptor used}
 * @row{head, uint16_t, Its index}
 * @row{vq, virtio_virtqueue_t *, The receive virtqueue}
 * @endtable
 *
 * @hlr
 *
 * @llr
 *
 * @design
 * 1. Set @p vq to the address of @p{dev->rx_vq}.
 * 2. If @p{vq->num_free} is less than @p{1U}:
 *    1. Evaluate @p{PRINTF("no free RX descriptors\n")}.
 *    2. Return.
 * 3. Decrement @p{vq->num_free}.
 * 4. Set @p head to @p{vq->free_index}.
 * 5. Set @p desc to the address of @p{vq->vring.desc[head]}.
 * 6. Set @p{vq->free_index} to @p{desc->next}.
 * 7. Call @p pok_virt_to_phys() with the argument @p buf, and store the result
 *    in @p{desc->addr}.
 * 8. If @p{desc->addr} is equal to @p{0U}:
 *    1. Call @p printf() with the arguments
 *       @p{"%%s: kernel says that virtual address is wrong\n"} and
 *       @p{__func__}.
 *    2. Return.
 * 9. Set @p{desc->len} to @p{sizeof(*buf)}.
 * 10. Set @p{desc->flags} to @p{VRING_DESC_F_WRITE}.
 * 11. Set @p avail to @p{vq->vring.avail->idx & (vq->vring.num - 1U)}.
 * 12. Set @p{vq->vring.avail->ring[avail]} to @p head.
 * 13. Call @p{__sync_synchronize()}.
 * 14. Increment @p{vq->vring.avail->idx}.
 *
 * @calls
 * - printf()
 * - pok_virt_to_phys()
 * - @p{__sync_synchronize()}
 */
static void use_receive_buffer(virtio_network_device_t *dev,
    receive_buffer_t *buf)
{
    virtio_virtqueue_t *vq = &dev->rx_vq;

    if (vq->num_free < 1U) {
        PRINTF("no free RX descriptors\n");
        return; // FIXME return error code
    }

    vq->num_free--;

    vring_desc_t *desc;
    uint16_t head = vq->free_index;

    desc = &vq->vring.desc[head];
    vq->free_index = desc->next;

    desc->addr = pok_virt_to_phys(buf);
    if (desc->addr == 0U) {
        (void) printf(
            "%s: kernel says that virtual address is wrong\n", __func__);
        return;
    }
    desc->len = sizeof(*buf);
    desc->flags = VRING_DESC_F_WRITE;

    int32_t avail = vq->vring.avail->idx & (vq->vring.num - 1U); // wrap around
    vq->vring.avail->ring[avail] = head;
    
    __sync_synchronize();
    
    vq->vring.avail->idx++;
}

/**
 * @funcname notify_receive_buffers
 *
 * @description
 * Notifies the device of new receive buffers; called after one or more receive
 * buffers have been added to the available ring.
 *
 * @params
 * @table
 * @row{dev, virtio_network_device_t *, [in] The device.}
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
 * 1. Execute the assembly code
 *    @p{outw(dev->pci_device.resources[PCI_RESOURCE_BAR0].addr +}
 *    @p{VIRTIO_PCI_QUEUE_NOTIFY, (uint16_t) VIRTIO_NETWORK_RX_VIRTQUEUE)}.
 *
 * @calls
 * None.
 */
static void notify_receive_buffers(virtio_network_device_t *dev)
{
    outw(dev->pci_device.resources[PCI_RESOURCE_BAR0].addr + VIRTIO_PCI_QUEUE_NOTIFY, (uint16_t) VIRTIO_NETWORK_RX_VIRTQUEUE);
}

/**
 * @funcname setup_receive_buffers
 *
 * @description
 * Puts all receive buffers into the available ring and notifies the device.
 *
 * @params
 * @table
 * @row{dev, virtio_network_device_t *, [in,out] The device.}
 * @endtable
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{i, int32_t, The index of a buffer}
 * @endtable
 *
 * @hlr
 *
 * @llr
 *
 * @design
 * 1. Set @p i to @p 0; then while @p i is less than
 *    @p{POK_MAX_RECEIVE_BUFFERS}, repeat (after each pass: increment @p i):
 *    1. Call @p use_receive_buffer() with the arguments @p dev and the address
 *       of @p{dev->receive_buffers[i]}.
 * 2. Call @p notify_receive_buffers() with the argument @p dev.
 *
 * @calls
 * - use_receive_buffer()
 * - notify_receive_buffers()
 */
static void setup_receive_buffers(virtio_network_device_t *dev)
{
    int32_t i;
    for (i = 0; i < POK_MAX_RECEIVE_BUFFERS; i++) {
        // this pushes buffer to avail ring
        use_receive_buffer(dev, &dev->receive_buffers[i]);
    }
    notify_receive_buffers(dev);
}

/**
 * @funcname send_frame
 *
 * @description
 * The send operation of the component: copies a frame into a send buffer and
 * puts it, after a virtio network header, into the transmit virtqueue (two
 * descriptors); sent buffers are reclaimed first.
 *
 * @params
 * @table
 * @row{self, VIRTIO_NET_DEV *, [in,out] The component.}
 * @row{buffer, char *, [in] The frame.}
 * @row{size, size_t, [in] Its size.}
 * @row{max_back_step, size_t, [in] The room before the frame (must be 0).}
 * @endtable
 *
 * @return EOK, EAGAIN if there are no free descriptors, or EINVAL.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{avail, int32_t, The position in the available ring}
 * @row{data_addr, uintptr_t, The physical address of the send buffer}
 * @row{desc, vring_desc_t *, A descriptor}
 * @row{dev, virtio_network_device_t *, The device}
 * @row{head, uint16_t, The first descriptor}
 * @row{net_hdr, static virtio_net_hdr_t, The virtio network header}
 * @row{vq, virtio_virtqueue_t *, The transmit virtqueue}
 * @endtable
 *
 * @hlr
 *
 * @llr
 *
 * @design
 * 1. If @p{self->state.info.inited} is equal to @p 0:
 *    1. Return @p{EINVAL}.
 * 2. If @p max_back_step is not equal to @p{0U}:
 *    1. Return @p{EINVAL}.
 * 3. Set @p dev to the address of @p{self->state.info}.
 * 4. If @p size is greater than @p{MAX_PACKET_SIZE}:
 *    1. Evaluate @p{PRINTF("frame of %%zu bytes is too long\n", size)}.
 *    2. Return @p{EINVAL}.
 * 5. Call @p reclaim_send_buffers() with the argument @p dev.
 * 6. Set @p vq to the address of @p{dev->tx_vq}.
 * 7. If @p{vq->num_free} is less than @p{2U}:
 *    1. Evaluate @p{PRINTF("no free TX descriptors\n")}.
 *    2. Return @p{EAGAIN}.
 * 8. Set @p head to @p{vq->free_index}.
 * 9. Call @p pok_virt_to_phys() with the argument
 *    @p{dev->send_buffers[head].data}, and store the result in @p data_addr.
 * 10. If @p data_addr is equal to @p{0U}:
 *     1. Call @p printf() with the arguments
 *        @p{"%%s: kernel says that virtual address is wrong\n"} and
 *        @p{__func__}.
 *     2. Return @p{EINVAL}.
 * 11. Call @p memset() with the arguments the address of @p net_hdr, @p 0 and
 *     @p{sizeof(net_hdr)}.
 * 12. Subtract @p{2U} from @p{vq->num_free}.
 * 13. Set @p desc to the address of @p{vq->vring.desc[head]}.
 * 14. Call @p pok_virt_to_phys() with the address of @p net_hdr, and store the
 *     result in @p{desc->addr}.
 * 15. Set @p{desc->len} to @p{sizeof(net_hdr)}.
 * 16. Set @p{desc->flags} to @p{VRING_DESC_F_NEXT}.
 * 17. Call @p memcpy() with the arguments @p{dev->send_buffers[head].data},
 *     @p buffer and @p size.
 * 18. Set @p desc to the address of @p{vq->vring.desc[desc->next]}.
 * 19. Set @p{desc->addr} to @p data_addr.
 * 20. Set @p{desc->len} to @p size.
 * 21. Set @p{desc->flags} to @p{0U}.
 * 22. Set @p{vq->free_index} to @p{desc->next}.
 * 23. Set @p avail to @p{vq->vring.avail->idx & (vq->vring.num - 1U)}.
 * 24. Set @p{vq->vring.avail->ring[avail]} to @p head.
 * 25. Call @p{__sync_synchronize()}.
 * 26. Increment @p{vq->vring.avail->idx}.
 * 27. Return @p{EOK}.
 *
 * @calls
 * - printf()
 * - reclaim_send_buffers()
 * - pok_virt_to_phys()
 * - memset()
 * - memcpy()
 * - @p{__sync_synchronize()}
 */
int32_t send_frame(VIRTIO_NET_DEV * self,
        char *buffer,
        size_t size,
        size_t max_back_step)
{
    if (self->state.info.inited == 0) {
        return EINVAL; //FIXME
    }

    if (max_back_step != 0U) {
        return EINVAL;
    }

    static virtio_net_hdr_t net_hdr;
    vring_desc_t *desc;

    virtio_network_device_t *dev = &self->state.info;

    // The frame has to fit in the send buffer.
    if (size > MAX_PACKET_SIZE) {
        PRINTF("frame of %zu bytes is too long\n", size);
        return EINVAL;
    }

    //XXX need carefully think when do we need to call this reclaim func
    reclaim_send_buffers(dev);

    // now, send it to the virtqueue
    virtio_virtqueue_t *vq = &dev->tx_vq;
    // we use 2 desc. One for virtio specific hdr, the other one for message
    if (vq->num_free < 2U) {
        PRINTF("no free TX descriptors\n");
        return EAGAIN;
    }

    uint16_t head = vq->free_index;
    uintptr_t data_addr = pok_virt_to_phys(dev->send_buffers[head].data);
    if (data_addr == 0U) {
        (void) printf(
            "%s: kernel says that virtual address is wrong\n", __func__);
        return EINVAL; // No descriptor is taken yet.
    }

    (void) memset(&net_hdr, 0, sizeof(net_hdr));

    vq->num_free -= 2U;

    /* Setup first descriptor as virtio_net_hdr */
    desc = &vq->vring.desc[head];
    desc->addr = pok_virt_to_phys(&net_hdr);
    desc->len = sizeof(net_hdr);
    desc->flags = VRING_DESC_F_NEXT;


    (void) memcpy(dev->send_buffers[head].data, buffer, size);

    desc = &vq->vring.desc[desc->next];
    desc->addr = data_addr;
    desc->len = size;
    desc->flags = 0U;
    vq->free_index = desc->next;

    int32_t avail = vq->vring.avail->idx & (vq->vring.num - 1U); // wrap around
    vq->vring.avail->ring[avail] = head;

    __sync_synchronize();

    vq->vring.avail->idx++;

    return EOK;
}

/**
 * @funcname reclaim_send_buffers
 *
 * @description
 * Returns the descriptors of the frames that the device has sent to the free
 * list, with preemption locked (it may be called by any thread).
 *
 * @params
 * @table
 * @row{info, virtio_network_device_t *, [in,out] The device.}
 * @endtable
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{e, vring_used_elem_t *, The used element}
 * @row{head, vring_desc_t *, Its first descriptor}
 * @row{index, uint16_t, The position in the used ring}
 * @row{tail, vring_desc_t *, Its last descriptor}
 * @row{total_descriptors, uint16_t, The number of its descriptors}
 * @row{vq, virtio_virtqueue_t *, The transmit virtqueue}
 * @endtable
 *
 * @hlr
 *
 * @llr
 *
 * @design
 * 1. Set @p vq to the address of @p{(info->tx_vq)}.
 * 2. Call @p lock_preemption().
 * 3. While @p{vq->last_seen_used} is not equal to @p{vq->vring.used->idx}:
 *    1. Set @p index to @p{vq->last_seen_used & (vq->vring.num - 1U)}.
 *    2. Set @p e to the address of @p{vq->vring.used->ring[index]}.
 *    3. Set @p head to the address of @p{vq->vring.desc[e->id]}.
 *    4. Set @p tail to @p head.
 *    5. Set @p total_descriptors to @p 1.
 *    6. While @p{(tail->flags & VRING_DESC_F_NEXT)} is not equal to @p{0U}:
 *       1. Increment @p total_descriptors.
 *       2. Set @p tail to the address of @p{vq->vring.desc[tail->next]}.
 *    7. Add @p total_descriptors to @p{vq->num_free}.
 *    8. Set @p{tail->next} to @p{vq->free_index}.
 *    9. Set @p{vq->free_index} to @p{e->id}.
 *    10. Increment @p{vq->last_seen_used}.
 * 4. Call @p unlock_preemption().
 *
 * @calls
 * - lock_preemption()
 * - unlock_preemption()
 */
static void reclaim_send_buffers(virtio_network_device_t *info)
{
    virtio_virtqueue_t *vq = &(info->tx_vq);
    
    // this function can be called by any thread
    // callbacks don't do much work, so we can run them all
    // in single critical section without worrying too much
    
    lock_preemption();
    while (vq->last_seen_used != vq->vring.used->idx) {
        uint16_t index = vq->last_seen_used & (vq->vring.num - 1U);
        vring_used_elem_t *e = &vq->vring.used->ring[index];
        vring_desc_t *head = &vq->vring.desc[e->id];
        vring_desc_t *tail = head;

        // reclaim descriptor
        uint16_t total_descriptors = 1;
        while ((tail->flags & VRING_DESC_F_NEXT) != 0U) {
            total_descriptors++;
            tail = &vq->vring.desc[tail->next];
        }

        vq->num_free += total_descriptors;
        
        // insert chain in the beginning of the free desc. list
        tail->next = vq->free_index; 
        vq->free_index = e->id; // id of head

        vq->last_seen_used++;
    }
    
    unlock_preemption();
}

/**
 * @funcname reclaim_receive_buffers
 *
 * @description
 * Passes the frames that the device has received to the out port, puts their
 * buffers back into the available ring and notifies the device; with preemption
 * locked, unlocked between the frames.
 *
 * @params
 * @table
 * @row{self, VIRTIO_NET_DEV *, [in,out] The component.}
 * @endtable
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{buf, receive_buffer_t *, The receive buffer}
 * @row{desc, vring_desc_t *, Its descriptor}
 * @row{dev, virtio_network_device_t *, The device}
 * @row{e, vring_used_elem_t *, The used element}
 * @row{index, uint16_t, The position in the used ring}
 * @row{old_last_seen_used, uint16_t, The used index before}
 * @row{vq, virtio_virtqueue_t *, The receive virtqueue}
 * @endtable
 *
 * @hlr
 *
 * @llr
 *
 * @design
 * 1. Set @p dev to the address of @p{self->state.info}.
 * 2. Set @p vq to the address of @p{dev->rx_vq}.
 * 3. Call @p lock_preemption().
 * 4. Set @p old_last_seen_used to @p{vq->last_seen_used}.
 * 5. While @p{vq->last_seen_used} is not equal to @p{vq->vring.used->idx}:
 *    1. Set @p index to @p{vq->last_seen_used & (vq->vring.num - 1U)}.
 *    2. Set @p e to the address of @p{vq->vring.used->ring[index]}.
 *    3. Set @p desc to the address of @p{vq->vring.desc[e->id]}.
 *    4. Call @p pok_phys_to_virt() with the argument @p{desc->addr}, and store
 *       the result in @p buf.
 *    5. If @p buf is NULL:
 *       1. Call @p printf() with the arguments
 *          @p{"%%s: kernel says that physical address is wrong\n"} and
 *          @p{__func__}.
 *       2. Call @p unlock_preemption().
 *       3. Return.
 *    6. Call @p VIRTIO_NET_DEV_call_portB_handle() with the arguments @p self,
 *       @p{(const char *)&buf->packet} and
 *       @p{e->len - sizeof(virtio_net_hdr_t)}.
 *    7. Increment @p{vq->num_free}.
 *    8. Set @p{desc->next} to @p{vq->free_index}.
 *    9. Set @p{vq->free_index} to @p{e->id}.
 *    10. Increment @p{vq->last_seen_used}.
 *    11. Call @p use_receive_buffer() with the arguments @p dev and @p buf.
 *    12. Call @p unlock_preemption().
 *    13. Call @p lock_preemption().
 * 6. If @p old_last_seen_used is not equal to @p{vq->last_seen_used}:
 *    1. Call @p notify_receive_buffers() with the argument @p dev.
 * 7. Call @p unlock_preemption().
 *
 * @calls
 * - lock_preemption()
 * - pok_phys_to_virt()
 * - printf()
 * - unlock_preemption()
 * - VIRTIO_NET_DEV_call_portB_handle()
 * - use_receive_buffer()
 * - notify_receive_buffers()
 */
static void reclaim_receive_buffers(VIRTIO_NET_DEV *self)
{
    virtio_network_device_t *dev = &self->state.info;
    virtio_virtqueue_t *vq = &dev->rx_vq;

    lock_preemption();

    uint16_t old_last_seen_used = vq->last_seen_used;

    while (vq->last_seen_used != vq->vring.used->idx) {
        uint16_t index = vq->last_seen_used & (vq->vring.num - 1U);
        vring_used_elem_t *e = &vq->vring.used->ring[index];
        vring_desc_t *desc = &vq->vring.desc[e->id];

        receive_buffer_t *buf = pok_phys_to_virt(desc->addr);
        if (buf == NULL) {
            (void) printf(
                "%s: kernel says that physical address is wrong\n", __func__);
            unlock_preemption();
            return;
        }

        (void) VIRTIO_NET_DEV_call_portB_handle(
            self, (const char *)&buf->packet,
                e->len - sizeof(virtio_net_hdr_t));

        // reclaim descriptor
        // FIXME support chained descriptors as well
        vq->num_free++;
        desc->next = vq->free_index;
        vq->free_index = e->id;

        vq->last_seen_used++;

        // reclaim buffer
        // i.e. push it back to avail. ring
        use_receive_buffer(dev, buf);

        // preemption point
        unlock_preemption();
        lock_preemption();
    }

    if (old_last_seen_used != vq->last_seen_used) {
        // this means we moved at least one buffer from
        // used to avail ring
        notify_receive_buffers(dev);
    }

    unlock_preemption();
}

/**
 * @funcname flush_send
 *
 * @description
 * The flush operation of the component: notifies the device of the frames in
 * the transmit virtqueue.
 *
 * @params
 * @table
 * @row{self, VIRTIO_NET_DEV *, [in] The component.}
 * @endtable
 *
 * @return EOK, or EINVAL if the device isn't initialized.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{dev, virtio_network_device_t *, The device}
 * @endtable
 *
 * @hlr
 *
 * @llr
 *
 * @design
 * 1. If @p{self->state.info.inited} is equal to @p 0:
 *    1. Return @p{EINVAL}.
 * 2. Set @p dev to the address of @p{self->state.info}.
 * 3. Execute the assembly code
 *    @p{outw(dev->pci_device.resources[PCI_RESOURCE_BAR0].addr +}
 *    @p{VIRTIO_PCI_QUEUE_NOTIFY, (uint16_t) VIRTIO_NETWORK_TX_VIRTQUEUE)}.
 * 4. Return @p{EOK}.
 *
 * @calls
 * None.
 */
int32_t flush_send(VIRTIO_NET_DEV *self)
{
    if (self->state.info.inited == 0) {
        return EINVAL; //FIXME
    }

    virtio_network_device_t *dev = &self->state.info;

    outw(dev->pci_device.resources[PCI_RESOURCE_BAR0].addr + VIRTIO_PCI_QUEUE_NOTIFY, (uint16_t) VIRTIO_NETWORK_TX_VIRTQUEUE);
    return EOK;
}


/*
 * PCI part
 */

/**
 * @funcname init_device
 *
 * @description
 * Initializes the device (PCI part): finds it, resets it, sets up its
 * virtqueues and receive buffers, negotiates the MAC feature (required), and
 * allocates the send buffers.
 *
 * @params
 * @table
 * @row{state, VIRTIO_NET_DEV_state *, [in,out] The component's state.}
 * @endtable
 *
 * @return TRUE on success, FALSE otherwise.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{dev, virtio_network_device_t *, The device}
 * @row{features, uint32_t, The device's features}
 * @row{recognized_features, uint32_t, The features used}
 * @endtable
 *
 * @hlr
 *
 * @llr
 *
 * @design
 * 1. Set @p dev to the address of @p{state->info}.
 * 2. Call @p pci_get_dev_by_bdf() with the arguments @p{state->pci_bus},
 *    @p{state->pci_dev}, @p{state->pci_fn} and the address of
 *    @p{dev->pci_device}.
 * 3. If @p{dev->pci_device.vendor_id} is equal to @p{0xFFFFU}:
 *    1. Evaluate @p{PRINTF("have not found virtio device\n")}.
 *    2. Return @p{FALSE}.
 * 4. Keep only the bits @p{~0xFU} of
 *    @p{dev->pci_device.resources[PCI_RESOURCE_BAR0].addr}.
 * 5. Execute the assembly code
 *    @p{outb(dev->pci_device.resources[PCI_RESOURCE_BAR0].addr +}
 *    @p{VIRTIO_PCI_STATUS, 0x0)}.
 * 6. Call @p set_status_bit() with the arguments the address of
 *    @p{dev->pci_device} and @p{VIRTIO_CONFIG_S_ACKNOWLEDGE}.
 * 7. Call @p set_status_bit() with the arguments the address of
 *    @p{dev->pci_device} and @p{VIRTIO_CONFIG_S_DRIVER}.
 * 8. If @p{setup_virtqueue(dev, VIRTIO_NETWORK_RX_VIRTQUEUE, &dev->rx_vq)} is
 *    false or
 *    @p{setup_virtqueue(dev, VIRTIO_NETWORK_TX_VIRTQUEUE, &dev->tx_vq)} is
 *    false:
 *    1. Return @p{FALSE}.
 * 9. Call @p setup_receive_buffers() with the argument @p dev.
 * 10. Set @p features to
 *     @p{inl(dev->pci_device.resources[PCI_RESOURCE_BAR0].addr +}
 *     @p{VIRTIO_PCI_HOST_FEATURES)}.
 * 11. Set @p recognized_features to @p 0.
 * 12. If @p{(features & (1U << VIRTIO_NET_F_MAC))} is not equal to @p{0U}:
 *     1. Call @p read_mac_address() with the argument @p dev.
 *     2. Set the bits @p{(1U << VIRTIO_NET_F_MAC)} in @p recognized_features.
 * 13. Otherwise:
 *     1. Evaluate @p{PRINTF("MAC address is not configured\n")}.
 *     2. Call @p set_status_bit() with the arguments the address of
 *        @p{dev->pci_device} and @p{VIRTIO_CONFIG_S_FAILED}.
 *     3. Return @p{FALSE}.
 * 14. Execute the assembly code
 *     @p{outl(dev->pci_device.resources[PCI_RESOURCE_BAR0].addr +}
 *     @p{VIRTIO_PCI_GUEST_FEATURES, recognized_features)}.
 * 15. Call @p set_status_bit() with the arguments the address of
 *     @p{dev->pci_device} and @p{VIRTIO_CONFIG_S_DRIVER_OK}.
 * 16. Call @p smalloc() with the argument
 *     @p{sizeof(*dev->send_buffers) * dev->tx_vq.vring.num}, and store the
 *     result in @p{dev->send_buffers}.
 * 17. Return @p{TRUE}.
 *
 * @calls
 * - pci_get_dev_by_bdf()
 * - inl()
 * - printf()
 * - set_status_bit()
 * - setup_virtqueue()
 * - setup_receive_buffers()
 * - read_mac_address()
 * - smalloc()
 */
static pok_bool_t init_device(VIRTIO_NET_DEV_state *state)
{
    virtio_network_device_t *dev = &state->info;

    pci_get_dev_by_bdf(state->pci_bus,
            state->pci_dev,
            state->pci_fn,
            &dev->pci_device);
    if (dev->pci_device.vendor_id == 0xFFFFU) {
        PRINTF("have not found virtio device\n");
        return FALSE;
    }

    dev->pci_device.resources[PCI_RESOURCE_BAR0].addr &= ~0xFU;

    //subsystem = pci_read_reg(dev, PCI_REG_SUBSYSTEM) >> 16;
    //if (subsystem != VIRTIO_ID_NET)
    //    printf("WARNING: wrong subsystem in virtio net device");


    // 1. Reset the device
    outb(dev->pci_device.resources[PCI_RESOURCE_BAR0].addr + VIRTIO_PCI_STATUS, 0x0);

    // 2. ACK status bit
    set_status_bit(&dev->pci_device, VIRTIO_CONFIG_S_ACKNOWLEDGE);

    // 3. DRIVER status bit
    set_status_bit(&dev->pci_device, VIRTIO_CONFIG_S_DRIVER);

    // 4. Device-specific setup
    if (!setup_virtqueue(dev, VIRTIO_NETWORK_RX_VIRTQUEUE, &dev->rx_vq)
        || !setup_virtqueue(dev, VIRTIO_NETWORK_TX_VIRTQUEUE, &dev->tx_vq)) {
        return FALSE;
    }

    setup_receive_buffers(dev);

    //pok_bsp_irq_register(virtio_network_device.pci_device.irq_line, virtio_interrupt_handler);

    // 5. Device feature bits

    uint32_t features = inl(dev->pci_device.resources[PCI_RESOURCE_BAR0].addr + VIRTIO_PCI_HOST_FEATURES);
    uint32_t recognized_features = 0;

    if ((features & (1U << VIRTIO_NET_F_MAC)) != 0U) {
        read_mac_address(dev);
        recognized_features |= (1U << VIRTIO_NET_F_MAC);
    } else {
        PRINTF("MAC address is not configured\n");
        set_status_bit(&dev->pci_device, VIRTIO_CONFIG_S_FAILED);
        return FALSE;
    }

    outl(dev->pci_device.resources[PCI_RESOURCE_BAR0].addr + VIRTIO_PCI_GUEST_FEATURES, recognized_features);

    // 6. DRIVER_OK status bit
    set_status_bit(&dev->pci_device, VIRTIO_CONFIG_S_DRIVER_OK);

    // 7. send buffers allocation
    dev->send_buffers = smalloc(sizeof(*dev->send_buffers) * dev->tx_vq.vring.num);

    return TRUE;
}

/**
 * @funcname virtio_receive_activity
 *
 * @description
 * The activity of the component: handles the received frames, if the device is
 * initialized.
 *
 * @params
 * @table
 * @row{self, VIRTIO_NET_DEV *, [in,out] The component.}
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
 * 1. If @p{self->state.info.inited} is not equal to @p 0:
 *    1. Call @p reclaim_receive_buffers() with the argument @p self.
 *
 * @calls
 * - reclaim_receive_buffers()
 */
void virtio_receive_activity(VIRTIO_NET_DEV *self)
{
    if (self->state.info.inited != 0) {
        reclaim_receive_buffers(self);
    }
}

/*
 * init
 */
/**
 * @funcname virtio_init
 *
 * @description
 * The init function of the component: initializes the device.
 *
 * @params
 * @table
 * @row{self, VIRTIO_NET_DEV *, [in,out] The component.}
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
 * 1. If @p{init_device(&self->state)} is true:
 *    1. Set @p{self->state.info.inited} to @p 1.
 *
 * @calls
 * - init_device()
 */
void virtio_init(VIRTIO_NET_DEV *self)
{
    if (init_device(&self->state)) {
        self->state.info.inited = 1;
    }
}
