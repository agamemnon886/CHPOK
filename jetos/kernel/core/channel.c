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
 * Modified by Kirill Brazhnikov, 2026-11-02: MISRA C:2025: braces around
 * all if/else/loop bodies; essentially Boolean conditions; U suffixes for
 * unsigned constants; operands of the same essential type; internal
 * linkage for file-local definitions; if-else-if chains end with else.
 *
 * Modified by Kirill Brazhnikov, 2026-11-03: MISRA C:2025: increments and
 * assignments are separate statements; operands of mixed precedence are
 * parenthesized; deviations are documented where a guideline can't be
 * followed.
 *
 * Modified by Kirill Brazhnikov, 2026-11-08: a duplicated semicolon in
 * pok_channel_sampling_r_get_message() is removed. Doxygen headers for the
 * file and its functions.
 *
 * Modified by Kirill Brazhnikov, 2026-11-13: the structures and enums are used
 * by their typedef names: jet_partition_event_type_t,
 * pok_channel_queuing_side_t.
 *
 * Modified by Kirill Brazhnikov, 2026-11-14: the enum types are named with _e:
 * jet_partition_event_type_e (was jet_partition_event_type_t).
 *
 * Modified by Kirill Brazhnikov, 2026-11-16: high and low level requirements of
 * the functions, traced to the system requirements (docs/SRQs), and the steps
 * of their design linked to the LLRs.
 *
 * Modified by Kirill Brazhnikov, 2026-11-17: low level requirements of one
 * behaviour each; code that compiles to nothing (assertions, (void) x;,
 * empty branches) is left out of the design; the high level requirements
 * trace to the system requirements split into requirements of one "shall"
 * each.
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
 * Modified by Kirill Brazhnikov, 2026-12-24: if and else instead of the
 * conditional operator.
 *
 * Modified by Kirill Brazhnikov, 2026-12-26: when the port of the receiver is
 * created or cleared, the receiver gets the messages that the sender still
 * holds, and the sender is told that it has room. They stayed with the sender:
 * a full one blocked the channel for good, and messages that the receiver
 * hadn't taken were overwritten. pok_channel_queuing_r_clear() clears the port,
 * and no longer forgets that a process waits for a message.
 */

/**
 * @file
 * Channels between ports. A queuing channel is a ring of messages shared by
 * the sender and the receiver, split by a border into the messages the
 * receiver may take and those still with the sender. The sender holds messages
 * only while the receiver has no room for them: every function that gives the
 * receiver room also moves the border. Each side notifies its partition when
 * room or a message becomes available. A sampling channel keeps the last
 * message in one of three buffers, so that writing never disturbs a read.
 */

#include <core/channel.h>
#include <types.h>
#include <assert.h>
#include <core/time.h>

#include <core/sched.h>
#include <alloc.h>

/*
 * MISRA C:2025 Rule 11.5 deviation (this file): the allocator returns its
 * memory as a pointer to void, which is converted to the type of the object
 * allocated.
 */

/*********************** Queuing channel ******************************/

/**
 * @funcname pok_channel_queuing_init
 *
 * @description
 * Initializes a queuing channel at boot: allocates its ring (the room of both
 * sides) and the message sizes, empty.
 *
 * @params
 * @table
 * @row{channel, pok_channel_queuing_t *, [in,out] The channel.}
 * @endtable
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{message_alignment, const uint32_t, The alignment of each message}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_CHANNEL_POK_CHANNEL_QUEUING_INIT_01}:
 *   @p pok_channel_queuing_init() shall give a queuing channel, at boot, the
 *   room for the messages of both of its sides, empty.
 *   @traced_from{SRQ_JET_IPC_009, SRQ_JET_MEM_010}
 *   @traces_to{LLRQ_CHANNEL_POK_CHANNEL_QUEUING_INIT_01,
 *     LLRQ_CHANNEL_POK_CHANNEL_QUEUING_INIT_02}
 *
 * @llr
 * - @llrid{LLRQ_CHANNEL_POK_CHANNEL_QUEUING_INIT_01}:
 *   @p pok_channel_queuing_init() shall set @p max_nb_message of @p channel to
 *   the sum of @p max_nb_message of @p recv and of @p send, @p next_message of
 *   @p send and of @p recv and @p border to 0, and @p message_stride to
 *   @p max_message_size rounded up to the alignment of @p int32_t (@p
 *   ALIGN_VAL()).
 *   @traced_from{HLRQ_CHANNEL_POK_CHANNEL_QUEUING_INIT_01}
 * - @llrid{LLRQ_CHANNEL_POK_CHANNEL_QUEUING_INIT_02}:
 *   @p pok_channel_queuing_init() shall set @p messages of @p channel to the
 *   result of @p ja_mem_alloc_aligned() for @p message_stride times
 *   @p max_nb_message and the alignment of @p int32_t, @p message_sizes to the
 *   result of @p ja_mem_alloc_aligned() for the size of a message size times
 *   @p max_nb_message and its alignment, @p generation of @p send and of
 *   @p recv to 0, their @p is_notify to @p{FALSE} and @p message_discarded to
 *   @p{FALSE}.
 *   @traced_from{HLRQ_CHANNEL_POK_CHANNEL_QUEUING_INIT_01}
 *
 * @design
 * 1. Set @p{channel->max_nb_message} to
 *    @p{channel->recv.max_nb_message + channel->send.max_nb_message}.
 *    @llrref{LLRQ_CHANNEL_POK_CHANNEL_QUEUING_INIT_01}
 * 2. Set @p{channel->send.next_message} to @p 0.
 *    @llrref{LLRQ_CHANNEL_POK_CHANNEL_QUEUING_INIT_01}
 * 3. Set @p{channel->recv.next_message} to @p 0.
 *    @llrref{LLRQ_CHANNEL_POK_CHANNEL_QUEUING_INIT_01}
 * 4. Set @p{channel->border} to @p 0.
 *    @llrref{LLRQ_CHANNEL_POK_CHANNEL_QUEUING_INIT_01}
 * 5. Set @p message_alignment to @p{__alignof__(int32_t)}.
 *    @llrref{LLRQ_CHANNEL_POK_CHANNEL_QUEUING_INIT_01}
 * 6. Call @p ALIGN_VAL() with the arguments @p{channel->max_message_size} and
 *    @p message_alignment, and store the result in @p{channel->message_stride}.
 *    @llrref{LLRQ_CHANNEL_POK_CHANNEL_QUEUING_INIT_01}
 * 7. Call @p ja_mem_alloc_aligned() with the arguments
 *    @p{channel->message_stride * channel->max_nb_message} and
 *    @p message_alignment, and store the result in @p{channel->messages}.
 *    @llrref{LLRQ_CHANNEL_POK_CHANNEL_QUEUING_INIT_02}
 * 8. Call @p ja_mem_alloc_aligned() with the arguments
 *    @p{sizeof(*channel->message_sizes) * channel->max_nb_message} and
 *    @p{__alignof__(*channel->message_sizes)}, and store the result in
 *    @p{channel->message_sizes}.
 *    @llrref{LLRQ_CHANNEL_POK_CHANNEL_QUEUING_INIT_02}
 * 9. Set @p{channel->send.generation} to @p 0.
 *    @llrref{LLRQ_CHANNEL_POK_CHANNEL_QUEUING_INIT_02}
 * 10. Set @p{channel->send.is_notify} to @p{FALSE}.
 *     @llrref{LLRQ_CHANNEL_POK_CHANNEL_QUEUING_INIT_02}
 * 11. Set @p{channel->recv.generation} to @p 0.
 *     @llrref{LLRQ_CHANNEL_POK_CHANNEL_QUEUING_INIT_02}
 * 12. Set @p{channel->recv.is_notify} to @p{FALSE}.
 *     @llrref{LLRQ_CHANNEL_POK_CHANNEL_QUEUING_INIT_02}
 * 13. Set @p{channel->message_discarded} to @p{FALSE}.
 *     @llrref{LLRQ_CHANNEL_POK_CHANNEL_QUEUING_INIT_02}
 *
 * @calls
 * - ALIGN_VAL()
 * - ja_mem_alloc_aligned()
 */
void pok_channel_queuing_init(pok_channel_queuing_t* channel)
{
    channel->max_nb_message =
        channel->recv.max_nb_message + channel->send.max_nb_message;

    channel->send.next_message = 0;
    channel->recv.next_message = 0;
    channel->border = 0;

    const uint32_t message_alignment = __alignof__(int32_t);

    channel->message_stride = ALIGN_VAL(channel->max_message_size,
        message_alignment);

    channel->messages = ja_mem_alloc_aligned(
        channel->message_stride * channel->max_nb_message,
        message_alignment);

    channel->message_sizes = ja_mem_alloc_aligned(
        sizeof(*channel->message_sizes) * channel->max_nb_message,
        __alignof__(*channel->message_sizes));

    channel->send.generation = 0;
    channel->send.is_notify = FALSE;

    channel->recv.generation = 0;
    channel->recv.is_notify = FALSE;

    channel->message_discarded = FALSE;
}

/**
 * @funcname channel_queuing_cyclic_add
 *
 * @description
 * Adds to a position of the ring, wrapping around.
 *
 * @params
 * @table
 * @row{channel, pok_channel_queuing_t *, [in] The channel.}
 * @row{pos, uint16_t, [in] The position.}
 * @row{index, uint16_t, [in] The number of messages to add.}
 * @endtable
 *
 * @return The new position.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{sum, uint16_t, The position, before wrapping}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_CHANNEL_CHANNEL_QUEUING_CYCLIC_ADD_01}:
 *   @p channel_queuing_cyclic_add() shall give the position that follows a
 *   position of the ring of a queuing channel by a number of messages, wrapping
 *   around.
 *   @traced_from{SRQ_JET_IPC_009}
 *   @traces_to{LLRQ_CHANNEL_CHANNEL_QUEUING_CYCLIC_ADD_01,
 *     LLRQ_CHANNEL_CHANNEL_QUEUING_CYCLIC_ADD_02}
 *
 * @llr
 * - @llrid{LLRQ_CHANNEL_CHANNEL_QUEUING_CYCLIC_ADD_01}: If @p pos plus @p index
 *   is less than @p max_nb_message of @p channel,
 *   @p channel_queuing_cyclic_add() shall return @p pos plus @p index.
 *   @traced_from{HLRQ_CHANNEL_CHANNEL_QUEUING_CYCLIC_ADD_01}
 * - @llrid{LLRQ_CHANNEL_CHANNEL_QUEUING_CYCLIC_ADD_02}: If @p pos plus @p index
 *   is not less than @p max_nb_message of @p channel,
 *   @p channel_queuing_cyclic_add() shall return @p pos plus @p index minus
 *   @p max_nb_message.
 *   @traced_from{HLRQ_CHANNEL_CHANNEL_QUEUING_CYCLIC_ADD_01}
 *
 * @design
 * 1. Set @p sum to @p{pos + index}.
 *    @llrref{LLRQ_CHANNEL_CHANNEL_QUEUING_CYCLIC_ADD_01},
 *    @llrref{LLRQ_CHANNEL_CHANNEL_QUEUING_CYCLIC_ADD_02}
 * 2. If @p sum is greater than or equal to @p{channel->max_nb_message}:
 *    @llrref{LLRQ_CHANNEL_CHANNEL_QUEUING_CYCLIC_ADD_02}
 *    1. Subtract @p{channel->max_nb_message} from @p sum.
 * 3. Return @p sum. @llrref{LLRQ_CHANNEL_CHANNEL_QUEUING_CYCLIC_ADD_01},
 *    @llrref{LLRQ_CHANNEL_CHANNEL_QUEUING_CYCLIC_ADD_02}
 *
 * @calls
 * None.
 */
static inline
uint16_t channel_queuing_cyclic_add(pok_channel_queuing_t* channel,
    uint16_t pos, uint16_t index)
{
    uint16_t sum = pos + index;
    if(sum >= channel->max_nb_message) {
        sum -= channel->max_nb_message;
    }

    return sum;
}

