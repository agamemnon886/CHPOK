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
 * removed, and was called ARINC_RECEIVER_gen.h. The layout is that of the other
 * files, and the parameters have names of their own (they were arg1, arg2,
 * ...).
 */

#ifndef ARINC_RECEIVER_H
#define ARINC_RECEIVER_H

#include <arinc653/queueing.h>
#include <arinc653/sampling.h>
#include <port_info.h>
#include <interfaces/message_handler.h>

/**
 * @typename ARINC_RECEIVER_state
 *
 * @description
 * The state of an instance of the ARINC_RECEIVER component.
 */
typedef struct {
    NAME_TYPE port_name; /**< The name of the ARINC 653 port. */
    /** The direction of the port (SOURCE: the partition sends on it). */
    PORT_DIRECTION_TYPE port_direction;
    /** The maximum size of a message of the port. */
    MESSAGE_SIZE_TYPE port_max_message_size;
    /** Non-zero for a queuing port, zero for a sampling port. */
    int32_t is_queuing_port;
    /** The capacity of a queuing port, in messages. */
    MESSAGE_RANGE_TYPE q_port_max_nb_messages;
    /** The identifier of the port (set by arinc_receiver_init()). */
    APEX_INTEGER port_id;
} ARINC_RECEIVER_state;

/**
 * @typename ARINC_RECEIVER
 *
 * @description
 * An instance of the ARINC_RECEIVER component: its state and its ports. It
 * writes the messages it receives (portA) to an ARINC 653 port of the partition
 * (queuing or sampling).
 */
typedef struct {
    ARINC_RECEIVER_state state; /**< The state of the instance. */
    struct {
        struct {
            message_handler ops;
        } portA;
    } in;
    /**< The in ports, each with the operations of its interface that the
     * component implements: portA (message_handler). */
} ARINC_RECEIVER;

/** @prototypes */
int32_t arinc_receive_message(ARINC_RECEIVER *self, const char *payload,
    size_t payload_size);

void arinc_receiver_init(ARINC_RECEIVER *self);

/*
 * MISRA C:2025 Rule 5.10 deviation: the glue code of a partition calls the
 * component's init and activity functions by these names.
 */
void __ARINC_RECEIVER_init__(ARINC_RECEIVER *self);
void __ARINC_RECEIVER_activity__(ARINC_RECEIVER *self);
/** @endprototypes */

#endif /* ARINC_RECEIVER_H */
