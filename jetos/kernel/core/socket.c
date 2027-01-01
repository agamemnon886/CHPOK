/*
 * Copyright (C) 2027 Kirill Brazhnikov <agamemnon886@gmail.com>
 *
 * Redistribution and use in source and binary forms, with or without
 * modification, are permitted provided that the following conditions
 * are met:
 *
 * 1. Redistributions of source code must retain the above copyright
 *    notice, this list of conditions and the following disclaimer.
 *
 * 2. Redistributions in binary form must reproduce the above copyright
 *    notice, this list of conditions and the following disclaimer in the
 *    documentation and/or other materials provided with the distribution.
 *
 * THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS
 * "AS IS" AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT
 * LIMITED TO, THE IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR
 * A PARTICULAR PURPOSE ARE DISCLAIMED. IN NO EVENT SHALL THE COPYRIGHT
 * HOLDER OR CONTRIBUTORS BE LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL,
 * SPECIAL, EXEMPLARY, OR CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT
 * LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES; LOSS OF USE,
 * DATA, OR PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY
 * THEORY OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT
 * (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE
 * OF THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
 *
 * Modified by Kirill Brazhnikov, 2027-01-01: a process can wait for messages
 * and for room in several ports at once: is_room_there(). JET_SOCKET_PROBE.
 */

/*
	The sockets of POSIX in the kernel: it carries messages between the
	ports of the partitions, as config.xml allows it (<Sockets>).
*/

/**
 * @file
 * Carries messages between the sockets of partitions.
 *
 * Each port has memory for its messages from the start, which nobody else can
 * use up. A message goes straight into the ports that get it: it is there as a
 * whole, or not at all.
 */

#include <alloc.h>
#include <errno.h>
#include <libc.h>
#include <types.h>
#include <core/partition_arinc.h>
#include <core/sched.h>
#include <core/socket.h>
#include <core/uaccess.h>

/**
 * @funcname is_open
 *
 * @description
 * Whether a port is open. A port that its partition has opened before it was
 * started again is closed.
 *
 * @params
 * @table
 * @row{port, const jet_socket_port_t *, [in] The port.}
 * @endtable
 *
 * @return TRUE if it is open, FALSE if not.
 *
 * @globals
 * None.
 *
 * @locals
 * None.
 *
 * @hlr
 * - @hlrid{HLRQ_SOCKET_IS_OPEN_01}: If the partition of @p port has opened the
 *   port since its last start and not closed it, @p is_open() shall return
 *   @p{TRUE}.
 *   @traced_from{SRQ_JET_IPC_028}
 *   @traces_to{LLRQ_SOCKET_IS_OPEN_01}
 * - @hlrid{HLRQ_SOCKET_IS_OPEN_02}: If it has not, @p is_open() shall return
 *   @p{FALSE}.
 *   @traced_from{SRQ_JET_IPC_028}
 *   @traces_to{LLRQ_SOCKET_IS_OPEN_02}
 *
 * @llr
 * - @llrid{LLRQ_SOCKET_IS_OPEN_01}: If @p generation of @p port is equal to
 *   @p partition_generation of its @p{part}, @p is_open() shall return
 *   @p{TRUE}.
 *   @traced_from{HLRQ_SOCKET_IS_OPEN_01}
 * - @llrid{LLRQ_SOCKET_IS_OPEN_02}: If they are different, @p is_open() shall
 *   return @p{FALSE}.
 *   @traced_from{HLRQ_SOCKET_IS_OPEN_02}
 *
 * @design
 * 1. Return whether @p{port->generation} is equal to
 *    @p{port->part->partition_generation}. @llrref{LLRQ_SOCKET_IS_OPEN_01},
 *    @llrref{LLRQ_SOCKET_IS_OPEN_02}
 *
 * @calls
 * None.
 */
/*
	MISRA C:2025 Rule 11.5 deviation (this file): the allocator and the
	jet_user_to_kernel*() helpers return an address as a pointer to void,
	which is converted to the type of the object there.
*/

static pok_bool_t is_open(const jet_socket_port_t* port)
{
    return port->generation == port->part->partition_generation;
}

/**
 * @funcname find_open_port
 *
 * @description
 * Gives an open port of the current partition.
 *
 * @params
 * @table
 * @row{id, uint32_t, [in] The id that jet_socket_open() has given; it may be
 *   any number.}
 * @endtable
 *
 * @return The port, or NULL if the partition has none that is open with this
 *         id.
 *
 * @globals
 * @table
 * @row{current_partition_arinc, pok_partition_arinc_t *, The running partition,
 *   as an ARINC 653 partition}
 * @endtable
 *
 * @locals
 * @table
 * @row{port, jet_socket_port_t *, The port}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_SOCKET_FIND_OPEN_PORT_01}: If @p id is that of an open port of
 *   the current partition, @p find_open_port() shall return the address of the
 *   port.
 *   @traced_from{SRQ_JET_IPC_024, SRQ_JET_IPC_028}
 *   @traces_to{LLRQ_SOCKET_FIND_OPEN_PORT_01}
 * - @hlrid{HLRQ_SOCKET_FIND_OPEN_PORT_02}: If the partition has no port with
 *   this id, or the port is not open, @p find_open_port() shall return NULL.
 *   @traced_from{SRQ_JET_IPC_024, SRQ_JET_IPC_028}
 *   @traces_to{LLRQ_SOCKET_FIND_OPEN_PORT_02}
 *
 * @llr
 * - @llrid{LLRQ_SOCKET_FIND_OPEN_PORT_01}: If @p id is less than
 *   @p nsocket_ports of the current partition, and @p is_open() returns true
 *   for the element @p id of its @p{socket_ports}, @p find_open_port() shall
 *   return the address of this element.
 *   @traced_from{HLRQ_SOCKET_FIND_OPEN_PORT_01}
 * - @llrid{LLRQ_SOCKET_FIND_OPEN_PORT_02}: If @p id is not less than
 *   @p{nsocket_ports}, or @p is_open() returns false for the element,
 *   @p find_open_port() shall return NULL.
 *   @traced_from{HLRQ_SOCKET_FIND_OPEN_PORT_02}
 *
 * @design
 * 1. Set @p port to @p NULL. @llrref{LLRQ_SOCKET_FIND_OPEN_PORT_02}
 * 2. If @p id is less than @p{current_partition_arinc->nsocket_ports} and
 *    @p{is_open(&current_partition_arinc->socket_ports[id])} is true:
 *    @llrref{LLRQ_SOCKET_FIND_OPEN_PORT_01}
 *    1. Set @p port to the address of
 *       @p{current_partition_arinc->socket_ports[id]}.
 * 3. Return @p port. @llrref{LLRQ_SOCKET_FIND_OPEN_PORT_01},
 *    @llrref{LLRQ_SOCKET_FIND_OPEN_PORT_02}
 *
 * @calls
 * - is_open()
 */
static jet_socket_port_t* find_open_port(uint32_t id)
{
    jet_socket_port_t* port = NULL;

    if ((id < current_partition_arinc->nsocket_ports)
        && is_open(&current_partition_arinc->socket_ports[id])) {
        port = &current_partition_arinc->socket_ports[id];
    }

    return port;
}

/**
 * @funcname find_number
 *
 * @description
 * Looks for a port of the current partition.
 *
 * @params
 * @table
 * @row{number, uint32_t, [in] The port, or 0 for the first one that is not
 *   open.}
 * @endtable
 *
 * @return The port, or NULL if there is none.
 *
 * @globals
 * @table
 * @row{current_partition_arinc, pok_partition_arinc_t *, The running partition,
 *   as an ARINC 653 partition}
 * @endtable
 *
 * @locals
 * @table
 * @row{found, jet_socket_port_t *, The port that is found}
 * @row{i, uint32_t, The index in the loop}
 * @row{port, jet_socket_port_t *, The port with the index i}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_SOCKET_FIND_NUMBER_01}: If @p number is one of the ports that
 *   the configuration gives the current partition, @p find_number() shall
 *   return the address of this port.
 *   @traced_from{SRQ_JET_IPC_024, SRQ_JET_IPC_027}
 *   @traces_to{LLRQ_SOCKET_FIND_NUMBER_01}
 * - @hlrid{HLRQ_SOCKET_FIND_NUMBER_02}: If @p number is 0 and a port of the
 *   partition is not open, @p find_number() shall return the address of the
 *   first such port.
 *   @traced_from{SRQ_JET_IPC_024}
 *   @traces_to{LLRQ_SOCKET_FIND_NUMBER_02}
 * - @hlrid{HLRQ_SOCKET_FIND_NUMBER_03}: If there is no such port,
 *   @p find_number() shall return NULL.
 *   @traced_from{SRQ_JET_IPC_024, SRQ_JET_IPC_027}
 *   @traces_to{LLRQ_SOCKET_FIND_NUMBER_03}
 *
 * @llr
 * - @llrid{LLRQ_SOCKET_FIND_NUMBER_01}: If @p number is the @p number of an
 *   element of @p socket_ports of the current partition, @p find_number() shall
 *   return the address of this element.
 *   @traced_from{HLRQ_SOCKET_FIND_NUMBER_01}
 * - @llrid{LLRQ_SOCKET_FIND_NUMBER_02}: If @p number is 0 and @p is_open()
 *   returns false for an element, @p find_number() shall return the address of
 *   the first such element.
 *   @traced_from{HLRQ_SOCKET_FIND_NUMBER_02}
 * - @llrid{LLRQ_SOCKET_FIND_NUMBER_03}: If no element has the @p number
 *   @p{number}, and @p number is not 0 or @p is_open() returns true for all
 *   elements, @p find_number() shall return NULL.
 *   @traced_from{HLRQ_SOCKET_FIND_NUMBER_03}
 *
 * @design
 * 1. Set @p found to @p NULL. @llrref{LLRQ_SOCKET_FIND_NUMBER_03}
 * 2. Set @p i to @p{0U}; then while @p i is less than
 *    @p{current_partition_arinc->nsocket_ports}, repeat (after each pass:
 *    increment @p i): @llrref{LLRQ_SOCKET_FIND_NUMBER_01},
 *    @llrref{LLRQ_SOCKET_FIND_NUMBER_02}
 *    1. Set @p port to the address of
 *       @p{current_partition_arinc->socket_ports[i]}.
 *    2. If @p{port->number} is equal to @p{number}, or @p number is equal to
 *       @p{0U}, @p found is NULL and @p{is_open(port)} is false:
 *       1. Set @p found to @p port.
 * 3. Return @p found. @llrref{LLRQ_SOCKET_FIND_NUMBER_01},
 *    @llrref{LLRQ_SOCKET_FIND_NUMBER_02}, @llrref{LLRQ_SOCKET_FIND_NUMBER_03}
 *
 * @calls
 * - is_open()
 */
static jet_socket_port_t* find_number(uint32_t number)
{
    jet_socket_port_t* found = NULL;

    for (uint32_t i = 0U; i < current_partition_arinc->nsocket_ports; i++) {
        jet_socket_port_t* port = &current_partition_arinc->socket_ports[i];

        if ((port->number == number)
            || ((number == 0U) && (found == NULL) && !is_open(port))) {
            found = port;
        }
    }

    return found;
}

/**
 * @funcname jet_sockets_init
 *
 * @description
 * Gives each port of each partition the memory for all its messages, when the
 * kernel starts. Nothing is allocated later.
 *
 * @globals
 * @table
 * @row{pok_partitions_arinc, pok_partition_arinc_t[], The partitions}
 * @row{pok_partitions_arinc_n, const uint8_t, How many there are}
 * @endtable
 *
 * @locals
 * @table
 * @row{i, uint32_t, The index of the partition}
 * @row{j, uint32_t, The index of the port}
 * @row{part, pok_partition_arinc_t *, The partition}
 * @row{port, jet_socket_port_t *, The port}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_SOCKET_JET_SOCKETS_INIT_01}: @p jet_sockets_init() shall
 *   reserve for each port that the configuration gives a partition the memory
 *   for the most messages of the largest size that it has there.
 *   @traced_from{SRQ_JET_IPC_025, SRQ_JET_IPC_026}
 *   @traces_to{LLRQ_SOCKET_JET_SOCKETS_INIT_01}
 *
 * @llr
 * - @llrid{LLRQ_SOCKET_JET_SOCKETS_INIT_01}: For each element @p j of
 *   @p socket_ports of each element of @p{pok_partitions_arinc},
 *   @p jet_sockets_init() shall set @p id to @p{j}, @p part to the address of
 *   the @p base_part of the partition, @p data to @p ja_mem_alloc_aligned() of
 *   @p max_nb_message times @p{JET_SOCKET_STRIDE()} of @p max_message_size
 *   bytes, and @p messages to @p ja_mem_alloc_aligned() of @p max_nb_message
 *   elements, both aligned for a @p{jet_socket_message_t}.
 *   @traced_from{HLRQ_SOCKET_JET_SOCKETS_INIT_01}
 *
 * @design
 * 1. Set @p i to @p{0U}; then while @p i is less than
 *    @p{pok_partitions_arinc_n}, repeat (after each pass: increment @p i):
 *    @llrref{LLRQ_SOCKET_JET_SOCKETS_INIT_01}
 *    1. Set @p part to the address of @p{pok_partitions_arinc[i]}.
 *    2. Set @p j to @p{0U}; then while @p j is less than
 *       @p{part->nsocket_ports}, repeat (after each pass: increment @p j):
 *       1. Set @p port to the address of @p{part->socket_ports[j]}.
 *       2. Set @p{port->id} to @p{(uint16_t) j}.
 *       3. Set @p{port->part} to the address of @p{part->base_part}.
 *       4. Call @p ja_mem_alloc_aligned() with the arguments
 *          @p{JET_SOCKET_STRIDE(port->max_message_size) * port->max_nb_message}
 *          and @p{__alignof__(jet_socket_message_t)}, and store the result in
 *          @p{port->data}.
 *       5. Call @p ja_mem_alloc_aligned() with the arguments
 *          @p{sizeof(*port->messages) * port->max_nb_message} and
 *          @p{__alignof__(jet_socket_message_t)}, and store the result in
 *          @p{port->messages}.
 *
 * @calls
 * - ja_mem_alloc_aligned()
 */
void jet_sockets_init(void)
{
    for (uint32_t i = 0U; i < pok_partitions_arinc_n; i++) {
        pok_partition_arinc_t* part = &pok_partitions_arinc[i];

        for (uint32_t j = 0U; j < part->nsocket_ports; j++) {
            jet_socket_port_t* port = &part->socket_ports[j];

            port->id = (uint16_t) j;
            port->part = &part->base_part;
            port->data = ja_mem_alloc_aligned(
                JET_SOCKET_STRIDE(port->max_message_size)
                * port->max_nb_message, __alignof__(jet_socket_message_t));
            port->messages = ja_mem_alloc_aligned(
                sizeof(*port->messages) * port->max_nb_message,
                __alignof__(jet_socket_message_t));
        }
    }
}

/**
 * @funcname sender_bit
 *
 * @description
 * Gives the bit of the current partition in the member senders of a port.
 *
 * @return The bit: that of the number 0 for the first partition.
 *
 * @globals
 * @table
 * @row{current_partition, pok_partition_t *, The running partition}
 * @endtable
 *
 * @locals
 * None.
 *
 * @hlr
 * - @hlrid{HLRQ_SOCKET_SENDER_BIT_01}: @p sender_bit() shall return a
 *   number with only one bit set, another one for each partition.
 *   @traced_from{SRQ_JET_IPC_031}
 *   @traces_to{LLRQ_SOCKET_SENDER_BIT_01}
 *
 * @llr
 * - @llrid{LLRQ_SOCKET_SENDER_BIT_01}: @p sender_bit() shall return 1, shifted
 *   to the left by the @p space_id of the current partition less 1: the index
 *   of the partition in @p{pok_partitions_arinc}.
 *   @traced_from{HLRQ_SOCKET_SENDER_BIT_01}
 *
 * @design
 * 1. Return @p{1U << (current_partition->space_id - 1U)}.
 *    @llrref{LLRQ_SOCKET_SENDER_BIT_01}
 *
 * @calls
 * None.
 */
static uint32_t sender_bit(void)
{
    // The first partition has the space 1.
    return 1U << (current_partition->space_id - 1U);
}