/**
 * @funcname channel_queuing_cyclic_sub
 *
 * @description
 * Returns the number of messages between two positions of the ring.
 *
 * @params
 * @table
 * @row{channel, pok_channel_queuing_t *, [in] The channel.}
 * @row{pos_end, pok_message_range_t, [in] The end position.}
 * @row{pos_start, pok_message_range_t, [in] The start position.}
 * @endtable
 *
 * @return The number of messages from pos_start to pos_end.
 *
 * @globals
 * None.
 *
 * @locals
 * None.
 *
 * @hlr
 * - @hlrid{HLRQ_CHANNEL_CHANNEL_QUEUING_CYCLIC_SUB_01}:
 *   @p channel_queuing_cyclic_sub() shall give the number of messages from one
 *   position of the ring of a queuing channel to another.
 *   @traced_from{SRQ_JET_IPC_009}
 *   @traces_to{LLRQ_CHANNEL_CHANNEL_QUEUING_CYCLIC_SUB_01,
 *     LLRQ_CHANNEL_CHANNEL_QUEUING_CYCLIC_SUB_02}
 *
 * @llr
 * - @llrid{LLRQ_CHANNEL_CHANNEL_QUEUING_CYCLIC_SUB_01}: If @p pos_end is not
 *   less than @p pos_start, @p channel_queuing_cyclic_sub() shall return
 *   @p pos_end minus @p pos_start.
 *   @traced_from{HLRQ_CHANNEL_CHANNEL_QUEUING_CYCLIC_SUB_01}
 * - @llrid{LLRQ_CHANNEL_CHANNEL_QUEUING_CYCLIC_SUB_02}: If @p pos_end is less
 *   than @p pos_start, @p channel_queuing_cyclic_sub() shall return @p pos_end
 *   plus @p max_nb_message of @p channel minus @p pos_start.
 *   @traced_from{HLRQ_CHANNEL_CHANNEL_QUEUING_CYCLIC_SUB_01}
 *
 * @design
 * 1. If @p pos_end is greater than or equal to @p pos_start:
 *    @llrref{LLRQ_CHANNEL_CHANNEL_QUEUING_CYCLIC_SUB_01}
 *    1. Return @p{pos_end - pos_start}.
 * 2. Otherwise: @llrref{LLRQ_CHANNEL_CHANNEL_QUEUING_CYCLIC_SUB_02}
 *    1. Return @p{pos_end + channel->max_nb_message - pos_start}.
 *
 * @calls
 * None.
 */
static inline
pok_message_range_t channel_queuing_cyclic_sub(pok_channel_queuing_t* channel,
    pok_message_range_t pos_end, pok_message_range_t pos_start)
{
    if (pos_end >= pos_start) {
        return pos_end - pos_start;
    } else {
        return pos_end + channel->max_nb_message - pos_start;
    }
}

/**
 * @funcname channel_queuing_message_at
 *
 * @description
 * Returns the message at a position of the ring.
 *
 * @params
 * @table
 * @row{channel, pok_channel_queuing_t *, [in] The channel.}
 * @row{pos, pok_message_range_t, [in] The position.}
 * @endtable
 *
 * @return The message's buffer.
 *
 * @globals
 * None.
 *
 * @locals
 * None.
 *
 * @hlr
 * - @hlrid{HLRQ_CHANNEL_CHANNEL_QUEUING_MESSAGE_AT_01}:
 *   @p channel_queuing_message_at() shall give the buffer of the message at a
 *   position of the ring of a queuing channel.
 *   @traced_from{SRQ_JET_IPC_009}
 *   @traces_to{LLRQ_CHANNEL_CHANNEL_QUEUING_MESSAGE_AT_01}
 *
 * @llr
 * - @llrid{LLRQ_CHANNEL_CHANNEL_QUEUING_MESSAGE_AT_01}:
 *   @p channel_queuing_message_at() shall return the address of the element
 *   @p message_stride times @p pos of @p messages of @p channel.
 *   @traced_from{HLRQ_CHANNEL_CHANNEL_QUEUING_MESSAGE_AT_01}
 *
 * @design
 * 1. Return the address of
 *    @p{channel->messages[channel->message_stride * pos]}.
 *    @llrref{LLRQ_CHANNEL_CHANNEL_QUEUING_MESSAGE_AT_01}
 *
 * @calls
 * None.
 */
static inline char* channel_queuing_message_at(
    pok_channel_queuing_t* channel, pok_message_range_t pos)
{
    assert(pos < channel->max_nb_message);

    return &channel->messages[channel->message_stride * pos];
}

/**
 * @funcname channel_queuing_side_notify
 *
 * @description
 * Notifies a side's partition with an event, if that side asked for it.
 *
 * @params
 * @table
 * @row{side, pok_channel_queuing_side_t *, [in,out] The side.}
 * @row{event_type, jet_partition_event_type_e, [in] The event (room or message
 *   available).}
 * @endtable
 *
 * @globals
 * None.
 *
 * @locals
 * None.
 *
 * @hlr
 * - @hlrid{HLRQ_CHANNEL_CHANNEL_QUEUING_SIDE_NOTIFY_01}:
 *   @p channel_queuing_side_notify() shall tell the partition of a side of a
 *   queuing channel, by an event, that the channel made its port usable, if
 *   that side asked for it.
 *   @traced_from{SRQ_JET_IPC_013}
 *   @traces_to{LLRQ_CHANNEL_CHANNEL_QUEUING_SIDE_NOTIFY_01}
 *
 * @llr
 * - @llrid{LLRQ_CHANNEL_CHANNEL_QUEUING_SIDE_NOTIFY_01}: If and only if
 *   @p is_notify of @p side is true, @p channel_queuing_side_notify() shall set
 *   it to @p{FALSE} and call @p pok_partition_add_event() once with @p part of
 *   @p side, @p event_type and @p handler_id of @p side.
 *   @traced_from{HLRQ_CHANNEL_CHANNEL_QUEUING_SIDE_NOTIFY_01}
 *
 * @design
 * 1. If @p{side->is_notify} is true:
 *    @llrref{LLRQ_CHANNEL_CHANNEL_QUEUING_SIDE_NOTIFY_01}
 *    1. Set @p{side->is_notify} to @p{FALSE}.
 *    2. Call @p pok_partition_add_event() with the arguments @p{side->part},
 *       @p event_type and @p{side->handler_id}.
 *
 * @calls
 * - pok_partition_add_event()
 */
static inline void channel_queuing_side_notify(pok_channel_queuing_side_t* side,
    jet_partition_event_type_e event_type)
{
    if(side->is_notify)
    {
        side->is_notify = FALSE;
        pok_partition_add_event(side->part, event_type, side->handler_id);
    }
}

/**
 * @funcname channel_queuing_pass_messages
 *
 * @description
 * Gives the receiver the messages that the sender holds, as many as there is
 * room for, and notifies the sender of the room. It is called when the queue of
 * the receiver has been emptied: without it, the messages would stay with the
 * sender, and a full sender could never send again. The messages of an old
 * generation of the sender are left out.
 *
 * Called with preemption disabled. The caller enables it again with
 * pok_preemption_enable() and not with @p{__pok_preemption_enable()}: if the
 * sender is a port of the running partition, too, its event has to be handled
 * now.
 *
 * @params
 * @table
 * @row{channel, pok_channel_queuing_t *, [in,out] The channel.}
 * @endtable
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{n_messages, pok_message_range_t, The number of messages to pass}
 * @row{n_room, pok_message_range_t, The number of messages for which the
 *   receiver has room}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_CHANNEL_CHANNEL_QUEUING_PASS_MESSAGES_01}: If the sender of a
 *   queuing channel holds messages of the current start of its partition,
 *   @p channel_queuing_pass_messages() shall give the receiver the first of
 *   them, as many as it has room for.
 *   @traced_from{SRQ_JET_IPC_009, SRQ_JET_IPC_023}
 *   @traces_to{LLRQ_CHANNEL_CHANNEL_QUEUING_PASS_MESSAGES_01,
 *     LLRQ_CHANNEL_CHANNEL_QUEUING_PASS_MESSAGES_02}
 * - @hlrid{HLRQ_CHANNEL_CHANNEL_QUEUING_PASS_MESSAGES_02}:
 *   @p channel_queuing_pass_messages() shall tell the sender of a queuing
 *   channel, if it asked for it, that it has room again.
 *   @traced_from{SRQ_JET_IPC_013}
 *   @traces_to{LLRQ_CHANNEL_CHANNEL_QUEUING_PASS_MESSAGES_03}
 * - @hlrid{HLRQ_CHANNEL_CHANNEL_QUEUING_PASS_MESSAGES_03}: If the partition of
 *   the sender has restarted and has not created its port again,
 *   @p channel_queuing_pass_messages() shall give the receiver no message.
 *   @traced_from{SRQ_JET_IPC_004}
 *   @traces_to{LLRQ_CHANNEL_CHANNEL_QUEUING_PASS_MESSAGES_04}
 *
 * @llr
 * - @llrid{LLRQ_CHANNEL_CHANNEL_QUEUING_PASS_MESSAGES_01}: If
 *   @p partition_generation of @p send.part is @p send.generation and the
 *   number of messages from @p border to @p send.next_message
 *   (@p channel_queuing_cyclic_sub()) is not greater than
 *   @p recv.max_nb_message less the number of messages from
 *   @p recv.next_message to @p border, @p channel_queuing_pass_messages() shall
 *   set @p border to the result of @p channel_queuing_cyclic_add() for it and
 *   the first number.
 *   @traced_from{HLRQ_CHANNEL_CHANNEL_QUEUING_PASS_MESSAGES_01}
 * - @llrid{LLRQ_CHANNEL_CHANNEL_QUEUING_PASS_MESSAGES_02}: If
 *   @p partition_generation of @p send.part is @p send.generation and the
 *   number of messages from @p border to @p send.next_message is greater than
 *   @p recv.max_nb_message less the number of messages from
 *   @p recv.next_message to @p border, @p channel_queuing_pass_messages() shall
 *   set @p border to the result of @p channel_queuing_cyclic_add() for it and
 *   that difference.
 *   @traced_from{HLRQ_CHANNEL_CHANNEL_QUEUING_PASS_MESSAGES_01}
 * - @llrid{LLRQ_CHANNEL_CHANNEL_QUEUING_PASS_MESSAGES_03}: If
 *   @p partition_generation of @p send.part is @p send.generation,
 *   @p channel_queuing_pass_messages() shall, after it has set @p border, call
 *   @p channel_queuing_side_notify() once with @p send and
 *   @p{JET_PARTITION_EVENT_TYPE_PORT_SEND_AVAILABLE}.
 *   @traced_from{HLRQ_CHANNEL_CHANNEL_QUEUING_PASS_MESSAGES_02}
 * - @llrid{LLRQ_CHANNEL_CHANNEL_QUEUING_PASS_MESSAGES_04}: If
 *   @p partition_generation of @p send.part is not @p send.generation,
 *   @p channel_queuing_pass_messages() shall leave @p border as it is and not
 *   call @p channel_queuing_side_notify().
 *   @traced_from{HLRQ_CHANNEL_CHANNEL_QUEUING_PASS_MESSAGES_03}
 *
 * @design
 * 1. If @p{channel->send.part->partition_generation} is equal to
 *    @p{channel->send.generation}:
 *    @llrref{LLRQ_CHANNEL_CHANNEL_QUEUING_PASS_MESSAGES_04}
 *    1. Call @p channel_queuing_cyclic_sub() with the arguments @p channel,
 *       @p{channel->send.next_message} and @p{channel->border}, and store the
 *       result in @p n_messages.
 *       @llrref{LLRQ_CHANNEL_CHANNEL_QUEUING_PASS_MESSAGES_01},
 *       @llrref{LLRQ_CHANNEL_CHANNEL_QUEUING_PASS_MESSAGES_02}
 *    2. Set @p n_room to @p{channel->recv.max_nb_message -}
 *       @p{channel_queuing_cyclic_sub(channel, channel->border,}
 *       @p{channel->recv.next_message)}.
 *       @llrref{LLRQ_CHANNEL_CHANNEL_QUEUING_PASS_MESSAGES_01},
 *       @llrref{LLRQ_CHANNEL_CHANNEL_QUEUING_PASS_MESSAGES_02}
 *    3. If @p n_messages is greater than @p n_room:
 *       @llrref{LLRQ_CHANNEL_CHANNEL_QUEUING_PASS_MESSAGES_02}
 *       1. Set @p n_messages to @p n_room.
 *    4. Call @p channel_queuing_cyclic_add() with the arguments @p channel,
 *       @p{channel->border} and @p n_messages, and store the result in
 *       @p{channel->border}.
 *       @llrref{LLRQ_CHANNEL_CHANNEL_QUEUING_PASS_MESSAGES_01},
 *       @llrref{LLRQ_CHANNEL_CHANNEL_QUEUING_PASS_MESSAGES_02}
 *    5. Call @p channel_queuing_side_notify() with the arguments the address of
 *       @p{channel->send} and @p{JET_PARTITION_EVENT_TYPE_PORT_SEND_AVAILABLE}.
 *       @llrref{LLRQ_CHANNEL_CHANNEL_QUEUING_PASS_MESSAGES_03}
 *
 * @calls
 * - channel_queuing_cyclic_sub()
 * - channel_queuing_cyclic_add()
 * - channel_queuing_side_notify()
 */
static void channel_queuing_pass_messages(pok_channel_queuing_t* channel)
{
    if(channel->send.part->partition_generation == channel->send.generation)
    {
        pok_message_range_t n_messages = channel_queuing_cyclic_sub(channel,
            channel->send.next_message, channel->border);
        const pok_message_range_t n_room = channel->recv.max_nb_message -
            channel_queuing_cyclic_sub(channel, channel->border,
                channel->recv.next_message);

        if(n_messages > n_room) {
            n_messages = n_room;
        }

        channel->border = channel_queuing_cyclic_add(channel,
            channel->border, n_messages);
        channel_queuing_side_notify(&channel->send,
            JET_PARTITION_EVENT_TYPE_PORT_SEND_AVAILABLE);
    }
}

