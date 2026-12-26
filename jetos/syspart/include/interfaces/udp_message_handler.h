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
 * Modified by Kirill Brazhnikov, 2026-11-04: MISRA C:2025: the header
 * guard isn't a reserved identifier; the parameters of the operations are
 * named.
 *
 * Modified by Kirill Brazhnikov, 2026-11-12: Doxygen comments for the file,
 * its type and the type's members (the descriptions are in the interface's
 * configuration: description).
 *
 * Modified by Kirill Brazhnikov, 2026-11-14: the Doxygen comment of the file is
 * removed (header files are not documented).
 *
 * Modified by Kirill Brazhnikov, 2026-12-05: the names in @typename are
 * written without backticks.
 *
 * Modified by Kirill Brazhnikov, 2026-12-12: the functions of the components
 * return int32_t, EOK or an error number of <errno.h>, instead of ret_e.
 *
 * Modified by Kirill Brazhnikov, 2026-12-26: this file is a source now. It was
 * generated from network.yaml and misc/templates/interfaces.h.tpl, which are
 * removed, and was called udp_message_handler_gen.h. The layout is that of the
 * other files, and the parameters have names of their own (they were arg1,
 * arg2, ...).
 */

#ifndef INTERFACES_UDP_MESSAGE_HANDLER_H
#define INTERFACES_UDP_MESSAGE_HANDLER_H

#include <lib/common.h>
#include <ret_type.h>

/**
 * @typename udp_message_handler_udp_message_handle_fn_t
 *
 * @description
 * The function udp_message_handle of the udp_message_handler interface.
 * Processes the payload of a UDP datagram: @p self is the component, @p udp_msg
 * the payload, @p size its size, @p dst_ip the destination IPv4 address and
 * @p dst_udp_port the destination UDP port. Returns EOK or an error.
 */
typedef int32_t (*udp_message_handler_udp_message_handle_fn_t)(self_t *self,
    const char *udp_msg, size_t size, uint32_t dst_ip, uint16_t dst_udp_port);

/**
 * @typename udp_message_handler
 *
 * @description
 * The operations of a port of the udp_message_handler interface: those of the
 * component that implements it. Receives the payload of a UDP datagram for
 * processing.
 */
typedef struct {
    /**
     * Processes the payload of a UDP datagram: @p self is the component,
     * @p udp_msg the payload, @p size its size, @p dst_ip the destination IPv4
     * address and @p dst_udp_port the destination UDP port. Returns EOK or an
     * error.
     */
    udp_message_handler_udp_message_handle_fn_t udp_message_handle;
} udp_message_handler;

#endif /* INTERFACES_UDP_MESSAGE_HANDLER_H */
