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
 * Modified by Kirill Brazhnikov, 2026-10-31: sampling message validity
 * is computed without overflow, so any positive refresh period works.
 *
 * Modified by Kirill Brazhnikov, 2026-10-31: the sampling read syscall
 * checks the validity pointer (it checked the length pointer twice).
 *
 * Modified by Kirill Brazhnikov, 2026-11-02: MISRA C:2025: __user/__kuser
 * are renamed JET_USER/JET_KUSER; braces around all if/else/loop bodies;
 * essentially Boolean conditions; U suffixes for unsigned constants;
 * discarded results are cast to void.
 *
 * Modified by Kirill Brazhnikov, 2026-11-03: MISRA C:2025: port IDs equal to
 * the number of ports are rejected (they were used as an index one past the end
 * of the port array); operands of mixed precedence are parenthesized;
 * deviations are documented where a guideline can't be followed. Long lines are
 * wrapped at 80 columns. pok_port_queuing_create() rejects a queuing discipline
 * other than FIFO or priority.
 *
 * Modified by Kirill Brazhnikov, 2026-11-08: Doxygen headers for the file
 * and its functions.
 *
 * Modified by Kirill Brazhnikov, 2026-11-14: the enum types are named with _e:
 * pok_queuing_discipline_e (was pok_queuing_discipline_t), pok_ret_e (was
 * pok_ret_t).
 *
 * Modified by Kirill Brazhnikov, 2026-11-16: high and low level requirements of
 * the functions, traced to the system requirements (docs/SRQs), and the steps
 * of their design linked to the LLRs.
 *
 * Modified by Kirill Brazhnikov, 2026-11-17: low level requirements of one
 * behaviour each; code that compiles to nothing (assertions, (void) x;,
 * empty branches) is left out of the design; requirements with more than one
 * "shall" are split into requirements of one "shall" each, and the high level
 * requirements trace to the system requirements split in the same way.
 *
 * Modified by Kirill Brazhnikov, 2026-11-19: the requirements name their
 * parents after Traced From: (it was Traces to:), and each HLR lists its LLRs
 * after Traces To:; the identifiers of the HLRs and LLRs start with HLRQ_ and
 * LLRQ_.
 *
 * Modified by Kirill Brazhnikov, 2026-12-02: each high level requirement
 * states one outcome that a caller sees, with every value that the function
 * returns and every error that it reports for it (yes and no answers have one
 * each); the outcomes that had no HLR have one now.
 *
 * Modified by Kirill Brazhnikov, 2026-12-05: the Doxygen comments are written
 * with the commands of misc/docs/Doxyfile.common (README.md, "Commands"):
 * code as @p, the tables as @table and @row (@params_macro and @d for
 * macros), the trace lists as @traced_from and @traces_to, the names in
 * @funcname, @typename, @macroname and @calls without backticks.
 *
 * Modified by Kirill Brazhnikov, 2026-12-12: the results of the kernel's
 * services are EOK and the error numbers of POSIX (<errno.h>) instead of the
 * POK_ERRNO_* codes, and their type is int32_t instead of pok_ret_e. A port of
 * the wrong direction gives ENOTSUP, a process that may not wait EDEADLK (both
 * were POK_ERRNO_MODE).
 *
 * Modified by Kirill Brazhnikov, 2026-12-24: one space on each side of the
 * binary operators; if and else instead of the conditional operator.
 *
 * Modified by Kirill Brazhnikov, 2026-12-26: pok_port_queuing_clear() uses
 * pok_channel_queuing_r_clear(): the messages that the source port still holds
 * follow, and a process that waits on the port gets the next message.
 *
 * Modified by Kirill Brazhnikov, 2026-12-27: a POSIX partition creates its
 * ports in NORMAL mode, too; no other process of the partition runs meanwhile.
 */

/**
 * @file
 * The ARINC 653 queuing and sampling ports of a partition: their creation,
 * send and receive (a thread waits, with a timeout, on a full or empty
 * queuing port), status, IDs and clearing. The messages go through the
 * channels of channel.c.
 */

#include <core/port.h>
#include <core/partition_arinc.h>
#include <core/thread.h>
#include "thread_internal.h"
#include <core/uaccess.h>
#include <core/sched_arinc.h>

/*
 * MISRA C:2025 Rule 11.5 deviation (this file): the jet_user_to_kernel*()
 * helpers return the kernel address of user memory as a pointer to void,
 * which is converted to the type of the object the user passed.
 */

/*
 * MISRA C:2025 Rule 15.1 deviation (this file): forward gotos to the
 * labels out and err leave a function through its common exit path, which
 * releases what the function has taken.
 */

/**
 * @funcname find_port_queuing
 *
 * @description
 * Finds a queuing port of the current partition by name (case insensitive).
 *
 * @params
 * @table
 * @row{k_name, const char * JET_KUSER, [in] The name, in kernel memory.}
 * @endtable
 *
 * @return The port, or NULL.
 *
 * @globals
 * @table
 * @row{current_partition, pok_partition_t *, The running partition}
 * @endtable
 *
 * @locals
 * @table
 * @row{kernel_name, char[30], A copy of the name}
 * @row{port_queuing, pok_port_queuing_t *, The port looked at}
 * @row{ports_queuing_end, pok_port_queuing_t *, The end of the partition's
 *   queuing ports}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_PORT_FIND_PORT_QUEUING_01}: If a queuing port of the current
 *   partition in the configuration has the name @p name, without regard to
 *   case, @p find_port_queuing() shall return the first such port.
 *   @traced_from{SRQ_JET_IPC_002, SRQ_JET_IPC_017, SRQ_JET_CFG_004}
 *   @traces_to{LLRQ_PORT_FIND_PORT_QUEUING_01, LLRQ_PORT_FIND_PORT_QUEUING_02}
 * - @hlrid{HLRQ_PORT_FIND_PORT_QUEUING_02}: If no queuing port of the current
 *   partition in the configuration has the name @p name, without regard to
 *   case, @p find_port_queuing() shall return @p NULL.
 *   @traced_from{SRQ_JET_IPC_002, SRQ_JET_IPC_017, SRQ_JET_CFG_004}
 *   @traces_to{LLRQ_PORT_FIND_PORT_QUEUING_03}
 *
 * @llr
 * - @llrid{LLRQ_PORT_FIND_PORT_QUEUING_01}: @p find_port_queuing() shall copy
 *   the @p{MAX_NAME_LENGTH} bytes at @p k_name to a kernel buffer with
 *   @p memcpy() before it compares them.
 *   @traced_from{HLRQ_PORT_FIND_PORT_QUEUING_01}
 * - @llrid{LLRQ_PORT_FIND_PORT_QUEUING_02}: If @p pok_compare_names() returns 0
 *   for @p name of one of the @p nports_queuing elements of @p ports_queuing of
 *   the partition and the buffer, @p find_port_queuing() shall return the
 *   address of the first such port.
 *   @traced_from{HLRQ_PORT_FIND_PORT_QUEUING_01}
 * - @llrid{LLRQ_PORT_FIND_PORT_QUEUING_03}: If @p pok_compare_names() returns a
 *   value other than 0 for each of them, @p find_port_queuing() shall return
 *   NULL.
 *   @traced_from{HLRQ_PORT_FIND_PORT_QUEUING_02}
 *
 * @design
 * 1. Set @p port_queuing to @p{current_partition_arinc->ports_queuing}.
 *    @llrref{LLRQ_PORT_FIND_PORT_QUEUING_02},
 *    @llrref{LLRQ_PORT_FIND_PORT_QUEUING_03}
 * 2. Set @p ports_queuing_end to
 *    @p{port_queuing + current_partition_arinc->nports_queuing}.
 *    @llrref{LLRQ_PORT_FIND_PORT_QUEUING_02},
 *    @llrref{LLRQ_PORT_FIND_PORT_QUEUING_03}
 * 3. Call @p memcpy() with the arguments @p kernel_name, @p k_name and
 *    @p{MAX_NAME_LENGTH}. @llrref{LLRQ_PORT_FIND_PORT_QUEUING_01}
 * 4. While @p port_queuing is less than @p ports_queuing_end, repeat (after
 *    each pass: increment @p port_queuing):
 *    @llrref{LLRQ_PORT_FIND_PORT_QUEUING_02},
 *    @llrref{LLRQ_PORT_FIND_PORT_QUEUING_03}
 *    1. If @p{pok_compare_names(port_queuing->name, kernel_name)} is equal to
 *       @p 0: @llrref{LLRQ_PORT_FIND_PORT_QUEUING_02}
 *       1. Return @p port_queuing.
 * 5. Return @p NULL. @llrref{LLRQ_PORT_FIND_PORT_QUEUING_03}
 *
 * @calls
 * - memcpy()
 * - pok_compare_names()
 */
static pok_port_queuing_t* find_port_queuing(const char* JET_KUSER k_name)
{
    char kernel_name[MAX_NAME_LENGTH];

    pok_port_queuing_t* port_queuing =
        current_partition_arinc->ports_queuing;

    pok_port_queuing_t* ports_queuing_end =
        port_queuing + current_partition_arinc->nports_queuing;

    (void) memcpy(kernel_name, k_name, MAX_NAME_LENGTH);

    for(; port_queuing < ports_queuing_end; port_queuing++)
    {
        if(pok_compare_names(port_queuing->name, kernel_name) == 0) {
            return port_queuing;
        }
    }

    return NULL;
}


/**
 * @funcname get_port_queuing
 *
 * @description
 * Returns a created queuing port of the current partition by its ID.
 *
 * @params
 * @table
 * @row{id, pok_port_id_t, [in] The port ID.}
 * @endtable
 *
 * @return The port, or NULL if the ID is bad or the port isn't created.
 *
 * @globals
 * @table
 * @row{current_partition, pok_partition_t *, The running partition}
 * @endtable
 *
 * @locals
 * @table
 * @row{part, pok_partition_arinc_t *, The current partition}
 * @row{port_queuing, pok_port_queuing_t *, The port}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_PORT_GET_PORT_QUEUING_01}: If @p id is the identifier of a
 *   created queuing port of the current partition, @p get_port_queuing() shall
 *   return the port.
 *   @traced_from{SRQ_JET_IPC_005, SRQ_JET_SYS_005}
 *   @traces_to{LLRQ_PORT_GET_PORT_QUEUING_02}
 * - @hlrid{HLRQ_PORT_GET_PORT_QUEUING_02}: If @p id is not the identifier of a
 *   queuing port of the current partition, or that port is not created,
 *   @p get_port_queuing() shall return @p NULL.
 *   @traced_from{SRQ_JET_IPC_005, SRQ_JET_SYS_005}
 *   @traces_to{LLRQ_PORT_GET_PORT_QUEUING_01, LLRQ_PORT_GET_PORT_QUEUING_03}
 *
 * @llr
 * - @llrid{LLRQ_PORT_GET_PORT_QUEUING_01}: If @p id is not less than
 *   @p nports_queuing of the partition, @p get_port_queuing() shall return
 *   NULL.
 *   @traced_from{HLRQ_PORT_GET_PORT_QUEUING_02}
 * - @llrid{LLRQ_PORT_GET_PORT_QUEUING_02}: If @p id is less than
 *   @p nports_queuing and @p is_created of @p{ports_queuing[id]} is true,
 *   @p get_port_queuing() shall return its address.
 *   @traced_from{HLRQ_PORT_GET_PORT_QUEUING_01}
 * - @llrid{LLRQ_PORT_GET_PORT_QUEUING_03}: If @p id is less than
 *   @p nports_queuing and @p is_created of @p{ports_queuing[id]} is false,
 *   @p get_port_queuing() shall return NULL.
 *   @traced_from{HLRQ_PORT_GET_PORT_QUEUING_02}
 *
 * @design
 * 1. Set @p part to @p{current_partition_arinc}.
 *    @llrref{LLRQ_PORT_GET_PORT_QUEUING_01},
 *    @llrref{LLRQ_PORT_GET_PORT_QUEUING_02},
 *    @llrref{LLRQ_PORT_GET_PORT_QUEUING_03}
 * 2. If @p id is greater than or equal to @p{part->nports_queuing}:
 *    @llrref{LLRQ_PORT_GET_PORT_QUEUING_01}
 *    1. Return @p NULL.
 * 3. Set @p port_queuing to the address of @p{part->ports_queuing[id]}.
 *    @llrref{LLRQ_PORT_GET_PORT_QUEUING_02},
 *    @llrref{LLRQ_PORT_GET_PORT_QUEUING_03}
 * 4. If @p{port_queuing->is_created} is true:
 *    @llrref{LLRQ_PORT_GET_PORT_QUEUING_02}
 *    1. Return @p port_queuing.
 * 5. Otherwise: @llrref{LLRQ_PORT_GET_PORT_QUEUING_03}
 *    1. Return @p NULL.
 *
 * @calls
 * None.
 */
static pok_port_queuing_t* get_port_queuing(pok_port_id_t id)
{
    pok_partition_arinc_t* part = current_partition_arinc;

    pok_port_queuing_t* port_queuing;

    // Port IDs are indexes into ports_queuing[] (0 .. nports_queuing - 1).
    if(id >= part->nports_queuing) {
        return NULL;
    }

    port_queuing = &part->ports_queuing[id];

    if (port_queuing->is_created) {
        return port_queuing;
    } else {
        return NULL;
    }
}


/**
 * @funcname port_queuing_receive
 *
 * @description
 * Receives the first message of a queuing port's channel into the buffer a
 * thread gave; the thread's wait result is EOVERFLOW if messages were
 * discarded (overflow), EOK otherwise.
 *
 * @params
 * @table
 * @row{port, pok_port_queuing_t *, [in] The port (with a message).}
 * @row{t, pok_thread_t *, [in,out] The thread.}
 * @endtable
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{message, const char *, The message}
 * @row{message_discarded, pok_bool_t, Whether messages were discarded}
 * @row{message_size, pok_message_size_t, The size of the message}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_PORT_PORT_QUEUING_RECEIVE_01}: @p port_queuing_receive() shall
 *   give a process the first message of the channel of a queuing destination
 *   port, removing it from the queue.
 *   @traced_from{SRQ_JET_IPC_009, SRQ_JET_IPC_011, SRQ_JET_IPC_021}
 *   @traces_to{LLRQ_PORT_PORT_QUEUING_RECEIVE_01}
 * - @hlrid{HLRQ_PORT_PORT_QUEUING_RECEIVE_02}: If the channel discarded
 *   messages, @p port_queuing_receive() shall set the result of the wait of the
 *   process to @p{EOVERFLOW}, which tells it that messages were lost.
 *   @traced_from{SRQ_JET_IPC_022}
 *   @traces_to{LLRQ_PORT_PORT_QUEUING_RECEIVE_02}
 * - @hlrid{HLRQ_PORT_PORT_QUEUING_RECEIVE_03}: If the channel discarded no
 *   message, @p port_queuing_receive() shall set the result of the wait of the
 *   process to @p{EOK}.
 *   @traced_from{SRQ_JET_IPC_009, SRQ_JET_IPC_011, SRQ_JET_IPC_021}
 *   @traces_to{LLRQ_PORT_PORT_QUEUING_RECEIVE_03}
 *
 * @llr
 * - @llrid{LLRQ_PORT_PORT_QUEUING_RECEIVE_01}: @p port_queuing_receive() shall
 *   call @p pok_channel_queuing_r_get_message() once with @p channel of @p port
 *   and @p{FALSE}, copy the message of the size that it gives to
 *   @p wait_buffer.dest of @p t with @p memcpy(), set @p wait_len of @p t to
 *   that size, and call @p pok_channel_queuing_r_consume_message() once with
 *   the channel.
 *   @traced_from{HLRQ_PORT_PORT_QUEUING_RECEIVE_01}
 * - @llrid{LLRQ_PORT_PORT_QUEUING_RECEIVE_02}: If
 *   @p pok_channel_queuing_r_consume_message() reports a discarded message,
 *   @p port_queuing_receive() shall set @p wait_result of @p t to
 *   @p{EOVERFLOW}.
 *   @traced_from{HLRQ_PORT_PORT_QUEUING_RECEIVE_02}
 * - @llrid{LLRQ_PORT_PORT_QUEUING_RECEIVE_03}: If
 *   @p pok_channel_queuing_r_consume_message() reports no discarded message,
 *   @p port_queuing_receive() shall set @p wait_result of @p t to
 *   @p{EOK}.
 *   @traced_from{HLRQ_PORT_PORT_QUEUING_RECEIVE_03}
 *
 * @design
 * 1. Call @p pok_channel_queuing_r_get_message() with the arguments
 *    @p{port->channel}, the address of @p message_size and @p{FALSE}, and store
 *    the result in @p message. @llrref{LLRQ_PORT_PORT_QUEUING_RECEIVE_01}
 * 2. Call @p memcpy() with the arguments @p{t->wait_buffer.dest}, @p message
 *    and @p message_size. @llrref{LLRQ_PORT_PORT_QUEUING_RECEIVE_01}
 * 3. Set @p{t->wait_len} to @p message_size.
 *    @llrref{LLRQ_PORT_PORT_QUEUING_RECEIVE_01}
 * 4. Call @p pok_channel_queuing_r_consume_message() with the arguments
 *    @p{port->channel} and the address of @p message_discarded.
 *    @llrref{LLRQ_PORT_PORT_QUEUING_RECEIVE_01}
 * 5. If @p message_discarded is true:
 *    @llrref{LLRQ_PORT_PORT_QUEUING_RECEIVE_02}
 *    1. Set @p{t->wait_result} to @p{EOVERFLOW}.
 * 6. Otherwise: @llrref{LLRQ_PORT_PORT_QUEUING_RECEIVE_03}
 *    1. Set @p{t->wait_result} to @p{EOK}.
 *
 * @calls
 * - pok_channel_queuing_r_get_message()
 * - memcpy()
 * - pok_channel_queuing_r_consume_message()
 */
void port_queuing_receive(pok_port_queuing_t* port, pok_thread_t* t)
{
    pok_message_size_t message_size;
    const char* message = pok_channel_queuing_r_get_message(
        port->channel, &message_size, FALSE);

    assert(message != NULL);

    (void) memcpy(t->wait_buffer.dest, message, message_size);
    t->wait_len = message_size;

    pok_bool_t message_discarded;
    pok_channel_queuing_r_consume_message(port->channel, &message_discarded);

    if (message_discarded) {
        t->wait_result = EOVERFLOW;
    } else {
        t->wait_result = EOK;
    }
}

/**
 * @funcname port_queuing_send
 *
 * @description
 * Sends the message a thread gave into a queuing port's channel (which has
 * room); the thread's wait result is EOK.
 *
 * @params
 * @table
 * @row{port, pok_port_queuing_t *, [in] The port.}
 * @row{t, pok_thread_t *, [in,out] The thread.}
 * @endtable
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{message, char *, The channel's room for the message}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_PORT_PORT_QUEUING_SEND_01}: @p port_queuing_send() shall put
 *   the message of a process at the end of the queue of the channel of a
 *   queuing source port, which has room, and set the result of the wait of the
 *   process to @p{EOK}.
 *   @traced_from{SRQ_JET_IPC_009, SRQ_JET_IPC_010, SRQ_JET_IPC_020}
 *   @traces_to{LLRQ_PORT_PORT_QUEUING_SEND_01}
 *
 * @llr
 * - @llrid{LLRQ_PORT_PORT_QUEUING_SEND_01}: @p port_queuing_send() shall call
 *   @p pok_channel_queuing_s_get_message() once with @p channel of @p port and
 *   @p{FALSE}, copy @p wait_len bytes of @p wait_buffer.src of @p t to the
 *   message that it gives with @p memcpy(), call
 *   @p pok_channel_queuing_s_produce_message() once with the channel and
 *   @p wait_len, and set @p wait_result of @p t to @p{EOK}.
 *   @traced_from{HLRQ_PORT_PORT_QUEUING_SEND_01}
 *
 * @design
 * 1. Call @p pok_channel_queuing_s_get_message() with the arguments
 *    @p{port->channel} and @p{FALSE}, and store the result in @p message.
 *    @llrref{LLRQ_PORT_PORT_QUEUING_SEND_01}
 * 2. Call @p memcpy() with the arguments @p message, @p{t->wait_buffer.src} and
 *    @p{t->wait_len}. @llrref{LLRQ_PORT_PORT_QUEUING_SEND_01}
 * 3. Call @p pok_channel_queuing_s_produce_message() with the arguments
 *    @p{port->channel} and @p{t->wait_len}.
 *    @llrref{LLRQ_PORT_PORT_QUEUING_SEND_01}
 * 4. Set @p{t->wait_result} to @p{EOK}.
 *    @llrref{LLRQ_PORT_PORT_QUEUING_SEND_01}
 *
 * @calls
 * - pok_channel_queuing_s_get_message()
 * - memcpy()
 * - pok_channel_queuing_s_produce_message()
 */
void port_queuing_send(pok_port_queuing_t* port, pok_thread_t* t)
{
    char* message = pok_channel_queuing_s_get_message(port->channel, FALSE);
    assert(message != NULL);

    (void) memcpy(message, t->wait_buffer.src, t->wait_len);

    pok_channel_queuing_s_produce_message(port->channel, t->wait_len);

    t->wait_result = EOK;
}

/**
 * @funcname pok_port_queuing_init
 *
 * @description
 * Initializes a queuing port at boot: no waiting thread, not created.
 *
 * @params
 * @table
 * @row{port_queuing, pok_port_queuing_t *, [out] The port.}
 * @endtable
 *
 * @globals
 * None.
 *
 * @locals
 * None.
 *
 * @hlr
 * - @hlrid{HLRQ_PORT_POK_PORT_QUEUING_INIT_01}: @p pok_port_queuing_init()
 *   shall make a queuing port one that is not created and that no process waits
 *   on.
 *   @traced_from{SRQ_JET_IPC_004}
 *   @traces_to{LLRQ_PORT_POK_PORT_QUEUING_INIT_01}
 *
 * @llr
 * - @llrid{LLRQ_PORT_POK_PORT_QUEUING_INIT_01}: @p pok_port_queuing_init()
 *   shall call @p pok_thread_wq_init() once with the address of @p waiters of
 *   @p port_queuing and set its @p is_created to @p{FALSE}.
 *   @traced_from{HLRQ_PORT_POK_PORT_QUEUING_INIT_01}
 *
 * @design
 * 1. Call @p pok_thread_wq_init() with the address of
 *    @p{port_queuing->waiters}. @llrref{LLRQ_PORT_POK_PORT_QUEUING_INIT_01}
 * 2. Set @p{port_queuing->is_created} to @p{FALSE}.
 *    @llrref{LLRQ_PORT_POK_PORT_QUEUING_INIT_01}
 *
 * @calls
 * - pok_thread_wq_init()
 */
void pok_port_queuing_init(pok_port_queuing_t* port_queuing)
{
    pok_thread_wq_init(&port_queuing->waiters);

    port_queuing->is_created = FALSE;
}