/**
 * @funcname pok_channel_queuing_side_init
 *
 * @description
 * Initializes one side of a queuing channel when its port is created: it starts
 * at the border, belongs to the partition's current generation and notifies the
 * port's handler. The receiver gets the messages that the sender still holds:
 * the partition of the receiver may have restarted while the sender was full.
 *
 * @params
 * @table
 * @row{channel, pok_channel_queuing_t *, [in,out] The channel.}
 * @row{side, pok_channel_queuing_side_t *, [in,out] The sending or receiving
 *   side.}
 * @row{handler_id, uint16_t, [in] The port's ID, given with the events.}
 * @endtable
 *
 * @globals
 * None.
 *
 * @locals
 * None.
 *
 * @hlr
 * - @hlrid{HLRQ_CHANNEL_POK_CHANNEL_QUEUING_SIDE_INIT_01}:
 *   @p pok_channel_queuing_side_init() shall attach one side of a queuing
 *   channel to the port of the current start of its partition, when the port is
 *   created, without the messages that this side had before.
 *   @traced_from{SRQ_JET_IPC_002, SRQ_JET_IPC_004}
 *   @traces_to{LLRQ_CHANNEL_POK_CHANNEL_QUEUING_SIDE_INIT_01}
 * - @hlrid{HLRQ_CHANNEL_POK_CHANNEL_QUEUING_SIDE_INIT_02}: If the side is that
 *   of the receiver, @p pok_channel_queuing_side_init() shall give it the
 *   messages that the sender holds, as many as it has room for.
 *   @traced_from{SRQ_JET_IPC_023}
 *   @traces_to{LLRQ_CHANNEL_POK_CHANNEL_QUEUING_SIDE_INIT_02}
 *
 * @llr
 * - @llrid{LLRQ_CHANNEL_POK_CHANNEL_QUEUING_SIDE_INIT_01}:
 *   @p pok_channel_queuing_side_init() shall call @p pok_preemption_disable()
 *   first, set @p next_message of @p side to @p border of @p channel, its
 *   @p is_notify to @p{FALSE}, its @p generation to @p partition_generation of
 *   its @p part and its @p handler_id to @p handler_id, and call
 *   @p pok_preemption_enable() at the end.
 *   @traced_from{HLRQ_CHANNEL_POK_CHANNEL_QUEUING_SIDE_INIT_01}
 * - @llrid{LLRQ_CHANNEL_POK_CHANNEL_QUEUING_SIDE_INIT_02}: If and only if
 *   @p side is the address of @p recv of @p channel,
 *   @p pok_channel_queuing_side_init() shall, after it has set the members of
 *   @p side, call @p channel_queuing_pass_messages() once with @p channel.
 *   @traced_from{HLRQ_CHANNEL_POK_CHANNEL_QUEUING_SIDE_INIT_02}
 *
 * @design
 * 1. Call @p pok_preemption_disable().
 *    @llrref{LLRQ_CHANNEL_POK_CHANNEL_QUEUING_SIDE_INIT_01}
 * 2. Set @p{side->next_message} to @p{channel->border}.
 *    @llrref{LLRQ_CHANNEL_POK_CHANNEL_QUEUING_SIDE_INIT_01}
 * 3. Set @p{side->is_notify} to @p{FALSE}.
 *    @llrref{LLRQ_CHANNEL_POK_CHANNEL_QUEUING_SIDE_INIT_01}
 * 4. Set @p{side->generation} to @p{side->part->partition_generation}.
 *    @llrref{LLRQ_CHANNEL_POK_CHANNEL_QUEUING_SIDE_INIT_01}
 * 5. Set @p{side->handler_id} to @p handler_id.
 *    @llrref{LLRQ_CHANNEL_POK_CHANNEL_QUEUING_SIDE_INIT_01}
 * 6. If @p side is equal to the address of @p{channel->recv}:
 *    @llrref{LLRQ_CHANNEL_POK_CHANNEL_QUEUING_SIDE_INIT_02}
 *    1. Call @p channel_queuing_pass_messages() with the argument @p channel.
 * 7. Call @p pok_preemption_enable().
 *    @llrref{LLRQ_CHANNEL_POK_CHANNEL_QUEUING_SIDE_INIT_01}
 *
 * @calls
 * - pok_preemption_disable()
 * - channel_queuing_pass_messages()
 * - pok_preemption_enable()
 */
void pok_channel_queuing_side_init(pok_channel_queuing_t* channel,
    pok_channel_queuing_side_t* side,
    uint16_t handler_id)
{
    pok_preemption_disable();
    side->next_message = channel->border;
    side->is_notify = FALSE;
    side->generation = side->part->partition_generation;
    side->handler_id = handler_id;

    if(side == &channel->recv) {
        channel_queuing_pass_messages(channel);
    }

    pok_preemption_enable();
}

/**
 * @funcname pok_channel_queuing_r_clear
 *
 * @description
 * Empties the queue of the receiver (when its port is cleared) and gives it the
 * messages that the sender still holds. The receiver keeps its request to be
 * notified: a process may be waiting for the next message.
 *
 * @params
 * @table
 * @row{channel, pok_channel_queuing_t *, [in,out] The channel.}
 * @endtable
 *
 * @globals
 * None.
 *
 * @locals
 * None.
 *
 * @hlr
 * - @hlrid{HLRQ_CHANNEL_POK_CHANNEL_QUEUING_R_CLEAR_01}:
 *   @p pok_channel_queuing_r_clear() shall discard the messages that the
 *   receiver of a queuing channel may take.
 *   @traced_from{SRQ_JET_IPC_015}
 *   @traces_to{LLRQ_CHANNEL_POK_CHANNEL_QUEUING_R_CLEAR_01}
 * - @hlrid{HLRQ_CHANNEL_POK_CHANNEL_QUEUING_R_CLEAR_02}:
 *   @p pok_channel_queuing_r_clear() shall give the receiver, in place of the
 *   messages discarded, those that the sender holds, as many as it has room
 *   for.
 *   @traced_from{SRQ_JET_IPC_023}
 *   @traces_to{LLRQ_CHANNEL_POK_CHANNEL_QUEUING_R_CLEAR_01}
 * - @hlrid{HLRQ_CHANNEL_POK_CHANNEL_QUEUING_R_CLEAR_03}: If the receiver of a
 *   queuing channel asked to be told when a message comes,
 *   @p pok_channel_queuing_r_clear() shall keep this request.
 *   @traced_from{SRQ_JET_IPC_013}
 *   @traces_to{LLRQ_CHANNEL_POK_CHANNEL_QUEUING_R_CLEAR_01}
 *
 * @llr
 * - @llrid{LLRQ_CHANNEL_POK_CHANNEL_QUEUING_R_CLEAR_01}:
 *   @p pok_channel_queuing_r_clear() shall call @p pok_preemption_disable(),
 *   set @p recv.next_message of @p channel to its @p border with
 *   @p recv.is_notify left as it is, call @p channel_queuing_pass_messages()
 *   once with @p channel, and call @p pok_preemption_enable().
 *   @traced_from{HLRQ_CHANNEL_POK_CHANNEL_QUEUING_R_CLEAR_01,
 *     HLRQ_CHANNEL_POK_CHANNEL_QUEUING_R_CLEAR_02,
 *     HLRQ_CHANNEL_POK_CHANNEL_QUEUING_R_CLEAR_03}
 *
 * @design
 * 1. Call @p pok_preemption_disable().
 *    @llrref{LLRQ_CHANNEL_POK_CHANNEL_QUEUING_R_CLEAR_01}
 * 2. Set @p{channel->recv.next_message} to @p{channel->border}.
 *    @llrref{LLRQ_CHANNEL_POK_CHANNEL_QUEUING_R_CLEAR_01}
 * 3. Call @p channel_queuing_pass_messages() with the argument @p channel.
 *    @llrref{LLRQ_CHANNEL_POK_CHANNEL_QUEUING_R_CLEAR_01}
 * 4. Call @p pok_preemption_enable().
 *    @llrref{LLRQ_CHANNEL_POK_CHANNEL_QUEUING_R_CLEAR_01}
 *
 * @calls
 * - pok_preemption_disable()
 * - channel_queuing_pass_messages()
 * - pok_preemption_enable()
 */
void pok_channel_queuing_r_clear(pok_channel_queuing_t* channel)
{
    pok_preemption_disable();
    /* recv.is_notify stays as it is: if a process waits for a message, it has
     * to be woken by the next one. */
    channel->recv.next_message = channel->border;
    channel_queuing_pass_messages(channel);
    pok_preemption_enable();
}

/**
 * @funcname pok_channel_queuing_r_n_messages
 *
 * @description
 * Returns the number of messages the receiver may take.
 *
 * @params
 * @table
 * @row{channel, pok_channel_queuing_t *, [in] The channel.}
 * @endtable
 *
 * @return The number of messages.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{n_messages, size_t, The number of messages}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_CHANNEL_POK_CHANNEL_QUEUING_R_N_MESSAGES_01}:
 *   @p pok_channel_queuing_r_n_messages() shall give the number of messages
 *   that the receiver of a queuing channel may take.
 *   @traced_from{SRQ_JET_IPC_003}
 *   @traces_to{LLRQ_CHANNEL_POK_CHANNEL_QUEUING_R_N_MESSAGES_01}
 *
 * @llr
 * - @llrid{LLRQ_CHANNEL_POK_CHANNEL_QUEUING_R_N_MESSAGES_01}:
 *   @p pok_channel_queuing_r_n_messages() shall call
 *   @p pok_preemption_disable(), then @p channel_queuing_cyclic_sub() with
 *   @p channel, @p border and @p recv.next_message, then
 *   @p{__pok_preemption_enable()}, and return the result of
 *   @p channel_queuing_cyclic_sub().
 *   @traced_from{HLRQ_CHANNEL_POK_CHANNEL_QUEUING_R_N_MESSAGES_01}
 *
 * @design
 * 1. Call @p pok_preemption_disable().
 *    @llrref{LLRQ_CHANNEL_POK_CHANNEL_QUEUING_R_N_MESSAGES_01}
 * 2. Call @p channel_queuing_cyclic_sub() with the arguments @p channel,
 *    @p{channel->border} and @p{channel->recv.next_message}, and store the
 *    result in @p n_messages.
 *    @llrref{LLRQ_CHANNEL_POK_CHANNEL_QUEUING_R_N_MESSAGES_01}
 * 3. Call @p{__pok_preemption_enable()}.
 *    @llrref{LLRQ_CHANNEL_POK_CHANNEL_QUEUING_R_N_MESSAGES_01}
 * 4. Return @p n_messages.
 *    @llrref{LLRQ_CHANNEL_POK_CHANNEL_QUEUING_R_N_MESSAGES_01}
 *
 * @calls
 * - pok_preemption_disable()
 * - channel_queuing_cyclic_sub()
 * - @p{__pok_preemption_enable()}
 */
pok_message_range_t pok_channel_queuing_r_n_messages(pok_channel_queuing_t* channel)
{
    pok_preemption_disable();

    size_t n_messages = channel_queuing_cyclic_sub(channel,
        channel->border,
        channel->recv.next_message);

    __pok_preemption_enable();

    return n_messages;
}

