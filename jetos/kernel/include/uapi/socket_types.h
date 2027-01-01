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
 * Modified by Kirill Brazhnikov, 2027-01-01: jet_socket_room_t,
 * JET_SOCKET_ROOMS_MAX and JET_SOCKET_PROBE.
 */

// What the kernel and the libraries know of the sockets of POSIX.

#ifndef JET_UAPI_SOCKET_TYPES_H
#define JET_UAPI_SOCKET_TYPES_H

#include <uapi/types.h>

/**
 * @macroname JET_SOCKET_LOOPBACK
 *
 * @description
 * The address of IPv4 that stands for the partition itself: 127.0.0.1.
 */
#define JET_SOCKET_LOOPBACK 0x7f000001U

/**
 * @macroname JET_SOCKET_PORTS_MAX
 *
 * @description
 * The most ports at which a partition receives messages, and the most multicast
 * groups that it may join: each has a bit in a @p{uint32_t}.
 */
#define JET_SOCKET_PORTS_MAX 32U

/**
 * @macroname JET_SOCKET_ROOMS_MAX
 *
 * @description
 * The most ports for whose room a process can wait at once: as many as a
 * partition can have descriptors (OPEN_MAX).
 */
#define JET_SOCKET_ROOMS_MAX 32U

/**
 * @name Flags of messages
 * How jet_socket_send() and jet_socket_receive() work.
 * @{
 */

/**
 * @macroname JET_SOCKET_NOT_TO_SELF
 *
 * @description
 * A message to a multicast group doesn't go to the sending partition.
 */
#define JET_SOCKET_NOT_TO_SELF 0x1U

/**
 * @macroname JET_SOCKET_NOT_TO_OTHERS
 *
 * @description
 * A message to a multicast group only goes to the sending partition.
 */
#define JET_SOCKET_NOT_TO_OTHERS 0x2U

/**
 * @macroname JET_SOCKET_PEEK
 *
 * @description
 * The message that is received stays in the port.
 */
#define JET_SOCKET_PEEK 0x4U

/**
 * @macroname JET_SOCKET_PROBE
 *
 * @description
 * Nothing is sent: jet_socket_send() only tells what its result would be.
 */
#define JET_SOCKET_PROBE 0x8U

/** @} */

/**
 * @typename jet_socket_status_t
 *
 * @description
 * A port that a partition has opened.
 */
typedef struct {
    uint32_t id;               /**< Names the port in the system calls. */
    uint32_t number;           /**< The port. */
    uint32_t max_message_size; /**< The most bytes of a message. */
    uint32_t max_nb_message;   /**< The most messages that can wait there. */
} jet_socket_status_t;

/**
 * @typename jet_socket_route_t
 *
 * @description
 * Where a message goes, and where an answer to it can be sent.
 */
typedef struct {
    uint32_t address; /**< The address to which it goes. */
    uint16_t port;    /**< The port to which it goes. */
    /** An open port of the sender, or 0: then nobody can answer. */
    uint16_t own_port;
    /** JET_SOCKET_NOT_TO_SELF, JET_SOCKET_NOT_TO_OTHERS, JET_SOCKET_PROBE. */
    uint32_t flags;
} jet_socket_route_t;

/**
 * @typename jet_socket_room_t
 *
 * @description
 * Room for a message, for which a process waits.
 */
typedef struct {
    jet_socket_route_t route; /**< Where the message goes. */
    uint32_t size;            /**< Its length in bytes. */
} jet_socket_room_t;

/**
 * @typename jet_socket_message_t
 *
 * @description
 * What a receiver gets to know of a message.
 */
typedef struct {
    uint32_t size;    /**< Its length in bytes. */
    uint32_t address; /**< The address of its sender. */
    uint32_t port;    /**< The port of its sender, or 0. */
} jet_socket_message_t;

#endif /* JET_UAPI_SOCKET_TYPES_H */