/**
 * @funcname pok_port_queuing_create
 *
 * @description
 * Creates a queuing port (CREATE_QUEUING_PORT; in NORMAL mode only in a POSIX
 * partition): the name must be a port of the configuration, with its message
 * size, number of messages and direction; the channel side is initialized. A
 * destination port gets the messages that the source port of its channel still
 * holds. No other thread of the partition runs meanwhile.
 *
 * @params
 * @table
 * @row{name, const char * JET_USER, [in] Partition address of the name.}
 * @row{message_size, pok_port_size_t, [in] The maximum message size.}
 * @row{max_nb_message, pok_port_size_t, [in] The maximum number of messages.}
 * @row{direction, pok_port_direction_t, [in] The direction.}
 * @row{discipline, pok_queuing_discipline_e, [in] FIFO or PRIORITY.}
 * @row{id, pok_port_id_t * JET_USER, [out] Partition address of the result.}
 * @endtable
 *
 * @return EOK; EFAULT for a bad address;
 *         ENOENT for an unknown name; EEXIST if
 *         created already; EINVAL if an attribute differs from the
 *         configuration; EPERM in NORMAL mode, except in a POSIX partition.
 *
 * @globals
 * @table
 * @row{current_partition, pok_partition_t *, The running partition}
 * @endtable
 *
 * @locals
 * @table
 * @row{k_id, pok_port_id_t *, Kernel address of the result}
 * @row{k_name, const char *, Kernel address of the name}
 * @row{port_queuing, pok_port_queuing_t *, The port}
 * @row{ret, int32_t, The result}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_PORT_POK_PORT_QUEUING_CREATE_01}: If the partition may read
 *   @p name and write @p id, @p name is that of a queuing port of the current
 *   partition in the configuration that is not created, @p message_size,
 *   @p direction and @p max_nb_message agree with the configuration,
 *   @p discipline is @p{POK_QUEUING_DISCIPLINE_FIFO} or
 *   @p{POK_QUEUING_DISCIPLINE_PRIORITY} and the partition may create (it is not
 *   in @p{NORMAL} mode or is a POSIX partition), @p pok_port_queuing_create()
 *   shall create the port, store its identifier at @p id and return @p{EOK}.
 *   @traced_from{SRQ_JET_IPC_002, SRQ_JET_PART_020}
 *   @traces_to{LLRQ_PORT_POK_PORT_QUEUING_CREATE_03,
 *     LLRQ_PORT_POK_PORT_QUEUING_CREATE_04,
 *     LLRQ_PORT_POK_PORT_QUEUING_CREATE_05,
 *     LLRQ_PORT_POK_PORT_QUEUING_CREATE_06,
 *     LLRQ_PORT_POK_PORT_QUEUING_CREATE_07,
 *     LLRQ_PORT_POK_PORT_QUEUING_CREATE_08,
 *     LLRQ_PORT_POK_PORT_QUEUING_CREATE_09,
 *     LLRQ_PORT_POK_PORT_QUEUING_CREATE_10,
 *     LLRQ_PORT_POK_PORT_QUEUING_CREATE_11,
 *     LLRQ_PORT_POK_PORT_QUEUING_CREATE_12}
 * - @hlrid{HLRQ_PORT_POK_PORT_QUEUING_CREATE_02}: @p pok_port_queuing_create()
 *   shall record the discipline of the port for the order of its waiting
 *   processes.
 *   @traced_from{SRQ_JET_IPC_012}
 *   @traces_to{LLRQ_PORT_POK_PORT_QUEUING_CREATE_11,
 *     LLRQ_PORT_POK_PORT_QUEUING_CREATE_12}
 * - @hlrid{HLRQ_PORT_POK_PORT_QUEUING_CREATE_03}: If the partition may not read
 *   @p{MAX_NAME_LENGTH} bytes at @p name or may not write the identifier at
 *   @p id, @p pok_port_queuing_create() shall return @p{EFAULT}
 *   without creating a port.
 *   @traced_from{SRQ_JET_MEM_006, SRQ_JET_MEM_016}
 *   @traces_to{LLRQ_PORT_POK_PORT_QUEUING_CREATE_01,
 *     LLRQ_PORT_POK_PORT_QUEUING_CREATE_02}
 * - @hlrid{HLRQ_PORT_POK_PORT_QUEUING_CREATE_04}: If the partition may read
 *   @p name and write @p id, and no queuing port of the current partition in
 *   the configuration has the name @p name, @p pok_port_queuing_create() shall
 *   return @p{ENOENT} without creating a port.
 *   @traced_from{SRQ_JET_IPC_017}
 *   @traces_to{LLRQ_PORT_POK_PORT_QUEUING_CREATE_03}
 * - @hlrid{HLRQ_PORT_POK_PORT_QUEUING_CREATE_05}: If the partition may read
 *   @p name and write @p id, and the queuing port of the current partition with
 *   the name @p name is created, @p pok_port_queuing_create() shall return
 *   @p{EEXIST} without creating a port.
 *   @traced_from{SRQ_JET_IPC_002}
 *   @traces_to{LLRQ_PORT_POK_PORT_QUEUING_CREATE_04}
 * - @hlrid{HLRQ_PORT_POK_PORT_QUEUING_CREATE_06}: If the queuing port of the
 *   current partition with the name @p name is not created, and
 *   @p message_size, @p direction or @p max_nb_message does not agree with the
 *   configuration or @p discipline is neither @p{POK_QUEUING_DISCIPLINE_FIFO}
 *   nor @p{POK_QUEUING_DISCIPLINE_PRIORITY}, @p pok_port_queuing_create() shall
 *   return @p{EINVAL} without creating a port.
 *   @traced_from{SRQ_JET_IPC_017}
 *   @traces_to{LLRQ_PORT_POK_PORT_QUEUING_CREATE_05,
 *     LLRQ_PORT_POK_PORT_QUEUING_CREATE_06,
 *     LLRQ_PORT_POK_PORT_QUEUING_CREATE_07,
 *     LLRQ_PORT_POK_PORT_QUEUING_CREATE_08,
 *     LLRQ_PORT_POK_PORT_QUEUING_CREATE_09}
 * - @hlrid{HLRQ_PORT_POK_PORT_QUEUING_CREATE_07}: If the arguments are valid
 *   for a queuing port of the current partition that is not created and the
 *   partition is an ARINC 653 partition in @p{NORMAL} mode,
 *   @p pok_port_queuing_create() shall return @p{EPERM} without creating a
 *   port.
 *   @traced_from{SRQ_JET_IPC_017}
 *   @traces_to{LLRQ_PORT_POK_PORT_QUEUING_CREATE_10}
 * - @hlrid{HLRQ_PORT_POK_PORT_QUEUING_CREATE_08}: If the port that
 *   @p pok_port_queuing_create() creates is a destination port,
 *   @p pok_port_queuing_create() shall give it the messages that the source
 *   port of its channel holds, as many as it has room for.
 *   @traced_from{SRQ_JET_IPC_023}
 *   @traces_to{LLRQ_PORT_POK_PORT_QUEUING_CREATE_11}
 * - @hlrid{HLRQ_PORT_POK_PORT_QUEUING_CREATE_09}: If a queuing port of the
 *   current partition in the configuration has the name @p name,
 *   @p pok_port_queuing_create() shall let no other process of the partition
 *   run from its check whether the port is created until it is created or
 *   refused.
 *   @traced_from{SRQ_JET_PART_021}
 *   @traces_to{LLRQ_PORT_POK_PORT_QUEUING_CREATE_13}
 *
 * @llr
 * - @llrid{LLRQ_PORT_POK_PORT_QUEUING_CREATE_01}: If @p jet_user_to_kernel_ro()
 *   returns NULL for @p name and @p{MAX_NAME_LENGTH},
 *   @p pok_port_queuing_create() shall return @p{EFAULT}.
 *   @traced_from{HLRQ_PORT_POK_PORT_QUEUING_CREATE_03}
 * - @llrid{LLRQ_PORT_POK_PORT_QUEUING_CREATE_02}: If the name is readable and
 *   @p jet_user_to_kernel_typed() returns NULL for @p id,
 *   @p pok_port_queuing_create() shall return @p{EFAULT}.
 *   @traced_from{HLRQ_PORT_POK_PORT_QUEUING_CREATE_03}
 * - @llrid{LLRQ_PORT_POK_PORT_QUEUING_CREATE_03}: If both conversions give an
 *   address and @p find_port_queuing() returns NULL,
 *   @p pok_port_queuing_create() shall return @p{ENOENT}.
 *   @traced_from{HLRQ_PORT_POK_PORT_QUEUING_CREATE_01,
 *     HLRQ_PORT_POK_PORT_QUEUING_CREATE_04}
 * - @llrid{LLRQ_PORT_POK_PORT_QUEUING_CREATE_04}: If @p find_port_queuing()
 *   returns a port whose @p is_created is true, @p pok_port_queuing_create()
 *   shall return @p{EEXIST}.
 *   @traced_from{HLRQ_PORT_POK_PORT_QUEUING_CREATE_01,
 *     HLRQ_PORT_POK_PORT_QUEUING_CREATE_05}
 * - @llrid{LLRQ_PORT_POK_PORT_QUEUING_CREATE_05}: If the port found is not
 *   created and @p message_size is not @p max_message_size of its channel,
 *   @p pok_port_queuing_create() shall return @p{EINVAL}.
 *   @traced_from{HLRQ_PORT_POK_PORT_QUEUING_CREATE_01,
 *     HLRQ_PORT_POK_PORT_QUEUING_CREATE_06}
 * - @llrid{LLRQ_PORT_POK_PORT_QUEUING_CREATE_06}: If @p message_size is
 *   @p max_message_size of the channel and @p direction is not @p direction of
 *   the port, @p pok_port_queuing_create() shall return @p{EINVAL}.
 *   @traced_from{HLRQ_PORT_POK_PORT_QUEUING_CREATE_01,
 *     HLRQ_PORT_POK_PORT_QUEUING_CREATE_06}
 * - @llrid{LLRQ_PORT_POK_PORT_QUEUING_CREATE_07}: If @p direction is that of
 *   the port and @p discipline is neither @p{POK_QUEUING_DISCIPLINE_FIFO} nor
 *   @p{POK_QUEUING_DISCIPLINE_PRIORITY}, @p pok_port_queuing_create() shall
 *   return @p{EINVAL}.
 *   @traced_from{HLRQ_PORT_POK_PORT_QUEUING_CREATE_01,
 *     HLRQ_PORT_POK_PORT_QUEUING_CREATE_06}
 * - @llrid{LLRQ_PORT_POK_PORT_QUEUING_CREATE_08}: If the discipline is valid,
 *   @p direction is @p{POK_PORT_DIRECTION_IN} and @p max_nb_message is not
 *   @p recv.max_nb_message of the channel, @p pok_port_queuing_create() shall
 *   return @p{EINVAL}.
 *   @traced_from{HLRQ_PORT_POK_PORT_QUEUING_CREATE_01,
 *     HLRQ_PORT_POK_PORT_QUEUING_CREATE_06}
 * - @llrid{LLRQ_PORT_POK_PORT_QUEUING_CREATE_09}: If the discipline is valid,
 *   @p direction is not @p{POK_PORT_DIRECTION_IN} and @p max_nb_message is not
 *   @p send.max_nb_message of the channel, @p pok_port_queuing_create() shall
 *   return @p{EINVAL}.
 *   @traced_from{HLRQ_PORT_POK_PORT_QUEUING_CREATE_01,
 *     HLRQ_PORT_POK_PORT_QUEUING_CREATE_06}
 * - @llrid{LLRQ_PORT_POK_PORT_QUEUING_CREATE_10}: If all these checks pass and
 *   @p jet_partition_may_create() returns false, @p pok_port_queuing_create()
 *   shall return @p{EPERM}.
 *   @traced_from{HLRQ_PORT_POK_PORT_QUEUING_CREATE_01,
 *     HLRQ_PORT_POK_PORT_QUEUING_CREATE_07}
 * - @llrid{LLRQ_PORT_POK_PORT_QUEUING_CREATE_11}: If all these checks pass,
 *   @p jet_partition_may_create() returns true and @p direction is
 *   @p{POK_PORT_DIRECTION_IN}, @p pok_port_queuing_create() shall set
 *   @p is_created of the port to @p{TRUE} and its @p discipline to
 *   @p discipline, call @p pok_channel_queuing_side_init() with the channel,
 *   its @p recv and the index of the port in @p ports_queuing, store that index
 *   at @p id, and return @p{EOK}.
 *   @traced_from{HLRQ_PORT_POK_PORT_QUEUING_CREATE_01,
 *     HLRQ_PORT_POK_PORT_QUEUING_CREATE_02,
 *     HLRQ_PORT_POK_PORT_QUEUING_CREATE_08}
 * - @llrid{LLRQ_PORT_POK_PORT_QUEUING_CREATE_12}: If all these checks pass,
 *   @p jet_partition_may_create() returns true and @p direction is not
 *   @p{POK_PORT_DIRECTION_IN}, @p pok_port_queuing_create() shall do the same
 *   with @p send of the channel in place of @p recv.
 *   @traced_from{HLRQ_PORT_POK_PORT_QUEUING_CREATE_01,
 *     HLRQ_PORT_POK_PORT_QUEUING_CREATE_02}
 * - @llrid{LLRQ_PORT_POK_PORT_QUEUING_CREATE_13}: If @p find_port_queuing()
 *   returns a port, @p pok_port_queuing_create() shall call
 *   @p pok_preemption_local_disable() once before it reads @p is_created of the
 *   port, and @p pok_preemption_local_enable() once before it returns.
 *   @traced_from{HLRQ_PORT_POK_PORT_QUEUING_CREATE_09}
 *
 * @design
 * 1. Call @p jet_user_to_kernel_ro() with the arguments @p name and
 *    @p{MAX_NAME_LENGTH}, and store the result in @p k_name.
 *    @llrref{LLRQ_PORT_POK_PORT_QUEUING_CREATE_01}
 * 2. If @p k_name is NULL: @llrref{LLRQ_PORT_POK_PORT_QUEUING_CREATE_01}
 *    1. Return @p{EFAULT}.
 * 3. Set @p k_id to @p{jet_user_to_kernel_typed(id)}.
 *    @llrref{LLRQ_PORT_POK_PORT_QUEUING_CREATE_02}
 * 4. If @p k_id is NULL: @llrref{LLRQ_PORT_POK_PORT_QUEUING_CREATE_02}
 *    1. Return @p{EFAULT}.
 * 5. Call @p find_port_queuing() with the argument @p k_name, and store the
 *    result in @p port_queuing. @llrref{LLRQ_PORT_POK_PORT_QUEUING_CREATE_03}
 * 6. If @p port_queuing is NULL: @llrref{LLRQ_PORT_POK_PORT_QUEUING_CREATE_03}
 *    1. Return @p{ENOENT}.
 * 7. Call @p pok_preemption_local_disable().
 *    @llrref{LLRQ_PORT_POK_PORT_QUEUING_CREATE_13}
 * 8. If @p{port_queuing->is_created} is true:
 *    @llrref{LLRQ_PORT_POK_PORT_QUEUING_CREATE_04}
 *    1. Set @p ret to @p{EEXIST}.
 *    2. Go to the label @p out.
 * 9. If @p message_size is not equal to
 *    @p{port_queuing->channel->max_message_size}:
 *    @llrref{LLRQ_PORT_POK_PORT_QUEUING_CREATE_05}
 *    1. Set @p ret to @p{EINVAL}.
 *    2. Go to the label @p out.
 * 10. If @p direction is not equal to @p{port_queuing->direction}:
 *     @llrref{LLRQ_PORT_POK_PORT_QUEUING_CREATE_06}
 *     1. Set @p ret to @p{EINVAL}.
 *     2. Go to the label @p out.
 * 11. If @p discipline is not equal to @p{POK_QUEUING_DISCIPLINE_FIFO} and
 *     @p discipline is not equal to @p{POK_QUEUING_DISCIPLINE_PRIORITY}:
 *     @llrref{LLRQ_PORT_POK_PORT_QUEUING_CREATE_07}
 *     1. Set @p ret to @p{EINVAL}.
 *     2. Go to the label @p out.
 * 12. If @p direction is equal to @p{POK_PORT_DIRECTION_IN}:
 *     @llrref{LLRQ_PORT_POK_PORT_QUEUING_CREATE_08}
 *     1. If @p max_nb_message is not equal to
 *        @p{port_queuing->channel->recv.max_nb_message}:
 *        1. Set @p ret to @p{EINVAL}.
 *        2. Go to the label @p out.
 * 13. Otherwise: @llrref{LLRQ_PORT_POK_PORT_QUEUING_CREATE_09}
 *     1. If @p max_nb_message is not equal to
 *        @p{port_queuing->channel->send.max_nb_message}:
 *        1. Set @p ret to @p{EINVAL}.
 *        2. Go to the label @p out.
 * 14. If @p{jet_partition_may_create()} is false:
 *     @llrref{LLRQ_PORT_POK_PORT_QUEUING_CREATE_10}
 *     1. Set @p ret to @p{EPERM}.
 *     2. Go to the label @p out.
 * 15. Set @p{port_queuing->is_created} to @p{TRUE}.
 *     @llrref{LLRQ_PORT_POK_PORT_QUEUING_CREATE_11},
 *     @llrref{LLRQ_PORT_POK_PORT_QUEUING_CREATE_12}
 * 16. Set @p{port_queuing->discipline} to @p discipline.
 *     @llrref{LLRQ_PORT_POK_PORT_QUEUING_CREATE_11},
 *     @llrref{LLRQ_PORT_POK_PORT_QUEUING_CREATE_12}
 * 17. If @p direction is equal to @p{POK_PORT_DIRECTION_IN}:
 *     @llrref{LLRQ_PORT_POK_PORT_QUEUING_CREATE_11}
 *     1. Call @p pok_channel_queuing_side_init() with the arguments
 *        @p{port_queuing->channel}, the address of
 *        @p{port_queuing->channel->recv} and
 *        @p{port_queuing - current_partition_arinc->ports_queuing}.
 * 18. Otherwise: @llrref{LLRQ_PORT_POK_PORT_QUEUING_CREATE_12}
 *     1. Call @p pok_channel_queuing_side_init() with the arguments
 *        @p{port_queuing->channel}, the address of
 *        @p{port_queuing->channel->send} and
 *        @p{port_queuing - current_partition_arinc->ports_queuing}.
 * 19. Set @p{*k_id} to
 *     @p{port_queuing - current_partition_arinc->ports_queuing}.
 *     @llrref{LLRQ_PORT_POK_PORT_QUEUING_CREATE_11},
 *     @llrref{LLRQ_PORT_POK_PORT_QUEUING_CREATE_12}
 * 20. Set @p ret to @p{EOK}. @llrref{LLRQ_PORT_POK_PORT_QUEUING_CREATE_11},
 *     @llrref{LLRQ_PORT_POK_PORT_QUEUING_CREATE_12}
 * 21. Label @p{out}: @llrref{LLRQ_PORT_POK_PORT_QUEUING_CREATE_13}
 * 22. Call @p pok_preemption_local_enable().
 *     @llrref{LLRQ_PORT_POK_PORT_QUEUING_CREATE_13}
 * 23. Return @p ret. @llrref{LLRQ_PORT_POK_PORT_QUEUING_CREATE_04},
 *     @llrref{LLRQ_PORT_POK_PORT_QUEUING_CREATE_05},
 *     @llrref{LLRQ_PORT_POK_PORT_QUEUING_CREATE_06},
 *     @llrref{LLRQ_PORT_POK_PORT_QUEUING_CREATE_07},
 *     @llrref{LLRQ_PORT_POK_PORT_QUEUING_CREATE_08},
 *     @llrref{LLRQ_PORT_POK_PORT_QUEUING_CREATE_09},
 *     @llrref{LLRQ_PORT_POK_PORT_QUEUING_CREATE_10},
 *     @llrref{LLRQ_PORT_POK_PORT_QUEUING_CREATE_11},
 *     @llrref{LLRQ_PORT_POK_PORT_QUEUING_CREATE_12}
 *
 * @calls
 * - jet_user_to_kernel_ro()
 * - jet_user_to_kernel()
 * - find_port_queuing()
 * - pok_preemption_local_disable()
 * - jet_partition_may_create()
 * - pok_channel_queuing_side_init()
 * - pok_preemption_local_enable()
 */
int32_t pok_port_queuing_create(
    const char* JET_USER              name,
    pok_port_size_t                 message_size,
    pok_port_size_t                 max_nb_message,
    pok_port_direction_t            direction,
    pok_queuing_discipline_e        discipline,
    pok_port_id_t* JET_USER           id)
{
    int32_t ret;
    pok_port_queuing_t* port_queuing;

    const char* JET_KUSER k_name = jet_user_to_kernel_ro(name, MAX_NAME_LENGTH);
    if(k_name == NULL) {
        return EFAULT;
    }

    pok_port_id_t* JET_KUSER k_id = jet_user_to_kernel_typed(id);
    if(k_id == NULL) {
        return EFAULT;
    }

    port_queuing = find_port_queuing(k_name);

    if(port_queuing == NULL) {
        return ENOENT;
    }

    // See pok_thread_create().
    pok_preemption_local_disable();

    if(port_queuing->is_created) {
        ret = EEXIST;
        goto out;
    }

    if(message_size != port_queuing->channel->max_message_size) {
        ret = EINVAL;
        goto out;
    }
    if(direction != port_queuing->direction) {
        ret = EINVAL;
        goto out;
    }
    if((discipline != POK_QUEUING_DISCIPLINE_FIFO)
       && (discipline != POK_QUEUING_DISCIPLINE_PRIORITY)) {
        ret = EINVAL;
        goto out;
    }

    if(direction == POK_PORT_DIRECTION_IN)
    {
        if(max_nb_message != port_queuing->channel->recv.max_nb_message) {
            ret = EINVAL;
            goto out;
        }
    }
    else // (direction == POK_PORT_DIRECTION_OUT)
    {
        if(max_nb_message != port_queuing->channel->send.max_nb_message) {
            ret = EINVAL;
            goto out;
        }
    }


    if(!jet_partition_may_create()) {
        ret = EPERM;
        goto out;
    }

    port_queuing->is_created = TRUE;
    port_queuing->discipline = discipline;

    if(direction == POK_PORT_DIRECTION_IN) {
        pok_channel_queuing_side_init(port_queuing->channel,
            &port_queuing->channel->recv,
            port_queuing - current_partition_arinc->ports_queuing);
    }
    else {
        /* direction == POK_PORT_DIRECTION_OUT */
        pok_channel_queuing_side_init(port_queuing->channel,
            &port_queuing->channel->send,
            port_queuing - current_partition_arinc->ports_queuing);
    }

    *k_id = port_queuing - current_partition_arinc->ports_queuing;

    ret = EOK;

out:
    pok_preemption_local_enable();

    return ret;
}