/**
 * @funcname pok_channel_queuing_r_get_message
 *
 * @description
 * Returns the next message for the receiver, without taking it; without a
 * message, the receiver may ask to be notified.
 *
 * @params
 * @table
 * @row{channel, pok_channel_queuing_t *, [in,out] The channel.}
 * @row{size, pok_message_size_t *, [out] Where the message's size is stored.}
 * @row{subscribe, pok_bool_t, [in] TRUE to be notified when a message comes.}
 * @endtable
 *
 * @return The message, or NULL if there is none.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{message, const char *, The message, or NULL}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_CHANNEL_POK_CHANNEL_QUEUING_R_GET_MESSAGE_01}: If the receiver
 *   of a queuing channel has a message to take,
 *   @p pok_channel_queuing_r_get_message() shall return the first such message,
 *   with its size, without taking it.
 *   @traced_from{SRQ_JET_IPC_009, SRQ_JET_IPC_011, SRQ_JET_IPC_021}
 *   @traces_to{LLRQ_CHANNEL_POK_CHANNEL_QUEUING_R_GET_MESSAGE_01,
 *     LLRQ_CHANNEL_POK_CHANNEL_QUEUING_R_GET_MESSAGE_02}
 * - @hlrid{HLRQ_CHANNEL_POK_CHANNEL_QUEUING_R_GET_MESSAGE_02}:
 *   @p pok_channel_queuing_r_get_message() shall, when there is no message, let
 *   the receiver ask to be told when one comes.
 *   @traced_from{SRQ_JET_IPC_013}
 *   @traces_to{LLRQ_CHANNEL_POK_CHANNEL_QUEUING_R_GET_MESSAGE_03,
 *     LLRQ_CHANNEL_POK_CHANNEL_QUEUING_R_GET_MESSAGE_04}
 * - @hlrid{HLRQ_CHANNEL_POK_CHANNEL_QUEUING_R_GET_MESSAGE_03}: If the receiver
 *   of a queuing channel has no message to take,
 *   @p pok_channel_queuing_r_get_message() shall return @p NULL.
 *   @traced_from{SRQ_JET_IPC_009, SRQ_JET_IPC_011, SRQ_JET_IPC_021}
 *   @traces_to{LLRQ_CHANNEL_POK_CHANNEL_QUEUING_R_GET_MESSAGE_03,
 *     LLRQ_CHANNEL_POK_CHANNEL_QUEUING_R_GET_MESSAGE_04}
 *
 * @llr
 * - @llrid{LLRQ_CHANNEL_POK_CHANNEL_QUEUING_R_GET_MESSAGE_01}:
 *   @p pok_channel_queuing_r_get_message() shall call
 *   @p pok_preemption_disable() before it reads the channel and
 *   @p{__pok_preemption_enable()} after it.
 *   @traced_from{HLRQ_CHANNEL_POK_CHANNEL_QUEUING_R_GET_MESSAGE_01}
 * - @llrid{LLRQ_CHANNEL_POK_CHANNEL_QUEUING_R_GET_MESSAGE_02}: If
 *   @p recv.next_message of @p channel is not @p border,
 *   @p pok_channel_queuing_r_get_message() shall store
 *   @p{message_sizes[recv.next_message]} at @p size and return the result of
 *   @p channel_queuing_message_at() for @p recv.next_message.
 *   @traced_from{HLRQ_CHANNEL_POK_CHANNEL_QUEUING_R_GET_MESSAGE_01}
 * - @llrid{LLRQ_CHANNEL_POK_CHANNEL_QUEUING_R_GET_MESSAGE_03}: If
 *   @p recv.next_message is @p border and @p subscribe is true,
 *   @p pok_channel_queuing_r_get_message() shall set @p recv.is_notify to
 *   @p{TRUE} and return NULL.
 *   @traced_from{HLRQ_CHANNEL_POK_CHANNEL_QUEUING_R_GET_MESSAGE_02,
 *     HLRQ_CHANNEL_POK_CHANNEL_QUEUING_R_GET_MESSAGE_03}
 * - @llrid{LLRQ_CHANNEL_POK_CHANNEL_QUEUING_R_GET_MESSAGE_04}: If
 *   @p recv.next_message is @p border and @p subscribe is false,
 *   @p pok_channel_queuing_r_get_message() shall leave @p recv.is_notify as it
 *   is and return NULL.
 *   @traced_from{HLRQ_CHANNEL_POK_CHANNEL_QUEUING_R_GET_MESSAGE_02,
 *     HLRQ_CHANNEL_POK_CHANNEL_QUEUING_R_GET_MESSAGE_03}
 *
 * @design
 * 1. Call @p pok_preemption_disable().
 *    @llrref{LLRQ_CHANNEL_POK_CHANNEL_QUEUING_R_GET_MESSAGE_01}
 * 2. If @p{channel->recv.next_message} is not equal to @p{channel->border}:
 *    @llrref{LLRQ_CHANNEL_POK_CHANNEL_QUEUING_R_GET_MESSAGE_02}
 *    1. Call @p channel_queuing_message_at() with the arguments @p channel and
 *       @p{channel->recv.next_message}, and store the result in @p message.
 *    2. Set @p{*size} to
 *       @p{channel->message_sizes[channel->recv.next_message]}.
 * 3. Otherwise: @llrref{LLRQ_CHANNEL_POK_CHANNEL_QUEUING_R_GET_MESSAGE_03},
 *    @llrref{LLRQ_CHANNEL_POK_CHANNEL_QUEUING_R_GET_MESSAGE_04}
 *    1. Set @p message to @p NULL.
 *    2. If @p subscribe is true:
 *       @llrref{LLRQ_CHANNEL_POK_CHANNEL_QUEUING_R_GET_MESSAGE_03},
 *       @llrref{LLRQ_CHANNEL_POK_CHANNEL_QUEUING_R_GET_MESSAGE_04}
 *       1. Set @p{channel->recv.is_notify} to @p{TRUE}.
 *          @llrref{LLRQ_CHANNEL_POK_CHANNEL_QUEUING_R_GET_MESSAGE_03}
 * 4. Call @p{__pok_preemption_enable()}.
 *    @llrref{LLRQ_CHANNEL_POK_CHANNEL_QUEUING_R_GET_MESSAGE_01}
 * 5. Return @p message.
 *    @llrref{LLRQ_CHANNEL_POK_CHANNEL_QUEUING_R_GET_MESSAGE_02},
 *    @llrref{LLRQ_CHANNEL_POK_CHANNEL_QUEUING_R_GET_MESSAGE_03},
 *    @llrref{LLRQ_CHANNEL_POK_CHANNEL_QUEUING_R_GET_MESSAGE_04}
 *
 * @calls
 * - pok_preemption_disable()
 * - channel_queuing_message_at()
 * - @p{__pok_preemption_enable()}
 */
const char* pok_channel_queuing_r_get_message(
    pok_channel_queuing_t* channel,
    pok_message_size_t* size,
    pok_bool_t subscribe)
{
    const char* message;

    pok_preemption_disable();

    if(channel->recv.next_message != channel->border)
    {
        message = channel_queuing_message_at(channel, channel->recv.next_message);
        *size = channel->message_sizes[channel->recv.next_message];
    }
    else
    {
        message = NULL;
        if(subscribe) {
            channel->recv.is_notify = TRUE;
        }
    }

    __pok_preemption_enable();

    return message;
}


/**
 * @funcname pok_channel_queuing_r_consume_message
 *
 * @description
 * Takes the receiver's next message: the receiver moves on, and if the sender
 * (of the same generation) has messages beyond the border, the border moves and
 * the sender is notified of the room; tells whether messages were discarded
 * meanwhile.
 *
 * @params
 * @table
 * @row{channel, pok_channel_queuing_t *, [in,out] The channel.}
 * @row{message_discarded, pok_bool_t *, [out] Where the overflow flag is
 *   stored.}
 * @endtable
 *
 * @globals
 * None.
 *
 * @locals
 * None.
 *
 * @hlr
 * - @hlrid{HLRQ_CHANNEL_POK_CHANNEL_QUEUING_R_CONSUME_MESSAGE_01}:
 *   @p pok_channel_queuing_r_consume_message() shall remove the first message
 *   that the receiver of a queuing channel may take, so that it is delivered
 *   once.
 *   @traced_from{SRQ_JET_IPC_009, SRQ_JET_IPC_011, SRQ_JET_IPC_021}
 *   @traces_to{LLRQ_CHANNEL_POK_CHANNEL_QUEUING_R_CONSUME_MESSAGE_01}
 * - @hlrid{HLRQ_CHANNEL_POK_CHANNEL_QUEUING_R_CONSUME_MESSAGE_02}:
 *   @p pok_channel_queuing_r_consume_message() shall give the receiver the next
 *   message that the sender holds and tell the sender that it has room again.
 *   @traced_from{SRQ_JET_IPC_013}
 *   @traces_to{LLRQ_CHANNEL_POK_CHANNEL_QUEUING_R_CONSUME_MESSAGE_02,
 *     LLRQ_CHANNEL_POK_CHANNEL_QUEUING_R_CONSUME_MESSAGE_03}
 * - @hlrid{HLRQ_CHANNEL_POK_CHANNEL_QUEUING_R_CONSUME_MESSAGE_03}: If messages
 *   were discarded since the last receive,
 *   @p pok_channel_queuing_r_consume_message() shall tell the receiver so, with
 *   @p{TRUE} at @p message_discarded.
 *   @traced_from{SRQ_JET_IPC_022}
 *   @traces_to{LLRQ_CHANNEL_POK_CHANNEL_QUEUING_R_CONSUME_MESSAGE_04}
 * - @hlrid{HLRQ_CHANNEL_POK_CHANNEL_QUEUING_R_CONSUME_MESSAGE_04}: If no
 *   message was discarded since the last receive,
 *   @p pok_channel_queuing_r_consume_message() shall store @p{FALSE} at
 *   @p message_discarded.
 *   @traced_from{SRQ_JET_IPC_022}
 *   @traces_to{LLRQ_CHANNEL_POK_CHANNEL_QUEUING_R_CONSUME_MESSAGE_04}
 *
 * @llr
 * - @llrid{LLRQ_CHANNEL_POK_CHANNEL_QUEUING_R_CONSUME_MESSAGE_01}:
 *   @p pok_channel_queuing_r_consume_message() shall call
 *   @p pok_preemption_disable() first, set @p recv.next_message of @p channel
 *   to the result of @p channel_queuing_cyclic_add() for it and 1, and call
 *   @p pok_preemption_enable() at the end.
 *   @traced_from{HLRQ_CHANNEL_POK_CHANNEL_QUEUING_R_CONSUME_MESSAGE_01}
 * - @llrid{LLRQ_CHANNEL_POK_CHANNEL_QUEUING_R_CONSUME_MESSAGE_02}: If
 *   @p partition_generation of @p send.part is @p send.generation and @p border
 *   is not @p send.next_message, @p pok_channel_queuing_r_consume_message()
 *   shall set @p border to the result of @p channel_queuing_cyclic_add() for it
 *   and 1, and call @p channel_queuing_side_notify() with @p send and
 *   @p{JET_PARTITION_EVENT_TYPE_PORT_SEND_AVAILABLE}.
 *   @traced_from{HLRQ_CHANNEL_POK_CHANNEL_QUEUING_R_CONSUME_MESSAGE_02}
 * - @llrid{LLRQ_CHANNEL_POK_CHANNEL_QUEUING_R_CONSUME_MESSAGE_03}: If
 *   @p partition_generation of @p send.part is not @p send.generation, or
 *   @p border is @p send.next_message,
 *   @p pok_channel_queuing_r_consume_message() shall leave @p border as it is
 *   and not call @p channel_queuing_side_notify().
 *   @traced_from{HLRQ_CHANNEL_POK_CHANNEL_QUEUING_R_CONSUME_MESSAGE_02}
 * - @llrid{LLRQ_CHANNEL_POK_CHANNEL_QUEUING_R_CONSUME_MESSAGE_04}:
 *   @p pok_channel_queuing_r_consume_message() shall store @p message_discarded
 *   of @p channel at @p message_discarded and set it to @p{FALSE}.
 *   @traced_from{HLRQ_CHANNEL_POK_CHANNEL_QUEUING_R_CONSUME_MESSAGE_03,
 *     HLRQ_CHANNEL_POK_CHANNEL_QUEUING_R_CONSUME_MESSAGE_04}
 *
 * @design
 * 1. Call @p pok_preemption_disable().
 *    @llrref{LLRQ_CHANNEL_POK_CHANNEL_QUEUING_R_CONSUME_MESSAGE_01}
 * 2. Call @p channel_queuing_cyclic_add() with the arguments @p channel,
 *    @p{channel->recv.next_message} and @p 1, and store the result in
 *    @p{channel->recv.next_message}.
 *    @llrref{LLRQ_CHANNEL_POK_CHANNEL_QUEUING_R_CONSUME_MESSAGE_01}
 * 3. If @p{channel->send.part->partition_generation} is equal to
 *    @p{channel->send.generation} and @p{channel->border} is not equal to
 *    @p{channel->send.next_message}:
 *    @llrref{LLRQ_CHANNEL_POK_CHANNEL_QUEUING_R_CONSUME_MESSAGE_02},
 *    @llrref{LLRQ_CHANNEL_POK_CHANNEL_QUEUING_R_CONSUME_MESSAGE_03}
 *    1. Call @p channel_queuing_cyclic_add() with the arguments @p channel,
 *       @p{channel->border} and @p 1, and store the result in
 *       @p{channel->border}.
 *       @llrref{LLRQ_CHANNEL_POK_CHANNEL_QUEUING_R_CONSUME_MESSAGE_02}
 *    2. Call @p channel_queuing_side_notify() with the arguments the address of
 *       @p{channel->send} and @p{JET_PARTITION_EVENT_TYPE_PORT_SEND_AVAILABLE}.
 *       @llrref{LLRQ_CHANNEL_POK_CHANNEL_QUEUING_R_CONSUME_MESSAGE_02}
 * 4. Set @p{*message_discarded} to @p{channel->message_discarded}.
 *    @llrref{LLRQ_CHANNEL_POK_CHANNEL_QUEUING_R_CONSUME_MESSAGE_04}
 * 5. Set @p{channel->message_discarded} to @p{FALSE}.
 *    @llrref{LLRQ_CHANNEL_POK_CHANNEL_QUEUING_R_CONSUME_MESSAGE_04}
 * 6. Call @p pok_preemption_enable().
 *    @llrref{LLRQ_CHANNEL_POK_CHANNEL_QUEUING_R_CONSUME_MESSAGE_01}
 *
 * @calls
 * - pok_preemption_disable()
 * - channel_queuing_cyclic_add()
 * - channel_queuing_side_notify()
 * - pok_preemption_enable()
 */
void pok_channel_queuing_r_consume_message(
    pok_channel_queuing_t* channel,
    pok_bool_t* message_discarded)
{
    assert(channel->recv.next_message != channel->border);

    pok_preemption_disable();

    channel->recv.next_message = channel_queuing_cyclic_add(channel,
        channel->recv.next_message, 1);

    if((channel->send.part->partition_generation == channel->send.generation)
        && (channel->border != channel->send.next_message))
    {
        channel->border = channel_queuing_cyclic_add(channel,
            channel->border, 1);
        channel_queuing_side_notify(&channel->send,
            JET_PARTITION_EVENT_TYPE_PORT_SEND_AVAILABLE);
    }

    *message_discarded = channel->message_discarded;
    channel->message_discarded = FALSE;
    pok_preemption_enable();
}

