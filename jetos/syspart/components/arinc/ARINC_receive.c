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
 * Modified by Kirill Brazhnikov, 2026-11-04: MISRA C:2025: braces around
 * all if/else/loop bodies; discarded results are cast to void;
 * essentially Boolean conditions.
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
 * Modified by Kirill Brazhnikov, 2026-12-26: the header of the component is
 * ARINC_RECEIVER.h (it was ARINC_RECEIVER_gen.h).
 */

/**
 * @file
 * The ARINC_RECEIVER component: messages received from the network go to
 * a user partition through an ARINC 653 queuing or sampling port.
 */

#include <arinc653/queueing.h>
#include <arinc653/sampling.h>
#include <stdio.h>

#include <port_info.h>

#include "ARINC_RECEIVER.h"

/**
 * @funcname send_msg_to_user_partition_queuing
 *
 * @description
 * Sends a message to the user partition through the queuing port (no wait).
 *
 * @params
 * @table
 * @row{self, ARINC_RECEIVER *, [in] The component.}
 * @row{payload, const char *, [in] The message.}
 * @row{length, size_t, [in] Its length.}
 * @endtable
 *
 * @return EOK, EAGAIN if the queue is full (the message is dropped), or EINVAL.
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
 * 1. Call @p SEND_QUEUING_MESSAGE() with the arguments @p{self->state.port_id},
 *    @p{(const APEX_BYTE *) payload}, @p length, @p 0 and the address of
 *    @p ret.
 * 2. If @p ret is not equal to @p{NO_ERROR}:
 *    1. If @p ret is equal to @p{NOT_AVAILABLE}:
 *       1. Call @p printf() with the arguments
 *          @p{"ARINC_RECEIVER: %%s port queue is full, drop packet\n"} and
 *          @p{self->state.port_name}.
 *       2. Return @p{EAGAIN}.
 *    2. Otherwise:
 *       1. Call @p printf() with the arguments
 *          @p{"ARINC_RECEIVER: %%s port error: %%d\n"},
 *          @p{self->state.port_name} and @p ret.
 *       2. Return @p{EINVAL}.
 * 3. Return @p{EOK}.
 *
 * @calls
 * - SEND_QUEUING_MESSAGE()
 * - printf()
 */
static int32_t send_msg_to_user_partition_queuing(ARINC_RECEIVER *self,
    const char *payload, size_t length)
{
    RETURN_CODE_TYPE ret;

    SEND_QUEUING_MESSAGE(
            self->state.port_id,
            (const APEX_BYTE *) payload,
            length,
            0,
            &ret);

    if (ret != NO_ERROR) {
        if (ret == NOT_AVAILABLE) {
            (void) printf(
                "ARINC_RECEIVER: %s port queue is full, drop packet\n",
                    self->state.port_name);
            return EAGAIN; //what should be returned???
        } else {
            (void) printf(
                "ARINC_RECEIVER: %s port error: %d\n",
                self->state.port_name, ret);
            return EINVAL;
        }
    }
    return EOK;
}

/**
 * @funcname send_msg_to_user_partition_sampling
 *
 * @description
 * Writes a message to the user partition through the sampling port.
 *
 * @params
 * @table
 * @row{self, ARINC_RECEIVER *, [in] The component.}
 * @row{payload, const char *, [in] The message.}
 * @row{length, size_t, [in] Its length.}
 * @endtable
 *
 * @return EOK or EINVAL.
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
 * 1. Call @p WRITE_SAMPLING_MESSAGE() with the arguments
 *    @p{self->state.port_id}, @p{(const APEX_BYTE *) payload}, @p length and
 *    the address of @p ret.
 * 2. If @p ret is not equal to @p{NO_ERROR}:
 *    1. Call @p printf() with the arguments
 *       @p{"ARINC_RECEIVER: %%s port error: %%d\n"},
 *       @p{self->state.port_name} and @p ret.
 *    2. Return @p{EINVAL}.
 * 3. Return @p{EOK}.
 *
 * @calls
 * - WRITE_SAMPLING_MESSAGE()
 * - printf()
 */
static int32_t send_msg_to_user_partition_sampling(ARINC_RECEIVER *self,
    const char *payload, size_t length)
{
    RETURN_CODE_TYPE ret;

    WRITE_SAMPLING_MESSAGE(
            self->state.port_id,
            (const APEX_BYTE *) payload,
            length,
            &ret);

    if (ret != NO_ERROR) {
        (void) printf("ARINC_RECEIVER: %s port error: %d\n",
                      self->state.port_name, ret);
        return EINVAL;
    }
    return EOK;

}

/**
 * @funcname arinc_receiver_init
 *
 * @description
 * The init function of the component: creates its queuing or sampling port.
 *
 * @params
 * @table
 * @row{self, ARINC_RECEIVER *, [in,out] The component.}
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
 *
 * @calls
 * - CREATE_QUEUING_PORT()
 * - CREATE_SAMPLING_PORT()
 */
void arinc_receiver_init(ARINC_RECEIVER *self)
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
}

/**
 * @funcname arinc_receive_message
 *
 * @description
 * The handle operation of the component's in port: passes a message to the user
 * partition.
 *
 * @params
 * @table
 * @row{self, ARINC_RECEIVER *, [in] The component.}
 * @row{payload, const char *, [in] The message.}
 * @row{payload_size, size_t, [in] Its length.}
 * @endtable
 *
 * @return The result of the send (EOK on success).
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
 * 1. If @p{self->state.is_queuing_port} is not equal to @p 0:
 *    1. Call @p send_msg_to_user_partition_queuing() with the arguments
 *       @p self, @p payload and @p payload_size, and return its result.
 * 2. Otherwise:
 *    1. Call @p send_msg_to_user_partition_sampling() with the arguments
 *       @p self, @p payload and @p payload_size, and return its result.
 *
 * @calls
 * - send_msg_to_user_partition_queuing()
 * - send_msg_to_user_partition_sampling()
 */
int32_t arinc_receive_message(ARINC_RECEIVER *self, const char *payload,
    size_t payload_size)
{
    //printf("ARINC_RECEIVER: %s got message\n", self->state.tmp_name);
    if (self->state.is_queuing_port != 0) {
        return send_msg_to_user_partition_queuing(self, payload, payload_size);
    } else {
        return send_msg_to_user_partition_sampling(self, payload, payload_size);
    }
}