/**
 * @funcname has_room
 *
 * @description
 * Whether a port has room for a message. Called with preemption disabled.
 *
 * @params
 * @table
 * @row{port, const jet_socket_port_t *, [in] The port.}
 * @row{size, uint32_t, [in] How many bytes the message has.}
 * @endtable
 *
 * @return TRUE if it has, FALSE if not.
 *
 * @globals
 * None.
 *
 * @locals
 * None.
 *
 * @hlr
 * - @hlrid{HLRQ_SOCKET_HAS_ROOM_01}: If no message is in the port,
 *   @p has_room() shall return @p{TRUE}.
 *   @traced_from{SRQ_JET_IPC_026, SRQ_JET_IPC_032}
 *   @traces_to{LLRQ_SOCKET_HAS_ROOM_01}
 * - @hlrid{HLRQ_SOCKET_HAS_ROOM_02}: If the port has fewer messages than it can
 *   have, and with this one not more bytes than may wait there, @p has_room()
 *   shall return @p{TRUE}.
 *   @traced_from{SRQ_JET_IPC_026, SRQ_JET_IPC_032}
 *   @traces_to{LLRQ_SOCKET_HAS_ROOM_01}
 * - @hlrid{HLRQ_SOCKET_HAS_ROOM_03}: If a message is in the port, and the port
 *   has as many messages as it can have or would have more bytes than may wait
 *   there, @p has_room() shall return @p{FALSE}.
 *   @traced_from{SRQ_JET_IPC_026, SRQ_JET_IPC_032}
 *   @traces_to{LLRQ_SOCKET_HAS_ROOM_02}
 *
 * @llr
 * - @llrid{LLRQ_SOCKET_HAS_ROOM_01}: If @p count of the port is 0, or it is
 *   less than @p max_nb_message and @p used plus @p size is not greater than
 *   @p{buffer_size}, @p has_room() shall return @p{TRUE}.
 *   @traced_from{HLRQ_SOCKET_HAS_ROOM_01, HLRQ_SOCKET_HAS_ROOM_02}
 * - @llrid{LLRQ_SOCKET_HAS_ROOM_02}: If @p count of the port is not 0, and it
 *   is not less than @p max_nb_message or @p used plus @p size is greater than
 *   @p{buffer_size}, @p has_room() shall return @p{FALSE}.
 *   @traced_from{HLRQ_SOCKET_HAS_ROOM_03}
 *
 * @design
 * 1. Return whether @p{port->count} is equal to @p{0U}, or @p{port->count} is
 *    less than @p{port->max_nb_message} and @p{(port->used + size)} is less
 *    than or equal to @p{port->buffer_size}. @llrref{LLRQ_SOCKET_HAS_ROOM_01},
 *    @llrref{LLRQ_SOCKET_HAS_ROOM_02}
 *
 * @calls
 * None.
 */
static pok_bool_t has_room(const jet_socket_port_t* port, uint32_t size)
{
    return (port->count == 0U)
        || ((port->count < port->max_nb_message)
            && ((port->used + size) <= port->buffer_size));
}

/**
 * @funcname tell_senders
 *
 * @description
 * Wakes the partitions that wait for room in a port. Called with preemption
 * disabled. A partition gets one event, also if it waits for several ports: its
 * processes then look at their ports again.
 *
 * @params
 * @table
 * @row{port, jet_socket_port_t *, [in,out] The port.}
 * @endtable
 *
 * @globals
 * @table
 * @row{pok_partitions_arinc, pok_partition_arinc_t[], The partitions}
 * @row{pok_partitions_arinc_n, const uint8_t, How many there are}
 * @endtable
 *
 * @locals
 * @table
 * @row{i, uint32_t, The index in the loop}
 * @row{part, pok_partition_arinc_t *, The partition with the index i}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_SOCKET_TELL_SENDERS_01}: @p tell_senders() shall tell each
 *   partition that waits for room in the port once that there may be room now.
 *   @traced_from{SRQ_JET_IPC_031}
 *   @traces_to{LLRQ_SOCKET_TELL_SENDERS_01, LLRQ_SOCKET_TELL_SENDERS_03}
 * - @hlrid{HLRQ_SOCKET_TELL_SENDERS_02}: If a partition has been told of
 *   another port and has not waited again since then, @p tell_senders() shall
 *   not tell it a second time.
 *   @traced_from{SRQ_JET_IPC_031}
 *   @traces_to{LLRQ_SOCKET_TELL_SENDERS_02}
 *
 * @llr
 * - @llrid{LLRQ_SOCKET_TELL_SENDERS_01}: For each partition @p i whose bit is
 *   set in @p senders of the port and whose @p is_room_wanted is true,
 *   @p tell_senders() shall set @p is_room_wanted to false and call
 *   @p pok_partition_add_event() once for its @p base_part with
 *   @p{JET_PARTITION_EVENT_TYPE_SOCKET_ROOM} and 0.
 *   @traced_from{HLRQ_SOCKET_TELL_SENDERS_01}
 * - @llrid{LLRQ_SOCKET_TELL_SENDERS_02}: For a partition whose bit is not set
 *   in @p{senders}, or whose @p is_room_wanted is false, @p tell_senders()
 *   shall not call @p{pok_partition_add_event()}.
 *   @traced_from{HLRQ_SOCKET_TELL_SENDERS_02}
 * - @llrid{LLRQ_SOCKET_TELL_SENDERS_03}: @p tell_senders() shall set @p senders
 *   of the port to 0 after that.
 *   @traced_from{HLRQ_SOCKET_TELL_SENDERS_01}
 *
 * @design
 * 1. Set @p i to @p{0U}; then while @p i is less than
 *    @p{pok_partitions_arinc_n}, repeat (after each pass: increment @p i):
 *    @llrref{LLRQ_SOCKET_TELL_SENDERS_01}, @llrref{LLRQ_SOCKET_TELL_SENDERS_02}
 *    1. Set @p part to the address of @p{pok_partitions_arinc[i]}.
 *    2. If @p{(port->senders & (1U << i))} is not equal to @p{0U} and
 *       @p{part->is_room_wanted} is true:
 *       1. Set @p{part->is_room_wanted} to @p{FALSE}.
 *          @llrref{LLRQ_SOCKET_TELL_SENDERS_01}
 *       2. Call @p pok_partition_add_event() with the arguments the address of
 *          @p{part->base_part}, @p{JET_PARTITION_EVENT_TYPE_SOCKET_ROOM} and
 *          @p{0U}. @llrref{LLRQ_SOCKET_TELL_SENDERS_01}
 * 2. Set @p{port->senders} to @p{0U}. @llrref{LLRQ_SOCKET_TELL_SENDERS_03}
 *
 * @calls
 * - pok_partition_add_event()
 */
static void tell_senders(jet_socket_port_t* port)
{
    for (uint32_t i = 0U; i < pok_partitions_arinc_n; i++) {
        pok_partition_arinc_t* part = &pok_partitions_arinc[i];

        if (((port->senders & (1U << i)) != 0U) && part->is_room_wanted) {
            part->is_room_wanted = FALSE;
            pok_partition_add_event(&part->base_part,
                JET_PARTITION_EVENT_TYPE_SOCKET_ROOM, 0U);
        }
    }
    port->senders = 0U;
}

/**
 * @funcname close_port
 *
 * @description
 * Closes a port of the current partition. Called with preemption disabled. The
 * processes that wait for a message in it are not woken: that is up to the
 * partition.
 *
 * @params
 * @table
 * @row{port, jet_socket_port_t *, [in,out] The port.}
 * @endtable
 *
 * @globals
 * None.
 *
 * @locals
 * None.
 *
 * @hlr
 * - @hlrid{HLRQ_SOCKET_CLOSE_PORT_01}: @p close_port() shall close the port and
 *   tell the partitions that wait for room in it.
 *   @traced_from{SRQ_JET_IPC_028, SRQ_JET_IPC_031}
 *   @traces_to{LLRQ_SOCKET_CLOSE_PORT_01}
 *
 * @llr
 * - @llrid{LLRQ_SOCKET_CLOSE_PORT_01}: @p close_port() shall set @p generation
 *   of the port to 0 and then call @p tell_senders() once with the port.
 *   @traced_from{HLRQ_SOCKET_CLOSE_PORT_01}
 *
 * @design
 * 1. Set @p{port->generation} to @p{0U}. @llrref{LLRQ_SOCKET_CLOSE_PORT_01}
 * 2. Call @p tell_senders() with the argument @p port.
 *    @llrref{LLRQ_SOCKET_CLOSE_PORT_01}
 *
 * @calls
 * - tell_senders()
 */
static void close_port(jet_socket_port_t* port)
{
    port->generation = 0U;
    // A message to it would be lost now: nobody has to wait for room.
    tell_senders(port);
}

/**
 * @funcname jet_socket_open
 *
 * @description
 * Opens a port of the current partition (a syscall): from now on, messages to
 * it are kept until they are received.
 *
 * @params
 * @table
 * @row{number, uint32_t, [in] The port, or 0 for any port of the partition that
 *   is not open.}
 * @row{status, jet_socket_status_t * JET_USER, [out] Partition address at which
 *   its id and its limits are stored.}
 * @endtable
 *
 * @return EOK; EFAULT if status is not a partition address; EACCES if the
 *         configuration does not give the partition this port; EADDRINUSE if it
 *         is open, or if number is 0 and no port is left.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{k_status, jet_socket_status_t *, Kernel address of status, or NULL}
 * @row{port, jet_socket_port_t *, The port}
 * @row{ret, int32_t, The result}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_SOCKET_JET_SOCKET_OPEN_01}: If @p number is a port that the
 *   configuration gives the partition and that is not open,
 *   @p jet_socket_open() shall open it without any message and without any
 *   multicast group, store its id, its number, the most bytes of a message and
 *   the most messages at @p status and return @p{EOK}.
 *   @traced_from{SRQ_JET_IPC_024, SRQ_JET_IPC_028, SRQ_JET_IPC_032}
 *   @traces_to{LLRQ_SOCKET_JET_SOCKET_OPEN_04}
 * - @hlrid{HLRQ_SOCKET_JET_SOCKET_OPEN_02}: If @p number is 0,
 *   @p jet_socket_open() shall do the same with the first port of the partition
 *   that is not open.
 *   @traced_from{SRQ_JET_IPC_024}
 *   @traces_to{LLRQ_SOCKET_JET_SOCKET_OPEN_04}
 * - @hlrid{HLRQ_SOCKET_JET_SOCKET_OPEN_03}: If the partition may not write at
 *   @p{status}, @p jet_socket_open() shall return @p{EFAULT}.
 *   @traced_from{SRQ_JET_MEM_006, SRQ_JET_MEM_016}
 *   @traces_to{LLRQ_SOCKET_JET_SOCKET_OPEN_01}
 * - @hlrid{HLRQ_SOCKET_JET_SOCKET_OPEN_04}: If @p number is not 0 and the
 *   configuration does not give the partition this port, @p jet_socket_open()
 *   shall return @p{EACCES}.
 *   @traced_from{SRQ_JET_IPC_024}
 *   @traces_to{LLRQ_SOCKET_JET_SOCKET_OPEN_02}
 * - @hlrid{HLRQ_SOCKET_JET_SOCKET_OPEN_05}: If the port is open, or @p number
 *   is 0 and no port is left, @p jet_socket_open() shall return @p{EADDRINUSE}.
 *   @traced_from{SRQ_JET_IPC_024}
 *   @traces_to{LLRQ_SOCKET_JET_SOCKET_OPEN_03}
 *
 * @llr
 * - @llrid{LLRQ_SOCKET_JET_SOCKET_OPEN_01}: If @p jet_user_to_kernel_typed()
 *   returns NULL for @p{status}, @p jet_socket_open() shall return @p{EFAULT}.
 *   @traced_from{HLRQ_SOCKET_JET_SOCKET_OPEN_03}
 * - @llrid{LLRQ_SOCKET_JET_SOCKET_OPEN_02}: If @p find_number() returns NULL
 *   for @p number and @p number is not 0, @p jet_socket_open() shall return
 *   @p{EACCES} without writing.
 *   @traced_from{HLRQ_SOCKET_JET_SOCKET_OPEN_04}
 * - @llrid{LLRQ_SOCKET_JET_SOCKET_OPEN_03}: If @p find_number() returns NULL
 *   and @p number is 0, or @p is_open() returns true for the port that it
 *   returns, @p jet_socket_open() shall return @p{EADDRINUSE} without writing.
 *   @traced_from{HLRQ_SOCKET_JET_SOCKET_OPEN_05}
 * - @llrid{LLRQ_SOCKET_JET_SOCKET_OPEN_04}: If @p find_number() returns a port
 *   for which @p is_open() returns false, @p jet_socket_open() shall, with
 *   preemption disabled, set its @p generation to @p partition_generation of
 *   its @p{part}, its @p{groups}, @p{first}, @p count and @p used to 0, its
 *   @p is_notify to false and its @p buffer_size to @p max_message_size times
 *   @p{max_nb_message}, store its @p{id}, @p{number}, @p max_message_size and
 *   @p max_nb_message at @p{status}, and return @p{EOK}.
 *   @traced_from{HLRQ_SOCKET_JET_SOCKET_OPEN_01,
 *     HLRQ_SOCKET_JET_SOCKET_OPEN_02}
 *
 * @design
 * 1. Set @p k_status to @p{jet_user_to_kernel_typed(status)}.
 *    @llrref{LLRQ_SOCKET_JET_SOCKET_OPEN_01}
 * 2. Set @p ret to @p{EOK}. @llrref{LLRQ_SOCKET_JET_SOCKET_OPEN_04}
 * 3. If @p k_status is NULL: @llrref{LLRQ_SOCKET_JET_SOCKET_OPEN_01}
 *    1. Return @p{EFAULT}.
 * 4. Call @p pok_preemption_disable(). @llrref{LLRQ_SOCKET_JET_SOCKET_OPEN_04}
 * 5. Set @p port to @p{find_number(number)}.
 *    @llrref{LLRQ_SOCKET_JET_SOCKET_OPEN_02},
 *    @llrref{LLRQ_SOCKET_JET_SOCKET_OPEN_03},
 *    @llrref{LLRQ_SOCKET_JET_SOCKET_OPEN_04}
 * 6. If @p port is NULL and @p number is not equal to @p{0U}:
 *    @llrref{LLRQ_SOCKET_JET_SOCKET_OPEN_02}
 *    1. Set @p ret to @p{EACCES}.
 * 7. Otherwise, if @p port is NULL or @p{is_open(port)} is true:
 *    @llrref{LLRQ_SOCKET_JET_SOCKET_OPEN_03}
 *    1. Set @p ret to @p{EADDRINUSE}.
 * 8. Otherwise: @llrref{LLRQ_SOCKET_JET_SOCKET_OPEN_04}
 *    1. Set @p{port->generation} to @p{port->part->partition_generation}.
 *    2. Set @p{port->groups} to @p{0U}.
 *    3. Set @p{port->is_notify} to @p{FALSE}.
 *    4. Set @p{port->first} to @p{0U}.
 *    5. Set @p{port->count} to @p{0U}.
 *    6. Set @p{port->used} to @p{0U}.
 *    7. Set @p{port->buffer_size} to
 *       @p{(uint32_t) port->max_message_size * port->max_nb_message}.
 *    8. Set @p{k_status->id} to @p{port->id}.
 *    9. Set @p{k_status->number} to @p{port->number}.
 *    10. Set @p{k_status->max_message_size} to @p{port->max_message_size}.
 *    11. Set @p{k_status->max_nb_message} to @p{port->max_nb_message}.
 * 9. Call @p{__pok_preemption_enable()}.
 *    @llrref{LLRQ_SOCKET_JET_SOCKET_OPEN_04}
 * 10. Return @p ret. @llrref{LLRQ_SOCKET_JET_SOCKET_OPEN_02},
 *     @llrref{LLRQ_SOCKET_JET_SOCKET_OPEN_03},
 *     @llrref{LLRQ_SOCKET_JET_SOCKET_OPEN_04}
 *
 * @calls
 * - jet_user_to_kernel()
 * - pok_preemption_disable()
 * - find_number()
 * - is_open()
 * - `__pok_preemption_enable()`
 */
int32_t jet_socket_open(uint32_t number, jet_socket_status_t* JET_USER status)
{
    jet_socket_status_t* JET_KUSER k_status = jet_user_to_kernel_typed(status);
    jet_socket_port_t* port;
    int32_t ret = EOK;

    if (k_status == NULL) {
        return EFAULT;
    }

    pok_preemption_disable();
    port = find_number(number);
    if ((port == NULL) && (number != 0U)) {
        // The configuration doesn't give the partition this port.
        ret = EACCES;
    } else if ((port == NULL) || is_open(port)) {
        ret = EADDRINUSE;
    } else {
        port->generation = port->part->partition_generation;
        port->groups = 0U;
        port->is_notify = FALSE;
        port->first = 0U;
        port->count = 0U;
        port->used = 0U;
        port->buffer_size = (uint32_t) port->max_message_size
            * port->max_nb_message;
        k_status->id = port->id;
        k_status->number = port->number;
        k_status->max_message_size = port->max_message_size;
        k_status->max_nb_message = port->max_nb_message;
    }
    __pok_preemption_enable();

    return ret;
}