/**
 * @funcname pok_channel_queuing_s_get_message
 *
 * @description
 * Returns the sender's room for a new message, if it has room; without room,
 * the sender may ask to be notified.
 *
 * @params
 * @table
 * @row{channel, pok_channel_queuing_t *, [in,out] The channel.}
 * @row{subscribe, pok_bool_t, [in] TRUE to be notified when room comes.}
 * @endtable
 *
 * @return The room for the message, or NULL if the sender's side is full.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{message, char *, The room, or NULL}
 * @row{n_used, pok_message_range_t, The messages the sender holds}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_CHANNEL_POK_CHANNEL_QUEUING_S_GET_MESSAGE_01}: If the side of
 *   the sender of a queuing channel is not full,
 *   @p pok_channel_queuing_s_get_message() shall return the room for a new
 *   message.
 *   @traced_from{SRQ_JET_IPC_010, SRQ_JET_IPC_020}
 *   @traces_to{LLRQ_CHANNEL_POK_CHANNEL_QUEUING_S_GET_MESSAGE_01,
 *     LLRQ_CHANNEL_POK_CHANNEL_QUEUING_S_GET_MESSAGE_02}
 * - @hlrid{HLRQ_CHANNEL_POK_CHANNEL_QUEUING_S_GET_MESSAGE_02}:
 *   @p pok_channel_queuing_s_get_message() shall, when there is no room, let
 *   the sender ask to be told when there is.
 *   @traced_from{SRQ_JET_IPC_013}
 *   @traces_to{LLRQ_CHANNEL_POK_CHANNEL_QUEUING_S_GET_MESSAGE_03,
 *     LLRQ_CHANNEL_POK_CHANNEL_QUEUING_S_GET_MESSAGE_04}
 * - @hlrid{HLRQ_CHANNEL_POK_CHANNEL_QUEUING_S_GET_MESSAGE_03}: If the side of
 *   the sender of a queuing channel is full,
 *   @p pok_channel_queuing_s_get_message() shall return @p NULL.
 *   @traced_from{SRQ_JET_IPC_010, SRQ_JET_IPC_020}
 *   @traces_to{LLRQ_CHANNEL_POK_CHANNEL_QUEUING_S_GET_MESSAGE_03,
 *     LLRQ_CHANNEL_POK_CHANNEL_QUEUING_S_GET_MESSAGE_04}
 *
 * @llr
 * - @llrid{LLRQ_CHANNEL_POK_CHANNEL_QUEUING_S_GET_MESSAGE_01}:
 *   @p pok_channel_queuing_s_get_message() shall call
 *   @p pok_preemption_disable() before it reads the channel and
 *   @p{__pok_preemption_enable()} after it.
 *   @traced_from{HLRQ_CHANNEL_POK_CHANNEL_QUEUING_S_GET_MESSAGE_01}
 * - @llrid{LLRQ_CHANNEL_POK_CHANNEL_QUEUING_S_GET_MESSAGE_02}: If the number of
 *   messages from @p border to @p send.next_message
 *   (@p channel_queuing_cyclic_sub()) is less than @p send.max_nb_message,
 *   @p pok_channel_queuing_s_get_message() shall return the result of
 *   @p channel_queuing_message_at() for @p send.next_message.
 *   @traced_from{HLRQ_CHANNEL_POK_CHANNEL_QUEUING_S_GET_MESSAGE_01}
 * - @llrid{LLRQ_CHANNEL_POK_CHANNEL_QUEUING_S_GET_MESSAGE_03}: If that number
 *   is not less than @p send.max_nb_message and @p subscribe is true,
 *   @p pok_channel_queuing_s_get_message() shall set @p send.is_notify to
 *   @p{TRUE} and return NULL.
 *   @traced_from{HLRQ_CHANNEL_POK_CHANNEL_QUEUING_S_GET_MESSAGE_02,
 *     HLRQ_CHANNEL_POK_CHANNEL_QUEUING_S_GET_MESSAGE_03}
 * - @llrid{LLRQ_CHANNEL_POK_CHANNEL_QUEUING_S_GET_MESSAGE_04}: If that number
 *   is not less than @p send.max_nb_message and @p subscribe is false,
 *   @p pok_channel_queuing_s_get_message() shall leave @p send.is_notify as it
 *   is and return NULL.
 *   @traced_from{HLRQ_CHANNEL_POK_CHANNEL_QUEUING_S_GET_MESSAGE_02,
 *     HLRQ_CHANNEL_POK_CHANNEL_QUEUING_S_GET_MESSAGE_03}
 *
 * @design
 * 1. Call @p pok_preemption_disable().
 *    @llrref{LLRQ_CHANNEL_POK_CHANNEL_QUEUING_S_GET_MESSAGE_01}
 * 2. Call @p channel_queuing_cyclic_sub() with the arguments @p channel,
 *    @p{channel->send.next_message} and @p{channel->border}, and store the
 *    result in @p n_used.
 *    @llrref{LLRQ_CHANNEL_POK_CHANNEL_QUEUING_S_GET_MESSAGE_02},
 *    @llrref{LLRQ_CHANNEL_POK_CHANNEL_QUEUING_S_GET_MESSAGE_03},
 *    @llrref{LLRQ_CHANNEL_POK_CHANNEL_QUEUING_S_GET_MESSAGE_04}
 * 3. If @p n_used is less than @p{channel->send.max_nb_message}:
 *    @llrref{LLRQ_CHANNEL_POK_CHANNEL_QUEUING_S_GET_MESSAGE_02}
 *    1. Call @p channel_queuing_message_at() with the arguments @p channel and
 *       @p{channel->send.next_message}, and store the result in @p message.
 * 4. Otherwise: @llrref{LLRQ_CHANNEL_POK_CHANNEL_QUEUING_S_GET_MESSAGE_03},
 *    @llrref{LLRQ_CHANNEL_POK_CHANNEL_QUEUING_S_GET_MESSAGE_04}
 *    1. Set @p message to @p NULL.
 *    2. If @p subscribe is true:
 *       @llrref{LLRQ_CHANNEL_POK_CHANNEL_QUEUING_S_GET_MESSAGE_03},
 *       @llrref{LLRQ_CHANNEL_POK_CHANNEL_QUEUING_S_GET_MESSAGE_04}
 *       1. Set @p{channel->send.is_notify} to @p{TRUE}.
 *          @llrref{LLRQ_CHANNEL_POK_CHANNEL_QUEUING_S_GET_MESSAGE_03}
 * 5. Call @p{__pok_preemption_enable()}.
 *    @llrref{LLRQ_CHANNEL_POK_CHANNEL_QUEUING_S_GET_MESSAGE_01}
 * 6. Return @p message.
 *    @llrref{LLRQ_CHANNEL_POK_CHANNEL_QUEUING_S_GET_MESSAGE_02},
 *    @llrref{LLRQ_CHANNEL_POK_CHANNEL_QUEUING_S_GET_MESSAGE_03},
 *    @llrref{LLRQ_CHANNEL_POK_CHANNEL_QUEUING_S_GET_MESSAGE_04}
 *
 * @calls
 * - pok_preemption_disable()
 * - channel_queuing_cyclic_sub()
 * - channel_queuing_message_at()
 * - @p{__pok_preemption_enable()}
 */
char* pok_channel_queuing_s_get_message(
    pok_channel_queuing_t* channel,
    pok_bool_t subscribe)
{
    pok_message_range_t n_used;
    char* message;

    pok_preemption_disable();

    n_used = channel_queuing_cyclic_sub(channel,
        channel->send.next_message, channel->border);

    if(n_used < channel->send.max_nb_message)
    {
        message = channel_queuing_message_at(channel, channel->send.next_message);
    }
    else
    {
        message = NULL;
        if(subscribe) {
            channel->send.is_notify = TRUE;
        }
    }

    __pok_preemption_enable();

    return message;
}

