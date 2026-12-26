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
 * removed, and was called ARINC_SENDER_gen.h. The layout is that of the other
 * files, and the parameters have names of their own (they were arg1, arg2,
 * ...).
 */

#ifndef ARINC_SENDER_H
#define ARINC_SENDER_H

#include <arinc653/queueing.h>
#include <arinc653/sampling.h>
#include <port_info.h>
#include <interfaces/preallocated_sender.h>

/**
 * @typename ARINC_SENDER_state
 *
 * @description
 * The state of an instance of the ARINC_SENDER component.
 */
typedef struct {
    NAME_TYPE port_name; /**< The name of the ARINC 653 port. */
    /**
     * The direction of the port (DESTINATION: the partition receives on it).
     */
    PORT_DIRECTION_TYPE port_direction;
    /** The room before a message for the headers (max_backstep). */
    uint32_t overhead;
    /** The maximum size of a message of the port. */
    MESSAGE_SIZE_TYPE port_max_message_size;
    /** Non-zero for a queuing port, zero for a sampling port. */
    int32_t is_queuing_port;
    /** The capacity of a queuing port, in messages. */
    MESSAGE_RANGE_TYPE q_port_max_nb_messages;
    /** The identifier of the port (set by arinc_sender_init()). */
    APEX_INTEGER port_id;
    /**
     * The buffer of a message, with its room for the headers (set by
     * arinc_sender_init()).
     */
    sys_port_data_t *port_buffer;
} ARINC_SENDER_state;

/**
 * @typename ARINC_SENDER
 *
 * @description
 * An instance of the ARINC_SENDER component: its state and its ports. It reads
 * the messages of an ARINC 653 port of the partition (queuing or sampling) in
 * its activity and sends them on (portA), with room before each for the headers
 * of the components below.
 */
typedef struct {
    ARINC_SENDER_state state; /**< The state of the instance. */
    struct {
        struct {
            preallocated_sender *ops;
            self_t *owner;
        } portA;
    } out;
    /**< The out ports, each with the operations of the component it is
     * connected to and that component (owner): portA (preallocated_sender). */
} ARINC_SENDER;

/** @prototypes */
int32_t ARINC_SENDER_call_portA_send(ARINC_SENDER *self, char *payload,
    size_t size, size_t max_backstep);
int32_t ARINC_SENDER_call_portA_flush(ARINC_SENDER *self);

void arinc_sender_init(ARINC_SENDER *self);
void arinc_sender_activity(ARINC_SENDER *self);

/*
 * MISRA C:2025 Rule 5.10 deviation: the glue code of a partition calls the
 * component's init and activity functions by these names.
 */
void __ARINC_SENDER_init__(ARINC_SENDER *self);
void __ARINC_SENDER_activity__(ARINC_SENDER *self);
/** @endprototypes */

#endif /* ARINC_SENDER_H */