/**
 * @funcname jet_socket_close
 *
 * @description
 * Closes a port of the current partition (a syscall). The messages in it are
 * lost, and so are those that come until it is opened again.
 *
 * @params
 * @table
 * @row{id, uint32_t, [in] The id that jet_socket_open() has given.}
 * @endtable
 *
 * @return EOK, or EBADF if the partition has no open port with this id.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{port, jet_socket_port_t *, The port}
 * @row{ret, int32_t, The result}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_SOCKET_JET_SOCKET_CLOSE_01}: If @p id is that of an open port
 *   of the partition, @p jet_socket_close() shall close the port, tell the
 *   partitions that wait for room in it, and return @p{EOK}.
 *   @traced_from{SRQ_JET_IPC_024, SRQ_JET_IPC_028, SRQ_JET_IPC_031}
 *   @traces_to{LLRQ_SOCKET_JET_SOCKET_CLOSE_01}
 * - @hlrid{HLRQ_SOCKET_JET_SOCKET_CLOSE_02}: If it is not,
 *   @p jet_socket_close() shall return @p{EBADF}.
 *   @traced_from{SRQ_JET_IPC_024}
 *   @traces_to{LLRQ_SOCKET_JET_SOCKET_CLOSE_02}
 *
 * @llr
 * - @llrid{LLRQ_SOCKET_JET_SOCKET_CLOSE_01}: If @p find_open_port() returns a
 *   port for @p{id}, @p jet_socket_close() shall call @p close_port() once with
 *   it, with preemption disabled, and return @p{EOK}.
 *   @traced_from{HLRQ_SOCKET_JET_SOCKET_CLOSE_01}
 * - @llrid{LLRQ_SOCKET_JET_SOCKET_CLOSE_02}: If @p find_open_port() returns
 *   NULL for @p{id}, @p jet_socket_close() shall return @p{EBADF}.
 *   @traced_from{HLRQ_SOCKET_JET_SOCKET_CLOSE_02}
 *
 * @design
 * 1. Set @p ret to @p{EOK}. @llrref{LLRQ_SOCKET_JET_SOCKET_CLOSE_01}
 * 2. Call @p pok_preemption_disable(). @llrref{LLRQ_SOCKET_JET_SOCKET_CLOSE_01}
 * 3. Set @p port to @p{find_open_port(id)}.
 *    @llrref{LLRQ_SOCKET_JET_SOCKET_CLOSE_01},
 *    @llrref{LLRQ_SOCKET_JET_SOCKET_CLOSE_02}
 * 4. If @p port is NULL: @llrref{LLRQ_SOCKET_JET_SOCKET_CLOSE_02}
 *    1. Set @p ret to @p{EBADF}.
 * 5. Otherwise: @llrref{LLRQ_SOCKET_JET_SOCKET_CLOSE_01}
 *    1. Call @p close_port() with the argument @p port.
 * 6. Call @p pok_preemption_enable(). @llrref{LLRQ_SOCKET_JET_SOCKET_CLOSE_01}
 * 7. Return @p ret. @llrref{LLRQ_SOCKET_JET_SOCKET_CLOSE_01},
 *    @llrref{LLRQ_SOCKET_JET_SOCKET_CLOSE_02}
 *
 * @calls
 * - pok_preemption_disable()
 * - find_open_port()
 * - close_port()
 * - pok_preemption_enable()
 */
int32_t jet_socket_close(uint32_t id)
{
    jet_socket_port_t* port;
    int32_t ret = EOK;

    pok_preemption_disable();
    port = find_open_port(id);
    if (port == NULL) {
        ret = EBADF;
    } else {
        close_port(port);
    }
    pok_preemption_enable();

    return ret;
}

/**
 * @funcname jet_socket_set_buffer
 *
 * @description
 * Sets how many bytes may wait together in an open port of the current
 * partition (a syscall). One message may always wait, also a longer one. The
 * memory of the port stays the same: with a larger number, the limits of the
 * configuration count alone.
 *
 * @params
 * @table
 * @row{id, uint32_t, [in] The id that jet_socket_open() has given.}
 * @row{size, uint32_t, [in] How many bytes.}
 * @endtable
 *
 * @return EOK, or EBADF if the partition has no open port with this id.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{port, jet_socket_port_t *, The port}
 * @row{ret, int32_t, The result}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_SOCKET_JET_SOCKET_SET_BUFFER_01}: If @p id is that of an open
 *   port of the partition, @p jet_socket_set_buffer() shall let @p size bytes
 *   wait in the port, tell the partitions that wait for room in it, and return
 *   @p{EOK}.
 *   @traced_from{SRQ_JET_IPC_032, SRQ_JET_IPC_031}
 *   @traces_to{LLRQ_SOCKET_JET_SOCKET_SET_BUFFER_01}
 * - @hlrid{HLRQ_SOCKET_JET_SOCKET_SET_BUFFER_02}: If it is not,
 *   @p jet_socket_set_buffer() shall return @p{EBADF}.
 *   @traced_from{SRQ_JET_IPC_024}
 *   @traces_to{LLRQ_SOCKET_JET_SOCKET_SET_BUFFER_02}
 *
 * @llr
 * - @llrid{LLRQ_SOCKET_JET_SOCKET_SET_BUFFER_01}: If @p find_open_port()
 *   returns a port for @p{id}, @p jet_socket_set_buffer() shall, with
 *   preemption disabled, set its @p buffer_size to @p size and call
 *   @p tell_senders() once with it, and return @p{EOK}.
 *   @traced_from{HLRQ_SOCKET_JET_SOCKET_SET_BUFFER_01}
 * - @llrid{LLRQ_SOCKET_JET_SOCKET_SET_BUFFER_02}: If @p find_open_port()
 *   returns NULL for @p{id}, @p jet_socket_set_buffer() shall return @p{EBADF}.
 *   @traced_from{HLRQ_SOCKET_JET_SOCKET_SET_BUFFER_02}
 *
 * @design
 * 1. Set @p ret to @p{EOK}. @llrref{LLRQ_SOCKET_JET_SOCKET_SET_BUFFER_01}
 * 2. Call @p pok_preemption_disable().
 *    @llrref{LLRQ_SOCKET_JET_SOCKET_SET_BUFFER_01}
 * 3. Set @p port to @p{find_open_port(id)}.
 *    @llrref{LLRQ_SOCKET_JET_SOCKET_SET_BUFFER_01},
 *    @llrref{LLRQ_SOCKET_JET_SOCKET_SET_BUFFER_02}
 * 4. If @p port is NULL: @llrref{LLRQ_SOCKET_JET_SOCKET_SET_BUFFER_02}
 *    1. Set @p ret to @p{EBADF}.
 * 5. Otherwise: @llrref{LLRQ_SOCKET_JET_SOCKET_SET_BUFFER_01}
 *    1. Set @p{port->buffer_size} to @p size.
 *    2. Call @p tell_senders() with the argument @p port.
 * 6. Call @p pok_preemption_enable().
 *    @llrref{LLRQ_SOCKET_JET_SOCKET_SET_BUFFER_01}
 * 7. Return @p ret. @llrref{LLRQ_SOCKET_JET_SOCKET_SET_BUFFER_01},
 *    @llrref{LLRQ_SOCKET_JET_SOCKET_SET_BUFFER_02}
 *
 * @calls
 * - pok_preemption_disable()
 * - find_open_port()
 * - tell_senders()
 * - pok_preemption_enable()
 */
int32_t jet_socket_set_buffer(uint32_t id, uint32_t size)
{
    jet_socket_port_t* port;
    int32_t ret = EOK;

    pok_preemption_disable();
    port = find_open_port(id);
    if (port == NULL) {
        ret = EBADF;
    } else {
        port->buffer_size = size;
        tell_senders(port);
    }
    pok_preemption_enable();

    return ret;
}

/**
 * @funcname jet_sockets_close_all
 *
 * @description
 * Closes all ports of the current partition, when it starts or becomes idle. So
 * nobody waits for a partition that receives nothing any more.
 *
 * @globals
 * @table
 * @row{current_partition_arinc, pok_partition_arinc_t *, The running partition,
 *   as an ARINC 653 partition}
 * @endtable
 *
 * @locals
 * @table
 * @row{i, uint32_t, The index in the loop}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_SOCKET_JET_SOCKETS_CLOSE_ALL_01}: @p jet_sockets_close_all()
 *   shall close each port of the current partition and tell the partitions that
 *   wait for room in it.
 *   @traced_from{SRQ_JET_IPC_028, SRQ_JET_IPC_031}
 *   @traces_to{LLRQ_SOCKET_JET_SOCKETS_CLOSE_ALL_01}
 *
 * @llr
 * - @llrid{LLRQ_SOCKET_JET_SOCKETS_CLOSE_ALL_01}: @p jet_sockets_close_all()
 *   shall, with preemption disabled, call @p close_port() once for each of the
 *   first @p nsocket_ports elements of @p socket_ports of the current partition
 *   and set its @p is_room_wanted to false.
 *   @traced_from{HLRQ_SOCKET_JET_SOCKETS_CLOSE_ALL_01}
 *
 * @design
 * 1. Call @p pok_preemption_disable().
 *    @llrref{LLRQ_SOCKET_JET_SOCKETS_CLOSE_ALL_01}
 * 2. Set @p i to @p{0U}; then while @p i is less than
 *    @p{current_partition_arinc->nsocket_ports}, repeat (after each pass:
 *    increment @p i): @llrref{LLRQ_SOCKET_JET_SOCKETS_CLOSE_ALL_01}
 *    1. Call @p close_port() with the address of
 *       @p{current_partition_arinc->socket_ports[i]}.
 * 3. Set @p{current_partition_arinc->is_room_wanted} to @p{FALSE}.
 *    @llrref{LLRQ_SOCKET_JET_SOCKETS_CLOSE_ALL_01}
 * 4. Call @p pok_preemption_enable().
 *    @llrref{LLRQ_SOCKET_JET_SOCKETS_CLOSE_ALL_01}
 *
 * @calls
 * - pok_preemption_disable()
 * - close_port()
 * - pok_preemption_enable()
 */
void jet_sockets_close_all(void)
{
    pok_preemption_disable();
    for (uint32_t i = 0U; i < current_partition_arinc->nsocket_ports; i++) {
        close_port(&current_partition_arinc->socket_ports[i]);
    }
    current_partition_arinc->is_room_wanted = FALSE;
    pok_preemption_enable();
}

/**
 * @funcname group_bit
 *
 * @description
 * Gives the bit of a multicast group in the member groups of the ports of the
 * current partition.
 *
 * @params
 * @table
 * @row{address, uint32_t, [in] The address of the group.}
 * @endtable
 *
 * @return The bit, or 0 if the partition may not join this group.
 *
 * @globals
 * @table
 * @row{current_partition_arinc, pok_partition_arinc_t *, The running partition,
 *   as an ARINC 653 partition}
 * @endtable
 *
 * @locals
 * @table
 * @row{bit, uint32_t, The bit}
 * @row{i, uint32_t, The index in the loop}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_SOCKET_GROUP_BIT_01}: If the configuration lets the partition
 *   join the group @p{address}, @p group_bit() shall return the bit of its
 *   place in the list of the groups of the partition.
 *   @traced_from{SRQ_JET_IPC_029}
 *   @traces_to{LLRQ_SOCKET_GROUP_BIT_01}
 * - @hlrid{HLRQ_SOCKET_GROUP_BIT_02}: If it does not, @p group_bit() shall
 *   return 0.
 *   @traced_from{SRQ_JET_IPC_029}
 *   @traces_to{LLRQ_SOCKET_GROUP_BIT_02}
 *
 * @llr
 * - @llrid{LLRQ_SOCKET_GROUP_BIT_01}: If the element @p i of @p socket_groups
 *   of the current partition is equal to @p{address}, @p group_bit() shall
 *   return a number with only the bit @p i set.
 *   @traced_from{HLRQ_SOCKET_GROUP_BIT_01}
 * - @llrid{LLRQ_SOCKET_GROUP_BIT_02}: If no element is equal to @p{address},
 *   @p group_bit() shall return 0.
 *   @traced_from{HLRQ_SOCKET_GROUP_BIT_02}
 *
 * @design
 * 1. Set @p bit to @p{0U}. @llrref{LLRQ_SOCKET_GROUP_BIT_02}
 * 2. Set @p i to @p{0U}; then while @p i is less than
 *    @p{current_partition_arinc->nsocket_groups}, repeat (after each pass:
 *    increment @p i): @llrref{LLRQ_SOCKET_GROUP_BIT_01}
 *    1. If @p{current_partition_arinc->socket_groups[i]} is equal to
 *       @p address:
 *       1. Set @p bit to @p{1U << i}.
 * 3. Return @p bit. @llrref{LLRQ_SOCKET_GROUP_BIT_01},
 *    @llrref{LLRQ_SOCKET_GROUP_BIT_02}
 *
 * @calls
 * None.
 */
static uint32_t group_bit(uint32_t address)
{
    uint32_t bit = 0U;

    for (uint32_t i = 0U; i < current_partition_arinc->nsocket_groups; i++) {
        if (current_partition_arinc->socket_groups[i] == address) {
            bit = 1U << i;
        }
    }

    return bit;
}

/**
 * @funcname jet_socket_join
 *
 * @description
 * Lets an open port of the current partition join a multicast group, or leave
 * it (a syscall). A member gets the messages to its port at the address of the
 * group.
 *
 * @params
 * @table
 * @row{id, uint32_t, [in] The id that jet_socket_open() has given.}
 * @row{group, uint32_t, [in] The address of the group.}
 * @row{is_member, pok_bool_t, [in] TRUE to join it, FALSE to leave it.}
 * @endtable
 *
 * @return EOK; EBADF if the partition has no open port with this id; EACCES if
 *         the configuration does not let it join the group; EADDRINUSE if the
 *         port is already a member; EADDRNOTAVAIL if it is to leave and is no
 *         member.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{bit, const uint32_t, The bit of the group}
 * @row{port, jet_socket_port_t *, The port}
 * @row{ret, int32_t, The result}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_SOCKET_JET_SOCKET_JOIN_01}: If @p is_member is true, the
 *   configuration lets the partition join @p{group}, and the port is no member,
 *   @p jet_socket_join() shall make the port a member and return @p{EOK}.
 *   @traced_from{SRQ_JET_IPC_029}
 *   @traces_to{LLRQ_SOCKET_JET_SOCKET_JOIN_05}
 * - @hlrid{HLRQ_SOCKET_JET_SOCKET_JOIN_02}: If @p is_member is false and the
 *   port is a member, @p jet_socket_join() shall end that and return @p{EOK}.
 *   @traced_from{SRQ_JET_IPC_029}
 *   @traces_to{LLRQ_SOCKET_JET_SOCKET_JOIN_05}
 * - @hlrid{HLRQ_SOCKET_JET_SOCKET_JOIN_03}: If @p id is not that of an open
 *   port of the partition, @p jet_socket_join() shall return @p{EBADF}.
 *   @traced_from{SRQ_JET_IPC_024}
 *   @traces_to{LLRQ_SOCKET_JET_SOCKET_JOIN_01}
 * - @hlrid{HLRQ_SOCKET_JET_SOCKET_JOIN_04}: If the configuration does not let
 *   the partition join @p{group}, @p jet_socket_join() shall return @p{EACCES}.
 *   @traced_from{SRQ_JET_IPC_029}
 *   @traces_to{LLRQ_SOCKET_JET_SOCKET_JOIN_02}
 * - @hlrid{HLRQ_SOCKET_JET_SOCKET_JOIN_05}: If @p is_member is true and the
 *   port is a member, @p jet_socket_join() shall return @p{EADDRINUSE}.
 *   @traced_from{SRQ_JET_IPC_029}
 *   @traces_to{LLRQ_SOCKET_JET_SOCKET_JOIN_03}
 * - @hlrid{HLRQ_SOCKET_JET_SOCKET_JOIN_06}: If @p is_member is false and the
 *   port is no member, @p jet_socket_join() shall return @p{EADDRNOTAVAIL}.
 *   @traced_from{SRQ_JET_IPC_029}
 *   @traces_to{LLRQ_SOCKET_JET_SOCKET_JOIN_04}
 *
 * @llr
 * - @llrid{LLRQ_SOCKET_JET_SOCKET_JOIN_01}: If @p find_open_port() returns NULL
 *   for @p{id}, @p jet_socket_join() shall return @p{EBADF}.
 *   @traced_from{HLRQ_SOCKET_JET_SOCKET_JOIN_03}
 * - @llrid{LLRQ_SOCKET_JET_SOCKET_JOIN_02}: If @p find_open_port() returns a
 *   port and @p group_bit() returns 0 for @p{group}, @p jet_socket_join() shall
 *   return @p{EACCES}.
 *   @traced_from{HLRQ_SOCKET_JET_SOCKET_JOIN_04}
 * - @llrid{LLRQ_SOCKET_JET_SOCKET_JOIN_03}: If @p find_open_port() returns a
 *   port, @p is_member is true and @p groups of the port has the bit that
 *   @p group_bit() returns, @p jet_socket_join() shall return @p{EADDRINUSE}.
 *   @traced_from{HLRQ_SOCKET_JET_SOCKET_JOIN_05}
 * - @llrid{LLRQ_SOCKET_JET_SOCKET_JOIN_04}: If @p find_open_port() returns a
 *   port, @p group_bit() returns a bit, @p is_member is false and @p groups of
 *   the port has not this bit, @p jet_socket_join() shall return
 *   @p{EADDRNOTAVAIL}.
 *   @traced_from{HLRQ_SOCKET_JET_SOCKET_JOIN_06}
 * - @llrid{LLRQ_SOCKET_JET_SOCKET_JOIN_05}: If @p find_open_port() returns a
 *   port, @p group_bit() returns a bit, and @p is_member is true while
 *   @p groups of the port has not this bit, or false while it has it,
 *   @p jet_socket_join() shall change this bit of @p groups with preemption
 *   disabled and return @p{EOK}.
 *   @traced_from{HLRQ_SOCKET_JET_SOCKET_JOIN_01,
 *     HLRQ_SOCKET_JET_SOCKET_JOIN_02}
 *
 * @design
 * 1. Set @p bit to @p{group_bit(group)}.
 *    @llrref{LLRQ_SOCKET_JET_SOCKET_JOIN_02},
 *    @llrref{LLRQ_SOCKET_JET_SOCKET_JOIN_03},
 *    @llrref{LLRQ_SOCKET_JET_SOCKET_JOIN_04},
 *    @llrref{LLRQ_SOCKET_JET_SOCKET_JOIN_05}
 * 2. Set @p ret to @p{EOK}. @llrref{LLRQ_SOCKET_JET_SOCKET_JOIN_05}
 * 3. Call @p pok_preemption_disable(). @llrref{LLRQ_SOCKET_JET_SOCKET_JOIN_05}
 * 4. Set @p port to @p{find_open_port(id)}.
 *    @llrref{LLRQ_SOCKET_JET_SOCKET_JOIN_01},
 *    @llrref{LLRQ_SOCKET_JET_SOCKET_JOIN_02},
 *    @llrref{LLRQ_SOCKET_JET_SOCKET_JOIN_03},
 *    @llrref{LLRQ_SOCKET_JET_SOCKET_JOIN_04},
 *    @llrref{LLRQ_SOCKET_JET_SOCKET_JOIN_05}
 * 5. If @p port is NULL: @llrref{LLRQ_SOCKET_JET_SOCKET_JOIN_01}
 *    1. Set @p ret to @p{EBADF}.
 * 6. Otherwise, if @p bit is equal to @p{0U}:
 *    @llrref{LLRQ_SOCKET_JET_SOCKET_JOIN_02}
 *    1. Set @p ret to @p{EACCES}.
 * 7. Otherwise, if @p is_member is true and @p{(port->groups & bit)} is not
 *    equal to @p{0U}: @llrref{LLRQ_SOCKET_JET_SOCKET_JOIN_03}
 *    1. Set @p ret to @p{EADDRINUSE}.
 * 8. Otherwise, if @p is_member is false and @p{(port->groups & bit)} is equal
 *    to @p{0U}: @llrref{LLRQ_SOCKET_JET_SOCKET_JOIN_04}
 *    1. Set @p ret to @p{EADDRNOTAVAIL}.
 * 9. Otherwise: @llrref{LLRQ_SOCKET_JET_SOCKET_JOIN_05}
 *    1. Set @p{port->groups} to @p{port->groups ^ bit}.
 * 10. Call @p{__pok_preemption_enable()}.
 *     @llrref{LLRQ_SOCKET_JET_SOCKET_JOIN_05}
 * 11. Return @p ret. @llrref{LLRQ_SOCKET_JET_SOCKET_JOIN_01},
 *     @llrref{LLRQ_SOCKET_JET_SOCKET_JOIN_02},
 *     @llrref{LLRQ_SOCKET_JET_SOCKET_JOIN_03},
 *     @llrref{LLRQ_SOCKET_JET_SOCKET_JOIN_04},
 *     @llrref{LLRQ_SOCKET_JET_SOCKET_JOIN_05}
 *
 * @calls
 * - group_bit()
 * - pok_preemption_disable()
 * - find_open_port()
 * - `__pok_preemption_enable()`
 */
