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
 * essentially Boolean conditions; operands of mixed precedence are
 * parenthesized.
 *
 * Modified by Kirill Brazhnikov, 2026-11-08: Doxygen headers for the file
 * and its functions.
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
 * Modified by Kirill Brazhnikov, 2026-12-24: the types of the casts of the
 * error codes are written with the keyword signed.
 *
 * Modified by Kirill Brazhnikov, 2026-12-26: the header of the component is
 * ARINC_SENDER.h (it was ARINC_SENDER_gen.h).
 */

/**
 * @file
 * The ARINC_SENDER component: messages of a user partition, received
 * through an ARINC 653 queuing or sampling port, are sent to the network.
 */
#include <arinc653/queueing.h>
#include <arinc653/sampling.h>
#include <stdio.h>

#include <port_info.h>

#include <smalloc.h>

#include "ARINC_SENDER.h"

/**
 * @funcname receive_msg_queuing
 *
 * @description
 * Receives a message of the user partition from the queuing port (no wait),
 * after the space reserved for the headers in the port buffer.
 *
 * @params
 * @table
 * @row{self, ARINC_SENDER *, [in] The component.}
 * @endtable
 *
 * @return 0 if a message was received, -1 otherwise.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{dst_place, sys_port_data_t *, The port buffer}
 * @row{ret, RETURN_CODE_TYPE, The result of the ARINC 653 service}
 * @endtable
 *
 * @hlr
 *
 * @llr
 *
 * @design
 * 1. Set @p dst_place to @p{self->state.port_buffer}.
 * 2. Call @p RECEIVE_QUEUING_MESSAGE() with the arguments
 *    @p{self->state.port_id}, @p 0,
 *    @p{(MESSAGE_ADDR_TYPE ) (dst_place->data + self->state.overhead)}, the
 *    address of @p{dst_place->message_size} and the address of @p ret.
 * 3. If @p ret is not equal to @p{NO_ERROR}:
 *    1. If @p ret is not equal to @p{NOT_AVAILABLE}:
 *       1. Call @p printf() with the arguments
 *          @p{"ARINC_SENDER: %%s port error: %%d\n"},
 *          @p{self->state.port_name} and @p{(signed int) ret}.
 *    2. Return @p -1.
 * 4. Return @p 0.
 *
 * @calls
 * - RECEIVE_QUEUING_MESSAGE()
 * - printf()
 */
static int32_t receive_msg_queuing(ARINC_SENDER *self)
{
    sys_port_data_t *dst_place = self->state.port_buffer;

    RETURN_CODE_TYPE ret;
    RECEIVE_QUEUING_MESSAGE(
            self->state.port_id,
            0,
            (MESSAGE_ADDR_TYPE ) (dst_place->data + self->state.overhead),
            &dst_place->message_size,
            &ret
            );

    if (ret != NO_ERROR) {
        if (ret != NOT_AVAILABLE) {
            (void) printf(
                "ARINC_SENDER: %s port error: %d\n",
                self->state.port_name, (signed int) ret);
        }
        return -1;
    }
    return 0;
}

/**
 * @funcname receive_msg_samping
 *
 * @description
 * Reads a new message of the user partition from the sampling port, after the
 * space reserved for the headers in the port buffer.
 *
 * @params
 * @table
 * @row{self, ARINC_SENDER *, [in] The component.}
 * @endtable
 *
 * @return 0 if a new message was read, -1 otherwise.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{dst_place, sys_port_data_t *, The port buffer}
 * @row{ret, RETURN_CODE_TYPE, The result of the ARINC 653 service}
 * @endtable
 *
 * @hlr
 *
 * @llr
 *
 * @design
 * 1. Set @p dst_place to @p{self->state.port_buffer}.
 * 2. If @p{SYS_SAMPLING_PORT_CHECK_IS_NEW_DATA(self->state.port_id)} is false:
 *    1. Return @p -1.
 * 3. Call @p READ_SAMPLING_MESSAGE() with the arguments
 *    @p{self->state.port_id},
 *    @p{(MESSAGE_ADDR_TYPE ) (dst_place->data + self->state.overhead)}, the
 *    address of @p{dst_place->message_size}, @p NULL and the address of @p ret.
 * 4. If @p ret is not equal to @p{NO_ERROR}:
 *    1. If @p ret is not equal to @p{NOT_AVAILABLE}:
 *       1. Call @p printf() with the arguments
 *          @p{"ARINC_SENDER: %%s port error: %%d\n"},
 *          @p{self->state.port_name} and @p{(signed int) ret}.
 *    2. Return @p -1.
 * 5. Return @p 0.
 *
 * @calls
 * - SYS_SAMPLING_PORT_CHECK_IS_NEW_DATA()
 * - READ_SAMPLING_MESSAGE()
 * - printf()
 */
static int32_t receive_msg_samping(ARINC_SENDER *self)
{
    RETURN_CODE_TYPE ret;
    sys_port_data_t *dst_place = self->state.port_buffer;

    if (!SYS_SAMPLING_PORT_CHECK_IS_NEW_DATA(self->state.port_id)) {
        return -1;
    }

    READ_SAMPLING_MESSAGE(
            self->state.port_id,
            (MESSAGE_ADDR_TYPE ) (dst_place->data + self->state.overhead),
            &dst_place->message_size,
            NULL,
            &ret
            );

    if (ret != NO_ERROR) {
        if (ret != NOT_AVAILABLE) {
            (void) printf(
                "ARINC_SENDER: %s port error: %d\n",
                self->state.port_name, (signed int) ret);
        }
        return -1;
    }

    return 0;
}