/**
 * @funcname pok_channel_queuing_s_produce_message
 *
 * @description
 * Adds the message written in the sender's room: if the receiver (of the same
 * generation) has room it may take it (the border moves, the receiver is
 * notified); if not, it is discarded with the receiver-discard overflow
 * strategy, or stays with the sender. A receiver of an old generation doesn't
 * hold the sender back.
 *
 * @params
 * @table
 * @row{channel, pok_channel_queuing_t *, [in,out] The channel.}
 * @row{size, pok_message_size_t, [in] The message's size.}
 * @endtable
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{nb_message_receive, pok_message_range_t, The messages the receiver may
 *   take}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_CHANNEL_POK_CHANNEL_QUEUING_S_PRODUCE_MESSAGE_01}:
 *   @p pok_channel_queuing_s_produce_message() shall add the message that the
 *   sender wrote to the queue of a queuing channel, after the messages sent
 *   before, and give it to the receiver when the receiver has room.
 *   @traced_from{SRQ_JET_IPC_009, SRQ_JET_IPC_010}
 *   @traces_to{LLRQ_CHANNEL_POK_CHANNEL_QUEUING_S_PRODUCE_MESSAGE_01,
 *     LLRQ_CHANNEL_POK_CHANNEL_QUEUING_S_PRODUCE_MESSAGE_02}
 * - @hlrid{HLRQ_CHANNEL_POK_CHANNEL_QUEUING_S_PRODUCE_MESSAGE_02}:
 *   @p pok_channel_queuing_s_produce_message() shall, when the receiver has no
 *   room and the channel discards on overflow, discard the new message and note
 *   it for the receiver.
 *   @traced_from{SRQ_JET_IPC_014, SRQ_JET_IPC_022}
 *   @traces_to{LLRQ_CHANNEL_POK_CHANNEL_QUEUING_S_PRODUCE_MESSAGE_03,
 *     LLRQ_CHANNEL_POK_CHANNEL_QUEUING_S_PRODUCE_MESSAGE_04}
 * - @hlrid{HLRQ_CHANNEL_POK_CHANNEL_QUEUING_S_PRODUCE_MESSAGE_03}:
 *   @p pok_channel_queuing_s_produce_message() shall tell the receiver that a
 *   message came, if it asked for it.
 *   @traced_from{SRQ_JET_IPC_013}
 *   @traces_to{LLRQ_CHANNEL_POK_CHANNEL_QUEUING_S_PRODUCE_MESSAGE_02}
 * - @hlrid{HLRQ_CHANNEL_POK_CHANNEL_QUEUING_S_PRODUCE_MESSAGE_04}:
 *   @p pok_channel_queuing_s_produce_message() shall not let a receiver of an
 *   old generation of its partition hold the sender back.
 *   @traced_from{SRQ_JET_IPC_004}
 *   @traces_to{LLRQ_CHANNEL_POK_CHANNEL_QUEUING_S_PRODUCE_MESSAGE_05}
 *
 * @llr
 * - @llrid{LLRQ_CHANNEL_POK_CHANNEL_QUEUING_S_PRODUCE_MESSAGE_01}:
 *   @p pok_channel_queuing_s_produce_message() shall call
 *   @p pok_preemption_disable() first, set @p{message_sizes[send.next_message]}
 *   of @p channel to @p size, set @p send.next_message to the result of
 *   @p channel_queuing_cyclic_add() for it and 1, and call
 *   @p pok_preemption_enable() at the end.
 *   @traced_from{HLRQ_CHANNEL_POK_CHANNEL_QUEUING_S_PRODUCE_MESSAGE_01}
 * - @llrid{LLRQ_CHANNEL_POK_CHANNEL_QUEUING_S_PRODUCE_MESSAGE_02}: If
 *   @p partition_generation of @p recv.part is @p recv.generation and the
 *   number of messages from @p recv.next_message to @p border (@p
 *   channel_queuing_cyclic_sub()) is less than @p recv.max_nb_message,
 *   @p pok_channel_queuing_s_produce_message() shall set @p border to
 *   @p send.next_message and call @p channel_queuing_side_notify() with @p recv
 *   and @p{JET_PARTITION_EVENT_TYPE_PORT_RECEIVE_AVAILABLE}.
 *   @traced_from{HLRQ_CHANNEL_POK_CHANNEL_QUEUING_S_PRODUCE_MESSAGE_01,
 *     HLRQ_CHANNEL_POK_CHANNEL_QUEUING_S_PRODUCE_MESSAGE_03}
 * - @llrid{LLRQ_CHANNEL_POK_CHANNEL_QUEUING_S_PRODUCE_MESSAGE_03}: If
 *   @p partition_generation of @p recv.part is @p recv.generation, that number
 *   is not less than @p recv.max_nb_message and @p overflow_strategy is
 *   @p{JET_CHANNEL_QUEUING_RECEIVER_DISCARD},
 *   @p pok_channel_queuing_s_produce_message() shall set @p send.next_message
 *   to @p border and @p message_discarded to @p{TRUE}.
 *   @traced_from{HLRQ_CHANNEL_POK_CHANNEL_QUEUING_S_PRODUCE_MESSAGE_02}
 * - @llrid{LLRQ_CHANNEL_POK_CHANNEL_QUEUING_S_PRODUCE_MESSAGE_04}: If
 *   @p partition_generation of @p recv.part is @p recv.generation, that number
 *   is not less than @p recv.max_nb_message and @p overflow_strategy is not
 *   @p{JET_CHANNEL_QUEUING_RECEIVER_DISCARD},
 *   @p pok_channel_queuing_s_produce_message() shall leave @p border,
 *   @p send.next_message and @p message_discarded as they are after the
 *   advance.
 *   @traced_from{HLRQ_CHANNEL_POK_CHANNEL_QUEUING_S_PRODUCE_MESSAGE_02}
 * - @llrid{LLRQ_CHANNEL_POK_CHANNEL_QUEUING_S_PRODUCE_MESSAGE_05}: If
 *   @p partition_generation of @p recv.part is not @p recv.generation,
 *   @p pok_channel_queuing_s_produce_message() shall set @p border to
 *   @p send.next_message without calling @p channel_queuing_side_notify().
 *   @traced_from{HLRQ_CHANNEL_POK_CHANNEL_QUEUING_S_PRODUCE_MESSAGE_04}
 *
 * @design
 * 1. Call @p pok_preemption_disable().
 *    @llrref{LLRQ_CHANNEL_POK_CHANNEL_QUEUING_S_PRODUCE_MESSAGE_01}
 * 2. Set @p{channel->message_sizes[channel->send.next_message]} to @p size.
 *    @llrref{LLRQ_CHANNEL_POK_CHANNEL_QUEUING_S_PRODUCE_MESSAGE_01}
 * 3. Call @p channel_queuing_cyclic_add() with the arguments @p channel,
 *    @p{channel->send.next_message} and @p 1, and store the result in
 *    @p{channel->send.next_message}.
 *    @llrref{LLRQ_CHANNEL_POK_CHANNEL_QUEUING_S_PRODUCE_MESSAGE_01}
 * 4. If @p{channel->recv.part->partition_generation} is equal to
 *    @p{channel->recv.generation}:
 *    @llrref{LLRQ_CHANNEL_POK_CHANNEL_QUEUING_S_PRODUCE_MESSAGE_02},
 *    @llrref{LLRQ_CHANNEL_POK_CHANNEL_QUEUING_S_PRODUCE_MESSAGE_03},
 *    @llrref{LLRQ_CHANNEL_POK_CHANNEL_QUEUING_S_PRODUCE_MESSAGE_04},
 *    @llrref{LLRQ_CHANNEL_POK_CHANNEL_QUEUING_S_PRODUCE_MESSAGE_05}
 *    1. Call @p channel_queuing_cyclic_sub() with the arguments @p channel,
 *       @p{channel->border} and @p{channel->recv.next_message}, and store the
 *       result in @p nb_message_receive.
 *       @llrref{LLRQ_CHANNEL_POK_CHANNEL_QUEUING_S_PRODUCE_MESSAGE_02},
 *       @llrref{LLRQ_CHANNEL_POK_CHANNEL_QUEUING_S_PRODUCE_MESSAGE_03},
 *       @llrref{LLRQ_CHANNEL_POK_CHANNEL_QUEUING_S_PRODUCE_MESSAGE_04}
 *    2. If @p nb_message_receive is less than @p{channel->recv.max_nb_message}:
 *       @llrref{LLRQ_CHANNEL_POK_CHANNEL_QUEUING_S_PRODUCE_MESSAGE_02}
 *       1. Set @p{channel->border} to @p{channel->send.next_message}.
 *       2. Call @p channel_queuing_side_notify() with the arguments the address
 *          of @p{channel->recv} and
 *          @p{JET_PARTITION_EVENT_TYPE_PORT_RECEIVE_AVAILABLE}.
 *    3. Otherwise, if @p{channel->overflow_strategy} is equal to
 *       @p{JET_CHANNEL_QUEUING_RECEIVER_DISCARD}:
 *       @llrref{LLRQ_CHANNEL_POK_CHANNEL_QUEUING_S_PRODUCE_MESSAGE_03},
 *       @llrref{LLRQ_CHANNEL_POK_CHANNEL_QUEUING_S_PRODUCE_MESSAGE_04}
 *       1. Set @p{channel->send.next_message} to @p{channel->border}.
 *          @llrref{LLRQ_CHANNEL_POK_CHANNEL_QUEUING_S_PRODUCE_MESSAGE_03}
 *       2. Set @p{channel->message_discarded} to @p{TRUE}.
 *          @llrref{LLRQ_CHANNEL_POK_CHANNEL_QUEUING_S_PRODUCE_MESSAGE_03}
 * 5. Otherwise: @llrref{LLRQ_CHANNEL_POK_CHANNEL_QUEUING_S_PRODUCE_MESSAGE_05}
 *    1. Set @p{channel->border} to @p{channel->send.next_message}.
 * 6. Call @p pok_preemption_enable().
 *    @llrref{LLRQ_CHANNEL_POK_CHANNEL_QUEUING_S_PRODUCE_MESSAGE_01}
 *
 * @calls
 * - channel_queuing_cyclic_sub()
 * - pok_preemption_disable()
 * - channel_queuing_cyclic_add()
 * - channel_queuing_side_notify()
 * - pok_preemption_enable()
 */
void pok_channel_queuing_s_produce_message(
    pok_channel_queuing_t* channel,
    pok_message_size_t size)
{
    assert(channel_queuing_cyclic_sub(channel, channel->send.next_message,
        channel->border) < channel->send.max_nb_message);

    assert(size > 0U);
    assert(size <= channel->max_message_size);

    pok_preemption_disable();

    channel->message_sizes[channel->send.next_message] = size;
    channel->send.next_message = channel_queuing_cyclic_add(channel,
        channel->send.next_message, 1);

    if(channel->recv.part->partition_generation == channel->recv.generation)
    {
        // Receiver is ready.
        pok_message_range_t nb_message_receive = channel_queuing_cyclic_sub(
            channel, channel->border, channel->recv.next_message);

        if(nb_message_receive < channel->recv.max_nb_message)
        {
            // Move message to the receiver buffer
            channel->border = channel->send.next_message;
            // And notify receiver, if requested.
            channel_queuing_side_notify(&channel->recv,
                JET_PARTITION_EVENT_TYPE_PORT_RECEIVE_AVAILABLE);
        }
        else if(channel->overflow_strategy == JET_CHANNEL_QUEUING_RECEIVER_DISCARD)
        {
            /* Discard message and store note about that.*/
            channel->send.next_message = channel->border;
            channel->message_discarded = TRUE;
        }
        else
        {
            // JET_CHANNEL_QUEUING_SENDER_BLOCK: the sender waits for space.
        }
    }
    else
    {
        // Just drop the message and all previous ones which have been received.
        channel->border = channel->send.next_message;
    }

    pok_preemption_enable();
}

/**
 * @funcname pok_channel_queuing_s_n_messages
 *
 * @description
 * Returns the number of messages that the sender holds (not yet given to the
 * receiver).
 *
 * @params
 * @table
 * @row{channel, pok_channel_queuing_t *, [in] The channel.}
 * @endtable
 *
 * @return The number of messages.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{n_messages, pok_message_range_t, The number of messages}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_CHANNEL_POK_CHANNEL_QUEUING_S_N_MESSAGES_01}:
 *   @p pok_channel_queuing_s_n_messages() shall give the number of messages
 *   that the sender of a queuing channel holds, not yet given to the receiver.
 *   @traced_from{SRQ_JET_IPC_003}
 *   @traces_to{LLRQ_CHANNEL_POK_CHANNEL_QUEUING_S_N_MESSAGES_01}
 *
 * @llr
 * - @llrid{LLRQ_CHANNEL_POK_CHANNEL_QUEUING_S_N_MESSAGES_01}:
 *   @p pok_channel_queuing_s_n_messages() shall call
 *   @p pok_preemption_disable(), then @p channel_queuing_cyclic_sub() with
 *   @p channel, @p send.next_message and @p border, then
 *   @p{__pok_preemption_enable()}, and return the result of
 *   @p channel_queuing_cyclic_sub().
 *   @traced_from{HLRQ_CHANNEL_POK_CHANNEL_QUEUING_S_N_MESSAGES_01}
 *
 * @design
 * 1. Call @p pok_preemption_disable().
 *    @llrref{LLRQ_CHANNEL_POK_CHANNEL_QUEUING_S_N_MESSAGES_01}
 * 2. Call @p channel_queuing_cyclic_sub() with the arguments @p channel,
 *    @p{channel->send.next_message} and @p{channel->border}, and store the
 *    result in @p n_messages.
 *    @llrref{LLRQ_CHANNEL_POK_CHANNEL_QUEUING_S_N_MESSAGES_01}
 * 3. Call @p{__pok_preemption_enable()}.
 *    @llrref{LLRQ_CHANNEL_POK_CHANNEL_QUEUING_S_N_MESSAGES_01}
 * 4. Return @p n_messages.
 *    @llrref{LLRQ_CHANNEL_POK_CHANNEL_QUEUING_S_N_MESSAGES_01}
 *
 * @calls
 * - pok_preemption_disable()
 * - channel_queuing_cyclic_sub()
 * - @p{__pok_preemption_enable()}
 */
pok_message_range_t pok_channel_queuing_s_n_messages(pok_channel_queuing_t* channel)
{
    pok_preemption_disable();

    pok_message_range_t n_messages = channel_queuing_cyclic_sub(channel,
        channel->send.next_message, channel->border);

    __pok_preemption_enable();

    return n_messages;
}

/*********************** Sampling channel *****************************/

/**
 * @funcname pok_channel_sampling_init
 *
 * @description
 * Initializes a sampling channel at boot: allocates its three buffers; no
 * message.
 *
 * @params
 * @table
 * @row{channel, pok_channel_sampling_t *, [in,out] The channel.}
 * @endtable
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{message_alignment, const uint32_t, The alignment of each buffer}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_CHANNEL_POK_CHANNEL_SAMPLING_INIT_01}:
 *   @p pok_channel_sampling_init() shall give a sampling channel, at boot,
 *   three message buffers and no message.
 *   @traced_from{SRQ_JET_IPC_006, SRQ_JET_MEM_010}
 *   @traces_to{LLRQ_CHANNEL_POK_CHANNEL_SAMPLING_INIT_01}
 *
 * @llr
 * - @llrid{LLRQ_CHANNEL_POK_CHANNEL_SAMPLING_INIT_01}:
 *   @p pok_channel_sampling_init() shall set @p message_stride of @p channel to
 *   @p max_message_size rounded up to the alignment of @p int32_t (@p
 *   ALIGN_VAL()), @p messages to the result of @p ja_mem_alloc_aligned() for 3
 *   times @p message_stride and that alignment, @p read_pos_next and
 *   @p read_pos to 0, @p{message_sizes[0]} to 0 and @p write_pos to 1.
 *   @traced_from{HLRQ_CHANNEL_POK_CHANNEL_SAMPLING_INIT_01}
 *
 * @design
 * 1. Set @p message_alignment to @p{__alignof__(int32_t)}.
 *    @llrref{LLRQ_CHANNEL_POK_CHANNEL_SAMPLING_INIT_01}
 * 2. Call @p ALIGN_VAL() with the arguments @p{channel->max_message_size} and
 *    @p message_alignment, and store the result in @p{channel->message_stride}.
 *    @llrref{LLRQ_CHANNEL_POK_CHANNEL_SAMPLING_INIT_01}
 * 3. Call @p ja_mem_alloc_aligned() with the arguments
 *    @p{3U * channel->message_stride} and @p message_alignment, and store the
 *    result in @p{channel->messages}.
 *    @llrref{LLRQ_CHANNEL_POK_CHANNEL_SAMPLING_INIT_01}
 * 4. Set @p{channel->read_pos_next} to @p 0.
 *    @llrref{LLRQ_CHANNEL_POK_CHANNEL_SAMPLING_INIT_01}
 * 5. Set @p{channel->read_pos} to @p 0.
 *    @llrref{LLRQ_CHANNEL_POK_CHANNEL_SAMPLING_INIT_01}
 * 6. Set @p{channel->message_sizes[0]} to @p 0.
 *    @llrref{LLRQ_CHANNEL_POK_CHANNEL_SAMPLING_INIT_01}
 * 7. Set @p{channel->write_pos} to @p 1.
 *    @llrref{LLRQ_CHANNEL_POK_CHANNEL_SAMPLING_INIT_01}
 *
 * @calls
 * - ALIGN_VAL()
 * - ja_mem_alloc_aligned()
 */
void pok_channel_sampling_init(pok_channel_sampling_t* channel)
{
    const uint32_t message_alignment = __alignof__(int32_t);

    channel->message_stride = ALIGN_VAL(channel->max_message_size,
        message_alignment);
    channel->messages = ja_mem_alloc_aligned(3U * channel->message_stride,
        message_alignment);

    channel->read_pos_next = 0;
    channel->read_pos = 0;

    // Mark the first message as empty.
    channel->message_sizes[0] = 0;

    channel->write_pos = 1;
}