int32_t jet_socket_join(uint32_t id, uint32_t group, pok_bool_t is_member)
{
    const uint32_t bit = group_bit(group);
    jet_socket_port_t* port;
    int32_t ret = EOK;

    pok_preemption_disable();
    port = find_open_port(id);
    if (port == NULL) {
        ret = EBADF;
    } else if (bit == 0U) {
        ret = EACCES;
    } else if (is_member && ((port->groups & bit) != 0U)) {
        ret = EADDRINUSE;
    } else if (!is_member && ((port->groups & bit) == 0U)) {
        ret = EADDRNOTAVAIL;
    } else {
        port->groups ^= bit;
    }
    __pok_preemption_enable();

    return ret;
}

/**
 * @funcname put_message
 *
 * @description
 * Puts a message into a port, behind those that are there. It is there as a
 * whole, or not at all: no other partition runs until it is copied. Or it only
 * tells what the result would be.
 *
 * @params
 * @table
 * @row{receiver, const jet_socket_receiver_t *, [in] The port, and the
 *   multicast group that it has to be in.}
 * @row{flags, uint32_t, [in] The flags of the message, of which only
 *   JET_SOCKET_PROBE counts here.}
 * @row{message, const jet_socket_message_t *, [in] Its size and its sender.}
 * @row{data, const char *, [in] Kernel address of its bytes.}
 * @endtable
 *
 * @return EOK, also if the message is lost because nobody receives it; EMSGSIZE
 *         if it has more bytes than the port takes; ENOBUFS if the port is
 *         full.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{is_there, pok_bool_t, Whether the port gets the message}
 * @row{place, uint32_t, The place of the message in the port}
 * @row{port, jet_socket_port_t *, The port}
 * @row{ret, int32_t, The result}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_SOCKET_PUT_MESSAGE_01}: If the port is open and a member of the
 *   group, and has room, and @p flags has not @p{JET_SOCKET_PROBE} (8),
 *   @p put_message() shall put the message behind the others in it, wake the
 *   processes of its partition that wait for it, and return @p{EOK}.
 *   @traced_from{SRQ_JET_IPC_025, SRQ_JET_IPC_030}
 *   @traces_to{LLRQ_SOCKET_PUT_MESSAGE_04, LLRQ_SOCKET_PUT_MESSAGE_05,
 *     LLRQ_SOCKET_PUT_MESSAGE_06}
 * - @hlrid{HLRQ_SOCKET_PUT_MESSAGE_02}: If the message has more bytes than the
 *   port takes, @p put_message() shall return @p{EMSGSIZE}, whether the port is
 *   open or not.
 *   @traced_from{SRQ_JET_IPC_026}
 *   @traces_to{LLRQ_SOCKET_PUT_MESSAGE_01}
 * - @hlrid{HLRQ_SOCKET_PUT_MESSAGE_03}: If the port is not open, or not a
 *   member of the group, @p put_message() shall lose the message and return
 *   @p{EOK}.
 *   @traced_from{SRQ_JET_IPC_028, SRQ_JET_IPC_029}
 *   @traces_to{LLRQ_SOCKET_PUT_MESSAGE_02}
 * - @hlrid{HLRQ_SOCKET_PUT_MESSAGE_04}: If the port is open and a member of the
 *   group, but has no room, @p put_message() shall return @p{ENOBUFS} and leave
 *   the port as it is.
 *   @traced_from{SRQ_JET_IPC_026, SRQ_JET_IPC_032, SRQ_JET_IPC_034}
 *   @traces_to{LLRQ_SOCKET_PUT_MESSAGE_03}
 * - @hlrid{HLRQ_SOCKET_PUT_MESSAGE_05}: If the port is open and a member of the
 *   group, and has room, and @p flags has @p{JET_SOCKET_PROBE},
 *   @p put_message() shall return @p{EOK} and leave the port as it is.
 *   @traced_from{SRQ_JET_IPC_034}
 *   @traces_to{LLRQ_SOCKET_PUT_MESSAGE_07}
 *
 * @llr
 * - @llrid{LLRQ_SOCKET_PUT_MESSAGE_01}: If @p size of @p message is greater
 *   than @p max_message_size of the port, @p put_message() shall return
 *   @p{EMSGSIZE} without changing the port.
 *   @traced_from{HLRQ_SOCKET_PUT_MESSAGE_02}
 * - @llrid{LLRQ_SOCKET_PUT_MESSAGE_02}: If @p size is not greater, and
 *   @p is_open() returns false for the port or its @p groups has not all bits
 *   of @p group of @p{receiver}, @p put_message() shall return @p{EOK} without
 *   changing the port.
 *   @traced_from{HLRQ_SOCKET_PUT_MESSAGE_03}
 * - @llrid{LLRQ_SOCKET_PUT_MESSAGE_03}: If the port is open and has the bits of
 *   the group, and @p has_room() returns false for it and @p size of
 *   @p{message}, @p put_message() shall return @p{ENOBUFS} without changing the
 *   port.
 *   @traced_from{HLRQ_SOCKET_PUT_MESSAGE_04}
 * - @llrid{LLRQ_SOCKET_PUT_MESSAGE_04}: If the port is open, has the bits of
 *   the group, @p has_room() returns true for it and @p size of @p{message},
 *   and the bit @p{JET_SOCKET_PROBE} is not set in @p{flags},
 *   @p put_message() shall, with preemption disabled, copy @p size
 *   bytes from @p data to its @p data and @p message to its @p{messages}, at
 *   the place @p first plus @p{count}, or this less @p max_nb_message if it is
 *   not less than @p{max_nb_message}, increment @p{count}, add @p size to
 *   @p{used}, and return @p{EOK}.
 *   @traced_from{HLRQ_SOCKET_PUT_MESSAGE_01}
 * - @llrid{LLRQ_SOCKET_PUT_MESSAGE_05}: If @p put_message() has copied the
 *   message and @p is_notify of the port is true, it shall set @p is_notify to
 *   false and call @p pok_partition_add_event() once for the @p part of the
 *   port with @p{JET_PARTITION_EVENT_TYPE_SOCKET} and the @p id of the port.
 *   @traced_from{HLRQ_SOCKET_PUT_MESSAGE_01}
 * - @llrid{LLRQ_SOCKET_PUT_MESSAGE_06}: If @p put_message() has copied the
 *   message and @p is_notify of the port is false, it shall not call
 *   @p{pok_partition_add_event()}.
 *   @traced_from{HLRQ_SOCKET_PUT_MESSAGE_01}
 * - @llrid{LLRQ_SOCKET_PUT_MESSAGE_07}: If the port is open, has the bits of
 *   the group, @p has_room() returns true for it and @p size of @p{message},
 *   and the bit @p{JET_SOCKET_PROBE} is set in @p{flags}, @p put_message()
 *   shall return @p{EOK} without changing the port.
 *   @traced_from{HLRQ_SOCKET_PUT_MESSAGE_05}
 *
 * @design
 * 1. Set @p port to @p{receiver->port}. @llrref{LLRQ_SOCKET_PUT_MESSAGE_01},
 *    @llrref{LLRQ_SOCKET_PUT_MESSAGE_02}, @llrref{LLRQ_SOCKET_PUT_MESSAGE_03},
 *    @llrref{LLRQ_SOCKET_PUT_MESSAGE_04}
 * 2. Set @p ret to @p{EOK}. @llrref{LLRQ_SOCKET_PUT_MESSAGE_02},
 *    @llrref{LLRQ_SOCKET_PUT_MESSAGE_04}, @llrref{LLRQ_SOCKET_PUT_MESSAGE_07}
 * 3. If @p{message->size} is greater than @p{port->max_message_size}:
 *    @llrref{LLRQ_SOCKET_PUT_MESSAGE_01}
 *    1. Return @p{EMSGSIZE}.
 * 4. Call @p pok_preemption_disable(). @llrref{LLRQ_SOCKET_PUT_MESSAGE_04}
 * 5. Set @p is_there to whether @p{is_open(port)} is true and
 *    @p{(port->groups & receiver->group)} is equal to @p{receiver->group}.
 *    @llrref{LLRQ_SOCKET_PUT_MESSAGE_02}, @llrref{LLRQ_SOCKET_PUT_MESSAGE_03},
 *    @llrref{LLRQ_SOCKET_PUT_MESSAGE_04}
 * 6. If @p is_there is true and @p{has_room(port, message->size)} is false:
 *    @llrref{LLRQ_SOCKET_PUT_MESSAGE_02}, @llrref{LLRQ_SOCKET_PUT_MESSAGE_03}
 *    1. Set @p ret to @p{ENOBUFS}.
 * 7. Otherwise, if @p is_there is true and @p{(flags & JET_SOCKET_PROBE)} is
 *    equal to @p{0U}: @llrref{LLRQ_SOCKET_PUT_MESSAGE_02},
 *    @llrref{LLRQ_SOCKET_PUT_MESSAGE_04}, @llrref{LLRQ_SOCKET_PUT_MESSAGE_07}
 *    1. Set @p place to @p{(uint32_t) port->first + port->count}.
 *    2. If @p place is not less than @p{port->max_nb_message}:
 *       1. Subtract @p{port->max_nb_message} from @p place.
 *    3. Call @p memcpy() with the arguments
 *       @p{&port->data[place * JET_SOCKET_STRIDE(port->max_message_size)]},
 *       @p data and @p{message->size}, and discard the result.
 *    4. Set @p{port->messages[place]} to @p{*message}.
 *    5. Increment @p{port->count}.
 *    6. Add @p{message->size} to @p{port->used}.
 *    7. If @p{port->is_notify} is true: @llrref{LLRQ_SOCKET_PUT_MESSAGE_05},
 *       @llrref{LLRQ_SOCKET_PUT_MESSAGE_06}
 *       1. Set @p{port->is_notify} to @p{FALSE}.
 *       2. Call @p pok_partition_add_event() with the arguments @p{port->part},
 *          @p{JET_PARTITION_EVENT_TYPE_SOCKET} and @p{port->id}.
 * 8. Call @p pok_preemption_enable(). @llrref{LLRQ_SOCKET_PUT_MESSAGE_04},
 *    @llrref{LLRQ_SOCKET_PUT_MESSAGE_05}
 * 9. Return @p ret. @llrref{LLRQ_SOCKET_PUT_MESSAGE_02},
 *    @llrref{LLRQ_SOCKET_PUT_MESSAGE_03}, @llrref{LLRQ_SOCKET_PUT_MESSAGE_04},
 *    @llrref{LLRQ_SOCKET_PUT_MESSAGE_07}
 *
 * @calls
 * - pok_preemption_disable()
 * - is_open()
 * - has_room()
 * - memcpy()
 * - pok_partition_add_event()
 * - pok_preemption_enable()
 */
static int32_t put_message(const jet_socket_receiver_t* receiver,
    uint32_t flags, const jet_socket_message_t* message,
    const char* JET_KUSER data)
{
    jet_socket_port_t* port = receiver->port;
    pok_bool_t is_there;
    int32_t ret = EOK;

    if (message->size > port->max_message_size) {
        return EMSGSIZE;
    }

    pok_preemption_disable();
    is_there = is_open(port)
        && ((port->groups & receiver->group) == receiver->group);
    if (is_there && !has_room(port, message->size)) {
        ret = ENOBUFS;
    } else if (is_there && ((flags & JET_SOCKET_PROBE) == 0U)) {
        uint32_t place = (uint32_t) port->first + port->count;

        if (place >= port->max_nb_message) {
            place -= port->max_nb_message;
        }
        (void) memcpy(
            &port->data[place * JET_SOCKET_STRIDE(port->max_message_size)],
            data, message->size);
        port->messages[place] = *message;
        port->count++;
        port->used += message->size;
        if (port->is_notify) {
            port->is_notify = FALSE;
            pok_partition_add_event(port->part,
                JET_PARTITION_EVENT_TYPE_SOCKET, port->id);
        }
    } else {
        // Nobody receives it: the message is lost. Or there is none.
    }
    pok_preemption_enable();

    return ret;
}

