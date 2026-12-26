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
 * Modified by Kirill Brazhnikov, 2026-10-31: built-in integer types in
 * the generated code are replaced with the fixed-width types from
 * <stdint.h>.
 *
 * Modified by Kirill Brazhnikov, 2026-11-04: MISRA C:2025: the header
 * guard isn't a reserved identifier; the parameters of the prototypes are
 * named; __<component>_init__() and __<component>_activity__() are
 * declared.
 *
 * Modified by Kirill Brazhnikov, 2026-11-12: Doxygen comments for the file,
 * its types and their members (the descriptions are in the component's
 * configuration: description and state_doc); the function declarations are
 * hidden from Doxygen (\cond).
 *
 * Modified by Kirill Brazhnikov, 2026-11-14: the Doxygen comment of the file is
 * removed (header files are not documented).
 *
 * Modified by Kirill Brazhnikov, 2026-12-05: the names in @typename are
 * written without backticks; the function declarations are hidden from
 * Doxygen by the prototypes commands.
 *
 * Modified by Kirill Brazhnikov, 2026-12-12: the functions of the components
 * return int32_t, EOK or an error number of <errno.h>, instead of ret_e.
 *
 * Modified by Kirill Brazhnikov, 2026-12-24: a component without a state, in
 * ports or out ports has no member for them, as C17 has no empty structure.
 *
 * Modified by Kirill Brazhnikov, 2026-12-26: this file is a source now. It was
 * generated from config.yaml and misc/templates/component.h.tpl, which are
 * removed, and was called VIRTIO_NET_DEV_gen.h. The layout is that of the other
 * files, and the parameters have names of their own (they were arg1, arg2,
 * ...).
 */

#ifndef VIRTIO_NET_DEV_H
#define VIRTIO_NET_DEV_H

#include <interfaces/preallocated_sender.h>
#include <interfaces/message_handler.h>

#include "virtio_network_device.h"

/**
 * @typename VIRTIO_NET_DEV_state
 *
 * @description
 * The state of an instance of the VIRTIO_NET_DEV component.
 */
typedef struct {
    uint8_t pci_bus; /**< The PCI bus of the card. */
    uint8_t pci_dev; /**< The PCI device of the card. */
    uint8_t pci_fn; /**< The PCI function of the card. */
    /** The state of the device (set by virtio_init(), not by the glue code). */
    virtio_network_device_t info;
} VIRTIO_NET_DEV_state;

/**
 * @typename VIRTIO_NET_DEV
 *
 * @description
 * An instance of the VIRTIO_NET_DEV component: its state and its ports. The
 * driver of a virtio network card: it sends the frames it is given (portA) and
 * passes the frames it receives on (portB).
 */
typedef struct {
    VIRTIO_NET_DEV_state state; /**< The state of the instance. */
    struct {
        struct {
            preallocated_sender ops;
        } portA;
    } in;
    /**< The in ports, each with the operations of its interface that the
     * component implements: portA (preallocated_sender). */
    struct {
        struct {
            message_handler *ops;
            self_t *owner;
        } portB;
    } out;
    /**< The out ports, each with the operations of the component it is
     * connected to and that component (owner): portB (message_handler). */
} VIRTIO_NET_DEV;

/** @prototypes */
int32_t send_frame(VIRTIO_NET_DEV *self, char *buffer, size_t size,
    size_t max_back_step);
int32_t flush_send(VIRTIO_NET_DEV *self);

int32_t VIRTIO_NET_DEV_call_portB_handle(VIRTIO_NET_DEV *self, const char *msg,
    size_t size);

void virtio_init(VIRTIO_NET_DEV *self);
void virtio_receive_activity(VIRTIO_NET_DEV *self);

/*
 * MISRA C:2025 Rule 5.10 deviation: the glue code of a partition calls the
 * component's init and activity functions by these names.
 */
void __VIRTIO_NET_DEV_init__(VIRTIO_NET_DEV *self);
void __VIRTIO_NET_DEV_activity__(VIRTIO_NET_DEV *self);
/** @endprototypes */

#endif /* VIRTIO_NET_DEV_H */