/**
 * @funcname pok_port_queuing_create_packed
 *
 * @description
 * Creates a queuing port with its attributes in one structure (the syscall has
 * too few arguments for them).
 *
 * @params
 * @table
 * @row{name, const char * JET_USER, [in] Partition address of the name.}
 * @row{arg, const pok_port_queuing_create_arg_t * JET_USER, [in] Partition
 *   address of the attributes.}
 * @row{id, pok_port_id_t * JET_USER, [out] Partition address of the result.}
 * @endtable
 *
 * @return As pok_port_queuing_create(); EFAULT for a bad address.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{k_arg, const pok_port_queuing_create_arg_t *, Kernel address of the
 *   attributes}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_PORT_POK_PORT_QUEUING_CREATE_PACKED_01}: If the partition may
 *   read the attributes at @p arg, @p pok_port_queuing_create_packed() shall
 *   create a queuing port with the name, message size, maximum number of
 *   messages, direction and discipline given there, and store its identifier at
 *   @p id, with the results of a creation with these attributes given one by
 *   one.
 *   @traced_from{SRQ_JET_IPC_002, SRQ_JET_IPC_017}
 *   @traces_to{LLRQ_PORT_POK_PORT_QUEUING_CREATE_PACKED_02}
 * - @hlrid{HLRQ_PORT_POK_PORT_QUEUING_CREATE_PACKED_02}: If the partition may
 *   not read the attributes at @p arg, @p pok_port_queuing_create_packed()
 *   shall return @p{EFAULT} without creating a port.
 *   @traced_from{SRQ_JET_MEM_006, SRQ_JET_MEM_016}
 *   @traces_to{LLRQ_PORT_POK_PORT_QUEUING_CREATE_PACKED_01}
 *
 * @llr
 * - @llrid{LLRQ_PORT_POK_PORT_QUEUING_CREATE_PACKED_01}: If
 *   @p jet_user_to_kernel_typed_ro() returns NULL for @p arg,
 *   @p pok_port_queuing_create_packed() shall return @p{EFAULT}.
 *   @traced_from{HLRQ_PORT_POK_PORT_QUEUING_CREATE_PACKED_02}
 * - @llrid{LLRQ_PORT_POK_PORT_QUEUING_CREATE_PACKED_02}: If
 *   @p jet_user_to_kernel_typed_ro() returns an address for @p arg,
 *   @p pok_port_queuing_create_packed() shall return the result of
 *   @p pok_port_queuing_create() for @p name, @p message_size,
 *   @p max_nb_message, @p direction and @p discipline of @p arg, and @p id.
 *   @traced_from{HLRQ_PORT_POK_PORT_QUEUING_CREATE_PACKED_01}
 *
 * @design
 * 1. Set @p k_arg to @p{jet_user_to_kernel_typed_ro(arg)}.
 *    @llrref{LLRQ_PORT_POK_PORT_QUEUING_CREATE_PACKED_01},
 *    @llrref{LLRQ_PORT_POK_PORT_QUEUING_CREATE_PACKED_02}
 * 2. If @p k_arg is NULL: @llrref{LLRQ_PORT_POK_PORT_QUEUING_CREATE_PACKED_01}
 *    1. Return @p{EFAULT}.
 * 3. Call @p pok_port_queuing_create() with the arguments @p name,
 *    @p{k_arg->message_size}, @p{k_arg->max_nb_message}, @p{k_arg->direction},
 *    @p{k_arg->discipline} and @p id, and return its result.
 *    @llrref{LLRQ_PORT_POK_PORT_QUEUING_CREATE_PACKED_02}
 *
 * @calls
 * - jet_user_to_kernel_ro()
 * - pok_port_queuing_create()
 */
int32_t pok_port_queuing_create_packed(
    const char* JET_USER              name,
    const pok_port_queuing_create_arg_t* JET_USER arg,
    pok_port_id_t* JET_USER           id)
{
    const pok_port_queuing_create_arg_t* JET_KUSER k_arg =
        jet_user_to_kernel_typed_ro(arg);
    if(k_arg == NULL) {
        return EFAULT;
    }

    return pok_port_queuing_create(
       name,
       k_arg->message_size,
       k_arg->max_nb_message,
       k_arg->direction,
       k_arg->discipline,
       id);
}


/**
 * @funcname pok_port_queuing_receive
 *
 * @description
 * Receives a message from a queuing port (RECEIVE_QUEUING_MESSAGE): at once if
 * one is there and no thread waits before, otherwise the thread waits up to the
 * timeout (in the port's discipline).
 *
 * @params
 * @table
 * @row{id, pok_port_id_t, [in] The port ID.}
 * @row{timeout, const pok_time_t * JET_USER, [in] Partition address of the
 *   timeout.}
 * @row{data, void * JET_USER, [out] Partition address of the buffer.}
 * @row{len, pok_port_size_t * JET_USER, [out] Partition address of the length
 *   received.}
 * @endtable
 *
 * @return The thread's wait result (EOK, EOVERFLOW on an
 *         overflow, ETIMEDOUT); EBADF for a bad ID;
 *         EFAULT for a bad address; ENOTSUP for an OUT port; EDEADLK
 *         if the thread may not wait; ENOMSG with no message and
 *         timeout 0.
 *
 * @globals
 * @table
 * @row{current_partition, pok_partition_t *, The running partition}
 * @endtable
 *
 * @locals
 * @table
 * @row{k_data, void *, Kernel address of the buffer}
 * @row{k_len, pok_port_size_t *, Kernel address of the length}
 * @row{k_timeout, const pok_time_t *, Kernel address of the timeout}
 * @row{kernel_timeout, pok_time_t, The timeout}
 * @row{message_size, pok_message_size_t, The size of a message (not used)}
 * @row{port_queuing, pok_port_queuing_t *, The port}
 * @row{ret, int32_t, Whether the thread may wait}
 * @row{t, pok_thread_t *, The current thread}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_PORT_POK_PORT_QUEUING_RECEIVE_01}: If a message of a created
 *   queuing destination port of the current partition can be given to the
 *   current process at once (no process waits before it),
 *   @p pok_port_queuing_receive() shall give it to the process without waiting.
 *   @traced_from{SRQ_JET_IPC_011}
 *   @traces_to{LLRQ_PORT_POK_PORT_QUEUING_RECEIVE_06,
 *     LLRQ_PORT_POK_PORT_QUEUING_RECEIVE_10}
 * - @hlrid{HLRQ_PORT_POK_PORT_QUEUING_RECEIVE_02}: If no message can be given
 *   to the current process at once, the time-out is not 0 and the process may
 *   wait, @p pok_port_queuing_receive() shall make it wait for a message up to
 *   the time-out.
 *   @traced_from{SRQ_JET_IPC_021}
 *   @traces_to{LLRQ_PORT_POK_PORT_QUEUING_RECEIVE_09}
 * - @hlrid{HLRQ_PORT_POK_PORT_QUEUING_RECEIVE_03}:
 *   @p pok_port_queuing_receive() shall queue a waiting process in the
 *   discipline of the port.
 *   @traced_from{SRQ_JET_IPC_012}
 *   @traces_to{LLRQ_PORT_POK_PORT_QUEUING_RECEIVE_09}
 * - @hlrid{HLRQ_PORT_POK_PORT_QUEUING_RECEIVE_04}: If @p id is not a created
 *   queuing port of the current partition, @p pok_port_queuing_receive() shall
 *   return @p{EBADF}.
 *   @traced_from{SRQ_JET_SYS_005}
 *   @traces_to{LLRQ_PORT_POK_PORT_QUEUING_RECEIVE_01}
 * - @hlrid{HLRQ_PORT_POK_PORT_QUEUING_RECEIVE_05}: If @p id is a created
 *   queuing port of the current partition and the partition may not write the
 *   maximum message size of the port at @p data or the length at @p len, or may
 *   not read the time-out at @p timeout, @p pok_port_queuing_receive() shall
 *   return @p{EFAULT}.
 *   @traced_from{SRQ_JET_MEM_006, SRQ_JET_MEM_016}
 *   @traces_to{LLRQ_PORT_POK_PORT_QUEUING_RECEIVE_02,
 *     LLRQ_PORT_POK_PORT_QUEUING_RECEIVE_03,
 *     LLRQ_PORT_POK_PORT_QUEUING_RECEIVE_04}
 * - @hlrid{HLRQ_PORT_POK_PORT_QUEUING_RECEIVE_06}: When a message is given to
 *   the current process, at once or after a wait, and the channel discarded no
 *   message, @p pok_port_queuing_receive() shall store the message at @p data
 *   and its length at @p len, and return @p{EOK}.
 *   @traced_from{SRQ_JET_IPC_011}
 *   @traces_to{LLRQ_PORT_POK_PORT_QUEUING_RECEIVE_11}
 * - @hlrid{HLRQ_PORT_POK_PORT_QUEUING_RECEIVE_07}: When a message is given to
 *   the current process, at once or after a wait, and the channel discarded
 *   messages, @p pok_port_queuing_receive() shall store the message at @p data
 *   and its length at @p len, and return @p{EOVERFLOW}.
 *   @traced_from{SRQ_JET_IPC_022}
 *   @traces_to{LLRQ_PORT_POK_PORT_QUEUING_RECEIVE_11}
 * - @hlrid{HLRQ_PORT_POK_PORT_QUEUING_RECEIVE_08}: If the time-out of the wait
 *   ends before a message is given to the current process,
 *   @p pok_port_queuing_receive() shall store 0 at @p len and return
 *   @p{ETIMEDOUT}.
 *   @traced_from{SRQ_JET_IPC_021}
 *   @traces_to{LLRQ_PORT_POK_PORT_QUEUING_RECEIVE_12}
 * - @hlrid{HLRQ_PORT_POK_PORT_QUEUING_RECEIVE_09}: If @p id is a created
 *   queuing source port of the current partition and the partition may write
 *   @p data and @p len and read @p timeout, @p pok_port_queuing_receive() shall
 *   return @p{ENOTSUP}.
 *   @traced_from{SRQ_JET_SYS_005}
 *   @traces_to{LLRQ_PORT_POK_PORT_QUEUING_RECEIVE_05}
 * - @hlrid{HLRQ_PORT_POK_PORT_QUEUING_RECEIVE_10}: If no message can be given
 *   to the current process at once and the time-out is 0,
 *   @p pok_port_queuing_receive() shall store 0 at @p len and return
 *   @p{ENOMSG} without waiting.
 *   @traced_from{SRQ_JET_IPC_021}
 *   @traces_to{LLRQ_PORT_POK_PORT_QUEUING_RECEIVE_07}
 * - @hlrid{HLRQ_PORT_POK_PORT_QUEUING_RECEIVE_11}: If no message can be given
 *   to the current process at once, the time-out is not 0 and the process may
 *   not wait, @p pok_port_queuing_receive() shall store 0 at @p len and return
 *   @p{EDEADLK} without waiting.
 *   @traced_from{SRQ_JET_THR_007}
 *   @traces_to{LLRQ_PORT_POK_PORT_QUEUING_RECEIVE_08}
 *
 * @llr
 * - @llrid{LLRQ_PORT_POK_PORT_QUEUING_RECEIVE_01}: If @p get_port_queuing()
 *   returns NULL for @p id, @p pok_port_queuing_receive() shall return
 *   @p{EBADF}.
 *   @traced_from{HLRQ_PORT_POK_PORT_QUEUING_RECEIVE_04}
 * - @llrid{LLRQ_PORT_POK_PORT_QUEUING_RECEIVE_02}: If the port exists and
 *   @p jet_user_to_kernel() returns NULL for @p data and @p max_message_size of
 *   its channel, @p pok_port_queuing_receive() shall return
 *   @p{EFAULT}.
 *   @traced_from{HLRQ_PORT_POK_PORT_QUEUING_RECEIVE_05}
 * - @llrid{LLRQ_PORT_POK_PORT_QUEUING_RECEIVE_03}: If @p data is writable and
 *   @p jet_user_to_kernel_typed() returns NULL for @p len,
 *   @p pok_port_queuing_receive() shall return @p{EFAULT}.
 *   @traced_from{HLRQ_PORT_POK_PORT_QUEUING_RECEIVE_05}
 * - @llrid{LLRQ_PORT_POK_PORT_QUEUING_RECEIVE_04}: If @p len is writable and
 *   @p jet_user_to_kernel_typed_ro() returns NULL for @p timeout,
 *   @p pok_port_queuing_receive() shall return @p{EFAULT}.
 *   @traced_from{HLRQ_PORT_POK_PORT_QUEUING_RECEIVE_05}
 * - @llrid{LLRQ_PORT_POK_PORT_QUEUING_RECEIVE_05}: If these checks pass and
 *   @p direction of the port is not @p{POK_PORT_DIRECTION_IN},
 *   @p pok_port_queuing_receive() shall return @p{ENOTSUP}.
 *   @traced_from{HLRQ_PORT_POK_PORT_QUEUING_RECEIVE_09}
 * - @llrid{LLRQ_PORT_POK_PORT_QUEUING_RECEIVE_06}: If @p direction is
 *   @p{POK_PORT_DIRECTION_IN}, @p pok_port_queuing_receive() shall call
 *   @p pok_preemption_local_disable() before it reads the port and
 *   @p pok_preemption_local_enable() before it returns.
 *   @traced_from{HLRQ_PORT_POK_PORT_QUEUING_RECEIVE_01}
 * - @llrid{LLRQ_PORT_POK_PORT_QUEUING_RECEIVE_07}: If no message is available
 *   (@p pok_thread_wq_is_empty() returns false for @p waiters of the port, or
 *   @p pok_channel_queuing_r_get_message() returns NULL for its channel, with
 *   @p subscribe true if and only if the time-out is not 0 and
 *   @p thread_is_waiting_allowed() returns true) and the time-out (the value at
 *   @p timeout) is 0, @p pok_port_queuing_receive() shall store 0 at @p len and
 *   return @p{ENOMSG}.
 *   @traced_from{HLRQ_PORT_POK_PORT_QUEUING_RECEIVE_10}
 * - @llrid{LLRQ_PORT_POK_PORT_QUEUING_RECEIVE_08}: If no message is available
 *   (@p pok_thread_wq_is_empty() returns false for @p waiters of the port, or
 *   @p pok_channel_queuing_r_get_message() returns NULL for its channel, with
 *   @p subscribe true if and only if the time-out is not 0 and
 *   @p thread_is_waiting_allowed() returns true), the time-out is not 0 and
 *   @p thread_is_waiting_allowed() returns false, @p pok_port_queuing_receive()
 *   shall store 0 at @p len and return @p{EDEADLK}.
 *   @traced_from{HLRQ_PORT_POK_PORT_QUEUING_RECEIVE_11}
 * - @llrid{LLRQ_PORT_POK_PORT_QUEUING_RECEIVE_09}: If no message is available
 *   (@p pok_thread_wq_is_empty() returns false for @p waiters of the port, or
 *   @p pok_channel_queuing_r_get_message() returns NULL for its channel, with
 *   @p subscribe true if and only if the time-out is not 0 and
 *   @p thread_is_waiting_allowed() returns true), the time-out is not 0 and
 *   @p thread_is_waiting_allowed() returns true, @p pok_port_queuing_receive()
 *   shall set @p wait_buffer.dest of the current thread to the kernel address
 *   of @p data, call @p pok_thread_wq_add_common() with the waiters of the
 *   port, the thread and @p discipline of the port, and then
 *   @p thread_wait_common() with the thread and the time-out.
 *   @traced_from{HLRQ_PORT_POK_PORT_QUEUING_RECEIVE_02,
 *     HLRQ_PORT_POK_PORT_QUEUING_RECEIVE_03}
 * - @llrid{LLRQ_PORT_POK_PORT_QUEUING_RECEIVE_10}: If
 *   @p pok_thread_wq_is_empty() returns true for the waiters and
 *   @p pok_channel_queuing_r_get_message() returns a message,
 *   @p pok_port_queuing_receive() shall set @p wait_buffer.dest of the current
 *   thread to the kernel address of @p data and call @p port_queuing_receive()
 *   with the port and the thread.
 *   @traced_from{HLRQ_PORT_POK_PORT_QUEUING_RECEIVE_01}
 * - @llrid{LLRQ_PORT_POK_PORT_QUEUING_RECEIVE_11}: If @p wait_result of the
 *   thread is @p{EOK} or @p{EOVERFLOW} after the wait or the receive,
 *   @p pok_port_queuing_receive() shall store at @p len @p wait_len of the
 *   thread, and return @p wait_result.
 *   @traced_from{HLRQ_PORT_POK_PORT_QUEUING_RECEIVE_06,
 *     HLRQ_PORT_POK_PORT_QUEUING_RECEIVE_07}
 * - @llrid{LLRQ_PORT_POK_PORT_QUEUING_RECEIVE_12}: If @p wait_result of the
 *   thread is neither @p{EOK} nor @p{EOVERFLOW} after the wait or the receive,
 *   @p pok_port_queuing_receive() shall store at @p len 0, and return
 *   @p wait_result.
 *   @traced_from{HLRQ_PORT_POK_PORT_QUEUING_RECEIVE_08}
 *
 * @design
 * 1. Call @p get_port_queuing() with the argument @p id, and store the result
 *    in @p port_queuing. @llrref{LLRQ_PORT_POK_PORT_QUEUING_RECEIVE_01},
 *    @llrref{LLRQ_PORT_POK_PORT_QUEUING_RECEIVE_02},
 *    @llrref{LLRQ_PORT_POK_PORT_QUEUING_RECEIVE_05}
 * 2. If @p port_queuing is NULL: @llrref{LLRQ_PORT_POK_PORT_QUEUING_RECEIVE_01}
 *    1. Return @p{EBADF}.
 * 3. Call @p jet_user_to_kernel() with the arguments @p data and
 *    @p{port_queuing->channel->max_message_size}, and store the result in
 *    @p k_data. @llrref{LLRQ_PORT_POK_PORT_QUEUING_RECEIVE_02}
 * 4. If @p k_data is NULL: @llrref{LLRQ_PORT_POK_PORT_QUEUING_RECEIVE_02}
 *    1. Return @p{EFAULT}.
 * 5. Set @p k_len to @p{jet_user_to_kernel_typed(len)}.
 *    @llrref{LLRQ_PORT_POK_PORT_QUEUING_RECEIVE_03}
 * 6. If @p k_len is NULL: @llrref{LLRQ_PORT_POK_PORT_QUEUING_RECEIVE_03}
 *    1. Return @p{EFAULT}.
 * 7. Set @p k_timeout to @p{jet_user_to_kernel_typed_ro(timeout)}.
 *    @llrref{LLRQ_PORT_POK_PORT_QUEUING_RECEIVE_04}
 * 8. If @p k_timeout is NULL: @llrref{LLRQ_PORT_POK_PORT_QUEUING_RECEIVE_04}
 *    1. Return @p{EFAULT}.
 * 9. Set @p kernel_timeout to the value at @p k_timeout.
 *    @llrref{LLRQ_PORT_POK_PORT_QUEUING_RECEIVE_07},
 *    @llrref{LLRQ_PORT_POK_PORT_QUEUING_RECEIVE_08},
 *    @llrref{LLRQ_PORT_POK_PORT_QUEUING_RECEIVE_09}
 * 10. If @p{port_queuing->direction} is not equal to @p{POK_PORT_DIRECTION_IN}:
 *     @llrref{LLRQ_PORT_POK_PORT_QUEUING_RECEIVE_05}
 *     1. Return @p{ENOTSUP}.
 * 11. Call @p pok_preemption_local_disable().
 *     @llrref{LLRQ_PORT_POK_PORT_QUEUING_RECEIVE_06}
 * 12. Set @p t to @p{current_thread}.
 *     @llrref{LLRQ_PORT_POK_PORT_QUEUING_RECEIVE_09},
 *     @llrref{LLRQ_PORT_POK_PORT_QUEUING_RECEIVE_10},
 *     @llrref{LLRQ_PORT_POK_PORT_QUEUING_RECEIVE_11},
 *     @llrref{LLRQ_PORT_POK_PORT_QUEUING_RECEIVE_12}
 * 13. If @p kernel_timeout is equal to @p 0:
 *     @llrref{LLRQ_PORT_POK_PORT_QUEUING_RECEIVE_07}
 *     1. Set @p ret to @p{ENOMSG}.
 * 14. Otherwise, if @p thread_is_waiting_allowed() is false:
 *     @llrref{LLRQ_PORT_POK_PORT_QUEUING_RECEIVE_08}
 *     1. Set @p ret to @p{EDEADLK}.
 * 15. Otherwise: @llrref{LLRQ_PORT_POK_PORT_QUEUING_RECEIVE_09}
 *     1. Set @p ret to @p{EOK}.
 * 16. If @p{pok_thread_wq_is_empty(&port_queuing->waiters)} is false or
 *     @p{(pok_channel_queuing_r_get_message(port_queuing->channel,}
 *     @p{&message_size, ret == EOK))} is NULL:
 *     @llrref{LLRQ_PORT_POK_PORT_QUEUING_RECEIVE_07},
 *     @llrref{LLRQ_PORT_POK_PORT_QUEUING_RECEIVE_08},
 *     @llrref{LLRQ_PORT_POK_PORT_QUEUING_RECEIVE_09},
 *     @llrref{LLRQ_PORT_POK_PORT_QUEUING_RECEIVE_10}
 *     1. If @p ret is not equal to @p{EOK}:
 *        @llrref{LLRQ_PORT_POK_PORT_QUEUING_RECEIVE_07},
 *        @llrref{LLRQ_PORT_POK_PORT_QUEUING_RECEIVE_08}
 *        1. Set @p{*k_len} to @p 0.
 *        2. Go to the label @p err.
 *     2. Set @p{t->wait_buffer.dest} to @p k_data.
 *        @llrref{LLRQ_PORT_POK_PORT_QUEUING_RECEIVE_09}
 *     3. Call @p pok_thread_wq_add_common() with the arguments the address of
 *        @p{port_queuing->waiters}, @p t and @p{port_queuing->discipline}.
 *        @llrref{LLRQ_PORT_POK_PORT_QUEUING_RECEIVE_09}
 *     4. Call @p thread_wait_common() with the arguments @p t and
 *        @p kernel_timeout. @llrref{LLRQ_PORT_POK_PORT_QUEUING_RECEIVE_09}
 *     5. Go to the label @p out. @llrref{LLRQ_PORT_POK_PORT_QUEUING_RECEIVE_09}
 * 17. Set @p{t->wait_buffer.dest} to @p k_data.
 *     @llrref{LLRQ_PORT_POK_PORT_QUEUING_RECEIVE_10}
 * 18. Call @p port_queuing_receive() with the arguments @p port_queuing and
 *     @p t. @llrref{LLRQ_PORT_POK_PORT_QUEUING_RECEIVE_10}
 * 19. Label @p{out}: @llrref{LLRQ_PORT_POK_PORT_QUEUING_RECEIVE_09},
 *     @llrref{LLRQ_PORT_POK_PORT_QUEUING_RECEIVE_10},
 *     @llrref{LLRQ_PORT_POK_PORT_QUEUING_RECEIVE_11},
 *     @llrref{LLRQ_PORT_POK_PORT_QUEUING_RECEIVE_12}
 * 20. Call @p pok_preemption_local_enable().
 *     @llrref{LLRQ_PORT_POK_PORT_QUEUING_RECEIVE_06}
 * 21. If @p{t->wait_result} is equal to @p{EOK} or @p{t->wait_result} is equal
 *     to @p{EOVERFLOW}: @llrref{LLRQ_PORT_POK_PORT_QUEUING_RECEIVE_11}
 *     1. Set @p{*k_len} to @p{t->wait_len}.
 * 22. Otherwise: @llrref{LLRQ_PORT_POK_PORT_QUEUING_RECEIVE_12}
 *     1. Set @p{*k_len} to @p{0U}.
 * 23. Return @p{t->wait_result}.
 *     @llrref{LLRQ_PORT_POK_PORT_QUEUING_RECEIVE_11},
 *     @llrref{LLRQ_PORT_POK_PORT_QUEUING_RECEIVE_12}
 * 24. Label @p{err}: @llrref{LLRQ_PORT_POK_PORT_QUEUING_RECEIVE_07},
 *     @llrref{LLRQ_PORT_POK_PORT_QUEUING_RECEIVE_08}
 * 25. Call @p pok_preemption_local_enable().
 *     @llrref{LLRQ_PORT_POK_PORT_QUEUING_RECEIVE_06}
 * 26. Return @p ret. @llrref{LLRQ_PORT_POK_PORT_QUEUING_RECEIVE_07},
 *     @llrref{LLRQ_PORT_POK_PORT_QUEUING_RECEIVE_08}
 *
 * @calls
 * - get_port_queuing()
 * - jet_user_to_kernel()
 * - jet_user_to_kernel_ro()
 * - pok_preemption_local_disable()
 * - thread_is_waiting_allowed()
 * - pok_thread_wq_is_empty()
 * - pok_channel_queuing_r_get_message()
 * - pok_thread_wq_add_common()
 * - thread_wait_common()
 * - port_queuing_receive()
 * - pok_preemption_local_enable()
 */