/**
 * @funcname is_wanted
 *
 * @description
 * Whether a member of a multicast group is to get a message, as its sender
 * wants it.
 *
 * @params
 * @table
 * @row{receiver, const jet_socket_receiver_t *, [in] The member.}
 * @row{flags, uint32_t, [in] The flags of the message.}
 * @endtable
 *
 * @return TRUE if it is to get the message, FALSE if not.
 *
 * @globals
 * @table
 * @row{current_partition, pok_partition_t *, The running partition}
 * @endtable
 *
 * @locals
 * @table
 * @row{unwanted, uint32_t, The flag that keeps the message from it}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_SOCKET_IS_WANTED_01}: If @p flags has neither
 *   @p{JET_SOCKET_NOT_TO_SELF} (1) for a port of the sending partition nor
 *   @p{JET_SOCKET_NOT_TO_OTHERS} (2) for one of another partition,
 *   @p is_wanted() shall return @p{TRUE}.
 *   @traced_from{SRQ_JET_IPC_029}
 *   @traces_to{LLRQ_SOCKET_IS_WANTED_01}
 * - @hlrid{HLRQ_SOCKET_IS_WANTED_02}: If @p flags has the flag for this
 *   partition, @p is_wanted() shall return @p{FALSE}.
 *   @traced_from{SRQ_JET_IPC_029}
 *   @traces_to{LLRQ_SOCKET_IS_WANTED_02}
 *
 * @llr
 * - @llrid{LLRQ_SOCKET_IS_WANTED_01}: If the @p part of the port is the current
 *   partition and @p flags has not the bit @p{JET_SOCKET_NOT_TO_SELF}, or it is
 *   another one and @p flags has not the bit @p{JET_SOCKET_NOT_TO_OTHERS},
 *   @p is_wanted() shall return @p{TRUE}.
 *   @traced_from{HLRQ_SOCKET_IS_WANTED_01}
 * - @llrid{LLRQ_SOCKET_IS_WANTED_02}: If the @p part of the port is the current
 *   partition and @p flags has the bit @p{JET_SOCKET_NOT_TO_SELF}, or it is
 *   another one and @p flags has the bit @p{JET_SOCKET_NOT_TO_OTHERS},
 *   @p is_wanted() shall return @p{FALSE}.
 *   @traced_from{HLRQ_SOCKET_IS_WANTED_02}
 *
 * @design
 * 1. Set @p unwanted to @p{JET_SOCKET_NOT_TO_OTHERS}.
 *    @llrref{LLRQ_SOCKET_IS_WANTED_01}, @llrref{LLRQ_SOCKET_IS_WANTED_02}
 * 2. If @p{receiver->port->part} is equal to @p{current_partition}:
 *    @llrref{LLRQ_SOCKET_IS_WANTED_01}, @llrref{LLRQ_SOCKET_IS_WANTED_02}
 *    1. Set @p unwanted to @p{JET_SOCKET_NOT_TO_SELF}.
 * 3. Return whether @p{(flags & unwanted)} is equal to @p{0U}.
 *    @llrref{LLRQ_SOCKET_IS_WANTED_01}, @llrref{LLRQ_SOCKET_IS_WANTED_02}
 *
 * @calls
 * None.
 */
static pok_bool_t is_wanted(const jet_socket_receiver_t* receiver,
    uint32_t flags)
{
    uint32_t unwanted = JET_SOCKET_NOT_TO_OTHERS;

    if (receiver->port->part == current_partition) {
        unwanted = JET_SOCKET_NOT_TO_SELF;
    }

    return (flags & unwanted) == 0U;
}

/**
 * @funcname send_to_target
 *
 * @description
 * Sends a message to a target of the configuration: to a port of a partition,
 * or to the members of a multicast group, each of which gets a copy.
 *
 * @params
 * @table
 * @row{target, const jet_socket_target_t *, [in] The target.}
 * @row{flags, uint32_t, [in] The flags of the message: which members of a group
 *   get it, and JET_SOCKET_PROBE.}
 * @row{message, const jet_socket_message_t *, [in] Its size and its sender.}
 * @row{data, const char *, [in] Kernel address of its bytes.}
 * @endtable
 *
 * @return The result of put_message(). For a group: EOK, also if a member has
 *         no room, or EMSGSIZE.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{i, uint32_t, The index in the loop}
 * @row{receiver, const jet_socket_receiver_t *, The port with the index i}
 * @row{ret, int32_t, The result}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_SOCKET_SEND_TO_TARGET_01}: If @p target is a port of a
 *   partition, @p send_to_target() shall put the message into it and return the
 *   result of this.
 *   @traced_from{SRQ_JET_IPC_025, SRQ_JET_IPC_026, SRQ_JET_IPC_028}
 *   @traces_to{LLRQ_SOCKET_SEND_TO_TARGET_01}
 * - @hlrid{HLRQ_SOCKET_SEND_TO_TARGET_02}: If @p target is a multicast group,
 *   @p send_to_target() shall put a copy into the port of each member for which
 *   @p flags allows it, leave out a member that has no room, and return
 *   @p{EOK}.
 *   @traced_from{SRQ_JET_IPC_029}
 *   @traces_to{LLRQ_SOCKET_SEND_TO_TARGET_02, LLRQ_SOCKET_SEND_TO_TARGET_04}
 * - @hlrid{HLRQ_SOCKET_SEND_TO_TARGET_03}: If @p target is a multicast group
 *   and the message has more bytes than the ports of its members take,
 *   @p send_to_target() shall return @p{EMSGSIZE}.
 *   @traced_from{SRQ_JET_IPC_029, SRQ_JET_IPC_026}
 *   @traces_to{LLRQ_SOCKET_SEND_TO_TARGET_03}
 *
 * @llr
 * - @llrid{LLRQ_SOCKET_SEND_TO_TARGET_01}: For an element of @p receivers of
 *   @p target whose @p group is 0, @p send_to_target() shall call
 *   @p put_message() once with @p flags and return its result.
 *   @traced_from{HLRQ_SOCKET_SEND_TO_TARGET_01}
 * - @llrid{LLRQ_SOCKET_SEND_TO_TARGET_02}: For each element whose @p group is
 *   not 0 and for which @p is_wanted() returns true, @p send_to_target() shall
 *   call @p put_message() once with @p{flags}, and return @p{EOK} if no call
 *   returns @p{EMSGSIZE}.
 *   @traced_from{HLRQ_SOCKET_SEND_TO_TARGET_02}
 * - @llrid{LLRQ_SOCKET_SEND_TO_TARGET_03}: If @p put_message() returns
 *   @p{EMSGSIZE} for an element whose @p group is not 0, @p send_to_target()
 *   shall return @p{EMSGSIZE}.
 *   @traced_from{HLRQ_SOCKET_SEND_TO_TARGET_03}
 * - @llrid{LLRQ_SOCKET_SEND_TO_TARGET_04}: For an element whose @p group is not
 *   0 and for which @p is_wanted() returns false, @p send_to_target() shall not
 *   call @p{put_message()}.
 *   @traced_from{HLRQ_SOCKET_SEND_TO_TARGET_02}
 *
 * @design
 * 1. Set @p ret to @p{EOK}. @llrref{LLRQ_SOCKET_SEND_TO_TARGET_02}
 * 2. Set @p i to @p{0U}; then while @p i is less than @p{target->nreceivers},
 *    repeat (after each pass: increment @p i):
 *    @llrref{LLRQ_SOCKET_SEND_TO_TARGET_01},
 *    @llrref{LLRQ_SOCKET_SEND_TO_TARGET_02}
 *    1. Set @p receiver to the address of @p{target->receivers[i]}.
 *    2. If @p{receiver->group} is equal to @p{0U}:
 *       @llrref{LLRQ_SOCKET_SEND_TO_TARGET_01}
 *       1. Set @p ret to @p{put_message(receiver, flags, message, data)}.
 *    3. Otherwise, if @p{is_wanted(receiver, flags)} is true and
 *       @p{put_message(receiver, flags, message, data)} is equal to
 *       @p{EMSGSIZE}:
 *       @llrref{LLRQ_SOCKET_SEND_TO_TARGET_02},
 *       @llrref{LLRQ_SOCKET_SEND_TO_TARGET_03},
 *       @llrref{LLRQ_SOCKET_SEND_TO_TARGET_04}
 *       1. Set @p ret to @p{EMSGSIZE}.
 * 3. Return @p ret. @llrref{LLRQ_SOCKET_SEND_TO_TARGET_01},
 *    @llrref{LLRQ_SOCKET_SEND_TO_TARGET_02},
 *    @llrref{LLRQ_SOCKET_SEND_TO_TARGET_03}
 *
 * @calls
 * - put_message()
 * - is_wanted()
 */
static int32_t send_to_target(const jet_socket_target_t* target, uint32_t flags,
    const jet_socket_message_t* message, const char* JET_KUSER data)
{
    int32_t ret = EOK;

    for (uint32_t i = 0U; i < target->nreceivers; i++) {
        const jet_socket_receiver_t* receiver = &target->receivers[i];

        if (receiver->group == 0U) {
            ret = put_message(receiver, flags, message, data);
        } else if (is_wanted(receiver, flags)
                   && (put_message(receiver, flags, message, data)
                       == EMSGSIZE)) {
            ret = EMSGSIZE;
        } else {
            // A member that has no room doesn't get it, as on a network.
        }
    }

    return ret;
}

/**
 * @funcname send_to_self
 *
 * @description
 * Sends a message to a port of the current partition itself, for which the
 * configuration needs no @p{<Send>}.
 *
 * @params
 * @table
 * @row{number, uint32_t, [in] The port.}
 * @row{flags, uint32_t, [in] The flags of the message.}
 * @row{message, const jet_socket_message_t *, [in] Its size and its sender.}
 * @row{data, const char *, [in] Kernel address of its bytes.}
 * @endtable
 *
 * @return The result of put_message(), or EACCES if the partition has no such
 *         port.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{receiver, jet_socket_receiver_t, The port, in no group}
 * @row{ret, int32_t, The result}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_SOCKET_SEND_TO_SELF_01}: If @p number is a port that the
 *   configuration gives the partition, @p send_to_self() shall put the message
 *   into this port and return the result of this.
 *   @traced_from{SRQ_JET_IPC_025, SRQ_JET_IPC_027}
 *   @traces_to{LLRQ_SOCKET_SEND_TO_SELF_01}
 * - @hlrid{HLRQ_SOCKET_SEND_TO_SELF_02}: If it is not, @p send_to_self() shall
 *   return @p{EACCES}.
 *   @traced_from{SRQ_JET_IPC_027}
 *   @traces_to{LLRQ_SOCKET_SEND_TO_SELF_02}
 *
 * @llr
 * - @llrid{LLRQ_SOCKET_SEND_TO_SELF_01}: If @p number is not 0 and
 *   @p find_number() returns a port for it, @p send_to_self() shall call
 *   @p put_message() once with this port, the @p group 0 and @p{flags}, and
 *   return its result.
 *   @traced_from{HLRQ_SOCKET_SEND_TO_SELF_01}
 * - @llrid{LLRQ_SOCKET_SEND_TO_SELF_02}: If @p number is 0 or @p find_number()
 *   returns NULL for it, @p send_to_self() shall return @p{EACCES} without
 *   calling @p{put_message()}.
 *   @traced_from{HLRQ_SOCKET_SEND_TO_SELF_02}
 *
 * @design
 * 1. Set @p receiver to @p{{ .port = NULL, .group = 0U }}.
 *    @llrref{LLRQ_SOCKET_SEND_TO_SELF_01}
 * 2. Set @p ret to @p{EACCES}. @llrref{LLRQ_SOCKET_SEND_TO_SELF_02}
 * 3. If @p number is not equal to @p{0U}: @llrref{LLRQ_SOCKET_SEND_TO_SELF_01},
 *    @llrref{LLRQ_SOCKET_SEND_TO_SELF_02}
 *    1. Set @p{receiver.port} to @p{find_number(number)}.
 * 4. If @p{receiver.port} is not NULL: @llrref{LLRQ_SOCKET_SEND_TO_SELF_01}
 *    1. Set @p ret to @p{put_message(&receiver, flags, message, data)}.
 * 5. Return @p ret. @llrref{LLRQ_SOCKET_SEND_TO_SELF_01},
 *    @llrref{LLRQ_SOCKET_SEND_TO_SELF_02}
 *
 * @calls
 * - find_number()
 * - put_message()
 */
static int32_t send_to_self(uint32_t number, uint32_t flags,
    const jet_socket_message_t* message, const char* JET_KUSER data)
{
    jet_socket_receiver_t receiver = { .port = NULL, .group = 0U };
    int32_t ret = EACCES;

    if (number != 0U) {
        receiver.port = find_number(number);
    }
    if (receiver.port != NULL) {
        ret = put_message(&receiver, flags, message, data);
    }

    return ret;
}

/**
 * @funcname find_target
 *
 * @description
 * Looks for a target to which the configuration lets the current partition
 * send.
 *
 * @params
 * @table
 * @row{address, uint32_t, [in] The address of the host.}
 * @row{port, uint32_t, [in] Its port.}
 * @endtable
 *
 * @return The target, or NULL if there is none.
 *
 * @globals
 * @table
 * @row{current_partition_arinc, pok_partition_arinc_t *, The running partition,
 *   as an ARINC 653 partition}
 * @endtable
 *
 * @locals
 * @table
 * @row{found, const jet_socket_target_t *, The target that is found}
 * @row{i, uint32_t, The index in the loop}
 * @row{target, const jet_socket_target_t *, The target with the index i}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_SOCKET_FIND_TARGET_01}: If the configuration lets the partition
 *   send to @p port of the host @p{address}, @p find_target() shall return the
 *   address of this target.
 *   @traced_from{SRQ_JET_IPC_027}
 *   @traces_to{LLRQ_SOCKET_FIND_TARGET_01}
 * - @hlrid{HLRQ_SOCKET_FIND_TARGET_02}: If it does not, @p find_target() shall
 *   return NULL.
 *   @traced_from{SRQ_JET_IPC_027}
 *   @traces_to{LLRQ_SOCKET_FIND_TARGET_02}
 *
 * @llr
 * - @llrid{LLRQ_SOCKET_FIND_TARGET_01}: If an element of @p socket_targets of
 *   the current partition has the @p address @p address and the @p port
 *   @p{port}, @p find_target() shall return its address.
 *   @traced_from{HLRQ_SOCKET_FIND_TARGET_01}
 * - @llrid{LLRQ_SOCKET_FIND_TARGET_02}: If no element has both,
 *   @p find_target() shall return NULL.
 *   @traced_from{HLRQ_SOCKET_FIND_TARGET_02}
 *
 * @design
 * 1. Set @p found to @p NULL. @llrref{LLRQ_SOCKET_FIND_TARGET_02}
 * 2. Set @p i to @p{0U}; then while @p i is less than
 *    @p{current_partition_arinc->nsocket_targets}, repeat (after each pass:
 *    increment @p i): @llrref{LLRQ_SOCKET_FIND_TARGET_01}
 *    1. Set @p target to the address of
 *       @p{current_partition_arinc->socket_targets[i]}.
 *    2. If @p{target->address} is equal to @p address and @p{target->port} is
 *       equal to @p port:
 *       1. Set @p found to @p target.
 * 3. Return @p found. @llrref{LLRQ_SOCKET_FIND_TARGET_01},
 *    @llrref{LLRQ_SOCKET_FIND_TARGET_02}
 *
 * @calls
 * None.
 */
static const jet_socket_target_t* find_target(uint32_t address, uint32_t port)
{
    const jet_socket_target_t* found = NULL;

    for (uint32_t i = 0U; i < current_partition_arinc->nsocket_targets; i++) {
        const jet_socket_target_t* target =
            &current_partition_arinc->socket_targets[i];

        if ((target->address == address) && (target->port == port)) {
            found = target;
        }
    }

    return found;
}

/**
 * @funcname is_own_port
 *
 * @description
 * Whether the current partition may name a port as that of the sender of its
 * message.
 *
 * @params
 * @table
 * @row{number, uint32_t, [in] The port, or 0 for none.}
 * @endtable
 *
 * @return TRUE if it may, FALSE if not.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{port, const jet_socket_port_t *, The port}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_SOCKET_IS_OWN_PORT_01}: If @p number is 0 or an open port of
 *   the partition, @p is_own_port() shall return @p{TRUE}.
 *   @traced_from{SRQ_JET_IPC_025}
 *   @traces_to{LLRQ_SOCKET_IS_OWN_PORT_01}
 * - @hlrid{HLRQ_SOCKET_IS_OWN_PORT_02}: If it is another number,
 *   @p is_own_port() shall return @p{FALSE}.
 *   @traced_from{SRQ_JET_IPC_025}
 *   @traces_to{LLRQ_SOCKET_IS_OWN_PORT_02}
 *
 * @llr
 * - @llrid{LLRQ_SOCKET_IS_OWN_PORT_01}: If @p number is 0, or @p find_number()
 *   returns a port for it for which @p is_open() returns true, @p is_own_port()
 *   shall return @p{TRUE}.
 *   @traced_from{HLRQ_SOCKET_IS_OWN_PORT_01}
 * - @llrid{LLRQ_SOCKET_IS_OWN_PORT_02}: If @p number is not 0, and
 *   @p find_number() returns NULL for it or a port for which @p is_open()
 *   returns false, @p is_own_port() shall return @p{FALSE}.
 *   @traced_from{HLRQ_SOCKET_IS_OWN_PORT_02}
 *
 * @design
 * 1. Set @p port to @p{find_number(number)}.
 *    @llrref{LLRQ_SOCKET_IS_OWN_PORT_01}, @llrref{LLRQ_SOCKET_IS_OWN_PORT_02}
 * 2. Return whether @p number is equal to @p{0U}, or @p port is not NULL and
 *    @p{is_open(port)} is true. @llrref{LLRQ_SOCKET_IS_OWN_PORT_01},
 *    @llrref{LLRQ_SOCKET_IS_OWN_PORT_02}
 *
 * @calls
 * - find_number()
 * - is_open()
 */
static pok_bool_t is_own_port(uint32_t number)
{
    const jet_socket_port_t* port = find_number(number);

    return (number == 0U) || ((port != NULL) && is_open(port));
}

