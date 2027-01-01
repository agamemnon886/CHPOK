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

/*
	What the files of libc for the network share.

	MISRA C:2025 Rule 20.15 deviation (this header): the names that begin
	with two underscores are reserved for the implementation, which this is.
*/

#ifndef LIBJET_NETWORK_INTERNAL_H
#define LIBJET_NETWORK_INTERNAL_H

#include <limits.h>
#include <netdb.h>
#include <netinet/in.h>
#include <stddef.h>

/**
 * @macroname IPV4_BYTES
 *
 * @description
 * The length of an address of IPv4 in bytes: its text has one number for each.
 */
#define IPV4_BYTES 4U

/**
 * @macroname IPV4_NUMBER_MAX
 *
 * @description
 * The largest number in the text of an address: that of a byte.
 */
#define IPV4_NUMBER_MAX 255U

/**
 * @macroname IPV4_DIGITS_MAX
 *
 * @description
 * The most digits of a number in the text of an address, with zeros before it.
 */
#define IPV4_DIGITS_MAX 3U

/**
 * @macroname BYTE_SHIFT
 *
 * @description
 * By how many bits a byte moves to the place of the next one.
 */
#define BYTE_SHIFT 8U

/**
 * @macroname TOP_BYTE_SHIFT
 *
 * @description
 * By how many bits the lowest byte of a 32-bit number moves to the place of the
 * highest one: three bytes.
 */
#define TOP_BYTE_SHIFT (3U * BYTE_SHIFT)

/**
 * @macroname SECOND_BYTE_MASK
 *
 * @description
 * The bits of the second lowest byte of a number.
 */
#define SECOND_BYTE_MASK 0xff00U

/**
 * @macroname DECIMAL_BASE
 *
 * @description
 * The base of the numbers in the text of an address.
 */
#define DECIMAL_BASE 10U

/**
 * @macroname NUMBER_DIVISOR
 *
 * @description
 * What gives the first digit of a number of five digits, the most that a port
 * has.
 */
#define NUMBER_DIVISOR 10000U

/**
 * @macroname PORT_MAX
 *
 * @description
 * The largest port.
 */
#define PORT_MAX 65535U

/**
 * @macroname PORT_TEXT_BYTES
 *
 * @description
 * The length of a port as a text, with the 0 at its end.
 */
#define PORT_TEXT_BYTES 6U

/**
 * @macroname ADDRESS_LOOPBACK
 *
 * @description
 * The address of the partition itself: 127.0.0.1, in the byte order of the
 * processor.
 */
#define ADDRESS_LOOPBACK 0x7f000001U

/**
 * @macroname AI_KNOWN_FLAGS
 *
 * @description
 * All flags of getaddrinfo().
 */
#define AI_KNOWN_FLAGS \
    ((unsigned int) AI_PASSIVE | (unsigned int) AI_CANONNAME | \
     (unsigned int) AI_NUMERICHOST | (unsigned int) AI_V4MAPPED | \
     (unsigned int) AI_ALL | (unsigned int) AI_ADDRCONFIG | \
     (unsigned int) AI_NUMERICSERV)

/**
 * @macroname NI_KNOWN_FLAGS
 *
 * @description
 * All flags of getnameinfo().
 */
#define NI_KNOWN_FLAGS \
    ((unsigned int) NI_NUMERICHOST | (unsigned int) NI_NUMERICSERV | \
     (unsigned int) NI_NOFQDN | (unsigned int) NI_NAMEREQD | \
     (unsigned int) NI_DGRAM | (unsigned int) NI_NUMERICSCOPE)

/**
 * @typename __libc_addrinfo_t
 *
 * @description
 * What getaddrinfo() allocates: the structure for the caller, which
 * freeaddrinfo() gets back, with all that it points to.
 */
typedef struct {
    struct addrinfo info; /**< The structure for the caller, always first. */
    struct sockaddr_in address; /**< The address. */
    char name[HOST_NAME_MAX + 1]; /**< The canonical name. */
} __libc_addrinfo_t;

/** @prototypes */

/*
	Writes a number of at most five digits, without zeros before it and
	without a 0 at its end. Returns how many digits it has.
*/
size_t __libc_write_number(unsigned int number, char *text);

/** @endprototypes */

// byteorder.c always changes the order of the bytes.
_Static_assert(__BYTE_ORDER__ == __ORDER_LITTLE_ENDIAN__,
               "the processor keeps the lowest byte first");

#endif /* LIBJET_NETWORK_INTERNAL_H */