int32_t pok_port_queuing_receive(
    pok_port_id_t               id,
    const pok_time_t* JET_USER    timeout,
    void* JET_USER                data,
    pok_port_size_t* JET_USER     len)
{
    pok_port_queuing_t* port_queuing;
    int32_t ret;
    pok_thread_t* t;

    port_queuing = get_port_queuing(id);
    if(port_queuing == NULL) {
        return EBADF;
    }

    void* JET_KUSER k_data = jet_user_to_kernel(data,
        port_queuing->channel->max_message_size);
    if(k_data == NULL) {
        return EFAULT;
    }

    pok_port_size_t* JET_KUSER k_len = jet_user_to_kernel_typed(len);
    if(k_len == NULL) {
        return EFAULT;
    }

    const pok_time_t* JET_KUSER k_timeout =
        jet_user_to_kernel_typed_ro(timeout);
    if(k_timeout == NULL) {
        return EFAULT;
    }
    pok_time_t kernel_timeout = *k_timeout;

    if(port_queuing->direction != POK_PORT_DIRECTION_IN) {
        return ENOTSUP;
    }

    pok_preemption_local_disable();

    t = current_thread;

    /*
     * We need to specify notification flag when trying get message
     * from the channel.
     * 
     * One possible way is to not specify flag first time, and,
     * if receive fails, calculate flag for the second receive attempt.
     * 
     * But here we calculate flag for the first (and the only) receive attempt.
     * 
     * If ret is not EOK, it contains error code to be returned
     * if channel is currently empty. Otherwise waiting is allowed.
     */

    if(kernel_timeout == 0) {
        ret = ENOMSG;
    } else if(!thread_is_waiting_allowed()) {
        ret = EDEADLK;
    } else {
        ret = EOK;
    }

    pok_message_size_t message_size; // Only for call r_get_message().
    if(!pok_thread_wq_is_empty(&port_queuing->waiters) ||
        ((pok_channel_queuing_r_get_message(port_queuing->channel,
            &message_size,
            ret == EOK)) == NULL))
    {
        if(ret != EOK)
        {
            // Waiting is not allowed, but it is needed.
            *k_len = 0;
            goto err;
        }

        // Prepare to wait.
        t->wait_buffer.dest = k_data;

        pok_thread_wq_add_common(&port_queuing->waiters, t,
            port_queuing->discipline);

        thread_wait_common(t, kernel_timeout);

        goto out;
    }

    /* Message is ready in the buffer. */
    t->wait_buffer.dest = k_data;
    port_queuing_receive(port_queuing, t);

out:
    pok_preemption_local_enable(); // Possible wait here

    if ((t->wait_result == EOK) || (t->wait_result == EOVERFLOW)) {
        *k_len = t->wait_len;
    } else {
        // No message was received.
        *k_len = 0U;
    }

    return t->wait_result;

err:
    pok_preemption_local_enable();

    return ret;
}



/**
 * @funcname pok_port_queuing_send
 *
 * @description
 * Sends a message to a queuing port (SEND_QUEUING_MESSAGE): at once if there is
 * room and no thread waits before, otherwise the thread waits up to the timeout
 * (in the port's discipline).
 *
 * @params
 * @table
 * @row{id, pok_port_id_t, [in] The port ID.}
 * @row{data, const void * JET_USER, [in] Partition address of the message.}
 * @row{len, pok_port_size_t, [in] The message's length.}
 * @row{timeout, const pok_time_t * JET_USER, [in] Partition address of the
 *   timeout.}
 * @endtable
 *
 * @return The thread's wait result (EOK, ETIMEDOUT);
 *         EBADF for a bad ID; ENOTSUP for an IN port; EDEADLK if the
 *         thread may not wait; EINVAL for a bad length;
 *         EFAULT for a bad address; EAGAIN with no room and
 *         timeout 0.
 *
 * @globals
 * @table
 * @row{current_partition, pok_partition_t *, The running partition}
 * @endtable
 *
 * @locals
 * @table
 * @row{k_data, const void *, Kernel address of the message}
 * @row{k_timeout, const pok_time_t *, Kernel address of the timeout}
 * @row{kernel_timeout, pok_time_t, The timeout}
 * @row{port_queuing, pok_port_queuing_t *, The port}
 * @row{ret, int32_t, Whether the thread may wait}
 * @row{t, pok_thread_t *, The current thread}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_PORT_POK_PORT_QUEUING_SEND_01}: If a created queuing source
 *   port of the current partition has room at once (no process waits to send
 *   before the current one), @p pok_port_queuing_send() shall put the message
 *   at the end of its queue and return @p{EOK}.
 *   @traced_from{SRQ_JET_IPC_010}
 *   @traces_to{LLRQ_PORT_POK_PORT_QUEUING_SEND_07,
 *     LLRQ_PORT_POK_PORT_QUEUING_SEND_11}
 * - @hlrid{HLRQ_PORT_POK_PORT_QUEUING_SEND_02}: If the port has no room at
 *   once, the time-out is not 0 and the current process may wait,
 *   @p pok_port_queuing_send() shall make it wait for room up to the time-out.
 *   @traced_from{SRQ_JET_IPC_020}
 *   @traces_to{LLRQ_PORT_POK_PORT_QUEUING_SEND_10}
 * - @hlrid{HLRQ_PORT_POK_PORT_QUEUING_SEND_03}: @p pok_port_queuing_send()
 *   shall queue a waiting process in the discipline of the port.
 *   @traced_from{SRQ_JET_IPC_012}
 *   @traces_to{LLRQ_PORT_POK_PORT_QUEUING_SEND_10}
 * - @hlrid{HLRQ_PORT_POK_PORT_QUEUING_SEND_04}: If @p id is not a created
 *   queuing port of the current partition, @p pok_port_queuing_send() shall
 *   return @p{EBADF}.
 *   @traced_from{SRQ_JET_SYS_005}
 *   @traces_to{LLRQ_PORT_POK_PORT_QUEUING_SEND_01}
 * - @hlrid{HLRQ_PORT_POK_PORT_QUEUING_SEND_05}: If @p id is a created queuing
 *   source port of the current partition, @p len is from 1 to the maximum
 *   message size of its channel and the partition may not read @p len bytes at
 *   @p data or the time-out at @p timeout, @p pok_port_queuing_send() shall
 *   return @p{EFAULT}.
 *   @traced_from{SRQ_JET_MEM_006, SRQ_JET_MEM_016}
 *   @traces_to{LLRQ_PORT_POK_PORT_QUEUING_SEND_05,
 *     LLRQ_PORT_POK_PORT_QUEUING_SEND_06}
 * - @hlrid{HLRQ_PORT_POK_PORT_QUEUING_SEND_06}: If room comes for the message
 *   during the wait, @p pok_port_queuing_send() shall put the message at the
 *   end of the queue and return @p{EOK}.
 *   @traced_from{SRQ_JET_IPC_020}
 *   @traces_to{LLRQ_PORT_POK_PORT_QUEUING_SEND_10}
 * - @hlrid{HLRQ_PORT_POK_PORT_QUEUING_SEND_07}: If the time-out of the wait
 *   ends before there is room, @p pok_port_queuing_send() shall return
 *   @p{ETIMEDOUT} without putting the message into the port.
 *   @traced_from{SRQ_JET_IPC_020}
 *   @traces_to{LLRQ_PORT_POK_PORT_QUEUING_SEND_10}
 * - @hlrid{HLRQ_PORT_POK_PORT_QUEUING_SEND_08}: If @p id is a created queuing
 *   destination port of the current partition, @p pok_port_queuing_send() shall
 *   return @p{ENOTSUP}.
 *   @traced_from{SRQ_JET_SYS_005}
 *   @traces_to{LLRQ_PORT_POK_PORT_QUEUING_SEND_02}
 * - @hlrid{HLRQ_PORT_POK_PORT_QUEUING_SEND_09}: If @p id is a created queuing
 *   source port of the current partition and @p len is 0 or greater than the
 *   maximum message size of its channel, @p pok_port_queuing_send() shall
 *   return @p{EINVAL}.
 *   @traced_from{SRQ_JET_SYS_005}
 *   @traces_to{LLRQ_PORT_POK_PORT_QUEUING_SEND_03,
 *     LLRQ_PORT_POK_PORT_QUEUING_SEND_04}
 * - @hlrid{HLRQ_PORT_POK_PORT_QUEUING_SEND_10}: If the port has no room at once
 *   and the time-out is 0, @p pok_port_queuing_send() shall return
 *   @p{EAGAIN} without waiting.
 *   @traced_from{SRQ_JET_IPC_020}
 *   @traces_to{LLRQ_PORT_POK_PORT_QUEUING_SEND_08}
 * - @hlrid{HLRQ_PORT_POK_PORT_QUEUING_SEND_11}: If the port has no room at
 *   once, the time-out is not 0 and the current process may not wait,
 *   @p pok_port_queuing_send() shall return @p{EDEADLK} without waiting.
 *   @traced_from{SRQ_JET_THR_007}
 *   @traces_to{LLRQ_PORT_POK_PORT_QUEUING_SEND_09}
 *
 * @llr
 * - @llrid{LLRQ_PORT_POK_PORT_QUEUING_SEND_01}: If @p get_port_queuing()
 *   returns NULL for @p id, @p pok_port_queuing_send() shall return
 *   @p{EBADF}.
 *   @traced_from{HLRQ_PORT_POK_PORT_QUEUING_SEND_04}
 * - @llrid{LLRQ_PORT_POK_PORT_QUEUING_SEND_02}: If the port exists and its
 *   @p direction is not @p{POK_PORT_DIRECTION_OUT}, @p pok_port_queuing_send()
 *   shall return @p{ENOTSUP}.
 *   @traced_from{HLRQ_PORT_POK_PORT_QUEUING_SEND_08}
 * - @llrid{LLRQ_PORT_POK_PORT_QUEUING_SEND_03}: If @p direction is
 *   @p{POK_PORT_DIRECTION_OUT} and @p len is 0, @p pok_port_queuing_send()
 *   shall return @p{EINVAL}.
 *   @traced_from{HLRQ_PORT_POK_PORT_QUEUING_SEND_09}
 * - @llrid{LLRQ_PORT_POK_PORT_QUEUING_SEND_04}: If @p direction is
 *   @p{POK_PORT_DIRECTION_OUT} and @p len is greater than @p max_message_size
 *   of the channel, @p pok_port_queuing_send() shall return
 *   @p{EINVAL}.
 *   @traced_from{HLRQ_PORT_POK_PORT_QUEUING_SEND_09}
 * - @llrid{LLRQ_PORT_POK_PORT_QUEUING_SEND_05}: If these checks pass and
 *   @p jet_user_to_kernel_ro() returns NULL for @p data and @p len,
 *   @p pok_port_queuing_send() shall return @p{EFAULT}.
 *   @traced_from{HLRQ_PORT_POK_PORT_QUEUING_SEND_05}
 * - @llrid{LLRQ_PORT_POK_PORT_QUEUING_SEND_06}: If @p data is readable and
 *   @p jet_user_to_kernel_typed_ro() returns NULL for @p timeout,
 *   @p pok_port_queuing_send() shall return @p{EFAULT}.
 *   @traced_from{HLRQ_PORT_POK_PORT_QUEUING_SEND_05}
 * - @llrid{LLRQ_PORT_POK_PORT_QUEUING_SEND_07}: If these checks pass,
 *   @p pok_port_queuing_send() shall call @p pok_preemption_local_disable()
 *   before it reads the port and @p pok_preemption_local_enable() before it
 *   returns.
 *   @traced_from{HLRQ_PORT_POK_PORT_QUEUING_SEND_01}
 * - @llrid{LLRQ_PORT_POK_PORT_QUEUING_SEND_08}: If there is no room (@p
 *   pok_thread_wq_is_empty() returns false for @p waiters of the port, or
 *   @p pok_channel_queuing_s_get_message() returns NULL for its channel, with
 *   @p subscribe true if and only if the time-out is not 0 and
 *   @p thread_is_waiting_allowed() returns true) and the time-out (the value at
 *   @p timeout) is 0, @p pok_port_queuing_send() shall return
 *   @p{EAGAIN}.
 *   @traced_from{HLRQ_PORT_POK_PORT_QUEUING_SEND_10}
 * - @llrid{LLRQ_PORT_POK_PORT_QUEUING_SEND_09}: If there is no room
 *   (@p pok_thread_wq_is_empty() returns false for @p waiters of the port, or
 *   @p pok_channel_queuing_s_get_message() returns NULL for its channel, with
 *   @p subscribe true if and only if the time-out is not 0 and
 *   @p thread_is_waiting_allowed() returns true), the time-out is not 0 and
 *   @p thread_is_waiting_allowed() returns false, @p pok_port_queuing_send()
 *   shall return @p{EDEADLK}.
 *   @traced_from{HLRQ_PORT_POK_PORT_QUEUING_SEND_11}
 * - @llrid{LLRQ_PORT_POK_PORT_QUEUING_SEND_10}: If there is no room (@p
 *   pok_thread_wq_is_empty() returns false for @p waiters of the port, or
 *   @p pok_channel_queuing_s_get_message() returns NULL for its channel, with
 *   @p subscribe true if and only if the time-out is not 0 and
 *   @p thread_is_waiting_allowed() returns true), the time-out is not 0 and
 *   @p thread_is_waiting_allowed() returns true, @p pok_port_queuing_send()
 *   shall set @p wait_len of the current thread to @p len and its
 *   @p wait_buffer.src to the kernel address of @p data, call
 *   @p pok_thread_wq_add_common() with the waiters of the port, the thread and
 *   @p discipline of the port, then @p thread_wait_common() with the thread and
 *   the time-out, and return @p wait_result of the thread.
 *   @traced_from{HLRQ_PORT_POK_PORT_QUEUING_SEND_02,
 *     HLRQ_PORT_POK_PORT_QUEUING_SEND_03, HLRQ_PORT_POK_PORT_QUEUING_SEND_06,
 *     HLRQ_PORT_POK_PORT_QUEUING_SEND_07}
 * - @llrid{LLRQ_PORT_POK_PORT_QUEUING_SEND_11}: If @p pok_thread_wq_is_empty()
 *   returns true for the waiters and @p pok_channel_queuing_s_get_message()
 *   returns a message, @p pok_port_queuing_send() shall set @p wait_len of the
 *   current thread to @p len and its @p wait_buffer.src to the kernel address
 *   of @p data, call @p port_queuing_send() with the port and the thread, and
 *   return @p wait_result of the thread.
 *   @traced_from{HLRQ_PORT_POK_PORT_QUEUING_SEND_01}
 *
 * @design
 * 1. Set @p t to @p{current_thread}.
 *    @llrref{LLRQ_PORT_POK_PORT_QUEUING_SEND_10},
 *    @llrref{LLRQ_PORT_POK_PORT_QUEUING_SEND_11}
 * 2. Call @p get_port_queuing() with the argument @p id, and store the result
 *    in @p port_queuing. @llrref{LLRQ_PORT_POK_PORT_QUEUING_SEND_01}
 * 3. If @p port_queuing is NULL: @llrref{LLRQ_PORT_POK_PORT_QUEUING_SEND_01}
 *    1. Return @p{EBADF}.
 * 4. If @p{port_queuing->direction} is not equal to @p{POK_PORT_DIRECTION_OUT}:
 *    @llrref{LLRQ_PORT_POK_PORT_QUEUING_SEND_02}
 *    1. Return @p{ENOTSUP}.
 * 5. If @p len is equal to @p{0U}: @llrref{LLRQ_PORT_POK_PORT_QUEUING_SEND_03}
 *    1. Return @p{EINVAL}.
 * 6. If @p len is greater than @p{port_queuing->channel->max_message_size}:
 *    @llrref{LLRQ_PORT_POK_PORT_QUEUING_SEND_04}
 *    1. Return @p{EINVAL}.
 * 7. Call @p jet_user_to_kernel_ro() with the arguments @p data and @p len, and
 *    store the result in @p k_data. @llrref{LLRQ_PORT_POK_PORT_QUEUING_SEND_05}
 * 8. If @p k_data is NULL: @llrref{LLRQ_PORT_POK_PORT_QUEUING_SEND_05}
 *    1. Return @p{EFAULT}.
 * 9. Set @p k_timeout to @p{jet_user_to_kernel_typed_ro(timeout)}.
 *    @llrref{LLRQ_PORT_POK_PORT_QUEUING_SEND_06}
 * 10. If @p k_timeout is NULL: @llrref{LLRQ_PORT_POK_PORT_QUEUING_SEND_06}
 *     1. Return @p{EFAULT}.
 * 11. Set @p kernel_timeout to the value at @p k_timeout.
 *     @llrref{LLRQ_PORT_POK_PORT_QUEUING_SEND_08},
 *     @llrref{LLRQ_PORT_POK_PORT_QUEUING_SEND_09},
 *     @llrref{LLRQ_PORT_POK_PORT_QUEUING_SEND_10}
 * 12. Call @p pok_preemption_local_disable().
 *     @llrref{LLRQ_PORT_POK_PORT_QUEUING_SEND_07}
 * 13. If @p kernel_timeout is equal to @p 0:
 *     @llrref{LLRQ_PORT_POK_PORT_QUEUING_SEND_08}
 *     1. Set @p ret to @p{EAGAIN}.
 * 14. Otherwise, if @p thread_is_waiting_allowed() is false:
 *     @llrref{LLRQ_PORT_POK_PORT_QUEUING_SEND_09}
 *     1. Set @p ret to @p{EDEADLK}.
 * 15. Otherwise: @llrref{LLRQ_PORT_POK_PORT_QUEUING_SEND_10}
 *     1. Set @p ret to @p{EOK}.
 * 16. If @p{pok_thread_wq_is_empty(&port_queuing->waiters)} is false or
 *     @p{pok_channel_queuing_s_get_message(port_queuing->channel, ret ==}
 *     @p{EOK)} is NULL: @llrref{LLRQ_PORT_POK_PORT_QUEUING_SEND_08},
 *     @llrref{LLRQ_PORT_POK_PORT_QUEUING_SEND_09},
 *     @llrref{LLRQ_PORT_POK_PORT_QUEUING_SEND_10}
 *     1. If @p ret is not equal to @p{EOK}:
 *        @llrref{LLRQ_PORT_POK_PORT_QUEUING_SEND_08},
 *        @llrref{LLRQ_PORT_POK_PORT_QUEUING_SEND_09}
 *        1. Go to the label @p err.
 *     2. Set @p{t->wait_len} to @p len.
 *        @llrref{LLRQ_PORT_POK_PORT_QUEUING_SEND_10}
 *     3. Set @p{t->wait_buffer.src} to @p k_data.
 *        @llrref{LLRQ_PORT_POK_PORT_QUEUING_SEND_10}
 *     4. Call @p pok_thread_wq_add_common() with the arguments the address of
 *        @p{port_queuing->waiters}, @p t and @p{port_queuing->discipline}.
 *        @llrref{LLRQ_PORT_POK_PORT_QUEUING_SEND_10}
 *     5. Call @p thread_wait_common() with the arguments @p t and
 *        @p kernel_timeout. @llrref{LLRQ_PORT_POK_PORT_QUEUING_SEND_10}
 *     6. Go to the label @p out. @llrref{LLRQ_PORT_POK_PORT_QUEUING_SEND_10}
 * 17. Set @p{t->wait_len} to @p len.
 *     @llrref{LLRQ_PORT_POK_PORT_QUEUING_SEND_11}
 * 18. Set @p{t->wait_buffer.src} to @p k_data.
 *     @llrref{LLRQ_PORT_POK_PORT_QUEUING_SEND_11}
 * 19. Call @p port_queuing_send() with the arguments @p port_queuing and @p t.
 *     @llrref{LLRQ_PORT_POK_PORT_QUEUING_SEND_11}
 * 20. Label @p{out}: @llrref{LLRQ_PORT_POK_PORT_QUEUING_SEND_10},
 *     @llrref{LLRQ_PORT_POK_PORT_QUEUING_SEND_11}
 * 21. Call @p pok_preemption_local_enable().
 *     @llrref{LLRQ_PORT_POK_PORT_QUEUING_SEND_07}
 * 22. Return @p{t->wait_result}. @llrref{LLRQ_PORT_POK_PORT_QUEUING_SEND_10},
 *     @llrref{LLRQ_PORT_POK_PORT_QUEUING_SEND_11}
 * 23. Label @p{err}: @llrref{LLRQ_PORT_POK_PORT_QUEUING_SEND_08},
 *     @llrref{LLRQ_PORT_POK_PORT_QUEUING_SEND_09}
 * 24. Call @p pok_preemption_local_enable().
 *     @llrref{LLRQ_PORT_POK_PORT_QUEUING_SEND_07}
 * 25. Return @p ret. @llrref{LLRQ_PORT_POK_PORT_QUEUING_SEND_08},
 *     @llrref{LLRQ_PORT_POK_PORT_QUEUING_SEND_09}
 *
 * @calls
 * - get_port_queuing()
 * - jet_user_to_kernel_ro()
 * - pok_preemption_local_disable()
 * - thread_is_waiting_allowed()
 * - pok_thread_wq_is_empty()
 * - pok_channel_queuing_s_get_message()
 * - pok_thread_wq_add_common()
 * - thread_wait_common()
 * - port_queuing_send()
 * - pok_preemption_local_enable()
 */
int32_t pok_port_queuing_send(
    pok_port_id_t               id,
    const void* JET_USER          data,
    pok_port_size_t             len,
    const pok_time_t* JET_USER    timeout)
{
    pok_port_queuing_t* port_queuing;
    int32_t ret;
    pok_thread_t* t = current_thread;

    port_queuing = get_port_queuing(id);

    if(port_queuing == NULL) {
        return EBADF;
    }

    if(port_queuing->direction != POK_PORT_DIRECTION_OUT) {
        return ENOTSUP;
    }

    if(len == 0U) {
        return EINVAL;
    }

    // error should be INVALID_CONFIG
    if(len > port_queuing->channel->max_message_size) {
        return EINVAL;
    }

    const void* JET_KUSER k_data = jet_user_to_kernel_ro(data, len);
    if(k_data == NULL) {
        return EFAULT;
    }

    const pok_time_t* JET_KUSER k_timeout =
        jet_user_to_kernel_typed_ro(timeout);
    if(k_timeout == NULL) {
        return EFAULT;
    }

    pok_time_t kernel_timeout = *k_timeout;

    pok_preemption_local_disable();

    /*
     * We need to specify notification flag when trying to send message
     * into the channel.
     *
     * One possible way is to not specify flag first time, and,
     * if send fails, calculate flag for the second receive attempt.
     * 
     * But here we calculate flag for the first (and the only) receive attempt.
     * 
     * If ret is not EOK, it contains error code to be returned
     * if channel is currently full. Otherwise waiting is allowed.
     */

    if(kernel_timeout == 0) {
        ret = EAGAIN;
    } else if(!thread_is_waiting_allowed()) {
        ret = EDEADLK;
    } else {
        ret = EOK;
    }

    if(!pok_thread_wq_is_empty(&port_queuing->waiters)
        || (pok_channel_queuing_s_get_message(port_queuing->channel,
                                              ret == EOK) == NULL))
    {
        if(ret != EOK)
        {
            // Waiting is not allowed, but it is needed.
            goto err;
        }

        // Prepare to wait.
        t->wait_len = len;
        t->wait_buffer.src = k_data;

        pok_thread_wq_add_common(&port_queuing->waiters, t,
            port_queuing->discipline);

        thread_wait_common(t, kernel_timeout);

        goto out;
    }
    /* There is place for message in the buffer. */
    t->wait_len = len;
    t->wait_buffer.src = k_data;

    port_queuing_send(port_queuing, t);

out:
    pok_preemption_local_enable(); // Possible wait here

    return t->wait_result;

err:
    pok_preemption_local_enable();
    return ret;
}