/**
 * @funcname jet_socket_send
 *
 * @description
 * Sends a message of the current partition to a port of a host (a syscall), if
 * the configuration allows it. It never waits: a process that wants to waits
 * with jet_socket_wait(). With JET_SOCKET_PROBE, it sends nothing and only
 * tells what the result would be.
 *
 * @params
 * @table
 * @row{data, const void * JET_USER, [in] Partition address of the bytes of the
 *   message.}
 * @row{size, size_t, [in] How many bytes it has, also 0.}
 * @row{route, const jet_socket_route_t * JET_USER, [in] Partition address of
 *   where it goes.}
 * @endtable
 *
 * @return EOK, also if nobody has opened the port; EFAULT if data or route is
 *         not a partition address; EMSGSIZE if the message is too long for the
 *         port; EINVAL if own_port is not 0 and not an open port of the
 *         partition; EACCES if the configuration does not allow it; ENOBUFS if
 *         the port is full.
 *
 * @globals
 * @table
 * @row{current_partition_arinc, pok_partition_arinc_t *, The running partition,
 *   as an ARINC 653 partition}
 * @endtable
 *
 * @locals
 * @table
 * @row{k_data, const char *, Kernel address of data, or NULL}
 * @row{k_route, const jet_socket_route_t *, Kernel address of route, or NULL}
 * @row{message, jet_socket_message_t, The size and the sender of the message}
 * @row{own_address, const uint32_t, The address of the partition}
 * @row{ret, int32_t, The result}
 * @row{target, const jet_socket_target_t *, The target}
 * @row{to, jet_socket_route_t, A copy of what is at route}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_SOCKET_JET_SOCKET_SEND_01}: If the configuration lets the
 *   partition send to the port of the host at @p{route}, @p jet_socket_send()
 *   shall send the message there, with the address of the partition and
 *   @p own_port as its sender, and return the result: @p{EOK}, @p{EMSGSIZE} if
 *   the message is too long for the port, or @p{ENOBUFS} if the port has no
 *   room.
 *   @traced_from{SRQ_JET_IPC_025, SRQ_JET_IPC_026, SRQ_JET_IPC_028,
 *     SRQ_JET_IPC_029}
 *   @traces_to{LLRQ_SOCKET_JET_SOCKET_SEND_07}
 * - @hlrid{HLRQ_SOCKET_JET_SOCKET_SEND_02}: If the address at @p route is that
 *   of the partition itself, @p jet_socket_send() shall send the message to
 *   this port of the partition, in the same way.
 *   @traced_from{SRQ_JET_IPC_025, SRQ_JET_IPC_027}
 *   @traces_to{LLRQ_SOCKET_JET_SOCKET_SEND_05}
 * - @hlrid{HLRQ_SOCKET_JET_SOCKET_SEND_03}: If the address at @p route is
 *   127.0.0.1, @p jet_socket_send() shall send the message to this port of the
 *   partition, with 127.0.0.1 as the address of the sender.
 *   @traced_from{SRQ_JET_IPC_025, SRQ_JET_IPC_027}
 *   @traces_to{LLRQ_SOCKET_JET_SOCKET_SEND_04}
 * - @hlrid{HLRQ_SOCKET_JET_SOCKET_SEND_04}: If the message has more than 65535
 *   bytes, @p jet_socket_send() shall return @p{EMSGSIZE}.
 *   @traced_from{SRQ_JET_IPC_026}
 *   @traces_to{LLRQ_SOCKET_JET_SOCKET_SEND_01}
 * - @hlrid{HLRQ_SOCKET_JET_SOCKET_SEND_05}: If the partition may not read the
 *   message or @p{route}, @p jet_socket_send() shall return @p{EFAULT}.
 *   @traced_from{SRQ_JET_MEM_006, SRQ_JET_MEM_016}
 *   @traces_to{LLRQ_SOCKET_JET_SOCKET_SEND_02}
 * - @hlrid{HLRQ_SOCKET_JET_SOCKET_SEND_06}: If @p own_port at @p route is
 *   neither 0 nor an open port of the partition, @p jet_socket_send() shall
 *   return @p{EINVAL}.
 *   @traced_from{SRQ_JET_IPC_025}
 *   @traces_to{LLRQ_SOCKET_JET_SOCKET_SEND_03}
 * - @hlrid{HLRQ_SOCKET_JET_SOCKET_SEND_07}: If the configuration does not let
 *   the partition send to this port of this host, @p jet_socket_send() shall
 *   return @p{EACCES}.
 *   @traced_from{SRQ_JET_IPC_027}
 *   @traces_to{LLRQ_SOCKET_JET_SOCKET_SEND_06}
 * - @hlrid{HLRQ_SOCKET_JET_SOCKET_SEND_08}: If @p flags at @p route has
 *   @p{JET_SOCKET_PROBE} (8), @p jet_socket_send() shall send nothing and
 *   return the result that it would have without it.
 *   @traced_from{SRQ_JET_IPC_034}
 *   @traces_to{LLRQ_SOCKET_JET_SOCKET_SEND_04, LLRQ_SOCKET_JET_SOCKET_SEND_05,
 *     LLRQ_SOCKET_JET_SOCKET_SEND_07}
 *
 * @llr
 * - @llrid{LLRQ_SOCKET_JET_SOCKET_SEND_01}: If @p size is greater than
 *   @p{UINT16_MAX}, @p jet_socket_send() shall return @p{EMSGSIZE}.
 *   @traced_from{HLRQ_SOCKET_JET_SOCKET_SEND_04}
 * - @llrid{LLRQ_SOCKET_JET_SOCKET_SEND_02}: If @p jet_user_to_kernel_typed_ro()
 *   returns NULL for @p{route}, or @p size is not 0 and
 *   @p jet_user_to_kernel_ro() returns NULL for @p size bytes at @p{data},
 *   @p jet_socket_send() shall return @p{EFAULT}.
 *   @traced_from{HLRQ_SOCKET_JET_SOCKET_SEND_05}
 * - @llrid{LLRQ_SOCKET_JET_SOCKET_SEND_03}: If @p is_own_port() returns false
 *   for the @p own_port at @p{route}, @p jet_socket_send() shall return
 *   @p{EINVAL}.
 *   @traced_from{HLRQ_SOCKET_JET_SOCKET_SEND_06}
 * - @llrid{LLRQ_SOCKET_JET_SOCKET_SEND_04}: If the @p address at @p route is
 *   @p{JET_SOCKET_LOOPBACK}, @p jet_socket_send() shall call @p send_to_self()
 *   once with the @p port and the @p flags at @p route and a message of @p size
 *   bytes from @p{JET_SOCKET_LOOPBACK} and @p{own_port}, and return its result.
 *   @traced_from{HLRQ_SOCKET_JET_SOCKET_SEND_03,
 *     HLRQ_SOCKET_JET_SOCKET_SEND_08}
 * - @llrid{LLRQ_SOCKET_JET_SOCKET_SEND_05}: If the @p address at @p route is
 *   @p socket_address of the partition, @p jet_socket_send() shall call
 *   @p send_to_self() once with the @p port and the @p flags at @p route and a
 *   message of @p size bytes from this address and @p{own_port}, and return its
 *   result.
 *   @traced_from{HLRQ_SOCKET_JET_SOCKET_SEND_02,
 *     HLRQ_SOCKET_JET_SOCKET_SEND_08}
 * - @llrid{LLRQ_SOCKET_JET_SOCKET_SEND_06}: If the @p address at @p route is
 *   neither of both and @p find_target() returns NULL for it and the @p{port},
 *   @p jet_socket_send() shall return @p{EACCES}.
 *   @traced_from{HLRQ_SOCKET_JET_SOCKET_SEND_07}
 * - @llrid{LLRQ_SOCKET_JET_SOCKET_SEND_07}: If the @p address at @p route is
 *   neither of both and @p find_target() returns a target, @p jet_socket_send()
 *   shall call @p send_to_target() once with it, the @p flags at @p route and a
 *   message of @p size bytes from @p socket_address and @p{own_port}, and
 *   return its result.
 *   @traced_from{HLRQ_SOCKET_JET_SOCKET_SEND_01,
 *     HLRQ_SOCKET_JET_SOCKET_SEND_08}
 *
 * @design
 * 1. Set @p k_route to @p{jet_user_to_kernel_typed_ro(route)}.
 *    @llrref{LLRQ_SOCKET_JET_SOCKET_SEND_02}
 * 2. Set @p k_data to @p NULL. @llrref{LLRQ_SOCKET_JET_SOCKET_SEND_02}
 * 3. Set @p own_address to @p{current_partition_arinc->socket_address}.
 *    @llrref{LLRQ_SOCKET_JET_SOCKET_SEND_05},
 *    @llrref{LLRQ_SOCKET_JET_SOCKET_SEND_07}
 * 4. If @p size is greater than @p{(size_t) UINT16_MAX}:
 *    @llrref{LLRQ_SOCKET_JET_SOCKET_SEND_01}
 *    1. Return @p{EMSGSIZE}.
 * 5. If @p size is not equal to @p{0U}: @llrref{LLRQ_SOCKET_JET_SOCKET_SEND_02}
 *    1. Set @p k_data to @p{jet_user_to_kernel_ro(data, size)}.
 * 6. If @p k_route is NULL, or @p k_data is NULL and @p size is not equal to
 *    @p{0U}: @llrref{LLRQ_SOCKET_JET_SOCKET_SEND_02}
 *    1. Return @p{EFAULT}.
 * 7. Set @p to to @p{*k_route}. @llrref{LLRQ_SOCKET_JET_SOCKET_SEND_03},
 *    @llrref{LLRQ_SOCKET_JET_SOCKET_SEND_04},
 *    @llrref{LLRQ_SOCKET_JET_SOCKET_SEND_05},
 *    @llrref{LLRQ_SOCKET_JET_SOCKET_SEND_06},
 *    @llrref{LLRQ_SOCKET_JET_SOCKET_SEND_07}
 * 8. If @p{is_own_port(to.own_port)} is false:
 *    @llrref{LLRQ_SOCKET_JET_SOCKET_SEND_03}
 *    1. Return @p{EINVAL}.
 * 9. Set @p{message.size} to @p{(uint32_t) size}.
 *    @llrref{LLRQ_SOCKET_JET_SOCKET_SEND_04},
 *    @llrref{LLRQ_SOCKET_JET_SOCKET_SEND_05},
 *    @llrref{LLRQ_SOCKET_JET_SOCKET_SEND_07}
 * 10. Set @p{message.address} to @p own_address.
 *     @llrref{LLRQ_SOCKET_JET_SOCKET_SEND_05},
 *     @llrref{LLRQ_SOCKET_JET_SOCKET_SEND_07}
 * 11. Set @p{message.port} to @p{to.own_port}.
 *     @llrref{LLRQ_SOCKET_JET_SOCKET_SEND_04},
 *     @llrref{LLRQ_SOCKET_JET_SOCKET_SEND_05},
 *     @llrref{LLRQ_SOCKET_JET_SOCKET_SEND_07}
 * 12. If @p{to.address} is equal to @p{JET_SOCKET_LOOPBACK}:
 *     @llrref{LLRQ_SOCKET_JET_SOCKET_SEND_04}
 *     1. Set @p{message.address} to @p{JET_SOCKET_LOOPBACK}.
 *     2. Set @p ret to @p{send_to_self(to.port, to.flags, &message, k_data)}.
 * 13. Otherwise, if @p{to.address} is equal to @p own_address:
 *     @llrref{LLRQ_SOCKET_JET_SOCKET_SEND_05}
 *     1. Set @p ret to @p{send_to_self(to.port, to.flags, &message, k_data)}.
 * 14. Otherwise: @llrref{LLRQ_SOCKET_JET_SOCKET_SEND_06},
 *     @llrref{LLRQ_SOCKET_JET_SOCKET_SEND_07}
 *     1. Set @p target to @p{find_target(to.address, to.port)}.
 *     2. If @p target is NULL: @llrref{LLRQ_SOCKET_JET_SOCKET_SEND_06}
 *        1. Set @p ret to @p{EACCES}.
 *     3. Otherwise: @llrref{LLRQ_SOCKET_JET_SOCKET_SEND_07}
 *        1. Set @p ret to
 *           @p{send_to_target(target, to.flags, &message, k_data)}.
 * 15. Return @p ret. @llrref{LLRQ_SOCKET_JET_SOCKET_SEND_04},
 *     @llrref{LLRQ_SOCKET_JET_SOCKET_SEND_05},
 *     @llrref{LLRQ_SOCKET_JET_SOCKET_SEND_06},
 *     @llrref{LLRQ_SOCKET_JET_SOCKET_SEND_07}
 *
 * @calls
 * - jet_user_to_kernel_ro()
 * - is_own_port()
 * - send_to_self()
 * - find_target()
 * - send_to_target()
 */
int32_t jet_socket_send(const void* JET_USER data, size_t size,
    const jet_socket_route_t* JET_USER route)
{
    const jet_socket_route_t* JET_KUSER k_route =
        jet_user_to_kernel_typed_ro(route);
    const char* JET_KUSER k_data = NULL;
    const uint32_t own_address = current_partition_arinc->socket_address;
    jet_socket_message_t message;
    jet_socket_route_t to;
    int32_t ret;

    if (size > (size_t) UINT16_MAX) {
        return EMSGSIZE;
    }
    // A message may have no bytes: then there is no address to check.
    if (size != 0U) {
        k_data = jet_user_to_kernel_ro(data, size);
    }
    if ((k_route == NULL) || ((k_data == NULL) && (size != 0U))) {
        return EFAULT;
    }

    // The partition may change it meanwhile.
    to = *k_route;
    if (!is_own_port(to.own_port)) {
        return EINVAL;
    }

    message.size = (uint32_t) size;
    message.address = own_address;
    message.port = to.own_port;
    if (to.address == JET_SOCKET_LOOPBACK) {
        message.address = JET_SOCKET_LOOPBACK;
        ret = send_to_self(to.port, to.flags, &message, k_data);
    } else if (to.address == own_address) {
        ret = send_to_self(to.port, to.flags, &message, k_data);
    } else {
        const jet_socket_target_t* target = find_target(to.address, to.port);

        if (target == NULL) {
            // The configuration doesn't allow it.
            ret = EACCES;
        } else {
            ret = send_to_target(target, to.flags, &message, k_data);
        }
    }

    return ret;
}