/**
 * @funcname arinc_sender_activity
 *
 * @description
 * The activity of the component: receives a message of the user partition and
 * sends it through the out port, then flushes it.
 *
 * @params
 * @table
 * @row{self, ARINC_SENDER *, [in] The component.}
 * @endtable
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{dst_place, sys_port_data_t *, The port buffer}
 * @row{receive_error, int32_t, Whether no message was received}
 * @row{res, int32_t, The result of the send}
 * @endtable
 *
 * @hlr
 *
 * @llr
 *
 * @design
 * 1. If @p{self->state.is_queuing_port} is not equal to @p 0:
 *    1. Call @p receive_msg_queuing() with the argument @p self, and store the
 *       result in @p receive_error.
 * 2. Otherwise:
 *    1. Call @p receive_msg_samping() with the argument @p self, and store the
 *       result in @p receive_error.
 * 3. If @p receive_error is not equal to @p 0:
 *    1. Return.
 * 4. Set @p dst_place to @p{self->state.port_buffer}.
 * 5. Call @p ARINC_SENDER_call_portA_send() with the arguments @p self,
 *    @p{dst_place->data + self->state.overhead}, @p{dst_place->message_size}
 *    and @p{self->state.overhead}, and store the result in @p res.
 * 6. If @p res is not equal to @p{EOK}:
 *    1. Call @p printf() with the argument
 *       @p{"ARINC_SENDER: Error in send_udp\n"}.
 * 7. Call @p ARINC_SENDER_call_portA_flush() with the argument @p self.
 *
 * @calls
 * - receive_msg_queuing()
 * - receive_msg_samping()
 * - ARINC_SENDER_call_portA_send()
 * - printf()
 * - ARINC_SENDER_call_portA_flush()
 */
void arinc_sender_activity(ARINC_SENDER *self)
{
    int32_t receive_error;
    if (self->state.is_queuing_port != 0) {
        receive_error = receive_msg_queuing(self);
    } else {
        receive_error = receive_msg_samping(self);
    }

    if (receive_error != 0) {
        return;
    }

    sys_port_data_t *dst_place = self->state.port_buffer;
    int32_t res = ARINC_SENDER_call_portA_send(self,
            dst_place->data + self->state.overhead,
            dst_place->message_size,
            self->state.overhead
            );

    if (res != EOK) {
        (void) printf("ARINC_SENDER: Error in send_udp\n");
    }

    (void) ARINC_SENDER_call_portA_flush(self);
}

/**
 * @funcname arinc_sender_init
 *
 * @description
 * The init function of the component: creates its queuing or sampling port and
 * allocates its port buffer (with room for the headers).
 *
 * @params
 * @table
 * @row{self, ARINC_SENDER *, [in,out] The component.}
 * @endtable
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{ret, RETURN_CODE_TYPE, The result of the ARINC 653 service}
 * @endtable
 *
 * @hlr
 *
 * @llr
 *
 * @design
 * 1. If @p{self->state.is_queuing_port} is not equal to @p 0:
 *    1. Call @p CREATE_QUEUING_PORT() with the arguments
 *       @p{self->state.port_name}, @p{self->state.port_max_message_size},
 *       @p{self->state.q_port_max_nb_messages}, @p{self->state.port_direction},
 *       @p{FIFO}, the address of @p{self->state.port_id} and the address of
 *       @p ret.
 * 2. Otherwise:
 *    1. Call @p CREATE_SAMPLING_PORT() with the arguments
 *       @p{self->state.port_name}, @p{self->state.port_max_message_size},
 *       @p{self->state.port_direction}, @p 0, the address of
 *       @p{self->state.port_id} and the address of @p ret.
 * 3. If @p ret is not equal to @p{NO_ERROR}:
 *    1. Call @p printf() with the arguments
 *       @p{"ARINC_SENDER: error %%d during creation %%s port\n"}, @p ret and
 *       @p{self->state.port_name}.
 *    2. Return.
 * 4. Call @p printf() with the arguments
 *    @p{"ARINC_SENDER: successfuly create %%s port\n"}
 *    and @p{self->state.port_name}.
 * 5. Call @p smalloc() with the argument
 *    @p{sizeof(*self->state.port_buffer) + self->state.overhead + (size_t)}
 *    @p{self->state.port_max_message_size}, and store the result in
 *    @p{self->state.port_buffer}.
 *
 * @calls
 * - CREATE_QUEUING_PORT()
 * - CREATE_SAMPLING_PORT()
 * - printf()
 * - smalloc()
 */
void arinc_sender_init(ARINC_SENDER *self)
{
    RETURN_CODE_TYPE ret;
    if (self->state.is_queuing_port != 0) {
        CREATE_QUEUING_PORT(
                self->state.port_name,
                self->state.port_max_message_size,
                self->state.q_port_max_nb_messages,
                self->state.port_direction,
                FIFO,
                &self->state.port_id,
                &ret);
    } else {
        CREATE_SAMPLING_PORT(
                self->state.port_name,
                self->state.port_max_message_size,
                self->state.port_direction,
                0, //in future should be any positive number
                &self->state.port_id,
                &ret);
    }

    if (ret != NO_ERROR) {
        (void) printf(
            "ARINC_SENDER: error %d during creation %s port\n", ret,
                self->state.port_name);
        return;
    }

    (void) printf("ARINC_SENDER: successfuly create %s port\n",
                  self->state.port_name);

    self->state.port_buffer = smalloc(
            sizeof(*self->state.port_buffer) +
            self->state.overhead +
            (size_t) self->state.port_max_message_size);
}
