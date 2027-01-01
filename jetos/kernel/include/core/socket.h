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
 */

// The ports at which partitions receive messages with the sockets of POSIX.

#ifndef JET_KERNEL_CORE_SOCKET_H
#define JET_KERNEL_CORE_SOCKET_H

#include <types.h>
#include <common.h>
#include <core/partition.h>
#include <uapi/socket_types.h>

/**
 * @typename jet_socket_port_t
 *
 * @description
 * A port at which a partition receives messages.
 */
typedef struct {
    /** Its number, from 1 to 65535. Set in deployment.c. */
    uint16_t number;
    /** The most bytes of a message. Set in deployment.c. */
    pok_message_size_t max_message_size;
    /** The most messages that can wait in it. Set in deployment.c. */
    pok_message_range_t max_nb_message;

    /** Its place in the list of its partition. */
    uint16_t id;
    /** The partition that receives the messages. */
    pok_partition_t* part;

    /**
     * The start of the partition (@p{partition_generation}) in which it has
     * opened the port. The port is open only until the next start. 0: closed.
     */
    pok_part_generation_t generation;
    /** A bit for each multicast group that the open port has joined. */
    uint32_t groups;
    /** Whether the next message is to wake a process of the partition. */
    pok_bool_t is_notify;

    pok_message_range_t first; /**< The place of the oldest message. */
    pok_message_range_t count; /**< How many messages wait. */
    uint32_t used; /**< How many bytes these messages have together. */
    /**
     * How many bytes may wait together. One message always may, also a longer
     * one.
     */
    uint32_t buffer_size;
    /**
     * A bit for each partition, by its place in @p{pok_partitions_arinc}, that
     * waits until the port has room.
     */
    uint32_t senders;

    char* data; /**< The bytes of all messages. */
    jet_socket_message_t* messages; /**< What belongs to each message. */
} jet_socket_port_t;

/**
 * @typename jet_socket_receiver_t
 *
 * @description
 * A port that gets the messages for a target.
 */
typedef struct {
    jet_socket_port_t* port; /**< The port. */
    /**
     * The bit in @p{groups} of the port that stands for the target, if this is
     * a multicast group. 0 if it is the partition itself.
     */
    uint32_t group;
} jet_socket_receiver_t;

/**
 * @typename jet_socket_target_t
 *
 * @description
 * A port of a host to which a partition may send. All its receivers take
 * messages of the same size.
 */
typedef struct {
    uint32_t address; /**< The address of the host. */
    uint16_t port;    /**< The port. */
    const jet_socket_receiver_t* receivers; /**< Who gets the messages. */
    uint32_t nreceivers; /**< How many they are, at least 1. */
} jet_socket_target_t;

/**
 * @typename jet_socket_wait_t
 *
 * @description
 * What a process waits for.
 */
typedef struct {
    /** A message in one of these ports: a bit for the id of each one. */
    uint32_t ports;
    jet_socket_port_t* full; /**< Or room in this port, or NULL. */
    uint32_t size; /**< For a message with so many bytes. */
} jet_socket_wait_t;

/**
 * @macroname JET_SOCKET_STRIDE
 *
 * @description
 * How many bytes of memory a message of a port takes.
 *
 * @params_macro
 * @row{message_size, @d{The most bytes of a message (max_message_size).}}
 * @endtable
 */
#define JET_SOCKET_STRIDE(message_size) \
    JET_ROUND_UP(message_size, __alignof__(jet_socket_message_t))

/**
 * @macroname JET_SOCKET_PORT_MEMORY
 *
 * @description
 * What jet_sockets_init() takes from the kernel heap for a port, in bytes.
 *
 * @params_macro
 * @row{message_size, @d{The most bytes of a message (max_message_size).}}
 * @row{messages, @d{The most messages that can wait (max_nb_message).}}
 * @endtable
 */
#define JET_SOCKET_PORT_MEMORY(message_size, messages) \
    ((JET_SOCKET_STRIDE(message_size) + sizeof(jet_socket_message_t)) \
     * (uint64_t)(messages))

/** @prototypes */

// Gives all ports their memory, when the kernel starts.
void jet_sockets_init(void);

// Opens a port of the current partition.
int32_t jet_socket_open(uint32_t number, jet_socket_status_t* JET_USER status);

// Closes it again.
int32_t jet_socket_close(uint32_t id);

// Joins a multicast group with an open port, or leaves it.
int32_t jet_socket_join(uint32_t id, uint32_t group, pok_bool_t is_member);

// Sends a message.
int32_t jet_socket_send(const void* JET_USER data, size_t size,
    const jet_socket_route_t* JET_USER route);

// Takes the oldest message out of a port.
int32_t jet_socket_receive(uint32_t id, void* JET_USER data, size_t size,
    uint32_t flags, jet_socket_message_t* JET_USER message);

// Sets how many bytes may wait in an open port.
int32_t jet_socket_set_buffer(uint32_t id, uint32_t size);

// Closes all ports of the current partition, when it starts or stops.
void jet_sockets_close_all(void);

// Whether all ports with a bit in ports are open.
pok_bool_t jet_socket_are_open(uint32_t ports);

// The port to which a message goes, or NULL for a group and for no port.
jet_socket_port_t* jet_socket_find_receiver(const jet_socket_route_t* route);

/*
	Whether there is already what a process wants to wait for. If not, the
	partition is told when it may be there.
*/
pok_bool_t jet_socket_subscribe(const jet_socket_wait_t* wait);

/** @endprototypes */

#endif /* JET_KERNEL_CORE_SOCKET_H */
