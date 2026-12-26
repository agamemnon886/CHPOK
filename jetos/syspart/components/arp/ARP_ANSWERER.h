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
 * removed, and was called ARP_ANSWERER_gen.h. The layout is that of the other
 * files, and the parameters have names of their own (they were arg1, arg2,
 * ...).
 */

#ifndef ARP_ANSWERER_H
#define ARP_ANSWERER_H

#include <interfaces/message_handler.h>
#include <interfaces/ethernet_packet_sender.h>

/**
 * @macroname ARP_ANSWERER_MAX_IPS
 *
 * @description
 * The most IPv4 addresses that an ARP_ANSWERER component answers for. The
 * number is chosen freely: the examples have two.
 */
#define ARP_ANSWERER_MAX_IPS 10

/**
 * @typename ARP_ANSWERER_state
 *
 * @description
 * The state of an instance of the ARP_ANSWERER component.
 */
typedef struct {
    /** The IPv4 addresses it answers for. */
    uint32_t good_ips[ARP_ANSWERER_MAX_IPS];
    uint32_t good_ips_len; /**< The number of addresses in good_ips. */
    uint8_t src_mac[ETH_ALEN]; /**< The MAC address it answers with. */
} ARP_ANSWERER_state;

/**
 * @typename ARP_ANSWERER
 *
 * @description
 * An instance of the ARP_ANSWERER component: its state and its ports. It
 * answers the ARP requests it receives (portA) for its IPv4 addresses with its
 * MAC address (portB).
 */
typedef struct {
    ARP_ANSWERER_state state; /**< The state of the instance. */
    struct {
        struct {
            message_handler ops;
        } portA;
    } in;
    /**< The in ports, each with the operations of its interface that the
     * component implements: portA (message_handler). */
    struct {
        struct {
            ethernet_packet_sender *ops;
            self_t *owner;
        } portB;
    } out;
    /**< The out ports, each with the operations of the component it is
     * connected to and that component (owner): portB (ethernet_packet_sender).
     */
} ARP_ANSWERER;

/** @prototypes */
int32_t arp_receive(ARP_ANSWERER *self, const char *data, size_t len);

int32_t ARP_ANSWERER_call_portB_mac_send(ARP_ANSWERER *self, char *payload,
    size_t payload_size, size_t max_backstep, uint8_t *dst_mac_addr,
    ethertype_e ethertype);
int32_t ARP_ANSWERER_call_portB_flush(ARP_ANSWERER *self);

/*
 * MISRA C:2025 Rule 5.10 deviation: the glue code of a partition calls the
 * component's init and activity functions by these names.
 */
void __ARP_ANSWERER_init__(ARP_ANSWERER *self);
void __ARP_ANSWERER_activity__(ARP_ANSWERER *self);
/** @endprototypes */

#endif /* ARP_ANSWERER_H */