/**
 * @funcname channel_sampling_message_at
 *
 * @description
 * Returns one of the three buffers of a sampling channel.
 *
 * @params
 * @table
 * @row{channel, pok_channel_sampling_t *, [in] The channel.}
 * @row{pos, int32_t, [in] The buffer, 0 to 2.}
 * @endtable
 *
 * @return The buffer.
 *
 * @globals
 * None.
 *
 * @locals
 * None.
 *
 * @hlr
 * - @hlrid{HLRQ_CHANNEL_CHANNEL_SAMPLING_MESSAGE_AT_01}:
 *   @p channel_sampling_message_at() shall give one of the three buffers of a
 *   sampling channel.
 *   @traced_from{SRQ_JET_IPC_006}
 *   @traces_to{LLRQ_CHANNEL_CHANNEL_SAMPLING_MESSAGE_AT_01}
 *
 * @llr
 * - @llrid{LLRQ_CHANNEL_CHANNEL_SAMPLING_MESSAGE_AT_01}:
 *   @p channel_sampling_message_at() shall return the address of the element
 *   @p pos times @p message_stride of @p messages of @p channel.
 *   @traced_from{HLRQ_CHANNEL_CHANNEL_SAMPLING_MESSAGE_AT_01}
 *
 * @design
 * 1. Return the address of
 *    @p{channel->messages[(size_t)pos * channel->message_stride]}.
 *    @llrref{LLRQ_CHANNEL_CHANNEL_SAMPLING_MESSAGE_AT_01}
 *
 * @calls
 * None.
 */
static char* channel_sampling_message_at(
    pok_channel_sampling_t* channel, int32_t pos)
{
    assert((pos >= 0) && (pos <= 2));

    return &channel->messages[(size_t)pos * channel->message_stride];
}


/**
 * @funcname pok_channel_sampling_r_get_message
 *
 * @description
 * Returns the last message of a sampling channel, with its size and time, and
 * makes it the one being read.
 *
 * @params
 * @table
 * @row{channel, pok_channel_sampling_t *, [in,out] The channel.}
 * @row{size, pok_message_size_t *, [out] Where the message's size is stored.}
 * @row{timestamp, pok_time_t *, [out] Where the message's time is stored.}
 * @endtable
 *
 * @return The message, or NULL if there is none.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{message_size, pok_message_size_t, The message's size (0: none)}
 * @row{read_pos, uint8_t, The buffer of the message}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_CHANNEL_POK_CHANNEL_SAMPLING_R_GET_MESSAGE_01}: If a message
 *   was written to a sampling channel, @p pok_channel_sampling_r_get_message()
 *   shall return the latest one, with its size and time of writing, without
 *   removing it.
 *   @traced_from{SRQ_JET_IPC_007}
 *   @traces_to{LLRQ_CHANNEL_POK_CHANNEL_SAMPLING_R_GET_MESSAGE_01,
 *     LLRQ_CHANNEL_POK_CHANNEL_SAMPLING_R_GET_MESSAGE_03}
 * - @hlrid{HLRQ_CHANNEL_POK_CHANNEL_SAMPLING_R_GET_MESSAGE_02}: If no message
 *   was written to a sampling channel, @p pok_channel_sampling_r_get_message()
 *   shall return @p NULL without giving a size or a time.
 *   @traced_from{SRQ_JET_IPC_007}
 *   @traces_to{LLRQ_CHANNEL_POK_CHANNEL_SAMPLING_R_GET_MESSAGE_02}
 *
 * @llr
 * - @llrid{LLRQ_CHANNEL_POK_CHANNEL_SAMPLING_R_GET_MESSAGE_01}:
 *   @p pok_channel_sampling_r_get_message() shall set @p read_pos of @p channel
 *   to @p read_pos_next, between a call of @p pok_preemption_disable() and a
 *   call of @p{__pok_preemption_enable()}.
 *   @traced_from{HLRQ_CHANNEL_POK_CHANNEL_SAMPLING_R_GET_MESSAGE_01}
 * - @llrid{LLRQ_CHANNEL_POK_CHANNEL_SAMPLING_R_GET_MESSAGE_02}: If
 *   @p{message_sizes[read_pos]} is 0, @p pok_channel_sampling_r_get_message()
 *   shall return NULL without writing at @p size and @p timestamp.
 *   @traced_from{HLRQ_CHANNEL_POK_CHANNEL_SAMPLING_R_GET_MESSAGE_02}
 * - @llrid{LLRQ_CHANNEL_POK_CHANNEL_SAMPLING_R_GET_MESSAGE_03}: If
 *   @p{message_sizes[read_pos]} is not 0,
 *   @p pok_channel_sampling_r_get_message() shall store it at @p size and
 *   @p{timestamps[read_pos]} at @p timestamp, and return the result of
 *   @p channel_sampling_message_at() for @p read_pos.
 *   @traced_from{HLRQ_CHANNEL_POK_CHANNEL_SAMPLING_R_GET_MESSAGE_01}
 *
 * @design
 * 1. Call @p pok_preemption_disable().
 *    @llrref{LLRQ_CHANNEL_POK_CHANNEL_SAMPLING_R_GET_MESSAGE_01}
 * 2. Set @p{channel->read_pos} to @p{channel->read_pos_next}.
 *    @llrref{LLRQ_CHANNEL_POK_CHANNEL_SAMPLING_R_GET_MESSAGE_01}
 * 3. Set @p read_pos to @p{channel->read_pos}.
 *    @llrref{LLRQ_CHANNEL_POK_CHANNEL_SAMPLING_R_GET_MESSAGE_01}
 * 4. Call @p{__pok_preemption_enable()}.
 *    @llrref{LLRQ_CHANNEL_POK_CHANNEL_SAMPLING_R_GET_MESSAGE_01}
 * 5. Set @p message_size to @p{channel->message_sizes[read_pos]}.
 *    @llrref{LLRQ_CHANNEL_POK_CHANNEL_SAMPLING_R_GET_MESSAGE_02},
 *    @llrref{LLRQ_CHANNEL_POK_CHANNEL_SAMPLING_R_GET_MESSAGE_03}
 * 6. If @p message_size is equal to @p{0U}:
 *    @llrref{LLRQ_CHANNEL_POK_CHANNEL_SAMPLING_R_GET_MESSAGE_02},
 *    @llrref{LLRQ_CHANNEL_POK_CHANNEL_SAMPLING_R_GET_MESSAGE_03}
 *    1. Return @p NULL.
 *       @llrref{LLRQ_CHANNEL_POK_CHANNEL_SAMPLING_R_GET_MESSAGE_02}
 * 7. Set @p{*size} to @p message_size.
 *    @llrref{LLRQ_CHANNEL_POK_CHANNEL_SAMPLING_R_GET_MESSAGE_03}
 * 8. Set @p{*timestamp} to @p{channel->timestamps[read_pos]}.
 *    @llrref{LLRQ_CHANNEL_POK_CHANNEL_SAMPLING_R_GET_MESSAGE_03}
 * 9. Call @p channel_sampling_message_at() with the arguments @p channel and
 *    @p read_pos, and return its result.
 *    @llrref{LLRQ_CHANNEL_POK_CHANNEL_SAMPLING_R_GET_MESSAGE_03}
 *
 * @calls
 * - pok_preemption_disable()
 * - @p{__pok_preemption_enable()}
 * - channel_sampling_message_at()
 */
const char* pok_channel_sampling_r_get_message(
    pok_channel_sampling_t* channel,
    pok_message_size_t* size,
    pok_time_t* timestamp)
{
    uint8_t read_pos;

    pok_preemption_disable();
    channel->read_pos = channel->read_pos_next;
    read_pos = channel->read_pos;
    __pok_preemption_enable();

    pok_message_size_t message_size = channel->message_sizes[read_pos];
    if(message_size == 0U) {
        return NULL;
    }

    *size = message_size;
    *timestamp = channel->timestamps[read_pos];

    return channel_sampling_message_at(channel, read_pos);
}

/**
 * @funcname pok_channel_sampling_r_clear_message
 *
 * @description
 * Clears the message being read (when the IN port is created).
 *
 * @params
 * @table
 * @row{channel, pok_channel_sampling_t *, [in,out] The channel.}
 * @endtable
 *
 * @globals
 * None.
 *
 * @locals
 * None.
 *
 * @hlr
 * - @hlrid{HLRQ_CHANNEL_POK_CHANNEL_SAMPLING_R_CLEAR_MESSAGE_01}:
 *   @p pok_channel_sampling_r_clear_message() shall clear the message being
 *   read of a sampling channel when its destination port is created.
 *   @traced_from{SRQ_JET_IPC_002, SRQ_JET_IPC_004}
 *   @traces_to{LLRQ_CHANNEL_POK_CHANNEL_SAMPLING_R_CLEAR_MESSAGE_01}
 *
 * @llr
 * - @llrid{LLRQ_CHANNEL_POK_CHANNEL_SAMPLING_R_CLEAR_MESSAGE_01}:
 *   @p pok_channel_sampling_r_clear_message() shall call
 *   @p pok_preemption_disable(), set @p{message_sizes[read_pos]} of @p channel
 *   to 0, and call @p{__pok_preemption_enable()}.
 *   @traced_from{HLRQ_CHANNEL_POK_CHANNEL_SAMPLING_R_CLEAR_MESSAGE_01}
 *
 * @design
 * 1. Call @p pok_preemption_disable().
 *    @llrref{LLRQ_CHANNEL_POK_CHANNEL_SAMPLING_R_CLEAR_MESSAGE_01}
 * 2. Set @p{channel->message_sizes[channel->read_pos]} to @p 0.
 *    @llrref{LLRQ_CHANNEL_POK_CHANNEL_SAMPLING_R_CLEAR_MESSAGE_01}
 * 3. Call @p{__pok_preemption_enable()}.
 *    @llrref{LLRQ_CHANNEL_POK_CHANNEL_SAMPLING_R_CLEAR_MESSAGE_01}
 *
 * @calls
 * - pok_preemption_disable()
 * - @p{__pok_preemption_enable()}
 */
void pok_channel_sampling_r_clear_message(pok_channel_sampling_t* channel)
{
    pok_preemption_disable();
    channel->message_sizes[channel->read_pos] = 0;
    __pok_preemption_enable();
}

/**
 * @funcname pok_channel_sampling_r_check_new_message
 *
 * @description
 * Tells whether a message came since the last read, and makes it the one being
 * read.
 *
 * @params
 * @table
 * @row{channel, pok_channel_sampling_t *, [in,out] The channel.}
 * @endtable
 *
 * @return TRUE if there is a new message.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{ret, pok_bool_t, The result}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_CHANNEL_POK_CHANNEL_SAMPLING_R_CHECK_NEW_MESSAGE_01}: If a
 *   message was written to a sampling channel since it was last read,
 *   @p pok_channel_sampling_r_check_new_message() shall make it the one being
 *   read and return @p{TRUE}.
 *   @traced_from{SRQ_JET_IPC_008}
 *   @traces_to{LLRQ_CHANNEL_POK_CHANNEL_SAMPLING_R_CHECK_NEW_MESSAGE_01,
 *     LLRQ_CHANNEL_POK_CHANNEL_SAMPLING_R_CHECK_NEW_MESSAGE_02}
 * - @hlrid{HLRQ_CHANNEL_POK_CHANNEL_SAMPLING_R_CHECK_NEW_MESSAGE_02}: If no
 *   message was written to a sampling channel since it was last read,
 *   @p pok_channel_sampling_r_check_new_message() shall return @p{FALSE}.
 *   @traced_from{SRQ_JET_IPC_008}
 *   @traces_to{LLRQ_CHANNEL_POK_CHANNEL_SAMPLING_R_CHECK_NEW_MESSAGE_03}
 *
 * @llr
 * - @llrid{LLRQ_CHANNEL_POK_CHANNEL_SAMPLING_R_CHECK_NEW_MESSAGE_01}:
 *   @p pok_channel_sampling_r_check_new_message() shall call
 *   @p pok_preemption_disable() before it reads the positions and
 *   @p{__pok_preemption_enable()} after it.
 *   @traced_from{HLRQ_CHANNEL_POK_CHANNEL_SAMPLING_R_CHECK_NEW_MESSAGE_01}
 * - @llrid{LLRQ_CHANNEL_POK_CHANNEL_SAMPLING_R_CHECK_NEW_MESSAGE_02}: If
 *   @p read_pos of @p channel is not @p read_pos_next,
 *   @p pok_channel_sampling_r_check_new_message() shall set @p read_pos to
 *   @p read_pos_next and return @p{TRUE}.
 *   @traced_from{HLRQ_CHANNEL_POK_CHANNEL_SAMPLING_R_CHECK_NEW_MESSAGE_01}
 * - @llrid{LLRQ_CHANNEL_POK_CHANNEL_SAMPLING_R_CHECK_NEW_MESSAGE_03}: If
 *   @p read_pos of @p channel is @p read_pos_next,
 *   @p pok_channel_sampling_r_check_new_message() shall return @p{FALSE}.
 *   @traced_from{HLRQ_CHANNEL_POK_CHANNEL_SAMPLING_R_CHECK_NEW_MESSAGE_02}
 *
 * @design
 * 1. Set @p ret to @p{FALSE}.
 *    @llrref{LLRQ_CHANNEL_POK_CHANNEL_SAMPLING_R_CHECK_NEW_MESSAGE_03}
 * 2. Call @p pok_preemption_disable().
 *    @llrref{LLRQ_CHANNEL_POK_CHANNEL_SAMPLING_R_CHECK_NEW_MESSAGE_01}
 * 3. If @p{channel->read_pos} is not equal to @p{channel->read_pos_next}:
 *    @llrref{LLRQ_CHANNEL_POK_CHANNEL_SAMPLING_R_CHECK_NEW_MESSAGE_02},
 *    @llrref{LLRQ_CHANNEL_POK_CHANNEL_SAMPLING_R_CHECK_NEW_MESSAGE_03}
 *    1. Set @p ret to @p{TRUE}.
 *       @llrref{LLRQ_CHANNEL_POK_CHANNEL_SAMPLING_R_CHECK_NEW_MESSAGE_02}
 *    2. Set @p{channel->read_pos} to @p{channel->read_pos_next}.
 *       @llrref{LLRQ_CHANNEL_POK_CHANNEL_SAMPLING_R_CHECK_NEW_MESSAGE_02}
 * 4. Call @p{__pok_preemption_enable()}.
 *    @llrref{LLRQ_CHANNEL_POK_CHANNEL_SAMPLING_R_CHECK_NEW_MESSAGE_01}
 * 5. Return @p ret.
 *    @llrref{LLRQ_CHANNEL_POK_CHANNEL_SAMPLING_R_CHECK_NEW_MESSAGE_02},
 *    @llrref{LLRQ_CHANNEL_POK_CHANNEL_SAMPLING_R_CHECK_NEW_MESSAGE_03}
 *
 * @calls
 * - pok_preemption_disable()
 * - @p{__pok_preemption_enable()}
 */