/**
 * @funcname pok_port_queuing_status
 *
 * @description
 * Gives the status of a queuing port (GET_QUEUING_PORT_STATUS): message size,
 * direction, waiting threads, maximum and current number of messages.
 *
 * @params
 * @table
 * @row{id, pok_port_id_t, [in] The port ID.}
 * @row{status, pok_port_queuing_status_t * JET_USER, [out] Partition address of
 *   the status.}
 * @endtable
 *
 * @return EOK; EFAULT for a bad address; EBADF for
 *         a bad ID.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{channel, pok_channel_queuing_t *, Its channel}
 * @row{k_status, pok_port_queuing_status_t *, Kernel address of the status}
 * @row{port_queuing, pok_port_queuing_t *, The port}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_PORT_POK_PORT_QUEUING_STATUS_01}: If the partition may write
 *   the status at @p status and @p id is a created queuing port of the current
 *   partition, @p pok_port_queuing_status() shall store there the maximum
 *   message size, the direction, the number of waiting processes and the
 *   maximum and present number of messages of the port, and return
 *   @p{EOK}.
 *   @traced_from{SRQ_JET_IPC_003}
 *   @traces_to{LLRQ_PORT_POK_PORT_QUEUING_STATUS_03,
 *     LLRQ_PORT_POK_PORT_QUEUING_STATUS_04,
 *     LLRQ_PORT_POK_PORT_QUEUING_STATUS_05}
 * - @hlrid{HLRQ_PORT_POK_PORT_QUEUING_STATUS_02}: If the partition may not
 *   write the status at @p status, @p pok_port_queuing_status() shall return
 *   @p{EFAULT}.
 *   @traced_from{SRQ_JET_MEM_006, SRQ_JET_MEM_016}
 *   @traces_to{LLRQ_PORT_POK_PORT_QUEUING_STATUS_01}
 * - @hlrid{HLRQ_PORT_POK_PORT_QUEUING_STATUS_03}: If the partition may write
 *   the status at @p status and @p id is not a created queuing port of the
 *   current partition, @p pok_port_queuing_status() shall return
 *   @p{EBADF}.
 *   @traced_from{SRQ_JET_SYS_005}
 *   @traces_to{LLRQ_PORT_POK_PORT_QUEUING_STATUS_02}
 *
 * @llr
 * - @llrid{LLRQ_PORT_POK_PORT_QUEUING_STATUS_01}: If
 *   @p jet_user_to_kernel_typed() returns NULL for @p status,
 *   @p pok_port_queuing_status() shall return @p{EFAULT}.
 *   @traced_from{HLRQ_PORT_POK_PORT_QUEUING_STATUS_02}
 * - @llrid{LLRQ_PORT_POK_PORT_QUEUING_STATUS_02}: If @p status is writable and
 *   @p get_port_queuing() returns NULL for @p id, @p pok_port_queuing_status()
 *   shall return @p{EBADF}.
 *   @traced_from{HLRQ_PORT_POK_PORT_QUEUING_STATUS_03}
 * - @llrid{LLRQ_PORT_POK_PORT_QUEUING_STATUS_03}: If both give an address,
 *   @p pok_port_queuing_status() shall set @p max_message_size of the status to
 *   that of the channel and @p direction to that of the port, then call
 *   @p pok_preemption_local_disable(), set @p waiting_processes to the result
 *   of @p pok_thread_wq_get_nwaits() for the waiters of the port, set the
 *   numbers of messages as below, call @p pok_preemption_local_enable() and
 *   return @p{EOK}.
 *   @traced_from{HLRQ_PORT_POK_PORT_QUEUING_STATUS_01}
 * - @llrid{LLRQ_PORT_POK_PORT_QUEUING_STATUS_04}: If @p direction of the port
 *   is @p{POK_PORT_DIRECTION_IN}, @p pok_port_queuing_status() shall set
 *   @p max_nb_message of the status to @p recv.max_nb_message of the channel
 *   and @p nb_message to the result of @p pok_channel_queuing_r_n_messages().
 *   @traced_from{HLRQ_PORT_POK_PORT_QUEUING_STATUS_01}
 * - @llrid{LLRQ_PORT_POK_PORT_QUEUING_STATUS_05}: If @p direction of the port
 *   is not @p{POK_PORT_DIRECTION_IN}, @p pok_port_queuing_status() shall set
 *   @p max_nb_message of the status to @p send.max_nb_message of the channel
 *   and @p nb_message to the result of @p pok_channel_queuing_s_n_messages().
 *   @traced_from{HLRQ_PORT_POK_PORT_QUEUING_STATUS_01}
 *
 * @design
 * 1. Set @p k_status to @p{jet_user_to_kernel_typed(status)}.
 *    @llrref{LLRQ_PORT_POK_PORT_QUEUING_STATUS_01}
 * 2. If @p k_status is NULL: @llrref{LLRQ_PORT_POK_PORT_QUEUING_STATUS_01}
 *    1. Return @p{EFAULT}.
 * 3. Call @p get_port_queuing() with the argument @p id, and store the result
 *    in @p port_queuing. @llrref{LLRQ_PORT_POK_PORT_QUEUING_STATUS_02}
 * 4. If @p port_queuing is NULL: @llrref{LLRQ_PORT_POK_PORT_QUEUING_STATUS_02}
 *    1. Return @p{EBADF}.
 * 5. Set @p channel to @p{port_queuing->channel}.
 *    @llrref{LLRQ_PORT_POK_PORT_QUEUING_STATUS_03}
 * 6. Set @p{k_status->max_message_size} to @p{channel->max_message_size}.
 *    @llrref{LLRQ_PORT_POK_PORT_QUEUING_STATUS_03}
 * 7. Set @p{k_status->direction} to @p{port_queuing->direction}.
 *    @llrref{LLRQ_PORT_POK_PORT_QUEUING_STATUS_03}
 * 8. Call @p pok_preemption_local_disable().
 *    @llrref{LLRQ_PORT_POK_PORT_QUEUING_STATUS_03}
 * 9. Call @p pok_thread_wq_get_nwaits() with the address of
 *    @p{port_queuing->waiters}, and store the result in
 *    @p{k_status->waiting_processes}.
 *    @llrref{LLRQ_PORT_POK_PORT_QUEUING_STATUS_03}
 * 10. If @p{port_queuing->direction} is equal to @p{POK_PORT_DIRECTION_IN}:
 *     @llrref{LLRQ_PORT_POK_PORT_QUEUING_STATUS_04}
 *     1. Set @p{k_status->max_nb_message} to @p{channel->recv.max_nb_message}.
 *     2. Call @p pok_channel_queuing_r_n_messages() with the argument
 *        @p channel, and store the result in @p{k_status->nb_message}.
 * 11. Otherwise: @llrref{LLRQ_PORT_POK_PORT_QUEUING_STATUS_05}
 *     1. Set @p{k_status->max_nb_message} to @p{channel->send.max_nb_message}.
 *     2. Call @p pok_channel_queuing_s_n_messages() with the argument
 *        @p channel, and store the result in @p{k_status->nb_message}.
 * 12. Call @p pok_preemption_local_enable().
 *     @llrref{LLRQ_PORT_POK_PORT_QUEUING_STATUS_03}
 * 13. Return @p{EOK}. @llrref{LLRQ_PORT_POK_PORT_QUEUING_STATUS_03}
 *
 * @calls
 * - jet_user_to_kernel()
 * - get_port_queuing()
 * - pok_preemption_local_disable()
 * - pok_thread_wq_get_nwaits()
 * - pok_channel_queuing_r_n_messages()
 * - pok_channel_queuing_s_n_messages()
 * - pok_preemption_local_enable()
 */
int32_t pok_port_queuing_status(
    pok_port_id_t               id,
    pok_port_queuing_status_t * JET_USER status)
{
    pok_port_queuing_t* port_queuing;
    pok_channel_queuing_t* channel;

    pok_port_queuing_status_t* JET_KUSER k_status =
        jet_user_to_kernel_typed(status);
    if(k_status == NULL) {
        return EFAULT;
    }

    port_queuing = get_port_queuing(id);

    if(port_queuing == NULL) {
        return EBADF;
    }

    channel = port_queuing->channel;

    k_status->max_message_size = channel->max_message_size;
    k_status->direction = port_queuing->direction;

    pok_preemption_local_disable();

    k_status->waiting_processes = pok_thread_wq_get_nwaits(&port_queuing->waiters);

    if(port_queuing->direction == POK_PORT_DIRECTION_IN) {
        k_status->max_nb_message = channel->recv.max_nb_message;
        k_status->nb_message = pok_channel_queuing_r_n_messages(channel);
    }
    else {
        /* port_queuing->direction == POK_PORT_DIRECTION_OUT */
        k_status->max_nb_message = channel->send.max_nb_message;
        k_status->nb_message = pok_channel_queuing_s_n_messages(channel);
    }

    pok_preemption_local_enable();

    return EOK;
}

/**
 * @funcname pok_port_queuing_id
 *
 * @description
 * Gives the ID of a created queuing port by its name (GET_QUEUING_PORT_ID).
 *
 * @params
 * @table
 * @row{name, const char * JET_USER, [in] Partition address of the name.}
 * @row{id, pok_port_id_t * JET_USER, [out] Partition address of the result.}
 * @endtable
 *
 * @return EOK; EFAULT for a bad address;
 *         ENOENT if there is no such created port.
 *
 * @globals
 * @table
 * @row{current_partition, pok_partition_t *, The running partition}
 * @endtable
 *
 * @locals
 * @table
 * @row{k_id, pok_port_id_t *, Kernel address of the result}
 * @row{k_name, const char *, Kernel address of the name}
 * @row{port_queuing, pok_port_queuing_t *, The port}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_PORT_POK_PORT_QUEUING_ID_01}: If the partition may read @p name
 *   and write @p id, and the queuing port of the current partition with the
 *   name @p name is created, @p pok_port_queuing_id() shall store its
 *   identifier at @p id and return @p{EOK}.
 *   @traced_from{SRQ_JET_IPC_003}
 *   @traces_to{LLRQ_PORT_POK_PORT_QUEUING_ID_05}
 * - @hlrid{HLRQ_PORT_POK_PORT_QUEUING_ID_02}: If the partition may not read
 *   @p{MAX_NAME_LENGTH} bytes at @p name or may not write the identifier at
 *   @p id, @p pok_port_queuing_id() shall return @p{EFAULT}.
 *   @traced_from{SRQ_JET_MEM_006, SRQ_JET_MEM_016}
 *   @traces_to{LLRQ_PORT_POK_PORT_QUEUING_ID_01,
 *     LLRQ_PORT_POK_PORT_QUEUING_ID_02}
 * - @hlrid{HLRQ_PORT_POK_PORT_QUEUING_ID_03}: If the partition may read @p name
 *   and write @p id, and no created queuing port of the current partition has
 *   the name @p name, @p pok_port_queuing_id() shall return
 *   @p{ENOENT}.
 *   @traced_from{SRQ_JET_IPC_003}
 *   @traces_to{LLRQ_PORT_POK_PORT_QUEUING_ID_03,
 *     LLRQ_PORT_POK_PORT_QUEUING_ID_04}
 *
 * @llr
 * - @llrid{LLRQ_PORT_POK_PORT_QUEUING_ID_01}: If @p jet_user_to_kernel_ro()
 *   returns NULL for @p name and @p{MAX_NAME_LENGTH}, @p pok_port_queuing_id()
 *   shall return @p{EFAULT}.
 *   @traced_from{HLRQ_PORT_POK_PORT_QUEUING_ID_02}
 * - @llrid{LLRQ_PORT_POK_PORT_QUEUING_ID_02}: If the name is readable and
 *   @p jet_user_to_kernel_typed() returns NULL for @p id,
 *   @p pok_port_queuing_id() shall return @p{EFAULT}.
 *   @traced_from{HLRQ_PORT_POK_PORT_QUEUING_ID_02}
 * - @llrid{LLRQ_PORT_POK_PORT_QUEUING_ID_03}: If both conversions give an
 *   address and @p find_port_queuing() returns NULL, @p pok_port_queuing_id()
 *   shall return @p{ENOENT}.
 *   @traced_from{HLRQ_PORT_POK_PORT_QUEUING_ID_03}
 * - @llrid{LLRQ_PORT_POK_PORT_QUEUING_ID_04}: If @p find_port_queuing() returns
 *   a port whose @p is_created is false, @p pok_port_queuing_id() shall return
 *   @p{ENOENT}.
 *   @traced_from{HLRQ_PORT_POK_PORT_QUEUING_ID_03}
 * - @llrid{LLRQ_PORT_POK_PORT_QUEUING_ID_05}: If @p find_port_queuing() returns
 *   a port whose @p is_created is true, @p pok_port_queuing_id() shall store
 *   its index in @p ports_queuing of the partition at @p id and return
 *   @p{EOK}.
 *   @traced_from{HLRQ_PORT_POK_PORT_QUEUING_ID_01}
 *
 * @design
 * 1. Call @p jet_user_to_kernel_ro() with the arguments @p name and
 *    @p{MAX_NAME_LENGTH}, and store the result in @p k_name.
 *    @llrref{LLRQ_PORT_POK_PORT_QUEUING_ID_01}
 * 2. If @p k_name is NULL: @llrref{LLRQ_PORT_POK_PORT_QUEUING_ID_01}
 *    1. Return @p{EFAULT}.
 * 3. Set @p k_id to @p{jet_user_to_kernel_typed(id)}.
 *    @llrref{LLRQ_PORT_POK_PORT_QUEUING_ID_02}
 * 4. If @p k_id is NULL: @llrref{LLRQ_PORT_POK_PORT_QUEUING_ID_02}
 *    1. Return @p{EFAULT}.
 * 5. Call @p find_port_queuing() with the argument @p k_name, and store the
 *    result in @p port_queuing. @llrref{LLRQ_PORT_POK_PORT_QUEUING_ID_03}
 * 6. If @p port_queuing is NULL: @llrref{LLRQ_PORT_POK_PORT_QUEUING_ID_03}
 *    1. Return @p{ENOENT}.
 * 7. If @p{port_queuing->is_created} is false:
 *    @llrref{LLRQ_PORT_POK_PORT_QUEUING_ID_04}
 *    1. Return @p{ENOENT}.
 * 8. Set @p{*k_id} to
 *    @p{port_queuing - current_partition_arinc->ports_queuing}.
 *    @llrref{LLRQ_PORT_POK_PORT_QUEUING_ID_05}
 * 9. Return @p{EOK}. @llrref{LLRQ_PORT_POK_PORT_QUEUING_ID_05}
 *
 * @calls
 * - jet_user_to_kernel_ro()
 * - jet_user_to_kernel()
 * - find_port_queuing()
 */
int32_t pok_port_queuing_id(
    const char* JET_USER name,
    pok_port_id_t* JET_USER id)
{
    pok_port_queuing_t* port_queuing;

    const char* JET_KUSER k_name = jet_user_to_kernel_ro(name, MAX_NAME_LENGTH);
    if(k_name == NULL) {
        return EFAULT;
    }

    pok_port_id_t* JET_KUSER k_id = jet_user_to_kernel_typed(id);
    if(k_id == NULL) {
        return EFAULT;
    }

    port_queuing = find_port_queuing(k_name);

    if(port_queuing == NULL) {
        return ENOENT;
    }
    if(!port_queuing->is_created) {
        return ENOENT;
    }

    *k_id = port_queuing - current_partition_arinc->ports_queuing;

    return EOK;
}

/**
 * @funcname pok_port_queuing_clear
 *
 * @description
 * Discards the messages of a queuing IN port (CLEAR_QUEUING_PORT). The messages
 * that the source port of its channel still holds are not discarded: they come
 * next. A process that waits on the port goes on waiting.
 *
 * @params
 * @table
 * @row{id, pok_port_id_t, [in] The port ID.}
 * @endtable
 *
 * @return EOK; EBADF for a bad ID; ENOTSUP for an OUT
 *         port.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{port_queuing, pok_port_queuing_t *, The port}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_PORT_POK_PORT_QUEUING_CLEAR_01}: If @p id is a created queuing
 *   destination port of the current partition, @p pok_port_queuing_clear()
 *   shall discard its messages and return @p{EOK}.
 *   @traced_from{SRQ_JET_IPC_015}
 *   @traces_to{LLRQ_PORT_POK_PORT_QUEUING_CLEAR_03}
 * - @hlrid{HLRQ_PORT_POK_PORT_QUEUING_CLEAR_02}: If @p id is not a created
 *   queuing port of the current partition, @p pok_port_queuing_clear() shall
 *   return @p{EBADF}.
 *   @traced_from{SRQ_JET_SYS_005}
 *   @traces_to{LLRQ_PORT_POK_PORT_QUEUING_CLEAR_01}
 * - @hlrid{HLRQ_PORT_POK_PORT_QUEUING_CLEAR_03}: If @p id is a created queuing
 *   source port of the current partition, @p pok_port_queuing_clear() shall
 *   return @p{ENOTSUP} without discarding messages.
 *   @traced_from{SRQ_JET_SYS_005}
 *   @traces_to{LLRQ_PORT_POK_PORT_QUEUING_CLEAR_02}
 * - @hlrid{HLRQ_PORT_POK_PORT_QUEUING_CLEAR_04}: If @p id is a created queuing
 *   destination port of the current partition, @p pok_port_queuing_clear()
 *   shall give it, in place of the messages discarded, those that the source
 *   port of its channel holds, as many as it has room for.
 *   @traced_from{SRQ_JET_IPC_023}
 *   @traces_to{LLRQ_PORT_POK_PORT_QUEUING_CLEAR_03}
 * - @hlrid{HLRQ_PORT_POK_PORT_QUEUING_CLEAR_05}: If @p id is a created queuing
 *   destination port of the current partition that processes wait on,
 *   @p pok_port_queuing_clear() shall let them wait for the next message.
 *   @traced_from{SRQ_JET_IPC_013}
 *   @traces_to{LLRQ_PORT_POK_PORT_QUEUING_CLEAR_03}
 *
 * @llr
 * - @llrid{LLRQ_PORT_POK_PORT_QUEUING_CLEAR_01}: If @p get_port_queuing()
 *   returns NULL for @p id, @p pok_port_queuing_clear() shall return
 *   @p{EBADF}.
 *   @traced_from{HLRQ_PORT_POK_PORT_QUEUING_CLEAR_02}
 * - @llrid{LLRQ_PORT_POK_PORT_QUEUING_CLEAR_02}: If the port exists and its
 *   @p direction is not @p{POK_PORT_DIRECTION_IN}, @p pok_port_queuing_clear()
 *   shall return @p{ENOTSUP}.
 *   @traced_from{HLRQ_PORT_POK_PORT_QUEUING_CLEAR_03}
 * - @llrid{LLRQ_PORT_POK_PORT_QUEUING_CLEAR_03}: If @p direction is
 *   @p{POK_PORT_DIRECTION_IN}, @p pok_port_queuing_clear() shall call
 *   @p pok_preemption_local_disable(), @p pok_channel_queuing_r_clear() with
 *   the channel, and @p pok_preemption_local_enable(), and return @p{EOK}.
 *   @traced_from{HLRQ_PORT_POK_PORT_QUEUING_CLEAR_01,
 *     HLRQ_PORT_POK_PORT_QUEUING_CLEAR_04,
 *     HLRQ_PORT_POK_PORT_QUEUING_CLEAR_05}
 *
 * @design
 * 1. Call @p get_port_queuing() with the argument @p id, and store the result
 *    in @p port_queuing. @llrref{LLRQ_PORT_POK_PORT_QUEUING_CLEAR_01}
 * 2. If @p port_queuing is NULL: @llrref{LLRQ_PORT_POK_PORT_QUEUING_CLEAR_01}
 *    1. Return @p{EBADF}.
 * 3. If @p{port_queuing->direction} is not equal to @p{POK_PORT_DIRECTION_IN}:
 *    @llrref{LLRQ_PORT_POK_PORT_QUEUING_CLEAR_02}
 *    1. Return @p{ENOTSUP}.
 * 4. Call @p pok_preemption_local_disable().
 *    @llrref{LLRQ_PORT_POK_PORT_QUEUING_CLEAR_03}
 * 5. Call @p pok_channel_queuing_r_clear() with the argument
 *    @p{port_queuing->channel}. @llrref{LLRQ_PORT_POK_PORT_QUEUING_CLEAR_03}
 * 6. Call @p pok_preemption_local_enable().
 *    @llrref{LLRQ_PORT_POK_PORT_QUEUING_CLEAR_03}
 * 7. Return @p{EOK}. @llrref{LLRQ_PORT_POK_PORT_QUEUING_CLEAR_03}
 *
 * @calls
 * - get_port_queuing()
 * - pok_preemption_local_disable()
 * - pok_channel_queuing_r_clear()
 * - pok_preemption_local_enable()
 */
int32_t pok_port_queuing_clear(pok_port_id_t id)
{
    pok_port_queuing_t* port_queuing = get_port_queuing(id);

    if(port_queuing == NULL) {
        return EBADF;
    }

    if(port_queuing->direction != POK_PORT_DIRECTION_IN) {
        return ENOTSUP;
    }

    pok_preemption_local_disable();
    pok_channel_queuing_r_clear(port_queuing->channel);
    pok_preemption_local_enable();

    return EOK;
}