/**
 * @funcname jet_socket_receive
 *
 * @description
 * Takes the oldest message out of an open port of the current partition (a
 * syscall), without waiting for one.
 *
 * @params
 * @table
 * @row{id, uint32_t, [in] The id that jet_socket_open() has given.}
 * @row{data, void * JET_USER, [out] Partition address at which the bytes of the
 *   message are stored.}
 * @row{size, size_t, [in] How many bytes have room there, also 0. The rest of a
 *   longer message is lost.}
 * @row{flags, uint32_t, [in] JET_SOCKET_PEEK leaves the message in the port.}
 * @row{message, jet_socket_message_t * JET_USER, [out] Partition address at
 *   which the size of the whole message and its sender are stored.}
 * @endtable
 *
 * @return EOK; EFAULT if data or message is not a partition address; EBADF if
 *         the partition has no open port with this id; EAGAIN if there is no
 *         message.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{k_size, const uint32_t, The size of the message}
 * @row{k_data, char *, Kernel address of data, or NULL}
 * @row{k_message, jet_socket_message_t *, Kernel address of message, or NULL}
 * @row{length, size_t, How many bytes are copied}
 * @row{place, const size_t, The place of the message in the port}
 * @row{port, jet_socket_port_t *, The port}
 * @row{ret, int32_t, The result}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_SOCKET_JET_SOCKET_RECEIVE_01}: If a message is in the port,
 *   @p jet_socket_receive() shall store its first @p size bytes at @p{data}, or
 *   all if it has not more, its size and the address and the port of its sender
 *   at @p{message}, take it out of the port, tell the partitions that wait for
 *   room there, and return @p{EOK}.
 *   @traced_from{SRQ_JET_IPC_025, SRQ_JET_IPC_031}
 *   @traces_to{LLRQ_SOCKET_JET_SOCKET_RECEIVE_04,
 *     LLRQ_SOCKET_JET_SOCKET_RECEIVE_05}
 * - @hlrid{HLRQ_SOCKET_JET_SOCKET_RECEIVE_02}: If @p flags has
 *   @p{JET_SOCKET_PEEK} (4), @p jet_socket_receive() shall do the same, but
 *   leave the message in the port.
 *   @traced_from{SRQ_JET_IPC_025}
 *   @traces_to{LLRQ_SOCKET_JET_SOCKET_RECEIVE_04,
 *     LLRQ_SOCKET_JET_SOCKET_RECEIVE_06}
 * - @hlrid{HLRQ_SOCKET_JET_SOCKET_RECEIVE_03}: If no message is in the port,
 *   @p jet_socket_receive() shall return @p{EAGAIN}.
 *   @traced_from{SRQ_JET_IPC_025}
 *   @traces_to{LLRQ_SOCKET_JET_SOCKET_RECEIVE_03}
 * - @hlrid{HLRQ_SOCKET_JET_SOCKET_RECEIVE_04}: If the partition may not write
 *   @p size bytes at @p data or may not write at @p{message},
 *   @p jet_socket_receive() shall return @p{EFAULT}.
 *   @traced_from{SRQ_JET_MEM_006, SRQ_JET_MEM_016}
 *   @traces_to{LLRQ_SOCKET_JET_SOCKET_RECEIVE_01}
 * - @hlrid{HLRQ_SOCKET_JET_SOCKET_RECEIVE_05}: If @p id is not that of an open
 *   port of the partition, @p jet_socket_receive() shall return @p{EBADF}.
 *   @traced_from{SRQ_JET_IPC_024}
 *   @traces_to{LLRQ_SOCKET_JET_SOCKET_RECEIVE_02}
 *
 * @llr
 * - @llrid{LLRQ_SOCKET_JET_SOCKET_RECEIVE_01}: If @p jet_user_to_kernel_typed()
 *   returns NULL for @p{message}, or @p size is not 0 and
 *   @p jet_user_to_kernel() returns NULL for @p size bytes at @p{data},
 *   @p jet_socket_receive() shall return @p{EFAULT}.
 *   @traced_from{HLRQ_SOCKET_JET_SOCKET_RECEIVE_04}
 * - @llrid{LLRQ_SOCKET_JET_SOCKET_RECEIVE_02}: If @p find_open_port() returns
 *   NULL for @p{id}, @p jet_socket_receive() shall return @p{EBADF}.
 *   @traced_from{HLRQ_SOCKET_JET_SOCKET_RECEIVE_05}
 * - @llrid{LLRQ_SOCKET_JET_SOCKET_RECEIVE_03}: If @p find_open_port() returns a
 *   port whose @p count is 0, @p jet_socket_receive() shall return @p{EAGAIN}.
 *   @traced_from{HLRQ_SOCKET_JET_SOCKET_RECEIVE_03}
 * - @llrid{LLRQ_SOCKET_JET_SOCKET_RECEIVE_04}: If @p find_open_port() returns a
 *   port whose @p count is not 0, @p jet_socket_receive() shall, with
 *   preemption disabled, copy from the place @p first of the port as many bytes
 *   to @p data as the message has, but at most @p{size}, copy its element of
 *   @p messages to @p{message}, and return @p{EOK}.
 *   @traced_from{HLRQ_SOCKET_JET_SOCKET_RECEIVE_01,
 *     HLRQ_SOCKET_JET_SOCKET_RECEIVE_02}
 * - @llrid{LLRQ_SOCKET_JET_SOCKET_RECEIVE_05}: If @p jet_socket_receive() has
 *   copied a message and @p flags has not the bit @p{JET_SOCKET_PEEK}, it shall
 *   increment @p{first}, or set it to 0 if it becomes @p{max_nb_message},
 *   decrement @p{count}, subtract the size of the message from @p{used}, and
 *   call @p tell_senders() once with the port.
 *   @traced_from{HLRQ_SOCKET_JET_SOCKET_RECEIVE_01}
 * - @llrid{LLRQ_SOCKET_JET_SOCKET_RECEIVE_06}: If @p jet_socket_receive() has
 *   copied a message and @p flags has the bit @p{JET_SOCKET_PEEK}, it shall
 *   leave @p first and @p count as they are.
 *   @traced_from{HLRQ_SOCKET_JET_SOCKET_RECEIVE_02}
 *
 * @design
 * 1. Set @p k_message to @p{jet_user_to_kernel_typed(message)}.
 *    @llrref{LLRQ_SOCKET_JET_SOCKET_RECEIVE_01}
 * 2. Set @p k_data to @p NULL. @llrref{LLRQ_SOCKET_JET_SOCKET_RECEIVE_01}
 * 3. Set @p ret to @p{EOK}. @llrref{LLRQ_SOCKET_JET_SOCKET_RECEIVE_04}
 * 4. If @p size is not equal to @p{0U}:
 *    @llrref{LLRQ_SOCKET_JET_SOCKET_RECEIVE_01}
 *    1. Set @p k_data to @p{jet_user_to_kernel(data, size)}.
 * 5. If @p k_message is NULL, or @p k_data is NULL and @p size is not equal to
 *    @p{0U}: @llrref{LLRQ_SOCKET_JET_SOCKET_RECEIVE_01}
 *    1. Return @p{EFAULT}.
 * 6. Call @p pok_preemption_disable().
 *    @llrref{LLRQ_SOCKET_JET_SOCKET_RECEIVE_04}
 * 7. Set @p port to @p{find_open_port(id)}.
 *    @llrref{LLRQ_SOCKET_JET_SOCKET_RECEIVE_02},
 *    @llrref{LLRQ_SOCKET_JET_SOCKET_RECEIVE_03},
 *    @llrref{LLRQ_SOCKET_JET_SOCKET_RECEIVE_04}
 * 8. If @p port is NULL: @llrref{LLRQ_SOCKET_JET_SOCKET_RECEIVE_02}
 *    1. Set @p ret to @p{EBADF}.
 * 9. Otherwise, if @p{port->count} is equal to @p{0U}:
 *    @llrref{LLRQ_SOCKET_JET_SOCKET_RECEIVE_03}
 *    1. Set @p ret to @p{EAGAIN}.
 * 10. Otherwise: @llrref{LLRQ_SOCKET_JET_SOCKET_RECEIVE_04}
 *     1. Set @p place to @p{port->first}.
 *     2. Set @p k_size to @p{port->messages[place].size}.
 *     3. Set @p length to @p k_size.
 *     4. If @p length is greater than @p size:
 *        1. Set @p length to @p size.
 *     5. Call @p memcpy() with the arguments @p k_data,
 *        @p{&port->data[place * JET_SOCKET_STRIDE(port->max_message_size)]} and
 *        @p length, and discard the result.
 *     6. Set @p{*k_message} to @p{port->messages[place]}.
 *     7. If @p{(flags & JET_SOCKET_PEEK)} is equal to @p{0U}:
 *        @llrref{LLRQ_SOCKET_JET_SOCKET_RECEIVE_05},
 *        @llrref{LLRQ_SOCKET_JET_SOCKET_RECEIVE_06}
 *        1. Increment @p{port->first}.
 *        2. If @p{port->first} is equal to @p{port->max_nb_message}:
 *           1. Set @p{port->first} to @p{0U}.
 *        3. Decrement @p{port->count}.
 *        4. Subtract @p k_size from @p{port->used}.
 *        5. Call @p tell_senders() with the argument @p port.
 * 11. Call @p pok_preemption_enable().
 *     @llrref{LLRQ_SOCKET_JET_SOCKET_RECEIVE_04}
 * 12. Return @p ret. @llrref{LLRQ_SOCKET_JET_SOCKET_RECEIVE_02},
 *     @llrref{LLRQ_SOCKET_JET_SOCKET_RECEIVE_03},
 *     @llrref{LLRQ_SOCKET_JET_SOCKET_RECEIVE_04}
 *
 * @calls
 * - jet_user_to_kernel()
 * - pok_preemption_disable()
 * - find_open_port()
 * - memcpy()
 * - tell_senders()
 * - pok_preemption_enable()
 */
int32_t jet_socket_receive(uint32_t id, void* JET_USER data, size_t size,
    uint32_t flags, jet_socket_message_t* JET_USER message)
{
    jet_socket_message_t* JET_KUSER k_message =
        jet_user_to_kernel_typed(message);
    char* JET_KUSER k_data = NULL;
    jet_socket_port_t* port;
    int32_t ret = EOK;

    // As in jet_socket_send().
    if (size != 0U) {
        k_data = jet_user_to_kernel(data, size);
    }
    if ((k_message == NULL) || ((k_data == NULL) && (size != 0U))) {
        return EFAULT;
    }

    pok_preemption_disable();
    port = find_open_port(id);
    if (port == NULL) {
        ret = EBADF;
    } else if (port->count == 0U) {
        ret = EAGAIN;
    } else {
        const size_t place = port->first;
        const uint32_t k_size = port->messages[place].size;
        size_t length = k_size;

        if (length > size) {
            length = size;
        }
        (void) memcpy(k_data,
            &port->data[place * JET_SOCKET_STRIDE(port->max_message_size)],
            length);
        *k_message = port->messages[place];
        if ((flags & JET_SOCKET_PEEK) == 0U) {
            port->first++;
            if (port->first == port->max_nb_message) {
                port->first = 0U;
            }
            port->count--;
            port->used -= k_size;
            tell_senders(port);
        }
    }
    pok_preemption_enable();

    return ret;
}

/**
 * @funcname jet_socket_are_open
 *
 * @description
 * Whether the current partition has opened all ports of a set.
 *
 * @params
 * @table
 * @row{ports, uint32_t, [in] The ports: a bit for the id of each one.}
 * @endtable
 *
 * @return TRUE if all of them are open, FALSE if not.
 *
 * @globals
 * @table
 * @row{current_partition_arinc, pok_partition_arinc_t *, The running partition,
 *   as an ARINC 653 partition}
 * @endtable
 *
 * @locals
 * @table
 * @row{i, uint32_t, The index in the loop}
 * @row{open, uint32_t, The open ports}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_SOCKET_JET_SOCKET_ARE_OPEN_01}: If each bit of @p ports stands
 *   for an open port of the partition, @p jet_socket_are_open() shall return
 *   @p{TRUE}.
 *   @traced_from{SRQ_JET_IPC_030}
 *   @traces_to{LLRQ_SOCKET_JET_SOCKET_ARE_OPEN_01}
 * - @hlrid{HLRQ_SOCKET_JET_SOCKET_ARE_OPEN_02}: If a bit of @p ports stands for
 *   no port, or for one that is not open, @p jet_socket_are_open() shall return
 *   @p{FALSE}.
 *   @traced_from{SRQ_JET_IPC_030}
 *   @traces_to{LLRQ_SOCKET_JET_SOCKET_ARE_OPEN_02}
 *
 * @llr
 * - @llrid{LLRQ_SOCKET_JET_SOCKET_ARE_OPEN_01}: If @p is_open() returns true
 *   for the element @p i of @p socket_ports of the current partition for each
 *   bit @p i that is set in @p{ports}, @p jet_socket_are_open() shall return
 *   @p{TRUE}.
 *   @traced_from{HLRQ_SOCKET_JET_SOCKET_ARE_OPEN_01}
 * - @llrid{LLRQ_SOCKET_JET_SOCKET_ARE_OPEN_02}: If a bit of @p ports is set
 *   whose number is not less than @p{nsocket_ports}, or for whose element
 *   @p is_open() returns false, @p jet_socket_are_open() shall return
 *   @p{FALSE}.
 *   @traced_from{HLRQ_SOCKET_JET_SOCKET_ARE_OPEN_02}
 *
 * @design
 * 1. Set @p open to @p{0U}. @llrref{LLRQ_SOCKET_JET_SOCKET_ARE_OPEN_02}
 * 2. Set @p i to @p{0U}; then while @p i is less than
 *    @p{current_partition_arinc->nsocket_ports}, repeat (after each pass:
 *    increment @p i): @llrref{LLRQ_SOCKET_JET_SOCKET_ARE_OPEN_01},
 *    @llrref{LLRQ_SOCKET_JET_SOCKET_ARE_OPEN_02}
 *    1. If @p{is_open(&current_partition_arinc->socket_ports[i])} is true:
 *       1. Set @p open to @p{open | (1U << i)}.
 * 3. Return whether @p{(ports & ~open)} is equal to @p{0U}.
 *    @llrref{LLRQ_SOCKET_JET_SOCKET_ARE_OPEN_01},
 *    @llrref{LLRQ_SOCKET_JET_SOCKET_ARE_OPEN_02}
 *
 * @calls
 * - is_open()
 */
pok_bool_t jet_socket_are_open(uint32_t ports)
{
    uint32_t open = 0U;

    for (uint32_t i = 0U; i < current_partition_arinc->nsocket_ports; i++) {
        if (is_open(&current_partition_arinc->socket_ports[i])) {
            open |= 1U << i;
        }
    }

    return (ports & ~open) == 0U;
}

/**
 * @funcname find_receiver
 *
 * @description
 * Gives the port to which a message of the current partition goes, whether it
 * is open or not.
 *
 * @params
 * @table
 * @row{route, const jet_socket_route_t *, [in] Where the message goes.}
 * @endtable
 *
 * @return The port, or NULL if the partition may not send there, or if it is a
 *         multicast group, for whose members nobody waits.
 *
 * @globals
 * @table
 * @row{current_partition_arinc, pok_partition_arinc_t *, The running partition,
 *   as an ARINC 653 partition}
 * @endtable
 *
 * @locals
 * @table
 * @row{port, jet_socket_port_t *, The port}
 * @row{target, const jet_socket_target_t *, The target of the configuration}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_SOCKET_FIND_RECEIVER_01}: If @p route is a port of
 *   the partition itself, or one of another partition to which the
 *   configuration lets it send, @p find_receiver() shall return the
 *   address of this port.
 *   @traced_from{SRQ_JET_IPC_031}
 *   @traces_to{LLRQ_SOCKET_FIND_RECEIVER_01,
 *     LLRQ_SOCKET_FIND_RECEIVER_02}
 * - @hlrid{HLRQ_SOCKET_FIND_RECEIVER_02}: If @p route is a multicast
 *   group, or a port that the configuration does not allow,
 *   @p find_receiver() shall return NULL.
 *   @traced_from{SRQ_JET_IPC_031}
 *   @traces_to{LLRQ_SOCKET_FIND_RECEIVER_03,
 *     LLRQ_SOCKET_FIND_RECEIVER_04}
 *
 * @llr
 * - @llrid{LLRQ_SOCKET_FIND_RECEIVER_01}: If @p address of @p route
 *   is @p{JET_SOCKET_LOOPBACK} or @p socket_address of the partition, and
 *   @p port of @p route is not 0, @p find_receiver() shall return
 *   the result of @p find_number() for this port.
 *   @traced_from{HLRQ_SOCKET_FIND_RECEIVER_01}
 * - @llrid{LLRQ_SOCKET_FIND_RECEIVER_02}: If @p address of @p route
 *   is neither of both, and @p find_target() returns a target for it and
 *   @p port whose first receiver has the @p group 0,
 *   @p find_receiver() shall return the @p port of this receiver.
 *   @traced_from{HLRQ_SOCKET_FIND_RECEIVER_01}
 * - @llrid{LLRQ_SOCKET_FIND_RECEIVER_03}: If @p address of @p route
 *   is one of both and @p port of @p route is 0, @p find_receiver()
 *   shall return NULL.
 *   @traced_from{HLRQ_SOCKET_FIND_RECEIVER_02}
 * - @llrid{LLRQ_SOCKET_FIND_RECEIVER_04}: If @p address of @p route
 *   is neither of both, and @p find_target() returns NULL or a target whose
 *   first receiver has a @p group that is not 0, @p find_receiver()
 *   shall return NULL.
 *   @traced_from{HLRQ_SOCKET_FIND_RECEIVER_02}
 *
 * @design
 * 1. Set @p port to @p NULL. @llrref{LLRQ_SOCKET_FIND_RECEIVER_03},
 *    @llrref{LLRQ_SOCKET_FIND_RECEIVER_04}
 * 2. If @p{route->address} is equal to @p{JET_SOCKET_LOOPBACK} or to
 *    @p{current_partition_arinc->socket_address}:
 *    @llrref{LLRQ_SOCKET_FIND_RECEIVER_01},
 *    @llrref{LLRQ_SOCKET_FIND_RECEIVER_03}
 *    1. If @p{route->port} is not equal to @p{0U}:
 *       1. Set @p port to @p{find_number(route->port)}.
 * 3. Otherwise: @llrref{LLRQ_SOCKET_FIND_RECEIVER_02},
 *    @llrref{LLRQ_SOCKET_FIND_RECEIVER_04}
 *    1. Set @p target to @p{find_target(route->address, route->port)}.
 *    2. If @p target is not NULL and @p{target->receivers[0].group} is equal to
 *       @p{0U}:
 *       1. Set @p port to @p{target->receivers[0].port}.
 * 4. Return @p port. @llrref{LLRQ_SOCKET_FIND_RECEIVER_01},
 *    @llrref{LLRQ_SOCKET_FIND_RECEIVER_02},
 *    @llrref{LLRQ_SOCKET_FIND_RECEIVER_03},
 *    @llrref{LLRQ_SOCKET_FIND_RECEIVER_04}
 *
 * @calls
 * - find_number()
 * - find_target()
 */
static jet_socket_port_t* find_receiver(const jet_socket_route_t* route)
{
    jet_socket_port_t* port = NULL;

    if ((route->address == JET_SOCKET_LOOPBACK)
        || (route->address == current_partition_arinc->socket_address)) {
        if (route->port != 0U) {
            port = find_number(route->port);
        }
    } else {
        const jet_socket_target_t* target =
            find_target(route->address, route->port);

        // The members of a group without room don't get a message.
        if ((target != NULL) && (target->receivers[0].group == 0U)) {
            port = target->receivers[0].port;
        }
    }

    return port;
}