pok_bool_t pok_channel_sampling_r_check_new_message(pok_channel_sampling_t* channel)
{
    pok_bool_t ret = FALSE;

    pok_preemption_disable();
    if(channel->read_pos != channel->read_pos_next)
    {
        ret = TRUE;
        // TODO: This mark message as consumed. Do we need that?
        channel->read_pos = channel->read_pos_next;
    }
    __pok_preemption_enable();

    return ret;
}

/**
 * @funcname pok_channel_sampling_s_get_message
 *
 * @description
 * Returns the buffer the sender writes its next message into.
 *
 * @params
 * @table
 * @row{channel, pok_channel_sampling_t *, [in] The channel.}
 * @endtable
 *
 * @return The buffer.
 *
 * @globals
 * None.
 *
 * @locals
 * None.
 *
 * @hlr
 * - @hlrid{HLRQ_CHANNEL_POK_CHANNEL_SAMPLING_S_GET_MESSAGE_01}:
 *   @p pok_channel_sampling_s_get_message() shall give the buffer that the
 *   sender of a sampling channel writes its next message into.
 *   @traced_from{SRQ_JET_IPC_018}
 *   @traces_to{LLRQ_CHANNEL_POK_CHANNEL_SAMPLING_S_GET_MESSAGE_01}
 *
 * @llr
 * - @llrid{LLRQ_CHANNEL_POK_CHANNEL_SAMPLING_S_GET_MESSAGE_01}:
 *   @p pok_channel_sampling_s_get_message() shall return the result of
 *   @p channel_sampling_message_at() for @p channel and its @p write_pos.
 *   @traced_from{HLRQ_CHANNEL_POK_CHANNEL_SAMPLING_S_GET_MESSAGE_01}
 *
 * @design
 * 1. Call @p channel_sampling_message_at() with the arguments @p channel and
 *    @p{channel->write_pos}, and return its result.
 *    @llrref{LLRQ_CHANNEL_POK_CHANNEL_SAMPLING_S_GET_MESSAGE_01}
 *
 * @calls
 * - channel_sampling_message_at()
 */
char* pok_channel_sampling_s_get_message(
    pok_channel_sampling_t* channel)
{
    return channel_sampling_message_at(channel, channel->write_pos);
}

/**
 * @funcname pok_channel_sampling_send_message
 *
 * @description
 * Publishes the message written in the sender's buffer, with its size and the
 * current time, and gives the sender the buffer that is neither being read nor
 * published.
 *
 * @params
 * @table
 * @row{channel, pok_channel_sampling_t *, [in,out] The channel.}
 * @row{size, pok_message_size_t, [in] The message's size (not 0).}
 * @endtable
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{read_pos_next, uint8_t, The buffer just published}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_CHANNEL_POK_CHANNEL_SAMPLING_SEND_MESSAGE_01}:
 *   @p pok_channel_sampling_send_message() shall publish the message that the
 *   sender wrote, with its size and the present time, as the latest message of
 *   a sampling channel, replacing the one before, and give the sender a buffer
 *   that is neither being read nor published.
 *   @traced_from{SRQ_JET_IPC_006, SRQ_JET_IPC_018}
 *   @traces_to{LLRQ_CHANNEL_POK_CHANNEL_SAMPLING_SEND_MESSAGE_01}
 *
 * @llr
 * - @llrid{LLRQ_CHANNEL_POK_CHANNEL_SAMPLING_SEND_MESSAGE_01}:
 *   @p pok_channel_sampling_send_message() shall call
 *   @p pok_preemption_disable(), set @p read_pos_next of @p channel to
 *   @p write_pos, set @p timestamps and @p message_sizes of that position to
 *   the result of @p jet_system_time() and @p size, set @p write_pos to 3 minus
 *   @p read_pos minus that position, and call @p{__pok_preemption_enable()}.
 *   @traced_from{HLRQ_CHANNEL_POK_CHANNEL_SAMPLING_SEND_MESSAGE_01}
 *
 * @design
 * 1. Call @p pok_preemption_disable().
 *    @llrref{LLRQ_CHANNEL_POK_CHANNEL_SAMPLING_SEND_MESSAGE_01}
 * 2. Set @p read_pos_next to @p{channel->write_pos}.
 *    @llrref{LLRQ_CHANNEL_POK_CHANNEL_SAMPLING_SEND_MESSAGE_01}
 * 3. Set @p{channel->read_pos_next} to @p read_pos_next.
 *    @llrref{LLRQ_CHANNEL_POK_CHANNEL_SAMPLING_SEND_MESSAGE_01}
 * 4. Set @p{channel->timestamps[read_pos_next]} to @p jet_system_time().
 *    @llrref{LLRQ_CHANNEL_POK_CHANNEL_SAMPLING_SEND_MESSAGE_01}
 * 5. Set @p{channel->message_sizes[read_pos_next]} to @p size.
 *    @llrref{LLRQ_CHANNEL_POK_CHANNEL_SAMPLING_SEND_MESSAGE_01}
 * 6. Set @p{channel->write_pos} to @p{3U - channel->read_pos - read_pos_next}.
 *    @llrref{LLRQ_CHANNEL_POK_CHANNEL_SAMPLING_SEND_MESSAGE_01}
 * 7. Call @p{__pok_preemption_enable()}.
 *    @llrref{LLRQ_CHANNEL_POK_CHANNEL_SAMPLING_SEND_MESSAGE_01}
 *
 * @calls
 * - pok_preemption_disable()
 * - ja_system_time()
 * - @p{__pok_preemption_enable()}
 */
void pok_channel_sampling_send_message(
    pok_channel_sampling_t* channel,
    pok_message_size_t size)
{
    uint8_t read_pos_next;

    assert(size != 0U);

    pok_preemption_disable();
    read_pos_next = channel->write_pos;
    channel->read_pos_next = read_pos_next;
    channel->timestamps[read_pos_next] = jet_system_time();
    channel->message_sizes[read_pos_next] = size;

    /*
     * The only choice for `write_pos`, which can differ from both
     * `read_pos` and `read_pos_next`.
     * 
     * (read_pos + read_pos_next + write_pos = 0 + 1 + 2 = 3).
     */
    channel->write_pos = 3U - channel->read_pos - read_pos_next;
    __pok_preemption_enable();
}

/**
 * @funcname pok_channel_sampling_s_clear_message
 *
 * @description
 * Withdraws the published message (when the OUT port is created): the next
 * message is the one being read.
 *
 * @params
 * @table
 * @row{channel, pok_channel_sampling_t *, [in,out] The channel.}
 * @endtable
 *
 * @globals
 * None.
 *
 * @locals
 * None.
 *
 * @hlr
 * - @hlrid{HLRQ_CHANNEL_POK_CHANNEL_SAMPLING_S_CLEAR_MESSAGE_01}:
 *   @p pok_channel_sampling_s_clear_message() shall withdraw the published
 *   message of a sampling channel that was not read yet, when its source port
 *   is created.
 *   @traced_from{SRQ_JET_IPC_002, SRQ_JET_IPC_004}
 *   @traces_to{LLRQ_CHANNEL_POK_CHANNEL_SAMPLING_S_CLEAR_MESSAGE_01}
 *
 * @llr
 * - @llrid{LLRQ_CHANNEL_POK_CHANNEL_SAMPLING_S_CLEAR_MESSAGE_01}:
 *   @p pok_channel_sampling_s_clear_message() shall call
 *   @p pok_preemption_disable(), set @p read_pos_next of @p channel to
 *   @p read_pos, and call @p{__pok_preemption_enable()}.
 *   @traced_from{HLRQ_CHANNEL_POK_CHANNEL_SAMPLING_S_CLEAR_MESSAGE_01}
 *
 * @design
 * 1. Call @p pok_preemption_disable().
 *    @llrref{LLRQ_CHANNEL_POK_CHANNEL_SAMPLING_S_CLEAR_MESSAGE_01}
 * 2. Set @p{channel->read_pos_next} to @p{channel->read_pos}.
 *    @llrref{LLRQ_CHANNEL_POK_CHANNEL_SAMPLING_S_CLEAR_MESSAGE_01}
 * 3. Call @p{__pok_preemption_enable()}.
 *    @llrref{LLRQ_CHANNEL_POK_CHANNEL_SAMPLING_S_CLEAR_MESSAGE_01}
 *
 * @calls
 * - pok_preemption_disable()
 * - @p{__pok_preemption_enable()}
 */
void pok_channel_sampling_s_clear_message(pok_channel_sampling_t* channel)
{
    pok_preemption_disable();
    channel->read_pos_next = channel->read_pos;
    __pok_preemption_enable();
}

/**
 * @funcname pok_channels_init_all
 *
 * @description
 * Initializes every queuing and sampling channel of the configuration at boot.
 *
 * @globals
 * @table
 * @row{pok_channels_queuing, pok_channel_queuing_t[], The queuing channels
 *   (generated)}
 * @row{pok_channels_queuing_n, uint8_t, The number of queuing channels}
 * @row{pok_channels_sampling, pok_channel_sampling_t[], The sampling channels
 *   (generated)}
 * @row{pok_channels_sampling_n, uint8_t, The number of sampling channels}
 * @endtable
 *
 * @locals
 * @table
 * @row{i, uint32_t, The index of a channel}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_CHANNEL_POK_CHANNELS_INIT_ALL_01}: @p pok_channels_init_all()
 *   shall initialize every queuing and sampling channel of the configuration at
 *   boot.
 *   @traced_from{SRQ_JET_BOOT_002, SRQ_JET_IPC_001, SRQ_JET_IPC_016}
 *   @traces_to{LLRQ_CHANNEL_POK_CHANNELS_INIT_ALL_01}
 *
 * @llr
 * - @llrid{LLRQ_CHANNEL_POK_CHANNELS_INIT_ALL_01}: @p pok_channels_init_all()
 *   shall call @p pok_channel_queuing_init() for each of the
 *   @p pok_channels_queuing_n queuing channels and
 *   @p pok_channel_sampling_init() for each of the @p pok_channels_sampling_n
 *   sampling channels.
 *   @traced_from{HLRQ_CHANNEL_POK_CHANNELS_INIT_ALL_01}
 *
 * @design
 * 1. Set @p i to @p{0U}; then while @p i is less than
 *    @p pok_channels_queuing_n, repeat (after each pass: increment @p i):
 *    @llrref{LLRQ_CHANNEL_POK_CHANNELS_INIT_ALL_01}
 *    1. Call @p pok_channel_queuing_init() with the address of
 *       @p{pok_channels_queuing[i]}.
 * 2. Set @p i to @p{0U}; then while @p i is less than
 *    @p pok_channels_sampling_n, repeat (after each pass: increment @p i):
 *    @llrref{LLRQ_CHANNEL_POK_CHANNELS_INIT_ALL_01}
 *    1. Call @p pok_channel_sampling_init() with the address of
 *       @p{pok_channels_sampling[i]}.
 *
 * @calls
 * - pok_channel_queuing_init()
 * - pok_channel_sampling_init()
 */
void pok_channels_init_all(void)
{
    uint32_t i;

    for(i = 0U; i < pok_channels_queuing_n; i++)
    {
        pok_channel_queuing_init(&pok_channels_queuing[i]);
    }

    for(i = 0U; i < pok_channels_sampling_n; i++)
    {
        pok_channel_sampling_init(&pok_channels_sampling[i]);
    }
}