/**
 * @funcname find_port_sampling
 *
 * @description
 * Finds a sampling port of the current partition by name (case insensitive).
 *
 * @params
 * @table
 * @row{k_name, const char * JET_KUSER, [in] The name, in kernel memory.}
 * @endtable
 *
 * @return The port, or NULL.
 *
 * @globals
 * @table
 * @row{current_partition, pok_partition_t *, The running partition}
 * @endtable
 *
 * @locals
 * @table
 * @row{kernel_name, char[30], A copy of the name}
 * @row{port_sampling, pok_port_sampling_t *, The port looked at}
 * @row{ports_sampling_end, pok_port_sampling_t *, The end of the partition's
 *   sampling ports}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_PORT_FIND_PORT_SAMPLING_01}: If a sampling port of the current
 *   partition in the configuration has the name @p name, without regard to
 *   case, @p find_port_sampling() shall return the first such port.
 *   @traced_from{SRQ_JET_IPC_002, SRQ_JET_IPC_017, SRQ_JET_CFG_004}
 *   @traces_to{LLRQ_PORT_FIND_PORT_SAMPLING_01,
 *     LLRQ_PORT_FIND_PORT_SAMPLING_02}
 * - @hlrid{HLRQ_PORT_FIND_PORT_SAMPLING_02}: If no sampling port of the current
 *   partition in the configuration has the name @p name, without regard to
 *   case, @p find_port_sampling() shall return @p NULL.
 *   @traced_from{SRQ_JET_IPC_002, SRQ_JET_IPC_017, SRQ_JET_CFG_004}
 *   @traces_to{LLRQ_PORT_FIND_PORT_SAMPLING_03}
 *
 * @llr
 * - @llrid{LLRQ_PORT_FIND_PORT_SAMPLING_01}: @p find_port_sampling() shall copy
 *   the @p{MAX_NAME_LENGTH} bytes at @p k_name to a kernel buffer with
 *   @p memcpy() before it compares them.
 *   @traced_from{HLRQ_PORT_FIND_PORT_SAMPLING_01}
 * - @llrid{LLRQ_PORT_FIND_PORT_SAMPLING_02}: If @p pok_compare_names() returns
 *   0 for @p name of one of the @p nports_sampling elements of
 *   @p ports_sampling of the partition and the buffer, @p find_port_sampling()
 *   shall return the address of the first such port.
 *   @traced_from{HLRQ_PORT_FIND_PORT_SAMPLING_01}
 * - @llrid{LLRQ_PORT_FIND_PORT_SAMPLING_03}: If @p pok_compare_names() returns
 *   a value other than 0 for each of them, @p find_port_sampling() shall return
 *   NULL.
 *   @traced_from{HLRQ_PORT_FIND_PORT_SAMPLING_02}
 *
 * @design
 * 1. Set @p port_sampling to @p{current_partition_arinc->ports_sampling}.
 *    @llrref{LLRQ_PORT_FIND_PORT_SAMPLING_02},
 *    @llrref{LLRQ_PORT_FIND_PORT_SAMPLING_03}
 * 2. Set @p ports_sampling_end to
 *    @p{port_sampling + current_partition_arinc->nports_sampling}.
 *    @llrref{LLRQ_PORT_FIND_PORT_SAMPLING_02},
 *    @llrref{LLRQ_PORT_FIND_PORT_SAMPLING_03}
 * 3. Call @p memcpy() with the arguments @p kernel_name, @p k_name and
 *    @p{MAX_NAME_LENGTH}. @llrref{LLRQ_PORT_FIND_PORT_SAMPLING_01}
 * 4. While @p port_sampling is less than @p ports_sampling_end, repeat (after
 *    each pass: increment @p port_sampling):
 *    @llrref{LLRQ_PORT_FIND_PORT_SAMPLING_02},
 *    @llrref{LLRQ_PORT_FIND_PORT_SAMPLING_03}
 *    1. If @p{pok_compare_names(port_sampling->name, kernel_name)} is equal to
 *       @p 0: @llrref{LLRQ_PORT_FIND_PORT_SAMPLING_02}
 *       1. Return @p port_sampling.
 * 5. Return @p NULL. @llrref{LLRQ_PORT_FIND_PORT_SAMPLING_03}
 *
 * @calls
 * - memcpy()
 * - pok_compare_names()
 */
static pok_port_sampling_t* find_port_sampling(const char* JET_KUSER k_name)
{
    char kernel_name[MAX_NAME_LENGTH];

    pok_port_sampling_t* port_sampling =
        current_partition_arinc->ports_sampling;

    pok_port_sampling_t* ports_sampling_end =
        port_sampling + current_partition_arinc->nports_sampling;

    (void) memcpy(kernel_name, k_name, MAX_NAME_LENGTH);

    for(; port_sampling < ports_sampling_end; port_sampling++)
    {
        if(pok_compare_names(port_sampling->name, kernel_name) == 0) {
            return port_sampling;
        }
    }

    return NULL;
}


/**
 * @funcname get_port_sampling
 *
 * @description
 * Returns a created sampling port of the current partition by its ID.
 *
 * @params
 * @table
 * @row{id, pok_port_id_t, [in] The port ID.}
 * @endtable
 *
 * @return The port, or NULL if the ID is bad or the port isn't created.
 *
 * @globals
 * @table
 * @row{current_partition, pok_partition_t *, The running partition}
 * @endtable
 *
 * @locals
 * @table
 * @row{port_sampling, pok_port_sampling_t *, The port}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_PORT_GET_PORT_SAMPLING_01}: If @p id is the identifier of a
 *   created sampling port of the current partition, @p get_port_sampling()
 *   shall return the port.
 *   @traced_from{SRQ_JET_IPC_005, SRQ_JET_SYS_005}
 *   @traces_to{LLRQ_PORT_GET_PORT_SAMPLING_02}
 * - @hlrid{HLRQ_PORT_GET_PORT_SAMPLING_02}: If @p id is not the identifier of a
 *   sampling port of the current partition, or that port is not created,
 *   @p get_port_sampling() shall return @p NULL.
 *   @traced_from{SRQ_JET_IPC_005, SRQ_JET_SYS_005}
 *   @traces_to{LLRQ_PORT_GET_PORT_SAMPLING_01, LLRQ_PORT_GET_PORT_SAMPLING_03}
 *
 * @llr
 * - @llrid{LLRQ_PORT_GET_PORT_SAMPLING_01}: If @p id is not less than
 *   @p nports_sampling of the partition, @p get_port_sampling() shall return
 *   NULL.
 *   @traced_from{HLRQ_PORT_GET_PORT_SAMPLING_02}
 * - @llrid{LLRQ_PORT_GET_PORT_SAMPLING_02}: If @p id is less than
 *   @p nports_sampling and @p is_created of @p{ports_sampling[id]} is true,
 *   @p get_port_sampling() shall return its address.
 *   @traced_from{HLRQ_PORT_GET_PORT_SAMPLING_01}
 * - @llrid{LLRQ_PORT_GET_PORT_SAMPLING_03}: If @p id is less than
 *   @p nports_sampling and @p is_created of @p{ports_sampling[id]} is false,
 *   @p get_port_sampling() shall return NULL.
 *   @traced_from{HLRQ_PORT_GET_PORT_SAMPLING_02}
 *
 * @design
 * 1. If @p id is greater than or equal to
 *    @p{current_partition_arinc->nports_sampling}:
 *    @llrref{LLRQ_PORT_GET_PORT_SAMPLING_01}
 *    1. Return @p NULL.
 * 2. Set @p port_sampling to the address of
 *    @p{current_partition_arinc->ports_sampling[id]}.
 *    @llrref{LLRQ_PORT_GET_PORT_SAMPLING_02},
 *    @llrref{LLRQ_PORT_GET_PORT_SAMPLING_03}
 * 3. If @p{port_sampling->is_created} is true:
 *    @llrref{LLRQ_PORT_GET_PORT_SAMPLING_02}
 *    1. Return @p port_sampling.
 * 4. Otherwise: @llrref{LLRQ_PORT_GET_PORT_SAMPLING_03}
 *    1. Return @p NULL.
 *
 * @calls
 * None.
 */
static pok_port_sampling_t* get_port_sampling(pok_port_id_t id)
{
    pok_port_sampling_t* port_sampling;

    // Port IDs are indexes into ports_sampling[] (0 .. nports_sampling - 1).
    if(id >= current_partition_arinc->nports_sampling) {
        return NULL;
    }

    port_sampling = &current_partition_arinc->ports_sampling[id];

    if (port_sampling->is_created) {
        return port_sampling;
    } else {
        return NULL;
    }
}

/**
 * @funcname pok_port_sampling_init
 *
 * @description
 * Initializes a sampling port at boot: not created.
 *
 * @params
 * @table
 * @row{port_sampling, pok_port_sampling_t *, [out] The port.}
 * @endtable
 *
 * @globals
 * None.
 *
 * @locals
 * None.
 *
 * @hlr
 * - @hlrid{HLRQ_PORT_POK_PORT_SAMPLING_INIT_01}: @p pok_port_sampling_init()
 *   shall make a sampling port one that is not created.
 *   @traced_from{SRQ_JET_IPC_004}
 *   @traces_to{LLRQ_PORT_POK_PORT_SAMPLING_INIT_01}
 *
 * @llr
 * - @llrid{LLRQ_PORT_POK_PORT_SAMPLING_INIT_01}: @p pok_port_sampling_init()
 *   shall set @p is_created to @p{FALSE}.
 *   @traced_from{HLRQ_PORT_POK_PORT_SAMPLING_INIT_01}
 *
 * @design
 * 1. Set @p{port_sampling->is_created} to @p{FALSE}.
 *    @llrref{LLRQ_PORT_POK_PORT_SAMPLING_INIT_01}
 *
 * @calls
 * None.
 */
void pok_port_sampling_init(pok_port_sampling_t* port_sampling)
{
    port_sampling->is_created = FALSE;
}


/**
 * @funcname pok_port_sampling_create
 *
 * @description
 * Creates a sampling port (CREATE_SAMPLING_PORT, outside NORMAL mode): the name
 * must be a port of the configuration, with its size and direction; the refresh
 * period must be finite and positive; the channel's message is cleared.
 *
 * @params
 * @table
 * @row{name, const char * JET_USER, [in] Partition address of the name.}
 * @row{size, pok_port_size_t, [in] The maximum message size.}
 * @row{direction, pok_port_direction_t, [in] The direction.}
 * @row{refresh, const pok_time_t * JET_USER, [in] Partition address of the
 *   refresh period.}
 * @row{id, pok_port_id_t * JET_USER, [out] Partition address of the result.}
 * @endtable
 *
 * @return EOK; EPERM in NORMAL mode, except in a POSIX partition; EFAULT for a
 *         bad address; ENOENT for an unknown name;
 *         EEXIST if created already; EINVAL for a bad
 *         attribute.
 *
 * @globals
 * @table
 * @row{current_partition, pok_partition_t *, The running partition}
 * @endtable
 *
 * @locals
 * @table
 * @row{k_id, pok_port_id_t *, Kernel address of the result}
 * @row{k_name, const char *, Kernel address of the name}
 * @row{k_refresh, const pok_time_t *, Kernel address of the refresh period}
 * @row{kernel_refresh, pok_time_t, The refresh period}
 * @row{port_sampling, pok_port_sampling_t *, The port}
 * @row{ret, int32_t, The result}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_PORT_POK_PORT_SAMPLING_CREATE_01}: If the current partition may
 *   create (it is not in @p{NORMAL} mode or is a POSIX partition), the
 *   partition may read @p name and @p refresh and write @p id, @p name is that
 *   of a sampling port of the partition in the configuration that is not
 *   created, @p size and @p direction agree with the configuration and the
 *   refresh period is finite and above 0, @p pok_port_sampling_create() shall
 *   create the port, store its identifier at @p id and return @p{EOK}.
 *   @traced_from{SRQ_JET_IPC_002, SRQ_JET_PART_020}
 *   @traces_to{LLRQ_PORT_POK_PORT_SAMPLING_CREATE_10,
 *     LLRQ_PORT_POK_PORT_SAMPLING_CREATE_11}
 * - @hlrid{HLRQ_PORT_POK_PORT_SAMPLING_CREATE_02}: If the current partition may
 *   create (it is not in @p{NORMAL} mode or is a POSIX partition) and the
 *   partition may not read @p{MAX_NAME_LENGTH} bytes at @p name or the refresh
 *   period at @p refresh, or may not write the identifier at @p id,
 *   @p pok_port_sampling_create() shall return @p{EFAULT} without creating a
 *   port.
 *   @traced_from{SRQ_JET_MEM_006, SRQ_JET_MEM_016}
 *   @traces_to{LLRQ_PORT_POK_PORT_SAMPLING_CREATE_02,
 *     LLRQ_PORT_POK_PORT_SAMPLING_CREATE_03,
 *     LLRQ_PORT_POK_PORT_SAMPLING_CREATE_04}
 * - @hlrid{HLRQ_PORT_POK_PORT_SAMPLING_CREATE_03}: If the current partition is
 *   an ARINC 653 partition in @p{NORMAL} mode, @p pok_port_sampling_create()
 *   shall return @p{EPERM} without creating a port.
 *   @traced_from{SRQ_JET_IPC_017}
 *   @traces_to{LLRQ_PORT_POK_PORT_SAMPLING_CREATE_01}
 * - @hlrid{HLRQ_PORT_POK_PORT_SAMPLING_CREATE_04}: If the addresses are valid
 *   and no sampling port of the current partition in the configuration has the
 *   name @p name, @p pok_port_sampling_create() shall return
 *   @p{ENOENT} without creating a port.
 *   @traced_from{SRQ_JET_IPC_017}
 *   @traces_to{LLRQ_PORT_POK_PORT_SAMPLING_CREATE_05}
 * - @hlrid{HLRQ_PORT_POK_PORT_SAMPLING_CREATE_05}: If the addresses are valid
 *   and the sampling port of the current partition with the name @p name is
 *   created, @p pok_port_sampling_create() shall return @p{EEXIST}
 *   without creating a port.
 *   @traced_from{SRQ_JET_IPC_002}
 *   @traces_to{LLRQ_PORT_POK_PORT_SAMPLING_CREATE_06}
 * - @hlrid{HLRQ_PORT_POK_PORT_SAMPLING_CREATE_06}: If the sampling port of the
 *   current partition with the name @p name is not created, and @p size or
 *   @p direction does not agree with the configuration or the refresh period is
 *   infinite or 0, @p pok_port_sampling_create() shall return
 *   @p{EINVAL} without creating a port.
 *   @traced_from{SRQ_JET_IPC_017, SRQ_JET_IPC_019}
 *   @traces_to{LLRQ_PORT_POK_PORT_SAMPLING_CREATE_07,
 *     LLRQ_PORT_POK_PORT_SAMPLING_CREATE_08,
 *     LLRQ_PORT_POK_PORT_SAMPLING_CREATE_09}
 * - @hlrid{HLRQ_PORT_POK_PORT_SAMPLING_CREATE_07}: If a sampling port of the
 *   current partition in the configuration has the name @p name,
 *   @p pok_port_sampling_create() shall let no other process of the partition
 *   run from its check whether the port is created until it is created or
 *   refused.
 *   @traced_from{SRQ_JET_PART_021}
 *   @traces_to{LLRQ_PORT_POK_PORT_SAMPLING_CREATE_12}
 *
 * @llr
 * - @llrid{LLRQ_PORT_POK_PORT_SAMPLING_CREATE_01}: If
 *   @p jet_partition_may_create() returns false, @p pok_port_sampling_create()
 *   shall return @p{EPERM}.
 *   @traced_from{HLRQ_PORT_POK_PORT_SAMPLING_CREATE_03}
 * - @llrid{LLRQ_PORT_POK_PORT_SAMPLING_CREATE_02}: If
 *   @p jet_partition_may_create() returns true and @p jet_user_to_kernel_ro()
 *   returns NULL for @p name and @p{MAX_NAME_LENGTH},
 *   @p pok_port_sampling_create() shall return @p{EFAULT}.
 *   @traced_from{HLRQ_PORT_POK_PORT_SAMPLING_CREATE_02}
 * - @llrid{LLRQ_PORT_POK_PORT_SAMPLING_CREATE_03}: If the name is readable and
 *   @p jet_user_to_kernel_typed_ro() returns NULL for @p refresh,
 *   @p pok_port_sampling_create() shall return @p{EFAULT}.
 *   @traced_from{HLRQ_PORT_POK_PORT_SAMPLING_CREATE_02}
 * - @llrid{LLRQ_PORT_POK_PORT_SAMPLING_CREATE_04}: If @p refresh is readable
 *   and @p jet_user_to_kernel_typed() returns NULL for @p id,
 *   @p pok_port_sampling_create() shall return @p{EFAULT}.
 *   @traced_from{HLRQ_PORT_POK_PORT_SAMPLING_CREATE_02}
 * - @llrid{LLRQ_PORT_POK_PORT_SAMPLING_CREATE_05}: If these conversions give
 *   addresses and @p find_port_sampling() returns NULL,
 *   @p pok_port_sampling_create() shall return @p{ENOENT}.
 *   @traced_from{HLRQ_PORT_POK_PORT_SAMPLING_CREATE_04}
 * - @llrid{LLRQ_PORT_POK_PORT_SAMPLING_CREATE_06}: If @p find_port_sampling()
 *   returns a port whose @p is_created is true, @p pok_port_sampling_create()
 *   shall return @p{EEXIST}.
 *   @traced_from{HLRQ_PORT_POK_PORT_SAMPLING_CREATE_05}
 * - @llrid{LLRQ_PORT_POK_PORT_SAMPLING_CREATE_07}: If the port found is not
 *   created and @p size is not @p max_message_size of its channel,
 *   @p pok_port_sampling_create() shall return @p{EINVAL}.
 *   @traced_from{HLRQ_PORT_POK_PORT_SAMPLING_CREATE_06}
 * - @llrid{LLRQ_PORT_POK_PORT_SAMPLING_CREATE_08}: If @p size is
 *   @p max_message_size of the channel and @p direction is not @p direction of
 *   the port, @p pok_port_sampling_create() shall return @p{EINVAL}.
 *   @traced_from{HLRQ_PORT_POK_PORT_SAMPLING_CREATE_06}
 * - @llrid{LLRQ_PORT_POK_PORT_SAMPLING_CREATE_09}: If @p direction is that of
 *   the port and @p pok_time_is_infinity() returns true for the refresh period
 *   (the value at @p refresh) or the period is 0, @p pok_port_sampling_create()
 *   shall return @p{EINVAL}.
 *   @traced_from{HLRQ_PORT_POK_PORT_SAMPLING_CREATE_06}
 * - @llrid{LLRQ_PORT_POK_PORT_SAMPLING_CREATE_10}: If all these checks pass and
 *   @p direction of the port is @p{POK_PORT_DIRECTION_OUT},
 *   @p pok_port_sampling_create() shall set @p is_created of the port to
 *   @p{TRUE}, its @p refresh_period to the period and @p last_message_validity
 *   to @p{FALSE}, call @p pok_channel_sampling_s_clear_message() with the
 *   channel, store the index of the port in @p ports_sampling at @p id, and
 *   return @p{EOK}.
 *   @traced_from{HLRQ_PORT_POK_PORT_SAMPLING_CREATE_01}
 * - @llrid{LLRQ_PORT_POK_PORT_SAMPLING_CREATE_11}: If all these checks pass and
 *   @p direction of the port is not @p{POK_PORT_DIRECTION_OUT},
 *   @p pok_port_sampling_create() shall do the same with
 *   @p pok_channel_sampling_r_clear_message() in place of
 *   @p pok_channel_sampling_s_clear_message().
 *   @traced_from{HLRQ_PORT_POK_PORT_SAMPLING_CREATE_01}
 * - @llrid{LLRQ_PORT_POK_PORT_SAMPLING_CREATE_12}: If @p find_port_sampling()
 *   returns a port, @p pok_port_sampling_create() shall call
 *   @p pok_preemption_local_disable() once before it reads @p is_created of the
 *   port, and @p pok_preemption_local_enable() once before it returns.
 *   @traced_from{HLRQ_PORT_POK_PORT_SAMPLING_CREATE_07}
 *
 * @design
 * 1. If @p{jet_partition_may_create()} is false:
 *    @llrref{LLRQ_PORT_POK_PORT_SAMPLING_CREATE_01}
 *    1. Return @p{EPERM}.
 * 2. Call @p jet_user_to_kernel_ro() with the arguments @p name and
 *    @p{MAX_NAME_LENGTH}, and store the result in @p k_name.
 *    @llrref{LLRQ_PORT_POK_PORT_SAMPLING_CREATE_02}
 * 3. If @p k_name is NULL: @llrref{LLRQ_PORT_POK_PORT_SAMPLING_CREATE_02}
 *    1. Return @p{EFAULT}.
 * 4. Set @p k_refresh to @p{jet_user_to_kernel_typed_ro(refresh)}.
 *    @llrref{LLRQ_PORT_POK_PORT_SAMPLING_CREATE_03}
 * 5. If @p k_refresh is NULL: @llrref{LLRQ_PORT_POK_PORT_SAMPLING_CREATE_03}
 *    1. Return @p{EFAULT}.
 * 6. Set @p k_id to @p{jet_user_to_kernel_typed(id)}.
 *    @llrref{LLRQ_PORT_POK_PORT_SAMPLING_CREATE_04}
 * 7. If @p k_id is NULL: @llrref{LLRQ_PORT_POK_PORT_SAMPLING_CREATE_04}
 *    1. Return @p{EFAULT}.
 * 8. Set @p kernel_refresh to the value at @p k_refresh.
 *    @llrref{LLRQ_PORT_POK_PORT_SAMPLING_CREATE_09},
 *    @llrref{LLRQ_PORT_POK_PORT_SAMPLING_CREATE_10},
 *    @llrref{LLRQ_PORT_POK_PORT_SAMPLING_CREATE_11}
 * 9. Call @p find_port_sampling() with the argument @p k_name, and store the
 *    result in @p port_sampling. @llrref{LLRQ_PORT_POK_PORT_SAMPLING_CREATE_05}
 * 10. If @p port_sampling is NULL:
 *     @llrref{LLRQ_PORT_POK_PORT_SAMPLING_CREATE_05}
 *     1. Return @p{ENOENT}.
 * 11. Call @p pok_preemption_local_disable().
 *     @llrref{LLRQ_PORT_POK_PORT_SAMPLING_CREATE_12}
 * 12. If @p{port_sampling->is_created} is true:
 *     @llrref{LLRQ_PORT_POK_PORT_SAMPLING_CREATE_06}
 *     1. Set @p ret to @p{EEXIST}.
 *     2. Go to the label @p out.
 * 13. If @p size is not equal to @p{port_sampling->channel->max_message_size}:
 *     @llrref{LLRQ_PORT_POK_PORT_SAMPLING_CREATE_07}
 *     1. Set @p ret to @p{EINVAL}.
 *     2. Go to the label @p out.
 * 14. If @p direction is not equal to @p{port_sampling->direction}:
 *     @llrref{LLRQ_PORT_POK_PORT_SAMPLING_CREATE_08}
 *     1. Set @p ret to @p{EINVAL}.
 *     2. Go to the label @p out.
 * 15. If @p{pok_time_is_infinity(kernel_refresh) || (kernel_refresh == 0)}
 *     holds: @llrref{LLRQ_PORT_POK_PORT_SAMPLING_CREATE_09}
 *     1. Set @p ret to @p{EINVAL}.
 *     2. Go to the label @p out.
 * 16. Set @p{port_sampling->is_created} to @p{TRUE}.
 *     @llrref{LLRQ_PORT_POK_PORT_SAMPLING_CREATE_10},
 *     @llrref{LLRQ_PORT_POK_PORT_SAMPLING_CREATE_11}
 * 17. Set @p{port_sampling->refresh_period} to @p kernel_refresh.
 *     @llrref{LLRQ_PORT_POK_PORT_SAMPLING_CREATE_10},
 *     @llrref{LLRQ_PORT_POK_PORT_SAMPLING_CREATE_11}
 * 18. Set @p{port_sampling->last_message_validity} to @p{FALSE}.
 *     @llrref{LLRQ_PORT_POK_PORT_SAMPLING_CREATE_10},
 *     @llrref{LLRQ_PORT_POK_PORT_SAMPLING_CREATE_11}
 * 19. If @p{port_sampling->direction} is equal to @p{POK_PORT_DIRECTION_OUT}:
 *     @llrref{LLRQ_PORT_POK_PORT_SAMPLING_CREATE_10}
 *     1. Call @p pok_channel_sampling_s_clear_message() with the argument
 *        @p{port_sampling->channel}.
 * 20. Otherwise: @llrref{LLRQ_PORT_POK_PORT_SAMPLING_CREATE_11}
 *     1. Call @p pok_channel_sampling_r_clear_message() with the argument
 *        @p{port_sampling->channel}.
 * 21. Set @p{*k_id} to
 *     @p{port_sampling - current_partition_arinc->ports_sampling}.
 *     @llrref{LLRQ_PORT_POK_PORT_SAMPLING_CREATE_10},
 *     @llrref{LLRQ_PORT_POK_PORT_SAMPLING_CREATE_11}
 * 22. Set @p ret to @p{EOK}. @llrref{LLRQ_PORT_POK_PORT_SAMPLING_CREATE_10},
 *     @llrref{LLRQ_PORT_POK_PORT_SAMPLING_CREATE_11}
 * 23. Label @p{out}: @llrref{LLRQ_PORT_POK_PORT_SAMPLING_CREATE_12}
 * 24. Call @p pok_preemption_local_enable().
 *     @llrref{LLRQ_PORT_POK_PORT_SAMPLING_CREATE_12}
 * 25. Return @p ret. @llrref{LLRQ_PORT_POK_PORT_SAMPLING_CREATE_06},
 *     @llrref{LLRQ_PORT_POK_PORT_SAMPLING_CREATE_07},
 *     @llrref{LLRQ_PORT_POK_PORT_SAMPLING_CREATE_08},
 *     @llrref{LLRQ_PORT_POK_PORT_SAMPLING_CREATE_09},
 *     @llrref{LLRQ_PORT_POK_PORT_SAMPLING_CREATE_10},
 *     @llrref{LLRQ_PORT_POK_PORT_SAMPLING_CREATE_11}
 *
 * @calls
 * - jet_partition_may_create()
 * - jet_user_to_kernel_ro()
 * - jet_user_to_kernel()
 * - find_port_sampling()
 * - pok_preemption_local_disable()
 * - pok_time_is_infinity()
 * - pok_channel_sampling_s_clear_message()
 * - pok_channel_sampling_r_clear_message()
 * - pok_preemption_local_enable()
 */