/**
 * @funcname is_message_there
 *
 * @description
 * Looks for a message in a set of open ports of the current partition. If a
 * port has none, the next message that comes there wakes the partition.
 *
 * @params
 * @table
 * @row{ports, uint32_t, [in] The ports: a bit for the id of each one.}
 * @endtable
 *
 * @return TRUE if a message is in one of them, FALSE if not.
 *
 * @globals
 * @table
 * @row{current_partition_arinc, pok_partition_arinc_t *, The running partition,
 *   as an ARINC 653 partition}
 * @endtable
 *
 * @locals
 * @table
 * @row{i, uint32_t, The index in the loop}
 * @row{is_ready, pok_bool_t, Whether a message is there}
 * @row{port, jet_socket_port_t *, The port with the index i}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_SOCKET_IS_MESSAGE_THERE_01}: If a message is in one of the
 *   ports, @p is_message_there() shall return @p{TRUE}.
 *   @traced_from{SRQ_JET_IPC_030}
 *   @traces_to{LLRQ_SOCKET_IS_MESSAGE_THERE_01}
 * - @hlrid{HLRQ_SOCKET_IS_MESSAGE_THERE_02}: If no message is in any of the
 *   ports, @p is_message_there() shall have the partition told of the next one
 *   in each of them and return @p{FALSE}.
 *   @traced_from{SRQ_JET_IPC_030}
 *   @traces_to{LLRQ_SOCKET_IS_MESSAGE_THERE_02,
 *     LLRQ_SOCKET_IS_MESSAGE_THERE_03}
 *
 * @llr
 * - @llrid{LLRQ_SOCKET_IS_MESSAGE_THERE_01}: If a bit @p i is set in @p{ports},
 *   and the element @p i of @p socket_ports of the current partition has a
 *   @p count that is not 0, @p is_message_there() shall leave its @p is_notify
 *   as it is and return @p{TRUE}.
 *   @traced_from{HLRQ_SOCKET_IS_MESSAGE_THERE_01}
 * - @llrid{LLRQ_SOCKET_IS_MESSAGE_THERE_02}: For each bit @p i that is set in
 *   @p{ports}, if the @p count of the element @p i is 0, @p is_message_there()
 *   shall set its @p is_notify to true, with preemption disabled since it has
 *   read @p{count}, and return @p{FALSE} if this is so for all of them.
 *   @traced_from{HLRQ_SOCKET_IS_MESSAGE_THERE_02}
 * - @llrid{LLRQ_SOCKET_IS_MESSAGE_THERE_03}: For a bit that is not set in
 *   @p{ports}, @p is_message_there() shall leave the element as it is.
 *   @traced_from{HLRQ_SOCKET_IS_MESSAGE_THERE_02}
 *
 * @design
 * 1. Set @p is_ready to @p{FALSE}. @llrref{LLRQ_SOCKET_IS_MESSAGE_THERE_02}
 * 2. Call @p pok_preemption_disable().
 *    @llrref{LLRQ_SOCKET_IS_MESSAGE_THERE_02}
 * 3. Set @p i to @p{0U}; then while @p i is less than
 *    @p{current_partition_arinc->nsocket_ports}, repeat (after each pass:
 *    increment @p i): @llrref{LLRQ_SOCKET_IS_MESSAGE_THERE_01},
 *    @llrref{LLRQ_SOCKET_IS_MESSAGE_THERE_02},
 *    @llrref{LLRQ_SOCKET_IS_MESSAGE_THERE_03}
 *    1. Set @p port to the address of
 *       @p{current_partition_arinc->socket_ports[i]}.
 *    2. If @p{(ports & (1U << i))} is not equal to @p{0U}:
 *       1. If @p{port->count} is not equal to @p{0U}:
 *          @llrref{LLRQ_SOCKET_IS_MESSAGE_THERE_01}
 *          1. Set @p is_ready to @p{TRUE}.
 *       2. Otherwise: @llrref{LLRQ_SOCKET_IS_MESSAGE_THERE_02}
 *          1. Set @p{port->is_notify} to @p{TRUE}.
 * 4. Call @p{__pok_preemption_enable()}.
 *    @llrref{LLRQ_SOCKET_IS_MESSAGE_THERE_02}
 * 5. Return @p is_ready. @llrref{LLRQ_SOCKET_IS_MESSAGE_THERE_01},
 *    @llrref{LLRQ_SOCKET_IS_MESSAGE_THERE_02}
 *
 * @calls
 * - pok_preemption_disable()
 * - `__pok_preemption_enable()`
 */
static pok_bool_t is_message_there(uint32_t ports)
{
    pok_bool_t is_ready = FALSE;

    pok_preemption_disable();
    for (uint32_t i = 0U; i < current_partition_arinc->nsocket_ports; i++) {
        jet_socket_port_t* port = &current_partition_arinc->socket_ports[i];

        if ((ports & (1U << i)) != 0U) {
            if (port->count != 0U) {
                is_ready = TRUE;
            } else {
                port->is_notify = TRUE;
            }
        }
    }
    __pok_preemption_enable();

    return is_ready;
}

/**
 * @funcname is_room_there
 *
 * @description
 * Looks whether messages of the current partition would be refused because a
 * port has no room. If a port has none, the partition is told when it may have
 * some. It gets only one event for all of them: after this, its processes look
 * at their ports again.
 *
 * @params
 * @table
 * @row{rooms, const jet_socket_room_t *, [in] Kernel address of the messages:
 *   where each one goes, and its length.}
 * @row{nrooms, uint32_t, [in] How many they are.}
 * @endtable
 *
 * @return TRUE if one of them would not be refused for this reason, FALSE if
 *         all would, or if there are none.
 *
 * @globals
 * @table
 * @row{current_partition_arinc, pok_partition_arinc_t *, The running partition,
 *   as an ARINC 653 partition}
 * @endtable
 *
 * @locals
 * @table
 * @row{i, uint32_t, The index in the loop}
 * @row{is_ready, pok_bool_t, The result}
 * @row{port, jet_socket_port_t *, The port to which a message goes}
 * @row{room, const jet_socket_room_t, A copy of the element with the index i}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_SOCKET_IS_ROOM_THERE_01}: If one of the messages goes to a port
 *   that has room for it or is not open, to a multicast group, or to a port
 *   that the configuration does not allow, or is longer than its port takes,
 *   @p is_room_there() shall return @p{TRUE}.
 *   @traced_from{SRQ_JET_IPC_031}
 *   @traces_to{LLRQ_SOCKET_IS_ROOM_THERE_01}
 * - @hlrid{HLRQ_SOCKET_IS_ROOM_THERE_02}: If each message goes to an open port
 *   that has no room for it, @p is_room_there() shall have the partition told
 *   once when one of them may have room, and return @p{FALSE}.
 *   @traced_from{SRQ_JET_IPC_031}
 *   @traces_to{LLRQ_SOCKET_IS_ROOM_THERE_02, LLRQ_SOCKET_IS_ROOM_THERE_03}
 * - @hlrid{HLRQ_SOCKET_IS_ROOM_THERE_03}: If @p nrooms is 0, @p is_room_there()
 *   shall return @p{FALSE}.
 *   @traced_from{SRQ_JET_IPC_031}
 *   @traces_to{LLRQ_SOCKET_IS_ROOM_THERE_04}
 *
 * @llr
 * - @llrid{LLRQ_SOCKET_IS_ROOM_THERE_01}: If for one of the first @p nrooms
 *   elements of @p rooms @p find_receiver() returns NULL for its @p{route}, or
 *   a port whose @p max_message_size is less than its @p{size}, for which
 *   @p is_open() returns false, or for which @p has_room() returns true with
 *   @p{size}, @p is_room_there() shall leave @p senders of this port as it is
 *   and return @p{TRUE}.
 *   @traced_from{HLRQ_SOCKET_IS_ROOM_THERE_01}
 * - @llrid{LLRQ_SOCKET_IS_ROOM_THERE_02}: For each element for which
 *   @p find_receiver() returns a port whose @p max_message_size is not less
 *   than @p{size}, for which @p is_open() returns true and for which
 *   @p has_room() returns false, @p is_room_there() shall set the bit that
 *   @p sender_bit() returns in @p senders of the port, with preemption disabled
 *   since it has called @p{is_open()}, and return @p{FALSE} if this is so for
 *   all of them.
 *   @traced_from{HLRQ_SOCKET_IS_ROOM_THERE_02}
 * - @llrid{LLRQ_SOCKET_IS_ROOM_THERE_03}: If and only if @p nrooms is not 0,
 *   @p is_room_there() shall set @p is_room_wanted of the current partition to
 *   true once, before it looks at the first element.
 *   @traced_from{HLRQ_SOCKET_IS_ROOM_THERE_02}
 * - @llrid{LLRQ_SOCKET_IS_ROOM_THERE_04}: If @p nrooms is 0,
 *   @p is_room_there() shall return @p{FALSE} without reading @p{rooms}.
 *   @traced_from{HLRQ_SOCKET_IS_ROOM_THERE_03}
 *
 * @design
 * 1. Set @p is_ready to @p{FALSE}. @llrref{LLRQ_SOCKET_IS_ROOM_THERE_02},
 *    @llrref{LLRQ_SOCKET_IS_ROOM_THERE_04}
 * 2. If @p nrooms is not equal to @p{0U}: @llrref{LLRQ_SOCKET_IS_ROOM_THERE_03}
 *    1. Set @p{current_partition_arinc->is_room_wanted} to @p{TRUE}.
 * 3. Set @p i to @p{0U}; then while @p i is less than @p{nrooms}, repeat (after
 *    each pass: increment @p i): @llrref{LLRQ_SOCKET_IS_ROOM_THERE_01},
 *    @llrref{LLRQ_SOCKET_IS_ROOM_THERE_02},
 *    @llrref{LLRQ_SOCKET_IS_ROOM_THERE_04}
 *    1. Set @p room to @p{rooms[i]}.
 *    2. Set @p port to @p{find_receiver(&room.route)}.
 *    3. Call @p pok_preemption_disable().
 *       @llrref{LLRQ_SOCKET_IS_ROOM_THERE_02}
 *    4. If @p port is NULL, @p{room.size} is greater than
 *       @p{port->max_message_size}, @p{is_open(port)} is false or
 *       @p{has_room(port, room.size)} is true:
 *       @llrref{LLRQ_SOCKET_IS_ROOM_THERE_01}
 *       1. Set @p is_ready to @p{TRUE}.
 *    5. Otherwise: @llrref{LLRQ_SOCKET_IS_ROOM_THERE_02}
 *       1. Set @p{port->senders} to @p{port->senders | sender_bit()}.
 *    6. Call @p{__pok_preemption_enable()}.
 *       @llrref{LLRQ_SOCKET_IS_ROOM_THERE_02}
 * 4. Return @p is_ready. @llrref{LLRQ_SOCKET_IS_ROOM_THERE_01},
 *    @llrref{LLRQ_SOCKET_IS_ROOM_THERE_02},
 *    @llrref{LLRQ_SOCKET_IS_ROOM_THERE_04}
 *
 * @calls
 * - find_receiver()
 * - pok_preemption_disable()
 * - is_open()
 * - has_room()
 * - sender_bit()
 * - `__pok_preemption_enable()`
 */
static pok_bool_t is_room_there(const jet_socket_room_t* JET_KUSER rooms,
    uint32_t nrooms)
{
    pok_bool_t is_ready = FALSE;

    if (nrooms != 0U) {
        /*
         * Only here: then the partition gets one event at most, for which its
         * queue has a place, also if several ports get room before it runs.
         */
        current_partition_arinc->is_room_wanted = TRUE;
    }
    for (uint32_t i = 0U; i < nrooms; i++) {
        // The partition may change it meanwhile.
        const jet_socket_room_t room = rooms[i];
        jet_socket_port_t* port = find_receiver(&room.route);

        pok_preemption_disable();
        if ((port == NULL) || (room.size > port->max_message_size)
            || !is_open(port) || has_room(port, room.size)) {
            is_ready = TRUE;
        } else {
            port->senders |= sender_bit();
        }
        __pok_preemption_enable();
    }

    return is_ready;
}

/**
 * @funcname jet_socket_subscribe
 *
 * @description
 * Looks whether what a process of the current partition wants to wait for is
 * there already: a message or room. For what is not there, the partition gets
 * an event when it may be. Called with local preemption disabled until the
 * process waits: so it gets none of these events too early.
 *
 * @params
 * @table
 * @row{wait, const jet_socket_wait_t *, [in] Messages in several ports, and
 *   room in several ports.}
 * @endtable
 *
 * @return TRUE if one of these is there, FALSE if not.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{has_message, const pok_bool_t, Whether a message is there}
 * @row{has_space, const pok_bool_t, Whether room is there}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_SOCKET_JET_SOCKET_SUBSCRIBE_01}: If a message is in one of the
 *   ports of @p{wait}, @p jet_socket_subscribe() shall return @p{TRUE}.
 *   @traced_from{SRQ_JET_IPC_030, SRQ_JET_IPC_033}
 *   @traces_to{LLRQ_SOCKET_JET_SOCKET_SUBSCRIBE_01,
 *     LLRQ_SOCKET_JET_SOCKET_SUBSCRIBE_02}
 * - @hlrid{HLRQ_SOCKET_JET_SOCKET_SUBSCRIBE_02}: If one of the messages for
 *   whose room @p wait is would not be refused for lack of it,
 *   @p jet_socket_subscribe() shall return @p{TRUE}.
 *   @traced_from{SRQ_JET_IPC_031, SRQ_JET_IPC_033}
 *   @traces_to{LLRQ_SOCKET_JET_SOCKET_SUBSCRIBE_01,
 *     LLRQ_SOCKET_JET_SOCKET_SUBSCRIBE_02}
 * - @hlrid{HLRQ_SOCKET_JET_SOCKET_SUBSCRIBE_03}: If neither is there,
 *   @p jet_socket_subscribe() shall have the partition told when the next
 *   message comes to one of the ports, or when there may be room for one of the
 *   messages, and return @p{FALSE}.
 *   @traced_from{SRQ_JET_IPC_030, SRQ_JET_IPC_031, SRQ_JET_IPC_033}
 *   @traces_to{LLRQ_SOCKET_JET_SOCKET_SUBSCRIBE_01,
 *     LLRQ_SOCKET_JET_SOCKET_SUBSCRIBE_03}
 *
 * @llr
 * - @llrid{LLRQ_SOCKET_JET_SOCKET_SUBSCRIBE_01}: @p jet_socket_subscribe()
 *   shall call @p is_message_there() once with @p ports of @p wait and
 *   @p is_room_there() once with its @p rooms and its @p{nrooms}, whatever the
 *   first call returns.
 *   @traced_from{HLRQ_SOCKET_JET_SOCKET_SUBSCRIBE_01,
 *     HLRQ_SOCKET_JET_SOCKET_SUBSCRIBE_02,
 *     HLRQ_SOCKET_JET_SOCKET_SUBSCRIBE_03}
 * - @llrid{LLRQ_SOCKET_JET_SOCKET_SUBSCRIBE_02}: If one of both calls returns
 *   true, @p jet_socket_subscribe() shall return @p{TRUE}.
 *   @traced_from{HLRQ_SOCKET_JET_SOCKET_SUBSCRIBE_01,
 *     HLRQ_SOCKET_JET_SOCKET_SUBSCRIBE_02}
 * - @llrid{LLRQ_SOCKET_JET_SOCKET_SUBSCRIBE_03}: If both calls return false,
 *   @p jet_socket_subscribe() shall return @p{FALSE}.
 *   @traced_from{HLRQ_SOCKET_JET_SOCKET_SUBSCRIBE_03}
 *
 * @design
 * 1. Set @p has_message to @p{is_message_there(wait->ports)}.
 *    @llrref{LLRQ_SOCKET_JET_SOCKET_SUBSCRIBE_01}
 * 2. Set @p has_space to @p{is_room_there(wait->rooms, wait->nrooms)}.
 *    @llrref{LLRQ_SOCKET_JET_SOCKET_SUBSCRIBE_01}
 * 3. Return whether @p has_message or @p has_space is true.
 *    @llrref{LLRQ_SOCKET_JET_SOCKET_SUBSCRIBE_02},
 *    @llrref{LLRQ_SOCKET_JET_SOCKET_SUBSCRIBE_03}
 *
 * @calls
 * - is_message_there()
 * - is_room_there()
 */
pok_bool_t jet_socket_subscribe(const jet_socket_wait_t* wait)
{
    const pok_bool_t has_message = is_message_there(wait->ports);
    // Also if a message is there: this has to have its effect, too.
    const pok_bool_t has_space = is_room_there(wait->rooms, wait->nrooms);

    return has_message || has_space;
}