int32_t pok_port_sampling_create(
    const char* JET_USER          name,
    pok_port_size_t             size,
    pok_port_direction_t        direction,
    const pok_time_t* JET_USER    refresh,
    pok_port_id_t* JET_USER       id
)
{
    int32_t ret;
    pok_port_sampling_t* port_sampling;

    if(!jet_partition_may_create()) {
        return EPERM;
    }

    const char* JET_KUSER k_name = jet_user_to_kernel_ro(name, MAX_NAME_LENGTH);
    if(k_name == NULL) {
        return EFAULT;
    }

    const pok_time_t* JET_KUSER k_refresh =
        jet_user_to_kernel_typed_ro(refresh);
    if(k_refresh == NULL) {
        return EFAULT;
    }

    pok_port_id_t* JET_KUSER k_id = jet_user_to_kernel_typed(id);
    if(k_id == NULL) {
        return EFAULT;
    }

    pok_time_t kernel_refresh = *k_refresh;

    port_sampling = find_port_sampling(k_name);

    if(port_sampling == NULL) {
        return ENOENT;
    }

    // See pok_thread_create().
    pok_preemption_local_disable();

    if(port_sampling->is_created) {
        ret = EEXIST;
        goto out;
    }

    if(size != port_sampling->channel->max_message_size) {
        ret = EINVAL;
        goto out;
    }
    if(direction != port_sampling->direction) {
        ret = EINVAL;
        goto out;
    }
    // ARINC specifies to check refresh period for any direction.
    if(pok_time_is_infinity(kernel_refresh) || (kernel_refresh == 0)) {
        ret = EINVAL;
        goto out;
    }

    port_sampling->is_created = TRUE;

    // Useless for OUT port.
    port_sampling->refresh_period = kernel_refresh;
    port_sampling->last_message_validity = FALSE;

    if(port_sampling->direction == POK_PORT_DIRECTION_OUT)
    {
        pok_channel_sampling_s_clear_message(port_sampling->channel);
    }
    else
    {
        pok_channel_sampling_r_clear_message(port_sampling->channel);
    }

    *k_id = port_sampling - current_partition_arinc->ports_sampling;

    ret = EOK;

out:
    pok_preemption_local_enable();

    return ret;
}

/**
 * @funcname pok_port_sampling_write
 *
 * @description
 * Writes a message to a sampling OUT port (WRITE_SAMPLING_MESSAGE).
 *
 * @params
 * @table
 * @row{id, pok_port_id_t, [in] The port ID.}
 * @row{data, const void * JET_USER, [in] Partition address of the message.}
 * @row{len, pok_port_size_t, [in] The message's length.}
 * @endtable
 *
 * @return EOK; EBADF for a bad ID; EINVAL for a bad
 *         length; ENOTSUP for an IN port; EFAULT for a bad
 *         address.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{k_data, const void *, Kernel address of the message}
 * @row{message, char *, The channel's room for the message}
 * @row{port_sampling, pok_port_sampling_t *, The port}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_PORT_POK_PORT_SAMPLING_WRITE_01}: If @p id is a created
 *   sampling source port of the current partition, @p len is from 1 to the
 *   maximum message size of its channel and the partition may read @p len bytes
 *   at @p data, @p pok_port_sampling_write() shall replace the message of the
 *   channel with these bytes, with the time of writing, and return
 *   @p{EOK}.
 *   @traced_from{SRQ_JET_IPC_018}
 *   @traces_to{LLRQ_PORT_POK_PORT_SAMPLING_WRITE_05}
 * - @hlrid{HLRQ_PORT_POK_PORT_SAMPLING_WRITE_02}: If @p id is not a created
 *   sampling port of the current partition, @p pok_port_sampling_write() shall
 *   return @p{EBADF} without writing.
 *   @traced_from{SRQ_JET_SYS_005}
 *   @traces_to{LLRQ_PORT_POK_PORT_SAMPLING_WRITE_01}
 * - @hlrid{HLRQ_PORT_POK_PORT_SAMPLING_WRITE_03}: If @p id is a created
 *   sampling port of the current partition and @p len is 0 or greater than the
 *   maximum message size of its channel, @p pok_port_sampling_write() shall
 *   return @p{EINVAL} without writing.
 *   @traced_from{SRQ_JET_SYS_005}
 *   @traces_to{LLRQ_PORT_POK_PORT_SAMPLING_WRITE_02}
 * - @hlrid{HLRQ_PORT_POK_PORT_SAMPLING_WRITE_04}: If @p id is a created
 *   sampling destination port of the current partition and @p len is from 1 to
 *   the maximum message size of its channel, @p pok_port_sampling_write() shall
 *   return @p{ENOTSUP} without writing.
 *   @traced_from{SRQ_JET_SYS_005}
 *   @traces_to{LLRQ_PORT_POK_PORT_SAMPLING_WRITE_03}
 * - @hlrid{HLRQ_PORT_POK_PORT_SAMPLING_WRITE_05}: If @p id is a created
 *   sampling source port of the current partition, @p len is from 1 to the
 *   maximum message size of its channel and the partition may not read @p len
 *   bytes at @p data, @p pok_port_sampling_write() shall return
 *   @p{EFAULT} without writing.
 *   @traced_from{SRQ_JET_MEM_006, SRQ_JET_MEM_016}
 *   @traces_to{LLRQ_PORT_POK_PORT_SAMPLING_WRITE_04}
 *
 * @llr
 * - @llrid{LLRQ_PORT_POK_PORT_SAMPLING_WRITE_01}: If @p get_port_sampling()
 *   returns NULL for @p id, @p pok_port_sampling_write() shall return
 *   @p{EBADF}.
 *   @traced_from{HLRQ_PORT_POK_PORT_SAMPLING_WRITE_02}
 * - @llrid{LLRQ_PORT_POK_PORT_SAMPLING_WRITE_02}: If the port exists and @p len
 *   is 0 or greater than @p max_message_size of its channel,
 *   @p pok_port_sampling_write() shall return @p{EINVAL}.
 *   @traced_from{HLRQ_PORT_POK_PORT_SAMPLING_WRITE_03}
 * - @llrid{LLRQ_PORT_POK_PORT_SAMPLING_WRITE_03}: If @p len is valid and
 *   @p direction of the port is not @p{POK_PORT_DIRECTION_OUT},
 *   @p pok_port_sampling_write() shall return @p{ENOTSUP}.
 *   @traced_from{HLRQ_PORT_POK_PORT_SAMPLING_WRITE_04}
 * - @llrid{LLRQ_PORT_POK_PORT_SAMPLING_WRITE_04}: If @p direction is
 *   @p{POK_PORT_DIRECTION_OUT} and @p jet_user_to_kernel_ro() returns NULL for
 *   @p data and @p len, @p pok_port_sampling_write() shall return
 *   @p{EFAULT}.
 *   @traced_from{HLRQ_PORT_POK_PORT_SAMPLING_WRITE_05}
 * - @llrid{LLRQ_PORT_POK_PORT_SAMPLING_WRITE_05}: If these checks pass,
 *   @p pok_port_sampling_write() shall call @p pok_preemption_local_disable(),
 *   copy @p len bytes of the data to the result of
 *   @p pok_channel_sampling_s_get_message() for the channel with @p memcpy(),
 *   call @p pok_channel_sampling_send_message() with the channel and @p len,
 *   then @p pok_preemption_local_enable(), and return @p{EOK}.
 *   @traced_from{HLRQ_PORT_POK_PORT_SAMPLING_WRITE_01}
 *
 * @design
 * 1. Call @p get_port_sampling() with the argument @p id, and store the result
 *    in @p port_sampling. @llrref{LLRQ_PORT_POK_PORT_SAMPLING_WRITE_01}
 * 2. If @p port_sampling is NULL: @llrref{LLRQ_PORT_POK_PORT_SAMPLING_WRITE_01}
 *    1. Return @p{EBADF}.
 * 3. If @p len is equal to @p{0U} or @p len is greater than
 *    @p{port_sampling->channel->max_message_size}:
 *    @llrref{LLRQ_PORT_POK_PORT_SAMPLING_WRITE_02}
 *    1. Return @p{EINVAL}.
 * 4. If @p{port_sampling->direction} is not equal to
 *    @p{POK_PORT_DIRECTION_OUT}: @llrref{LLRQ_PORT_POK_PORT_SAMPLING_WRITE_03}
 *    1. Return @p{ENOTSUP}.
 * 5. Call @p jet_user_to_kernel_ro() with the arguments @p data and @p len, and
 *    store the result in @p k_data.
 *    @llrref{LLRQ_PORT_POK_PORT_SAMPLING_WRITE_04}
 * 6. If @p k_data is NULL: @llrref{LLRQ_PORT_POK_PORT_SAMPLING_WRITE_04}
 *    1. Return @p{EFAULT}.
 * 7. Call @p pok_preemption_local_disable().
 *    @llrref{LLRQ_PORT_POK_PORT_SAMPLING_WRITE_05}
 * 8. Call @p pok_channel_sampling_s_get_message() with the argument
 *    @p{port_sampling->channel}, and store the result in @p message.
 *    @llrref{LLRQ_PORT_POK_PORT_SAMPLING_WRITE_05}
 * 9. Call @p memcpy() with the arguments @p message, @p k_data and @p len.
 *    @llrref{LLRQ_PORT_POK_PORT_SAMPLING_WRITE_05}
 * 10. Call @p pok_channel_sampling_send_message() with the arguments
 *     @p{port_sampling->channel} and @p len.
 *     @llrref{LLRQ_PORT_POK_PORT_SAMPLING_WRITE_05}
 * 11. Call @p pok_preemption_local_enable().
 *     @llrref{LLRQ_PORT_POK_PORT_SAMPLING_WRITE_05}
 * 12. Return @p{EOK}. @llrref{LLRQ_PORT_POK_PORT_SAMPLING_WRITE_05}
 *
 * @calls
 * - get_port_sampling()
 * - jet_user_to_kernel_ro()
 * - pok_preemption_local_disable()
 * - pok_channel_sampling_s_get_message()
 * - memcpy()
 * - pok_channel_sampling_send_message()
 * - pok_preemption_local_enable()
 */
int32_t pok_port_sampling_write(
    pok_port_id_t           id,
    const void* JET_USER      data,
    pok_port_size_t         len)
{
    pok_port_sampling_t* port_sampling;

    char* message;

    port_sampling = get_port_sampling(id);

    if(port_sampling == NULL) {
        return EBADF;
    }

    if((len == 0U) || (len > port_sampling->channel->max_message_size)) {
        return EINVAL;
    }

    if(port_sampling->direction != POK_PORT_DIRECTION_OUT) {
        return ENOTSUP;
    }

    const void* JET_KUSER k_data = jet_user_to_kernel_ro(data, len);
    if(k_data == NULL) {
        return EFAULT;
    }

    pok_preemption_local_disable();

    message = pok_channel_sampling_s_get_message(port_sampling->channel);

    (void) memcpy(message, k_data, len);

    pok_channel_sampling_send_message(port_sampling->channel, len);

    pok_preemption_local_enable();

    return EOK;
}

/**
 * @funcname pok_port_sampling_read
 *
 * @description
 * Reads the message of a sampling IN port (READ_SAMPLING_MESSAGE), and whether
 * it is valid (younger than the refresh period).
 *
 * @params
 * @table
 * @row{id, pok_port_id_t, [in] The port ID.}
 * @row{data, void * JET_USER, [out] Partition address of the buffer.}
 * @row{len, pok_port_size_t * JET_USER, [out] Partition address of the length
 *   read.}
 * @row{valid, pok_bool_t * JET_USER, [out] Partition address of the validity.}
 * @endtable
 *
 * @return EOK; ENOMSG with no message; EBADF for a
 *         bad ID; ENOTSUP for an OUT port; EFAULT for a
 *         bad address.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{current_time, pok_time_t, The current time}
 * @row{k_data, void *, Kernel address of the buffer}
 * @row{k_len, pok_port_size_t *, Kernel address of the length}
 * @row{k_valid, pok_bool_t *, Kernel address of the validity}
 * @row{message, const char *, The message}
 * @row{message_size, pok_message_size_t, The size of the message}
 * @row{port_sampling, pok_port_sampling_t *, The port}
 * @row{ret, int32_t, The result}
 * @row{ts, pok_time_t, The time the message was written}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_PORT_POK_PORT_SAMPLING_READ_01}: If a created sampling
 *   destination port of the current partition has a message that is not older
 *   than its refresh period, @p pok_port_sampling_read() shall copy it to
 *   @p data, store its length at @p len and @p{TRUE} at @p valid, and return
 *   @p{EOK}, without removing the message.
 *   @traced_from{SRQ_JET_IPC_007}
 *   @traces_to{LLRQ_PORT_POK_PORT_SAMPLING_READ_06,
 *     LLRQ_PORT_POK_PORT_SAMPLING_READ_07}
 * - @hlrid{HLRQ_PORT_POK_PORT_SAMPLING_READ_02}: If a created sampling
 *   destination port of the current partition has no message,
 *   @p pok_port_sampling_read() shall store 0 at @p len and @p{FALSE} at
 *   @p valid, and return @p{ENOMSG}.
 *   @traced_from{SRQ_JET_IPC_007}
 *   @traces_to{LLRQ_PORT_POK_PORT_SAMPLING_READ_09}
 * - @hlrid{HLRQ_PORT_POK_PORT_SAMPLING_READ_03}: If @p id is not a created
 *   sampling port of the current partition, @p pok_port_sampling_read() shall
 *   return @p{EBADF}.
 *   @traced_from{SRQ_JET_SYS_005}
 *   @traces_to{LLRQ_PORT_POK_PORT_SAMPLING_READ_01}
 * - @hlrid{HLRQ_PORT_POK_PORT_SAMPLING_READ_04}: If a created sampling
 *   destination port of the current partition has a message that is older than
 *   its refresh period, @p pok_port_sampling_read() shall copy it to @p data,
 *   store its length at @p len and @p{FALSE} at @p valid, and return
 *   @p{EOK}, without removing the message.
 *   @traced_from{SRQ_JET_IPC_007}
 *   @traces_to{LLRQ_PORT_POK_PORT_SAMPLING_READ_08}
 * - @hlrid{HLRQ_PORT_POK_PORT_SAMPLING_READ_05}: If @p id is a created sampling
 *   source port of the current partition, @p pok_port_sampling_read() shall
 *   return @p{ENOTSUP}.
 *   @traced_from{SRQ_JET_SYS_005}
 *   @traces_to{LLRQ_PORT_POK_PORT_SAMPLING_READ_02}
 * - @hlrid{HLRQ_PORT_POK_PORT_SAMPLING_READ_06}: If @p id is a created sampling
 *   destination port of the current partition and the partition may not write
 *   the maximum message size of the port at @p data, the length at @p len or
 *   the validity at @p valid, @p pok_port_sampling_read() shall return
 *   @p{EFAULT}.
 *   @traced_from{SRQ_JET_MEM_006, SRQ_JET_MEM_016}
 *   @traces_to{LLRQ_PORT_POK_PORT_SAMPLING_READ_03,
 *     LLRQ_PORT_POK_PORT_SAMPLING_READ_04, LLRQ_PORT_POK_PORT_SAMPLING_READ_05}
 *
 * @llr
 * - @llrid{LLRQ_PORT_POK_PORT_SAMPLING_READ_01}: If @p get_port_sampling()
 *   returns NULL for @p id, @p pok_port_sampling_read() shall return
 *   @p{EBADF}.
 *   @traced_from{HLRQ_PORT_POK_PORT_SAMPLING_READ_03}
 * - @llrid{LLRQ_PORT_POK_PORT_SAMPLING_READ_02}: If the port exists and its
 *   @p direction is not @p{POK_PORT_DIRECTION_IN}, @p pok_port_sampling_read()
 *   shall return @p{ENOTSUP}.
 *   @traced_from{HLRQ_PORT_POK_PORT_SAMPLING_READ_05}
 * - @llrid{LLRQ_PORT_POK_PORT_SAMPLING_READ_03}: If @p direction is
 *   @p{POK_PORT_DIRECTION_IN} and @p jet_user_to_kernel() returns NULL for
 *   @p data and @p max_message_size of the channel, @p pok_port_sampling_read()
 *   shall return @p{EFAULT}.
 *   @traced_from{HLRQ_PORT_POK_PORT_SAMPLING_READ_06}
 * - @llrid{LLRQ_PORT_POK_PORT_SAMPLING_READ_04}: If @p data is writable and
 *   @p jet_user_to_kernel_typed() returns NULL for @p len,
 *   @p pok_port_sampling_read() shall return @p{EFAULT}.
 *   @traced_from{HLRQ_PORT_POK_PORT_SAMPLING_READ_06}
 * - @llrid{LLRQ_PORT_POK_PORT_SAMPLING_READ_05}: If @p len is writable and
 *   @p jet_user_to_kernel_typed() returns NULL for @p valid,
 *   @p pok_port_sampling_read() shall return @p{EFAULT}.
 *   @traced_from{HLRQ_PORT_POK_PORT_SAMPLING_READ_06}
 * - @llrid{LLRQ_PORT_POK_PORT_SAMPLING_READ_06}: If these checks pass,
 *   @p pok_port_sampling_read() shall call @p pok_preemption_local_disable()
 *   before it reads the channel and @p pok_preemption_local_enable() before it
 *   returns, and store @p last_message_validity of the port at @p valid after
 *   it has set it.
 *   @traced_from{HLRQ_PORT_POK_PORT_SAMPLING_READ_01}
 * - @llrid{LLRQ_PORT_POK_PORT_SAMPLING_READ_07}: If
 *   @p pok_channel_sampling_r_get_message() returns a message and the result of
 *   @p jet_system_time() minus its time is not greater than @p refresh_period
 *   of the port, @p pok_port_sampling_read() shall copy the message to @p data
 *   with @p memcpy(), store its size at @p len, set @p last_message_validity to
 *   @p{TRUE} and return @p{EOK}.
 *   @traced_from{HLRQ_PORT_POK_PORT_SAMPLING_READ_01}
 * - @llrid{LLRQ_PORT_POK_PORT_SAMPLING_READ_08}: If
 *   @p pok_channel_sampling_r_get_message() returns a message and the result of
 *   @p jet_system_time() minus its time is greater than @p refresh_period,
 *   @p pok_port_sampling_read() shall copy the message to @p data with
 *   @p memcpy(), store its size at @p len, set @p last_message_validity to
 *   @p{FALSE} and return @p{EOK}.
 *   @traced_from{HLRQ_PORT_POK_PORT_SAMPLING_READ_04}
 * - @llrid{LLRQ_PORT_POK_PORT_SAMPLING_READ_09}: If
 *   @p pok_channel_sampling_r_get_message() returns NULL,
 *   @p pok_port_sampling_read() shall store 0 at @p len, set
 *   @p last_message_validity to @p{FALSE} and return @p{ENOMSG}.
 *   @traced_from{HLRQ_PORT_POK_PORT_SAMPLING_READ_02}
 *
 * @design
 * 1. Call @p get_port_sampling() with the argument @p id, and store the result
 *    in @p port_sampling. @llrref{LLRQ_PORT_POK_PORT_SAMPLING_READ_01}
 * 2. If @p port_sampling is NULL: @llrref{LLRQ_PORT_POK_PORT_SAMPLING_READ_01}
 *    1. Return @p{EBADF}.
 * 3. If @p{port_sampling->direction} is not equal to @p{POK_PORT_DIRECTION_IN}:
 *    @llrref{LLRQ_PORT_POK_PORT_SAMPLING_READ_02}
 *    1. Return @p{ENOTSUP}.
 * 4. Call @p jet_user_to_kernel() with the arguments @p data and
 *    @p{port_sampling->channel->max_message_size}, and store the result in
 *    @p k_data. @llrref{LLRQ_PORT_POK_PORT_SAMPLING_READ_03}
 * 5. If @p k_data is NULL: @llrref{LLRQ_PORT_POK_PORT_SAMPLING_READ_03}
 *    1. Return @p{EFAULT}.
 * 6. Set @p k_len to @p{jet_user_to_kernel_typed(len)}.
 *    @llrref{LLRQ_PORT_POK_PORT_SAMPLING_READ_04}
 * 7. If @p k_len is NULL: @llrref{LLRQ_PORT_POK_PORT_SAMPLING_READ_04}
 *    1. Return @p{EFAULT}.
 * 8. Set @p k_valid to @p{jet_user_to_kernel_typed(valid)}.
 *    @llrref{LLRQ_PORT_POK_PORT_SAMPLING_READ_05}
 * 9. If @p k_valid is NULL: @llrref{LLRQ_PORT_POK_PORT_SAMPLING_READ_05}
 *    1. Return @p{EFAULT}.
 * 10. Call @p pok_preemption_local_disable().
 *     @llrref{LLRQ_PORT_POK_PORT_SAMPLING_READ_06}
 * 11. Call @p pok_channel_sampling_r_get_message() with the arguments
 *     @p{port_sampling->channel}, the address of @p message_size and the
 *     address of @p ts, and store the result in @p message.
 *     @llrref{LLRQ_PORT_POK_PORT_SAMPLING_READ_07},
 *     @llrref{LLRQ_PORT_POK_PORT_SAMPLING_READ_08},
 *     @llrref{LLRQ_PORT_POK_PORT_SAMPLING_READ_09}
 * 12. If @p message is not NULL: @llrref{LLRQ_PORT_POK_PORT_SAMPLING_READ_07},
 *     @llrref{LLRQ_PORT_POK_PORT_SAMPLING_READ_08}
 *     1. Call @p memcpy() with the arguments @p k_data, @p message and
 *        @p message_size.
 *     2. Set @p{*k_len} to @p{(pok_port_size_t)message_size}.
 *     3. Set @p current_time to @p jet_system_time().
 *     4. If @p{(current_time - ts)} is less than or equal to
 *        @p{port_sampling->refresh_period}:
 *        @llrref{LLRQ_PORT_POK_PORT_SAMPLING_READ_07}
 *        1. Set @p{port_sampling->last_message_validity} to @p{TRUE}.
 *     5. Otherwise: @llrref{LLRQ_PORT_POK_PORT_SAMPLING_READ_08}
 *        1. Set @p{port_sampling->last_message_validity} to @p{FALSE}.
 *     6. Set @p ret to @p{EOK}.
 * 13. Otherwise: @llrref{LLRQ_PORT_POK_PORT_SAMPLING_READ_09}
 *     1. Set @p{*k_len} to @p 0.
 *     2. Set @p{port_sampling->last_message_validity} to @p{FALSE}.
 *     3. Set @p ret to @p{ENOMSG}.
 * 14. Set @p{*k_valid} to @p{port_sampling->last_message_validity}.
 *     @llrref{LLRQ_PORT_POK_PORT_SAMPLING_READ_06}
 * 15. Call @p pok_preemption_local_enable().
 *     @llrref{LLRQ_PORT_POK_PORT_SAMPLING_READ_06}
 * 16. Return @p ret. @llrref{LLRQ_PORT_POK_PORT_SAMPLING_READ_06}
 *
 * @calls
 * - get_port_sampling()
 * - jet_user_to_kernel()
 * - pok_preemption_local_disable()
 * - pok_channel_sampling_r_get_message()
 * - memcpy()
 * - ja_system_time()
 * - pok_preemption_local_enable()
 */
int32_t pok_port_sampling_read(
    pok_port_id_t           id,
    void* JET_USER            data,
    pok_port_size_t* JET_USER len,
    pok_bool_t* JET_USER      valid)
{
    pok_port_sampling_t* port_sampling;
    int32_t ret;
    pok_time_t ts;

    const char* message;
    pok_message_size_t message_size;

    port_sampling = get_port_sampling(id);

    if(port_sampling == NULL) {
        return EBADF;
    }

    if(port_sampling->direction != POK_PORT_DIRECTION_IN) {
        return ENOTSUP;
    }

    void* JET_KUSER k_data = jet_user_to_kernel(data,
        port_sampling->channel->max_message_size);
    if(k_data == NULL) {
        return EFAULT;
    }

    pok_port_size_t* JET_KUSER k_len = jet_user_to_kernel_typed(len);
    if(k_len == NULL) {
        return EFAULT;
    }

    pok_bool_t* JET_KUSER k_valid = jet_user_to_kernel_typed(valid);
    if(k_valid == NULL) {
        return EFAULT;
    }

    pok_preemption_local_disable();

    message = pok_channel_sampling_r_get_message(port_sampling->channel,
        &message_size, &ts);

    if(message != NULL)
    {
        (void) memcpy(k_data, message, message_size);
        *k_len = (pok_port_size_t)message_size;

        pok_time_t current_time = jet_system_time();
        /*
         * Message age is compared with the refresh period instead of
         * computing ts + refresh_period, which overflows for large
         * periods. ts is never later than current_time.
         */
        if ((current_time - ts) <= port_sampling->refresh_period) {
            port_sampling->last_message_validity = TRUE;
        } else {
            port_sampling->last_message_validity = FALSE;
        }
        ret = EOK;
    }
    else
    {
        *k_len = 0;
        port_sampling->last_message_validity = FALSE;
        ret = ENOMSG;
    }

    *k_valid = port_sampling->last_message_validity;

    pok_preemption_local_enable();

    return ret;
}

/**
 * @funcname pok_port_sampling_id
 *
 * @description
 * Gives the ID of a created sampling port by its name (GET_SAMPLING_PORT_ID).
 *
 * @params
 * @table
 * @row{name, const char * JET_USER, [in] Partition address of the name.}
 * @row{id, pok_port_id_t * JET_USER, [out] Partition address of the result.}
 * @endtable
 *
 * @return EOK; EFAULT for a bad address;
 *         ENOENT if there is no such created port.
 *
 * @globals
 * @table
 * @row{current_partition, pok_partition_t *, The running partition}
 * @endtable
 *
 * @locals
 * @table
 * @row{k_id, pok_port_id_t *, Kernel address of the result}
 * @row{k_name, const char *, Kernel address of the name}
 * @row{port_sampling, pok_port_sampling_t *, The port}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_PORT_POK_PORT_SAMPLING_ID_01}: If the partition may read
 *   @p name and write @p id, and the sampling port of the current partition
 *   with the name @p name is created, @p pok_port_sampling_id() shall store its
 *   identifier at @p id and return @p{EOK}.
 *   @traced_from{SRQ_JET_IPC_003}
 *   @traces_to{LLRQ_PORT_POK_PORT_SAMPLING_ID_05}
 * - @hlrid{HLRQ_PORT_POK_PORT_SAMPLING_ID_02}: If the partition may not read
 *   @p{MAX_NAME_LENGTH} bytes at @p name or may not write the identifier at
 *   @p id, @p pok_port_sampling_id() shall return @p{EFAULT}.
 *   @traced_from{SRQ_JET_MEM_006, SRQ_JET_MEM_016}
 *   @traces_to{LLRQ_PORT_POK_PORT_SAMPLING_ID_01,
 *     LLRQ_PORT_POK_PORT_SAMPLING_ID_02}
 * - @hlrid{HLRQ_PORT_POK_PORT_SAMPLING_ID_03}: If the partition may read
 *   @p name and write @p id, and no created sampling port of the current
 *   partition has the name @p name, @p pok_port_sampling_id() shall return
 *   @p{ENOENT}.
 *   @traced_from{SRQ_JET_IPC_003}
 *   @traces_to{LLRQ_PORT_POK_PORT_SAMPLING_ID_03,
 *     LLRQ_PORT_POK_PORT_SAMPLING_ID_04}
 *
 * @llr
 * - @llrid{LLRQ_PORT_POK_PORT_SAMPLING_ID_01}: If @p jet_user_to_kernel_ro()
 *   returns NULL for @p name and @p{MAX_NAME_LENGTH}, @p pok_port_sampling_id()
 *   shall return @p{EFAULT}.
 *   @traced_from{HLRQ_PORT_POK_PORT_SAMPLING_ID_02}
 * - @llrid{LLRQ_PORT_POK_PORT_SAMPLING_ID_02}: If the name is readable and
 *   @p jet_user_to_kernel_typed() returns NULL for @p id,
 *   @p pok_port_sampling_id() shall return @p{EFAULT}.
 *   @traced_from{HLRQ_PORT_POK_PORT_SAMPLING_ID_02}
 * - @llrid{LLRQ_PORT_POK_PORT_SAMPLING_ID_03}: If both conversions give an
 *   address and @p find_port_sampling() returns NULL, @p pok_port_sampling_id()
 *   shall return @p{ENOENT}.
 *   @traced_from{HLRQ_PORT_POK_PORT_SAMPLING_ID_03}
 * - @llrid{LLRQ_PORT_POK_PORT_SAMPLING_ID_04}: If @p find_port_sampling()
 *   returns a port whose @p is_created is false, @p pok_port_sampling_id()
 *   shall return @p{ENOENT}.
 *   @traced_from{HLRQ_PORT_POK_PORT_SAMPLING_ID_03}
 * - @llrid{LLRQ_PORT_POK_PORT_SAMPLING_ID_05}: If @p find_port_sampling()
 *   returns a port whose @p is_created is true, @p pok_port_sampling_id() shall
 *   store its index in @p ports_sampling of the partition at @p id and return
 *   @p{EOK}.
 *   @traced_from{HLRQ_PORT_POK_PORT_SAMPLING_ID_01}
 *
 * @design
 * 1. Call @p jet_user_to_kernel_ro() with the arguments @p name and
 *    @p{MAX_NAME_LENGTH}, and store the result in @p k_name.
 *    @llrref{LLRQ_PORT_POK_PORT_SAMPLING_ID_01}
 * 2. If @p k_name is NULL: @llrref{LLRQ_PORT_POK_PORT_SAMPLING_ID_01}
 *    1. Return @p{EFAULT}.
 * 3. Set @p k_id to @p{jet_user_to_kernel_typed(id)}.
 *    @llrref{LLRQ_PORT_POK_PORT_SAMPLING_ID_02}
 * 4. If @p k_id is NULL: @llrref{LLRQ_PORT_POK_PORT_SAMPLING_ID_02}
 *    1. Return @p{EFAULT}.
 * 5. Call @p find_port_sampling() with the argument @p k_name, and store the
 *    result in @p port_sampling. @llrref{LLRQ_PORT_POK_PORT_SAMPLING_ID_03}
 * 6. If @p port_sampling is NULL: @llrref{LLRQ_PORT_POK_PORT_SAMPLING_ID_03}
 *    1. Return @p{ENOENT}.
 * 7. If @p{port_sampling->is_created} is false:
 *    @llrref{LLRQ_PORT_POK_PORT_SAMPLING_ID_04}
 *    1. Return @p{ENOENT}.
 * 8. Set @p{*k_id} to
 *    @p{port_sampling - current_partition_arinc->ports_sampling}.
 *    @llrref{LLRQ_PORT_POK_PORT_SAMPLING_ID_05}
 * 9. Return @p{EOK}. @llrref{LLRQ_PORT_POK_PORT_SAMPLING_ID_05}
 *
 * @calls
 * - jet_user_to_kernel_ro()
 * - jet_user_to_kernel()
 * - find_port_sampling()
 */
int32_t pok_port_sampling_id(
    const char* JET_USER     name,
    pok_port_id_t* JET_USER  id
)
{
    pok_port_sampling_t* port_sampling;

    const char* JET_KUSER k_name = jet_user_to_kernel_ro(name, MAX_NAME_LENGTH);
    if(k_name == NULL) {
        return EFAULT;
    }

    pok_port_id_t* JET_KUSER k_id = jet_user_to_kernel_typed(id);
    if(k_id == NULL) {
        return EFAULT;
    }

    port_sampling = find_port_sampling(k_name);

    if(port_sampling == NULL) {
        return ENOENT;
    }
    if(!port_sampling->is_created) {
        return ENOENT;
    }

    *k_id = port_sampling - current_partition_arinc->ports_sampling;

    return EOK;
}

/**
 * @funcname pok_port_sampling_status
 *
 * @description
 * Gives the status of a sampling port (GET_SAMPLING_PORT_STATUS): size,
 * direction, refresh period and validity of the last message read.
 *
 * @params
 * @table
 * @row{id, pok_port_id_t, [in] The port ID.}
 * @row{status, pok_port_sampling_status_t * JET_USER, [out] Partition address
 *   of the status.}
 * @endtable
 *
 * @return EOK; EBADF for a bad ID; EFAULT for a bad
 *         address.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{k_status, pok_port_sampling_status_t *, Kernel address of the status}
 * @row{port_sampling, pok_port_sampling_t *, The port}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_PORT_POK_PORT_SAMPLING_STATUS_01}: If @p id is a created
 *   sampling port of the current partition and the partition may write the
 *   status at @p status, @p pok_port_sampling_status() shall store there the
 *   maximum message size, the direction, the refresh period of the port and the
 *   validity of the last message read, and return @p{EOK}.
 *   @traced_from{SRQ_JET_IPC_003}
 *   @traces_to{LLRQ_PORT_POK_PORT_SAMPLING_STATUS_03}
 * - @hlrid{HLRQ_PORT_POK_PORT_SAMPLING_STATUS_02}: If @p id is not a created
 *   sampling port of the current partition, @p pok_port_sampling_status() shall
 *   return @p{EBADF}.
 *   @traced_from{SRQ_JET_SYS_005}
 *   @traces_to{LLRQ_PORT_POK_PORT_SAMPLING_STATUS_01}
 * - @hlrid{HLRQ_PORT_POK_PORT_SAMPLING_STATUS_03}: If @p id is a created
 *   sampling port of the current partition and the partition may not write the
 *   status at @p status, @p pok_port_sampling_status() shall return
 *   @p{EFAULT}.
 *   @traced_from{SRQ_JET_MEM_006, SRQ_JET_MEM_016}
 *   @traces_to{LLRQ_PORT_POK_PORT_SAMPLING_STATUS_02}
 *
 * @llr
 * - @llrid{LLRQ_PORT_POK_PORT_SAMPLING_STATUS_01}: If @p get_port_sampling()
 *   returns NULL for @p id, @p pok_port_sampling_status() shall return
 *   @p{EBADF}.
 *   @traced_from{HLRQ_PORT_POK_PORT_SAMPLING_STATUS_02}
 * - @llrid{LLRQ_PORT_POK_PORT_SAMPLING_STATUS_02}: If the port exists and
 *   @p jet_user_to_kernel_typed() returns NULL for @p status,
 *   @p pok_port_sampling_status() shall return @p{EFAULT}.
 *   @traced_from{HLRQ_PORT_POK_PORT_SAMPLING_STATUS_03}
 * - @llrid{LLRQ_PORT_POK_PORT_SAMPLING_STATUS_03}: If both give an address,
 *   @p pok_port_sampling_status() shall call @p pok_preemption_local_disable(),
 *   set @p size of the status to @p max_message_size of the channel,
 *   @p direction to that of the port, @p refresh to its @p refresh_period and
 *   @p validity to its @p last_message_validity, call
 *   @p pok_preemption_local_enable(), and return @p{EOK}.
 *   @traced_from{HLRQ_PORT_POK_PORT_SAMPLING_STATUS_01}
 *
 * @design
 * 1. Call @p get_port_sampling() with the argument @p id, and store the result
 *    in @p port_sampling. @llrref{LLRQ_PORT_POK_PORT_SAMPLING_STATUS_01}
 * 2. If @p port_sampling is NULL:
 *    @llrref{LLRQ_PORT_POK_PORT_SAMPLING_STATUS_01}
 *    1. Return @p{EBADF}.
 * 3. Set @p k_status to @p{jet_user_to_kernel_typed(status)}.
 *    @llrref{LLRQ_PORT_POK_PORT_SAMPLING_STATUS_02}
 * 4. If @p k_status is NULL: @llrref{LLRQ_PORT_POK_PORT_SAMPLING_STATUS_02}
 *    1. Return @p{EFAULT}.
 * 5. Call @p pok_preemption_local_disable().
 *    @llrref{LLRQ_PORT_POK_PORT_SAMPLING_STATUS_03}
 * 6. Set @p{k_status->size} to @p{port_sampling->channel->max_message_size}.
 *    @llrref{LLRQ_PORT_POK_PORT_SAMPLING_STATUS_03}
 * 7. Set @p{k_status->direction} to @p{port_sampling->direction}.
 *    @llrref{LLRQ_PORT_POK_PORT_SAMPLING_STATUS_03}
 * 8. Set @p{k_status->refresh} to @p{port_sampling->refresh_period}.
 *    @llrref{LLRQ_PORT_POK_PORT_SAMPLING_STATUS_03}
 * 9. Set @p{k_status->validity} to @p{port_sampling->last_message_validity}.
 *    @llrref{LLRQ_PORT_POK_PORT_SAMPLING_STATUS_03}
 * 10. Call @p pok_preemption_local_enable().
 *     @llrref{LLRQ_PORT_POK_PORT_SAMPLING_STATUS_03}
 * 11. Return @p{EOK}. @llrref{LLRQ_PORT_POK_PORT_SAMPLING_STATUS_03}
 *
 * @calls
 * - get_port_sampling()
 * - jet_user_to_kernel()
 * - pok_preemption_local_disable()
 * - pok_preemption_local_enable()
 */
int32_t pok_port_sampling_status (
    pok_port_id_t                       id,
    pok_port_sampling_status_t* JET_USER  status
)
{
    pok_port_sampling_t* port_sampling;

    port_sampling = get_port_sampling(id);

    if(port_sampling == NULL) {
        return EBADF;
    }

    pok_port_sampling_status_t* JET_KUSER k_status =
        jet_user_to_kernel_typed(status);
    if(k_status == NULL) {
        return EFAULT;
    }

    pok_preemption_local_disable();

    k_status->size = port_sampling->channel->max_message_size;
    k_status->direction = port_sampling->direction;
    k_status->refresh = port_sampling->refresh_period;
    k_status->validity = port_sampling->last_message_validity;

    pok_preemption_local_enable();

    return EOK;
}

// TODO: This should be transformed into READ_UPDATED_SAMPLING_MESSAGE
// eventually.

/**
 * @funcname pok_port_sampling_check
 *
 * @description
 * Tells whether a sampling IN port has a message not read yet.
 *
 * @params
 * @table
 * @row{id, pok_port_id_t, [in] The port ID.}
 * @endtable
 *
 * @return EOK if it has, ENOMSG if not; EBADF for a
 *         bad ID; ENOTSUP for an OUT port.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{port_sampling, pok_port_sampling_t *, The port}
 * @row{ret, int32_t, The result}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_PORT_POK_PORT_SAMPLING_CHECK_01}: If a created sampling
 *   destination port of the current partition has a message that has not been
 *   read yet, @p pok_port_sampling_check() shall return @p{EOK}.
 *   @traced_from{SRQ_JET_IPC_008}
 *   @traces_to{LLRQ_PORT_POK_PORT_SAMPLING_CHECK_03,
 *     LLRQ_PORT_POK_PORT_SAMPLING_CHECK_04}
 * - @hlrid{HLRQ_PORT_POK_PORT_SAMPLING_CHECK_02}: If @p id is not a created
 *   sampling port of the current partition, @p pok_port_sampling_check() shall
 *   return @p{EBADF}.
 *   @traced_from{SRQ_JET_SYS_005}
 *   @traces_to{LLRQ_PORT_POK_PORT_SAMPLING_CHECK_01}
 * - @hlrid{HLRQ_PORT_POK_PORT_SAMPLING_CHECK_03}: If a created sampling
 *   destination port of the current partition has no message that has not been
 *   read yet, @p pok_port_sampling_check() shall return @p{ENOMSG}.
 *   @traced_from{SRQ_JET_IPC_008}
 *   @traces_to{LLRQ_PORT_POK_PORT_SAMPLING_CHECK_05}
 * - @hlrid{HLRQ_PORT_POK_PORT_SAMPLING_CHECK_04}: If @p id is a created
 *   sampling source port of the current partition, @p pok_port_sampling_check()
 *   shall return @p{ENOTSUP}.
 *   @traced_from{SRQ_JET_SYS_005}
 *   @traces_to{LLRQ_PORT_POK_PORT_SAMPLING_CHECK_02}
 *
 * @llr
 * - @llrid{LLRQ_PORT_POK_PORT_SAMPLING_CHECK_01}: If @p get_port_sampling()
 *   returns NULL for @p id, @p pok_port_sampling_check() shall return
 *   @p{EBADF}.
 *   @traced_from{HLRQ_PORT_POK_PORT_SAMPLING_CHECK_02}
 * - @llrid{LLRQ_PORT_POK_PORT_SAMPLING_CHECK_02}: If the port exists and its
 *   @p direction is not @p{POK_PORT_DIRECTION_IN}, @p pok_port_sampling_check()
 *   shall return @p{ENOTSUP}.
 *   @traced_from{HLRQ_PORT_POK_PORT_SAMPLING_CHECK_04}
 * - @llrid{LLRQ_PORT_POK_PORT_SAMPLING_CHECK_03}: If @p direction is
 *   @p{POK_PORT_DIRECTION_IN}, @p pok_port_sampling_check() shall call
 *   @p pok_preemption_local_disable() before and
 *   @p pok_preemption_local_enable() after the call of
 *   @p pok_channel_sampling_r_check_new_message() for the channel.
 *   @traced_from{HLRQ_PORT_POK_PORT_SAMPLING_CHECK_01}
 * - @llrid{LLRQ_PORT_POK_PORT_SAMPLING_CHECK_04}: If
 *   @p pok_channel_sampling_r_check_new_message() returns true,
 *   @p pok_port_sampling_check() shall return @p{EOK}.
 *   @traced_from{HLRQ_PORT_POK_PORT_SAMPLING_CHECK_01}
 * - @llrid{LLRQ_PORT_POK_PORT_SAMPLING_CHECK_05}: If
 *   @p pok_channel_sampling_r_check_new_message() returns false,
 *   @p pok_port_sampling_check() shall return @p{ENOMSG}.
 *   @traced_from{HLRQ_PORT_POK_PORT_SAMPLING_CHECK_03}
 *
 * @design
 * 1. Call @p get_port_sampling() with the argument @p id, and store the result
 *    in @p port_sampling. @llrref{LLRQ_PORT_POK_PORT_SAMPLING_CHECK_01}
 * 2. If @p port_sampling is NULL: @llrref{LLRQ_PORT_POK_PORT_SAMPLING_CHECK_01}
 *    1. Return @p{EBADF}.
 * 3. If @p{port_sampling->direction} is not equal to @p{POK_PORT_DIRECTION_IN}:
 *    @llrref{LLRQ_PORT_POK_PORT_SAMPLING_CHECK_02}
 *    1. Return @p{ENOTSUP}.
 * 4. Call @p pok_preemption_local_disable().
 *    @llrref{LLRQ_PORT_POK_PORT_SAMPLING_CHECK_03}
 * 5. If @p{pok_channel_sampling_r_check_new_message(port_sampling->channel)} is
 *    true: @llrref{LLRQ_PORT_POK_PORT_SAMPLING_CHECK_04}
 *    1. Set @p ret to @p{EOK}.
 * 6. Otherwise: @llrref{LLRQ_PORT_POK_PORT_SAMPLING_CHECK_05}
 *    1. Set @p ret to @p{ENOMSG}.
 * 7. Call @p pok_preemption_local_enable().
 *    @llrref{LLRQ_PORT_POK_PORT_SAMPLING_CHECK_03}
 * 8. Return @p ret. @llrref{LLRQ_PORT_POK_PORT_SAMPLING_CHECK_04},
 *    @llrref{LLRQ_PORT_POK_PORT_SAMPLING_CHECK_05}
 *
 * @calls
 * - get_port_sampling()
 * - pok_preemption_local_disable()
 * - pok_channel_sampling_r_check_new_message()
 * - pok_preemption_local_enable()
 */
int32_t pok_port_sampling_check(pok_port_id_t id)
{
    int32_t ret;

    pok_port_sampling_t* port_sampling;

    port_sampling = get_port_sampling(id);

    if(port_sampling == NULL) {
        return EBADF;
    }

    if(port_sampling->direction != POK_PORT_DIRECTION_IN) {
        return ENOTSUP;
    }


    pok_preemption_local_disable();
    if (pok_channel_sampling_r_check_new_message(port_sampling->channel)) {
        ret = EOK;
    } else {
        ret = ENOMSG;
    }
    pok_preemption_local_enable();

    return ret;
}
